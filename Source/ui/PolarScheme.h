// Paula's Revenge - (PW.9 s5) POLAR's colours. One resolver: every colour POLAR draws with goes through pc() - a colour of the approved design in,
// the same colour out, or the chosen scheme's in its place. A scheme is only colours: nothing here knows a size, a shape, a font or a page, and with
// Original POLAR on, pc() hands back exactly what it was given.
//
// A scheme sets the 89 ROLES of TG CHROMA (docs/design/tg-chroma: the owner's palette tool and its registry). The design has far more shades than
// roles - a panel's own top, foot, rim, the rows on it. Each belongs to a role by the tool's own table (one it doesn't list: the nearest shade it does)
// and is carried over by the tool's own sum, so the app shows what the tool's preview shows, and nothing is left behind in the old colours.
#pragma once

#include <JuceHeader.h>
#include <array>

namespace prv::ui::scheme
{
// (positions in the registry, PolarRoles.inc: checked when it is compiled)
enum Role { Background = 0, Panel, Toolbar, Button, Field, Border, Accent, Selection, Text, Muted, Value, Focus, Grid, Beat, GridLine, Note, Instrument, Volume, Fx, Empty, RowNum, Cursor, Play, Record,
            KnobArc, KnobBody, KnobTrack, KnobPointer, Fader, FaderLine, GraphBg, GraphGrid, Wave, ModPanel, ModAccent, MeterLow, MeterMid, MeterHigh, MeterClip, MeterOff, Activity,
            Source1, Track1 = Source1 + 20, SendA = Track1 + 16, SendB, Master, Section1, Roles = Section1 + 9 };

struct RoleInfo { const char* key; const char* name; const char* group; juce::uint32 original; };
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
juce::StringArray unmet();                           // pairs drawn together that still can't be read or told apart (none, whatever the palette: ui2_test pw9Read)

int roleOf (juce::uint32 argb);                      // the role a shade of the design belongs to
juce::uint32 resolve (juce::uint32 argb);           // a shade of the design
juce::Colour as (int role, juce::uint32 argb);      // a shade of the design that is this role's whatever it is near to
inline juce::Colour track (int t, juce::uint32 argb)  { return as (Track1 + (t & 15), argb); }                        // (0..15)
inline juce::Colour source (int k, juce::uint32 argb) { return as (Source1 + juce::jlimit (0, 19, k), argb); }        // (LFO 1-8, DRAW 1-4, ENV 1-8)
juce::Colour section (const juce::String& name, int number, juce::uint32 argb);   // an arranger section's: by its name (INTRO, BUILD, DROP ...), else by its number
extern bool active;                                 // (a scheme is on and the app wears POLAR)

inline juce::Colour pc (juce::uint32 argb) { return juce::Colour (active ? resolve (argb) : argb); }
} // namespace prv::ui::scheme
namespace prv::ui { using scheme::pc; }
