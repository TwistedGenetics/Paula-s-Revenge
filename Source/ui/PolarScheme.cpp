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

    // ---- what has to be read, or told apart at a glance, stays so whatever the palette (PW.9, review E03)
    // Every pair that is drawn together, and the least it needs. The limits lie below the lowest that Original POLAR and TG CHROMA's own palettes have
    // anywhere, so those pass untouched. `of` is the role that gives way, `with` what it is held against
    struct Need { int of, with; float least; bool apart; };   // apart: a distance in OKLab, else a contrast ratio
    const std::vector<Need>& needs()
    {
        static const std::vector<Need> list = []
        {
            std::vector<Need> v;
            auto on = [&] (std::initializer_list<int> inks, std::initializer_list<int> backs, float least) { for (int a : inks) for (int b : backs) v.push_back ({ a, b, least, false }); };
            auto apart = [&] (int a, std::initializer_list<int> others, float least) { for (int b : others) v.push_back ({ a, b, least, true }); };
            on ({ Text }, { Panel, Toolbar, Button, Field, Background, Selection, ModPanel }, 4.0f);
            on ({ Note }, { Grid, Beat, Cursor, Play }, 4.0f); on ({ Note }, { Selection }, 3.0f);
            on ({ Muted, Value }, { Panel, Toolbar, Button, Field, Background, ModPanel }, 3.0f); on ({ Muted }, { Selection }, 3.0f);
            on ({ Instrument, Volume, Fx }, { Grid, Beat, Cursor, Play }, 3.0f); on ({ RowNum }, { Grid, Beat, Cursor, Play }, 2.4f); on ({ Empty }, { Grid, Beat }, 1.5f);
            on ({ Accent, Focus, Record, MeterHigh, MeterClip, Activity }, { Panel, Toolbar, Button, Field, Background, Grid }, 2.2f);
            on ({ KnobArc, KnobPointer, FaderLine }, { Panel }, 2.2f); on ({ Wave }, { GraphBg, Panel }, 2.2f); on ({ ModAccent }, { ModPanel, Panel }, 2.2f); on ({ MeterLow }, { MeterOff }, 1.6f);
            for (int r = Source1; r < Roles; ++r) on ({ r }, { Panel }, 2.0f);
            for (int r = Source1; r < Track1; ++r) on ({ r }, { ModPanel }, 2.0f);
            // the states: selected, the edit row, the playing row, off (the secondary words), the keyboard's place, recording, warning, clipping
            apart (Selection, { Panel, Field }, 0.04f); apart (Cursor, { Grid }, 0.06f); apart (Cursor, { Beat }, 0.03f); apart (Play, { Grid }, 0.035f);
            apart (Muted, { Text }, 0.08f); apart (Focus, { Border }, 0.10f); apart (Activity, { Accent }, 0.045f);
            apart (Record, { Accent, Focus, Activity }, 0.08f); apart (MeterHigh, { MeterLow, MeterMid }, 0.08f); apart (MeterClip, { MeterLow, MeterMid, MeterHigh }, 0.08f);
            return v;
        }();
        return list;
    }
    float distance (juce::uint32 a, juce::uint32 b) { const auto x = lab (a), y = lab (b); return std::sqrt ((x.L - y.L) * (x.L - y.L) + (x.a - y.a) * (x.a - y.a) + (x.b - y.b) * (x.b - y.b)); }
    bool met (const Need& n, juce::uint32 a, juce::uint32 b) { return (n.apart ? distance (a, b) : contrast (a, b)) >= n.least; }
    bool met (const Need& n) { return met (n, shown[(size_t) n.of], shown[(size_t) n.with]); }
    bool surface (int r) { return r <= Field || r == Selection || r == Grid || r == Beat || r == Cursor || r == Play || r == GraphBg || r == ModPanel || r == MeterOff; }

    // role r's nearest colour that meets all its needs: its own hue lighter or darker, then (a state's colour) POLAR's own, then plain signal colours.
    // Where none does, the one that meets the most, and false. A surface is held to the words on it
    bool fit (int r)
    {
        std::vector<std::pair<Need, juce::uint32>> mine;
        for (const auto& n : needs()) { if (n.of == r) mine.push_back ({ n, shown[(size_t) n.with] }); else if (n.with == r && surface (r) && (n.of == Text || n.of == Note)) mine.push_back ({ n, shown[(size_t) n.of] }); }
        auto count = [&] (juce::uint32 c) { int k = 0; for (const auto& [n, other] : mine) k += met (n, c, other); return k; };
        const juce::uint32 is = shown[(size_t) r]; const int all = (int) mine.size(); int best = count (is); if (best == all) return true;
        juce::uint32 found = is;
        const auto own = hsl (is), first = hsl (kRoles[r].original);
        std::vector<Hsl> hues { own };
        if (! surface (r) && r != Text && r != Note) { hues.push_back (first); for (double h : { 352.0, 40.0, 150.0, 290.0, 200.0 }) hues.push_back ({ h, 0.9, 0.6 }); }
        for (const auto& q : hues)
        {
            for (int k = 0; k <= 200; ++k)   // (the smallest change first, both ways)
                for (double d : { k / 200.0, -k / 200.0 })
                {
                    const double l = q.l + d; if (l < 0.0 || l > 1.0) continue;
                    const auto c = paint (q.h, q.s, l); if (const int m = count (c); m > best) { best = m; found = c; if (best == all) { shown[(size_t) r] = found; return true; } }
                }
        }
        shown[(size_t) r] = found;
        return false;
    }

    void settle()
    {
        shown = now.rgb; changed.clear(); made.clear();
        if (now.original()) return;
        // The colour goes only as far as it has to, and the palette itself is kept as it was given. Words first; a surface they can't be read on (one light
        // panel among dark ones) moves towards the others; then everything drawn on them. Checked again after every round until nothing is left
        static const std::vector<int> surfaces { Panel, Toolbar, Button, Field, Background, ModPanel, Grid, Beat, GraphBg, Selection, Cursor, Play };
        for (int round = 0; round < 120; ++round)
        {
            if (std::all_of (needs().begin(), needs().end(), [] (const Need& n) { return met (n); })) break;
            if (round == 0) { fit (Text); fit (Note); }
            if (round >= 24)   // (two needs pulling against each other - only a palette of plain greys does it: words and surfaces drift apart until there is room)
                for (int r : surfaces)
                {
                    if (r == Selection || r == Cursor || r == Play) continue;
                    const int ink = r == Grid || r == Beat ? (int) Note : (int) Text; const auto w = hsl (shown[(size_t) ink]), q = hsl (shown[(size_t) r]); const double way = w.l > q.l ? 1.0 : -1.0;
                    shown[(size_t) r] = paint (q.h, q.s, q.l - 0.01 * way); shown[(size_t) ink] = paint (w.h, w.s, w.l + 0.005 * way);
                }
            for (int r : surfaces)
                if (! fit (r) && r == Selection)   // (dark words on the pages and light notes in the pattern, or the other way: a highlight has to carry both - each a step stronger)
                    for (auto [ink, back] : { std::pair<int, int> { Text, Panel }, { Note, Grid } })
                    {
                        const auto q = hsl (shown[(size_t) ink]);
                        shown[(size_t) ink] = paint (q.h, q.s, q.l + (luminance (shown[(size_t) ink]) > luminance (shown[(size_t) back]) ? 0.04 : -0.04));
                    }
            for (int r = 0; r < Roles; ++r)
            {
                if (surface (r) || r == Text || r == Note || fit (r)) continue;
                // no colour does on all it is drawn on: those surfaces a step further from their own words' side (which only helps the words)
                for (const auto& n : needs())
                    if (n.of == r && ! n.apart && surface (n.with) && n.with != MeterOff)
                    {
                        auto& b = shown[(size_t) n.with]; const auto q = hsl (b); const bool tracker = n.with == Grid || n.with == Beat || n.with == Cursor || n.with == Play;
                        b = paint (q.h, q.s, q.l + (luminance (shown[(size_t) (tracker ? Note : Text)]) > luminance (b) ? -0.03 : 0.03));
                    }
            }
        }
        for (int r = 0; r < Roles; ++r) if (shown[(size_t) r] != now.rgb[(size_t) r]) changed.addIfNotAlreadyThere (juce::String (kRoles[r].name).toUpperCase());
    }
}

juce::StringArray unmet() { juce::StringArray v; for (const auto& n : needs()) if (! met (n)) v.add (juce::String (kRoles[n.of].key) + (n.apart ? " / " : " on ") + kRoles[n.with].key); return v; }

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
