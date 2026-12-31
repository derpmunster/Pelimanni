/*
  ==============================================================================
    Pelimanni - Tests/FrozenLists.h

    The order that songs rely on, frozen on 2026-12-31. A host keeps automation
    by the parameter's position in its list, and a value as a share of the whole
    list (entry 2 of 5 is 0.5); projects and presets keep the number of an entry.
    So Tests/FrozenLists.txt says how everything stood, and the MIDI test
    compares: something new after the end passes, anything else fails.

      PelimanniMidiTest lists          only this
      PelimanniMidiTest write-lists    freezes what has been added since (it
                                       refuses while something else differs)
  ==============================================================================
*/
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "../Source/Plugin/PluginProcessor.h"

#include <cstdio>
#include <vector>

namespace frozen
{
/** What may happen to a list. */
enum class May
{
    growAtEnd,      // new entries after the last one
    fillSpare,      // a spare place ("-") may get a name; the length is the host's scale and stays
    nothing
};

struct List
{
    juce::String name;          // "parameters", "choice reedWho", "tunes" ...
    May may = May::nothing;
    juce::StringArray entries;
};
using Lists = std::vector<List>;

inline const char* const kSpare = "-";

inline May mayOf (const juce::String& name)
{
    if (name.startsWith ("choice "))                          return May::fillSpare;
    if (name.startsWith ("kind ") || name == "effects")       return May::nothing;
    return May::growAtEnd;                                    // parameters, fx parameters, registers, tunes
}

/** How it is today. */
inline Lists listsNow (juce::AudioProcessor& processor)
{
    namespace dsp = pelimanni::dsp;
    Lists all;
    const auto add = [&all] (const juce::String& name, const juce::StringArray& entries) { all.push_back ({ name, mayOf (name), entries }); };

    juce::StringArray ids;
    Lists each;
    for (auto* param : processor.getParameters())
    {
        auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (param);
        const auto id = withId != nullptr ? withId->paramID : juce::String ("(no id)");
        ids.add (id);
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (param))
            each.push_back ({ "choice " + id, May::fillSpare, choice->choices });
        else if (auto* whole = dynamic_cast<juce::AudioParameterInt*> (param))
            each.push_back ({ "kind " + id, May::nothing, { "whole numbers " + juce::String (whole->getRange().getStart()) + " to " + juce::String (whole->getRange().getEnd()) } });
        else
            each.push_back ({ "kind " + id, May::nothing, { dynamic_cast<juce::AudioParameterBool*> (param) != nullptr ? "switch" : "knob" } });
    }
    add ("parameters", ids);
    all.insert (all.end(), each.begin(), each.end());

    juce::StringArray fx, effects, tunes;
    for (const auto& info : dsp::fx::kFxParams) fx.add (info.id);
    for (auto* name : dsp::fx::kFxNames) effects.add (name);
    for (int i = 0; i < dsp::kNumBowPhrases; ++i) tunes.add (juce::String::fromUTF8 (dsp::kBowPhrases[i].name));
    add ("fx parameters", fx);
    add ("effects", effects);                                 // the order of the effects is stored by these numbers

    for (int i = 0; i < dsp::kReedInstruments; ++i)           // Register and Left Register are numbers in these
    {
        const auto& one = dsp::reedInstruments()[i];
        juce::StringArray right, left;
        for (int r = 0; r < one.registers; ++r) right.add (one.reg[r].name);
        for (int r = 0; r < one.leftRegisters; ++r) left.add (one.left[r].name);
        add (juce::String ("registers ") + one.id, right);
        add (juce::String ("left registers ") + one.id, left);
    }
    add ("tunes", tunes);
    return all;
}

inline juce::String toText (const Lists& lists)
{
    juce::String text ("# The order that songs rely on. Written by \"PelimanniMidiTest write-lists\", explained in Tests/FrozenLists.h.\n"
                       "# Never sort, remove or insert a line. \"-\" is a spare place.\n");
    for (const auto& list : lists)
    {
        text << "\n[" << list.name << "]\n";
        for (const auto& entry : list.entries) text << entry << "\n";
    }
    return text;
}

inline Lists fromText (const juce::String& text)
{
    Lists lists;
    for (const auto& line : juce::StringArray::fromLines (text))      // (fromLines: a checkout on Windows may have other line ends)
    {
        if (line.isEmpty() || line.startsWithChar ('#')) continue;
        if (line.startsWithChar ('[') && line.endsWithChar (']'))
        {
            const auto name = line.substring (1, line.length() - 1);
            lists.push_back ({ name, mayOf (name), {} });
        }
        else if (! lists.empty())
            lists.back().entries.add (line);
    }
    return lists;
}

struct Result { juce::StringArray broken, added; };

inline Result compare (const Lists& then, const Lists& now)
{
    Result result;
    const auto find = [] (const Lists& lists, const juce::String& name) -> const List*
    {
        for (const auto& list : lists) if (list.name == name) return &list;
        return nullptr;
    };

    for (const auto& was : then)
    {
        const auto* is = find (now, was.name);
        if (is == nullptr)
        {
            result.broken.add ("[" + was.name + "] is gone (removed, renamed, or a parameter of another kind now)");
            continue;
        }

        const int before = was.entries.size(), today = is->entries.size();
        if (was.may == May::fillSpare && before != today)
            result.broken.add ("[" + was.name + "] had " + juce::String (before) + " entries and has " + juce::String (today)
                               + ": the length is the scale of its automation and must stay. Use a spare place (\"-\"), or a new parameter at the end");
        else if (was.may == May::nothing && before != today)
            result.broken.add ("[" + was.name + "] had " + juce::String (before) + " entries and has " + juce::String (today) + ": it can't change");

        int wrong = 0;
        for (int i = 0; i < before; ++i)
        {
            const auto old = was.entries[i], entry = i < today ? is->entries[i] : juce::String ("(nothing)");
            if (old == entry) continue;
            if (was.may == May::fillSpare && old == kSpare && i < today)
            {
                result.added.add ("[" + was.name + "] " + juce::String (i) + ": " + entry);
                continue;
            }
            if (++wrong > 3) continue;                        // one that is inserted moves all that follow: the first ones say enough
            const int to = is->entries.indexOf (old);
            result.broken.add ("[" + was.name + "] " + juce::String (i) + " was \"" + old + "\" and is \"" + entry + "\""
                               + (old == kSpare ? juce::String() : to >= 0 ? " (it moved to " + juce::String (to) + ")" : juce::String (" (it is gone)")));
        }
        if (wrong > 3) result.broken.add ("[" + was.name + "] ... and " + juce::String (wrong - 3) + " more places after those");

        if (was.may == May::growAtEnd)
            for (int i = before; i < today; ++i) result.added.add ("[" + was.name + "] " + juce::String (i) + ": " + is->entries[i]);
    }
    for (const auto& is : now)
        if (find (then, is.name) == nullptr) result.added.add ("[" + is.name + "] is new");
    return result;
}

/** Does the comparison see what it should? Changes that are made to a copy. */
inline bool comparisonWorks (const Lists& now)
{
    const auto with = [&now] (const juce::String& name, auto change)
    {
        auto copy = now;
        for (auto& list : copy) if (list.name == name) change (list.entries);
        return compare (now, copy);
    };
    const auto passes = [] (const Result& r) { return r.broken.isEmpty() && ! r.added.isEmpty(); };
    const auto fails  = [] (const Result& r) { return ! r.broken.isEmpty(); };
    using Names = juce::StringArray;

    return compare (now, fromText (toText (now))).broken.isEmpty() && compare (fromText (toText (now)), now).added.isEmpty()
        && passes (with ("parameters",        [] (Names& e) { e.add ("new"); }))
        && fails  (with ("parameters",        [] (Names& e) { e.insert (5, "new"); }))
        && fails  (with ("parameters",        [] (Names& e) { e.remove (e.size() - 1); }))
        && fails  (with ("parameters",        [] (Names& e) { e.move (3, 4); }))
        && passes (with ("fx parameters",     [] (Names& e) { e.add ("new"); }))
        && fails  (with ("fx parameters",     [] (Names& e) { e.move (0, 1); }))
        && passes (with ("choice reedWho",    [] (Names& e) { e.set (e.indexOf (kSpare), "New"); }))
        && fails  (with ("choice reedWho",    [] (Names& e) { e.add ("New"); }))
        && fails  (with ("choice reedWho",    [] (Names& e) { e.move (0, 1); }))
        && fails  (with ("choice filterType", [] (Names& e) { e.add ("New"); }))
        && fails  (with ("kind reedRegister", [] (Names& e) { e.set (0, "whole numbers 1 to 17"); }))
        && fails  (with ("effects",           [] (Names& e) { e.add ("New"); }))
        && passes (with ("tunes",             [] (Names& e) { e.add ("New"); }))
        && fails  (with ("tunes",             [] (Names& e) { e.insert (4, "New"); }));
}

/** True when nothing that songs rely on has moved. write: puts what has been added into the file. */
inline bool check (juce::AudioProcessor& processor, bool write)
{
    const auto file = juce::File (juce::String::fromUTF8 (PELIMANNI_TEST_DIR)).getChildFile ("FrozenLists.txt");
    const auto now = listsNow (processor);
    const auto then = fromText (file.loadFileAsString());
    if (then.empty() && ! write)
    {
        std::printf ("      %s is missing or empty\n", file.getFullPathName().toRawUTF8());
        return false;
    }

    const auto result = compare (then, now);
    for (const auto& line : result.broken) std::printf ("      %s\n", line.toRawUTF8());
    if (! result.broken.isEmpty())
        std::printf ("      Songs and presets that exist would play something else. Put it back, and add what is new after the end (Tests/FrozenLists.h).\n"
                     "      Only a better name for the same thing in the same place may be changed by hand in Tests/FrozenLists.txt.\n");
    for (const auto& line : result.added) std::printf ("      added: %s\n", line.toRawUTF8());
    if (! result.added.isEmpty() && ! write)
        std::printf ("      Freeze what was added with \"PelimanniMidiTest write-lists\" before a build with it goes out.\n");

    if (write && result.broken.isEmpty() && ! file.replaceWithText (toText (now), false, false, "\n")) return false;
    return result.broken.isEmpty();
}
} // namespace frozen
