// (PW.21) every built-in synth, each factory preset, the same busy minute of notes: a hash of what each plays. Built against the engine before and after a change, the two lists must be the same
// (as legacy.cpp's for whole songs). HELIX and CRAFTY: their first preset. Usage: see tools/legacy_compare/legacy.cpp.
#include "engine/AcidSynth.h"
#include "engine/BuiltinSynths.h"
#include "engine/CraftySynth.h"
#include "engine/DrumSynth.h"
#include "engine/HelixSynth.h"
#include "engine/MorphSynth.h"
#include "engine/PadSynth.h"
#include "engine/RaveSynth.h"
#include "engine/ReeseSynth.h"
#include "engine/Tg101Synth.h"
#include <cstdio>
#include <cstring>
#include <functional>
#include <memory>
#include <random>
using namespace prv;
int main()
{
    struct One { const char* key; int presets; std::function<std::vector<float> (int)> preset; };
    const std::vector<One> all { { kSubKey, kSubPresets, subPreset }, { kReeseKey, kReesePresets, reesePreset }, { kAcidKey, kAcidPresets, acidPreset }, { kTg101Key, kTg101Presets, tg101Preset }, { kRaveKey, 9, ravePreset },
        { kMorphKey, kMorphPresets, morphPreset }, { kPadKey, kPadPresets, padPreset }, { kGrainKey, kGrainPresets, grainPreset }, { kHelixKey, 1, {} }, { kCraftyKey, 1, {} }, { kDrum808Key, 1, {} }, { kDrum909Key, 1, {} } };
    for (const auto& w : all) for (int pr = 0; pr < w.presets; ++pr) for (int mode = 0; mode < 4; ++mode)
    {
        auto song = std::make_unique<Song>(); auto& in = song->instruments[0]; makeBuiltin (in, w.key); auto v = w.preset ? w.preset (pr) : readBuiltinState (in);
        const auto& ps = builtinParams (w.key); for (size_t i = 0; i < ps.size(); ++i) if (std::string (ps[i].name) == "MODE" && i == 0 && ps[i].kind == 3) v[i] = (float) mode;
        writeBuiltinState (in, v); auto s = createBuiltinSynth (in, 48000.0); s->update (in); s->updateSong (*song);
        std::mt19937 g (1234u + (unsigned) (pr * 7 + mode)); uint64_t h = 1469598103934665603ull; std::vector<float> l (512), r (512); std::vector<int> down;
        for (int b = 0; b < 500; ++b)
        {
            const int n = 64 + (int) (g() % 449u); const int what = (int) (g() % 10u); const int at = (int) (g() % (unsigned) n), key = 30 + (int) (g() % 50u), vel = 1 + (int) (g() % 127u);
            if (what < 4) { for (int k : down) s->noteOff (k, at); down.clear(); s->noteOn (key, vel, at); down.push_back (key); }   // (as a tracker: off and on at once)
            else if (what < 6) { s->noteOn (key, vel, at); down.push_back (key); } else if (what == 6 && ! down.empty()) { s->noteOff (down.back(), at); down.pop_back(); }
            else if (what == 7 && ! down.empty()) { s->noteOff (down.back(), at); s->noteOn (down.back(), vel, at); } else if (what == 8 && g() % 4u == 0) { s->allNotesOff (at); down.clear(); } else if (what == 9) s->pitchBend (6000 + (int) (g() % 4000u), at);
            s->render (l.data(), r.data(), n); for (int i = 0; i < n; ++i) for (float x : { l[(size_t) i], r[(size_t) i] }) { uint32_t u; std::memcpy (&u, &x, 4); h = (h ^ u) * 1099511628211ull; }
        }
        std::printf ("%s %d %d %016llx\n", w.key, pr, mode, (unsigned long long) h);
    }
}
