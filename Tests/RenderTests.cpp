/*
  ==============================================================================
    Pelimanni - RenderTests.cpp

    Headless test-bench (Stage 1 + Stage 2). Builds against Source/DSP only (no JUCE, no
    host), renders listening examples to WAV and checks the behaviour that
    matters most:

      1. Solina-style chord render (listening test).
      2. Per-note pitch bend independence: one note of a chord slides +12 st
         like an FL Studio slide note; the other notes must not move at all.
      3. +/-48 semitone per-note range, verified from the rendered audio.
      4. Analog drift: two voices on the same note wander independently and stay
         inside +/-4 cents (plus detune).
      5. Voice stealing: 24 notes into 16 voices, newest notes always sound.
      6. Limiter ceiling: output never exceeds -0.1 dBFS.
      7. CPU: 16 voices + ensemble + master, realtime factor.
      Stage 2:
      8. Granular layer transposes -12 st.          9. Players: every key speaks, in tune.
     10. Players: joins, strokes, groups, level.    11. Trance gate: on/off steps, > 30 dB apart.
     12. Bowshots: notes, major/minor from a held third, leading key's expression,
         Hold, song sync (joining a chord under way), Play with no key, MIDI export.
     13. FX suite: every effect is active and safe; reordering does not click.
     14. LFO -> pitch through the mod matrix.     15. CPU with everything on.
     18. Envelope bends: a bend changes a segment's shape, never its time, and the
         engine plays the curve the window draws.
     19. What every instance does all the time (limiter, grains) gives the same samples as the plain way of
         doing it, and the engine as the plugin runs it, with denormal numbers off: the same samples wherever there is
         something to hear, no restart, and what a silent instance costs.

    Usage: PelimanniRenderTests [outputDir [section ...]]
           (PelimanniRenderTests /tmp/renders 9b 19 runs those two sections only)
  ==============================================================================
*/

#include "../Source/DSP/PelimanniEngine.h"
#include "../Source/DSP/BowshotsMidi.h"
#include "PresetStats.h"
#include "DenormalsOff.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <complex>
#include <limits>
#include <filesystem>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <mutex>
#include <thread>
#include <atomic>
#include <memory>
#include <vector>

using namespace pelimanni::dsp;
namespace presets = pelimanni::presets;

namespace
{
constexpr double kSampleRate = 48000.0;
int failures = 0;

void check (bool ok, const std::string& what)
{
    std::printf ("  [%s] %s\n", ok ? "PASS" : "FAIL", what.c_str());
    if (! ok) ++failures;
}

/** The sections named on the command line. None: every section runs. */
std::set<std::string> chosen;

/** Prints a section's heading and says whether it runs. */
bool section (const std::string& id, const std::string& title)
{
    if (! chosen.empty() && chosen.count (id) == 0) return false;
    std::printf ("\n%s) %s\n", id.c_str(), title.c_str());
    return true;
}

/** Minimal 32-bit float stereo WAV writer (keeps the tests dependency-free). */
void writeWav (const std::string& path, const std::vector<float>& l, const std::vector<float>& r)
{
    std::ofstream f (path, std::ios::binary);
    auto u32 = [&] (uint32_t v) { f.write (reinterpret_cast<const char*> (&v), 4); };
    auto u16 = [&] (uint16_t v) { f.write (reinterpret_cast<const char*> (&v), 2); };
    const uint32_t frames = (uint32_t) l.size(), dataBytes = frames * 2 * 4;
    f.write ("RIFF", 4); u32 (36 + dataBytes); f.write ("WAVE", 4);
    f.write ("fmt ", 4); u32 (16); u16 (3); u16 (2); u32 ((uint32_t) kSampleRate);
    u32 ((uint32_t) kSampleRate * 8); u16 (8); u16 (32);
    f.write ("data", 4); u32 (dataBytes);
    for (uint32_t i = 0; i < frames; ++i) { f.write ((const char*) &l[i], 4); f.write ((const char*) &r[i], 4); }
}

#ifndef PELIMANNI_PRESET_DIR
 #define PELIMANNI_PRESET_DIR "Presets"
#endif
#ifndef PELIMANNI_TEST_DIR
 #define PELIMANNI_TEST_DIR "Tests"
#endif

/** The factory bank, read once. */
const std::vector<presets::BankPreset>& factoryBank()
{
    static const auto bank = presets::readBank (std::string (PELIMANNI_PRESET_DIR) + "/Factory.jbank");
    return bank;
}

/** What these patches cost to play, in per cent of one core: for each the least of several goes, taken
    in turns, so that whatever else the computer is doing meets them all alike. play (engine, block) is
    called before every block of 512 samples. A computer that is busy for a while only makes it take
    longer: it stops once `enough` is content with the figures, and gives up after twelve goes. */
std::vector<double> costs (const std::vector<EngineParameters>& patches, double seconds, const std::function<void (PelimanniEngine&, int)>& play,
                           const std::function<bool (const std::vector<double>&)>& enough)
{
    std::vector<double> least (patches.size(), 1.0e9);
    std::vector<float> L (512), R (512);
    const int blocks = (int) (seconds * kSampleRate / 512);
    for (int go = 1; go <= 12; ++go)
    {
        for (size_t k = 0; k < patches.size(); ++k)
        {
            auto e = std::make_unique<PelimanniEngine>();
            e->prepare (kSampleRate);
            e->setParameters (patches[k], true);
            const auto t0 = std::chrono::steady_clock::now();
            for (int b = 0; b < blocks; ++b) { play (*e, b); e->render (L.data(), R.data(), 512); }
            least[k] = std::min (least[k], 100.0 * std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / seconds);
        }
        if (go >= 3 && enough (least)) break;
    }
    return least;
}
/** Eight keys held from the start (for costs). */
void eightKeys (PelimanniEngine& e, int block) { if (block == 0) for (int i = 0; i < 8; ++i) e.noteOn ((NoteKey) (i + 1), 48 + 3 * i, 0.8f); }

/** The presets the tests measure things on: the 0.3 set, kept as it was (Tests/TestPresets.jbank),
    so that voicing the factory presets never moves a test. */
EngineParameters loadPreset (const std::string& name, uint32_t* fxOrderOut = nullptr)
{
    static const auto bank = presets::readBank (std::string (PELIMANNI_TEST_DIR) + "/TestPresets.jbank");
    for (const auto& p : bank)
        if (p.name == name)
            return presets::parametersFrom (p.text, fxOrderOut);
    std::printf ("  !! no test preset called %s\n", name.c_str());
    ++failures;
    return {};
}

EngineParameters solinaPreset() { return loadPreset ("Solina Strings 77"); }

/** A dry, clean, drift-free patch for measuring pitch from audio. */
EngineParameters measurementPreset()
{
    EngineParameters p;
    auto& a = p.engineA;
    a.sawLevel = 1.0f; a.subLevel = 0.0f; a.detuneCents = 0.0f; a.driftAmount = 0.0f;
    a.cutoffHz = 400.0f; a.keyTrack = 1.0f; a.filterEnvOctaves = 0.0f; a.resonance = 0.0f;
    a.velocitySens = 0.0f; a.ampAttack = 0.005f; a.ampSustain = 1.0f;
    p.ensemble.mix = 0.0f;
    p.layers.granularMix = 0.0f;
    p.master.driveDb = 0.0f;
    p.expression.voiceSpread = 0.0f;
    return p;
}

/** Renders `seconds` of audio, calling `onTick(timeSeconds)` every control block. */
void render (PelimanniEngine& e, double seconds, std::vector<float>& L, std::vector<float>& R,
             const std::function<void (double)>& onTick = {})
{
    const int total = (int) (seconds * kSampleRate);
    const size_t start = L.size();
    L.resize (start + (size_t) total);
    R.resize (start + (size_t) total);

    for (int pos = 0; pos < total; pos += kControlBlock)
    {
        const int n = std::min (kControlBlock, total - pos);
        if (onTick) onTick ((double) (start + (size_t) pos) / kSampleRate);
        e.render (L.data() + start + pos, R.data() + start + pos, n);
    }
}

/** Frequency estimate from rising zero crossings with linear interpolation. */
double estimateFrequency (const std::vector<float>& x, size_t from, size_t to)
{
    double first = -1, last = -1;
    int crossings = 0;
    for (size_t i = from + 1; i < to; ++i)
    {
        if (x[i - 1] < 0.0f && x[i] >= 0.0f)
        {
            const double t = (double) (i - 1) + (double) (-x[i - 1]) / (double) (x[i] - x[i - 1]);
            if (first < 0) first = t; else ++crossings;
            last = t;
        }
    }
    return crossings > 0 ? kSampleRate * crossings / (last - first) : 0.0;
}

double centsBetween (double f, double ref) { return 1200.0 * std::log2 (f / ref); }

/** RMS of `x` between two times in seconds. */
double rms (const std::vector<float>& x, double fromSeconds, double toSeconds)
{
    const size_t a = std::min (x.size(), (size_t) (fromSeconds * kSampleRate)), b = std::min (x.size(), (size_t) (toSeconds * kSampleRate));
    double sum = 0.0;
    for (size_t i = a; i < b; ++i) sum += (double) x[i] * (double) x[i];
    return b > a ? std::sqrt (sum / (double) (b - a)) : 0.0;
}

} // namespace

int main (int argc, char** argv)
{
    const std::string outDir = argc > 1 ? argv[1] : ".";
    {
        std::error_code ec;
        std::filesystem::create_directories (outDir, ec);
    }
    for (int i = 2; i < argc; ++i) chosen.insert (argv[i]);
    std::setvbuf (stdout, nullptr, _IONBF, 0);   // every line shows at once, also if a test should crash
    std::printf ("Pelimanni render tests (Stage 1 + 2)\n");

    //==========================================================================
    if (section ("1", "Solina chord render"))
    {
        const auto eHeld = std::make_unique<PelimanniEngine>();
        PelimanniEngine& e = *eHeld;
        e.prepare (kSampleRate);
        e.setParameters (solinaPreset(), true);
        std::vector<float> L, R;

        // A slow progression: Cmaj7 -> Am9 -> Fmaj7 -> G6, each 3 s, then release.
        const int chords[4][5] = { { 48, 55, 59, 64, 67 }, { 45, 52, 59, 60, 64 },
                                   { 41, 48, 57, 60, 64 }, { 43, 50, 59, 62, 64 } };
        NoteKey key = 1;
        for (auto& chord : chords)
        {
            std::vector<NoteKey> keys;
            for (int note : chord) { e.noteOn (key, note, 0.8f); keys.push_back (key++); }
            render (e, 2.8, L, R);
            for (auto k : keys) e.noteOff (k);
            render (e, 0.2, L, R);
        }
        render (e, 2.5, L, R);

        float peak = 0.0f;
        for (size_t i = 0; i < L.size(); ++i) peak = std::max ({ peak, std::abs (L[i]), std::abs (R[i]) });
        writeWav (outDir + "/01_solina_strings_77_chords.wav", L, R);
        check (peak > 0.05f && peak <= dbToGain (-0.1f) + 1e-6f, "chord render has signal and respects -0.1 dBFS (peak " + std::to_string (20 * std::log10 (peak)) + " dBFS)");

        // Stereo width from the ensemble: L/R correlation clearly below 1.
        double sLR = 0, sLL = 0, sRR = 0;
        for (size_t i = 0; i < L.size(); ++i) { sLR += L[i] * R[i]; sLL += L[i] * L[i]; sRR += R[i] * R[i]; }
        const double corr = sLR / std::sqrt (sLL * sRR);
        check (corr < 0.9 && corr > 0.0, "ensemble produces mono-compatible stereo width (L/R correlation " + std::to_string (corr) + ")");
    }

    //==========================================================================
    if (section ("1b", "Vapor Strings + per-note pressure swell (listening examples)"))
    {
        const auto eHeld = std::make_unique<PelimanniEngine>();
        PelimanniEngine& e = *eHeld;
        e.prepare (kSampleRate);
        e.setParameters (loadPreset ("Vapor Strings"), true);
        std::vector<float> L, R;
        const int chord[] = { 45, 52, 57, 60, 64 };
        for (int i = 0; i < 5; ++i) e.noteOn (200 + i, chord[i], 0.7f);
        // Top note (E4) gets an MPE-style pressure swell: brighter + vibrato, others untouched.
        render (e, 7.0, L, R, [&] (double t)
        {
            const float pr = t < 2.0 ? 0.0f : (float) std::min (1.0, std::sin ((t - 2.0) / 4.0 * 3.14159));
            e.setNotePressure (204, std::max (0.0f, pr));
        });
        for (int i = 0; i < 5; ++i) e.noteOff (200 + i);
        render (e, 3.5, L, R);
        writeWav (outDir + "/03_vapor_strings_pressure_swell_top_note.wav", L, R);
        float peak = 0.0f;
        for (float v : L) peak = std::max (peak, std::abs (v));
        check (peak > 0.05f, "Vapor Strings renders (peak " + std::to_string (20 * std::log10 (peak)) + " dBFS)");
    }

    //==========================================================================
    if (section ("2", "Per-note pitch bend independence (FL-style slide on one chord note)"))
    {
        const auto eHeld = std::make_unique<PelimanniEngine>();
        PelimanniEngine& e = *eHeld;
        e.prepare (kSampleRate);
        e.setParameters (solinaPreset(), true);
        std::vector<float> L, R;

        e.noteOn (101, 60, 0.8f);   // C4  - must stay put
        e.noteOn (102, 64, 0.8f);   // E4  - slides up an octave and back
        e.noteOn (103, 67, 0.8f);   // G4  - must stay put

        double maxDevOthers = 0.0, maxBend = 0.0;
        render (e, 5.0, L, R, [&] (double t)
        {
            // Slide: 1.0 -> 2.0 s up to +12, hold, 3.0 -> 3.5 s back to 0
            float bend = 0.0f;
            if (t >= 1.0 && t < 2.0)      bend = (float) (12.0 * (t - 1.0));
            else if (t >= 2.0 && t < 3.0) bend = 12.0f;
            else if (t >= 3.0 && t < 3.5) bend = (float) (12.0 * (1.0 - (t - 3.0) / 0.5));
            e.setNotePitchBend (102, bend);

            if (auto* v1 = e.getVoiceForKey (101)) maxDevOthers = std::max (maxDevOthers, (double) std::abs (v1->getCurrentPitch() - 60.0f));
            if (auto* v3 = e.getVoiceForKey (103)) maxDevOthers = std::max (maxDevOthers, (double) std::abs (v3->getCurrentPitch() - 67.0f));
            if (auto* v2 = e.getVoiceForKey (102)) maxBend = std::max (maxBend, (double) v2->getCurrentPitch() - 64.0);
        });
        e.noteOff (101); e.noteOff (102); e.noteOff (103);
        render (e, 2.0, L, R);
        writeWav (outDir + "/02_per_note_slide_E4_up_octave.wav", L, R);

        check (maxDevOthers == 0.0, "C4 and G4 did not move while E4 slid (max deviation " + std::to_string (maxDevOthers) + " st)");
        check (std::abs (maxBend - 12.0) < 0.05, "E4 reached +12 st (" + std::to_string (maxBend) + ")");
    }

    //==========================================================================
    if (section ("3", "+/-48 semitone per-note range, measured from audio"))
    {
        for (float bend : { 48.0f, 24.0f, 7.0f, -12.0f, -36.0f, -48.0f })
        {
            const auto eHeld = std::make_unique<PelimanniEngine>();
            PelimanniEngine& e = *eHeld;
            e.prepare (kSampleRate);
            e.setParameters (measurementPreset(), true);
            std::vector<float> L, R;
            const int note = 60;
            e.noteOn (7, note, 1.0f, NoteExpression { bend });
            render (e, 0.6, L, R);

            const double expected = 440.0 * std::pow (2.0, (note + bend - 69.0) / 12.0);
            const double measured = estimateFrequency (L, (size_t) (0.2 * kSampleRate), L.size());
            const double cents = centsBetween (measured, expected);
            char buf[160];
            std::snprintf (buf, sizeof buf, "bend %+5.1f st -> %8.2f Hz (expected %8.2f Hz, %+.2f cents)", bend, measured, expected, cents);
            check (std::abs (cents) < 3.0, buf);
        }

        // Two notes, opposite bends at the same time.
        const auto eHeld = std::make_unique<PelimanniEngine>();
        PelimanniEngine& e = *eHeld;
        auto p = measurementPreset();
        e.prepare (kSampleRate);
        e.setParameters (p, true);
        e.noteOn (1, 60, 1.0f);
        e.noteOn (2, 60, 1.0f);
        std::vector<float> L, R;
        render (e, 0.3, L, R, [&] (double) { e.setNotePitchBend (1, 12.0f); e.setNotePitchBend (2, -12.0f); });
        auto* v1 = e.getVoiceForKey (1);
        auto* v2 = e.getVoiceForKey (2);
        check (v1 && v2 && std::abs (v1->getCurrentPitch() - 72.0f) < 0.01f && std::abs (v2->getCurrentPitch() - 48.0f) < 0.01f,
               "two voices on the same key bend in opposite directions simultaneously");
    }

    //==========================================================================
    if (section ("4", "Analog drift: per-voice random walk"))
    {
        const auto eHeld = std::make_unique<PelimanniEngine>();
        PelimanniEngine& e = *eHeld;
        auto p = solinaPreset();
        p.engineA.driftAmount = 1.0f;
        p.engineA.detuneCents = 0.0f;
        e.prepare (kSampleRate);
        e.setParameters (p, true);
        e.noteOn (1, 57, 1.0f);
        e.noteOn (2, 57, 1.0f);
        std::vector<float> L, R;
        double maxAbs = 0.0, maxDiff = 0.0, sumProd = 0, sumA = 0, sumB = 0;
        const double ref = 220.0;
        render (e, 20.0, L, R, [&] (double)
        {
            if (e.getVoiceForKey (1)->getDebugFrequency() <= 0.0f) return;   // before first block
            const double a = centsBetween (e.getVoiceForKey (1)->getDebugFrequency(), ref);
            const double b = centsBetween (e.getVoiceForKey (2)->getDebugFrequency(), ref);
            maxAbs  = std::max ({ maxAbs, std::abs (a), std::abs (b) });
            maxDiff = std::max (maxDiff, std::abs (a - b));
            sumProd += a * b; sumA += a * a; sumB += b * b;
        });
        const double corr = sumProd / std::sqrt (sumA * sumB + 1e-12);
        check (maxAbs <= 12.05 && maxAbs > 4.0, "drift at full reaches past +/-4 cents and stays within +/-12 (max " + std::to_string (maxAbs) + ")");
        check (maxDiff > 1.0, "two voices drift apart (max difference " + std::to_string (maxDiff) + " cents)");
        check (std::abs (corr) < 0.8, "voice drifts are uncorrelated - not a shared LFO (corr " + std::to_string (corr) + ")");
    }

    //==========================================================================
    if (section ("5", "Voice allocation & stealing"))
    {
        const auto eHeld = std::make_unique<PelimanniEngine>();
        PelimanniEngine& e = *eHeld;
        e.prepare (kSampleRate);
        e.setParameters (solinaPreset(), true);
        std::vector<float> L, R;
        const int played = PelimanniEngine::kNumVoices + PelimanniEngine::kNumVoices / 2;
        for (int i = 0; i < played; ++i)
        {
            e.noteOn (1000 + i, 36 + i, 0.8f);
            render (e, 0.05, L, R);
        }
        render (e, 0.2, L, R);
        check (e.getNumActiveVoices() == PelimanniEngine::kNumVoices, "polyphony capped at " + std::to_string (PelimanniEngine::kNumVoices) + " voices (" + std::to_string (e.getNumActiveVoices()) + ")");
        bool newestPresent = true;
        for (int i = played - PelimanniEngine::kNumVoices; i < played; ++i) newestPresent &= (e.getVoiceForKey (1000 + i) != nullptr);
        check (newestPresent, "the " + std::to_string (PelimanniEngine::kNumVoices) + " newest notes are the ones sounding (last-note priority)");

        // No click from stealing: largest sample-to-sample jump stays small.
        float maxJump = 0.0f;
        for (size_t i = 1; i < L.size(); ++i) maxJump = std::max (maxJump, std::abs (L[i] - L[i - 1]));
        check (maxJump < 0.25f, "no hard discontinuities while stealing (max step " + std::to_string (maxJump) + ")");
        writeWav (outDir + "/05_voice_stealing.wav", L, R);
    }

    //==========================================================================
    if (section ("6", "Limiter ceiling under abuse"))
    {
        const auto eHeld = std::make_unique<PelimanniEngine>();
        PelimanniEngine& e = *eHeld;
        auto p = solinaPreset();
        p.master.driveDb = 12.0f;
        p.master.outputGainDb = 6.0f;
        e.prepare (kSampleRate);
        e.setParameters (p, true);
        for (int i = 0; i < 16; ++i) e.noteOn (i + 1, 36 + i, 1.0f);
        std::vector<float> L, R;
        render (e, 2.0, L, R);
        float peak = 0.0f;
        for (size_t i = 0; i < L.size(); ++i) peak = std::max ({ peak, std::abs (L[i]), std::abs (R[i]) });
        check (peak <= dbToGain (-0.1f) + 1e-6f, "peak " + std::to_string (20 * std::log10 (peak)) + " dBFS <= -0.1 dBFS");
    }

    //==========================================================================
    if (section ("7", "CPU: 16 voices + ensemble + master"))
    {
        const auto eHeld = std::make_unique<PelimanniEngine>();
        PelimanniEngine& e = *eHeld;
        e.prepare (kSampleRate);
        e.setParameters (solinaPreset(), true);
        for (int i = 0; i < 16; ++i) e.noteOn (i + 1, 40 + i * 2, 0.8f);
        std::vector<float> L (512), R (512);
        const int blocks = (int) (20.0 * kSampleRate / 512);
        const auto t0 = std::chrono::steady_clock::now();
        for (int b = 0; b < blocks; ++b) e.render (L.data(), R.data(), 512);
        const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        const double load = 100.0 * secs / 20.0;
        std::printf ("  20 s of audio rendered in %.3f s -> %.2f%% of one core\n", secs, load);
        check (load < 15.0, "16 voices under 15% of one core on this machine");
    }


    //==========================================================================
    if (section ("8", "Granular layer: grains transposed -12 st"))
    {
        GranularLayer gr;
        gr.prepare ((float) kSampleRate, 0x1234u);
        GranularParams gp;
        gp.pitchSemis = -12.0f; gp.scatterCents = 0.0f; gp.stereoWidth = 0.0f; gp.sizeJitter = 0.0f; gp.positionSeconds = 0.3f;
        gr.setParameters (gp);
        std::vector<float> outL;
        double phase = 0.0;
        for (int pos = 0; pos < (int) (3.0 * kSampleRate); pos += kControlBlock)
        {
            float inL[kControlBlock], inR[kControlBlock], oL[kControlBlock] = {}, oR[kControlBlock] = {};
            for (int i = 0; i < kControlBlock; ++i) { inL[i] = inR[i] = 0.5f * (float) std::sin (phase); phase += 2.0 * 3.14159265358979 * 440.0 / kSampleRate; }
            gr.process (inL, inR, oL, oR, kControlBlock, true);
            outL.insert (outL.end(), oL, oL + kControlBlock);
        }
        const double fq = estimateFrequency (outL, (size_t) (1.0 * kSampleRate), outL.size());
        check (std::abs (centsBetween (fq, 220.0)) < 15.0, "440 Hz in -> " + std::to_string (fq) + " Hz out (expected 220 Hz)");
    }

    //==========================================================================
    auto reedsOnly = [] (int who, int reg = 0)
    {
        auto p = measurementPreset();
        p.reeds.on = true; p.reeds.choice = who; p.reeds.reg = reg; p.reeds.room = p.reeds.human = p.reeds.air = p.reeds.clicks = p.reeds.tuning = 0.0f; p.layers.synthLevel = 0.0f;
        return p;
    };
    /** The pitch at which the first four overtones are strongest together, in cents from where the key is. */
    const auto centsOff = [] (const std::vector<float>& x, size_t from, size_t n, double key)
    {
        const double f = 440.0 * std::exp2 ((key - 69.0) / 12.0); double best = -1.0, at = 0.0;
        for (int c = -60; c <= 60; c += 2)
        {
            double e = 0.0;
            for (int k = 1; k <= 4; ++k)
            {
                const double turn = 2.0 * 3.14159265358979 * f * k * std::exp2 (c / 1200.0) / kSampleRate, c1 = std::cos (turn), s1 = std::sin (turn); double c0 = 1.0, s0 = 0.0, a = 0.0, b = 0.0;
                for (size_t i = 0; i < n; ++i) { const double h = (0.5 - 0.5 * std::cos (2.0 * 3.14159265358979 * (double) i / (double) n)) * x[from + i]; a += h * c0; b += h * s0; const double t = c0 * c1 - s0 * s1; s0 = s0 * c1 + c0 * s1; c0 = t; }
                e += a * a + b * b;
            }
            if (e > best) { best = e; at = c; }
        }
        return at;
    };
    if (section ("9", "Reeds: every instrument speaks on every key, in every register, soft and loud, at every rate, and stops"))
    {
        std::vector<std::thread> rates; std::mutex told;       // each rate on a core of its own
        for (const double rate : { 44100.0, 48000.0, 96000.0 })
        rates.emplace_back ([&, rate]
        {
            const auto e = std::make_unique<PelimanniEngine>(); e->prepare (rate); std::vector<float> L, R;
            int silent = 0, bad = 0, flat = 0, hangs = 0, keys = 0; std::string which;
            for (int who = 0; who < kReedInstruments; ++who)
            {
                const auto& I = reedInstrumentAt (who);
                for (int reg = 0; reg < I.registers; ++reg)
                    for (int key = I.low; key <= I.high; key += rate == 48000.0 && reg == 0 ? 1 : 7)
                    {
                        double db[2];
                        for (int hard = 0; hard < 2; ++hard)
                        {
                            e->reset(); e->setParameters (reedsOnly (who, reg), true); L.clear(); R.clear(); e->noteOn (1, key, hard ? 0.95f : 0.25f);
                            render (*e, 0.35 * rate / kSampleRate, L, R); const size_t half = L.size() / 2; double sum = 0.0; for (size_t i = half; i < L.size(); ++i) sum += (double) L[i] * L[i];
                            db[hard] = 10.0 * std::log10 (sum / (double) (L.size() - half) + 1e-20); ++keys;
                        }
                        const bool s = db[0] < -62.0 || db[1] < -50.0, f = db[1] - db[0] < 5.0; if (s || f) which = std::string (I.name) + " " + I.reg[reg].name + " key " + std::to_string (key) + ": " + std::to_string (db[0]) + " and " + std::to_string (db[1]) + " dB";
                        silent += s; flat += f; bad += ! std::isfinite (db[0] + db[1]);
                        e->noteOff (1); L.clear(); R.clear(); render (*e, 1.2 * rate / kSampleRate, L, R); hangs += e->getReeds().countPlayers() != 0;
                    }
            }
            const std::lock_guard<std::mutex> lock (told); check (silent + bad + flat + hangs == 0, std::to_string ((int) rate) + " Hz, " + std::to_string (keys) + " notes: " + std::to_string (silent) + " silent, " + std::to_string (bad) + " bad, " + std::to_string (flat) + " that do not follow the key, " + std::to_string (hangs) + " that hang " + which);
        });
        for (auto& t : rates) t.join();
    }
    if (section ("9b", "Reeds: in tune"))
    {
        const auto e = std::make_unique<PelimanniEngine>(); e->prepare (kSampleRate); std::vector<float> L, R; double worst = 0.0; std::string where;
        for (int who = 0; who < kReedInstruments; ++who)
        {
            const auto& I = reedInstrumentAt (who); auto p = reedsOnly (who, 0); p.reeds.musette = 0.0f;
            for (int key = std::max (I.low, 45); key <= I.high; key += 4)
            {
                e->reset(); e->setParameters (p, true); L.clear(); R.clear(); e->noteOn (1, key, 0.5f); render (*e, 0.7, L, R);
                const double off = centsOff (L, 14400, 16384, key); if (std::abs (off) > std::abs (worst)) { worst = off; where = std::string (I.name) + " " + std::to_string (key); }
            }
        }
        check (std::abs (worst) <= 12.0, "the furthest from its key is " + std::to_string (worst) + " cents off (" + where + ")");
    }
    if (section ("10", "Reeds: chords, slurs, one bend for one note, the left hand"))
    {
        const auto e = std::make_unique<PelimanniEngine>(); e->prepare (kSampleRate); std::vector<float> L, R;
        const auto dB = [&] (double from, double to) { return 20.0 * std::log10 (rms (L, from, to) + 1e-9); };
        const auto fresh = [&] (const EngineParameters& p) { e->reset(); e->setParameters (p, true); L.clear(); R.clear(); };
        fresh (reedsOnly (idPianoAccordion)); for (int i = 0; i < 4; ++i) e->noteOn (1 + i, 60 + 4 * i, 0.7f);
        render (*e, 0.4, L, R); check (e->getReeds().countNotes() == 4, "four keys are four notes"); check (centsOff (L, 9600, 9000, 60) > -30.0, "and the lowest is there");
        for (int i = 0; i < 4; ++i) e->noteOff (1 + i);
        render (*e, 1.5, L, R); check (e->getReeds().countPlayers() == 0 && dB (1.7, 1.9) < -85.0, "then there is silence (" + std::to_string (dB (1.7, 1.9)) + " dB)");
        auto free = reedsOnly (idPianoAccordion); free.reeds.musette = 0.0f;   // (tremolo reeds beside each other: the measure would jump from one to the next)
        fresh (free); e->noteOn (1, 60, 0.7f); e->noteOn (2, 72, 0.7f); render (*e, 0.2, L, R); e->setNotePitchBend (2, 2.0f); render (*e, 0.9, L, R);
        const double low = centsOff (L, 24000, 16384, 60), high = centsOff (L, 24000, 16384, 74); check (std::abs (low) < 14.0 && std::abs (high) < 20.0, "Free: a bend moves its own note (" + std::to_string (high) + " cents from two semitones up) and leaves the other (" + std::to_string (low) + ")");
        auto real = reedsOnly (idPianoAccordion, 2); real.reeds.bends = 1; fresh (real); e->noteOn (1, 60, 0.7f); render (*e, 1.0, L, R); const double home = centsOff (L, 24000, 16384, 60); fresh (real); e->noteOn (1, 60, 0.7f); e->setNotePitchBend (1, -2.0f); render (*e, 1.0, L, R); const double down = centsOff (L, 24000, 16384, 60) - home;
        check (down < -8.0 && down > -45.0, "Real: an accordion bends down only as far as it can (" + std::to_string (down) + " cents)");
        fresh (real); e->noteOn (1, 60, 0.7f); e->setNotePitchBend (1, 2.0f); render (*e, 1.0, L, R); const double up = centsOff (L, 24000, 16384, 60) - home; check (std::abs (up) < 3.0, "and not up (" + std::to_string (up) + ")");
        // Natural: a slide lands on the note that was asked for, and gets there as this instrument does.
        for (const auto& [who, reg, to, name] : { std::tuple { (int) idPianoAccordion, 2, 3.0f, "accordion" }, std::tuple { (int) idBandoneon, 1, -5.0f, "bandoneon" }, std::tuple { (int) idBluesHarp, 0, 5.0f, "blues harp" }, std::tuple { (int) idBluesHarp, 0, -2.0f, "blues harp" }, std::tuple { (int) idTremoloHarp, 1, 4.0f, "tremolo harmonica" } })
        {
            auto way = reedsOnly (who, reg); way.reeds.bends = (int) ReedBends::natural; way.reeds.vibrato = 0.0f; fresh (way); e->noteOn (1, 67, 0.7f); render (*e, 0.4, L, R);
            for (int i = 1; i <= 75; ++i) { e->setNotePitchBend (1, to * (float) i / 75.0f); render (*e, 0.004, L, R); }
            render (*e, 0.8, L, R); const double lands = centsOff (L, 48000, 16384, 67 + (int) to);
            check (std::abs (lands) < 25.0, std::string ("Natural: a slide of ") + std::to_string ((int) to) + " on a " + name + " lands where it was drawn to (" + std::to_string (lands) + " cents)");
        }
        auto bass = reedsOnly (idPianoAccordion); bass.reeds.leftHand = (int) LeftHand::standard; fresh (bass); e->noteOn (1, 48, 0.7f); render (*e, 0.4, L, R);
        const int chord = e->getReeds().countNotes(); check (chord == 3, "Standard bass: a chord key is a chord (" + std::to_string (chord) + " notes)");
        e->noteOff (1); render (*e, 1.0, L, R); check (e->getReeds().countPlayers() == 0, "and all of it stops with the key");
        fresh (bass); e->noteOn (1, 36, 0.7f); render (*e, 0.4, L, R); check (e->getReeds().countNotes() == 1, "a bass key is one note");
        {   // no reed of the left hand is lower than G2, where its basses are written (owner, 30 Dec: "way too low, out of the accordion's natural register")
            double low = 0.0, all = 0.0; for (double hz = 10.0; hz < 1000.0; hz += 1.0) { double re = 0.0, im = 0.0; const size_t n = L.size(), from = n / 4; for (size_t i = from; i < n; i += 8) { const double w = 0.5 - 0.5 * std::cos (6.283185307 * (double) (i - from) / (double) (n - from)), x = w * (L[i] + R[i]), a2 = 6.283185307 * hz * (double) i / 48000.0; re += x * std::cos (a2); im += x * std::sin (a2); } const double e2 = re * re + im * im; all += e2; if (hz < 90.0) low += e2; }
            check (low < 0.003 * all, "a bass button has nothing under 90 Hz (" + std::to_string (10.0 * std::log10 (low / all + 1e-12)) + " dB)");
        }
        {   // and a note in the left hand's color sounds where it is written, on every key and with every instrument that has no left hand too
            for (const int who : { (int) idPianoAccordion, (int) idBluesHarp, (int) idConcertina })
            {
                auto way = reedsOnly (who); fresh (way); NoteExpression e14; e14.colour = 14; e->noteOn (1, 33, 0.7f, e14); render (*e, 0.4, L, R);
                double under = 0.0, all = 0.0; const size_t n = L.size(), from = n / 4;
                for (double hz = 20.0; hz < 1500.0; hz += 1.0) { double re = 0.0, im = 0.0; for (size_t i = from; i < n; i += 8) { const double w = 0.5 - 0.5 * std::cos (6.283185307 * (double) (i - from) / (double) (n - from)); re += w * L[i] * std::cos (6.283185307 * hz * (double) i / 48000.0); im += w * L[i] * std::sin (6.283185307 * hz * (double) i / 48000.0); } const double p = re * re + im * im; all += p; if (hz < 90.0) under += p; }
                check (under < 0.003 * all, "the left hand's color has no hum under 90 Hz on instrument " + std::to_string (who) + " (" + std::to_string (10.0 * std::log10 (under / all + 1e-12)) + " dB)");
            }
            // The rhythm of a tune is short, soft touches: the reeds have to speak in them, or only the button is heard (owner, 30 Dec: "they only produce a humm when played").
            for (const int who : { (int) idPianoAccordion, (int) idBandoneon, (int) idBayan }) for (const int key : { 43, 48, 55, 60, 65 })
            {
                auto way = reedsOnly (who); fresh (way); NoteExpression e14; e14.colour = 14; e14.lasts = 0.115f; e->noteOn (1, key, 0.4f, e14); render (*e, 0.4, L, R);
                const auto loud = [&] (size_t from, size_t to) { double sum = 0.0; for (size_t i = from; i < to; ++i) sum += (double) L[i] * L[i]; return 10.0 * std::log10 (sum / (double) (to - from) + 1e-12); };
                const double soon = loud (1440, 2880), held = loud (9600, 19200);
                check (soon > held - 7.0, "a soft left hand note speaks within 0.03 to 0.06 s: instrument " + std::to_string (who) + ", key " + std::to_string (key) + " (" + std::to_string (soon - held) + " dB against the held note)");
            }
            int wrong = 0; BowSettings bow;
            for (int p = 0; p < kNumBowPhrases; ++p) for (int key = 0; key < 12; ++key)
            {
                if (! bowInParts (kBowPhrases[p].role)) continue;
                bow.phrase = p; bow.key = key; const auto ev = bowPassNotes (bow, 0, 0, 0);
                for (const auto& x : ev) if (x.colour == 14 && (x.note < 43 || x.note > 82)) ++wrong;
            }
            check (wrong == 0, "every tune's left hand lies from G2 up, in every key (" + std::to_string (wrong) + " notes do not)");
        }
        fresh (reedsOnly (idPianoAccordion)); e->setModWheel (0.0f); e->noteOn (1, 60, 0.3f); render (*e, 0.6, L, R); e->setModWheel (1.0f); render (*e, 0.6, L, R);
        check (dB (0.9, 1.15) > dB (0.35, 0.6) + 5.0, "the mod wheel moves the bellows: " + std::to_string (dB (0.9, 1.15) - dB (0.35, 0.6)) + " dB");
        // More keys than there is room for: nothing hangs, nothing breaks
        fresh (reedsOnly (idPianoAccordion)); for (int i = 0; i < 90; ++i) e->noteOn (100 + i, 20 + i, 0.9f);
        render (*e, 0.3, L, R); for (int i = 0; i < 90; ++i) e->noteOff (100 + i);
        render (*e, 1.5, L, R); check (e->getReeds().countPlayers() == 0 && std::isfinite (rms (L, 0.0, 1.8)), "ninety keys at once leave nothing hanging");
    }
    if (section ("10d", "Blend: reeds and synth as one instrument"))
    {
        std::vector<float> L, R;                               // (a fresh engine each time: chance goes on through a reset)
        const auto play = [&] (const EngineParameters& p, float velocity = 0.7f) { const auto e = std::make_unique<PelimanniEngine>(); e->prepare (kSampleRate); e->setParameters (p, true); L.clear(); R.clear(); e->noteOn (1, 60, velocity); render (*e, 1.0, L, R); e->noteOff (1); render (*e, 0.4, L, R); return L; };
        const auto dB = [&] (double from, double to) { return 20.0 * std::log10 (rms (L, from, to) + 1e-9); };
        auto p = reedsOnly (idPianoAccordion); const auto alone = play (p); auto loud = p; loud.engineA.sawLevel = 1.0f; loud.engineA.cutoffHz = 9000.0f;
        check (play (loud) == alone, "the synth at nothing leaves no trace"); check (dB (0.5, 1.0) > -50.0, "and the reeds are there");
        auto synth = p; synth.reeds.on = false; synth.layers.synthLevel = 1.0f; synth.engineA.cutoffHz = 3000.0f; play (synth); const double machine = dB (0.5, 1.0); play (p); const double reeds = dB (0.5, 1.0);
        check (std::abs (machine - reeds) < 9.0, "reeds " + std::to_string (reeds) + " dB, synth " + std::to_string (machine));
        auto one = p; one.layers.reedLevel = 0.0f; one.layers.synthLevel = 1.0f; one.hybrid.oneBreath = 1.0f; one.engineA.velocitySens = 0.0f; play (one, 0.2f); const double soft = dB (0.5, 1.0); play (one, 1.0f); check (dB (0.5, 1.0) > soft + 6.0, "One bellows: the synth follows the reeds, " + std::to_string (dB (0.5, 1.0) - soft) + " dB");
    }

    //==========================================================================
    if (section ("11", "Trance gate: alternating 1/16 steps"))
    {
        auto p = measurementPreset();
        p.gate.on = true; p.gate.division = 2; p.gate.steps = 16; p.gate.depth = 1.0f; p.gate.length = 1.0f;
        p.gate.swing = 0.0f; p.gate.attackMs = 1.0f; p.gate.releaseMs = 1.0f;
        for (int i = 0; i < kGateMaxSteps; ++i) p.gate.levels[(size_t) i] = (i % 2 == 0) ? 1.0f : 0.0f;
        const auto eHeld = std::make_unique<PelimanniEngine>();
        PelimanniEngine& e = *eHeld;
        e.prepare (kSampleRate);
        e.setParameters (p, true);
        e.setTransport (120.0, 0.0, false);
        e.noteOn (1, 60, 1.0f);
        std::vector<float> L, R;
        render (e, 2.0, L, R);
        const size_t step = (size_t) (0.125 * kSampleRate);
        double on = 0, off = 0; int nOn = 0, nOff = 0;
        for (size_t k = 4; k < 15; ++k)
        {
            double s = 0;
            const size_t a = k * step + step / 5, b = (k + 1) * step - step / 5;
            for (size_t i = a; i < b; ++i) s += L[i] * L[i];
            s = std::sqrt (s / (double) (b - a));
            if (k % 2 == 0) { on += s; ++nOn; } else { off += s; ++nOff; }
        }
        const double ratioDb = 20.0 * std::log10 ((on / nOn) / std::max (1e-9, off / nOff));
        check (ratioDb > 30.0, "open steps are " + std::to_string (ratioDb) + " dB louder than closed steps");
        check (kNumGatePatterns >= 16, std::to_string (kNumGatePatterns) + " ready-made gate patterns");
    }

    //==========================================================================
    if (section ("12", "Bowshots"))
    {
        auto bowPreset = []
        {
            auto p = measurementPreset();
            p.engineA.ampRelease = 0.05f;
            p.bowshots.on = 1; p.bowshots.phrase = 0; p.bowshots.length = 1.0f; p.bowshots.swell = 0.5f;
            return p;
        };
        auto bowNotesNow = [] (PelimanniEngine& e)
        {
            std::multiset<int> s;
            for (auto& v : e.getVoices()) if (v.isActive() && v.isHeld() && v.getKey() >= BowshotsPlayer::kKeyBase) s.insert (v.getNote());
            return s;
        };
        auto expectedAt = [] (const BowSettings& s, int rootPc, int minor, double beat)
        {
            std::multiset<int> out;
            for (auto& n : bowPassNotes (s, rootPc, minor, 0)) if (n.at <= beat + 1e-6 && n.at + n.len > beat + 1e-6) out.insert (n.note);
            return out;
        };

        {   // a) On: a held key plays the phrase at once, in that key's chord; the key itself stays silent
            const auto p = bowPreset();
            const auto eHeld = std::make_unique<PelimanniEngine>();
            PelimanniEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (120.0, 0.0, false);
            std::vector<float> L, R;
            render (e, 0.2, L, R);
            check (bowNotesNow (e).empty() && e.getBowshotsPosition() < 0.0f, "On with no key held: nothing plays");
            e.noteOn (1, 48, 0.9f);
            render (e, 0.1, L, R);
            check (bowNotesNow (e) == expectedAt (p.bowshots, 0, -1, 0.0) && e.getBowshotsRootPc() == 0,
                   "On: holding C3 plays the phrase's first chord in C at once, without Play (" + std::to_string (bowNotesNow (e).size()) + " notes)");
            check (e.getVoiceForKey (1) == nullptr && e.isKeyAlive (1), "the held key itself stays silent (Bowshots plays instead)");

            // c) the leading key's per-note bend reaches every note
            e.setNotePitchBend (1, 2.0f);
            render (e, 0.1, L, R);
            bool allBent = true; int count = 0;
            for (auto& v : e.getVoices())
                if (v.isActive() && v.isHeld() && v.getKey() >= BowshotsPlayer::kKeyBase)
                { ++count; allBent &= std::abs (v.getCurrentPitch() - (float) v.getNote() - 2.0f) < 0.02f; }
            check (count > 0 && allBent, "a per-note bend on the held key moves all " + std::to_string (count) + " phrase notes by +2 st");

            // d) letting go stops it; the next key starts it again from the first chord
            e.noteOff (1);
            render (e, 0.3, L, R);
            check (bowNotesNow (e).empty() && e.getBowshotsPosition() < 0.0f && ! e.isKeyAlive (1), "letting go of the key stops the phrase");
            e.noteOn (2, 50, 0.9f);
            render (e, 0.1, L, R);
            check (bowNotesNow (e) == expectedAt (p.bowshots, 2, -1, 0.0), "the next key (D3) starts the phrase again from its first chord, in D");
            e.noteOff (2);
            render (e, 2.0, L, R);
            check (e.getNumActiveVoices() == 0, "after the last key everything dies away (no stuck notes)");
        }
        {   // b) a held major third turns the minor phrase major (Mixolydian)
            const auto p = bowPreset();
            const auto eHeld = std::make_unique<PelimanniEngine>();
            PelimanniEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (120.0, 0.0, false);
            e.noteOn (1, 48, 0.9f); e.noteOn (2, 52, 0.9f);
            std::vector<float> L, R;
            render (e, 0.1, L, R);
            const auto now = bowNotesNow (e);
            check (now == expectedAt (p.bowshots, 0, 0, 0.0) && now.count (64) == 1 && now.count (63) == 0, "C + E held: the chord turns major (E4 instead of Eb4)");

            // only the lowest key leads: a bend on E does nothing
            e.setNotePitchBend (2, 5.0f);
            render (e, 0.05, L, R);
            bool unbent = true;
            for (auto& v : e.getVoices()) if (v.isActive() && v.getKey() >= BowshotsPlayer::kKeyBase) unbent &= std::abs (v.getCurrentPitch() - (float) v.getNote()) < 0.02f;
            check (unbent, "a bend on a higher held key does not move the phrase (the lowest key leads)");
        }
        {   // e) Hold keeps the chord after the key goes up; Pause / Play / Stop work on it
            auto p = bowPreset(); p.bowshots.hold = 1;
            const auto eHeld = std::make_unique<PelimanniEngine>();
            PelimanniEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (120.0, 0.0, false);
            e.noteOn (1, 48, 0.9f);
            std::vector<float> L, R;
            render (e, 0.1, L, R);
            e.noteOff (1);
            render (e, 2.5, L, R);
            check (! bowNotesNow (e).empty() && e.getBowshotsPosition() > 4.0f, "with Hold the phrase keeps playing after the key is released (now at beat " + std::to_string (e.getBowshotsPosition()) + ")");
            check (! e.isKeyAlive (1), "with Hold the released key is handed back to the host (Bowshots keeps the chord, not the key)");

            e.setBowshotsDeck (BowshotsPlayer::kDeckPause);
            render (e, 0.3, L, R);
            const float pausedAt = e.getBowshotsPosition();
            check (bowNotesNow (e).empty() && pausedAt > 4.0f, "Pause silences it with the chord held, and keeps the place (beat " + std::to_string (pausedAt) + ")");
            render (e, 1.0, L, R);
            check (bowNotesNow (e).empty() && std::abs (e.getBowshotsPosition() - pausedAt) < 1e-4f, "while paused nothing plays and the place stays");
            e.setBowshotsDeck (BowshotsPlayer::kDeckPlay);
            render (e, 0.05, L, R);
            check (! bowNotesNow (e).empty() && e.getBowshotsPosition() > pausedAt && e.getBowshotsPosition() < pausedAt + 0.2f, "Play goes on from where Pause left it (beat " + std::to_string (e.getBowshotsPosition()) + ", " + std::to_string (bowNotesNow (e).size()) + " notes)");

            e.setBowshotsDeck (BowshotsPlayer::kDeckStop);
            render (e, 1.0, L, R);
            check (bowNotesNow (e).empty() && e.getBowshotsPosition() < 0.0f, "Stop ends it, and lets go of the chord Hold kept");
            e.setBowshotsDeck (BowshotsPlayer::kDeckPlay);
            render (e, 0.05, L, R);
            check (bowNotesNow (e) == expectedAt (p.bowshots, 0, -1, 0.0), "after Stop, Play starts again from the first chord, in the last chord played (C)");

            // a key pressed while paused always plays (the synth is never left paused and silent)
            e.setBowshotsDeck (BowshotsPlayer::kDeckPause);
            render (e, 0.2, L, R);
            check (bowNotesNow (e).empty(), "paused again: silent");
            e.noteOn (3, 53, 0.9f);
            render (e, 0.1, L, R);
            check (bowNotesNow (e) == expectedAt (p.bowshots, 5, -1, 0.0), "a key pressed while paused plays at once (F3: the phrase from its first chord, in F)");
        }
        {   // f) following the song: a key pressed at beat 5 joins bar 2's chord at once
            const auto p = bowPreset();
            const auto eHeld = std::make_unique<PelimanniEngine>();
            PelimanniEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (120.0, 5.0, true);
            std::vector<float> L0, R0;
            render (e, 0.05, L0, R0);
            check (bowNotesNow (e).empty(), "the song playing does not start Bowshots by itself");
            e.setTransport (120.0, 5.0, true);
            e.noteOn (1, 48, 0.9f);
            std::vector<float> L, R;
            render (e, 0.05, L, R);
            check (bowNotesNow (e) == expectedAt (p.bowshots, 0, -1, 5.0) && std::abs (e.getBowshotsPosition() - 5.1f) < 0.05f,
                   "with the song at beat 5, a key joins the chord under way (bar 2) at once, in time");
        }
        for (int way = 0; way < 3; ++way)
        {   // f2) Stop in the host stops the phrase, however it was started, and it stays stopped (asked for on 28 Dec 2026)
            auto p = bowPreset(); p.bowshots.hold = way == 1;
            const char* how[] { "a held key", "a chord kept by Hold", "Play" };
            const auto eHeld = std::make_unique<PelimanniEngine>();
            PelimanniEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (120.0, 5.0, true);
            std::vector<float> L, R;
            if (way == 2) e.setBowshotsDeck (BowshotsPlayer::kDeckPlay); else e.noteOn (1, 48, 0.9f);
            render (e, 0.05, L, R); if (way == 1) e.noteOff (1);
            render (e, 0.05, L, R); const bool before = ! bowNotesNow (e).empty();
            e.setTransport (120.0, 5.2, false);
            render (e, 0.05, L, R); bool silent = bowNotesNow (e).empty();
            for (int i = 0; i < 40; ++i) { render (e, 0.1, L, R); silent &= bowNotesNow (e).empty() && e.getBowshotsPosition() < 0.0f; }
            e.setTransport (120.0, 0.0, true); render (e, 0.1, L, R); silent &= bowNotesNow (e).empty();
            check (before && silent, std::string ("Stop in the host ends a phrase started by ") + how[way] + ", and it does not go on by itself");
            e.noteOff (1); e.setTransport (120.0, 0.0, false); e.noteOn (2, 50, 0.9f); render (e, 0.1, L, R);
            const bool again = ! bowNotesNow (e).empty(); e.stopBowshotsWithSong(); render (e, 0.1, L, R);
            check (again && bowNotesNow (e).empty(), "a new key plays again, and Stop with the song at rest ends that too");
        }
        {   // g) Play / Stop try the phrase out with no key, Bowshots on
            const auto p = bowPreset();
            const auto eHeld = std::make_unique<PelimanniEngine>();
            PelimanniEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (120.0, 0.0, false);
            e.setBowshotsDeck (BowshotsPlayer::kDeckPlay);
            std::vector<float> L, R;
            render (e, 0.1, L, R);
            check (bowNotesNow (e) == expectedAt (p.bowshots, 9, -1, 0.0), "Play with no key held plays the phrase in A");
            e.setBowshotsDeck (BowshotsPlayer::kDeckStop);
            render (e, 0.1, L, R);
            check (bowNotesNow (e).empty(), "Stop ends it");
        }
        {   // i) Off: keys play the synth as usual, and Play / Pause / Stop still try the phrase out
            auto p = bowPreset(); p.bowshots.on = 0;
            const auto eHeld = std::make_unique<PelimanniEngine>();
            PelimanniEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (120.0, 0.0, false);
            std::vector<float> L, R;
            e.noteOn (1, 50, 0.9f);
            render (e, 0.2, L, R);
            check (e.getVoiceForKey (1) != nullptr && bowNotesNow (e).empty() && rms (L, 0.05, 0.2) > 1e-3,
                   "Off: a key plays its own note and no phrase");
            e.noteOff (1);
            render (e, 0.5, L, R);
            e.setBowshotsDeck (BowshotsPlayer::kDeckPlay);
            render (e, 0.1, L, R);
            check (bowNotesNow (e) == expectedAt (p.bowshots, 2, -1, 0.0), "Off: Play tries the phrase out, in the last key played (D)");
            e.noteOn (2, 60, 0.9f);
            render (e, 0.1, L, R);
            check (e.getVoiceForKey (2) != nullptr && ! bowNotesNow (e).empty(), "Off: keys keep playing the synth while the phrase is tried out");
            e.noteOff (2);
            e.setBowshotsDeck (BowshotsPlayer::kDeckPause);
            render (e, 0.3, L, R);
            check (bowNotesNow (e).empty() && e.getBowshotsPosition() >= 0.0f, "Off: Pause keeps the place");
            e.setBowshotsDeck (BowshotsPlayer::kDeckStop);
            render (e, 0.3, L, R);
            check (bowNotesNow (e).empty() && e.getBowshotsPosition() < 0.0f, "Off: Stop ends it");
        }
        {   // j) switching Bowshots off while a key is down: the key plays as a plain note; on again: it leads a phrase
            auto p = bowPreset();
            const auto eHeld = std::make_unique<PelimanniEngine>();
            PelimanniEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (120.0, 0.0, false);
            std::vector<float> L, R;
            e.noteOn (1, 48, 0.9f);
            render (e, 0.2, L, R);
            p.bowshots.on = 0; e.setParameters (p);
            render (e, 0.2, L, R);
            check (bowNotesNow (e).empty() && e.getVoiceForKey (1) != nullptr, "switching Off with a key down: the phrase stops and the key plays its own note");
            p.bowshots.on = 1; e.setParameters (p);
            render (e, 0.2, L, R);
            check (! bowNotesNow (e).empty() && e.isKeyAlive (1), "switching On with a key down: the key leads a phrase again");
            e.noteOff (1);
            render (e, 2.0, L, R);
            check (e.getNumActiveVoices() == 0 && ! e.isKeyAlive (1), "and letting go ends everything");
        }
        {   // h) MIDI export
            BowSettings s; s.on = 1; s.phrase = 1; s.flair = 1;
            const auto ev = bowNotes (s, 0, -1, 4);
            const auto file = bowMidiFile (ev, 120.0, "test");
            int noteOns = 0;
            for (size_t i = 0; i + 2 < file.size(); ++i) if (file[i] == 0x90) ++noteOns;
            check (file.size() > 22 && file[0] == 'M' && file[1] == 'T' && file[2] == 'h' && file[3] == 'd' && noteOns >= (int) ev.size(),
                   "Save as MIDI: a valid file with " + std::to_string (ev.size()) + " notes over 4 passes (Flair on)");
            const auto again = bowNotes (s, 0, -1, 4);
            bool same = again.size() == ev.size();
            for (size_t i = 0; same && i < ev.size(); ++i) same = again[i].note == ev[i].note && std::abs (again[i].at - ev[i].at) < 1e-9;
            check (same, "Flair is repeatable: the same seed plays the same notes");
        }

        // Listening examples (with the presets' FX).
        for (auto [preset, file, playing, bpm] : { std::tuple<const char*, const char*, bool, double> { "TEST Bowshots Melancholy", "/10_bowshots_melancholy_hold_C3.wav", false, 90.0 },
                                                    { "TEST Bowshots Dark Pulse", "/11_bowshots_dark_pulse_song_110bpm.wav", true, 110.0 } })
        {
            uint32_t order = 0;
            auto p = loadPreset (preset, &order);
            const auto eHeld = std::make_unique<PelimanniEngine>();
            PelimanniEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (bpm, 0.0, playing);
            std::vector<float> L, R;
            render (e, 0.05, L, R);
            e.noteOn (1, 48, 0.85f);
            e.setBowshotsDeck (BowshotsPlayer::kDeckPlay);
            render (e, 15.0, L, R);
            e.noteOff (1);
            p.bowshots.on = 0; e.setParameters (p);   // Hold off -> let it ring out
            render (e, 4.0, L, R);
            float peak = 0.0f;
            for (float v : L) peak = std::max (peak, std::abs (v));
            writeWav (outDir + file, L, R);
            check (peak > 0.05f && peak <= dbToGain (-0.1f) + 1e-6f, std::string (preset) + " renders (peak " + std::to_string (20 * std::log10 (peak)) + " dBFS)");
        }
    }

    if (section ("12b", "Bowshots library: every phrase, as written and with Flair"))
    {
        int perGenre[kBowGenres] = {}, perRole[kBowRoles] = {}, perMood[kBowMoods] = {};
        int bad = 0, lowest = 127, highest = 0, most = 0, overlapping = 0;
        long notes = 0;
        std::set<std::string> names;
        static BowNote pass[kBowMost];
        for (int i = 0; i < kNumBowPhrases; ++i)
        {
            const auto& info = kBowPhrases[i];
            ++perGenre[info.genre]; ++perRole[info.role]; ++perMood[info.mood];
            names.insert (info.name);
            notes += info.numNotes;
            for (int flair = 0; flair < 2; ++flair)
                for (long p = 0; p < (flair ? 4 : 1); ++p)
                {
                    BowSettings s; s.on = 1; s.phrase = i; s.flair = flair; s.seed = 7 + i;
                    const int n = buildBowPass (s, p, pass, kBowMost);
                    const double beats = bowPassBeats (s);
                    bool ok = n > 0 && n < kBowMost && beats >= 4.0;
                    for (int k = 0; k < n && ok; ++k)
                    {
                        ok = pass[k].at >= 0.0f && pass[k].at < beats + 0.5 && pass[k].len > 0.0f && pass[k].vel > 0.0f && pass[k].vel <= 1.0f;
                        for (int rootPc = 0; rootPc < 12; ++rootPc)
                        {
                            const int note = bowOnPiano (bowRootNote (info.role, rootPc) + bowSemis (pass[k].deg, info.scale, pass[k].alt));
                            lowest = std::min (lowest, note); highest = std::max (highest, note);
                        }
                        // a line is one note at a time (a legato overlap of a tick or two is fine)
                        if (info.role == kRoleLine && flair == 0 && k + 1 < n && pass[k].at + pass[k].len > pass[k + 1].at + 0.2f) ++overlapping;
                    }
                    most = std::max (most, n);
                    if (! ok) { ++bad; std::printf ("  !! phrase %d (%s), flair %d, pass %ld\n", i, info.name, flair, p); }
                }
        }
        std::printf ("  %d phrases, %ld notes as written; the busiest pass has %d notes; MIDI notes %d to %d over all keys\n", kNumBowPhrases, notes, most, lowest, highest);
        std::printf ("  by genre:");
        for (int g = 0; g < kBowGenres; ++g) std::printf (" %s %d", kBowGenreNames[g], perGenre[g]);
        std::printf ("\n  by role:");
        for (int r = 0; r < kBowRoles; ++r) std::printf (" %s %d", kBowRoleNames[r], perRole[r]);
        std::printf ("\n  by mood:");
        for (int m = 0; m < kBowMoods; ++m) std::printf (" %s %d", kBowMoodNames[m], perMood[m]);
        std::printf ("\n");
        check (perRole[kRolePlayers] >= 600 && (int) names.size() == kNumBowPhrases, "600 tunes in parts at least, every one with its own name");
        bool each = true; for (const int g : perGenre) each = each && g >= 25; check (each, "25 or more in each of the 24 styles");
        // The parts can be left out one by one, and together they are the tune.
        bool parted = true;
        for (int i = 8; i < kNumBowPhrases; ++i)
        {
            BowSettings s; s.on = 1; s.phrase = i; const int whole = buildBowPass (s, 0, pass, kBowMost); int sum = 0;
            for (int k = 0; k < 3; ++k) { BowSettings one = s; for (int j = 0; j < 3; ++j) one.parts[j] = j == k; const int n = buildBowPass (one, 0, pass, kBowMost); parted = parted && n > 0; for (int q = 0; q < n; ++q) parted = parted && (int) bowPartOf (pass[q].colour) == k; sum += n; }
            parted = parted && sum == whole && kBowPhrases[i].bars * 8 % kBowPhrases[i].meter == 0 && kBowPhrases[i].bpm >= 60;
        }
        check (parted, "melody, chords and bass play alone, and together they are the whole tune");
        check (bad == 0, "every phrase builds, as written and through four passes of Flair");
        check (lowest >= 21 && highest <= 108, "every note is on the piano in every key (A0 to C8)");
        check (overlapping == 0, "lines play one note at a time");
        check (std::string (kBowPhrases[0].name) == "Melancholy" && kBowPhrases[2].role == kRoleProgression && kBowPhrases[3].role == kRoleLine,
               "the four phrases of 0.3 keep their numbers (songs and presets store the number)");
    }

    //==========================================================================
    if (section ("12c", "Bowshots automation: few phrases have any, it moves what it says, and nothing where there is none"))
    {
        const auto phraseNamed = [] (const std::string& name) { for (int i = 0; i < kNumBowPhrases; ++i) if (name == kBowPhrases[i].name) return i; return -1; };
        const auto soundNamed = [] (const std::string& name) { for (const auto& b : factoryBank()) if (b.name == name) return presets::parametersFrom (b.text); return EngineParameters {}; };
        const auto play = [] (EngineParameters p, double seconds, std::vector<float>& L, std::vector<float>& R)
        {
            p.bowshots.on = 1;
            auto e = std::make_unique<PelimanniEngine>(); e->prepare (kSampleRate); e->setParameters (p, true); e->setTransport (120.0, 0.0, false);
            e->noteOn (1, 57, 0.78f); L.assign ((size_t) (seconds * kSampleRate) / 64 * 64, 0.0f); R = L;
            for (size_t at = 0; at < L.size(); at += 64) e->render (L.data() + at, R.data() + at, 64);
        };
        const auto power = [] (const std::vector<float>& x, double from, double to) { double s = 0.0; for (auto i = (size_t) (from * kSampleRate); i < (size_t) (to * kSampleRate); ++i) s += (double) x[i] * x[i]; return s + 1.0e-12; };
        const auto bright = [&] (const std::vector<float>& x, double from, double to) { double s = 0.0; for (auto i = (size_t) (from * kSampleRate) + 1; i < (size_t) (to * kSampleRate); ++i) s += std::pow ((double) x[i] - x[i - 1], 2.0); return 10.0 * std::log10 (s / power (x, from, to)); };

        // a) The phrases that have some: a handful, none of the first 1,200, and every lane of theirs moves something.
        {
            int count = 0; bool fine = true;
            for (const auto& a : kBowAutomation)
            {
                ++count; fine = fine && a.phrase >= 4 && a.phrase < kNumBowPhrases && a.lane[0].moves();
                for (const auto& l : a.lane) fine = fine && l.shape < (int) BowShape::count && l.over < (int) BowOver::count && std::abs (l.amount) <= 1.0f;
            }
            check (fine && count >= 1 && count <= kNumBowPhrases / 50, std::to_string (count) + " phrases have automation written into them");
        }

        std::vector<float> L, R, L2, R2;
        // b) Lanes that move nothing are a phrase without any, sample for sample; a phrase that has some is changed by it.
        {
            auto p = soundNamed ("Pavilion Pad"); p.bowshots.phrase = phraseNamed ("Hold the Chord");
            play (p, 3.0, L, R); p.bowshots.automation = 2; play (p, 3.0, L2, R2);
            const bool changed = L != L2;                       // (its own lane is heard; the swells of its notes are in both)
            p.bowshots.phrase = 1; play (p, 3.0, L, R); p.bowshots.automation = 1; play (p, 3.0, L2, R2);
            check (changed && L == L2 && R == R2, "as written it is heard, and switched off or with empty lanes not a sample is different from none");
        }
        // c) What it says: cutoff opens over the phrase, pan goes to and fro, volume falls over each note, and the one for the whole sound (the ensemble) gets there.
        {
            EngineParameters p; p.reeds.on = false; p.engineA.cutoffHz = 1500.0f; p.engineA.filterEnvOctaves = 0.0f;
            p.modulation.matrix = {}; p.bowshots.phrase = 0; p.bowshots.swell = 0.0f; p.bowshots.length = 1.0f; p.bowshots.automation = 2;
            const double pass = bowPassBeats (p.bowshots) * 0.5;
            const auto lane = [&] (BowMove to, BowShape shape, BowOver over, float amount) { p.bowshots.lane[0] = { (int) to, (int) shape, (int) over, amount }; play (p, pass, L, R); };
            p.bowshots.automation = 1; play (p, pass, L2, R2); p.bowshots.automation = 2;
            lane (BowMove::cutoff, BowShape::fall, BowOver::phrase, -0.8f);
            const double early = bright (L, 0.5, 2.0) - bright (L2, 0.5, 2.0), late = bright (L, pass - 0.6, pass - 0.1) - bright (L2, pass - 0.6, pass - 0.1);
            std::printf ("  cutoff 2.4 octaves under and up over the phrase: %.1f dB duller at its beginning, %.1f at its end\n", -early, -late);
            check (early < -4.0 && std::abs (late) < 2.0, "a cutoff that opens over the phrase starts dull and ends where the sound is");
            lane (BowMove::pan, BowShape::step, BowOver::bar, 0.8f);
            const auto side = [&] (double from) { return 10.0 * std::log10 (power (R, from + 0.4, from + 1.9) / power (L, from + 0.4, from + 1.9)); };
            std::printf ("  pan a bar to each side: %+.1f dB, then %+.1f dB\n", side (0.0), side (2.0));
            check (side (0.0) < -5.0 && side (2.0) > 5.0, "pan by step goes a bar to the left and a bar to the right");
            lane (BowMove::ensemble, BowShape::fall, BowOver::phrase, -1.0f);
            check (L != L2, "what is one for the whole sound is moved too");
        }
        // d) To and from the host: nothing is written where nothing moves; brightness and pressure go along as Mod X and Mod Y, cutoff where the sound lets Mod X move it.
        {
            BowSettings s; s.phrase = phraseNamed ("Forest Chorale"); s.on = 1; s.automation = 2; s.lane[0] = { (int) BowMove::pan, (int) BowShape::step, (int) BowOver::note, 0.6f };
            const auto notes = bowNotes (s, 9); bool left = false, right = false;
            for (auto& n : notes) { left = left || n.pan < -0.3f; right = right || n.pan > 0.3f; }
            const auto moves = [] (const std::vector<BowMidiMove>& all) { size_t n = 0; for (auto& m : all) n += m.expression ? 0 : 1; return n; };      // (not the swells of the notes)
            check (left && right && moves (bowCurves (s, 1, 1.5f)) == 0, "the notes of a phrase whose lane goes from side to side have their pan with them in the piano roll");
            s.phrase = phraseNamed ("Hold the Chord"); s.lane[0] = { (int) BowMove::cutoff, (int) BowShape::fall, (int) BowOver::phrase, -0.7f };
            const auto with = bowNotes (s, 9, -1, 1, 2.1f), without = bowNotes (s, 9, -1, 1, 0.0f);
            const auto curve = bowCurves (s, 1, 2.1f);
            const auto file = bowMidiFile (with, 120.0, "x", curve); int controllers = 0;
            for (size_t i = 0; i + 1 < file.size(); ++i) controllers += (file[i] & 0xF0) == 0xB0 && file[i + 1] == 74 ? 1 : 0;
            check (with.front().modX < -0.7f && with.back().modX > with.front().modX + 0.5f && without.front().modX == 0.0f && moves (bowCurves (s, 1, 0.0f)) == 0 && moves (curve) > 100 && controllers > 100,
                   "a cutoff goes along as Mod X, note by note in the piano roll and as a curve in the MIDI file");
        }
        // e) How a phrase in parts is played: a held note begins under its level and gives way at its end, a note on the same breath goes
        //    on from where the one before it was, and nothing is so far off the grid that it changes places. The older phrases have none.
        {
            bool joined = true, near = true, plain = true; int swells = 0, slurs = 0;
            std::vector<BowNote> pass ((size_t) kBowMost), written ((size_t) kBowMost);
            for (int i = 0; i < kNumBowPhrases; ++i)
            {
                BowSettings s; s.phrase = i; s.swing = 0;
                const int n = decodeBow (i, written.data(), kBowMost);
                for (int k = 0; k < n; ++k)
                {
                    const auto& t = written[(size_t) k].touch;
                    if (! bowInParts (kBowPhrases[i].role)) { plain = plain && t.late == 0 && t.tail == 0 && t.arm == 0 && t.pan == 0 && ! s.isPlayed(); continue; }
                    near = near && std::abs (t.late) <= 110; swells += t.arm != 0 ? 1 : 0;
                }
                if (! bowInParts (kBowPhrases[i].role)) continue;
                const int m = buildBowPass (s, 0, pass.data(), kBowMost);
                for (int k = 0; k < m; ++k)
                {
                    if (! pass[(size_t) k].slurs || pass[(size_t) k].touch.arm == 0) continue;
                    bool one = false;
                    for (int j = 0; j < m; ++j)
                        if (j != k && ((pass[(size_t) j].colour ^ pass[(size_t) k].colour) & kBowColour) == 0 && std::abs (pass[(size_t) j].at - (pass[(size_t) k].at + pass[(size_t) k].len - 1.0f / 12.0f)) < 0.05f)
                            one = one || pass[(size_t) j].touch.arm == 0 || (pass[(size_t) j].touch.arm >> 4) == (pass[(size_t) k].touch.arm & 15)
                                       || std::abs (32.0f * (pass[(size_t) j].vel - pass[(size_t) k].vel) - (float) (pass[(size_t) j].touch.arm >> 4) + (float) (pass[(size_t) k].touch.arm & 15)) < 6.0f;      // (or it goes on from the same loudness)
                    joined = joined && one; ++slurs;
                }
            }
            std::printf ("  %d notes swell, %d of them go on into the next on one breath\n", swells, slurs);
            check (plain && near && joined && swells > 600 && slurs > 250, "held notes swell and give way, slurred ones without a step between them, and no older phrase is touched");
            check (bowArmAt (0x93, 0.0f) == -9.0f && bowArmAt (0x93, 1.0f) == -3.0f && bowArmAt (0x93, 0.6f) == 0.0f && bowArmAt (0, 0.3f) == 0.0f, "an arm begins and ends where it says, and comes to its full level between");
            auto p = soundNamed ("Concert Bayan"); p.bowshots.phrase = phraseNamed ("Forest Chorale"); p.bowshots.swell = 0.0f;
            play (p, 2.0, L, R); p.bowshots.automation = 1; play (p, 2.0, L2, R2);
            const double begins = 10.0 * std::log10 (power (L, 0.1, 0.4) / power (L2, 0.1, 0.4)), full = 10.0 * std::log10 (power (L, 1.2, 1.7) / power (L2, 1.2, 1.7));
            std::printf ("  a held chord as it is played, against its notes alone: %+.1f dB at its beginning, %+.1f dB in the middle\n", begins, full);
            check (begins < -1.5 && std::abs (full) < 2.0, "and it is heard: a soft beginning, and the level of the note in the middle");
            BowSettings s; s.phrase = p.bowshots.phrase; bool drawn = false; for (const auto& m : bowCurves (s, 1, 0.0f)) drawn = drawn || (m.expression && m.value < 0.8f);
            check (drawn, "a MIDI file has the swells as expression");
            // The bellows as a lane, and the hands: both reach the reeds.
            p = soundNamed ("Piano Accordion"); p.bowshots.phrase = phraseNamed ("Long Way Home"); p.bowshots.swell = 0.0f; p.bowshots.automation = 2;
            play (p, 2.0, L, R); p.bowshots.lane[0] = { (int) BowMove::breath, (int) BowShape::fall, (int) BowOver::phrase, -1.0f }; play (p, 2.0, L2, R2);
            const double softer = 10.0 * std::log10 (power (L2, 0.4, 1.0) / power (L, 0.4, 1.0));
            std::printf ("  less bellows by a lane: %+.1f dB\n", softer);
            check (softer < -4.0, "a lane of bellows makes the reeds softer");
            p = soundNamed ("Blues Harp"); p.modulation.matrix = {}; p.reeds.hands = 0.0f; p.bowshots.phrase = phraseNamed ("Slide Rule"); p.bowshots.swell = 0.0f; p.bowshots.automation = 1;
            play (p, 2.0, L, R); p.bowshots.automation = 2; p.bowshots.lane[0] = { (int) BowMove::muteOpen, (int) BowShape::fall, (int) BowOver::phrase, 1.0f }; play (p, 2.0, L2, R2);
            const auto top = [] (const std::vector<float>& x)       // (2.5 kHz, a band an octave wide, four times over: the tone, not the air above it)
            {
                const double w = 2.0 * 3.14159265358979 * 2500.0 / kSampleRate, a = std::sin (w) * 0.35, g = a / (1.0 + a), b1 = -2.0 * std::cos (w) / (1.0 + a), b2 = (1.0 - a) / (1.0 + a);
                double e = 1.0e-12, z[4][4] {};
                for (size_t i = 0; i < (size_t) (1.5 * kSampleRate); ++i)
                {
                    double v = x[i];
                    for (auto& q : z) { const double y = g * (v - q[1]) - b1 * q[2] - b2 * q[3]; q[1] = q[0]; q[0] = v; q[3] = q[2]; q[2] = y; v = y; }
                    if (i > (size_t) (0.2 * kSampleRate)) e += v * v;
                }
                return 10.0 * std::log10 (e);
            };
            const double opens = top (L2) - top (L);
            std::printf ("  the hands opened by a lane: %+.1f dB more at the top\n", opens);
            check (opens > 3.0, "and a lane of the hands opens them");
        }
    }

    if (section ("13", "FX suite"))
    {
        auto renderWith = [] (const EngineParameters& p, std::vector<float>& L, std::vector<float>& R, const std::function<void (double)>& tick = {})
        {
            const auto eHeld = std::make_unique<PelimanniEngine>();
            PelimanniEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (120.0, 0.0, false);
            for (int n : { 48, 55, 60, 64 }) e.noteOn (n, n, 0.8f);
            render (e, 1.5, L, R, tick ? [&] (double t) { tick (t); e.setParameters (p); } : std::function<void (double)> {});
            for (int n : { 48, 55, 60, 64 }) e.noteOff (n);
            render (e, 2.0, L, R);
        };
        const auto dryP = solinaPreset();
        std::vector<float> dryL, dryR;
        renderWith (dryP, dryL, dryR);

        const std::pair<int, std::vector<std::pair<int, float>>> setups[] = {
            { fx::FxDistort, { { fx::DistMix, 1.0f }, { fx::DistDrive, 0.6f }, { fx::DistType, 7.0f } } },
            { fx::FxPhaser,  { { fx::PhMix, 1.0f } } },
            { fx::FxChorus,  { { fx::ChMix, 1.0f }, { fx::ChType, 5.0f } } },
            { fx::FxDelay,   { { fx::DlMix, 0.5f }, { fx::DlFeed, 0.6f } } },
            { fx::FxReverb,  { { fx::RvMix, 0.5f }, { fx::RvDecay, 4.0f } } },
            { fx::FxComp,    { { fx::CMix, 1.0f }, { fx::CPush, 12.0f } } },
            { fx::FxEq,      { { fx::E1G, 9.0f }, { fx::E1F, 1000.0f }, { fx::ELoCut, 200.0f } } },
        };
        for (auto& [effect, values] : setups)
        {
            auto p = dryP;
            for (auto [param, v] : values) p.fx.v[(size_t) param] = v;
            std::vector<float> L, R;
            renderWith (p, L, R);
            double diff = 0, ref = 0; bool finite = true; float peak = 0;
            for (size_t i = 0; i < L.size(); ++i) { diff += (L[i] - dryL[i]) * (L[i] - dryL[i]); ref += dryL[i] * dryL[i]; finite &= std::isfinite (L[i]) && std::isfinite (R[i]); peak = std::max (peak, std::abs (L[i])); }
            const double changeDb = 10.0 * std::log10 (diff / std::max (1e-12, ref));
            check (finite && peak <= dbToGain (-0.1f) + 1e-6f && changeDb > -30.0,
                   std::string (fx::kFxNames[effect]) + ": active (difference " + std::to_string (changeDb) + " dB re dry), finite, under the ceiling");
            if (effect == fx::FxDelay || effect == fx::FxReverb)
            {
                double tail = 0, dryTail = 0;
                for (size_t i = (size_t) (3.0 * kSampleRate); i < L.size(); ++i) { tail += L[i] * L[i]; dryTail += dryL[i] * dryL[i]; }
                check (tail > 10.0 * dryTail, std::string (fx::kFxNames[effect]) + " leaves a tail after the notes end");
            }
        }

        {   // Smoke, the chorus type of Pelimanni' own: it glows with the music, goes out after it, and takes over without a click
            auto p = dryP; p.fx.v[(size_t) fx::ChMix] = 0.8f; p.fx.v[(size_t) fx::ChType] = (float) fx::kSmoke; p.fx.v[(size_t) fx::ChNoise] = 0.0f;
            std::vector<float> L, R, L2, R2; renderWith (p, L, R);
            p.fx.v[(size_t) fx::ChNoise] = 1.0f; renderWith (p, L2, R2);
            const auto between = [&] (double from, double to) { double d = 0, s = 0; for (size_t i = (size_t) (from * kSampleRate); i < (size_t) (to * kSampleRate); ++i) { d += (L2[i] - L[i]) * (L2[i] - L[i]); s += L[i] * L[i]; } const double n = (to - from) * kSampleRate; return std::pair { 10.0 * std::log10 (d / n + 1e-15), 10.0 * std::log10 (s / n + 1e-15) }; };
            const auto playing = between (0.5, 1.4), over = between (3.2, 3.5);
            std::printf ("  the air of Smoke: %.1f dB under the music, and %.1f dB once it is over\n", playing.second - playing.first, over.first);
            check (playing.second - playing.first > 10.0 && playing.second - playing.first < 40.0 && over.first < playing.first - 12.0, "Smoke glows with the music and goes out after it");
            const auto e = std::make_unique<PelimanniEngine>(); e->prepare (kSampleRate); p.fx.v[(size_t) fx::ChGate] = 1.0f; e->setParameters (p, true); L2.clear(); R2.clear(); render (*e, 0.5, L2, R2);
            float most = 0.0f; for (float x : L2) most = std::max (most, std::abs (x));
            check (most < 1.0e-6f, "and nothing is heard of it before the first note");
            int kind = 0; p.fx.v[(size_t) fx::ChNoise] = 0.0f;
            renderWith (p, L, R, [&] (double t) { const int k = (int) (t / 0.2); if (k != kind) { kind = k; p.fx.v[(size_t) fx::ChType] = k % 2 ? 0.0f : (float) fx::kSmoke; } });
            float step = 0.0f, dryStep = 0.0f; for (size_t i = 1; i < (size_t) (1.5 * kSampleRate); ++i) { step = std::max (step, std::abs (L[i] - L[i - 1])); dryStep = std::max (dryStep, std::abs (dryL[i] - dryL[i - 1])); }
            check (step < 1.6f * dryStep, "changing to it and back while playing: no clicks (max step " + std::to_string (step) + ", dry " + std::to_string (dryStep) + ")");
        }

        {   // reordering while playing does not click; the FX Chain preset renders
            auto p = loadPreset ("TEST FX Chain");
            std::vector<float> L, R;
            int flips = 0;
            renderWith (p, L, R, [&] (double t)
            {
                const int k = (int) (t / 0.25);
                if (k != flips) { flips = k; fx::FxOrder o = fx::unpackOrder (p.fx.order); std::rotate (o.begin(), o.begin() + 1, o.end()); p.fx.order = fx::packOrder (o); }
            });
            float maxStep = 0.0f, peak = 0.0f;
            for (size_t i = 1; i < L.size(); ++i) { maxStep = std::max (maxStep, std::abs (L[i] - L[i - 1])); peak = std::max (peak, std::abs (L[i])); }
            check (maxStep < 0.2f, "changing the effect order " + std::to_string (flips) + " times while playing: no clicks (max step " + std::to_string (maxStep) + ")");

            std::vector<float> L2, R2;
            renderWith (loadPreset ("TEST FX Chain"), L2, R2);
            writeWav (outDir + "/12_fx_chain.wav", L2, R2);
        }
    }

    //==========================================================================
    if (section ("14", "Mod matrix: LFO 1 -> pitch"))
    {
        auto p = measurementPreset();
        p.lfo[0].shape = LfoShape::sine; p.lfo[0].rateHz = 2.0f; p.lfo[0].sync = false;
        p.modulation.matrix[0] = { ModSource::lfo1, ModDest::pitch, 0.05f };   // 0.05 x 24 st = +/-1.2 st
        const auto eHeld = std::make_unique<PelimanniEngine>();
        PelimanniEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true);
        e.noteOn (1, 60, 1.0f);
        std::vector<float> L, R;
        double lo = 1e9, hi = -1e9;
        render (e, 2.0, L, R, [&] (double t)
        {
            auto* v = e.getVoiceForKey (1);
            if (t < 0.2 || v == nullptr || v->getDebugFrequency() <= 0.0f) return;
            const double c = centsBetween (v->getDebugFrequency(), 261.6256);
            lo = std::min (lo, c); hi = std::max (hi, c);
        });
        check (hi - lo > 220.0 && hi - lo < 260.0, "pitch sweeps " + std::to_string (hi - lo) + " cents peak to peak (expected 240)");
    }

    //==========================================================================
    if (section ("15", "CPU: 16 voices + 16 keys of an accordion + granular + gate + all 7 effects"))
    {
        auto p = loadPreset ("TEST FX Chain");
        p.reeds.on = true; p.reeds.choice = idPianoAccordion; p.layers.granularMix = 0.3f;
        p.gate.on = true;
        p.fx.v[(size_t) fx::PhMix] = 0.3f; p.fx.v[(size_t) fx::RvMix] = 0.3f;
        const auto eHeld = std::make_unique<PelimanniEngine>();
        PelimanniEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true);
        for (int i = 0; i < 16; ++i) e.noteOn (i + 1, 40 + i * 2, 0.8f);
        std::vector<float> L (512), R (512);
        const int blocks = (int) (20.0 * kSampleRate / 512);
        // (GitHub's machines are shared: another program can only make it slower, so a run over the limit gets two more goes and the least counts)
        double load = 1e9;
        for (int go = 0; go < 3 && load >= 20.0; ++go)
        {
            const auto t0 = std::chrono::steady_clock::now();
            for (int b = 0; b < blocks; ++b) e.render (L.data(), R.data(), 512);
            const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
            load = std::min (load, 100.0 * secs / 20.0);
            std::printf ("  20 s of audio rendered in %.3f s -> %.2f%% of one core\n", secs, 100.0 * secs / 20.0);
        }
        check (load < 20.0, "everything on, 16 voices: under 20% of one core on this machine");
    }

    //==========================================================================
    if (section ("6b", "Safety net: a sample that is not a number"))
    {
        const auto eHeld = std::make_unique<PelimanniEngine>();
        PelimanniEngine& e = *eHeld;
        e.prepare (kSampleRate);
        auto p = solinaPreset();
        e.setParameters (p, true);
        e.noteOn (1, 60, 0.8f);
        std::vector<float> L, R;
        render (e, 0.5, L, R);
        check (e.getRecoveryCount() == 0, "a healthy run never trips the safety net");
        e.injectFaultForTest();   // one bad sample into the voice bus: it would live on in the ensemble, the delays and the reverb
        render (e, 0.1, L, R);
        const int tripped = e.getRecoveryCount();
        bool finite = true;
        for (size_t i = 0; i < L.size(); ++i) finite &= std::isfinite (L[i]) && std::isfinite (R[i]);
        e.noteOn (2, 64, 0.8f);
        const size_t from = L.size();
        render (e, 0.5, L, R);
        for (size_t i = from; i < L.size(); ++i) finite &= std::isfinite (L[i]) && std::isfinite (R[i]);
        check (tripped > 0 && finite, "a not-a-number in the chain never reaches the output (the engine started clean " + std::to_string (tripped) + " time)");
        check (rms (L, (double) from / kSampleRate + 0.1, (double) L.size() / kSampleRate) > 1e-3 && e.getRecoveryCount() == tripped,
               "and the next note plays as usual: no reload needed");
    }

    //==========================================================================
    if (section ("16", "Every factory preset: one chord (Cm, 2.4 s and its tail); every " + std::to_string (std::max (1, (int) factoryBank().size() / 30))
                     + "th one the whole phrase (Cm Ab Eb Bb, 2 s each, 4 s of tail)"))
    {
        const auto& bank = factoryBank();
        const int every = std::max (1, (int) bank.size() / 30);
        std::filesystem::create_directories (outDir + "/presets");

        // The plugin reads the bank with JUCE's XML parser, which drops a preset with a bare
        // '&' or '<' in an attribute (0.3.1 lost two presets and garbled a menu heading).
        // Check each preset is clean XML text, has what the browser needs, and a name of its own.
        {
            int clean = 0;
            std::set<std::string> seen;
            for (const auto& bp : bank)
            {
                const std::string& text = bp.text;
                bool ok = ! bp.name.empty() && ! bp.category.empty() && seen.insert (bp.name).second;
                for (size_t i = text.find ('&'); ok && i != std::string::npos; i = text.find ('&', i + 1))
                {
                    const std::string rest = text.substr (i, 6);
                    ok = rest.rfind ("&amp;", 0) == 0 || rest.rfind ("&lt;", 0) == 0 || rest.rfind ("&gt;", 0) == 0
                      || rest.rfind ("&quot;", 0) == 0 || rest.rfind ("&apos;", 0) == 0 || rest.rfind ("&#", 0) == 0;
                }
                // Inside the opening tag, '<' may only start it.
                const size_t tagEnd = text.find ('>');
                if (ok && tagEnd != std::string::npos)
                    ok = text.substr (1, tagEnd - 1).find ('<') == std::string::npos;
                if (! ok) std::printf ("  !! %s is not clean XML, has no category, or its name is taken\n", bp.name.c_str());
                clean += ok ? 1 : 0;
            }
            check (clean == (int) bank.size(), "all " + std::to_string (bank.size()) + " factory presets are clean XML with a category and a name of their own");

        }

        const int chords[4][4] = { { 48, 51, 55, 60 }, { 44, 48, 51, 56 }, { 51, 55, 58, 63 }, { 46, 50, 53, 58 } };
        std::printf ("  %-28s %8s %8s %8s %9s %6s\n", "preset", "peak dB", "rms dB", "tail dB", "bright Hz", "corr");
        // The short check (one chord, clean and in level) for all the others, on every core.
        struct ShortCheck { bool finite = true; float peak = 0.0f; double rmsDb = -200.0; };
        std::vector<ShortCheck> shortChecks (bank.size());
        {
            std::atomic<size_t> next { 0 };
            std::vector<std::thread> pool;
            for (unsigned t = 0; t < std::max (1u, std::thread::hardware_concurrency()); ++t)
                pool.emplace_back ([&]
                {
                    for (size_t index = next++; index < bank.size(); index = next++)
                    {
                        if (index % (size_t) every == 0) continue;
                        auto p = presets::parametersFrom (bank[index].text);
                        p.bowshots.on = 0;
                        auto engine = std::make_unique<PelimanniEngine>();
                        auto& e = *engine;
                        e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (120.0, 0.0, true);
                        std::vector<float> L, R;
                        for (int n = 0; n < 4; ++n) e.noteOn ((NoteKey) (1 + n), chords[0][n], 0.6f + 0.08f * (float) n);
                        render (e, 2.4, L, R);
                        for (int n = 0; n < 4; ++n) e.noteOff ((NoteKey) (1 + n));
                        const size_t held = L.size();
                        render (e, 1.2, L, R);
                        ShortCheck sc; double best = 0.0;
                        for (size_t i = 0; i < L.size(); ++i)
                        {
                            sc.finite = sc.finite && std::isfinite (L[i]) && std::isfinite (R[i]);
                            sc.peak = std::max (sc.peak, std::max (std::abs (L[i]), std::abs (R[i])));
                        }
                        // Slow sounds are loudest late and plucks early: the loudest 0.4 s counts.
                        const size_t win = (size_t) (0.4 * kSampleRate);
                        for (size_t from = 0; from + win <= held; from += win / 2)
                        {
                            double sum = 0;
                            for (size_t i = from; i < from + win; ++i) sum += 0.5 * ((double) L[i] * L[i] + (double) R[i] * R[i]);
                            best = std::max (best, std::sqrt (sum / (double) win));
                        }
                        sc.rmsDb = 20 * std::log10 (std::max (1e-9, best));
                        shortChecks[index] = sc;
                    }
                });
            for (auto& t : pool) t.join();
        }
        int inLevel = 0, shortOnes = 0;
        for (size_t index = 0; index < bank.size(); ++index)
        {
            const auto& name = bank[index].name;
            auto p = presets::parametersFrom (bank[index].text);
            p.bowshots.on = 0;   // the sound itself, not a phrase
            if (index % (size_t) every != 0)
            {
                const auto& sc = shortChecks[index];
                const bool ok = sc.finite && sc.peak <= dbToGain (-0.1f) + 1e-6f && sc.rmsDb > -40.0 && sc.rmsDb < -8.0;   // the slowest swells are still on their way up
                if (! ok) std::printf ("  !! %s: peak %.1f dB, loudest 0.4 s %.1f dB\n", name.c_str(), 20 * std::log10 (std::max (1e-9f, sc.peak)), sc.rmsDb);
                inLevel += ok ? 1 : 0;
                ++shortOnes;
                continue;
            }
            const auto eHeld = std::make_unique<PelimanniEngine>();
            PelimanniEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (120.0, 0.0, true);
            std::vector<float> L, R;
            NoteKey key = 1;
            for (int c = 0; c < 4; ++c)
            {
                for (int n = 0; n < 4; ++n) e.noteOn (key + n, chords[c][n], 0.6f + 0.08f * (float) n);
                render (e, 2.0, L, R);
                for (int n = 0; n < 4; ++n) e.noteOff (key + n);
                key += 4;
            }
            const size_t tailFrom = L.size();
            render (e, 4.0, L, R);

            bool finite = true; float peak = 0.0f;
            double sum = 0, diff = 0, lr = 0, ll = 0, rr = 0, tail = 0;
            const size_t a = (size_t) (0.5 * kSampleRate), b = tailFrom;
            for (size_t i = 0; i < L.size(); ++i)
            {
                finite &= std::isfinite (L[i]) && std::isfinite (R[i]);
                peak = std::max (peak, std::max (std::abs (L[i]), std::abs (R[i])));
                if (i >= a && i < b)
                {
                    sum += 0.5 * ((double) L[i] * L[i] + (double) R[i] * R[i]);
                    const double d = (double) L[i] - L[i - 1];
                    diff += d * d;
                    lr += (double) L[i] * R[i]; ll += (double) L[i] * L[i]; rr += (double) R[i] * R[i];
                }
                if (i >= L.size() - (size_t) kSampleRate) tail += 0.5 * ((double) L[i] * L[i] + (double) R[i] * R[i]);
            }
            // Plucks fade within a chord, so the level is the louder of: the whole held part, or the first 0.4 s of each chord.
            double onsets = 0;
            for (int c = 0; c < 4; ++c)
                for (size_t i = (size_t) (c * 2.0 * kSampleRate); i < (size_t) ((c * 2.0 + 0.4) * kSampleRate); ++i)
                    onsets += 0.5 * ((double) L[i] * L[i] + (double) R[i] * R[i]);
            const double level = std::max (std::sqrt (sum / (double) (b - a)), std::sqrt (onsets / (4 * 0.4 * kSampleRate)));
            const double tailRms = std::sqrt (tail / kSampleRate);
            const double bright = kSampleRate / (2.0 * 3.14159265) * std::sqrt (diff / std::max (1e-12, ll));
            const double corr = lr / std::sqrt (std::max (1e-12, ll * rr));
            const double peakDb = 20 * std::log10 (std::max (1e-9f, peak)), rmsDb = 20 * std::log10 (std::max (1e-9, level));
            std::printf ("  %-28s %8.1f %8.1f %8.1f %9.0f %6.2f\n", name.c_str(), peakDb, rmsDb, 20 * std::log10 (std::max (1e-9, tailRms)), bright, corr);
            writeWav (outDir + "/presets/" + name + ".wav", L, R);
            // (a swell longer than its chord is still on its way up when the chord ends, and players with all of their range between soft and loud leave room for the loudest;
            //  players draw their chances anew on every kind of machine: a muted bass trombone measures -28.1 dB on Windows, -29.3 on Linux and -30.2 on a Mac)
            const double least = p.engineA.ampAttack > 2.0f ? -40.0 : p.reeds.on ? -32.0 : -30.0;
            check (finite && peak <= dbToGain (-0.1f) + 1e-6f && rmsDb > least && rmsDb < -9.0,
                   name + ": clean and in level (peak " + std::to_string ((int) std::lround (peakDb)) + " dB, rms " + std::to_string ((int) std::lround (rmsDb)) + " dB)");
        }
        check (inLevel == shortOnes, "the other " + std::to_string (shortOnes) + " presets: one chord each, clean and in level");
    }

    if (section ("17", "Chords stay clean: intermodulation in the stages every note passes through"))
    {
        // Two tones (300 Hz + 400 Hz, 0.7 peak together: a loud chord on the string bus)
        // through the ensemble and the tape stage. A bent curve here mixes the notes into
        // sum and difference tones (100, 200, 500, 700 Hz): the growl heard on chords with
        // the filter low, where no bright harmonics cover it.
        const int n = 1 << 16, warm = 24000;
        auto measure = [&] (bool ensembleOn, bool tapeOn)
        {
            Ensemble ens; ens.prepare ((float) kSampleRate);
            EnsembleParams ep; ep.mix = 0.7f; ens.setParameters (ep, true);
            TapeSaturation tape; tape.prepare ((float) kSampleRate); tape.setDrive (2.5f, true);
            std::vector<float> L ((size_t) (n + warm)), R ((size_t) (n + warm));
            for (size_t i = 0; i < L.size(); ++i)
                L[i] = R[i] = 0.35f * (float) (std::sin (kTwoPi * 300.0 * (double) i / kSampleRate) + std::sin (kTwoPi * 400.0 * (double) i / kSampleRate));
            for (int pos = 0; pos < (int) L.size(); pos += kControlBlock)
            {
                const int m = std::min (kControlBlock, (int) L.size() - pos);
                if (ensembleOn) ens.process (L.data() + pos, R.data() + pos, m);
                if (tapeOn) tape.process (L.data() + pos, R.data() + pos, m);
            }
            auto band = [&] (double centre)   // Hann-windowed power within +/-25 Hz
            {
                double sum = 0;
                for (double f = centre - 25; f <= centre + 25; f += 1.0)
                {
                    double re = 0, im = 0;
                    for (int i = 0; i < n; ++i)
                    {
                        const double w = 0.5 - 0.5 * std::cos (kTwoPi * i / (n - 1)), ph = kTwoPi * f * i / kSampleRate;
                        re += L[(size_t) (warm + i)] * w * std::cos (ph); im += L[(size_t) (warm + i)] * w * std::sin (ph);
                    }
                    sum += re * re + im * im;
                }
                return sum;
            };
            const double tones = band (300) + band (400), products = band (100) + band (200) + band (500) + band (700);
            return 10 * std::log10 (products / tones);
        };
        const double ensImd = measure (true, false), tapeImd = measure (false, true), bothImd = measure (true, true);
        std::printf ("  intermodulation: ensemble %.1f dB, tape (2.5 dB drive) %.1f dB, both %.1f dB\n", ensImd, tapeImd, bothImd);
        check (ensImd < -50.0 && tapeImd < -50.0 && bothImd < -45.0,
               "a loud chord stays clean through the ensemble and the tape stage (0.3.1: about -30 dB)");
    }

    //==========================================================================
    if (section ("18", "Envelope bends: a bend changes the shape of a segment, never its time"))
    {
        const float A = 0.2f, D = 0.3f, S = 0.5f, Rl = 0.4f;
        for (float c : { -1.0f, -0.5f, 0.0f, 0.5f, 1.0f })
        {
            AdsrEnvelope env;
            env.prepare ((float) kSampleRate);
            env.setParameters (A, D, S, Rl, c, c, c);
            env.noteOn();
            const int offAt = (int) kSampleRate;                       // the key goes up after 1 s
            double attackEnd = -1, decayEnd = -1, releaseEnd = -1, worst = 0.0;
            float halfAttack = 0, quarterRelease = 0, prev = 0;
            bool oneWay = true;
            for (int i = 0; i < (int) (2.0 * kSampleRate); ++i)
            {
                if (i == offAt) env.noteOff();
                const auto before = env.getStage();
                const float v = env.process();
                const double t = (double) (i + 1) / kSampleRate;
                if (attackEnd < 0 && env.getStage() == AdsrEnvelope::Stage::decay)   attackEnd = t;
                if (decayEnd < 0 && env.getStage() == AdsrEnvelope::Stage::sustain)  decayEnd = t;
                if (releaseEnd < 0 && i >= offAt && ! env.isActive())                releaseEnd = t - 1.0;
                if (i == (int) (0.5 * A * kSampleRate))                              halfAttack = v;
                if (i == offAt + (int) (0.25 * Rl * kSampleRate))                    quarterRelease = v / S;
                if (before == AdsrEnvelope::Stage::attack && v < prev - 1.0e-6f)     oneWay = false;
                if ((before == AdsrEnvelope::Stage::decay || before == AdsrEnvelope::Stage::release) && v > prev + 1.0e-6f) oneWay = false;
                prev = v;

                // The window draws attackShape() / fallShape(): the engine must play the same curve.
                float drawn = v;
                if (t <= A)                              drawn = AdsrEnvelope::attackShape ((float) (t / A), c);
                else if (t <= A + D)                     drawn = S + (1.0f - S) * AdsrEnvelope::fallShape ((float) ((t - A) / D), AdsrEnvelope::kDecaySharpness, c);
                else if (t > 1.0 && t <= 1.0 + Rl)       drawn = S * AdsrEnvelope::fallShape ((float) ((t - 1.0) / Rl), AdsrEnvelope::kReleaseSharpness, c);
                worst = std::max (worst, (double) std::abs (drawn - v));
            }
            std::printf ("  bend %+.1f: attack %.1f ms, decay %.1f ms, release over after %.1f ms; half-way up %.2f, a quarter into the release %.2f; off the drawn curve by %.4f at most\n",
                         (double) c, attackEnd * 1000, (decayEnd - attackEnd) * 1000, releaseEnd * 1000, (double) halfAttack, (double) quarterRelease, worst);
            const std::string tag = "bend " + std::to_string ((int) std::lround (c * 100)) + " %: ";
            check (std::abs (attackEnd - A) < 0.003 && std::abs (decayEnd - attackEnd - D) < 0.006,
                   tag + "attack and decay take their set time (200 ms, 300 ms)");
            // A release bent early is under -100 dB (and switched off) before its time is up; it is never late.
            check (releaseEnd > 0 && releaseEnd <= Rl + 0.004 && (c > 0.0f || releaseEnd > Rl * 0.97),
                   tag + "release is over on time (400 ms)");
            check (oneWay && worst < 0.01, tag + "moves one way only and follows the curve the window draws");
            if (c == 1.0f)  check (halfAttack > 0.9f && quarterRelease < 0.08f, "bend +100 %: moves early (snappy attack, plucked release)");
            if (c == 0.0f)  check (halfAttack > 0.6f && halfAttack < 0.75f && quarterRelease > 0.12f && quarterRelease < 0.25f, "no bend: the analog shape of 0.3.9");
            if (c == -1.0f) check (halfAttack < 0.15f && quarterRelease > 0.9f, "bend -100 %: waits, then moves late (a swell, a level that holds and drops)");
        }

        // Long segments at a high sample rate: a step of the level is smaller there than a
        // float can hold, so an envelope that steps its level stands still. Every segment
        // must still end on time (8 s each, 192 kHz, every bend).
        {
            bool onTime = true;
            double worstMs = 0.0;
            for (float c : { -1.0f, -0.3f, 0.0f, 0.3f, 1.0f })
            {
                const double sr = 192000.0;
                AdsrEnvelope env;
                env.prepare ((float) sr);
                env.setParameters (8.0f, 8.0f, 0.6f, 8.0f, c, c, c);
                env.noteOn();
                double attackEnd = -1, decayEnd = -1, releaseEnd = -1;
                const int offAt = (int) (17.0 * sr);
                for (int i = 0; i < (int) (26.0 * sr); ++i)
                {
                    if (i == offAt) env.noteOff();
                    env.process();
                    const double t = (double) (i + 1) / sr;
                    if (attackEnd < 0 && env.getStage() == AdsrEnvelope::Stage::decay)  attackEnd = t;
                    if (decayEnd < 0 && env.getStage() == AdsrEnvelope::Stage::sustain) decayEnd = t;
                    if (releaseEnd < 0 && i >= offAt && ! env.isActive())               releaseEnd = t - 17.0;
                }
                const bool ok = std::abs (attackEnd - 8.0) < 0.02 && std::abs (decayEnd - 16.0) < 0.02 && releaseEnd > 0 && releaseEnd < 8.02 && (c > 0.0f || releaseEnd > 7.7);
                if (! ok) std::printf ("  !! bend %+.1f: attack ends at %.3f s, decay at %.3f s, release after %.3f s\n", (double) c, attackEnd, decayEnd, releaseEnd);
                onTime = onTime && ok;
                worstMs = std::max ({ worstMs, std::abs (attackEnd - 8.0) * 1000, std::abs (decayEnd - 16.0) * 1000 });
            }
            check (onTime, "8-second segments at 192 kHz end on time with every bend (attack and decay within " + std::to_string (worstMs) + " ms): no note can hang");
        }

        // The bend reaches the sound: the same 600 ms attack, bent early and late.
        auto early = [&] (float curve)
        {
            auto p = measurementPreset();
            p.engineA.ampAttack = 0.6f; p.engineA.ampCurveA = curve; p.engineA.cutoffHz = 2000.0f;
            const auto eHeld = std::make_unique<PelimanniEngine>();
            PelimanniEngine& e = *eHeld;
            e.prepare (kSampleRate);
            e.setParameters (p, true);
            e.noteOn (1, 57, 0.9f);
            std::vector<float> L, R;
            render (e, 1.2, L, R);
            return 20.0 * std::log10 (std::max (1e-9, rms (L, 0.10, 0.20)) / std::max (1e-9, rms (L, 0.9, 1.1)));
        };
        const double snappy = early (1.0f), plain = early (0.0f), swell = early (-1.0f);
        std::printf ("  a note 100-200 ms into a 600 ms attack, against its full level: bend +100 %% %.1f dB, none %.1f dB, -100 %% %.1f dB\n", snappy, plain, swell);
        check (snappy > -3.0 && plain < snappy - 3.0 && swell < plain - 10.0, "the amp envelope's bend is heard in the note");
    }

    //==========================================================================
    if (section ("1c", "The waves of the synth: all as loud as a saw, none of them folds back at the top of the keyboard, and a bellows without an end"))
    {
        bool level = true, clean = true;
        for (int w = 0; w < (int) SynthWave::count; ++w)
            for (const float hz : { 55.0f, 440.0f, 3520.0f, 7040.0f })
            {
                PolyBlepSaw o; o.setPhase (0.3f); o.setIncrement (hz / 48000.0f); o.setWave (w);
                double all = 0.0, mean = 0.0; for (int i = 0; i < 48000; ++i) { const double y = o.process(); all += y * y; mean += y; clean = clean && std::isfinite (y) && std::abs (y) < 1.8; }
                const double dB = 20.0 * std::log10 (std::sqrt (all / 48000.0) / 0.57735); level = level && std::abs (dB) < (hz > 4000.0f ? 3.5 : 1.6); clean = clean && std::abs (mean / 48000.0) < 0.01;
            }
        check (level, "every wave within 1.6 dB of a saw"); check (clean, "no wave leans to one side or leaves its range");
        // Notes that overlap for a minute: an arm has to turn its bellows now and then, which is heard as a short gap in the pressure.
        int turns[2] {}; float least = 9.0f, most = 0.0f;
        for (const int way : { (int) BellowsWay::turning, (int) BellowsWay::endless })
        {
            ReedParams r; r.on = true; r.choice = idBayan; r.reg = 6; r.way = way; auto band = std::make_unique<ReedBand>(); band->prepare (48000.0); band->setParameters (r);
            NoteExpression e; float before = 0.0f; int since = 0;
            for (int at = 0, i = 0; at < 48000 * 60; at += 16, ++i)
            {
                if (at % 62400 == 0) { band->noteOn (at / 62400 + 1, 48 + 2 * (at / 62400 % 6), 0.6f, e); if (at >= 124800) band->noteOff (at / 62400 - 1); }
                float l[16] {}, q[16] {}; band->render (l, q, 16); const float now = band->getPressure();
                if (i % 60 == 0) { if (now < 0.8f * before && since > 10) { ++turns[way == 0 ? 0 : 1]; since = 0; } before = now; ++since; }      // (every 20 ms)
                if (way != 0 && at > 96000) { least = std::min (least, now); most = std::max (most, now); }
            }
        }
        std::printf ("  a minute of notes: %d turns, and %d without an end (its pressure %.2f to %.2f)\n", turns[0], turns[1], least, most);
        check (turns[0] > 2 && turns[1] == 0 && most > 1.2f * least, "an endless bellows breathes and never turns");
    }

    if (section ("19", "What every instance does all the time, and the engine as the plugin runs it"))
    {
        auto sameBits = [] (const std::vector<float>& a, const std::vector<float>& b)
        {
            long different = a.size() == b.size() ? 0 : 1;
            for (size_t i = 0; i < std::min (a.size(), b.size()); ++i) if (std::memcmp (&a[i], &b[i], sizeof (float)) != 0) ++different;
            return different;
        };

        // ---- The limiter keeps the least gain of its look-ahead from sample to sample. The plain way reads the whole
        //      window through for every sample (as it did up to 0.8.0): both must give the same samples, bit for bit.
        {
            struct Plain
            {
                std::vector<float> delayL, delayR, history;
                size_t pos = 0;
                float  gain = 1.0f, attack = 0.0f, release = 0.0f;
                void prepare (float sr)
                {
                    const int ahead = std::max (1, (int) std::lround (0.0015f * sr));
                    delayL.assign ((size_t) ahead + 1, 0.0f); delayR = delayL; history.assign ((size_t) ahead + 1, 1.0f);
                    attack = std::exp (-4.6f / (float) ahead); release = std::exp (-1.0f / (0.150f * sr));
                    pos = 0; gain = 1.0f;
                }
                void process (float* l, float* r, int n, float ceilingDb)
                {
                    const float  ceiling = dbToGain (ceilingDb);
                    const size_t len = delayL.size();
                    for (int i = 0; i < n; ++i)
                    {
                        const float peak = std::max (std::abs (l[i]), std::abs (r[i])), required = peak > ceiling ? ceiling / peak : 1.0f;
                        history[pos] = required; delayL[pos] = l[i]; delayR[pos] = r[i];
                        float target = 1.0f;
                        for (float h : history) target = std::min (target, h);
                        const float coef = target < gain ? attack : release;
                        gain = target + coef * (gain - target);
                        const size_t read = (pos + 1) % len;
                        l[i] = clampf (delayL[read] * gain, -ceiling, ceiling);
                        r[i] = clampf (delayR[read] * gain, -ceiling, ceiling);
                        pos = read;
                    }
                }
            };
            constexpr int kKinds = 8;
            const long total = (long) (6.0 * kSampleRate);
            long different = 0;
            double plainSeconds = 1.0e9, nowSeconds = 1.0e9;
            Random dice (33);
            for (const float sr : { 48000.0f, 44100.0f, 96000.0f })
                for (int kind = 0; kind < kKinds; ++kind)
                {
                    std::vector<float> l ((size_t) total), r ((size_t) total);
                    float phase = 0.0f;
                    for (long i = 0; i < total; ++i)
                    {
                        const double t = (double) i / (double) sr;
                        float level = 0.0f;
                        switch (kind)
                        {
                            case 0:  level = 0.3f; break;                                                // never over the ceiling
                            case 1:  level = 3.0f; break;                                                // always
                            case 2:  level = std::fmod (t, 1.0) < 0.5 ? 4.0f : 0.0f; break;                // bursts and silence
                            case 3:  level = 2.0f * (float) std::exp (-3.0 * std::fmod (t, 2.0)); break;  // falls through it
                            case 4:  level = 0.05f + 2.0f * (float) (std::fmod (t, 3.0) / 3.0); break;      // rises through it
                            case 5:  level = i % 97 == 0 ? 30.0f : 0.2f; break;                           // lone spikes
                            case 6:  level = 1.0f + 0.5f * dice.nextBipolar(); break;                     // around it
                            default: level = std::fmod (t, 2.0) < 1.0 ? 1.5f : 0.0f; break;
                        }
                        phase += 220.0f / sr; phase -= std::floor (phase);
                        l[(size_t) i] = level * (kind == 6 ? dice.nextBipolar() : std::sin (kTwoPi * phase));
                        r[(size_t) i] = level * (kind == 5 ? dice.nextBipolar() : std::sin (kTwoPi * phase * 1.5f + 0.3f));
                    }
                    if (kind == 7)      // (and what is no number at all, too large, too small, or nothing with a sign)
                    {
                        l[1000] = std::numeric_limits<float>::quiet_NaN(); r[2000] = std::numeric_limits<float>::infinity(); l[3000] = -std::numeric_limits<float>::infinity();
                        r[4000] = std::numeric_limits<float>::quiet_NaN(); l[5000] = 1.0e30f; r[6000] = 1.0e-30f; l[7000] = -0.0f;
                    }
                    const float ceilings[3] = { -0.1f, -6.0f, -0.5f };
                    for (int go = 0; go < 2; ++go)
                    {
                        SoftLimiter now;  now.prepare (sr);
                        Plain plain;      plain.prepare (sr);
                        auto a = l, b = r, c = l, d = r;
                        const auto t0 = std::chrono::steady_clock::now();
                        for (long at = 0; at + kControlBlock <= total; at += kControlBlock) plain.process (a.data() + at, b.data() + at, kControlBlock, ceilings[(at / 48000 / 2) % 3]);
                        const auto t1 = std::chrono::steady_clock::now();
                        for (long at = 0; at + kControlBlock <= total; at += kControlBlock) now.process (c.data() + at, d.data() + at, kControlBlock, ceilings[(at / 48000 / 2) % 3]);
                        const auto t2 = std::chrono::steady_clock::now();
                        if (go == 0)
                        {
                            different += sameBits (a, c) + sameBits (b, d);
                            // (and after a reset in the middle of its work)
                            now.reset(); plain.prepare (sr);
                            auto e = l, f = r, g = l, h = r;
                            plain.process (e.data(), f.data(), 4000, -0.1f); now.process (g.data(), h.data(), 4000, -0.1f);
                            different += sameBits (e, g) + sameBits (f, h);
                        }
                        if (sr == 48000.0f && kind < 2) { plainSeconds = std::min (plainSeconds, std::chrono::duration<double> (t1 - t0).count()); nowSeconds = std::min (nowSeconds, std::chrono::duration<double> (t2 - t1).count()); }
                    }
                }
            std::printf ("  the limiter: %ld samples different from the plain way; 6 s cost %.2f ms the plain way and %.2f ms now\n", different, 1000.0 * plainSeconds, 1000.0 * nowSeconds);
            check (different == 0, "The limiter: the same samples as reading its whole look-ahead through for every sample (never, always and now and then over the ceiling, spikes, no numbers; three sample rates; after a reset)");
            check (nowSeconds < 0.5 * plainSeconds, "The limiter: less than half the work of the plain way");
        }

        // ---- The grains: the layer reads only as far as its last grain that is under way. None may ever be beyond that.
        {
            GranularLayer layer;
            layer.prepare ((float) kSampleRate, 0x51u);
            GranularParams gp;
            Random dice (35);
            bool reads = true;
            int  most = 0, runsDry = 0, comesBack = 0;
            float phase = 0.0f;
            double heard = 0.0;
            const int blocks = (int) (40.0 * kSampleRate / kControlBlock);
            for (int block = 0; block < blocks; ++block)
            {
                const double t = block * kControlBlock / kSampleRate;
                // settings on the move: short and long grains, few and so many that the pool is full; every eight seconds two without new grains
                if (block % 300 == 0) { gp.grainSeconds = 0.02f + 0.5f * dice.nextUnipolar(); gp.overlap = 1.0f + 40.0f * dice.nextUnipolar(); gp.pitchSemis = -12.0f + 24.0f * dice.nextUnipolar(); gp.positionSeconds = 0.1f + dice.nextUnipolar(); }
                const bool spawns = std::fmod (t, 8.0) < 6.0;
                if (t > 20.0 && t < 20.01) layer.reset();                                          // (in the middle of its work)
                float l[kControlBlock], r[kControlBlock], outL[kControlBlock] = {}, outR[kControlBlock] = {};
                for (int j = 0; j < kControlBlock; ++j) { phase += 330.0f / (float) kSampleRate; phase -= std::floor (phase); l[j] = r[j] = 0.4f * std::sin (kTwoPi * phase); }
                layer.setParameters (gp);
                layer.process (l, r, outL, outR, kControlBlock, spawns);
                reads = reads && layer.readsEveryGrain();
                const int underWay = layer.grainsUnderWay();
                most = std::max (most, underWay);
                if (! spawns && underWay == 0) ++runsDry;
                if (spawns && underWay > 0 && std::fmod (t, 8.0) < 0.5) ++comesBack;
                for (int j = 0; j < kControlBlock; ++j) heard += (double) outL[j] * outL[j] + (double) outR[j] * outR[j];
            }
            std::printf ("  the grains: at most %d of %d under way; %d blocks with none, %d blocks in which they came back\n", most, GranularLayer::kMaxGrains, runsDry, comesBack);

            // The table a grain fades in and out by: whatever its length, it reads no place beyond the table's end.
            // (At its last sample a grain can come out at the very end of the table through rounding, and reads the
            // place after that as well: so the table has two places behind its end, and some lengths do get there.)
            int furthest = 0;
            long atTheEnd = 0;
            for (int n = 64; n <= 400000; ++n)
            {
                const float whole = (float) n;
                float below = whole, above = whole;
                for (int step = 0; step < 3; ++step)
                {
                    for (const float len : { below, above, whole + 0.25f * (float) (step + 1) })
                    {
                        const int place = GranularLayer::lastTablePlace (len);
                        furthest = std::max (furthest, place);
                        if (place == GranularLayer::kWindowSize + 1) ++atTheEnd;
                    }
                    below = std::nextafter (below, 0.0f);
                    above = std::nextafter (above, 1.0e9f);
                }
            }
            std::printf ("  the fade table of the grains: the furthest place read is %d of %d, and %ld of the lengths tried read that far\n", furthest, GranularLayer::kTablePlaces, atTheEnd);
            check (furthest == GranularLayer::kWindowSize + 1 && furthest < GranularLayer::kTablePlaces && atTheEnd > 0, "The grains: no length of a grain reads beyond the end of the table it fades by");
            check (reads && most == GranularLayer::kMaxGrains && runsDry > 100 && comesBack > 100 && heard > 1.0, "The grains: none is ever under way beyond the place the layer reads to, with a full pool, none at all, a reset, and when they come back");
        }

        // ---- The engine as the plugin runs it: denormal numbers off (Tests/DenormalsOff.h). Every other test plays it
        //      with them on. What there is to hear must be the same, sample for sample, and nothing may go wrong when
        //      a tail has died away to exactly nothing.
        if (pelimanni::DenormalsOff::works)
        {
            struct Take { std::vector<float> l, r; int restarts = 0; };
            auto play = [] (const EngineParameters& patch, bool asThePlugin, double tail)
            {
                std::unique_ptr<pelimanni::DenormalsOff> off;
                if (asThePlugin) off = std::make_unique<pelimanni::DenormalsOff>();
                auto e = std::make_unique<PelimanniEngine>();
                e->prepare (kSampleRate);
                e->setParameters (patch, true);
                Take take;
                const int chord[] = { 48, 55, 60, 64, 72 };
                for (int k = 0; k < 5; ++k) e->noteOn ((NoteKey) (k + 1), chord[k], 0.5f + 0.1f * (float) k);
                render (*e, 1.5, take.l, take.r);
                for (int k = 0; k < 5; ++k) e->noteOff ((NoteKey) (k + 1));
                render (*e, tail, take.l, take.r);
                for (int k = 0; k < 3; ++k) e->noteOn ((NoteKey) (k + 11), chord[k] + 2, 0.7f);      // (and out of that silence)
                render (*e, 1.0, take.l, take.r);
                for (int k = 0; k < 3; ++k) e->noteOff ((NoteKey) (k + 11));
                render (*e, 2.0, take.l, take.r);
                take.restarts = e->getRecoveryCount();
                return take;
            };
            auto dry = measurementPreset();
            dry.engineA.ampRelease = 0.05f;
            struct Case { const char* name; EngineParameters patch; double tail; };
            const std::vector<Case> cases = { { "a dry synth", dry, 4.0 }, { "Solina Strings 77", loadPreset ("Solina Strings 77"), 8.0 }, { "Pizzicato Machine", loadPreset ("Pizzicato Machine"), 6.0 },
                                              { "Frozen Cathedral", loadPreset ("Frozen Cathedral"), 6.0 }, { "TEST FX Chain", loadPreset ("TEST FX Chain"), 6.0 } };
            bool same = true, whole = true;
            long small = 0, silentAtTheEnd = 0;
            for (const auto& c : cases)
            {
                const Take tests = play (c.patch, false, c.tail), plugin = play (c.patch, true, c.tail);
                long loud = 0, tiny = 0, noNumber = 0;
                for (const auto* pair : { &tests.l, &tests.r })
                {
                    const auto& a = *pair; const auto& b = pair == &tests.l ? plugin.l : plugin.r;
                    for (size_t i = 0; i < a.size(); ++i)
                    {
                        if (! std::isfinite (b[i])) ++noNumber;
                        if (std::memcmp (&a[i], &b[i], sizeof (float)) == 0) continue;
                        (std::abs (a[i]) > 1.0e-30f || std::abs (b[i]) > 1.0e-30f ? loud : tiny) += 1;
                    }
                }
                // (the last tenth of a second of the first tail)
                const size_t endOfTail = (size_t) ((1.5 + c.tail) * kSampleRate);
                bool silent = true;
                for (size_t i = endOfTail - 4800; i < endOfTail; ++i) silent = silent && plugin.l[i] == 0.0f && plugin.r[i] == 0.0f;
                std::printf ("  %-22s %ld samples differ where there is something to hear, %ld where there is not; restarts %d and %d; %s at the end of its tail\n",
                             c.name, loud, tiny, tests.restarts, plugin.restarts, silent ? "exactly silent" : "not yet nothing");
                same  = same && loud == 0;
                whole = whole && noNumber == 0 && tests.restarts == 0 && plugin.restarts == 0;
                small += tiny;
                silentAtTheEnd += silent ? 1 : 0;
            }
            check (same, "As the plugin runs it: the same samples as in every other test, wherever there is something to hear (five sounds, their tails, and notes out of the silence)");
            check (whole, "As the plugin runs it: no restart, and never a sample that is no number");
            check (small > 0 && silentAtTheEnd >= 2, "As the plugin runs it: a tail dies away to exactly nothing, where the tests go on counting with numbers too small to hear");

            // What an instance costs when nothing is played, and with eight keys held: the least of several goes, in turn.
            {
                const pelimanni::DenormalsOff asThePlugin;
                const auto patch = loadPreset ("Solina Strings 77");
                const auto loads = costs ({ patch, patch }, 3.0, [n = 0] (PelimanniEngine& e, int block) mutable { if (block == 0) { if (n++ % 2 == 1) eightKeys (e, 0); } },
                                          [] (const std::vector<double>& least) { return least[0] < 3.0; });
                std::printf ("  Solina Strings 77 as the plugin runs it: silent %.2f %%, eight keys held %.2f %% of one core\n", loads[0], loads[1]);
                check (loads[0] < 5.0, "A silent instance costs under 5 % of one core on this machine");
                check (loads[0] < loads[1], "A silent instance costs less than one that plays");
            }
        }
        else std::printf ("  (this computer cannot switch denormal numbers off: the engine is not played as the plugin runs it)\n");
    }


    std::printf ("\n%s (%d failure%s)\n", failures > 0 ? "TESTS FAILED" : chosen.empty() ? "ALL TESTS PASSED" : "THE CHOSEN SECTIONS PASSED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
