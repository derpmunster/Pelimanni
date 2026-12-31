# Instruments, registers, ornaments and colors

Read this to add an instrument or a way of playing. Lists with spare places: [choice-lists](choice-lists.md). Its tone from recordings: [reed-tones](reed-tones.md).

## An instrument

There is room for 29 more. Steps 1 to 3 were tried on 2026-12-31 with a stand-in, and tests 9, 9b and `lists` took it up by themselves; nobody has added a real one since `d7da534`.

1. `Source/DSP/ReedInstruments.h`: a new name in `ReedId`, last before `kReedInstruments`, and its row at the end of the table in `reedInstruments`: keys of both hands, registers, beats, bellows (`oneBreath` 1: both hands share the air), nature, body. The order of the two must agree. The register it starts with is counted from 0 there.
2. **Registers of its own, or shared ones?** Code knows some arrays by their address, so a new array, even with the same contents, loses this without a word:

   | Array in `namespace reeds` | What hangs on it in `Source/DSP/ReedBand.h` |
   | --- | --- |
   | `bass`, as the left hand | Twelve bass reeds from G2 (`add`), chords on the chord reeds (`noteOn`). Any other left hand plays as written |
   | `bayan`, `musette`, `folk`, `garmon`, `single` | A slide runs over every key, as on buttons (`slideOn`). Others leave out the black keys, but for the bandoneon and harmonicas |
   | `tremolo`, `octave`, `slide` | How far a mouth bends the reed (`mouthBend`). Another array bends like a blues harp |

   If the new instrument needs one of these, share the array or add the new one to the comparison.
3. `kBowStylesOf` in `Source/DSP/BowshotsLibrary.h`: the styles that suit it, **before** the last row, which is the synth without reeds, and a higher first size of the array (19 now). Nothing checks this: without it the new instrument gets the synth's styles, and the synth reads past the end.
4. `WHO` in `tools/make_presets.py`, at the end, and `FIRST` there if it does not start with register 1 (counted from 1 here).
5. Its reeds, `reedSet` in `Source/DSP/ReedBand.h`: melodica and harmonica families get their own table, but for the bass harmonica; the rest gets the accordion's, electronic ones too unless named there.
6. Its picture, `modelOf` in `Source/Plugin/PlayPage.cpp`: without a line there it is shown as a button accordion. A new picture: `tools/look/instruments.py` and `pack.py`, `kNames` and `kCuts` in `PlayPage.cpp`, both lists in `CMakeLists.txt`.
7. What some instruments have of their own is asked for by name: look for `idBluesHarp`, `idChromatic`, `idTransistor`, `idTubeAccordion`, `idSynthAccordion` and `ReedFamily::` in `ReedBand.h`.
8. **Its name in ASCII letters.** `Source/Plugin/Parameters.cpp` and the pages make a `juce::String` straight from the `const char*`, which takes ASCII only; "ä" would come out garbled. If it must be, use `juce::String::fromUTF8` wherever `reedChoiceName`, `I.name` or a register's name is shown, and in `Tests/FrozenLists.h` for registers. (Read in the code, not tried.)
9. `write-lists`. Its registers become new lists, which the check lets pass.

## A register

At the **end** of the instrument's array in `namespace reeds`: sounds and automation hold its number. Most arrays serve several: `piano` the digital one too, `electric` transistor and tube, `octave` bass and chord harmonica, `single` blues harp, concertina and melodica, `bandoneon` both of its hands, `bass` nine instruments. All of them get it. At most 16; the window has 5 buttons for the left hand (`leftRegisters` in `PlayPage.h` and `InstrumentPanel.h`).

An instrument with one register shows no register buttons on Play; with a second they appear.

## An ornament, or what a color does

`ReedFrill` is what every note gets, `ReedLane` what one color does, both in `Source/DSP/ReedBand.h` with their names. Append before `count`, add the behavior where the others are (`Read` and `give` in the function `read`, and in `make` if it goes on while the note sounds), and the word at the end of `FRILL` or `LANE` in `tools/make_presets.py`. `kReedLaneOfColor` is the default of the sixteen colors: leave it, songs rely on it.

## Check: what the tests hear by themselves

| Render test | Goes through | Does not |
| --- | --- | --- |
| 9 | Every instrument, every register of the **right** hand, soft and hard, at three sample rates: speaks, follows the key, stops | Every key only in the first register at 48 kHz, else every seventh. No left hand |
| 9b | Every instrument, first register, every fourth key from A2: within 12 cents | Other registers, Musette above 0 |
| 10 | **Only instruments it names:** left hand on piano accordion, bandoneon and bayan; its color also on blues harp and concertina; Natural slides on piano accordion, bandoneon, blues and tremolo harp. And the left hand of every tune, by its notes | A new instrument, until you add it to these lists |

So for a new one with a left hand or slides of its own, add it to the lists in test 10. Then `lists`, and `hash_presets` unchanged for the older presets.

## A complete answer or change also covers

- **Both hands,** each register, short and soft as well as held ([measure](measure.md#a-left-hand-note)); overlapping notes, slides in all three Bends, bellows shake, mod wheel.
- **As second instrument and as Case:** it appears in `reedOther` and `hybWhose` by itself; listen to a morph and a blend.
- Load of a full chord on its largest register.
- Presets for it at the end of the bank ([presets](presets.md)), in one of the six kinds of the Play page.
- Counts and names in `README.md`, `docs/RELEASE_NOTES.md`, `docs/website/page-text.md`, the guide; credits in `LICENSE.txt` if recordings were measured.
- The picture in all three looks; the owner's ears.
