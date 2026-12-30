/*
  ==============================================================================
    Pelimanni - ReedVoice.h

    ONE REED. A tongue of steel swings through a slot that it nearly fills. What
    is heard is not the tongue but the air that it cuts: the flow through the slot
    follows how far the tongue stands from it, and the ear gets the flow's change.

    The swing itself is close to a sine (it has been measured so), and grows until
    the slot gives it no more. That is all the voice works out: the sine, how large
    it has grown under the pressure of this moment, and the area of the slot.
      harder        the tongue swings wider, the slot shuts more suddenly: brighter,
                    and the pitch falls by some cents
      the start     the swing grows from the small push of the opening valve: at
                    once in a high reed, slowly in a low one, faster under pressure
      no swing      no sound: a reed that gets less than about 200 Pa only sighs
  ==============================================================================
*/
#pragma once

#include "DspUtils.h"
#include "ReedInstruments.h"
#include "ReedTones.h"
#include <complex>
#include <vector>

namespace pelimanni::dsp
{

/** What a reed is told in every block. */
struct ReedAsked
{
    float midi = 60.0f;             // the pitch that the tuner gave it, with everything that bends it
    float kpa = 0.0f;               // the pressure on it
    float gain = 1.0f;
    float bright = 0.0f;            // octaves: how much more suddenly its slot opens and closes
    bool  open = true;              // its valve
    float tab = -1.0f;              // an electric one: which waves (ReedWaves::tab), whatever its loudness
    float unrest = 1.0f;            // how much it lives while it is held: 1 as recorded ones do
    float quick = 1.0f;             // how much sooner than by itself it speaks
};

class ReedTongue
{
public:
    void seed (uint32_t) noexcept {}
    void prepare (float sampleRate) noexcept { sr = sampleRate; rest(); }
    void rest() noexcept { swing = 0.0f; live = false; last = 0.0f; valve = 0.0f; }

    /** The valve opens. push: how hard the air hits it (0 .. 1). place: where in its swing the tongue starts. */
    void begin (float push, float place) noexcept
    {
        if (! live) { const float a = kTwoPi * place; c = std::cos (a); s = std::sin (a); swing = 0.0f; }
        swing = std::max (swing, 0.012f + 0.22f * push * push); live = true;
    }
    /** Another reed takes over in the same voice (a trill, a hole beside this one). */
    void change (float push) noexcept { swing = std::min (swing, 0.05f + 0.25f * push); }

    bool isLive() const noexcept { return live; }
    float getSwing() const noexcept { return swing; }

    /** Adds n samples. key: for what the size of the reed decides. */
    void render (const ReedNature& nature, const ReedAsked& ask, float key, float* out, int n) noexcept
    {
        if (! live) return;
        const float hz = midiNoteToHz (ask.midi), w = kTwoPi * std::min (hz, 0.45f * sr) / sr, dt = (float) n / sr, up = (key - 60.0f) * (1.0f / 12.0f);
        // How far it swings under this pressure in the end, and how fast it gets there.
        const float p = std::max (0.0f, ask.kpa), wants = p > kSpeaks ? std::sqrt (std::min (3.0f, (p - kSpeaks) * (1.0f / (1.0f - kSpeaks)))) : 0.0f;
        const float slow = nature.starts * std::exp2 (-0.62f * up), grows = (wants > swing ? (0.35f + 0.65f * p) / (0.33f * slow) : 1.0f / (0.6f * slow));
        const float before = swing; swing = wants > swing ? wants / std::sqrt (1.0f + (wants * wants / std::max (1.0e-6f, swing * swing) - 1.0f) * std::exp (-2.0f * grows * dt)) : wants + (swing - wants) * std::exp (-grows * dt);
        const float valveTo = ask.open ? 1.0f : 0.0f, valveWas = valve; valve += (valveTo - valve) * (1.0f - std::exp (-dt / (ask.open ? 0.0015f : 0.007f + 0.004f * std::max (0.0f, -up))));
        if (! ask.open && valve < 0.0004f) { rest(); return; }
        // The slot: soft is the air that leaks past the tongue while it is shut.
        const float soft = std::max (nature.soft * std::exp2 (0.33f * up - ask.bright - nature.opens * (std::min (p, 2.5f) - 1.0f) * 0.35f), 1.2f * w * 0.32f);
        const float flows = ask.gain * std::sqrt (p), step = 1.0f / (float) n;
        float a = before * valveWas, g = last > 0.0f ? last : flows; const float da = (swing * valve - a) * step, dg = (flows - g) * step; last = flows;
        const float wc = std::cos (w), ws = std::sin (w), e2 = soft * soft, off = nature.rest, one = 1.0f, other = nature.lean;
        for (int i = 0; i < n; ++i)
        {
            a += da; g += dg;
            const float x = off + a * s, dx = a * c;                               // where the tongue is, and how it moves
            out[i] += g * dx * (one * x / std::sqrt (x * x + e2) + other);          // the change of the flow
            const float t = c * wc - s * ws; s = s * wc + c * ws; c = t;
        }
        const float fix = 1.5f - 0.5f * (c * c + s * s); c *= fix; s *= fix;
    }

private:
    static constexpr float kSpeaks = 0.12f;         // kPa that a reed needs to swing at all
    float sr = 48000.0f, c = 1.0f, s = 0.0f, swing = 0.0f, valve = 0.0f, last = 0.0f; bool live = false;
};

//==============================================================================
/** The measured reeds (ReedTones.h) as waves, made once for all instances. Every wave is as strong as every other; the voice makes it loud. */
class ReedWaves
{
public:
    static constexpr int kSize = 1024, kLayers = 4;          // whisper (a tongue that hardly swings), soft, middle, loud
    enum Set : int { accordionA = 0, accordionB, accordionC, harmonica, melodica, drawn, transistor = drawn, tube, sets };
    static const ReedWaves& get() { static const ReedWaves w; return w; }

    /** Three points before a wave and after it repeat, so that a reader needs no wrapping. */
    const float* wave (int set, int key, int layer) const noexcept
    {
        const auto& r = range[(size_t) set]; const int k = std::clamp (key - r.low, 0, r.count - 1);
        return data.data() + ((size_t) (r.first + k * kLayers + layer)) * (kSize + 4) + 1;
    }

private:
    struct Range { int low = 0, count = 0, first = 0; };
    std::array<Range, sets> range; std::vector<float> data;

    /** The electric ones have no reeds: dividers or tubes make a pulse, and tabs cut it down. layer: 0 flute, 1 clarinet, 2 strings, 3 reeds. dB. */
    static double tab (int set, int layer, int h, double hz) noexcept
    {
        const auto fall = [] (double at, double corner, double dbPerOctave) { return -0.5 * dbPerOctave * std::log2 (1.0 + (at / corner) * (at / corner)); };
        const double at = h * hz, square = h % 2 == 1 ? -20.0 * std::log10 (h) : -60.0, saw = -20.0 * std::log10 (h), pulse = 20.0 * std::log10 (std::abs (std::sin (3.14159265 * h * 0.27)) / h + 1e-4);
        const double soft = set == tube ? 6.0 : 0.0;
        switch (layer)
        {
            case 0:  return square + fall (at, 1.1 * hz, 14.0 + soft) + (set == tube && h == 2 ? 26.0 : 0.0);
            case 1:  return std::max (square, saw - 26.0) + fall (at, 1500.0, 9.0 + soft);
            case 2:  return saw + fall (at, 2600.0, 7.0 + soft) + 5.0 / (1.0 + std::pow (std::log2 (at / 1800.0) / 0.7, 2.0));
            default: return pulse - fall (at, 700.0, 5.0) + fall (at, 4200.0, 12.0 + soft) + 7.0 / (1.0 + std::pow (std::log2 (at / 2300.0) / 0.5, 2.0));
        }
    }

    ReedWaves()
    {
        const std::pair<const signed char (*)[3][kReedOvertones], int> from[drawn] { { kAccordionReedsA, (int) std::size (kAccordionReedsA) }, { kAccordionReedsB, (int) std::size (kAccordionReedsB) },
                                                                                   { kAccordionReedsC, (int) std::size (kAccordionReedsC) }, { kHarmonicaReeds, (int) std::size (kHarmonicaReeds) }, { kMelodicaReeds, (int) std::size (kMelodicaReeds) } };
        int all = 0;
        for (int s = 0; s < drawn; ++s) { range[(size_t) s] = { s >= harmonica ? kHarmonicaLow : kAccordionLow, from[s].second, all }; all += from[s].second * kLayers; }
        for (int s = drawn; s < sets; ++s) { range[(size_t) s] = { 24, 90, all }; all += 90 * kLayers; }
        data.assign ((size_t) all * (kSize + 4), 0.0f);
        std::vector<double> cosine (kSize), sine (kSize); for (int i = 0; i < kSize; ++i) { cosine[(size_t) i] = std::cos (2.0 * 3.14159265358979 * i / kSize); sine[(size_t) i] = std::sin (2.0 * 3.14159265358979 * i / kSize); }
        for (int s = 0; s < sets; ++s)
            for (int k = 0; k < range[(size_t) s].count; ++k)
            {
                const int key = range[(size_t) s].low + k; const double hz = 440.0 * std::exp2 ((key - 69) / 12.0); const int top = std::min (kReedOvertones, (int) (15500.0 / hz));
                // Where each overtone stands: as in the flow through a slot that the tongue shuts once in every swing. The same for soft and loud, so that one can go over to the other.
                const double soft = std::min (0.5, 0.09 * std::exp2 (0.33 * (key - 60) / 12.0)); std::array<std::complex<double>, kReedOvertones> turn {};
                for (int i = 0; i < kSize; ++i)
                {
                    const double x = 0.15 + sine[(size_t) i], u = cosine[(size_t) i] * (x / std::sqrt (x * x + soft * soft) + 0.2);
                    for (int h = 1; h <= top; ++h) { const size_t at = (size_t) ((h * i) % kSize); turn[(size_t) h - 1] += u * std::complex<double> (cosine[at], -sine[at]); }
                }
                for (auto& t : turn) t = std::abs (t) > 1e-9 ? t / std::abs (t) : 1.0;
                for (int layer = 0; layer < kLayers; ++layer)
                {
                    float* w = data.data() + (size_t) (range[(size_t) s].first + k * kLayers + layer) * (kSize + 4) + 1; std::array<double, kSize> sum {}; double power = 0.0;
                    for (int h = 1; h <= top; ++h)
                    {
                        const double db = s >= drawn ? tab (s, layer, h, hz) : from[s].first[k][std::max (0, layer - 1)][h - 1] - (layer == 0 ? std::min (30.0, 7.0 * std::log2 ((double) h) * std::max (0.4, 1.0 - (60 - key) / 60.0)) : 0.0);
                        const double a = std::pow (10.0, db / 20.0); power += 0.5 * a * a; const auto t = turn[(size_t) h - 1] * a;
                        for (int i = 0; i < kSize; ++i) { const size_t at = (size_t) ((h * i) % kSize); sum[(size_t) i] += t.real() * cosine[at] - t.imag() * sine[at]; }
                    }
                    const double g = 1.0 / std::sqrt (power + 1e-12);
                    for (int i = -1; i < kSize + 3; ++i) w[i] = (float) (g * sum[(size_t) ((i + kSize) % kSize)]);
                }
            }
    }
};

/** A reed that swings as ReedTongue's does and sounds as a recorded one did under the same pressure. */
class DrawnTongue
{
public:
    void seed (uint32_t value) noexcept { rng.setSeed (value); }
    void prepare (float sampleRate) noexcept { sr = sampleRate; waves = &ReedWaves::get(); rest(); }
    void rest() noexcept { swing = 0.0f; live = false; valve = 0.0f; level = 0.0f; fresh = true; }
    void begin (float push, float place) noexcept
    {
        if (! live) { phase = place - std::floor (place); swing = 0.0f; restless = std::exp2 (0.8f * rng.nextBipolar()); }
        swing = std::max (swing, 0.012f + 0.22f * push * push); push0 = push; if (! live) late = 0.0f; live = true;
    }
    void change (float push) noexcept { swing = std::min (swing, 0.05f + 0.25f * push); }
    bool isLive() const noexcept { return live; }
    float getSwing() const noexcept { return swing; }

    /** Adds n samples. key: the reed. set: whose (ReedWaves::Set). shift: another reed of the same maker, some keys beside this one. */
    void render (const ReedNature& nature, const ReedAsked& ask, float key, int set, int shift, float* out, int n) noexcept
    {
        if (! live) return;
        const float dt = (float) n / sr, up = (key - 60.0f) * (1.0f / 12.0f);
        // Held reeds never stand still: a cent or so in the low ones and next to nothing in the high ones, and every overtone by some tenths of a dB on its own.
        for (int i = 0; i < 2; ++i)
        {
            const float slowly = dt / 0.30f, quickly = dt / 0.040f; auto& u = unrest[i];                // (two poles each: nothing trembles)
            u[0] += std::sqrt (2.0f * slowly) * 1.732f * rng.nextBipolar() - slowly * u[0]; u[1] += std::sqrt (2.0f * quickly) * 1.732f * rng.nextBipolar() - quickly * u[1];
            u[2] += (u[0] - u[2]) * std::min (1.0f, dt / 0.06f); u[3] += (u[1] - u[3]) * std::min (1.0f, dt / 0.04f);
        }
        const float still = 1.0f - 0.85f * std::min (1.0f, nature.breath), cents = ask.unrest * restless * (1.0f + (3.2f * still) * (nature.unrest - 1.0f)) * std::min (1.3f, std::exp2 (-1.3f * (up + 0.1f))) * ((0.8f + 2.4f * nature.breath) * unrest[0][2] + 1.4f * still * unrest[0][3]), stirs = ask.unrest * nature.unrest * std::min (1.5f, restless) * (0.17f * unrest[1][2] + 0.09f * unrest[1][3]);
        const float trembles = 1.0f + (nature.unrest - 1.0f) * ask.unrest * (0.022f * still * unrest[0][1] + 0.18f * unrest[1][2] + 0.06f * unrest[0][3]);            // (breath is never as even as bellows)
        const float w = std::min (midiNoteToHz (ask.midi + 0.01f * cents), 0.45f * sr) / sr;
        const float p = std::max (0.0f, ask.kpa), wants = p > kSpeaks ? std::sqrt (std::min (3.0f, (p - kSpeaks) * (1.0f / (1.0f - kSpeaks)))) : 0.0f;
        const float slow = nature.starts * std::exp2 (-0.36f * up), grows = wants > swing ? ask.quick * (0.06f + 0.94f * std::max (p, ask.quick > 1.0f ? 0.6f : 0.0f)) / (0.58f * slow) : 1.0f / (0.6f * slow);
        swing = wants > swing ? wants / std::sqrt (1.0f + (wants * wants / std::max (1.0e-6f, swing * swing) - 1.0f) * std::exp (-2.0f * grows * dt)) : wants + (swing - wants) * std::exp (-grows * dt);
        const float valveTo = ask.open ? 1.0f : 0.0f; valve += (valveTo - valve) * (1.0f - std::exp (-dt / (ask.open ? 0.018f - 0.013f * push0 : 0.011f + 0.004f * std::max (0.0f, -up))));
        if (! ask.open && valve < 0.0004f) { rest(); return; }
        // Loud and bright follow from how far it swings now. The high overtones wait until it swings far: they come later than the low ones.
        const float full = swing * std::sqrt (p), wantsLevel = kStrong * trembles * ask.gain * full * valve, db = 20.0f * std::log10 (full + 1.0e-5f) + 6.0f * ask.bright;
        const float goes = clampf (db < -10.0f ? 1.0f + (db + 10.0f) * (1.0f / 18.0f) : db < 0.0f ? 2.0f + db * 0.1f : 2.0f + db * (1.0f / 9.5f), 0.0f, 3.0f);
        if (ask.tab >= 0.0f) late = clampf (ask.tab + 0.8f * ask.bright, 0.0f, 3.0f);
        else late = goes < late ? goes : late + (goes - late) * (1.0f - std::exp (-dt * ask.quick / (0.008f + 0.030f * clampf (-up + 0.6f, 0.0f, 2.2f))));       // (in a long reed the high overtones take their time)
        const float at = late;
        const int layer = std::min (2, (int) at); const float loud = at - (float) layer;
        // A reed bent far away becomes the reed that belongs there (not one that a mouth bends: it stays the same reed).
        const float where = key + (nature.breath > 0.0f || std::abs (ask.midi - key) < 0.75f ? 0.0f : ask.midi - key); const int low = (int) std::floor (where + 0.5f);
        const float apart = where + 0.5f - (float) low, side = clampf ((apart - 0.7f) * (1.0f / 0.3f), 0.0f, 1.0f);
        const float *a = waves->wave (set, low + shift, layer), *b = waves->wave (set, low + shift, layer + 1);
        const float *c = side > 0.0f ? waves->wave (set, low + 1 + shift, layer) : nullptr, *d = side > 0.0f ? waves->wave (set, low + 1 + shift, layer + 1) : nullptr;
        const float* other = waves->wave (set, low + shift + 2, layer); const float stirred = fresh ? stirs : stir, ds = (stirs - stirred) / (float) n; float z = stirred;
        float g = level, m = fresh ? loud : mix; if (layer != lastLayer) m = fresh ? loud : clampf (mixAt - (float) layer, 0.0f, 1.0f);
        // The breath through the slot is rough, and makes every overtone rough; the first ones least. (Noise beside the reed is heard as hiss, however well its color fits: docs/REED_NOTES.md.)
        const bool stirred2 = nature.breath > 0.0f; const float windK = 1.0f - std::exp (-kTwoPi * 160.0f / sr), underK = 1.0f - std::exp (-kTwoPi * std::min (0.2f, 2.5f * w)), windy = stirred2 ? kWind * nature.breath * std::sqrt (ask.unrest) * std::sqrt (sr / 48000.0f) : 0.0f;
        const float dg = (wantsLevel - g) / (float) n, dm = (loud - m) / (float) n;
        for (int i = 0; i < n; ++i)
        {
            g += dg; m += dm; z += ds;
            const float x = phase * (float) ReedWaves::kSize; const int k = (int) x; const float f = x - (float) k, f2 = f * f, f3 = f2 * f;
            const float w0 = 0.5f * (-f3 + 2.0f * f2 - f), w1 = 0.5f * (3.0f * f3 - 5.0f * f2 + 2.0f), w2 = 0.5f * (-3.0f * f3 + 4.0f * f2 + f), w3 = 0.5f * (f3 - f2);
            const auto read = [&] (const float* t) { return w0 * t[k - 1] + w1 * t[k] + w2 * t[k + 1] + w3 * t[k + 2]; };
            float y = read (a) * (1.0f - m) + read (b) * m;
            if (c != nullptr) y += side * (read (c) * (1.0f - m) + read (d) * m - y);
            y += z * (read (other) - y);
            if (stirred2) { wind1 += windK * (rng.nextBipolar() - wind1); wind2 += windK * (wind1 - wind2); under += underK * (y - under); y += windy * wind2 * (y - under); }
            out[i] += g * y; phase += w; if (phase >= 1.0f) phase -= 1.0f;
        }
        level = wantsLevel; stir = stirs; mix = loud; mixAt = (float) layer + loud; lastLayer = layer; fresh = false;
    }

private:
    static constexpr float kSpeaks = 0.12f, kStrong = 0.62f, kWind = 1.6f;
    const ReedWaves* waves = nullptr;
    float sr = 48000.0f, phase = 0.0f, swing = 0.0f, valve = 0.0f, level = 0.0f, mix = 0.0f, mixAt = 0.0f, stir = 0.0f, restless = 1.0f, push0 = 0.4f, late = 0.0f, wind1 = 0.0f, wind2 = 0.0f, under = 0.0f, unrest[2][4] {}; Random rng; int lastLayer = 0; bool live = false, fresh = true;
};

//==============================================================================
/** What the case, the grille, a tone chamber or two hands do to the sound: twelve points of a curve, made of as many soft peaks. Two channels. */
class BodyCurve
{
public:
    static constexpr int kPoints = kBodyPoints;
    static float pointHz (int i) noexcept { return 120.0f * std::pow (1.5f, (float) i); }

    void prepare (float sampleRate) noexcept
    {
        sr = sampleRate;
        for (int i = 0; i < kPoints; ++i) hz[i] = std::min (0.42f * sr, pointHz (i));
        // How much a peak at one point also lifts the others (in dB, for a small peak).
        for (int j = 0; j < kPoints; ++j) { Peak p; p.set (hz[j], 6.0f, sr); for (int i = 0; i < kPoints; ++i) leaks[i][j] = p.at (hz[i], sr) / 6.0f; }
        reset();
    }
    void reset() noexcept { for (auto& p : peaks) p = {}; for (int i = 0; i < kPoints; ++i) { gains[i] = 0.0f; target[i] = solved[i] = 0.0f; } fresh = true; }

    /** Once per block of n samples: goes there in a hundredth of a second. */
    void set (const float* db, int n) noexcept
    {
        bool same = true; for (int i = 0; i < kPoints; ++i) if (std::abs (db[i] - target[i]) > 0.02f) same = false;
        if (! same)
        {
            for (int i = 0; i < kPoints; ++i) target[i] = solved[i] = db[i];
            for (int turn = 0; turn < 6; ++turn) for (int i = 0; i < kPoints; ++i) { float others = 0.0f; for (int j = 0; j < kPoints; ++j) if (j != i) others += leaks[i][j] * solved[j]; solved[i] = clampf (target[i] - others, -30.0f, 24.0f); }
        }
        const float near = fresh ? 1.0f : 1.0f - std::exp (-(float) n / (0.010f * sr)); fresh = false;
        for (int i = 0; i < kPoints; ++i) if (std::abs (solved[i] - gains[i]) > 0.01f) { gains[i] += (solved[i] - gains[i]) * near; peaks[i].set (hz[i], gains[i], sr); }
    }
    void process (float* l, float* r, int n) noexcept
    {
        for (auto& p : peaks) if (! p.flat) for (int i = 0; i < n; ++i) { l[i] = p.run (0, l[i]); if (r != nullptr) r[i] = p.run (1, r[i]); }
    }

private:
    struct Peak
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f, z1[2] {}, z2[2] {}; bool flat = true;
        void set (float f, float db, float rate) noexcept
        {
            const float A = std::pow (10.0f, db / 40.0f), w = kTwoPi * f / rate, al = std::sin (w) / (2.0f * 1.9f), c = std::cos (w), k = 1.0f / (1.0f + al / A);
            b0 = (1.0f + al * A) * k; b1 = a1 = -2.0f * c * k; b2 = (1.0f - al * A) * k; a2 = (1.0f - al / A) * k; flat = false;
        }
        float run (int ch, float x) noexcept { const float y = b0 * x + z1[ch]; z1[ch] = b1 * x - a1 * y + z2[ch]; z2[ch] = b2 * x - a2 * y; return y; }
        float at (float f, float rate) const noexcept
        {
            const float w = kTwoPi * f / rate, c1 = std::cos (w), s1 = std::sin (w), c2 = std::cos (2.0f * w), s2 = std::sin (2.0f * w);
            const float nr = b0 + b1 * c1 + b2 * c2, ni = b1 * s1 + b2 * s2, dr = 1.0f + a1 * c1 + a2 * c2, di = a1 * s1 + a2 * s2;
            return 10.0f * std::log10 ((nr * nr + ni * ni) / (dr * dr + di * di));
        }
    };
    float sr = 48000.0f, hz[kPoints] {}, gains[kPoints] {}, target[kPoints] {}, solved[kPoints] {}, leaks[kPoints][kPoints] {}; Peak peaks[kPoints]; bool fresh = true;
};

} // namespace pelimanni::dsp
