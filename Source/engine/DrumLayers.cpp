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

std::vector<std::string> samplePaths (const Song& s)
{
    std::vector<std::string> v; auto add = [&v] (const std::string& p) { if (! p.empty() && std::find (v.begin(), v.end(), p) == v.end()) v.push_back (p); };
    for (const auto& in : s.instruments) { add (in.sourcePath); if (in.layers != nullptr) for (const auto& l : in.layers->slot) if (l.sample != nullptr) add (l.sample->sourcePath); } return v;
}

void setLayers (Instrument& in, const BreakLayers& l)
{
    if (! l.any()) { in.layers.reset(); return; }
    auto n = std::make_shared<BreakLayers> (l); n->frames = layerFrames (in); for (auto& s : n->slot) s.keepInRange(); in.layers = std::move (n);
}
} // namespace prv
