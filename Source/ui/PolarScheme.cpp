// Paula's Revenge - POLAR's colours: see PolarScheme.h
#include "PolarScheme.h"
#include <cmath>
#include <unordered_map>

namespace prv::ui::scheme
{
bool active = false;
namespace
{
    // (the approved design's own colours: docs/design/approved-polar-v3-2026-12-25, ModernTheme.cpp, PolarPaint.h)
    const RoleInfo kInfo[] = {
        { "WINDOW", "BACKGROUNDS", 0xff151a22 }, { "PANEL", "BACKGROUNDS", 0xff202630 }, { "PANEL EDGE", "BACKGROUNDS", 0xff394b58 }, { "FIELD", "BACKGROUNDS", 0xff121922 },
        { "FIELD EDGE", "BACKGROUNDS", 0xff445364 }, { "KEY", "CONTROLS", 0xff27333e }, { "KEY EDGE", "CONTROLS", 0xff465866 }, { "KEY ON", "CONTROLS", 0xff173b4d },
        { "TEXT", "TEXT", 0xffdce6ee }, { "TEXT, QUIET", "TEXT", 0xffa3b0bc }, { "TEXT, DIM", "TEXT", 0xff657783 }, { "ACCENT", "CONTROLS", 0xff39c5f0 },
        { "SELECTION", "SELECTION", 0xff174052 }, { "SELECTION EDGE", "SELECTION", 0xff34c2ed }, { "FOCUS", "SELECTION", 0xff31d3f7 },
        { "PATTERN", "TRACKER", 0xff101721 }, { "BEAT LINE", "TRACKER", 0xff1d2833 }, { "NOTE", "TRACKER", 0xffc3e8f5 }, { "INSTRUMENT", "TRACKER", 0xff77b9db },
        { "VOLUME", "TRACKER", 0xffadd1b7 }, { "EFFECT", "TRACKER", 0xffc7b084 }, { "RECORD / CLIP", "RECORDING", 0xffff5971 }, { "RECORD KEY", "RECORDING", 0xff612b3c },
        { "WARNING", "RECORDING", 0xfff2c14e }, { "GOOD", "RECORDING", 0xff74dba6 }, { "MODULATION", "MODULATION", 0xffb391fa }, { "MODULATION EDGE", "MODULATION", 0xff6b608a },
        { "METER, LOW", "METERS", 0xff27b8ee }, { "METER, HIGH", "METERS", 0xff5ecded }, { "AUTOMATION", "MODULATION", 0xffffc45c },
    };
    static_assert (sizeof (kInfo) / sizeof (kInfo[0]) == Track1, "a role without its row");
    const juce::uint32 kTracks[8] = { 0xff55c8e8, 0xffa7a5f3, 0xffaf9fed, 0xff7bd6bd, 0xffefa3cc, 0xfff0c375, 0xff72cdd0, 0xffe89bb9 };
    const juce::uint32 kSources[20] = { 0xffb691fa, 0xff5ecded, 0xff78d7b8, 0xffedc075, 0xffe0a7de, 0xff9baef7, 0xffb1d48a, 0xffefad9a, 0xff9f8dfa, 0xff5bc4b2, 0xffdb92d7, 0xffe1ac82, 0xffaf98ed, 0xff93c3ea,
                                        0xff7adbb6, 0xffe7a5c7, 0xffe2cb74, 0xffa0b5ed, 0xff9bdba1, 0xffe6a8e3 };

    // OKLab: equal steps look equal, so "as much lighter" means the same on any colour
    struct Lab { float L = 0, a = 0, b = 0; float chroma() const { return std::sqrt (a * a + b * b); } };
    float lin (float v) { return v <= 0.04045f ? v / 12.92f : std::pow ((v + 0.055f) / 1.055f, 2.4f); }
    float gam (float v) { return v <= 0.0031308f ? v * 12.92f : 1.055f * std::pow (v, 1.0f / 2.4f) - 0.055f; }
    Lab lab (juce::uint32 c)
    {
        const float r = lin ((float) ((c >> 16) & 255) / 255.0f), g = lin ((float) ((c >> 8) & 255) / 255.0f), b = lin ((float) (c & 255) / 255.0f);
        const float l = std::cbrt (0.4122214708f * r + 0.5363325363f * g + 0.0514459929f * b), m = std::cbrt (0.2119034982f * r + 0.6806995451f * g + 0.1073969566f * b), s = std::cbrt (0.0883024619f * r + 0.2817188376f * g + 0.6299787005f * b);
        return { 0.2104542553f * l + 0.7936177850f * m - 0.0040720468f * s, 1.9779984951f * l - 2.4285922050f * m + 0.4505937099f * s, 0.0259040371f * l + 0.7827717662f * m - 0.8086757660f * s };
    }
    juce::uint32 rgb (Lab q)
    {
        q.L = juce::jlimit (0.0f, 1.0f, q.L);
        for (int k = 0; k < 24; ++k)   // (a colour a screen can't show: less of it, the same lightness and hue)
        {
            const float l = q.L + 0.3963377774f * q.a + 0.2158037573f * q.b, m = q.L - 0.1055613458f * q.a - 0.0638541728f * q.b, s = q.L - 0.0894841775f * q.a - 1.2914855480f * q.b;
            const float L = l * l * l, M = m * m * m, S = s * s * s;
            const float c[3] = { 4.0767416621f * L - 3.3077115913f * M + 0.2309699292f * S, -1.2684380046f * L + 2.6097574011f * M - 0.3413193965f * S, -0.0041960863f * L - 0.7034186147f * M + 1.7076147010f * S };
            bool in = true; for (float v : c) in = in && v > -0.0005f && v < 1.0005f;
            if (in || k == 23)
            {
                juce::uint32 out = 0xff000000u; for (int i = 0; i < 3; ++i) out |= (juce::uint32) juce::jlimit (0, 255, juce::roundToInt (gam (juce::jlimit (0.0f, 1.0f, c[i])) * 255.0f)) << (16 - 8 * i);
                return out;
            }
            q.a *= 0.92f; q.b *= 0.92f;
        }
        return 0xff000000u;
    }
    float luminance (juce::uint32 c) { return 0.2126f * lin ((float) ((c >> 16) & 255) / 255.0f) + 0.7152f * lin ((float) ((c >> 8) & 255) / 255.0f) + 0.0722f * lin ((float) (c & 255) / 255.0f); }
    float contrast (juce::uint32 a, juce::uint32 b) { const float x = luminance (a) + 0.05f, y = luminance (b) + 0.05f; return x > y ? x / y : y / x; }

    Scheme now = originalPolar();
    std::array<juce::uint32, Roles> shown = now.rgb;        // now's, lifted where it has to be
    juce::StringArray changed;
    std::unordered_map<juce::uint32, juce::uint32> made;    // (the message thread's: every shade worked out once a scheme)

    // the shade `from` of role r's original colour, on its new one: as much lighter or darker (the other way round where a dark surface became a light
    // one, so an edge still stands off it), and its tint turned and scaled with the role's
    juce::uint32 carry (juce::uint32 from, int r)
    {
        const juce::uint32 was = info (r).original | 0xff000000u, is = shown[(size_t) r];
        if (is == was) return from;
        if ((from & 0xffffffu) == (was & 0xffffffu)) return (from & 0xff000000u) | (is & 0xffffffu);
        const Lab f = lab (from), a = lab (was), b = lab (is);
        const bool turned = (a.L < 0.5f) != (b.L < 0.5f);
        Lab o; o.L = b.L + (f.L - a.L) * (turned ? -1.0f : 1.0f);
        const float ca = a.chroma(), cb = b.chroma();
        if (ca > 0.012f)
        {
            const float turn = std::atan2 (b.b, b.a) - std::atan2 (a.b, a.a), k = cb / ca, c = std::cos (turn) * k, s = std::sin (turn) * k;
            o.a = f.a * c - f.b * s; o.b = f.a * s + f.b * c;
        }
        else { o.a = b.a + (f.a - a.a); o.b = b.b + (f.b - a.b); }
        const float oc = o.chroma(), most = std::max (cb * 1.6f, 0.03f);
        if (oc > most) { o.a *= most / oc; o.b *= most / oc; }
        return (from & 0xff000000u) | (rgb (o) & 0xffffffu);
    }

    void settle()
    {
        shown = now.rgb; changed.clear(); made.clear();
        if (now.original()) return;
        // what has to be read or told apart at a glance stays so, whatever the palette: moved along its own lightness, never its hue, and only as far
        // as it needs to go. The palette itself is kept as it was given
        auto lift = [&] (int r, int on, float least)
        {
            const juce::uint32 back = shown[(size_t) on]; if (contrast (shown[(size_t) r], back) >= least) return;
            const Lab q = lab (shown[(size_t) r]); const float dir = luminance (back) < 0.18f ? 1.0f : -1.0f;
            for (float d = 0.01f; d <= 1.0f; d += 0.01f) { Lab t = q; t.L = q.L + dir * d; const auto c = rgb (t); if (contrast (c, back) >= least || t.L <= 0.0f || t.L >= 1.0f) { shown[(size_t) r] = c; break; } }
            changed.add (info (r).name);
        };
        lift (Text, Panel, 7.0f); lift (Text, TrackerBack, 7.0f); lift (TextMuted, Panel, 4.5f); lift (TextDim, Panel, 2.5f);
        for (int r : { (int) TrackerNote, (int) TrackerInstrument, (int) TrackerVolume, (int) TrackerFx }) lift (r, TrackerBack, 4.5f);
        for (int r : { (int) Accent, (int) SelectionEdge, (int) Focus, (int) Record, (int) Warning, (int) Good, (int) Modulation, (int) MeterLow, (int) MeterHigh, (int) Automation }) { lift (r, Panel, 3.0f); lift (r, Well, 3.0f); }
        for (int r = Track1; r < Roles; ++r) lift (r, Panel, 3.0f);
        changed.removeDuplicates (false);
    }
}

const RoleInfo& info (int role)
{
    static const std::vector<RoleInfo> all = []
    {
        static juce::StringArray names; for (int i = 1; i <= 8; ++i) names.add ("TRACK " + juce::String (i));
        for (int i = 0; i < 20; ++i) names.add (i < 8 ? "LFO " + juce::String (i + 1) : i < 12 ? "DRAW " + juce::String (i - 7) : "ENV " + juce::String (i - 11));
        std::vector<RoleInfo> v (std::begin (kInfo), std::end (kInfo));
        for (int i = 0; i < 8; ++i) v.push_back ({ names[i].toRawUTF8(), "TRACKS", kTracks[i] });
        for (int i = 0; i < 20; ++i) v.push_back ({ names[8 + i].toRawUTF8(), "MODULATION SOURCES", kSources[i] });
        return v;
    }();
    return all[(size_t) juce::jlimit (0, (int) Roles - 1, role)];
}

Scheme originalPolar() { Scheme s; for (int r = 0; r < Roles; ++r) s.rgb[(size_t) r] = info (r).original; return s; }
void use (const Scheme& s) { now = s; if (s.original()) now = originalPolar(); active = ! now.original(); settle(); }
const Scheme& current() { return now; }
juce::StringArray lifted() { return changed; }

juce::uint32 resolve (juce::uint32 argb)
{
    if (const auto it = made.find (argb); it != made.end()) return it->second;
    // the role it is nearest to (tracks and sources are asked for by number, never guessed at)
    const Lab f = lab (argb); int best = 0; float least = 1.0e9f;
    for (int r = 0; r < Track1; ++r)
    {
        static const std::array<Lab, Track1> base = [] { std::array<Lab, Track1> b; for (int i = 0; i < Track1; ++i) b[(size_t) i] = lab (kInfo[i].original); return b; }();
        const auto& q = base[(size_t) r]; const float d = (f.L - q.L) * (f.L - q.L) + 4.0f * ((f.a - q.a) * (f.a - q.a) + (f.b - q.b) * (f.b - q.b));
        if (d < least) { least = d; best = r; }
    }
    return made[argb] = carry (argb, best);
}
juce::Colour track (int t, juce::uint32 argb)
{
    if (! active) return juce::Colour (argb);
    const int r = Track1 + (t & 7); return juce::Colour (shown[(size_t) r] == info (r).original ? argb : (argb & 0xff000000u) | (shown[(size_t) r] & 0xffffffu));
}
juce::Colour source (int k, juce::uint32 argb)
{
    if (! active) return juce::Colour (argb);
    const int r = Source1 + juce::jlimit (0, 19, k); return juce::Colour (shown[(size_t) r] == info (r).original ? argb : (argb & 0xff000000u) | (shown[(size_t) r] & 0xffffffu));
}
} // namespace prv::ui::scheme
