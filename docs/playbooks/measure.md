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

- It plays one chord. The word `phrases` after the bank plays each preset's tune instead: use it after a change to notes, slides, the left hand or the Tunebook.
- Compare on one machine with one compiler.
- It goes through `Tests/PresetLoader.h`, not through the plugin.
- Where lines differ, `tools/bench/diff_presets.cpp` says by how many dB; its header has the commands.

A change that was meant to alter approved sounds needs the owner's ears, however small it is.

## Measure load

```sh
g++ -std=c++20 -O2 -I. tools/bench/bench.cpp -o build/bench
build/bench Presets/Factory.jbank cpu "Piano Accordion" /tmp/x.wav     # held notes, per cent of a core
```

- One thread, best of several runs, old and new in turn, denormals off (this mode does that). A busy machine reads half as much again.
- The whole bank: `tools/bench/load.cpp`, about twenty minutes (its header).
- Render test 15 fails above 20 % of a core with everything on. It failed once on GitHub's Mac at 22 to 24 % with a commit that read 12.5 % in another run. Run the job again and compare the figure before you look for a cause.

## One sound

`build/bench <bank> phrase "<preset>" out.wav [id=value ...]` with `PHRASE="start,length,note,velocity;..."` writes a WAV; a fifth number is the color, counted from 0. For slides and pressure on single notes use `tools/bench/reeds/phrase.cpp`.

- **Measure the left hand short and soft** (0.12 s, velocity 0.4): held or hard it sounds right when it is not ([T5](../TRAPS.md)).
- Judge a player on many notes in one engine: the same seed draws the same reeds every time.
- `tools/bench/reeds/tell.py` says how well a program can tell our notes from recorded ones. It is a yardstick, not a goal ([D3](../DECISIONS.md)), and it needs recordings from outside the repository.
- `tools/bench/benchlib.py` still has Vaskikas' settings: name a preset yourself (its default does not exist), and set `reedOn` yourself (its `DRY` switches off winds, which are not here).
