// Paula's Revenge - sample (instrument waveform) editor
#pragma once

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "Widgets.h"
#include "../engine/TimeStretch.h"

namespace prv::ui
{
class SampleEditor : public juce::Component
{
public:
    explicit SampleEditor (PaulaProcessor&);
    ~SampleEditor() override;

    std::function<void()> onChanged;   // instrument data changed
    std::function<void()> onClose;
    std::function<void()> onLoadSample;   // (v0.79) LOAD...: another sample into this instrument (the sample browser)
    std::function<void()> onStems;     // TOOLS > SPLIT INTO STEMS...
    std::function<void()> onStopSong;   // Space while the song plays: stop it (and the preview)
    std::function<void (const juce::String&)> onStatus;

    void tick();                       // ~30 Hz: playhead
    void instrumentSelected();         // the current instrument changed
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseMove (const juce::MouseEvent&) override;
    bool keyStateChanged (bool) override;
    void focusLost (FocusChangeType) override;
    void visibilityChanged() override;

    // editing operations (also used by tests)
    enum class Op { Cut, Copy, Paste, Delete, Crop, Silence, Reverse, Normalise, FadeIn, FadeOut,
                    GainUp, GainDown, LoopToSel, ToMono };
    void apply (Op);
    bool copyToNewInstrument();       // (PW.9) the highlight, or all of it, as a new instrument
    void undo();
    void redo();
    void selectAll();
    void setSelection (int a, int b) { selA = a; selB = b; updateJamRange(); repaint(); }
    int selectionStart() const { return selA; }
    int selectionEnd() const { return selB; }
    void play (bool selectionOnly);
    void stop();

    // rate, resampling and time stretch (also used by tests)
    void setRate (double hz);
    void resampleTo (double hz, bool raw);
    std::vector<std::vector<float>> stretchedRegion (const StretchSettings&) const;   // selection or whole sample
    void applyStretch (const StretchSettings&);
    void previewStretch (const StretchSettings&);
    void showStretch (bool show);
    void openFit (int lines);                 // STRETCH TO FIT (PARAMS): the stretch, START to END to that many lines
    bool isStretchOpen() const { return stretchOpen; }
    int stretchLines() const { return stLines.getValue(); }

    // loop points (also used by tests); end is exclusive
    void setLoop (int start, int end, bool on);
    // START / END: the part that plays (not destructive; end exclusive; 0, length = all of it)
    void setPlayRange (int start, int end);
    // TOOLS... (also used by tests): value = dB / ms / semitones where the tool needs one
    enum class Tool { Gain, RemoveDc, TrimSilence, InsertSilence, CrossfadeLoop, Pitch, SwapSides, RangeFromSelection, RangeReset };
    void applyTool (Tool, double value = 0);
    void showTools();
    void saveSample();                          // SAVE...: the instrument as a WAV, where you choose
    bool saveSampleTo (const juce::File&, juce::String& error);
    void setPingPong (bool on);

    // slicing (also used by tests)
    void showSlicer (bool show);
    bool isSlicerOpen() const { return slicerOpen; }
    void autoSlice (float sensitivity);       // 0..1
    void evenSlice (int count);
    void addSliceAt (int pos);
    void removeSlice (int index);
    void clearSlices();
    void setSliceKeys (bool on);
    void selectSlice (int index, bool play);
    int  sliceAt (int pos) const;             // slice containing pos (-1 if none)

    // play the edited sample from the keyboard (also used by tests)
    void keyNoteOn (int note);
    void keyNoteOff (int note);
    void setSelKeys (bool on);
    void updateJamRange();
    // (v0.96) with no slices, the 16 parts Sxx plays (S00..S0F) are drawn faintly over the wave
    bool showSxx = true;
    // (v0.97) SXX PARTS: 16, 32, 48 or 64 (one undo step); the menu (SXX: n PARTS in the slicer, a click on an Sxx tag,
    // or the waveform's right-click menu)
    void setSxxParts (int parts);
    void showSxxMenu();
    // (v0.98) PLAY THRU on / off: slices and Sxx parts play on to END (one undo step)
    void setPlayThru (bool on);
    void setSxxSnap (bool on);   // (v1.01) Sxx parts start on the nearest hit
    juce::String sxxCacheKey; std::vector<int> sxxCache;   // (the snapped part points, for drawing)
    int  sxxTagAt (juce::Point<float>) const;   // the Sxx tag under the mouse (-1: none)

    std::unique_ptr<class InstrumentDials> dials;   // (PW.7, POLAR) the instrument's level, filter and amplitude beside its waveform
    bool polar() const;
    void layoutPolar();
private:
    PaulaProcessor& proc;
    int instrIndex = -1;

    double viewStart = 0, viewLen = 1;
    WheelSteps zoomWheel;
    int selA = 0, selB = 0;           // selB > selA means a selection
    int cursor = 0;
    int dragAnchor = 0;
    bool dragging = false;
    bool drawMode = false;
    bool previewing = false;
    int lastDrawSample = -1, lastDrawValue = 0, drawLane = 0;
    int dragOverview = 0;
    bool pendingInside = false;       // clicked inside the selection, not dragged yet
    int  downSample = 0;
    std::map<int, int> heldKeys;      // key code -> note
    int  lastNote = 0;
    bool stretchOpen = false;
    bool slicerOpen = false;
    int  dragLoopMarker = 0;          // 1 = loop start, 2 = loop end
    int  dragPlayMarker = 0;          // 1 = START, 2 = END
    int  dragSlice = -1;              // slice marker being dragged
    int  selectedSlice = -1;
    bool auditioningLoop = false;

    struct Clip { std::vector<int16_t> left, right; bool empty() const { return left.empty(); } };
    static Clip clipboard;

    PixButton playBtn { "PLAY" }, playSelBtn { juce::String::charToString ((juce::juce_wchar) 1) + " SEL" }, loopBtn { "REPEAT", true }, stopBtn { "STOP" },
              zoomInBtn { "ZOOM +" }, zoomOutBtn { "ZOOM -" }, showAllBtn { "FIT ALL" }, zoomSelBtn { "FIT SEL" },
              selAllBtn { "SEL ALL" }, drawBtn { "DRAW", true },
              cutBtn { "CUT" }, copyBtn { "COPY" }, pasteBtn { "PASTE" }, deleteBtn { "DELETE" }, cropBtn { "CROP" },
              silenceBtn { "SILENCE" }, reverseBtn { "REVERSE" }, normBtn { "MAX VOL" },
              fadeInBtn { "FADE IN" }, fadeOutBtn { "FADE OUT" },
              gainDownBtn { "VOL -" }, gainUpBtn { "VOL +" }, loopSelBtn { "SET LOOP" }, monoBtn { "TO MONO" },
              undoBtn { "UNDO" }, redoBtn { "REDO" }, closeBtn { "CLOSE" },
              selKeysBtn { "SEL KEYS", true }, stretchBtn { "STRETCH" },
              presetBtn { "PRESET" }, rawBtn { "RAW", true }, resampleBtn { "RESAMPLE" },
              loopOnBtn { "LOOP", true }, pingBtn { "PING-PONG", true }, sliceBtn { "SLICE" },
              toolsBtn { "TOOLS..." }, saveBtn { "SAVE..." }, loadBtn { "LOAD..." };
    std::unique_ptr<juce::FileChooser> chooser;
    NumberBox rateBox { "RATE", 500, 96000, 16574 }, toBox { "TO", 500, 96000, 11025 };
    NumberBox loopStartBox { "LOOP", 0, 1, 0 }, loopEndBox { "TO", 0, 1, 0 };   // (the loop: START / END are the play range)

    // slicer panel (replaces the button rows while open)
    PixButton slAuto { "AUTO" }, slEven { "EVEN" }, slAdd { "ADD AT CURSOR" }, slRemove { "REMOVE" }, slClear { "CLEAR ALL" },
              slKeys { "SLICE TO KEYS", true }, slPlay { "PLAY SLICE" }, slSxx { "SXX: 16 PARTS" }, slThru { "PLAY THRU", true }, slDone { "DONE" };
    NumberBox slSens { "SENS", 1, 100, 50 }, slCount { "COUNT", 2, 64, 8 };
    std::vector<juce::Component*> slicerControls();
    juce::Rectangle<float> slicerInfoArea, slicerHelpArea;
    juce::Rectangle<float> loopHandle (int which) const;   // 1 start, 2 end (top of the waveform)
    juce::Rectangle<float> playHandle (int which) const;   // START / END: at the middle of the waveform
    float tagHeight (float wanted) const;   // (Beta 2: tags fitted to a short wave under MUTATOR / POLAR)
    void askValue (const juce::String& title, const juce::String& prompt, double def, std::function<void (double)> then);
    juce::Rectangle<float> sliceHandle (int index) const;  // numbered tab at the bottom
    void syncLoopControls();
    template <typename Fn> void editInPlace (const juce::String& what, bool merge, Fn&& fn);

    // time-stretch panel (replaces the button rows while open)
    PixButton stClassic { "CLASSIC", true }, stRevised { "REVISED", true }, stHard { "HARD", true }, stAkaizer { "AKAIZER", true }, stFit { "FIT TO LINES" },
              stFreqLink { "FREQ LINKED", true }, stQuirk { "STEREO QUIRK", true }, stBpmSet { "SET TIME" },
              stPreview { "PREVIEW" }, stApply { "APPLY" }, stCancel { "CANCEL" };
    NumberBox stTime { "TIME %", 25, 2000, 100 }, stCycle { "CYCLE", 20, 2000, 1000 }, stLines { "LINES", 1, 256, 16 },
              stSemi { "SEMI", -36, 36, 0 }, stCents { "CENTS", -99, 99, 0 },
              stFreq { "FREQ", 20, 2050, 51 }, stBpmFrom { "LOOP BPM", 20, 400, 136 }, stBpmTo { "TO BPM", 20, 400, 170 };
    void syncAkaizerControls();
    StretchSettings stretchSettings() const;
    std::vector<juce::Component*> mainControls();
    std::vector<juce::Component*> stretchControls();
    juce::Rectangle<float> stretchInfoArea, stretchInfo2Area;

    juce::Rectangle<float> headerArea, waveArea, overviewArea, waveBox, keysBox, footArea;

    const Instrument& inst() const;
    int length() const;
    bool hasSel() const { return selB > selA; }
    void clampView();
    void zoom (double factor, double aroundSample);
    double xToSample (float x) const;
    float sampleToX (double s) const;
    void commit (Instrument&& edited, const juce::String& what);
    void pushUndo();
    void drawAt (const juce::MouseEvent&);
    void paintLane (juce::Graphics&, juce::Rectangle<float> lane, const std::vector<int16_t>& data, juce::Colour col);
    juce::String fmt (int samples) const;
};
} // namespace prv::ui
