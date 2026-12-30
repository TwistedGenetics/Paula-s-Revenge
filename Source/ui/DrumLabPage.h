// Paula's Revenge - TWISTED DRUM LAB's page (item 34): the POLAR design the owner approved on 28 December 2026
// (docs/design/production-workflow/PW10_drum_lab/poc/Twisted_Drum_Lab_POLAR_POC.html), on a real kit. It edits the instrument's kit in the song; it keeps nothing of its own
#pragma once
#include "../PluginProcessor.h"
#include "../engine/DrumLabOps.h"
#include "../project/StorageLocations.h"
#include "ChoiceBox.h"
#include "Widgets.h"
#include <functional>
#include <memory>

struct Ui2Test;   // (tools/gui_audit/ui2_test.cpp)
namespace prv::ui
{
class DrumLabPage : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    explicit DrumLabPage (PaulaProcessor&); ~DrumLabPage() override;
    void refresh();                                      // the instrument picked in the editor's state
    void tick();                                         // a few times a second: what plays
    bool isLab() const { return drumLabAt (proc.song, proc.editorState.instrument); }
    std::function<void()> onChanged, onClose, onModulation; bool modulationOpen = false;   // (the instrument's modulation dock under the page)
    std::function<void (const juce::String&)> onStatus;
    std::function<void (int lane)> onBrowse;             // the app's sample browser, for that lane
    std::function<void (int target, int param)> onAutomate; std::function<std::vector<MenuItem> (int target, int param)> automationItems;   // (as the built-in instruments' page)
    std::function<void (int pattern, juce::Point<int> screen, bool dropped)> onDragPattern;   // the pattern's key dragged out over the app
    std::function<void (int pattern)> onInsertAtCursor;
    std::function<void (const DrumExportAsk&)> onExport; // the plan shown there, agreed to: written
    std::function<void (int slot)> onBounced;            // into that instrument
    // AS AUDIO: 0 into the first free instrument, 1 a WAV, 2 a WAV a lane, 3 a WAV of the soloed lanes. to: the file (a stem's name goes after its own). False: not started (said)
    bool startAudio (int what, const juce::File& to = {});
    bool rendering() const { return job != nullptr; }
    int stemsWritten = 0;                                // (the last one's; tests)
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int x, int y) override;
    // a sample into a lane (the browser, Finder): one undo step; the lane's own settings stay when it had a sound and `keep`
    bool putSample (int lane, const Instrument& made, const juce::File& from, bool keep);
    bool loadFile (int lane, const juce::File&);
    bool copyFrom (int lane, int instrument);            // an instrument of the song's: a copy
    int  laneNow() const { return lane; }
    int  patternNow() const { return pat; }
    void showTab (int t) { tab = juce::jlimit (0, 2, t); refresh(); }
    void pickEffect (int k) { fxSlot = juce::jlimit (0, kInstInserts - 1, k); refresh(); }
    void showAll (bool on) { all16 = on; refresh(); }
    void pickStep (int l, int s) { lane = selLane = l; selStep = s; refresh(); }
    void showExport (DrumExport h) { ask.how = h; ask.allowClose = false; exportAudio = false; refresh(); }
    void pick (int newLane) { lane = juce::jlimit (0, kDrumLanes - 1, newLane); refresh(); }
    void showPattern (int p);                            // edits it; while the lab plays, asks for it too
    // one change to the kit: an undo step (merged with the last of the same name), under the audio lock
    void edit (const juce::String& what, bool merge, std::function<void (DrumKit&)> fn, bool effects = false);
    void editWhole (const juce::String& what, std::function<void (DrumKit&)> fn);   // the same for a change with samples in it: made on a copy, the kits changed over under the lock (no sample copied or freed there)
    DrumKit* kit() const { return isLab() ? proc.song.instruments[(size_t) proc.editorState.instrument].kit.get() : nullptr; }
    class DrumLabSynth* synth() const;
    void hear (int l, int velocity = 110, int pitch = 0);
    void sayStraight();
    bool straightNow = false;   // (a tried drum goes straight out, past the track's effects)
    void play(); void stop();

    struct Render; std::unique_ptr<Render> job;
    struct Body; std::unique_ptr<Body> body; juce::Viewport view;
private:
    friend struct Body; friend struct ::Ui2Test;
    PaulaProcessor& proc;
    int lane = 0, pat = 0, page = 0, tab = 0, fxSlot = 0, selLane = -1, selStep = -1, dropLane = -1; bool all16 = false, follow = true, exportAudio = false, tails = true, playing = false; int audioWhat = 0;
    DrumExportAsk ask; DrumPattern clip; bool haveClip = false; std::vector<DrumStep> barClip;   // (the bar's own clipboard, beside the pattern's; empty: nothing copied)
    int heldNote = -1;
    std::unique_ptr<juce::FileChooser> chooser; std::vector<std::unique_ptr<PixButton>> tops; int idle = 0, wasStep = -2, wasCur = -2, wasQueued = -2;
    juce::File place (storage::Place, const juce::File& usual);
    void askAudio(); void finishAudio();
    void lengthen (int bars, bool repeat);               // the pattern shown: repeated to fill the new length, or with empty bars
    void copyBar(); void pasteBar(); void clearBar();    // the bar picked, all 16 lanes
    void kitMenu(); void patternMenu(); void commandMenu(); void say (const juce::String& m) { if (onStatus) onStatus (m); }
};
}
