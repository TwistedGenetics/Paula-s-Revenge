// Paula's Revenge - (Production Workflow item 40, CP15 review s8) your named EQ presets, kept on this computer in the app's settings: one
// list for every EQ page (an instrument's, a track's, a group's, a return's, the master's), each preset the 8 points of one set
#pragma once

#include <JuceHeader.h>
#include "../Prefs.h"
#include "../engine/MixerTypes.h"

namespace prv::ui::eqpresets
{
struct EqPreset
{
    std::string name;
    EqBand band[kEqBands];
};

inline juce::String encode (const std::vector<EqPreset>& all)
{
    juce::Array<juce::var> arr;
    for (const auto& pr : all)
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("name", juce::String (pr.name));
        juce::Array<juce::var> bands;
        for (const auto& b : pr.band)
        {
            auto* bo = new juce::DynamicObject();
            bo->setProperty ("used", b.used); bo->setProperty ("on", b.on); bo->setProperty ("type", (int) b.type);
            bo->setProperty ("freq", (double) b.freq); bo->setProperty ("gain", (double) b.gain); bo->setProperty ("q", (double) b.q);
            bands.add (juce::var (bo));
        }
        o->setProperty ("bands", bands);
        arr.add (juce::var (o));
    }
    return juce::JSON::toString (juce::var (arr), true);
}

inline std::vector<EqPreset> decode (const juce::String& text)
{
    std::vector<EqPreset> out;
    const auto v = juce::JSON::parse (text);
    if (auto* arr = v.getArray())
        for (const auto& e : *arr)
        {
            const auto name = e.getProperty ("name", "").toString().toUpperCase().trim();
            auto* bands = e.getProperty ("bands", {}).getArray();
            if (name.isEmpty() || bands == nullptr) continue;
            EqPreset pr;
            pr.name = name.substring (0, 24).toStdString();
            for (int i = 0; i < kEqBands && i < bands->size(); ++i)
            {
                const auto& bv = (*bands)[i];
                EqBand b;
                b.used = (bool) bv.getProperty ("used", false);
                if (! b.used) continue;
                b.on = (bool) bv.getProperty ("on", true);
                b.type = (EqType) juce::jlimit (0, (int) EqType::Count - 1, (int) bv.getProperty ("type", 0));
                b.freq = juce::jlimit (kEqMinHz, kEqMaxHz, (float) (double) bv.getProperty ("freq", 1000.0));
                b.gain = juce::jlimit (-kEqMaxDb, kEqMaxDb, (float) (double) bv.getProperty ("gain", 0.0));
                b.q = juce::jlimit (0.1f, 10.0f, (float) (double) bv.getProperty ("q", 1.0));
                pr.band[i] = b;
            }
            out.push_back (std::move (pr));
        }
    return out;
}

inline std::vector<EqPreset> all()
{
    auto v = decode (prefs().getValue ("eqPresets"));
    std::sort (v.begin(), v.end(), [] (const EqPreset& a, const EqPreset& b) { return a.name < b.name; });
    return v;
}
inline void store (const std::vector<EqPreset>& v) { prefs().setValue ("eqPresets", encode (v)); prefs().saveIfNeeded(); }

// the set heard now as a preset of yours (one of the same name is replaced)
inline void save (const juce::String& name, const ChannelEq& eq)
{
    EqPreset pr;
    pr.name = name.toUpperCase().trim().substring (0, 24).toStdString();
    if (pr.name.empty()) return;
    for (int i = 0; i < kEqBands; ++i) pr.band[i] = eq.band[i].used ? eq.band[i] : EqBand {};
    auto v = all();
    v.erase (std::remove_if (v.begin(), v.end(), [&] (const EqPreset& x) { return x.name == pr.name; }), v.end());
    v.push_back (pr);
    store (v);
}

inline void remove (const std::string& name)
{
    auto v = all();
    v.erase (std::remove_if (v.begin(), v.end(), [&] (const EqPreset& x) { return x.name == name; }), v.end());
    store (v);
}
} // namespace prv::ui::eqpresets
