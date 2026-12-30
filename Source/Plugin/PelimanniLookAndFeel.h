/*
  ==============================================================================
    Pelimanni - PelimanniLookAndFeel.h

    The sheet of rules the window is drawn by. Every colour, letter size, line
    and distance is named here by the job it does, and nothing in the window sets
    one of its own.

    There are three looks, and one of them is on in every window (Looks):

      Scene   a tanssilava, a Finnish dance pavilion: a rendered picture for each page,
              with a fire in the hearth behind the pad. The one it comes with
      Dark    flat umber, and nothing drawn that is not read or turned
      Light   the same on paper

    Dark and Light are for clarity: every word has a contrast of 7 to 1 with what is
    behind it, a word that is switched off 4.5 to 1, and a line that means something
    3 to 1 (tools/bench/contrast.py checks it). A thing that is on is never told by its
    colour alone: a lamp is filled when it is on and hollow when it is off.

    What the colours are for:

      panel   the ground everything stands on. The header has a plate of its own
      well    under graphs, lists and choices
      print   everything that is printed: words, scales, curves
      raised  what is shown or picked, or pointed at
      heat    only what is on, or sounding at this moment: ember, glow, gold, white
      red     only what calls for care: too loud, delete, panic

    One more set of colours is not the panel's own: the sixteen note colours of
    FL Studio's piano roll (Colours::note). They appear only as the small swatches
    of the legend that says how the players play each colour, so that it can be
    read against the piano roll at a glance.

    Letters: Sofia Sans Semi Condensed, embedded so the window looks the same on
    every computer, in four sizes and three weights, with figures of equal width.
    In the Scene the name of the preset and the titles are in Familjen Grotesk (both
    SIL Open Font License 1.1, Resources/Fonts/OFL-*.txt).
  ==============================================================================
*/
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <map>
#include "BinaryData.h"

namespace pelimanni
{

/** How the window looks. The numbers are not stored, the names are. */
enum class Look { scene = 0, dark, light };
inline constexpr const char* kLookNames[] = { "Scene", "Dark", "Light" };

/** Every colour of a look, by the job it does. */
struct Palette
{
    juce::Colour panel, plate, well, stripe, raised,            // the ground, the header, under graphs and lists, every other row, what is picked
                 print, soft, off,                              // names and curves; values and second words; what is switched off
                 line, rule, grid, area, bar,                   // hairlines, over a section, in a graph, under a curve, bars that can be dragged
                 gold, red,                                     // on, or sounding now; careful
                 ember, glow, white,                            // the heat around gold: its faint end, its middle, its hottest
                 knob, pointer,                                 // the face of a knob where it is not in the picture, and what points on it
                 ivory, disc, onIvory, onGold,                  // the white keys and the black ones, and what is printed on a white and on a lit one
                 name, nameFoot,                                // the synth's name, from its top to its foot
                 careful;                                       // behind the words of what calls for care, when it is pointed at
};
inline constexpr juce::uint32 kPalettes[][27] = {
    // panel      plate       well        stripe      raised      print       soft        off         line        rule        grid        area        bar         gold
    // red        ember       glow        white       knob        pointer     ivory       disc        onIvory     onGold      name        nameFoot    careful
    { 0xff12292f, 0xff5e1f16, 0xff0b1c21, 0xff12282f, 0xffa8382a, 0xfff7f0e0, 0xffd8d6c6, 0xff8fa09d, 0xff5f7f80, 0xffe6e0d2, 0xff1d3a41, 0xff1d4f57, 0xff3c7c83, 0xffffc748,
      0xffff5a3c, 0xffc4511f, 0xffff9a3c, 0xfffff0c4, 0xff22484f, 0xfff7f0e0, 0xfff7f0e0, 0xff10181a, 0xff12292f, 0xff1c1408, 0xfffff6e2, 0xffffd27a, 0xffa52a1a },
    { 0xff151d20, 0xff1e2a2e, 0xff0c1214, 0xff121a1c, 0xff8a2f22, 0xfff7f3ea, 0xffd3d6d0, 0xff95a3a4, 0xff74898c, 0xffd99a6a, 0xff27353a, 0xff1c4650, 0xff46808a, 0xffffc748,
      0xffff6a4e, 0xffc4511f, 0xffff9a3c, 0xfffff0c4, 0xff2b3a3f, 0xfff7f3ea, 0xfff1ece0, 0xff0a0e10, 0xff151d20, 0xff1c1408, 0xfffff6e2, 0xffffd27a, 0xff8f1d13 },
    { 0xfff3eee6, 0xffe4dacb, 0xfffffdf9, 0xffebe3d8, 0xffb9ddd0, 0xff1b1410, 0xff463a31, 0xff6a5d52, 0xff83715f, 0xff8a5524, 0xffdcd2c5, 0xffefcfa9, 0xffa8683a, 0xff9e4300,
      0xffc4201a, 0xffb8691a, 0xffa85200, 0xff7a2c00, 0xfffffdf9, 0xff1b1410, 0xfffffdf9, 0xff2b221c, 0xff1b1410, 0xfffffdf9, 0xff8a4a12, 0xff5e2f0a, 0xffffc2b8 } };

inline Palette paletteOf (Look look)
{
    const auto& c = kPalettes[(int) look]; const auto at = [&c] (int i) { return juce::Colour (c[i]); };
    return { at (0), at (1), at (2), at (3), at (4), at (5), at (6), at (7), at (8), at (9), at (10), at (11), at (12), at (13), at (14), at (15), at (16), at (17),
             at (18), at (19), at (20), at (21), at (22), at (23), at (24), at (25), at (26) };
}

/** Which look is on: one for the whole computer, kept beside the user's presets, and in no preset or project. Every window
    listens and builds itself anew when it changes. */
class Looks : public juce::ChangeBroadcaster
{
public:
    Looks()                                                    { const auto kept = file().loadFileAsString().trim(); for (int i = 0; i < 3; ++i) if (kept == kLookNames[i]) use ((Look) i); }
    static Look now() noexcept                                 { return look; }
    static bool scenic() noexcept                              { return look == Look::scene; }
    void set (Look wanted)
    {
        if (wanted == look) return;
        use (wanted);
        if (file().getParentDirectory().createDirectory()) file().replaceWithText (kLookNames[(int) wanted]);
        sendChangeMessage();
    }
    static const Palette& colours() noexcept                   { return palette; }

private:
    static void use (Look l)                                   { look = l; palette = paletteOf (l); }
    static juce::File file()                                   { return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Pelimanni/Look.txt"); }
    inline static Look look = Look::scene;
    inline static Palette palette = paletteOf (Look::scene);   // (message thread only, as all drawing is)
};

/** The colours of the look that is on. */
namespace Colours
{
    #define PELIMANNI_COLOUR(name) inline const juce::Colour& name = Looks::colours().name;
    PELIMANNI_COLOUR (panel)  PELIMANNI_COLOUR (plate)  PELIMANNI_COLOUR (well)   PELIMANNI_COLOUR (stripe) PELIMANNI_COLOUR (raised)
    PELIMANNI_COLOUR (print)  PELIMANNI_COLOUR (soft)   PELIMANNI_COLOUR (off)    PELIMANNI_COLOUR (line)   PELIMANNI_COLOUR (rule)
    PELIMANNI_COLOUR (grid)   PELIMANNI_COLOUR (area)   PELIMANNI_COLOUR (bar)    PELIMANNI_COLOUR (gold)   PELIMANNI_COLOUR (red)
    PELIMANNI_COLOUR (ember)  PELIMANNI_COLOUR (glow)   PELIMANNI_COLOUR (white)  PELIMANNI_COLOUR (knob)   PELIMANNI_COLOUR (pointer)
    PELIMANNI_COLOUR (ivory)  PELIMANNI_COLOUR (disc)   PELIMANNI_COLOUR (onIvory) PELIMANNI_COLOUR (onGold) PELIMANNI_COLOUR (name)
    PELIMANNI_COLOUR (nameFoot) PELIMANNI_COLOUR (careful)
    #undef PELIMANNI_COLOUR

    /** What is not heard at the moment. In the Scene it fades into the picture; the other two keep it readable. */
    inline juce::Colour dimmed (juce::Colour c)                { return Looks::scenic() ? c.withMultipliedAlpha (0.5f) : off; }

    /** The note colors of FL Studio's piano roll, first to sixteenth, for the swatches of a legend. FL Studio hands no table
        of them to a plugin, and its user can change them (they are kept with its theme), so these are a likeness of the ones
        it comes with: sixteen pale hues, a sixteenth of the wheel apart, from its green through blue, violet, red and yellow
        back towards green. What counts is the number that is printed beside a swatch. */
    inline juce::Colour note (int index)
    {
        static constexpr juce::uint32 wheel[16] = { 0xff9adba0, 0xff9adbb9, 0xff9adbd1, 0xff9accdb, 0xff9ab4db, 0xff9a9bdb, 0xffb19adb, 0xffc99adb,
                                                    0xffdb9ad5, 0xffdb9abc, 0xffdb9aa3, 0xffdba89a, 0xffdbc19a, 0xffdbda9a, 0xffc4db9a, 0xffacdb9a };
        return juce::Colour (wheel[index & 15]);
    }
}

/** Distances, in units of the 1840 x 880 design. Everything stands on multiples of eight. */
namespace Grid
{
    inline constexpr int margin = 40, gap = 40, column = 80;
    inline constexpr int header = 72;                   // height of the header
    inline constexpr int field = 26, named = 44;        // a choice, and one with its name above it
    inline constexpr float hair = 1.5f;                 // the lines that are printed
}

//==============================================================================
/** The rooms of the Scene, one for each page, shared while any window is open: a tanssilava behind the Play page, its painted boards
    behind the others (tools/look/pavilion.py). Only what the screen needs is kept: the pictures are larger. */
class Rooms
{
public:
    enum Which { synth = 0, fx, runs, presets, play, count };        // (the pages, in their order)

    /** Draws one, so that its left upper corner is that of the design. Drawing it is copying, but for the first time at a size. */
    void draw (juce::Graphics& g, int which)
    {
        const float scale = g.getInternalContext().getPhysicalPixelScaleFactor();
        auto& room = rooms[(size_t) juce::jlimit (0, (int) count - 1, which)];
        const int w = juce::roundToInt (1840.0f * scale), h = juce::roundToInt (880.0f * scale);
        if (room.getWidth() != w || room.getHeight() != h) room = unpacked (which).rescaled (w, h, juce::Graphics::highResamplingQuality);
        g.setOpacity (1.0f);
        g.drawImageTransformed (room, juce::AffineTransform::scale (1.0f / scale));
    }

private:
    const juce::Image& unpacked (int which)                     // (the last one stays, for a window that is being pulled larger)
    {
        if (which == last && ! picture.isNull()) return picture;
        const std::pair<const char*, int> files[count] = {
            { BinaryData::synth_jpg, BinaryData::synth_jpgSize }, { BinaryData::fx_jpg, BinaryData::fx_jpgSize }, { BinaryData::runs_jpg, BinaryData::runs_jpgSize },
            { BinaryData::presets_jpg, BinaryData::presets_jpgSize }, { BinaryData::play_jpg, BinaryData::play_jpgSize } };
        last = which;
        return picture = juce::ImageFileFormat::loadFrom (files[which].first, (size_t) files[which].second);
    }
    std::array<juce::Image, count> rooms;
    juce::Image picture;
    int last = -1;
};

/** A place sunk into the ground, for graphs and choices: in the Scene with its upper edge in the shade, in the others with a line round it. */
inline void sunk (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour colour)
{
    g.setColour (colour.withMultipliedAlpha (Looks::scenic() ? 0.72f : 1.0f));
    g.fillRect (r);
    if (! Looks::scenic()) { g.setColour (Colours::line); g.drawRect (r, 1.0f); return; }
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRect (r.withHeight (2.0f));
    g.setColour (Colours::line.withAlpha (0.45f));
    g.fillRect (r.withTop (r.getBottom() - 1.0f));
}

inline void sunk (juce::Graphics& g, juce::Rectangle<float> r) { sunk (g, r, Colours::well); }

/** Metal out of the fire, from its faint end to its hottest. */
inline juce::ColourGradient heat (juce::Point<float> faint, juce::Point<float> hottest, float alpha = 1.0f)
{
    juce::ColourGradient c (Colours::ember.withAlpha (alpha), faint, Colours::white.withAlpha (alpha), hottest, false);
    c.addColour (0.5, Colours::glow.withAlpha (alpha));
    c.addColour (0.8, Colours::gold.withAlpha (alpha));
    return c;
}
/** The same under a curve: hot along the top, gone at the bottom. */
inline juce::ColourGradient heatUnder (float top, float bottom)
{
    juce::ColourGradient c (Colours::glow.withAlpha (0.62f), 0.0f, top, Colours::area.withAlpha (0.10f), 0.0f, bottom, false);
    c.addColour (0.45, Colours::ember.withAlpha (0.42f));
    return c;
}

enum class Size   { small = 0, body, title, name };     // 15, 17, 22 and 40 units
enum class Weight { regular = 0, medium, semibold };

/** The embedded typefaces and the twelve fonts made of them, loaded once and shared while any window is open. */
struct Typefaces
{
    static juce::Typeface::Ptr load (const char* data, int size) { return juce::Typeface::createSystemTypefaceFor (data, (size_t) size); }

    std::array<juce::Typeface::Ptr, 3> faces { load (BinaryData::SofiaSansSemiCondensedRegular_ttf,  BinaryData::SofiaSansSemiCondensedRegular_ttfSize),
                                               load (BinaryData::SofiaSansSemiCondensedMedium_ttf,   BinaryData::SofiaSansSemiCondensedMedium_ttfSize),
                                               load (BinaryData::SofiaSansSemiCondensedSemiBold_ttf, BinaryData::SofiaSansSemiCondensedSemiBold_ttfSize) };
    juce::Typeface::Ptr title { load (BinaryData::FamiljenGroteskBold_ttf, BinaryData::FamiljenGroteskBold_ttfSize) };
    std::vector<juce::Font> plain, scenic;      // size by size, three weights each

    Typefaces()
    {
        for (const float em : { 15.0f, 17.0f, 22.0f, 40.0f })
            for (auto& f : faces)
            {
                const auto make = [em] (const juce::Typeface::Ptr& face) { return juce::Font (juce::FontOptions (face).withPointHeight (em).withFeatureEnabled (juce::FontFeatureTag ("tnum"))); };   // (figures of equal width)
                plain.push_back (make (f));
                scenic.push_back (make (em > 20.0f ? title : f));
            }
    }
};

inline juce::Font letters (Size size, Weight weight = Weight::regular)
{
    juce::SharedResourcePointer<Typefaces> t;
    return (Looks::scenic() ? t->scenic : t->plain)[(size_t) size * 3 + (size_t) weight];
}
/** The face of the name, for the few words that are written as it is. */
inline juce::Font nameLetters (float height)
{
    juce::SharedResourcePointer<Typefaces> t;
    return juce::Font (juce::FontOptions (t->title).withPointHeight (height));
}

inline float widthOf (const juce::String& text, const juce::Font& font) { return juce::GlyphArrangement::getStringWidth (font, text); }

/** A value as it is printed: with a real minus sign, a real times sign, and the sides of a pan as words. */
inline juce::String printed (const juce::String& value)
{
    if (value == "C") return "Center";
    if (value.startsWith ("L ") || value.startsWith ("R ")) return (value[0] == 'L' ? "Left " : "Right ") + value.substring (2);
    auto t = value.startsWithChar ('-') ? juce::String::charToString (0x2212) + value.substring (1) : value;
    return t.endsWith (" x") ? t.dropLastCharacters (1) + juce::String::charToString (0xd7) : t;
}

/** A number of things: 1,080. */
inline juce::String counted (int n) { return n < 1000 ? juce::String (n) : juce::String (n / 1000) + "," + juce::String (n % 1000).paddedLeft ('0', 3); }

enum class Align { left, centre, right };

/** Prints one line of text. x is where it starts, has its middle or ends, on its baseline. What is wider than room ends in dots. */
inline void print (juce::Graphics& g, const juce::String& text, float x, float baseline, const juce::Font& font, juce::Colour colour,
                   Align align = Align::left, float room = 4000.0f)
{
    if (text.isEmpty()) return;
    const float left = align == Align::left ? x : align == Align::right ? x - room : x - room * 0.5f;
    g.setFont (font);
    g.setColour (colour);
    g.drawText (text, juce::Rectangle<float> (left, baseline - font.getAscent(), room, font.getHeight()),
                align == Align::left ? juce::Justification::topLeft : align == Align::right ? juce::Justification::topRight : juce::Justification::centredTop, true);
}

inline void hairline (juce::Graphics& g, float x0, float x1, float y, juce::Colour colour = Colours::line)
{
    g.setColour (colour);
    g.fillRect (x0, y - Grid::hair * 0.5f, x1 - x0, Grid::hair);
}

/** An open angle: a list that opens (pointing down), a step back (left) or on (right). */
enum class Towards { down, left, right, up };
inline void chevron (juce::Graphics& g, juce::Point<float> at, float half, Towards towards, juce::Colour colour, float thickness = 1.8f)
{
    juce::Path p;
    p.startNewSubPath (-half, -half * 0.5f);
    p.lineTo (0.0f, half * 0.5f);
    p.lineTo (half, -half * 0.5f);
    const float turn = towards == Towards::down ? 0.0f : towards == Towards::left ? 0.25f : towards == Towards::up ? 0.5f : 0.75f;
    g.setColour (colour);
    g.strokePath (p, juce::PathStrokeType (thickness), juce::AffineTransform::rotation (turn * juce::MathConstants<float>::twoPi).translated (at));
}

/** The lamp of a switch: hot when it is on, an empty ring when it is off. */
inline void lamp (juce::Graphics& g, juce::Point<float> at, bool on, bool pointedAt, float radius = 7.0f)
{
    const auto r = juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (at);
    if (on && Looks::scenic())                                 // a drop of hot metal
    {
        juce::ColourGradient drop (Colours::white, at, Colours::glow, at.translated (radius, 0.0f), true);
        drop.addColour (0.55, Colours::gold);
        g.setGradientFill (drop);
        g.fillEllipse (r);
        return;
    }
    if (on) { g.setColour (Colours::gold); g.fillEllipse (r); }
    g.setColour (on || pointedAt ? Colours::print : Colours::soft);
    g.drawEllipse (r.reduced (0.9f), 1.8f);
}

/** The sign, in one color. */
inline void drawSign (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour colour)
{
    // An accordion drawn open: two cases and five folds, all turned about a point far under them (tools/make_brand.py has the same).
    const auto at = [r] (float angle, float radius, float aside)
    {
        const float a = juce::degreesToRadians (angle);
        return juce::Point<float> (r.getX() + r.getWidth() * (0.5f + (radius * std::sin (a) + aside * std::cos (a)) / 9.5f),
                                   r.getY() + r.getHeight() * (0.5f + (8.35f - radius * std::cos (a) + aside * std::sin (a)) / 9.5f));
    };
    juce::Path p;
    const auto piece = [&p] (juce::Point<float> a, juce::Point<float> b, juce::Point<float> c, juce::Point<float> d) { p.addQuadrilateral (a.x, a.y, b.x, b.y, c.x, c.y, d.x, d.y); };
    for (const float side : { -1.0f, 1.0f }) piece (at (side * 14.5f, 5.5f, side * 0.1f), at (side * 14.5f, 11.25f, side * 0.1f), at (side * 14.5f, 11.25f, side * 1.95f), at (side * 14.5f, 5.5f, side * 1.95f));
    for (int i = 0; i < 5; ++i) { const float a = -13.0f + 5.2f * ((float) i + 0.2f), b = a + 3.12f; piece (at (a, 5.8f, 0.0f), at (a, 11.0f, 0.0f), at (b, 11.0f, 0.0f), at (b, 5.8f, 0.0f)); }
    g.setColour (colour);
    g.fillPath (p);
}

/** The name, drawn after the letters of Dela Gothic One (SIL Open Font License 1.1), 182 units wide and 39 high at scale 1, standing on its baseline. */
inline void drawName (juce::Graphics& g, juce::Point<float> baselineLeft, float scale)
{
    static const juce::Path name = []
    {
        juce::Path p; p.restoreFromString (
            "a m 494 -725 q 693 -725 771 -654.5 q 849 -584 849 -456 q 849 -368 818 -306.5 q 787 -245 709 -210.5 q 631 -176 494 -176 l 286 -176 l 286 0 l 40 0 q 48 "
            "-194 48 -363 q 48 -532 40 -726 l 286 -726 l 286 -725 z m 424 -369 q 507 -369 548.5 -375.5 q 590 -382 606.5 -399 q 623 -416 623 -449 q 623 -482 607.5 "
            "-498.5 q 592 -515 550.5 -521 q 509 -527 424 -527 l 286 -527 l 286 -369 z m 1444 -250 l 1118 -250 q 1126 -206 1157.5 -178.5 q 1189 -151 1247 -151 q "
            "1289 -151 1326 -167.5 q 1363 -184 1385 -214 q 1452 -181 1563 -143 q 1532 -73 1450.5 -31.5 q 1369 10 1238 10 q 1068 10 986.5 -68.5 q 905 -147 905 -275 "
            "q 905 -400 986 -478 q 1067 -556 1238 -556 q 1340 -556 1415 -522 q 1490 -488 1530 -427.5 q 1570 -367 1570 -289 q 1570 -263 1568 -250 z m 1125 -334 l "
            "1361 -334 q 1349 -366 1322 -385.5 q 1295 -405 1252 -405 q 1202 -405 1170 -386 q 1138 -367 1125 -334 z m 1860 -216 q 1860 -67 1862 0 l 1626 0 l 1627 "
            "-113 q 1629 -299 1629 -400 q 1629 -496 1627 -672 l 1626 -780 l 1862 -780 q 1860 -638 1860 -548 q 1860 -448 1861 -400 q 1860 -340 1860 -216 z m 1938 "
            "-717 q 1938 -766 1968.5 -798 q 1999 -830 2062 -830 q 2122 -830 2154 -797.5 q 2186 -765 2186 -717 q 2186 -667 2155 -636 q 2124 -605 2062 -605 q 1999 "
            "-605 1968.5 -636 q 1938 -667 1938 -717 z m 1946 0 q 1953 -161 1953 -266 q 1953 -391 1945 -546 l 2185 -546 q 2177 -397 2177 -266 q 2177 -156 2184 0 z "
            "m 3037 0 q 3045 -131 3045 -271 q 3045 -316 3022.5 -341.5 q 3000 -367 2963 -367 q 2929 -367 2904.5 -337 q 2880 -307 2880 -250 l 2880 -251 q 2880 -74 "
            "2885 0 l 2660 0 q 2666 -147 2666 -271 q 2666 -315 2644.5 -341 q 2623 -367 2590 -367 q 2555 -367 2531.5 -337.5 q 2508 -308 2504 -257 q 2502 -181 2502 "
            "-149 q 2502 -81 2506 0 l 2267 0 q 2275 -144 2275 -272 q 2275 -400 2267 -546 q 2333 -543 2368 -543 q 2405 -543 2469 -546 l 2499 -398 q 2522 -479 2572 "
            "-517.5 q 2622 -556 2687 -556 q 2765 -556 2814.5 -513 q 2864 -470 2876 -401 q 2899 -472 2953 -514 q 3007 -556 3076 -556 q 3166 -556 3217 -495.5 q 3268 "
            "-435 3268 -330 l 3268 -164 q 3268 -51 3270 0 z m 3987 -166 q 3987 -132 3995 -118 q 4003 -104 4027 -98 l 4023 -4 q 3991 1 3967.5 3 q 3944 5 3905 5 q "
            "3819 5 3791 -33.5 q 3763 -72 3763 -132 l 3763 -157 q 3734 -75 3678.5 -35 q 3623 5 3537 5 q 3437 5 3386.5 -35 q 3336 -75 3336 -154 q 3336 -219 3379 "
            "-256 q 3422 -293 3512 -307 q 3436 -361 3360 -401 q 3420 -477 3497 -516.5 q 3574 -556 3684 -556 q 3838 -556 3912.5 -489.5 q 3987 -423 3987 -285 z m "
            "3545 -312 q 3605 -319 3695 -319 q 3732 -319 3747 -328 q 3762 -337 3762 -351 q 3762 -363 3747 -371.5 q 3732 -380 3705 -380 q 3654 -380 3615 -363 q "
            "3576 -346 3545 -312 z m 3763 -236 l 3763 -262 q 3739 -250 3710 -243.5 q 3681 -237 3640 -231 l 3604 -225 q 3548 -214 3548 -187 q 3548 -158 3600 -158 q "
            "3656 -158 3701 -179.5 q 3746 -201 3763 -236 z m 4463 0 q 4469 -147 4469 -271 q 4469 -315 4447.5 -341 q 4426 -367 4393 -367 q 4360 -367 4337 -337.5 q "
            "4314 -308 4310 -257 q 4308 -181 4308 -149 q 4308 -81 4312 0 l 4073 0 q 4081 -144 4081 -272 q 4081 -400 4073 -546 q 4139 -543 4174 -543 q 4211 -543 "
            "4275 -546 l 4304 -399 q 4327 -479 4376 -517.5 q 4425 -556 4490 -556 q 4550 -556 4594 -529.5 q 4638 -503 4660.5 -458 q 4683 -413 4683 -357 l 4683 -213 "
            "q 4683 -80 4688 0 z m 5144 0 q 5150 -147 5150 -271 q 5150 -315 5128.5 -341 q 5107 -367 5074 -367 q 5041 -367 5018 -337.5 q 4995 -308 4991 -257 q 4989 "
            "-181 4989 -149 q 4989 -81 4993 0 l 4754 0 q 4762 -144 4762 -272 q 4762 -400 4754 -546 q 4820 -543 4855 -543 q 4892 -543 4956 -546 l 4985 -399 q 5008 "
            "-479 5057 -517.5 q 5106 -556 5171 -556 q 5231 -556 5275 -529.5 q 5319 -503 5341.5 -458 q 5364 -413 5364 -357 l 5364 -213 q 5364 -80 5369 0 z m 5445 "
            "-717 q 5445 -766 5475.5 -798 q 5506 -830 5569 -830 q 5629 -830 5661 -797.5 q 5693 -765 5693 -717 q 5693 -667 5662 -636 q 5631 -605 5569 -605 q 5506 "
            "-605 5475.5 -636 q 5445 -667 5445 -717 z m 5453 0 q 5460 -161 5460 -266 q 5460 -391 5452 -546 l 5692 -546 q 5684 -397 5684 -266 q 5684 -156 5691 0 z ");
        p.applyTransform (juce::AffineTransform::scale (juce::jmin (184.0f / p.getBounds().getWidth(), 38.0f / p.getBounds().getHeight())));
        return p;
    }();
    const auto place = juce::AffineTransform::scale (scale).translated (baselineLeft);
    if (Looks::scenic()) { g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillPath (name, place.translated (0.0f, 1.6f)); }
    g.setGradientFill ({ Colours::name, baselineLeft.translated (0.0f, -30.0f * scale), Colours::nameFoot, baselineLeft, false });
    g.fillPath (name, place);
}

//==============================================================================
/** JUCE's own parts (menus, lists, text fields, tool tips, dialogs, the standalone's window) drawn by the same rules. */
class PelimanniLookAndFeel : public juce::LookAndFeel_V4
{
public:
    PelimanniLookAndFeel()                                              { takeColours(); }

    /** Takes the colours of the look that is on. */
    void takeColours()
    {
        setColourScheme ({ Colours::panel, Colours::well, Colours::well, Colours::line, Colours::print, Colours::raised, Colours::print, Colours::raised, Colours::print });
        const auto none = juce::Colours::transparentBlack;
        const std::pair<int, juce::Colour> colours[] = {
            { juce::ResizableWindow::backgroundColourId, Colours::panel },         { juce::Label::textColourId, Colours::print },
            { juce::ComboBox::backgroundColourId, Colours::well },                 { juce::ComboBox::outlineColourId, none },
            { juce::ComboBox::focusedOutlineColourId, none },                      { juce::ComboBox::textColourId, Colours::print },
            { juce::ComboBox::arrowColourId, Colours::soft },                      { juce::PopupMenu::backgroundColourId, Colours::well },
            { juce::PopupMenu::textColourId, Colours::print },                     { juce::PopupMenu::headerTextColourId, Colours::soft },
            { juce::PopupMenu::highlightedBackgroundColourId, Colours::raised },   { juce::PopupMenu::highlightedTextColourId, Colours::print },
            { juce::TextButton::buttonColourId, Colours::well },                   { juce::TextButton::buttonOnColourId, Colours::raised },
            { juce::TextButton::textColourOffId, Colours::print },                 { juce::TextButton::textColourOnId, Colours::print },
            { juce::ToggleButton::textColourId, Colours::print },                  { juce::ToggleButton::tickColourId, Colours::gold },
            { juce::ToggleButton::tickDisabledColourId, Colours::soft },           { juce::AlertWindow::backgroundColourId, Colours::panel },
            { juce::AlertWindow::textColourId, Colours::print },                   { juce::AlertWindow::outlineColourId, Colours::line },
            { juce::TextEditor::backgroundColourId, Colours::well },               { juce::TextEditor::textColourId, Colours::print },
            { juce::TextEditor::highlightColourId, Colours::raised },              { juce::TextEditor::highlightedTextColourId, Colours::print },
            { juce::TextEditor::outlineColourId, Colours::line },                  { juce::TextEditor::focusedOutlineColourId, Colours::print },
            { juce::CaretComponent::caretColourId, Colours::print },               { juce::ListBox::backgroundColourId, Colours::well },
            { juce::ListBox::outlineColourId, none },                              { juce::ListBox::textColourId, Colours::print },
            { juce::ScrollBar::thumbColourId, Colours::line },                     { juce::ScrollBar::trackColourId, none },
            { juce::Slider::thumbColourId, Colours::print },                       { juce::Slider::trackColourId, Colours::soft },
            { juce::Slider::backgroundColourId, Colours::line },                   { juce::Slider::textBoxTextColourId, Colours::print },
            { juce::Slider::textBoxOutlineColourId, none },                        { juce::Slider::textBoxBackgroundColourId, none },
            { juce::TooltipWindow::backgroundColourId, Colours::print },           { juce::TooltipWindow::textColourId, Colours::panel } };
        for (auto& [id, colour] : colours) setColour (id, colour);
    }

    /** Every font that names no typeface of its own (menus, dialogs) gets the embedded one. */
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font& f) override
    {
        if (f.getTypefaceName() == juce::Font::getDefaultSansSerifFontName())
            if (auto t = faces->faces[f.isBold() ? 2 : 0])
                return t;
        return LookAndFeel_V4::getTypefaceForFont (f);
    }

    std::unique_ptr<juce::DropShadower> createDropShadowerForComponent (juce::Component&) override { return nullptr; }

    //==============================================================================
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& base, bool over, bool down) override
    {
        g.setColour (over || down || b.getToggleState() ? Colours::raised : base);
        g.fillRect (b.getLocalBounds());
    }
    juce::Font getTextButtonFont (juce::TextButton&, int) override     { return letters (Size::body, Weight::medium); }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool) override
    {
        const float middle = (float) b.getHeight() * 0.5f;
        lamp (g, { 7.0f, middle }, b.getToggleState(), over);
        const auto font = letters (Size::body, Weight::regular);
        print (g, b.getButtonText(), 22.0f, middle + 6.0f, font, b.isEnabled() ? Colours::print : Colours::soft, Align::left, (float) b.getWidth() - 22.0f);
    }

    //==============================================================================
    void drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box) override
    {
        const bool lit = box.isEnabled() && (box.isMouseOver (true) || box.isPopupActive());
        const bool inTable = isBare (box);
        const auto place = juce::Rectangle<int> (width, height).toFloat();
        if (! inTable) sunk (g, place, lit ? Colours::raised : Colours::well);
        else if (lit) { g.setColour (Colours::raised); g.fillRect (place); }
        if (lit || ! inTable)
            chevron (g, { (float) width - (inTable ? 10.0f : 14.0f), (float) height * 0.5f }, inTable ? 4.0f : 5.0f, Towards::down, lit ? Colours::print : Colours::soft);
    }
    juce::Font getComboBoxFont (juce::ComboBox& box) override          { return letters (isBare (box) ? Size::small : Size::body); }
    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBorderSize ({ 0, 8, 0, 0 });
        label.setBounds (0, 0, box.getWidth() - (isBare (box) ? 16 : 24), box.getHeight());
        label.setFont (getComboBoxFont (box));
        label.setMinimumHorizontalScale (1.0f);
    }
    void drawLabel (juce::Graphics& g, juce::Label& label) override
    {
        g.fillAll (label.findColour (juce::Label::backgroundColourId));
        if (label.isBeingEdited()) return;
        const auto area = label.getBorderSize().subtractedFrom (label.getLocalBounds());
        g.setColour (label.findColour (juce::Label::textColourId).withMultipliedAlpha (label.isEnabled() ? 1.0f : 0.6f));
        g.setFont (getLabelFont (label));
        g.drawText (label.getText(), area, label.getJustificationType(), true);       // (one size: what is too long ends in dots)
    }

    //==============================================================================
    juce::Font getPopupMenuFont() override                             { return letters (Size::body); }
    int  getPopupMenuBorderSize() override                             { return 8; }
    void drawPopupMenuBackground (juce::Graphics& g, int width, int height) override
    {
        g.fillAll (Colours::well);
        g.setColour (Colours::line);
        g.drawRect (0, 0, width, height, 1);
    }
    void drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator, bool isActive, bool isHighlighted, bool isTicked,
                            bool hasSubMenu, const juce::String& text, const juce::String& shortcut, const juce::Drawable*, const juce::Colour*) override
    {
        const auto r = area.toFloat();
        if (isSeparator) { hairline (g, r.getX() + 8.0f, r.getRight() - 8.0f, r.getCentreY()); return; }
        if (isHighlighted && isActive) { g.setColour (Colours::raised); g.fillRect (area.reduced (1, 0)); }
        if (isTicked) lamp (g, { r.getX() + 16.0f, r.getCentreY() }, true, false, 5.0f);
        const auto colour = isActive ? Colours::print : Colours::line;
        print (g, text, r.getX() + 30.0f, r.getCentreY() + 6.0f, getPopupMenuFont(), colour, Align::left, r.getWidth() - 46.0f);
        if (hasSubMenu) chevron (g, { r.getRight() - 14.0f, r.getCentreY() }, 5.0f, Towards::right, isHighlighted ? Colours::print : Colours::soft);
        if (shortcut.isNotEmpty()) print (g, shortcut, r.getRight() - 12.0f, r.getCentreY() + 6.0f, letters (Size::small), Colours::soft, Align::right);
    }
    void drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& name) override
    {
        print (g, name, (float) area.getX() + 12.0f, (float) area.getBottom() - 8.0f, letters (Size::small), Colours::soft);
    }
    void getIdealPopupMenuItemSize (const juce::String& text, bool isSeparator, int, int& width, int& height) override
    {
        height = isSeparator ? 9 : 28;
        width  = isSeparator ? 60 : juce::roundToInt (widthOf (text, getPopupMenuFont())) + 58;
    }
    void drawPopupMenuUpDownArrow (juce::Graphics& g, int width, int height, bool up) override
    {
        g.setColour (Colours::well);
        g.fillRect (1, 0, width - 2, height);
        chevron (g, { (float) width * 0.5f, (float) height * 0.5f }, 5.0f, up ? Towards::up : Towards::down, Colours::print);
    }

    //==============================================================================
    void fillTextEditorBackground (juce::Graphics& g, int, int, juce::TextEditor& e) override { g.fillAll (e.findColour (juce::TextEditor::backgroundColourId)); }
    void drawTextEditorOutline (juce::Graphics& g, int width, int height, juce::TextEditor& e) override
    {
        hairline (g, 0.0f, (float) width, (float) height - 1.0f, e.hasKeyboardFocus (true) && ! e.isReadOnly() ? Colours::print : e.isMouseOver (true) ? Colours::soft : Colours::line);
    }

    int  getDefaultScrollbarWidth() override                           { return 14; }
    int  getMinimumScrollbarThumbSize (juce::ScrollBar&) override      { return 32; }
    void drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int width, int height, bool vertical, int start, int size, bool over, bool down) override
    {
        if (size <= 0) return;
        const auto thumb = vertical ? juce::Rectangle<int> (x + width / 2 - 3, y + start, 6, size) : juce::Rectangle<int> (x + start, y + height / 2 - 3, size, 6);
        g.setColour (over || down ? Colours::soft : Colours::line);
        g.fillRect (thumb);
    }

    void drawCornerResizer (juce::Graphics& g, int w, int h, bool over, bool dragging) override
    {
        g.setColour (over || dragging ? Colours::print : Colours::line);
        for (const float at : { 0.2f, 0.5f, 0.8f }) g.drawLine ((float) w * at, (float) h, (float) w, (float) h * at, 1.5f);
    }

    //==============================================================================
    /** Tool tips are paper labels: dark on cream. */
    juce::Rectangle<int> getTooltipBounds (const juce::String& tip, juce::Point<int> at, juce::Rectangle<int> parentArea) override
    {
        const auto layout = tipLayout (tip);
        const int w = (int) std::ceil (layout.getWidth()) + 20, h = (int) std::ceil (layout.getHeight()) + 14;
        return juce::Rectangle<int> (at.x > parentArea.getCentreX() ? at.x - (w + 12) : at.x + 20, at.y > parentArea.getCentreY() ? at.y - (h + 8) : at.y + 16, w, h)
                   .constrainedWithin (parentArea);
    }
    void drawTooltip (juce::Graphics& g, const juce::String& tip, int width, int height) override
    {
        g.fillAll (Colours::print);
        tipLayout (tip).draw (g, juce::Rectangle<int> (width, height).toFloat().reduced (10.0f, 6.0f));
    }

    //==============================================================================
    juce::Font getLabelFont (juce::Label& label) override
    {
        return label.getFont().getTypefaceName() == juce::Font::getDefaultSansSerifFontName() ? letters (Size::body) : label.getFont();
    }
    juce::Font getAlertWindowTitleFont() override                      { return letters (Size::title, Weight::semibold); }
    juce::Font getAlertWindowMessageFont() override                    { return letters (Size::body); }
    juce::Font getAlertWindowFont() override                           { return letters (Size::body); }

    //==============================================================================
    // The window of the standalone app and of its audio settings.
    void drawDocumentWindowTitleBar (juce::DocumentWindow& window, juce::Graphics& g, int w, int h, int, int, const juce::Image*, bool) override
    {
        g.fillAll (Colours::well);
        print (g, window.getName(), (float) w * 0.5f, (float) h * 0.5f + 5.0f, letters (Size::small, Weight::medium), window.isActiveWindow() ? Colours::print : Colours::soft, Align::centre);
    }
    void fillResizableWindowBackground (juce::Graphics& g, int, int, const juce::BorderSize<int>&, juce::ResizableWindow&) override { g.fillAll (Colours::well); }
    void drawResizableFrame (juce::Graphics&, int, int, const juce::BorderSize<int>&) override {}

    juce::Button* createDocumentWindowButton (int type) override
    {
        struct WindowButton : juce::Button
        {
            WindowButton (const juce::String& name, int t) : juce::Button (name), type (t) {}
            void paintButton (juce::Graphics& g, bool over, bool down) override
            {
                const bool closes = type == juce::DocumentWindow::closeButton;
                g.fillAll (! (over || down) ? Colours::well : closes ? Colours::red : Colours::raised);
                g.setColour (Colours::print);
                const auto r = getLocalBounds().toFloat().withSizeKeepingCentre (10.0f, 10.0f);
                if (type == juce::DocumentWindow::minimiseButton) g.drawLine (r.getX(), r.getCentreY(), r.getRight(), r.getCentreY(), Grid::hair);
                else if (! closes) g.drawRect (r, Grid::hair);
                else
                {
                    g.drawLine ({ r.getTopLeft(), r.getBottomRight() }, Grid::hair);
                    g.drawLine ({ r.getBottomLeft(), r.getTopRight() }, Grid::hair);
                }
            }
            const int type;
        };
        return new WindowButton (type == juce::DocumentWindow::closeButton ? "Close" : type == juce::DocumentWindow::minimiseButton ? "Minimize" : "Maximize", type);
    }

private:
    /** A choice in the rows of a table: no field, smaller letters. */
    static bool isBare (juce::ComboBox& box)                           { return box.findColour (juce::ComboBox::backgroundColourId).isTransparent(); }

    static juce::TextLayout tipLayout (const juce::String& tip)
    {
        juce::AttributedString s;
        s.setJustification (juce::Justification::topLeft);
        s.append (tip, letters (Size::small, Weight::medium), Colours::panel);
        juce::TextLayout layout;
        layout.createLayoutWithBalancedLineLengths (s, 360.0f);
        return layout;
    }

    juce::SharedResourcePointer<Typefaces> faces;
};

} // namespace pelimanni
