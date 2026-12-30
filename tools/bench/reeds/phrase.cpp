/*  Plays a preset as the plugin would, without the plugin:  phrase <bank> <preset> <out.f32> <seconds> [param=value ...] < events
    One event a line:  <seconds> on <id> <key> <velocity> <color> <lasts> | <seconds> off <id> | <seconds> bend <id> <semitones> | <seconds> wheel <0..1> | <seconds> press <id> <0..1>
    Two channels, 32-bit floats, 48 kHz.     g++ -std=c++20 -O2 tools/bench/reeds/phrase.cpp -o /tmp/phrase -lpthread                                                                  */
#include "../../../Tests/PresetLoader.h"
#include <cstdio>
#include <iostream>
#include <sstream>
using namespace pelimanni;
int main (int argc, char** argv)
{
    auto bank = presets::readBank (argv[1]); const presets::BankPreset* it = nullptr; for (auto& b : bank) if (b.name == argv[2]) it = &b;
    if (it == nullptr) { std::fprintf (stderr, "no preset %s\n", argv[2]); return 1; }
    auto v = presets::valuesOf (it->text);
    double bpm = 120.0; for (int i = 5; i < argc; ++i) { const std::string a = argv[i]; if (a.rfind ("bpm=", 0) == 0) { bpm = std::stod (a.substr (4)); continue; } const auto e = a.find ('='); v[a.substr (0, e)] = std::stof (a.substr (e + 1)); }
    struct Event { double at; std::string what; std::vector<double> x; }; std::vector<Event> ev; std::string line;
    while (std::getline (std::cin, line)) { std::istringstream s (line); Event e; if (! (s >> e.at >> e.what)) continue; for (double d; s >> d;) e.x.push_back (d); ev.push_back (e); }
    std::stable_sort (ev.begin(), ev.end(), [] (const Event& a, const Event& b) { return a.at < b.at; });
    auto e = std::make_unique<dsp::PelimanniEngine>(); e->prepare (48000.0); e->setTransport (bpm, 0.0, false); auto p = presets::parametersFromValues (v, presets::fxOrderOf (it->text)); e->setParameters (p, true); const int total = (int) (std::atof (argv[4]) * 48000.0);
    std::vector<float> l ((size_t) total), r ((size_t) total), out; size_t next = 0;
    for (int pos = 0; pos < total;)
    {
        while (next < ev.size() && ev[next].at * 48000.0 <= pos + .5)
        {
            const auto& q = ev[next++]; const auto id = q.x.empty() ? (dsp::NoteKey) 0 : (dsp::NoteKey) q.x[0];
            if (q.what == "on") { dsp::NoteExpression n; n.colour = q.x.size() > 3 ? (int) q.x[3] : 0; n.lasts = q.x.size() > 4 ? (float) q.x[4] : 0.0f; e->noteOn (id, (int) q.x[1], (float) q.x[2], n); }
            else if (q.what == "off") e->noteOff (id); else if (q.what == "bend") e->setNotePitchBend (id, (float) q.x[1]); else if (q.what == "wheel") e->setModWheel ((float) q.x[0]); else if (q.what == "press") e->setNotePressure (id, (float) q.x[1]);
        }
        int n = std::min (256, total - pos); if (next < ev.size()) n = std::max (1, std::min (n, (int) std::lround (ev[next].at * 48000.0) - pos));
        e->render (l.data() + pos, r.data() + pos, n); pos += n;
    }
    for (int i = 0; i < total; ++i) { out.push_back (l[(size_t) i]); out.push_back (r[(size_t) i]); }
    std::FILE* f = std::fopen (argv[3], "wb"); std::fwrite (out.data(), 4, out.size(), f); std::fclose (f); return 0;
}
