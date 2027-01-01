// Paula's Revenge - BREAK LAB's page (PW.19; the approved design: docs/design/approved-polar-break-lab-2027-01-01). A break, start to finish: its waveform and slices, SLICE / GROOVE /
// LAYER / PATTERN beside it, and the pattern preview under it. What is done here is kept beside the sample (engine/BreakLab.h): the song changes only with KEEP SLICES, SAVE NEW, CHOP HERE,
// MAKE BLOCK, TO PHRASE, 4 VARIATIONS, or a groove laid on all the tracks - each says what it will do to what is there first. Every change is an undo step.
#pragma once

#include <JuceHeader.h>
#include "Widgets.h"
#include "../PluginProcessor.h"
#include "../engine/BreakLab.h"

namespace prv::ui
{
class BreakPage : public juce::Component
{
public:
    explicit BreakPage (PaulaProcessor&);
    ~BreakPage() override;
    std::function<void()> onClose, onChanged;
    std::function<void (const juce::String&)> onStatus;
    std::function<void (int phrase)> onOpenPhrase;   // (the PHRASES page, on it)

    void opened();
    void tick();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void visibilityChanged() override { if (! isVisible()) { stopSound(); dropBuild(); } }
    bool keyPressed (const juce::KeyPress&) override;

    // (the page's own, and for tests)
    enum Tab { Slice, GrooveTab, Layer, Pattern };
    int  instrument() const;
    const BreakLabState& state();                     // this instrument's, as it is now
    const std::vector<HitKind>& kinds();
    const Instrument& source();                       // its sample as it was before any BEAT SYNC stretch
    void setTab (int t);
    void pickSlice (int i);
    void pickStep (int line);
    void sliceAuto();
    int  addMarker (int samplePos);
    bool deleteMarker (int i);
    bool moveMarker (int i, int samplePos);
    void edit (const juce::String& what, bool merge, const std::function<void (BreakLabState&)>&);
    void edit (const juce::String& what, bool merge, const std::function<void (BreakLabState&, const Instrument&)>&);
    // what goes into the song. ask false: done at once, replacing what is on the track (tests; after the questions)
    bool keepSlices (bool ask = true);
    int  saveNew (bool ask = true);                   // the new instrument, -1 none (yet)
    bool chopHere (bool ask = true);
    int  makeBlock (bool ask = true);
    int  toPhrase (bool ask = true);
    int  variations (bool ask = true);
    void applyGroove();
    void applyTool();
    void writeBeat(); void mutate(); void rerollBar(); void copyBar(); void pasteBar();
    void playBreak(); void playSlice (int i); void playPattern(); void stopSound();
    enum class Hearing { None, Break, Slice, Pattern } hearing = Hearing::None;
    bool soundReady (Hearing, int slice, PaulaProcessor::PreviewAudio&);    // what would be heard, made ready, here and now (tests)
    bool working() const { return hear != nullptr || build != nullptr; }     // (PW.19 review, B) a big one is being made on a thread of its own: the window and the song go on
    double threadFrom = 1.5e6;                                               // ... from this much work on (samples made): about 50 ms
    int  selectedMarker = 0, step = 0, bar = 0, tab = Slice, zoom = 1;      // selectedMarker: the slice picked
    juce::Rectangle<float> waveRect() const { return wave; }
    juce::Rectangle<float> stepRect (int line) const;
    float markerX (int i);
    int  sliceAt (float x), markerAt (float x);
    juce::uint32 seed = 1;

    PixButton closeBtn { "CLOSE" }, againBtn { "START AGAIN" };
    PixButton playBreakBtn { "PLAY BREAK" }, cutBtn { "AUTO" }, detectBtn { "DETECT" }, barsBtn { "1" }, fitBtn { "FIT TO TEMPO" }, keepBtn { "KEEP PITCH" }, zoomOut { "-" }, zoomIn { "+" }, addBtn { "ADD" }, deleteBtn { "DELETE" };
    PixSlider sens { "SENS" }; NumberBox bpm { "BPM", 40, 300, 170 };
    PixButton previewBtn { "PREVIEW" }, stopBtn { "STOP" }, patBarsBtn { "2" }, styleBtn { "'94 ROLLERS" }, writeBtn { "WRITE BEAT" }, mutateBtn { "MUTATE" }, rerollBtn { "RE-ROLL BAR" }, copyBtn { "COPY BAR" }, pasteBtn { "PASTE BAR" };
    PixButton timingBtn { "EXACT" }, trackBtn { "1" }, chopBtn { "CHOP HERE" }, makeBtn { "MAKE BLOCK" }, phraseBtn { "TO PHRASE" }, variationsBtn { "4 VARIATIONS" };
    PixButton tabs[4] { PixButton { "SLICE" }, PixButton { "GROOVE" }, PixButton { "LAYER" }, PixButton { "PATTERN" } };
    PixButton prevBtn { juce::String::fromUTF8 ("\xe2\x97\x80") }, nextBtn { juce::String::fromUTF8 ("\xe2\x96\xb6") }, kindBtn { "KICK" }, reverseBtn { "REVERSE" }, lockBtn { "LOCK" }, hearBtn { juce::String::fromUTF8 ("\xe2\x96\xb6 SLICE") };
    static constexpr int kDials = 9; std::unique_ptr<PixSlider> dial[kDials];      // GAIN PITCH STRETCH / FILTER BITS ATTACK / DECAY GRAIN CYCLE CROSSFADE
    PixButton lengthBtn { "SOURCE" }, keepTimeBtn { "ON" }, toAllBtn { "TO ALL" }, resetBtn { "RESET SLICE" }, resetAllBtn { "RESET ALL" }, keepSlicesBtn { "KEEP SLICES" }, saveNewBtn { "SAVE NEW" };
    PixButton takeBtn { "GET GROOVE" }, grooveResetBtn { "RESET" }, grooveFromBtn { "THIS BREAK" }, targetBtn { "SELECTED TRACK" }, grooveTimeBtn { "ON" }, grooveVolBtn { "OFF" }, grooveApplyBtn { "APPLY TO PREVIEW" }, grooveSaveBtn { "SAVE GROOVE" }; PixSlider grooveAmount { "AMOUNT" };
    PixButton layerBtn { "OFF" }, layerKind[4] { PixButton { "ON" }, PixButton { "ON" }, PixButton { "OFF" }, PixButton { "OFF" } }, hearLayerBtn { juce::String::fromUTF8 ("\xe2\x96\xb6 SLICE + LAYER") }, layerSaveBtn { "SAVE NEW" }; PixSlider layerLevel { "LEVEL" };
    PixButton toolBtn[kLabTools] { PixButton { "" }, PixButton { "" }, PixButton { "" }, PixButton { "" }, PixButton { "" }, PixButton { "" }, PixButton { "" }, PixButton { "" }, PixButton { "" }, PixButton { "" }, PixButton { "" }, PixButton { "" } };
    PixSlider askAmount[2] { PixSlider { "AMOUNT" }, PixSlider { "REPEATS" } }, wild { "WILD" }; PixButton askChoice[2] { PixButton { "" }, PixButton { "" } }, applyBtn { "APPLY / EDIT ME" }, revertBtn { "REVERT" };
    std::vector<juce::Component*> controlsOf (int tab);
    void setDial (int k, float v); float dialValue (int k); juce::String dialText (int k, float v);

private:
    PaulaProcessor& proc;
    BreakLabState cur; std::vector<HitKind> curKinds; Instrument unstretched; bool stretched = false;
    int curIns = -1; uint64_t curSong = 0; const void* curLab = nullptr; std::vector<int> curSlices; size_t curLength = 0; const void* curData = nullptr; juce::String shownAs;
    std::array<Cell, 16> barClip {}; bool haveBar = false;
    juce::Rectangle<float> title, pSource, pPattern, pTools, wave, steps, info, graph, legend, hintArea, sourceHead, patternHead, toolsHead, zoomAt, about; float barW = 43;
    struct Word { juce::String text; juce::Rectangle<float> at; juce::Colour colour; float px; juce::Justification just { juce::Justification::centredLeft }; }; std::vector<Word> words; std::vector<juce::Rectangle<float>> tiles, rules;
    int dragMarker = -1, dragFrom = 0; bool dragMoved = false; double viewFrom = 0; std::vector<int> playedPoints; double playedRate = 44100; int lastPos = -2; bool renew = false; int renewIn = 0;
    void status (const juce::String& s) { if (onStatus) onStatus (s); }
    void changed (bool all = true);
    void refresh();                                   // the controls, from the state
    void take();                                      // the state, again if anything it rests on changed
    double viewSpan() const { return 1.0 / std::max (1, zoom); }
    void centreView();
    double xToSample (float x);
    const Instrument* layerIn();
    juce::Colour kindColour (HitKind) const;
    juce::String insName (int i) const;
    void choose (const juce::String& title, const juce::StringArray& names, int now, std::function<void (int)>);
    int  songNotes (int ins) const;
    BreakLabState carried (const BreakLabState&, const Instrument& made) const;   // what a saved break's own page starts with: its slices plain, the preview's notes
    // a sound or a new instrument made from copies of everything it needs: nothing here or in the song changes until it is finished, and nothing at all when it is stopped
    struct Hear; struct Build; std::unique_ptr<Hear> hear; std::unique_ptr<Build> build;
    std::unique_ptr<Hear> hearJob (Hearing, int slice); void startHear (Hearing, int slice); void takeHear(); void dropBuild(); int takeBuild(); double workFor (int slice);
    juce::String tooLongText(); juce::String lengthText (int slice, int length);   // empty: it can be reached
    struct Ask; using AskRef = std::shared_ptr<Ask>; AskRef asking (bool place, int more = 0, bool phrase = false); juce::String gone (const Ask&) const; bool still (int ins, uint64_t song) const;
    int  saveAs (bool quiet, std::function<void (int)> then = {}, AskRef = {});   // the new instrument, when it is made at once; -1: later, or not
    void commit (const Ask&);
    bool anyNotes (const BreakLabState&) const;
    juce::String stepText (int line); juce::String placedText;
    void questions (const juce::String& what, bool ask, AskRef, std::function<void (int ins)> then);   // processing that notes can't play, and slices the song plays already: asked first
    std::vector<std::pair<juce::String, LabGroove>> savedGrooves() const; void saveGroove();
    void paintWave (juce::Graphics&); void paintSteps (juce::Graphics&); void paintGroove (juce::Graphics&);
    int previewLength() const { return hearLength; } int hearLength = 0;
    int turned = 0, hearLines = 32;                   // (a preview made again while it is heard goes on where it was)
};
} // namespace prv::ui
