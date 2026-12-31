# Tunes of the Tunebook

Read this before you touch `tools/bowshots_parts.py`, `tools/tunes*.py` or `tools/make_bowshots.py`. Projects and presets hold a tune by its number, so all 608 keep theirs.

The library is, in this order: four old phrases (`FIRST` in `make_bowshots.py`), four written by hand (`PHRASES` in `bowshots_parts.py`), and 600 made by `tunes.py` from the styles in `tunes_styles.py`; tango, blues and house from whole bars in `tunes_licks.py`.

**Do not follow the comments "add new ones at the END of PHRASES":** the 600 stand after it. Tried on 2026-12-31: one phrase appended there moves all 600 and changes 479 presets. A higher `count` in a style moves every style after it. Both recipes below were tried the same day: no tune moved and no preset changed.

## First, once: keep the presets' opening tunes

`preset_rows.py` deals the tunes of a style out to its presets. With more tunes in a style, the presets that began again from the first would open with another one. Stop that before the first addition: in the line with `mine = [...]`, change `i > 7` to `7 < i < 608`. New tunes are then in the Tunebook, and no preset opens with them by itself.

## Add tunes by style

Add a **new `style (...)` entry at the end of `tools/tunes_styles.py`,** after Classical, with the name of an existing style, `count=` how many, and `names=` of its own. Entries of one style may stand apart (Balkan has two). A new *name* of a style is more work: `kBowGenreNames` and `kBowGenres`, `STYLES` in `preset_rows.py`, and render test 12b asks for 25 tunes in each.

## Add one written by hand

Once, put later phrases after the generated ones:

- `in_parts` in `tools/make_bowshots.py`: `bowshots_parts.PHRASES[:4] + tunes.tunes({q["name"] for q in FIRST + bowshots_parts.PHRASES[:4]}) + bowshots_parts.PHRASES[4:]`
- `_older` in `tools/preset_rows.py`: `make_bowshots.FIRST + bowshots_parts.PHRASES[:4]`

Then append `players (...)` to `bowshots_parts.py`. Once a phrase by hand has gone out in a build, a new style in `tunes_styles.py` would push it back: from then on add by hand, or cut that style out of the list and put it behind in the same way.

Notation is at the top of `bowshots_parts.py`, but **its list of colors is Vaskikas'** (winds). Here 1 and 16 are auto, 2 plain, 3 soft, 4 staccato, 5 accented, 6 marcato, 7 legato, 8 bellows shake, 9 bend in, 10 fall, 11 trill, 12 grace note, 13 wah, 14 rough, **15 left hand** (`kReedLaneNames`). Every tune needs all three parts, or render test 12b fails: melody with `lead ("...", 1)`, chords with `part ("...", 15)`, and bass with `part ("...", 128 + 15)`. The 128 says that it is the bass (`kBowBass`); without it the notes count as chords.

## Then

1. `python3 tools/make_bowshots.py` (a second), then `python3 tools/make_presets.py --keep`.
2. Counts in `README.md`, `docs/RELEASE_NOTES.md`, `docs/website/page-text.md` and the guide.
3. `PelimanniMidiTest lists`, then `write-lists` ([parameters](parameters.md)).

**Rules of the sound:** basses from G2 and chords from G3 ([D7](../DECISIONS.md)). A slide needs a point every 4 ms. One bellows is one pressure: a soft chord struck under a loud melody note comes out loud.

**Check:** `git diff --stat` shows no change in `Presets/Factory.jbank`; `lists` names only tunes added at the end; render tests 10, 12 and 12b pass. 12b checks each tune's parts and the names of four of the old phrases; only `lists` sees that a tune has moved.
