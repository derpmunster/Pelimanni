"""
Tunes made of written figures: the styles in which a player speaks a language of his own (Argentine tango, blues, house). Read by tools/tunes.py.

The other styles have their bars written note by note. Here whole bars are written by hand, as a player has them in the fingers, and a tune is a
way of putting them together: said, said again over the next chord, answered, brought home.

A figure: note/length and marks, lengths in the unit of the style, r a rest, | a bar line (checked).
  notes    1 2 3 .. 15   a step of the key counted from the root of the chord (1 3 5 are the chord's own, 8 the root an octave up)       x3  a half step under it
           in a blues    1 b3 3 4 b5 5 b7 8 .. counted from the key, whatever the chord; -5 -b7 under the root
  (5 6 5 4)/4            quick notes that share that length evenly, on one breath
  marks    ~ slurred into the next   . short   > accented   b bent into (after a ~: drawn there from the note before, the same reed)   w wah   s shaken (a trill)   f falls off its end
           g rough   ' grace note   m a flutter, the note, the one above, the note   q a turn around it
"""
import re

MARK = {"b": 9, "w": 13, "s": 11, "f": 10, "g": 14, "'": 12}
BLUE = {"1": 0, "2": 2, "b3": 3, "3": 4, "4": 5, "b5": 6, "5": 7, "6": 9, "b7": 10, "8": 12, "9": 14, "b10": 15, "10": 16, "11": 17, "12": 19, "b14": 22, "15": 24, "-b7": -2, "-6": -3, "-5": -5}
QUICK = 2 / 3                                 # (a note of a flutter in sixteenths: a third of an eighth)


def figure(text, whole):
    """[(start, length, note, marks)] and how many bars it has."""
    out, at = [], 0
    for word in re.findall(r"\([^)]*\)\S+|\||[^\s|]+", text):
        at = round(at, 4)
        if word == "|":
            assert at % whole == 0, f"a bar line at {at}: {text}"
            continue
        many = re.match(r"^\(([^)]*)\)/([\d.]+)(~?)$", word)
        if many:
            names = many[1].split()
            each = float(many[2]) / len(names)
            for i, n in enumerate(names):
                out.append((round(at + i * each, 4), each, n, "~" if i < len(names) - 1 or many[3] else ""))
            at += float(many[2])
            continue
        m = re.match(r"^(x?-?b?\d+|r)/([\d.]+)([~.>bwsfg'mq]*)$", word)
        assert m, f"cannot read {word}: {text}"
        length, marks = float(m[2]), re.sub("[mq]", "", m[3])
        if m[1] != "r":
            turn = [m[1], str(int(m[1]) + 1)] if "m" in m[3] else [str(int(m[1]) + 1), m[1], "x" + m[1]] if "q" in m[3] else []
            for i, n in enumerate(turn):
                out.append((round(at + i * QUICK, 4), QUICK, n, "~>" if ">" in marks and i == 0 else "~"))
            out.append((round(at + len(turn) * QUICK, 4), length - len(turn) * QUICK, m[1], marks.replace(">", "") if turn else marks))
        at += length
    at = round(at, 4)
    assert at % whole == 0, f"{at} units: {text}"
    return out, round(at / whole)


# ---- Argentine tango: sixteenths. One, two-two, three, four (0 4 6 8 12) and three-three-two (0 6 12) under all of it, a drag into the next bar, and a
# melody that flutters around its notes, against a part that sings ----------------------------------------------------------------------------------------
TANGO = dict(
    marked=["5/4.> 5/2. x5/2.> 5/4.> 3/4.", "1/4.> 3/2. 5/2.> 8/4m> (7 6 5 4 3 2)/4", "8/4m> 7/2. 8/2.> 5/4.> 3/4.", "3/4.> 3/2. 4/2.> 5/4m> (5 4 3 4 5 6)/4", "5/4q> 4/2. 3/2.> 2/4.> 1/4.", "8/4.> 8/2. 7/2.> 8/4.> (5 6 5 4 3 2)/4",
            "5/6m> 4/6> 3/4.>", "8/6m> 7/6m> 5/4.>", "1/2 3/2 5/2 8/2.> 5/2 3/2 5/4.>", "8/2> 7/2 5/2 6/2> 5/2 3/2 4/4m>", "3/6q> 5/6> (8 7 6 5 4 3)/4", "r/2 5/2 5/2. x5/2.> 5/4.> 8/4m"],
    sung=["5/10s 4/2~ 3/4m", "3/6~ 4/6~ 5/4q", "8/6~ 7/6~ (6 7 6 5 4 5)/4", "1/4~ 3/2~ 5/10q", "5/8m (6 5 4 5 4 3)/4~ 3/4", "r/4 5/2~ 6/2~ 5/4m 3/4", "8/8s 7/4~ 5/4m", "3/6~ x3/2~ 3/4~ 5/4", "5/6q 8/10~"],
    runs=["(1 2 3 4 5 6)/4~ (5 4 3 4 5 6)/4 7/4.> 8/4.>", "8/4m> (7 6 5 6 5 4)/4~ (5 4 3 4 3 2)/4~ 1/4.", "(5 6 5 4 5 6)/4~ 5/2. 3/2.> (5 4 3 4 3 2)/4 3/4.", "1/2 3/2 5/2 8/2> 7/2 5/2 3/2> 2/2", "(8 7 8 7 5 3)/4 5/2. 5/2.> 8/4.> 5/4."],
    half=["3/4m> 2/2. 2/2.> 1/4.> r/4", "5/4.> 5/2. 3/2.> 1/4m r/4", "(3 4 3 2 1 2)/4~ 3/2. 3/2.> 1/4.> r/4"], home=["1/4.> r/4 1/4.> r/4", "(5 4 3 4 3 2)/4 3/4. 1/4.> r/4", "3/2~ 2/2~ 1/4m 1/4.> r/4"],
    # bars in fours: how it opens, how it ends; the other part, and home
    opens=["i i V7 V7", "i V7 V7 i", "i i iv V7", "i iv V7 i", "i I7 iv V7"], closes=["V7 V7 i V7,i", "iv i V7 V7,i", "iiø V7 i V7,i", "bVI iv i V7,i"],
    other=["bIII bIII V7 i", "iv iv i i", "bVI bVI bIII bIII", "iv bVII bIII bVI"], back=["iiø V7 i V7,i", "iv i V7 V7,i", "bVI iiø V7 V7,i"],
    march=["0R2> 0c1.6 4c1.6 6c1.6> 8F2> 8c1.6 12c1.6 14U1 15L1 | 0R2> 0c1.6 4c1.6 6c1.6> 8F2> 8c1.6 12c1.6 14F1.6", "0R2> 0c1.6 4c1.6 6c1.6> 8F2> 12c1.6 14U1 15L1 | 0R2.5> 0c2 6F2.5> 6c2> 12R2> 12c2> 14U1 15L1",
           "0R2.5> 0c2 6F2.5> 6c2> 12R2> 12c2> 14U1 15L1 | 0R2> 4c1.6 6c1.6> 8F2> 12c1.6 14L1.6", "0R3> 4c1.6 6c1.6> 8F2> 8c1.6 12c1.6 14U1 15L1"],
    song=["0R3> 4c2 6c1.6 8F3 12c2", "0R5 6c2> 8F3 12c2 14U1 15L1", "0R5> 0C5 6F5 6C5 12R3 12c2"], last="0R2> 0c2 4c1.6 6c1.6> 8R2.5> 8c2.5")


def tango(style, name, number, rng, T):
    """Sixteen bars: eight marked ones, eight that sing (or the other way round), and chan-chan."""
    texts, sung = [rng.choice(TANGO[k]) for k in ("opens", "closes", "other", "back")], rng.random() < .3
    ways = [("marked", "sung"), ("sung", "marked")][sung]
    chords, lead, left, places = [], [], [], set()
    for part, text in enumerate(texts):
        now, kind = T.parsed(text), ways[part // 2]
        if part % 2 == 0:
            a, b = rng.sample(TANGO[kind], 2)
        c = rng.choice(TANGO["runs"] if rng.random() < .6 else TANGO[kind])
        # said, said again a chord further, something that moves, home
        plan = [a, a, b, None] if rng.random() < .6 else [a, b, a, None]
        if part % 2: plan[2] = c
        plan[3] = rng.choice(TANGO["home" if part % 2 else "half"])
        for i, fig in enumerate(plan):
            lead.append((figure(fig, 16)[0], now[i]))
            if kind == "sung" and i < 3: places.add(len(lead) - 1)
        march = rng.choice(TANGO["march"] if kind == "marked" else TANGO["song"]).split("|")
        left += [march[i % len(march)].strip() for i in range(3)] + [TANGO["last"] if part % 2 else march[0].strip()]
        chords += now
    return chords, lead, left, places


# ---- Blues: triplets, twelve bars, a call and its answer, sung twice and then resolved -----------------------------------------------------------------
# What a harp played in the key of its drawn notes can do, and nothing else: the fifth is drawn down to the 4 in one curve, the third to the b3 and the 2, the
# root to the b7 under it (a ~ and then b); the shake is the fifth with the b7 over it; the root on top is blown and stays where it is.
HARP = dict(
    calls=["r/3 5/2 b7/1 8/3 r/1 8/1 b7/1 | 5/2~ 4/3b 3/1~ b3/1b 1/2w r/3", "1/2. 1/1. 3/1~ b3/1b 1/1 4/2 3/1 1/3 | 3/1~ b3/2b 1/6w r/3", "5/9b b5/1b~ 4/1b b3/1 | 3/1~ b3/2b 1/5w r/4", "5/6s b7/2 8/1 b7/2 5/1 | 5/1~ 4/2b 3/1~ b3/1b 1/4 r/3",
           "r/2 5/1~ 4/2b b3/1 1/3 r/3 | r/2 5/1~ 4/2b b3/1 1/4w r/2", "5/2b 5/1 5/2 5/1 b7/2 5/1 4/3 | 3/1~ b3/2b 1/6w r/3", "r/6 4/2 b5/1~ 5/3b | b7/2 5/1 5/1~ 4/2b 1/3 r/3"],
    answers=["r/6 8/2 b7/1 5/3 | b7/2 5/1 4/2 3/1~ b3/1b 1/2. r/3", "r/3 1/1 b3/1 4/1 5/3b 5/3 | 5/1~ 4/2b 3/1~ b3/2b 1/3w r/3", "8/2. 8/1. r/3 8/2. 8/1. r/3 | b7/1~ 5/1~ 4/1 3/1~ b3/2b 1/3 r/3",
             "r/3 3/2b 4/1 5/6w | 5/2 b7/1 5/6f r/3", "5/6s 4/1 3/1~ b3/1b 1/1 r/2 | 1/2 3/1b 1/6w r/3", "r/6 1/1~ -b7/1b~ -5/1 1/2 3/1b | 1/2. 1/1. r/3 1/3g r/3"],
    turns=["9/2b 9/1 b7/2 5/1 9/3b b7/3 | 8/2 b7/1 5/2~ 4/4b r/3", "5/3b 5/2 b7/1 8/2 b7/1 5/3 | 4/3 3/1~ b3/1b 1/1 1/3w r/3", "r/3 8/1 b7/1 5/1 b7/3 5/3 | 5/1~ 4/2b 3/2~ b3/1b 1/3 r/3", "5/9s r/3 | 5/5~ 4/4b r/3"],
    home=["1/2 3/1b 1/2 1/1 5/3b b7/3 | 8/3 b7/1 5/1 3/1b 1/3. 5/3.", "8/1 b7/1 5/1 b7/1 5/1 4/1 5/1 4/1 3/1 1/3 | 3/1~ b3/1b 1/1 1/3w r/3 5/3.", "1/3. r/3 5/1~ 4/2b 3/2~ b3/1b | 1/6w r/3 5/3."],
    # a boogie and a shuffle: hands that never rest, runs in half triplets, shakes, the low draw as an engine under it
    busy=dict(
        calls=["1/1. 1/1. 3/1b 5/1 6/1 b7/1 (8 b7 5)/1 6/1 5/1 3/1b 1/1. 1/1. | (4 5)/1 b7/1 5/1 5/1~ 4/2b 3/1~ b3/1b 1/1 -b7/1 -5/1 1/1.", "(5 b7)/1 8/2 (b7 8)/1 b7/1 5/1 5/3s (b7 5)/1 4/1 3/1b | 1/2. 1/1. -5/1 -6/1 -b7/1 1/3w (1 2)/1 3/1b 4/1",
               "5/5s (b7 5)/1 5/1~ 4/2b (3 4)/1 3/1 1/1 | 1/1. 1/1. 3/1b 1/1. 1/1. 3/1b (4 5)/1 b7/1 8/1 b7/1 5/1 3/1", "8/1. 8/1. (b7 8)/1 b7/1 5/2 8/1. 8/1. (b7 8)/1 b7/1 5/2 | (5 b7 5)/1 4/1 3/1 3/1~ b3/1b 1/1 -b7/1 -5/1 -b7/1 1/3g"],
        answers=["(8 9)/1 8/1 b7/1 (8 b7)/1 5/1 4/1 (5 4)/1 3/1 1/1 3/1b 1/2 | -5/1 -6/1 -b7/1 1/2. 1/1. 5/3s 5/1~ 4/2b", "1/1 3/1b 5/1 6/1 b7/1 6/1 5/1 3/1b 5/1 (6 b7)/1 8/2 | (8 b7)/1 5/1 4/1 3/1~ b3/1b 1/1 1/1. 1/1. -5/1 1/3w",
                 "9/2b (8 b7)/1 8/1 b7/1 5/1 9/2b (8 b7)/1 8/1 b7/1 5/1 | (4 b5)/1 5/2 (b7 5)/1 4/1 3/1b 1/3w -5/1 -b7/1 1/1", "5/3s 5/1~ 4/2b 5/3s (4 3)/1 1/1 -b7/1 | 1/1. 1/1. (3 4)/1 5/1 b7/1 5/1 (4 3)/1 1/1 -b7/1 1/3g"],
        turns=["9/2b 9/1 (8 9)/1 8/1 b7/1 9/2b b7/1 5/1 4/1 5/1 | 8/2 (b7 8)/1 b7/1 5/1 4/1 5/1~ 4/2b 3/1~ b3/1b 1/1", "5/3s (b7 8)/1 9/1 8/1 b7/1 8/1 b7/1 5/3s | 4/1 (4 5)/1 b7/1 (8 b7)/1 5/1 4/1 3/1b 4/1 3/1 1/3w"],
        home=["1/1 3/1b 5/1 (6 b7)/1 8/1 b7/1 (9 8)/1 b7/1 5/1 (b7 5)/1 4/1 3/1 | 3/1~ b3/1b 1/1 -b7/1 -5/1 -b7/1 1/3g 5/3.", "8/1 (b7 8)/1 5/1 b7/1 (5 b7)/1 4/1 5/1 (4 5)/1 3/1 4/1 (3 4)/1 1/1 | 3/1~ b3/1b 1/1 1/3w -5/1 -6/1 -b7/1 5/3."]),
    major=["I7 IV7 I7 I7 IV7 IV7 I7 I7 V7 IV7 I7 V7", "I7 I7 I7 I7 IV7 IV7 I7 I7 V7 IV7 I7 V7", "I7 IV7 I7 I7 IV7 IV7 I7 VI7 ii7 V7 I7 V7"], minor=["i7 iv7 i7 i7 iv7 iv7 i7 i7 bVI7 V7 i7 V7", "i7 i7 i7 i7 iv7 iv7 i7 i7 v7 iv7 i7 V7"],
    left=["0R2 2R.8 3T2 5T.8 6F2 8F.8 9T2 11T.8 3c1 9c1", "0R2.5 3c1 6F2.5 9c1", "0R2 3c.8 5c.8 6F2 9c.8 11c.8", "0R5 3c1.2 5c3 6F3 11c1"])


def blues(style, name, number, rng, T, minor):
    chords = T.parsed(rng.choice(HARP["minor" if minor else "major"]))
    # a boogie is busy all the way, a shuffle in its answers and its way home; a blues and a moan leave room
    book = {"Boogie": (1, 1, 1, 1), "Shuffle": (0, 1, 1, 0)}.get(name.split()[-1], (0, 0, 0, 0))
    call, answer, turn, home = (rng.choice((HARP["busy"] if b else HARP)[k]) for b, k in zip(book, ("calls", "answers", "turns", "home")))
    other = rng.choice([a for a in (HARP["busy"] if book[1] else HARP)["answers"] if a != answer])
    lead = []
    # (over minor chords the third is the low one, unless it is on its way there)
    low = lambda text: re.sub(r"(?<![\w/.-])3(?=[ )]|/[\d.]+(?![\d.~]))", "b3", text) if minor else text
    for text in map(low, (call, answer, call, other, turn, home)):
        notes, n = figure(text, 12)
        assert n == 2, text
        for bar in (0, 1):
            lead.append(([(t - 12 * bar, d, w, how) for t, d, w, how in notes if t // 12 == bar], None))
    left = rng.choice(HARP["left"])
    return chords, lead, [left] * 12, set()


# ---- House: stabs, whole chords struck short in the rhythm of a house piano, and a hook that answers them with slides, turns and falls. Everything stops in the
# fourth and the eighth bar, and one half of the tune leaves the other room ------------------------------------------------------------------------------------
HOOK = dict(
    hooks=["5/3' 5/2. 8/4f r/7 | r/10 3/2~ 4/2~ 5/2.", "r/2 3/2~ 5/3b 8/4f r/5 | r/8 (8 7 5 3)/4~ 5/4", "8/3' 7/1~ 5/4 r/8 | r/6 5/2. 3/1~ 4/1~ 5/3b r/3", "1/2. 1/1. 3/3b 5/4q r/6 | r/8 3/2~ 2/2~ 1/2. r/2", "r/4 8/3b 8/1. 7/2~ 5/2. r/4 | 5/2. 7/2~ 8/6f r/6",
           "r/6 3/2~ 5/2. 5/1. 7/1~ 8/4f | r/12 5/1~ 7/1~ 5/2.", "5/2.> 5/1. r/1 5/2. (5 7 8)/2~ 9/4b r/4 | r/8 8/2~ 7/2~ 5/4f"],
    turns=["8/2.> 8/1. 7/1~ 5/4b r/8 | (1 2 3 5)/4~ 8/4f r/8", "3/2~ 5/2~ 8/4b r/8 | 7/2. 5/2. 3/2~ 5/6f r/4", "r/4 5/2~ 7/2~ 8/4q r/4 | 9/3b 8/1~ 7/4f r/8", "5/3b 3/1. r/4 5/2~ 7/2~ 8/4f | 1/2. 1/2. r/12"],
    # stabs: the sixteenths they fall on, two bars; a / before one slides into it from the chord a half step under; f lets it fall away
    stabs=["0 3 6 10 12 | 0 3 6 10f", "/2 5 8 11 14 | 2 5 /10 13f", "0 3 6 /11 14 | 3 6 11f", "/3 6 10 13 | 0 3 /6 11f", "0 3 6 9 12 14 | 0 3 6 /10f", "2 6 9 /14 | 2 6 9 12f", "/0 4 7 10 | 0 4 7 /12f", "3 6 /10 14 | 3 6 7 10f"],
    left=["0R3 6R2 10c2 10O2 14F2 | 0R3 6R2 10c2 11L2", "2c2 2R3 6R3 10c2 10R3 14O2 | 2c2 2R3 6R3 10F3 14L2", "0R4 6c2 7R2 10F3 14c2 | 0R4 6R3 10c2 14L2", "0R3 3R2 6c2 8R3 11O2 | 0R3 6F3 10c2 14L2"],
    stops=["0R3 3R2", "0R4", "2R3 6R3"], bare=["0R3", "0R3 14F2"])


def stabs(text, bars, first, rng, T, unit, bar):
    """The chords as they are struck: four notes, close together, always as near to the ones before as they get."""
    out, before = [], 67
    for i, now in enumerate(bars):
        half = text.split("|")[i % 2].split()
        pcs = [(T.HOME + p) % 12 for p in now[0][1]]
        tones = sorted(p for p in range(58, 82) if p % 12 in pcs)
        size = min(4, len(pcs) + 1) if len(pcs) == 3 else 4
        shapes = [tones[k:k + size] for k in range(len(tones) - size + 1)]
        shape = min(shapes, key=lambda q: abs(sum(q) / len(q) - before)); before = .5 * (sum(shape) / len(shape)) + .5 * 67
        if i % 4 == 3: half = [w for w in half if int(re.sub(r"\D", "", w)) <= 6] or half[:1]              # (and stop)
        for k, w in enumerate(half):
            at = int(re.sub(r"\D", "", w)); falls, slid = "f" in w, "/" in w and (first + i) * 16 + at > 0
            t, long = (first + i) * bar + at * unit, (4 if falls else 2) * unit
            if slid:
                out += [(t - unit, unit + 1, n - 1, .60, 6, "~") for n in shape]
            out += [(t, long if falls else round(long * .8), n, .74 + (.03 if n == shape[-1] else 0) + (.05 if slid or k == 0 else 0), 10 if falls else 6, "" if falls else ".") for n in shape]
    return out


def house(style, name, number, rng, T, book):
    a, e = (T.parsed(rng.choice(book[k])) for k in "ae")
    a, e = [b[:1] for b in a], [b[:1] for b in e]
    hook, turn, last = rng.choice(HOOK["hooks"]), *rng.sample(HOOK["turns"], 2)
    chords, lead = a + e, []
    # who begins: the stabs alone, and the hook comes on top of them; or the hook, and the stabs come in under it
    first = rng.random() < .6
    for part, text in enumerate((hook, turn, hook, last)):
        notes, n = figure(text, 16)
        for bar in (0, 1):
            quiet = first and part == 0
            lead.append(([(t - 16 * bar, d, w, how) for t, d, w, how in notes if t // 16 == bar] if not quiet else [], None))
    lead = [(fig, chords[i]) for i, (fig, _) in enumerate(lead)]
    one, two = (p.strip() for p in rng.choice(HOOK["left"]).split("|"))
    stop, bare = rng.choice(HOOK["stops"]), rng.choice(HOOK["bare"])
    struck = rng.choice(HOOK["stabs"]), rng.choice(HOOK["stabs"])
    unit, bar = style["unit"], style["bar"]
    hits = stabs(struck[0], chords[:4], 0, rng, T, unit, bar) if first else stabs(struck[0], chords[2:4], 2, rng, T, unit, bar)
    hits += stabs(struck[0] if first or rng.random() < .5 else struck[1], chords[4:], 4, rng, T, unit, bar)
    # (the fourth and the eighth bar stop, and nothing sounds until the next one)
    return chords, lead, [one, two, one, stop, bare if not first else one, two, one, stop], sorted(hits)


def sung(T, scale, lead, bar, unit, low, high, swell, rng, strong):
    """The figures as notes: (tick, length, note, loudness, color, how)."""
    out, bars, before = [], [], (low + high) / 2 - 1
    for i, (fig, now) in enumerate(lead):
        line = []
        if now is None:                       # a blues: from the key
            pitches = [T.HOME + 12 + BLUE[w] for _, _, w, _ in fig]
        else:
            def names(ch):                    # the steps of the key over this chord, from its root
                steps = [p for p in T.ladder(scale, ch[1])]
                root = (T.HOME + ch[0]) % 12
                start = next(k for k, p in enumerate(steps) if p % 12 == root)
                return steps, start
            pitches = []
            for t, d, w, how in fig:
                ch = now[1] if len(now) > 1 and t * unit >= bar / 2 else now[0]
                steps, start = names(ch)
                k = int(w.lstrip("x")) - 1
                own = [(p - T.HOME) % 12 for p in steps[start:start + 7]]
                if k % 7 in (2, 4) and own[k % 7] not in ch[1]:       # (the third and the fifth are the chord's)
                    at = ch[1][1 if k % 7 == 2 else 2]
                    p = T.HOME + 12 * ((steps[start] - T.HOME) // 12) + at
                    while p < steps[start]: p += 12
                    p += 12 * (k // 7)
                else: p = steps[min(len(steps) - 1, start + k)]
                pitches.append(p - (1 if w[0] == "x" else 0))
            if pitches:                       # the octave that lies nearest to where the line was, and in range
                mean = lambda s: sum(pitches) / len(pitches) + s
                s = min((-12, 0, 12, 24, 36), key=lambda s: abs(pitches[0] + s - before) * .5 + abs(mean(s) - (low + high) / 2) * .8 + 4 * sum(not low <= p + s <= high for p in pitches))
                pitches = [p + s for p in pitches]
        for (t, d, w, how), p in zip(fig, pitches):
            color, at, length = 1, round(i * bar + t * unit), d * unit
            for m, c in MARK.items():
                if m in how: color = c
            length = length + 1 if "~" in how else max(2, length * .55) if "." in how else length - 1 if length > 4 else length
            swing = {0: .02, 1: -.02}[int(t) % 2]
            loud = .74 + (.09 if ">" in how else 0) + (.03 if t in strong else -.02) + swing * .5 + swell * (i / max(1, len(lead) - 1) - .5) + rng.gauss(0, .015)
            out.append((at, round(length), p, loud, color | T.LEADS, "".join(h for h in how if h in "~.>")))
            line.append((t, d, p)); before = p
        bars.append(line)
    return out, bars


def breathe(kind, rows, bar, total):
    """How loud each note is, beside the others: what a player does with the bellows and the breath. No dice here, so the notes stay what they are."""
    lead, chords, basses = rows[0], rows[-2], rows[-1]
    again = lambda row, by: [(t, d, n, min(.98, max(.22, v + by(i, t, d, n))), *more) for i, (t, d, n, v, *more) in enumerate(row)]
    if kind == "blues":
        # What is said comes in phrases: it leans on the notes it wants (long ones, the top, the one after a breath), swallows the ones on the way, and
        # falls off at the end. The answer is softer than the call, the turn is the loudest place of the twelve bars.
        order = sorted(range(len(lead)), key=lambda i: lead[i][0]); spoken = [[]]
        for i in order:
            if spoken[-1] and lead[i][0] - (lead[spoken[-1][-1]][0] + lead[spoken[-1][-1]][1]) >= 7: spoken.append([])
            spoken[-1].append(i)
        by = {}
        for one in spoken:
            top, first, last = max(lead[i][2] for i in one), lead[one[0]][0], lead[one[-1]][0]
            for k, i in enumerate(one):
                t, d, n = lead[i][:3]; x = (t - first) / max(1, last - first)
                part = {0: .02, 1: -.05, 2: .04, 3: -.03, 4: .10, 5: 0}[min(5, t * 6 // total)]
                by[i] = part + .10 * (1 - (2 * x - .9) ** 2) - .05 + (.09 if d >= 9 else -.13 if d <= 4 and t % 12 else 0) + (.05 if n == top else 0) + (.05 if k == 0 else 0) - (.10 if k == len(one) - 1 and d < 9 and len(one) > 2 else 0)
        rows[0] = again(lead, lambda i, t, d, n: by[i])
        rows[-2] = again(chords, lambda i, t, d, n: -.06 + .05 * (t % 48 >= 24)); rows[-1] = again(basses, lambda i, t, d, n: .03 if t % 24 == 0 else -.03)
    if kind == "tango":
        # The passion is in the hands that go along: every four bars begin nearly whispered and press on to the last one, one and three bite, two and four
        # step back, and the drag into the next bar grows. The part that sings lies on softer ground than the one that marches.
        def press(t, bites):
            at, inside = (t // bar) % 4, t % bar
            return (-.19, -.09, .03, .15)[at] + .06 * inside / bar + (bites if inside in (0, 24) else .05 if inside == 18 else .06 if inside >= 42 else -.05) + (.05 if t >= total * 3 // 4 else 0)
        rows[-2] = again(chords, lambda i, t, d, n: press(t, .07)); rows[-1] = again(basses, lambda i, t, d, n: press(t, .10))
        rows[0] = again(lead, lambda i, t, d, n: .5 * ((-.08, -.02, .04, .08)[(t // bar) % 4]))
    if kind == "house":
        # On top of a kick on every beat: what falls on the kick gives way to it, the offbeats push, the sixteenths between them are ghosts.
        step = lambda t: {0: -.12, 1: -.16, 2: .12, 3: -.08}[t % 12 // 3]
        rows[0] = again(lead, lambda i, t, d, n: .7 * step(t) + (.05 if d >= 12 else 0) + .04 * ((t // bar) % 4 == 3))
        rows[1] = again(rows[1], lambda i, t, d, n: .8 * step(t) + (.06 if t % 24 >= 12 else 0))
        rows[-2] = again(chords, lambda i, t, d, n: step(t) + (.05 if t % 24 >= 12 else 0) + .02 * ((t // bar) % 4)); rows[-1] = again(basses, lambda i, t, d, n: .5 * step(t) + .03)
    return rows


def write(style, name, number, rng, mood, T):
    kind, unit, bar = style["licks"], style["unit"], style["bar"]
    book = rng.choice([q for q in style["books"] if mood in q.get("moods", T.MOODS)] or style["books"])
    if kind == "tango": chords, lead, left, second = tango(style, name, number, rng, T)
    elif kind == "blues": chords, lead, left, second = blues(style, name, number, rng, T, book["scale"] == "minor")
    else: chords, lead, left, second = house(style, name, number, rng, T, book)
    low, high = style["range"]
    notes, bars = sung(T, book["scale"], lead, bar, unit, low, high, style.get("swell", .06), rng, set(style["strong"]))
    total = len(lead) * bar
    writer = T.Writer(style, rng, book["scale"])
    rows = [notes]
    if kind == "house": rows.append(second)
    elif second: rows.append(T.seconds_voice(style, bars, chords, rng, unit, bar, writer, second))
    c, b = T.left_hand(left, chords, unit, bar)
    rows += [c, b]
    rows = breathe(kind, rows, bar, total)
    rows = [[n for n in sorted(r) if n[0] < total] for r in rows]
    bpm = rng.randrange(style["bpm"][0], style["bpm"][1] + 1, 2)
    made = T.played(name, "Players", bpm, total // T.BAR, rows, struck=style.get("struck", (T.LEFT,)), life=style.get("life", 1.0), build=.06, breath=style.get("breath", 0), apart=style.get("apart", .007),
                    balance={T.LEFT: style.get("under", -.1)}, soft={0: (5, 4), 1: (5, 4), T.LEFT: (2, 2)}, slides=True, laid=style.get("laid", {}))
    words = [("" if True else "") + w for w in style_words(chords, T)]
    return dict(name=name, genre=style["genre"], mood=mood, role="Players", bpm=bpm, meter=bar // 6, scale=book["scale"], bars=total // T.BAR, swing=0, chords=" ".join(words[:4]),
                notes=sorted((t, min(l, total - t), n - T.HOME, round(127 * v), c, touch) for t, l, n, v, c, touch in made))


def style_words(chords, T):
    """The names of the chords again."""
    out = []
    for now in chords:
        out.append(" - ".join(T.NAMES[(ch[0], tuple(ch[1]))] for ch in now))
    return out
