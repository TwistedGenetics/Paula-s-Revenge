// Paula's Revenge - TWISTED DRUM LAB (see DrumLab.h)
#include "DrumLab.h"
#include "Player.h"
#include "SongOps.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace prv
{
// ---- the kit with its instrument
KitRef::KitRef() noexcept = default;
KitRef::~KitRef() { delete p; }
KitRef::KitRef (const KitRef& o) : p (o.p != nullptr ? new DrumKit (*o.p) : nullptr) {}
KitRef& KitRef::operator= (const KitRef& o) { if (this != &o) reset (o.p != nullptr ? new DrumKit (*o.p) : nullptr); return *this; }
KitRef::KitRef (KitRef&& o) noexcept : p (std::exchange (o.p, nullptr)) {}
KitRef& KitRef::operator= (KitRef&& o) noexcept { std::swap (p, o.p); return *this; }
void KitRef::reset (DrumKit* k) { if (k != p) delete p; p = k; }

int DrumPattern::lostBy (int newBars) const
{
    int n = 0; for (size_t i = (size_t) (std::max (0, newBars) * kDrumStepsPerBar * kDrumLanes); i < steps.size(); ++i) n += steps[i].on(); return n;
}
void DrumPattern::setBars (int newBars) { bars = newBars <= 2 ? 2 : newBars <= 4 ? 4 : 8; steps.resize ((size_t) (lines() * kDrumLanes)); }

DrumKit::DrumKit()
{
    song.name = "DRUM LAB"; song.numTracks = kDrumLanes; song.blocks.assign (kDrumPatterns, Block {}); song.sequence = { 0 }; song.sections.clear();
    song.grooveKind = 0; song.ledFilterAtStart = false;
    for (int l = 0; l < kDrumLanes; ++l) { auto& in = song.instruments[(size_t) l]; in = Instrument {}; in.amigaPan = false; in.pan = 128; }
    compileAll();
}
Cell DrumKit::cellFor (const DrumStep& s, int lane)
{
    Cell c; if (! s.on()) return c;
    c.note = (uint8_t) std::clamp (37 + (int) s.pitch, 1, (int) kNoteMax); c.instr = (uint8_t) (lane + 1);
    c.cmd = 0xC; c.param = (uint8_t) std::clamp ((int) std::lround (s.vel * 64.0 / 127.0), 1, 64); c.cmd2 = s.cmd; c.param2 = s.param; return c;
}
void DrumKit::compile (int p)
{
    if (p < 0 || p >= kDrumPatterns) return;
    auto& pt = pattern[(size_t) p]; auto& b = song.blocks[(size_t) p]; b.lines = pt.lines(); auto& t = timing[(size_t) p]; t.assign (pt.steps.size(), StepTiming {});
    for (int s = 0; s < b.lines; ++s) for (int l = 0; l < kDrumLanes; ++l)
    { const auto& st = pt.at (l, s); b.at (s, l) = cellFor (st, l); t[(size_t) (s * kDrumLanes + l)] = { (uint8_t) std::clamp ((int) st.hits, 1, kDrumMaxHits), (uint8_t) std::clamp ((int) st.late, 0, kDrumMaxLate) }; }
}
const StepTiming* DrumKit::row (int block, int line) const
{
    if (block < 0 || block >= kDrumPatterns) return nullptr;
    const auto& t = timing[(size_t) block]; const size_t at = (size_t) (line * kDrumLanes); return line >= 0 && at + kDrumLanes <= t.size() ? t.data() + at : nullptr;
}
void DrumKit::setLane (int lane, const Instrument& from, const std::string& name)
{
    if (lane < 0 || lane >= kDrumLanes) return;
    auto& in = song.instruments[(size_t) lane]; in = from;
    in.name = name; in.plugin = false; in.pluginKey.clear(); in.pluginName.clear(); in.pluginState.clear(); in.midiOut = in.cvOut = false; in.kit.reset (nullptr); in.rom.reset();
    in.phrases.clear(); in.layerFrom = in.layerTrack = -1; in.switchedOff = false; in.mono = false;
    if (in.amigaPan) { in.amigaPan = false; in.pan = 128; }   // (a lane has no Amiga side: it is placed by its own PAN)
}
void makeDrumLab (Instrument& in)
{
    in = Instrument {}; in.plugin = true; in.pluginKey = kDrumLabKey; in.pluginName = "TWISTED DRUM LAB"; in.name = "DRUM LAB"; in.volume = 64; in.kit.reset (new DrumKit);
}

// ---- playing
struct DrumLabSynth::Impl
{
    Player player; const DrumKit* kit = nullptr; double rate = 48000; int64_t clock = 0;
    enum Kind { On, Off, AllOff, Tick, Hear };
    struct Ev { Kind kind; int offset, a, b, c; SongTick t; };
    static constexpr int kMaxEv = 512; Ev ev[kMaxEv]; int n = 0;
    struct Later { int64_t at = 0; SongTick t; }; static constexpr int kMaxLater = 64; Later later[kMaxLater]; int nLater = 0;   // (a note that began between two ticks: its ticks follow the song's by as much)
    SongTick last; int64_t lastAt = -1, shift = 0;
    bool running = false, now = false; int cur = -1, queued = -1, armed = -1, note = -1;
    float gain = 1, gainTo = 1, gainNext = 1; double selfLeft = 0; int songTempo = 125, songSpeed = 6;
    void push (Kind k, int offset, int a = 0, int b = 0, int c = 0, const SongTick* t = nullptr) { if (n < kMaxEv) { ev[n++] = { k, std::max (0, offset), a, b, c, t != nullptr ? *t : SongTick {} }; } }
};

DrumLabSynth::DrumLabSynth() : d (std::make_unique<Impl>()) { d->player.inner = true; }
DrumLabSynth::~DrumLabSynth() = default;
MixerEngine& DrumLabSynth::mixer() { return d->player.mixer(); }
void DrumLabSynth::prepare (double sampleRate, int) { d->rate = sampleRate; d->player.setSampleRate (sampleRate); }
void DrumLabSynth::noteOn (int m, int vel, int offset) { d->push (Impl::On, offset, m, vel, live ? 1 : 0); }
void DrumLabSynth::noteOff (int m, int offset) { d->push (Impl::Off, offset, m); }
void DrumLabSynth::allNotesOff (int offset) { d->push (Impl::AllOff, offset); }
void DrumLabSynth::songTick (const SongTick& t) { d->push (Impl::Tick, t.offset, 0, 0, 0, &t); }
void DrumLabSynth::hearLane (int lane, int velocity, int pitch) { d->push (Impl::Hear, 0, lane, velocity, pitch); }
void DrumLabSynth::playerOptions (const PaulaOptions& o) { d->player.options = o; }
void DrumLabSynth::updateSong (const Song& s) { d->songTempo = std::clamp (s.tempo, 32, 255); d->songSpeed = std::clamp (s.speed, 1, 31); }
int  DrumLabSynth::latency() const { return d->player.mixer().totalLatency(); }
void DrumLabSynth::update (const Instrument& in)
{
    auto& p = d->player; const auto* k = in.kit.get();
    if (k != d->kit) { d->kit = k; p.setSong (k != nullptr ? &k->song : nullptr); p.steps = k; }
    if (k != nullptr) for (int l = 0; l < kDrumLanes; ++l) p.mute[l].store (! k->heard (l), std::memory_order_relaxed);
}

void DrumLabSynth::render (float* left, float* right, int numSamples)
{
    auto& q = *d; auto& p = q.player;
    if (q.kit == nullptr) { std::fill (left, left + numSamples, 0.0f); std::fill (right, right + numSamples, 0.0f); q.n = 0; q.clock += numSamples; return; }
    auto innerTick = [&] (const SongTick& t)
    {
        if (p.innerAtLine() && q.queued >= 0)
        {
            const int line = p.innerLine(); const auto how = q.kit->change;
            if (q.now || line == 0 || (how == DrumChange::NextBar && line % kDrumStepsPerBar == 0)) { p.startInner (q.queued); q.cur = q.queued; q.queued = -1; q.now = false; q.gainTo = q.gainNext; }
        }
        if (p.innerAtLine()) { uiStep.store (p.innerLine(), std::memory_order_relaxed); uiPattern.store (q.cur, std::memory_order_relaxed); }
        p.runTick (t.speed, t.tempo, t.tempoOverride, t.remain);
    };
    auto own = [&] { SongTick t; t.speed = q.songSpeed; t.tempo = q.songTempo; t.samplesPerTick = q.rate * 2.5 / q.songTempo; return t; };
    int i = 0, pos = 0;
    auto tickHere = [&] (int offset) { for (int k = i; k < q.n && q.ev[k].offset <= offset; ++k) if (q.ev[k].kind == Impl::Tick) return true; return false; };
    // a pattern from its top, now
    auto start = [&] (int pat, float g)
    {
        if (! q.running) q.gain = g;
        q.running = true; q.cur = pat; q.queued = q.armed = -1; q.now = false; q.gainTo = g; q.nLater = 0; p.startInner (pat);
        if (! songPlays || q.lastAt < 0) { q.selfLeft = 0; q.shift = 0; return; }
        if (tickHere (pos)) { q.shift = 0; return; }        // (the song's tick at this sample runs its first line)
        q.shift = std::max<int64_t> (0, q.clock + pos - q.lastAt); innerTick (q.last);
    };
    auto stopPattern = [&] { q.running = false; q.cur = q.queued = q.armed = q.note = -1; q.nLater = 0; };
    while (pos < numSamples)
    {
        // everything due at this sample, in the order it was said
        for (; i < q.n && q.ev[i].offset <= pos; ++i)
        {
            const auto e = q.ev[i];
            if (e.kind == Impl::On)
            {
                const int pat = e.a - kDrumFirstNote; if (pat < 0 || pat >= kDrumPatterns) continue;
                const float g = (float) std::clamp (e.b, 1, 127) / 127.0f; q.note = e.a;
                if (! q.running) { if (e.c != 0 && songPlays) { q.armed = pat; q.gainNext = g; } else { ++i; start (pat, g); --i; } }   // (from the keys while the song plays: with its next line)
                else if (q.kit->change == DrumChange::Now && e.c == 0) { ++i; start (pat, g); --i; }
                else { q.queued = pat; q.gainNext = g; q.now = q.kit->change == DrumChange::Now; }
            }
            else if (e.kind == Impl::Off)
            {
                bool again = false; for (int k = i + 1; k < q.n && q.ev[k].offset == e.offset; ++k) again = again || q.ev[k].kind == Impl::On;
                if (! again && e.a == q.note) { stopPattern(); p.haltInner(); }   // (OFF: no more steps; what was struck rings out)
            }
            else if (e.kind == Impl::AllOff) { stopPattern(); p.stop(); }
            else if (e.kind == Impl::Hear) { DrumStep s; s.vel = (uint8_t) std::clamp (e.b, 1, 127); s.pitch = (int8_t) std::clamp (e.c, -24, 24); if (e.a >= 0 && e.a < kDrumLanes) { p.mute[e.a].store (false, std::memory_order_relaxed); if (! q.running) q.gain = q.gainTo = 1.0f; p.strikeTrack (e.a, DrumKit::cellFor (s, e.a)); } }
            else if (e.kind == Impl::Tick)
            {
                q.last = e.t; q.lastAt = q.clock + e.offset;
                if (q.armed >= 0 && e.t.tick == 0) { const int a = q.armed; start (a, q.gainNext); q.shift = 0; }
                if (! q.running) continue;
                if (q.shift == 0) innerTick (e.t);
                else if (q.nLater < Impl::kMaxLater) q.later[q.nLater++] = { q.lastAt + q.shift, e.t };
            }
        }
        while (q.nLater > 0 && q.later[0].at <= q.clock + pos) { innerTick (q.later[0].t); std::copy (q.later + 1, q.later + q.nLater, q.later); --q.nLater; }
        if (q.running && ! songPlays && q.selfLeft <= 0) { auto t = own(); t.remain = q.selfLeft; innerTick (t); q.selfLeft += t.samplesPerTick; }
        // the sound up to whatever comes next
        int to = numSamples; if (i < q.n) to = std::min (to, q.ev[i].offset);
        if (q.nLater > 0) to = std::min<int64_t> (to, q.later[0].at - q.clock);
        if (q.running && ! songPlays) to = std::min (to, pos + std::max (1, (int) std::ceil (q.selfLeft)));
        to = std::max (to, pos + 1); const int len = to - pos;
        p.render (left + pos, right + pos, len); if (! songPlays) q.selfLeft -= len;
        if (q.gain != 1.0f || q.gainTo != 1.0f)
        {
            const float step = 1.0f / (float) (0.005 * q.rate);
            for (int k = pos; k < to; ++k) { q.gain += std::clamp (q.gainTo - q.gain, -step, step); left[k] *= q.gain; right[k] *= q.gain; }
        }
        pos = to;
    }
    q.n = 0; q.clock += numSamples;
    if (! q.running) { uiStep.store (-1, std::memory_order_relaxed); uiPattern.store (-1, std::memory_order_relaxed); }
    uiQueued.store (q.queued >= 0 ? q.queued : q.armed, std::memory_order_relaxed);
    for (int l = 0; l < kDrumLanes; ++l) uiLane[l].store (p.uiLevel[l].load (std::memory_order_relaxed), std::memory_order_relaxed);
}

std::unique_ptr<PluginSynth> createDrumLabSynth (double sampleRate) { auto s = std::make_unique<DrumLabSynth>(); s->prepare (sampleRate, 512); return s; }
} // namespace prv
