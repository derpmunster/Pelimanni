"""
The styles of the Tunebook (tools/tunes.py writes the tunes). One entry each:

  bar, unit    ticks of a bar and of the unit its rhythms are written in (12 ticks a quarter note)      bpm  from, to      swing  0..100
  strong       places of a bar, in units, where the melody has a note of the chord          accents  where it leans
  cells        rhythms of a bar of melody, lengths in units, rests below zero                ends     rhythms of a last bar
  left         what the left hand does, bar by bar (see left_hand); bars that take turns stand apart by |
  books        chords: a the first phrase (it stays open), e the one that ends, b the middle one; a comma: two chords in a bar
  licks        this style is put together from bars written by hand (tunes_licks.py)
  forms        see FORMS      walk (in a book)  the notes of the melody, whatever the chord      ways  ornaments: color and chance      second  how often there is a second voice
"""
GRACE, TRILL, SHAKE, BEND, FALL, WAH, ROUGH = 12, 11, 8, 9, 10, 13, 14

STYLES = []


def style(genre, **kw):
    STYLES.append(dict(genre=genre, **kw))


# ---- Dances of the north ---------------------------------------------------------------------------------------------------------
MINOR_DANCE = dict(scale="harmonic", a=["i i V7 V7", "i iv V7 i", "i V7 i V7", "i iv i V7"], e=["i iv V7 i", "iv i V7 i", "V7 i V7 i"], b=["iv i V7 i", "bIII bVII bIII V7", "iv iv i V7", "bVI bIII V7 V7"])
MAJOR_DANCE = dict(scale="major", a=["I I V7 V7", "I IV I V7", "I V7 I V7", "I vi ii V7"], e=["IV I V7 I", "I V7 V7 I", "ii V7 I I"], b=["IV I V7 I", "vi iii IV V7", "V7 I II7 V7", "IV IV I V7"])

style("Humppa", bar=24, unit=3, bpm=(118, 130), strong=(0, 4), accents=(0,), forms=["AABA", "ABAC"], moods=["Groovy", "Melancholic", "Groovy", "Beautiful"],
      cells=[(2, 2, 2, 2), (2, 1, 1, 2, 2), (4, 2, 2), (1, 1, 1, 1, 2, 2), (2, 2, 4), (3, 1, 2, 2), (1, 1, 2, 1, 1, 2)], ends=[(2, 2, 4), (4, -4), (2, 2, 2, -2), (6, -2)],
      left=["0R1 2c1 4F1 6c1", "0R1 2c1 4F1 6c1 | 0R1 2c1 4F1 6c1 | 0R1 2c1 4F1 6c1 | 0R1 2c1 4L1 6L1"], books=[dict(MINOR_DANCE, moods=["Groovy", "Melancholic"]), dict(MAJOR_DANCE, moods=["Groovy", "Beautiful"])],
      ways={GRACE: .12, SHAKE: .1}, slurs=.25, short=.65, second=.5, repeats=.5,
      names=(["Barn", "Ferry", "Sauna", "Mosquito", "Gravel Road", "Midsummer", "Tractor", "Rubber Boot", "Night Train", "Potato", "Lakeside", "Raincoat", "Coffee"], ["Humppa", "Gallop", "Hurry", "Shuffle Step", "Stomp"]))

style("Jenkka", bar=48, unit=6, bpm=(136, 148), swing=65, strong=(0, 2, 4, 6), accents=(0, 4), forms=["AABA", "ABAC", "AB"], moods=["Groovy", "Beautiful", "Melancholic"],
      cells=[(1, 1, 1, 1, 2, 2), (2, 1, 1, 2, 2), (1, 1, 1, 1, 1, 1, 2), (2, 2, 1, 1, 2), (1, 1, 2, 1, 1, 2)], ends=[(2, 2, 2, -2), (1, 1, 2, 2, -2), (2, 2, 4)],
      left=["0R1 2c1 4F1 6c1", "0R1 2c1 4F1 6c1 | 0R1 2c1 4F1 6L1"], books=[dict(MAJOR_DANCE, moods=["Groovy", "Beautiful"]), dict(MINOR_DANCE, moods=["Melancholic", "Groovy"])],
      ways={GRACE: .15, TRILL: .08}, slurs=.25, short=.6, second=.45,
      names=(["Schoolhouse", "Wooden Floor", "Two Left Feet", "Barefoot", "Grandmother's", "Village Hall", "Cuckoo", "Blueberry", "Rooster", "Broomstick"], ["Jenkka", "Schottische", "Hop", "Step Dance"]))

style("Polka", bar=24, unit=3, bpm=(112, 124), strong=(0, 4), accents=(0,), forms=["AABA", "ABAC"], moods=["Groovy", "Beautiful", "Groovy", "Dark"],
      cells=[(1, 1, 1, 1, 1, 1, 1, 1), (1, 1, 1, 1, 2, 2), (2, 1, 1, 2, 2), (2, 1, 1, 1, 1, 1, 1), (2, 2, 1, 1, 1, 1)], ends=[(2, 2, 2, -2), (1, 1, 1, 1, 2, -2), (2, 2, 4)],
      left=["0R1 2c1 4F1 6c1"], books=[dict(MAJOR_DANCE, moods=["Groovy", "Beautiful"]), dict(MINOR_DANCE, moods=["Groovy", "Dark"])],
      ways={GRACE: .12, TRILL: .12, SHAKE: .06}, slurs=.45, short=.5, second=.35, leaps=.7,
      names=(["Quicksilver", "Silver Button", "Brass Band", "Kitchen", "Saturday", "Red Bicycle", "Beer Garden", "Runaway", "Goose", "Postman's", "Thimble"], ["Polka", "Polkette", "Whirl", "Hop-Step"]))

WALTZ_LEFT = ["0R2 2c1 4c1 | 0F2 2c1 4c1", "0R2 2c1.5 4c1.5 | 0F2 2c1 4c1 | 0R2 2c1.5 4c1.5 | 0T2 2c1 4L2"]
style("Waltz", bar=36, unit=6, bpm=(132, 164), strong=(0, 2, 4), accents=(0,), forms=["AABA", "ABAC"], moods=["Melancholic", "Beautiful", "Melancholic", "Transcendent"], long=3,
      cells=[(4, 2), (2, 2, 2), (3, 1, 2), (6,), (2, 1, 1, 2), (2, 2, 1, 1), (4, 1, 1)], ends=[(6,), (4, -2), (2, 4)], plans=["abab", "abac", "aabc", "abcc"], arch=4,
      left=WALTZ_LEFT, books=[dict(MINOR_DANCE, moods=["Melancholic"]), dict(MAJOR_DANCE, moods=["Beautiful", "Transcendent"])],
      ways={GRACE: .12, SHAKE: .03}, slurs=.75, short=.15, second=.55, breath=.05,
      names=(["Archipelago", "White Night", "Birch Leaf", "Harbor Light", "First Snow", "Letter Home", "Old Pier", "Evening Bell", "Swallow", "Long Shadow", "Rowing Boat"], ["Waltz", "Valse", "Lullaby in Three", "Farewell"]))

style("Finnish Tango", bar=48, unit=6, bpm=(116, 126), strong=(0, 4), accents=(0,), forms=["AABA", "ABAC"], moods=["Melancholic", "Dark", "Melancholic", "Beautiful"],
      cells=[(-1, 1, 1, 1, 2, 2), (3, 1, 2, 2), (4, 2, 2), (3, 1, 4), (-2, 2, 2, 2), (2, 2, 3, 1), (6, 2)], ends=[(6, -2), (8,), (4, -4)], plans=["abac", "aabc", "abbc"], arch=4,
      left=["0R2 2c1 4F1 6c1 7L1", "0R2 3c1 4F1.5 6c1", "0R3 3R1 4F2 6c1"], books=[dict(MINOR_DANCE, a=["i i iv V7", "i iv V7 i", "i V7 i V7", "i bVI iv V7"], moods=["Melancholic", "Dark", "Beautiful"])],
      ways={GRACE: .1, SHAKE: .05}, slurs=.8, short=.1, second=.5, breath=.08, range=(60, 82),
      names=(["September", "Lonely Road", "Dark Water", "Autumn Rain", "Fallen Rose", "Northern", "Last Bus", "Window Light", "Pine Forest", "Far Shore"], ["Tango", "Longing", "Promise", "Goodbye"]))

style("Argentine Tango", licks="tango", bass_from=36, bar=48, unit=3, bpm=(112, 128), strong=(0, 4, 8, 12), accents=(0, 8), forms=["AABA", "ABAC", "AB"], moods=["Dark", "Melancholic", "Groovy", "Dark"], range=(59, 82), long=6,
      cells=[(2, 2, 2, 2, 4, 4), (3, 1, 2, 2, 4, 4), (-2, 2, 2, 2, 2, 2, 4), (6, 2, 4, 4), (1, 1, 1, 1, 4, 4, 4), (4, 4, 2, 2, 2, 2), (8, 2, 2, 2, 2)], ends=[(4, 4, 4, -4), (4, 4, 8), (8, 2, -6), (12, -4)],
      left=["0R2 4c2 8F2 12c2", "0R2> 3c2 8F2 12c2", "0R2> 0c2 4c1 8R2> 8c2 12c1", "0R4 6c2 8F3 12c2 14L2", "0R2> 6c2 12c2"], books=[
          dict(scale="harmonic", a=["i iv V7 i", "i iiø V7 V7", "i,V7 i iv V7", "i bVI iiø V7"], e=["iv i V7 i", "iiø V7 i,V7 i", "bVI iv V7 i"], b=["iv bVII bIII bVI", "bVI bIII iiø V7", "iv i V7 V7"])],
      ways={GRACE: .15, SHAKE: .04}, slurs=.45, short=.55, second=.35, life=1.3, leaps=.6, under=-.06,
      names=(["Corner of the", "Midnight on the", "Rain on the", "Knife and", "Smoke and", "Last Table at the", "Shadow of the", "South Side"], ["Barrio", "Velvet", "Arrabal", "Quay", "Mirror", "Staircase", "Bandoneon"]))

style("Musette", bar=36, unit=3, bpm=(168, 192), strong=(0, 4, 8), accents=(0,), forms=["AABA", "ABAC"], moods=["Beautiful", "Groovy", "Melancholic", "Beautiful"], range=(63, 88), middle=76, long=6,
      cells=[(2, 2, 2, 2, 2, 2), (4, 2, 2, 2, 2), (2, 2, 4, 4), (4, 4, 4), (8, 4), (2, 2, 2, 2, 4), (12,)], ends=[(4, 4, 4), (8, -4), (12,)], plans=["aabc", "abac", "aaac"], arch=5,
      left=["0R3 4c2 8c2 | 0F3 4c2 8c2"], books=[
          dict(scale="harmonic", a=["i i V7 V7", "i i iv iv", "i V7 V7 i"], e=["V7 V7 i i", "iv i V7 i"], b=["bIII bIII V7 V7", "iv iv i V7"], moods=["Melancholic", "Groovy"]),
          dict(scale="major", a=["I Io ii V7", "I I V7 V7", "I VI7 ii V7"], e=["ii V7 I I", "IV I V7 I"], b=["VI7 VI7 ii ii", "IV #ivo I VI7", "III7 III7 VI7 VI7"], moods=["Beautiful", "Groovy"])],
      ways={GRACE: .16, TRILL: .1, SHAKE: .08}, slurs=.45, short=.35, second=.3, leaps=.8, life=1.2,
      names=(["Paris", "Canal", "Rooftop", "Lamplight", "Chestnut", "Little Cafe", "Metro", "Carousel", "Sunday on the Marne", "Zinc Bar", "Blue Awning"], ["Musette", "Java", "Valse", "Rendezvous"]))

# ---- East and south --------------------------------------------------------------------------------------------------------------
style("Klezmer", bar=48, unit=3, bpm=(118, 138), strong=(0, 4, 8, 12), accents=(0, 6), forms=["AABA", "ABB", "AB"], moods=["Groovy", "Dark", "Melancholic", "Groovy"], range=(62, 85), long=6,
      cells=[(4, 2, 2, 2, 2, 4), (2, 2, 2, 2, 2, 2, 4), (2, 1, 1, 2, 2, 4, 4), (6, 2, 4, 4), (1, 1, 1, 1, 2, 2, 4, 4), (4, 4, 2, 2, 2, 2)], ends=[(4, 4, 4, -4), (2, 2, 4, 4, -4), (4, 4, 8)],
      left=["0R2 4c2 8F2 12c2", "0R3 6c2 12c2", "0R2 2c1 6c1 8F2 10c1 14c1"], books=[
          dict(scale="harmonic", a=["i i iv V7", "i i V7 V7", "iv i V7 i"], e=["V7 V7 i i", "iv i V7 i"], b=["iv iv i V7", "bIII bVII bIII V7"]),
          dict(scale="phrygian", a=["I I iv iv", "I bII I I", "I iv bvii I"], e=["bvii bII I I", "iv bvii I I"], b=["iv iv I bII", "bvii bvii I I"])],
      ways={GRACE: .25, TRILL: .15, BEND: .12, FALL: .08}, slurs=.4, short=.5, second=.25, life=1.3,
      names=(["Tailor's", "Rooftop", "Wedding", "Borrowed Hat", "Seventh Glass", "Candle", "Baker's", "Uncle Max's", "Old Street", "Broken Clock"], ["Freylekhs", "Bulgar", "Dance", "Joke", "Blessing"]))

style("Balkan", bar=42, unit=6, bpm=(128, 152), strong=(0, 3, 5), accents=(0, 3, 5), forms=["AABA", "ABB"], moods=["Groovy", "Dark", "Groovy", "Melancholic"], range=(62, 84), count=17, long=3,
      cells=[(1, 1, 1, 1, 1, 1, 1), (2, 1, 1, 1, 2), (2, 1, 2, 2), (1, 1, 1, 2, 2), (3, 1, 1, 1, 1), (1, 1, 1, 2, 1, 1)], ends=[(3, 2, -2), (2, 1, 4), (3, 4)],
      left=["0R1 1c1 2c1 3F1 4c1 5F1 6c1", "0R2 2c1 3F1 4c1 5F1 6c1", "0R2 3c1 5c1"], books=[
          dict(scale="phrygian", a=["I I bII I", "I bII bvii I", "I iv bII I"], e=["bII bvii I I", "bvii bII I I"], b=["iv iv I I", "bvii bvii bII I"]),
          dict(scale="dorian", a=["i i bVII i", "i IV i bVII", "i i IV IV"], e=["IV bVII i i", "bVII bVII i i"], b=["bIII bVII IV i", "IV IV i i"]),
          dict(scale="harmonic", a=["i i V7 i", "i iv V7 V7"], e=["iv V7 i i"], b=["iv iv i V7"])],
      ways={GRACE: .25, TRILL: .15}, slurs=.4, short=.45, second=.25, life=1.2, under=-.06,
      names=(["Crooked", "Mountain", "Seven Bridges", "Copper", "Plum", "Fast Horse", "Black Sea", "Market Day"], ["Dance in Seven", "Horo", "Ring Dance", "Seven"]))
style("Balkan", bar=48, unit=3, bpm=(98, 116), strong=(0, 6, 12), accents=(0, 6, 12), forms=["AABA", "ABB"], moods=["Groovy", "Dark"], range=(62, 84), count=8, long=6,
      cells=[(2, 2, 2, 2, 2, 2, 2, 2), (6, 6, 4), (3, 3, 2, 2, 2, 4), (2, 1, 1, 2, 4, 2, 4), (4, 2, 4, 2, 4)], ends=[(6, 6, -4), (6, 10), (4, 2, 6, -4)],
      left=["0R3 3c1 6R2 9c1 12F2 14c1", "0R2 6c2 12c2"], books=[
          dict(scale="phrygian", a=["I I bII I", "I bII bvii I"], e=["bII bvii I I"], b=["iv iv I I", "bvii bvii bII I"]), dict(scale="harmonic", a=["i i iv V7", "i V7 i V7"], e=["iv V7 i i"], b=["iv iv i V7"])],
      ways={GRACE: .25, TRILL: .15, SHAKE: .08}, slurs=.35, short=.5, second=.3, life=1.2, under=-.05,
      names=(["Brass Kettle", "Gold Tooth", "Dusty", "Long Table", "Paprika", "Full Moon"], ["Cocek", "Procession", "Party"]))

# ---- Over the sea ----------------------------------------------------------------------------------------------------------------
style("Cajun", bar=48, unit=3, bpm=(88, 102), strong=(0, 4, 8, 12), accents=(0, 6, 8), forms=["AABA", "AB", "ABAC"], moods=["Groovy", "Groovy", "Beautiful"], count=15, long=6,
      cells=[(2, 2, 2, 2, 2, 2, 2, 2), (4, 2, 2, 4, 4), (2, 1, 1, 2, 2, 4, 4), (3, 1, 2, 2, 2, 2, 4), (4, 4, 2, 2, 4)], ends=[(4, 4, 4, -4), (2, 2, 4, 8), (8, 4, -4)],
      left=["0R1.5 2c1 4F1.5 6c1 8R1.5 10c1 12F1.5 14c1"], books=[dict(scale="mixolydian", a=["I I V7 V7", "I IV I V7", "I I I V7"], e=["V7 V7 I I", "IV I V7 I"], b=["IV IV I V7", "V7 V7 I V7"])],
      ways={GRACE: .15, SHAKE: .12}, slurs=.2, short=.45, second=.8, repeats=.7, life=1.2,
      names=(["Swamp", "Crawfish", "Porch", "Bayou", "Cypress", "Catfish", "Screen Door"], ["Two-Step", "Special", "Breakdown"]))
style("Cajun", bar=36, unit=6, bpm=(132, 152), strong=(0, 2, 4), accents=(0,), forms=["AABA", "ABAC"], moods=["Melancholic", "Beautiful"], count=10, long=3,
      cells=[(4, 2), (2, 2, 2), (2, 1, 1, 2), (3, 1, 2), (6,)], ends=[(6,), (4, -2)], left=["0R2 2c1 4c1 | 0F2 2c1 4c1"],
      books=[dict(scale="mixolydian", a=["I I V7 V7", "I IV I V7"], e=["V7 V7 I I", "IV I V7 I"], b=["IV IV I V7", "IV I V7 V7"])],
      ways={GRACE: .2, SHAKE: .12}, slurs=.4, short=.2, second=.9, breath=.05, names=(["Moss", "Lonesome", "High Water", "Sugar Cane"], ["Waltz", "Evening Waltz", "Sorrow"]))

style("Norteno", bar=24, unit=3, bpm=(112, 124), strong=(0, 4), accents=(0,), forms=["AABA", "ABAC"], moods=["Groovy", "Beautiful", "Melancholic"], range=(64, 86), middle=75,
      cells=[(2, 2, 2, 2), (1, 1, 1, 1, 2, 2), (2, 1, 1, 1, 1, 2), (4, 2, 2), (3, 1, 2, 2), (-2, 2, 2, 2), (1, 1, 1, 1, 1, 1, 2)], ends=[(4, -4), (2, 2, 2, -2), (1, 1, 2, 4)],
      left=["0R1.5 2c1 4F1.5 6c1", "0R1.5 2c1 4F1.5 6c1 | 0R1.5 2c1 4F1 6U1"], books=[dict(scale="major", a=["I I V7 V7", "I V7 V7 I", "I IV V7 I"], e=["V7 V7 I I", "IV V7 I I"], b=["IV IV I I", "IV I V7 V7", "II7 II7 V7 V7"])],
      ways={GRACE: .15, TRILL: .15}, slurs=.35, short=.5, second=.85, leaps=.7,
      names=(["Border", "Desert", "Boots and", "White Hat", "Rio", "Two Trucks and a", "Cactus", "Sunday Plaza", "Silver Spur"], ["Polka", "Ranchera", "Rose", "Serenade", "Parade"]))

style("Sea Songs", bar=36, unit=4, bpm=(104, 122), strong=(0, 3, 6), accents=(0, 6), forms=["AABA", "ABAC", "ABB"], moods=["Groovy", "Beautiful", "Dark"], count=13, long=5, plans=["abac", "aabc"],
      cells=[(1, 1, 1, 1, 1, 1, 1, 1, 1), (2, 1, 1, 1, 1, 2, 1), (3, 2, 1, 1, 1, 1), (2, 1, 2, 1, 3)], ends=[(3, 3, -3), (2, 1, 6), (1, 1, 1, 6)],
      left=["0R2 3c1 6c1", "0R2 2c1 3F2 5c1 6F2 8c1"], books=[dict(scale="dorian", a=["i i bVII bVII", "i bVII i bVII"], e=["bVII bVII i i", "i bVII i i"], b=["bIII bVII i bVII", "bIII bIII bVII bVII"], moods=["Dark", "Groovy"]), dict(MAJOR_DANCE, moods=["Beautiful", "Groovy"])],
      ways={GRACE: .3, TRILL: .06}, slurs=.45, short=.3, second=.25, names=(["Herring", "Salt", "Anchor", "Gull", "North Wind"], ["Slip Jig", "Reel in Nine", "Jig"]))
style("Sea Songs", bar=48, unit=6, bpm=(92, 112), strong=(0, 4), accents=(0, 4), forms=["AABA", "ABAC", "AB"], moods=["Melancholic", "Groovy", "Dark", "Beautiful"], count=12, swing=30,
      cells=[(3, 1, 2, 2), (2, 1, 1, 2, 2), (2, 2, 2, 2), (4, 3, 1), (1, 1, 2, 2, 2)], ends=[(4, -4), (6, -2), (2, 2, 4)], left=["0R2 2c1 4F2 6c1", "0R3 4c1 | 0F3 4c1 6L2"],
      books=[dict(scale="dorian", a=["i i bVII bVII", "i bVII i v"], e=["bVII bVII i i", "bIII bVII i i"], b=["bIII bVII i bVII", "IV i bVII bVII"], moods=["Dark", "Melancholic"]), dict(MAJOR_DANCE, moods=["Beautiful", "Groovy"])],
      ways={GRACE: .2, SHAKE: .05}, slurs=.45, short=.25, second=.6, names=(["Capstan", "Homeward", "Tar and", "Lighthouse", "Whaler's", "Seven Weeks"], ["Shanty", "Hornpipe", "Rope", "Tide"]))

# ---- Roots -----------------------------------------------------------------------------------------------------------------------
BLUES = [dict(scale="mixolydian", walk=(0, 2, 3, 4, 7, 9), a=["I7 IV7 I7 I7", "I7 I7 I7 I7"], b=["IV7 IV7 I7 I7"], e=["V7 IV7 I7 V7", "ii7 V7 I7 V7", "V7 IV7 I7 I7"], moods=["Beautiful"]),
         dict(scale="mixolydian", walk=(0, 3, 5, 6, 7, 10), a=["I7 IV7 I7 I7", "I7 I7 I7 I7"], b=["IV7 IV7 I7 I7"], e=["V7 IV7 I7 V7", "V7 IV7 I7 I7"], moods=["Groovy"]),
         dict(scale="minor", walk=(0, 3, 5, 6, 7, 10), a=["i7 iv7 i7 i7", "i7 i7 i7 i7"], b=["iv7 iv7 i7 i7"], e=["bVI7 V7 i7 V7", "v7 iv7 i7 i7"], moods=["Dark", "Melancholic"])]
style("Blues", licks="blues", laid={0: (.0, .0), 1: (.022, .03), 9: (.022, .03), 13: (.022, .03)}, breath=.05, bar=48, unit=4, bpm=(72, 108), strong=(0, 6), accents=(0, 3), forms=["AAB"], moods=["Groovy", "Dark", "Groovy", "Melancholic", "Beautiful"], range=(60, 82), middle=70,
      cells=[(1, 1, 1, 1, 2, -2), (-1, 1, 1, 1, 3, -1), (2, 1, 1, 4), (1, 1, 2, 4), (-2, 2, 1, 1, 2), (3, 1, 2, -2), (1, 1, 1, 1, 1, 1, 2)], ends=[(4, -4), (1, 1, 3, -3), (2, 4, -2)], plans=["abac", "aabc", "abab"],
      left=["0R1.5 2c1 4F1.5 6c1", "0R1 1R.6 2T1 3T.6 4F1 5F.6 6T1 7T.6 2c1 6c1", "0R3 2c1 3c.6 6c1"], books=BLUES,
      ways={BEND: .4, WAH: .18, FALL: .12, ROUGH: .1, GRACE: .1}, slurs=.45, short=.35, second=.15, life=1.4, repeats=.5, leaps=.7,
      names=(["Freight Yard", "Empty Glass", "Crossroad", "Tin Roof", "Late Rent", "Red Clay", "Back Porch", "Second Shift", "Muddy Boot", "Broken Window"], ["Blues", "Shuffle", "Boogie", "Moan"]))

style("Country & Roots", bar=48, unit=6, bpm=(88, 118), strong=(0, 4), accents=(0,), forms=["AABA", "ABAC", "AB"], moods=["Beautiful", "Melancholic", "Groovy"], range=(62, 83),
      cells=[(2, 2, 2, 2), (3, 1, 2, 2), (4, 2, 2), (2, 1, 1, 4), (1, 1, 2, 2, 2), (6, 2), (-1, 1, 1, 1, 4)], ends=[(6, -2), (4, -4), (8,)],
      left=["0R2 2c1 4F2 6c1", "0R2 2c1 3c1 4F2 6c1 7c1", "0R4 0C4 4F4 4C4"], books=[dict(scale="major", a=["I IV I V", "I vi IV V", "I I IV V"], e=["IV V I I", "IV I V I"], b=["IV I IV V", "vi IV I V", "IV IV I V"])],
      ways={BEND: .16, GRACE: .1, WAH: .06}, slurs=.55, short=.15, second=.4, breath=.06,
      names=(["Prairie", "Open Gate", "Dusty Road", "Campfire", "Old Fence", "Wheat Field", "Coal Train", "Morning Mule", "Wild Horse"], ["Song", "Ride", "Lullaby", "Goodnight", "Ramble"]))

style("Jazz", bar=48, unit=6, bpm=(104, 148), swing=65, strong=(0, 4), accents=(1, 5), forms=["AABA", "ABAC"], moods=["Beautiful", "Groovy", "Dark", "Melancholic"], range=(61, 85),
      cells=[(1, 1, 1, 1, 1, 1, 2), (-1, 1, 1, 1, 1, 3), (3, 1, 1, 3), (1, 1, 1, 2, 3), (-2, 1, 1, 1, 1, 2), (2, 1, 2, 3), (1, 2, 1, 4)], ends=[(1, 3, -4), (3, 1, -4), (4, -4), (1, 1, 1, 5)],
      left=["0R1.8 2T1.8 4F1.8 6L1.8 1c1 5c1", "0R1.8 2F1.8 4T1.8 6U1.8 3c1 6c1", "0R3 0C4 4F3 4C4", "0R1 2c1 4F1 6c1"], books=[
          dict(scale="major", a=["Imaj7 vi7 ii7 V7", "Imaj7 VI7 ii7 V7", "I6 Io ii7 V7", "iii7 VI7 ii7 V7"], e=["ii7 V7 Imaj7 I6", "IVmaj7 iv6 iii7,VI7 ii7,V7", "ii7 V7 I6 I6"], b=["IVmaj7 IVmaj7 iii7 VI7", "III7 III7 VI7 VI7", "v7 I7 IVmaj7 iv6"], moods=["Beautiful", "Groovy"]),
          dict(scale="harmonic", a=["i6 iiø,V7 i6 V7", "i6 iv6 iiø V7", "i6 VI7 iiø V7"], e=["iiø V7 i6 i6", "iv6 V7 i6 i6"], b=["iv7 bVII7 bIIImaj7 bVImaj7", "iv6 iv6 i6 II7"], moods=["Dark", "Melancholic", "Groovy"])],
      ways={GRACE: .14, TRILL: .04, BEND: .06}, slurs=.6, short=.25, second=.15, life=1.3, leaps=.8, struck=(15,),
      names=(["Corner Booth", "Half Past Two", "Velvet Rope", "Taxi", "Raindrop", "Blue Lamp", "Second Set", "Olive", "Elevator", "Slow Smile"], ["Swing", "Ballad", "Stroll", "Bounce"]))

# ---- Clubs -----------------------------------------------------------------------------------------------------------------------
CLUB_MINOR = dict(scale="minor", a=["i bVI bIII bVII", "i iv bVI v", "i i bVI bVII", "bVI bVII i i", "i bVII bVI bVII"], e=["bVI bVII i i", "iv bVI bVII i", "bVI bIII bVII i"])
style("House", licks="house", bass_from=36, bar=48, unit=3, bpm=(120, 126), strong=(0, 6, 12), accents=(0, 6), forms=["AA", "AB"], moods=["Groovy", "Beautiful", "Groovy", "Dark"], range=(62, 82), long=6,
      cells=[(3, 3, 2, -8), (-2, 2, 2, 3, 3, 4), (2, 2, 2, 4, 2, 4), (3, 3, 4, 3, 3), (4, 2, 4, 2, 4), (-4, 2, 2, 2, 2, 4)], ends=[(3, 3, 6, -4), (6, 6, -4), (4, 4, -8)], plans=["abab", "aaab", "abac"],
      left=["2c2 6c2 10c2 14c2 0R1.5 3R1 6R1.5 11O1 14F1", "0c3 3c2 6c2 10c2 0R3 6R2 10R2 14L1", "2c1 5c1 10c1 13c1 0R2 4R2 8R2 12R2"], books=[
          dict(CLUB_MINOR, moods=["Dark", "Groovy"]), dict(scale="dorian", a=["i7 IV7 i7 IV7", "i7 i7 IV7 IV7"], e=["i7 IV7 bVIImaj7 i7"], moods=["Groovy"]), dict(scale="major", a=["IVmaj7 iii7 vi7 V", "ii7 iii7 IVmaj7 vi7"], e=["IVmaj7 V vi7 vi7"], moods=["Beautiful"])],
      slurs=.2, short=.55, second=.3, struck=(15,), life=1.1, apart=.004, ways={GRACE: .06},
      names=(["Terrace", "Basement", "Sunrise", "Warehouse", "Poolside", "Rooftop", "Neon", "After Hours", "Loft"], ["Squeeze", "Groove", "Loop", "Keys", "Shuffle"]))
style("Trance", bar=48, unit=3, bpm=(134, 140), strong=(0, 6, 12), accents=(0, 6, 12), forms=["AA", "AB"], moods=["Transcendent", "Melancholic", "Transcendent", "Dark"], range=(64, 88), middle=76, long=6, arch=4,
      cells=[(3, 3, 3, 3, 4), (3, 3, 2, 3, 3, 2), (6, 6, 4), (2, 2, 2, 2, 2, 2, 2, 2), (4, 2, 4, 2, 4), (12, 4)], ends=[(3, 3, 6, 4), (12, 4), (16,)], plans=["abab", "aaab", "aabb"],
      left=["0C15 2R1.5 6R1.5 10R1.5 14R1.5", "0C15 2R1 3R1 6R1 7R1 10R1 11R1 14R1 15R1", "0c2 3c2 6c2 9c2 12c2 2R1.5 6R1.5 10R1.5 14R1.5"], books=[CLUB_MINOR], slurs=.35, short=.35, second=.35, life=.6, apart=.003,
      names=(["Aurora", "Skyline", "Horizon", "Satellite", "Glacier", "First Light", "Open Air", "Comet", "Tidal"], ["Anthem", "Ascent", "Signal", "Lift", "Arrival"]))
style("Drum & Bass", bar=48, unit=3, bpm=(170, 176), strong=(0, 6, 8), accents=(0, 10), forms=["AA", "AB"], moods=["Dark", "Transcendent", "Dark", "Melancholic"], range=(61, 84), long=6,
      cells=[(8, 8), (6, 6, 4), (4, 4, 8), (12, 4), (-4, 4, 4, 4), (6, 2, 8), (16,)], ends=[(16,), (8, -8), (12, -4)], plans=["abac", "abab"],
      left=["0C15 0R5 6R1.5 10R3 14L1.5", "0C15 0R9 10F3 14O1", "0C15 0R2 3R2 8R4 13L2"], books=[CLUB_MINOR, dict(scale="dorian", a=["i7 i7 IV7 IV7", "i7 bVIImaj7 i7 v7"], e=["bVIImaj7 IV7 i7 i7"])], slurs=.6, short=.1, second=.3, struck=(), life=.8, apart=.003,
      names=(["Tunnel", "Concrete", "Liquid", "Midnight Oil", "Pressure", "Undertow", "Fog Lamp", "Cold Chrome", "Orbit"], ["Roller", "Drift", "Line", "Motion", "Half-Time"]))
style("Jungle", bar=48, unit=3, bpm=(160, 168), strong=(0, 6, 8), accents=(0, 6, 10), forms=["AA", "AB"], moods=["Dark", "Groovy", "Dark"], range=(61, 83), long=6,
      cells=[(2, 2, 4, 8), (4, 2, 2, 8), (-2, 2, 2, 2, 8), (3, 3, 2, 8), (6, 2, 4, 4), (2, 2, 2, 2, 4, -4)], ends=[(4, 12), (8, -8), (2, 2, 4, -8)], plans=["abac", "abab", "aaab"],
      left=["0R4 6R2 8F3 12R2 14L2 4c1 12c1", "0R6 7R1 10O2 14F1.5 2c1 6c1 10c1 14c1", "0R3 4T2 6F3 10R4 4c1 12c1"], books=[dict(scale="minor", a=["i7 i7 iv7 iv7", "i7 bVImaj7 i7 v7", "i7 i7 bVII7 bVII7"], e=["bVImaj7 v7 i7 i7", "iv7 v7 i7 i7"])],
      slurs=.4, short=.35, second=.25, life=1.1, ways={BEND: .15, WAH: .1}, apart=.004,
      names=(["Pirate Radio", "Tower Block", "Vine", "Rewind", "Night Bus", "Panther", "Sound System", "Monsoon"], ["Break", "Stepper", "Dub", "Version", "Pressure"]))
style("Lo-Fi", bar=48, unit=3, bpm=(72, 86), swing=45, strong=(0, 8), accents=(0,), forms=["AA", "AB", "A"], moods=["Melancholic", "Beautiful", "Groovy"], range=(62, 82), long=6,
      cells=[(4, 2, 2, 8), (-2, 2, 2, 2, 6, -2), (6, 2, 4, 4), (3, 1, 4, 8), (2, 2, 4, 6, -2), (-4, 2, 2, 8)], ends=[(8, -8), (12, -4), (4, 8, -4)], plans=["abac", "abab"],
      left=["0C7 8C6 0R6 7R1 10F4", "0C14 0R5 6R2 10R4", "2c2 7c2 10c2 0R5 8R2 11L3"], books=[
          dict(scale="major", a=["ii7 V7 Imaj7 vi7", "Imaj7 iii7 vi7 IVmaj7", "IVmaj7 iii7 ii7 Imaj7"], e=["ii7 V7 Imaj7 Imaj7", "IVmaj7 V7 Imaj7 vi7"], moods=["Beautiful", "Groovy"]),
          dict(scale="minor", a=["i7 iv7 bVIImaj7 bIIImaj7", "i9 bVImaj7 iv7 v7"], e=["iv7 v7 i7 i7", "bVImaj7 v7 i9 i9"], moods=["Melancholic", "Groovy"])],
      ways={BEND: .12, GRACE: .12, WAH: .06}, slurs=.6, short=.15, second=.15, life=1.5, struck=(), apart=.014,
      names=(["Rainy Bus", "Cold Tea", "Desk Lamp", "Cassette", "Sleepy Cat", "Window Seat", "Blanket", "Library", "Old Sweater"], ["Notes", "Loop", "Homework", "Nap", "Sketch"]))
style("Hip-Hop", bar=48, unit=3, bpm=(84, 98), swing=35, strong=(0, 8), accents=(0, 6), forms=["AA", "A", "AB"], moods=["Groovy", "Dark", "Groovy", "Melancholic"], range=(60, 81), middle=70, long=6,
      cells=[(3, 3, 2, 4, -4), (2, 2, 2, 2, 4, -4), (4, 2, 2, 3, 3, 2), (6, 2, 2, 2, -4), (-2, 2, 2, 2, 4, 4), (3, 1, 4, 3, 1, 4)], ends=[(4, 4, -8), (6, -10), (3, 3, 6, -4)], plans=["abab", "aaab", "abac"],
      left=["0R3 7R1 10R3 0c2 6c2 12c2", "0R5 6F2 10R4 4c1 12c1", "0C6 8C6 0R3 3R2 10F3 14L2"], books=[
          dict(scale="minor", a=["i i bVI v", "i iv i V7", "i bVII bVI V7"], e=["bVI V7 i i", "iv v i i"]), dict(scale="phrygian", a=["i bII i bII", "i i bII bvii"], e=["bII bvii i i"], moods=["Dark"])],
      ways={BEND: .12, GRACE: .12, SHAKE: .06}, slurs=.35, short=.4, second=.2, life=1.3, apart=.01,
      names=(["Corner Store", "Boom Box", "Gold Chain", "Subway", "Vinyl", "Block", "Low Rider", "Chalk Line"], ["Sample", "Flip", "Cypher", "Bounce", "Story"]))

# ---- Pictures --------------------------------------------------------------------------------------------------------------------
style("Film", calm=.35, bar=48, unit=6, bpm=(66, 92), strong=(0, 4), accents=(0,), forms=["AABA", "AB", "ABAC"], moods=["Melancholic", "Transcendent", "Dark", "Beautiful"], range=(60, 84), arch=5,
      cells=[(4, 4), (6, 2), (3, 1, 4), (2, 2, 4), (8,), (2, 2, 2, 2), (4, 3, 1)], ends=[(8,), (6, -2)], plans=["abac", "aabc", "abab"],
      left=["0R7 0C8", "0R7 0n11 1n21 2n31 3n41 4n31 5n21 6n31 7n21", "0R4 4F4 0C4 4C4", "0R7 2n12 4n22 6n32"], books=[
          dict(scale="minor", a=["i bVI bIII bVII", "i iv bVI V", "i v bVI iv", "i bVII iv bVI"], e=["iv V i i", "bVI bVII i i", "iv bVI V i"], b=["bVI bIII iv V", "iv i bVI bVII"], moods=["Melancholic", "Dark"]),
          dict(scale="major", a=["I V vi IV", "I iii IV iv", "I vi iii IV"], e=["IV V I I", "ii V I I", "IV iv I I"], b=["vi IV I V", "IV I ii V"], moods=["Transcendent", "Beautiful"])],
      ways={GRACE: .06}, slurs=.85, short=.0, second=.35, struck=(), breath=.14, life=1.3, apart=.012, under=-.14,
      names=(["Empty Station", "Slow River", "Winter Orchard", "Paper Boat", "Last Reel", "Distant City", "Quiet House", "Long Goodbye", "Harvest"], ["Theme", "Scene", "Titles", "Memory", "Journey"]))
style("Ambient", least=1, bar=48, unit=6, bpm=(60, 76), strong=(0, 4), accents=(), forms=["AA", "AB"], moods=["Transcendent", "Beautiful", "Dark", "Transcendent"], range=(62, 86), arch=4,
      cells=[(8,), (6, 2), (4, 4), (-4, 4), (-2, 6), (3, 5)], ends=[(8,), (6, -2)], plans=["abac", "abab", "abcb"],
      left=["0R8 0C8", "0R8 1n13 3n23 5n33", "0C8 0R8 | 0C8 0F8"], books=[
          dict(scale="lydian", a=["I II I II", "Imaj7 II vi7 II"], e=["II vi7 I I"], moods=["Transcendent"]), dict(scale="major", a=["Imaj7 iii7 IVmaj7 Isus4", "I IV vi7 IV"], e=["IVmaj7 V I I"], moods=["Beautiful", "Transcendent"]),
          dict(scale="dorian", a=["i7 IV i7 IV", "i7 bVII IV i7"], e=["bVII IV i7 i7"], moods=["Dark"])],
      slurs=.9, short=.0, second=.3, struck=(), breath=.12, life=1.4, apart=.02, under=-.12,
      names=(["Mirror Lake", "Drifting", "Still Air", "Moss", "Northern Haze", "Glass", "Pale Moon", "Deep Field", "Slow Tide"], ["Breath", "Layers", "Light", "Hours", "Stillness"]))
style("Classical", bar=36, unit=3, bpm=(88, 116), strong=(0, 4, 8), accents=(0,), forms=["AABA", "ABAC"], moods=["Beautiful", "Melancholic", "Groovy", "Transcendent"], range=(62, 86), middle=75, long=6, arch=4,
      cells=[(4, 4, 4), (2, 2, 2, 2, 2, 2), (6, 2, 4), (8, 4), (4, 2, 2, 4), (3, 1, 4, 4), (2, 2, 4, 4), (4, 4, 2, 2)], ends=[(8, -4), (4, 8), (12,)], plans=["aabc", "abac", "abab"],
      left=["0R3 4c2 8c2", "0R4 2n11.8 4n21.8 6n31.8 8n21.8 10n31.8", "0R11 0C12"], books=[
          dict(scale="major", a=["I V7 I V", "I IV V7 I", "I vi ii V", "I ii V7 I"], e=["ii V7 I I", "IV I V7 I"], b=["V I II7 V", "vi ii V I", "ii V I V"], moods=["Beautiful", "Groovy", "Transcendent"]),
          dict(scale="harmonic", a=["i V7 i V", "i iv V7 i", "i bVI iio V"], e=["iv V7 i i", "bVI iio V7 i"], b=["bIII bVII bIII V7", "iv bVII bIII V7"], moods=["Melancholic", "Dark"])],
      ways={TRILL: .1, GRACE: .08}, slurs=.65, short=.2, second=.35, breath=.05, life=1.1, struck=(),
      names=(["Little", "Palace", "Garden", "Courtly", "Candlelit", "Marble", "Autumnal", "Music Box", "Clockwork"], ["Minuet", "Intermezzo", "Menuetto", "Serenade", "Etude"]))
