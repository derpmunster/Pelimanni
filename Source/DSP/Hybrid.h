/*
  ==============================================================================
    Pelimanni - Hybrid.h

    Where the players and the synth become one instrument.

      One Breath    every synth voice takes its loudness and the small moves of its pitch from the reeds of the same key: one bellows moves both
      Body          the synth sounds out of the case of an instrument, or out of two hands around a harmonica
      Start From    the reeds give the start and the synth the rest, or the other way round

    With the knobs at nothing none of it is in the sound: every part steps out of the way sample for sample.
  ==============================================================================
*/
#pragma once

#include "DspUtils.h"
#include "ReedVoice.h"
#include <array>
#include <vector>

namespace pelimanni::dsp
{

/** What the player of a key does right now. */
struct KeyBreath { bool found = false; float db = -100.0f, semis = 0.0f; };

struct HybridParams
{
    float oneBreath = 0.0f;          // 0 the synth has its own envelope .. 1 it breathes with the players
    float body      = 0.0f;          // how much the synth goes through the case of an instrument
    int   whose     = 0;             // 0 the instrument that plays, else 1 + an instrument
    float edge      = 0.3f;          // how much its loud waves bend on the way, as a reed's do
    float start     = 0.0f;          // -1 the synth starts and the players go on .. 1 the players start and the synth goes on
    float startTime = 0.25f;         // seconds
};

/** How much of a note's first part and of the rest each side has. x: seconds since the start, 0..1 of startTime. */
inline float hybridShare (float start, float seconds, float startTime, bool players) noexcept
{
    if (std::abs (start) < 0.001f) return 1.0f;
    const float x = clampf (seconds / std::max (0.01f, startTime), 0.0f, 1.0f), turn = 1.5707963f * x * x * (3.0f - 2.0f * x);
    const bool fades = players == (start > 0.0f); const float to = fades ? std::cos (turn) : std::sin (turn);
    return 1.0f + std::abs (start) * (to - 1.0f);
}

//==============================================================================
/** The synth's way through a case. Stereo. */
class SynthBody
{
public:
    void prepare (float sampleRate) noexcept { sr = sampleRate; curve.prepare (sr); reset(); }
    void reset() noexcept { curve.reset(); amount = bend = 0.0f; loudIn = loudOut = 1.0e-8f; level = 1.0f; ran = false; }

    void process (float* l, float* r, int n, float wanted, float edge, const ReedInstrument& of, float hands) noexcept
    {
        if (wanted < 0.0005f && amount < 0.0005f) { if (ran) reset(); return; }
        ran = true; const float near = 1.0f - std::exp (-(float) n / (0.015f * sr)), before = amount, bendBefore = bend, levelBefore = level;
        amount += (wanted - amount) * near; bend += (edge - bend) * near;
        float to[kBodyPoints]; const float shut = of.family == ReedFamily::harmonica ? clampf (1.0f - 2.0f * hands, 0.0f, 1.0f) : 0.0f;
        for (int i = 0; i < kBodyPoints; ++i) to[i] = 1.3f * amount * (of.body[i] - 1.6f * shut * std::max (0.0f, (float) (i - 5)) + (i > 8 ? -3.0f * (float) (i - 8) : 0.0f) + (i == 0 ? -4.0f : 0.0f));
        const float per = 1.0f / (float) n; float in = 0.0f, out = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const float f = (float) (i + 1) * per, a = (before + (amount - before) * f) * (bendBefore + (bend - bendBefore) * f), drive = 1.0f + 5.0f * a;
            for (float* x : { l + i, r + i }) { in += *x * *x; if (a > 0.0001f) { const float y = fastTanh (drive * *x + 0.25f * a) - fastTanh (0.25f * a); *x += std::min (1.0f, 3.0f * a) * (y / drive - *x); } }
        }
        curve.set (to, n); curve.process (l, r, n);
        for (int i = 0; i < n; ++i) out += l[i] * l[i] + r[i] * r[i];
        const float slow = 1.0f - std::exp (-(float) n / (0.08f * sr)); loudIn += (in * per - loudIn) * slow; loudOut += (out * per - loudOut) * slow;
        level = loudIn > 1.0e-9f ? clampf (std::sqrt (loudIn / std::max (loudOut, 1.0e-10f)), 0.25f, 4.0f) : level;
        for (int i = 0; i < n; ++i) { const float g = levelBefore + (level - levelBefore) * (float) (i + 1) * per; l[i] *= g; r[i] *= g; }
    }

private:
    BodyCurve curve; float sr = 48000.0f, amount = 0.0f, bend = 0.0f, loudIn = 0.0f, loudOut = 0.0f, level = 1.0f; bool ran = false;
};

} // namespace pelimanni::dsp
