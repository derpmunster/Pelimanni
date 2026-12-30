"""The presets, group by group. Read by make_presets.py, which has the words used here."""

# ---- Accordions ----------------------------------------------------------------------------------------------------------------
add("Accordions", "Folk", "Classic", reeds("piano"), [
    ("Piano Accordion", dict(reedRegister=8), "Three rows with a light tremolo: the accordion of every dance."),
    ("Dance Night, Both Hands", dict(reedRegister=8, reedLeft=1, reedSplit=60), "Melody on the right, bass notes and chords under middle C: one low key is a bass note, the octave above it a chord."),
    ("Clarinet Switch", dict(reedRegister=3), "One middle row alone, round and plain."),
])
add("Accordions", "Musette", "Bright", reeds("musette"), [
    ("Paris Musette", dict(), "Three middle rows a little apart from each other, wide awake."),
])
add("Accordions", "Jazz", "Warm", reeds("jazz"), [
    ("Midnight Chamber", dict(reedBright=.35, reedRoom=.3), "Low and middle row from inside the tone chamber."),
])
add("Accordions", "Folk", "Raw", reeds("diatonic"), [
    ("Swamp Porch", dict(reedBite=.7), "A small diatonic box with all its stops out."),
])
add("Accordions", "Folk", "Small", reeds("concertina"), [("Harbor Concertina", dict(), "Small, dry and close.")])
add("Accordions", "Folk", "Bright", reeds("garmon"), [("Village Garmon", dict(), "Two rows and quick fingers.")])

# ---- Bandoneon and bayan -------------------------------------------------------------------------------------------------------
add("Bandoneon", "Tango", "Dark", reeds("bandoneon"), [
    ("Bandoneon", dict(reedBite=.5), "Two reeds an octave apart, both hands on one bellows."),
])
add("Bayan", "Concert", "Noble", reeds("bayan"), [
    ("Concert Bayan", dict(), "Broad reeds without tremolo, down to the lowest E."),
    ("Bayan Organ Bass", dict(reedRegister=1, reedLeft=2, reedRoom=.45), "The low rows for slow chords."),
])

# ---- Harmonicas ----------------------------------------------------------------------------------------------------------------
add("Harmonicas", "Blues", "Raw", reeds("harp"), [
    ("Blues Harp", dict(reedHands=.4, reedVibrato=.3), "Ten holes and two hands around them."),
    ("Amplified Harp", dict(reedHands=.15, reedAmp=.6, reedVibrato=.35), "Cupped around a microphone, into a small tube amplifier."),
])
add("Harmonicas", "Jazz", "Sweet", reeds("chromatic"), [("Chromatic Harmonica", dict(reedVibrato=.35), "Every note of the scale, sweet and slow.")])
add("Harmonicas", "Folk", "Wide", reeds("tremolo"), [("Tremolo Harmonica", dict(), "Two reeds a note, a little apart.")])
add("Harmonicas", "Folk", "Deep", reeds("bassharp"), [("Bass Harmonica", dict(), "Octaves at the bottom.")])
add("Harmonicas", "Folk", "Full", reeds("chordharp"), [("Chord Harmonica", dict(), "Whole chords on one breath.")])
add("Harmonicas", "Dub", "Plain", reeds("melodica"), [("Melodica", dict(), "A keyboard that is blown.")])

# ---- Electronic accordions -----------------------------------------------------------------------------------------------------
add("Electronic Accordions", "Dance", "Electric", reeds("transistor"), [("Transistor Accordion", dict(), "Buzzing tabs of the 1960s.")])
add("Electronic Accordions", "Dance", "Electric", reeds("tube"), [("Tube Accordion", dict(), "The warm one with glowing glass inside.")])
add("Electronic Accordions", "Dance", "Electric", reeds("synth"), [("Accordion with a Module", dict(), "Late 1970s: reeds and a synth in one case.")])
add("Electronic Accordions", "Dance", "Clean", reeds("digital"), [("Digital Accordion", dict(), "The newest one, clean and even.")])

# ---- Synth blends --------------------------------------------------------------------------------------------------------------
add("Synth Blends", "Cinematic", "Wide", BLEND | dict(reedWho=WHO["bayan"], reedRegister=6), [
    ("Pavilion Pad", dict(cutoff=2600, detune=11, ampAttack=.25, ampRelease=.9, fxRvOn=1, fxRvMix=.2), "Bayan and a slow string machine on one bellows."),
])
add("Synth Blends", "House", "Hard", BLEND | dict(reedWho=WHO["piano"], reedRegister=8), [
    ("Reed Stab", dict(cutoff=5200, detune=8, ampDecay=.35, ampSustain=.4, ampRelease=.15), "An accordion and saws, short and hard."),
])
add("Synth Blends", "Synthwave", "Soft", SYNTH, [
    ("Lake Strings", dict(cutoff=2400, detune=12, ampAttack=.3, ampRelease=1.2, ensMix=.7), "The synth alone: a string machine by the water."),
    ("Saw Lead", dict(cutoff=6000, detune=9, ampAttack=.005, ampRelease=.2, ensMix=.2), "The synth alone, for melodies."),
])
add("Synth Blends", "Trance", "Moving", BLEND | dict(reedWho=WHO["bayan"], reedRegister=6), [
    ("Gated Pavilion", gate("9.6.9.7.", length=.6) | dict(cutoff=4200, detune=10, ampRelease=.5), "Held chords cut into sixteenths."),
    ("Lake Procession", dict(bowOn=1, bowPhrase=2, cutoff=2400, detune=10, ampAttack=.15, ampRelease=.8), "Hold one key: a progression plays itself."),
])
