// Paula's Revenge - HOW A NEW NOTE STARTS A BUILT-IN SYNTH (PW.21; docs/tasks/PW21_DEVELOPMENT_AUTHORISATION_2027-01-02.md s3, s4; docs/engineering/PW21_SYNTH_STARTS.md).
// ENV START: AS NOW (each synth as it always was), FROM ZERO, LEGATO. OSC PHASE: AS NOW, RUN ON, RESTART. Each synth offers only those that differ from what it does already, its first choice always
// AS NOW, and both stand last among its controls: an older song hasn't got them and reads AS NOW. HELIX, CRAFTY, the drum machines and CHOPPAGE have neither. Plain C++ (Tests/Pw21Test.cpp).
#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace prv::synthstart
{
enum class Env { AsNow = 0, FromZero, Legato };
enum class Phase { AsNow = 0, RunOn, Restart };

// where each synth keeps them (its own file holds these to its list of controls) and what its choices mean
struct Where { const char* key; int env, phase; bool zero, legato, runOn; int steal = -1; };   // (steal: PAD's STEAL, NEW-126 - what happens to the note whose voice is taken)
constexpr Where kWhere[] = {
    { "SYN:SUB",   40, 41, true,  true,  true  }, { "SYN:REESE", 55, 56, true,  true,  false }, { "SYN:ACID", 25, 26, true,  false, false }, { "SYN:TG101", 36, 37, true, true, false },
    { "SYN:RAVE",  35, 36, false, true,  true  }, { "SYN:MORPH", 45, 46, false, true,  true  }, { "SYN:PAD", 142, 143, false, true, true, 144 },  { "SYN:ROM",   43, -1, false, true, false }, { "SYN:GRAIN", 42, -1, true, true, false } };
constexpr const Where* whereFor (const char* key) { for (const auto& w : kWhere) { const char* a = w.key; const char* b = key; while (*a != 0 && *a == *b) { ++a; ++b; } if (*a == *b) return &w; } return nullptr; }

inline Env envOf (const Where& w, float value) { const int c = (int) std::lround (value); return c == 1 ? (w.zero ? Env::FromZero : Env::Legato) : c == 2 && w.zero && w.legato ? Env::Legato : Env::AsNow; }
inline Phase phaseOf (const Where& w, float value) { const int c = (int) std::lround (value); return c == 1 ? (w.runOn ? Phase::RunOn : Phase::Restart) : c == 2 && w.runOn ? Phase::Restart : Phase::AsNow; }

// RESTART: where oscillator k begins. The first at a saw's own zero; the others apart, as free ones would stand, but the same every time
inline double restartAt (int k) { const double x = 0.5 + 0.6180339887498949 * k; return x - std::floor (x); }

constexpr double kTied = 0.003;    // a note let go this long ago (s) and the next one are one line: a tracker lets go of a note as it plays the next
constexpr double kDown = 0.004;    // FROM ZERO: what still sounded goes down this fast (s) under the new attack; a voice that is replaced goes the same way
constexpr double kOver = 0.003;    // LEGATO on a synth with many voices: the new one comes up over this, at the level it takes over

// what still sounds of an envelope that starts again from zero: never above what was there, and no step. The new attack itself is as it is set
struct Down
{
    float now = 0, step = 0;
    void from (float level, double sr) { now = std::fmax (level, now); step = now / (float) std::fmax (1.0, kDown * sr); }
    float with (float env) { if (now <= 0.0f) return env; const float x = now; now -= step; return std::fmax (x, env); }   // (at rest: the envelope itself, to the bit)
    bool on() const { return now > 0.0f; }
};

// LEGATO on many voices: the newest one still held, or let go a moment ago as this one comes (never one that started on this very sample: a chord starts together). `was` is a copy of it;
// those that were let go fade fast under the one that takes their place
template <typename V, size_t N> inline bool takeOver (V (&voices)[N], double sr, V& was)
{
    const int tied = (int) (kTied * sr); V* from = nullptr; auto going = [&] (const V& v) { return v.stage != 0 && v.lived > 0 && (v.gate || v.gone <= tied) && (! v.fading || v.fade >= 1.0f); };
    for (auto& v : voices) if (going (v) && (from == nullptr || v.order > from->order)) from = &v;
    if (from == nullptr) return false; was = *from; for (auto& v : voices) if (going (v) && ! v.gate) v.fading = true; return true;
}
// a voice's place under LEGATO, once a sample
template <typename V> inline void count (V& v) { ++v.lived; if (! v.gate) ++v.gone; }
template <typename V> inline float comingUp (V& v, double sr) { v.join += (float) (1.0 / (kOver * sr)); return v.join < 1.0f ? v.join : (v.join = 1.0f); }   // (asked for only while join is under 1)

// is control `param` of this synth one of the two. They are switches: what automation or a knob (V, J, L, Q, H, W) says is the nearest choice, read as a note starts, never in the middle of one;
// modulation (LFOs, envelopes, MACROs, banks) never moves them, as it moves no built-in's choice
inline bool isSwitch (const std::string& key, int param) { const auto* w = param < 0 ? nullptr : whereFor (key.c_str()); return w != nullptr && (param == w->env || param == w->phase || param == w->steal); }

// is either of them used in an instrument's settings (Song::usesSynthStart: an earlier build would play it another way)
inline bool used (const std::string& key, const std::vector<uint8_t>& state)
{
    const auto* w = whereFor (key.c_str()); if (w == nullptr || state.size() < 8 || std::memcmp (state.data(), "SYN1", 4) != 0) return false;
    uint32_t n = 0; std::memcpy (&n, state.data() + 4, 4);
    for (int i : { w->env, w->phase, w->steal }) if (i >= 0 && (uint32_t) i < n && state.size() >= 12 + (size_t) i * 4) { float f = 0; std::memcpy (&f, state.data() + 8 + (size_t) i * 4, 4); if (std::isfinite (f) && std::lround (f) != 0) return true; }
    return false;
}
} // namespace prv::synthstart
