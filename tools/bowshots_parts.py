"""
The Bowshots phrases for players (role Players): written by hand, in parts, each for one of the factory sounds.
tools/make_bowshots.py puts them at the end of the library. They are stored by number: add new ones at the END of PHRASES only.

How a part is written (`part`)
  c4/1.5   a note and its beats; [c4 e4 g4]/2 a chord; r/1 a rest. A bar line | is checked against the count.
  ~        slurred into the next note (a tick of overlap: one breath, no tongue)
  .        short    > accented    < lighter    ' room to breathe after it    :5 in note color 5 from here on
Every other note is held for its length less the time a tongue needs.

Colors are the ways of playing the note colors have when the plugin opens (WindBand.h): 1 and 16 read by themselves, 2 tongued,
3 soft, 4 staccato, 5 accented, 6 legato tongue, 7 slurred, 8 double tongue, 9 scoop, 10 fall, 11 doit, 12 shake, 13 trill,
14 flutter, 15 growl. A color is one player (or one desk) while notes overlap, so every part that slurs has a color of its own:
the first part 1, the others 16, 7 and 6.

How a phrase is played (`played`): what is written here is a page, and struck exactly so it is a file read out. So every note
gets a loudness from the phrase, the bar and its neighbors, a start a few milliseconds off the grid, and if it is held, a swell:
it begins under its level, rises and gives way again. phrase() takes what a phrase wants of its own:
  struck   the colors that are short: no swell, and a groove over the eighths instead (groove=)
  soft     by how many dB a held note begins under itself, and ends (a pair, or one for every color)
  build    how much louder the end is than the beginning (1 = from nothing to everything)
  breath   how many beats the end of every four bars takes its time   apart   how far the parts are off each other, in seconds
  level    louder or softer throughout (a number, or one for every color)   lengths   how much shorter a free note may be, 0..1
  ramps    runs that grow or fade: (color, from beat, to beat, loudness there, loudness here)
  slides   False: players who ornament by themselves leave these notes plain
  double   the same music, heard as it was, on a grid of twice the tempo with every note twice as long
  loud     the way from soft to loud, by hand: [(beat, loudness 0..1)], 0 as soft as is still a tone, straight lines between. It takes the place of the shapes above:
           a note is as loud as the loudest place it passes, and begins and ends where the line is (organ=True: the swell pedal).
           {color: line, 0: line}: some parts go a way of their own, 0 is for the rest
  balance  louder or softer by color, whatever else shapes the loudness: so that the tune is heard over the rest
  seats    where each part sits, -100..100, in the order they are written
  laid     behind the beat or before it, by color, in seconds: (notes on the beat, notes between). A soloist in swing is late on the beat and
           together with the band between
  tight    for fast music, by color, in seconds: how much before the beat its notes are blown, so that the sound lands on it (a tuba takes 30 ms to
           speak, and at 174 BPM a sixteenth is 86). No two starts apart but by a millisecond or two, and the notes of a run are short and clear

Loudness is what the reader of the notes goes by: .78 is a plain key. The bar and the phrase give it a shape: the first
beat weighs a little more, a phrase of four bars grows to a place past its middle, a line is louder where it is higher.
"""
import math
import random
import re

TPB, BAR = 12, 48
ROOT = {"c": 48, "c#": 49, "d": 50, "eb": 51, "e": 40, "f": 41, "f#": 42, "g": 43, "ab": 44, "a": 45, "bb": 46, "b": 47}     # bowRootNote
PCS = {"c": 0, "d": 2, "e": 4, "f": 5, "g": 7, "a": 9, "b": 11}
LEADS, DOUBLED = 32, 64
TOKEN = re.compile(r"^(\[[^\]]+\]|[a-gr][#b]?-?\d?)/(\d*\.?\d+)([~.><']*)(?::(\d+))?([~.><']*)$")


def midi(name):
    m = re.match(r"^([a-g])([#b]?)(\d)$", name)
    if not m:
        raise ValueError(f"no such note: {name}")
    return PCS[m[1]] + {"#": 1, "b": -1, "": 0}[m[2]] + 12 * (int(m[3]) + 1)


def part(text, colour=1, loud=.78, leads=False, octaves=False, arc=.05, times=1):
    """[(tick, length, note, loudness 0..1, colour byte)] and how many ticks the part goes on."""
    notes, at = [], 0
    for _ in range(times):
        now = colour
        for tok in re.findall(r"\[[^\]]+\]\S*|\S+", text.replace("|", " | ")):
            if tok == "|":
                if at % BAR:
                    raise ValueError(f"a bar line at beat {at / TPB} of {text[:60]}")
                continue
            m = TOKEN.match(tok)
            if not m:
                raise ValueError(f"cannot read {tok}")
            what, beats, how, col, more = m.groups()
            how += more
            ticks = round(float(beats) * TPB)
            if abs(ticks - float(beats) * TPB) > .05 * TPB:
                raise ValueError(f"{tok} is not on the grid")
            now = int(col) if col else now
            if what[0] != "r":
                length = (ticks + 1 if "~" in how else max(2, min(5, ticks // 2)) if "." in how else 
                          ticks - 1 if ticks >= 3 else ticks)
                if "'" in how:
                    length = max(2, ticks - 3)
                vel = loud + (.12 if ">" in how else 0) - (.12 if "<" in how else 0)
                vel += .03 if at % BAR == 0 else 0 if at % TPB == 0 else -.02
                for name in what.strip("[]").split():
                    notes.append([at, length, midi(name), vel, now, how])
            at += ticks
    middle = sum(n[2] for n in notes) / len(notes)
    flag = (LEADS if leads else 0) | (DOUBLED if octaves else 0)
    out = []
    for t, length, note, vel, now, how in notes:
        x = (t % (4 * BAR)) / (4 * BAR)
        shape = math.sin(.5 * math.pi * x / .62) if x < .62 else math.cos(.5 * math.pi * (x - .62) / .38)
        vel += arc * (shape - .5) + .04 * max(-1, min(1, (note - middle) / 12))
        out.append((t, length, note, max(.15, min(1, vel)), now | flag, how))
    return out, at


def lead(text, colour=1, loud=.8, **kw):
    return part(text, colour, loud, leads=True, **kw)


def twice(rows):
    """The same music with every note twice as long, for a tempo twice as fast: easier to edit, and more to sit in."""
    if isinstance(rows, list):
        return [twice(r) for r in rows]
    notes, end = rows
    return [(2 * t, 2 * length - 1 if "~" in how else 2 * length, n, v, c, how) for t, length, n, v, c, how in notes], 2 * end


GROOVE = (.05, -.07, .0, -.09, .03, -.07, .01, -.05)


def played(name, role, bpm, bars, rows, struck=(), groove=GROOVE, soft=None, build=0, breath=None, apart=None, seats=(), life=1.0, level=0, lengths=0, ramps=(), slides=True, loud=(), organ=False, balance={}, laid={}, tight={}):
    """[(tick, length, note, loudness, color, (late, tail, arm, pan))] of all parts (see the top)."""
    rng, beat = random.Random(name), 60 / bpm
    more = random.Random(name + " lengths")
    end = bars * BAR
    breath = breath if breath is not None else 0 if struck or bpm > 100 else .1
    apart = apart if apart is not None else .006 if struck else .013
    out = []

    ways = {c: [(b, .3 + .7 * v) for b, v in way] for c, way in (loud if isinstance(loud, dict) else {0: loud}).items()}      # (22 dB from the softest to the loudest: a phone on a table still has the soft end)
    given, peaks = ways[0], {}

    def line(t, way):
        b = t / TPB
        for (b0, l0), (b1, l1) in zip(way, way[1:]):
            if b0 <= b < b1:
                return l0 + (l1 - l0) * (b - b0) / (b1 - b0)
        return way[-1][1]

    def slows(t):
        x = t % (4 * BAR) / (4 * BAR)
        return breath * (max(0, x - .8) / .2) ** 2

    for number, some in enumerate(rows):
        if not some:
            continue
        leads = bool(some[0][4] & LEADS)
        nature = 0 if leads else rng.uniform(-1, 1) * apart
        wander = [rng.uniform(-1, 1) * apart * (.5 if leads else .8) for _ in range(bars * 2 + 2)]
        middle = sum(n[2] for n in some) / len(some)
        starts = sorted({n[0] for n in some})
        moods = {t: rng.uniform(-1, 1) for t in starts}
        late, loud, arms = {}, {}, {}
        for i, t in enumerate(starts):
            here = [n for n in some if n[0] == t]
            how, color, long = here[0][5], here[0][4] & 31, max(n[1] for n in here) / TPB * beat
            off = nature + wander[t // (BAR // 2)] + moods[t] * (.003 if color in struck else .005 if leads else .004)
            if color in laid:
                off += laid[color][0 if t % TPB == 0 else 1]
            if color in tight:
                off = moods[t] * .0015 - tight[color]
            late[t] = off / beat + slows(t)
            # loudness: the way of the phrase, of the bar, and no two alike
            x = t / end
            v = build * (x ** 1.3 - .5) + rng.uniform(-1, 1) * (.035 if long > .4 else .05) * life
            four = (t % (4 * BAR)) / (4 * BAR)
            v += (.1 if leads else .06) * life * ((math.sin(.5 * math.pi * four / .62) if four < .62 else math.cos(.5 * math.pi * (four - .62) / .38)) - .6)
            if color in struck or long < .4:
                v += groove[(t // 6) % len(groove)] * life if ">" not in how else 0
                if t % 6:                                       # (the sixteenth between is the way there)
                    v -= .05 * life
            loud[t] = v
        before, goes_on = None, False
        for i, t in enumerate(starts):
            here = [n for n in some if n[0] == t]
            how, color, long = here[0][5], here[0][4] & 31, max(n[1] for n in here) / TPB * beat
            slurred = "~" in how
            if long < .32 or "." in how or color in struck:
                arm = (0, 0)
            else:
                a, b = soft.get(color, soft.get(0, (6, 4))) if isinstance(soft, dict) else soft or ((5, 4) if leads else (4, 3))
                share = min(1, (long - .2) / .7)
                a, b = a * share * (1 + .2 * moods[t]), b * share * (1 - .2 * moods[t])
                if ">" in how:
                    a = min(a, 1)
                if slurred:
                    b = min(b, 2.4)
                if before is not None:                          # (on the same breath: it goes on from where the last note was)
                    a = before
                arm = (max(0, min(15, round(a))), max(0, min(15, round(b))))
            before = arm[1] if slurred else None
            if given:                                           # (32 dB to a whole step of loudness: the presets of these phrases have Dynamics at .8)
                last = t + max(n[1] for n in here)
                way = ways.get(color, given)
                at0, at1 = line(t, way), line(max(t, last - 1), way)
                peaks[t] = max([at0, at1] + [v for b, v in way if t <= b * TPB < last - .5])
                top = 1 if organ else peaks[t]
                swells = 0 if organ or ">" in how or goes_on else 1.5
                gives = 0 if organ or slurred or long < .5 else 2 if ">" in how else 3
                arm = tuple(max(0, min(15, round(q))) for q in (32 * (top - at0) + swells, 32 * (top - at1) + gives)) if organ or long > .3 else (0, 0)
                goes_on = slurred
            arms[t] = arm
        for t, length, note, vel, color, how in some:
            at, i = late[t], starts.index(t)
            following = late[starts[i + 1]] if i + 1 < len(starts) else 0
            tail = following if "~" in how else min(at, following)
            if t == 0:
                at = max(0, at)
            v = vel + loud[t] + .05 * max(-1, min(1, (note - middle) / 12)) * life
            # (a chord is not struck by one hand)
            v += rng.uniform(-.02, .02)
            v += level.get(color & 31, 0) if isinstance(level, dict) else level
            if given:
                v = peaks[t] + (.05 if ">" in how else 0) - (0 if leads else .05) + .03 * max(-1, min(1, (note - middle) / 12)) + rng.uniform(-.025, .025) * life
                v += .6 * groove[(t // 6) % len(groove)] if color in struck else 0
            for c, since, until, low, high in ramps:
                if c == color & 31 and since * TPB - .5 <= t < until * TPB - .5:
                    v = low + (high - low) * (t / TPB - since) / max(.25, until - since - .25) + .3 * loud[t]
            v += balance.get(color & 31, 0)
            if color & 31 in tight and "~" not in how and length <= 6:      # (room for the tongue, or the notes of a run lie over each other in the room)
                tail = at - (0 if "." in how else .012 / beat)
            if lengths and "~" not in how and length > 3:
                tail -= lengths * more.random() * length / TPB
            step = lambda q: max(-127, min(127, round(200 * q)))
            out.append((t, length, note, max(.12 if given else .2, min(1, v)), color, (step(at), step(tail), arms[t][0] << 4 | arms[t][1], 127 if not slides or color & 31 in tight and length <= 6 and not seats else seats[number] if number < len(seats) else 0)))
    return out


PHRASES = []
# (as they stand in BowshotsLibrary.h)
MOVES = ["Nothing", "Cutoff", "Resonance", "Pan", "Volume", "Breath", "Mute opening", "Tone morph", "Granular mix", "Ensemble mix", "Brightness", "Pressure"]
SHAPES = ["Rise", "Fall", "Swell", "Wave", "Step", "Random"]
TIMES = ["Each note", "1 beat", "1 bar", "2 bars", "4 bars", "Whole phrase"]


def phrase(name, genre, mood, role, sound, bpm, key, scale, chords, *parts, swing=0, auto=(), double=False, **how):
    """auto: what the phrase moves besides its notes, up to four of (target, shape, time, amount -1..1) in the words of MOVES, SHAPES
    and TIMES. Only where a phrase asks for it: most sounds play best as they are.
    how: how it is played (see `played`). sound: the preset it is made for; bpm: the tempo it is tried at (both for the presets and the tests)."""
    rows = []
    for p in parts:
        rows += p if isinstance(p, list) else [p]
    ends = {end for _, end in rows}
    bars = max(ends) // BAR
    if any(bars * BAR % e for e in ends) or max(ends) % BAR:
        raise ValueError(f"{name}: parts of {sorted(e / BAR for e in ends)} bars")
    # (a part that is shorter than the phrase goes round again)
    whole = [[(t + k * end, min(length, bars * BAR - t - k * end), n, v, c, h) for k in range(bars * BAR // end) for t, length, n, v, c, h in some] for some, end in rows]
    notes = played(name, role, bpm, bars, whole, **how)
    if double:
        # (seconds stay what they were, so a beat's part of them is twice as much)
        far = lambda q: max(-127, min(127, 2 * q))
        slurred = {(t, n, c) for some in whole for t, _, n, _, c, h in some if "~" in h}
        notes = [(2 * t, 2 * l - (1 if (t, n, c) in slurred else 0), n, v, c, (far(late), far(tail), arm, pan)) for t, l, n, v, c, (late, tail, arm, pan) in notes]
        bpm, bars = 2 * bpm, 2 * bars
    PHRASES.append(dict(name=name, genre=genre, mood=mood, role=role, sound=sound, bpm=bpm, key=key, scale=scale, bars=bars, swing=swing, auto=list(auto),
                        chords=chords, notes=sorted((t, l, n - ROOT[key], round(127 * v), c, touch) for t, l, n, v, c, touch in notes)))


def players(name, genre, mood, *rest, **kw):
    phrase(name, genre, mood, "Players", *rest, **kw)


# Four written by hand. The tests measure on them; the tunes of the book are made in tools/tunes.py.
players("Forest Chorale", "Classical", "Beautiful", "Concert Bayan", 66, "f", "major", "I IV-V bIII bVI-bVII bV VII-bII bVI-V I",
    lead("a4/2~ c5/2~ | d5/2~ c5/2' | c5/2~ eb5/2~ | f5/2~ eb5/2~ | d#5/2~ b4/2' | e5/2~ c#5/2~ | c#5/2~ c5/2~ | c5/4'", 1, .66),
    part("f4/4~ | f4/2~ e4/2' | ab4/4~ | ab4/2~ g4/2' | f#4/4' | g#4/2~ f#4/2~ | f4/2~ e4/2~ | f4/4'", 16, .6),
    part("c4/4~ | bb3/2~ g3/2' | eb4/2~ c4/2~ | db4/2~ bb3/2' | b3/4~ | b3/2~ a#3/2' | ab3/2~ bb3/2~ | a3/4'", 7, .6),
    part("f3/4 | bb2/2~ c3/2' | ab2/4' | db3/2~ eb3/2' | b2/4' | e3/2~ f#3/2' | db3/2~ c3/2' | f2/4'", 6, .64),
        breath=.2, seats=(20, -20, 45, -45), loud=[(0, 0.4), (4, 0.55), (8, 0.8), (12, 1), (16, 0.85), (20, 0.95), (22, 1), (24, 0.75), (27, 0.9), (28.5, 1), (32, 0.15)])

players("Hold the Chord", "Trance", "Transcendent", "Concert Bayan", 136, "a", "minor", "i VI III VII x2",
    part("[c4 e4 a4]/4~ | [c4 f4 a4]/4~ | [c4 e4 g4]/4~ | [b3 d4 g4]/4 | [e4 a4 c5]/4~ | [f4 a4 c5]/4~ | [e4 g4 c5]/4~ | [d4 g4 b4]/4", 1, .72), part("a2/4~ | f2/4~ | c3/4~ | g2/4 | a2/4~ | f2/4~ | c3/4~ | g2/4", 16, .76), life=.6, auto=[("Cutoff", "Rise", "Whole phrase", .35)], loud=[(0, 0.2), (12, 0.55), (16, 0.35), (20, 0.6), (28, 1), (32, 1)])

players("Long Way Home", "Film", "Melancholic", "Concert Bayan", 72, "a", "minor", "i VI III VII i iv V i",
    lead("e4/2~ a4/2~ | c5/1.5~ b4/.5~ a4/2' | g4/1~ c5/1~ e5/2~ | d5/3' b4/1 | c5/1.5~ d5/.5~ e5/1~ g5/1~ | a5/2~ g5/.5~ f5/.5~ d5/1' | e5/1~ d5/.5~ c5/.5~ b4/1~ g#4/1 | a4/4'", 1, .7),
        breath=.2, loud=[(0, 0.22), (6, 0.45), (8, 0.3), (14, 0.6), (16, 0.45), (20, 1), (22, 1), (24, 0.6), (28, 0.35), (32, 0.14)])

players("Slide Rule", "Blues", "Groovy", "Concert Bayan", 112, "bb", "mixolydian", "I7 IV7 I7 V7",
    lead("bb3/1.5~ d4/.5 f4/1.5~ ab4/.5 | g4/.5 f4/.5 eb4/1~ bb3/1.5' r/.5 | bb3/.5 db4/.25~ d4/.75 f4/.5 bb3/1.5~ ab3/.5 | f3/.5 a3/.5 c4/.5 eb4/.5 bb3/1.5' r/.5", 1, .76), swing=55, life=1.3)
