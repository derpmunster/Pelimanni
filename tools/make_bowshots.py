#!/usr/bin/env python3
"""
Writes Source/DSP/BowshotsLibraryData.h: the Tunebook.

    python3 tools/make_bowshots.py            # writes the header
    python3 tools/make_bowshots.py --stats    # and prints what is in it

Four older phrases for any sound, four written by hand in parts (tools/bowshots_parts.py; the tests measure on them), and the tunes of
tools/tunes.py: 24 styles, every tune with a melody, chords and a bass. Songs and presets store a phrase by its number, so once a build is
out new ones are only ever added at the END. The same input always gives the same file.
"""
import os
import sys
from collections import Counter

import bowshots_parts
import tunes

TPB, BAR = 12, 48

SCALE_NAMES = ["minor", "major", "dorian", "phrygian", "mixolydian", "lydian", "harmonic", "melodic"]
SC = {n: i for i, n in enumerate(SCALE_NAMES)}
STEPS = [[0, 2, 3, 5, 7, 8, 10], [0, 2, 4, 5, 7, 9, 11], [0, 2, 3, 5, 7, 9, 10], [0, 1, 3, 5, 7, 8, 10],
         [0, 2, 4, 5, 7, 9, 10], [0, 2, 4, 6, 7, 9, 11], [0, 2, 3, 5, 7, 8, 11], [0, 2, 3, 5, 7, 9, 11]]

GENRES = list(dict.fromkeys(st["genre"] for st in tunes.STYLES))           # (as in BowshotsLibrary.h)
MOODS = ["Beautiful", "Dark", "Transcendent", "Groovy", "Melancholic"]
ROLES = ["Swell", "Progression", "Sequence", "Line", "Players"]
SWELL, PROG, SEQ, LINE = 0, 1, 2, 3
B, D, T, G, M = 0, 1, 2, 3, 4

# Spelling: semitones above the key note -> scale degree + alteration, as Bowshots stores notes

FLAT_PCS = {1, 3, 8, 10}


def semis_of(deg, scale, alt=0):
    q, r = divmod(deg, 7)
    return STEPS[scale][r] + 12 * q + alt


def spell(semi, scale):
    octave, pc = divmod(semi, 12)
    steps = STEPS[scale]
    if pc in steps:
        return steps.index(pc) + 7 * octave, 0
    for alt in ((-1, 1, 2) if pc in FLAT_PCS else (1, -1, 2)):
        for o in (octave, octave - 1, octave + 1):
            for r in range(7):
                if steps[r] + 12 * o + alt == semi:
                    return r + 7 * o, alt
    raise ValueError(f"cannot spell {semi} in {SCALE_NAMES[scale]}")


# Four older phrases for any sound (numbers 0 to 3; already in degrees)
FIRST = [
    dict(name="Melancholy", genre="Film", mood=M, role=SWELL, bars=4, scale=0, swing=0, chords="i bVI bIII bVII", written=[
        (0, 48, 0, 0, 13), (0, 48, 4, 0, 12), (0, 48, 7, 0, 12), (0, 48, 9, 0, 13),
        (48, 48, -2, 0, 12), (48, 48, 2, 0, 12), (48, 48, 5, 0, 12), (48, 48, 7, 0, 13),
        (96, 48, -5, 0, 12), (96, 48, 2, 0, 12), (96, 48, 4, 0, 12), (96, 48, 6, 0, 13),
        (144, 48, -1, 0, 13), (144, 48, 3, 0, 12), (144, 48, 6, 0, 13), (144, 48, 8, 0, 14)]),
    dict(name="Rising Harmonics", genre="Classical", mood=T, role=SEQ, bars=4, scale=1, swing=0, chords="I vi IV V", written=[
        (0, 48, 0, 0, 11), (12, 36, 4, 0, 11), (24, 24, 9, 0, 12), (36, 12, 8, 0, 13),
        (48, 48, -2, 0, 11), (60, 36, 2, 0, 11), (72, 24, 7, 0, 12), (84, 12, 6, 0, 13),
        (96, 48, -4, 0, 11), (108, 36, 0, 0, 11), (120, 24, 5, 0, 12), (132, 12, 4, 0, 13),
        (144, 48, -3, 0, 12), (156, 36, 1, 0, 12), (168, 24, 6, 0, 13), (180, 12, 5, 0, 14)]),
    dict(name="Dark Pulse", genre="Hip-Hop", mood=D, role=PROG, bars=2, scale=3, swing=30, chords="i bII", written=[
        (0, 9, 0, 0, 14), (0, 9, 2, 0, 12), (0, 9, 4, 0, 12), (0, 9, 7, 0, 13),
        (18, 6, 0, 0, 10), (18, 6, 2, 0, 9), (18, 6, 4, 0, 9), (18, 6, 7, 0, 10),
        (30, 15, 0, 0, 12), (30, 15, 2, 0, 11), (30, 15, 4, 0, 11), (30, 15, 7, 0, 12),
        (48, 9, 1, 0, 14), (48, 9, 3, 0, 12), (48, 9, 5, 0, 12), (48, 9, 8, 0, 13),
        (66, 6, 1, 0, 10), (66, 6, 3, 0, 9), (66, 6, 5, 0, 9), (66, 6, 8, 0, 10),
        (78, 18, 1, 0, 12), (78, 18, 3, 0, 11), (78, 18, 5, 0, 11), (78, 18, 8, 0, 12)]),
    dict(name="Lament", genre="Classical", mood=M, role=LINE, bars=4, scale=6, swing=0, chords="", written=[
        (0, 24, 4, 0, 12), (24, 12, 3, 0, 11), (36, 12, 2, 0, 11), (48, 36, 1, 0, 12), (84, 12, 2, 0, 10),
        (96, 24, 0, 0, 12), (120, 12, -1, 0, 11), (132, 12, 0, 0, 11), (144, 18, 2, 0, 12), (162, 6, 1, 0, 10), (168, 24, -1, 0, 12)]),
]


def in_parts():
    """The phrases for players, spelled in degrees as the others are."""
    phrases = []
    for p in bowshots_parts.PHRASES + tunes.tunes({q["name"] for q in FIRST + bowshots_parts.PHRASES}):
        scale = SC[p["scale"]]
        written, touches = [], []
        for (at, length, semi, vel, colour, touch) in p["notes"]:
            deg, alt = spell(semi, scale)
            assert -24 <= deg <= 39 and -1 <= alt <= 2 and semis_of(deg, scale, alt) == semi, (p["name"], semi, deg, alt)
            assert 0 <= at and length >= 1 and at + length <= p["bars"] * BAR, (p["name"], at, length)
            written.append((at, length, deg, alt, vel, colour))
            touches.append(touch)
        phrases.append(dict(p, mood=MOODS.index(p["mood"]), role=ROLES.index(p["role"]), scale=scale, written=written, touches=touches))
    return phrases


def write_header(phrases, path):
    rows, infos, moves, touches, touch_from, first = [], [], [], [], None, 0
    for number, p in enumerate(FIRST + phrases):
        if p.get("auto"):
            assert len(p["auto"]) <= 4 and all(-1 <= amount <= 1 for *_, amount in p["auto"]), p["name"]
            moves.append("    { %d, { %s } },   // %s" % (number, ", ".join("{ %d, %d, %d, %.2ff }" % (
                bowshots_parts.MOVES.index(what), bowshots_parts.SHAPES.index(how), bowshots_parts.TIMES.index(over), amount) for what, how, over, amount in p["auto"]), p["name"]))
        written = p["written"]
        if "touches" in p:
            touch_from = first if touch_from is None else touch_from
            touches.append("    " + " ".join("{%d,%d,%d,%d}," % t for t in p["touches"]))
        rows.append("    " + " ".join("{" + ",".join("%d" % v for v in w) + "}," for w in written))
        infos.append('    { "%s", "%s", %d, %d, %d, %d, %d, %d, %d, %d, %d, %d },' % (
            p["name"], p["chords"], GENRES.index(p["genre"]), p["mood"], p["role"], p["bars"], p["scale"], p["swing"], first, len(written), p.get("meter", 8), p.get("bpm", 120)))
        first += len(written)
    text = f"""/*
  ==============================================================================
    Pelimanni - BowshotsLibraryData.h

    GENERATED by tools/make_bowshots.py - do not edit by hand. Edit the script
    and run it again. {len(infos)} phrases, {first} notes.

    Phrases are stored by number in songs and presets: the script only ever
    adds new ones at the end.
  ==============================================================================
*/
#pragma once

namespace pelimanni::dsp
{{

namespace bowdata
{{
// at, len (ticks, 12 per beat), scale degree, alteration, loudness 1..16 (for players 1..127, and then the
// note colour and what part it is: see BowWritten)
inline const BowWritten kNotes[] = {{
{chr(10).join(rows)}
}};

// How the notes of the phrases for players are played (see BowTouch), from the first of them on
constexpr int kTouchFrom = {touch_from};
inline const BowTouch kTouches[] = {{
{chr(10).join(touches)}
}};
}} // namespace bowdata

// name, chords, genre, mood, role, bars, scale, swing, first note, number of notes, eighths in a bar of its own, tempo
inline const BowInfo kBowPhrases[] = {{
{chr(10).join(infos)}
}};

// The few phrases with automation written into them: its number, and up to four lanes (target, shape, time, amount)
inline const BowAutomation kBowAutomation[] = {{
{chr(10).join(moves)}
}};

}} // namespace pelimanni::dsp
"""
    with open(path, "w", newline="\n") as f:
        f.write(text)
    return first


def main():
    phrases = in_parts()
    everything = FIRST + phrases
    names = Counter(p["name"] for p in everything)
    assert len(names) == len(everything), [n for n, k in names.items() if k > 1]
    path = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "Source", "DSP", "BowshotsLibraryData.h")
    total_notes = write_header(phrases, path)
    print(f"wrote {path}: {len(everything)} phrases, {total_notes} notes")
    if "--stats" in sys.argv:
        for what, of in (("style", lambda p: p["genre"]), ("mood", lambda p: MOODS[p["mood"]]), ("bars", lambda p: p["bars"])):
            print("by", what, dict(Counter(of(p) for p in everything)))
        sizes = [len(p["written"]) for p in phrases]
        print(f"notes per phrase: {min(sizes)} to {max(sizes)}, {sum(sizes) / len(sizes):.0f} on average")


if __name__ == "__main__":
    main()
