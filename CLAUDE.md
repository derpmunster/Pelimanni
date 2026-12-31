# Pelimanni

Freeware accordions, bandoneon, bayan and harmonicas, with a synth side for blends and pads. Native FL Studio plugin (Windows), VST3, Audio Unit (Mac) and standalone app. JUCE 8.0.10, C++20, CMake. Every sound is synthesized: no samples, no activation, no network access, no telemetry.

The owner is GitHub `derpmunster`. Work goes on in `main`. Released, open: [STATUS](docs/STATUS.md).

## Read this for that task

| Task | Read |
| --- | --- |
| Find your way: parts, signal path, threads, generated files | [ARCHITECTURE](docs/ARCHITECTURE.md) |
| Add or change a parameter or its default | [parameters](docs/playbooks/parameters.md) |
| An effect knob, an effect type, a whole effect, a newer version of one | [effects](docs/playbooks/effects.md) |
| Add an entry to a menu, or change its order | [choice-lists](docs/playbooks/choice-lists.md) |
| Add, change or rename a preset | [presets](docs/playbooks/presets.md) |
| Add or change a tune | [tunes](docs/playbooks/tunes.md) |
| An instrument, a register, an ornament, a way of playing | [instruments](docs/playbooks/instruments.md) |
| The tone of reeds, from recordings or computed | [reed-tones](docs/playbooks/reed-tones.md) |
| Synth, envelopes, matrix, gate, blends, hits, limiter | [sound](docs/playbooks/sound.md) |
| Notes, pitch, MIDI, program changes, window keyboard, the app | [input](docs/playbooks/input.md) |
| Projects, preset files, packs, favorites, user files | [saved-state](docs/playbooks/saved-state.md) |
| The window: controls, looks, colors, texts | [window](docs/playbooks/window.md) |
| Prove that sounds are unchanged; load; measure a note | [measure](docs/playbooks/measure.md) |
| CMake, compiler flags, JUCE, a new test, CI, installers, icon | [build](docs/playbooks/build.md) |
| Release; guide, website text or reel | [release](docs/playbooks/release.md) |
| Carry a fix to or from a relative | [carry-over](docs/playbooks/carry-over.md) |
| Something is wrong or behaves oddly | [TRAPS](docs/TRAPS.md), by symptom |
| Why is it like this? Before you undo a choice | [DECISIONS](docs/DECISIONS.md) |
| Measurements and listening rounds | [HISTORY](docs/HISTORY.md), an index |

**Much here was copied from Vaskikas and Jousimies.** Comments and old notes on winds, an organ, singers, an XY pad or a hearth are not about this product. The code decides.

## Rules that must hold

"No test" means that only you can catch the mistake.

**When a request goes against one of these rules,** the owner's too, change nothing yet. Say what would be lost and for whom, offer the nearest way that loses nothing, and go on only after the owner's explicit second yes. Then note it in DECISIONS.

1. **The order of parameters is frozen** (owner, 2026-12-31): append at the very end of `createParameterLayout()`, never rename, reorder or remove, nor change a default or range. FL Studio stores automation by position, projects by id. Guard: the MIDI test, with `Tests/FrozenLists.txt`, but not for defaults and ranges.
2. **Do not just append to the `FxParam` enum:** its loop stands mid-list, as do those of `Fx`, matrix slots and colors. [The safe way](docs/playbooks/effects.md). Guard: the same test.
3. **Choice lists keep their length.** A new entry takes the first spare place ("-"). A list without one never grows: use a parameter of its own at the end. Hosts store a value as a share of the list. Whether some lists get spare places once, before 0.1.0, is OPEN (Q1). Guard: the same test.
4. **Tunes and registers keep their number.** Do not append to `PHRASES` in `tools/bowshots_parts.py`, though comments say so: 600 tunes stand behind it ([tunes](docs/playbooks/tunes.md)). Guard: the same test.
5. **`PelimanniMidiTest write-lists` is for additions only.** Run it before a build with one goes out. Never edit `Tests/FrozenLists.txt` to make the test pass.
6. **New presets go to the end of `tools/preset_rows_more.txt`, and `tools/make_presets.py` never runs without `--last N` or `--keep`:** without them it levels the whole bank again, approved sounds too. No test; compare `hash_presets`.
7. **Identity never changes:** `Peli`, `Plm1`, `fi.pelimanni.synth`, FL magic `PLMI`, file name `Pelimanni_x64`, installer id `Pelimanni`. Hosts, projects and installers know it by them. No test.
8. **No NaN or infinity into a parameter or the engine.** `recover()` is only a net. Text goes through `typedNumber`; a new way in needs the same guard. Compiler flags that relax floating point remove them. Guards: MIDI test 2, render test 6b.
9. **Every note is addressed by its own `NoteKey`;** the engine has no pitch bend for all. Guards: render tests 2 and 10, MIDI test 1, FL host test 2.
10. **Audio thread:** no allocation after `prepare()`, no files, no locks but those of the FL wrapper. The window talks to it through atomics only. No test.
11. **With the synth at nothing, no trace of it is heard,** sample for sample. Guard: render test 10d.
12. **Bass buttons sound from G2, their chords from G3,** only the register Deep from A1 (owner, 2026-12-30: "way too low"). Others: [D7](docs/DECISIONS.md). Guard: render test 10, a few instruments.
13. **`Source/DSP/` stays free of JUCE,** for the headless tests. Guard: the engine-only build.
14. **Generated files are never edited by hand** (list in [ARCHITECTURE](docs/ARCHITECTURE.md#generated-files)). `Tests/TestPresets.jbank` is left alone.
15. **Licenses:** MIT, BSD or JUCE-compatible code only, fonts SIL OFL, third parties listed in `LICENSE.txt`. The FL SDK headers are fetched, never committed. Recordings are measured, never committed.
16. **The repository is public:** no secrets, private links or personal details.
17. **Users read US English, and are sent to eetusalin.fi, not to GitHub** (owner, 2026-12-26 and 12-29). Direct download links are fine.
18. **Nothing is released without the owner's yes, and only the owner's ears approve a sound.** A pushed `v` tag publishes at once.

## Build and test (Linux)

```sh
# Engine and its tests: no JUCE, no SDK
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DPELIMANNI_BUILD_PLUGIN=OFF
cmake --build build                          # under a minute
./build/PelimanniRenderTests /tmp/renders    # 5 to 10 minutes; ends with "ALL TESTS PASSED (0 failures)"
./build/PelimanniRenderTests /tmp/renders 10 12b    # only these sections

# Everything, in a folder of its own (JUCE 8.0.10 is downloaded unless you give -DJUCE_DIR=...)
cmake -S . -B build-all -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-all                      # 12 minutes or more on two cores
./build-all/PelimanniMidiTest                # seconds; "ALL MIDI CHECKS PASSED"
./build-all/PelimanniMidiTest lists          # only what is frozen: run it after any change to parameters, lists or tunes
PELIMANNI_SOAK_MINUTES=1 xvfb-run -a ./build-all/PelimanniFLHostTest build-all/fl/Pelimanni/Pelimanni_x64.so   # seconds; "ALL FL HOST CHECKS PASSED"
```

All exit with 0 when everything passes. A section number no test has passes too: look for [PASS] lines. If only a load check fails (render tests 7, 15, 19), run it alone. Every push builds and tests on GitHub (Windows and Mac) unless the message has `[skip ci]`; use that for documentation only.

## Update with your change, in the same commit

| Change | Document |
| --- | --- |
| Anything a user notices | `docs/RELEASE_NOTES.md`, and the user's guide ([how](docs/playbooks/release.md#the-users-guide)) |
| A parameter, list entry, register or tune | `Tests/FrozenLists.txt`, by `write-lists` |
| A part or generated file | `docs/ARCHITECTURE.md`; its playbook if the steps changed |
| Something decided, by the owner or by measurement | `docs/DECISIONS.md` |
| A mistake that cost time | `docs/TRAPS.md` |
| Released, merged, or a question answered | `docs/STATUS.md` |

Then run `python3 tools/check_docs.py`, a second.

## Relatives

Code is shared by copying. A fix to shared code is carried over by hand, in both directions (owner, 2026-12-31). Name each such fix in your report, with the products it may concern.

- **Vaskikas** (brass and winds): Pelimanni began as a copy of it, and Vaskikas as a copy of **Jousimies** (strings and choirs). Most files but the reeds have counterparts there.
- **TapparSAW**: the effects (`Source/DSP/FxSuite.h`) and the design of the Browser.
- Tunes are the *Tunebook* in everything a user reads, *Forgeruns* in Vaskikas, and *Bowshots* or `bow*` in code, so that fixes can be carried over.

Which files are the same: [ARCHITECTURE](docs/ARCHITECTURE.md#shared-code). Which fix is where: [carry-over](docs/playbooks/carry-over.md#who-has-what).
