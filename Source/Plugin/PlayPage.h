/*
  ==============================================================================
    Pelimanni - PlayPage.h

    The page the window opens on: an instrument in the hands, and what it is good for
    within a click or two.
      - along the top the six kinds of instrument, a style, a search and the favorites
      - left, the sounds of that kind. A click loads one and lets it be heard; while a
        tune plays, it goes on with the new sound
      - in the middle the instrument itself. Its bellows move while it sounds, the keys
        that are down are lit, and its registers are clicked as on a real one. Under it
        the left hand, and six large knobs
      - right, tunes that fit the sound. A click plays one, in time with the song
  ==============================================================================
*/
#pragma once

#include "PluginProcessor.h"
#include "Widgets.h"

namespace pelimanni
{

class PlayPage : public Page, private juce::Timer
{
public:
    explicit PlayPage (PelimanniProcessor&);
    ~PlayPage() override;
    void visibilityChanged() override;

    class Sounds;
    class Tunes;
    class Picture;
    class Register;

    /** The six knobs stand here (tools/look/pavilion.py has them in the picture). */
    static constexpr int kKnobX = 555, kKnobStep = 146, kKnobY = 720;

private:
    void timerCallback() override;
    void refilter();
    void fit();                                                // the tunes that go with the sound that is loaded
    void soundChosen();
    void playTune (bool shouldPlay);

    PelimanniProcessor& processor;
    PresetManager& presets;
    APVTS& state;
    std::array<WordButton*, 6> kinds {};
    int kind = 0;                                              // which of the six, or -1: all
    juce::ComboBox* style = nullptr;
    TextField* search = nullptr;
    Lamp* favorites = nullptr;
    Sounds* sounds = nullptr;
    Tunes* tunes = nullptr;
    Picture* picture = nullptr;
    std::array<Register*, dsp::kReedRegisterSlots> registers {};
    std::array<WordButton*, 5> leftRegisters {};
    Choice* left = nullptr; FineSetting* split = nullptr;
    Knob *musette = nullptr, *hands = nullptr, *pumped = nullptr, *blown = nullptr; juce::Component* ledge = nullptr;
    WordButton *play = nullptr, *like = nullptr;
    juce::Label *soundCount = nullptr, *about = nullptr;
    int who = -1, lastPreset = -2, nearTo = -1;
    std::vector<float> distances;
    juce::String lastName;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PlayPage)
};

} // namespace pelimanni
