# Status

As of 2026-12-31.

## Where things stand

- **Nothing is released yet.** `gh api repos/derpmunster/Pelimanni/releases --jq length` says how many releases there are.
- **Version in the code:** `project (Pelimanni VERSION ...)` in `CMakeLists.txt`.
- **Work goes on in `main`.** The MIDI test guards the frozen order.
- **Builds:** packages of green runs are kept for 90 days: `gh api 'repos/derpmunster/Pelimanni/actions/runs?status=success' --jq '.workflow_runs[0].html_url'`.

## Waits for the owner

| | Question | Recommendation | Blocks |
| --- | --- | --- | --- |
| Q2 | Are the last fixes right by ear: harp slides, the low harmonica, house stabs (`1d9651a`), the left hand (`3a03685`), Wobble Box and Breathing Filter (`cb77e7f`)? May 0.1.0 be released, with a reel or without? | Listen to the newest build | The release |

## Before 0.1.0

1. The answer to Q2. Q1 and Q3 were answered on 2026-12-31: the lists have spare places ([D13](DECISIONS.md)), and Cutoff has a home in every preset.
2. The reel: there is none, and its scripts still hold Vaskikas' music ([release](playbooks/release.md#the-reel)).
3. The [release steps](playbooks/release.md).

## Known limits

- **Never tried by anybody:** the Mac version in a host; MIDI controllers with real hardware; the window's keyboard in FL Studio.
- **No render test** covers the filter types, chord on a key, one shot or tail.
- **No test** compares the two mappings from parameters to the engine (`ParameterReader::read` and `Tests/PresetLoader.h`), or presets with an earlier build.
- **A pushed tag publishes at once,** without a draft.
- `LICENSE.txt` credits the measured recordings in general; no list of them is in the repository.

## Known faults, not fixed

- **The guide promises per-note pan and volume in every MPE host** (Expression); only FL Studio's own version has them. **Owner, 2027-01-01: correct it with the next version.** Under Expression, write: "In FL Studio's native version, pitch, pan, volume, Mod X and Mod Y belong to the note they are given to. In every MPE host, pitch, pressure and slide do." It also says that Cutoff makes reeds brighter to the right; it does not ([D18](DECISIONS.md)). Its source is with the owner: ask for it.
- Harmless leftovers: `PelimanniProcessor()` looks for "Analog Night Pad", which is not in this bank, and opens on the first preset; `PresetManager::valuesOf` sorts styles and characters by lists of Vaskikas.
- **After a song is opened again the window names the first preset:** `presetName` is written and never read. The relatives too.
- "licence" in `installer/mac/Pelimanni.xml` is British; the relatives too.
- `keepsToSong` is never set back: once the tempo was moved while a tune was tried, that instance tries every tune at the song's tempo until it is loaded again.
- `tools/make_reel.py`, `make_reel_video.py`, `tools/bench/film.cpp`, `benchlib.py` and `players/tell.py` are Vaskikas' and not adapted.
- Comments from the relatives ([T19](TRAPS.md)); the one at the top of `ToneFilter.h` says wrongly that reeds go through `OvertoneFilter`.
