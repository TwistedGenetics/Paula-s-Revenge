#include "DrumLayers.h"
#include "BreakLab.h"
#include <algorithm>
#include <cmath>

namespace prv
{
const char* layerSlotName (int s) { static const char* n[kLayerSlots] = { "KICK 1", "KICK 2", "SNARE 1", "SNARE 2" }; return n[std::clamp (s, 0, kLayerSlots - 1)]; }

void LayerSlot::keepInRange()
{
    auto to = [] (float& v, float lo, float hi, float other) { v = std::isfinite (v) ? std::clamp (v, lo, hi) : other; };
    to (volume, kLayerSilent, 6.0f, -14.0f); to (pan, -100.0f, 100.0f, 0.0f); coarse = std::clamp (coarse, -24, 24); to (fine, -100.0f, 100.0f, 0.0f);
    to (start, 0.0f, 99.0f, 0.0f); to (end, 1.0f, 100.0f, 100.0f); if (end < start + 1.0f) end = start + 1.0f;
    to (attack, 0.0f, 100.0f, 0.0f); to (decay, 0.0f, 1000.0f, 120.0f); to (sustain, 0.0f, 100.0f, 100.0f); to (release, 0.0f, 500.0f, 8.0f);
    if (filter > FilterType::BandPass) filter = FilterType::Off;
    to (cutoff, 20.0f, 20000.0f, 18000.0f); to (resonance, 0.0f, 100.0f, 0.0f); to (align, kLayerEarliest, kLayerLatest, 0.0f);
}

static float dbGain (float db) { return db <= kLayerSilent ? 0.0f : db == 0.0f ? 1.0f : std::pow (10.0f, db / 20.0f); }
float BreakLayers::breakGain() const { return dbGain (breakDb); }
float BreakLayers::trimGain() const { return dbGain (trimDb); }

const BreakLayers::Hit* BreakLayers::hitAt (double at, double within) const
{
    const Hit* best = nullptr; double least = within;
    for (auto i = std::lower_bound (hits.begin(), hits.end(), at - within, [] (const Hit& h, double a) { return h.at < a; }); i != hits.end() && i->at <= at + within; ++i)
        if (const double d = std::abs (i->at - at); d <= least) { best = &*i; least = d; }
    return best;
}

std::shared_ptr<const Instrument> layerSample (const Instrument& in)
{
    if (! in.hasData()) return nullptr;
    auto s = std::make_shared<Instrument>(); const auto a = (std::ptrdiff_t) in.rangeStart(), b = (std::ptrdiff_t) in.rangeEnd(); if (b <= a) return nullptr;
    s->data.assign (in.data.begin() + a, in.data.begin() + b); if (in.isStereo()) s->dataR.assign (in.dataR.begin() + a, in.dataR.begin() + b);
    s->name = in.name; s->sourcePath = in.sourcePath; s->sourceRel = in.sourceRel; s->rate = s->natRate = in.natRate > 0 ? in.natRate : in.rate; return s;
}

std::vector<BreakLayers::Hit> layerHits (const Instrument& in, const std::vector<int>& points, const std::vector<HitKind>& kinds)
{
    std::vector<BreakLayers::Hit> h; const auto& d = in.stretchSrc.empty() ? in.data : in.stretchSrc.data; if (d.empty()) return h;
    for (size_t i = 0; i < points.size(); ++i) h.push_back ({ std::clamp ((double) points[i] / (double) d.size(), 0.0, 1.0), i < kinds.size() ? kinds[i] : HitKind::Other });
    std::stable_sort (h.begin(), h.end(), [] (const auto& a, const auto& b) { return a.at < b.at; }); return h;
}

int layerFrames (const Instrument& in) { return (int) (in.stretchSrc.empty() ? in.data.size() : in.stretchSrc.data.size()); }

std::shared_ptr<const BreakLayers> layersLookedAtAgain (const Instrument& in)
{
    if (in.layers == nullptr || ! in.hasData()) return nullptr;
    const auto& own = in.stretchSrc.empty() ? in.slices : in.stretchSrc.slices; const double n = std::max (1, layerFrames (in)); const auto& h = in.layers->hits;
    bool same = in.layers->frames == layerFrames (in) && (own.empty() || own.size() == h.size()); for (size_t i = 0; same && i < own.size(); ++i) same = std::abs (h[i].at * n - own[i]) < 0.5;
    if (same) return nullptr;
    const auto lab = labFor (in); auto l = std::make_shared<BreakLayers> (*in.layers); l->hits = layerHits (in, lab.points(), labKinds (in, lab)); l->frames = layerFrames (in); return l;
}

void addLayers (LabAudio& a, const BreakLayers& l, const std::vector<HitKind>& kinds, bool ring, const std::atomic<bool>* stop)
{
    const float trim = l.trimGain(), own = l.breakGain() * trim; if (a.right.empty()) a.right = a.left; for (auto* c : { &a.left, &a.right }) for (auto& v : *c) v *= own;
    if (l.sound() && ! a.left.empty())
    {
        // the break itself silent, played from the keys, hit by hit
        auto song = std::make_unique<Song>(); auto& in = song->instruments[0]; in.data.assign (a.left.size(), 0); in.dataR = in.data; in.rate = in.natRate = a.rate; in.slices = a.points; in.sliceKeys = true;
        auto q = l; q.hits = layerHits (in, a.points, kinds); q.breakDb = 0.0f; setLayers (in, q); auto p = std::make_unique<Player>(); p->options.model = PaulaOptions::Model::Clean; p->options.zeroOrderHold = p->options.eightBit = false; p->bare = true; p->setSampleRate (a.rate); p->setSong (song.get());
        constexpr int kB = 256; float L[kB], R[kB]; const int n = (int) a.points.size(), late = std::min (Player::kLayerLateMost, (int) std::lround (l.earliest() * a.rate / 1000.0)); const size_t was = a.left.size(), most = was + (ring ? (size_t) (10 * a.rate) : 0); size_t at = 0; int k = 0;
        while (at < most + (size_t) late && ! (stop != nullptr && stop->load()))
        {
            while (k < n && (size_t) a.points[(size_t) k] <= at) { p->jamNoteOn (noteForSlice (k, n), 0, 127, -1, -1, false); ++k; } if (at >= was && p->layersSounding() == 0) break;
            const int m = (int) std::min<size_t> ({ (size_t) kB, k < n ? (size_t) a.points[(size_t) k] - at : (size_t) kB, most + (size_t) late - at }); p->render (L, R, m);
            for (int i = 0; i < m; ++i) { const size_t to = at + (size_t) i; if (to < (size_t) late) continue; const size_t o = to - (size_t) late; if (o >= a.left.size()) { if (! ring) break; a.left.push_back (0.0f); a.right.push_back (0.0f); } a.left[o] += L[i] * 2.0f; a.right[o] += R[i] * 2.0f; }   // (a key's stereo sound plays at half)
            at += (size_t) m;
        }
    }
    a.peak = 0.0f; for (const auto* c : { &a.left, &a.right }) for (float v : *c) a.peak = std::max (a.peak, std::abs (v));
}

bool makeFeed (Song& t, const Song& song, int track, int instrument, const PaulaOptions& opts, double rate, int lines, Player::Feed& f, const std::atomic<bool>* stop)
{
    // what its chain does is left to the chain: VOL, OUT, UTILITY, EQ, effects. Where the track stands, and the machine, are its own
    auto& in = t.instruments[0]; in.volume = 64; in.outDb = 0.0f; in.utilWidth = 1.0f; in.utilMonoHz = 0.0f; in.eq = {}; in.bank = {}; t.trackPan[0] = song.trackPan[(size_t) track]; t.trackChannel[0] = (int8_t) song.channelOf (track);
    auto p = std::make_unique<Player>(); p->options = opts; p->bare = true; p->setSampleRate (rate); p->setSong (&t); p->playBlock (0, 0); const double whole = rate * 2.5 / std::max (1, t.tempo) * std::max (1, t.speed) * lines; const int n = (int) std::max (64l, std::lround (whole)), from = std::max (1, (int) std::ceil (whole - 1e-6) - 1); constexpr int kB = 512;   // (from: the very sample its first line comes round on)
    // (the second time round: what rings past the end is heard over the start)
    f.l.assign ((size_t) n, 0.0f); f.r.assign ((size_t) n, 0.0f); std::vector<float> a ((size_t) kB), b ((size_t) kB);
    for (int at = 0; at < from + n; ) { if (stop != nullptr && stop->load()) return false; const int m = std::min (kB, (at < from ? from : from + n) - at); if (at < from) p->render (a.data(), b.data(), m); else p->render (f.l.data() + (at - from), f.r.data() + (at - from), m); at += m; }
    f.instr = instrument; f.track = track; f.lines = lines; f.hits.clear(); const auto& blk = t.blocks[0]; for (int l = 0; l < lines; ++l) if (const auto& c = blk.at (l, 0); c.note > 0 && c.note <= kNoteMax) { uint8_t v = 64; if (! c.has (0xC, v)) v = 64; f.hits.push_back ({ (int) ((long long) l * n / lines), c.note, (float) std::min<int> (v, 64) / 64.0f }); }
    return true;
}

std::vector<std::string> samplePaths (const Song& s)
{
    std::vector<std::string> v; auto add = [&v] (const std::string& p) { if (! p.empty() && std::find (v.begin(), v.end(), p) == v.end()) v.push_back (p); };
    for (const auto& in : s.instruments) { add (in.sourcePath); if (in.layers != nullptr) for (const auto& l : in.layers->slot) if (l.sample != nullptr) add (l.sample->sourcePath); } return v;
}

void setLayers (Instrument& in, const BreakLayers& l)
{
    if (! l.any()) { in.layers.reset(); return; }
    auto n = std::make_shared<BreakLayers> (l); n->frames = layerFrames (in); for (auto& s : n->slot) s.keepInRange(); n->breakDb = std::isfinite (n->breakDb) ? std::clamp (n->breakDb, kLayerSilent, 6.0f) : 0.0f; n->trimDb = std::isfinite (n->trimDb) ? std::clamp (n->trimDb, -24.0f, 6.0f) : 0.0f; in.layers = std::move (n);
}
} // namespace prv
