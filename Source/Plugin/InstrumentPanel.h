/*
  ==============================================================================
    Pelimanni - InstrumentPanel.h

    The left part of the Synth page: whose reeds sound, which registers are open,
    and how they are played.
      Tone     what the reeds and the player do
      Colors   how the notes of each color are played
      Blend    where reeds and synth become one instrument
  ==============================================================================
*/
#pragma once

#include "PluginProcessor.h"
#include "Widgets.h"

namespace pelimanni
{

class InstrumentPanel : public Page
{
public:
    explicit InstrumentPanel (PelimanniProcessor&);
    /** Follows the instrument that is chosen, and greys what is not heard. */
    void tick();

private:
    class ColorPlace;
    enum Leaf { tone, colors, blend, leaves };
    void show (int tab);

    APVTS& state;
    std::array<Page*, leaves> leaf {};
    std::array<WordButton*, leaves> tabs {};
    std::array<WordButton*, dsp::kReedRegisterSlots> registers {};
    std::array<WordButton*, 5> leftRegisters {};
    Knob *hands = nullptr, *amp = nullptr, *beats = nullptr, *clicks = nullptr;
    Choice* left = nullptr; FineSetting* split = nullptr;
    int who = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InstrumentPanel)
};

} // namespace pelimanni
