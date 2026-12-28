// Paula's Revenge - POLAR's colours: see PolarScheme.h
#include "PolarScheme.h"
#include <cmath>
#include <unordered_map>

namespace prv::ui::scheme
{
bool active = false;
namespace
{
    struct Shade { juce::uint32 rgb; int role; };
    #include "PolarRoles.inc"
    static_assert (sizeof (kRoles) / sizeof (kRoles[0]) == Roles, "the registry and the positions don't match");
    static_assert (kRoles[Record].original == 0xffff5971 && kRoles[Wave].original == 0xff35c9ef && kRoles[Source1].original == 0xffb691fa && kRoles[Track1].original == 0xff55c8e8 && kRoles[Master].original == 0xffb798ff && kRoles[Section1].original == 0xff47cdec, "a position moved");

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
    // hue 0..360, saturation, lightness, and back: TG CHROMA's hsl() and paint()
    struct Hsl { double h = 0, s = 0, l = 0; };
    Hsl hsl (juce::uint32 c)
    {
        const double r = (double) ((c >> 16) & 255) / 255.0, g = (double) ((c >> 8) & 255) / 255.0, b = (double) (c & 255) / 255.0;
        const double hi = std::max (r, std::max (g, b)), lo = std::min (r, std::min (g, b)), d = hi - lo, l = (hi + lo) / 2.0;
        const double h = d == 0 ? 0 : hi == r ? std::fmod ((g - b) / d + 6.0, 6.0) : hi == g ? (b - r) / d + 2.0 : (r - g) / d + 4.0;
        return { h * 60.0, d != 0 ? d / (1.0 - std::abs (2.0 * l - 1.0)) : 0.0, l };
    }
    juce::uint32 paint (double h, double s, double l)
    {
        h = std::fmod (std::fmod (h, 360.0) + 360.0, 360.0); s = juce::jlimit (0.0, 1.0, s); l = juce::jlimit (0.0, 1.0, l);
        const double c = (1.0 - std::abs (2.0 * l - 1.0)) * s, x = c * (1.0 - std::abs (std::fmod (h / 60.0, 2.0) - 1.0)), m = l - c / 2.0;
        const double a[6][3] = { { c, x, 0 }, { x, c, 0 }, { 0, c, x }, { 0, x, c }, { x, 0, c }, { c, 0, x } }; const auto& q = a[std::min (5, (int) (h / 60.0))];
        juce::uint32 out = 0xff000000u; for (int i = 0; i < 3; ++i) out |= (juce::uint32) std::floor (juce::jlimit (0.0, 255.0, (q[i] + m) * 255.0) + 0.5) << (16 - 8 * i);
        return out;
    }
    float luminance (juce::uint32 c) { return 0.2126f * lin ((float) ((c >> 16) & 255) / 255.0f) + 0.7152f * lin ((float) ((c >> 8) & 255) / 255.0f) + 0.0722f * lin ((float) (c & 255) / 255.0f); }
    float contrast (juce::uint32 a, juce::uint32 b) { const float x = luminance (a) + 0.05f, y = luminance (b) + 0.05f; return x > y ? x / y : y / x; }

    Scheme now = originalPolar();
    std::array<juce::uint32, Roles> shown = now.rgb;        // now's, lifted where it has to be
    juce::StringArray changed;
    std::unordered_map<juce::uint32, juce::uint32> made;    // (the message thread's: every shade worked out once a scheme)

    // is this role drawn ON a surface (words, lines, lights), rather than being one?
    bool onTop (int r) { return r == Accent || (r >= Text && r <= Focus) || (r >= Note && r <= RowNum) || r == Record || r == KnobArc || r == KnobPointer || r == FaderLine || r == Wave || r == ModAccent || (r >= MeterLow && r <= MeterClip) || r >= Activity; }

    // the shade `from` of role r, on the scheme's colour for it: TG CHROMA's variables(). A shade a tenth of the way from the role to white is a tenth
    // of the way to white from the new one; towards black the same; the hue is the new one's, the strength in proportion.
    // One thing is the app's own: words and lights that were light on a dark surface and are now dark on a light one go the other way, or a brighter
    // word would vanish into the paper
    juce::uint32 carry (juce::uint32 from, int r)
    {
        const juce::uint32 was = kRoles[r].original, is = shown[(size_t) r], alpha = from & 0xff000000u;
        if (is == was) return from;
        const auto to = hsl (is), base = hsl (was), f = hsl (from);
        double t = f.l >= base.l ? to.l + (1.0 - to.l) * (f.l - base.l) / std::max (0.001, 1.0 - base.l) : to.l * f.l / std::max (0.001, base.l);
        if (onTop (r) && base.l > 0.5 && to.l < 0.5)
            t = f.l >= base.l ? to.l * (1.0 - (f.l - base.l) / std::max (0.001, 1.0 - base.l)) : to.l + (0.75 - to.l) * (1.0 - f.l / std::max (0.001, base.l));
        // ... and a surface that was dark and is now light keeps its shades as far from it as they were, not in proportion: a well half as light as its
        // panel is a fine step in the dark, and mud on paper
        if (! onTop (r) && base.l < 0.5 && to.l > 0.5 && f.l < base.l) t = std::max (to.l * f.l / std::max (0.001, base.l), to.l - 1.2 * (base.l - f.l));
        const double sf = base.s > 0.035 ? juce::jlimit (0.45, 1.35, f.s / base.s) : 1.0;
        return alpha | (paint (to.h, to.s * sf, t) & 0xffffffu);
    }

    void settle()
    {
        shown = now.rgb; changed.clear(); made.clear();
        if (now.original()) return;
        // what has to be read or told apart at a glance stays so, whatever the palette. (TG CHROMA's own palettes pass untouched: its guard asks for more
        // than this. A palette edited by hand may not.) The colour goes only as far as it needs to, and the palette itself is kept as it was given
        auto lift = [&] (int r, int on, float least)
        {
            const juce::uint32 back = shown[(size_t) on]; if (contrast (shown[(size_t) r], back) >= least) return;
            const auto q = hsl (shown[(size_t) r]); const bool up = luminance (back) < 0.18f;
            for (int k = 1; k <= 100; ++k) { const double d = k / 100.0; const auto c = paint (q.h, q.s, up ? q.l + (1.0 - q.l) * d : q.l * (1.0 - d)); if (contrast (c, back) >= least || k == 100) { shown[(size_t) r] = c; break; } }
            changed.addIfNotAlreadyThere (juce::String (kRoles[r].name).toUpperCase());
        };
        for (int on : { (int) Panel, (int) Field, (int) Toolbar, (int) Button }) lift (Text, on, 4.0f);
        lift (Muted, Panel, 3.0f); lift (Value, Panel, 3.0f); lift (Note, Grid, 4.0f);
        for (int r : { (int) Instrument, (int) Volume, (int) Fx }) lift (r, Grid, 3.0f);
        for (int r : { (int) Accent, (int) Focus, (int) KnobArc, (int) KnobPointer, (int) Record, (int) MeterHigh, (int) MeterClip }) lift (r, Panel, 2.2f);
        lift (ModAccent, ModPanel, 2.2f); lift (Wave, GraphBg, 2.2f); lift (MeterLow, MeterOff, 1.6f);
        for (int r = Source1; r < Roles; ++r) lift (r, Panel, 2.0f);
        // recording and clipping are never mistaken for the accent or a signal that is fine: then they stay POLAR's red
        auto alike = [&] (int a, int b) { const auto x = lab (shown[(size_t) a]), y = lab (shown[(size_t) b]); return std::sqrt ((x.L - y.L) * (x.L - y.L) + (x.a - y.a) * (x.a - y.a) + (x.b - y.b) * (x.b - y.b)) < 0.07f; };
        for (auto [r, o] : { std::pair<int, int> { Record, Accent }, { MeterClip, MeterLow }, { MeterClip, MeterMid } })
            if (alike (r, o)) { shown[(size_t) r] = kRoles[r].original; changed.addIfNotAlreadyThere (juce::String (kRoles[r].name).toUpperCase()); lift (r, Panel, 2.2f); }
    }
}

const RoleInfo& info (int role) { return kRoles[juce::jlimit (0, (int) Roles - 1, role)]; }

Scheme originalPolar() { Scheme s; for (int r = 0; r < Roles; ++r) s.rgb[(size_t) r] = info (r).original; return s; }
void use (const Scheme& s) { now = s; if (s.original()) now = originalPolar(); active = ! now.original(); settle(); }
const Scheme& current() { return now; }
juce::StringArray lifted() { return changed; }

int roleOf (juce::uint32 argb)
{
    static const std::unordered_map<juce::uint32, int> table = [] { std::unordered_map<juce::uint32, int> m; for (const auto& q : kShades) m[q.rgb] = q.role; return m; }();
    if (const auto it = table.find (argb & 0xffffffu); it != table.end()) return it->second;
    static const std::vector<Lab> at = [] { std::vector<Lab> v; for (const auto& q : kShades) v.push_back (lab (q.rgb)); return v; }();
    const Lab f = lab (argb); int best = 0; float least = 1.0e9f;
    for (size_t i = 0; i < at.size(); ++i) { const auto& q = at[i]; const float d = (f.L - q.L) * (f.L - q.L) + 4.0f * ((f.a - q.a) * (f.a - q.a) + (f.b - q.b) * (f.b - q.b)); if (d < least) { least = d; best = (int) i; } }
    return kShades[best].role;
}
juce::uint32 resolve (juce::uint32 argb)
{
    if (const auto it = made.find (argb); it != made.end()) return it->second;
    return made[argb] = carry (argb, roleOf (argb));
}
juce::Colour as (int role, juce::uint32 argb)
{
    // (a track, a source, a section is its colour itself: the app's two tables of track colours become the one)
    if (! active || shown[(size_t) role] == kRoles[role].original) return juce::Colour (argb);
    return juce::Colour (role >= Source1 ? (argb & 0xff000000u) | (shown[(size_t) role] & 0xffffffu) : carry (argb, role));
}
juce::Colour section (const juce::String& name, int number, juce::uint32 argb)
{
    static const std::pair<const char*, int> names[] = { { "SECOND DROP", 4 }, { "DROP 2", 4 }, { "DROP A", 8 }, { "DROP B", 7 }, { "DROP", 2 }, { "INTRO", 0 }, { "BUILD", 1 }, { "BREAK", 3 }, { "OUTRO", 5 }, { "BRIDGE", 6 } };
    for (const auto& [n, k] : names) if (name.containsIgnoreCase (n)) return as (Section1 + k, argb);
    return as (Section1 + std::max (0, number) % 9, argb);
}
} // namespace prv::ui::scheme
