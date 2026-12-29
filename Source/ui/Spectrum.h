// Paula's Revenge - spectrum strip under the pattern (and an instrument's own spectrum: PARAMS, its effect page)
#pragma once
struct Ui2Test;   // (the UI-2 acceptance tests: tools/gui_audit/ui2_test.cpp)

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "Widgets.h"
#include "SpectrumAnalyser.h"   // (MF-007: the shared analyser, source, ballistics and trace)

namespace prv::ui
{
class Spectrum : public juce::Component
{
    friend struct ::Ui2Test;
public:
    explicit Spectrum (PaulaProcessor& p);
    void tick() { tickAt (juce::Time::getMillisecondCounterHiRes()); }   // ~30x a second
    void tickAt (double nowMs);  // (MF-007) the same at a given time (tests: frames at a known rate, deterministic)
    void paint (juce::Graphics&) override;
    void feed (const float* samples, int n);   // used by tests
    // at instrument level (its PARAMS or plug-in page): just that instrument's sound (-1 = everything)
    void setInstrument (int ins);
    int  instrument() const { return onlyInstrument; }
    void mouseDown (const juce::MouseEvent&) override;
    std::function<void()> onColourMenu;        // right-click: the spectrum's colour
    // drawn over the bars (PARAMS: the filter's curve), in the area the bars fill
    std::function<void (juce::Graphics&, juce::Rectangle<float>)> overlay;
    static bool barsStyle();             // (UI-2, D3) MUTATOR / POLAR: bars with peaks (true, the default) or the line
    static void setBarsStyle (bool);
    bool isModernStyle() const;

    // (MF-007) the frequency axis drawn: 20 Hz .. 16 kHz in POLAR's instrument view (the continuous trace), 40 Hz .. 16 kHz in the
    // bars and the line (an overlay - the filter's curve - draws on the same axis)
    double axisLo() const;
    double axisHi() const;
    bool traceStyle() const;                                  // POLAR, an instrument's own view: the continuous trace
    // (tests, MF-007) the columns as shown: dB with the peak hold (shared ballistics), and as 0..1 of the display's height
    const SpectrumBallistics& ballistics() const { return ball; }
    std::vector<float> levels01() const;
    std::vector<float> peaks01() const;
    void silenceFrames (int frames, double sampleRate);       // frames of a silent player (1/30 s each), as tick() does
    static constexpr float kLowDb = -84.0f, kHighDb = -6.0f;  // the display's foot and top (dB after the tilt) - as the EQ page's
    juce::Rectangle<float> plotArea() const;                   // where the spectrum (and the overlay) are drawn

private:
    static constexpr int kBands = 104;   // (the bars and the line: 1/12 of an octave each, 40 Hz to 16 kHz)
    PaulaProcessor& proc;
    // (MF-007) the shared analyser, source and ballistics (SpectrumAnalyser.h) - the EQ page's: the main strip (the output, as it
    // comes) and an instrument's view (its tap) alike
    SpectrumAnalyser fine;
    SpectrumSource source;
    SpectrumBallistics ball;
    std::vector<float> dbCols;
    std::vector<float> incoming = std::vector<float> (8192, 0.0f);
    int onlyInstrument = -1;
    uint32_t seenSongLoads = 0;   // (MF-007: a song loaded - start again)
    double lastFrameMs = 0;
    int columns() const;
    void restart();
    void analyseNow();
    void paintModern (juce::Graphics&);
    void paintTraceView (juce::Graphics&);
};
// Left/right output level meter: two bars with "L" and "R" so the balance is obvious
class OutputMeter : public juce::Component
{
    friend struct ::Ui2Test;
public:
    explicit OutputMeter (PaulaProcessor& p) : proc (p) {}
    void tick();
    void mouseDown (const juce::MouseEvent&) override;
    std::function<void()> onColourMenu;        // right-click: the meters' colour
    struct Now { float l, r, holdL, holdR; }; Now now() const { return { l, r, holdL, holdR }; }   // (PW.10: the MASTER strip shows the same)
    bool stacked = false;                      // (POLAR Design A R2) L over R, compact, beside MASTER (same levels, same scale, same peak hold)
    void paint (juce::Graphics&) override;
private:
    PaulaProcessor& proc;
    float l = 0, r = 0, holdL = 0, holdR = 0;
    int holdCountL = 0, holdCountR = 0;
    int64_t meterClock = 0;   // (how far the shared meters were shown here)
};
} // namespace prv::ui
