/*
  ==============================================================================
    Pelimanni - Parameters.cpp
  ==============================================================================
*/
#include "Parameters.h"

namespace pelimanni
{

namespace
{
    using Range = juce::NormalisableRange<float>;
    using Attr  = juce::AudioParameterFloatAttributes;

    Range skewed (float lo, float hi, float centre, float step = 0.0f)
    {
        Range r (lo, hi, step);
        r.setSkewForCentre (centre);
        return r;
    }

    // Values can be typed (click a knob's read-out, double-click a number field). What is typed
    // may have a unit or not, and a comma for the decimal point. "nan" and "inf" are numbers to
    // the one that reads the text: here they are words like any other, and count as nothing.
    float typedNumber (const juce::String& text)
    {
        const float v = text.replaceCharacter (',', '.').trimStart().getFloatValue();
        return std::isfinite (v) ? v : 0.0f;
    }

    Attr withLabel (const juce::String& label, int decimals = 2)
    {
        return Attr().withLabel (label)
                     .withStringFromValueFunction ([decimals, label] (float v, int)
                     {
                         return label.isEmpty() ? juce::String (v, decimals) : juce::String (v, decimals) + " " + label;
                     })
                     .withValueFromStringFunction ([] (const juce::String& t) { return typedNumber (t); });
    }

    Attr seconds()
    {
        return Attr().withLabel ("s").withStringFromValueFunction ([] (float v, int)
        {
            return v < 1.0f ? juce::String (juce::roundToInt (v * 1000.0f)) + " ms"
                            : juce::String (v, 2) + " s";
        })
        .withValueFromStringFunction ([] (const juce::String& t)
        {
            const float v = typedNumber (t);
            const auto lower = t.toLowerCase();
            if (lower.contains ("ms")) return v * 0.001f;
            if (lower.containsChar ('s')) return v;
            return v > 30.0f ? v * 0.001f : v;      // a bare number: 250 means ms, 2.5 means seconds
        });
    }

    Attr hertz()
    {
        return Attr().withLabel ("Hz").withStringFromValueFunction ([] (float v, int)
        {
            return v < 10.0f   ? juce::String (v, 2) + " Hz"
                 : v < 100.0f  ? juce::String (v, 1) + " Hz"
                 : v < 1000.0f ? juce::String (juce::roundToInt (v)) + " Hz"
                               : juce::String (v / 1000.0f, 2) + " kHz";
        })
        .withValueFromStringFunction ([] (const juce::String& t)
        {
            return typedNumber (t) * (t.toLowerCase().containsChar ('k') ? 1000.0f : 1.0f);
        });
    }

    Attr percent()
    {
        return Attr().withLabel ("%").withStringFromValueFunction ([] (float v, int)
        {
            return juce::String (juce::roundToInt (v * 100.0f)) + " %";
        })
        .withValueFromStringFunction ([] (const juce::String& t) { return typedNumber (t) * 0.01f; });
    }

    /** A percentage with a word after it for where on the knob it is ("55 %  Violas"). */
    Attr named (std::vector<std::pair<float, juce::String>> upTo)
    {
        return Attr().withLabel ("%").withStringFromValueFunction ([upTo] (float v, int)
        {
            juce::String name;
            for (auto& [limit, n] : upTo) { name = n; if (v <= limit) break; }
            return juce::String (juce::roundToInt (v * 100.0f)) + " %  " + name;
        })
        .withValueFromStringFunction ([] (const juce::String& t) { return typedNumber (t) * 0.01f; });
    }

    /** Exponential range (TapparSAW's "Log" kind): value = lo * (hi / lo) ^ normalised. */
    Range logRange (float lo, float hi)
    {
        return Range (lo, hi,
                      [] (float a, float b, float n) { return a * std::pow (b / a, n); },
                      [] (float a, float b, float v) { return std::log (v / a) / std::log (b / a); },
                      [] (float a, float b, float v) { return juce::jlimit (a, b, v); });
    }

    Attr fxAttr (const dsp::fx::FxParamInfo& info)
    {
        const juce::String unit (info.unit);
        if (unit == "%")  return info.kind == dsp::fx::FxKind::bipolar
                                   ? Attr().withLabel ("%").withStringFromValueFunction ([] (float v, int) { return std::abs (v) < 0.005f ? juce::String ("C") : (v < 0 ? "L " : "R ") + juce::String (juce::roundToInt (std::abs (v) * 100.0f)); })
                                           .withValueFromStringFunction ([] (const juce::String& t)
                                           {
                                               const auto u = t.trim().toUpperCase();
                                               if (u.startsWithChar ('C')) return 0.0f;
                                               const float v = std::abs (typedNumber (u.trimCharactersAtStart ("LR "))) * 0.01f;
                                               return u.startsWithChar ('L') || u.startsWithChar ('-') ? -v : v;
                                           })
                                   : percent();
        if (unit == "Hz") return hertz();
        if (unit == "ms") return Attr().withLabel ("ms").withStringFromValueFunction ([] (float v, int) { return v < 10.0f ? juce::String (v, 1) + " ms" : v < 1000.0f ? juce::String (juce::roundToInt (v)) + " ms" : juce::String (v / 1000.0f, 2) + " s"; })
                                 .withValueFromStringFunction ([] (const juce::String& t) { const auto l = t.toLowerCase(); return typedNumber (t) * (l.containsChar ('s') && ! l.contains ("ms") ? 1000.0f : 1.0f); });
        if (unit == "s")  return Attr().withLabel ("s").withStringFromValueFunction ([] (float v, int) { return juce::String (v, v < 10.0f ? 2 : 1) + " s"; })
                                 .withValueFromStringFunction ([] (const juce::String& t) { return typedNumber (t) * (t.toLowerCase().contains ("ms") ? 0.001f : 1.0f); });
        if (unit == ":1") return Attr().withLabel (":1").withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + ":1"; })
                                 .withValueFromStringFunction ([] (const juce::String& t) { return typedNumber (t); });
        if (unit == "dB") return withLabel ("dB", 1);
        return withLabel ("", 2);
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    // Every list has places left for more, "-": a host keeps a choice as a share of the whole list, so its length is for good
    const auto withRoom = [] (juce::StringArray names, int places)
    {
        jassert (names.size() < places);
        while (names.size() < places) names.add ("-");
        return names;
    };

    using namespace ParamIDs;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    auto addFloat = [&p] (const juce::String& id, const juce::String& name, Range range, float def, Attr attr)
    {
        p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, range, def, std::move (attr)));
    };

    // ---- Engine A: oscillators ----------------------------------------------------
    addFloat (sawLevel, "Saw Level",   Range (0.0f, 1.0f),  1.0f,  percent());
    { juce::StringArray waves; for (int i = 0; i < 12; ++i) waves.add (i < (int) dsp::SynthWave::count ? dsp::kSynthWaveNames[i] : "-");
      p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { synthWave, 1 }, "Synth Wave", waves, 0)); }
    addFloat (subLevel, "Sub Level",   Range (0.0f, 1.0f),  0.3f,  percent());
    addFloat (detune,   "Detune",      Range (0.0f, 12.0f), 6.0f,  withLabel ("cents", 1));
    addFloat (drift,    "Drift",       Range (0.0f, 1.0f),  0.5f,  percent());

    // ---- Engine A: filter ---------------------------------------------------------
    addFloat (cutoff,       "Cutoff",       skewed (40.0f, 18000.0f, 1500.0f), 3500.0f, hertz());
    addFloat (resonance,    "Resonance",    Range (0.0f, 0.2f),  0.08f, withLabel ("", 3));
    addFloat (keyTrack,     "Key Track",    Range (0.0f, 1.0f),  0.4f,  percent());
    addFloat (filterEnvAmt, "Filter Env",   Range (0.0f, 5.0f),  1.0f,  withLabel ("oct", 2));
    addFloat (fAttack,      "Filter Attack",  skewed (0.005f, 5.0f, 0.4f), 0.3f, seconds());
    addFloat (fDecay,       "Filter Decay",   skewed (0.01f,  5.0f, 0.6f), 0.8f, seconds());
    addFloat (fSustain,     "Filter Sustain", Range (0.0f, 1.0f), 0.5f, percent());
    addFloat (fRelease,     "Filter Release", skewed (0.05f,  8.0f, 1.2f), 1.2f, seconds());

    // ---- Engine A: amp ------------------------------------------------------------
    // The brief asks for attack 80-800 ms and release 0.4-2 s on string patches;
    // the knob ranges are wider so pads (4 s release) and plucks also work.
    addFloat (ampAttack,  "Attack",   skewed (0.005f, 5.0f, 0.4f), 0.25f, seconds());
    addFloat (ampDecay,   "Decay",    skewed (0.01f,  5.0f, 0.6f), 0.3f,  seconds());
    addFloat (ampSustain, "Sustain",  Range (0.0f, 1.0f), 0.8f, percent());
    addFloat (ampRelease, "Release",  skewed (0.05f,  8.0f, 1.2f), 1.0f,  seconds());
    addFloat (velSens,    "Velocity", Range (0.0f, 1.0f), 0.4f, percent());

    // ---- Engine B: BBD ensemble ---------------------------------------------------
    addFloat (ensMix,   "Ensemble Mix",   Range (0.0f, 1.0f), 0.5f, percent());
    addFloat (ensRate,  "Ensemble Rate",  skewed (0.05f, 1.2f, 0.4f), 0.4f, withLabel ("Hz", 2));
    addFloat (ensDepth, "Ensemble Depth", Range (1.0f, 4.0f), 2.5f, withLabel ("ms", 2));

    // ---- Per-note expression ------------------------------------------------------
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { mpeEnabled, 1 }, "MPE", true));
    p.push_back (std::make_unique<juce::AudioParameterInt>  (juce::ParameterID { bendRange, 1 },  "Per-Note Bend Range", 1, 48, 48,
                                                             juce::AudioParameterIntAttributes().withLabel ("st")));
    p.push_back (std::make_unique<juce::AudioParameterInt>  (juce::ParameterID { masterBend, 1 }, "Master Bend Range", 0, 24, 2,
                                                             juce::AudioParameterIntAttributes().withLabel ("st")));
    addFloat (atCutoff,     "AT > Cutoff",    Range (0.0f, 4.0f),  1.5f,  withLabel ("oct", 2));
    addFloat (atVibrato,    "AT > Vibrato",   Range (0.0f, 50.0f), 15.0f, withLabel ("cents", 1));
    addFloat (timbreCutoff, "Slide > Cutoff", Range (0.0f, 3.0f),  1.0f,  withLabel ("oct", 2));
    addFloat (vibratoRate,  "Vibrato Rate",   Range (3.0f, 8.0f),  5.0f,  withLabel ("Hz", 2));

    // ---- Engine C: granular pad send ----------------------------------------------
    addFloat (granMix,     "Granular Mix",     Range (0.0f, 0.4f),   0.15f, percent());
    addFloat (grainSize,   "Grain Size",       Range (0.2f, 0.5f),   0.35f, seconds());
    addFloat (granPitch,   "Granular Pitch",   Range (-24.0f, 12.0f, 1.0f), -12.0f, withLabel ("st", 0));
    addFloat (granDensity, "Granular Density", Range (2.0f, 8.0f),   6.0f,  withLabel ("x", 1));
    addFloat (granSpread,  "Granular Drift",   Range (0.1f, 1.5f),   0.6f,  seconds());

    // ---- The reeds ------------------------------------------------------------------
    {
        const auto listed = [] (int count, int slots, const char* (*name) (int))
        {
            juce::StringArray names;
            for (int i = 0; i < slots; ++i) names.add (i < count ? name (i) : "-");
            return names;
        };
        const auto choice = [&p] (const juce::String& id, const juce::String& name, const juce::StringArray& names, int def) { p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, names, def)); };
        const auto toggle = [&p] (const juce::String& id, const juce::String& name, bool def) { p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def)); };
        const dsp::ReedParams reed; const dsp::HybridParams hybrid;
        // (the lists have room: new names take a place that is free, and nothing in a host's automation moves)
        const auto who = listed (dsp::kReedInstruments, dsp::kReedChoices, [] (int i) { return dsp::reedChoiceName (i); });
        juce::StringArray other { "None" }, whose { "As Played" };
        for (int i = 0; i < dsp::kReedChoices - 1; ++i) { other.add (dsp::reedChoiceName (i)); whose.add (dsp::reedChoiceName (i)); }
        toggle (reedOn, "Reeds", false);
        choice (reedWho, "Instrument", who, 0);
        const auto place = juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return juce::String (v); });
        p.push_back (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { reedRegister, 1 }, "Register", 1, dsp::kReedRegisterSlots, reed.reg + 1, place));
        choice (reedLeft, "Left Hand", listed ((int) dsp::LeftHand::count, 8, [] (int i) { return dsp::kLeftHandNames[i]; }), 0);
        p.push_back (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { reedLeftRegister, 1 }, "Left Register", 1, dsp::kReedRegisterSlots, 1, place));
        p.push_back (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { reedSplit, 1 }, "Left Hand Below", 24, 96, reed.split,
                         juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return juce::MidiMessage::getMidiNoteName (v, true, true, 4); })));
        choice (reedOther, "Second Instrument", other, 0);
        addFloat (toneMorph,    "Tone Morph",     Range (0.0f, 1.0f),  0.0f, percent());
        addFloat (toneLfoRate,  "Tone LFO Rate",  Range (0.05f, 0.2f), 0.1f, withLabel ("Hz", 3));
        addFloat (toneLfoDepth, "Tone LFO Depth", Range (0.0f, 1.0f),  0.0f, percent());
        choice (toneEnvSrc, "Tone Envelope", withRoom ({ "Off", "Filter Env", "Volume Env", "Mod Env" }, 8), 0);
        addFloat (toneEnvAmt,   "Tone Envelope Amount", Range (-1.0f, 1.0f), 0.5f, percent());

        const auto lanes = listed ((int) dsp::ReedLane::count, dsp::kReedLaneSlots, [] (int i) { return dsp::kReedLaneNames[i]; });
        for (int i = 0; i < 16; ++i) choice (reedLane (i), "Color " + juce::String (i + 1), lanes, dsp::kReedLaneOfColor[i]);
        choice (reedFrill, "Ornament", listed ((int) dsp::ReedFrill::count, 24, [] (int i) { return dsp::kReedFrillNames[i]; }), 0);
        const Range whole (0.0f, 1.0f);
        addFloat (reedFrills,   "Ornament Amount", whole, reed.frills, percent());
        addFloat (reedBellows,  "Bellows",         whole, reed.bellows,  named ({ { 0.2f, "Whisper" }, { 0.45f, "Gentle" }, { 0.55f, "As played" }, { 0.8f, "Strong" }, { 1.0f, "All out" } }));
        addFloat (reedBite,     "Bite",            whole, reed.bite,     named ({ { 0.15f, "Soft" }, { 0.6f, "As played" }, { 1.0f, "Snappy" } }));
        addFloat (reedMusette,  "Musette",         whole, reed.musette,  named ({ { 0.05f, "In tune" }, { 0.35f, "Light" }, { 0.65f, "As tuned" }, { 1.0f, "Wide" } }));
        addFloat (reedAir,      "Air",             whole, reed.air,      named ({ { 0.02f, "None" }, { 0.55f, "As played" }, { 1.0f, "Breathy" } }));
        addFloat (reedClicks,   "Key Noise",       whole, reed.clicks,   percent());
        addFloat (reedDynamics, "Dynamics",        whole, reed.dynamics, percent());
        addFloat (reedBright,   "Brightness",      whole, reed.bright,   named ({ { 0.25f, "Dark" }, { 0.45f, "Warm" }, { 0.55f, "As built" }, { 0.75f, "Bright" }, { 1.0f, "Brilliant" } }));
        addFloat (reedVibrato,  "Reeds Vibrato",   whole, reed.vibrato,  percent());
        addFloat (reedVibDelay, "Vibrato Delay",   Range (0.0f, 1.5f), reed.vibDelay, seconds());
        addFloat (reedVibRate,  "Reeds Vibrato Speed", Range (2.0f, 9.0f), reed.vibRate, withLabel ("Hz", 1));
        addFloat (reedHands,    "Hands",           whole, reed.hands,    named ({ { 0.1f, "Closed" }, { 0.4f, "Cupped" }, { 0.6f, "Around it" }, { 1.0f, "Open" } }));
        addFloat (reedAmp,      "Harp Amp",        whole, reed.amp,      named ({ { 0.02f, "Off" }, { 0.35f, "Warm" }, { 0.7f, "Dirty" }, { 1.0f, "Screaming" } }));
        addFloat (reedTuning,   "Reed Tuning",     whole, reed.tuning,   named ({ { 0.05f, "Exact" }, { 0.6f, "Tuned" }, { 1.0f, "Old" } }));
        addFloat (reedHuman,    "Human",           whole, reed.human,    percent());
        addFloat (reedEnds,     "Note Ends",       whole, reed.ends,     named ({ { 0.1f, "Cut" }, { 0.45f, "As played" }, { 0.7f, "Soft" }, { 1.0f, "Long" } }));
        addFloat (reedEndsThin, "Note Ends Low Cut", whole, reed.endsThin, percent());
        addFloat (reedRoom,     "Room",            whole, reed.room,     named ({ { 0.02f, "Dry" }, { 0.35f, "Close" }, { 0.7f, "In the hall" }, { 1.0f, "Far" } }));
        addFloat (reedChamber,  "Case Ring",       whole, reed.chamber,  percent());
        choice (reedBends, "Bends", withRoom ({ "Free", "Real", "Natural" }, 8), 2);
        choice (reedWay,   "Bellows Way", withRoom ({ "Turning", "Opening", "Closing", "Endless" }, 8), 0);
        choice (reedShake, "Shake Rate", listed (dsp::kShakes, 12, [] (int i) { return dsp::kShakeNames[i]; }), reed.shakeRate);
        toggle (reedOverlap,  "Slur Overlaps", true);
        toggle (reedEnsemble, "Reeds In Ensemble", false);

        addFloat (reedLevel,    "Reeds Level",     whole, 1.0f, percent());
        addFloat (synthLevel,   "Synth Level",     whole, 1.0f, percent());
        addFloat (hybBreath,    "One Bellows",     whole, hybrid.oneBreath, percent());
        addFloat (hybBody,      "Synth Through Case", whole, hybrid.body,   percent());
        choice (hybWhose, "Case", whose, 0);
        addFloat (hybEdge,      "Case Edge",       whole, hybrid.edge,      percent());
        addFloat (hybStart,     "Start From",      Range (-1.0f, 1.0f),  hybrid.start,     named ({ { -0.05f, "Synth starts" }, { 0.05f, "Both" }, { 1.0f, "Reeds start" } }));
        addFloat (hybStartTime, "Start Time",      Range (0.02f, 3.0f, 0.0f, 0.4f), hybrid.startTime, seconds());
        choice (granFrom, "Grains From", withRoom ({ "Everything", "Synth", "Reeds" }, 8), 0);
    }

    // ---- Modulation ---------------------------------------------------------------
    juce::StringArray shapes, divisions, sources, dests;
    for (auto* n : dsp::kLfoShapeNames)  shapes.add (n);
    for (auto* n : dsp::kLfoSyncNames)   divisions.add (n);
    for (auto* n : dsp::kModSourceNames) sources.add (n);
    for (auto* n : dsp::kModDestNames)   dests.add (n);
    shapes = withRoom (shapes, 16);  divisions = withRoom (divisions, 24);  sources = withRoom (sources, 32);  dests = withRoom (dests, 32);

    for (int i = 0; i < 2; ++i)
    {
        const juce::String prefix = "LFO " + juce::String (i + 1) + " ";
        p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { lfoShape (i), 1 }, prefix + "Shape", shapes, 0));
        p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { lfoRate (i), 1 },  prefix + "Rate",
                                                                   skewed (0.01f, 20.0f, 1.0f), i == 0 ? 0.2f : 2.0f, withLabel ("Hz", 2)));
        p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { lfoSync (i), 1 },  prefix + "Sync", false));
        p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { lfoDiv (i), 1 },   prefix + "Division", divisions, 3));
    }

    addFloat (modEnvA, "Mod Env Attack",  skewed (0.001f, 8.0f, 0.5f), 0.5f, seconds());
    addFloat (modEnvD, "Mod Env Decay",   skewed (0.01f,  8.0f, 1.0f), 1.0f, seconds());
    addFloat (modEnvS, "Mod Env Sustain", Range (0.0f, 1.0f), 0.0f, percent());
    addFloat (modEnvR, "Mod Env Release", skewed (0.01f,  8.0f, 1.0f), 1.0f, seconds());

    for (int i = 0; i < dsp::kNumModSlots; ++i)
    {
        const juce::String prefix = "Mod " + juce::String (i + 1) + " ";
        p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { modSrc (i), 1 }, prefix + "Source", sources, 0));
        p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { modDst (i), 1 }, prefix + "Destination", dests, 0));
        addFloat (modAmt (i), prefix + "Amount", Range (-1.0f, 1.0f), 0.0f, percent());
    }

    // ---- Trance gate ---------------------------------------------------------------
    juce::StringArray gateDivs, bowRates, bowKeys, bowScales, flairPositions;
    for (auto* n : dsp::kGateDivisionNames) gateDivs.add (n);
    for (auto* n : dsp::kBowSpeedNames)     bowRates.add (n);
    for (auto* n : dsp::kBowKeyNames)       bowKeys.add (n);
    bowScales.add ("As written");
    for (auto* n : dsp::kBowScaleNames)     bowScales.add (n);
    for (auto* n : dsp::kFlairPositions)    flairPositions.add (n);
    gateDivs = withRoom (gateDivs, 16);  bowRates = withRoom (bowRates, 8);  bowScales = withRoom (bowScales, 24);  flairPositions = withRoom (flairPositions, 8);   // (Key has all twelve)

    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { gateOn, 1 },  "Gate", false));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { gateDiv, 1 }, "Gate Rate", gateDivs, 2));
    p.push_back (std::make_unique<juce::AudioParameterInt>    (juce::ParameterID { gateSteps, 1 }, "Gate Steps", 1, dsp::kGateMaxSteps, 16));
    addFloat (gateDepth,   "Gate Depth",   Range (0.0f, 1.0f),     1.0f,  percent());
    addFloat (gateLength,  "Gate Length",  Range (0.05f, 1.0f),    0.6f,  percent());
    addFloat (gateSwing,   "Gate Swing",   Range (0.0f, 0.5f),     0.0f,  percent());
    addFloat (gateAttack,  "Gate Attack",  skewed (0.5f, 100.0f, 8.0f),  3.0f,  withLabel ("ms", 1));
    addFloat (gateRelease, "Gate Release", skewed (1.0f, 500.0f, 50.0f), 40.0f, withLabel ("ms", 1));
    {
        const float defaults[] = { 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 };
        for (int i = 0; i < dsp::kGateMaxSteps; ++i)
            addFloat (gateStep (i), "Gate Step " + juce::String (i + 1), Range (0.0f, 1.0f), defaults[i], percent());
    }

    // ---- Bowshots -----------------------------------------------------------------
    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { bowOn, 1 },     "Tunebook", false));
    // The phrase by its number in the library. The parameter has room for 4,096, so the library
    // can grow at its end without moving a phrase's place in a host's automation.
    p.push_back (std::make_unique<juce::AudioParameterInt>    (juce::ParameterID { bowPhrase, 1 }, "Tunebook Tune", 0, dsp::kBowPhraseSlots - 1, 0,
                     juce::AudioParameterIntAttributes()
                         .withStringFromValueFunction ([] (int v, int) { return v >= 0 && v < dsp::kNumBowPhrases ? juce::String (dsp::kBowPhrases[v].name) : juce::String ("-"); })
                         .withValueFromStringFunction ([] (const juce::String& text)
                         {
                             for (int i = 0; i < dsp::kNumBowPhrases; ++i)
                                 if (text.trim().equalsIgnoreCase (dsp::kBowPhrases[i].name)) return i;
                             return juce::jlimit (0, dsp::kNumBowPhrases - 1, text.getIntValue());
                         })));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { bowRate, 1 },   "Tunebook Speed", bowRates, 1));
    addFloat (bowSwell,  "Tunebook Swell",  Range (0.0f, 1.0f),   0.6f,  percent());
    addFloat (bowLegato, "Tunebook Length", Range (0.25f, 1.25f), 0.95f, percent());
    p.push_back (std::make_unique<juce::AudioParameterInt>    (juce::ParameterID { bowOctave, 1 }, "Tunebook Octave", -2, 2, 0));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { bowLatch, 1 },  "Tunebook Hold", false));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { bowKey, 1 },    "Tunebook Key", bowKeys, 0));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { bowScale, 1 },  "Tunebook Scale", bowScales, 0));
    p.push_back (std::make_unique<juce::AudioParameterInt>    (juce::ParameterID { bowSwing, 1 },  "Tunebook Swing", -1, 100, -1,
                     juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return v < 0 ? juce::String ("As written") : juce::String (v) + " %"; })));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { bowParts[0], 1 }, "Tune Melody", true));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { bowParts[1], 1 }, "Tune Chords", true));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { bowParts[2], 1 }, "Tune Bass", true));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { bowLoose, 1 },  "Tunebook Loose", false));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { bowFlair, 1 },  "Tunebook Flair", false));
    p.push_back (std::make_unique<juce::AudioParameterInt>    (juce::ParameterID { bowSeed, 1 },   "Tunebook Flair Seed", 1, 9999, 1));
    {
        const dsp::BowSettings defaults;
        for (int i = 0; i < 4; ++i)
        {
            const juce::String part = juce::String ("Tunebook ") + dsp::kFlairParts[i];
            const auto& d = defaults.part[i];
            p.push_back (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { bowFlairEvery (i), 1 }, part + " Every", 0, 8, (int) d.every,
                             juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return v == 0 ? juce::String ("Never") : v == 1 ? juce::String ("Every bar") : juce::String (v) + " bars"; })));
            p.push_back (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { bowFlairLen (i), 1 }, part + " Length", 1, 16, (int) d.len,
                             juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return juce::String (v) + "/16"; })));
            p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { bowFlairPos (i), 1 }, part + " Position", flairPositions, (int) d.pos));
            p.push_back (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { bowFlairAmt (i), 1 }, part + " Amount", 0, 100, (int) d.amount,
                             juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return juce::String (v) + " %"; })));
        }
    }

    // ---- FX suite (ported from TapparSAW; table in DSP/FxParams.h) ----------------
    for (int f = 0; f < dsp::fx::kNumFx; ++f)
        if (f != dsp::fx::FxEq)
            p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { dsp::fx::kFxOnIds[f], 1 },
                                                                     juce::String (dsp::fx::kFxNames[f]) + " On", false));
    auto addFx = [&] (int i)
    {
        const auto& info = dsp::fx::kFxParams[i];
        const juce::ParameterID pid { info.id, 1 };
        if (info.choices == dsp::fx::kOffOnNames)
        {
            p.push_back (std::make_unique<juce::AudioParameterBool> (pid, info.name, info.def > 0.5f));
        }
        else if (info.kind == dsp::fx::FxKind::choice)
        {
            juce::StringArray names;
            for (int c = 0; c <= (int) info.hi && info.choices[c] != nullptr; ++c) names.add (info.choices[c]);
            const int places = i == dsp::fx::DistType ? 32 : i == dsp::fx::ChType ? 24 : i == dsp::fx::DlTime || i == dsp::fx::DlFilter ? 16 : 8;
            p.push_back (std::make_unique<juce::AudioParameterChoice> (pid, info.name, withRoom (names, places), (int) info.def));
        }
        else
        {
            const Range range = info.kind == dsp::fx::FxKind::log ? logRange (info.lo, info.hi) : Range (info.lo, info.hi);
            addFloat (info.id, info.name, range, info.def, fxAttr (info));
        }
    };
    for (int i = 0; i < dsp::fx::kNumFxParamsV1; ++i)
        addFx (i);

    // ---- Master -------------------------------------------------------------------
    addFloat (spread,     "Stereo Spread", Range (0.0f, 1.0f),    0.3f, percent());
    addFloat (saturation, "Saturation",    Range (0.0f, 12.0f),   2.5f, withLabel ("", 1));   // an amount, 0 to 12 (it was dB of drive up to 0.3.1)
    addFloat (outputGain, "Output",        Range (-24.0f, 6.0f),  0.0f, withLabel ("dB", 1));

    // ---- More of the effects, and the synth --------------------------------
    for (int i = dsp::fx::kNumFxParamsV1; i < dsp::fx::kNumFxParams; ++i)
        addFx (i);

    // Envelope bends: 0 is the analog shape, +100 % moves early, -100 % moves late.
    {
        const char* const envName[] = { "Amp", "Filter", "Mod Env" };
        const char* const segName[] = { "Attack", "Decay", "Release" };
        for (int e = 0; e < 3; ++e)
            for (int g = 0; g < 3; ++g)
                addFloat (envCurve (e, g), juce::String (envName[e]) + " " + segName[g] + " Curve", Range (-1.0f, 1.0f), 0.0f, percent());
    }

    // ---- More of the synth ----------------------------------------------------------
    addFloat (synSection, "Synth Section", Range (0.0f, 1.0f), 0.5f, named ({ { 0.08f, "Solo" }, { 0.4f, "Duo" }, { 0.62f, "Pair" }, { 0.85f, "Section" }, { 1.0f, "Full" } }));
    addFloat (synBreath,  "Synth Breath",  Range (0.0f, 1.0f), 0.0f, named ({ { 0.05f, "Off" }, { 0.35f, "Soft" }, { 0.7f, "Firm" }, { 1.0f, "Hard" } }));
    addFloat (synVibrato, "Synth Vibrato", Range (0.0f, 1.0f), 0.0f, named ({ { 0.03f, "Off" }, { 0.35f, "Light" }, { 0.7f, "Warm" }, { 1.0f, "Wide" } }));

    // Bowshots Automation: as the phrase was written (most have none), off, or four lanes of the player's own that move something
    // of the sound along with the phrase. A lane that moves nothing leaves no trace.
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { bowAuto, 1 }, "Tunebook Automation", withRoom ({ "As written", "Off", "Your own" }, 8), 0));
    {
        juce::StringArray targets, shapes, times;
        for (auto* n : dsp::kBowMoveNames)  targets.add (n);
        for (auto* n : dsp::kBowShapeNames) shapes.add (n);
        for (auto* n : dsp::kBowOverNames)  times.add (n);
        targets = withRoom (targets, 32);  shapes = withRoom (shapes, 16);  times = withRoom (times, 16);
        for (int i = 0; i < dsp::kBowLanes; ++i)
        {
            const juce::String lane = "Tunebook Automation " + juce::String (i + 1);
            p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { bowLaneTo (i), 1 },    lane, targets, 0));
            p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { bowLaneShape (i), 1 }, lane + " Shape", shapes, 0));
            p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { bowLaneOver (i), 1 },  lane + " Over", times, 0));
            addFloat (bowLaneAmt (i), lane + " Amount", Range (-1.0f, 1.0f), 0.5f, percent());
        }
    }

    // What kind of filter Cutoff turns (ToneFilter.h)
    {
        juce::StringArray kinds;
        for (auto* n : dsp::kFilterTypeNames) kinds.add (n);
        p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { filterType, 1 }, "Filter Type", withRoom (kinds, 16), 0));
    }

    // What makes a hit of one key (Hits.h)
    {
        juce::StringArray chords;
        for (auto* n : dsp::kHitChordNames) chords.add (n);
        p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { hitChord, 1 }, "Chord on a Key", withRoom (chords, 16), 0));
        p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { hitOneShot, 1 }, "One Shot", false));
        addFloat (hitTail, "Tail", Range (0.0f, 1.0f), 0.0f, percent());
    }

    return { p.begin(), p.end() };
}

//==============================================================================
ParameterReader::ParameterReader (juce::AudioProcessorValueTreeState& s)
{
    for (auto* param : s.processor.getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
            if (auto* value = s.getRawParameterValue (ranged->getParameterID()))
                kept.push_back ({ value, ranged->convertFrom0to1 (ranged->getDefaultValue()) });

    sawLevel = get (s, ParamIDs::sawLevel);   synthWave = get (s, ParamIDs::synthWave);   subLevel = get (s, ParamIDs::subLevel);
    detune   = get (s, ParamIDs::detune);     drift    = get (s, ParamIDs::drift);
    cutoff   = get (s, ParamIDs::cutoff);     resonance = get (s, ParamIDs::resonance);   filterType = get (s, ParamIDs::filterType);
    hitChord = get (s, ParamIDs::hitChord);   hitOneShot = get (s, ParamIDs::hitOneShot);   hitTail = get (s, ParamIDs::hitTail);
    keyTrack = get (s, ParamIDs::keyTrack);   filterEnvAmt = get (s, ParamIDs::filterEnvAmt);
    fAttack  = get (s, ParamIDs::fAttack);    fDecay   = get (s, ParamIDs::fDecay);
    fSustain = get (s, ParamIDs::fSustain);   fRelease = get (s, ParamIDs::fRelease);
    ampAttack = get (s, ParamIDs::ampAttack); ampDecay = get (s, ParamIDs::ampDecay);
    ampSustain = get (s, ParamIDs::ampSustain); ampRelease = get (s, ParamIDs::ampRelease);
    velSens  = get (s, ParamIDs::velSens);
    ensMix   = get (s, ParamIDs::ensMix);     ensRate  = get (s, ParamIDs::ensRate);
    ensDepth = get (s, ParamIDs::ensDepth);
    mpe      = get (s, ParamIDs::mpeEnabled); bend     = get (s, ParamIDs::bendRange);
    masterBendRaw = get (s, ParamIDs::masterBend);
    atCutoff = get (s, ParamIDs::atCutoff);   atVibrato = get (s, ParamIDs::atVibrato);
    timbreCutoff = get (s, ParamIDs::timbreCutoff); vibratoRate = get (s, ParamIDs::vibratoRate);
    spread   = get (s, ParamIDs::spread);     saturation = get (s, ParamIDs::saturation);
    outputGain = get (s, ParamIDs::outputGain);
    synSection = get (s, ParamIDs::synSection); synBreath = get (s, ParamIDs::synBreath); synVibrato = get (s, ParamIDs::synVibrato);
    for (int e = 0; e < 3; ++e)
        for (int g = 0; g < 3; ++g)
            envCurve[(size_t) e][(size_t) g] = get (s, ParamIDs::envCurve (e, g));

    using namespace ParamIDs;
    granMix = get (s, ParamIDs::granMix);       grainSize = get (s, ParamIDs::grainSize);
    granPitch = get (s, ParamIDs::granPitch);   granDensity = get (s, ParamIDs::granDensity);
    granSpread = get (s, ParamIDs::granSpread);
    for (int i = 0; i < 16; ++i) reedLane[(size_t) i] = get (s, ParamIDs::reedLane (i));
    reedOn = get (s, ParamIDs::reedOn);
    reedWho = get (s, ParamIDs::reedWho);
    reedRegister = get (s, ParamIDs::reedRegister);
    reedLeft = get (s, ParamIDs::reedLeft);
    reedLeftRegister = get (s, ParamIDs::reedLeftRegister);
    reedSplit = get (s, ParamIDs::reedSplit);
    reedOther = get (s, ParamIDs::reedOther);
    toneMorph = get (s, ParamIDs::toneMorph);
    toneLfoRate = get (s, ParamIDs::toneLfoRate);
    toneLfoDepth = get (s, ParamIDs::toneLfoDepth);
    toneEnvSrc = get (s, ParamIDs::toneEnvSrc);
    toneEnvAmt = get (s, ParamIDs::toneEnvAmt);
    reedFrill = get (s, ParamIDs::reedFrill);
    reedFrills = get (s, ParamIDs::reedFrills);
    reedBellows = get (s, ParamIDs::reedBellows);
    reedBite = get (s, ParamIDs::reedBite);
    reedMusette = get (s, ParamIDs::reedMusette);
    reedAir = get (s, ParamIDs::reedAir);
    reedClicks = get (s, ParamIDs::reedClicks);
    reedDynamics = get (s, ParamIDs::reedDynamics);
    reedBright = get (s, ParamIDs::reedBright);
    reedVibrato = get (s, ParamIDs::reedVibrato);
    reedVibDelay = get (s, ParamIDs::reedVibDelay);
    reedVibRate = get (s, ParamIDs::reedVibRate);
    reedHands = get (s, ParamIDs::reedHands);
    reedAmp = get (s, ParamIDs::reedAmp);
    reedTuning = get (s, ParamIDs::reedTuning);
    reedHuman = get (s, ParamIDs::reedHuman);
    reedEnds = get (s, ParamIDs::reedEnds);
    reedEndsThin = get (s, ParamIDs::reedEndsThin);
    reedRoom = get (s, ParamIDs::reedRoom);
    reedChamber = get (s, ParamIDs::reedChamber);
    reedBends = get (s, ParamIDs::reedBends);
    reedWay = get (s, ParamIDs::reedWay);
    reedShake = get (s, ParamIDs::reedShake);
    reedOverlap = get (s, ParamIDs::reedOverlap);
    reedEnsemble = get (s, ParamIDs::reedEnsemble);
    reedLevel = get (s, ParamIDs::reedLevel);
    synthLevel = get (s, ParamIDs::synthLevel);
    hybBreath = get (s, ParamIDs::hybBreath);
    hybBody = get (s, ParamIDs::hybBody);
    hybWhose = get (s, ParamIDs::hybWhose);
    hybEdge = get (s, ParamIDs::hybEdge);
    hybStart = get (s, ParamIDs::hybStart);
    hybStartTime = get (s, ParamIDs::hybStartTime);
    granFrom = get (s, ParamIDs::granFrom);
    modEnvA = get (s, ParamIDs::modEnvA);       modEnvD = get (s, ParamIDs::modEnvD);
    modEnvS = get (s, ParamIDs::modEnvS);       modEnvR = get (s, ParamIDs::modEnvR);
    for (int i = 0; i < 2; ++i)
    {
        lfoShape[(size_t) i] = get (s, ParamIDs::lfoShape (i));
        lfoRate [(size_t) i] = get (s, ParamIDs::lfoRate (i));
        lfoSync [(size_t) i] = get (s, ParamIDs::lfoSync (i));
        lfoDiv  [(size_t) i] = get (s, ParamIDs::lfoDiv (i));
    }
    for (int i = 0; i < dsp::kNumModSlots; ++i)
    {
        modSrc[(size_t) i] = get (s, ParamIDs::modSrc (i));
        modDst[(size_t) i] = get (s, ParamIDs::modDst (i));
        modAmt[(size_t) i] = get (s, ParamIDs::modAmt (i));
    }

    gateOn = get (s, ParamIDs::gateOn);           gateDiv = get (s, ParamIDs::gateDiv);
    gateSteps = get (s, ParamIDs::gateSteps);     gateDepth = get (s, ParamIDs::gateDepth);
    gateLength = get (s, ParamIDs::gateLength);   gateSwing = get (s, ParamIDs::gateSwing);
    gateAttack = get (s, ParamIDs::gateAttack);   gateRelease = get (s, ParamIDs::gateRelease);
    for (int i = 0; i < dsp::kGateMaxSteps; ++i)
        gateStep[(size_t) i] = get (s, ParamIDs::gateStep (i));
    bowOn = get (s, ParamIDs::bowOn);             bowPhrase = get (s, ParamIDs::bowPhrase);
    bowRate = get (s, ParamIDs::bowRate);         bowSwell = get (s, ParamIDs::bowSwell);
    bowLegato = get (s, ParamIDs::bowLegato);     bowOctave = get (s, ParamIDs::bowOctave);
    bowLatch = get (s, ParamIDs::bowLatch);
    bowKey = get (s, ParamIDs::bowKey);           bowScale = get (s, ParamIDs::bowScale);
    bowSwing = get (s, ParamIDs::bowSwing);       bowLoose = get (s, ParamIDs::bowLoose);
    for (int i = 0; i < 3; ++i) bowParts[i] = get (s, ParamIDs::bowParts[i]);
    bowFlair = get (s, ParamIDs::bowFlair);       bowSeed = get (s, ParamIDs::bowSeed);
    bowAuto = get (s, ParamIDs::bowAuto);
    for (int i = 0; i < 4; ++i)
    {
        bowFEvery[(size_t) i] = get (s, ParamIDs::bowFlairEvery (i));
        bowFLen  [(size_t) i] = get (s, ParamIDs::bowFlairLen (i));
        bowFPos  [(size_t) i] = get (s, ParamIDs::bowFlairPos (i));
        bowFAmt  [(size_t) i] = get (s, ParamIDs::bowFlairAmt (i));
        bowLTo   [(size_t) i] = get (s, ParamIDs::bowLaneTo (i));
        bowLShape[(size_t) i] = get (s, ParamIDs::bowLaneShape (i));
        bowLOver [(size_t) i] = get (s, ParamIDs::bowLaneOver (i));
        bowLAmt  [(size_t) i] = get (s, ParamIDs::bowLaneAmt (i));
    }

    for (int i = 0; i < dsp::fx::kNumFxParams; ++i)
        fxValue[(size_t) i] = get (s, dsp::fx::kFxParams[i].id);
    for (int f = 0; f < dsp::fx::kNumFx; ++f)
        fxOn[(size_t) f] = get (s, dsp::fx::kFxOnIds[f]);
}

std::atomic<float>* ParameterReader::get (juce::AudioProcessorValueTreeState& s, const juce::String& id)
{
    auto* raw = s.getRawParameterValue (id);
    jassert (raw != nullptr);
    return raw;
}

void ParameterReader::read (dsp::EngineParameters& out) const noexcept
{
    for (const auto& k : kept)
        if (! std::isfinite (k.value->load (std::memory_order_relaxed)))
            k.value->store (k.usual);

    auto& a = out.engineA;
    a.sawLevel         = sawLevel->load();
    a.wave             = juce::jlimit (0, (int) dsp::SynthWave::count - 1, (int) std::lround (synthWave->load()));
    a.subLevel         = subLevel->load();
    a.detuneCents      = detune->load();
    a.driftAmount      = drift->load();
    a.cutoffHz         = cutoff->load();
    a.resonance        = resonance->load();
    a.filterType       = juce::jlimit (0, (int) dsp::FilterType::count - 1, juce::roundToInt (filterType->load()));
    a.keyTrack         = keyTrack->load();
    out.hits.chord     = juce::jlimit (0, (int) dsp::HitChord::count - 1, juce::roundToInt (hitChord->load()));
    out.hits.oneShot   = hitOneShot->load() > 0.5f;
    out.hits.tail      = hitTail->load();
    a.filterEnvOctaves = filterEnvAmt->load();
    a.filtAttack       = fAttack->load();
    a.filtDecay        = fDecay->load();
    a.filtSustain      = fSustain->load();
    a.filtRelease      = fRelease->load();
    a.ampAttack        = ampAttack->load();
    a.ampDecay         = ampDecay->load();
    a.ampSustain       = ampSustain->load();
    a.ampRelease       = ampRelease->load();
    a.velocitySens     = velSens->load();
    a.ampCurveA  = envCurve[0][0]->load();  a.ampCurveD  = envCurve[0][1]->load();  a.ampCurveR  = envCurve[0][2]->load();
    a.filtCurveA = envCurve[1][0]->load();  a.filtCurveD = envCurve[1][1]->load();  a.filtCurveR = envCurve[1][2]->load();
    a.section    = synSection->load();
    a.breath     = synBreath->load();

    out.ensemble.mix     = ensMix->load();
    out.ensemble.rateHz  = ensRate->load();
    out.ensemble.depthMs = ensDepth->load();

    auto& e = out.expression;
    e.pressureToCutoffOct    = atCutoff->load();
    e.pressureToVibratoCents = atVibrato->load();
    e.timbreToCutoffOct      = timbreCutoff->load();
    e.vibratoRateHz          = vibratoRate->load();
    e.voiceSpread            = spread->load();
    e.synthVibratoCents      = synVibrato->load() * 40.0f;

    out.master.driveDb      = saturation->load();
    out.master.outputGainDb = outputGain->load();

    auto choice = [] (std::atomic<float>* v) { return (int) std::lround (v->load()); };

    auto& L = out.layers;
    L.granularMix     = granMix->load();
    L.grainSeconds    = grainSize->load();
    L.granularPitch   = granPitch->load();
    L.granularDensity = granDensity->load();
    L.granularSpread  = granSpread->load();
    L.toneLfoRateHz   = toneLfoRate->load();
    L.toneLfoDepth    = toneLfoDepth->load();
    L.toneEnvSource   = juce::jlimit (0, 3, choice (toneEnvSrc));
    L.toneEnvAmount   = toneEnvAmt->load();
    L.reedsInEnsemble = reedEnsemble->load() > 0.5f;
    L.synthLevel      = synthLevel->load();
    L.reedLevel       = reedLevel->load();
    L.grainsFrom      = juce::jlimit (0, 2, choice (granFrom));

    auto& w = out.reeds;
    w.on        = reedOn->load() > 0.5f;
    w.choice    = juce::jlimit (0, dsp::kReedInstruments - 1, choice (reedWho));
    w.reg       = choice (reedRegister) - 1;
    w.leftHand  = juce::jlimit (0, (int) dsp::LeftHand::count - 1, choice (reedLeft));
    w.leftReg   = choice (reedLeftRegister) - 1;
    w.split     = choice (reedSplit);
    w.other     = choice (reedOther) - 1;
    w.morph     = toneMorph->load();
    for (size_t i = 0; i < 16; ++i) w.lanes[i] = choice (reedLane[i]);
    w.frill     = choice (reedFrill);
    w.frills    = reedFrills->load();
    w.bellows   = reedBellows->load();
    w.bite      = reedBite->load();
    w.musette   = reedMusette->load();
    w.air       = reedAir->load();
    w.clicks    = reedClicks->load();
    w.dynamics  = reedDynamics->load();
    w.bright    = reedBright->load();
    w.vibrato   = reedVibrato->load();
    w.vibDelay  = reedVibDelay->load();
    w.vibRate   = reedVibRate->load();
    w.hands     = reedHands->load();
    w.amp       = reedAmp->load();
    w.tuning    = reedTuning->load();
    w.human     = reedHuman->load();
    w.ends      = reedEnds->load();
    w.endsThin  = reedEndsThin->load();
    w.room      = reedRoom->load();
    w.chamber   = reedChamber->load();
    w.bends     = juce::jlimit (0, (int) dsp::ReedBends::count - 1, choice (reedBends));
    w.way       = juce::jlimit (0, (int) dsp::BellowsWay::count - 1, choice (reedWay));
    w.shakeRate = juce::jlimit (0, dsp::kShakes - 1, choice (reedShake));
    w.overlap   = reedOverlap->load() > 0.5f;
    out.hybrid.oneBreath = hybBreath->load();
    out.hybrid.body      = hybBody->load();
    out.hybrid.whose     = juce::jlimit (0, (int) dsp::kReedInstruments, choice (hybWhose));
    out.hybrid.edge      = hybEdge->load();
    out.hybrid.start     = hybStart->load();
    out.hybrid.startTime = hybStartTime->load();

    for (size_t i = 0; i < 2; ++i)
    {
        auto& lp = out.lfo[i];
        lp.shape   = (dsp::LfoShape) juce::jlimit (0, (int) dsp::LfoShape::count - 1, choice (lfoShape[i]));
        lp.rateHz  = lfoRate[i]->load();
        lp.sync    = lfoSync[i]->load() > 0.5f;
        lp.syncDiv = juce::jlimit (0, (int) std::size (dsp::kLfoSyncNames) - 1, choice (lfoDiv[i]));
    }

    auto& m = out.modulation;
    m.modEnvAttack  = modEnvA->load();
    m.modEnvDecay   = modEnvD->load();
    m.modEnvSustain = modEnvS->load();
    m.modEnvRelease = modEnvR->load();
    m.modEnvCurveA  = envCurve[2][0]->load();
    m.modEnvCurveD  = envCurve[2][1]->load();
    m.modEnvCurveR  = envCurve[2][2]->load();
    for (size_t i = 0; i < (size_t) dsp::kNumModSlots; ++i)
    {
        m.matrix[i].source = (dsp::ModSource) juce::jlimit (0, dsp::kNumModSources - 1, choice (modSrc[i]));
        m.matrix[i].dest   = (dsp::ModDest)   juce::jlimit (0, dsp::kNumModDests - 1,   choice (modDst[i]));
        m.matrix[i].amount = modAmt[i]->load();
    }

    auto& gt = out.gate;
    gt.on        = gateOn->load() > 0.5f;
    gt.division  = juce::jlimit (0, (int) std::size (dsp::kGateDivisionNames) - 1, choice (gateDiv));
    gt.steps     = choice (gateSteps);
    gt.depth     = gateDepth->load();
    gt.length    = gateLength->load();
    gt.swing     = gateSwing->load();
    gt.attackMs  = gateAttack->load();
    gt.releaseMs = gateRelease->load();
    for (size_t i = 0; i < (size_t) dsp::kGateMaxSteps; ++i)
        gt.levels[i] = gateStep[i]->load();

    auto& b = out.bowshots;
    b.on     = bowOn->load() > 0.5f ? 1 : 0;
    b.phrase = juce::jlimit (0, dsp::kNumBowPhrases - 1, choice (bowPhrase));
    b.speed  = juce::jlimit (0, 2, choice (bowRate));
    b.swell  = bowSwell->load();
    b.length = bowLegato->load();
    b.octave = juce::jlimit (-2, 2, choice (bowOctave));
    b.hold   = bowLatch->load() > 0.5f ? 1 : 0;
    b.key    = juce::jlimit (0, 12, choice (bowKey)) - 1;        // 0 = held key -> -1
    b.scale  = juce::jlimit (0, dsp::kBowScales, choice (bowScale));
    b.swing  = juce::jlimit (-1, 100, choice (bowSwing));
    b.loose  = bowLoose->load() > 0.5f ? 1 : 0;
    for (int i = 0; i < 3; ++i) b.parts[i] = bowParts[i]->load() > 0.5f;
    b.flair  = bowFlair->load() > 0.5f ? 1 : 0;
    b.seed   = juce::jmax (1, choice (bowSeed));
    b.automation = juce::jlimit (0, 2, choice (bowAuto));
    for (size_t i = 0; i < 4; ++i)
    {
        b.part[i].every  = juce::jlimit (0, 8, choice (bowFEvery[i]));
        b.part[i].len    = juce::jlimit (1, 16, choice (bowFLen[i]));
        b.part[i].pos    = juce::jlimit (0, 2, choice (bowFPos[i]));
        b.part[i].amount = juce::jlimit (0, 100, choice (bowFAmt[i]));
        b.lane[i].target = juce::jlimit (0, (int) dsp::BowMove::count - 1,  choice (bowLTo[i]));
        b.lane[i].shape  = juce::jlimit (0, (int) dsp::BowShape::count - 1, choice (bowLShape[i]));
        b.lane[i].over   = juce::jlimit (0, (int) dsp::BowOver::count - 1,  choice (bowLOver[i]));
        b.lane[i].amount = juce::jlimit (-1.0f, 1.0f, bowLAmt[i]->load());
    }

    // FX: values in real units; an effect that is switched off gets mix 0 (= bypassed).
    for (size_t i = 0; i < (size_t) dsp::fx::kNumFxParams; ++i)
        out.fx.v[i] = dsp::fx::kFxParams[i].kind == dsp::fx::FxKind::choice ? juce::jmin (dsp::fx::kFxParams[i].hi, fxValue[i]->load())   // (a spare place plays the last entry)
                                                                            : fxValue[i]->load();
    for (int f = 0; f < dsp::fx::kNumFx; ++f)
        if (dsp::fx::kFxMixParam[f] >= 0 && fxOn[(size_t) f]->load() < 0.5f)
            out.fx.v[(size_t) dsp::fx::kFxMixParam[f]] = 0.0f;
    for (int bell = 0; bell < 2; ++bell)   // a bell of the suite that is switched off does nothing
        if (out.fx.v[(size_t) dsp::fx::eqBellOn (bell)] < 0.5f)
            out.fx.v[(size_t) dsp::fx::eqBellG (bell)] = 0.0f;
}

} // namespace pelimanni
