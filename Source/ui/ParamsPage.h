// Paula's Revenge - instrument parameters page (envelopes, filter, pan)
#pragma once

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "Widgets.h"
#include "InstrumentFx.h"
#include "UtilityStrip.h"
#include "PhraseView.h"
#include "Spectrum.h"

struct Ui2Test;   // (the UI-2 acceptance tests: tools/gui_audit/ui2_test.cpp)

namespace prv::ui
{
// the FILTER's picture: the instrument's own sound as a live spectrum, with the filter's curve over it
// (LOW / HIGH / BAND at its cutoff and resonance; flat when OFF)
class FilterScope : public juce::Component
{
public:
    explicit FilterScope (PaulaProcessor& p) : proc (p), spec (p)
    {
        addAndMakeVisible (spec); spec.setInterceptsMouseClicks (false, false); setInterceptsMouseClicks (false, false);
        // (MF-007) the filter's curve drawn by the spectrum itself, in its plot and on its axis; in POLAR's FILTER SPECTRUM band the
        // words (model, type, cutoff) are in the band's header instead
        spec.overlay = [this] (juce::Graphics& g, juce::Rectangle<float> r)
        {
            drawCurve (g, r, proc.song.instruments[(size_t) juce::jlimit (0, kMaxInstruments - 1, proc.editorState.instrument)], proc.getSampleRate(),
                       spec.axisLo(), spec.axisHi(), ! spec.traceStyle());
        };
    }
    void resized() override { spec.setBounds (getLocalBounds()); }
    void tick (int instrument) { spec.setInstrument (instrument); spec.tick(); repaint(); }
    void release() { spec.setInstrument (-1); }
    void paintOverChildren (juce::Graphics&) override {}
    static float response (FilterType, float cutoffHz, float resonance, float hz);   // the filter's gain at hz (tests too)
    // the instrument's filter curve (and a line at the cutoff) over a spectrum, on its frequency axis (lo .. hi), with what it is in
    // words at the top right (label)
    static void drawCurve (juce::Graphics&, juce::Rectangle<float> bars, const Instrument&, double sampleRate, double lo = 40.0, double hi = 16000.0,
                           bool label = true);
    static juce::String curveLabel (const Instrument&);   // (MF-007) "PAULA SVF LOW 2.4K" / "FILTER OFF"
    Spectrum& spectrum() { return spec; }
private:
    PaulaProcessor& proc;
    Spectrum spec;
};

class ParamsPage : public juce::Component
{
    friend struct ::Ui2Test;   // (tools/gui_audit/ui2_test.cpp: the UI-2 acceptance tests; Mac feedback MF-006)
public:
    explicit ParamsPage (PaulaProcessor&);
    ~ParamsPage() override;

    std::function<void()> onClose, onChanged, onUsePlugin;   // onUsePlugin: PLUG-IN / MIDI OUT...
    std::function<void (const juce::String&)> onStatus;
    std::function<void (int slot)> onOpenFx;   // an instrument FX slot clicked: edit it (the mixer's effect page)
    std::function<void (int slot)> onReplaceFx, onPresetsFx;   // (items 5 + 36) its right-click's REPLACE... / PRESETS...
    std::function<void()> onOpenEqFx;          // EQ: the instrument's EQ AND EFFECTS page
    std::function<void()> onBackToPlugin;      // a VST3 / AU instrument's filter and envelopes: back to its page

    // a VST3 / AU instrument: the same envelopes and filter, on what the plug-in plays (no sample tuning)
    bool pluginMode() const;
    std::function<void (int lines)> onFitStretch;   // STRETCH TO FIT...: the sample editor's stretch, set to that many lines

    // tuning and BEAT SYNC (buttons; tests call them too)
    void setPitch (int semitones);
    void setFine (int cents);
    bool tuneToC();                          // detects the pitch, sets PITCH and FINE so C-3 plays a C
    void setBeatSync (bool on);
    void setSyncLines (int lines);

    void refresh();     // load the current instrument's values into the controls
    void tick();
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    bool keyStateChanged (bool) override;
    void mouseDown (const juce::MouseEvent&) override { grabKeyboardFocus(); }

    // value <-> slider mappings (public for tests)
    static float timeToSlider (float seconds);
    static float sliderToTime (float v);
    static float cutoffToSlider (float hz);
    static float sliderToCutoff (float v);

private:
    PaulaProcessor& proc;
    InstrumentFxRow fxRow { proc };   // the instrument's own effects (after proc: it uses it)
public:
    InstrumentFxRow& effectsRow() { return fxRow; }   // (tests)
private:
    int shownInstrument = -1;

    PixButton envOnBtn { "VOL ENVELOPE", true };
    PixSlider atk { "ATK" }, dec { "DEC" }, sus { "SUS" }, rel { "REL" };

    PixButton fOff { "OFF", true }, fLp { "LOW", true }, fHp { "HIGH", true }, fBp { "BAND", true };
    PixSlider cutoff { "CUT" }, reso { "RES" }, envAmt { "AMT" }, keyTrk { "KEY" };
    // (v0.96) the Mega Synth filters: NOTCH / PEAK / ALL PASS, the MODEL, its SLOPE, DRIVE, MIX and CHARACTER
public:
    PixButton fMore { "MORE", true }, modelBtn { "MODEL: PAULA SVF" }, slopeBtn { "12 DB" };
    juce::String modelName { "PAULA SVF" };
    void fitModelText();
    PixSlider fDrive { "DRV" }, fMix { "MIX" }, fChar { "CHR" };
    void setFilterModel (int model);   // (tests too)
    void showModelMenu();
private:
    void showMoreTypes();
    PixSlider fAtk { "ATK" }, fDec { "DEC" }, fSus { "SUS" }, fRel { "REL" };

    NumberBox pitchBox { "PITCH", -48, 48, 0 }, fineBox { "FINE", -100, 100, 0 }, linesBox { "LINES", 1, 512, 16 };
    PixButton tuneBtn { "TUNE TO C" }, syncBtn { "BEAT SYNC", true }, fitBtn { "STRETCH..." };
    // KEEP PITCH: BEAT SYNC stretches instead of repitching (CLASSIC / AKAIZER), SEMI moves the pitch alone
public:
    PixButton keepBtn { "KEEP PITCH", true }, keepModeBtn { "CLASSIC" };
    NumberBox semiBox { "SEMI", -24, 24, 0 };
    // ANTI-CLICK for this instrument alone: as the song, OFF, 1 MS, 2 MS (sample instruments and the DRUM LAB)
    PixButton antiClickBtn { "ANTI-CLICK: SONG" };
    void setAntiClick (int choice);   // (0 as the song, 1 OFF, 2 1 ms, 3 2 ms; tests too)
    bool hasAntiClick();
    void dressAntiClick();
    void setKeepPitch (int mode);   // 0 off, 1 CLASSIC, 2 AKAIZER
    void setMono (bool on);         // (item 28) MONO: a new note takes over from the instrument's others; POLY: they overlap (tests too)
    void setStretchSemis (int s);
private:
    PixButton amigaBtn { "AMIGA L/R", true };
    PixButton monoBtn { "POLY", true };   // (Production Workflow item 28) POLY / MONO: one note at a time
    PixSlider pan { "PAN" };
    bool wideShort = false;   // (PW.6) the modulation dock is under the page
    UtilityStrip utility { proc };   // WIDTH, MONO BELOW, VOL (= the instrument's VOL)
public:
    UtilityStrip& utilityStrip() { return utility; }   // (tests)
private:

    // PHRASES: the page shows the instrument's phrases instead of its sound (PHRASES... / SOUND)
    PhraseView phrases { proc };
    bool showingPhrases = false;
    std::vector<juce::Component*> soundControls();
public:
    std::function<void (int block, int track)> onEditPhrase;   // EDIT IT IN THE PATTERN: the pattern on that block and track
    void showPhrases (bool on);
    std::function<void()> onPhrases;
    std::function<void (bool)> onNoteRelease;   // (PW.15) POLY / MONO's right-click: the song's NOTE RELEASE
    bool phrasesShown() const { return showingPhrases; }
    PhraseView& phraseView() { return phrases; }   // (tests)
private:
    PixButton playBtn { juce::String::charToString ((juce::juce_wchar) 1) + " HOLD TO PLAY" }, resetBtn { "RESET ALL" }, closeBtn { "CLOSE" },
              pluginBtn { "PLUG-IN / MIDI OUT..." };
    // switching the instrument on / off (and learning that as a track's AUTO A / B)
    PixButton onBtn { "ON", true }, learnA { "LEARN A (V)", true }, learnB { "LEARN B (J)", true };
    NumberBox trackBox { "TRACK", 1, 16, 1 };
    int learning = -1;                   // 0 = AUTO A, 1 = AUTO B: waiting for a click on ON
    void toggleOn();
    void armLearn (int knob);
public:
    // tests
    void clickOn() { toggleOn(); }
    void learn (int track, int knob) { trackBox.setValue (track + 1); armLearn (knob); }
    bool isLearning() const { return learning >= 0; }
private:

    juce::Rectangle<float> titleArea, envBox, filterBox, fenvBox, panBox, envGraph, fenvGraph;
public:
    FilterScope filterScope { proc };
private:
    std::map<int, int> heldKeys;
    bool playingHeld = false;

    template <typename Fn> void edit (Fn&& fn);
    Instrument& inst();

    // (Mac feedback MF-006 R2; POLAR) the page laid out and drawn as the owner's approved concept (docs/design/mac-tb6-feedback/
    // 02_POLAR_PARAMS_concept.png): modules with a header (title left, their keys right), large rotaries with the name and value
    // under them in the module's colour, ADSR graphs with curves, points and a soft fill, and - where the page has the height -
    // the filter's display across the top (as the concept's analyser band). The knobs are as large as the page allows (width and
    // height together, up to the concept's size); spare height goes to the graphs and the display, never left empty.
    //   [FILTER DISPLAY]                                     (the instrument's spectrum and the filter's curve; when there's room)
    //   FILTER (types; MODEL, SLOPE; CUT RES large, AMT KEY DRV MIX CHR) | FILTER ENVELOPE (graph; ATK DEC SUS REL)
    //   VOLUME (AMIGA L/R, STEEP; VOL large, PAN WIDTH MONO) | VOL ENVELOPE (graph; ATK DEC SUS REL) | PITCH AND TIME
    // The same controls doing the same things - ranges, defaults, units, undo and keys - only laid out and drawn anew; nothing
    // added (the concept's EQ, LFOs and MOD row stay on their own pages / out). Other skins: the page as before
    // (INTERFACE_ALIGNMENT_REGISTER.md)
    void layoutPolar (juce::Rectangle<int> middle);
    void paintPolar (juce::Graphics&);
    juce::Rectangle<float> tuneBoxP, scopeBox;   // (POLAR: PITCH AND TIME; the filter display band, empty when not shown)
    juce::Rectangle<float> typeLabelP, bottomBarP;   // (POLAR: FILTER's TYPE label; the plate behind the bottom keys)
    // (PW.6 corrections, R01) the knobs its instrument's bank moves, each with its place on the instrument's strip (ModInstShape)
    std::vector<std::pair<PixSlider*, int>> shapeKnobs()
    {
        return { { &cutoff, kShapeCutoff }, { &reso, kShapeReso }, { &envAmt, kShapeEnvAmt }, { &keyTrk, kShapeKeyTrack }, { &fDrive, kShapeDrive }, { &fMix, kShapeMix }, { &fChar, kShapeChar },
                 { &fAtk, kShapeFltA }, { &fDec, kShapeFltD }, { &fSus, kShapeFltS }, { &fRel, kShapeFltR }, { &atk, kShapeVolA }, { &dec, kShapeVolD }, { &sus, kShapeVolS }, { &rel, kShapeVolR } };
    }
public:
    bool polarLayout() const { return polarShown; }   // (tests)
    juce::Rectangle<float> moduleArea (int i) const   // (tests: 0 VOL ENVELOPE, 1 FILTER, 2 FILTER ENVELOPE, 3 PITCH AND TIME, 4 VOLUME, 5 the display)
    { const juce::Rectangle<float> m[] = { envBox, filterBox, fenvBox, tuneBoxP, panBox, scopeBox }; return m[juce::jlimit (0, 5, i)]; }
    juce::Rectangle<float> envelopeGraph (bool filter) const { return filter ? fenvGraph : envGraph; }
    std::vector<juce::Component*> polarControls();   // (tests: every control the POLAR page lays out)
    // (tests) the knobs' sizes in pixels: large (CUT, RES, VOL) and the rest; z: their size against the concept's (1). The page
    // stays beside the side panels (the owner's choice, 14 Dec 2026 22:41: the instruments in view); PANELS off gives it the width
    float dialLargePx = 0, dialPx = 0, polarZ = 1.0f, chromeScale = 1.0f;
private:
    bool polarShown = false;
};
} // namespace prv::ui
