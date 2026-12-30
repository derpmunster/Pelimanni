/*  Plays reeds without a plugin around them:  play <out.f32> <who> <register> [name=value ...] -- <at> <key> <velocity> <seconds> [...]
    Mono-summed is not what is written: two channels, 32-bit floats, 48 kHz. Names: ReedParams' (bellows, bite, room ...).
    g++ -std=c++20 -O2 tools/bench/reeds/play.cpp -o /tmp/play      (-DPELIMANNI_WORKED_OUT_REEDS for the other kind of reed)                 */
#include "../../../Source/DSP/ReedBand.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace pelimanni::dsp;
int main (int argc, char** argv)
{
    ReedParams p; p.on = true; p.choice = std::atoi (argv[2]); p.reg = std::atoi (argv[3]); int i = 4;
    const std::pair<const char*, float*> f[] { { "bellows", &p.bellows }, { "bite", &p.bite }, { "musette", &p.musette }, { "air", &p.air }, { "clicks", &p.clicks }, { "dynamics", &p.dynamics }, { "bright", &p.bright }, { "vibrato", &p.vibrato }, { "hands", &p.hands },
        { "amp", &p.amp }, { "tuning", &p.tuning }, { "human", &p.human }, { "room", &p.room }, { "chamber", &p.chamber } };
    for (; i < argc && std::strcmp (argv[i], "--"); ++i) { char* eq = std::strchr (argv[i], '='); if (eq == nullptr) continue; *eq = 0; const float v = (float) std::atof (eq + 1); for (auto& [n, to] : f) if (! std::strcmp (n, argv[i])) *to = v; if (! std::strcmp (argv[i], "left")) p.leftHand = (int) v; if (! std::strcmp (argv[i], "split")) p.split = (int) v; if (! std::strcmp (argv[i], "other")) p.other = (int) v; if (! std::strcmp (argv[i], "bends")) p.bends = (int) v; }
    struct Event { double at; int key; float vel; NoteKey id; }; std::vector<Event> ev; double end = 0.0; NoteKey id = 1;
    for (++i; i + 3 < argc; i += 4) { const double at = std::atof (argv[i]), len = std::atof (argv[i + 3]); const int key = std::atoi (argv[i + 1]); ev.push_back ({ at, key, (float) std::atof (argv[i + 2]), id }); ev.push_back ({ at + len, key, 0.0f, id++ }); end = std::max (end, at + len); }
    std::stable_sort (ev.begin(), ev.end(), [] (const Event& a, const Event& b) { return a.at < b.at; });
    auto band = std::make_unique<ReedBand>(); band->prepare (48000.0); band->setParameters (p); const int total = (int) ((end + 0.8) * 48000.0) / 16 * 16; std::vector<float> out ((size_t) total * 2); size_t next = 0;
    const auto t0 = std::chrono::steady_clock::now();
    for (int at = 0; at < total; at += 16)
    {
        while (next < ev.size() && ev[next].at * 48000.0 <= at) { NoteExpression e; if (ev[next].vel > 0.0f) band->noteOn (ev[next].id, ev[next].key, ev[next].vel, e); else band->noteOff (ev[next].id); ++next; }
        float l[16] {}, r[16] {}; band->render (l, r, 16); for (int k = 0; k < 16; ++k) { out[(size_t) (at + k) * 2] = l[k]; out[(size_t) (at + k) * 2 + 1] = r[k]; }
    }
    std::fprintf (stderr, "%.2f %% of a core\n", 100.0 * std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / (total / 48000.0));
    std::FILE* o = std::fopen (argv[1], "wb"); std::fwrite (out.data(), 4, out.size(), o); std::fclose (o); return 0;
}
