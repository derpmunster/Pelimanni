# Instruments, registers, ornaments and colors

Read this to add an instrument or a way of playing. Lists with spare places: [parameters](parameters.md#add-a-choice-to-a-list).

## An instrument

There is room for 29 more. Steps 1 to 3 were tried on 2026-12-31 with a stand-in, and tests 9, 9b and `lists` took it up by themselves; nobody has added a real one since `d7da534`.

1. `Source/DSP/ReedInstruments.h`: a new name in `ReedId`, last before `kReedInstruments`, and its row at the end of the table in `reedInstruments`: keys of both hands, registers, beats, nature, body. The order of the two must agree. The register it starts with is counted from 0 there.
2. `kBowStylesOf` in `Source/DSP/BowshotsLibrary.h`: the styles that suit it, **before** the last row, which is the synth without reeds, and a higher first size of the array (19 now). Nothing checks this: without it the synth's row is read past the end.
3. `WHO` in `tools/make_presets.py`, at the end, and `FIRST` there if it does not start with register 1 (counted from 1 here).
4. Its reeds, `reedSet` in `Source/DSP/ReedBand.h`: by family it gets the measured accordion, harmonica or melodica reeds. New measured ones need recordings, which are not in the repository.
5. Its picture, `modelOf` in `Source/Plugin/PlayPage.cpp`: without a line there it is shown as a button accordion. A new picture: `tools/look/instruments.py`, `kNames` and `kCuts` in `PlayPage.cpp`, `CMakeLists.txt`.
6. Things some instruments have of their own are asked for by name: look for `idBluesHarp`, `idChromatic`, `ReedFamily::` in `ReedBand.h`.
7. Counts and names in `README.md`, `docs/RELEASE_NOTES.md`, `docs/website/page-text.md`, the guide. If recordings were measured, credits in `LICENSE.txt`.
8. `write-lists`. Its registers become new lists, which the check lets pass.

**Check:** render tests 9 (speaks on every key in every register at three sample rates), 9b (within 12 cents) and 10; `hash_presets` unchanged; then the owner's ears.

## A register

At the **end** of the instrument's array in `namespace reeds`: sounds and automation hold its number. Some arrays serve several instruments (`piano` the digital one too, `folk`, `bass`, `electric`), so all of them get it. At most 16; the left hand's row of buttons in the window has 5.

## An ornament, or what a color does

`ReedFrill` is what every note gets, `ReedLane` what one color does, both in `Source/DSP/ReedBand.h` with their names. Append before `count`, add the behavior where the others are (`Read` and `give` in the function that reads a note), and the word at the end of `FRILL` or `LANE` in `tools/make_presets.py`. `kReedLaneOfColor` is the default of the sixteen colors: leave it.

**Check:** render test 10, `lists`, `hash_presets` unchanged.
