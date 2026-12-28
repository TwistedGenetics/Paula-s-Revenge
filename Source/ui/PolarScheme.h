// Paula's Revenge - (PW.9 s5) POLAR's colours. One resolver: every colour POLAR draws with goes through pc() - a colour of the approved design in,
// the same colour out, or the chosen scheme's in its place. A scheme is only colours: nothing here knows a size, a shape, a font or a page, and with
// Original POLAR on, pc() hands back exactly what it was given.
//
// A scheme sets ROLES (the window, a panel, a key, the text, the accent, each track, each modulation source ...). The design has far more shades
// than roles - a panel's own top, foot, rim, the rows on it. Each shade belongs to the role it is nearest to and keeps its distance from it: lighter
// by as much, towards the role's own hue. So a new panel colour brings its edges and rows along, and nothing is left behind in the old colours.
#pragma once

#include <JuceHeader.h>
#include <array>

namespace prv::ui::scheme
{
enum Role { Window = 0, Panel, PanelEdge, Well, WellEdge, Key, KeyEdge, KeyOn, Text, TextMuted, TextDim, Accent, Selection, SelectionEdge, Focus,
            TrackerBack, TrackerBeat, TrackerNote, TrackerInstrument, TrackerVolume, TrackerFx, Record, RecordFace, Warning, Good, Modulation, ModulationEdge,
            MeterLow, MeterHigh, Automation,
            Track1, Track8 = Track1 + 7, Source1, Source20 = Source1 + 19, Roles };

struct RoleInfo { const char* name; const char* group; juce::uint32 original; };
const RoleInfo& info (int role);

struct Scheme
{
    juce::String name;                              // empty: Original POLAR
    std::array<juce::uint32, Roles> rgb {};         // 0xffrrggbb
    bool original() const { return name.isEmpty(); }
    bool operator== (const Scheme& o) const { return name == o.name && (original() || rgb == o.rgb); }
};
Scheme originalPolar();                             // (every role as the approved design has it, no name)

void use (const Scheme&);                           // the colours from here on; the window draws itself again (PaulaEditor::applyScheme)
const Scheme& current();
juce::StringArray lifted();                         // the roles whose colour was made lighter or darker to stay readable or tell apart (never written back)

juce::uint32 resolve (juce::uint32 argb);           // a shade of the design
juce::Colour track (int t, juce::uint32 argb);      // track t's colour (1-8, and 9-16 the same); argb: the design's shade for it there
juce::Colour source (int k, juce::uint32 argb);     // a modulation source's (0..19: LFO 1-8, DRAW 1-4, ENV 1-8)
extern bool active;                                 // (a scheme is on and the app wears POLAR)

inline juce::Colour pc (juce::uint32 argb) { return juce::Colour (active ? resolve (argb) : argb); }
} // namespace prv::ui::scheme
namespace prv::ui { using scheme::pc; }
