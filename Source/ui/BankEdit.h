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

namespace prv::ui
{
constexpr int kMixerBank = kMixInstruments;   // (a bank number: 0 .. 62 an instrument's, kMixerBank the mixer's)

juce::String bankSourceName (int source);       // "LFO 1" .. "LFO 5", "ENV 1" .. "ENV 4"
juce::String bankName (const Song&, int bank);  // "INSTRUMENT 03 BASS", "MIXER"
int  bankFor (int target);                      // the bank a control belongs to (see above); -1: none moves it (a routing switch, a modulator)
bool bankTargetOk (int target, int param);      // a control a bank may move (continuous: never a switch, a choice or a modulator's own)

struct BankRouteRef { int source = -1, route = -1; float amount = 0.0f; };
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
    void tick (const PaulaProcessor&, int bank);   // (the dock's timer) runs the bank when on and stopped; otherwise nothing
    bool live (const PaulaProcessor&, int bank) const;   // previewing this bank now (on, stopped, the bank it ran)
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

// the edits (message thread). false + why when refused: no such bank or control, or the source already has 8 routes
bool mapBankSource (PaulaProcessor&, int bank, int source, int target, int param, float amount, const juce::String& name, juce::String* said = nullptr);
bool unmapBankSource (PaulaProcessor&, int bank, int source, int target, int param, juce::String* said = nullptr);
bool setBankRouteAmount (PaulaProcessor&, int bank, int source, int route, float amount, bool merge, juce::String* said = nullptr);
bool invertBankRoute (PaulaProcessor&, int bank, int source, int route, juce::String* said = nullptr);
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
std::function<void (int bank)>& openBankHook();     // go to a bank's dock: the instrument's EDIT (a built-in) or FX page, or the mixer   // the source picked in the dock while it shows this bank (-1: none)
// (the ring) a drag on a control's ring: the dock's source for its bank - mapped (from 0) if it isn't on it - moved to its amount when the drag
// began + total; the whole drag one undo step. Returns what to show ("LFO 2 > TRACK 1: PAN +35%"); empty: no dock source for this control
juce::String ringDragBank (PaulaProcessor&, int target, int param, const juce::String& name, float total, bool first);

// the right-click items for a control: MAP MODULATION... (opens LFO 1-5 / ENV 1-4, a source already on it marked) and, for each source on
// it, its amount and REMOVE. `name` is how the control is written ("TRACK 1: PAN"); `status` hears what was done
std::vector<MenuItem> bankMenuItems (PaulaProcessor&, int target, int param, const juce::String& name, std::function<void (const juce::String&)> status);
std::vector<MenuItem> bankSourceMenuItems (PaulaProcessor&, int target, int param, const juce::String& name, std::function<void (const juce::String&)> status);   // (the second menu; tests)
} // namespace prv::ui
