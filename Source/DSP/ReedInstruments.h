/*
  ==============================================================================
    Pelimanni - ReedInstruments.h

    WHICH INSTRUMENTS THERE ARE, and what each of them has: its range, its rows
    of reeds, the registers that open them, and how its reeds behave.

    A ROW is one reed for every key. The rows of an accordion have names by their
    height, as organ pipes do:
        low   (16')  an octave under the key
        middle (8')  at the key
        sharp, flat  at the key too, a few cents beside it: together they beat
        high  (4')   an octave over it
    Any row can speak through the tone chamber, a wooden box that takes the edge off.
  ==============================================================================
*/
#pragma once

#include "DspUtils.h"
#include <cstdint>

namespace pelimanni::dsp
{

enum ReedRow : int { rowLow = 0, rowMiddle, rowSharp, rowFlat, rowHigh, rowDeep, kReedRows };
inline constexpr int kReedRowSemis[kReedRows] { -12, 0, 0, 0, 12, -24 };

/** The bass buttons of an accordion: every row has only twelve reeds, one octave above the other. The rows of every register but Deep begin at G2, the
    octave the basses of the Tunebook are written in, and the reeds of the chords (from kChordReeds up) follow right above. So a button sounds in all of its
    octaves at once, and never below what is written. (They began at A1 before: far too low to the owner's ear.) The row of Deep still does. */
inline constexpr int kBassReeds = 43, kChordReeds = 55;
inline constexpr int bassReed (int note, int row) noexcept
{
    if (row == rowDeep) return 33 + ((note - 33) % 12 + 12) % 12;
    return kBassReeds + ((note - kBassReeds) % 12 + 12) % 12 + (row == rowLow ? 0 : row == rowHigh ? 24 : 12);
}

inline constexpr uint8_t rL = 1 << rowLow, rM = 1 << rowMiddle, rS = 1 << rowSharp, rF = 1 << rowFlat, rH = 1 << rowHigh, rD = 1 << rowDeep;

/** What a register opens. in: rows that speak through the tone chamber. */
struct ReedRegister { const char* name; uint8_t rows, in; };

enum class ReedFamily : int { accordion = 0, bandoneon, harmonica, melodica, electric };

/** How a reed behaves. Everything at middle C; what the key makes of it is in ReedVoice.h. */
struct ReedNature
{
    float soft = 0.16f;          // how gently the slot opens and closes: small is bright
    float rest = 0.25f;          // how far the tongue stands above its slot, against its swing at 1 kPa
    float lean = 0.35f;          // how much freer the air goes on one side of the slot
    float sinks = 4.0f;          // cents that it falls with every kPa
    float starts = 0.030f;       // seconds until it is there at 1 kPa
    float opens = 0.5f;          // how much brighter it gets with pressure
    float unrest = 1.0f;         // how much its overtones move while it is held, against an accordion's
    float airs = 0.0f;           // dB: how much more of the air is heard beside it
    float breath = 0.0f;         // blown, not pumped: the breath stirs every overtone (a harmonica 1), and then the pitch is still
};

/** The body: dB at twelve frequencies, 120 Hz and up, each half as high again as the one before (see BodyCurve). */
inline constexpr int kBodyPoints = 12;

constexpr ReedNature nature (float sinks, float starts, float unrest, float airs) noexcept { ReedNature n; n.sinks = sinks; n.starts = starts; n.unrest = unrest; n.airs = airs; return n; }

struct ReedInstrument
{
    const char* id; const char* name; ReedFamily family;
    int low, high;                                       // the keys of the right hand (or of all of it)
    int registers; const ReedRegister* reg; int first;   // and the register it starts with
    int leftLow, leftHigh, leftRegisters; const ReedRegister* left;
    float beats;                                         // cents between middle and sharp at A4
    float oneBreath;                                     // 1: one player's mouth or one hand blows all of it. 0: each hand has air of its own
    ReedNature nature;
    float body[kBodyPoints];
};

namespace reeds
{
    inline constexpr ReedRegister piano[] {
        { "Master",    rL | rM | rS | rF | rH, 0 }, { "Bassoon",   rL, 0 },           { "Clarinet",  rM, 0 },            { "Piccolo",   rH, 0 },
        { "Bandoneon", rL | rM, 0 },                { "Violin",    rM | rS, 0 },      { "Musette",   rM | rS | rF, 0 },  { "Accordion", rL | rM | rS, 0 },
        { "Oboe",      rM | rH, 0 },                { "Organ",     rL | rH, 0 },      { "Harmonium", rL | rM | rH, 0 },  { "Celeste",   rM | rS | rH, 0 } };
    inline constexpr ReedRegister musette[] {
        { "Musette",   rM | rS | rF, 0 },           { "Sharp pair", rM | rS, 0 },     { "Flat pair", rM | rF, 0 },       { "Single",    rM, 0 },
        { "Full",      rL | rM | rS | rF, 0 },      { "Low",       rL, 0 } };
    inline constexpr ReedRegister bandoneon[] { { "Both reeds", rM | rH, 0 }, { "Low reed", rM, 0 }, { "High reed", rH, 0 } };
    inline constexpr ReedRegister bayan[] {
        { "Tutti",     rL | rM | rS | rH, rL | rM },  { "Bassoon",  rL, rL },           { "Clarinet", rM, rM },            { "Open clarinet", rS, 0 },
        { "Piccolo",   rH, 0 },                     { "Two flutes", rL | rM, rL | rM }, { "Organ",   rL | rH, rL },         { "Open",      rS | rH, 0 },
        { "Oboe",      rM | rH, rM },               { "Harmonium", rL | rM | rH, rL | rM } };
    inline constexpr ReedRegister jazz[] {
        { "Bassoon",   rL, rL },                    { "Bandoneon", rL | rM, rL | rM },  { "Clarinet", rM, rM },            { "Double",    rM | rS, rM },
        { "Harmonium", rL | rM | rH, rL | rM },     { "Accordion", rL | rM | rS, rL | rM }, { "Master", rL | rM | rS | rH, rL | rM }, { "Organ", rL | rH, rL } };
    inline constexpr ReedRegister folk[] { { "Two rows", rM | rS, 0 }, { "All stops", rL | rM | rS | rH, 0 }, { "One row", rM, 0 }, { "Low and middle", rL | rM, 0 }, { "Middle and high", rM | rH, 0 } };
    inline constexpr ReedRegister single[] { { "Reed", rM, 0 } };
    inline constexpr ReedRegister tremolo[] { { "Both reeds", rM | rS, 0 }, { "One reed", rM, 0 } };
    inline constexpr ReedRegister octave[] { { "Both reeds", rM | rH, 0 }, { "One reed", rM, 0 } };
    inline constexpr ReedRegister slide[] { { "Reed", rM, 0 }, { "Octaves", rM | rH, 0 } };
    inline constexpr ReedRegister garmon[] { { "Two rows", rM | rS, 0 }, { "One row", rM, 0 }, { "Three rows", rM | rS | rF, 0 } };
    inline constexpr ReedRegister electric[] {
        { "All stops", rL | rM | rH, 0 },           { "Flute 16",  rL, 0 },           { "Flute 8",   rM, 0 },            { "Flute 4",   rH, 0 },
        { "Reedy 8",   rM | rS, 0 },                { "Full 16",   rL | rM, 0 },      { "Bright",    rM | rH, 0 } };

    // Late 1970s: the middle row is reeds, the others are the synth module in the same case
    inline constexpr ReedRegister module[] {
        { "Reeds and synth", rL | rM | rH, 0 },     { "Reeds",     rM, 0 },           { "Synth 16",  rL, 0 },            { "Synth 8",   rS, 0 },
        { "Synth 4",   rH, 0 },                     { "Synth full", rL | rS | rH, 0 }, { "Reeds and 16", rL | rM, 0 },   { "Reeds and 8", rM | rS, 0 } };

    // The left hand: the basses, or both reeds of a bandoneon
    inline constexpr ReedRegister bass[] { { "Full", rL | rM | rH, 0 }, { "Soft", rL | rM, 0 }, { "Deep", rD | rL, 0 }, { "Tenor", rM | rH, 0 }, { "One reed", rL, 0 } };
    inline constexpr ReedRegister freeBass[] { { "Two reeds", rM | rH, 0 }, { "One reed", rM, 0 }, { "Full", rL | rM | rH, 0 } };
    template <int N> constexpr int many (const ReedRegister (&)[N]) { return N; }
}

/** New ones only at the end: sounds store the place in the list. */
enum ReedId : int { idPianoAccordion = 0, idMusette, idBandoneon, idBayan, idBluesHarp, idChromatic, idTransistor,
                    idJazzAccordion, idDiatonic, idConcertina, idGarmon, idTremoloHarp, idBassHarp, idChordHarp, idMelodica,
                    idTubeAccordion, idSynthAccordion, idDigitalAccordion, kReedInstruments };

inline const ReedInstrument* reedInstruments() noexcept
{
    using namespace reeds;
#define PELIMANNI_REG(x) many (x), x
    static const ReedInstrument all[kReedInstruments]
    {
        { "piano",     "Piano Accordion",         ReedFamily::accordion, 53, 93, PELIMANNI_REG (piano), 7,     28, 64, PELIMANNI_REG (bass), 14.0f, 0.0f, nature (4.0f, 0.03f, 1.0f, 0.0f), {} },
        { "musette",   "French Musette",          ReedFamily::accordion, 55, 97, PELIMANNI_REG (musette), 0,   28, 64, PELIMANNI_REG (bass), 21.0f, 0.0f, nature (4.0f, 0.026f, 1.0f, 0.0f), { -3.0f, -2.0f, -1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 2.0f, 2.0f, 2.0f, 1.0f, 0.0f } },
        { "bandoneon", "Bandoneon",               ReedFamily::bandoneon, 57, 95, PELIMANNI_REG (bandoneon), 0, 36, 71, PELIMANNI_REG (bandoneon), 0.0f, 0.0f, nature (7.0f, 0.024f, 1.2f, 3.0f), { -4.0f, -1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 4.0f, 4.0f, 3.0f, 1.0f, -2.0f, -6.0f } },
        { "bayan",     "Concert Bayan",           ReedFamily::accordion, 40, 103, PELIMANNI_REG (bayan), 5,    28, 85, PELIMANNI_REG (freeBass), 0.0f, 0.0f, nature (3.0f, 0.034f, 0.9f, 0.0f), { 2.0f, 2.0f, 2.0f, 1.0f, 0.0f, -1.0f, 0.0f, 1.0f, 1.0f, 0.0f, -1.0f, -2.0f } },
        { "harp",      "Blues Harp",              ReedFamily::harmonica, 55, 98, PELIMANNI_REG (single), 0,    0, 0, 0, nullptr, 0.0f, 1.0f, nature (5.0f, 0.022f, 1.8f, 13.0f), { 0.0f, 0.0f, 0.0f, -5.0f, -2.0f, -2.0f, 4.5f, 5.5f, -1.0f, -4.0f, -2.0f, 0.0f } },
        { "chromatic", "Chromatic Harmonica",     ReedFamily::harmonica, 48, 98, PELIMANNI_REG (slide), 0,     0, 0, 0, nullptr, 0.0f, 1.0f, nature (4.0f, 0.026f, 1.6f, 11.0f), { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, -2.0f, -2.0f, -3.0f, -4.0f } },
        { "transistor", "Transistor Accordion",   ReedFamily::electric,  41, 96, PELIMANNI_REG (electric), 0,  28, 64, PELIMANNI_REG (bass), 6.0f, 0.0f, nature (0.0f, 0.004f, 0.0f, -80.0f), {} },
        { "jazz",      "Jazz Accordion",          ReedFamily::accordion, 41, 93, PELIMANNI_REG (jazz), 0,      28, 64, PELIMANNI_REG (bass), 7.0f, 0.0f, nature (4.0f, 0.032f, 1.0f, 0.0f), { 2.0f, 2.0f, 2.0f, 1.0f, 1.0f, 0.0f, -1.0f, -2.0f, -3.0f, -4.0f, -6.0f, -8.0f } },
        { "diatonic",  "Diatonic Accordion",      ReedFamily::accordion, 48, 91, PELIMANNI_REG (folk), 0,      33, 64, PELIMANNI_REG (bass), 17.0f, 1.0f, nature (5.0f, 0.022f, 1.2f, 2.0f), { -4.0f, -3.0f, -1.0f, 0.0f, 1.0f, 2.0f, 2.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f } },
        { "concertina", "Concertina",             ReedFamily::accordion, 48, 96, PELIMANNI_REG (single), 0,    0, 0, 0, nullptr, 0.0f, 1.0f, nature (3.0f, 0.02f, 1.2f, 2.0f), { -10.0f, -6.0f, -2.0f, -4.0f, 1.0f, 1.0f, 0.0f, 4.0f, 3.0f, 0.0f, -3.0f, -6.0f } },
        { "garmon",    "Garmon",                  ReedFamily::accordion, 50, 91, PELIMANNI_REG (garmon), 0,    33, 64, PELIMANNI_REG (bass), 11.0f, 1.0f, nature (5.0f, 0.022f, 1.2f, 2.0f), { -4.0f, -2.0f, 0.0f, 1.0f, 1.0f, 1.0f, 2.0f, 3.0f, 2.0f, 0.0f, -1.0f, -2.0f } },
        { "tremolo",   "Tremolo Harmonica",       ReedFamily::harmonica, 55, 96, PELIMANNI_REG (tremolo), 0,   0, 0, 0, nullptr, 26.0f, 1.0f, nature (4.0f, 0.026f, 1.5f, 7.0f), { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f } },
        { "bassharp",  "Bass Harmonica",          ReedFamily::harmonica, 28, 55, PELIMANNI_REG (octave), 0,    0, 0, 0, nullptr, 0.0f, 1.0f, nature (4.0f, 0.036f, 1.5f, 7.0f), { 3.0f, 3.0f, 2.0f, 1.0f, 0.0f, -2.0f, -3.0f, -4.0f, -6.0f, -8.0f, -10.0f, -12.0f } },
        { "chordharp", "Chord Harmonica",         ReedFamily::harmonica, 43, 84, PELIMANNI_REG (octave), 0,    0, 0, 0, nullptr, 0.0f, 1.0f, nature (4.0f, 0.028f, 1.6f, 11.0f), {} },
        { "melodica",  "Melodica",                ReedFamily::melodica,  48, 96, PELIMANNI_REG (single), 0,    0, 0, 0, nullptr, 0.0f, 1.0f, nature (8.0f, 0.024f, 1.4f, 0.0f), {} },
        { "tube",      "Tube Accordion",          ReedFamily::electric,  41, 96, PELIMANNI_REG (electric), 0,  28, 64, PELIMANNI_REG (bass), 8.0f, 0.0f, nature (0.0f, 0.006f, 0.0f, -80.0f), { 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, -1.0f, -2.0f, -4.0f, -7.0f, -11.0f, -15.0f } },
        { "module",    "Synth Module Accordion",  ReedFamily::electric,  41, 96, PELIMANNI_REG (module), 0,  28, 64, PELIMANNI_REG (bass), 10.0f, 0.0f, nature (3.0f, 0.026f, 0.8f, 0.0f), {} },
        { "digital",   "Digital Accordion",       ReedFamily::electric,  41, 96, PELIMANNI_REG (piano), 7,     28, 64, PELIMANNI_REG (bass), 15.0f, 0.0f, nature (3.0f, 0.022f, 0.25f, -12.0f), { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
    };
#undef PELIMANNI_REG
    return all;
}
inline constexpr int kReedChoices = 48, kReedRegisterSlots = 16;      // (room for more in the parameters)
inline const ReedInstrument& reedInstrumentAt (int choice) noexcept { return reedInstruments()[choice < 0 ? 0 : choice >= kReedInstruments ? kReedInstruments - 1 : choice]; }
inline const char* reedChoiceName (int choice) noexcept { return choice >= 0 && choice < kReedInstruments ? reedInstruments()[choice].name : "-"; }

} // namespace pelimanni::dsp
