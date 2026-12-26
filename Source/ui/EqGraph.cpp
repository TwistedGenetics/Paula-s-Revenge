// Paula's Revenge - the channel EQ's graph
#include "EqGraph.h"
#include "modern/PolarPaint.h"
#include "BankEdit.h"   // (MOD-V4 B)
#include "Analyser.h"
#include "modern/ModernTheme.h"
#include "ChoiceBox.h"
#include "../engine/Effects.h"
#include "../engine/Utility.h"

namespace prv::ui
{
namespace
{
    constexpr double kSpecLow = -84.0, kSpecHigh = -6.0;   // what the spectrum's height shows (dB, after the tilt)
    struct SpecColour { const char* name; juce::uint32 dark, light; };
    const SpecColour kSpecColours[] = {
        { "ICE",     0xffa8c8e8, 0xff3a5f86 }, { "CYAN",   0xff36d6e7, 0xff0b7d8c }, { "GREEN",  0xff5fdc7a, 0xff1f7f3a },
        { "LIME",    0xffc4e85a, 0xff5f7d10 }, { "AMBER",  0xffffc24a, 0xff9a6400 }, { "ORANGE", 0xffff8a3d, 0xffb04a0c },
        { "MAGENTA", 0xffff5fc8, 0xffa0247a }, { "VIOLET", 0xffa98bff, 0xff5a3fb8 } };
    const char* kTypeShort[] = { "BELL", "LOW SHELF", "HIGH SHELF", "HIGH-PASS", "LOW-PASS" };
}

EqGraph::EqGraph (PaulaProcessor& p) : proc (p)
{
    setWantsKeyboardFocus (false);
    setMouseClickGrabsKeyboardFocus (false);
    showSpectrum = prefs().getBoolValue ("eqSpectrum", true);
}

EqGraph::~EqGraph()
{
    auto& t = tap();
    if (t.source.load() == tapSource()) t.source.store (-1);
}

AudioTap& EqGraph::tap() { return instrument >= 0 ? proc.player.insTap : proc.player.mixer().chTap; }

void EqGraph::record (const juce::String& what, bool merge)
{
    if (instrument >= 0) proc.history.instrument (instrument, what, merge);
    else proc.history.mixer (what, merge);
}

ChannelEq& EqGraph::eq()
{
    if (instrument >= 0) return proc.song.instruments[(size_t) juce::jlimit (0, kMaxInstruments - 1, instrument)].eq;
    return proc.song.mixer.eqOfChannel (juce::jlimit (0, kEqChannels - 1, track));   // (CP15 review: a track's, a group's, a return's, the master's)
}
const ChannelEq& EqGraph::eq() const
{
    if (instrument >= 0) return proc.song.instruments[(size_t) juce::jlimit (0, kMaxInstruments - 1, instrument)].eq;
    return proc.song.mixer.eqOfChannel (juce::jlimit (0, kEqChannels - 1, track));
}
juce::String EqGraph::owner() const { return juce::String (proc.song.mixer.eqChannelName (juce::jlimit (0, kEqChannels - 1, track))).toUpperCase(); }

juce::String EqGraph::hzText (float hz) { return hz < 1000.0f ? juce::String (juce::roundToInt (hz)) + " HZ" : juce::String (hz / 1000.0f, hz < 10000.0f ? 2 : 1) + " KHZ"; }
juce::String EqGraph::dbText (float db) { return (db > 0.0f ? "+" : "") + juce::String (db, 1) + " DB"; }

juce::String EqGraph::pointText (int b) const
{
    if (b < 0 || b >= kEqBands || ! eq().band[b].used) return {};
    const auto& e = eq().band[b];
    juce::String t = hzText (e.freq);
    if (e.hasGain()) t << "  " << dbText (e.gain);
    if (e.hasQ()) t << "  Q " << juce::String (e.q, 2);
    return t;
}

juce::String EqGraph::label (int b, const juce::String& what) const
{
    if (instrument >= 0) return "EQ POINT " + juce::String (b + 1) + (what.isNotEmpty() ? " " + what : juce::String());
    return owner() + " EQ POINT " + juce::String (b + 1) + (what.isNotEmpty() ? " " + what : juce::String());
}

void EqGraph::setInstrument (int ins)
{
    if (instrument < 0) { auto& ct = proc.player.mixer().chTap; if (ct.source.load() == track) ct.source.store (-1); }
    instrument = juce::jlimit (0, kMaxInstruments - 1, ins);
    track = instrument % 8;   // (its colour)
    proc.player.insTap.source.store (isVisible() ? instrument : -1);
    restartSpectrum();
    selectFirst();
}

void EqGraph::setTrack (int t)
{
    if (instrument >= 0) { auto& it = proc.player.insTap; if (it.source.load() == instrument) it.source.store (-1); }
    instrument = -1;
    track = juce::jlimit (0, kEqChannels - 1, t);   // (CP15 review: 16-26 the groups', returns' and master's EQ)
    proc.player.mixer().chTap.source.store (isVisible() ? track : -1);
    restartSpectrum();
    selectFirst();
}

void EqGraph::selectFirst()
{
    selected = -1;
    for (int b = 0; b < kEqBands; ++b) if (eq().band[b].used) { selected = b; break; }
    repaint();
}

void EqGraph::visibilityChanged()
{
    auto& t = tap();
    if (isVisible()) { t.source.store (tapSource()); restartSpectrum(); }
    else if (t.source.load() == tapSource()) t.source.store (-1);
}

// (MF-007) a source chosen, or the page shown again: the history starts empty from the tap's count now (nothing written before -
// another instrument's or track's sound, or this one's from long ago - is analysed), the columns and peak hold at the floor, the
// analyser's average forgotten
void EqGraph::restartSpectrum()
{
    source.restart (tap().count());
    seenSongLoads = proc.songLoads.load();
    ball.clear ((float) kSpecLow);
    fine.reset();
    lastFrameMs = 0;
}

void EqGraph::resized()
{
    plot = getLocalBounds().toFloat().reduced (Theme::px * 2);
    ball.resize (std::max (1, (int) plot.getWidth()), (float) kSpecLow);   // (MF-007: the shared ballistics' columns, peak hold and holds together)
}

// ---- mapping: 20 Hz .. 20 kHz across, -18 .. +18 dB up
float EqGraph::hzToX (double hz) const { return plot.getX() + plot.getWidth() * (float) (std::log10 (juce::jlimit (20.0, 20000.0, hz) / 20.0) / 3.0); }
float EqGraph::xToHz (float x) const { return 20.0f * std::pow (1000.0f, juce::jlimit (0.0f, 1.0f, (x - plot.getX()) / std::max (1.0f, plot.getWidth()))); }
float EqGraph::dbToY (double db) const { return plot.getCentreY() - plot.getHeight() * 0.5f * (float) (juce::jlimit (-20.0, 20.0, db) / 20.0); }
float EqGraph::yToDb (float y) const
{
    const float db = (plot.getCentreY() - y) / std::max (1.0f, plot.getHeight() * 0.5f) * 20.0f;
    return juce::jlimit (-kEqMaxDb, kEqMaxDb, std::round (db * 2.0f) / 2.0f);   // 0.5 dB steps
}

juce::Point<float> EqGraph::pointPos (int b) const
{
    const auto& e = eq().band[b];
    return { hzToX (e.freq), dbToY (e.hasGain() ? e.gain : 0.0) };
}

int EqGraph::hitPoint (juce::Point<float> p) const
{
    const float reach = Theme::px * 6;
    int best = -1; float bestD = reach;
    for (int b = 0; b < kEqBands; ++b)
    {
        if (! eq().band[b].used) continue;
        const float d = pointPos (b).getDistanceFrom (p);
        if (d <= bestD) { bestD = d; best = b; }
    }
    return best;
}

// ---- edits (each one an undo step; a drag is one)
void EqGraph::edited()
{
    repaint();
    if (onChanged) onChanged();
}

int EqGraph::addPointAt (juce::Point<float> where)
{
    if (eq().points() >= kEqBands)
    {
        if (onStatus) onStatus ("EQ FULL: 8 POINTS (RIGHT-CLICK ONE TO REMOVE IT)");
        return -1;
    }
    const float hz = std::round (xToHz (where.x)), db = yToDb (where.y);
    record (instrument >= 0 ? juce::String ("EQ ADD POINT") : owner() + " EQ ADD POINT", false);
    int b = -1;
    proc.withLock ([&] { b = eq().add (hz, db); });
    selected = b;
    if (onStatus && b >= 0) onStatus ("EQ POINT " + juce::String (b + 1) + ": " + juce::String (eqTypeName (eq().band[b].type)) + "  " + pointText (b));
    edited();
    return b;
}

void EqGraph::movePoint (int b, float hz, float db, bool merge)
{
    if (b < 0 || b >= kEqBands || ! eq().band[b].used) return;
    record (label (b, "MOVE"), merge);
    proc.withLock ([&]
    {
        auto& e = eq().band[b];
        e.freq = juce::jlimit (kEqMinHz, kEqMaxHz, hz);
        if (e.hasGain()) e.gain = juce::jlimit (-kEqMaxDb, kEqMaxDb, db);
        e.on = true;
    });
    edited();
}

void EqGraph::setQ (int b, float q, bool merge)
{
    if (b < 0 || b >= kEqBands || ! eq().band[b].used || ! eq().band[b].hasQ()) return;
    record (label (b, "Q"), merge);
    proc.withLock ([&] { eq().band[b].q = juce::jlimit (0.3f, 8.0f, q); eq().band[b].on = true; });
    edited();
}

void EqGraph::setType (int b, EqType t)
{
    if (b < 0 || b >= kEqBands || ! eq().band[b].used) return;
    record (label (b, juce::String (eqTypeName (t))), false);
    proc.withLock ([&] { auto& e = eq().band[b]; e.type = t; if (! e.hasGain()) e.gain = 0.0f; e.on = true; });
    edited();
}

void EqGraph::resetGain (int b)
{
    if (b < 0 || b >= kEqBands || ! eq().band[b].used) return;
    record (label (b, "RESET GAIN"), false);
    proc.withLock ([&] { eq().band[b].gain = 0.0f; });
    edited();
}

void EqGraph::setOn (int b, bool on)
{
    if (b < 0 || b >= kEqBands || ! eq().band[b].used) return;
    record (label (b, on ? "ON" : "OFF"), false);
    proc.withLock ([&] { eq().band[b].on = on; });
    edited();
}

void EqGraph::removePoint (int b)
{
    if (b < 0 || b >= kEqBands || ! eq().band[b].used) return;
    record (label (b, "REMOVED"), false);
    proc.withLock ([&] { eq().remove (b); });
    if (selected == b) selectFirst();
    if (onStatus) onStatus ("EQ POINT " + juce::String (b + 1) + " REMOVED");
    edited();
}

void EqGraph::showPointMenu (int b)
{
    juce::Component::SafePointer<EqGraph> safe (this);
    std::vector<MenuItem> items;
    for (int t = 0; t < (int) EqType::Count; ++t)
        items.push_back ({ juce::String ((int) eq().band[b].type == t ? "> " : "  ") + kTypeShort[t], [safe, b, t] { if (safe) safe->setType (b, (EqType) t); } });
    items.push_back ({ eq().band[b].on ? "SWITCH OFF" : "SWITCH ON", [safe, b] { if (safe) safe->setOn (b, ! safe->eq().band[b].on); } });
    if (eq().band[b].hasGain()) items.push_back ({ "RESET GAIN", [safe, b] { if (safe) safe->resetGain (b); } });
    items.push_back ({ "REMOVE POINT", [safe, b] { if (safe) safe->removePoint (b); } });
    // (MOD-V4 B) MAP MODULATION on the point's FREQ / GAIN / Q - the instrument's bank for its own EQ, the mixer's for a mixer channel's
    {
        const int target = instrument >= 0 ? kModEqInstBase + instrument : kModEqBase + track;
        const juce::String who = instrument >= 0 ? "INSTRUMENT " + juce::String::toHexString (instrument + 1).paddedLeft ('0', 2).toUpperCase() + " EQ"
                                                 : juce::String (proc.song.mixer.eqChannelName (track)) + " EQ";
        auto status = [safe] (const juce::String& m) { if (safe) { if (safe->onStatus) safe->onStatus (m); safe->repaint(); } };
        const char* what[] = { "FREQ", "GAIN", "Q" };
        for (int c = 0; c < kModEqPointParams; ++c)
        {
            if (c == 1 && ! eq().band[b].hasGain()) continue;
            if (c == 2 && ! eq().band[b].hasQ()) continue;
            const juce::String name = who + ": POINT " + juce::String (b + 1) + " " + what[c];
            for (auto& m : bankMenuItems (proc, target, b * kModEqPointParams + c, name, status))
            {
                if (m.name.startsWith ("MAP MODULATION")) m.name = "MAP " + juce::String (what[c]) + " MODULATION..." + m.name.fromFirstOccurrenceOf ("...", false, false);
                else if (m.name.startsWith ("INVERT") || m.name.startsWith ("REMOVE")) m.name += " (" + juce::String (what[c]) + ")";
                else continue;   // (the dock key: once, below)
                items.push_back (std::move (m));
            }
        }
        for (auto& d : dockMenuItems (bankFor (target))) items.push_back (std::move (d));   // (the dock's line: once)
    }
    showMenu ("EQ POINT " + juce::String (b + 1), items);
}

// ---- mouse
void EqGraph::mouseDown (const juce::MouseEvent& e)
{
    if (auto* p = getParentComponent()) p->grabKeyboardFocus();   // (Delete removes the selected point)
    const int b = hitPoint (e.position);
    if (b < 0) { if (e.mods.isPopupMenu()) showColourMenu(); return; }
    selected = b;
    if (e.mods.isPopupMenu()) { repaint(); if (onChanged) onChanged(); showPointMenu (b); return; }
    dragBand = b; dragMoved = false;
    if (! eq().band[b].on) setOn (b, true);
    repaint();
    if (onChanged) onChanged();
}

void EqGraph::mouseDrag (const juce::MouseEvent& e)
{
    if (dragBand < 0) return;
    if (! dragMoved && e.getDistanceFromDragStart() < 2) return;
    const bool merge = dragMoved;
    dragMoved = true;
    const auto& b = eq().band[dragBand];
    float hz = std::round (xToHz (juce::jlimit (plot.getX(), plot.getRight(), e.position.x)));
    float db = b.hasGain() ? yToDb (juce::jlimit (plot.getY(), plot.getBottom(), e.position.y)) : 0.0f;
    if (e.mods.isShiftDown()) hz = b.freq;   // (Shift: up and down only)
    movePoint (dragBand, hz, db, merge);
}

void EqGraph::mouseUp (const juce::MouseEvent&)
{
    if (dragBand >= 0 && dragMoved && onStatus) onStatus ("EQ POINT " + juce::String (dragBand + 1) + ": " + pointText (dragBand));
    dragBand = -1;
    repaint();
}

void EqGraph::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) return;
    const int b = hitPoint (e.position);
    if (b >= 0) { selected = b; repaint(); if (onChanged) onChanged(); return; }   // (a point: just selected)
    if (plot.contains (e.position)) addPointAt (e.position);
}

void EqGraph::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const int b = hitPoint (e.position);
    if (b < 0 || ! eq().band[b].hasQ()) return;
    wheelAccum += w.deltaY * (w.isReversed ? -1.0f : 1.0f);
    const int steps = (int) (wheelAccum / 0.1f);
    if (steps == 0) return;
    wheelAccum -= steps * 0.1f;
    selected = b;
    setQ (b, eq().band[b].q * std::pow (1.12f, (float) steps), true);
    if (onStatus) onStatus ("EQ POINT " + juce::String (b + 1) + ": Q " + juce::String (eq().band[b].q, 2));
}

void EqGraph::mouseMove (const juce::MouseEvent& e)
{
    const int h = hitPoint (e.position);
    if (h != hover) { hover = h; repaint(); }
    setMouseCursor (h >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
    // (item 14, POLAR) the readout follows the mouse over the plot - not over a point (that point's own readout shows)
    const auto want = fineShown() && h < 0 && plot.contains (e.position) ? e.position : juce::Point<float> { -1.0f, -1.0f };
    if (want != hoverPos) { hoverPos = want; repaint(); }
}

void EqGraph::mouseExit (const juce::MouseEvent&)
{
    if (hover >= 0 || hoverPos.x >= 0) { hover = -1; hoverPos = { -1.0f, -1.0f }; repaint(); }
}

juce::String EqGraph::noteOfHz (double hz, int& cents)
{
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const double midi = 69.0 + 12.0 * std::log2 (std::max (1.0, hz) / 440.0);
    int n = (int) std::lround (midi);
    cents = (int) std::lround ((midi - n) * 100.0);
    if (cents >= 50) { cents -= 100; ++n; }   // (rounding at exactly half a semitone: the upper note, -50)
    const int pc = ((n % 12) + 12) % 12, octave = (int) std::floor (n / 12.0) - 1;
    return juce::String (names[pc]) + juce::String (octave);
}

juce::String EqGraph::hoverText (float x) const
{
    const double hz = xToHz (x);
    int cents = 0;
    const auto note = noteOfHz (hz, cents);
    const auto& q = eq();
    const double curve = q.anyOn() ? ChannelEqProcessor::responseDb (q, std::min (hz, 48000.0 * 0.49), 48000.0) : 0.0;
    juce::String t = hzText ((float) hz) + "  " + note + " " + (cents >= 0 ? "+" : "") + juce::String (cents) + " CENTS   EQ " + dbText ((float) curve);
    // the spectrum's level, when it is shown and has something: its column there, the display's +4.5 dB / octave tilt taken off
    const int col = (int) std::floor (x - plot.getX());
    if (showSpectrum && col >= 0 && col < (int) cols.size() && cols[(size_t) col] > (float) kSpectrumFloorDb + 0.5f)
    {
        const double fc = 20.0 * std::pow (1000.0, (col + 0.5) / std::max<size_t> (1, cols.size()));
        const double level = cols[(size_t) col] - 4.5 * std::log2 (fc / 1000.0);
        t << "   SPECTRUM " << juce::String (juce::roundToInt (level)) << " DB";
    }
    return t;
}

// ---- spectrum
juce::String EqGraph::spectrumColourName (int i) { return kSpecColours[juce::jlimit (0, kSpectrumColours - 1, i)].name; }
juce::Colour EqGraph::spectrumColourFor (int i, bool dark) { const auto& c = kSpecColours[juce::jlimit (0, kSpectrumColours - 1, i)]; return juce::Colour (dark ? c.dark : c.light); }
int EqGraph::spectrumColour() { return juce::jlimit (0, kSpectrumColours - 1, prefs().getIntValue ("eqSpectrumColour", 0)); }
void EqGraph::setSpectrumColour (int i)
{
    prefs().setValue ("eqSpectrumColour", juce::jlimit (0, kSpectrumColours - 1, i));
    prefs().saveIfNeeded();
    if (onStatus) onStatus ("SPECTRUM COLOUR: " + spectrumColourName (i));
    repaint();
}
void EqGraph::showColourMenu()
{
    juce::Component::SafePointer<EqGraph> safe (this);
    std::vector<MenuItem> items;
    for (int i = 0; i < kSpectrumColours; ++i)
        items.push_back ({ juce::String (i == spectrumColour() ? "> " : "  ") + spectrumColourName (i), [safe, i] { if (safe) safe->setSpectrumColour (i); } });
    showMenu ("SPECTRUM COLOUR", items);
}

void EqGraph::feedSpectrum (const float* s, int n) { source.push (s, n); analyse (source.data(), source.size()); repaint(); }   // (MF-007: into the history, as the tap's samples)

bool EqGraph::fineShown() const { return modern::appliesTo (*this) && modern::live().polar(); }

void EqGraph::analyse (const float* s, int n)
{
    if (fineShown())
    {
        // (Mac feedback MF-005) POLAR: the high-resolution analyser (SpectrumAnalyser.h) gives a column per pixel; the columns then
        // rise at once and fall calmly, with the peak hold, as before
        const double rate = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
        fine.setOrder (forcedOrder >= 12 ? forcedOrder : SpectrumAnalyser::orderFor (rate));
        if (! fine.analyse (s, n, rate, (int) cols.size(), fineDb)) return;
        ball.step (fineDb.data(), (float) kSpecLow);   // (MF-007: the shared ballistics - the same numbers as before)
        return;
    }
    int size = 4096;
    while (size > n && size > 256) size /= 2;
    if (n < size) return;
    spectrumDb (s + (n - size), size, db);
    const double rate = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
    const double binHz = rate / size;
    const int w = (int) cols.size();
    std::vector<float> m01 ((size_t) w);
    for (int x = 0; x < w; ++x)
    {
        // 1/6-octave smoothing: the average power over a band around the column's frequency
        // (narrow enough to see notes, wide enough not to flicker), then a +4.5 dB/octave tilt
        // round 1 kHz so a mix reads flat, as on a studio analyser
        const double fc = 20.0 * std::pow (1000.0, (x + 0.5) / w);
        const double lo = fc * 0.9439, hi = fc * 1.0595;   // (2^-1/12, 2^1/12)
        int i1 = (int) std::floor (lo / binHz), i2 = (int) std::ceil (hi / binHz);
        i1 = juce::jlimit (1, size / 2, i1); i2 = juce::jlimit (i1, size / 2, i2);
        double pw = 0;
        for (int i = i1; i <= i2; ++i) pw += std::pow (10.0, db[(size_t) i] / 10.0);
        float m = (float) (10.0 * std::log10 (std::max (1e-12, pw / (i2 - i1 + 1))));
        m += 4.5f * (float) std::log2 (fc / 1000.0);
        m01[(size_t) x] = m;
    }
    ball.step (m01.data(), (float) kSpecLow);   // (MF-007: up at once, down calmly, the peak hold - shared by every display)
}

void EqGraph::tickAt (double now)
{
    // (visible all the way up: isShowing() also wants a window on screen)
    for (auto* c = static_cast<juce::Component*> (this); c->getParentComponent() != nullptr; c = c->getParentComponent()) if (! c->isVisible()) { wasHidden = true; return; }
    if (! showSpectrum) { wasHidden = true; return; }
    auto& tp = tap();
    // (MF-007) the tap taken over by another display, or this page shown again: start again (nothing of that analysed here)
    if (tp.source.load() != tapSource() || wasHidden) { tp.source.store (tapSource()); restartSpectrum(); wasHidden = false; return; }
    if (proc.songLoads.load() != seenSongLoads) { restartSpectrum(); lastFrameMs = now; repaint(); return; }   // (a song loaded: nothing of the old one)
    // what came since the last frame - or, nothing (the player silent: its taps stop once nothing is heard, after every tail), the
    // history moves on into silence and the display falls to its floor (it no longer stays as it was)
    const double dt = lastFrameMs > 0 ? (now - lastFrameMs) / 1000.0 : 1.0 / 30.0;
    lastFrameMs = now;
    const double rate = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
    if (! source.fromTap (tp)) source.silenceFor (dt, rate);
    if (source.allSilent() && ball.atFloor ((float) kSpecLow)) return;   // (silent and at the floor: nothing to do)
    analyse (source.data(), source.size());
    repaint();
}

void EqGraph::silenceFrames (int frames, double sampleRate)
{
    for (int i = 0; i < frames; ++i) { source.silenceFor (1.0 / 30.0, sampleRate); analyse (source.data(), source.size()); }
    repaint();
}

// ---- drawing
void EqGraph::paint (juce::Graphics& g)
{
    const auto& sk = Theme::skin;
    const float px = Theme::px;
    const auto r = getLocalBounds().toFloat();
    const bool pol = PixelFont::polar;   // (PW.7: the approved graph)
    if (pol) { const auto& T = modern::live(); modern::polar::graph (g, r, T, 1, 1); } else { g.setColour (sk.bg);
    g.fillRect (r); }
    const auto in = plot;
    const auto tc = pol ? modern::polar::col::of (0x3dc6f2) : sk.track[track % 8];

    // grid: decades and the steps between them faint, the main ones a little stronger, labelled
    {
        const auto minor = pol ? modern::polar::col::of (0x1a2531) : sk.rule.withAlpha (sk.dark ? 0.45f : 0.22f), major = pol ? modern::polar::col::of (0x263442) : sk.rule.withAlpha (sk.dark ? 1.0f : 0.6f);
        for (double dec : { 10.0, 100.0, 1000.0, 10000.0 })
            for (int k = 2; k <= 9; ++k)
            {
                const double hz = dec * k;
                if (hz < 20.0 || hz > 20000.0) continue;
                g.setColour (k == 2 || k == 5 ? major : minor);
                g.fillRect (hzToX (hz), in.getY(), 1.0f, in.getHeight());
            }
        g.setColour (major);
        for (double hz : { 100.0, 1000.0, 10000.0 }) g.fillRect (hzToX (hz), in.getY(), 1.0f, in.getHeight());
        for (double d : { -18.0, -12.0, -6.0, 6.0, 12.0, 18.0 })
        {
            g.setColour (std::abs (d) == 12.0 || std::abs (d) == 6.0 ? major : minor);
            g.fillRect (in.getX(), dbToY (d), in.getWidth(), 1.0f);
        }
    }

    // (Mac feedback MF-005; POLAR) the high-resolution spectrum: a continuous trace through every column (a point per pixel), a
    // restrained translucent fill under it fading down, the peak hold faint above - behind the EQ's curves and points
    if (showSpectrum && ! cols.empty() && fineShown())
    {
        // (MF-007: the shared painter - the instruments' filter spectrum draws with it too)
        paintSpectrumTrace (g, in, cols, peaks, kSpecLow, kSpecHigh, spectrumColourFor (spectrumColour(), sk.dark), sk.dark, px);
    }
    // the spectrum, behind the curve: the analyser look (a smooth line, the fill fading under it, the peak hold above)
    else if (showSpectrum && ! cols.empty())
    {
        const auto sc = spectrumColourFor (spectrumColour(), sk.dark);
        auto norm = [] (float dbv) { return (float) juce::jlimit (0.0, 1.0, (dbv - kSpecLow) / (kSpecHigh - kSpecLow)); };
        const size_t step = (size_t) std::max (2, (int) (px * 1.5f));   // (a point every few pixels: the curve does the rest)
        std::vector<float> lv, pk;
        for (size_t x = 0; x < cols.size(); x += step) { lv.push_back (norm (cols[x])); pk.push_back (norm (peaks[x])); }
        lv.push_back (norm (cols.back())); pk.push_back (norm (peaks.back()));
        // (the points spread evenly across the plot: the last one is a little closer, close enough)
        drawAnalyser (g, in, lv, pk, [sc] (float) { return sc; });
    }

    // labels over the grid: Hz along the bottom, dB at the right
    g.setColour (sk.dim);
    g.fillRect (in.getX(), dbToY (0.0), in.getWidth(), std::max (1.0f, px * 0.5f));
    {
        // (PG-021) a label that would run into another is left out (a narrow graph: 500, 50, 200, 5K go first)
        struct L { double hz; const char* t; };
        static const L all[] = { { 50.0, "50" }, { 100.0, "100" }, { 200.0, "200" }, { 500.0, "500" }, { 1000.0, "1K" }, { 2000.0, "2K" }, { 5000.0, "5K" }, { 10000.0, "10K" } };
        static const int keep[] = { 1, 4, 7, 3, 5, 0, 2, 6 };   // (in order of importance)
        bool shown[8] {};
        // (where a label would run past the graph's right edge it is drawn up against the edge instead)
        auto left = [&] (int i) { const float w = PixelFont::textWidth (all[i].t, px); return std::min (hzToX (all[i].hz) + px * 2, in.getRight() - w - px); };
        auto fits = [&] (int i)
        {
            const float x0 = left (i), x1 = x0 + PixelFont::textWidth (all[i].t, px);
            for (int j = 0; j < 8; ++j)
                if (shown[j])
                {
                    const float y0 = left (j), y1 = y0 + PixelFont::textWidth (all[j].t, px);
                    if (x0 < y1 + px && y0 < x1 + px) return false;
                }
            return true;
        };
        for (int i : keep) if (fits (i)) shown[i] = true;
        for (int i = 0; i < 8; ++i)
            if (shown[i]) PixelFont::draw (g, all[i].t, left (i), in.getBottom() - px * 8, px, sk.dim);
    }
    for (auto [d, t] : { std::pair<double, const char*> { 12.0, "+12" }, { 6.0, "+6" }, { -6.0, "-6" }, { -12.0, "-12" } })
        PixelFont::draw (g, t, in.getRight() - PixelFont::textWidth (t, px) - px, dbToY (d) - px * 8.0f, px, sk.dim);

    // the response
    const auto& q = eq();
    const double sr = 48000.0;
    juce::Path path;
    const int steps = std::max (32, (int) in.getWidth() / 2);
    for (int i = 0; i <= steps; ++i)
    {
        const double hz = 20.0 * std::pow (1000.0, (double) i / steps);
        const double d = q.anyOn() ? ChannelEqProcessor::responseDb (q, std::min (hz, sr * 0.49), sr) : 0.0;
        const float x = in.getX() + in.getWidth() * (float) i / (float) steps, y = dbToY (d);
        if (i == 0) path.startNewSubPath (x, y); else path.lineTo (x, y);
    }
    // the curve: a light fill to 0 dB under it, then the line
    {
        juce::Path fill (path);
        fill.lineTo (in.getRight(), dbToY (0.0));
        fill.lineTo (in.getX(), dbToY (0.0));
        fill.closeSubPath();
        g.setColour (tc.withAlpha (0.16f));
        g.fillPath (fill);
    }
    g.setColour (tc);
    g.strokePath (path, juce::PathStrokeType (std::max (2.0f, px * 0.9f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // the points: a numbered square each, in its own colour; off ones hollow
    const float s = px * 9;
    for (int b = 0; b < kEqBands; ++b)
    {
        const auto& e = q.band[b];
        if (! e.used) continue;
        auto box = juce::Rectangle<float> (s, s).withCentre (pointPos (b));
        const auto c = sk.track[b % 8];
        if (b == selected || b == hover || b == dragBand)
        {
            g.setColour (sk.hot);
            g.drawRect (box.expanded (px * 1.5f), std::max (1.0f, px));
        }
        if (e.on) { g.setColour (c); g.fillRect (box); }
        else { g.setColour (sk.bg); g.fillRect (box); g.setColour (c); g.drawRect (box, std::max (1.0f, px * 0.75f)); }
        const juce::String n (b + 1);
        PixelFont::draw (g, n, box.getCentreX() - PixelFont::textWidth (n, px) * 0.5f, box.getCentreY() - px * 3.5f, px,
                         e.on ? sk.bg : c);
    }

    // big readout while dragging (or over a point)
    const int shown = dragBand >= 0 ? dragBand : hover;
    if (shown >= 0 && q.band[shown].used)
    {
        const juce::String t = "POINT " + juce::String (shown + 1) + ": " + pointText (shown);
        float big = px * 1.5f;
        if (PixelFont::textWidth (t, big) > in.getWidth() - px * 10) big = px;   // (big when it fits)
        const float tw = PixelFont::textWidth (t, big);
        auto box = juce::Rectangle<float> (tw + px * 6, big * 7 + px * 4).withPosition (in.getX() + px * 2, in.getY() + px * 2);
        if (pointPos (shown).x < in.getCentreX()) box.setX (in.getRight() - box.getWidth() - px * 2);
        g.setColour (sk.bg.withAlpha (0.92f));
        g.fillRect (box);
        g.setColour (sk.hot);
        g.drawRect (box, std::max (1.0f, px * 0.5f));
        PixelFont::draw (g, t, box.getX() + px * 3, box.getY() + px * 2, big, sk.text);
    }
    else if (fineShown() && hoverPos.x >= 0 && dragBand < 0)
    {
        // (item 14, POLAR) the frequency under the mouse: a faint line there, a dot on the curve, the readout beside it inside the plot
        const float x = juce::jlimit (in.getX(), in.getRight() - 1.0f, hoverPos.x);
        g.setColour (sk.text.withAlpha (0.30f));
        g.fillRect (x, in.getY(), std::max (1.0f, px * 0.5f), in.getHeight());
        const double hz = xToHz (x);
        const double d = q.anyOn() ? ChannelEqProcessor::responseDb (q, std::min (hz, sr * 0.49), sr) : 0.0;
        const float dot = px * 2.5f;
        g.setColour (sk.hot);
        g.fillEllipse (x - dot * 0.5f, dbToY (d) - dot * 0.5f, dot, dot);
        // two lines - the pitch, then the levels (the curve's gain apart from the spectrum's) - at a size that leaves the graph in view
        const juce::String all = hoverText (x);
        const juce::StringArray lines { all.upToFirstOccurrenceOf ("   EQ ", false, false), all.fromFirstOccurrenceOf ("   ", false, false) };
        float sz = px;
        auto widest = [&] { return std::max (PixelFont::textWidth (lines[0], sz), PixelFont::textWidth (lines[1], sz)); };
        while (widest() > in.getWidth() * 0.45f && sz > px * 0.55f) sz *= 0.9f;
        const float lineH = sz * 7 + px * 1.5f;
        auto box = juce::Rectangle<float> (widest() + px * 6, lineH * 2 + px * 3);
        float bx = x + px * 4;
        if (bx + box.getWidth() > in.getRight() - px) bx = x - px * 4 - box.getWidth();      // (on the other side near the right edge)
        bx = juce::jlimit (in.getX() + px, std::max (in.getX() + px, in.getRight() - px - box.getWidth()), bx);
        float by = hoverPos.y - box.getHeight() - px * 4;
        if (by < in.getY() + px) by = hoverPos.y + px * 6;
        by = juce::jlimit (in.getY() + px, std::max (in.getY() + px, in.getBottom() - px - box.getHeight()), by);
        box.setPosition (bx, by);
        lastHoverBox = box;
        g.setColour (sk.bg.withAlpha (0.92f));
        g.fillRect (box);
        g.setColour (sk.text.withAlpha (0.5f));
        g.drawRect (box, std::max (1.0f, px * 0.5f));
        PixelFont::draw (g, lines[0], box.getX() + px * 3, box.getY() + px * 1.5f, sz, sk.text);
        PixelFont::draw (g, lines[1], box.getX() + px * 3, box.getY() + px * 1.5f + lineH, sz, sk.text);
    }
    else if (q.points() == 0)
    {
        const juce::String t = "DOUBLE-CLICK TO ADD A POINT";
        PixelFont::draw (g, t, in.getCentreX() - PixelFont::textWidth (t, px) * 0.5f, dbToY (0.0) - px * 12, px, sk.dim);
    }
    // (item 40) which set is heard, and BYPASS: the curve kept, heard flat
    {
        const juce::String ab = q.bypass ? juce::String (q.onB ? "B" : "A") + " - BYPASSED: HEARD FLAT" : juce::String (q.onB ? "SET B" : "SET A");
        if (q.bypass) { g.setColour (sk.bg.withAlpha (0.45f)); g.fillRect (in); }
        PixelFont::draw (g, ab, in.getX() + px * 4, in.getY() + px * 3, px, q.bypass ? juce::Colour (0xffe0a030) : sk.dim);
    }
    if (! pol) Theme::bevel (g, r, false, std::max (1.0f, px * 0.5f), Theme::palFor (*this));
}
} // namespace prv::ui
