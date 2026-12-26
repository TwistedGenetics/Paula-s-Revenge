// Paula's Revenge - (Test Build 6, WP8) a modulator's graph on a device modulation panel (see ModGraph.h)
#include "ModGraph.h"
#include "Widgets.h"
#include "ChoiceBox.h"
#include "modern/ModernTheme.h"
#include "modern/PolarPaint.h"
#include "../engine/Modulation.h"

namespace prv::ui
{
ModGraph::ModGraph()
{
    setWantsKeyboardFocus (false);
    setMouseClickGrabsKeyboardFocus (false);
}

void ModGraph::show (const Modulator& m, int index, double bpm)
{
    const bool same = modIndex == index && md == m && std::abs (tempo - bpm) < 1e-9;
    md = m; modIndex = index; tempo = std::max (20.0, bpm);
    switch (m.source)
    {
        case ModSource::Lfo:     gmode = Mode::Lfo; break;
        case ModSource::Env:     gmode = Mode::Env; break;
        case ModSource::Mseg:    gmode = Mode::Mseg; break;
        case ModSource::Stepper: gmode = Mode::Steps; break;
        default:                 gmode = Mode::None; break;
    }
    if (! same) { rebuild(); repaint(); }
}

void ModGraph::clear()
{
    if (gmode == Mode::None && modIndex < 0) return;
    gmode = Mode::None; modIndex = -1; md = Modulator {}; drawn.clear(); envOff = -1.0f;
    repaint();
}

void ModGraph::tick (int step, float out, bool playing)
{
    bool changed = false;
    if (gmode == Mode::Steps && (step != liveStep || playing != livePlaying)) changed = true;
    if (gmode != Mode::Steps && std::abs (out - liveOut) > 0.01f) changed = true;
    if (bankSource && gmode == Mode::Lfo && (playing != livePlaying || (playing && std::abs (livePos - drawnPos) > 0.003f))) changed = true;
    liveStep = step; liveOut = out; livePlaying = playing;
    if (changed) repaint();
}

juce::Rectangle<float> ModGraph::plotArea() const
{
    if (bankSource && modern::live().polar())   // (PW.7: the approved graph - the curve from edge to edge, its handles inside)
    {
        const auto& T = modern::live(); const auto all = getLocalBounds().toFloat();
        return all.withTrimmedTop (std::max (T.s (24), all.getHeight() * 0.14f)).withTrimmedBottom (all.getHeight() * 0.12f).reduced (editsPoints() || gmode == Mode::Env ? T.s (7) : 1.0f, 0);
    }
    const float px = Theme::px;
    return getLocalBounds().toFloat().reduced (px * 3.0f, px * 2.0f).withTrimmedTop (px * 7.0f);   // (the words along the top)
}

juce::Point<float> ModGraph::toLocal (float t, float v) const
{
    const auto a = plotArea();
    return { a.getX() + a.getWidth() * juce::jlimit (0.0f, 1.0f, t), a.getBottom() - a.getHeight() * juce::jlimit (0.0f, 1.0f, v) };
}

float ModGraph::tAt (float x) const { const auto a = plotArea(); return juce::jlimit (0.0f, 1.0f, (x - a.getX()) / std::max (1.0f, a.getWidth())); }
float ModGraph::vAt (float y) const { const auto a = plotArea(); return juce::jlimit (0.0f, 1.0f, (a.getBottom() - y) / std::max (1.0f, a.getHeight())); }

void ModGraph::rebuild()
{
    drawn.clear(); envOff = -1.0f;
    const int n = std::max (2, (int) plotArea().getWidth());
    if (gmode == Mode::Lfo)
    {
        // one cycle as the engine makes it (PHASE included), lifted to 0 .. 1 for drawing (bipolar: -1 .. 1 about the middle)
        const bool bi = ! md.x.unipolar;
        drawn.resize ((size_t) n);
        for (int i = 0; i < n; ++i)
        {
            double ph = (double) i / (double) (n - 1) + md.p[4];
            if (md.x.oneShot) { if (ph > 1.0) ph -= 1.0; } else ph -= std::floor (ph);
            const float v = modLfoFinish (md.x, modLfoWave (md, ph, 0.75f), 1.0f);
            drawn[(size_t) i] = bi ? 0.5f * (v + 1.0f) : v;
        }
    }
    else if (gmode == Mode::Env)
    {
        // the ADSR as ModEngine runs it: a note held through the attack and decay and a while of sustain, then let go
        const double a = modEnvSeconds (md.p[0]), d = modEnvSeconds (md.p[1]), r = modEnvSeconds (md.p[3]);
        const bool oneShot = md.p[5] > 0.5f;
        const double hold = oneShot ? 0.0 : std::max (0.15, 0.3 * (a + d));
        const double dl = modEnvSeconds (md.x.envDelay), hl = modEnvSeconds (md.x.envHold);   // (PW.6; 0 for every other envelope)
        const double gate = dl + a + hl + d + hold;
        const double total = std::max (0.05, gate + r * 1.08 + 0.02);
        drawn = modPreview (md, total, n, gate, tempo);
        envA = (float) ((dl + a) / total); envD = (float) ((dl + a + hl + d) / total);
        envOff = oneShot ? -1.0f : (float) (gate / total);
        envR = (float) std::min (1.0, (oneShot ? dl + a + hl + d + r : gate + r) / total);
    }
    else if (gmode == Mode::Mseg)
    {
        drawn.resize ((size_t) n);
        for (int i = 0; i < n; ++i) drawn[(size_t) i] = (float) modShapeAt (md.x, (double) i / (double) (n - 1));
    }
}

bool ModGraph::editsPoints() const
{
    return gmode == Mode::Mseg || (gmode == Mode::Lfo && md.x.drawn && md.x.numPts >= 2);
}

int ModGraph::pointAt (juce::Point<float> p) const
{
    if (! editsPoints()) return -1;
    const float r = Theme::px * 4.0f;
    int best = -1; float bestD = r * r;
    for (int i = 0; i < shape().numPts; ++i)
    {
        const auto c = toLocal (shape().pts[i].t, shape().pts[i].v);
        const float d = c.getDistanceSquaredFrom (p);
        if (d <= bestD) { bestD = d; best = i; }
    }
    return best;
}

void ModGraph::edit (const juce::String& label, bool merge, std::function<void (Modulator&)> fn)
{
    fn (md);
    if (onEdit) onEdit (label, merge, fn);
    rebuild();
    repaint();
}

int ModGraph::addPoint (float t, float v)
{
    if (! editsPoints()) return -1;
    const auto& x = shape();
    const int n = x.numPts;
    if (n >= maxPoints() || n < 2) { if (onStatus && n >= maxPoints()) onStatus (juce::String (maxPoints()) + " POINTS ALREADY - REMOVE ONE FIRST"); return -1; }
    if (snapping) { t = snapT (t); v = snapV (v); }
    v = juce::jlimit (0.0f, 1.0f, v);
    if (t <= x.pts[0].t || t >= x.pts[n - 1].t) return -1;
    int at = 1;
    while (at < n && x.pts[at].t <= t) ++at;
    if (x.pts[at - 1].t == t) return -1;   // (one point a place)
    const bool msegLabel = gmode == Mode::Mseg;
    edit (msegLabel ? "MSEG POINT ADDED" : "LFO POINT ADDED", false, [at, t, v, most = maxPoints()] (Modulator& m)
    {
        auto& s = m.x;
        if (s.numPts >= most) return;
        for (int i = s.numPts; i > at; --i) s.pts[i] = s.pts[i - 1];
        s.pts[at] = { t, v, 0.0f };
        ++s.numPts;
        if (s.sustainPt >= at) ++s.sustainPt;
    });
    return at;
}

bool ModGraph::removePoint (int i)
{
    if (! editsPoints() || i <= 0 || i >= shape().numPts - 1) return false;
    edit (gmode == Mode::Mseg ? "MSEG POINT REMOVED" : "LFO POINT REMOVED", false, [i] (Modulator& m)
    {
        auto& s = m.x;
        for (int k = i; k + 1 < s.numPts; ++k) s.pts[k] = s.pts[k + 1];
        s.pts[s.numPts - 1] = ModPoint {};
        --s.numPts;
        if (s.sustainPt == i) s.sustainPt = -1;
        else if (s.sustainPt > i) --s.sustainPt;
    });
    return true;
}

void ModGraph::movePoint (int i, float t, float v, bool merge)
{
    if (! editsPoints() || i < 0 || i >= shape().numPts) return;
    if (snapping) { t = snapT (t); v = snapV (v); }
    const int n = shape().numPts;
    // the first stays at the start and the last at the end; the rest between their neighbours (never out of order)
    const float lo = i == 0 ? 0.0f : shape().pts[i - 1].t, hi = i == n - 1 ? 1.0f : shape().pts[i + 1].t;
    t = i == 0 ? 0.0f : i == n - 1 ? 1.0f : juce::jlimit (lo, hi, t);
    v = juce::jlimit (0.0f, 1.0f, v);
    edit (gmode == Mode::Mseg ? "MSEG POINT" : "LFO POINT", merge, [i, t, v] (Modulator& m) { if (i < m.x.numPts) { m.x.pts[i].t = t; m.x.pts[i].v = v; } });
}

void ModGraph::drawFreehand (float t0, float v0, float t1, float v1, bool merge)
{
    if (! editsPoints()) return;
    edit ("LFO DRAWN", merge, [t0, v0, t1, v1, merge] (Modulator& m)
    {
        auto& s = m.x;
        if (! merge || s.numPts != kModPoints)
        {
            // the wave as it is, in 64 even places: what isn't drawn over stays
            ModExt was = s;
            for (int k = 0; k < kModPoints; ++k) { const float t = (float) k / (float) (kModPoints - 1); s.pts[k] = { t, (float) modShapeAt (was, t), 0.0f }; }
            s.numPts = kModPoints; s.sustainPt = -1;
        }
        int a = juce::roundToInt (juce::jlimit (0.0f, 1.0f, t0) * (kModPoints - 1)), b = juce::roundToInt (juce::jlimit (0.0f, 1.0f, t1) * (kModPoints - 1));
        const int step = b >= a ? 1 : -1;
        for (int k = a;; k += step)
        {
            const float f = a == b ? 1.0f : (float) (k - a) / (float) (b - a);
            s.pts[k].v = juce::jlimit (0.0f, 1.0f, v0 + (v1 - v0) * f);
            if (k == b) break;
        }
    });
}

void ModGraph::bendSegment (int i, float c, bool merge)
{
    if (! editsPoints() || i < 0 || i >= shape().numPts - 1) return;
    c = juce::jlimit (-1.0f, 1.0f, c);
    edit (gmode == Mode::Mseg ? "MSEG CURVE" : "LFO CURVE", merge, [i, c] (Modulator& m) { if (i < m.x.numPts) m.x.pts[i].curve = c; });
}

void ModGraph::setSustain (int i)
{
    if (gmode != Mode::Mseg) return;
    const int s = i >= 0 && i < shape().numPts ? i : -1;
    edit (s < 0 ? "MSEG SUSTAIN OFF" : "MSEG SUSTAIN", false, [s] (Modulator& m) { m.x.sustainPt = s; });
}

void ModGraph::resetShape()
{
    if (gmode != Mode::Mseg && gmode != Mode::Lfo) return;
    const auto src = md.source;
    edit (src == ModSource::Mseg ? "MSEG RESET" : "LFO WAVE RESET", false, [src] (Modulator& m) { modDefaultShape (m.x, src); m.x.sustainPt = -1; });
}

void ModGraph::setStep (int step, float v, bool merge)
{
    if (gmode != Mode::Steps || step < 0 || step >= modStepCount (md)) return;
    v = juce::jlimit (0.0f, 1.0f, v);
    edit ("STEP " + juce::String (step + 1), merge, [step, v] (Modulator& m)
    {
        if (step < kModSteps) m.steps[step] = v;
        else if (step < kModStepsMax) m.x.steps2[step - kModSteps] = v;
    });
}

void ModGraph::dragEnvHandle (int h, float dx, float dy, bool merge)
{
    if (gmode != Mode::Env) return;
    const char* names[] = { "ENV ATTACK", "ENV DECAY", "ENV RELEASE" };
    if (h < 0 || h > 2) return;
    edit (names[h], merge, [h, dx, dy] (Modulator& m)
    {
        auto add = [] (float& p, float d) { p = juce::jlimit (0.0f, 1.0f, p + d); };
        if (h == 0) add (m.p[0], dx);
        if (h == 1) { add (m.p[1], dx); add (m.p[2], dy); }
        if (h == 2) add (m.p[3], dx);
    });
}

void ModGraph::showPointMenu (int i)
{
    juce::Component::SafePointer<ModGraph> safe (this);
    std::vector<MenuItem> items;
    const int n = shape().numPts;
    if (i > 0 && i < n - 1) items.push_back ({ "REMOVE THIS POINT", [safe, i] { if (safe) safe->removePoint (i); } });
    if (i >= 0 && i < n - 1) items.push_back ({ "STRAIGHT LINE TO THE NEXT", [safe, i] { if (safe) safe->bendSegment (i, 0.0f, false); } });
    if (gmode == Mode::Mseg && i >= 0)
    {
        if (shape().sustainPt == i) items.push_back ({ "NO SUSTAIN POINT", [safe] { if (safe) safe->setSustain (-1); } });
        else items.push_back ({ "SUSTAIN HERE (HELD WHILE THE NOTE IS)", [safe, i] { if (safe) safe->setSustain (i); } });
    }
    items.push_back ({ "RESET THE SHAPE", [safe] { if (safe) safe->resetShape(); } });
    showMenu (i >= 0 ? "POINT " + juce::String (i + 1) : juce::String ("SHAPE"), std::move (items));
}

void ModGraph::mouseDown (const juce::MouseEvent& e)
{
    snapping = e.mods.isShiftDown() == bankSource;
    dragPoint = dragSeg = dragHandle = dragStepIdx = -1;
    dragMerged = false;
    dragFrom = e.position;
    drawing = false;
    if (editsPoints() && bankSource && freehand && ! e.mods.isPopupMenu())
    {
        drawFreehand (tAt (e.position.x), vAt (e.position.y), tAt (e.position.x), vAt (e.position.y), false);
        drawing = true; return;
    }
    if (editsPoints())
    {
        const int p = pointAt (e.position);
        if (e.mods.isPopupMenu()) { if (bankSource && p > 0 && p < shape().numPts - 1) removePoint (p); else showPointMenu (p); return; }
        if (p >= 0) { dragPoint = p; return; }
        // a drag between points bends the line under the mouse
        const float t = tAt (e.position.x);
        for (int i = 0; i + 1 < shape().numPts; ++i)
            if (t >= shape().pts[i].t && t <= shape().pts[i + 1].t) { dragSeg = i; dragCurve0 = shape().pts[i].curve; break; }
        return;
    }
    if (gmode == Mode::Steps)
    {
        const int steps = modStepCount (md);
        const auto a = plotArea();
        dragStepIdx = juce::jlimit (0, steps - 1, (int) ((e.position.x - a.getX()) / (a.getWidth() / (float) steps)));
        setStep (dragStepIdx, vAt (e.position.y), false);
        dragMerged = true;
        return;
    }
    if (gmode == Mode::Env)
    {
        const float r = Theme::px * 5.0f;
        const float sus = juce::jlimit (0.0f, 1.0f, md.p[2]);
        const juce::Point<float> hs[] = { toLocal (envA, 1.0f), toLocal (envD, sus), toLocal (envR, 0.0f) };
        for (int h = 0; h < 3; ++h) if (hs[h].getDistanceFrom (e.position) <= r) { dragHandle = h; break; }
    }
}

void ModGraph::mouseDrag (const juce::MouseEvent& e)
{
    snapping = e.mods.isShiftDown() == bankSource;
    const auto a = plotArea();
    if (drawing) { drawFreehand (tAt (dragFrom.x), vAt (dragFrom.y), tAt (e.position.x), vAt (e.position.y), true); dragFrom = e.position; return; }
    if (dragPoint >= 0) { movePoint (dragPoint, tAt (e.position.x), vAt (e.position.y), dragMerged); dragMerged = true; return; }
    if (dragSeg >= 0)
    {
        // up bends it slow-then-fast for a rising line, fast-then-slow for a falling one (as it looks under the mouse)
        const bool rising = shape().pts[dragSeg + 1].v >= shape().pts[dragSeg].v;
        const float d = (dragFrom.y - e.position.y) / std::max (1.0f, a.getHeight()) * 2.0f;
        bendSegment (dragSeg, dragCurve0 + (rising ? -d : d), dragMerged);
        dragMerged = true;
        return;
    }
    if (dragStepIdx >= 0)
    {
        const int steps = modStepCount (md);
        const int i = juce::jlimit (0, steps - 1, (int) ((e.position.x - a.getX()) / (a.getWidth() / (float) steps)));
        setStep (i, vAt (e.position.y), true);
        return;
    }
    if (dragHandle >= 0)
    {
        const float dx = (e.position.x - dragFrom.x) / std::max (1.0f, a.getWidth());
        const float dy = (dragFrom.y - e.position.y) / std::max (1.0f, a.getHeight());
        dragFrom = e.position;
        dragEnvHandle (dragHandle, dx, dy, dragMerged);
        dragMerged = true;
    }
}

void ModGraph::mouseUp (const juce::MouseEvent&)
{
    drawing = false;
    dragPoint = dragSeg = dragHandle = dragStepIdx = -1;
}

void ModGraph::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! editsPoints() || (bankSource && freehand)) return;
    snapping = e.mods.isShiftDown() == bankSource;
    const int p = pointAt (e.position);
    if (p >= 0) removePoint (p);
    else addPoint (tAt (e.position.x), vAt (e.position.y));
}

void ModGraph::paint (juce::Graphics& g)
{
    namespace M = modern;
    const auto& T = M::live();
    const float px = Theme::px;
    const auto all = getLocalBounds().toFloat();
    const bool pol = bankSource && T.polar();
    if (pol) M::polar::graph (g, all, T, 8, 4); else M::paint::well (g, all, T, true);
    const auto a = plotArea();
    // the words along the top: what it is and how it runs
    juce::String head;
    if (gmode == Mode::Lfo)
        head = juce::String (md.x.drawn ? "DRAWN" : modParamText (ModSource::Lfo, 0, md.p)) + "  " + modParamText (md, 1)
             + (bankSource ? "" : md.x.oneShot ? "  ONE-SHOT" : md.p[3] > 0.5f ? "  RETRIG" : "  FREE");
    else if (gmode == Mode::Env)
        head = juce::String (bankSource ? "DAHDSR  " : "ADSR  ") + (md.p[5] > 0.5f ? "ONE-SHOT" : "GATE");
    else if (gmode == Mode::Mseg)
        head = "MSEG  " + juce::String (modParamText (ModSource::Mseg, 0, md.p)) + (md.p[2] > 0.5f ? "  LOOP" : md.p[3] > 0.5f ? "  RETRIG" : "  ONCE");
    else if (gmode == Mode::Steps)
        head = juce::String (modStepCount (md)) + " STEPS  " + modParamText (ModSource::Stepper, 0, md.p) + (md.x.oneShot ? "  ONE-SHOT" : md.p[3] > 0.5f ? "  RETRIG" : "");
    if (pol)
    {
        const auto kind = gmode == Mode::Lfo ? juce::String (md.x.drawn ? "DRAWN" : modParamText (ModSource::Lfo, 0, md.p)) + " / " + modParamText (md, 1) : juce::String (md.p[5] > 0.5f ? "DAHDSR / ONE-SHOT" : "DAHDSR / GATE");
        M::paint::text (g, title + juce::String::fromUTF8 (" \xc2\xb7 ") + kind, all.withHeight (T.s (18)).translated (T.s (8), T.s (5)), T.label (M::polar::css (12)), M::polar::col::of (0xaebcc9), juce::Justification::centredLeft);
    }
    else M::paint::text (g, head, all.withHeight (px * 7.0f).reduced (px * 3.0f, 0).translated (0, px * 1.0f), T.mono (px * 5.5f), T.muted, juce::Justification::centredLeft);
    if (gmode == Mode::None) return;
    // the grid: quarters across, the middle (bipolar) or the floor
    if (! pol) {
    g.setColour (T.grid.withAlpha (0.6f));
    for (int i = 1; i < 4; ++i) g.fillRect (a.getX() + a.getWidth() * i / 4.0f, a.getY(), 1.0f, a.getHeight());
    const bool bipolar = gmode == Mode::Lfo && ! md.x.unipolar;
    g.setColour (T.grid);
    if (bipolar) g.fillRect (a.getX(), a.getCentreY(), a.getWidth(), 1.0f);
    g.fillRect (a.getX(), a.getBottom() - 1.0f, a.getWidth(), 1.0f);
    }
    const auto colour = sourceColour.isTransparent() ? T.mod : sourceColour;
    if (gmode == Mode::Steps)
    {
        const int steps = modStepCount (md);
        const float w = a.getWidth() / (float) steps;
        for (int i = 0; i < steps; ++i)
        {
            auto cell = juce::Rectangle<float> (a.getX() + i * w, a.getY(), w, a.getHeight()).reduced (std::max (0.5f, w * 0.08f), 0);
            const float h = cell.getHeight() * modStepValue (md, i);
            const bool now = livePlaying && i == liveStep;
            g.setColour ((now ? T.accent : colour).withAlpha (now ? 1.0f : 0.75f));
            g.fillRect (cell.withTop (cell.getBottom() - h));
        }
        return;
    }
    if (drawn.size() >= 2)
    {
        juce::Path p;
        for (size_t i = 0; i < drawn.size(); ++i)
        {
            const auto pt = toLocal ((float) i / (float) (drawn.size() - 1), drawn[i]);
            if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        }
        if (! pol) M::paint::glowStroke (g, p, colour, T.s (1.5f), T.s (4.0f), 0.18f);
        g.setColour (colour);
        g.strokePath (p, juce::PathStrokeType (pol ? std::max (1.6f, T.s (2.2f)) : std::max (1.5f, px * 0.7f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    if (gmode == Mode::Env)
    {
        if (envOff >= 0.0f)
        {
            // where the note is let go in this picture (dashed)
            const float x = toLocal (envOff, 0).x;
            g.setColour (T.muted.withAlpha (0.7f));
            for (float y = a.getY(); y < a.getBottom(); y += px * 3.0f) g.fillRect (x, y, 1.0f, px * 1.5f);
            M::paint::text (g, "OFF", juce::Rectangle<float> (x + px, a.getY(), px * 14.0f, px * 6.0f), pol ? T.label (M::polar::css (11)) : T.mono (px * 4.5f), T.muted, juce::Justification::centredLeft);
        }
        const float sus = juce::jlimit (0.0f, 1.0f, md.p[2]);
        for (auto h : { toLocal (envA, 1.0f), toLocal (envD, sus), toLocal (envR, 0.0f) })
        {
            g.setColour (T.text); g.fillEllipse (juce::Rectangle<float> (px * 3.0f, px * 3.0f).withCentre (h));
            g.setColour (colour); g.drawEllipse (juce::Rectangle<float> (px * 3.0f, px * 3.0f).withCentre (h), std::max (1.0f, px * 0.5f));
        }
    }
    drawnPos = livePos;
    if (bankSource && gmode == Mode::Lfo && livePlaying && livePos >= 0.0f && drawn.size() >= 2)
    {
        // (PW.6) where it is now: the graph's columns begin at PHASE
        float t = livePos - md.p[4]; t -= std::floor (t);
        const auto at = toLocal (t, drawn[(size_t) juce::jlimit (0, (int) drawn.size() - 1, juce::roundToInt (t * (float) (drawn.size() - 1)))]);
        g.setColour (juce::Colour (0xffdcecff).withAlpha (0.7f)); g.fillRect (at.x, a.getY(), 1.2f, a.getHeight());
        g.setColour (juce::Colours::white); g.fillEllipse (juce::Rectangle<float> (px * 3.0f, px * 3.0f).withCentre (at));
    }
    if (editsPoints() && ! (bankSource && freehand))
    {
        for (int i = 0; i < shape().numPts; ++i)
        {
            const auto c = toLocal (shape().pts[i].t, shape().pts[i].v);
            const bool sus = gmode == Mode::Mseg && shape().sustainPt == i;
            const auto r = juce::Rectangle<float> (px * 3.4f, px * 3.4f).withCentre (c);
            g.setColour (sus ? T.accent : T.text); g.fillEllipse (r);
            g.setColour (colour); g.drawEllipse (r, std::max (1.0f, px * 0.5f));
            if (sus) M::paint::text (g, "S", r.translated (0, -px * 4.5f).expanded (px * 2.0f, 0), T.mono (px * 4.5f), T.accent, juce::Justification::centred);
        }
    }
}
} // namespace prv::ui
