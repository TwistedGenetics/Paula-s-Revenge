// Paula's Revenge - SAMPLE: record audio (the input, or the app's own output) into the selected
// instrument. A meter, a trigger (MANUAL / THRESHOLD / WITH PLAYBACK), the take as a waveform,
// then KEEP (into the instrument, an undo step) or AGAIN.
#pragma once

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "Widgets.h"

struct Ui2Test;
namespace prv::ui
{
class SamplePage : public juce::Component
{
    friend struct ::Ui2Test;   // (tools/gui_audit)
public:
    explicit SamplePage (PaulaProcessor&);
    ~SamplePage() override;

    std::function<void()> onClose, onChanged, onAudioSettings, onEdit;   // onEdit: the sample editor, after KEEP
    std::function<void (const juce::String&)> onStatus;

    void opened();
    void tick();                       // ~30 a second: the meter, the clock, the take when it's done
    void paint (juce::Graphics&) override;
    void resized() override;
    bool pol() const;            // (PW.7) the approved POLAR page
    void layoutPolar();
    void paintPolar (juce::Graphics&);
    juce::Rectangle<float> polarBox[4], polarSub[2], scaleArea;
    bool keyPressed (const juce::KeyPress&) override;
    void mouseDown (const juce::MouseEvent&) override { grabKeyboardFocus(); }

    // actions (buttons; tests call them too)
    void record();                     // RECORD: arm / start (again: STOP)
    void stop();
    void askKeep();
    bool keep();                       // the take into the instrument
    void again();                      // throw the take away and record again
    void setSource (int s);            // PaulaProcessor::SourceInput / SourceResample / SourceRadio
    void setChannels (RecChannels c);
    void setTrigger (RecTrigger t);
    void setMonitor (bool on);
    void setAmigaRate (int index);     // 0 = none, 1-4 = 8363 / 16726 / 22050 / 28867
    void setThresholdDb (float db);
    void setGainDb (float db);
    void setModel (SamplerModel m);    // CLEAN (the default) / AMIGA / S950
    void setBits (int bits);           // 8 / 12
    void setRateIndex (int i);         // CLEAN: the AMIGA RATE on KEEP (0 = none); AMIGA / S950: the sampler's rate
    void setDriveDb (float db);        // INPUT DRIVE, 0..+24 dB (AMIGA / S950)
    SamplerModel model() const { return samplerModel; }
    VintageSettings vintageSettings() const;
    bool hasTake() const { return ! takeL.empty(); }
    double takeSeconds() const { return takeRate > 0 ? (double) takeL.size() / takeRate : 0.0; }
    juce::String clockText() const;
    juce::String stateText() const;

    static constexpr double kMaxSeconds = 300.0;   // 5 minutes
    static const int kAmigaRates[5];

private:
    PaulaProcessor& proc;
    PixButton closeBtn { "CLOSE" }, settingsBtn { "AUDIO/MIDI SETTINGS..." };
    PixButton inputBtn { "INPUT", true }, resampleBtn { "RESAMPLE", true }, radioBtn { "RADIO", true }, monitorBtn { "MONITOR", true };
    PixButton cleanBtn { "CLEAN", true }, amigaBtn { "AMIGA", true }, s950Btn { "S950", true }, bits8Btn { "8 BIT", true }, bits12Btn { "12 BIT", true };
    PixSlider driveSlider { "INPUT DRIVE" };
    PixButton stereoBtn { "STEREO", true }, monoBtn { "MONO", true }, leftBtn { "LEFT", true }, rightBtn { "RIGHT", true };
    PixButton manualBtn { "MANUAL", true }, thresholdBtn { "THRESHOLD", true }, playbackBtn { "WITH PLAYBACK", true };
    PixButton recordBtn { "RECORD", true }, stopBtn { "STOP" };
    PixButton keepBtn { "KEEP" }, againBtn { "AGAIN" }, trimBtn { "TRIM SILENCE", true }, normBtn { "NORMALISE", true };
    std::vector<std::unique_ptr<PixButton>> rateBtns;
    PixSlider gainSlider { "INPUT GAIN" }, threshSlider { "THRESHOLD" };

    juce::Rectangle<int> titleArea, sourceLabel, samplerLabel, channelsLabel, triggerLabel, rateLabel, meterArea, clockArea, waveArea, infoArea;
    float meterL = 0, meterR = 0, holdL = 0, holdR = 0;
    int holdCount = 0, clipCount = 0;
    std::vector<float> takeL, takeR, live;
    double takeRate = 0;
    bool takeHitLimit = false;
    RecChannels channels = RecChannels::Stereo;
    RecTrigger trigger = RecTrigger::Manual;
    int amigaIndex = 0;                // CLEAN: AMIGA RATE on KEEP
    SamplerModel samplerModel = SamplerModel::Clean;
    int bits = 8, amigaRateIdx = 1, s950RateIdx = 3;
    float driveDb = 0.0f;
    void makeRateButtons();
    void applyVintage();
    float thresholdDb = -30.0f, gainDb = 0.0f;

    void refreshButtons();
    bool busy() const;
    void loadPrefs();
    void savePrefs();
    void status (const juce::String& m) { if (onStatus) onStatus (m); }
    void drawMeter (juce::Graphics&, juce::Rectangle<float>);
    void drawWave (juce::Graphics&, juce::Rectangle<float>);
};
} // namespace prv::ui
