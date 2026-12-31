# Traps

What went wrong before, or would, how it shows, and what to do instead. Search it for your symptom. Playbooks point here where a trap concerns them. Things the relatives ran into with shared code are in Vaskikas' `docs/TRAPS.md`.

## Saved songs

**T1. The MIDI test says "was ... and is ...".** Something was inserted, removed, renamed or made longer. Put it back and add at the end, or into a spare place ([choice-lists](playbooks/choice-lists.md)). If you appended to the `FxParam` enum alone, you moved the 33 parameters behind its loop. If you appended to `PHRASES`, you moved 600 tunes ([tunes](playbooks/tunes.md)). Do not run `write-lists` against it: it refuses, rightly.

**T2. Presets open with another tune though nobody touched them.** Tunes are dealt out by the order of presets and the number of tunes in a style. A preset in the middle of the bank, or a tune more in a style, shifts them. See the first steps in [presets](playbooks/presets.md) and [tunes](playbooks/tunes.md). Shown by `git diff Presets/Factory.jbank`; no test.

**T3. A preset ignores a setting.** Its id is misspelled, and the plugin passes over ids it does not know. "Wobble Box" and "Breathing Filter" had `lfoSync1` for `lfo1Sync` and ran free at 0.2 Hz (mended in `cb77e7f`). `checked` in `tools/make_presets.py` catches that now for LFOs, but it ignores digits in the names of the matrix, gate steps and colors: `modSrc1` for `mod1Src` still passes.

**T21. After an effect was added, songs have lost their own order of the effects.** The saved order has a digit for each effect; an old one looks damaged and gives way to the default ([effects](playbooks/effects.md#add-a-whole-effect), step 3).

**T4. A new parameter works in the plugin but not in render tests, bench or preset leveling.** It is missing in `Tests/PresetLoader.h:parametersFromValues`. Nothing reports it.

## Sound

**T5. "Too low", "they only hum", with every pitch right.** The notes of a left hand are short and soft, and were over before their reeds spoke: only the button was heard. Measure them short and soft, not held ([command](playbooks/measure.md#a-left-hand-note)).
- **First ask which build it was.** The mend is `3a03685`; About names the commit from `42a0541` on, and an older build names none.
- **What it changed,** for notes in the left hand: reeds speak three times as fast (`kLeftSpeaks`), chords are louder (`kChordShare`), the button is higher and quieter, less treble is taken off, and air of the left hand rises in 10 ms.
- **What it left alone:** the right hand; the air of instruments with one bellows for both hands (diatonic, garmon: `oneBreath`), which still rises as slowly as before; instruments without a left hand. Computed reeds do not speak faster (they ignore `quick`).
- **Guard:** render test 10, on piano accordion, bandoneon and bayan only.

**T6. A soft chord under a loud melody comes out loud.** One bellows is one pressure, as on the real thing. Write melody and chords apart in time, or give the chords to the left hand or the synth.

**T7. A slide sounds like a staircase.** It was written as a few points. Write one every 4 ms.

**T8. The low harmonica sounds thin again.** `tools/bench/reeds/tables.py` was run without `low_harp.py` after it. That script draws keys 48 to 65 anew from thirteen players, after the owner's "lower register needs work". Run it once: a second run changes those 18 keys again (tried).

**T9. The plugin falls silent, or the sound has a gap.** A value that is no number got into a filter or delay. The engine's `recover()` catches it and counts it: `getRecoveryCount()` must be 0 in a healthy run. Look for the way in that lacks a guard. Guards: MIDI test 2, render test 6b.

**T20. Cutoff turned down does nothing.** The sound has no home, so its home follows the knob. Mended on 31 December for the 394 presets that store no Cutoff (`loadPresetFromXml`; the MIDI test guards it), so look for another way in that sets no home. Reproduce in the engine: `bench` with `cutoff=300` gives the same file as without; with `cutoffHome=3500 cutoff=300` it does not. **Turned up, it does nothing to reeds by design** ([D18](DECISIONS.md)).

## FL Studio

**T10. Notes sent to the piano roll are silent.** The SDK's C++ header calls a note's volume an int, but FL reads a float from 0 to 1. Copy the float's bits with `memcpy`. Mended in `2ceb347`; guard: the FL host test.

**T11. A tune plays on after Stop.** `reset()` silences voices only, and the tune returns with its next note. Call `stopBowshotsWithSong()` first. Guard: FL host test 5.

**T12. After a change to the wrapper FL could freeze, or a note hang.** (From the design, not from an accident.) FL calls back into the plugin from `Voice_Kill`. Make FL's calls outside the plugin's own lock. The host test fails if the net for lost voices was ever needed.

## Tools, tests and builds

**T13. `tools/port_fx.py` stops with an AssertionError.** TapparSAW's effects have moved on. With its tags `v1.10.2` to `v1.11.1` the result is exactly today's `FxSuite.h`, with `v1.12.0` to `v1.15.0` it differs, from `v1.16.0` on it stops (tried on 2026-12-31). Carry a fix over by hand into the script's replacements, and compare all presets.

**T14. Render test 15 (or 7, or 19) fails on load and nothing changed.** The machine was slow. GitHub's Mac read 22 to 24 % against a limit of 20 with a commit that had just passed with 12.5 %. Run the job again.

**T15. A render test passes and tested nothing.** A section number that no test has runs nothing and ends with "THE CHOSEN SECTIONS PASSED". Look for lines with [PASS]. Sections 20, 21 and 33, which old notes name, are not here.

**T16. The About page names an older commit.** It is taken when CMake configures. Configure again (seen in `CMakeLists.txt`). "local" means that git was not found.

**T17. All presets have moved a little in level.** `tools/make_presets.py` ran without `--last N` or `--keep`. Take back `Presets/Factory.jbank` and `tools/preset_trims.json`.

**T22. A renamed preset is too loud, or `make_presets.py` stops with a KeyError.** Levels go by name ([presets](playbooks/presets.md#change-one-that-exists)).

**T23. Every hash differs, or render test 6b fails, and no sound was touched.** Another compiler, machine or flag: relaxed floating point does both ([D19](DECISIONS.md)).

**T18. A tag starts no workflow.** Its commit has `[skip ci]` in the message (inferred from GitHub's rule). Tag a commit without it.

**T19. A comment or a note speaks of horns, winds, an organ, singers, an XY pad or a hearth.** It came with the code from Vaskikas or Jousimies, and what it describes is not here. Go by the code.
