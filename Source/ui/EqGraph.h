// Paula's Revenge - the channel EQ's graph: points you grab and move, double-click to add one,
// right-click for its type / RESET GAIN / REMOVE, and the channel's live spectrum behind the curve
#pragma once

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "Widgets.h"
#include "SpectrumAnalyser.h"   // (Mac feedback MF-005)

namespace prv::ui
{
class EqGraph : public juce::Component
{
public:
    explicit EqGraph (PaulaProcessor&);
    ~EqGraph() override;

    int  track = 0;                 // the channel it edits (0-15 a track, then the groups, the returns, the master - kEqChannelGroup0 ...)
    int  instrument = -1;           // ... or, when 0 or more, this instrument's own EQ
    int  selected = -1;             // the selected point (-1 = none)
    bool showSpectrum = true;
    std::function<void()> onChanged;                        // the EQ changed (controls follow)
    std::function<void (const juce::String&)> onStatus;

    void setTrack (int t);
    void setInstrument (int ins);   // edit an instrument's own EQ (its spectrum is the instrument alone)
    void tick() { tickAt (juce::Time::getMillisecondCounterHiRes()); }   // ~30 a second: the spectrum
    void tickAt (double nowMs);     // (MF-007) the same at a given time (tests: frames at a known rate, deterministic)
    void selectFirst();             // the first point (or none)

    // the points (also used by tests)
    int  addPointAt (juce::Point<float> where);             // as a double-click there; -1 when full
    void movePoint (int band, float hz, float db, bool merge);
    void setQ (int band, float q, bool merge);
    void setType (int band, EqType);
    void resetGain (int band);
    void removePoint (int band);
    void setOn (int band, bool on);
    juce::Point<float> pointPos (int band) const;           // where a point is drawn
    int  hitPoint (juce::Point<float>) const;               // the point there (-1 = none)
    float xToHz (float x) const;
    float yToDb (float y) const;
    float hzToX (double hz) const;
    float dbToY (double db) const;
    bool isDragging() const { return dragBand >= 0; }
    const std::vector<float>& spectrumColumns() const { return cols; }   // (tests)
    void feedSpectrum (const float* samples, int n);        // tests: as if the channel played this

    // the spectrum's colour: one of 8 (remembered); right-click the graph (or SPECTRUM) to pick
    static constexpr int kSpectrumColours = 8;
    static juce::String spectrumColourName (int i);
    static juce::Colour spectrumColourFor (int i, bool darkSkin);
    static int  spectrumColour();
    void setSpectrumColour (int i);
    void showColourMenu();

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void visibilityChanged() override;

    juce::String owner() const;     // (CP15 review) "TRACK 3", "GROUP 1: DRUMS", "SEND A RETURN", "MASTER"
    static juce::String hzText (float hz);
    static juce::String dbText (float db);
    juce::String pointText (int band) const;    // "1.20 KHZ  +3.5 DB  Q 1.00"
    // (Production Workflow item 14, PF-036, POLAR) the frequency under the mouse: Hz, the nearest note and how many cents off it, the EQ
    // curve's gain there and - kept apart - the spectrum's level there (1/6 octave, without the display's tilt)
    static juce::String noteOfHz (double hz, int& cents);   // "A4" (A4 = 440 Hz; scientific octave numbers), cents -50..+49
    juce::String hoverText (float x) const;                 // "1.20 KHZ  D6 +12 CENTS   EQ +3.5 DB   SPECTRUM -30 DB"
    juce::Point<float> hoverPoint() const { return hoverPos; }   // (tests; x < 0: none)
    juce::Rectangle<float> hoverBox() const { return lastHoverBox; } // (tests: where the readout was last drawn)

private:
    PaulaProcessor& proc;
    juce::Rectangle<float> plot;    // inside the frame
    int dragBand = -1, hover = -1;
    juce::Point<float> hoverPos { -1.0f, -1.0f };   // (item 14) where the mouse is over the plot, away from a point
    mutable juce::Rectangle<float> lastHoverBox;
    bool dragMoved = false;
    float wheelAccum = 0;
    // (MF-007) the shared ballistics (SpectrumAnalyser.h): the columns - dB per pixel column - and the peak hold, as every display
    SpectrumBallistics ball;
    std::vector<float>& cols = ball.cols;
    std::vector<float>& peaks = ball.peaks;
    std::vector<int>&   holds = ball.holds;
    std::vector<float> db;
    // (MF-007) what it analyses: the source's samples since it was chosen, moving on into silence when the taps stop
    SpectrumSource source;
    double lastFrameMs = 0;
    bool wasHidden = true;
    uint32_t seenSongLoads = 0;   // (MF-007: a song loaded - start again)
    void restartSpectrum();   // (the source chosen or the page shown again: the history and the columns start again)
    // (Mac feedback MF-005; POLAR) the high-resolution analyser and its continuous trace; other skins: as before
    SpectrumAnalyser fine;
    std::vector<float> fineDb;
    bool fineShown() const;
public:
    SpectrumAnalyser& analyser() { return fine; }   // (tests, measurements)
    const SpectrumBallistics& ballistics() const { return ball; }   // (tests: MF-007)
    static constexpr float kSpectrumFloorDb = -84.0f;               // (tests: MF-007 - the spectrum's floor, kSpecLow)
    void silenceFrames (int frames, double sampleRate);            // (tests: frames of a silent player, 1/30 s each, as tick() does)
    int  forcedOrder = 0;                          // (tests, measurements: 12..14 - that FFT size whatever the rate; 0: chosen by rate)
    bool fineAnalyser() const { return fineShown(); }   // (tests: POLAR's analyser in use)
private:
    AudioTap& tap();
    int  tapSource() const { return instrument >= 0 ? instrument : track; }
    void record (const juce::String& label, bool merge);
    ChannelEq& eq();
    const ChannelEq& eq() const;
    juce::String label (int band, const juce::String& what) const;
    void edited();
    void analyse (const float* samples, int n);
public:
    void showPointMenu (int band);   // (right-click a point; tests too)
};
} // namespace prv::ui
