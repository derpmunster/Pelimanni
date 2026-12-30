/*
  ==============================================================================
    Pelimanni - SynthPage.h

    The page a sound is made on. It reads from left to right as the sound goes:

      the instrument (who plays, and how), the pad that mixes it, the eight
      main knobs and the envelopes;
      then what shapes the tone: synth, grains, filter, ensemble, output;
      then what moves it: two LFOs, modulation, touch, trance gate and Bowshots.
  ==============================================================================
*/
#pragma once

#include "PluginProcessor.h"
#include "Widgets.h"

namespace pelimanni
{

class EnvelopeEditor;
class InstrumentPanel;

/** The sixteen steps of the trance gate: drag a bar to set how loud a step is, or draw across them. */
class GateGrid : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit GateGrid (APVTS& state);
    void tick (int playingStep);                 // -1 while nothing sounds
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    juce::Rectangle<float> bar (int step) const;
    int stepAt (float x) const;
    void draw (juce::Point<float>);

    std::array<juce::RangedAudioParameter*, dsp::kGateMaxSteps> steps {};
    juce::RangedAudioParameter &numSteps, &gateOn;
    std::array<bool, dsp::kGateMaxSteps> inGesture {};
    ValueLabel label;
    float lastSum = -1.0f;
    int playing = -1;
};

//==============================================================================
class SynthPage : public Page, private juce::Timer
{
public:
    explicit SynthPage (PelimanniProcessor&);
    ~SynthPage() override;
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;
    void showModulation();                       // the gold arcs
    void applyGatePattern (int index);           // index == kNumGatePatterns: a random one

    PelimanniProcessor& processor;
    APVTS& state;
    InstrumentPanel* instrument = nullptr;
    EnvelopeEditor* envelopes = nullptr;
    GateGrid* gateGrid = nullptr;
    PhrasePicker* phrase = nullptr;
    Knob *cutoff = nullptr, *resonance = nullptr, *volume = nullptr, *drift = nullptr, *toneMorph = nullptr, *granular = nullptr, *ensemble = nullptr;
    std::array<Knob*, 2> lfoSpeed {};
    std::array<Choice*, 2> lfoDivision {};
    std::array<FineSetting*, dsp::kNumModSlots> modAmount {};
    Page *gate = nullptr, *bowshots = nullptr;      // greyed while they are not heard

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthPage)
};

} // namespace pelimanni
