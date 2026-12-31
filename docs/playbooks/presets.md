# Presets

Read this before you touch `tools/preset_list.py`, `tools/preset_rows*` or anything in `Presets/`. Tunes: [tunes](tunes.md).

Users' favorites go by a preset's name, hosts by its number (`getNumPrograms`), songs by its sound. Nothing is released yet, but builds have been played: add at the end, and change an existing preset only when the task asks for it.

## The files, in the order of the bank

1. `tools/preset_list.py`: longer ones, written with `add (...)`.
2. `tools/preset_rows_reeds.txt`, then `tools/preset_rows_more.txt`: one preset a line. `tools/preset_rows.py` explains the letters.
3. `tools/make_presets.py` has the shared words (`ALONE`, `BLEND`, rooms, effects), checks ids and ranges, levels, and writes `Presets/Factory.jbank` and `tools/preset_trims.json`. Never edit those two by hand.

## Add a preset

1. Category: one of the six there are, since the Play page has a button for each (`kKinds` in `Source/Plugin/PlayPage.cpp`) and shows no others. Style: a short name from `STYLES` in `preset_rows.py`.
2. **Put its line at the end of `tools/preset_rows_more.txt`,** under an `@` line of its own if the last group is not the right one:

   ```
   @ Accordions piano Classic
   Name | wa | r8 mu.4 ro.3 | What it is for.
   ```

   Nowhere else. A line at the end of `preset_rows_reeds.txt` or of `preset_list.py` moves the numbers of all presets after it, gives later presets of that style another opening tune (15 and 36 of them, tried with a waltz on 2026-12-31), and `--last` would level the wrong ones. The docstring of `make_presets.py` still says "at the end of their group": that is the old way.
3. `python3 tools/make_presets.py --last N`, N being how many are new. It levels only those (g++, half a minute, helpers in `/tmp`).
4. Raise the counts in `README.md`, `docs/RELEASE_NOTES.md`, `docs/website/page-text.md` and the guide.
5. The owner listens. Only the owner's ears approve a sound.

What the flags do:

| Command | Effect |
| --- | --- |
| no flag | **Levels the whole bank again.** Trims move by half a decibel or more where they differ. Do not use it |
| `--last N` | Levels the last N, leaves the rest |
| `--last N --only "One; Another"` | Of the last N, only those named |
| `--only` alone | **Counts as no flag: levels everything** |
| `--keep` | Writes the bank with the trims as they are. Two seconds |

**Check:** `git diff Presets/Factory.jbank` shows additions only; `./build/PelimanniRenderTests /tmp/r 16` passes (one chord of every preset, with its tune off: clean, in level, a name of its own); `hash_presets` is unchanged for the older ones ([measure](measure.md)).

## Change one that exists

Change its line, then `--keep`. If its level has to follow: `--last 504 --only "Its Name"`, the first number being the size of the bank (`--keep` prints it). It is leveled by the target for all, -19 dB.

**A new name** moves neither its place nor its opening tune, but:

- **Rename its key in `tools/preset_trims.json` too.** Levels are kept by name. With `--keep` a renamed preset gets 0 instead, without a word ("First Set": 4.5 dB too loud); `--last` stops with a KeyError (both tried).
- `git grep -n "Old Name"`: tunes written for it, tests, `docs/website/page-text.md`, the guide.
- Stars and Recent go by `Factory/<name>`, and nothing looks for old names. Before 0.1.0 only testers lose them. **After it, a rename, a new place or a removal needs the owner's second yes** ([CLAUDE.md](../../CLAUDE.md#rules-that-must-hold)): a removal or a new place also moves program numbers in VST3 and Audio Unit hosts. Songs keep their sound, since they store values. Offer a new description, or a new preset at the end.

## What the tools do on their own

- **The opening tune.** `preset_rows.py` deals out each style's tunes in turn, by the order of presets in the bank. To give a new preset a tune of your choice, add a letter to `LETTERS` in `preset_rows.py`, such as `tn="bowPhrase"`, and write `tn100` in its line (tried on 2026-12-31).
- **Harmonicas** play only the melody of their tune, bass harmonicas the bass, chord harmonicas the chords.
- **`checked`** stops at an unknown id or a value out of range. Since `cb77e7f` it also catches a digit in the wrong place in an LFO's name; for the matrix, gate steps and colors it still ignores digits ([T3](../TRAPS.md)).
- In a blend, `en` in a line means the ensemble and not the note ends. Everywhere, `re` is halved and `gm` taken times 0.85, both with a ceiling, and `A` is at least 0.005 (`settings` in `preset_rows.py`).

## A complete answer or change also covers

- **Cutoff:** a preset of reeds alone stores none, and a low-pass Cutoff then does nothing on it (a known fault, [STATUS](../STATUS.md)). If it is meant to be turned, store one: `co3500`.
- Its tune, listened to: test 16 plays none.
- Soft and hard keys, low and high, one key and a chord; both hands, if it has two; a slide. Load, for a blend with grains and effects.
- What plays by itself is marked in the Browser from its settings; nothing to write.
- Older presets unchanged: `git diff` and `hash_presets`, both ways (chord, `phrases`).
