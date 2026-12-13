// Paula's Revenge - (Test Build 6, WP11) your own TABLE presets (MINE in the preset browser), kept on this computer in the
// app's settings as FX presets are: a name, SPEED and the 16 rows. Loading one copies it into a table, as a factory one.
#pragma once

#include <JuceHeader.h>
#include "../Prefs.h"
#include "../engine/Song.h"

namespace prv::ui::tablepresets
{
struct Mine { std::string name; InstrumentTable table; };

inline juce::String encode (const std::vector<Mine>& all)
{
    juce::Array<juce::var> arr;
    for (const auto& m : all)
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("name", juce::String (m.name));
        o->setProperty ("speed", m.table.speed);
        juce::Array<juce::var> rows;
        for (const auto& r : m.table.rows)
        {
            juce::Array<juce::var> x { r.note, r.vol, (int) r.cmd, (int) r.param, (int) r.cmd2, (int) r.param2 };
            rows.add (x);
        }
        o->setProperty ("rows", rows);
        arr.add (juce::var (o));
    }
    return juce::JSON::toString (juce::var (arr), true);
}

inline std::vector<Mine> decode (const juce::String& text)
{
    std::vector<Mine> out;
    const auto v = juce::JSON::parse (text);
    if (auto* arr = v.getArray())
        for (const auto& e : *arr)
        {
            const auto name = e.getProperty ("name", "").toString().toUpperCase().trim();
            if (name.isEmpty()) continue;
            Mine m;
            m.name = name.substring (0, kBankNameMax).toStdString();
            m.table.on = true;
            m.table.speed = juce::jlimit (0, 15, (int) e.getProperty ("speed", 1));
            if (auto* rows = e.getProperty ("rows", {}).getArray())
                for (int i = 0; i < rows->size() && i < kTableRows; ++i)
                    if (auto* x = (*rows)[i].getArray(); x != nullptr && x->size() >= 6)
                    {
                        auto& r = m.table.rows[i];
                        const int note = (int) (*x)[0], vol = (int) (*x)[1];
                        r.note = note == kTableNoNote ? kTableNoNote : juce::jlimit (-48, 48, note);
                        r.vol = vol == kTableNoVol ? kTableNoVol : juce::jlimit (0, 0x40, vol);
                        r.cmd = (uint8_t) juce::jlimit (0, 255, (int) (*x)[2]); r.param = (uint8_t) juce::jlimit (0, 255, (int) (*x)[3]);
                        r.cmd2 = (uint8_t) juce::jlimit (0, 255, (int) (*x)[4]); r.param2 = (uint8_t) juce::jlimit (0, 255, (int) (*x)[5]);
                    }
            out.push_back (std::move (m));
        }
    return out;
}

inline std::vector<Mine> all() { return decode (prefs().getValue ("tablePresets")); }
inline void store (const std::vector<Mine>& v) { prefs().setValue ("tablePresets", encode (v)); prefs().saveIfNeeded(); }
// a table as one of yours (one of the same name is replaced)
inline void save (const juce::String& name, const InstrumentTable& t)
{
    auto v = all();
    const auto n = name.toUpperCase().trim().substring (0, kBankNameMax).toStdString();
    if (n.empty()) return;
    v.erase (std::remove_if (v.begin(), v.end(), [&] (const Mine& m) { return m.name == n; }), v.end());
    Mine m; m.name = n; m.table = t; m.table.on = true;
    v.push_back (m);
    std::sort (v.begin(), v.end(), [] (const Mine& a, const Mine& b) { return a.name < b.name; });
    store (v);
}
inline void remove (const std::string& name)
{
    auto v = all();
    v.erase (std::remove_if (v.begin(), v.end(), [&] (const Mine& m) { return m.name == name; }), v.end());
    store (v);
}
} // namespace prv::ui::tablepresets
