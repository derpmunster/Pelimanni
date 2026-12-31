# Effects

Read this to add an effect knob, a type of effect, or a whole effect, or to take over a newer version from TapparSAW. `Source/DSP/FxSuite.h` is generated: never edit it. What is ours goes into `Source/DSP/FxExtras.h`, which the suite calls through `FxHooks`.

**The hook `after`** gets the sound behind each effect, also when that effect's mix is 0. **It is not called for the Compressor,** which leaves the loop before it (`processStep`); the header of `FxExtras.h` says "after each effect", which is wrong.

## Add an effect parameter

`FxParam` in `Source/DSP/FxParams.h` is an enum with a table, `kFxParams`. The host's list, the reader and `Tests/PresetLoader.h` go over it in loops; the control on the page does not follow by itself. **The loop for the later entries stands in the middle of the host's list: one more entry in the enum alone would move the 33 parameters behind it.**

1. Append to the enum, before `kNumFxParams`, and to the end of `kFxParams`.
2. Freeze the old loop: in `FxParams.h` add `constexpr int kNumFxParamsV2 = <your first new entry>;`, and in `createParameterLayout` let the loop that begins at `kNumFxParamsV1` end at `kNumFxParamsV2`.
3. At the very end of `createParameterLayout`: `for (int i = dsp::fx::kNumFxParamsV2; i < dsp::fx::kNumFxParams; ++i) addFx (i);` For a later version hint ([parameters](parameters.md#add-a-parameter), step 3) give `addFx` a second argument, and hand it on to `addFloat`, which makes the knobs.
4. Its use in `FxExtras.h`, its control in `Source/Plugin/FxPage.cpp`, `write-lists`.

**Check:** `lists`. Tried both ways on 2026-12-31: the plain append fails (place 281 was `ampCurveA` and is the new one, and so on for 33 places), this one passes and lists the new one as added at 314.

## Add an effect type

A type is an entry in a list without spare places, and such a list never grows ([choice-lists](choice-lists.md), Q1): a switch of its own at the end of the parameters can turn it on instead. Only the chorus has hooks that let a type of ours take over within 8 ms, as Smoke does (`chorusType`, `chorusShare`). Any other effect needs one made first, by a replacement in `tools/port_fx.py`.

## Add a whole effect

Nobody has done it. The order was tried on `FxParams.h` alone, the rest is read in the code.

1. **Its number:** append to `Fx` before `kNumFx`, and fill `kFxDefault`, `kFxNames`, `kFxOnIds` and `kFxMixParam`. A forgotten row compiles: a missing mix is parameter 0, so switching the new effect off would silence the distortion.
2. **Its place in the host's list:** the loop that makes the On switches runs to `kNumFx` and stands mid-list. Let it end at 7, and append the new switch and knobs at the very end.
3. **The order** is saved as one hex digit for each effect, in every project and user preset (`fxOrder`). With eight, an old order is taken for damaged and **falls back to the default** (tried). So `unpackOrder` must first see that only the last place is wrong, and put the new effect there. Eight digits fill the 32 bits.
4. **The sound:** a branch for its number in `FxExtras::after`. The suite does not know its mix, so `after` gets 0: read the value from `v` and smooth it yourself.
5. **The FX page:** `timerCallback` calls `setDimmed` on every effect up to `kNumFx`, so one without an `effect (...)` of its own is a null pointer. In `OrderStrip::tick` the factor 128 is 2 to the 7: make room for one more. In the Scene the frames are a picture ([window](window.md)).

**Check:** `lists` names only additions; every hash is the same; a project with an order of its own keeps it; render tests 13 (it turns the order round while playing) and 15.

## Take over a newer version of a copied effect

Of the 504 presets 476 use the reverb, 66 the delay, 52 the distortion, 41 the chorus, 8 the phaser, and approved ones are among them ([D9](../DECISIONS.md)). So a newer one comes in **beside** the old one, off by default.

1. Compare: `python3 tools/port_fx.py <TapparSAW> /tmp/suite.h` with TapparSAW's tag `v1.11.0` gives today's `FxSuite.h`; what later tags changed is the difference ([T13](../TRAPS.md)). A fix that leaves every hash as it was goes into the script's replacements.
2. Put newer code into a class of its own, with a hook that lets it take over, chosen by a new parameter at the very end.
3. Going from one to the other must not click; the one that is off costs nothing and leaves no tail.
4. License lines in `LICENSE.txt`, the owner's ears.

## A complete answer or change also covers

- Hashes of all presets; both mappings (`ParameterReader::read` and the test loader), with one default.
- Load when off; tails, Stop and Panic; mono and other sample rates.
- The control in three looks, dimmed when the effect is off; guide, release note, presets.
- Vaskikas, which has the same files, and Jousimies; a fix to an effect may belong in TapparSAW ([carry-over](carry-over.md)).
