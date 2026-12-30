// Paula's Revenge - (CP17 review s6) hosted plug-ins for an offline render on a thread of its own. Their lifecycle - made (with their
// saved state), prepared at the render's rate and destroyed - happens on the message thread, where AU and VST3 expect it; the render
// thread only plays them (process / reset / parameters, as an audio thread does). Each instance is handed out once per render; its
// stand-in owns nothing, so the render's player can end on its own thread and the instance is released on the message thread afterwards.
// Used by the BOUNCE dialog and RENDER WAV's THE HIGHLIGHTED RANGE.
#pragma once
#include <JuceHeader.h>
#include <map>
#include <set>
#include "../engine/Effects.h"
#include "../engine/PluginSynth.h"
#include "../engine/BuiltinSynths.h"
#include "../engine/Mixer.h"
#include "../engine/Bounce.h"
#include "../engine/DrumLabOps.h"

namespace prv::ui
{
// ---- (CP17 review s6) hosted plug-ins for a render. Their lifecycle - made (with their saved state), prepared at the render's rate and
// destroyed - happens on the message thread, where AU and VST3 expect it; the render thread only plays them (process / reset /
// parameters, as an audio thread does). Each instance is handed out once; its stand-in owns nothing, so the render's player can end on
// its own thread and the instance is released here afterwards.
// (CP19 review s2) which hosted plug-in the render thread is inside, and since when - so a plug-in that doesn't come back from a
// block can be named (RenderJob::stuckSeconds). Two relaxed stores around each call: nothing that can block
struct RenderWatch
{
    std::atomic<int> inside { -1 };      // insert slot s: s; instrument i: 1000 + i; -1: in none
    std::atomic<double> since { 0.0 };   // juce::Time::getMillisecondCounterHiRes() when it went in
    struct In
    {
        RenderWatch* w;
        In (RenderWatch* x, int id) : w (x) { if (w != nullptr) { w->since.store (juce::Time::getMillisecondCounterHiRes()); w->inside.store (id); } }
        ~In() { if (w != nullptr) w->inside.store (-1); }
    };
};
struct HeldEffect : Effect
{
    Effect* in;
    RenderWatch* w = nullptr;
    int id = -1;
    HeldEffect (Effect* e, RenderWatch* x = nullptr, int i = -1) : in (e), w (x), id (i) {}
    void prepare (double) override {}   // (prepared at the render's rate on the message thread)
    void reset() override { RenderWatch::In g (w, id); in->reset(); }
    void process (float* l, float* r, int n, const float* p, double bpm) override { RenderWatch::In g (w, id); in->process (l, r, n, p, bpm); }
    void setParameter (int i, float v) override { RenderWatch::In g (w, id); in->setParameter (i, v); }
    int latency() const override { return in->latency(); }
    void setTransport (double ppq, bool playing, bool hit) override { RenderWatch::In g (w, id); in->setTransport (ppq, playing, hit); }
    int position() const override { return in->position(); }
    void setEnhanced (bool on) override { in->setEnhanced (on); }
    float gainReductionDb() const override { return in->gainReductionDb(); }
};
struct HeldSynth : PluginSynth
{
    PluginSynth* in;
    RenderWatch* w = nullptr;
    int id = -1;
    HeldSynth (PluginSynth* s, RenderWatch* x = nullptr, int i = -1) : in (s), w (x), id (i) {}
    void prepare (double, int) override {}   // (prepared on the message thread)
    void noteOn (int n, int v, int o) override { RenderWatch::In g (w, id); in->noteOn (n, v, o); }
    void noteOff (int n, int o) override { RenderWatch::In g (w, id); in->noteOff (n, o); }
    void allNotesOff (int o) override { RenderWatch::In g (w, id); in->allNotesOff (o); }
    void pitchBend (int v, int o) override { RenderWatch::In g (w, id); in->pitchBend (v, o); }
    void controller (int c, int v, int o) override { RenderWatch::In g (w, id); in->controller (c, v, o); }
    void setParameter (int i, float v) override { RenderWatch::In g (w, id); in->setParameter (i, v); }
    void setParameterAt (int i, float v, int o) override { RenderWatch::In g (w, id); in->setParameterAt (i, v, o); }
    void render (float* l, float* r, int n) override { RenderWatch::In g (w, id); in->render (l, r, n); }
    int latency() const override { return in->latency(); }
    void update (const Instrument& x) override { RenderWatch::In g (w, id); in->update (x); }
    void restoreParameter (int i) override { RenderWatch::In g (w, id); in->restoreParameter (i); }
    float parameterBase (int i) const override { return in->parameterBase (i); }   // (MOD-V4)
    void lineVolume (int c) override { RenderWatch::In g (w, id); in->lineVolume (c); }
    void updateSong (const Song& s) override { RenderWatch::In g (w, id); in->updateSong (s); }
    void transport (double ppq, double bpm, bool playing) override { RenderWatch::In g (w, id); in->transport (ppq, bpm, playing); }
};
struct HeldPlugins
{
    std::map<int, std::unique_ptr<Effect>> fx;
    std::map<int, std::unique_ptr<PluginSynth>> synths;
    std::set<int> fxGiven, synthsGiven;   // (touched by the render thread only, while it runs)
    std::map<int, juce::String> names;    // (CP19 review s2) slot s: s; instrument i: 1000 + i - for "X ISN'T RESPONDING"
    RenderWatch watch;
};

// make and prepare (here, on the message thread) the hosted plug-ins the render needs (needs: renderNeeds of its range - a plug-in outside
// it isn't made, so it can't fail the render; nullptr: every one in the song); the factories hand them to the render thread. leftOut:
// those that couldn't be made (their names); failedSlots / failedSynths: which (CP18 review s7: the caller decides what that means)
inline void holdPlugins (HeldPlugins& h, const Song& song, double rate,
                         const std::function<std::unique_ptr<Effect> (int, const FxSlot&, double)>& realFx,
                         const std::function<std::unique_ptr<PluginSynth> (int, const Instrument&, double)>& realSynth,
                         std::vector<juce::String>& leftOut,
                         std::function<std::unique_ptr<Effect> (int, const FxSlot&, double)>& fxOut,
                         std::function<std::unique_ptr<PluginSynth> (int, const Instrument&, double)>& synthOut,
                         const RenderNeeds* needs = nullptr, std::vector<int>* failedSlots = nullptr, std::vector<int>* failedSynths = nullptr)
{
    std::vector<int> slots, synths;
    if (needs != nullptr) { slots = needs->slots; synths = needs->synths; }
    else
    {
        for (int s = 0; s < kTotalSlots; ++s) if (song.mixer.slot (s).type == FxType::Plugin) slots.push_back (s);
        for (int i = 0; i < kMaxInstruments; ++i)
        {
            const auto& in = song.instruments[(size_t) i];
            if (in.isPlugin() && ! in.isBuiltin() && ! in.isMidiOut() && ! in.isCvOut()) synths.push_back (i);
        }
    }
    for (int s : slots)
    {
        const auto& sl = song.mixer.slot (s);
        if (sl.type != FxType::Plugin) continue;
        if (auto e = realFx ? realFx (s, sl, rate) : nullptr) { e->prepare (rate); h.fx[s] = std::move (e); h.names[s] = juce::String (sl.pluginName).toUpperCase(); }
        else { leftOut.push_back (juce::String (sl.pluginName).toUpperCase()); if (failedSlots != nullptr) failedSlots->push_back (s); }
    }
    for (int i : synths)
    {
        const auto& in = song.instruments[(size_t) i];
        if (auto sy = realSynth ? realSynth (i, in, rate) : nullptr) { sy->prepare (rate, MixerEngine::kMaxBlock); if (const auto why = sy->incomplete(); ! why.empty()) { leftOut.push_back (juce::String::fromUTF8 (why.c_str())); if (failedSynths != nullptr) failedSynths->push_back (i); } h.synths[i] = std::move (sy); h.names[1000 + i] = juce::String (in.pluginName).toUpperCase(); }
        else { leftOut.push_back (juce::String (in.pluginName).toUpperCase()); if (failedSynths != nullptr) failedSynths->push_back (i); }
    }
    // (item 34) a DRUM LAB's lanes' own plug-ins, held the same way
    for (int i = 0; i < kMaxInstruments; ++i)
    {
        const auto& in = song.instruments[(size_t) i]; if (! in.isDrumLab()) continue;
        for (int l = 0; l < kDrumLanes; ++l) for (int k = 0; k < kInstInserts; ++k)
        {
            const auto& sl = in.kit.get()->song.mixer.inst[l][k]; if (sl.type != FxType::Plugin || sl.bypass || ! in.kit.get()->laneUsed (l)) continue;
            const int at = lanePluginPlace (i, instrumentSlot (l, k));
            if (auto e = realFx ? realFx (at, sl, rate) : nullptr) { e->prepare (rate); h.fx[at] = std::move (e); h.names[at] = juce::String (sl.pluginName).toUpperCase(); }
            else leftOut.push_back (juce::String (sl.pluginName).toUpperCase());
        }
    }
    auto* hp = &h;
    fxOut = [hp] (int s, const FxSlot&, double) -> std::unique_ptr<Effect>
    {
        auto it = hp->fx.find (s);
        if (it == hp->fx.end() || ! hp->fxGiven.insert (s).second) return nullptr;   // (never one instance played twice)
        return std::make_unique<HeldEffect> (it->second.get(), &hp->watch, s);
    };
    synthOut = [hp] (int i, const Instrument& in, double sr) -> std::unique_ptr<PluginSynth>
    {
        if (in.isBuiltin()) return createBuiltinSynth (in, sr, [hp, i] (int s, const FxSlot&, double) -> std::unique_ptr<Effect>
        {
            const int at = lanePluginPlace (i, s); auto it = hp->fx.find (at); if (it == hp->fx.end() || ! hp->fxGiven.insert (at).second) return nullptr;
            return std::make_unique<HeldEffect> (it->second.get(), &hp->watch, at);
        });   // (a built-in synth: plain C++, made where it plays)
        auto it = hp->synths.find (i);
        if (it == hp->synths.end() || ! hp->synthsGiven.insert (i).second) return nullptr;
        return std::make_unique<HeldSynth> (it->second.get(), &hp->watch, 1000 + i);
    };
}
} // namespace prv::ui
