"""The bulk of the bank: preset_rows_reeds.txt and preset_rows_more.txt, a preset a line. Read by make_presets.py after preset_list.py.

    @ category instrument character       the group the next lines belong to ("blend": reeds and synth, the instrument stands in the line)
    Name | style | settings | about       the style is one of the Tunebook's (STYLES), and the preset opens with a tune of it

Settings are letters with a number behind them (LETTERS), +words that bring an effect (MACROS), an instrument's name (blends only),
and one of  parts:chords  parts:melody  parts:bass  for what it plays of its tune."""
import sys
sys.path.insert(0, str(ROOT / "tools"))
import bowshots_parts, make_bowshots, tunes as _tunes

STYLES = dict(hu="Humppa", je="Jenkka", po="Polka", wa="Waltz", ft="Finnish Tango", at="Argentine Tango", mu="Musette", kl="Klezmer", ba="Balkan", ca="Cajun", no="Norteno", se="Sea Songs",
              bl="Blues", co="Country & Roots", ja="Jazz", ho="House", tr="Trance", db="Drum & Bass", ju="Jungle", lo="Lo-Fi", hi="Hip-Hop", fi="Film", am="Ambient", cl="Classical")
LETTERS = dict(r="reedRegister", lr="reedLeftRegister", sp="reedSplit", be="reedBellows", bi="reedBite", mu="reedMusette", ai="reedAir", cl="reedClicks", dy="reedDynamics", br="reedBright",
               vi="reedVibrato", vd="reedVibDelay", vr="reedVibRate", ha="reedHands", am="reedAmp", tu="reedTuning", hu="reedHuman", en="reedEnds", ro="reedRoom", ch="reedChamber", bd="reedBends",
               way="reedWay", fr="reedFrill", fa="reedFrills", w="synthWave", co="cutoff", re="resonance", de="detune", su="subLevel", se="synSection", fe="filterEnvAmt", fd="fDecay", fs="fSustain",
               A="ampAttack", D="ampDecay", S="ampSustain", R="ampRelease", sl="synthLevel", rl="reedLevel", hb="hybBreath", hs="hybStart", ht="hybStartTime", gm="granMix")
MACROS = dict(room=room(.16, .55, 1.6), hall=room(.24, .8, 2.8), church=room(.32, .93, 4.6, .5), club=room(.09, .35, .9, .5), echo=echo(.16, 3, .35), dub=echo(.3, 3, .58) | dict(fxDlFilter=5, fxDlCut=1100) | room(.14, .6, 2.0),
              chorus=chorus(.32, 1, .45), phaser=phaser(.35, .16, .6), dirt=dirt(.25, 6, .35), grit=dirt(.35, 3, .45), tape=chorus(.45, 0, .7) | dirt(.3, 4, .3) | dict(fxEHiCut=7500, fxELoCut=70),
              dust=dirt(.22, 11, .3) | dict(fxEHiCut=6500, fxELoCut=60), radio=dict(fxELoCut=320, fxEHiCut=3600, fxE1F=1100, fxE1G=4, fxE1Q=.8) | dirt(.3, 7, .2), ens=dict(reedEnsemble=1, ensMix=.6),
              gateA=gate("9.6.9.76", length=.7), gateB=gate("9669669666966966", div=2, length=.55), gateC=gate("9.79.79.", length=.6), gateD=gate("9..6..9.6.9..7..", length=.6), gateE=gate("9.679.67", length=.55),
              wobble=mods(("lfo1", "cutoff", .45)) | dict(lfo1Sync=1, lfo1Div=4))
PARTS = dict(chords=dict(bowMelody=0), melody=dict(bowChords=0, bowBass=0), bass=dict(bowMelody=0, bowChords=0))

def settings(words, blend):
    out, who = {}, None
    for w in words.split():
        if w[0] == "+": out |= MACROS[w[1:]]
        elif w.startswith("parts:"): out |= PARTS[w[6:]]
        elif w == "l1": out |= dict(reedLeft=1, reedSplit=60)
        elif w == "l2": out |= dict(reedLeft=2, reedSplit=60)
        elif w in WHO or w == "module": who = WHO["synth" if w == "module" else w]
        else:
            m = re.fullmatch(r"([a-zA-Z]+?)(-?[\d.]+)", w); assert m, f"what is {w}?"
            key = LETTERS[m[1]]; out[key] = max(.005, float(m[2])) if m[1] == "A" else min(.2, .5 * float(m[2])) if m[1] == "re" else min(.4, .85 * float(m[2])) if m[1] == "gm" else float(m[2]) if "." in m[2] else int(m[2])
    if blend:
        assert who is not None, words
        out["reedWho"] = who
        if out.get("synthWave") in (4, 5): out.setdefault("detune", 4)
        if out.get("granMix"): out |= dict(granPitch=12, granFrom=2)
    return out

for _file in ("preset_rows_reeds.txt", "preset_rows_more.txt"):
    for line in (ROOT / "tools" / _file).read_text().splitlines():
        if not line.strip() or line[0] == "#": continue
        if line[0] == "@":
            head = line[1:].split(); category, who, character = " ".join(head[:-2]), head[-2], head[-1]; continue
        name, style, words, about = (x.strip() for x in line.split("|")); blend = who == "blend"
        values = settings(words, blend)
        if blend and "reedEnds" in values: values["ensMix"] = values.pop("reedEnds")          # (in a blend "en" is the ensemble)
        add(category, STYLES[style], character, BLEND if blend else reeds(who), [(name, values, about)])

# ---- The tune a preset opens with ----------------------------------------------------------------------------------------------
# Each style's tunes are given out in turn, so that hardly two sounds begin with the same one. A sound that plays by itself keeps its phrase.
_older = make_bowshots.FIRST + bowshots_parts.PHRASES
_library = [(q["name"], q["genre"]) for q in _older + _tunes.tunes({q["name"] for q in _older})]          # in the order of their numbers
_turn = {}
for p in BANK:
    v = p["values"]
    if "bowPhrase" in v: continue
    mine = [i for i, (_, genre) in enumerate(_library) if genre == p["genre"] and i > 7]; assert mine, p["genre"]
    n = _turn.get(p["genre"], 0); _turn[p["genre"]] = n + 1; v["bowPhrase"] = mine[n % len(mine)]
    if not any(k in v for k in ("bowMelody", "bowChords", "bowBass")) and p["category"] == "Harmonicas":
        w = v["reedWho"]; v |= PARTS["bass"] if w == WHO["bassharp"] else PARTS["chords"] if w == WHO["chordharp"] else PARTS["melody"]
