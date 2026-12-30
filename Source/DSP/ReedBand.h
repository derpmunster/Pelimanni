/*
  ==============================================================================
    Pelimanni - ReedBand.h

    THE PLAYER of a free reed instrument: whose hands press the keys, and who
    moves the air. It sits beside the synth's voices (PerNoteVoice.h): a key can
    sound in both.

    THE AIR
      An accordion has one bellows for all of its reeds, and a harmonica one
      mouth. So loudness belongs to the hand and not to the key: the velocities of
      a chord set the pressure together, and each note keeps a small accent of its
      own. Mod wheel, breath controller and a phrase's swells move the bellows.
      The bellows turn between phrases, now and then, and every key has other
      reeds for the way out than for the way in.

    THE LEFT HAND (keys under the split)
      standard bass   the lower octave plays bass notes, the octave under the
                      split plays chords: a key alone is major; with the minor
                      third over it minor, with the seventh a seventh chord, with
                      the tritone diminished
      free bass       every key is its own note, on the left hand's reeds

    HOW A NOTE IS PLAYED
      Every color has a way of playing (ReedLane); the first reads by itself.
  ==============================================================================
*/
#pragma once

#include <array>
#include <memory>
#include "Chamber.h"
#include "Hybrid.h"
#include "PerNoteVoice.h"
#include "ReedVoice.h"
#include "StagePlaces.h"
#include "ToneFilter.h"

namespace pelimanni::dsp
{

/** The way a color plays. New ones only at the end: sounds store the place in the list. */
enum class ReedLane : int { automatic = 0, plain, soft, staccato, accented, marcato, legato, shake, bend, fall, trill, grace, wah, rough, left, count };
inline constexpr const char* kReedLaneNames[] { "Auto", "Plain", "Soft", "Staccato", "Accented", "Marcato", "Legato", "Bellows shake", "Bend in", "Fall", "Trill", "Grace note", "Wah", "Rough", "Left hand" };
inline constexpr int kReedLaneSlots = 32;
inline constexpr int kReedLaneOfColor[16] { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 0 };

/** What every note gets, whatever its color. */
enum class ReedFrill : int { none = 0, automatic, grace, trill, shake, bend, fall, wah, rough, count };
inline constexpr const char* kReedFrillNames[] { "None", "By feel", "Grace note", "Trill", "Bellows shake", "Bend in", "Fall", "Wah", "Rough" };

enum class LeftHand : int { off = 0, standard, free, count };
inline constexpr const char* kLeftHandNames[] { "Off", "Standard bass", "Free bass" };
enum class ReedBends : int { free = 0, real, natural, count };
inline constexpr const char* kReedBendNames[] { "Free", "Real", "Natural" };
enum class BellowsWay : int { turning = 0, out, in, endless, count };
inline constexpr const char* kBellowsWayNames[] { "Turning", "Opening", "Closing", "Endless" };
/** How often a bellows shake goes there and back, in beats. */
inline constexpr float kShakeBeats[] { 0.5f, 1.0f / 3.0f, 0.25f, 1.0f / 6.0f, 0.125f };
inline constexpr const char* kShakeNames[] { "1/8", "1/8 T", "1/16", "1/16 T", "1/32" };
inline constexpr int kShakes = 5;

struct ReedParams
{
    bool  on = false;
    int   choice = 0, other = -1; float morph = 0.0f;         // who plays, and a second instrument that its tone can go over to
    int   reg = 7, leftReg = 0;                               // the registers of both hands
    int   leftHand = 0, split = 55;                           // LeftHand, and the first key of the right one
    std::array<int, 16> lanes = std::to_array (kReedLaneOfColor);
    int   frill = 0; float frills = 0.5f;
    float bellows = 0.5f;                                     // how hard they are moved: 0.5 as the keys say
    float bite = 0.4f;                                        // how suddenly a note is there
    float musette = 0.5f;                                     // 0 the rows are in tune .. 0.5 as this instrument is tuned .. 1 twice as far apart
    float air = 0.35f, clicks = 0.25f;                        // what is heard beside the reeds
    float dynamics = 0.6f, bright = 0.5f;
    float vibrato = 0.0f, vibDelay = 0.35f, vibRate = 5.2f;
    float hands = 0.5f;                                       // a harmonica: 0 cupped .. 1 open
    float amp = 0.0f;                                         // .. and how far a small tube amplifier is turned up
    float tuning = 0.5f, human = 0.5f;                        // how far each reed is from where the tuner left it; the player
    float ends = 0.3f, endsThin = 0.0f, room = 0.25f, chamber = 0.0f;
    int   bends = 0, way = 0, shakeRate = 2;
    bool  overlap = true, strikes = false;
    float blow = 0.0f, tune = 0.0f;                           // dB and semitones for everybody (the mod matrix; Master tune)
    float shakeSeconds = 0.125f;                              // (from the song's tempo)
    FilterSetting filter; float beside = 0.0f;
    float start = 0.0f, startTime = 0.25f;                    // who has the start of a note and who the rest (HybridParams)
};

//==============================================================================
class ReedBand
{
public:
    static constexpr int kNotes = 48, kRows = 5, kBlock = 32;

    void prepare (double sampleRate)
    {
        sr = (float) sampleRate; block = sampleRate < 50000.0 ? 16 : 32; dt = (float) block / sr;
        if (notes == nullptr) notes = std::make_unique<std::array<Note, kNotes>>();
        { uint32_t s = 77u; for (auto& n : *notes) for (auto& t : n.reed) { t.prepare (sr); t.seed (s *= 2654435761u); } }
        for (auto& b : body) b.prepare (sr);
        box.prepare (sr); cup.prepare (sr); cab.prepare (sr);
        size_t ring = 1; while (ring < (size_t) (0.16f * sr) + 64) ring *= 2;
        for (auto& p : places) p.prepare (ring);
        mask = ring - 1; duller = 1.0f - std::exp (-kTwoPi * 5200.0f / sr); chamber.prepare (sampleRate);
        rng.setSeed (0x7A5Cu); reset();
    }
    void reset() noexcept
    {
        for (auto& n : *notes) { n.on = n.held = false; n.key = kInvalidNoteKey; for (auto& t : n.reed) t.rest(); }
        for (auto& b : body) b.reset();
        box.reset(); cup.reset(); cab.reset(); chamber.reset(); for (auto& p : places) p.clear();
        for (auto& h : hand) h = {};
        for (auto& k : clack) k = {};
        endless = 0.0f;
        for (auto& c : colors) c = {};
        have = 0; clock = 0.0; tail = 0; stoodFor = -1.0f; wetNow = -1.0f; hiss1[0] = hiss1[1] = hiss2[0] = hiss2[1] = 0.0f; ampLow = ampHigh = ampDc = 0.0f; ages = 0; ampNow = 0.0f; ringing = 0.0f;
    }
    void setParameters (const ReedParams& p) noexcept { want = p; }
    void setBreath (float v) noexcept { breath = clampf (v, 0.0f, 1.0f); breathUsed = true; }
    void setModWheel (float v) noexcept { wheel = clampf (v, 0.0f, 1.0f); }

    //==============================================================================
    void noteOn (NoteKey key, int note, float velocity, const NoteExpression& e) noexcept
    {
        const auto& I = reedInstrumentAt (want.choice);
        const int color = clampi (e.colour, 0, 15); const int lane = clampi (want.lanes[(size_t) color], 0, (int) ReedLane::count - 1);
        if (I.leftRegisters == 0 && (e.hand > 1 || lane == (int) ReedLane::left)) while (note < I.low) note += 12;      // (no left hand: its notes go up to where the instrument has reeds, instead of a hum below them)
        letGo (key, true);                                                                    // (the same key again: its old note ends)
        const bool left = I.leftRegisters > 0 && e.hand != 1 && (e.hand > 1 || lane == (int) ReedLane::left || (want.leftHand != (int) LeftHand::off && note < want.split));
        const bool written = left && (e.hand > 1 || lane == (int) ReedLane::left);              // (every note is there as it is written: nothing makes a chord of one key)
        const bool standard = left && ! written && want.leftHand == (int) LeftHand::standard;
        auto& c = colors[(size_t) color]; const float since = (float) (clock - c.last); c.last = clock;
        Read r = read (I, lane, velocity, e, since);
        if (want.choice == idBluesHarp && r.bendFrom != 0.0f) lips (r, e.lasts);
        if (standard && note >= want.split - 12)
        {
            chordKey (I, key, note, velocity, e, r);
            return;
        }
        if (written && I.left == reeds::bass && (e.hand == 2 || (e.hand == 0 && note >= kChordReeds)))       // a note of a chord: on the chord reeds, as it is written
        {
            while (note < kChordReeds) note += 12;
            while (note > 79) note -= 12;
            add (I, key, note, velocity, e, r, true, ReedRegister { "", (uint8_t) (rM | rH), 0 }, kChordShare, false);
            pushAir (1, velocity, r, false);
            return;
        }
        // One mouth, one tongue: on a harmonica a note that begins under another one is slurred to it, the next hole on the same breath.
        bool slurred = false;
        if (I.family == ReedFamily::harmonica && want.overlap && ! want.strikes)
        {
            Note* only = nullptr; int held = 0;
            const bool drawn = lane == (int) ReedLane::bend;                                                 // (a note bent into takes over from whatever the mouth was on)
            for (auto& n : *notes) if (n.on && n.held && (n.color == color || drawn)) { ++held; only = &n; }
            if (held == 1 && clock - only->began > kTogether)
            {
                only->held = false; only->slid = true; slurred = true;
                // Slurred and bent: the mouth draws the same reed from the note before, up to a whole step.
                if (const int from = only->note - note; drawn && from != 0 && std::abs (from) <= 2) { r.bendFrom = (float) from; r.bendFor = 0.05f; r.bendHeld = 0.0f; if (want.choice == idBluesHarp) { r.bendFor = slideFor (r.bendFrom, e.lasts); r.bendHeld = 0.02f * rng.nextUnipolar(); } }
                // (and so does a slur of half a step on a blues harp, whatever the note is colored)
                else if (from != 0 && std::abs (from) == 1 && want.choice == idBluesHarp && want.bends == (int) ReedBends::natural) { r.bendFrom = (float) from; r.bendFor = slideFor (r.bendFrom, e.lasts); r.bendHeld = 0.0f; }
            }
        }
        // Nearly every other note of a recorded blues harp starts a little under itself: the mouth is still on its way.
        if (want.choice == idBluesHarp && ! slurred && lane == (int) ReedLane::automatic && r.bendFrom == 0.0f && r.grace == 0.0f && r.trill == 0.0f && r.shake == 0.0f)
            if (const float dice = rng.nextUnipolar(); dice < 0.9f * want.human) { r.bendFrom = -(0.15f + 0.45f * rng.nextUnipolar()) * std::min (1.5f, 2.0f * want.human); r.bendHeld = 0.0f; r.bendFor = 0.045f + 0.05f * rng.nextUnipolar(); }
        add (I, key, note, velocity, e, r, left, left ? leftRows (I) : rightRows (I), 1.0f, slurred);
        pushAir (left ? 1 : 0, velocity, r, slurred);
    }
    void noteOff (NoteKey key) noexcept { letGo (key, false); }
    void allNotesOff() noexcept { for (auto& n : *notes) if (n.on && n.held) release (n); }

    template <typename Fn> void forKey (NoteKey key, Fn&& fn) noexcept { for (auto& n : *notes) if (n.on && n.held && n.key == key) fn (n.expression); }
    /** What the mod matrix does to a note: semitones, its loudness (-1 .. 1) and octaves of cutoff, which are brightness here. */
    void modulate (NoteKey key, float semis, float volume, float octaves) noexcept
    {
        for (auto& n : *notes) if (n.on && n.key == key) { n.modBend = semis; n.modGain = clampf (1.0f + volume, 0.0f, 2.0f); n.modBright = octaves; }
    }
    /** What the synth voice of a key tells the filter of its reeds: octaves of cutoff, and where the filter envelope is. */
    void filterWith (NoteKey key, float octaves, float envelope) noexcept { for (auto& n : *notes) if (n.on && n.key == key) { n.octaves = octaves; n.envelope = envelope; } }

    bool isKeyAlive (NoteKey key) const noexcept { for (const auto& n : *notes) if (n.on && n.key == key) return true; return false; }
    bool isActive() const noexcept { return tail > 0 || anyone(); }
    /** Notes that sound now, and their reeds. */
    int countNotes() const noexcept { int k = 0; for (const auto& n : *notes) k += n.on ? 1 : 0; return k; }
    int countPlayers() const noexcept { int k = 0; for (const auto& n : *notes) if (n.on) for (int i = 0; i < n.rows; ++i) k += n.reed[i].isLive() ? 1 : 0; return k; }
    /** For the window: how far the bellows are open (0 .. 1), which way they go (1: opening), and the pressure in kPa. */
    float getBellows() const noexcept { return bellowsAt; }
    float getPressure() const noexcept { return std::max (hand[0].kpa, hand[1].kpa); }

    /** What the synth voice of the same key can breathe with: loudness in dB against a middle one, and how far the pitch is from the key by the player's own doing. */
    KeyBreath breathFor (NoteKey key) const noexcept
    {
        KeyBreath b;
        for (const auto& n : *notes) if (n.on && n.key == key) { b.found = true; b.db = std::max (b.db, n.loud); b.semis = n.sways; }
        return b;
    }

    /** Adds n samples. */
    void render (float* outL, float* outR, int n) noexcept
    {
        int done = 0;
        while (done < n)
        {
            if (have == 0) { make(); have = block; }
            const int m = std::min (n - done, have), from = block - have;
            for (int i = 0; i < m; ++i) { outL[done + i] += outBuf[0][from + i]; outR[done + i] += outBuf[1][from + i]; }
            done += m; have -= m;
        }
    }

private:
    static constexpr double kTogether = 0.035;
    static constexpr float  kGain = 0.085f;
    static constexpr float  kHarpBright = 0.35f, kHarpOpens = 0.55f, kLeftSpeaks = 3.0f, kChordShare = 0.82f;

#if defined (PELIMANNI_WORKED_OUT_REEDS)
    using Tongue = ReedTongue;                               // (only to compare the two: docs/REED_NOTES.md)
#else
    using Tongue = DrawnTongue;
#endif
    /** How a note is to be played. */
    struct Read { float push = 0.5f, louder = 0.0f, shortens = 0.0f, bendFrom = 0.0f, bendFor = 0.09f, bendHeld = 0.0f, fall = 0.0f, trill = 0.0f, grace = 0.0f, shake = 0.0f, wah = 0.0f, rough = 0.0f, swells = 0.0f; };
    struct Note
    {
        NoteKey key = kInvalidNoteKey; bool on = false, held = false, left = false, slid = false; int note = 60, color = 0, rows = 0, row[kRows] {}, reedKey[kRows] {}; uint8_t in = 0;
        float beats = 0.25f, uneven = 0.0f, wasAt = 0.0f, slides = 0.0f;                     // the tremolo of a harp: where it is, and how unsteady
        float velocity = 0.7f, own = 1.0f, share = 1.0f, pan = 0.0f, tuned[kRows] {}, level[kRows] {}, bright[kRows] {};
        NoteExpression expression; Read how; double began = -10.0, ended = 0.0; uint64_t age = 0; float blooms = 0.0f, leans = 0.0f;
        float volume = 1.0f, bend = 0.0f, ran = 0.0f, key0 = 0.0f, target = 0.0f, pressure = 0.0f, timbre = 0.5f, swell = 0.0f, vibrato = 1.0f, modBend = 0.0f, modGain = 1.0f, modBright = 0.0f, octaves = 0.0f, envelope = 0.0f, filterMix = 0.0f, gainL = 0.0f, gainR = 0.0f, loud = -100.0f, sways = 0.0f, offset = 0.0f, thin = 0.0f, thinState = 0.0f;
        int step = 0; float z[2][4] {};
        Tongue reed[kRows];
    };
    /** The air of a hand (or a mouth). */
    struct Hand { float wants = 0.0f, kpa = 0.0f, hit = 0.0f, turn = -1.0f, drift = 0.0f; double struck = -10.0, sinceTurn = 0.0; bool opening = true; int sound = 0; };
    struct Clack { float a = 0.0f, fall = 0.99f, c = 1.0f, s = 0.0f, wc = 1.0f, ws = 0.0f, noise = 0.0f, low = 0.0f; bool left = false; };
    struct Color { double last = -10.0; };

    static int clampi (int v, int lo, int hi) noexcept { return v < lo ? lo : v > hi ? hi : v; }
    bool anyone() const noexcept { for (const auto& n : *notes) if (n.on) return true; return false; }
    static float hash (int a, int b, int c2 = 0) noexcept { uint32_t h = (uint32_t) a * 374761393u + (uint32_t) b * 668265263u + (uint32_t) c2 * 2147483647u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffffu) * (2.0f / 65535.0f) - 1.0f; }

    ReedRegister rightRows (const ReedInstrument& I) const noexcept { return I.reg[clampi (want.reg, 0, I.registers - 1)]; }
    ReedRegister leftRows (const ReedInstrument& I) const noexcept { return I.left[clampi (want.leftReg, 0, I.leftRegisters - 1)]; }

    //==============================================================================
    Read read (const ReedInstrument& I, int lane, float velocity, const NoteExpression& e, float since) noexcept
    {
        Read r; const bool reads = lane == (int) ReedLane::automatic, harp = I.family == ReedFamily::harmonica, slides = want.choice == idChromatic;      // (a chromatic one has a button: half a step and back)
        const float accent = clampf ((velocity - 0.78f) * 5.0f, 0.0f, 1.0f), much = 0.4f + 1.2f * want.frills;
        r.push = clampf (want.bite * (0.35f + 1.1f * velocity) + 0.25f * accent, 0.0f, 1.0f);
        const auto give = [&] (ReedFrill f)
        {
            switch (f)
            {
                case ReedFrill::grace: r.grace = harp && ! slides ? -2.0f : -1.0f; break;
                case ReedFrill::trill: r.trill = slides ? 1.0f : harp ? 3.0f : 2.0f; break;
                case ReedFrill::shake: r.shake = std::min (1.0f, much); break;
                case ReedFrill::bend:  r.bendFrom = harp ? -0.72f * much * (1.0f + 0.25f * rng.nextBipolar()) : -0.45f * much; r.bendFor = harp ? 0.044f * (1.0f + 0.25f * rng.nextBipolar()) * (slides ? 1.0f : 1.0f + 2.2f * clampf ((e.lasts - 0.35f) / 0.8f, 0.0f, 1.0f)) : 0.16f; break;      // (into a long note a player slides at leisure)
                case ReedFrill::fall:  r.fall = -1.0f * much; break;
                case ReedFrill::wah:   r.wah = std::min (1.0f, much); break;
                case ReedFrill::rough: r.rough = std::min (1.0f, much); break;
                default: break;
            }
        };
        if (reads && e.lasts > 0.0f && e.lasts < 0.16f) r.shortens = std::max (0.05f, 0.8f * e.lasts);
        switch ((ReedLane) lane)
        {
            case ReedLane::soft:     r.push *= 0.25f; r.swells = 1.0f; break;
            case ReedLane::staccato: r.push = std::max (r.push, 0.6f); r.shortens = e.lasts > 0.0f ? clampf (0.5f * e.lasts, 0.05f, 0.18f) : 0.1f; break;
            case ReedLane::accented: r.push = std::max (r.push, 0.8f); r.louder = 2.5f; break;
            case ReedLane::marcato:  r.push = 1.0f; r.louder = 4.0f; r.shortens = e.lasts > 0.0f ? 0.7f * e.lasts : 0.0f; break;
            case ReedLane::legato:   r.push *= 0.5f; break;
            case ReedLane::shake:    give (ReedFrill::shake); break;
            case ReedLane::bend:     give (ReedFrill::bend); break;
            case ReedLane::fall:     give (ReedFrill::fall); break;
            case ReedLane::trill:    give (ReedFrill::trill); break;
            case ReedLane::grace:    give (ReedFrill::grace); break;
            case ReedLane::wah:      give (ReedFrill::wah); break;
            case ReedLane::rough:    give (ReedFrill::rough); break;
            default: break;
        }
        if (reads && ! e.straight && want.frill == (int) ReedFrill::automatic && (e.lasts <= 0.0f || e.lasts > 0.28f))
        {
            const float dice = rng.nextUnipolar(), f = want.frills;                            // (rare, and where a player would)
            if (since > 0.35f && velocity > 0.5f && dice < 0.35f * f) give (harp ? ReedFrill::bend : ReedFrill::grace);
            else if (harp && dice < 0.6f * f) give (ReedFrill::wah);
            else if (velocity > 0.85f && dice < 0.5f * f) give (harp ? ReedFrill::rough : ReedFrill::shake);
        }
        else if (reads && ! e.straight && want.frill > (int) ReedFrill::automatic) give ((ReedFrill) want.frill);
        return r;
    }

    Note* freeNote() noexcept
    {
        Note* best = nullptr;
        for (auto& n : *notes) if (! n.on) return &n;
        for (auto& n : *notes) if (! n.held && (best == nullptr || n.ended < best->ended)) best = &n;
        if (best == nullptr) for (auto& n : *notes) if (best == nullptr || n.age < best->age) best = &n;
        return best;
    }

    void add (const ReedInstrument& I, NoteKey key, int note, float velocity, const NoteExpression& e, const Read& r, bool left, ReedRegister rows, float share, bool slurred) noexcept
    {
        Note& n = *freeNote(); const int side = left ? 1 : 0; const bool out = hand[side].opening;
        for (auto& t : n.reed) t.rest();
        n.key = key; n.on = n.held = true; n.left = left; n.slid = false; n.note = note; n.color = clampi (e.colour, 0, 15); n.velocity = velocity; n.share = share; n.expression = e; n.how = r; n.began = clock; n.blooms = r.swells > 0.0f ? 0.0f : rng.nextBipolar() + 0.6f; n.leans = rng.nextBipolar() - 0.2f; n.age = ++ages;
        n.volume = e.volume * e.part; n.bend = e.pitchBendSemis; n.pressure = e.pressure; n.timbre = e.timbre; n.swell = e.swell; n.vibrato = e.vibrato; n.modBend = 0.0f; n.modGain = 1.0f; n.modBright = 0.0f; n.octaves = 0.0f; n.envelope = 1.0f; n.filterMix = 0.0f;
        n.gainL = n.gainR = 0.0f; n.loud = -100.0f; n.sways = 0.0f; n.beats = 0.25f; n.uneven = 0.0f; n.wasAt = r.bendFrom; n.slides = 0.0f; n.offset = n.ran = n.key0 = n.target = 0.0f; n.step = 0; n.thin = n.thinState = 0.0f; for (auto& z : n.z) for (auto& v : z) v = 0.0f;
        n.pan = left ? -0.45f : clampf (0.25f + ((float) note - 72.0f) * 0.012f, 0.0f, 0.55f); if (I.oneBreath > 0.5f || ! hasLeft (I)) n.pan = clampf (((float) note - 72.0f) * 0.008f, -0.2f, 0.2f);
        n.in = rows.in; n.rows = 0;
        const int who = want.choice; const float spread = 2.0f * want.musette, tuner = 2.0f * want.tuning;
        for (int k = 0; k < kReedRows && n.rows < kRows; ++k)
        {
            if (((rows.rows >> k) & 1) == 0) continue;
            const bool button = left && I.left == reeds::bass && share > 0.99f;                                                    // (a bass button, not a note of a chord)
            int at = button ? bassReed (note, k) : note + kReedRowSemis[k]; const int asked = at; while (at < 24) at += 12; while (at > 112) at -= 12;                                 // (no reed is longer or shorter than that: the row begins again)
            const float beats = (k == rowSharp ? 1.0f : k == rowFlat ? -0.85f : 0.0f) * (I.beats > 0.0f ? I.beats : 6.0f * std::max (0.0f, spread - 1.0f)) * spread * std::exp2 (-(float) (at - 69) * (0.45f / 12.0f));
            const float apart = I.family == ReedFamily::bandoneon && k == rowHigh ? 2.2f * spread : 0.0f;
            n.row[n.rows] = k; n.reedKey[n.rows] = asked; n.tuned[n.rows] = 0.01f * (beats + apart + tuner * 1.6f * hash (who * 64 + k, at, out ? 1 : 2));
            n.level[n.rows] = dbToGain (0.9f * hash (who * 64 + k, at, out ? 3 : 4)); n.bright[n.rows] = 0.10f * hash (who * 64 + k, at, out ? 5 : 6);
            n.reed[n.rows].begin (slurred ? 0.55f : r.push, rng.nextUnipolar()); ++n.rows;
        }
        if (! slurred && want.clicks > 0.0f) click (left, true, velocity, note);
    }
    static bool hasLeft (const ReedInstrument& I) noexcept { return I.leftRegisters > 0; }

    /** A button of the chord rows. */
    void chordKey (const ReedInstrument& I, NoteKey key, int note, float velocity, const NoteExpression& e, const Read& r) noexcept
    {
        // Keys struck with a chord button that is already down say which chord it is.
        int root = note, kind = 0; bool joins = false;
        for (auto& n : *notes) if (n.on && n.held && n.left && n.step >= 100 && clock - n.began < 0.06) { const int from = n.step - 100, up = note - from; if (up > 0 && up < 12) { root = from; kind = up == 3 ? 1 : up == 10 ? 2 : up == 6 ? 3 : 0; joins = true; } }
        if (joins) for (auto& n : *notes) if (n.on && n.held && n.left && n.step == 100 + root) { n.held = false; n.on = false; for (auto& t : n.reed) t.rest(); }
        static constexpr int kKinds[4][3] { { 0, 4, 7 }, { 0, 3, 7 }, { 0, 4, 10 }, { 0, 3, 9 } };
        for (int i = 0; i < 3; ++i)
        {
            const int at = 55 + (((root + kKinds[kind][i] - 55) % 12) + 12) % 12;               // (all chords lie in one octave, G3 to F#4: that is how they are built)
            add (I, key, at, velocity, e, r, true, ReedRegister { "", (uint8_t) (rM | rH), 0 }, kChordShare, false);
            for (auto& n : *notes) if (n.on && n.age == ages) n.step = 100 + root;
        }
        pushAir (1, velocity, r, false);
    }

    void pushAir (int side, float velocity, const Read& r, bool slurred) noexcept
    {
        auto& h = hand[reedInstrumentAt (want.choice).oneBreath > 0.5f ? 0 : side];
        const bool together = clock - h.struck < kTogether; h.struck = clock;
        const float v = clampf (velocity, 0.0f, 1.0f), db = 44.0f * want.dynamics * (v - 0.63f);
        const float to = clampf (dbToGain (0.62f * db), 0.16f, 3.2f);                          // (kPa)
        // Between two phrases, and when it has gone one way for long, the bellows turn.
        if (! together && ! slurred && h.sound == 0 && h.sinceTurn > 1.2) { h.opening = ! h.opening; h.sinceTurn = 0.0; }
        else if (! together && h.sinceTurn > 5.0 && want.way == 0 && rng.nextUnipolar() < 0.5f) { h.opening = ! h.opening; h.sinceTurn = 0.0; if (h.sound > 0) h.turn = 0.05f; }
        if (want.way != 0) h.opening = want.way != 2;
        h.wants = together ? std::max (h.wants, to) : h.sound == 0 ? to : 0.35f * h.wants + 0.65f * to;
        if (h.sound == 0 && ! slurred) h.kpa = std::min (h.wants, h.kpa + h.wants * (want.strikes ? 0.9f : 0.25f + 0.6f * r.push));       // (the hand leans on the bellows before the key is down)
        h.hit = std::max (h.hit, (0.05f + 0.35f * r.push * r.push) * (slurred ? 0.2f : 1.0f));
        ++h.sound;
    }

    void letGo (NoteKey key, bool again) noexcept { (void) again; for (auto& n : *notes) if (n.on && n.held && n.key == key) release (n); }
    void release (Note& n) noexcept { n.held = false; n.ended = clock; if (want.clicks > 0.0f && ! n.slid) click (n.left, false, 0.5f, n.note); }

    /** Wood, felt and a lever: a key that lands, and one that springs back. */
    void click (bool left, bool down, float velocity, int note) noexcept
    {
        const auto& I = reedInstrumentAt (want.choice); if (I.family == ReedFamily::harmonica || I.family == ReedFamily::electric) return;
        Clack* k = &clack[0]; for (auto& o : clack) if (o.a < k->a) k = &o;
        const float hz = (left ? 290.0f : 320.0f) * (1.0f + 0.25f * hash (note, left ? 7 : 8)) * (down ? 1.0f : 1.35f), fall = down ? 0.011f : 0.008f;
        k->a = 0.09f * (down ? 0.35f + 0.9f * velocity : 0.4f) * (left ? 0.6f : 1.0f); k->fall = std::exp (-1.0f / (fall * sr)); k->wc = std::cos (kTwoPi * hz / sr); k->ws = std::sin (kTwoPi * hz / sr); k->c = 0.0f; k->s = 1.0f; k->left = left; k->noise = down ? 0.7f : 1.0f; k->c = 1.0f; k->s = 0.0f;
    }

    //==============================================================================
    void make() noexcept
    {
        for (auto& b : outBuf) std::fill (b, b + block, 0.0f);
        clock += (double) dt; const bool playing = anyone();
        if (playing) tail = (int) ((want.chamber > 0.0f ? Chamber::kRings : 0.45f) * sr / (float) block); else if (tail > 0) --tail;
        if (! playing && tail == 0) { for (auto& h : hand) { h.kpa = h.hit = 0.0f; h.sound = 0; } return; }
        const auto& I = reedInstrumentAt (want.choice); const bool one = I.oneBreath > 0.5f, harp = I.family == ReedFamily::harmonica;
        ReedNature nature = I.nature; nature.breath = harp ? 1.0f : 0.0f; float curve[kBodyPoints]; std::copy (I.body, I.body + kBodyPoints, curve);
        if (want.other >= 0 && want.other < kReedInstruments && want.morph > 0.0f)
        {
            const auto& O = reedInstrumentAt (want.other); const float m = clampf (want.morph, 0.0f, 1.0f); const auto mix = [m] (float& a, float b) { a += m * (b - a); };
            mix (nature.soft, O.nature.soft); mix (nature.rest, O.nature.rest); mix (nature.lean, O.nature.lean); mix (nature.sinks, O.nature.sinks); mix (nature.starts, O.nature.starts); mix (nature.opens, O.nature.opens); mix (nature.unrest, O.nature.unrest); mix (nature.airs, O.nature.airs);
            for (int i = 0; i < kBodyPoints; ++i) mix (curve[i], O.body[i]);
        }
        const float near = 1.0f - std::exp (-dt / 0.012f), life = 2.0f * want.human;
        // ---- The air ------------------------------------------------------------
        const float swellDb = (breathUsed ? 30.0f * (breath - 0.7f) : 0.0f) + 14.0f * wheel * (harp ? 0.4f : 1.0f) + 24.0f * (want.bellows - 0.5f) + want.blow;
        int sounding[2] {}, reeds[2] {}; for (const auto& n : *notes) if (n.on && n.held) { ++sounding[one ? 0 : n.left ? 1 : 0]; reeds[one ? 0 : n.left ? 1 : 0] += n.rows; }
        shakeAt += dt / std::max (0.03f, want.shakeSeconds); shakeAt -= std::floor (shakeAt);
        for (int s = 0; s < 2; ++s)
        {
            auto& h = hand[s]; h.sound = sounding[s]; h.sinceTurn += (double) dt; if (h.turn > -1.0f) h.turn -= dt;
            h.drift += (life * 0.12f * (rng.nextBipolar()) * std::sqrt (dt) * 3.0f) - h.drift * dt * 1.3f;
            const float to = sounding[s] == 0 ? 0.6f * h.wants : h.wants * dbToGain (0.6f * swellDb) * (1.0f + h.drift) / (1.0f + 0.025f * (float) std::max (0, reeds[s] - 4)) * (h.turn > 0.0f ? 0.25f : 1.0f);
            // (Endless: a bellows no arm could have. It never turns, it only breathes, slowly.)
            endless += want.way == 3 ? dt * 0.105f : 0.0f; endless -= std::floor (endless); const float breathes = want.way == 3 ? 1.0f + 0.16f * std::sin (6.2831853f * endless) : 1.0f;
            const float rises = sounding[s] == 0 ? 0.15f : h.turn > 0.0f ? 0.012f : want.strikes ? 0.006f : s == 1 ? 0.010f : 0.055f - 0.03f * want.bite;      // (the left hand plays its rhythm in short touches: the air is there with the button)
            h.kpa += (to * breathes - h.kpa) * (1.0f - std::exp (-dt / rises)); h.hit *= std::exp (-dt / 0.09f);
        }
        bellowsAt = clampf (bellowsAt + (hand[0].opening ? 1.0f : -1.0f) * dt * 0.09f * (sounding[0] + sounding[1] > 0 ? std::sqrt (hand[0].kpa + hand[1].kpa) : 0.0f), 0.0f, 1.0f);
        // ---- The reeds ------------------------------------------------------------
        float bus[2][2][kBlock], chest[2][kBlock]; for (auto& h : bus) for (auto& b : h) std::fill (b, b + block, 0.0f); for (auto& b : chest) std::fill (b, b + block, 0.0f);
        float flowing[2] {}; bool boxed = false, leftUsed = false; vibPhase += dt * want.vibRate; vibPhase -= std::floor (vibPhase);
        float wah = 0.0f, rough = 0.0f;
        for (auto& n : *notes)
        {
            if (! n.on) continue;
            auto& h = hand[one ? 0 : n.left ? 1 : 0]; const auto& e = n.expression; const float age = (float) (clock - n.began);
            if (n.held && n.how.shortens > 0.0f && age > n.how.shortens) { n.held = false; n.ended = clock; }
            n.volume += (e.volume * e.part - n.volume) * near; n.bend += (e.pitchBendSemis - n.bend) * std::min (1.0f, 2.0f * near); n.pressure += (e.pressure - n.pressure) * near; n.timbre += (e.timbre - n.timbre) * near; n.swell += (e.swell - n.swell) * near; n.vibrato += (e.vibrato - n.vibrato) * near;
            // The air at this key: the hand's, and what the finger adds.
            const float grown = harp ? smooth ((age - want.vibDelay * (1.0f + 0.35f * n.leans)) / 0.8f) * (1.0f + 0.5f * n.blooms * n.vibrato) : clampf ((age - want.vibDelay) / 0.5f, 0.0f, 1.0f), deep = clampf (want.vibrato * n.vibrato * grown + 0.6f * n.pressure + (harp ? 0.8f * wheel : 0.0f), 0.0f, 1.3f), wave = harp ? throat (n, age, deep, e.lasts) : std::sin (kTwoPi * vibPhase);
            const float shakes = n.how.shake > 0.0f ? 1.0f - 0.9f * n.how.shake * std::pow (0.5f + 0.5f * std::cos (kTwoPi * shakeAt), 3.0f) : 1.0f;
            const float swells = n.how.swells > 0.0f ? 0.35f + 0.65f * clampf (age / 0.35f, 0.0f, 1.0f) : 1.0f;
            // (A swell is written in dB of loudness: a reed gets about .7 dB louder for a pressure .6 dB higher.)
            const float accent = dbToGain (0.85f * n.swell + 0.6f * (n.how.louder + 9.0f * n.pressure + 12.0f * want.dynamics * (n.velocity - 0.63f) * 0.35f));
            // No breath stays where it began: a note blooms and gives way, or leans into its end.
            const float shape = harp || I.family == ReedFamily::melodica ? dbToGain (0.6f * life * (2.2f * n.blooms * std::exp (-age / 0.18f) + 2.4f * n.leans * std::min (1.0f, age / 0.7f))) : dbToGain (0.6f * life * 0.7f * n.leans * std::min (1.0f, age / 0.9f));
            const float kpa = clampf (h.kpa * accent * shape * shakes * swells * (1.0f + h.hit) * (1.0f + (harp ? 0.42f : 0.16f) * deep * wave), 0.0f, 4.5f);
            // Its pitch: a bend is the finger's, the lips', or the pressure's own.
            float bend = n.bend, run = 0.0f; if (want.bends == (int) ReedBends::real) bend = realBend (I, n.note, bend); else if (want.bends == (int) ReedBends::natural) run = slideOn (I, n, bend);
            float goes = 0.0f;
            if (n.how.bendFrom != 0.0f && want.choice == idBluesHarp) goes += n.how.bendFrom * (1.0f - smooth ((age - n.how.bendHeld) / n.how.bendFor));
            else if (n.how.bendFrom != 0.0f) goes += n.how.bendFrom * (harp ? std::exp (-std::pow (age / n.how.bendFor, 1.6f)) : std::exp (-3.0f * age / n.how.bendFor));      // (185 slides of recorded harmonicas: .6 of a half step in 50 ms, most of it early)
            if (n.how.fall != 0.0f && n.held && e.lasts > 0.0f) goes += n.how.fall * clampf ((age - e.lasts + 0.22f) / 0.22f, 0.0f, 1.0f);
            goes += 0.01f * deep * wave * (harp ? 5.0f : 3.0f); n.sways = goes;
            float step = run;
            if (n.how.grace != 0.0f && age < 0.045f) step += n.how.grace;
            if (n.how.trill != 0.0f && age > 0.09f) step += std::fmod (age * (6.5f + 2.5f * want.frills), 1.0f) < 0.5f ? n.how.trill : 0.0f;
            if (step != n.offset) { if (run != n.ran) { n.ran = run; if (want.clicks > 0.0f) click (n.left, true, 0.5f * n.velocity, n.note + (int) run); } n.offset = step; for (int i = 0; i < n.rows; ++i) n.reed[i].change (0.6f); }
            wah = std::max (wah, n.how.wah); rough = std::max (rough, n.how.rough * (n.held ? 1.0f : 0.0f));
            const float bent = harp ? std::max (0.0f, -(bend + goes) - 0.05f) : 0.0f;                                                         // (a reed drawn down by the mouth is softer and darker)
            // (While the lips move, the reed gets less air: recorded slides are some 5 dB softer on the way than before and after.)
            float slips = 1.0f; if (want.choice == idBluesHarp) { const float at = bend + run + goes, speed = std::abs (at - n.wasAt) / dt; if (age > 0.03f) n.slides += (clampf ((speed - 2.5f) / 9.0f, 0.0f, 1.0f) - n.slides) * std::min (1.0f, dt / 0.012f); n.wasAt = at; slips = dbToGain (-5.0f * n.slides); }
            const float softer = slips * (harp ? dbToGain (-4.0f * std::min (2.0f, bent)) : bend + goes < -0.05f && want.bends != (int) ReedBends::free && I.family != ReedFamily::electric ? dbToGain (-3.0f * std::min (2.0f, -(bend + goes))) : 1.0f);
            float own[2][kBlock]; std::fill (own[0], own[0] + block, 0.0f); bool any = false, boxedHere = false; if (n.in != 0) std::fill (own[1], own[1] + block, 0.0f);
            const bool open = n.held; const float ring = 1.0f; (void) ring;
            for (int i = 0; i < n.rows; ++i)
            {
                auto& t = n.reed[i]; if (! t.isLive()) continue;
                ReedAsked ask; const float key = (float) n.reedKey[i] + n.offset;
                const float sinks = nature.sinks * (0.7f + 0.5f * clampf ((60.0f - key) / 24.0f, -0.8f, 1.6f)) * (kpa - 1.0f);
                ask.midi = key + n.tuned[i] + bend + goes + n.modBend + want.tune - 0.01f * sinks; ask.kpa = kpa; ask.open = open; ask.unrest = life; ask.quick = n.left ? kLeftSpeaks : 1.0f; if (want.choice == idTransistor || want.choice == idTubeAccordion) ask.tab = electricTab (rowsOf (n));
                const bool synthRow = want.choice == idSynthAccordion && n.row[i] != rowMiddle; if (synthRow) { ask.tab = 2.0f; ask.midi += 0.01f * sinks; ask.unrest = 0.15f * life; }      // (its module stands in tune whatever the bellows do)
                ask.bright = n.bright[i] + 2.2f * (want.bright - 0.5f) + 1.2f * (n.timbre - 0.5f) + 0.35f * n.modBright - 0.45f * std::min (2.0f, bent);
                if (want.choice == idBluesHarp) ask.bright += kHarpBright + kHarpOpens * clampf (std::log2 (std::max (0.1f, kpa)), -1.5f, 1.8f);          // (the harder it is blown, the more treble)
                ask.gain = n.level[i] * kGain * n.share * rowGain (n, i);
                const bool in = ((n.in >> n.row[i]) & 1) != 0; boxedHere = boxedHere || in;
                #if defined (PELIMANNI_WORKED_OUT_REEDS)
                t.render (nature, ask, key, own[in ? 1 : 0], block);
#else
                t.render (synthRow ? moduleNature : nature, ask, key, synthRow ? (int) ReedWaves::transistor : reedSet (I, want.choice, n.row[i]), 0, own[in ? 1 : 0], block);
#endif
                any = true;
            }
            if (! any) { if (! n.held || age > 0.5f) { n.on = false; n.held = false; } continue; }
            const float swing = n.reed[0].getSwing(); n.loud = n.held ? 20.0f * std::log10 (std::max (1.0e-5f, swing * std::sqrt (std::max (0.0f, kpa)))) : n.loud - dt * 400.0f;
            flowing[n.left ? 1 : 0] += n.held ? std::min (1.5f, kpa) : 0.0f; leftUsed = leftUsed || n.left; boxed = boxed || boxedHere;
            filter (n, own, boxedHere);
            const float share = hybridShare (want.start, age, want.startTime, true), g = n.volume * n.modGain * share * softer; float gl, gr; equalPowerPan (clampf (0.7f * n.pan + n.expression.pan, -1.0f, 1.0f), gl, gr);
            if (age <= dt * 1.5f) { n.gainL = g * gl; n.gainR = g * gr; }
            const float dl = (g * gl - n.gainL) / (float) block, dr = (g * gr - n.gainR) / (float) block; float al = n.gainL, ar = n.gainR; auto* to = bus[n.left ? 1 : 0];
            for (int i = 0; i < block; ++i) { al += dl; ar += dr; to[0][i] += al * own[0][i]; to[1][i] += ar * own[0][i]; }
            if (boxedHere) { al = n.gainL; ar = n.gainR; for (int i = 0; i < block; ++i) { al += dl; ar += dr; chest[0][i] += al * own[1][i]; chest[1][i] += ar * own[1][i]; } }
            n.gainL = g * gl; n.gainR = g * gr;
        }
        // ---- Air and wood ---------------------------------------------------------
        for (int s = 0; s < 2; ++s)
        {
            auto& h = hand[one ? 0 : s]; const float level = kGain * 0.0048f * dbToGain (40.0f * (want.air - 0.35f) + nature.airs - 17.0f * nature.breath) * (want.air > 0.001f ? 1.0f : 0.0f) * std::sqrt (std::min (6.0f, flowing[s])) * h.kpa * (1.0f + 3.0f * h.hit);
            const float step = (level - airNow[s]) / (float) block, k1 = 1.0f - std::exp (-kTwoPi * (one && nature.airs > 0.0f ? 4200.0f : 1500.0f) / sr), k2 = 1.0f - std::exp (-kTwoPi * (one && nature.airs > 0.0f ? 900.0f : 160.0f) / sr);
            if (level > 1.0e-7f || airNow[s] > 1.0e-7f) for (int i = 0; i < block; ++i) { airNow[s] += step; hiss1[s] += k1 * (rng.nextBipolar() - hiss1[s]); hiss2[s] += k2 * (hiss1[s] - hiss2[s]); const float v = 6.0f * airNow[s] * (hiss1[s] - hiss2[s]); bus[s][0][i] += (s == 1 ? 1.2f : 0.8f) * v; bus[s][1][i] += (s == 1 ? 0.8f : 1.2f) * v; }
            airNow[s] = level;
        }
        // ---- The tone chamber, the case ----------------------------------------------
        if (boxed || boxedFor > 0) { boxedFor = boxed ? 40 : boxedFor - 1; static constexpr float kBox[kBodyPoints] { 1.0f, 1.0f, 1.5f, 2.0f, 2.0f, 1.0f, -1.0f, -4.0f, -8.0f, -13.0f, -18.0f, -22.0f }; box.set (kBox, block); box.process (chest[0], chest[1], block); for (int i = 0; i < block; ++i) { bus[0][0][i] += chest[0][i]; bus[0][1][i] += chest[1][i]; } }
        body[0].set (curve, block); body[0].process (bus[0][0], bus[0][1], block);
        if (leftUsed || leftFor > 0)
        {
            leftFor = leftUsed ? 40 : leftFor - 1; float low[kBodyPoints]; for (int i = 0; i < kBodyPoints; ++i) low[i] = curve[i] - (i > 7 ? 1.5f * (float) (i - 7) : 0.0f);      // (the left hand's reeds sound into the bellows, and out through a few holes)
            body[1].set (low, block); body[1].process (bus[1][0], bus[1][1], block);
        }
        float dry[2][kBlock]; for (int c = 0; c < 2; ++c) for (int i = 0; i < block; ++i) dry[c][i] = bus[0][c][i] + bus[1][c][i];
        for (auto& k : clack)
        {
            if (k.a < 1.0e-5f) continue;
            const float g = want.clicks * want.clicks * 2.0f, l = k.left ? 1.25f : 0.75f, r = 2.0f - l;
            for (int i = 0; i < block; ++i) { const float t = k.c * k.wc - k.s * k.ws; k.s = k.s * k.wc + k.c * k.ws; k.c = t; k.low += 0.35f * (rng.nextBipolar() - k.low); k.a *= k.fall; const float v = g * k.a * (k.s + k.noise * k.low); dry[0][i] += l * v; dry[1][i] += r * v; }
        }
        if (harp) hands (dry, wah);
        if (harp || ampNow > 0.0f) amplifier (dry, rough);
        room (dry);
    }

    /** Whose recorded reeds a row has. No two rows of an instrument have the same ones, and no two instruments have them in the same places. */
    static int reedSet (const ReedInstrument& I, int who, int row) noexcept
    {
        if (I.family == ReedFamily::melodica) return ReedWaves::melodica;
        if (I.family == ReedFamily::harmonica && who != idBassHarp) return ReedWaves::harmonica;
        if (who == idTransistor || who == idTubeAccordion) return who == idTransistor ? ReedWaves::transistor : ReedWaves::tube;
        static constexpr int kSet[kReedRows] { 1, 0, 1, 2, 2, 0 }; return (kSet[row] + who) % 3;
    }

    static constexpr ReedNature moduleNature = nature (0.0f, 0.007f, 0.0f, -80.0f);
    static int rowsOf (const Note& n) noexcept { int r = 0; for (int i = 0; i < n.rows; ++i) r |= 1 << n.row[i]; return r; }
    /** The tabs of an electric accordion: a single row is a flute, two rows are reedy, all of them something between. */
    static float electricTab (int rows) noexcept { using namespace reeds; return rows == rL || rows == rM || rows == rH ? 0.0f : rows == (rM | rS) ? 3.0f : rows == (rM | rH) ? 2.5f : rows == (rL | rM) ? 1.6f : 2.0f; }

    /** How loud a row is beside the others. */
    static float rowGain (const Note& n, int i) noexcept
    {
        static constexpr float kRow[kReedRows] { 1.0f, 1.0f, 0.85f, 0.85f, 0.6f, 1.0f };
        return kRow[n.row[i]] * (n.rows > 1 ? 1.25f / std::sqrt ((float) n.rows) : 1.0f);
    }

    /** How far a reed of this instrument can be bent there: an accordion's by the finger and the bellows, 10 to 35 cents and only down, not at all in the top octave; a harmonica's down
        towards the other reed of its hole; a bandoneon's by pressure alone. */
    static float realBend (const ReedInstrument& I, int note, float asked) noexcept
    {
        const auto toward = [] (float x, float most) { return -most * std::tanh (-x / std::max (0.01f, most)); };
        if (I.family == ReedFamily::electric) return asked;
        if (I.family == ReedFamily::harmonica || I.family == ReedFamily::melodica)
        {
            const float most = I.family == ReedFamily::melodica ? 0.4f : note < 62 ? 1.6f : note < 74 ? 2.6f : note < 86 ? 1.2f : 0.5f;
            return asked < 0.0f ? toward (asked, most) : 0.15f * std::tanh (asked);
        }
        if (note >= 84) return 0.0f;
        const float most = 0.10f + 0.25f * clampf ((84.0f - (float) note) / 36.0f, 0.0f, 1.0f);
        return asked < 0.0f ? toward (asked, most) : 0.0f;
    }

    /** A slide as a player of this instrument makes it. bend: where the note is asked to go (a slide note, the wheel); it becomes what is left of that for the
        reed that sounds. Returns how many keys away that reed is.
        A mouth draws a reed down as far as its hole lets it, and takes the next hole for more; whoever comes from below meets each reed bent and lets it rise.
        A finger cannot: a reed of an accordion sags by a third of a half step at most, so whatever is farther is a run over the keys, white ones on a piano
        keyboard and every one on buttons. A slide that comes to rest always rests on the note that was asked for. */
    /** How long a player's slide takes, in seconds (170 slides of recorded harps: .07 to .13, some longer the farther it goes; at leisure where the note is long). */
    float slideFor (float far, float lasts) noexcept { const float t = (0.07f + 0.05f * std::abs (far)) * (1.0f + 0.3f * rng.nextBipolar()) * (1.0f + 1.4f * clampf ((lasts - 0.4f) / 0.9f, 0.0f, 1.0f)); return lasts > 0.0f ? std::min (t, 0.55f * lasts) : t; }
    /** A note that is bent into. As often as not a player lands on the bent note, stays there, and lets it go: the note says two things. In a short one there is only the scoop. */
    void lips (Read& r, float lasts) noexcept
    {
        const float dice = rng.nextUnipolar(), size = rng.nextUnipolar();
        if (lasts > 0.32f && dice < 0.6f) { r.bendFrom = -(0.75f + 0.45f * size) * clampf (-r.bendFrom / 0.72f, 0.5f, 1.4f); r.bendHeld = lasts * (0.16f + 0.24f * rng.nextUnipolar()); r.bendHeld = std::min (r.bendHeld, 0.5f); }
        else r.bendHeld = 0.015f * size;
        r.bendFor = slideFor (r.bendFrom, lasts);
    }
    static float smooth (float x) noexcept { x = clampf (x, 0.0f, 1.0f); return x * x * (3.0f - 2.0f * x); }
    /** The tremolo of a harp comes from the throat: it starts slowly, runs a little faster as the note goes on, never beats quite evenly, and it is
        dips in the air more than a wave (recorded players: 4 to 8 a second, 1 to 4 dB of loudness, and only 3 to 9 cents of pitch). */
    float throat (Note& n, float age, float deep, float) noexcept
    {
        if (deep <= 0.0f) { n.beats = 0.25f; return 0.0f; }
        n.uneven += (0.9f * rng.nextBipolar() * std::sqrt (dt) * 3.0f) - n.uneven * dt * 3.0f;
        n.beats += dt * want.vibRate * (0.86f + 0.24f * smooth (age / 2.2f) + 0.10f * n.blooms * 0.6f) * (1.0f + 0.16f * clampf (n.uneven, -1.5f, 1.5f)); n.beats -= std::floor (n.beats);
        const float up = 0.5f + 0.5f * std::sin (kTwoPi * n.beats); return 2.0f * std::pow (up, 0.6f) - 1.2f;
    }
    static float slideOn (const ReedInstrument& I, Note& n, float& bend) noexcept
    {
        const float asked = bend, moves = asked - n.target; n.target = asked;
        if (I.family == ReedFamily::electric) return 0.0f;                                     // (oscillators slide as they are told)
        if (const float most = I.family == ReedFamily::harmonica ? mouthBend (I, n.note + (int) n.key0) : 0.0f; most >= 1.0f)
        {
            const float rel = asked - n.key0;
            if (rel > 0.15f) n.key0 = std::ceil (asked - 0.04f); else if (rel < -most - 0.04f) n.key0 = std::ceil (asked - 0.04f);
            // (Pitch follows the lips, in one curve from one rest to the other: recorded players have no steps on the way. It leaned on every half step before, and sounded like a keyboard.)
            bend = std::min (0.15f, asked - n.key0);
            return n.key0;
        }
        const bool resting = std::abs (moves) < 0.0004f; const float rel = asked - n.key0;
        if (rel > 0.55f || rel < -0.62f || (resting && std::abs (rel) > 0.45f))
        {
            const float to = std::round (asked); const bool buttons = I.family == ReedFamily::bandoneon || I.reg == reeds::bayan || I.reg == reeds::musette || I.reg == reeds::folk || I.reg == reeds::garmon || I.reg == reeds::single || I.family == ReedFamily::harmonica;
            const int pc = ((n.note + (int) to) % 12 + 12) % 12; const bool black = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
            if (buttons || ! black || resting) n.key0 = to;
        }
        bend = realBend (I, n.note + (int) n.key0, asked - n.key0);
        return n.key0;
    }
    /** How far a mouth can draw this reed down. Two reeds that sound together (tremolo, octaves, chords) hardly bend, the big ones of a bass harmonica not at all. */
    static float mouthBend (const ReedInstrument& I, int note) noexcept
    {
        if (I.reg == reeds::tremolo || I.reg == reeds::octave) return 0.3f;
        return I.reg == reeds::slide ? 1.0f : note < 62 ? 1.6f : note < 74 ? 2.6f : note < 86 ? 1.2f : 0.5f;
    }

    /** Cutoff and Type (ToneFilter.h): a low-pass rests as long as Cutoff stands where the preset has it. */
    void filter (Note& n, float (&x)[2][kBlock], bool two) noexcept
    {
        const auto& f = want.filter; const float home = f.homeHz > 0.0f ? f.homeHz : f.cutoffHz, moved = std::log2 (std::max (10.0f, f.cutoffHz) / std::max (10.0f, home));
        const bool rests = isLowpass (f.type) && moved > -0.01f; const float goal = rests ? 0.0f : 1.0f; if (rests && n.filterMix <= 0.0f) return;
        const float pitch = (float) n.note + n.bend, noteHz = midiNoteToHz (pitch), octaves = n.octaves + f.keyTrack * (pitch - 60.0f) * (1.0f / 12.0f); float hz;
        if (isLowpass (f.type))
        {
            const float down = clampf (std::log (std::max (40.0f, f.cutoffHz) / 40.0f) / std::max (0.1f, std::log (home / 40.0f)), 0.0f, 1.0f), in = clampf (-moved, 0.0f, 1.0f);
            const float env = f.envelopeOctaves > 0.0f ? (n.envelope - 1.0f) * f.envelopeOctaves : n.envelope * f.envelopeOctaves;
            hz = 60.0f * std::pow (200.0f, down) * std::exp2 (in * (octaves + env + (n.velocity - 1.0f) * f.velocityOctaves) + (1.0f - in) * 1.5f);
        }
        else hz = f.cutoffHz * std::exp2 (octaves + n.envelope * f.envelopeOctaves + n.velocity * f.velocityOctaves);
        const float at = filterStandsAt (f.type, hz, noteHz, sr), k0 = filterRing (f.type, f.resonance), g = std::tan (kPi * at / sr), lift = filterLift (f.type, at, noteHz) * (isLowpass (f.type) ? dbToGain (1.2f * clampf (std::log2 (1500.0f / at), 0.0f, 5.0f)) : 1.0f);
        const int stages = f.type == (int) FilterType::lowpass24 ? 2 : 1; const float a = 1.0f / (1.0f + g * (g + k0)), b = 1.0f / (1.0f + g * (g + kFilterSecond)), step = dt / 0.012f / (float) block; float mix = n.filterMix;
        for (int c = 0; c < (two ? 2 : 1); ++c)
        {
            mix = n.filterMix; auto& z = n.z[c];
            for (int i = 0; i < block; ++i)
            {
                const float in = x[c][i]; float y = in;
                for (int s = 0; s < stages; ++s)
                {
                    const float k = s == 0 ? k0 : kFilterSecond, a1 = s == 0 ? a : b, v3 = y - z[2 * s + 1], v1 = a1 * (z[2 * s] + g * v3), v2 = z[2 * s + 1] + g * v1; z[2 * s] = 2.0f * v1 - z[2 * s]; z[2 * s + 1] = 2.0f * v2 - z[2 * s + 1];
                    y = isLowpass (f.type) ? v2 : f.type == (int) FilterType::bandpass ? k * v1 : f.type == (int) FilterType::highpass ? y - k * v1 - v2 : y - k * v1;
                }
                mix = goal > mix ? std::min (goal, mix + step) : std::max (goal, mix - step); x[c][i] = in + mix * (lift * y - in);
            }
        }
        n.filterMix = mix;
    }

    /** Two hands around a harmonica: cupped they keep the treble in and boom, open they let it out. */
    void hands (float (&x)[2][kBlock], float wah) noexcept
    {
        const float wave = wah > 0.0f ? wah * 0.5f * (0.5f + 0.5f * std::sin (kTwoPi * (vibPhase - 0.25f))) : 0.0f, open = clampf (want.hands - wave, 0.0f, 1.0f); handsNow += (open - handsNow) * (1.0f - std::exp (-dt / 0.015f));
        static constexpr float kCup[kBodyPoints] { 0.0f, 1.0f, 3.0f, 6.0f, 7.0f, 4.0f, -2.0f, -8.0f, -12.0f, -15.0f, -18.0f, -20.0f }; float curve[kBodyPoints]; const float shut = clampf (1.0f - 2.0f * handsNow, 0.0f, 1.0f), wide = clampf (2.0f * handsNow - 1.0f, 0.0f, 1.0f);
        for (int i = 0; i < kBodyPoints; ++i) curve[i] = shut * kCup[i] + wide * (i > 6 ? 1.2f : i < 4 ? -1.0f : 0.0f);
        if (want.choice == idBluesHarp)      // (the harder it is blown, the more treble: 2 dB more at an even breath, 7 at a hard one, and less than it had when it is soft)
        {
            const float blown = clampf (std::log2 (std::max (0.1f, hand[0].kpa)), -1.2f, 1.6f), treble = 2.0f + (blown > 0.0f ? 3.4f : 2.6f) * blown;
            for (int i = 6; i < kBodyPoints; ++i) curve[i] += (i == 6 ? 0.5f : 1.0f) * treble;
        }
        cup.set (curve, block); cup.process (x[0], x[1], block);
    }

    /** A bullet microphone into a small tube amplifier. */
    void amplifier (float (&x)[2][kBlock], float rough) noexcept
    {
        const float to = clampf (want.amp + 0.25f * rough, 0.0f, 1.0f), from = ampNow; if (to <= 0.0f && from <= 0.0005f) { ampNow = 0.0f; return; }
        ampNow += (to - ampNow) * (1.0f - std::exp (-dt / 0.02f)); const float step = (ampNow - from) / (float) block; float a = from; const float kl = 1.0f - std::exp (-kTwoPi * 180.0f / sr), kh = 1.0f - std::exp (-kTwoPi * 4200.0f / sr);
        float y[kBlock];
        for (int i = 0; i < block; ++i)
        {
            a += step; const float in = 0.5f * (x[0][i] + x[1][i]); ampLow += kl * (in - ampLow); const float drive = 3.0f + 34.0f * a * a, v = drive * (in - 0.6f * ampLow) + 0.18f * a;
            const float bent = fastTanh (v) + 0.12f * fastTanh (2.5f * v); ampDc += 0.0008f * (bent - ampDc); ampHigh += kh * (bent - ampDc - ampHigh); y[i] = ampHigh * 0.30f * (1.0f - 0.45f * a);
        }
        static constexpr float kCab[kBodyPoints] { 1.0f, 2.0f, 2.0f, 0.0f, -1.0f, 1.0f, 3.0f, 4.0f, 2.0f, -6.0f, -16.0f, -24.0f }; cab.set (kCab, block); cab.process (y, nullptr, block);
        a = from; for (int i = 0; i < block; ++i) { a += step; const float w = std::min (1.0f, 4.0f * a); x[0][i] += w * (y[i] - x[0][i]); x[1][i] += w * (y[i] - x[1][i]); }
    }

    /** Where it is played: a chair near the microphones, and the walls around it. */
    void room (const float (&x)[2][kBlock]) noexcept
    {
        const float wetTo = std::sqrt (clampf (want.room, 0.0f, 1.0f)); if (wetNow < 0.0f) wetNow = wetTo;
        if (std::abs (want.room - stoodFor) > 0.049f || stoodFor < 0.0f)
        {
            stoodFor = want.room; const float size = 0.35f + 0.65f * want.room; const StagePlace::Hall hall { -11.0f * size, 11.0f * size, 14.0f * size, 9.0f * size, { 1.0f, 0.62f, 0.62f, 0.55f, 0.5f, 0.36f, 0.36f, 0.3f } }; float heard[2] {};
            for (int i = 0; i < 2; ++i) places[(size_t) i].stand (i == 0 ? -0.35f : 0.35f, 1.6f + 6.0f * want.room, 0.4f, hall, sr, 1.0f, heard);
        }
        const float dryGain = 1.0f - 0.6f * wetNow, wet = 0.8f * wetNow;
        for (int c = 0; c < 2; ++c) for (int i = 0; i < block; ++i) outBuf[c][i] += dryGain * x[c][i];
        if (wetNow > 0.001f) for (int i = 0; i < block; i += kControlBlock) { float l[kControlBlock] {}, r[kControlBlock] {}; for (int c = 0; c < 2; ++c) places[(size_t) c].process (x[c] + i, duller, mask, at + (size_t) i, l, r, kControlBlock); for (int k = 0; k < kControlBlock; ++k) { outBuf[0][i + k] += wet * l[k]; outBuf[1][i + k] += wet * r[k]; } }
        if (want.chamber > 0.0f || ringing > 0.0f)
        {
            ringing += (want.chamber - ringing) * (1.0f - std::exp (-dt / 0.012f)); if (ringing < 1.0e-4f && want.chamber <= 0.0f) { ringing = 0.0f; chamber.reset(); }
            float all[kBlock]; for (int i = 0; i < block; ++i) all[i] = 0.7f * (x[0][i] + x[1][i]); chamber.process (all, 0.55f * ringing, outBuf[0], outBuf[1], block);
        }
        wetNow += (wetTo - wetNow) * (1.0f - std::exp (-dt / 0.03f)); at += (size_t) block;
    }

    std::unique_ptr<std::array<Note, kNotes>> notes; std::array<Hand, 2> hand; std::array<Clack, 6> clack; std::array<Color, 16> colors; std::array<StagePlace, 2> places; std::array<BodyCurve, 2> body; BodyCurve box, cup, cab; Chamber chamber;
    ReedParams want; Random rng; float sr = 48000.0f, dt = 0.001f, duller = 0.3f, wetNow = -1.0f, stoodFor = -1.0f, breath = 0.7f, wheel = 0.0f, bellowsAt = 0.4f, shakeAt = 0.0f, endless = 0.0f, vibPhase = 0.0f, handsNow = 0.5f, ampNow = 0.0f, ampLow = 0.0f, ampHigh = 0.0f, ampDc = 0.0f, ringing = 0.0f;
    float hiss1[2] {}, hiss2[2] {}, airNow[2] {}; bool breathUsed = false; int block = 16, have = 0, tail = 0, boxedFor = 0, leftFor = 0; size_t mask = 0, at = 0; uint64_t ages = 0; double clock = 0.0;
    float outBuf[2][kBlock] {};
};

} // namespace pelimanni::dsp
