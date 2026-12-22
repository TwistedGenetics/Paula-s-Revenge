// Paula's Revenge - (Production Workflow PW08, D4; CP16 review s8) the BOUNCE dialog: what to bounce (the highlighted notes, one
// instrument, a group), the mode (A processed / B raw + its processing - new instruments, the notes unchanged; C replace in place), what
// will happen (the engine's own answers: the scope check, the one note's place, what moves its effects), the options, then the render -
// away from the playing sound, with progress and CANCEL - and the result into the song as one undo step.
#pragma once

#include <JuceHeader.h>
#include "Widgets.h"
#include "../engine/Bounce.h"

class PaulaProcessor;

namespace prv::ui
{
struct HeldPlugins;   // (RenderPlugins.h)
class BouncePanel : public juce::Component, private juce::Timer
{
public:
    explicit BouncePanel (PaulaProcessor&);
    ~BouncePanel() override;

    // open on the highlight; hasSelection false: the current block, every line and track. `instrument`: the one picked to start with
    void open (int block, int line0, int line1, int track0, int track1, bool hasSelection, int instrument);
    std::function<void()> onClose;
    std::function<bool (int fx)> onBounceHighlighted;   // the highlighted notes, as BOUNCE always did (0 dry .. 3 all FX)
    std::function<void()> onResample;                    // RESAMPLE: chopped a slice a beat
    std::function<void (const juce::String&)> onStatus;
    std::function<void (int slot)> onDone;               // a bounce applied (the new or replaced instrument)

    enum What { Highlighted = 0, OneInstrument = 1, Group = 2 };
    void setWhat (int);
    void setMode (int);           // 0 A, 1 B, 2 C
    void setFx (int);             // the highlighted notes: 0 dry, 1 instrument FX, 2 mixer FX, 3 all FX
    void setNormalise (int);      // 0 OFF, 1 -0.3 dB, 2 -1 dB
    void setRemap (int);          // C used elsewhere: 0 CLONE AND REMAP, 1 REPLACE EVERYWHERE (-1: not chosen - BOUNCE waits)
    void setInstrument (int);
    void setGroup (int);
    int what = OneInstrument, mode = 0, fx = 3, normalise = 0, remap = -1, instrument = 0, group = 0;   // (CP17 review s8: A and NORMALISE OFF by default)

    bool canBounce (juce::String* why = nullptr) const;
    void bounce();                // the BOUNCE key
    void cancel();                // CANCEL: stops a render (nothing made), else closes
    bool rendering() const;
    bool jobPending() const { return job != nullptr; }   // (tests: a render started and not yet taken in)
    double progress() const;
    // (CP17 review s6) hosted plug-ins: made, prepared and destroyed here on the message thread (as AU / VST3 expect), only played by the
    // render thread. heldPlugins: how many the last bounce held; ranOffMessageThread: its render really ran on its own thread (tests)
    int heldPlugins = 0;
    bool ranOffMessageThread = false;
    std::vector<juce::String> pluginsLeftOut;   // a plug-in that couldn't be made for the render (named in the status line)
    std::function<std::unique_ptr<Effect> (int, const FxSlot&, double)> testPluginFactory;   // (tests: stands in for the host's)
    double renderRate = 48000.0;
    std::atomic<bool> holdForTest { false };   // (tests only: the render waits at its start until released - CANCEL checked deterministically)
    // what the WHAT HAPPENS box says (tests read it): the words and whether each is a warning
    struct Line { juce::String text; int tone = 0; };   // 0 text, 1 muted, 2 warning, 3 good
    std::vector<Line> happens() const;
    juce::String applyLabel() const;    // the BOUNCE key's words (C: what it will do)

    PixButton whatBtn[3] { PixButton { "THE HIGHLIGHTED NOTES", true }, PixButton { "ONE INSTRUMENT", true }, PixButton { "A GROUP", true } };
    PixButton modeBtn[3] { PixButton { "A  PROCESSED - NEW INSTRUMENT", true }, PixButton { "B  RAW + ITS PROCESSING - NEW INSTRUMENT", true },
                           PixButton { "C  REPLACE IN PLACE", true } };
    PixButton fxBtn[4] { PixButton { "NO FX (DRY)", true }, PixButton { "INSTRUMENT FX", true }, PixButton { "MIXER FX", true }, PixButton { "ALL FX", true } };
    PixButton normBtn[3] { PixButton { "OFF", true }, PixButton { "-0.3 DB", true }, PixButton { "-1 DB", true } };
    PixButton cloneBtn { "CLONE AND REMAP: A NEW INSTRUMENT FOR THIS RANGE ONLY", true }, everywhereBtn { "REPLACE EVERYWHERE (THE PARTS LISTED CHANGE)", true };
    PixButton choiceBtn { "" }, bounceBtn { "BOUNCE" }, cancelBtn { "CANCEL" }, resampleBtn { "RESAMPLE: CHOPPED A SLICE A BEAT" };

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    PaulaProcessor& proc;
    BounceRange scope;
    bool hasSelection = false;
    struct Job;
    std::unique_ptr<Job> job;
    juce::Rectangle<float> titleArea, whatArea, modeArea, happensArea, optionsArea, footArea;
    juce::Rectangle<float> modeText[3];
    BounceRange renderRange() const;
    std::vector<int> instrumentsHere() const;
    std::vector<int> groupsHere() const;
    juce::String instrumentLabel (int) const;
    juce::String groupLabel (int) const;
    std::unique_ptr<HeldPlugins> held;
    void releaseHeld();
    juce::MemoryBlock startBytes;   // (CP17 review s7) the song as rendered
    bool scopeValid() const;
    void refresh();
    void timerCallback() override;
    void finish (bool ok, const std::string& error, std::unique_ptr<BounceResult> res);
};
} // namespace prv::ui
