# Status

What is released, what is open and what waits for the owner. As of 2026-12-31.

## Where things stand

- **Nothing is released yet.** `gh api repos/derpmunster/Pelimanni/releases --jq length` says how many releases there are (`gh release list` is refused in some agent sessions).
- **Version in the code:** `project (Pelimanni VERSION ...)` in `CMakeLists.txt`. It stays the same from one test build to the next; the About page shows the commit.
- **Work goes on in `main`.** The branch `test/frozen-lists` is pull request 1: the test that guards the frozen order. These docs are written on top of it and describe it as merged: `gh api repos/derpmunster/Pelimanni/pulls/1 --jq .merged`.
- **Builds:** the packages of every green run lie on its page on GitHub for 90 days: `gh api 'repos/derpmunster/Pelimanni/actions/runs?status=success' --jq '.workflow_runs[0].html_url'`.
- The owner has played builds in FL Studio on 30 December.

## Waits for the owner

| | Question | Recommendation | Blocks |
| --- | --- | --- | --- |
| Q1 | Many lists have no spare places and can never grow (Filter Type, Distortion Type, modulation, Chord on a Key and more). May they get some once, as an exception to the freeze? | Yes, before 0.1.0: nothing is released, so only automation made with test builds shifts | Any new filter, distortion, matrix source and so on, other than as a parameter of its own |
| Q2 | Are the last fixes right by ear: harp slides, the low harmonica, house stabs (`1d9651a`), the left hand (`3a03685`), Wobble Box and Breathing Filter (`cb77e7f`)? May 0.1.0 be released? | Listen to the newest build | The release |

## Before 0.1.0

1. Answers to Q1 and Q2. If Q1 is yes, change the lists first. `write-lists` refuses changed lengths: empty `Tests/FrozenLists.txt`, run it, and look in `git diff` that only the lists you meant have changed. Record it in [DECISIONS](DECISIONS.md).
2. The reel: there is none, and its scripts still hold Vaskikas' music ([release](playbooks/release.md#the-reel)).
3. The [release steps](playbooks/release.md).

## Known limits

- **Never tried by a person:** the Mac version in a music program; MIDI controllers with real hardware; the window's keyboard in real FL Studio.
- **No render test** covers the filter types, chord on a key, one shot or tail. The FL host test looks at the name of one filter type.
- **No test** compares the two mappings from parameters to the engine (`ParameterReader::read` and `Tests/PresetLoader.h`), or the sound of presets with an earlier build.
- **A pushed tag publishes at once,** without a draft.
- `LICENSE.txt` credits the measured recordings in general. The list of them and their licenses is not in the repository.

## Known faults, not fixed

- `PelimanniProcessor()` looks for "Analog Night Pad", a preset of Jousimies. It is not in this bank, so the plugin opens on the first preset, Piano Accordion. Harmless.
- `PresetManager::valuesOf` sorts styles and characters by lists of Vaskikas (Orchestral, Church, Morphing).
- `keepsToSong` is never set back: once the tempo was moved while a tune was tried, that instance tries every tune at the song's tempo until it is loaded again. Whether that is wanted is not written anywhere.
- `tools/make_reel.py`, `make_reel_video.py`, `tools/bench/film.cpp`, `benchlib.py` and `players/tell.py` are Vaskikas' and not adapted.
- Comments that speak of winds, the XY pad or a hearth came with the code ([T19](TRAPS.md)).
