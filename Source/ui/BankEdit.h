// Paula's Revenge - (Modulation V4, MOD-V4 B) the banks as the interface edits them: an instrument's LFO 1-5 / ENV 1-4 and the mixer's.
// One place for what every control's right-click (MAP MODULATION), the rings and the dock do to a bank, so they all edit the same routes:
// map a source onto a control, change or invert its amount, remove it. Each change is one undo step (the instrument's or the mixer's), made
// on a copy of the bank off the audio thread and swapped in under the lock - nothing is allocated or freed there. Which bank a control
// belongs to (bankFor): an instrument's own controls (its synth's, its VOL / OUT / PAN, its EQ, its inserts) its bank; the mixer's (tracks,
// groups, returns, the master, their EQ and inserts) the mixer bank - mixer inserts use mixer scope, never the instrument selected.
#pragma once

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "ChoiceBox.h"   // (MenuItem)
#include "Widgets.h"
#include "ModDrop.h"

namespace prv::ui
{
// a bank's number (MixerTypes.h): 0 .. 62 an instrument's; kMixerBank the one bank PW.5 gave the whole mixer (kept and listed as MIXER (PW.5):
// played, edited and removed, nothing new mapped into it); then every mixer channel's own (PW.6): kChanBank0 + channel
constexpr int kMixerBank = kMixerWideBank;
inline bool isMixerBank (int bank) { return bank >= kMixerBank && bank < kAllBanks; }
inline bool isChannelBank (int bank) { return bank >= kChanBank0 && bank < kAllBanks; }

juce::String bankSourceName (int source);       // "LFO 1" .. "LFO 8", "DRAW 1" .. "DRAW 4", "ENV 1" .. "ENV 8"
juce::Colour bankSourceColour (int source);     // (PW.6, the approved design) each source its own, everywhere it is shown
inline int notesFromParam (ModSource s)   // (the NOTES FROM control of a source; -1: it has none)
{
    const auto& ps = modParams (s);
    for (int i = 0; i < (int) ps.size() && i < kModParams; ++i) if (ps[(size_t) i].name == "NOTES FROM") return i;
    return -1;
}
const Modulator& shownBankSource (const ModBank*, int source, int bank);   // (PW.6) as the interface shows it: one never used is shown as a new one (LFOs FREE, 1/4)
void preparedBankSource (Modulator&, int source, int bank);                // ... and made so before its first edit
// (PW.6) TRIGGER as it works now: an explicit one, or what an older source's own switches amount to
ModTrig effectiveTrigger (const Modulator&, int bank);
juce::String triggerName (ModTrig);
juce::String instStripParamName (int param);       // (R01) an instrument's own knobs: "VOL", "FILTER CUTOFF", "VOL ENV ATTACK", "WIDTH"
juce::String whyNotMoved (const Song&, int target, int param);   // (R01) a control that is there but does nothing now, in words ("": it can be mapped)
juce::String bankName (const Song&, int bank);  // "INSTRUMENT 03 BASS", "TRACK 2 BASS", "GROUP 1", "MASTER"
int  bankFor (int target);                      // the bank a control belongs to (see above); -1: none moves it (a routing switch, a modulator)
bool bankTargetOk (int target, int param);      // a control a bank may move (continuous: never a switch, a choice or a modulator's own)

struct BankRouteRef { int source = -1, route = -1; float amount = 0.0f; bool off = false; int bank = -1; };
// (PW.6) every source of every bank on this control: its own bank's, then PW.5's mixer bank's (for a mixer control)
std::vector<BankRouteRef> allRoutesOn (const Song&, int target, int param);
// (PW.6) an automation lane (not bypassed) plays this control somewhere in the song - looked up from a list made anew four times a second
bool automatedNow (const PaulaProcessor&, int target, int param);
// a knob's ring dressed: its first source's colour, its tag, AUTO. chosen: the source whose depth the ring drags (the dock's), named first
void ringRoundValue (PaulaProcessor&, PixSlider&, int target, int param);   // (R01) a knob whose modulation is a part of its travel: its reach, live marker and words
void dressModKnob (PaulaProcessor&, PixSlider&, int target, int param);
juce::String routeTagText (const Song&, int target, int param);   // (under a control) "LFO 1 +42% · ENV 2 -10%"; empty: none
// the bank's sources moving this control, in source order
std::vector<BankRouteRef> bankRoutesOn (const Song&, int bank, int target, int param);
const ModBank* bankOf (const Song&, int bank);
// (PW.6, MOD-01) " - STILL MOVED BY MOD 3, ENV 1 OF MIXER": every source, the song's 32 and the banks', that moves this control now (empty: none) -
// said whenever one is taken off it, so a control that goes on moving is never a mystery
juce::String stillMovedBy (const Song&, int target, int param);

// how far the control's bank moves it (its routes' reach, in its 0 .. 1 control, from its own setting) and where the sources are now (the
// engine's last block): what a ring draws. any: something in its bank moves it
struct BankReach { bool any = false; float lo = 0.0f, hi = 0.0f, now = 0.0f; };
BankReach bankReach (const PaulaProcessor&, int target, int param);

// (MOD-V4 D, M-10) PREVIEW: while the song is stopped, one bank's sources run on a private copy of the engine here (message thread), only so
// the rings' markers and the dock's graph move - nothing reaches the sound, and nothing saved changes. Its envelopes are struck every two
// beats (held one) at the song's tempo, as a note would. Playing, the song's own engine shows again; PREVIEW stays on for the next stop
class BankPreview
{
public:
    static BankPreview& get();                      // (one for the app)
    void setOn (bool on);
    bool on() const { return isOn; }
    int watched = 0;   // (PW.6) the source the dock shows: it runs though it moves nothing
    void tick (const PaulaProcessor&, int bank);   // (the dock's timer) runs the bank when on and stopped; otherwise nothing
    bool live (const PaulaProcessor&, int bank) const;   // previewing this bank now (on, stopped, the bank it ran)
    float position (int bank, int source) const;     // (PW.6) where in its cycle or stages it is (-1 not previewing)
    float out (int bank, int source) const;          // a source's output now (0 when not previewing that bank)
    void stepForTests (const PaulaProcessor&, int bank, double seconds);   // (tests: time passes without waiting for it)
    ~BankPreview();
private:
    BankPreview();
    void run (const PaulaProcessor&, int bank, double seconds);
    bool isOn = false;
    int ranBank = -1;
    double lastMs = 0.0, lastRunMs = 0.0, beats = 0.0;   // (lastRunMs: a preview not run lately - the dock hidden - shows nothing)
    bool gateOn = false;
    std::unique_ptr<BankEngine> eng;                 // (large: on the heap, never the stack)
};

// (PW.12, the owner: "the rings do not show movement while stopped") are the values the engine last gave out its present ones? Its modulators run
// whenever something is routed - playing, or stopped with a key held or a free-running LFO - and the rings show just that: the engine's own output,
// or PREVIEW's when that is on and nothing is played. False: no block has run them lately (nothing routed, no sound card), so there is nothing to show
bool modulationMoves (const PaulaProcessor&, int bank);
bool modulationEngineRuns (const PaulaProcessor&);

// the edits (message thread). false + why when refused: no such bank or control, or the source already has 8 routes
bool mapBankSource (PaulaProcessor&, int bank, int source, int target, int param, float amount, const juce::String& name, juce::String* said = nullptr);
// (PW.6) one source of a bank moving another's setting (a link: RATE, ATTACK, a route's amount ...): refused in a circle
bool linkBankSource (PaulaProcessor&, int bank, int source, int toSource, int param, const juce::String& name, juce::String* said = nullptr);
bool unmapBankSource (PaulaProcessor&, int bank, int source, int target, int param, juce::String* said = nullptr);
bool setBankRouteAmount (PaulaProcessor&, int bank, int source, int route, float amount, bool merge, juce::String* said = nullptr);
bool invertBankRoute (PaulaProcessor&, int bank, int source, int route, juce::String* said = nullptr);
bool switchBankRoute (PaulaProcessor&, int bank, int source, int route, bool on, juce::String* said = nullptr);   // (PW.6) off: kept, moving nothing
// (PW.6, the matrix) a route given to another source of its bank or another control (its amount kept): one undo step; refused when that pair
// is there already
// (PW.6) a hosted parameter's own value while something moves it: what its routes swing from (-1: nothing does); and set (every route on it)
float hostedBase (const Song&, int target, int param);
bool setHostedBase (PaulaProcessor&, int target, int param, float v, bool merge);
bool moveBankRoute (PaulaProcessor&, int bank, int source, int route, int toSource, int toTarget, int toParam, const juce::String& name, juce::String* said = nullptr);
// a source's own settings (its knobs, shape, points): fn changes it (merge: a drag's later moves join its first step)
bool editBankSource (PaulaProcessor&, int bank, int source, const juce::String& label, bool merge, const std::function<void (Modulator&)>& fn);

// (MOD-V4 B, M-5) the dock is opened from a control's right-click until the owner retires the device tabs (M-5: only after the dock is proven
// equivalent): the editor sets these - whether it shows, and showing / hiding it (an app preference)
// (M-5, owner 24 Dec 2026) the V4 interface is POLAR's default: the dock is fixed on an instrument's EDIT and FX pages, the mixer's bank is
// its own page (MIXER MODULATION, from the MODULATION page or a mixer control's right-click - never a permanent dock under the normal mixer),
// the effects' TB6 device sections are folded away (the song's 32 modulators stay on the MODULATION page as SONG MODULATORS). false: the
// earlier opt-in layout (kept for the historical test sections; the other skins never show the dock)
inline bool& modV4Default() { static bool on = true; return on; }
// the dock's hooks, per bank (the editor sets them): shown - the dock is on screen for that bank (V4: the mixer's - MIXER MODULATION open;
// an instrument's - fixed); show - V4: opens / closes MIXER MODULATION (an instrument's dock can't be hidden); earlier layout: the dock's
// SHOW / HIDE for every bank
std::function<bool (int bank)>& dockShownHook();
std::function<void (int bank, bool)>& dockShowHook();
std::vector<MenuItem> dockMenuItems (int bank);   // the right-click's dock line for a control of that bank (none where the dock is fixed)
std::function<int (int bank)>& dockSourceHook();
std::function<void (int bank, int source)>& dockPickHook();   // (PW.6) a control's ring dragged: the source it is of, picked in the dock
//
std::function<void (int bank)>& dockFollowHook();   // (PW.6) a mixer strip's control touched: the dock shows that channel's bank
std::function<void()>& openMatrixHook();             // (PW.6) MATRIX: the project's modulation page
std::function<void (int bank)>& openBankHook();     // go to a bank's dock: the instrument's EDIT (a built-in) or FX page, or the mixer   // the source picked in the dock while it shows this bank (-1: none)
// (the ring) a drag on a control's ring: the dock's source for its bank - mapped (from 0) if it isn't on it - moved to its amount when the drag
// began + total; the whole drag one undo step. Returns what to show ("LFO 2 > TRACK 1: PAN +35%"); empty: no dock source for this control
juce::String ringDragBank (PaulaProcessor&, int target, int param, const juce::String& name, float total, bool first);

// the right-click items for a control: MAP MODULATION... (opens LFO 1-5 / ENV 1-4, a source already on it marked) and, for each source on
// it, its amount and REMOVE. `name` is how the control is written ("TRACK 1: PAN"); `status` hears what was done
std::vector<MenuItem> bankMenuItems (PaulaProcessor&, int target, int param, const juce::String& name, std::function<void (const juce::String&)> status);
std::vector<MenuItem> bankSourceMenuItems (PaulaProcessor&, int target, int param, const juce::String& name, std::function<void (const juce::String&)> status);   // (the second menu; tests)
} // namespace prv::ui
