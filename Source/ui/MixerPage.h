// Paula's Revenge - the mixer: channel strips, channel EQ page, effect editor page
#pragma once

#include "TilePage.h"
#include <JuceHeader.h>
#include <set>
#include "../PluginProcessor.h"
#include "Widgets.h"
#include "Learn.h"
#include "Panels.h"
#include "EqGraph.h"
#include "PluginSearch.h"
#include "Spectrum.h"
#include "PluginEditorArea.h"
#include "PluginParamList.h"   // (MOD-V4 C)
#include "ChoiceBox.h"   // (MenuItem: the FX-slot menu)

namespace prv::ui
{
class PresetBrowser;
class SlotChooser;
// A small horizontal value bar with its label and value written on it ("A 35%")
class MiniBar : public juce::Component
{
public:
    explicit MiniBar (const juce::String& l) : label (l) { setWantsKeyboardFocus (false); setMouseClickGrabsKeyboardFocus (false); }
    juce::String label;
    // (CP16 review s4) a mixer strip's bar: words after the value where they fit ("A 0% POST"), a short label where they don't ("AP 0%"),
    // and its text size from its row (design units; 0 = the usual size)
    juce::String suffix, shortLabel;
    float textH = 0.0f;
    juce::String shownText (float roomPx, const std::function<float (const juce::String&)>& width) const;
    float value = 0.0f, defaultValue = 0.0f;
    bool bipolar = false;     // fill from the centre (pan)
    bool showFill = true;
    std::function<void (float)> onChange;
    std::function<void()> onDragStart, onDoubleClick;
    std::function<void()> onRightClick;   // (owner testing corrections: a group's send - PRE / POST)
    std::function<juce::String (float)> format = [] (float v) { return juce::String (juce::roundToInt (v * 100)) + "%"; };

    void setValue (float v, bool notify = false);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    // (MOD-V4 D, B's outstanding item) its modulation: the reach (bar positions 0 .. 1; modLo < 0: nothing moves it) as a line along the bar's
    // foot with a marker where the sources have it now; while the dock shows the mixer bank (modHandle), a press on that foot drags the dock
    // source's depth (onModDrag: the whole drag's distance in bar widths, first press) instead of the value
    float modLo = -1.0f, modHi = -1.0f, modNow = -1.0f;
    juce::Colour modColour { 0x00000000 }; juce::String modTag; bool automated = false;   // (PW.6: the source's colour, what moves it, AUTO)
    bool modHandle = false;
    std::function<juce::String (float total, bool first)> onModDrag;
    juce::Rectangle<float> modFootArea() const;   // (tests too)
    void setMod (float lo, float hi, float now, bool handle)
    {
        if (std::abs (lo - modLo) > 0.002f || std::abs (hi - modHi) > 0.002f || std::abs (now - modNow) > 0.002f || handle != modHandle)
            { modLo = lo; modHi = hi; modNow = now; modHandle = handle; repaint(); }
    }

private:
    float dragStartValue = 0, wheelAccum = 0;
    bool modDragging = false, modFirst = false;
};

// A vertical fader (-INF .. +6 dB) with a level meter beside it
class FaderMeter : public juce::Component
{
public:
    FaderMeter() { setWantsKeyboardFocus (false); setMouseClickGrabsKeyboardFocus (false); }
    float db = 0.0f;
    bool stereo = false;
    juce::Colour colour { 0xff40c0ff };
    std::function<void (float)> onChange;
    std::function<void()> onDragStart;
    std::function<void()> onColourMenu;   // right-click on the meter: the meters' colour
    int track = 3;                        // (its colour with TRACK COLOURS)
    // (MOD-V4 B) the modulation handle: its VOLUME's reach (positions 0 .. 1 of the travel; modLo < 0: none moves it) drawn along the fader's
    // left edge, and - while the dock shows the mixer bank (modHandle) - a handle there: a press on it drags the dock source's depth (as a
    // knob's ring does). onModDrag returns what to show; empty: not handled
    float modLo = -1.0f, modHi = -1.0f, modNow = -1.0f;
    juce::Colour modColour { 0x00000000 }; juce::String modTag; bool automated = false;   // (PW.6)
    bool modHandle = false;
    std::function<juce::String (float total, bool first)> onModDrag;
    float yOfDb (float d) const { const auto t = troughArea(); return t.getBottom() - t.getHeight() * dbToPos (d); }   // (tests: where that level is on it)
    bool polarFader() const;   // (PW.7) the approved strip's scale, channel and meters
    juce::Rectangle<float> modHandleArea() const;   // (tests too)
    void setMod (float lo, float hi, bool handle, float now = -1.0f)
    {
        if (std::abs (lo - modLo) > 0.002f || std::abs (hi - modHi) > 0.002f || std::abs (now - modNow) > 0.002f || handle != modHandle) { modLo = lo; modHi = hi; modNow = now; modHandle = handle; repaint(); }
    }

    void setDb (float d, bool notify = false);
    void setLevels (float l, float r);    // latest peaks (linear), decays by itself
    float levelNow() const { return levelL; }   // (tests, item 39)
    // (PW.10, s4B) the MASTER strip shows the top bar's own meter, fall and peak hold included: two meters of one sound, each with a memory of its own, stood apart for up to
    // a second and a half after the mixer was opened. clearLevels: nothing kept from before the strips were last on the screen
    struct Shown { float l = 0, r = 0, holdL = 0, holdR = 0; };
    void show (const Shown& s) { if (s.l != levelL || s.r != levelR || s.holdL != holdL || s.holdR != holdR) { levelL = s.l; levelR = s.r; holdL = s.holdL; holdR = s.holdR; holdCountL = holdCountR = 0; repaint(); } }
    void clearLevels() { show ({}); }
    Shown shown() const { return { levelL, levelR, holdL, holdR }; }
    float levelNowR() const { return levelR; }
    // (CP16 review s5; tests) the fader's travel: the length its whole range (-INF .. +6 dB) is dragged over, and the meter's height (logical px)
    float travelPx() const { return troughArea().getHeight(); }
    float meterPx() const { return getLocalBounds().toFloat().reduced (Theme::px, Theme::px * 3).getHeight(); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    // (Mac feedback MF-002; tests) as last drawn: the fader's size (1 = full), its cap's edges, its scale's end, the meter's plate
    float lastFit = 1.0f, lastCapL = 0, lastCapR = 0, lastScaleR = 0, lastMeterL = 0;
    // fader travel: 0 = off (-INF), 1 = +6 dB; 0 dB sits at 0.875
    static float dbToPos (float db);
    static float posToDb (float pos);
    static juce::String dbText (float db);

private:
    float levelL = 0, levelR = 0, holdL = 0, holdR = 0;
    int holdCountL = 0, holdCountR = 0;
    float dragStartDb = 0, wheelAccum = 0;
    bool modDragging = false, modFirst = false;   // (MOD-V4 B)
    juce::Rectangle<float> troughArea() const;
};

class MixStrip;
class ModPage;
class DeviceModPanel;   // (Test Build 6, WP8)
class GateStepEditor;
class LfoShapeSelector;   // (Mac feedback MF-001)

class MixerPage : public juce::Component
{
    friend struct ::Ui2Test;   // (tools/gui_audit/ui2_test.cpp: the UI-2 acceptance tests)
public:
    explicit MixerPage (PaulaProcessor&);
    ~MixerPage() override;

    std::function<void()> onClose;
    std::function<void (const juce::String&)> onStatus;
    std::function<void()> onOpenGroups;          // (mixer stage 5) GROUPS: the groups page
    std::function<void()> onTrackNamesChanged;   // (Production Workflow item 11) a track renamed here: the pattern's headers show it
    void selectTrack (int track);                 // (item 11, POLAR) a strip's name clicked: that track is the one being edited
    std::function<void (int target, int param)> onTouched;    // (v0.92) a slider was grabbed: the AUTOMATION list picks it
    std::function<void (int target, int param)> onAutomate;   // (v0.86) right-click a slider: AUTOMATE - its envelope
    // (Test Build 4, issue #3) a control's automation in the block on screen: EDIT / BYPASS or ENABLE / CLEAR (empty: none)
    std::function<std::vector<MenuItem> (int target, int param)> automationItems;
    std::function<void (bool song)> onPlayStop;
    std::function<void()> onMeterColourMenu;   // right-click a meter
    std::function<void()> onBackFromInstrument;   // BACK on an instrument's own insert: its page
    std::function<void()> onPageShown;             // (PW.6) another page or slot shown (the window docks its bank)
    std::function<void (bool open)> onModulation;   // (PW.6, POLAR) MODULATION: the channels' dock under the strips
    std::function<void()> onOctave;      // [ ] changed the octave

    enum class Page { Strips, Channel, Effect, Mods };
    bool stripsShown() const { return currentPage == Page::Strips; }   // (M-5: MIXER MODULATION sits under the strips alone)
    Page page() const { return currentPage; }
    void opened();          // shown: back to the strips, refreshed
    void refresh();         // controls follow the song (after undo, load, ...)
    void tick();            // everything else, 30 times a second
    void tickMeters();      // the strips' meters, 60 times a second
    void showStrips();
    // (v0.96) DUCK: the SIDECHAIN DUCK panel under the strips - which tracks are the triggers (the kick), which tracks
    // dip, how far and for how long. LOW-END CHECK: the panel under the strips saying how the bass sits.
    void setDuckPanel (bool on);
    bool duckPanelOpen() const { return duckOn; }
    void toggleDuckTrack (bool trigger, int track);   // (as clicking its number)
    void toggleDuckGroup (int g);                    // (CP18 review s2) G1-G8 in the DUCKED row: that group dips (rule 1 checked); a suspended one: off
    void setDuckLineUp (bool on);                    // (CP18 review s3, D2 = A) LINE UP: the tracks' dip lined up with the trigger as heard
    bool setTrackDestination (int track, int dest) { return dest == 0 ? (proc.song.mixer.trackDest[track] != 0 && toggleTrackGroup (track, proc.song.mixer.trackDest[track] - 1)) : toggleTrackGroup (track, dest - 1); }   // (tests / the audit tool)
    // (CP18 review s2, rule 1) the mixer as an edit would leave it: refused (why says what and how to put it right) when a group duck would
    // then dip a path twice or duck its own trigger - and the settings as they are don't already
    bool duckRefused (const MixerSettings& after, juce::String& why, duckrules::Conflict* conflict = nullptr) const;
    bool sendRaiseRefused (bool group, int index, int send);   // (a send at zero about to be raised: refused - said - when rule 1 would break)
    // (CP18 review s2) a rule-1 refusal or suspension said: the status line gets the short form, the DUCK panel the whole explanation (which
    // tracks, groups and returns, and what to change) until the next duck step is made
    void sayDuck (const juce::String& prefix, const MixerSettings& m, const duckrules::Conflict& c);
    void sayDuckNotes (const juce::String& notes);
    juce::String duckWhyText() const { return duckWhy; }   // (tests)
    void duckAllOthers();                            // every track that isn't a trigger dips
    void clearDuck();
    void setDuckDepth (float v01);                   // (as the sliders: 0..1)
    void setDuckRelease (float v01);
    static float duckReleaseMs (float v01);          // 20 .. 1000 ms
    static float duckReleaseSlider (float ms);
    void setLowEnd (bool on);
    bool lowEndOpen() const { return lowEndOn; }
    const std::vector<prv::LowEndLine>& lowEndLines() const { return lowEndShown; }
    void updateLowEnd();     // (tick, every half second; tests)
    void openChannel (int track);
    void openInstrument (int ins);   // an instrument's own EQ and its 3 insert effects (BACK: its page)
    // (Test Build 4, PG-022 / issue #6) under POLAR's integrated pages an instrument has two pages: EQ (the EQ and its
    // spectrum, full width, nothing beside them) and FX (its three insert slots side by side, the slot's editor - a
    // built-in effect's knobs, or a plug-in's own editor in the page or DETACHed to its window - its four MACROs and a
    // compact SIGNAL PATH). Other skins keep the combined EQ / FX page.
    enum class InsView { Combined, Eq, Fx };
    void openInstrumentEq (int ins);
    void openInstrumentFx (int ins, int insert = -1);   // -1: the first slot holding an effect, else slot 1
    InsView instrumentView() const { return insView; }
    bool eqView() const;
    bool trackEqOnly() const;                       // (item 12, POLAR) a track's channel page: the EQ only
    int  stepEqChannel (int dir) const;             // (CP15 review s7) < > on an EQ page: the next of its kind
    int  eqChannel() const { return chTrack; }      // (tests) the channel page's: a track 0-15, kEqChannelGroup0 ...
    int eqDockTarget() const;   // (PW.7) the EQ on show, as modulation names it (-1: no EQ page)
    bool eqOnlyPage() const { return eqView() || trackEqOnly(); }
    bool fxView() const;
    int  fxTab() const { return isInstrumentSlot (fxSlot) ? insertOfSlot (fxSlot) : -1; }
    void setSignalPathOpen (bool open);
    bool signalPathOpen() const { return sigOpen; }
    void setDetached (bool detach);        // the selected plug-in's editor: its own window (true) or in the page
    // (Checkpoint 13 review) the expanded editor view: EXPAND (beside DETACH) folds the slot's chooser row, BYPASS / DEFAULTS
    // row, LEARN / MODULATE row and the instrument spectrum away to give the plug-in's editor their room; BYPASS moves into
    // the DETACH row; the slots, MACROs and SIGNAL PATH stay. EXPAND again: the page exactly as it was. Kept while the app runs
    void setEditorExpanded (bool on);
    bool editorExpanded() const { return expanded; }
    bool expandedNow() const;              // expanded, and a plug-in slot of the FX page is shown (not while picking one)
    bool editorEmbedded() const { return editorArea.editor() != nullptr; }
    bool slotDetached (int slot) const { return editorArea.isDetached (slot); }
    juce::String detachText() const;       // (M-9) OPEN PLUG-IN WINDOW / ... IN FRONT (historical: DETACH / ATTACH)
    PluginEditorArea& pluginEditorArea() { return editorArea; }   // (tests)
    bool showsInstrument() const;    // (v0.79: that page is up - Tab goes on to PARAMS)
    // (PG-021, POLAR) an instrument's own pages - its EQ and effects, or one of its inserts' effect page - sit in the page
    // area beside the side panels, as EDIT and PARAMS do, with no CLOSE / BACK keys (the instruments panel's EDIT, EQ/FX
    // and PARAMS keys, Tab and Esc go between them). The window says which skins do this; the others are unchanged.
    void setIntegratedInstrumentPages (bool on);
    bool showsInstrumentPage() const;   // its EQ / FX page or one of its inserts' effect page
    bool insetInWindow() const { return integratedPages && showsInstrumentPage(); }   // (laid out in the page area)
    void followInstrument (int ins);   // another instrument picked: the same page of that instrument (its EQ / FX, or the same insert)
    std::function<void()> onInstrumentPageChanged;   // an instrument's own page came up or went (the window lays out again)
    int  channelInstrument() const { return chInstrument; }   // (-1: a mixer track)
    void openEffect (int slot);
    // (mixer stage 6) the strips' inserts: all 8 shown in every strip ("+n") or as many as fit with a useful fader (LESS)
    bool insertsOpen() const { return insOpen; }
    void setInsertsOpen (bool open);
    const prv::Player::Meters& heardMeters() const { return heard; }   // (stages 10 / 11: this frame's shared meters)
    void tickStripsWith (const prv::Player::Meters& m) { heard = m; auto live = std::exchange (outputMeter, nullptr); tickStripsNow(); outputMeter = std::move (live); }   // (tests, item 39: the strips' meters from these, the MASTER's too)
    void tickStripsNow();
    float stripMeterLevel (int strip) const;   // (tests: its meter's level now)
    // (tests) a strip's insert keys (in order; hidden ones too) and its "+n" / LESS key - the strips in shown order (tracks, returns, master)
    std::vector<PixButton*> stripInsertKeys (int strip);
    PixButton* stripMoreKey (int strip);
    int  meterPoint() const { return meterPt; }   // (item 39) 0 POST FADER, 1 PRE FADER, 2 INPUT
    // (CP16 review s4) FULL (the default: the insert rack shown) or FADERS (the rack hidden, its room to the faders): every strip view
    // (1-8, 9-16, ALL 16, GROUPS, the returns and the master), one app preference - never song data, never the sound
    bool fadersMode() const { return stripFaders; }
    // (PW.7, POLAR's approved mixer) 4 WIDE / 8 CHANNELS / ALL 16 with < > through the banks, COMPACT / FULL / FADERS, the picked channel's row
    bool polar() const;
    static bool& approvedDefaults() { static bool on = true; return on; }   // (COMPACT, and 4 WIDE below 1800 pixels, until the user picks; false: FULL and 8, as PW.6 - its own tests)
    bool compactMode() const { return polar() && ! stripFaders && stripCompact; }
    int  stripWidthNow() const;                                 // 0: 4 wide, 1: 8 channels, 2: all
    void setStripWidth (int w);                                 // (this computer's preference)
    void stepStripBank (int by);
    void pickStrip (int channel);                               // the channel the row over the strips is about (an EQ channel's number)
    // (PW.8 A) the rows of every strip on show, reckoned once for all of them; and how far down the strips are scrolled (a window too short for them)
    struct StripPlan { int row = 0, head = 0, db = 0, groupKey = 0, tag = 0, slots = 8, height = 0; bool racks = true; };
    const StripPlan& stripPlan() const { return plan; }
    int  stripScroll() const;
    juce::Rectangle<float> stripSpacer (int i) const;           // (tests: its grey area, in the strip - empty: none)
    juce::Rectangle<float> stripDestWords (int i) const;        // (tests)
    juce::Component& stripWindow() const;                       // (tests)
    void scrollStrips (int y);
    void openSlotChooser (int slot);                            // that channel's eight slots over the window: open, fill or empty one
    int  pickedStrip() const { return stripPicked; }
    PixButton widthKey[3] { PixButton ("4 WIDE", true), PixButton ("8 CHANNELS", true), PixButton ("ALL 16", true) }, bankPrev { "<" }, bankNext { ">" }, compactBtn { "COMPACT", true };
    PixButton pickEq { "EQ" }, pickFx { "FX" }, pickMod { "MODULATE" };
    void setFadersMode (bool faders);
    PixButton& fullKey() { return fullBtn; }       // (tests)
    PixButton& fadersKey() { return fadersBtn; }
    void setMeterPoint (int pt);
    int  stripRowHeight (int strip) const;
    float stripFaderTravel (int strip) const;   // (CP16 review s5) its fader's travel, px
    float stripMeterHeight (int strip) const;   // (CP15 review s2) the strip's row height (px) - 0 for none
    void replaceEffect (int slot);   // (Production Workflow items 5 + 36) its page, then the effect list (another effect in its place)
    void effectPresets (int slot);   // ... its page, then its PRESET menu (save / load)
    int  tabCount() const;                        // (PW.8 D) the insert page's slots: how many, and which slot each is
    int  tabSlot (int k) const;
    bool emptySlotShown() const;                  // an empty one is picked: RETURN (or a double-click on it) loads into it
    bool loadIntoEmpty();
    void clickInsert (int slot, bool shift);      // (PW6-C03) as clicking an insert's key
    bool openPluginWindow (int slot);             // (PW6-C03) its plug-in's own window, opened or in front (false: not loaded)
    void slotMenu (int slot);                   // (items 5 + 36) the shared FX-slot right-click menu (strips, channel inserts, effect tabs)
    std::vector<MenuItem> slotMenuItems (int slot);   // (its lines; tests)
    int  stepMixerSlot (int slot, int dir) const;   // < > on an effect page: the next of the mixer's slots
    void showMods (int mod = -1);    // the MODULATION page (on that modulator)
    ModPage& modPageView() { return *modPage; }   // (tests)
    DeviceModPanel& deviceModPanel() { return *devMods; }      // (tests) WP8: the built-in effect's modulation section
    // (M-5, owner 24 Dec 2026) SONG MODULATORS' ALL SETTINGS: under the V4 default the TB6 section is folded away; this opens the effect a song
    // modulator moves with the section shown for it (its tab, or MORE's) - the settings the MODULATION page doesn't carry. Folded again when
    // the page or the effect changes
    int  songModulatorEffect (int mod) const;   // the first built-in effect it moves (-1: none - it is edited on the MODULATION page alone)
    bool openSongModulatorSection (int mod);
    void showSectionOnDemand (int slot);        // (its first half, and item 1's validation) that effect's page with the whole section shown
    bool songModulatorSectionOpen() const { return sectionOnDemand; }
    std::vector<MenuItem> modulationItems (int slot, int param);   // (D8, item 33) an effect knob's right-click: modulation sources
    juce::String movedByText (int slot, int param) const;          // (item 33, priority 5) "\nMOVED BY MOD 1 (LFO, ITS LFO 1 TAB) +40%" - the knob's tooltip
    int sectionPlaceOf (int slot, int mod) const;   // (item 33) its tab in the effect's section, -2 MORE, -1 no section
    GateStepEditor& gateStepEditor();                          // (tests) WP8: the TREMOLO GATE's steps (the section's GATE STEPS tab)
    void editMixer (const juce::String& label, bool merge, std::function<void (MixerSettings&)> fn, bool effectsChanged = false);
    void modulate();                 // MODULATE on an effect page: the next control moved is the selected modulator's target
    int  channelTrack() const { return chTrack; }
    int  effectSlot() const { return fxSlot; }

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    bool keyStateChanged (bool) override;              // note keys released
    void focusLost (FocusChangeType) override { releaseNotes(); }
    void visibilityChanged() override { if (! isVisible()) releaseNotes(); updateEditorArea(); }   // (the page's plug-in editor goes when the page does: PluginEditorArea)
    void mouseDown (const juce::MouseEvent&) override { grabKeyboardFocus(); }
    void releaseNotes();

    // ---- used by the strips
    template <typename Fn> bool edit (const juce::String& label, bool merge, Fn&& fn, bool effectsChanged = false);   // (false: refused by rule 1, nothing changed)
    void setTrackPan (int track, int pan, bool merge);
    void toggleMute (int track);
    void toggleSolo (int track);
    bool toggleTrackGroup (int track, int g);    // (item 13) G1-G8 under PAN: the track to group g, or back to the master when it's there
    void toggleBypass (int slot);
    static juce::String slotOwner (int slot);    // "TRACK 1", "SEND A", "MASTER"
    PaulaProcessor& processor() { return proc; }

private:
    PaulaProcessor& proc;
    std::map<int, int> heldKeys;   // key code -> note being played (the computer keyboard plays the instrument)
    Page currentPage = Page::Strips, effectReturn = Page::Strips;
    bool integratedPages = false, lastInstrumentPage = false;   // (PG-021)
    bool lastEqOnlyPage = false;   // (M-5: the EQ-only page keeps the panels, the FX pages have the dock - the window lays out again between them)
    void showHeaderKeys();   // CLOSE / BACK: not on an instrument's own page in the page area (PG-021)
    int chTrack = 0, fxSlot = 0, chInstrument = -1;
    ChannelEq& curEq();

    // header
    PixButton closeBtn { "CLOSE" }, backBtn { "BACK" }, resetAllBtn { "RESET MIXER" }, modsBtn { "MODULATION" };
    PixButton groupsBtn { "GROUPS", true };   // (mixer stage 5) the GROUPS page; (owner testing corrections, POLAR) the groups' strips - lit while shown
    PixButton duckBtn { "DUCK", true }, lowEndBtn { "LOW-END CHECK", true };
    // (item 39, CP15 review s10) where the strips' meters measure: 0 POST FADER (the default - what is heard), 1 PRE FADER, 2 INPUT (before
    // EQ and inserts) - a diagnostic view, lit and named while chosen; every meter still placed when its sound is heard; not kept in songs
    PixButton meterBtn { "METER: POST", true };
    PixButton fullBtn { "FULL", true }, fadersBtn { "FADERS", true };   // (CP16 review s4)
    bool stripFaders = false, stripCompact = false;
    int stripWidth = -1, stripBank4 = 0, groupBank4 = 0, stripPicked = 0;   // (stripWidth -1: not picked yet - by the window's width)
    juce::Rectangle<float> toolBox, pickArea, bankArea;
    void layoutStripsPolar (juce::Rectangle<int>);
    void planStrips (int room);
    StripPlan plan;
    struct StripDeck;
    std::unique_ptr<StripDeck> deck;
    std::unique_ptr<SlotChooser> slotChooser;
    void setCompact (bool);
    int  meterPt = 0;
    PixButton stripPageBtn { "TRACKS 9-16" };   // (v0.94) more than 8 tracks: their strips 8 at a time
    int stripPage = 0;                           // 0: tracks 1-8, 1: 9-16, 2: all of them (POLAR's ALL 16, Mac feedback MF-002), 3: GROUPS (POLAR)
    int stripPageBeforeGroups = 0;
public:
    static constexpr int kGroupsView = 3;
    static constexpr int kFirstGroupStrip = kMixTracks + kReturns + 1;   // (strips: 16 tracks, 2 returns, the master, then the 8 groups)
    bool groupsViewShown() const { return stripPage == kGroupsView; }
    bool groupsViewAvailable() const { return polarStripTabs(); }   // (POLAR: GROUPS shows the groups' strips here; another skin: its GROUPS page)
    void showGroupsView (bool on);
    bool toggleGroupDest (int g, int target);      // (GROUPS view) a group's G key: to group `target`, or back to the master when it's there
    bool toggleReturnDest (int r, int target);   // (CP15 review s5) a return's G key: into that group, or back to the master
    void renameGroupStrip (int g, const juce::String& name);
    void groupSendPreToggle (int g, int send);   // (as the PRE / POST item of a group strip's send menu)
private:
    bool stripShown (int track) const;
    // (Mac feedback MF-002; POLAR) more than 8 tracks: three tabs - 1-8 | 9-16 | ALL 16 - in place of the one TRACKS key; ALL shows
    // every track's strip at once, the returns and the master the same width beside them (routing, sends and strips as before).
    // Other skins keep their TRACKS key and its two views
    PixButton stripTab[3] { PixButton ("1-8", true), PixButton ("9-16", true), PixButton ("ALL 16", true) };
    bool polarStripTabs() const;
public:
    void setStripView (int v);                   // 0: 1-8, 1: 9-16, 2: ALL (POLAR; another skin: 0 or 1)
    int  stripView() const { return stripPage; }
    PixButton& stripTabKey (int v) { return stripTab[juce::jlimit (0, 2, v)]; }   // (tests)
    juce::Component* stripAt (int i) const;      // (tests: strip i - tracks 0-15, then the returns, then the master)
    PixButton* stripMuteKey (int i) const;       // (tests: its M key)
    MiniBar* stripSendBar (int i, int send) const;   // (tests: its send A / B)
    MiniBar* stripPanBar (int i) const;              // (tests: its PAN / BAL)
    FaderMeter* stripFader (int i) const;            // (tests: its fader)
    PixSlider* fxParamKnob (int i) const { return i >= 0 && i < kFxParams ? param[i].get() : nullptr; }   // (tests: the FX page's knob i)
    // (MOD-V4 B) the modulation dock under the page: the instrument's own analyser makes way for it (its knobs keep their room)
    void setDockBelow (bool on) { if (on != dockBelow) { dockBelow = on; refresh(); resized(); } }
    bool dockBelowShown() const { return dockBelow; }
    bool dockBelow = false;
    PixButton* stripGroupKey (int i, int g) const;   // (tests: a track strip's G1-G8 key - item 13)
    juce::String stripName (int i) const;            // (tests: its name key's text)
    void stripNameMenu (int i);                      // (tests: as right-clicking its name)
    juce::Rectangle<int> stripPanBounds (int i) const;     // (tests)
    juce::Rectangle<int> stripFaderBounds (int i) const;   // (tests)
    int  stripCount() const { return (int) strips.size(); }
    std::function<FaderMeter::Shown()> outputMeter;   // (the top bar's, as it shows now)
    const FaderMeter* masterMeter() const;   // (tests, AUDIO-01: the MASTER strip's)
private:
    bool lowEndOn = false;
    bool duckOn = false;
    std::unique_ptr<PixButton> duckFromBtn[kMixTracks], duckToBtn[kMixTracks];
    std::unique_ptr<PixButton> duckGroupBtn[kGroups];   // (CP18 review s2) G1-G8 at the end of the DUCKED row
    bool chSendBlocked[kSends] {};   // (CP18 review s2: the channel page's send drag refused from zero)
    PixButton duckLineUpBtn { "LINE UP", true };       // (CP18 review s3) the tracks' dip lined up (a legacy song: off until turned on)
    MiniBar duckDepth { "DEPTH" }, duckRelease { "RELEASE" };
    PixButton duckOthersBtn { "ALL THE OTHERS" }, duckClearBtn { "CLEAR" };
    juce::Rectangle<float> duckArea, duckFromLabel, duckToLabel, duckMeterArea, duckWhyArea;
    juce::String duckWhy;
    float duckShownDb = 0.0f;
    void refreshDuck();
    void paintDuck (juce::Graphics&);
    void paintModern (juce::Graphics&);   // (Beta 2: MUTATOR / POLAR)
    int lowEndTicks = 0;
    std::vector<prv::LowEndLine> lowEndShown;
    juce::Rectangle<float> lowEndArea;
    void paintLowEnd (juce::Graphics&);
    std::unique_ptr<ModPage> modPage;
    // (Test Build 6, WP8; POLAR) the built-in effect's device modulation (views of the song's modulators) and the GATE's steps
    std::unique_ptr<DeviceModPanel> devMods;
    bool polarDevice() const;   // a built-in effect's page under POLAR (where they are shown)
    PixButton modulateBtn { "MODULATE", true };
    // an instrument's page: its 4 MACRO knobs
    std::unique_ptr<MiniBar> macroBar[kInstMacros];
    std::unique_ptr<PixButton> macroBtn[kInstMacros];
    juce::Rectangle<float> chMacroBox;
    void showMacroMenu (int knob);
public:
    void addMacroTarget (int knob, int slot, int param);   // (tests: as picked in its menu)
private:
    PixButton prevBtn { "<" }, nextBtn { ">" };
    // (Test Build 4) the FX page
    InsView insView = InsView::Combined;
    bool sigOpen = true;
    PixButton fxTabBtn[kChannelInserts] { PixButton ("1", true), PixButton ("2", true), PixButton ("3", true), PixButton ("4", true), PixButton ("5", true), PixButton ("6", true), PixButton ("7", true), PixButton ("8", true) };
    PixButton detachBtn { "DETACH" }, sigPathBtn { "SIGNAL PATH" };
    PixButton expandBtn { "EXPAND", true };   // (Checkpoint 13 review: the expanded editor view; lit while on)
    bool expanded = false;
    void hideForExpanded();                   // (the expanded view's folded controls)
    // (TB4 owner feedback, NEW-037 / NEW-038) the plug-in's own editor: the shared editor area (ui/PluginEditorArea), also
    // the instrument plug-in page's - the place is the FX slot; its DETACH is remembered per slot while the page is left
    PluginEditorArea editorArea { proc.pluginHost };
    PluginParamList paramList { proc };   // (MOD-V4 C) the plug-in's parameters where its editor was (it floats)
  public:
    PluginParamList& pluginParamList() { return paramList; }   // (tests)
  private:
    juce::Rectangle<float> sigPathArea;
    // (PW.7) POLAR's approved pages: a heading line, then modules in rows that fill the page
    void layoutHeadPolar (juce::Rectangle<int>& page);         // every page but the strips: its name, its keys at the right
    void layoutEffectPolar (juce::Rectangle<int>);
    void paintEffectPolar (juce::Graphics&);
    juce::String polarTitle (juce::String& after) const;
    struct FxModule { juce::Rectangle<float> box, graph; juce::String name; };
    std::vector<FxModule> fxModules;
    PixSlider eqDial[3] { PixSlider ("FREQ"), PixSlider ("GAIN"), PixSlider ("Q") };   // (POLAR's EQ page: the point picked, on dials - the same settings as ptFreq / ptGain / ptQ)
    void layoutEqPolar (juce::Rectangle<int>);
    void updateEditorArea();   // shown or not (a plug-in slot of the FX page, not while picking one), its DETACH key; looks again
    void refreshFxChrome();    // the slots' names and DETACH / ATTACH
    void layoutFxChrome (juce::Rectangle<int>& r);
    void paintSignalPath (juce::Graphics&);

    // strips page
    std::vector<std::unique_ptr<MixStrip>> strips;   // 8 tracks, 2 returns, master

    // channel page
    EqGraph eqGraph;
    PixButton ptType { "BELL" }, ptOn { "ON", true }, ptRemove { "REMOVE POINT" }, eqFlatBtn { "EQ FLAT" }, eqSpecBtn { "SPECTRUM", true };
    // (item 40, CP15 review s8) every EQ page: BYPASS, A / B (which set is heard), COPY A / B and RESET, named PRESETS
    PixButton eqBypassBtn { "BYPASS", true }, eqABtn { "A", true }, eqBBtn { "B", true }, eqABMenuBtn { "A / B" }, eqPresetBtn { "PRESETS" };
    void editCurEq (const juce::String& what, std::function<void (ChannelEq&)> fn);   // (one undo step, named for whose EQ)
    juce::String eqOwnerName() const;
    std::vector<MenuItem> eqABMenuItems();      // (tests: COPY A TO B / COPY B TO A / RESET A AND B)
    std::vector<MenuItem> eqPresetMenuItems();  // (tests: SAVE AS PRESET... / LOAD <NAME> / DELETE <NAME>)
    void saveEqPreset (const juce::String& name);
    MiniBar ptFreq { "FREQ" }, ptGain { "GAIN" }, ptQ { "Q" };
    juce::Rectangle<float> ptInfoArea;
    void refreshPoint();
public:
    EqGraph& eqGraphView() { return eqGraph; }   // (tests)
private:
    PixButton chInsert[kChannelInserts] { PixButton ("---"), PixButton ("---"), PixButton ("---"), PixButton ("---"), PixButton ("---"), PixButton ("---"), PixButton ("---"), PixButton ("---") };
    int chInsertCols = 1;   // (mixer stage 6: the channel page's inserts in two columns where 8 don't fit in one)
    bool insOpen = false;   // (mixer stage 6: "+n" pressed)
    prv::Player::Meters heard;   // (stages 10 / 11)
    int64_t meterClock = 0;
    juce::uint32 metersAt = 0;
public:
    PixButton& channelInsertKey (int k) { return chInsert[juce::jlimit (0, kChannelInserts - 1, k)]; }   // (tests)
    int channelInsertColumns() const { return chInsertCols; }
private:
    PixSlider chSend[kSends] { PixSlider ("SEND A"), PixSlider ("SEND B") };
    PixButton chPre[kSends] { PixButton ("PRE", true), PixButton ("PRE", true) };
    PixSlider chFader { "FADER" };
    juce::Rectangle<float> chInsertsBox, chSendsBox, bandBox;

    // effect page
    PixButton effectBtn { "EFFECT: EMPTY" }, presetBtn { "PRESETS..." };
    PixButton bypassBtn { "BYPASS", true }, defaultsBtn { "DEFAULTS" };
    std::unique_ptr<PixSlider> param[kFxParams];
    std::unique_ptr<PixButton> paramToggle[kFxParams];
    // (Mac feedback MF-001; POLAR) the MORPH FILTER's LFO SHAPE: a waveform selector with its preview, in place of that control's knob
    std::unique_ptr<LfoShapeSelector> lfoShape;
    bool polarMorph() const;   // a MORPH FILTER's page under POLAR (where the selector is shown)
public:
    LfoShapeSelector* lfoShapeSelector() const { return lfoShape.get(); }   // (tests)
private:
    juce::Rectangle<float> fxInfoArea;

    // automation: LEARN on the effect page, the track's knobs on the channel page
    PixButton learnABtn { "LEARN AUTO A (V)", true }, learnBBtn { "LEARN AUTO B (J)", true };
    NumberBox learnTrackBox { "TRACK", 1, 16, 1 };
    PixButton chClearA { "CLEAR" }, chClearB { "CLEAR" };
    juce::Rectangle<float> learnInfoArea, chAutoBox, chAutoA, chAutoB;
    ParamLearner learner;
    void armLearn (int knob);
    void finishLearn (int param);
    std::vector<float> slotParamValues (int slot);
    juce::String slotParamName (int slot, int param);

    // plug-ins (VST3 / AU)
    PixButton pluginBtn { "PLUG-IN...", true }, rescanBtn { "RESCAN" }, editPluginBtn { "OPEN PLUG-IN WINDOW" }, listCloseBtn { "BACK TO THE EFFECT" }, pickCancelBtn { "CANCEL" };
    PixList pluginList;
    PluginSearchBar pluginSearch;   // type to search, favourites
    Spectrum instSpectrum { proc };   // an instrument's own effect: that instrument's sound
    int listedPluginTotal = -1;
public:
    PluginSearchBar& pluginSearchBar() { return pluginSearch; }   // (tests)
    // the EFFECT menu (a group, then the effect) and PRESETS (the factory's and yours)
    void showEffectMenu();
    void showPresetMenu();
    void chooseType (FxType t) { setSlotType (fxSlot, t); }                    // (as picking it in the menu)
    void applyPreset (const FxPreset&);
public:
    // (Test Build 6, WP10 / WP11) the preset browser over the effect page: the factory FX library (512, the effects' old
    // presets included) and yours. LOAD copies one into the slot (one undo step; its modulators into free ones only);
    // AUDITION sets its controls in place to hear them (no undo step, no modulators): CLOSE puts the slot back, LOAD keeps it
    void showFxPresets (bool show);
    bool fxPresetsShowing() const;
    PresetBrowser* fxPresetBrowser() const { return fxBrowser.get(); }   // (tests)
    void loadLibraryPreset (int libraryIndex);
    void auditionLibraryPreset (int libraryIndex);
    bool auditioning() const { return auditionSlot >= 0; }
    void endAudition (bool restore);
private:
    std::unique_ptr<PresetBrowser> fxBrowser;
    void fillFxBrowser();
    int auditionSlot = -1;
    FxSlot auditionBackup;
    bool auditionGateOn = false;
    bool auditionMorphOn = false;   // (MF-001)
    void saveMyPreset (const juce::String& name);
    juce::String effectButtonText() const { return effectBtn.getButtonText(); }   // (tests)
    Spectrum& instrumentSpectrum() { return instSpectrum; }
    juce::String pluginRowText (int row) const { return row >= 0 && row < (int) pluginChoices.size() ? PluginSearchBar::rowText (pluginChoices[(size_t) row]) : juce::String(); }
private:
    std::vector<juce::PluginDescription> pluginChoices;
    bool browsingPlugins = false;
    juce::Rectangle<float> pluginInfoArea, listStatusArea;
    // (POLAR) the built-in effects' knobs, in UI units (Theme::px, the app's display scaling). Production Workflow D1 (owner,
    // 20 Dec 2026; supersedes TB6 D4 option B's one 12-unit size): adaptive - the largest dial between kFxDialMin and kFxDialMax
    // units that lets the effect's controls fit the page beside its modulation section; fxDialNow: the size used last (units);
    // fxKnobGrid: where they are (the module border)
public:
    static float fxDialUnits;   // (historical D4-B size; GA_FXDIAL study shots only)
    static bool fxDialFixed;    // (gui_audit's before / after shots only: the D4-B layout; never set by the app)
    // (item 1, owner option B) the modulation section on the whole FX workspace when it can't show everything beside the knobs
    void setFxModsExpanded (bool);
    bool fxModsExpandRequested() const { return fxModsExpanded; }
    bool fxModsExpandedShown() const { return fxModsExpandedNow; }   // (requested, needed and shown)
    PixButton& fxBackKey() { return fxBackBtn; }
    static constexpr float kFxDialMin = 10.0f, kFxDialMax = 26.0f;
    float fxDialNow = 12.0f;
    juce::String fxLayoutTier;   // (tests) how the last built-in effect page was laid out (item 1)
    bool fxModsBeside = false;  // (PG-028) the modulation section beside the knobs (concept A), not under them
private:
    juce::Rectangle<int> fxKnobGrid;
    // (Test Build 6, WP7; POLAR) the COMPRESSOR's gain reduction meter: a cell after its controls; what it shows (dB, falling back)
    juce::Rectangle<int> grMeterArea;
    float grShownDb = 0.0f;
public:
    juce::Rectangle<int> grMeterBounds() const { return grMeterArea; }   // (tests)
    float grShownForTest() const { return grShownDb; }
private:
    juce::String lastScanStatus;
    void showPluginList (bool);
    void choosePlugin (int row);
    void refreshPluginList (bool keepPlace = false, const std::string& toggledKey = {});   // (item 35: keepPlace - a favourite changed: the list stays put)
public:
    // tests
    bool isBrowsingPlugins() const { return browsingPlugins; }
    // (PW.7, POLAR) LOAD EFFECT: BUILT-IN (large keys, searched) or VST / AU (the plug-in list), under one heading
    TilePage fxTiles;
    PixButton fxKind[2] { PixButton ("BUILT-IN", true), PixButton ("VST / AU", true) };
    bool pickingEffect = false;
    void setPickingEffect (bool);
    void pickPlugin (int row) { choosePlugin (row); }
    int  pluginChoiceCount() const { return (int) pluginChoices.size(); }
    void openPluginList() { showPluginList (true); }
    void learn (int track, int knob) { learnTrackBox.setValue (track + 1); armLearn (knob); }
    bool isLearning() const { return learner.armed; }
private:

    juce::Rectangle<float> titleArea;

    void layoutStrips (juce::Rectangle<int>);
    void layoutChannel (juce::Rectangle<int>);
    void layoutEffect (juce::Rectangle<int>);
    void layoutModsExpanded (juce::Rectangle<int> page);   // (item 1, option B)
    bool fxModsExpanded = false, fxModsExpandedNow = false;
    PixButton fxBackBtn { "< CONTROLS" };
    void updateVisibility();
    void refreshChannel();
    void refreshEffect();
    bool sectionOnDemand = false;   // (M-5) the TB6 section opened from SONG MODULATORS, on sectionSlot's page
    bool sectionFolded = false;     // (folded again just now: the window lays out again for the dock)
    int  sectionSlot = -1;
    void setSlotType (int slot, FxType);
    juce::String pageTitle() const;
    juce::String delayText() const;
    int shownDelay = -1;
    static juce::String effectInfo (FxType);
    static juce::Colour fxAccent (FxType, juce::Colour filterCyan);   // (Test Build 6, WP4: the module accent; EQ blue-green unused here)
};

// ---- value mappings (public for tests)
namespace mixmap
{
    float freqToSlider (float hz);     // 20 Hz .. 20 kHz, logarithmic
    float sliderToFreq (float v);
    float gainToSlider (float db);     // -18 .. +18 dB
    float sliderToGain (float v);
    float qToSlider (float q);         // 0.3 .. 8
    float sliderToQ (float v);
    juce::String panText (int pan);    // -1 = AUTO
}
} // namespace prv::ui
