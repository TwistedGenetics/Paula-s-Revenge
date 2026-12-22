// Paula's Revenge - (CP17 review s9; item 8, D9) RENDER WAV's THE HIGHLIGHTED RANGE: the highlighted lines of the highlighted tracks as
// files - a WAV per track, the groups they go into, the returns and the master - all from the range's first line, lined up (the plug-ins'
// delay trimmed alike) and one length, at the rate and bit depth chosen, into a new folder (never over anything), with a guide to which
// files make the mix. Rendered on its own thread with progress and CANCEL (hosted plug-ins made and released on the message thread).
// The song, its sequencer and its instruments are never changed.
#pragma once

#include <JuceHeader.h>
#include "Widgets.h"
#include "../engine/Bounce.h"

class PaulaProcessor;

namespace prv::ui
{
struct HeldPlugins;
class RangeExportPanel : public juce::Component, private juce::Timer
{
public:
    explicit RangeExportPanel (PaulaProcessor&);
    ~RangeExportPanel() override;

    void open (int block, int line0, int line1, int track0, int track1, const juce::File& baseName);
    std::function<void()> onClose;
    std::function<void (const juce::String&)> onStatus;
    std::function<void (std::function<void (juce::File)>)> onChooseWhere;   // asks for a name (the folder is made beside it); empty in tests

    void setRate (int);     // 0 the session's, 1 44100, 2 48000, 3 96000
    void setBits (int);     // 0 16, 1 24, 2 32 (float)
    void setBase (const juce::File&);
    int rate = 0, bits = 1;
    juce::File base;
    struct Row { juce::String file, note; int tone = 0; };   // (tone 2: also inside a group's file - import one or the other)
    std::vector<Row> rows() const;           // what will be written, and what each holds
    juce::StringArray filesToWrite() const;   // the names alone (tests read it)
    juce::File folder() const;                // the new folder it will make
    double sampleRate() const;
    void exportNow();       // EXPORT
    bool exportAnyway();    // (CP18 review s7) EXPORT ANYWAY - INCOMPLETE: after a needed plug-in couldn't be loaded, the user's explicit choice
    juce::StringArray missing;   // the plug-ins the last start couldn't load (shown; tests read it)
    juce::String lastReport;     // the last completion report (tests)
    void cancel();          // CANCEL: stops a render (nothing written), else closes
    bool rendering() const;
    bool jobPending() const { return job != nullptr; }
    double progress() const;
    std::shared_ptr<std::atomic<bool>> holdForTest = std::make_shared<std::atomic<bool>> (false);
    std::function<std::unique_ptr<Effect> (int, const FxSlot&, double)> testPluginFactory;
    juce::File lastFolder;  // where the last export went (tests)

    PixButton rateBtn[4] { PixButton { "THE SESSION'S", true }, PixButton { "44100 HZ", true }, PixButton { "48000 HZ", true }, PixButton { "96000 HZ", true } };
    PixButton bitsBtn[3] { PixButton { "16-BIT", true }, PixButton { "24-BIT", true }, PixButton { "32-BIT FLOAT", true } };
    PixButton whereBtn { "CHOOSE WHERE..." }, exportBtn { "EXPORT" }, cancelBtn { "CANCEL" }, anywayBtn { "EXPORT ANYWAY - INCOMPLETE" };

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    PaulaProcessor& proc;
    BounceRange scope;
    struct Job;
    std::unique_ptr<Job> job;
    bool toldStuck = false;   // (CP19 review s2) "isn't responding" said for this export
    std::vector<Row> shownRows;
    juce::Rectangle<float> titleArea, filesArea, optionsArea, footArea;
    void refresh();
    bool startExport (bool anyway);
    void timerCallback() override;
};
} // namespace prv::ui
