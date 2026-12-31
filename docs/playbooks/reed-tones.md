# The tone of the reeds: measured again, or judged

Read this to replace or add a table of reed tones, to compare our notes with recorded ones, or to hear the computed reeds. The tools are in `tools/bench/reeds/`; what came out of them is in [REED_NOTES](../REED_NOTES.md). **The recordings and their measurements (`.npz`) are not in the repository,** so the runs with them were not repeated. The replacing of one table was tried on 2026-12-31 with made-up figures.

`Source/DSP/ReedTones.h` holds only dB for each key, three loudnesses and 96 overtones. Which instrument uses what (`ReedBand::reedSet`):

| Table | Keys | Used by |
| --- | --- | --- |
| `kAccordionReedsA`, `B`, `C` | 28 to 109 | Accordions, bandoneon, bayan, concertina, garmon, **bass harmonica**, digital accordion, the reeds of the synth module accordion: another of the three for each row |
| `kHarmonicaReeds` | 48 to 96 | Blues, chromatic, tremolo and chord harmonica |
| `kMelodicaReeds` | 48 to 96 | Melodica |
| none: `ReedWaves::tab` in `Source/DSP/ReedVoice.h` computes them | | Transistor and tube accordion, the synth rows of the synth module accordion |

So a new table changes every sound of its row, approved ones too. A new instrument with a tone of its own needs a table of its own: one more in the file, in `ReedWaves` (`Set` before `drawn`, and `from`), and in `reedSet`.

## What you need

- **Packages:** `numpy`, `soundfile` for `measure.py` and everything that imports it (`notes.py`, `life.py`, `tell.py`), and the program `ffmpeg`. `scikit-learn` for `tell.py`, `scipy` for `fit.py` and for `.f32` files in `tell.py`.
- **Accordion:** `python3 tools/bench/reeds/measure.py <folder> acc.npz`. The folder has WAV files named as in TinySOL, `...Acc-ord-A#4-mf-...`: note, octave, and one of pp, p, mf, ff. Every key needs soft, middle and loud, or it borrows from its neighbors.
- **Harmonica, melodica:** `python3 tools/bench/reeds/notes.py <folder> <word> harp.npz [<word to leave out>]`. The folder has `<id>.mp3` and an `index.json`: `{"<id>": {"lic": ..., "title": ..., "user": ..., "q": ...}}`. It passes over entries without `lic`, and licenses with `nc` in them. `tables.py` then uses only notes between keys 57 and 97.
- **Licenses:** only recordings whose license allows it; credits go into `LICENSE.txt`. Recordings are never committed.

## Replace one table only

**`tables.py` writes the whole file,** all five tables, from three measurements (`tables.py <acc.npz> <harp.npz> <ReedTones.h> <melo.npz>`, in this order). Without the old measurements the other tables would be lost. Take its functions instead:

```sh
python3 - new.npz <<'EOF'
import io, sys
sys.path.insert(0, "tools/bench/reeds")
from tables import harmonica, tail, write
name = "kHarmonicaReeds"                       # for the melodica: "kMelodicaReeds", and harmonica (..., "melodica", 3.)
table, keys = harmonica (sys.argv[1])
new = io.StringIO(); write (new, name, tail (table, keys[0]))
path = "Source/DSP/ReedTones.h"; text = open (path).read()
at = text.index ("inline constexpr signed char " + name + "["); end = text.index ("};\n", at) + 3
open (path, "w").write (text[:at] + new.getvalue() + text[end:])
EOF
python3 tools/bench/reeds/low_harp.py Source/DSP/ReedTones.h       # after a new HARMONICA table only, and once
```

`git diff --stat` must show changes in that table alone. `low_harp.py` draws keys 48 to 65 of the harmonicas from thirteen players, since the owner found the low ones thin; its own figures are in the script. Leave it out only if the new recordings go down there, and say so.

**Tuned by ear to the old harmonica table,** and to be heard again: `body` of each harmonica in `ReedInstruments.h`, `kHarpBright` and `kHarpOpens` in `ReedBand.h`, and the treble in `ReedBand::hands`.

## The judge

`python3 tools/bench/reeds/tell.py theirs=<folder> ours=<file.f32>` says how often a program puts a held note to the right one: 50 is a guess, and two recorded accordions give 88. It takes the average color out first, so **it judges how a note lives, not whether a new table is right.** For the tone, compare overtones and listen.

- `ours` is **one** channel at 48 kHz, notes of exactly 2 s one after the other, three for each key from 28 up. The program that wrote it (`ren.cpp`) was never committed, and `play.cpp` and `phrase.cpp` write two channels.
- It keeps what it measured of a folder in `/tmp/tell_*`: remove that when the folder changes.
- It is a yardstick, not a goal: changes made for it sounded worse ([D3](../DECISIONS.md)).

## The computed reeds

The way before the measured one ([D2](../DECISIONS.md)). To hear it beside today's, build the bench twice (tried):

```sh
mkdir -p build
g++ -std=c++20 -O2 -I. tools/bench/bench.cpp -o build/bench
g++ -std=c++20 -O2 -DPELIMANNI_WORKED_OUT_REEDS -I. tools/bench/bench.cpp -o build/bench_computed
for b in bench bench_computed; do PHRASE="0,2,60,0.7;0,2,64,0.7" SECS=3 build/$b Presets/Factory.jbank phrase "Piano Accordion" /tmp/$b.wav; done
```

The switch replaces **every** instrument: harmonicas lose their table, and transistor and tube accordion their tabs. For a judgment use accordions only. In the plugin: a build folder of its own with `-DCMAKE_CXX_FLAGS=-DPELIMANNI_WORKED_OUT_REEDS`. Never in a build that goes out.

## Check

Render tests 9, 9b, 10 and 16; `hash_presets` unchanged for all presets that do not use the table, and the changed ones named by `diff_presets`.

## A complete answer or change also covers

- Which presets change: all of these instruments, also in blends, as Second Instrument, and the approved Blues Harp line ([D9](../DECISIONS.md)).
- Low, middle and high keys, soft and loud; the step to the keys beside.
- Levels: `make_presets.py --last 504 --only "..."` for changed presets that are off by half a decibel or more ([presets](presets.md)).
- Credits in `LICENSE.txt` and the header of `ReedTones.h` (the text is in `tables.py`); figures in REED_NOTES; a line in DECISIONS.
- The owner's ears, old beside new, before it goes into a build.
