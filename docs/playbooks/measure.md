# Measuring: same sound, load, single sounds

Read this after any change to `Source/DSP/`, the presets or their tools.

## Prove that sounds are unchanged

`hash_presets` prints a hash of all samples for each preset. Same lines, same sound.

```sh
git worktree add /tmp/before HEAD        # the engine to compare with
mkdir -p build
g++ -std=c++20 -O2 -I/tmp/before tools/bench/hash_presets.cpp -o build/hash_before -lpthread
g++ -std=c++20 -O2 -I. tools/bench/hash_presets.cpp -o build/hash_after -lpthread
build/hash_before /tmp/before/Presets/Factory.jbank > /tmp/before.txt      # one or two minutes
build/hash_after Presets/Factory.jbank > /tmp/after.txt
diff /tmp/before.txt /tmp/after.txt      # nothing, or only lines with > at the end for new presets
git worktree remove /tmp/before
```

- It plays one chord. The word `phrases` after the bank plays each preset's tune instead: use it after a change to notes, slides, the left hand or the Tunebook. `keys` plays one key after the other, soft, middle and hard.
- Compare on one machine with one compiler.
- **It never runs `Source/Plugin/`.** It says nothing about a default or range in `Parameters.cpp`, the host's 0 to 1 scale, `ParameterReader::read`, the loading of presets, MIDI or the window; nor about a parameter that `Tests/PresetLoader.h` does not know, a value no preset uses, or a knob that moves.
- For what a preset leaves out it takes the default of the engine's structs, and some differ from the plugin's (plugin / here): **Bends Natural / Free**, Sub Level 0.3 / 0.35, Resonance 0.08 / 0.1, Key Track 0.4 / 0.5, Filter Env 1 / 2, Filter Attack 0.3 / 0.4, Velocity 0.4 / 0.5, Ensemble Rate 0.4 / 0.6, AT > Cutoff 1.5 / 2, AT > Vibrato 15 / 20, Slide > Cutoff 1 / 1.5, LFO rates 0.2 and 2 / 0.5, LFO Division 3 / 5. So it is right for before against after, and not quite for "how does it sound in the plugin". Slides: give `reedBends=2`.
- Where lines differ, `tools/bench/diff_presets.cpp` says by how many dB; its header has the commands.

A change that was meant to alter approved sounds needs the owner's ears, however small it is.

## Measure load

```sh
g++ -std=c++20 -O2 -I. tools/bench/bench.cpp -o build/bench
build/bench Presets/Factory.jbank cpu "Piano Accordion" /tmp/x.wav     # held notes, per cent of a core
```

- `NOTES` sets how many (8). The mode switches denormals off, as the plugin does, and runs **once**: repeat it, old and new in turn, one thread, and take the least of each. A busy machine reads half as much again.
- The whole bank: `tools/bench/load.cpp`, about twenty minutes. Its column `silent` is what an instance costs without a note, and a song pays that for each instance: 0.7 to 1.2 % in six presets on 2026-12-31. Eight held keys took 9 to 12 % by `cpu`, on a busy machine.
- These `g++` lines do not read `CMakeLists.txt`: a compiler flag set there is neither measured nor hashed ([build](build.md#compiler-flags)).
- Render test 15 fails above 20 % of a core with everything on, after three tries (7 has a limit of 15 %, 19 of 5 % for a silent instance). It failed once on GitHub's Mac at 22 to 24 % with a commit that read 12.5 % in another run. Run the job again and compare the figure before you look for a cause.

## One sound

`build/bench <bank> phrase "<preset>" out.wav [id=value ...]` with `PHRASE="start,length,note,velocity;..."` writes a WAV; a fifth number is the color, **counted from 0**; `LASTS=1` tells the engine how long each note will be, as FL Studio does; `SECS` is the length of the file (4). It plays without the tune unless `BOW=1`. For slides and pressure on single notes use `tools/bench/reeds/phrase.cpp`.

- Judge a player on many notes in one engine: the same seed draws the same reeds every time.
- `tools/bench/reeds/tell.py` says how well a program can tell our notes from recorded ones. It is a yardstick, not a goal ([D3](../DECISIONS.md)), and it needs recordings from outside the repository.
- `tools/bench/benchlib.py` still has Vaskikas' settings: name a preset yourself (its default does not exist), and set `reedOn` yourself (its `DRY` switches off winds, which are not here).

### A left hand note

Short and soft, as tunes play it. Held or hard it sounds right when it is not ([T5](../TRAPS.md)). The left hand is the fifteenth color, so **14** here:

```sh
LASTS=1 SECS=3 PHRASE="0,0.12,43,0.4,14;0.5,0.12,48,0.4,14;1,0.12,55,0.4,14;1.5,0.12,62,0.4,14;2,0.6,43,0.4,14" build/bench Presets/Factory.jbank phrase "Piano Accordion" /tmp/left.wav
```

Two basses, two notes of a chord, and one held to compare with. Repeat it with a bandoneon, a bayan, and a diatonic accordion or garmon (one bellows for both hands). Render test 10 asks that the sound from 0.03 to 0.06 s is at most 7 dB under the held note.

## A complete answer or change also covers

- What was compared (chord, `phrases`, `keys`), against which commit, on which machine, and what that cannot show.
- Soft, loud, low, high and short notes, and more than one instrument: an average hides them.
- Load before and after, in turn. Other sample rates, if the change depends on them (render test 9).
- Differences named preset by preset in dB. Sounds the owner approved ([D9](../DECISIONS.md)) are not changed on the way.
- Windows and Mac round otherwise: hashes hold for one machine, the tests on GitHub for all.
