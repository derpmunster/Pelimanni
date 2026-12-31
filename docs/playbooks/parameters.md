# Parameters and effect knobs

Read this before you add or change anything a host can automate. A new entry in a list: [choice-lists](choice-lists.md). Order and lists are frozen since 2026-12-31 ([D13](../DECISIONS.md)).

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
3. **Version hint,** the number after the id in `juce::ParameterID { id, 1 }`: 1 for everything that is in 0.1.0, so until then use `addFloat`. After 0.1.0 is released, give each later release's new parameters a higher one. JUCE sorts the Audio Unit's list by hint, then by a hash of the id, so with hint 1 a later parameter lands in the middle (JUCE's source, not tried in Logic). `addFloat` and `addFx` have 1 built in; push it yourself:

   ```cpp
   p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { reedNew, 2 }, "New Knob", Range (0.0f, 1.0f), 0.0f, percent()));
   ```

   No test guards the hint.
4. Its field in the engine's struct, **with the same default as in the layout,** one that changes nothing. A continuous value that reaches the sound directly needs a smoother (`applyTargets` in `PelimanniEngine.h`), or it clicks.
   - **The default has to survive the host's scale.** The plugin keeps it as 0 to 1 and turns it back; on a skewed or logarithmic range it may return a hair off, and a test such as `x == 1.0f` for "do nothing" then fails in the plugin only. Take an end of the range or a plain linear one, or compare with a tolerance. `hash_presets` can't show this, since it goes round the plugin.
5. **`Tests/PresetLoader.h:parametersFromValues`: the same mapping a second time.** Without it render tests, bench and preset leveling ignore the parameter without a word.
6. The control on its page ([window](window.md)).
7. A check in `Tests/RenderTests.cpp`: it does what it says, and at its default nothing changes.
8. `write-lists`.

`95b8de8` (Synth Wave) shows all the places. It put the parameter in the middle of the list, which was allowed before the freeze and is not now.

**Never change the default or range of a parameter that exists,** once a build with it is out: factory presets leave out what stands at its default, and automation is a share of the range. `lists` does not look at either.

**Check:** `lists` passes and names your id as added at the end; `hash_presets` is unchanged ([measure](measure.md)); the FL host test passes (it asks that every parameter has a name of its own). In the plugin, at its default, the sound is as before: compare two renders, or argue it from the code and say so.

## Add an effect parameter

`FxParam` in `Source/DSP/FxParams.h` is an enum with a table, `kFxParams`. Loops over it build everything, also in `Tests/PresetLoader.h`. **The loop for the later entries stands in the middle of the host's list: one more entry in the enum alone would move the 33 parameters behind it.**

1. Append to the enum, before `kNumFxParams`, and to the end of `kFxParams`.
2. Freeze the old loop: in `FxParams.h` add `constexpr int kNumFxParamsV2 = <your first new entry>;`, and in `createParameterLayout` let the loop that begins at `kNumFxParamsV1` end at `kNumFxParamsV2`.
3. At the very end of `createParameterLayout`: `for (int i = dsp::fx::kNumFxParamsV2; i < dsp::fx::kNumFxParams; ++i) addFx (i);`
4. Use the value in `Source/DSP/FxExtras.h`. `FxSuite.h` is generated.
5. Steps 3 and 6 to 8 above. For a later version hint give `addFx` a second argument, and hand it on to `addFloat`, which makes the knobs.

**Check:** `lists`. Tried both ways on 2026-12-31: the plain append fails (place 281 was `ampCurveA` and is the new one, and so on for 33 places), this one passes and lists the new one as added at 314.

## A complete answer or change also covers

- **A tool tip** of one sentence that says what it does to the sound; the control in all three looks, dimmed when it has no effect.
- **Old projects and presets** that lack it get its default: the old sound.
- Both mappings (`ParameterReader::read` and `Tests/PresetLoader.h`) with one default; values that are no number; whether it is for reeds, synth or both, and what it does in a blend.
- FL Studio, VST3, Audio Unit (version hint), the app. Load when it is off.
- The user's guide ([how](release.md#the-users-guide)) and `docs/RELEASE_NOTES.md`; the count of anything named in the texts.
- The relatives ([carry-over](carry-over.md)): they get the feature, never the patch of the list.
- The owner's ears, once a preset uses it.
