# Decisions

What was decided, why, and what was rejected. Read the entry before you undo something that looks odd. Dates are of December 2026. **Owner** marks the owner's own word; the others were made while building, with the evidence named.

A new decision gets the next number at the end and a line in the index. A replaced one stays, with "Superseded by" in its status, here and in the index. What Pelimanni took over with the code of Vaskikas and Jousimies is explained in their decision logs.

| | Decision | Status |
| --- | --- | --- |
| D1 | A repository of its own, sharing code by copies | Holds |
| D2 | Reeds are measured, not worked out | Holds |
| D3 | The judge program is a yardstick, not a goal | Holds |
| D4 | Breath roughens the overtones, it is no noise beside them | Holds |
| D5 | Bends: Natural is the default | Holds |
| D6 | Basses from A1 | Superseded by D7 |
| D7 | Nothing in the left hand sounds below what is written | Holds |
| D8 | Tango, blues and house come from bars written by hand | Holds |
| D9 | What the owner approved stays as it is | Holds |
| D10 | The look is a tanssilava | Holds |
| D11 | Tunebook for users, Bowshots in code | Holds |
| D12 | Order free until the first test build | Superseded by D13 |
| D13 | The order of parameters and lists is frozen | Holds; one exception, 31 December |
| D14 | The site is the home of the plugin | Holds |
| D15 | US English everywhere a user reads | Holds |
| D16 | Agents make the reel by script, the owner approves it | Holds |
| D17 | The guide's source is a private document of the owner's | Holds |
| D18 | Cutoff on reeds is a filter for each note, at rest from home upward | Holds |
| D19 | Floating point stays strict | Holds |

### D1. A repository of its own, sharing code by copies
30 December. Pelimanni began as a copy of Vaskikas `a543392` ([ORIGIN](ORIGIN.md)) with an identity of its own, so that both can be installed side by side. Brass, woodwinds, organ, the orchestra of the hits, the XY pad and all presets were taken out (`d7da534`).
Status: holds. **Owner,** 31 December: fixes are carried over by hand, and each repository has a short Relatives section.

### D2. Reeds are measured, not worked out
30 December, `7cc4860`. A tongue computed from physics stayed 6.7 dB from recorded reeds, overtone by overtone. So the color comes from recordings (`Source/DSP/ReedTones.h`), and starts, pressure, pitch and ends are computed. The computed kind is still there behind `-DPELIMANNI_WORKED_OUT_REEDS`; it replaces every instrument, harmonicas and electronic ones too ([how to hear it](playbooks/reed-tones.md#the-computed-reeds)). Recordings are measured, never committed. Figures: [REED_NOTES](REED_NOTES.md).
Status: holds.

### D3. The judge program is a yardstick, not a goal
30 December, `e01a036`. `tools/bench/reeds/tell.py` tells our notes from recorded ones in about nine cases of ten. More unrest, more air and another body made harmonicas worse by it, not better. The ear decides.
Status: holds.

### D4. Breath roughens the overtones, it is no noise beside them
30 December, `b3a9211`. **Owner** heard a "granular hiss". Measured on 160 notes: recorded players have little noise between overtones. The air beside the tone went down by 17 dB, and each overtone is stirred instead.
Status: holds.

### D5. Bends: Natural is the default
30 December, `2ceb347`. **Owner:** a slide should sound as the instrument makes it. A harp bends its reed, an accordion runs over the keys, electronic ones slide as told. Free (as drawn) and Real (one reed only) remain. The line leaned on every half step at first; that was removed in `8bce436`, since no recorded player does it.
Status: holds.

### D6. Basses from A1
30 December, `b9eebad`. **Owner:** "does the instrument reach those lows in reality?" The reeds had been counted down to 14 Hz. Every bass row got twelve reeds from A1.
Status: Superseded by D7 the same day.

### D7. Nothing in the left hand sounds below what is written
30 December, `9474cfc`. **Owner:** "way too low, out of the accordion's natural register". Basses lie from G2, chords from G3 (`kBassReeds`, `kChordReeds`), in tunes, piano roll and reeds. Only the register Deep keeps the row from A1. This is about bass buttons (`reeds::bass`, nine of the eleven left hands). Bandoneon and bayan play their left hand as written; the bayan's left register Full adds a row an octave below. An instrument without a left hand lifts notes in that color by octaves to its lowest key. `3a03685` then made short, soft notes speak in 0.03 s. Supersedes D6. Guard: render test 10.
Status: holds. The owner's verdict on the last step is not recorded (Q2).

### D8. Tango, blues and house come from bars written by hand
30 December, `b9eebad`. Rules made them sound alike. `tools/tunes_licks.py` puts whole bars together. The other styles come from rules in `tools/tunes_styles.py`.
Status: holds.

### D9. What the owner approved stays as it is
30 December. **Owner.** Round 5: humppa, jenkka, polka, waltz, musette, Cajun, norteno, country, jazz, classical, trance. Round 8: a recorded player's own pitch line on the Blues Harp. No test compares the sound: use `hash_presets` ([measure](playbooks/measure.md)).
Status: holds.

### D10. The look is a tanssilava
30 December, `b3a9211`. **Owner:** "lose the fantasy theme", "a folk music/Finnish iskelmä vibe", contemporary fonts. The Scene is a Finnish dance pavilion by a lake; the brassworks of Vaskikas is gone. Knobs are drawn by the window instead of the picture. Dark and Light stay for clarity. [FORGE_LOOK_NOTES](FORGE_LOOK_NOTES.md), top block.
Status: holds.

### D11. Tunebook for users, Bowshots in code
30 December. Files, classes and ids (`bow*`) keep the old name, so that fixes can be carried over.
Status: holds.

### D12. Order free until the first test build
30 December. Parameters and lists could be moved until a test build was out.
Status: Superseded by D13.

### D13. The order of parameters and lists is frozen
31 December. **Owner.** Builds had been played in FL Studio, which stores automation by position and as a share of the list. New parameters and tunes go to the end, new list entries into spare places. `Tests/FrozenLists.txt` holds the order, the MIDI test compares it (`0367fe5`). Supersedes D12.
**Owner,** 31 December, one exception before 0.1.0: every list without spare places got some, once, and `reedBends` more ([table](playbooks/choice-lists.md)). Automation of those lists made with test builds shifts; presets and saved songs keep their numbers.
Status: holds.

### D14. The site is the home of the plugin
29 December. **Owner:** everything made for the plugin names eetusalin.fi and never points to GitHub alone; direct download links are fine; an address in a reel is always the site's.
**Owner,** 31 December: the README too sends people to the site, and links to GitHub only for building and source. The reel's MP4, and files too large for the site, stay on GitHub's releases.
Status: holds.

### D15. US English everywhere a user reads
26 December. **Owner,** for all plugins. The file of favorites is `Favorites.txt` here; the relatives keep the older `Favourites.txt`, which was released. Code comments may differ.
Status: holds.

### D16. Agents make the reel by script, the owner approves it
31 December. **Owner.** Nothing is released before the owner has approved it. Whether 0.1.0 may go out without a reel was not asked. The scripts here still hold Vaskikas' music ([release](playbooks/release.md#the-reel)).
Status: holds.

### D17. The guide's source is a private document of the owner's
31 December. **Owner.** The PDF is exported from it. An agent who has to change the guide asks the owner for access; the address never goes into this public repository.
Status: holds.

### D18. Cutoff on reeds is a filter for each note, at rest from home upward
30 December, `d7da534`. `ReedBand::filter` in `Source/DSP/ReedBand.h` sends the sound of every note through a filter of its own.
- **Low-pass** (both): at rest while Cutoff stands at its *home*, where the preset has it, **or above**: not a sample changes, and turning up makes no reed brighter. Below home it closes.
- **Band-pass, high-pass, notch:** there as soon as they are chosen, at the frequency Cutoff names; home does not matter to them.
- It is mixed in and out over 12 ms, so that it does not click.

Taken from Vaskikas: home, the types, and where a filter stands (`filterStandsAt`). **Not taken:** Vaskikas' filter, a figure for each overtone, which also brightens above home. Its class `OvertoneFilter` is still in `ToneFilter.h` and nothing uses it; comments that say reeds go through it are wrong. Why it was left is written nowhere. Inferred: reeds play finished waves (`ReedWaves`), with no overtones left to weigh one by one.
Status: holds. Until 31 December 394 presets, which store no Cutoff, had no home, so Cutoff did nothing there; `loadPresetFromXml` now takes the default ([T20](TRAPS.md)).

### D19. Floating point stays strict
Never written down before 31 December; the code depended on it all along. Rejected: `-ffast-math` and its like, for speed. Tried on that day: the safety net no longer sees a value that is no number (render test 6b fails), and the hashes of six presets of six changed, so that no later change could be proven silent.
Status: holds.
