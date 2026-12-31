# Pelimanni

Freeware accordions, bandoneon, bayan and harmonicas, with a synth side for blends and pads. Native FL Studio plugin (Windows), VST3, Audio Unit (Mac) and standalone app. JUCE 8.0.10, C++20, CMake. Every sound is synthesized: no samples, no activation, no network access, no telemetry.

The owner is GitHub `derpmunster`. Work goes on in `main`. What is released and what is open: [docs/STATUS.md](docs/STATUS.md).

## Read this for that task

| Task | Read |
| --- | --- |
| Find your way in the code: parts, signal path, threads, saved state, generated files | [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) |
| Add or change a parameter or an effect knob | [docs/playbooks/parameters.md](docs/playbooks/parameters.md) |
| Add an entry to a menu, or change its order | [docs/playbooks/choice-lists.md](docs/playbooks/choice-lists.md) |
| Add or change a preset | [docs/playbooks/presets.md](docs/playbooks/presets.md) |
| Add or change a tune | [docs/playbooks/tunes.md](docs/playbooks/tunes.md) |
| Add an instrument, a register, an ornament or a way of playing | [docs/playbooks/instruments.md](docs/playbooks/instruments.md) |
| Measure the tone of reeds again; compare with recordings or with computed reeds | [docs/playbooks/reed-tones.md](docs/playbooks/reed-tones.md) |
| Change the window, its colors or its texts | [docs/playbooks/window.md](docs/playbooks/window.md) |
| Prove that sounds are unchanged; measure load or a note | [docs/playbooks/measure.md](docs/playbooks/measure.md) |
| Release; update guide, website or reel | [docs/playbooks/release.md](docs/playbooks/release.md) |
| Carry a fix to or from Vaskikas or Jousimies | [docs/playbooks/carry-over.md](docs/playbooks/carry-over.md) |
| Something is wrong: a failing test, a humming left hand, a dead knob or setting, silent notes, a tool that stops | [docs/TRAPS.md](docs/TRAPS.md), by symptom |
| Why is it like this? Before you undo a choice | [docs/DECISIONS.md](docs/DECISIONS.md) |
| Measurements and listening rounds behind the sound | [docs/HISTORY.md](docs/HISTORY.md), an index |

**Much here was copied from Vaskikas and Jousimies.** Comments and old notes that speak of winds, brass, an organ, an orchestra, singers, an XY pad or a hearth are not about this product. The code decides.

## Rules that must hold

"No test" means that only you can catch the mistake.

1. **The order of parameters is frozen** (owner, 2026-12-31): append at the very end of `createParameterLayout()`, never rename, reorder or remove. FL Studio stores automation by position, projects by id. Guard: the MIDI test, with `Tests/FrozenLists.txt`.
2. **Do not just append to the `FxParam` enum:** its loop stands in the middle of the parameter list. The [parameter playbook](docs/playbooks/parameters.md) has the safe way. Guard: the same test.
3. **Choice lists keep their length.** A new entry takes the first spare place ("-"). A list without one never grows: use a parameter of its own at the end. Hosts store a value as a share of the list. Whether some lists get spare places once, before 0.1.0, is OPEN (Q1). Guard: the same test.
4. **Tunes and registers keep their number.** Do not append to `PHRASES` in `tools/bowshots_parts.py`, though comments say so: 600 tunes stand behind it ([tunes](docs/playbooks/tunes.md)). Guard: the same test.
5. **`PelimanniMidiTest write-lists` is for additions only.** Run it before a build with an addition goes out. Never edit `Tests/FrozenLists.txt` to make the test pass.
6. **New presets go to the end of `tools/preset_rows_more.txt`, and `tools/make_presets.py` never runs without `--last N` or `--keep`:** without them it levels the whole bank again, approved sounds too. No test; compare `hash_presets`.
7. **Identity never changes:** `Peli`, `Plm1`, `fi.pelimanni.synth`, FL magic `PLMI`, file name `Pelimanni_x64`, installer id `Pelimanni`. Hosts, projects and installers know the plugin by them. No test.
8. **No NaN or infinity into a parameter or the engine.** It stays in filters and delays; `recover()` is only a net, and a gap in the sound. Text goes through `typedNumber`, and a new way in needs the same guard. Guards: MIDI test 2, render test 6b.
9. **Every note is addressed by its own `NoteKey`;** the engine has no pitch bend for all. Per-note slides are why the native FL version exists. Guards: render tests 2 and 10, MIDI test 1, FL host test 2.
10. **Audio thread:** no allocation after `prepare()`, no files, no locks but those of the FL wrapper. The window talks to it through atomics only. No test finds a breach.
11. **With the synth at nothing, no trace of it is heard,** sample for sample. Guard: render test 10d.
12. **Bass buttons sound from G2, their chords from G3,** only the register Deep from A1 (owner, 2026-12-30: "way too low"). [D7](docs/DECISIONS.md) has the instruments without such buttons. Guard: render test 10, for a few instruments.
13. **`Source/DSP/` stays free of JUCE,** so that every wrapper and the headless tests can use it. Guard: the engine-only build.
14. **Generated files are never edited by hand** (list in [ARCHITECTURE](docs/ARCHITECTURE.md#generated-files)). `Tests/TestPresets.jbank` is left alone, so that voicing never moves a test.
15. **Licenses:** MIT, BSD or JUCE-compatible code only, fonts SIL OFL, third parties listed in `LICENSE.txt`. The FL SDK headers are fetched, never committed. Recordings are measured, never committed.
16. **The repository is public:** no secrets, private links or personal details.
17. **Users read US English, and are sent to eetusalin.fi, not to GitHub** (owner, 2026-12-26 and 12-29). Direct download links are fine. An address in a reel is always the site's.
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

All exit with 0 when everything passes. A section number no test has passes too: look for [PASS] lines. If only a load check fails (render tests 7, 15, 19), the machine was busy: run it alone. Every push builds and tests on GitHub (Windows and Mac) unless the message has `[skip ci]`; use that for documentation only.

## Update with your change, in the same commit

| Change | Document |
| --- | --- |
| Anything a user notices | `docs/RELEASE_NOTES.md`, and the user's guide ([how](docs/playbooks/release.md#the-users-guide)) |
| A parameter, list entry, register or tune | `Tests/FrozenLists.txt`, by `write-lists` |
| A part or generated file | `docs/ARCHITECTURE.md`; its playbook if the steps changed |
| Something decided, by the owner or by measurement | `docs/DECISIONS.md` |
| A mistake that cost time | `docs/TRAPS.md` |
| Released, merged, or a question answered | `docs/STATUS.md` |

Then run `python3 tools/check_docs.py`: it finds dead paths, missing symbols, versions and counts that disagree, and files over their limit, in a second.

## Relatives

Code is shared by copying. A fix to shared code is carried over by hand, in both directions (owner, 2026-12-31). What you fix here, name in your report to the owner with the products it may concern.

- **Vaskikas** (brass and winds): Pelimanni began as a copy of it, and Vaskikas as a copy of **Jousimies** (strings and choirs). Synth, effects, tune player, Browser, FL wrapper and tools have counterparts there.
- **TapparSAW**: the effects (`Source/DSP/FxSuite.h`) and the design of the Browser.
- Tunes are the *Tunebook* in everything a user reads, *Forgeruns* in Vaskikas, and *Bowshots* or `bow*` in code, so that fixes can be carried over.

Which files are still the same: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md#shared-code).
