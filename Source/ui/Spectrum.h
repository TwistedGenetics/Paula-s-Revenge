// Paula's Revenge - spectrum strip under the pattern
#pragma once
struct Ui2Test;   // (the UI-2 acceptance tests: tools/gui_audit/ui2_test.cpp)

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "Widgets.h"

namespace prv::ui
{
class Spectrum : public juce::Component
{
    friend struct ::Ui2Test;
public:
    explicit Spectrum (PaulaProcessor& p);
    void tick();                 // ~30x a second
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

private:
    static constexpr int kOrder = 12, kSize = 1 << kOrder, kBands = 104;   // (1/12 of an octave each, 40 Hz to 16 kHz)
    PaulaProcessor& proc;
    juce::dsp::FFT fft { kOrder };
    juce::dsp::WindowingFunction<float> window { (size_t) kSize, juce::dsp::WindowingFunction<float>::hann };
    std::vector<float> ring = std::vector<float> (kSize, 0.0f);
    int ringPos = 0;
    std::vector<float> work = std::vector<float> (kSize * 2, 0.0f);
    float bands[kBands] {}, peaks[kBands] {};
    int peakHold[kBands] {};
    std::vector<float> incoming = std::vector<float> (8192, 0.0f);
    int onlyInstrument = -1;
    uint32_t lastTapCount = 0;
    void analyse();
    void paintModern (juce::Graphics&);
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
    bool stacked = false;                      // (POLAR Design A R2) L over R, compact, beside MASTER (same levels, same scale, same peak hold)
    void paint (juce::Graphics&) override;
private:
    PaulaProcessor& proc;
    float l = 0, r = 0, holdL = 0, holdR = 0;
    int holdCountL = 0, holdCountR = 0;
};
} // namespace prv::ui
