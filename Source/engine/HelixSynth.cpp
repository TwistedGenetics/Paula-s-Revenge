// Paula's Revenge - HELIX built in (see HelixSynth.h)
#include "EventQueue.h"
#include "HelixSynth.h"
#include "BuiltinSynths.h"
#include "Song.h"
#include "helix/Engine.h"
#include "helix/Preset.h"
#include "helix/TableLibrary.h"
#include "helix/WavetableGen.h"
#include "helix/WavetableImport.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <deque>
#include <mutex>
#include <chrono>
#include <limits>
#include <atomic>
#include <condition_variable>
#include <thread>

namespace prv
{
// ---- (PW-WP3, R02) a project's own copies of a song's wavetables
static std::atomic<uint32_t>& tableMapSerial() { static std::atomic<uint32_t> n { 0 }; return n; }
struct TableMap { std::mutex m; std::map<std::string, std::string> to; };
static TableMap& tableMap() { static TableMap* t = new TableMap(); return *t; }   // (HELIX's own thread outlives static destruction)
void setHelixTableMap (std::map<std::string, std::string> to)
{
    auto& t = tableMap();
    { std::lock_guard<std::mutex> l (t.m); if (t.to == to) return; t.to.swap (to); }
    tableMapSerial().fetch_add (1, std::memory_order_release);
}
std::string helixTableFor (const std::string& id)
{
    if (id.empty()) return id;
    auto& t = tableMap();
    std::lock_guard<std::mutex> l (t.m);
    const auto it = t.to.find (id);
    return it != t.to.end() ? it->second : id;
}

namespace
{
    // the page: HELIX's own parameters (by id), in boxes on tabs, with the names they have here
    struct Pick { const char* id; const char* name; const char* section; };
    const Pick kPicks[] = {
        { "a_on",       "OSC A",      "0:OSC A|A>OSC A" },
        { "a_table",    "TABLE",      "0:OSC A|A>OSC A" },
        { "a_pos",      "WT POS",     "0:OSC A|A>OSC A" },
        { "a_oct",      "OCTAVE",     "0:OSC A|A>OSC A" },
        { "a_semi",     "SEMI",       "0:OSC A|A>OSC A" },
        { "a_fine",     "FINE",       "0:OSC A|A>OSC A" },
        { "a_level",    "LEVEL",      "0:OSC A|A>OSC A" },
        { "a_w1_mode",  "WARP",       "0:OSC A|A>WARP + UNISON" },
        { "a_w1_amt",   "WARP AMT",   "0:OSC A|A>WARP + UNISON" },
        { "a_unison",   "UNISON",     "0:OSC A|A>WARP + UNISON" },
        { "a_detune",   "DETUNE",     "0:OSC A|A>WARP + UNISON" },
        { "a_spread",   "SPREAD",     "0:OSC A|A>WARP + UNISON" },
        { "b_on",       "OSC B",      "1:OSC B|B>OSC B" },
        { "b_table",    "TABLE",      "1:OSC B|B>OSC B" },
        { "b_pos",      "WT POS",     "1:OSC B|B>OSC B" },
        { "b_oct",      "OCTAVE",     "1:OSC B|B>OSC B" },
        { "b_semi",     "SEMI",       "1:OSC B|B>OSC B" },
        { "b_fine",     "FINE",       "1:OSC B|B>OSC B" },
        { "b_level",    "LEVEL",      "1:OSC B|B>OSC B" },
        { "b_w1_mode",  "WARP",       "1:OSC B|B>WARP + UNISON" },
        { "b_w1_amt",   "WARP AMT",   "1:OSC B|B>WARP + UNISON" },
        { "b_unison",   "UNISON",     "1:OSC B|B>WARP + UNISON" },
        { "b_detune",   "DETUNE",     "1:OSC B|B>WARP + UNISON" },
        { "b_spread",   "SPREAD",     "1:OSC B|B>WARP + UNISON" },
        { "sub_on",     "SUB",        "2:SUB + NOISE|SUB>SUB" },
        { "sub_shape",  "SHAPE",      "2:SUB + NOISE|SUB>SUB" },
        { "sub_oct",    "OCTAVE",     "2:SUB + NOISE|SUB>SUB" },
        { "sub_level",  "LEVEL",      "2:SUB + NOISE|SUB>SUB" },
        { "noise_on",   "NOISE",      "2:SUB + NOISE|SUB>NOISE" },
        { "noise_type", "TYPE",       "2:SUB + NOISE|SUB>NOISE" },
        { "noise_level","LEVEL",      "2:SUB + NOISE|SUB>NOISE" },
        { "f1_on",      "FILTER 1",   "3:FILTERS|FLT>FILTER 1" },
        { "f1_type",    "TYPE",       "3:FILTERS|FLT>FILTER 1" },
        { "f1_cutoff",  "CUTOFF",     "3:FILTERS|FLT>FILTER 1" },
        { "f1_res",     "RES",        "3:FILTERS|FLT>FILTER 1" },
        { "f1_drive",   "DRIVE",      "3:FILTERS|FLT>FILTER 1" },
        { "f1_keytrk",  "KEY TRACK",  "3:FILTERS|FLT>FILTER 1" },
        { "f2_on",      "FILTER 2",   "3:FILTERS|FLT>FILTER 2" },
        { "f2_type",    "TYPE",       "3:FILTERS|FLT>FILTER 2" },
        { "f2_cutoff",  "CUTOFF",     "3:FILTERS|FLT>FILTER 2" },
        { "f2_res",     "RES",        "3:FILTERS|FLT>FILTER 2" },
        { "filter_blend","SER > PAR", "3:FILTERS|FLT>FILTER 2" },
        { "e1_a",       "ATTACK",     "4:ENVELOPES|ENV>AMP ENV" },
        { "e1_d",       "DECAY",      "4:ENVELOPES|ENV>AMP ENV" },
        { "e1_s",       "SUSTAIN",    "4:ENVELOPES|ENV>AMP ENV" },
        { "e1_r",       "RELEASE",    "4:ENVELOPES|ENV>AMP ENV" },
        { "e2_a",       "ATTACK",     "4:ENVELOPES|ENV>FILTER ENV" },
        { "e2_d",       "DECAY",      "4:ENVELOPES|ENV>FILTER ENV" },
        { "e2_s",       "SUSTAIN",    "4:ENVELOPES|ENV>FILTER ENV" },
        { "e2_r",       "RELEASE",    "4:ENVELOPES|ENV>FILTER ENV" },
        { "l1_shape",   "SHAPE",      "5:LFOS|LFO>LFO 1" },
        { "l1_sync",    "SYNC",       "5:LFOS|LFO>LFO 1" },
        { "l1_rate",    "RATE",       "5:LFOS|LFO>LFO 1" },
        { "l1_div",     "DIV",        "5:LFOS|LFO>LFO 1" },
        { "l2_shape",   "SHAPE",      "5:LFOS|LFO>LFO 2" },
        { "l2_sync",    "SYNC",       "5:LFOS|LFO>LFO 2" },
        { "l2_rate",    "RATE",       "5:LFOS|LFO>LFO 2" },
        { "l2_div",     "DIV",        "5:LFOS|LFO>LFO 2" },
        { "macro1",     "MACRO 1",    "6:MACROS + VOICE|MAC>MACROS" },
        { "macro2",     "MACRO 2",    "6:MACROS + VOICE|MAC>MACROS" },
        { "macro3",     "MACRO 3",    "6:MACROS + VOICE|MAC>MACROS" },
        { "macro4",     "MACRO 4",    "6:MACROS + VOICE|MAC>MACROS" },
        { "macro5",     "MACRO 5",    "6:MACROS + VOICE|MAC>MACROS" },
        { "macro6",     "MACRO 6",    "6:MACROS + VOICE|MAC>MACROS" },
        { "macro7",     "MACRO 7",    "6:MACROS + VOICE|MAC>MACROS" },
        { "macro8",     "MACRO 8",    "6:MACROS + VOICE|MAC>MACROS" },
        { "poly_mode",  "MODE",       "6:MACROS + VOICE|MAC>VOICE" },
        { "glide",      "GLIDE",      "6:MACROS + VOICE|MAC>VOICE" },
        { "vel_sens",   "VELOCITY",   "6:MACROS + VOICE|MAC>VOICE" },
        { "master",     "LEVEL",      "6:MACROS + VOICE|MAC>VOICE" },
    };
    constexpr int kPickCount = (int) (sizeof (kPicks) / sizeof (kPicks[0]));

    int helixIndexOf (const char* id)
    {
        for (int i = 0; i < helix::kNumParams; ++i) if (std::string (helix::paramDef (i).id) == id) return i;
        return -1;
    }
    std::string upper (std::string s) { for (auto& c : s) c = (char) std::toupper ((unsigned char) c); return s; }
    std::string joined (const std::vector<std::string>& v)
    {
        std::string out;
        for (size_t i = 0; i < v.size(); ++i) out += (i ? "|" : "") + upper (v[i]);
        return out;
    }
    struct Table
    {
        std::vector<int> helixIndex;               // per page control (from 1): which HELIX parameter
        std::vector<std::string> strings;          // (the names, units and choices the params point at)
        std::deque<std::string> store;
        std::vector<SynthParam> params;
        const char* keep (const std::string& s) { store.push_back (s); return store.back().c_str(); }
    };
    int builtinIndexOf (const std::string& id)
    {
        const auto& names = helix::builtinTableNames();
        const std::string n = id.rfind ("builtin:", 0) == 0 ? id.substr (8) : id;
        for (size_t i = 0; i < names.size(); ++i) if (names[i] == n) return (int) i;
        return 0;
    }
    std::vector<float> valuesOf (int presetIndex, const Table& t);
    const Table& table()
    {
        static Table t = []
        {
            Table tb;
            const auto& fp = helix::factoryPresets();
            std::vector<std::string> names;
            for (const auto& p : fp) names.push_back (p.name);
            tb.helixIndex.push_back (-1);
            tb.params.push_back ({ "PRESET", "6:MACROS + VOICE|MAC>VOICE", 0, (float) std::max (0, (int) fp.size() - 1), 0, 3, "", tb.keep (joined (names)) });
            for (const auto& pk : kPicks)
            {
                const int hi = helixIndexOf (pk.id);
                if (hi < 0) continue;
                const auto& def = helix::paramDef (hi);
                SynthParam q { pk.name, pk.section, def.min, def.max, def.def, 0, "", "" };
                std::string unit = upper (def.unit ? def.unit : "");
                if (unit == "CT") unit = "C";
                q.unit = tb.keep (unit);
                switch (def.kind)
                {
                    case helix::ParamKind::Log:     q.kind = def.min > 0.0f ? 1 : 0; break;
                    case helix::ParamKind::Int:     q.kind = 2; break;
                    case helix::ParamKind::Bool:    q.kind = 3; q.choices = "OFF|ON"; break;
                    case helix::ParamKind::Choice:  q.kind = 3; q.choices = def.choices ? tb.keep (joined (*def.choices)) : ""; break;
                    default:                        q.kind = 0; break;
                }
                if (std::string (pk.id) == "a_table" || std::string (pk.id) == "b_table")
                {
                    // the tables: HELIX's built-in ones, by name
                    const auto& tn = helix::builtinTableNames();
                    q.kind = 3; q.min = 0; q.max = (float) std::max (0, (int) tn.size() - 1); q.def = 0;
                    q.choices = tb.keep (joined (tn));
                }
                // (percent-like 0..1 controls read as %)
                if (q.kind == 0 && unit.empty() && def.min == 0.0f && def.max == 1.0f) { q.min = 0; q.max = 100; q.def = def.def * 100.0f; q.unit = "%"; }
                tb.helixIndex.push_back (hi);
                tb.params.push_back (q);
            }
            // the defaults: the first factory preset's own values
            const auto v = valuesOf (0, tb);
            for (size_t i = 0; i < tb.params.size() && i < v.size(); ++i) tb.params[i].def = v[i];
            return tb;
        }();
        return t;
    }
    // a page value -> HELIX's plain value (the % ones back to 0..1), and back
    float toHelix (const SynthParam& q, int hi, float v)
    {
        const auto& def = helix::paramDef (hi);
        if (q.unit != nullptr && std::string (q.unit) == "%" && def.max == 1.0f && def.min == 0.0f) return v * 0.01f;
        return v;
    }
    float fromHelix (const SynthParam& q, int hi, float v)
    {
        const auto& def = helix::paramDef (hi);
        if (q.unit != nullptr && std::string (q.unit) == "%" && def.max == 1.0f && def.min == 0.0f) return v * 100.0f;
        return v;
    }
    std::vector<float> valuesOf (int presetIndex, const Table& t)
    {
        const auto& fp = helix::factoryPresets();
        std::vector<float> v (t.params.size(), 0.0f);
        if (fp.empty()) return v;
        const auto& p = fp[(size_t) std::clamp (presetIndex, 0, (int) fp.size() - 1)];
        v[0] = (float) std::clamp (presetIndex, 0, (int) fp.size() - 1);
        for (size_t i = 1; i < t.params.size(); ++i)
        {
            const int hi = t.helixIndex[i];
            if (hi == helix::P_A_TABLE) v[i] = (float) builtinIndexOf (p.tables[0]);
            else if (hi == helix::P_B_TABLE) v[i] = (float) builtinIndexOf (p.tables[1]);
            else v[i] = fromHelix (t.params[i], hi, p.params[hi]);
        }
        return v;
    }
}

const std::vector<SynthParam>& helixParams() { return table().params; }
int helixPresetCount() { return (int) helix::factoryPresets().size(); }
const char* helixPresetName (int i)
{
    static std::vector<std::string> names = [] { std::vector<std::string> n; for (const auto& p : helix::factoryPresets()) n.push_back (upper (p.name)); return n; }();
    return names.empty() ? "" : names[(size_t) std::clamp (i, 0, (int) names.size() - 1)].c_str();
}
std::vector<float> helixPreset (int i) { return valuesOf (i, table()); }

// (PR-AUD-027) Wavetable loads are asked for off the audio thread. The audio thread (setParameter from automation,
// update() from Player::updateSynths) only writes what it wants into atomics and a try-locked mailbox; one shared
// dispatcher thread passes the requests to the table library (whose queue takes a mutex and makes strings). Retired
// tables are no longer freed here at all: the library's worker frees them as it installs the next table (Engine::setTable)
// - which also ends the audio thread and that worker both popping the engine's single-consumer retired queue (NEW-004).
struct HelixSynth::Impl
{
    helix::Engine engine;
    std::unique_ptr<helix::TableLibrary> library;
    EventQueue<helix::MidiMsg> events;   // (EventQueue.h)
    std::vector<float> values, base, applied;
    BuiltinStateCache stateCache;   // (NEW-001)
    int presetNow = -1;
    int tableNow[2] { -1, -1 };
    helix::Transport transport;

    // ---- the mailbox (audio thread writes, the dispatcher reads)
    std::atomic<int> wantIndex[2] { -1, -1 };     // the built-in table each oscillator should have
    std::mutex boxLock;                           // (the audio thread only ever try_locks it)
    std::vector<uint8_t> box;                     // the instrument's settings, for its own-table ids
    std::atomic<uint32_t> boxSerial { 0 };
    bool boxPending = false;                      // (audio thread: the settings couldn't be posted yet)
    // ---- the dispatcher's own
    uint32_t boxSeen = 0, mapSeen = 0;
    std::vector<uint8_t> boxCopy;
    std::string userWant[2], userAsked[2];
    int indexAsked[2] { std::numeric_limits<int>::min(), std::numeric_limits<int>::min() };

    Impl();
    ~Impl();
    void push (int offset, uint8_t a, uint8_t b, uint8_t c)
    {
        events.push_back (helix::MidiMsg::make (std::max (0, offset), a, b, c));
    }
    // (audio thread) the settings, for the dispatcher to read the own-table ids from; never waits
    void post (const std::vector<uint8_t>& state)
    {
        std::unique_lock<std::mutex> l (boxLock, std::try_to_lock);
        if (! l.owns_lock()) { boxPending = true; return; }
        box.assign (state.begin(), state.end());   // (within the room made in the constructor)
        boxSerial.fetch_add (1, std::memory_order_release);
        boxPending = false;
    }
    // (dispatcher thread) pass on what the audio thread asked for
    void service()
    {
        const uint32_t serial = boxSerial.load (std::memory_order_acquire), maps = tableMapSerial().load (std::memory_order_acquire);
        if (serial != boxSeen || maps != mapSeen)
        {
            mapSeen = maps;   // (PW-WP3: a project's own copies - what each oscillator asks for is worked out again below)
            { std::lock_guard<std::mutex> l (boxLock); boxCopy = box; }
            boxSeen = serial;
            for (int s = 0; s < 2; ++s) userWant[s] = helixTableFor (builtinTextFrom (boxCopy, s == 0 ? kHelixTableA : kHelixTableB));
        }
        for (int s = 0; s < 2; ++s)
        {
            if (! userWant[s].empty())
            {
                if (userWant[s] != userAsked[s]) { library->requestLoadId (s, userWant[s]); userAsked[s] = userWant[s]; indexAsked[s] = std::numeric_limits<int>::min(); }
                continue;
            }
            const int w = wantIndex[s].load (std::memory_order_acquire);
            if (w >= 0 && (w != indexAsked[s] || ! userAsked[s].empty()))   // (a table of your own let go: the built-in one goes back in)
            {
                library->requestLoad (s, w);
                indexAsked[s] = w;
                userAsked[s].clear();
            }
        }
    }
    void apply()
    {
        const auto& t = table();
        if (values.size() != t.params.size()) return;
        const int preset = (int) std::lround (values[0]);
        if (preset != presetNow)
        {
            // another preset under it: everything it has (matrix, effects; its parameters are atomics), then the page's
            // controls over it. Its tables come from the page's table settings below (the library isn't touched here)
            const auto& fp = helix::factoryPresets();
            if (! fp.empty()) helix::applyPreset (fp[(size_t) std::clamp (preset, 0, (int) fp.size() - 1)], engine, nullptr);
            presetNow = preset;
            std::fill (applied.begin(), applied.end(), std::numeric_limits<float>::quiet_NaN());
            for (int s = 0; s < 2; ++s) tableNow[s] = -1;
        }
        for (size_t i = 1; i < t.params.size(); ++i) one (t, i);
    }
    // (PW.17, PR-PERF-017) one control moved: only that one is looked at (with the preset as it was, the others are as they were left)
    void apply (size_t i) { const auto& t = table(); if (values.size() != t.params.size()) return; if ((int) std::lround (values[0]) != presetNow) apply(); else if (i > 0) one (t, i); }
    template <class T> void one (const T& t, size_t i)
    {
        if (applied[i] == values[i]) return;
        applied[i] = values[i];
        const int hi = t.helixIndex[i];
        if (hi == helix::P_A_TABLE || hi == helix::P_B_TABLE)
        {
            const int s = hi == helix::P_A_TABLE ? 0 : 1, idx = (int) std::lround (values[i]);
            if (idx != tableNow[s])
            {
                tableNow[s] = idx;
                engine.params().set (hi, (float) idx);
                wantIndex[s].store (idx, std::memory_order_release);   // (the dispatcher asks the library)
            }
            return;
        }
        engine.params().set (hi, toHelix (t.params[i], hi, values[i]));
    }
};

namespace
{
    // one thread for every HELIX: every 5 ms it passes each one's table requests on
    struct HelixDispatcher
    {
        std::mutex m;
        std::condition_variable cv;
        std::vector<HelixSynth::Impl*> list;
        std::thread t;
        HelixDispatcher() : t ([this] { run(); }) { t.detach(); }   // (lives as long as the program; never freed)
        void run()
        {
            std::unique_lock<std::mutex> l (m);
            for (;;)
            {
                cv.wait_for (l, std::chrono::milliseconds (5));
                for (auto* i : list) i->service();
            }
        }
        static HelixDispatcher& get() { static auto* d = new HelixDispatcher(); return *d; }
    };
}

HelixSynth::Impl::Impl()
{
    library = std::make_unique<helix::TableLibrary> (engine);
    transport.valid = true; transport.playing = true;
    box.reserve (8192); boxCopy.reserve (8192);
    auto& d = HelixDispatcher::get();
    std::lock_guard<std::mutex> l (d.m);
    d.list.push_back (this);
}

HelixSynth::Impl::~Impl()
{
    auto& d = HelixDispatcher::get();
    std::lock_guard<std::mutex> l (d.m);   // (waits for a pass in progress: it never touches this one again)
    d.list.erase (std::remove (d.list.begin(), d.list.end(), this), d.list.end());
}

HelixSynth::HelixSynth() : d (std::make_unique<Impl>())
{
    for (const auto& q : helixParams()) d->values.push_back (q.def);
    d->base = d->values;
    d->applied.assign (d->values.size(), std::numeric_limits<float>::quiet_NaN());
    d->apply();
}

HelixSynth::~HelixSynth() = default;

void HelixSynth::prepare (double sampleRate, int maxBlock)
{
    d->engine.prepare (sampleRate > 0 ? sampleRate : 48000.0, std::max (32, maxBlock));
    d->engine.setRealtime (true);
}

void HelixSynth::noteOn (int note, int vel, int offset)   { d->push (offset, vel > 0 ? 0x90 : 0x80, (uint8_t) std::clamp (note, 0, 127), (uint8_t) std::clamp (vel, 0, 127)); }
void HelixSynth::noteOff (int note, int offset)           { d->push (offset, 0x80, (uint8_t) std::clamp (note, 0, 127), 0); }
void HelixSynth::allNotesOff (int offset)                 { d->push (offset, 0xB0, 123, 0); }
void HelixSynth::pitchBend (int v, int offset)            { v = std::clamp (v, 0, 16383); d->push (offset, 0xE0, (uint8_t) (v & 0x7F), (uint8_t) (v >> 7)); }
void HelixSynth::controller (int cc, int value, int offset) { d->push (offset, 0xB0, (uint8_t) std::clamp (cc, 0, 127), (uint8_t) std::clamp (value, 0, 127)); }

void HelixSynth::setParameter (int i, float v01)
{
    const auto& ps = helixParams();
    if (i <= 0 || i >= (int) ps.size()) return;   // (PRESET isn't a knob)
    d->values[(size_t) i] = ps[(size_t) i].toValue (v01);
    d->apply ((size_t) i);
}

float HelixSynth::parameterBase (int i) const { return i > 0 && i < (int) d->values.size() ? builtinParamBase (helixParams(), i, d->base[(size_t) i]) : -1.0f; }   // (MOD-V4: its 0 .. 1 position)

void HelixSynth::restoreParameter (int i)
{
    if (i > 0 && i < (int) d->values.size()) { d->values[(size_t) i] = d->base[(size_t) i]; d->apply ((size_t) i); }
}

void HelixSynth::setValues (const std::vector<float>& v)
{
    for (size_t i = 0; i < v.size() && i < d->values.size(); ++i) d->values[i] = v[i];
    d->base = d->values;
    d->apply();
}

void HelixSynth::update (const Instrument& in)
{
    if (d->boxPending) d->post (in.pluginState);   // (a try that missed last time)
    if (! d->stateCache.changed (in)) return;   // (NEW-001)
    d->post (in.pluginState);   // (PR-AUD-027: the own-table ids are read by the dispatcher, not here)
    setValues (d->stateCache.values());
}

void HelixSynth::updateSong (const Song& s) { d->transport.bpm = (double) s.tempo * 6.0 / std::max (1, s.speed); }
void HelixSynth::transport (double ppq, double bpm, bool playing)
{
    // the song's position and state: synced LFOs and delays follow jumps, loops and stopping (it used to count its own
    // beats from when it was made, always "playing")
    d->transport.ppq = ppq; d->transport.bpm = bpm; d->transport.playing = playing;
}

void HelixSynth::render (float* left, float* right, int n)
{
    d->events.sortByOffset();
    // (events past this block wait for the next)
    size_t k = 0;
    while (k < d->events.size() && d->events[k].offset < n) ++k;
    d->engine.process (left, right, n, d->events.data(), (int) k, d->transport);
    d->events.erase (d->events.begin(), d->events.begin() + (long) k);
    for (auto& e : d->events) e.offset -= n;
    d->transport.ppq += (double) n / std::max (1.0, d->engine.sampleRate()) * d->transport.bpm / 60.0;   // (until the next transport())
}

int HelixSynth::activeVoices() const { return d->engine.activeVoices(); }
void HelixSynth::waitTables()
{
    // (tests, and the page before drawing a table) the requests passed on now, then the library finished with them
    { auto& disp = HelixDispatcher::get(); std::lock_guard<std::mutex> l (disp.m); d->service(); }
    d->library->waitIdle();
}
} // namespace prv

namespace prv
{
HelixTablePreview helixTablePreview (const std::string& idInSong, int maxFrames, int points)
{
    const auto id = helixTableFor (idInSong);   // (PW-WP3: a project's own copy)
    HelixTablePreview out;
    helix::WavetablePtr t;
    try
    {
        if (id.rfind ("builtin:", 0) == 0) t = helix::makeBuiltinTable ((helix::BuiltinTable) builtinIndexOf (id));
        else if (id.rfind ("path:", 0) == 0) t = helix::importWavetableFile (id.substr (5));
        else if (id.rfind ("dir:", 0) == 0) t = helix::importCycleFolder (id.substr (4));
    }
    catch (...) { t = nullptr; }
    if (t == nullptr || t->numFrames() <= 0) return out;
    out.totalFrames = t->numFrames();
    const int n = std::clamp (std::min (maxFrames, t->numFrames()), 1, 256);
    points = std::clamp (points, 8, helix::kFrameSize);
    for (int k = 0; k < n; ++k)
    {
        const int f = n == 1 ? 0 : (int) std::lround ((double) k * (t->numFrames() - 1) / (n - 1));
        const float* src = t->fullFrame (f);
        std::vector<float> fr ((size_t) points);
        for (int i = 0; i < points; ++i) fr[(size_t) i] = src[(size_t) ((int64_t) i * helix::kFrameSize / points)];
        out.frames.push_back (std::move (fr));
    }
    return out;
}

const std::vector<std::string>& helixBuiltinTables() { return helix::builtinTableNames(); }
} // namespace prv
