# Add a choice to a list

Read this before you add an entry to any menu a host can automate, or change the order of one. Order and lists are frozen since 2026-12-31 ([D13](../DECISIONS.md)); the guard and its commands: [parameters](parameters.md).

Never insert, reorder or remove: projects hold the number of the entry. Never make a list longer: that shifts the automation of all its entries. In a list of five the fourth is 0.75; in a list of six, 0.75 is no longer the fourth.

| Spare places ("-"): put the new entry into the first one | Length | Free |
| --- | --- | --- |
| Instrument (`reedWho`), Second Instrument (`reedOther`), Case (`hybWhose`) | 48 | 30, 29, 29 |
| What a color does (`reedLane1` to `reedLane16`) | 32 | 17 |
| Ornament (`reedFrill`) | 24 | 15 |
| Synth Wave (`synthWave`) | 12 | 6 |
| Shake Rate (`reedShake`) | 12 | 7 |
| Left Hand (`reedLeft`) | 8 | 5 |
| Bends (`reedBends`) | 4 | 1 |

No choice list outside this table has a spare place: Filter Type, Chord on a Key (`hitChord`), Bellows Way, LFO shapes and divisions, matrix sources and destinations, gate rates, distortion and chorus types, delay times, routes and filters, and the Tunebook's speed, key, scale and automation lanes. They can never grow. What is new there needs **a parameter of its own at the end** ([parameters](parameters.md)), off by default.

**OPEN (Q1):** whether some of these get spare places once, before 0.1.0, as an exception to the freeze. Recommended, since nothing is released yet; the owner has not answered. Until then do not lengthen any list.

Two kinds of numbers grow at the end instead: registers of an instrument (the parameter has room for 16; the window shows 5 left ones at most) and tunes ([tunes](tunes.md)).

## Asked to show an entry first?

Keep its number and change only the order on screen: `Choice::Choice` in `Source/Plugin/Widgets.cpp` gives every menu line the entry's number plus one as its id, so the order of its `addItem` calls is free. It skips the spare places and draws a line there, and the texts in `words` are taken by the entry's number, not by its place on screen. Presets, the host's own menu and automation keep the old order.

## With the entry go

The enum and its names array together; its behavior; the clamps in `ParameterReader::read` and `Tests/PresetLoader.h` where they do not use `count`; the word lists at the top of `tools/make_presets.py` (`WHO`, `FRILL`, `LANE`, `SRC`, `DST`), if presets use it. `FRILL` and `LANE` are in the order of the enums.

**Check:** `lists` names it as added in its place; `hash_presets` is unchanged.

## A complete answer or change also covers

- **Tables beside the enum** that are read by the same number: for Shake Rate `kShakeBeats` and `kShakes`, for an instrument all of [instruments](instruments.md).
- Older builds show the new place as "-" and clamp what they do not know.
- Every page that shows the list; the words on screen if they differ from the host's (`words`, `inWords`); names in ASCII letters.
- Guide, release notes, counts in the texts; a render test that the entry does what it says; the owner's ears.
