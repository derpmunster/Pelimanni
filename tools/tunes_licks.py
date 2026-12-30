"""
Tunes made of written figures: the styles in which a player speaks a language of his own (Argentine tango, blues, house). Read by tools/tunes.py.

The other styles have their bars written note by note. Here whole bars are written by hand, as a player has them in the fingers, and a tune is a
way of putting them together: said, said again over the next chord, answered, brought home.

A figure: note/length and marks, lengths in the unit of the style, r a rest, | a bar line (checked).
  notes    1 2 3 .. 15   a step of the key counted from the root of the chord (1 3 5 are the chord's own, 8 the root an octave up)       x3  a half step under it
           in a blues    1 b3 3 4 b5 5 b7 8 .. counted from the key, whatever the chord
  marks    ~ slurred into the next   . short   > accented   b bent into   w wah   s shaken (a trill)   f falls off its end   g rough   ' grace note
"""
import re

MARK = {"b": 9, "w": 13, "s": 11, "f": 10, "g": 14, "'": 12}
BLUE = {"1": 0, "2": 2, "b3": 3, "3": 4, "4": 5, "b5": 6, "5": 7, "6": 9, "b7": 10, "8": 12, "9": 14, "b10": 15, "10": 16, "11": 17, "12": 19, "b14": 22, "15": 24}


def figure(text, whole):
    """[(start, length, note, marks)] and how many bars it has."""
    out, at = [], 0
    for word in text.replace("|", " | ").split():
        if word == "|":
            assert at % whole == 0, f"a bar line at {at}: {text}"
            continue
        m = re.match(r"^(x?b?\d+|r)/([\d.]+)([~.>bwsfg']*)$", word)
        assert m, f"cannot read {word}: {text}"
        if m[1] != "r":
            out.append((at, float(m[2]), m[1], m[3]))
        at += float(m[2])
    assert at % whole == 0, f"{at} units: {text}"
    return out, round(at / whole)


# ---- Argentine tango: sixteenths. Marked bars, short and leaning on the first and the third beat, against sung ones ------------------------------------
TANGO = dict(
    marked=["5/2. 5/2. x5/2~ 5/2 8/4> 5/4.", "1/3> 2/1 3/2. 4/2. 5/4> 3/4.", "8/4.> 7/2~ 6/2 5/4.> 3/4.", "r/2 5/2. 6/2. 5/2. 3/4> 1/4.", "5/2> 8/4> 7/2 5/4.> 3/4.",
            "3/2~ x3/2~ 3/2 5/2. 8/4.> 8/4.", "1/2. 1/2. 3/2. 3/2. 5/4.> 5/4.", "8/6> 7/2 5/2~ 4/2~ 3/2~ 2/2", "5/4.> 5/2. 4/2. 3/4.> 1/4."],
    sung=["5/12~ 4/2~ 3/2", "3/8~ 4/4~ 5/4", "8/10~ 7/2~ 6/2~ 5/2", "1/4~ 3/4~ 5/8", "5/6~ 6/2~ 5/4~ 3/4", "r/4 5/4~ 4/4~ 3/4", "5/8~ 8/8", "3/6~ 2/2~ 1/8", "8/8~ 7/4~ 5/4"],
    runs=["1/2 2/2 3/2 4/2 5/2 6/2 7/2 8/2", "8/2 7/2 6/2 5/2 4/2 3/2 2/2 1/2", "5/2 4/2 3/2 5/2 8/2 7/2 5/2 3/2", "3/2 x3/2 3/2 5/2 8/2 5/2 3/2 1/2"],
    half=["3/4> 2/4. 1/4.> r/4", "5/4.> 3/4. 1/8'", "1/2~ 2/2~ 3/4 1/4.> r/4"], home=["1/4.> r/4 1/4.> r/4", "5/4~ 3/4 1/4.> r/4", "3/2~ 2/2~ 1/4 1/4.> r/4"],
    # bars in fours: how it opens, how it ends; the other part, and home
    opens=["i i V7 V7", "i V7 V7 i", "i i iv V7", "i iv V7 i", "i I7 iv V7"], closes=["V7 V7 i V7,i", "iv i V7 V7,i", "iiø V7 i V7,i", "bVI iv i V7,i"],
    other=["bIII bIII V7 i", "iv iv i i", "bVI bVI bIII bIII", "iv bVII bIII bVI"], back=["iiø V7 i V7,i", "iv i V7 V7,i", "bVI iiø V7 V7,i"],
    march=["0R2> 0c1.6 4c1.6 8F2 8c1.6 12c1.6", "0R2> 0c1.6 4c1.6 8F2 8c1.6 12c1.6 | 0R1.6> 2c3 6c1.6 8F2 12c1.6", "0R2> 0c2 4c1.6 8R2> 8c2 12c1.6 14L1.6"],
    song=["0R4 4c3 8F4 12c3", "0R6 4c2 8c2 12c2 14L2", "0R4 0C7 8F4 8C7"], last="0R2> 0c2 8R2.5> 8c2.5")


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
HARP = dict(
    calls=["r/3 5/2 b7/1 8/3b 8/2 b7/1 | 5/2 4/1 b3/2b 1/4w r/3", "1/2. 1/1. b3/2b 1/1 4/2 b3/1 1/3 | b3/2b 1/1 1/6w r/3", "5/9b 4/1~ b3/1~ 1/1 | 4/2b b3/1 1/5w r/4", "8/6s b7/2 5/1 b7/2 5/1 | 4/2b b3/1 1/5 r/4",
           "r/2 5/1 b5/1~ 4/1~ b3/1 1/3 r/3 | r/2 5/1 b5/1~ 4/1~ b3/1 1/4w r/2", "5/2b 5/1 5/2b 5/1 b7/2 5/1 4/3 | b3/3b 1/6w r/3", "r/6 4/2b 5/1 5/3 | b7/2 5/1 4/2b b3/1 1/3 r/3"],
    answers=["r/6 8/2b b7/1 5/3 | b7/2 5/1 4/2b b3/1 1/3. r/3", "r/3 1/1 b3/1 4/1 5/3b 5/3 | 4/1~ b3/1~ 1/1 b3/3b 1/3w r/3", "8/2. 8/1. r/3 8/2. 8/1. r/3 | b7/1~ 5/1~ 4/1 b3/3b 1/3 r/3",
             "r/3 b3/2b 4/1 5/6w | 5/2 b7/1 8/6f r/3", "5/6s 4/1~ b3/1~ 1/1 r/3 | 1/2 b3/1b 1/6w r/3", "r/9 1/2 b3/1b | 1/2. 1/1. r/3 1/3g r/3"],
    turns=["9/2 9/1 b7/2 5/1 9/3b b7/3 | 8/2 b7/1 5/2b 4/1 b3/3 r/3", "5/3b 5/2 b7/1 8/2 b7/1 5/3 | 4/3b 4/2 b3/1 1/3w r/3", "r/3 8/1~ b7/1~ 5/1 b7/3b 5/3 | 4/1~ b3/1~ 1/1 4/3b b3/2 1/1 r/3", "5/9s r/3 | 4/9b r/3"],
    home=["1/2 b3/1b 1/2 1/1 5/3 b7/3b | 8/3 b7/1~ 5/1~ b3/1 1/3. 5/3.", "8/1 b7/1 5/1 b7/1 5/1 4/1 5/1 4/1 b3/1 1/3 | b3/2b 1/1 1/3w r/3 5/3.", "1/3. r/3 5/1 b5/1~ 4/1~ b3/2b 1/1 | 1/6w r/3 5/3."],
    major=["I7 IV7 I7 I7 IV7 IV7 I7 I7 V7 IV7 I7 V7", "I7 I7 I7 I7 IV7 IV7 I7 I7 V7 IV7 I7 V7", "I7 IV7 I7 I7 IV7 IV7 I7 VI7 ii7 V7 I7 V7"], minor=["i7 iv7 i7 i7 iv7 iv7 i7 i7 bVI7 V7 i7 V7", "i7 i7 i7 i7 iv7 iv7 i7 i7 v7 iv7 i7 V7"],
    left=["0R2 2R.8 3T2 5T.8 6F2 8F.8 9T2 11T.8 3c1 9c1", "0R2.5 3c1 6F2.5 9c1", "0R2 3c.8 5c.8 6F2 9c.8 11c.8", "0R5 3c1.2 5c3 6F3 11c1"])


def blues(style, name, number, rng, T, minor):
    chords = T.parsed(rng.choice(HARP["minor" if minor else "major"]))
    call, answer, turn, home = (rng.choice(HARP[k]) for k in ("calls", "answers", "turns", "home"))
    other = rng.choice([a for a in HARP["answers"] if a != answer])
    lead = []
    for text in (call, answer, call, other, turn, home):
        notes, n = figure(text, 12)
        assert n == 2, text
        for bar in (0, 1):
            lead.append(([(t - 12 * bar, d, w, how) for t, d, w, how in notes if t // 12 == bar], None))
    left = rng.choice(HARP["left"])
    return chords, lead, [left] * 12, set()


# ---- House: a hook of two bars that comes round, on chords that ring until the next -------------------------------------------------------------------
HOOK = dict(
    hooks=["5/3 5/3 8/6 r/4 | r/2 7/2~ 5/4 3/6 r/2", "r/2 3/2~ 5/4 8/6 r/2 | 7/4~ 5/8 r/4", "8/6~ 7/2~ 5/6 r/2 | r/2 5/4~ 3/8 r/2", "1/3 3/3 5/4 3/4 r/2 | 5/3 3/3 1/8 r/2", "5/4 r/2 5/4~ 3/4 r/2 | r/4 3/4~ 5/6 r/2",
           "r/4 8/4~ 7/2~ 5/4 r/2 | 5/3 7/3 8/8 r/2", "3/3 3/3 5/6 r/4 | 3/3 3/3 1/6 r/4"],
    turns=["8/4~ 7/4~ 5/6 r/2 | 5/12 r/4", "3/4~ 5/4~ 8/6 r/2 | 7/4~ 5/10 r/2", "r/4 5/4~ 7/6 r/2 | 8/12 r/4", "5/6~ 3/8 r/2 | 1/12 r/4"],
    left=["2c3 6c3 10c3 14c2 0R3 6R3 11O2 14F2", "0c5 6c5 12c3 0R5 6R4 10R3 14L2", "2c3 6c3 10c3 14c2 0R3 4R3 8R3 12R3", "0C7 8C7 0R5 6R4 10F5"])


def house(style, name, number, rng, T, book):
    a, e = (T.parsed(rng.choice(book[k])) for k in "ae")
    a, e = [b[:1] for b in a], [b[:1] for b in e]
    hook, turn, last = rng.choice(HOOK["hooks"]), *rng.sample(HOOK["turns"], 2)
    chords, lead = a + e, []
    for text in (hook, turn, hook, last):
        notes, n = figure(text, 16)
        for bar in (0, 1): lead.append(([(t - 16 * bar, d, w, how) for t, d, w, how in notes if t // 16 == bar], None))
    lead = [(fig, chords[i]) for i, (fig, _) in enumerate(lead)]
    left = rng.choice(HOOK["left"])
    return chords, lead, [left] * 8, set(range(4, 8)) if rng.random() < .4 else set()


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
    if second: rows.append(T.seconds_voice(style, bars, chords, rng, unit, bar, writer, second))
    c, b = T.left_hand(left, chords, unit, bar)
    if style.get("bass_from"): b = [(t, d, n + 12 if n < style["bass_from"] else n, *more) for t, d, n, *more in b]
    rows += [c, b]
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
