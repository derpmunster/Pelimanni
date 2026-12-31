# Architecture

The parts, how sound and data flow, and what the parts promise each other. Read it before you change code you do not know. For steps, go to the [playbooks](playbooks/); for reasons, to [DECISIONS](DECISIONS.md).

## Signal path

`Source/DSP/PelimanniEngine.h` is the whole instrument, in plain C++. (The drawing at its top still names Vaskikas' players and XY pad: this one holds.)

```
keys -> tune player (Bowshots.h, only when on) -> strikeKey: one note, or a chord on a key (Hits.h)
  -> 32 x PerNoteVoice (synth) -> case (Hybrid.h: SynthBody) -> Ensemble --+
  -> ReedBand: up to 48 notes, 5 reeds each, air for each hand ------------+-> grains (Granular.h)
  -> trance gate -> tail of a hit (HitHall) -> 7 effects in the user's order -> saturation -> output -> limiter
```

Inside `ReedBand::make`, for each block: air of each hand -> reeds of each note -> the note's filter (`ReedBand::filter`) -> **`bus[0]` right hand, `bus[1]` left hand** -> air noise and body of each hand -> one sum, `dry` -> key noise, hands around a harp, amplifier, room.

- The hands are apart only from the notes to `dry`. An effect or a level for one hand belongs there; a separate output would need its own way through all that follows, here and in `PelimanniEngine::render`.
- Which hand a note is in: `n.left`, decided in `noteOn` by its color, the split and Left Hand. Rows in the tone chamber go through `chest` into `bus[0]`; no left register has such rows today.
- Air is not always apart: with `oneBreath` 1 (harmonicas, melodica, diatonic, garmon, concertina) both hands use `hand[0]`.

Reeds Level and Synth Level mix reeds and synth. In a blend the synth can breathe with the reeds of the same key, sound out of a case, or take over from the reeds.

## Where things are

| Path | What |
| --- | --- |
| `Source/DSP/ReedInstruments.h` | The 18 instruments (`ReedId`), their rows, registers, natures, bodies, and where basses and chords begin |
| `Source/DSP/ReedVoice.h`, `ReedTones.h` | One tongue and its waves; the measured overtones (generated) |
| `Source/DSP/ReedBand.h` | The player: bellows, notes, left hand, note colors, bends, hands, amplifier, room |
| `Source/DSP/Hybrid.h`, `Chamber.h`, `StagePlaces.h` | Reeds and synth as one; ring of the case; places in the room |
| `Source/DSP/EngineA.h`, `PerNoteVoice.h`, `Envelope.h`, `Modulation.h` | The synth's oscillators, one note, envelopes, LFOs and matrix |
| `Source/DSP/ToneFilter.h`, `LadderFilter.h` | Cutoff and Type for the synth, and where a filter stands. The reeds' own filter is `ReedBand::filter` ([D18](DECISIONS.md)) |
| `Source/DSP/Hits.h` | Chord on a key, one shot, tail |
| `Source/DSP/Bowshots.h`, `BowshotsLibrary.h`, `BowshotsMidi.h` | The Tunebook: player, types and styles, MIDI export |
| `Source/DSP/FxSuite.h`, `FxExtras.h`, `FxParams.h` | TapparSAW's effects (generated); additions to them; the table of their parameters |
| `Source/Plugin/Parameters.cpp` | Every parameter, in the host's order; `ParameterReader` |
| `Source/Plugin/PluginProcessor.cpp`, `PresetManager.cpp` | JUCE processor, state; banks, favorites, Browser data |
| `Source/Plugin/PluginEditor.cpp` and one file for each page | The window. `PlayPage`; `PresetsPage` is the Browser; `SynthPage`, `InstrumentPanel` and `EnvelopeEditor` (with the tab Hits) are the Synth page; `FxPage`; `BowshotsPage` is the Tunebook |
| `Source/Plugin/PelimanniLookAndFeel.h`, `Widgets.h` | All colors and letter sizes; the controls |
| `Source/FL/Pelimanni_FL.cpp` | FL Studio's native wrapper |
| `Source/Midi/MidiExpressionRouter.h` | MIDI and MPE for VST3, AU and the app |
| `Source/Standalone/StandaloneApp.cpp`, `Source/Plugin/ControllerMap.cpp` | The app; its links from controller knobs to controls |
| `Tests/RenderTests.cpp`, `Tests/MidiTest.cpp`, `Tests/FLHostTest.cpp` | Engine; processor and frozen lists; the FL plugin in a stand-in host |
| `tools/bench/` | Measuring programs, and a way to use and photograph the window |

Pages by number in code: 0 Synth, 1 FX, 2 Tunebook, 3 Browser, 4 Play. On screen: Play, Browser, Synth, FX, Tunebook. A new window opens on Play (`windowPage` in `Source/Plugin/PluginProcessor.h`), one opened again where it was left.

## From a parameter to the sound

1. `Source/Plugin/Parameters.cpp:createParameterLayout` makes the list. Position is the host's number, the id is what is saved, in real units (Hz, seconds, dB).
2. `ParameterReader::read` copies the atomics into `EngineParameters` once per block, and puts back any value that is no number.
3. `PelimanniEngine::setParameters` takes the targets; continuous ones are smoothed.
4. **`Tests/PresetLoader.h:parametersFromValues` is the same mapping a second time,** without JUCE. Render tests, bench and preset leveling use it. A parameter that is missing there is silently ignored by all of them.

## Threads

- **VST3, AU, app:** `processBlock` -> `startBlock` (parameters, transport, requests of the window) -> render, split at every MIDI event -> `finishBlock` (meters).
- **FL Studio:** the wrapper owns its voices and drives the engine in chunks of 256 samples under its own lock (`beginExternalBlock`, `render`, `endExternalBlock`). FL's own calls that call back are made outside that lock.
- **Window to audio:** atomics only (`windowKeys`, `tryRequest`, `panicRequested`, `bowDeckRequest`).
- **The engine** has no lock. Call it from the audio thread, or under the lock in FL.

## Notes and keys

Every note has a `NoteKey`. FL's begin at 0x10000000 and the Tunebook's at 0x40000000; notes of the Browser and the extra notes of a chord on a key are negative. Pitch, pan, volume, brightness and pressure go to one key. In FL they come from `FinalLevels` (Mod X is brightness, Mod Y pressure), elsewhere from MPE. The color of a note (FL's piano roll, or the MIDI channel when MPE is off) says how it is played; color 15 is the left hand. CC 2 and the mod wheel move the bellows.

## Saved state

- APVTS XML with the properties `fxOrder`, `cutoffHome`, `presetName`, `version` and `keyboard`. FL wraps it in a header: magic `PLMI`, 1, size.
- `cutoffHome` is where the preset has Cutoff ([D18](DECISIONS.md)). It is a property, not a parameter. Where it is missing or 0, a project takes its stored Cutoff (`setStateInformation`), and a preset the Cutoff it stores. **A preset that stores no Cutoff gets 0,** which the engine reads as "wherever Cutoff is now": a fault, see [STATUS](STATUS.md).
- User files are in `Documents/Pelimanni/`: `Presets/*.preset`, `Packs/*.jbank`, `Favorites.txt`, `Recent.txt`, `Play on click.txt`, `Look.txt`, `Controllers.txt`.

## Generated files

Change the source and run the generator. Never edit the result.

| File | Made by |
| --- | --- |
| `Presets/Factory.jbank`, `tools/preset_trims.json` | `tools/make_presets.py` ([presets](playbooks/presets.md)) |
| `Source/DSP/BowshotsLibraryData.h` | `tools/make_bowshots.py` ([tunes](playbooks/tunes.md)) |
| `Source/DSP/ReedTones.h` | `tools/bench/reeds/tables.py`, **then `low_harp.py` once** ([reed-tones](playbooks/reed-tones.md)) |
| `Source/DSP/FxSuite.h` | `tools/port_fx.py`; fits TapparSAW's tag `v1.11.0`, not `v1.12.0` or later ([T13](TRAPS.md)) |
| `Resources/Look/*.jpg` and the masks | `tools/look/pavilion.py`, `instruments.py`, `pack.py` (Blender) |
| `Resources/Brand`, `installer/pictures` | `tools/make_brand.py` from the renders of `tools/look/sign.py` |
| `Tests/FrozenLists.txt` | `PelimanniMidiTest write-lists` ([parameters](playbooks/parameters.md)) |

## Shared code

Compared on 2026-12-31 at `3a03685`, product names aside, with Vaskikas `d136171` and Jousimies `f12cd19`. Compare again before you rely on it.

- **The same in all three:** `AnalogDrift`, `Ensemble`, `Envelope`, `Granular`, `Hits`, `LadderFilter`, `MasterBus`, `TranceGate` (all `Source/DSP`), `ControllerMap`, `FxPage.h`, `StandaloneApp`, `Tests/DenormalsOff.h`, `cmake/FetchFLSDK.cmake`, `tools/release.sh`, `load.cpp`, `diff_presets.cpp`, `build_window.py`.
- **The same in Vaskikas too:** `Chamber`, `Four`, `FxExtras`, `FxSuite`, `StagePlaces`, `MidiExpressionRouter`, `FxPage`, `KeyboardView`, `tools/port_fx.py`, the build workflow; `FxParams`, but for a comment.
- **A few lines apart from Vaskikas:** `PerNoteVoice`, `ToneFilter`, `DspUtils`, `BowshotsMidi`, `PluginProcessor`, `PresetManager`, `Widgets`, `Pelimanni_FL.cpp`.
- **Different on purpose:** the engine, reeds against winds, parameters, look, tunes and preset tools.
- **Only here:** `Tests/FrozenLists.h` and its list, the Play page, `keepsToSong` (a tried tune follows a moved tempo), the build number in About.

Which fix is where: [carry-over](playbooks/carry-over.md#who-has-what).
