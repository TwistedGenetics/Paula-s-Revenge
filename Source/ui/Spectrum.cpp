// Paula's Revenge - spectrum strip under the pattern
#include "Spectrum.h"
#include "MeterScale.h"
#include "MeterColours.h"
#include "Analyser.h"
#include "modern/ModernTheme.h"
#include "../Prefs.h"

namespace prv::ui
{
Spectrum::Spectrum (PaulaProcessor& p) : proc (p)
{
    setInterceptsMouseClicks (true, false);   // (right-click: its colour)
    setOpaque (true);
}

// (MF-007) the shared analyser (the EQ page's), its source and its ballistics. The main strip: the output, as it comes; an
// instrument's view: its tap - only what that instrument played since it was chosen (nothing of another instrument's sound), and
// when the player falls silent (its taps stop once nothing is heard, after every release, delay and reverb tail) the history moves
// on into silence, so the columns and the peak hold fall to the floor instead of holding the last frame
double Spectrum::axisLo() const { return traceStyle() ? 20.0 : 40.0; }
double Spectrum::axisHi() const
{
    const double rate = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
    return std::min (16000.0, rate * 0.45);
}
bool Spectrum::traceStyle() const { return onlyInstrument >= 0 && modern::appliesTo (*this) && modern::live().polar(); }
int Spectrum::columns() const { return traceStyle() ? std::max (16, (int) plotArea().getWidth()) : kBands; }

void Spectrum::restart()
{
    source.restart (onlyInstrument >= 0 ? proc.player.insTap.count() : 0);
    seenSongLoads = proc.songLoads.load();
    ball.clear (kLowDb);
    fine.reset();
    lastFrameMs = 0;
}

void Spectrum::analyseNow()
{
    const double rate = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
    const int n = columns();
    if ((int) ball.cols.size() != n) ball.resize (n, kLowDb);
    fine.setOrder (SpectrumAnalyser::orderFor (rate));
    if (fine.analyse (source.data(), source.size(), rate, n, dbCols, axisLo(), axisHi()))
        ball.step (dbCols.data(), kLowDb);
}

void Spectrum::feed (const float* samples, int n)
{
    source.push (samples, n);
    analyseNow();
}

void Spectrum::silenceFrames (int frames, double sampleRate)
{
    for (int i = 0; i < frames; ++i) { source.silenceFor (1.0 / 30.0, sampleRate); analyseNow(); }
    repaint();
}

std::vector<float> Spectrum::peaks01() const
{
    std::vector<float> v (ball.peaks.size());
    for (size_t i = 0; i < v.size(); ++i) v[i] = juce::jlimit (0.0f, 1.0f, (ball.peaks[i] - kLowDb) / (kHighDb - kLowDb));
    return v;
}

std::vector<float> Spectrum::levels01() const
{
    std::vector<float> v (ball.cols.size());
    for (size_t i = 0; i < v.size(); ++i) v[i] = juce::jlimit (0.0f, 1.0f, (ball.cols[i] - kLowDb) / (kHighDb - kLowDb));
    return v;
}

void Spectrum::setInstrument (int ins)
{
    if (ins == onlyInstrument) return;
    auto& tap = proc.player.insTap;
    if (onlyInstrument >= 0 && tap.source.load() == onlyInstrument) tap.source.store (-1);
    onlyInstrument = ins;
    if (ins >= 0) tap.source.store (ins);
    restart();
    repaint();
}

void Spectrum::tickAt (double now)
{
    const int got = proc.readScope (incoming.data(), (int) incoming.size());   // (always drained)
    // a song loaded: nothing of the old one shown - start again empty (its output, an instrument's sound)
    if (proc.songLoads.load() != seenSongLoads) { restart(); lastFrameMs = now; repaint(); return; }
    // (not ticked for a while - hidden, another page: start again rather than show what came while it wasn't looking)
    const bool resumed = lastFrameMs > 0 && now - lastFrameMs > 500.0;
    const double dt = lastFrameMs > 0 ? (now - lastFrameMs) / 1000.0 : 1.0 / 30.0;
    lastFrameMs = now;
    const double rate = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
    bool fresh = false;
    if (onlyInstrument >= 0)
    {
        auto& tap = proc.player.insTap;
        // the tap taken over by another display, or shown again: start again (nothing of that shown here)
        if (tap.source.load() != onlyInstrument || resumed) { tap.source.store (onlyInstrument); restart(); lastFrameMs = now; repaint(); return; }
        fresh = source.fromTap (tap);
    }
    else
    {
        if (resumed) { restart(); lastFrameMs = now; }
        source.push (incoming.data(), got);
        fresh = got > 0;
    }
    if (! fresh) source.silenceFor (dt, rate);
    if (source.allSilent() && ball.atFloor (kLowDb) && (int) ball.cols.size() == columns()) return;   // (silent, at the floor: nothing to do)
    analyseNow();
    repaint();
}

// (UI-2, D3) MUTATOR / POLAR: illuminated bars with peak caps unless LINE was picked (prefs "spectrumBars")
bool Spectrum::barsStyle()
{
    return prv::prefs().getBoolValue ("spectrumBars", true);
}
bool Spectrum::isModernStyle() const { return modern::appliesTo (*this); }
void Spectrum::setBarsStyle (bool on) { prv::prefs().setValue ("spectrumBars", on); prv::prefs().saveIfNeeded(); }

juce::Rectangle<float> Spectrum::plotArea() const
{
    const auto& t = modern::live();
    auto inner = getLocalBounds().toFloat().reduced (t.s (12), t.s (8));
    // (the trace view: the dB scale's numbers left of it and the frequencies under it, where the height has room for them)
    if (traceStyle() && inner.getHeight() >= t.s (90)) inner = inner.withTrimmedLeft (t.s (34)).withTrimmedBottom (t.s (18));
    return inner;
}

// (MF-007; POLAR) an instrument's own spectrum as the approved mockup and the EQ page: a frequency grid (octaves, 20 Hz .. 16 kHz)
// with the filter's dB scale, the shared continuous trace with its translucent fill and faint peak hold (the EQ page's painter), the
// filter's curve over it (the overlay: its own scale, drawn in silence too) and which instrument it is
void Spectrum::paintTraceView (juce::Graphics& g)
{
    const auto& t = modern::live();
    auto r = getLocalBounds().toFloat();
    modern::paint::well (g, r, t, true);
    const auto plot = plotArea();
    const bool labels = plot.getX() > r.getX() + t.s (20);
    const double lo = axisLo(), hi = axisHi();
    auto xOf = [&] (double hz) { return plot.getX() + plot.getWidth() * (float) (std::log (hz / lo) / std::log (hi / lo)); };
    // the filter's scale (as its curve: +12 at the top, -36 at the foot)
    auto yOfDb = [&] (float db) { return plot.getBottom() - (db + 36.0f) / 48.0f * plot.getHeight(); };
    const auto gridMinor = t.text.withAlpha (0.06f), gridMajor = t.text.withAlpha (0.12f);
    const std::pair<double, const char*> octaves[] = { { 31.5, "31" }, { 63.0, "63" }, { 125.0, "125" }, { 250.0, "250" }, { 500.0, "500" },
                                                       { 1000.0, "1K" }, { 2000.0, "2K" }, { 4000.0, "4K" }, { 8000.0, "8K" }, { 16000.0, "16K" } };
    for (auto& [hz, name] : octaves)
        if (hz > lo && hz <= hi) { g.setColour (hz == 1000.0 ? gridMajor : gridMinor); g.fillRect (xOf (hz), plot.getY(), 1.0f, plot.getHeight()); }
    for (float db : { 12.0f, 0.0f, -12.0f, -24.0f })
    { g.setColour (db == 0.0f ? gridMajor : gridMinor); g.fillRect (plot.getX(), yOfDb (db), plot.getWidth(), 1.0f); }
    if (labels)
    {
        const auto f = t.mono (11.5f);
        for (float db : { 12.0f, 0.0f, -12.0f, -24.0f, -36.0f })
            modern::paint::text (g, db > 0 ? "+" + juce::String ((int) db) : juce::String ((int) db),
                                 juce::Rectangle<float> (r.getX() + t.s (4), yOfDb (db) - t.s (8), plot.getX() - r.getX() - t.s (10), t.s (16)),
                                 f, t.muted, juce::Justification::centredRight);
        float lastRight = -1e9f;
        auto freqLabel = [&] (double hz, const juce::String& s)
        {
            const float w = juce::GlyphArrangement::getStringWidth (f, s) + t.s (6);
            const float x = juce::jlimit (plot.getX(), plot.getRight() - w, xOf (hz) - w * 0.5f);
            if (x < lastRight + t.s (4)) return;   // (no room beside the one before: left out)
            modern::paint::text (g, s, juce::Rectangle<float> (x, plot.getBottom() + t.s (2), w, t.s (16)), f, t.muted, juce::Justification::centred);
            lastRight = x + w;
        };
        freqLabel (lo, juce::String ((int) lo));
        for (auto& [hz, name] : octaves) if (hz > lo * 1.3 && hz <= hi) freqLabel (hz, name);
    }
    // the live spectrum (the shared painter: the EQ page's trace, fill and peak hold), behind the filter's curve
    paintSpectrumTrace (g, plot, ball.cols, ball.peaks, kLowDb, kHighDb, t.accent, true, Theme::px);
    if (overlay) overlay (g, plot);
    const juce::String txt = "INSTRUMENT " + juce::String::toHexString (onlyInstrument + 1).toUpperCase().paddedLeft ('0', 2) + " ONLY";
    const auto lf = t.label (16);
    auto box = juce::Rectangle<float> (juce::GlyphArrangement::getStringWidth (lf, txt) + t.s (14), t.s (22)).withPosition (plot.getX(), plot.getY() + t.s (4));   // (from the plot's edge: no stub of the curve beside it)
    g.setColour (t.screen.withAlpha (0.85f)); g.fillRoundedRectangle (box, t.s (3));
    modern::paint::text (g, txt, box, lf, t.text, juce::Justification::centred);
}

void Spectrum::paintModern (juce::Graphics& g)
{
    if (traceStyle()) { paintTraceView (g); return; }   // (MF-007; POLAR: an instrument's own view)
    const auto& t = modern::live();
    auto r = getLocalBounds().toFloat();
    modern::paint::well (g, r, t, true);
    auto inner = r.reduced (t.s (12), t.s (8));
    if (barsStyle())
    {
        // the 104 analysis bands gathered into as many bars as the strip holds at the approved bar width (the loudest of each)
        const auto lv = levels01(), pk01 = peaks01();
        const int nb = (int) lv.size();
        const int n = juce::jlimit (std::min (16, nb), std::max (1, nb), (int) ((inner.getWidth() + t.s (3)) / t.s (17)));
        float bv[kBands], pv[kBands];
        for (int i = 0; i < n && i < kBands; ++i)
        {
            const int a = i * nb / n, b = std::max (a + 1, (i + 1) * nb / n);
            bv[i] = pv[i] = 0;
            for (int k = a; k < b && k < nb; ++k) { bv[i] = std::max (bv[i], lv[(size_t) k]); pv[i] = std::max (pv[i], pk01[(size_t) k]); }
        }
        auto tk = t;
        if (prv::prefs().containsKey ("spectrumColour"))   // (a colour picked: the bars in it)
        {
            tk.specFrom = meters::spectrum (0, 2); tk.specTo = meters::spectrum (1, 2);
            if (meters::spectrumChoice() == meters::count() - 1) { tk.specFrom = t.trackColour[0]; tk.specTo = t.trackColour[7]; }
        }
        modern::paint::spectrum (g, inner, tk, bv, pv, n);
    }
    else
    {
        const std::vector<float> lv = levels01(), pk = peaks01();
        const bool picked = prv::prefs().containsKey ("spectrumColour");
        drawAnalyser (g, inner, lv, pk, [&] (float x01) { return picked ? meters::spectrum (juce::roundToInt (x01 * (kBands - 1)), kBands)
                                                                          : t.specFrom.interpolatedWith (t.specTo, x01); });
    }
    if (overlay) overlay (g, inner);
    if (onlyInstrument >= 0)
    {
        const juce::String txt = "INSTRUMENT " + juce::String::toHexString (onlyInstrument + 1).toUpperCase().paddedLeft ('0', 2) + " ONLY";
        const auto f = t.polar() ? t.label (17) : t.label (13);
        auto box = juce::Rectangle<float> (juce::GlyphArrangement::getStringWidth (f, txt) + t.s (16), t.s (24)).withPosition (inner.getX(), inner.getY());
        g.setColour (t.screen.withAlpha (0.85f)); g.fillRoundedRectangle (box, t.s (3));
        modern::paint::text (g, txt, box, f, t.text, juce::Justification::centred);
    }
}

void Spectrum::paint (juce::Graphics& g)
{
    if (modern::appliesTo (*this)) { paintModern (g); return; }
    const auto& sk = Theme::skin;
    const float px = Theme::px;
    auto r = getLocalBounds().toFloat();
    g.fillAll (sk.bg);

    auto inner = r.reduced (px * 2, px * 2);
    // a faint grid: 100 Hz, 1 kHz, 10 kHz stronger, the steps between them lighter; levels across
    {
        const double rate = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
        const double lo = 40.0, hi = std::min (16000.0, rate * 0.45);
        auto xOf = [&] (double hz) { return inner.getX() + inner.getWidth() * (float) (std::log (hz / lo) / std::log (hi / lo)); };
        for (double hz : { 50.0, 200.0, 500.0, 2000.0, 5000.0 })
        { g.setColour (sk.rule.withAlpha (0.35f)); g.fillRect (xOf (hz), inner.getY(), 1.0f, inner.getHeight()); }
        for (double hz : { 100.0, 1000.0, 10000.0 })
        { g.setColour (sk.rule.withAlpha (0.7f)); g.fillRect (xOf (hz), inner.getY(), 1.0f, inner.getHeight()); }
        for (int k = 1; k < 4; ++k)
        { g.setColour (sk.rule.withAlpha (0.25f)); g.fillRect (inner.getX(), inner.getY() + inner.getHeight() * (float) k / 4.0f, inner.getWidth(), 1.0f); }
        if (inner.getHeight() >= PixelFont::textHeight (px) * 4)
            for (auto [hz, t] : { std::pair<double, const char*> { 100.0, "100" }, { 1000.0, "1K" }, { 10000.0, "10K" } })
                PixelFont::draw (g, t, xOf (hz) + px * 2, inner.getBottom() - PixelFont::textHeight (px) - px, px, sk.dim);
    }
    // the analyser: a smooth line, the fill fading under it, the peak hold above (in the spectrum's colour, or RAINBOW)
    {
        const std::vector<float> lv = levels01(), pk = peaks01();
        drawAnalyser (g, inner, lv, pk, [] (float x01) { return meters::spectrum (juce::roundToInt (x01 * (kBands - 1)), kBands); });
    }
    g.setColour (sk.dim);
    g.fillRect (inner.getX(), inner.getBottom(), inner.getWidth(), 1.0f);
    if (overlay) overlay (g, inner);
    if (onlyInstrument >= 0)
    {
        const juce::String t = "INSTRUMENT " + juce::String::toHexString (onlyInstrument + 1).toUpperCase().paddedLeft ('0', 2) + " ONLY";
        auto box = juce::Rectangle<float> (PixelFont::textWidth (t, px) + px * 4, px * 10).withPosition (inner.getX(), inner.getY());
        g.setColour (sk.bg);
        g.fillRect (box);
        PixelFont::draw (g, t, box.getX() + px * 2, box.getY() + px * 1.5f, px, sk.text);
    }
    Theme::bevel (g, r, false, std::max (1.0f, px * 0.5f));
}

void OutputMeter::tick()
{
    // (PW.6, AUDIO-01) the same measurement as the mixer's MASTER strip: the output after the master, before MONITOR - every rendered chunk's
    // peak since the last look, when it is heard (it was the last chunk's alone, on another scale, falling at another speed)
    const auto hm = proc.heardMeters (meterClock);
    meterFall (hm.outL, l, holdL, holdCountL);
    meterFall (hm.outR, r, holdR, holdCountR);
    repaint();
}

void OutputMeter::paint (juce::Graphics& g)
{
    auto toFrac = [] (float v) { return meterDbToPos (juce::Decibels::gainToDecibels (v, -60.0f)); };
    if (modern::appliesTo (*this))
    {
        // (UI-2) L and R: segmented, the accent (or the colour picked for the meters), amber and red at the top, a peak hold
        const auto& t = modern::live();
        auto row = getLocalBounds().toFloat();
        const float half = (row.getWidth() - t.s (30)) / 2;
        const auto col = meters::vuChoice() == meters::count() - 1 ? t.accent : meters::vu (0);
        if (stacked)
        {
            const float rowH = row.getHeight() / 2;
            for (auto [v, hold, name] : { std::tuple<float, float, const char*> { l, holdL, "L" }, { r, holdR, "R" } })
            {
                auto line = row.removeFromTop (rowH);
                if (PixelFont::polar) { modern::paint::meter (g, line.reduced (t.s (2), 0).withSizeKeepingCentre (line.getWidth() - t.s (4), std::max (3.0f, rowH - t.s (2))), t, toFrac (v), toFrac (hold), col); continue; }   // (PW.7: the approved top bar - two lines, no letters)
                modern::paint::text (g, name, line.removeFromLeft (t.s (22)), t.label (t.polar() ? 18 : 14.5f), t.fieldLabel, juce::Justification::centredLeft);
                modern::paint::meter (g, line.withSizeKeepingCentre (line.getWidth(), std::min (t.s (12), rowH - t.s (5))), t, toFrac (v), toFrac (hold), col);
            }
            return;
        }
        int i = 0;
        for (auto [v, hold, name] : { std::tuple<float, float, const char*> { l, holdL, "L" }, { r, holdR, "R" } })
        {
            modern::paint::text (g, name, row.removeFromLeft (t.s (26)), t.label (t.polar() ? 21 : 16.5f), t.fieldLabel, juce::Justification::centredLeft);
            auto m = row.removeFromLeft (half - t.s (26)).withSizeKeepingCentre (half - t.s (26), t.s (14)).reduced (t.s (1.5f), 0);
            modern::paint::meter (g, m, t, toFrac (v), toFrac (hold), col);
            if (i++ == 0) row.removeFromLeft (t.s (30));
        }
        return;
    }
    const auto& sk = Theme::skin;
    const float px = Theme::px;
    auto area = getLocalBounds().toFloat();
    const float labelW = px * PixelFont::kCellW * 1.5f;
    const float half = (area.getWidth() - px * 2) / 2.0f;
    int i = 0;
    for (auto [v, hold, name] : { std::tuple<float, float, const char*> { l, holdL, "L" }, { r, holdR, "R" } })
    {
        auto cell = juce::Rectangle<float> (area.getX() + (half + px * 2) * (float) i++, area.getY(), half, area.getHeight());
        PixelFont::drawLeft (g, name, cell.withWidth (labelW), px, Theme::ink);
        auto bar = cell.withTrimmedLeft (labelW).reduced (0, area.getHeight() * 0.22f);
        g.setColour (sk.bg);
        g.fillRect (bar);
        g.setColour (toFrac (v) > 0.84f ? sk.hot : meters::vu (3));
        g.fillRect (bar.withWidth (bar.getWidth() * toFrac (v)));
        g.setColour (sk.text);
        g.fillRect (bar.getX() + bar.getWidth() * toFrac (hold) - 1.0f, bar.getY(), 2.0f, bar.getHeight());
        Theme::bevel (g, bar, false, 1.0f);
    }
}
void Spectrum::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu() && onColourMenu) onColourMenu();
}

void OutputMeter::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu() && onColourMenu) onColourMenu();
}
} // namespace prv::ui
