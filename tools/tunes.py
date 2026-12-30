"""
The Tunebook: about 600 tunes in 24 styles, every one in parts (melody, chords, bass). Read by tools/make_bowshots.py.

How a tune is made
  A style (STYLES) says what its players would: the meter and the tempo, which chords follow each other, which rhythms a bar of melody has,
  what the left hand does, and how much is ornamented. From these a tune is written bar by bar:
    - A tune has a form. Its first phrase sets a motif; the next bars say the motif again over the next chord (a step higher, a step lower),
      then something new, then the cadence. The first part comes back with another ending, the middle part lies higher.
    - On the strong beats the melody has notes of the chord. The notes between them walk there: every way of getting from one to the next in
      steps and small leaps is tried, and the one that sings best is taken, with a little chance in it.
  Nothing is taken from a tune that exists. The same input always gives the same tunes (fixed seeds), and a tune is stored by its number:
  once a build is out, new styles and tunes only go at the END.

Colors: the melody is in color 1 (its ornaments in the colors that have them), a second voice in color 2, chords and basses are in color 15, the left hand.
"""
import itertools
import math
import random
import re
import sys

from bowshots_parts import LEADS, ROOT, played

TPB, BAR = 12, 48
BASS = 128                                    # in the color byte: this note belongs to the bass (BowshotsLibrary.h)
LEFT = 15
GRACE, TRILL, SHAKE, BEND, FALL, WAH, ROUGH, STACCATO, ACCENT = 12, 11, 8, 9, 10, 13, 14, 4, 5
KEYS = {"minor": [0, 2, 3, 5, 7, 8, 10], "major": [0, 2, 4, 5, 7, 9, 11], "dorian": [0, 2, 3, 5, 7, 9, 10], "phrygian": [0, 1, 3, 5, 7, 8, 10],
        "mixolydian": [0, 2, 4, 5, 7, 9, 10], "lydian": [0, 2, 4, 6, 7, 9, 11], "harmonic": [0, 2, 3, 5, 7, 8, 11], "melodic": [0, 2, 3, 5, 7, 9, 11]}
ROMAN = {"i": 0, "ii": 2, "iii": 4, "iv": 5, "v": 7, "vi": 9, "vii": 11}
HOME = ROOT["a"]                              # every tune is thought in A


NAMES = {}                                    # and back: what a chord was called


def chord(word):
    """(semitones of its root above the key, the pitch classes of its notes, root first)"""
    m = re.match(r"^([b#]?)([iv]+|[IV]+)(maj7|m7|ø|o|6|7|9|sus4)?$", word)
    if not m:
        raise ValueError(f"no such chord: {word}")
    root = (ROMAN[m[2].lower()] + {"": 0, "b": -1, "#": 1}[m[1]]) % 12
    minor, more = m[2].islower(), m[3] or ""
    tones = [0, 3 if minor else 4, 7]
    if more in ("7", "m7", "9"): tones += [10]
    if more == "9": tones += [14]
    if more == "maj7": tones += [11]
    if more == "6": tones += [9]
    if more == "ø": tones = [0, 3, 6, 10]
    if more == "o": tones = [0, 3, 6, 9]
    if more == "sus4": tones = [0, 5, 7]
    found = root, [(root + t) % 12 for t in tones]
    NAMES[(root, tuple(found[1]))] = word
    return found


def ladder(scale, pcs, walk=None):
    """The notes a melody walks on over a chord: the key, with the chord's own notes in place of their neighbors. walk: these, whatever the chord (a blues)."""
    if walk:
        return [n for n in range(HOME + 8, HOME + 46) if (n - HOME) % 12 in walk]
    have = set(KEYS[scale])
    for p in pcs:
        if p not in have:
            near = [q for q in ((p - 1) % 12, (p + 1) % 12) if q in have and q not in pcs]
            if near:
                have.discard(near[0] if len(near) == 1 or p not in (11, 4) else (p - 1) % 12)
            have.add(p)
    return [n for n in range(HOME + 8, HOME + 46) if (n - HOME) % 12 in have]


class Writer:
    """Writes one tune of a style."""

    def __init__(self, style, rng, scale, walk=None):
        self.s, self.rng, self.scale, self.walk = style, rng, scale, walk
        self.low, self.high = style.get("range", (62, 84))
        self.strong = set(style["strong"])

    def tones(self, ch):
        own = [p for p in ch[1] if p in self.walk] if self.walk else ch[1]
        own = own if len(own) > 1 or not self.walk else sorted(self.walk)
        return [n for n in range(self.low, self.high + 1) if (n - HOME) % 12 in own]

    def pick(self, choices, weights):
        return self.rng.choices(choices, weights)[0]

    def bar(self, cell, ch, prev, middle, end=None):
        """One bar of melody. cell: lengths in units, rests below zero. end: the pitch class the last note has to be."""
        steps = ladder(self.scale, ch[1], self.walk)
        tones = self.tones(ch)
        if self.walk and end is not None and end not in self.walk:
            end = min(self.walk, key=lambda p: (min((p - end) % 12, (end - p) % 12), p))
        at, onsets = 0, []
        for d in cell:
            if d > 0:
                onsets.append((at, d))
            at += abs(d)
        notes = [None] * len(onsets)
        last = prev
        for i, (t, d) in enumerate(onsets):
            if t in self.strong or i == 0 or d >= self.s.get("long", 4) or (end is not None and i == len(onsets) - 1):
                pool = [n for n in (steps if self.walk else tones) if self.low <= n <= self.high and (n - HOME) % 12 == end] if end is not None and i == len(onsets) - 1 else tones
                w = [math.exp(-abs(n - last) / 3.5) * math.exp(-((n - middle) / 6.5) ** 2) * ((.12 if d >= self.s.get("long", 4) else .35) if n == last else 1) + 1e-9 for n in pool]
                notes[i] = last = self.pick(pool, w)
        # the notes between: every way there, and the best of them
        i = 0
        while i < len(onsets):
            if notes[i] is not None:
                i += 1
                continue
            j = i
            while j < len(onsets) and notes[j] is None:
                j += 1
            a, b = notes[i - 1], notes[j] if j < len(onsets) else None
            notes[i:j] = self.way(steps, ch, a, b, j - i)
            i = j
        return [(t, d, n) for (t, d), n in zip(onsets, notes)]

    def way(self, steps, ch, a, b, k):
        ia = min(range(len(steps)), key=lambda q: abs(steps[q] - a))
        moves = (-2, -1, 0, 1, 2) if k <= 4 else (-1, 1, 2)
        k0, rest = min(k, 6), max(0, k - 6)
        best, found = -1e9, None
        leap, again = self.s.get("leaps", .5), self.s.get("repeats", .3)
        for way in itertools.product(moves, repeat=k0):
            idx, q, score, before = [], ia, 0.0, 0
            for m in way:
                q += m
                if not 0 <= q < len(steps) or not self.low - 1 <= steps[q] <= self.high + 1:
                    break
                own = (steps[q] - HOME) % 12 in ch[1]
                score += (.25 if own else 0) - (0 if abs(m) == 1 else (1.0 - again) if m == 0 else (1.1 - leap) if own else 2.2)
                score += .25 if m * before > 0 else -.15 if m * before < 0 else 0
                before = m
                idx.append(q)
            if len(idx) < k0:
                continue
            if b is not None:
                far = abs(steps[idx[-1]] - b)
                score -= 1.2 if far == 0 else 0 if far <= 2 else .5 if far <= 4 else .5 * far
            score += self.rng.gauss(0, .55)
            if score > best:
                best, found = score, idx
        out = [steps[q] for q in found or [ia] * k0]
        return out + [out[-1]] * rest

    def again(self, motif, ch, prev, middle):
        """The same motif over another chord: the same steps from another note, and the strong ones put right."""
        steps, tones = ladder(self.scale, ch[1], self.walk), self.tones(ch)
        near = lambda n: min(range(len(steps)), key=lambda q: abs(steps[q] - n))
        shape = [near(n) - near(motif[0][2]) for _, _, n in motif]
        best, found = 1e9, None
        for first in tones:
            f = near(first)
            notes = [steps[max(0, min(len(steps) - 1, f + q))] for q in shape]
            cost = abs(first - prev) * .25 + abs(sum(notes) / len(notes) - middle) * .3 + self.rng.random()
            cost += sum(2.0 for (t, d, _), n in zip(motif, notes) if (t in self.strong or d >= 4) and n not in tones) + sum(3 for n in notes if not self.low <= n <= self.high)
            if cost < best:
                best, found = cost, notes
        out = []
        for (t, d, _), n in zip(motif, found):
            if (t in self.strong or d >= self.s.get("long", 4)) and n not in tones:
                n = min(tones, key=lambda q: (abs(q - n), q))
            out.append((t, d, n))
        return out

    def phrase(self, chords, middle, ending, prev, plan=None, motif=None):
        """Bars of melody over so many bars of chords. ending: 'half', 'full' or None (it goes round)."""
        s, rng = self.s, self.rng
        n, cells = len(chords), s["cells"]
        plan = plan or rng.choice(s.get("plans", ["aabc", "abac", "aaac", "abbc"]))
        made, out = dict(motif or {}), []
        for i, bars in enumerate(chords):
            ch, last = bars[0], i == n - 1
            letter = plan[i % len(plan)] if n > 1 else "a"
            up = middle + s.get("arch", 2.5) * math.sin(math.pi * (i + .5) / n)
            if last and ending:
                pc = chords[i][-1][1][0 if ending == "full" else rng.choice((0, 1, 2)) % 3]
                b = self.bar(rng.choice(s["ends"]), chords[i][-1], prev, middle - (1 if ending == "full" else -1), end=pc)
            elif letter in made:
                b = self.again(made[letter], ch, prev, up)
            else:
                moving = [c for c in cells if sum(d > 0 for d in c) > s.get("least", 2) - 1]             # (a motif is more than one long note)
                calm = i > 0 and rng.random() < s.get("calm", .2)
                b = made[letter] = self.bar(rng.choice(cells if calm else moving or cells), ch, prev, up)
            if len(bars) > 1 and not (last and ending):            # (two chords in a bar: the second half has its own notes)
                half, second = s["bar"] / 2, self.tones(bars[1])
                b = [(t, d, min(second, key=lambda q: abs(q - p)) if t * s["unit"] >= half and (t in self.strong or d >= 4) else p) for t, d, p in b]
            prev = b[-1][2]
            out.append(b)
        return out, made, prev


def voicing(ch, low=55):                      # (kChordReeds in ReedInstruments.h: written where it sounds)
    """A chord for the left hand: three notes within an octave (a seventh chord leaves out its fifth)."""
    pcs = ch[1]
    three = [pcs[0], pcs[1], pcs[2]] if len(pcs) == 3 else [pcs[0], pcs[1], pcs[3]]
    return sorted(low + (HOME + p - low) % 12 for p in three)


def bass_note(ch, what, after):
    root = 33 + (HOME + ch[0] - 33) % 12
    root -= 12 if root > 41 else 0
    if what == "R": return root
    if what == "F":
        five = root + ((ch[1][2] - ch[0]) % 12)
        return five - 12 if five > 41 else five
    if what == "T":
        three = root + ((ch[1][1] - ch[0]) % 12)
        return three - 12 if three > 43 else three
    if what == "O": return root + 12 if root + 12 <= 43 else root
    goal = bass_note(after, "R", after)
    if what == "L": return goal - 1 if goal > 30 else goal + 1
    if what == "U": return goal + 2 if goal < 41 else goal - 2
    raise ValueError(what)


def left_hand(pattern, bars, unit, bar):
    """[(tick, length, note, loudness, color, how)] of the chords and of the basses. A pattern is a list of words: place, what, length, in
    units; two patterns take turns. What: R root, F fifth, T third, O octave, L and U lead to the next root, c a short chord, C a held one, 1 2 3 4
    its notes one by one."""
    chords, basses = [], []
    flat = [(i, b) for i, b in enumerate(bars)]
    for i, now in flat:
        words = pattern[i % len(pattern)].split()
        for w in words:
            m = re.match(r"^([\d.]+)(n[1-4]|[A-Za-z])([\d.]+)(>?)$", w)
            t, what, d, loud = float(m[1]) * unit, m[2], float(m[3]) * unit, .1 if m[4] else 0
            half = 1 if len(now) > 1 and t >= bar / 2 else 0
            ch = now[half]
            later = now[1] if len(now) > 1 and not half else bars[(i + 1) % len(bars)][0]
            at, d = round(i * bar + t), max(2, round(d))
            if what == "c":
                chords += [(at, d, n, .64 + loud, LEFT, ".") for n in voicing(ch)]
            elif what == "C":
                chords += [(at, d, n, .58 + loud, LEFT, "") for n in voicing(ch)]
            elif what[0] == "n":
                v = voicing(ch) + [voicing(ch)[0] + 12]
                chords.append((at, d, v[int(what[1]) - 1], .64 + loud, LEFT, ""))
            else:
                basses.append((at, d, 43 + (bass_note(ch, what, later) - 43) % 12, .74 + loud, LEFT | BASS, "." if d <= 6 else ""))
    return chords, basses


def dressed(style, bars, rng, unit, bar):
    """The bars of melody as a player's notes: ornaments, slurs, short ones and accents."""
    out, flat = [], [(round(i * bar + t * unit), round(d * unit), n, t) for i, b in enumerate(bars) for t, d, n in b]
    ways = style.get("ways", {})
    slurs, short = style.get("slurs", .4), style.get("short", .4)
    end, colors = len(bars) * bar, []
    for at, d, n, t in flat:
        color = 1
        for c, chance in ways.items():
            fits = d >= 9 if c in (TRILL, SHAKE, WAH, FALL, ROUGH) else d >= 4 and t in style["strong"]
            if color == 1 and fits and rng.random() < chance:
                color = c
        colors.append(color)
    for i, (at, d, n, t) in enumerate(flat):
        after = flat[i + 1] if i + 1 < len(flat) else None
        joins = after is not None and after[0] == at + d
        step = joins and 0 < abs(after[2] - n) <= 4
        color, how, beat = colors[i], "", t in style["strong"]
        if step and rng.random() < slurs and color == 1 and colors[i + 1] == 1:      # (a slur stays within a color)
            how += "~"
        elif d <= 6 and rng.random() < short:
            how += "."
        elif joins and d > 6 and rng.random() < .25:
            how += "'"
        if t in style.get("accents", ()) and rng.random() < .6:
            how += ">"
        length = d + 1 if "~" in how else max(2, min(d - 1, round(d * .6))) if "." in how else max(2, d - 3) if "'" in how else d - 1 if d >= 3 else d
        vel = .74 + (.08 if ">" in how else 0) + (.03 if beat else -.02)
        out.append((at, min(length, end - at), n, vel, color | LEADS, how))
    return out


def seconds_voice(style, bars, chords, rng, unit, bar, writer, which):
    """A second voice under the melody, a third or a sixth away, in the bars `which`."""
    out = []
    for i, b in enumerate(bars):
        if i not in which:
            continue
        for t, d, n in b:
            ch = chords[i][1 if len(chords[i]) > 1 and t * unit >= bar / 2 else 0]
            steps, tones = ladder(writer.scale, ch[1], writer.walk), [p for p in range(50, 90) if (p - HOME) % 12 in ch[1]]
            under = [p for p in (tones if t in writer.strong or d >= 4 else steps) if 3 <= n - p <= 9]
            if under:
                out.append((round(i * bar + t * unit), max(2, round(d * unit) - 1), max(under), .62, 2, "" if d * unit > 4 else "."))
    return out


def parsed(text):
    return [[chord(w) for w in b.split(",")] for b in text.split()]


FORMS = {   # which phrase each part of the tune is: (motifs of, middle above the first, ending, chords)
    "AABA": (("A", 0, "half", "a"), ("A", 0, "full", "e"), ("B", 4, "half", "b"), ("A", 0, "full", "e")),
    "ABAC": (("A", 0, "half", "a"), ("B", 3, "half", "b"), ("A", 0, "half", "a"), ("C", 1, "full", "e")),
    "AB": (("A", 0, "half", "a"), ("B", 2, "full", "e")),
    "AA": (("A", 0, "half", "a"), ("A", 1, "full", "e")),
    "ABB": (("A", 0, "half", "a"), ("B", 3, "half", "b"), ("B", 1, "full", "e")),
    "A": (("A", 0, None, "a"),),
    "AAB": (("A", 0, "half", "a"), ("A", 0, "half", "b"), ("C", 0, "full", "e")),
}


def write(style, name, number, rng, mood):
    scale, book = rng.choice([q for q in style["books"] if mood in q.get("moods", MOODS)] or style["books"]), None
    scale, book = scale["scale"], scale
    w = Writer(style, rng, scale, book.get("walk"))
    form = rng.choice(style["forms"])
    prev, motifs, bars, chords, words = rng.choice([69, 72, 74, 76]), {}, [], [], []
    middle = style.get("middle", 73) + rng.choice((-2, 0, 0, 1))
    texts = {k: rng.choice(book[k]) for k in "aeb" if k in book}
    texts["b"] = texts.get("b", texts["a"])
    kept = {}
    for letter, up, ending, which in FORMS[form]:
        text = texts[which] if which in texts else texts["a"]
        now = parsed(text)
        if letter in kept and len(kept[letter][0]) == len(now):      # the part comes back: the same bars, another ending
            old, old_chords = kept[letter]
            phrase = [b if c == o else w.again(b, c[0], prev, middle + up) for b, c, o in zip(old, now, old_chords)]
            new, _, prev = w.phrase([now[-1]], middle + up, ending, phrase[-2][-1][2] if len(phrase) > 1 else prev, plan="z")
            phrase = phrase[:-1] + new if ending else phrase
        else:
            phrase, made, prev = w.phrase(now, middle + up, ending, prev)
            kept[letter] = (phrase, now)
        bars += phrase
        chords += now
        words += text.split()
    unit, bar = style["unit"], style["bar"]
    total = len(bars) * bar
    lead = dressed(style, bars, rng, unit, bar)
    rows = [lead]
    second = style.get("second", 0)
    if rng.random() < second:
        n = len(bars)
        which = set(range(n)) if rng.random() < .35 else set(range(n // 2, n * 3 // 4)) if n >= 8 else set(range(n // 2, n))
        rows.append(seconds_voice(style, bars, chords, rng, unit, bar, w, which))
    left = rng.choice(style["left"])
    rows += list(left_hand([p.strip() for p in left.split("|")], chords, unit, bar))
    repeat = 1
    while total * repeat % BAR:
        repeat += 1
    if repeat > 1:
        rows = [[(t + k * total, *more) for k in range(repeat) for t, *more in r] for r in rows]
        total *= repeat
    rows = [[n for n in sorted(r) if n[0] < total] for r in rows]
    bpm = rng.randrange(style["bpm"][0], style["bpm"][1] + 1, 2)
    notes = played(name, "Players", bpm, total // BAR, rows, struck=style.get("struck", (LEFT,)), life=style.get("life", 1.0), build=.06, breath=style.get("breath", 0),
                   apart=style.get("apart", .007), balance={LEFT: style.get("under", -.1)}, soft={0: (5, 4), 1: (5, 4), LEFT: (2, 2)}, slides=True)
    return dict(name=name, genre=style["genre"], mood=mood, role="Players", bpm=bpm, meter=bar // 6, scale=scale, bars=total // BAR, swing=style.get("swing", 0),
                chords=" ".join(words[:4]).replace(",", " - "), notes=sorted((t, min(l, total - t), n - HOME, round(127 * v), c, touch) for t, l, n, v, c, touch in notes))


MOODS = ["Beautiful", "Dark", "Transcendent", "Groovy", "Melancholic"]
import tunes_licks                              # noqa: E402  (whole bars written by hand)
from tunes_styles import STYLES                # noqa: E402  (they use the names above)


def tunes(taken=()):
    out, names, seen = [], set(taken), set()
    for style in STYLES:
        rng = random.Random("tunebook " + style["genre"])
        firsts, seconds = style["names"]
        pairs = [f"{a} {b}" for a in firsts for b in seconds]
        rng.shuffle(pairs)
        used_a, used_b = {}, {}
        for number in range(style.get("count", 25)):
            pairs.sort(key=lambda p: 0)
            name = min((p for p in pairs if p not in names), key=lambda p: used_a.get(p.split(" ")[0], 0) + used_b.get(p.split(" ")[-1], 0))
            used_a[name.split(" ")[0]] = used_a.get(name.split(" ")[0], 0) + 1
            used_b[name.split(" ")[-1]] = used_b.get(name.split(" ")[-1], 0) + 1
            names.add(name)
            made = lambda *a: tunes_licks.write(*a, sys.modules[__name__]) if "licks" in style else write(*a)
            tune = made(style, name, number, random.Random(f"tune {style['genre']} {number}"), style["moods"][number % len(style["moods"])])
            key = tuple(n[:3] for n in tune["notes"])
            assert key not in seen, name
            seen.add(key)
            out.append(tune)
    return out
