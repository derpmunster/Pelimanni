# Status

As of 2026-12-31.

## Where things stand

- **Nothing is released yet.** `gh api repos/derpmunster/Pelimanni/releases --jq length` says how many releases there are.
- **Version in the code:** `project (Pelimanni VERSION ...)` in `CMakeLists.txt`.
- **Work goes on in `main`.** Pull request 1 (`test/frozen-lists`) has the test that guards the frozen order; these docs describe it as merged: `gh api repos/derpmunster/Pelimanni/pulls/1 --jq .merged`.
- **Builds:** packages of green runs are kept for 90 days: `gh api 'repos/derpmunster/Pelimanni/actions/runs?status=success' --jq '.workflow_runs[0].html_url'`.

## Waits for the owner

| | Question | Recommendation | Blocks |
| --- | --- | --- | --- |
| Q1 | Many lists have no spare places and can never grow (Filter Type, modulation and more). May they get some once, as an exception to the freeze? | Yes, before 0.1.0: nothing is released, so only automation made with test builds shifts | New entries there |
| Q2 | Are the last fixes right by ear: harp slides, the low harmonica, house stabs (`1d9651a`), the left hand (`3a03685`), Wobble Box and Breathing Filter (`cb77e7f`)? May 0.1.0 be released, with a reel or without? | Listen to the newest build | The release |
| Q3 | Mend the dead Cutoff (first fault below)? | Yes, before 0.1.0: `loadPresetFromXml` takes the default where a preset stores no Cutoff. Loaded sounds stay as they are | Nothing |

## Before 0.1.0

1. Answers to Q1 to Q3. If Q1 is yes, change the lists first. `write-lists` refuses changed lengths: empty `Tests/FrozenLists.txt`, run it, and look in `git diff` that only the lists you meant have changed. Record it in [DECISIONS](DECISIONS.md).
2. The reel: there is none, and its scripts still hold Vaskikas' music ([release](playbooks/release.md#the-reel)).
3. The [release steps](playbooks/release.md).

## Known limits

- **Never tried by anybody:** the Mac version in a host; MIDI controllers with real hardware; the window's keyboard in FL Studio.
- **No render test** covers the filter types, chord on a key, one shot or tail.
- **No test** compares the two mappings from parameters to the engine (`ParameterReader::read` and `Tests/PresetLoader.h`), or presets with an earlier build.
- **A pushed tag publishes at once,** without a draft.
- `LICENSE.txt` credits the measured recordings in general; no list of them is in the repository.

## Known faults, not fixed

- **Cutoff turned down does nothing on 394 of the 504 presets,** all those of reeds alone. They store none, `loadPresetFromXml` leaves the home at 0, and the engine reads that as "where Cutoff is now", so a low-pass rests. Other filter types work. Tried in the engine only. No test.
- **Texts promise per-note pan and volume in every MPE host:** `docs/RELEASE_NOTES.md`, `docs/website/page-text.md` and the guide. `MidiExpressionRouter` passes on pitch, pressure and slide only. The guide also says that Cutoff makes reeds brighter to the right; it does not ([D18](DECISIONS.md)).
- Harmless leftovers: `PelimanniProcessor()` looks for "Analog Night Pad", which is not in this bank, and opens on the first preset; `PresetManager::valuesOf` sorts styles and characters by lists of Vaskikas.
- **After a song is opened again the window names the first preset:** `presetName` is written and never read. The relatives too.
- "licence" in `installer/mac/Pelimanni.xml` is British; the relatives too.
- `keepsToSong` is never set back: once the tempo was moved while a tune was tried, that instance tries every tune at the song's tempo until it is loaded again.
- `tools/make_reel.py`, `make_reel_video.py`, `tools/bench/film.cpp`, `benchlib.py` and `players/tell.py` are Vaskikas' and not adapted.
- Comments from the relatives ([T19](TRAPS.md)); the one at the top of `ToneFilter.h` says wrongly that reeds go through `OvertoneFilter`.
