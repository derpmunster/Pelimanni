# How the reeds are made

> **History of 30 December 2026, Pelimanni's own.** The figures hold. Two passages are superseded where they stand: basses "from A1" (now G2, [D7](DECISIONS.md)) and "the line leans on each half step" (removed the same day, [D5](DECISIONS.md)). `match.py` was never committed. In the title of a section, "stage" and "listening round" are of that day.

## Two ways, tried side by side (30 December 2026)

**Worked out** (`ReedTongue`): a tongue that swings nearly as a sine in a slot, the air it cuts, the change of that air. Fitted to
689 recorded accordion notes (TinySOL) together with one curve for the case, it stays 6.7 dB away from a recorded reed, overtone by
overtone: 8 to 10 dB between keys 44 and 68, 1.5 to 4 above 84. The rest is every reed's own: two reeds of the same key in the same
accordion are 8.7 dB apart, as far as two neighbors (7.7).

**Measured** (`DrawnTongue`): the overtones of three recorded reeds for every key, soft, middle and loud (`ReedTones.h`, written by
`tools/bench/reeds/tables.py`), as waves that go over into each other with the swing of the same worked-out tongue. Starts, pressure,
pitch and the end are worked out; only the color is drawn. This one is used. `-DPELIMANNI_WORKED_OUT_REEDS` brings back the other.

Load, a C major chord on the full register (20 reeds): under 1.4 % of a core for both.

## The yardstick

`tools/bench/reeds/tell.py` looks at held notes and says which of two accordions they are from; the microphone's color is taken out.

| who | straight line | forest |
| --- | --- | --- |
| two recorded accordions (TinySOL, PhonosUPF on Freesound) | 88 % | 87 % |
| PhonosUPF and Pelimanni, first try | 92 | 95 |
| PhonosUPF and Pelimanni now | 93 | 93 |
| TinySOL and Pelimanni now | 99 | 100 |

After the notes learned to bloom and lean (f292572): PhonosUPF and Pelimanni 92 / 90.

Harmonicas (two groups of players from Freesound, and the blues harp from key 59 up):

| who | straight line | forest |
| --- | --- | --- |
| the two groups of players | 73 % | 74 % |
| first group and Pelimanni | 90 | 88 |
| second group and Pelimanni | 90 | 94 |

The gap is wider than ten points. Tried and thrown out: more unrest (2.4 and 3.0 for 1.8), more air (18 dB for 13), another body; each made it 92 to 99. The players differ from each other in opposite directions (one group is calmer than Pelimanni, the other livelier), so no single figure closes it.

TinySOL is one careful player in one studio: its notes are more alike than any other's, and a program knows it from everybody.

## What recorded reeds do (TinySOL)
- Soft to loud: 21 dB. The pitch falls about 10 cents at key 44, 5 at 60, none at the top.
- Held: pitch wanders about a cent below key 64, .1 to .3 above 76; every overtone some tenths of a dB, slowly, each on its own. Faster than nine times a second nearly nothing.
- Air between the overtones: 38 to 53 dB under the tone, the most in the lowest reeds.
- Start, until 6 dB under full: 140 to 210 ms soft, 36 to 75 middle, 22 to 50 loud. In low reeds the high overtones come 50 to 100 ms later. Pelimanni is quicker when loud, for the fingers.
- End: 10 dB down in 10 to 70 ms, then the room.

## The other instruments (stage 5)
- **Melodica**, against 37 recorded ones: its air was 8 dB too loud. With none added the straight judge finds 82 % and the forest 88 % (before: 91 and 95). More unrest (2.8) and more light at the top both made it worse.
- **Accordion with a synth module**: its rows are two kinds. "Reeds" are the middle reeds as in the others; the "Synth" rows are the transistor accordion's waves, which do not sink with the bellows.
- **Digital accordion**: the accordion's own waves with little unrest, clean on purpose.
- **Jazz, diatonic, garmon** play the measured accordion reeds with their own rows, tuning and case. **Concertina, garmon, bass and chord harmonica**: hardly any free recordings were found, so they are built from their makers' layouts and from their relatives, not measured.
- A swell in a phrase is given in dB of loudness. The reeds took it as pressure and came out a third too even (-9 dB was heard as -6): `ReedBand::render` makes up for it.

## Reeds and synth together (stage 6)
- `synthWave`: saw, square, thin pulse, triangle, organ, glass, all as loud as a saw. The first three are drawn with corrected edges, the last three from tables in three widths (`PartialWaves`), so nothing folds back.
- `reedWay` Endless: the bellows never turns, only breathes (one breath in about ten seconds, 1.4 dB either way).
- One bellows is one pressure: a soft chord struck under a loud melody note comes out as loud as the melody, as on the real thing. Write melody and chords apart in time, or give the chords to the left hand or the synth.
- With "Start from" at the reeds, the synth has to be about as loud as the reeds: Fog After the Reed has the reeds at 42 %.

## Breath and slides of the harmonicas (after listening round 1)
The owner heard a "granular hiss" and slides that "sound off". Measured on 160 held notes from 59 recordings, how much of an overtone's strength stands beside it:
- 12 to 30 Hz away ours had 10 to 25 dB more than recorded ones: a pitch that trembled too fast. Now the breath leaves the pitch nearly still.
- Between the overtones ours had 6 to 10 dB more from the seventh on, and noise up to 15 kHz: air that stood beside the tone. It is 17 dB down now, and in its place the breath roughens every overtone itself (`ReedNature::breath`, `kWind` in `ReedVoice.h`), least the first ones. All five bands now lie between the cleanest and the middle recording.
- 185 slides in 46 recordings: .6 of a half step (a fifth of them .9), 50 ms from a tenth to nine tenths, half of the way done after a third of the time, 6 dB louder and brighter when the note arrives. Ours took 95 ms and changed its reed on the way. A reed bent by a mouth now stays the same reed, softer and darker.
- The chromatic one's grace and trill are its button, half a step; the blues harp's trill is a shake with the next hole.
- Clips: a slide written as a few points is a staircase. Write it every 4 ms.

## The bass buttons and the written styles (30 December 2026, after listening round 5)
- The owner heard it: "does the instrument reach those lows in reality?" It does not. The bass rows were counted down from the written note, so the deepest reeds stood at 14 to 27 Hz. Now every bass row has twelve reeds as in the instrument, the deepest from A1 (superseded by the next point; `bassReed`); the chord buttons and the right hand are what they were.
- And again (FL Studio, 22:42): "when i play a not of that color in the piano roll they sound way too low, out of the accordion's natural register". The reed at A1 went with every bass button, whatever was written. Now nothing sounds below what is written: the basses lie from G2 to F#3 (`kBassReeds`), the chords from G3 up (`kChordReeds`), in the tunes, in the piano roll and on the reeds alike, in every key (`bowSeat`). Only the register Deep keeps the row from A1. An instrument without a left hand plays such notes in the octave where its reeds begin.
- And a third time (FL Studio, 23:28), when every pitch was right: "the issue goes all the way up to the rhythm parts at F5". The rhythm of a tune is touches of about 0.12 s, half as strong as the melody, and a reed under so little air took 0.07 to 0.16 s to speak: what was heard was the button (210 Hz on every key), then the note was over. A note drawn in FL Studio takes its length from the one clicked last, so it hummed too. Now the left hand's reeds speak in 0.03 s (`kLeftSpeaks`, `ReedAsked::quick`), its air is there with the button, the button is quieter, the chords are 2.4 dB louder (`kChordShare`), the treble falls off less. Measure such a note short and soft; a held one, or a hard one, sounds right. The right hand is untouched, sample for sample.
- Argentine tango, blues and house are put together from bars written by hand (`tools/tunes_licks.py`). Blues is in triplets, a call and its answer; its melody lies 22 to 30 ms behind the beat.
- Approved in round 5, leave alone: humppa, jenkka, polka, waltz, musette, Cajun, norteno, country, jazz, classical, trance.

## Slides as an instrument makes them (30 December 2026)
- The owner, after trying slide notes in FL Studio: "we should aim to model the sliding model of instruments as well, that when we use the mod wheel or slide note to not on legato, it sounds natural". `Bends` has a third choice, Natural, and it is the default (`slideOn` in `ReedBand.h`). Free follows the drawn line as before, Real never leaves the reed.
- Harps whose reed bends (blues, chromatic): the pitch follows the line on the reed above it, bent; softer and darker the further it is bent. Past what the hole allows, the next one takes over. The line leans on each half step (superseded, see the next section).
- Accordions, bandoneon, concertina, melodica, tremolo, octave and chord harps: a reed sags a third of a half step at most, and never rises. Whatever is farther is a run over the keys: every one on buttons, the white ones on a piano keyboard, except the note where it rests.
- Electronic ones slide as they are told. The mod wheel remains breath and vibrato.
- A slur of half a step on a blues harp is drawn on one reed. A note in the lane Bend in that is slurred comes from the note before it, up to a whole step (before, it dipped under itself and came back).
- FL Studio: `TNoteParams.Vol` is a float from 0 to 1, although the C++ header of the SDK says int; as a whole number every note arrived silent.

## The blues harp beside recorded players (30 December 2026, after listening round 7)
The owner: "still sounds very midi-liek", "a bit filtered, louder blows should bring more treble tones", "real players introduce more nuanced tremolo". Twelve recordings from Freesound were measured (`match.py`: a player's own notes, lengths and slides played on our harp, then the two compared band by band).
- **Slides:** no recorded player has steps on the way. The leaning on every half step is gone; a line is one curve. A slur into a bent note takes up to .2 s, and a scoop into a long note is slower than one into a short one. The tunes draw the fifth down to the fourth in one go.
- **Tremolo:** from the throat (`throat`), per note. 4 to 8 a second, a little faster as the note goes on, never even, 1 to 4 dB of loudness and only some cents of pitch.
- **Tone:** against ours the players had 5 dB more at 1.5 to 2.2 kHz, 7 dB less at 450 Hz and 4 dB less from 3 to 5 kHz (medians of twelve). That is the instrument's `body` now; what is left is within 2.5 dB.
- **Loud is bright:** from the softest to the hardest blow the treble rises by about 8 to 11 dB (before: 4 to 6). The recordings do not show it clearly; the owner's ear asked for it.
- The start of a note was right already (players reach it in 15 to 45 ms).
- `breathe` in `tools/tunes_licks.py` says how loud the notes of blues, tango and house are: phrases, the pressing on over four bars, and what gives way to a kick.

## After listening round 8 (30 December 2026)
- **Approved:** a recorded player's own pitch line on our Blues Harp ("Harmonica Blues Riffs", freesound 348311). So the slides of the tunes had to become like that line. 170 slides of 22 recordings: S-shaped, .07 s and .05 s more for every half step, about 5 dB softer on the way, and the most common one is a note held bent and let go upwards (`lips`, `slideFor`). Nearly every other note starts a little under itself.
- **"Lower register needs work":** keys 48 to 65 of the harmonica table rested on three thin recordings. `low_harp.py` draws them again from thirteen players: a hump from 800 to 1500 Hz, less at 440 and over 2 kHz. Run it after `tables.py`.
- **House:** the chords are stabs in the right hand (`stabs`, color 6, falls in color 10), some slid into from a half step under; the hook has slides, turns and falls.
