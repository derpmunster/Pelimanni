"""The presets, group by group. Read by make_presets.py, which has the words used here."""

# ---- Accordions ----------------------------------------------------------------------------------------------------------------
add("Accordions", "Humppa", "Classic", reeds("piano"), [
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
add("Accordions", "Cajun", "Raw", reeds("diatonic"), [
    ("Swamp Porch", dict(reedBite=.7), "A small diatonic box with all its stops out."),
])
add("Accordions", "Sea Songs", "Small", reeds("concertina"), [("Harbor Concertina", dict(), "Small, dry and close.")])
add("Accordions", "Klezmer", "Bright", reeds("garmon"), [("Village Garmon", dict(), "Two rows and quick fingers.")])

# ---- Bandoneon and bayan -------------------------------------------------------------------------------------------------------
add("Bandoneon", "Argentine Tango", "Dark", reeds("bandoneon"), [
    ("Bandoneon", dict(reedBite=.5), "Two reeds an octave apart, both hands on one bellows."),
])
add("Bayan", "Classical", "Noble", reeds("bayan"), [
    ("Concert Bayan", dict(), "Broad reeds without tremolo, down to the lowest E."),
    ("Bayan Organ Bass", dict(reedRegister=1, reedLeft=2, reedRoom=.45), "The low rows for slow chords."),
])

# ---- Harmonicas ----------------------------------------------------------------------------------------------------------------
add("Harmonicas", "Blues", "Raw", reeds("harp"), [
    ("Blues Harp", dict(reedHands=.4, reedVibrato=.3), "Ten holes and two hands around them."),
    ("Amplified Harp", dict(reedHands=.15, reedAmp=.6, reedVibrato=.35), "Cupped around a microphone, into a small tube amplifier."),
])
add("Harmonicas", "Jazz", "Sweet", reeds("chromatic"), [("Chromatic Harmonica", dict(reedVibrato=.35), "Every note of the scale, sweet and slow.")])
add("Harmonicas", "Country & Roots", "Wide", reeds("tremolo"), [("Tremolo Harmonica", dict(), "Two reeds a note, a little apart.")])
add("Harmonicas", "Polka", "Deep", reeds("bassharp"), [("Bass Harmonica", dict(), "Octaves at the bottom.")])
add("Harmonicas", "Country & Roots", "Full", reeds("chordharp"), [("Chord Harmonica", dict(), "Whole chords on one breath.")])
add("Harmonicas", "Jungle", "Plain", reeds("melodica"), [("Melodica", dict(), "A keyboard that is blown.")])

# ---- Electronic accordions -----------------------------------------------------------------------------------------------------
add("Electronic Accordions", "Polka", "Electric", reeds("transistor"), [("Transistor Accordion", dict(), "Buzzing tabs of the 1960s.")])
add("Electronic Accordions", "Finnish Tango", "Electric", reeds("tube"), [("Tube Accordion", dict(), "The warm one with glowing glass inside.")])
add("Electronic Accordions", "Humppa", "Electric", reeds("synth"), [("Accordion with a Module", dict(), "Late 1970s: reeds and a synth in one case.")])
add("Electronic Accordions", "Balkan", "Clean", reeds("digital"), [("Digital Accordion", dict(), "The newest one, clean and even.")])

# ---- Synth blends --------------------------------------------------------------------------------------------------------------
add("Synth Blends", "Film", "Wide", BLEND | dict(reedWho=WHO["bayan"], reedRegister=6), [
    ("Pavilion Pad", dict(cutoff=2600, detune=11, ampAttack=.25, ampRelease=.9, fxRvOn=1, fxRvMix=.2), "Bayan and a slow string machine on one bellows."),
])
add("Synth Blends", "House", "Hard", BLEND | dict(reedWho=WHO["piano"], reedRegister=8), [
    ("Reed Stab", dict(cutoff=5200, detune=8, ampDecay=.35, ampSustain=.4, ampRelease=.15), "An accordion and saws, short and hard."),
])
add("Synth Blends", "Trance", "Soft", SYNTH, [
    ("Lake Strings", dict(cutoff=2400, detune=12, ampAttack=.3, ampRelease=1.2, ensMix=.7), "The synth alone: a string machine by the water."),
    ("Saw Lead", dict(cutoff=6000, detune=9, ampAttack=.005, ampRelease=.2, ensMix=.2), "The synth alone, for melodies."),
])
add("Synth Blends", "Trance", "Moving", BLEND | dict(reedWho=WHO["bayan"], reedRegister=6), [
    ("Gated Pavilion", gate("9.6.9.7.", length=.6) | dict(cutoff=4200, detune=10, ampRelease=.5), "Held chords cut into sixteenths."),
    ("Lake Procession", dict(bowOn=1, bowPhrase=2, cutoff=2400, detune=10, ampAttack=.15, ampRelease=.8), "Hold one key: a progression plays itself."),
])
add("Synth Blends", "Ambient", "Soft", BLEND | dict(reedWho=WHO["musette"], reedRegister=1, reedLeft=0), [
    ("Fog After the Reed", dict(hybStart=1, hybStartTime=.9, hybBreath=0, synthWave=0, sawLevel=1, subLevel=.15, detune=9, cutoff=2200, reedLevel=.42, ampSustain=1, reedDynamics=.35, filterEnvAmt=.4, ampAttack=.02, ampRelease=1.8, ensMix=.7) | room(.3, .85, 3.6), "A reed begins the note and a soft pad goes on with it."),
])
add("Synth Blends", "Film", "Dark", BLEND | dict(reedWho=WHO["bandoneon"], reedRegister=1), [
    ("Bandoneon From the Fog", dict(hybStart=-1, hybStartTime=1.6, hybBreath=.3, cutoff=1500, detune=10, filterEnvAmt=.5, ampAttack=.2, ampRelease=1.6, synthLevel=.8) | room(.26, .85, 3.4), "Strings first, and a bandoneon that steps out of them."),
    ("Bandoneon in Glass", dict(synthWave=5, sawLevel=.8, subLevel=.1, detune=4, cutoff=7000, filterEnvAmt=0, ampAttack=.01, ampDecay=1.6, ampSustain=.35, ampRelease=1.4, hybBreath=.4, synthLevel=.6, granMix=.12, granPitch=12, granFrom=2) | room(.28, .85, 3.6), "Glass around the reeds, and small splinters of them above."),
])
add("Synth Blends", "Ambient", "Endless", BLEND | dict(reedWho=WHO["bayan"], reedRegister=6), [
    ("Endless Bellows", dict(reedWay=3, synthWave=4, sawLevel=.9, subLevel=.35, detune=9, cutoff=1900, filterEnvAmt=.3, ampAttack=.5, ampRelease=2.2, hybBreath=.8, ensMix=.6) | room(.3, .9, 4.2), "A bellows that never has to turn, for chords without an end."),
])
add("Synth Blends", "House", "Vocal", SYNTH | dict(reedWho=WHO["harp"], reedRegister=1), [
    ("Saw in Two Hands", dict(hybBody=1, hybWhose=OTHER["harp"], hybEdge=.6, reedHands=.2, cutoff=6500, detune=5, synSection=.2, subLevel=.1, ensMix=.1, filterEnvAmt=.6, ampAttack=.008, ampRelease=.16) | mods(("wheel", "hands", .8)) | echo(.14), "A synth lead played through a pair of cupped hands: the mod wheel opens them."),
    ("Saws in the Tone Chamber", dict(reedWho=WHO["jazz"], hybBody=.9, hybWhose=OTHER["jazz"], hybEdge=.35, cutoff=4200, detune=10, synSection=.8, subLevel=.25, ensMix=.35, filterEnvAmt=.8, ampAttack=.02, ampRelease=.35) | ROOM, "A synth that lives in the case of a jazz accordion."),
])
add("Synth Blends", "Trance", "Wide", BLEND | dict(reedWho=WHO["musette"], reedRegister=1), [
    ("Musette Over the Lasers", dict(cutoff=7500, detune=12, synSection=1, subLevel=.2, filterEnvAmt=1, fDecay=.4, fSustain=.5, ampAttack=.006, ampRelease=.3, hybBreath=.35, reedMusette=.75) | room(.2, .7, 2.4) | echo(.16), "Three reeds and four saws on one line, for the top of the night."),
])
add("Synth Blends", "House", "Round", BLEND | dict(reedWho=WHO["transistor"], reedRegister=1), [
    ("Squeezebox House", dict(synthWave=4, sawLevel=1, subLevel=.4, detune=3, cutoff=5200, filterEnvAmt=1.2, fAttack=.005, fDecay=.18, fSustain=.25, ampAttack=.005, ampDecay=.3, ampSustain=.5, ampRelease=.12, hybBreath=.3, ensMix=.15) | CLUB, "Organ and transistors for short chords off the beat."),
])
add("Synth Blends", "Jungle", "Deep", BLEND | dict(reedWho=WHO["melodica"], reedRegister=1), [
    ("Dub Under the Pier", dict(synthWave=3, sawLevel=.8, subLevel=.45, detune=4, cutoff=1400, filterEnvAmt=.3, ampAttack=.01, ampRelease=.4, hybBreath=.8, synthLevel=.7) | echo(.3, 3, .55) | room(.16, .6, 2.2), "A melodica with a deep shadow, and an echo that stays."),
])
add("Synth Blends", "Drum & Bass", "Heavy", BLEND | dict(reedWho=WHO["bayan"], reedRegister=6), [
    ("Bayan Reese", dict(cutoff=900, resonance=.12, detune=12, synSection=.7, subLevel=.7, filterEnvAmt=.8, fDecay=.5, fSustain=.6, ampAttack=.006, ampRelease=.14, hybBreath=.4, ensMix=.2, reedLevel=.8) | dirt(.25), "The lowest reeds and a restless bass under one hand."),
])
add("Synth Blends", "Blues", "Dirty", BLEND | dict(reedWho=WHO["harp"], reedRegister=1), [
    ("Midnight Machine Harp", dict(synthWave=1, sawLevel=.8, subLevel=.4, detune=3, cutoff=2600, filterEnvAmt=.5, ampAttack=.006, ampRelease=.12, hybBreath=1, hybBody=.6, hybWhose=OTHER["harp"], reedHands=.2, reedAmp=.5, synthLevel=.6, ensMix=0) | dirt(.2) | ROOM, "A blues harp with a machine in the same mouth."),
])
