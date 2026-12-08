// Paula's Revenge - presets for the built-in synths (SUB, REESE, RAVE, GRANULAR): the factory ones, and yours
// (MY PRESETS), kept on this computer in the app's settings so they work in any song
#pragma once

#include <JuceHeader.h>
#include "../Prefs.h"
#include "../engine/BuiltinSynths.h"
#include "../engine/RaveSynth.h"
#include "../engine/MorphSynth.h"
#include "../engine/AcidSynth.h"
#include "../engine/Tg101Synth.h"
#include "../engine/HelixSynth.h"
#include "../engine/CraftySynth.h"
#include "../engine/PadSynth.h"
#include "../engine/DrumSynth.h"
#include "../engine/ReeseSynth.h"

namespace prv::ui::synthpresets
{
struct Preset
{
    std::string name, key;         // key: the synth's pluginKey ("SYN:SUB")
    std::vector<float> values;     // its controls, as readBuiltinState gives them
    // (PF-011) the synth's whole settings block as the instrument holds it (the controls and its words - HELIX's own
    // tables, say): what loading puts back. Empty in a factory preset and in one saved before Beta 3 (the controls only).
    std::vector<uint8_t> state;
};

inline juce::String encode (const std::vector<Preset>& all)
{
    juce::Array<juce::var> arr;
    for (const auto& pr : all)
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("name", juce::String (pr.name));
        o->setProperty ("key", juce::String (pr.key));
        juce::Array<juce::var> vals;
        for (float v : pr.values) vals.add ((double) v);
        o->setProperty ("v", vals);
        if (! pr.state.empty()) o->setProperty ("st", juce::Base64::toBase64 (pr.state.data(), pr.state.size()));
        arr.add (juce::var (o));
    }
    return juce::JSON::toString (juce::var (arr), true);
}

inline std::vector<Preset> decode (const juce::String& text)
{
    std::vector<Preset> out;
    const auto v = juce::JSON::parse (text);
    if (auto* arr = v.getArray())
        for (const auto& e : *arr)
        {
            Preset pr;
            pr.name = e.getProperty ("name", "").toString().toUpperCase().trim().substring (0, 24).toStdString();
            pr.key = e.getProperty ("key", "").toString().toStdString();
            if (pr.name.empty() || builtinParams (pr.key).empty()) continue;
            if (auto* vals = e.getProperty ("v", {}).getArray())
                for (const auto& x : *vals) pr.values.push_back ((float) (double) x);
            // (a preset from before a control was added: the new one at its default)
            const auto defs = builtinDefaults (pr.key);
            for (size_t i = pr.values.size(); i < defs.size(); ++i) pr.values.push_back (defs[i]);
            pr.values.resize (defs.size());
            {
                juce::MemoryOutputStream bytes;
                const auto st = e.getProperty ("st", "").toString();
                if (st.isNotEmpty() && juce::Base64::convertFromBase64 (bytes, st)) pr.state.assign ((const uint8_t*) bytes.getData(), (const uint8_t*) bytes.getData() + bytes.getDataSize());
            }
            out.push_back (std::move (pr));
        }
    return out;
}

inline std::vector<Preset> all() { return decode (prefs().getValue ("synthPresets")); }
inline void store (const std::vector<Preset>& v) { prefs().setValue ("synthPresets", encode (v)); prefs().saveIfNeeded(); }

// yours for one synth, in name order
inline std::vector<Preset> mine (const std::string& key)
{
    std::vector<Preset> out;
    for (auto& pr : all()) if (pr.key == key) out.push_back (pr);
    std::sort (out.begin(), out.end(), [] (const Preset& a, const Preset& b) { return a.name < b.name; });
    return out;
}

// the synth's own: RAVE's nine sounds; for the others, their settings as they start
inline std::vector<Preset> factory (const std::string& key)
{
    std::vector<Preset> out;
    if (key == kRaveKey)
    {
        for (int t = 0; t < rave::Types; ++t) out.push_back ({ raveTypeName (t), key, ravePreset (t) });
        for (int t = 0; t < kRaveLayered; ++t) out.push_back ({ raveLayeredName (t), key, raveLayered (t) });   // (v0.83: layered)
    }
    else if (key == kMorphKey)
        for (int t = 0; t < kMorphPresets; ++t) out.push_back ({ morphPresetName (t), key, morphPreset (t) });
    else if (key == kAcidKey)
        for (int t = 0; t < kAcidPresets; ++t) out.push_back ({ acidPresetName (t), key, acidPreset (t) });
    else if (key == kTg101Key)
        for (int t = 0; t < kTg101Presets; ++t) out.push_back ({ tg101PresetName (t), key, tg101Preset (t) });
    else if (key == kHelixKey)
        for (int t = 0; t < helixPresetCount(); ++t) out.push_back ({ helixPresetName (t), key, helixPreset (t) });
    else if (key == kCraftyKey)
        for (int t = 0; t < craftyPresetCount(); ++t) out.push_back ({ craftyPresetName (t), key, craftyPreset (t) });
    else if (key == kGrainKey)
        for (int t = 0; t < kGrainPresets; ++t) out.push_back ({ grainPresetName (t), key, grainPreset (t) });
    else if (key == kSubKey)
        for (int t = 0; t < kSubPresets; ++t) out.push_back ({ subPresetName (t), key, subPreset (t) });
    else if (key == kReeseKey)
        for (int t = 0; t < kReesePresets; ++t) out.push_back ({ reesePresetName (t), key, reesePreset (t) });
    else if (key == kPadKey)
        for (int t = 0; t < kPadPresets; ++t) out.push_back ({ padPresetName (t), key, padPreset (t) });
    else if (isDrumKey (key))
        for (int t = 0; t < kDrumPresets; ++t) out.push_back ({ drumPresetName (key == kDrum909Key, t), key, drumPreset (key == kDrum909Key, t) });
    else if (! builtinParams (key).empty())
        out.push_back ({ "DEFAULTS", key, builtinDefaults (key) });
    return out;
}

inline void save (const Preset& pr)
{
    if (pr.name.empty() || builtinParams (pr.key).empty()) return;
    auto v = all();
    v.erase (std::remove_if (v.begin(), v.end(), [&] (const Preset& x) { return x.key == pr.key && x.name == pr.name; }), v.end());
    v.push_back (pr);
    store (v);
}

inline void remove (const std::string& key, const std::string& name)
{
    auto v = all();
    v.erase (std::remove_if (v.begin(), v.end(), [&] (const Preset& x) { return x.key == key && x.name == name; }), v.end());
    store (v);
}

// ---- (PF-011) a preset as a file, to keep, share or move to another computer: readable JSON, each control under its
// own name as well as in order, so a file still loads after a control is added or moved - and so another program can
// read it. (Not claimed to load in the stand-alone AU / VST versions of these synths: that has not been checked.)
constexpr const char* kPresetExt = ".ttpreset";
constexpr const char* kPresetFormat = "twisted-tracker-synth-preset";

inline bool exportTo (const juce::File& file, const Preset& pr)
{
    const auto& ps = builtinParams (pr.key);
    if (pr.name.empty() || ps.empty()) return false;
    auto* o = new juce::DynamicObject();
    o->setProperty ("format", kPresetFormat);
    o->setProperty ("version", 1);
    o->setProperty ("synth", juce::String (pr.key));
    o->setProperty ("name", juce::String (pr.name));
    juce::Array<juce::var> vals;
    auto* named = new juce::DynamicObject();
    for (size_t i = 0; i < pr.values.size(); ++i)
    {
        vals.add ((double) pr.values[i]);
        if (i < ps.size()) named->setProperty (juce::Identifier (juce::String (ps[i].section).replaceCharacter (' ', '_') + "__" + juce::String (ps[i].name).retainCharacters ("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_") + "__" + juce::String ((int) i)), (double) pr.values[i]);
    }
    o->setProperty ("values", vals);
    o->setProperty ("controls", juce::var (named));
    if (! pr.state.empty()) o->setProperty ("state", juce::Base64::toBase64 (pr.state.data(), pr.state.size()));
    return file.replaceWithText (juce::JSON::toString (juce::var (o), false));
}

// false (with `error` set) when the file is not a preset this program can read. Nothing is changed.
inline bool importFrom (const juce::File& file, Preset& out, juce::String& error)
{
    const auto v = juce::JSON::parse (file.loadFileAsString());
    if (! v.isObject() || v.getProperty ("format", "").toString() != kPresetFormat) { error = "NOT A TWISTED TRACKER SYNTH PRESET"; return false; }
    Preset pr;
    pr.key = v.getProperty ("synth", "").toString().toStdString();
    pr.name = v.getProperty ("name", "").toString().toUpperCase().trim().substring (0, 24).toStdString();
    const auto defs = builtinDefaults (pr.key);
    if (builtinParams (pr.key).empty()) { error = "FOR A SYNTH THIS VERSION DOESN'T HAVE (" + juce::String (pr.key) + ")"; return false; }
    if (pr.name.empty()) pr.name = file.getFileNameWithoutExtension().toUpperCase().substring (0, 24).toStdString();
    pr.values = defs;
    if (auto* vals = v.getProperty ("values", {}).getArray())
        for (int i = 0; i < vals->size() && i < (int) pr.values.size(); ++i) { const double x = (double) (*vals)[i]; if (std::isfinite (x)) pr.values[(size_t) i] = (float) x; }
    else { error = "IT HOLDS NO VALUES"; return false; }
    juce::MemoryOutputStream bytes;
    const auto st = v.getProperty ("state", "").toString();
    if (st.isNotEmpty() && juce::Base64::convertFromBase64 (bytes, st)) pr.state.assign ((const uint8_t*) bytes.getData(), (const uint8_t*) bytes.getData() + bytes.getDataSize());
    out = std::move (pr);
    return true;
}
} // namespace prv::ui::synthpresets
