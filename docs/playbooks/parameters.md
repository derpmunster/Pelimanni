# Parameters, choice lists and effect knobs

Read this before you add or change anything a host can automate. Order and lists are frozen since 2026-12-31 ([D13](../DECISIONS.md)).

Hosts store automation by a parameter's **position** and by its value as a **share of the list's length**. Projects and presets store real values by **id**. So a new parameter needs the last position and an id of its own, and a list must keep its length.

**The guard** is `Tests/FrozenLists.txt`, written on 2026-12-31. The MIDI test compares it with the plugin:

```sh
./build-all/PelimanniMidiTest lists          # a second: only this check. Exit code 0, two lines with PASS; what is new is listed as "added:"
./build-all/PelimanniMidiTest write-lists    # writes what was added into the file. It refuses while something else differs
```

Run `write-lists` before a build with the addition goes to anybody, and commit the file. Never edit it to silence a failure: it failed because songs would break. Only a better name for the same thing in the same place may be changed by hand.

## Add a parameter

1. `Source/Plugin/Parameters.h`: the id in `ParamIDs`, and a pointer in `ParameterReader`.
2. `Source/Plugin/Parameters.cpp`, three places:
   - push it as the **last** entry of `createParameterLayout`, after `hitTail` and whatever came later, not beside its relatives;
   - `get (...)` in the constructor of `ParameterReader`;
   - copy it in `ParameterReader::read`.
3. **Version hint,** the number after the id in `juce::ParameterID { id, 1 }`: 1 for everything that is in 0.1.0. After 0.1.0 is released, give each later release's new parameters a higher one. JUCE sorts the Audio Unit's list by hint, then by a hash of the id, so with hint 1 a later parameter lands in the middle (JUCE's source, not tried in Logic). `addFloat` has 1 built in. No test.
4. Its field in the engine's struct, with a default that changes nothing. A continuous value that reaches the sound directly needs a smoother, or it clicks.
5. **`Tests/PresetLoader.h:parametersFromValues`: the same mapping a second time.** Without it render tests, bench and preset leveling ignore the parameter without a word.
6. The control on its page ([window](window.md)), with a tool tip of one sentence.
7. A check in `Tests/RenderTests.cpp`: it does what it says, and at its default nothing changes.
8. `write-lists`. A line in the user's guide ([how](release.md#the-users-guide)).

`95b8de8` (Synth Wave) shows all the places. It put the parameter in the middle of the list, which was allowed before the freeze and is not now.

**Check:** `lists` passes and names your id as added at the end; `hash_presets` is unchanged ([measure](measure.md)); the FL host test passes (it asks that every parameter has a name of its own).

## Add an effect parameter

`FxParam` in `Source/DSP/FxParams.h` is an enum with a table, `kFxParams`. Loops over it build everything, also in `Tests/PresetLoader.h`. **The loop for the later entries stands in the middle of the host's list: one more entry in the enum alone would move the 33 parameters behind it.**

1. Append to the enum, before `kNumFxParams`, and to the end of `kFxParams`.
2. Freeze the old loop: in `FxParams.h` add `constexpr int kNumFxParamsV2 = <your first new entry>;`, and in `createParameterLayout` let the loop that begins at `kNumFxParamsV1` end at `kNumFxParamsV2`.
3. At the very end of `createParameterLayout`: `for (int i = dsp::fx::kNumFxParamsV2; i < dsp::fx::kNumFxParams; ++i) addFx (i);`
4. Use the value in `Source/DSP/FxExtras.h`. `FxSuite.h` is generated.
5. Steps 6 to 8 above.

**Check:** `lists`. Tried both ways on 2026-12-31: the plain append fails (place 281 was `ampCurveA` and is the new one, and so on for 33 places), this one passes and lists the new one as added at 314.

## Add a choice to a list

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

No choice list outside this table has a spare place: Filter Type, Chord on a Key (`hitChord`), Bellows Way, LFO shapes and divisions, matrix sources and destinations, gate rates, distortion and chorus types, delay times, routes and filters, and the Tunebook's speed, key, scale and automation lanes. They can never grow. What is new there needs **a parameter of its own at the end**, off by default.

**OPEN (Q1):** whether some of these get spare places once, before 0.1.0, as an exception to the freeze. Recommended, since nothing is released yet; the owner has not answered. Until then do not lengthen any list.

Two kinds of numbers grow at the end instead: registers of an instrument (the parameter has room for 16; the window shows 5 left ones at most) and tunes ([tunes](tunes.md)).

Asked to show an entry first? Keep its number and change only the order on screen: `Choice::Choice` in `Source/Plugin/Widgets.cpp` gives every menu line the entry's number plus one as its id, so the order of its `addItem` calls is free.

With the entry go: the enum and its names array together; its behavior; the clamps in `ParameterReader::read` and `Tests/PresetLoader.h` where they do not use `count`; the word lists at the top of `tools/make_presets.py` (`WHO`, `FRILL`, `LANE`, `SRC`, `DST`), if presets use it. `FRILL` and `LANE` are in the order of the enums.

**Check:** `lists` names it as added in its place; `hash_presets` is unchanged.
