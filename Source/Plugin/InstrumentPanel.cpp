/*
  ==============================================================================
    Pelimanni - InstrumentPanel.cpp
  ==============================================================================
*/
#include "InstrumentPanel.h"

namespace pelimanni
{

//==============================================================================
/** One of the sixteen note colors: its swatch, its number, and how its notes are played. A click opens the list, the wheel goes through it. */
class InstrumentPanel::ColorPlace : public juce::Component, public juce::SettableTooltipClient
{
public:
    ColorPlace (PelimanniProcessor& p, int index)
        : processor (p), state (p.getState()), color (index), param (*state.getParameter (ParamIDs::reedLane (index))),
          attachment (param, [this] (float v) { lane = juce::jlimit (0, last, juce::roundToInt (v)); describe(); repaint(); })
    {
        attachment.sendInitialUpdate();
        setTitle ((processor.hasNoteColours() ? "Color " : "MIDI channel ") + juce::String (color + 1));
    }

    void mouseEnter (const juce::MouseEvent&) override      { repaint(); }
    void mouseExit (const juce::MouseEvent&) override       { repaint(); }
    void mouseDown (const juce::MouseEvent& e) override     { if (e.mods.isPopupMenu()) showParameterMenu (*this, param); else showMenu(); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel) override
    {
        if (std::abs (wheel.deltaY) > 0.0f) setParameterValue (state, ParamIDs::reedLane (color), (float) ((lane + (wheel.deltaY > 0.0f ? last : 1)) % (last + 1)));
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (isMouseOver() ? Colours::raised : Colours::well);
        g.setColour (Colours::note (color));
        g.fillRect (0, 0, 6, getHeight());
        if (! Looks::scenic()) { g.setColour (Colours::line); g.drawRect (0, 0, 6, getHeight(), 1); }
        const float baseline = (float) getHeight() * 0.5f + 5.5f;
        print (g, juce::String (color + 1), 12.0f, baseline, letters (Size::small), Colours::soft);
        print (g, dsp::kReedLaneNames[lane], 36.0f, baseline, letters (Size::small, Weight::medium), Colours::print, Align::left, (float) getWidth() - 38.0f);
    }

    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override
    {
        struct Value : public juce::AccessibilityTextValueInterface
        {
            explicit Value (ColorPlace& p) : place (p) {}
            bool isReadOnly() const override                             { return true; }
            juce::String getCurrentValueAsString() const override        { return place.param.getCurrentValueAsText(); }
            void setValueAsString (const juce::String&) override         {}
            ColorPlace& place;
        };
        return std::make_unique<juce::AccessibilityHandler> (*this, juce::AccessibilityRole::comboBox,
            juce::AccessibilityActions().addAction (juce::AccessibilityActionType::press,    [this] { showMenu(); })
                                        .addAction (juce::AccessibilityActionType::showMenu, [this] { showMenu(); }),
            juce::AccessibilityHandler::Interfaces { std::make_unique<Value> (*this) });
    }

private:
    static constexpr int last = (int) dsp::ReedLane::count - 1;

    void describe()
    {
        const auto who = (processor.hasNoteColours() ? "Notes in color " : "Notes on MIDI channel ") + juce::String (color + 1);
        setTooltip (lane == 0 ? who + " are read one by one: short ones are cut short, hard ones get an accent. Click to give the color one way of playing"
                              : who + ": " + juce::String (dsp::kReedLaneNames[lane]).toLowerCase() + ". Their velocity and length still shape them. Click to choose another");
    }

    void showMenu()
    {
        juce::PopupMenu menu;
        for (int l = 0; l <= last; ++l)
        {
            menu.addItem (l + 1, dsp::kReedLaneNames[l], true, l == lane);
            if (l == 0 || l == (int) dsp::ReedLane::legato) menu.addSeparator();
        }
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                            [safe = juce::Component::SafePointer<ColorPlace> (this)] (int id)
                            {
                                if (safe != nullptr && id > 0) setParameterValue (safe->state, ParamIDs::reedLane (safe->color), (float) (id - 1));
                            });
    }

    PelimanniProcessor& processor;
    APVTS& state;
    const int color;
    juce::RangedAudioParameter& param;
    int lane = 0;
    juce::ParameterAttachment attachment;
};

//==============================================================================
InstrumentPanel::InstrumentPanel (PelimanniProcessor& p) : state (p.getState())
{
    using namespace ParamIDs;
    using Row = std::tuple<const char*, const char*, const char*>;
    const auto place = [this] (Page& page, int x, int y, const Row& k) -> Knob& { return page.knob (state, x, y, std::get<0> (k), std::get<1> (k), std::get<2> (k)); };

    lamp (state, 40, 92, reedOn, "Reeds", "An accordion, a harmonica or one of their relatives, for every note", Size::title);
    section (40, 88, 760);
    choice (state, 40, 126, 232, reedWho, {}, "Whose reeds sound").onPicked = [this] (int i) { setParameterValue (state, ParamIDs::reedRegister, (float) (dsp::reedInstrumentAt (i).first + 1)); setParameterValue (state, ParamIDs::reedLeftRegister, 1.0f); };
    left = &choice (state, 288, 126, 152, reedLeft, {}, "What the keys under the split play. Standard bass: the lower octave is the bass notes, the upper one chords: a key alone is major, with the minor third over it minor, with the seventh a seventh chord. Free bass: every key its own note");
    split = &fine (state, { 456, 128, 184, FineSetting::rowHeight }, reedSplit, "Below", "The left hand has the keys under this one", FineSetting::Style::row);
    for (int i = 0; i < (int) registers.size(); ++i)
    {
        registers[(size_t) i] = &add<WordButton> ({ 40, 166, 10, 26 }, "", WordButton::Kind::page, Size::small);
        registers[(size_t) i]->setRadioGroupId (0x7AC1);
        registers[(size_t) i]->onClick = [this, i] { if (registers[(size_t) i]->getToggleState()) setParameterValue (state, ParamIDs::reedRegister, (float) (i + 1)); };
    }
    for (int i = 0; i < (int) leftRegisters.size(); ++i)
    {
        leftRegisters[(size_t) i] = &add<WordButton> ({ 40, 196, 10, 26 }, "", WordButton::Kind::page, Size::small);
        leftRegisters[(size_t) i]->setRadioGroupId (0x7AC2);
        leftRegisters[(size_t) i]->onClick = [this, i] { if (leftRegisters[(size_t) i]->getToggleState()) setParameterValue (state, ParamIDs::reedLeftRegister, (float) (i + 1)); };
    }
    for (auto& page : leaf) page = &add<Page> (kWindow);

    // ---- Tone ------------------------------------------------------------------------------
    const Row knobs[] = {
        { reedBellows,  "Bellows",   "How hard the air is moved: louder and brighter. The mod wheel and a breath controller move it too" },
        { reedBite,     "Bite",      "How suddenly a note is there" },
        { reedMusette,  "Musette",   "How far the rows of reeds are apart in pitch: in tune, as this instrument is tuned, or twice as far" },
        { reedDynamics, "Dynamics",  "How far a soft key is from a hard one. The tone follows the loudness" },
        { reedBright,   "Bright",    "Darker or brighter reeds, at the same loudness" },
        { reedAir,      "Air",       "How much of the bellows' or the player's breath is heard" },
        { reedClicks,   "Keys",      "The sound of the keys and buttons themselves" },
        { reedRoom,     "Room",      "How far away it is played: dry and close, or at the back of a hall" },
        { reedChamber,  "Case ring", "The air and wood of the case, which ring on for a moment" },
        { reedVibrato,  "Vibrato",   "The shaking hand on the bellows, or the throat of who plays a harmonica" },
        { reedVibDelay, "Vib delay", "How long after its start a note begins to vibrate" },
        { reedVibRate,  "Vib speed", "How fast it vibrates" },
        { reedHands,    "Hands",     "Two hands around a harmonica: closed they keep the treble in, open they let it out" },
        { reedAmp,      "Harp amp",  "A microphone in the hand and a small tube amplifier, turned up" },
        { reedTuning,   "Tuning",    "How far each reed is from where the tuner left it" },
        { reedHuman,    "Human",     "How restless the player is. At nothing it is a machine" },
        { reedEnds,     "Ends",      "How a note ends when its key is let go" },
        { reedEndsThin, "Thin ends", "A note that rings out loses its low end first" } };
    for (int i = 0; i < 18; ++i)
    {
        auto& k = place (*leaf[tone], 80 + 80 * (i % 9), 270 + 97 * (i / 9), knobs[i]);
        if (i == 2) beats = &k; else if (i == 6) clicks = &k; else if (i == 12) hands = &k; else if (i == 13) amp = &k;
    }
    leaf[tone]->choice (state, 40, 449, 144, reedBends, {}, "How slide notes, the pitch wheel and slurs move a note. Natural: as a player of this instrument does it. Free: exactly as you draw it. Real: only as far as one reed can bend");
    leaf[tone]->choice (state, 200, 449, 144, reedWay, {}, "Which way the bellows go. The reeds of the way out sound a little different from those of the way in");
    leaf[tone]->choice (state, 360, 449, 112, reedShake, {}, "How fast a bellows shake is, in the song's time");
    leaf[tone]->lamp (state, 500, 453, reedOverlap, "Slur overlaps", "On a harmonica: a note that begins before the last one ends is played on the same breath");

    // ---- Colors ----------------------------------------------------------------------------
    leaf[colors]->choice (state, 40, 246, 232, reedFrill, "Ornament on every note", "What every note gets, whatever its color. By feel: now and then, where a player would");
    leaf[colors]->fine (state, { 288, 246, 160, Grid::named }, reedFrills, "Amount", "How much of an ornament there is, and how often, where they play it by feel");
    for (int i = 0; i < 16; ++i) leaf[colors]->add<ColorPlace> ({ 40 + 192 * (i % 4), 308 + 36 * (i / 4), 184, 28 }, p, i);

    // ---- Blend -----------------------------------------------------------------------------
    leaf[blend]->choice (state, 40, 246, 232, reedOther, "Second tone", "What the tone of the reeds goes over to, by the knob Tone morph");
    leaf[blend]->choice (state, 288, 246, 232, hybWhose, "Case for the synth", "The case that the synth sounds out of: of the instrument that plays, or of any other");
    const Row together[] = {
        { reedLevel,    "Reeds",        "How loud the reeds are" },
        { synthLevel,   "Synth",        "How loud the synth is" },
        { hybBreath,    "One bellows",  "The synth takes its loudness, its brightness and its vibrato from the reeds of the same key" },
        { hybBody,      "Case",         "How much the synth sounds out of the case of an instrument" },
        { hybEdge,      "Case edge",    "How far loud waves of the synth bend on their way" },
        { hybStart,     "Start from",   "To the right the reeds start a note and the synth goes on with it. To the left the other way round" },
        { hybStartTime, "Start time",   "How long that start is" } };
    for (int i = 0; i < 7; ++i) place (*leaf[blend], 80 + 100 * i, 352, together[i]);
    leaf[blend]->lamp (state, 40, 440, reedEnsemble, "Reeds through the ensemble effect", "On: the slow shimmer of the ensemble effect is on the reeds too, not only on the synth");

    const std::pair<const char*, const char*> words[] = { { "Tone", "What the reeds and the player do" }, { "Colors", "How the notes of each color are played, and ornaments" }, { "Blend", "Where reeds and synth become one instrument" } };
    int right = 800;
    for (int i = leaves - 1; i >= 0; --i)
    {
        auto& t = add<WordButton> ({ 0, 92, 10, 28 }, words[i].first, WordButton::Kind::page);
        t.setTooltip (words[i].second); t.setRadioGroupId (0x7AB7); t.onClick = [this, i] { show (i); };
        const int width = t.bestWidth(); t.setBounds (right - width, 92, width, 28); right -= width + 4; tabs[(size_t) i] = &t;
    }
    show (tone);
    tick();
}

void InstrumentPanel::show (int which)
{
    for (int i = 0; i < leaves; ++i) { leaf[(size_t) i]->setVisible (i == which); tabs[(size_t) i]->setToggleState (i == which, juce::dontSendNotification); }
}

void InstrumentPanel::tick()
{
    const auto value = [this] (const char* id) { return juce::roundToInt (state.getRawParameterValue (id)->load()); };
    const int now = juce::jlimit (0, dsp::kReedInstruments - 1, value (ParamIDs::reedWho)); const auto& I = dsp::reedInstrumentAt (now);
    if (now != who)
    {
        who = now;
        const auto row = [] (auto& buttons, const dsp::ReedRegister* names, int count, int y)
        {
            int x = 40, all = 0;
            for (int i = 0; i < count; ++i) { buttons[(size_t) i]->setButtonText (names[i].name); all += buttons[(size_t) i]->bestWidth() + 2; }
            const int less = all > 770 ? (all - 770 + count - 1) / count : 0;     // (the twelve switches of a piano accordion stand closer together)
            for (int i = 0; i < (int) buttons.size(); ++i)
            {
                auto& b = *buttons[(size_t) i]; b.setVisible (i < count); if (i >= count) continue;
                const int width = b.bestWidth() - less; b.setBounds (x, y, width, 26); x += width + 2;
            }
        };
        row (registers, I.reg, I.registers, 166);
        row (leftRegisters, I.left, I.leftRegisters, 196);
    }
    const bool on = value (ParamIDs::reedOn) > 0, harp = I.family == dsp::ReedFamily::harmonica, hasLeft = on && I.leftRegisters > 0, isLeft = hasLeft && value (ParamIDs::reedLeft) > 0;
    for (int i = 0; i < (int) registers.size(); ++i) { registers[(size_t) i]->setToggleState (i == juce::jmin (I.registers, value (ParamIDs::reedRegister)) - 1, juce::dontSendNotification); registers[(size_t) i]->setAlpha (on ? 1.0f : dimmedAlpha()); }
    for (int i = 0; i < (int) leftRegisters.size(); ++i) { leftRegisters[(size_t) i]->setToggleState (i == juce::jmin (I.leftRegisters, value (ParamIDs::reedLeftRegister)) - 1, juce::dontSendNotification); leftRegisters[(size_t) i]->setAlpha (isLeft ? 1.0f : dimmedAlpha()); }
    for (auto* page : leaf) page->setDimmed (! on);
    grey (*left, ! hasLeft); grey (*split, ! isLeft);
    hands->setDimmed (! on || ! harp); amp->setDimmed (! on || ! harp); clicks->setDimmed (! on || harp); beats->setDimmed (! on);
}

} // namespace pelimanni
