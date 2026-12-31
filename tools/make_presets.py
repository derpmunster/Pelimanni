#!/usr/bin/env python3
"""Writes the factory bank, Presets/Factory.jbank.

    python3 tools/make_presets.py            writes it and levels every preset (needs g++; about a minute)
    python3 tools/make_presets.py --last 30  the same, but only the last thirty move
    python3 tools/make_presets.py --keep     writes it with the trims of the last time (tools/preset_trims.json)

A preset is one line: its name, what it changes against the sound it is made from, and what it is for. Only what differs from a
parameter's default is written. New presets go at the end of their group; names never change once they have been released."""
import json, pathlib, re, subprocess, sys
from xml.sax.saxutils import quoteattr
ROOT = pathlib.Path(__file__).resolve().parent.parent
TRIMS = ROOT / "tools/preset_trims.json"

# ---- Words for numbers (the order of the lists in the engine) ------------------------------------------------------------------
WHO = {n: i for i, n in enumerate("piano musette bandoneon bayan harp chromatic transistor jazz diatonic concertina garmon tremolo bassharp chordharp melodica tube synth digital".split())}
OTHER = {n: i + 1 for n, i in WHO.items()}
FRILL = {n: i for i, n in enumerate("none feel grace trill shake bend fall wah rough".split())}
LANE = {n: i for i, n in enumerate("auto plain soft staccato accented marcato legato shake bend fall trill grace wah rough left".split())}
SRC = {n: i for i, n in enumerate("none lfo1 lfo2 modenv velocity pressure slide wheel key random filterenv ampenv breath".split())}
DST = {n: i for i, n in enumerate("none cutoff resonance pitch pan volume drift morph grainpos grains ensemble synth reeds hands bellows".split())}

def mods(*rows):
    out = {}
    for i, (a, b, c) in enumerate(rows, 1): out |= {f"mod{i}Src": SRC[a], f"mod{i}Dst": DST[b], f"mod{i}Amt": c}
    return out
def room(mix=.14, size=.5, decay=1.6, damp=.45): return dict(fxRvOn=1, fxRvMix=mix, fxRvSize=size, fxRvDecay=decay, fxRvDamp=damp)
def echo(mix=.16, time=3, feed=.35): return dict(fxDlOn=1, fxDlMix=mix, fxDlTime=time, fxDlFeed=feed, fxDlTone=.5)
def chorus(mix=.35, kind=0, rate=.5): return dict(fxChOn=1, fxChMix=mix, fxChType=kind, fxChRate=rate)
def phaser(mix=.35, rate=.15, depth=.6): return dict(fxPhOn=1, fxPhMix=mix, fxPhRate=rate, fxPhDepth=depth)
def dirt(mix=.3, kind=3, drive=.35): return dict(fxDistOn=1, fxDistMix=mix, fxDistType=kind, fxDistDrive=drive, fxDistTone=.7)
def gate(steps, div=2, length=.7, depth=1.0, release=60):
    out = dict(gateOn=1, gateDiv=div, gateSteps=len(steps), gateLength=length, gateDepth=depth, gateRelease=release)
    return out | {f"gateStep{i+1}": (0 if c == "." else int(c) / 9) for i, c in enumerate(steps)}
def env(a, d, s, r): return dict(ampAttack=a, ampDecay=d, ampSustain=s, ampRelease=r)
def fenv(amt, a, d, s, r=.6): return dict(filterEnvAmt=amt, fAttack=a, fDecay=d, fSustain=s, fRelease=r)

ROOM, HALL, CHURCH, CLUB, STUDIO = room(.15, .5, 1.7), room(.22, .75, 2.6), room(.3, .92, 4.4, .5), room(.1, .35, 1.0, .5), room(.07, .3, .8)
# Reeds alone: no synth, no effects, only the instrument and the room it stands in.
ALONE = dict(reedOn=1, synthLevel=0, filterEnvAmt=0, granMix=0, ensMix=0, saturation=0, ampAttack=.02, ampRelease=.3,
             fxRvOn=1, fxRvMix=.12, fxRvSize=.34, fxRvDecay=.9, fxRvDamp=.5)
# Reeds and synth on one bellows.
BLEND = dict(reedOn=1, reedClicks=.12, granMix=0, ensMix=.4, saturation=1, hybBreath=.7)
SYNTH = dict(reedOn=0, granMix=0, saturation=1)

BANK = []
def add(category, genre, character, base, rows):
    for name, change, about in rows:
        assert 'reedWho' not in base | change or 'reedRegister' in base | change, name + ': which register?'       # (the default is the piano accordion's)
        BANK.append(dict(name=name, category=category, genre=genre, character=character, about=about, values=base | change))
FIRST = dict(piano=8, bayan=6, digital=8)          # the register an instrument starts with, as in ReedInstruments.h (1 where nothing stands here)
def reeds(who, **k): return ALONE | dict(reedWho=WHO[who], reedRegister=FIRST.get(who, 1)) | k

exec((ROOT / "tools/preset_list.py").read_text())
exec((ROOT / "tools/preset_rows.py").read_text())

# ---- Writing -------------------------------------------------------------------------------------------------------------------
TARGET = -19.0                   # dB, the loudest 0.2 s of a chord (tools/preset_stats.cpp)
# (their phrases go up to the loudest a player can: room for that, dB)
ROOM = {}

def write(trims, some=None, to=ROOT / "Presets/Factory.jbank"):
    out = ['<?xml version="1.0" encoding="UTF-8"?>', '<!-- Pelimanni factory presets. Freeware - free to use, free to share. Written by tools/make_presets.py. -->', '<PelimanniBank name="Factory" version="1">']
    for p in some or BANK:
        v = p["values"] | dict(outputGain=round(max(-24.0, min(6.0, p["values"].get("outputGain", 0) + trims.get(p["name"], 0))), 2))
        out.append(f'  <PelimanniPreset name={quoteattr(p["name"])} category={quoteattr(p["category"])} genre={quoteattr(p["genre"])} character={quoteattr(p["character"])} version="1"\n                   description={quoteattr(p["about"])}>')
        out += [f'    <Param id="{k}" value="{round(float(x), 5):g}"/>' for k, x in v.items()] + ["  </PelimanniPreset>"]
    to.write_text("\n".join(out + ["</PelimanniBank>", ""]))

def checked():
    """Every name must be a parameter, and every value within its range."""
    import re
    fx = {m[1]: (float(m[2]), float(m[3])) for m in re.finditer(r'\{ *"(fx\w+)", *"[^"]*", *"[^"]*", *FxKind::\w+, *(-?[\d.]+)f?, *(-?[\d.]+)f?', (ROOT / "Source/DSP/FxParams.h").read_text())}
    code = (ROOT / "Source/Plugin/Parameters.cpp").read_text(); header = (ROOT / "Source/Plugin/Parameters.h").read_text()
    names = set(re.findall(r'"(\w+)"', header + code + (ROOT / "Source/DSP/FxParams.h").read_text()))
    ranges = {m[1]: (float(m[2]), float(m[3])) for m in re.finditer(r'addFloat \((\w+), +"[^"]*", +(?:Range|skewed|logRange) \((-?[\d.]+)f?, *(-?[\d.]+)f?', code)} | fx
    wrong = []
    for p in BANK:
        for k, x in p["values"].items():
            if not (k in names or re.sub(r"\d+", "", k) in ("modSrc", "modDst", "modAmt", "gateStep", "reedLane") or re.fullmatch(r"lfo[12](Rate|Div|Sync|Shape)", k) or k[:-1] in ("ampCurve", "fCurve", "modCurve")): wrong.append(f"{p['name']}: no parameter {k}")
            lo, hi = ranges.get(k, (-1e9, 1e9))
            if not lo <= x <= hi: wrong.append(f"{p['name']}: {k} = {x} is outside {lo} to {hi}")
    assert not wrong, "\n".join(wrong)
    print(len(ranges), "ranges checked")

built = []
def measured(bank=ROOT / "Presets/Factory.jbank"):
    if not built: subprocess.run(["g++", "-std=c++20", "-O2", str(ROOT / "tools/preset_stats.cpp"), "-o", "/tmp/preset_stats", "-lpthread"], check=True); built.append(1)              # (once a run)
    subprocess.run(["/tmp/preset_stats", str(bank), "/tmp/stats.csv"], check=True)
    rows = [l.split("\t") for l in open("/tmp/stats.csv").read().splitlines()][1:]
    return {r[0]: dict(peak=float(r[1]), loud=float(r[2]), low=float(r[3]), bright=float(r[4]), attack=float(r[5]), ok=r[7] == "1") for r in rows}

if __name__ == "__main__":
    names = [p["name"] for p in BANK]; twice = {n for n in names if names.count(n) > 1}
    assert not twice, f"two presets with one name: {twice}"
    checked()
    trims = json.loads(TRIMS.read_text()) if TRIMS.exists() else {}
    before = dict(trims)
    if any(q.startswith("-") and q not in ("--last", "--only", "--keep") for q in sys.argv[1:]): sys.exit("--last N, --only \"One; Another\" or --keep (without any of them the whole bank is leveled again)")
    last = int(sys.argv[sys.argv.index("--last") + 1]) if "--last" in sys.argv else 0
    if last:                     # levels only the newest ones: whatever is out already keeps its level
        new = names[-last:]; only = sys.argv[sys.argv.index("--only") + 1].split("; ") if "--only" in sys.argv else new      # (--only "One; Another": the rest of them keep theirs)
        assert set(only) <= set(new), "not among the last ones"
        new = only
        for turn in range(4):
            write(trims, [p for p in BANK if p["name"] in new], pathlib.Path("/tmp/new.jbank")); got = measured(pathlib.Path("/tmp/new.jbank"))
            for n in new: trims[n] = round(max(-24.0, min(6.0, trims.get(n, 0) + min(TARGET - got[n]["loud"], -1.0 - got[n]["peak"]))), 2)
        TRIMS.write_text(json.dumps({n: trims[n] for n in names}, indent=0) + "\n")
        for n in new: print(f"{n:28s}", got[n], trims[n])
    elif "--keep" not in sys.argv:
        for turn in range(2 if len(trims) == len(BANK) else 4):
            write(trims); got = measured()
            for n, s in got.items():
                want = TARGET + ROOM.get(n, 0) - s["loud"]; want = min(want, -2.0 - s["peak"])          # (and nothing runs into the limiter)
                trims[n] = round(max(-24.0, min(6.0, trims.get(n, 0) + (1.0 if turn == 0 else .8) * want)), 2)
        write(trims)
        # (a level that is right within half a decibel stays as it was: what was approved does not move)
        trims = {n: before[n] if abs(before.get(n, 99) - trims[n]) < .5 else trims[n] for n in names}; TRIMS.write_text(json.dumps(trims, indent=0) + "\n")
    write(trims)
    kinds = {}
    for p in BANK: kinds[p["category"]] = kinds.get(p["category"], 0) + 1
    print(len(BANK), "presets:", kinds)
