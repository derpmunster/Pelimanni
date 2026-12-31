# The engine: synth, matrix, gate, blends, output

Read this to change how something sounds that is not the reeds themselves ([instruments](instruments.md), [reed-tones](reed-tones.md)), an effect ([effects](effects.md)) or a tune ([tunes](tunes.md)). Read in the code; the recipes were not tried.

## Before anything else

Nothing is released, but builds have been played and sounds approved ([D9](../DECISIONS.md)). So every change is one of three:

1. **Nothing audible** (cheaper, tidier): every hash is the same, with a chord, `phrases` and `keys` ([measure](measure.md)).
2. **Something new,** off by default: a parameter at the very end ([parameters](parameters.md)) and equal hashes.
3. **A fault that is heard:** name the presets that move, by how many dB, and which of them the owner approved. The owner's ears decide.

**Never make a constant larger that a loop of `createParameterLayout` runs to.** Each step of such a loop is a parameter, so all behind it move: `kNumModSlots`, `kGateMaxSteps`, `kBowLanes`, the 16 colors, `kNumFx`, `kNumFxParams`. Leave the old loop as long as it was, and append the new ones at the very end. Guard: `lists`.

## Where to change what

| What | Where in `Source/DSP/` | What to know | Render test |
| --- | --- | --- | --- |
| Synth waves, sub, detune, drift | `EngineA.h`, `PerNoteVoice.h`, `AnalogDrift.h` | Below | 1, 1c, 4 |
| Envelopes | `Envelope.h` | The window draws with the same formulas | 18 |
| LFO, matrix | `Modulation.h` | Below | 14 |
| Cutoff, types | `ToneFilter.h`, `LadderFilter.h` for the synth, `ReedBand::filter` for reeds | Two pieces of code: a change needs both ([D18](../DECISIONS.md)) | **none** |
| Ensemble, grains | `Ensemble.h`, `Granular.h` | The grains get the synth behind its ensemble, the reeds, or both (Grains From) | 1, 8 |
| Gate | `TranceGate.h` | `kGatePatterns` only fills the 16 steps when picked in the window: nothing stores its number, so patterns can be added | 11 |
| One Breath, Case, Start From | `Hybrid.h`, `Chamber.h` | At nothing each steps out of the way sample for sample; rule 11 | 10d |
| Chord on a key, one shot, tail | `Hits.h` | The chord is a full list | **none** |
| Saturation, limiter | `MasterBus.h` | The limiter looks 1.5 ms ahead; `setLatencySamples` tells VST3 and AU, the FL wrapper has no call for it | 6, 17 |
| Voices | `kNumVoices` in `PelimanniEngine.h`, `kNotes` in `ReedBand.h` | 32 for the synth, 48 notes for the reeds. More changes who is cut off, and the load | 5, 7, 15 |

## Recipes

**A synth wave.** Synth Wave has 6 at 12 places, so automation does not move. Append to `SynthWave` before `count`, and to `kSynthWaveNames`. A wave made of partials needs its row in `recipes`, and the first size of `table` and `recipes` and the loop over them raised from 3; else `at` reads past the end. Any other needs its own branch in `PolyBlepSaw::process`, and `setWave` must not send it to the tables. Then the tool tip in `Source/Plugin/SynthPage.cpp`, and `write-lists`. `ParameterReader::read` clamps the number, `Tests/PresetLoader.h` does not. Render test 1c goes through all waves by itself: as loud as a saw within 1.6 dB.

**A source or destination in the matrix.** Take the first spare place: [choice-lists](choice-lists.md). Then `isGlobalSource` or the voice's `getSourceValues`; `isPerVoiceDest`; `modDestScale`, whose `default` is 0, so a forgotten destination does nothing without an error; the place where it is used; `SRC` and `DST` in `tools/make_presets.py`. A source of one note on a destination for all takes the newest note.

**A value that reaches the sound at once** needs a smoother, or it clicks (`applyTargets` in `PelimanniEngine.h`).

## A complete answer or change also covers

- Which of the three kinds of change it is, and the proof.
- Reeds, synth and blends: who hears it; both hands; MPE and FL slides; tunes; Reeds Level and Synth Level at either end.
- 44.1 to 192 kHz, odd block sizes, `reset`, Panic, Stop; load, silent and played.
- Both mappings, the control, matrix arcs, guide, release note; the owner's ears.
- Vaskikas and Jousimies, which share most of these files ([ARCHITECTURE](../ARCHITECTURE.md#shared-code)).
