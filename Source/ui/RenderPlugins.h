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

namespace prv::ui
{
// ---- (CP17 review s6) hosted plug-ins for a render. Their lifecycle - made (with their saved state), prepared at the render's rate and
// destroyed - happens on the message thread, where AU and VST3 expect it; the render thread only plays them (process / reset /
// parameters, as an audio thread does). Each instance is handed out once; its stand-in owns nothing, so the render's player can end on
// its own thread and the instance is released here afterwards.
struct HeldEffect : Effect
{
    Effect* in;
    explicit HeldEffect (Effect* e) : in (e) {}
    void prepare (double) override {}   // (prepared at the render's rate on the message thread)
    void reset() override { in->reset(); }
    void process (float* l, float* r, int n, const float* p, double bpm) override { in->process (l, r, n, p, bpm); }
    void setParameter (int i, float v) override { in->setParameter (i, v); }
    int latency() const override { return in->latency(); }
    void setTransport (double ppq, bool playing, bool hit) override { in->setTransport (ppq, playing, hit); }
    int position() const override { return in->position(); }
    void setEnhanced (bool on) override { in->setEnhanced (on); }
    float gainReductionDb() const override { return in->gainReductionDb(); }
};
struct HeldSynth : PluginSynth
{
    PluginSynth* in;
    explicit HeldSynth (PluginSynth* s) : in (s) {}
    void prepare (double, int) override {}   // (prepared on the message thread)
    void noteOn (int n, int v, int o) override { in->noteOn (n, v, o); }
    void noteOff (int n, int o) override { in->noteOff (n, o); }
    void allNotesOff (int o) override { in->allNotesOff (o); }
    void pitchBend (int v, int o) override { in->pitchBend (v, o); }
    void controller (int c, int v, int o) override { in->controller (c, v, o); }
    void setParameter (int i, float v) override { in->setParameter (i, v); }
    void setParameterAt (int i, float v, int o) override { in->setParameterAt (i, v, o); }
    void render (float* l, float* r, int n) override { in->render (l, r, n); }
    int latency() const override { return in->latency(); }
    void update (const Instrument& x) override { in->update (x); }
    void restoreParameter (int i) override { in->restoreParameter (i); }
    void lineVolume (int c) override { in->lineVolume (c); }
    void updateSong (const Song& s) override { in->updateSong (s); }
    void transport (double ppq, double bpm, bool playing) override { in->transport (ppq, bpm, playing); }
};
struct HeldPlugins
{
    std::map<int, std::unique_ptr<Effect>> fx;
    std::map<int, std::unique_ptr<PluginSynth>> synths;
    std::set<int> fxGiven, synthsGiven;   // (touched by the render thread only, while it runs)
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
        if (auto e = realFx ? realFx (s, sl, rate) : nullptr) { e->prepare (rate); h.fx[s] = std::move (e); }
        else { leftOut.push_back (juce::String (sl.pluginName).toUpperCase()); if (failedSlots != nullptr) failedSlots->push_back (s); }
    }
    for (int i : synths)
    {
        const auto& in = song.instruments[(size_t) i];
        if (auto sy = realSynth ? realSynth (i, in, rate) : nullptr) { sy->prepare (rate, MixerEngine::kMaxBlock); h.synths[i] = std::move (sy); }
        else { leftOut.push_back (juce::String (in.pluginName).toUpperCase()); if (failedSynths != nullptr) failedSynths->push_back (i); }
    }
    auto* hp = &h;
    fxOut = [hp] (int s, const FxSlot&, double) -> std::unique_ptr<Effect>
    {
        auto it = hp->fx.find (s);
        if (it == hp->fx.end() || ! hp->fxGiven.insert (s).second) return nullptr;   // (never one instance played twice)
        return std::make_unique<HeldEffect> (it->second.get());
    };
    synthOut = [hp] (int i, const Instrument& in, double sr) -> std::unique_ptr<PluginSynth>
    {
        if (in.isBuiltin()) return createBuiltinSynth (in, sr);   // (a built-in synth: plain C++, made where it plays)
        auto it = hp->synths.find (i);
        if (it == hp->synths.end() || ! hp->synthsGiven.insert (i).second) return nullptr;
        return std::make_unique<HeldSynth> (it->second.get());
    };
}
} // namespace prv::ui
