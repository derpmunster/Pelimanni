/*
  ==============================================================================
    Pelimanni - PlayPage.cpp
  ==============================================================================
*/
#include "PlayPage.h"

namespace pelimanni
{

namespace
{
    struct Kind { const char* category; const char* word; const char* tip; };
    constexpr Kind kKinds[6] = { { "Accordions", "Accordions", "Piano accordions, French musette, jazz, folk" }, { "Bandoneon", "Bandoneon", "The tango's own" }, { "Bayan", "Bayan", "The Russian concert instrument" },
                                 { "Harmonicas", "Harmonicas", "Blues harp, chromatic, tremolo, bass, chords, melodica" }, { "Electronic Accordions", "Electronic", "Accordions with transistors, tubes, a synth module" },
                                 { "Synth Blends", "Synth blends", "Reeds and synth on one bellows" } };

    enum Model { piano = 0, button, square, harp, chromatic, melodica, electric, models };
    /** Which picture an instrument has, by its place in dsp::ReedId. */
    Model modelOf (int who)
    {
        using namespace dsp;
        switch (who)
        {
            case idPianoAccordion: case idJazzAccordion: return piano;
            case idBandoneon: case idConcertina: return square;
            case idBluesHarp: case idTremoloHarp: case idBassHarp: case idChordHarp: return harp;
            case idChromatic: return chromatic;
            case idMelodica: return melodica;
            case idTransistor: case idTubeAccordion: case idSynthAccordion: case idDigitalAccordion: return electric;
            default: return button;
        }
    }
    /** What lies between the two halves in the picture: the bellows (tools/look/instruments.py). */
    struct Cut { int from, to; };
    constexpr Cut kCuts[models] = { { 346, 594 }, { 346, 594 }, { 310, 570 }, {}, {}, {}, { 346, 594 } };

    /** The pictures: colors as a JPEG, and what is not there as a mask. Kept while a window is open. */
    struct Pictures
    {
        const juce::Image& get (Model m)
        {
            auto& p = pictures[(size_t) m];
            if (p.isNull())
            {
                const auto read = [m] (const char* end) { int size = 0; const auto* data = BinaryData::getNamedResource ((juce::String ("inst_") + kNames[m] + end).toRawUTF8(), size); return juce::ImageFileFormat::loadFrom (data, (size_t) size); };
                const auto colors = read ("_jpg").convertedToFormat (juce::Image::RGB), mask = read ("_mask_png").convertedToFormat (juce::Image::RGB);
                p = juce::Image (juce::Image::ARGB, colors.getWidth(), colors.getHeight(), true);
                const juce::Image::BitmapData from (colors, juce::Image::BitmapData::readOnly), through (mask, juce::Image::BitmapData::readOnly);
                juce::Image::BitmapData to (p, juce::Image::BitmapData::writeOnly);
                for (int y = 0; y < p.getHeight(); ++y)
                    for (int x = 0; x < p.getWidth(); ++x)
                        to.setPixelColour (x, y, from.getPixelColour (x, y).withAlpha (through.getPixelColour (x, y).getRed()));
            }
            return p;
        }
        static constexpr const char* kNames[models] = { "piano", "button", "square", "harp", "chromatic", "melodica", "electric" };
        std::array<juce::Image, models> pictures;
    };
}

//==============================================================================
/** The sounds, one under the other: a star, a name, a style. */
class PlayPage::Sounds : public RowList
{
public:
    explicit Sounds (PresetManager& m) : RowList (28), presets (m) { box.setTitle ("Sounds"); }
    std::function<void()> onChosen, onStar;
    void show (std::vector<int> items) { setShown (std::move (items)); }

private:
    int  current() const override      { return presets.getCurrentIndex(); }
    void choose (int item) override     { if (! presets.loadPreset (item)) return; presets.remember (item); if (onChosen) onChosen(); }
    bool clickedInside (int item, juce::Point<int> at) override
    {
        if (at.x < 34) { const auto p = presets.getPresets().getReference (item); presets.setFavourite (p, ! presets.isFavourite (p)); if (onStar) onStar(); return true; }
        if (item == current() && onChosen) onChosen();
        return false;
    }
    juce::String nameOf (int item) const override { const auto& p = presets.getPresets().getReference (item); return p.name + ", " + p.genre; }
    void paintItem (juce::Graphics& g, int item, float width, float height, bool isCurrent, bool isPointedAt) override
    {
        if (item >= presets.getPresets().size()) return;
        const auto& p = presets.getPresets().getReference (item);
        const bool isFavorite = presets.isFavourite (p); const float y = height * 0.5f + 6.0f;
        juce::Path star; star.addStar ({ 19.0f, height * 0.5f }, 5, 3.4f, 8.0f);
        g.setColour (isFavorite ? Colours::gold : isCurrent || isPointedAt ? Colours::print : Colours::soft.withMultipliedAlpha (0.75f));
        if (isFavorite) g.fillPath (star); else g.strokePath (star, juce::PathStrokeType (1.2f));
        const auto small = letters (Size::small); const float styleWide = widthOf (p.genre, small);
        print (g, p.name, 36.0f, y, letters (Size::body, isCurrent ? Weight::semibold : Weight::regular), Colours::print, Align::left, width - 56.0f - styleWide);
        print (g, p.genre, width - 12.0f, y, small, isCurrent ? Colours::print : Colours::soft, Align::right);
    }
    PresetManager& presets;
};

/** Tunes that fit. The one that plays has a gold line under it that runs with it. */
class PlayPage::Tunes : public RowList
{
public:
    explicit Tunes (APVTS& s) : RowList (44), state (s) { box.setTitle ("Tunes that fit"); }
    std::function<void()> onChosen;
    void show (std::vector<int> items) { setShown (std::move (items)); }
    void setPlayed (float part)         { if (std::abs (part - played) > 0.004f) { played = part; repaintRows(); } }

private:
    int  current() const override       { return juce::roundToInt (state.getRawParameterValue (ParamIDs::bowPhrase)->load()); }
    void choose (int item) override      { setParameterValue (state, ParamIDs::bowPhrase, (float) item); if (onChosen) onChosen(); }
    bool clickedInside (int item, juce::Point<int>) override { if (item == current() && onChosen) onChosen(); return false; }
    juce::String nameOf (int item) const override { return dsp::kBowPhrases[item].name; }
    void paintItem (juce::Graphics& g, int item, float width, float height, bool isCurrent, bool) override
    {
        const auto& t = dsp::kBowPhrases[item];
        print (g, t.name, 12.0f, 19.0f, letters (Size::body, isCurrent ? Weight::semibold : Weight::regular), Colours::print, Align::left, width - 24.0f);
        print (g, juce::String (dsp::kBowGenreNames[t.genre]) + ", " + juce::String (t.ownBars()) + (t.ownBars() == 1 ? " bar" : " bars") + ", " + juce::String ((int) t.bpm) + " BPM", 12.0f, 37.0f, letters (Size::small), isCurrent ? Colours::print : Colours::soft, Align::left, width - 24.0f);
        if (isCurrent && played >= 0.0f) { g.setGradientFill (heat ({}, { width * played, 0.0f })); g.fillRect (0.0f, height - 3.0f, width * played, 3.0f); }
    }
    APVTS& state;
    float played = -1.0f;
};

//==============================================================================
/** The instrument. */
class PlayPage::Picture : public juce::Component
{
public:
    explicit Picture (PelimanniProcessor& p) : processor (p) { setInterceptsMouseClicks (false, false); }

    void tick (int instrument)
    {
        const auto next = modelOf (instrument);
        bool any = false, changed = next != model; model = next;
        std::array<bool, 128> now {};
        for (int k = 0; k < 128; ++k) { now[(size_t) k] = processor.isKeySounding (k); any = any || now[(size_t) k]; }
        if (now != lit) { lit = now; changed = true; }
        // The bellows go out while it sounds, turn when they are wide, and stay where they are in a rest.
        speed += ((any ? 1.0f : 0.0f) - speed) * (any ? 0.25f : 0.12f);
        if (speed > 0.02f && kCuts[model].to > 0)
        {
            wide += (opens ? 1.0f : -1.0f) * 0.9f * speed; if (wide > 70.0f) opens = false; if (wide < -40.0f) opens = true;
            changed = true;
        }
        waits = waits || changed;                              // (fifteen pictures a second are enough for bellows)
        if ((++frame & 1) == 0 && waits) { waits = false; repaint(); }
    }

    void paint (juce::Graphics& g) override
    {
        g.addTransform (juce::AffineTransform::scale ((float) getWidth() / 880.0f));          // (all of it is drawn in the units of the pictures)
        const float scale = g.getInternalContext().getPhysicalPixelScaleFactor();
        const int w = juce::roundToInt (880.0f * scale), h = juce::roundToInt (400.0f * scale);
        if (shownModel != model || shown.getWidth() != w) { shown = pictures->get (model).rescaled (w, h, juce::Graphics::highResamplingQuality); shownModel = model; }
        const auto cut = kCuts[model]; g.setOpacity (1.0f);
        const auto part = [&] (float from, float to, float x0, float x1)
        {
            const int a = juce::roundToInt (from * scale), b = juce::roundToInt (to * scale); if (b <= a) return;
            g.drawImageTransformed (shown.getClippedImage ({ a, 0, b - a, h }), juce::AffineTransform::scale ((x1 - x0) / (float) (b - a), 1.0f / scale).translated (x0, 0.0f));
        };
        if (cut.to == 0) part (0.0f, 880.0f, 0.0f, 880.0f);
        else
        {
            const float l = -0.25f * wide, r = 0.75f * wide;
            part ((float) cut.from, (float) cut.to, (float) cut.from + l - 0.5f, (float) cut.to + r + 0.5f);
            part (0.0f, (float) cut.from, l, (float) cut.from + l);
            part ((float) cut.to, 880.0f, (float) cut.to + r, 880.0f + r);
            g.addTransform (juce::AffineTransform::translation (l, 0.0f));
        }
        for (int k = 0; k < 128; ++k) if (lit[(size_t) k]) light (g, k);
    }

private:
    void light (juce::Graphics& g, int key) const
    {
        const auto glow = [&g] (juce::Rectangle<float> r, float corner)
        {
            g.setColour (Colours::gold.withAlpha (0.30f)); g.fillRoundedRectangle (r.expanded (5.0f), corner + 5.0f);
            g.setGradientFill ({ juce::Colour (0xffffe39a), r.getTopLeft(), juce::Colour (0xffffa62e), r.getBottomRight(), false }); g.fillRoundedRectangle (r, corner);
        };
        static constexpr int kWhite[12] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 }; static constexpr bool kBlack[12] = { false, true, false, true, false, false, true, false, true, false, true, false };
        const auto folded = [key] (int low, int high) { int k = key; while (k < low) k += 12; while (k > high) k -= 12; return k - low; };
        if (model == piano || model == electric)
        {
            const int k = folded (53 - 5, 84), white = 7 * (k / 12) + kWhite[k % 12]; const float step = 356.0f / 22.0f, y = 22.0f + step * (float) white;       // (the low keys are at the chin, on top)
            if (kBlack[k % 12]) glow ({ 64.0f, y + step - 4.4f, 70.0f, 8.8f }, 3.0f); else glow ({ 22.0f, y + 1.5f, 38.0f, step - 3.0f }, 2.0f);
        }
        else if (model == melodica)
        {
            const int k = folded (53 + 7, 95), white = 7 * (k / 12) + kWhite[k % 12]; const float step = 670.0f / 21.0f, x = 105.0f + step * (float) white;
            if (kBlack[k % 12]) glow ({ x + step - 8.0f, 160.0f, 16.0f, 78.0f }, 3.0f); else glow ({ x + 3.0f, 252.0f, step - 6.0f, 46.0f }, 3.0f);
        }
        else if (model == button)
        {
            const int k = folded (48, 97), row = k % 3, at = k / 3;
            const float x = 50.0f + 25.0f * (float) (row + 1), y = 43.0f + 18.8f * (float) at + ((row + 1) % 2 != 0 ? 9.4f : 0.0f); glow ({ x - 8.0f, y - 8.0f, 16.0f, 16.0f }, 8.0f);
        }
        else if (model == square)
        {
            const bool onLeft = key < 60; const int at = folded (onLeft ? 36 : 60, onLeft ? 59 : 95) * 9 / (onLeft ? 24 : 36);
            if (onLeft) glow ({ 76.0f, 57.0f + 34.0f * (float) at, 16.0f, 12.0f }, 5.0f);
            else { g.saveState(); g.addTransform (juce::AffineTransform::translation (wide, 0.0f)); glow ({ 788.0f, 57.0f + 34.0f * (float) at, 16.0f, 12.0f }, 5.0f); g.restoreState(); }
        }
        else
        {
            static constexpr int kHoles[2][10] = { { 60, 64, 67, 72, 76, 79, 84, 88, 91, 96 }, { 62, 67, 71, 74, 77, 81, 83, 86, 89, 93 } };        // blown and drawn
            const int k = 60 + folded (60, 96); int best = 0, far = 99;
            for (const auto& way : kHoles) for (int i = 0; i < 10; ++i) if (std::abs (way[i] - k) < far) { far = std::abs (way[i] - k); best = i; }
            if (model == harp) { const float step = 56.0f; glow ({ 160.0f + step * (float) best + 9.0f, 188.0f, step - 18.0f, 48.0f }, 4.0f); }
            else               { const float step = 61.0f / 1.2f * 1.0f; glow (juce::Rectangle<float> (30.0f, 30.0f).withCentre ({ 120.0f + step * ((float) best * 1.2f + 0.5f), 212.0f }), 15.0f); }
        }
    }

    PelimanniProcessor& processor;
    juce::SharedResourcePointer<Pictures> pictures;
    juce::Image shown;
    Model model = piano, shownModel = models;
    std::array<bool, 128> lit {};
    float wide = 0.0f, speed = 0.0f;
    int frame = 0;
    bool opens = true, waits = true;
};

//==============================================================================
/** A register switch as accordions have them: mother-of-pearl, the sign with a dot for every row of reeds that speaks, and its name. */
class PlayPage::Register : public juce::Button
{
public:
    Register() : juce::Button ("Register") {}
    void set (const dsp::ReedRegister& r)
    {
        rows = r.rows; name = r.name; setTitle (name);
        juce::StringArray feet; for (const auto& [row, word] : { std::pair<int, const char*> { dsp::rD, "two octaves down" }, { dsp::rL, "an octave down" }, { dsp::rM, "at pitch" }, { dsp::rS, "a little sharp" }, { dsp::rF, "a little flat" }, { dsp::rH, "an octave up" } }) if ((rows & row) != 0) feet.add (word);
        setTooltip (name + ": reeds " + feet.joinIntoString (", ") + (r.in != 0 ? ". Some of them speak through the tone chamber" : ""));
        repaint();
    }
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        const auto r = getLocalBounds().toFloat().reduced (2.0f); const bool on = getToggleState();
        if (on) { g.setColour (Colours::gold.withAlpha (0.55f)); g.fillRoundedRectangle (r.expanded (2.0f), 8.0f); }
        const auto top = on ? juce::Colour (0xfffff3cf) : over || down ? juce::Colour (0xfffffbf2) : juce::Colour (0xfff0e7d9), foot = on ? juce::Colour (0xffffc65c) : juce::Colour (0xffcdbfae);
        g.setGradientFill ({ top, r.getTopLeft(), foot, r.getBottomLeft(), false }); g.fillRoundedRectangle (r, 6.0f);
        g.setColour (juce::Colour (0xff3a2018).withAlpha (0.55f)); g.drawRoundedRectangle (r, 6.0f, 1.0f);
        const auto ink = juce::Colour (0xff24110c); const juce::Point<float> c { r.getCentreX(), 19.0f }; const float R = 13.0f;
        g.setColour (ink); g.drawEllipse (juce::Rectangle<float> (2.0f * R, 2.0f * R).withCentre (c), 1.3f);
        for (const float d : { -R / 3.0f, R / 3.0f }) { const float half = std::sqrt (R * R - d * d); g.fillRect (c.x - half, c.y + d - 0.5f, 2.0f * half, 1.0f); }
        const auto dot = [&] (float x, float y) { g.fillEllipse (juce::Rectangle<float> (4.6f, 4.6f).withCentre ({ c.x + x, c.y + y })); };
        if ((rows & dsp::rH) != 0) dot (0.0f, -8.4f);
        if ((rows & dsp::rM) != 0) dot (0.0f, 0.0f);
        if ((rows & dsp::rF) != 0) dot (-6.6f, 0.0f);
        if ((rows & dsp::rS) != 0) dot (6.6f, 0.0f);
        if ((rows & dsp::rL) != 0) dot ((rows & dsp::rD) != 0 ? 3.2f : 0.0f, 8.4f);
        if ((rows & dsp::rD) != 0) dot (-3.2f, 8.4f);
        auto font = letters (Size::small, on ? Weight::semibold : Weight::medium); const float room = r.getWidth() - 6.0f, wide = widthOf (name, font); if (wide > room) font = font.withHorizontalScale (juce::jmax (0.78f, room / wide));
        print (g, name, c.x, 47.0f, font, ink, Align::centre, r.getWidth());
    }

private:
    int rows = 0; juce::String name;
};

//==============================================================================
PlayPage::PlayPage (PelimanniProcessor& p) : processor (p), presets (p.getPresetManager()), state (p.getState())
{
    using namespace ParamIDs;
    // ---- What to look for ------------------------------------------------------------------
    int x = 32;
    for (int i = 0; i < 6; ++i)
    {
        auto& b = add<WordButton> ({ x, 84, 10, 40 }, kKinds[i].word, WordButton::Kind::page, Size::title);
        b.setSize (b.bestWidth(), 40); b.setTooltip (kKinds[i].tip); x += b.getWidth() + 6; kinds[(size_t) i] = &b;
        b.onClick = [this, i] { kind = i; nearTo = -1; refilter(); };
    }
    auto styles = juce::StringArray { "All styles" }; styles.addArray (presets.getGenres());
    auto& styleList = add<Choice> ({ 1180, 91, 160, Grid::field }, juce::String(), styles); style = &styleList.getBox(); styleList.setFirstSoft ([this] { nearTo = -1; refilter(); });
    style->setSelectedItemIndex (0, juce::dontSendNotification);
    search = &add<TextField> ({ 1356, 90, 300, 28 }, "Search the sounds", true); search->onTextChange = [this] { nearTo = -1; refilter(); };
    favorites = &add<Lamp> ({ 1680, 90, 10, 28 }, "Favorites"); favorites->setSize (favorites->bestWidth(), 28); favorites->setTooltip ("Only the sounds with a star"); favorites->onClick = [this] { nearTo = -1; refilter(); };

    // ---- The sounds ------------------------------------------------------------------------
    word (46, 172, "Sounds", Align::left, letters (Size::title, Weight::semibold), Colours::print);
    soundCount = &add<juce::Label> ({ 230, 154, 164, 24 }); soundCount->setFont (letters (Size::small)); soundCount->setColour (juce::Label::textColourId, Colours::soft); soundCount->setJustificationType (juce::Justification::centredRight); soundCount->setBorderSize ({});
    sounds = &add<Sounds> ({ 42, 184, 356, 616 }, presets); sounds->onChosen = [this] { soundChosen(); }; sounds->onStar = [this] { refilter(); };
    like = &add<WordButton> ({ 42, 812, 160, 34 }, "More like this"); like->setTooltip ("The sounds that are closest to this one, of every kind, the closest first");
    like->onClick = [this] { const int i = presets.getCurrentIndex(); if (i < 0) return; distances = presets.distancesFrom (i); nearTo = i; refilter(); };
    auto& all = add<WordButton> ({ 238, 812, 160, 34 }, "Show all"); all.setTooltip ("Every sound of this kind again");
    all.onClick = [this] { nearTo = -1; search->clear(); style->setSelectedItemIndex (0, juce::dontSendNotification); favorites->setToggleState (false, juce::dontSendNotification); refilter(); };

    // ---- The instrument --------------------------------------------------------------------
    picture = &add<Picture> ({ 530, 166, 780, 355 }, p);
    for (int i = 0; i < (int) registers.size(); ++i)
    {
        auto& b = add<Register> ({ 480, 532, 10, 56 }); registers[(size_t) i] = &b; b.setClickingTogglesState (true); b.setRadioGroupId (0x7AD1);
        b.onClick = [this, i] { if (registers[(size_t) i]->getToggleState()) setParameterValue (state, ParamIDs::reedRegister, (float) (i + 1)); };
    }
    struct Ledge : juce::Component { Ledge() { setInterceptsMouseClicks (false, false); } void paint (juce::Graphics& g) override { if (Looks::scenic()) g.fillAll (Colours::well.withAlpha (0.86f)); } };
    ledge = &add<Ledge> ({ 606, 589, 638, 36 });      // (the floor behind the left hand's row is light)
    left = &choice (state, 616, 594, 150, reedLeft, {}, "What the keys below the split play. Standard bass: bass notes in the lower octave, chords in the upper one. Free bass: single notes");
    split = &fine (state, { 780, 594, 128, 26 }, reedSplit, "Below", "The left hand has the keys under this one", FineSetting::Style::row);
    for (int i = 0; i < (int) leftRegisters.size(); ++i)
    {
        auto& b = add<WordButton> ({ 940, 594, 10, 26 }, "", WordButton::Kind::page, Size::small); leftRegisters[(size_t) i] = &b; b.setRadioGroupId (0x7AD2);
        b.onClick = [this, i] { if (leftRegisters[(size_t) i]->getToggleState()) setParameterValue (state, ParamIDs::reedLeftRegister, (float) (i + 1)); };
    }

    // ---- Six knobs -------------------------------------------------------------------------
    const auto at = [this] (int i, const char* id, const char* name, const char* tip) { return &knob (state, kKnobX + kKnobStep * i, kKnobY, id, name, tip, Knob::Rank::main); };
    pumped = at (0, reedBellows, "Bellows", "How hard the air is moved: louder and brighter. The mod wheel moves it too");
    blown  = at (0, reedBellows, "Breath", "How hard it is blown: louder and brighter. The mod wheel moves it too");
    at (1, reedBite,    "Bite",    "How suddenly a note is there");
    musette = at (2, reedMusette, "Musette", "How far the rows of reeds are apart in pitch");
    hands   = at (2, reedHands,   "Hands",   "Two hands around the harmonica: closed they keep the treble in, open they let it out");
    at (3, reedAir,     "Air",     "How much of the bellows' or the player's breath is heard");
    at (4, reedRoom,    "Room",    "Dry and close, or at the back of a hall");
    at (5, synthLevel,  "Synth",   "The synth on the same bellows. At nothing it leaves no trace");
    about = &add<juce::Label> ({ 440, 834, 960, 24 }); about->setFont (letters (Size::body)); about->setColour (juce::Label::textColourId, Colours::soft); about->setJustificationType (juce::Justification::centred); about->setBorderSize ({}); about->setMinimumHorizontalScale (0.8f);

    // ---- The tunes -------------------------------------------------------------------------
    word (1446, 172, "Tunes that fit", Align::left, letters (Size::title, Weight::semibold), Colours::print);
    tunes = &add<Tunes> ({ 1442, 184, 356, 572 }, state); tunes->onChosen = [this] { playTune (true); };
    lamp (state, 1446, 771, bowParts[0], "Melody", "The melody of the tune");
    lamp (state, 1572, 771, bowParts[1], "Chords", "The chords of the left hand. Off: play your own under the melody");
    lamp (state, 1698, 771, bowParts[2], "Bass",   "The bass notes of the left hand");
    play = &add<WordButton> ({ 1442, 812, 108, 34 }, "Play"); play->setTooltip ("Plays the tune with no key held, in time with the song, or at its own tempo while the song stands still, until you change the tempo of the song. Another click stops it");
    play->onClick = [this] { playTune (processor.getBowshotsDeck() == 0); };
    auto& another = add<WordButton> ({ 1558, 812, 108, 34 }, "Another"); another.setTooltip ("The next tune of the list"); another.onClick = [this] { tunes->step (+1); };
    lamp (state, 1682, 815, bowOn, "On keys", "A key you hold plays the tune, in that key");

    refilter();
    timerCallback();
}

PlayPage::~PlayPage() { stopTimer(); }

void PlayPage::visibilityChanged() { if (isVisible()) { lastPreset = -2; timerCallback(); startTimerHz (30); } else stopTimer(); }

void PlayPage::refilter()
{
    const auto& all = presets.getPresets(); std::vector<int> found;
    juce::StringArray words; words.addTokens (search->getText().toLowerCase(), " ,", ""); words.removeEmptyStrings();
    const auto wanted = style->getSelectedItemIndex() > 0 ? style->getText() : juce::String(); const bool everywhere = nearTo >= 0 || ! words.isEmpty();       // (a search looks through every kind)
    for (int i = 0; i < all.size(); ++i)
    {
        const auto& p = all.getReference (i);
        if ((! everywhere && p.category != kKinds[kind].category) || (wanted.isNotEmpty() && p.genre != wanted) || (favorites->getToggleState() && ! presets.isFavourite (p))) continue;
        const auto text = (p.name + " " + p.category + " " + p.genre + " " + p.character + " " + p.description).toLowerCase(); bool fits = true;
        for (const auto& w : words) fits = fits && text.contains (w);
        if (fits) found.push_back (i);
    }
    if (nearTo >= 0 && (int) distances.size() == all.size()) { std::sort (found.begin(), found.end(), [this] (int a, int b) { return distances[(size_t) a] < distances[(size_t) b]; }); if (found.size() > 40) found.resize (40); }
    for (int i = 0; i < 6; ++i) kinds[(size_t) i]->setToggleState (! everywhere && i == kind, juce::dontSendNotification);
    soundCount->setText (nearTo >= 0 ? juce::String ("closest first") : counted ((int) found.size()) + (found.size() == 1 ? " sound" : " sounds"), juce::dontSendNotification);
    sounds->show (std::move (found));
}

/** The tune a sound brings along comes first, then others of its style, then those of the styles that go with its instrument. */
void PlayPage::fit()
{
    const int index = presets.getCurrentIndex(); const auto& all = presets.getPresets(); std::vector<int> found; int own = 0; juce::String style;
    if (juce::isPositiveAndBelow (index, all.size())) { const auto& p = all.getReference (index); own = juce::jlimit (0, dsp::kNumBowPhrases - 1, presets.phraseOf (p)); style = p.genre; }
    const auto value = [this] (const char* id) { return juce::roundToInt (state.getRawParameterValue (id)->load()); };
    const auto take = [&] (int genre) { for (int i = 0; i < dsp::kNumBowPhrases; ++i) if (dsp::kBowPhrases[i].genre == genre && std::find (found.begin(), found.end(), i) == found.end()) found.push_back (i); };
    if (own > 0) { found.push_back (own); take (dsp::kBowPhrases[own].genre); }
    for (int g = 0; g < dsp::kBowGenres; ++g) if (style == dsp::kBowGenreNames[g]) take (g);
    for (const int g : dsp::kBowStylesOf[value (ParamIDs::reedOn) > 0 ? juce::jlimit (0, dsp::kReedInstruments - 1, value (ParamIDs::reedWho)) : dsp::kReedInstruments]) { if (g < 0) break; take (g); }
    tunes->show (std::move (found));
}

void PlayPage::playTune (bool shouldPlay)
{
    processor.tryKeys ({}); processor.requestBowshotsDeck (shouldPlay ? 1 : 0);
}

/** A tune that plays goes on with the new sound. Else a chord or a note tells what it is like. */
void PlayPage::soundChosen()
{
    if (processor.getBowshotsDeck() != 0 || processor.isSongPlaying() || processor.isAnyKeyDown()) return;
    const auto& I = dsp::reedInstrumentAt (juce::jlimit (0, dsp::kReedInstruments - 1, juce::roundToInt (state.getRawParameterValue (ParamIDs::reedWho)->load())));
    int key = 60; while (key < I.low + 5) key += 12; while (key > I.high - 8) key -= 12;
    if (I.oneBreath > 0.5f) processor.tryKeys ({ key + 7 }, 3.0f); else processor.tryKeys ({ key, key + 4, key + 7 }, 3.0f);
}

void PlayPage::timerCallback()
{
    const auto value = [this] (const char* id) { return juce::roundToInt (state.getRawParameterValue (id)->load()); };
    const int now = juce::jlimit (0, dsp::kReedInstruments - 1, value (ParamIDs::reedWho)); const auto& I = dsp::reedInstrumentAt (now);
    if (now != who)
    {
        who = now;
        const int n = I.registers, wide = juce::jmin (112, 880 / juce::jmax (1, n)); int x = 920 - n * wide / 2;
        for (int i = 0; i < (int) registers.size(); ++i) { auto& b = *registers[(size_t) i]; b.setVisible (i < n && n > 1); if (i < n) { b.set (I.reg[i]); b.setBounds (x, 532, wide, 56); x += wide; } }
        const bool hasLeft = I.leftRegisters > 0; left->setVisible (hasLeft); split->setVisible (hasLeft); ledge->setVisible (hasLeft); x = 926;
        for (int i = 0; i < (int) leftRegisters.size(); ++i) { auto& b = *leftRegisters[(size_t) i]; b.setVisible (i < I.leftRegisters); if (i < I.leftRegisters) { b.setButtonText (I.left[i].name); b.setBounds (x, 594, b.bestWidth(), 26); x += b.getWidth() + 2; } }
        const bool harp = I.family == dsp::ReedFamily::harmonica; hands->setVisible (harp); musette->setVisible (! harp); const bool mouth = harp || I.family == dsp::ReedFamily::melodica; blown->setVisible (mouth); pumped->setVisible (! mouth);
    }
    for (int i = 0; i < (int) registers.size(); ++i) registers[(size_t) i]->setToggleState (i == juce::jmin (I.registers, value (ParamIDs::reedRegister)) - 1, juce::dontSendNotification);
    const bool isLeft = I.leftRegisters > 0 && value (ParamIDs::reedLeft) > 0; grey (*split, ! isLeft);
    for (int i = 0; i < (int) leftRegisters.size(); ++i) { leftRegisters[(size_t) i]->setToggleState (i == juce::jmin (I.leftRegisters, value (ParamIDs::reedLeftRegister)) - 1, juce::dontSendNotification); leftRegisters[(size_t) i]->setAlpha (isLeft ? 1.0f : dimmedAlpha()); }

    if (const auto name = presets.getCurrentName(); presets.getCurrentIndex() != lastPreset || name != lastName)
    {
        lastPreset = presets.getCurrentIndex(); lastName = name; juce::String text;
        if (juce::isPositiveAndBelow (lastPreset, presets.getPresets().size()))
        {
            const auto& p = presets.getPresets().getReference (lastPreset); text = p.description;
            for (int i = 0; i < 6; ++i) if (nearTo < 0 && search->isEmpty() && i != kind && p.category == kKinds[i].category) { kind = i; refilter(); }
        }
        about->setText (text, juce::dontSendNotification); sounds->refresh(); fit();
    }
    picture->tick (now);
    const bool plays = processor.getBowshotsDeck() != 0; play->setButtonText (plays ? "Stop" : "Play"); play->setToggleState (plays, juce::dontSendNotification);
    const auto& tune = dsp::kBowPhrases[juce::jlimit (0, dsp::kNumBowPhrases - 1, value (ParamIDs::bowPhrase))]; const float beats = processor.getBowshotsPosition();
    tunes->setPlayed (beats < 0.0f ? -1.0f : juce::jlimit (0.0f, 1.0f, beats / (float) juce::jmax (1, 4 * (int) tune.bars))); tunes->refresh();
}

} // namespace pelimanni
