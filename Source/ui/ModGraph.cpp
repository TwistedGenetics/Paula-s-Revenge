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
    const int divs[3] = { 8, 16, 32 };
    for (int k = 0; k < 3; ++k) gridKey[k].onClick = [this, d = divs[k]] { draw.grid = d; showDrawKeys(); if (onStatus) onStatus (juce::String (d) + " DIVISIONS TO THE CYCLE: ITS POINTS STAY WHERE THEY ARE"); if (onDrawEdit) onDrawEdit(); if (onDrawKeys) onDrawKeys(); };
    snapKey.onClick = [this] { draw.snap = ! draw.snap; showDrawKeys(); if (onStatus) onStatus (draw.snap ? "SNAP ON: POINTS YOU MOVE OR ADD GO TO THE GRID" : "SNAP OFF: POINTS GO ANYWHERE"); if (onDrawEdit) onDrawEdit(); if (onDrawKeys) onDrawKeys(); };
    snapLevelKey.onClick = [this] { draw.snapLevel = ! draw.snapLevel; showDrawKeys(); if (onStatus) onStatus (draw.snapLevel ? "Y SNAP ON: LEVELS IN EIGHTHS" : "Y SNAP OFF"); if (onDrawEdit) onDrawEdit(); if (onDrawKeys) onDrawKeys(); };
    for (auto* b : { &gridKey[0], &gridKey[1], &gridKey[2], &snapKey, &snapLevelKey })
    {
        b->setClickingTogglesState (false); b->setWantsKeyboardFocus (false); b->getProperties().set ("prvModern", true); b->getProperties().set ("prvTextH", modern::polar::css (13)); addChildComponent (*b);
    }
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
    showDrawKeys();
}

void ModGraph::clear()
{
    if (gmode == Mode::None && modIndex < 0) return;
    gmode = Mode::None; modIndex = -1; md = Modulator {}; drawn.clear(); envOff = -1.0f;
    showDrawKeys(); repaint();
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
    if (drawEditor())   // (PW.8 B: the scale at its left, the divisions under it)
    {
        const auto& T = modern::live();
        return getLocalBounds().toFloat().withTrimmedTop (toolsRow().getHeight() + T.s (12)).withTrimmedBottom (footRow().getHeight() + T.s (21)).withTrimmedLeft (T.s (42)).withTrimmedRight (T.s (13));
    }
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
            double ph = (double) i / (double) (n - 1) + (drawEditor() ? 0.0 : (double) md.p[4]);   // (DRAW: from its first point, where its points are; PHASE moves the marker)
            if (drawEditor()) { drawn[(size_t) i] = (float) modShapeAt (md.x, ph); continue; }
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
    const float r = drawEditor() ? modern::live().s (13) : Theme::px * 4.0f;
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
    if (drawEditor()) { drawDown (e); return; }
    snapping = e.mods.isShiftDown() == bankSource;
    dragPoint = dragSeg = dragHandle = dragStepIdx = -1;
    dragMerged = false;
    dragFrom = e.position;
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
    if (drawEditor()) { drawDrag (e); return; }
    snapping = e.mods.isShiftDown() == bankSource;
    const auto a = plotArea();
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
    freeDrawing = false; if (told.isNotEmpty()) { told.clear(); repaint(); }
    dragPoint = dragSeg = dragHandle = dragStepIdx = -1;
}

void ModGraph::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (drawEditor())
    {
        if (draw.free || e.mods.isPopupMenu() || ! plotArea().expanded (modern::live().s (6)).contains (e.position)) return;
        if (pointAt (e.position) >= 0) return;
        if (const int d = slopeAt (e.position); d >= 0) { bendSlope (d, 0.0f, false); return; }
        addDrawPoint (tAt (e.position.x), vAt (e.position.y)); return;
    }
    if (! editsPoints()) return;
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
    if (drawEditor()) { paintDraw (g); return; }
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
    if (editsPoints())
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

// ------------------------------------------------------------------------------------------------ (PW.8 B) a bank's DRAW 1-4
bool ModGraph::drawEditor() const { return bankSource && gmode == Mode::Lfo && md.x.drawn && md.x.numPts >= 2 && modern::live().polar(); }

// the engine's curve is slow-then-fast above 0, whichever way the slope runs; what is seen is the opposite on a rising slope
float ModGraph::bendOf (const ModExt& x, int i) { return i < 0 || i + 1 >= x.numPts ? 0.0f : x.pts[i + 1].v >= x.pts[i].v ? 0.0f - x.pts[i].curve : x.pts[i].curve; }
void ModGraph::setBend (ModExt& x, int i, float b)
{
    if (i < 0 || i + 1 >= x.numPts) return;
    b = juce::jlimit (-1.0f, 1.0f, b); if (std::abs (b) < 0.005f) b = 0.0f;   // (0 is exactly straight)
    x.pts[i].curve = b == 0.0f ? 0.0f : x.pts[i + 1].v >= x.pts[i].v ? -b : b;
}
bool ModGraph::slopeFlat (int i) const { return i < 0 || i + 1 >= shape().numPts || std::abs (shape().pts[i + 1].v - shape().pts[i].v) < 0.001f; }

juce::Point<float> ModGraph::diamondPos (int i) const
{
    const float t = (shape().pts[i].t + shape().pts[i + 1].t) * 0.5f;
    return toLocal (t, (float) modShapeAt (shape(), t));
}
int ModGraph::slopeAt (juce::Point<float> p) const
{
    if (! drawEditor()) return -1;
    int best = -1; float bestD = modern::live().s (13); bestD *= bestD;
    for (int i = 0; i + 1 < shape().numPts; ++i)
        if (! slopeFlat (i) && shape().pts[i + 1].t - shape().pts[i].t > 0.006f)
            if (const float d = diamondPos (i).getDistanceSquaredFrom (p); d <= bestD) { bestD = d; best = i; }
    return best;
}
void ModGraph::pickSlope (int i)
{
    i = juce::jlimit (0, std::max (0, shape().numPts - 2), i);
    if (i == draw.slope) return;
    draw.slope = i; repaint(); if (onDrawEdit) onDrawEdit();
}
void ModGraph::bendSlope (int i, float b, bool merge)
{
    if (! drawEditor() || slopeFlat (i)) return;
    pickSlope (i);
    edit ("LFO CURVE", merge, [i, b] (Modulator& m) { setBend (m.x, i, b); });
    if (onDrawEdit) onDrawEdit();
}

int ModGraph::addDrawPoint (float t, float v)
{
    if (! drawEditor()) return -1;
    const auto& x = shape(); const int n = x.numPts;
    t = snappedT (t); v = snappedV (v);
    if (n >= maxPoints()) { if (onStatus) onStatus (juce::String (maxPoints()) + " POINTS ALREADY - REMOVE ONE FIRST"); return -1; }
    int at = 1; while (at < n && x.pts[at].t <= t) ++at;
    if (at >= n || t - x.pts[at - 1].t < 1e-4f || x.pts[at].t - t < 1e-4f) return -1;   // (one point a place)
    edit ("LFO POINT ADDED", false, [at, t, v] (Modulator& m)
    {
        auto& s = m.x; if (s.numPts >= kModPoints) return;
        // each side keeps its share of the slope's bend (a point put on the line leaves the line as it was)
        const float c = s.pts[at - 1].curve, part = (t - s.pts[at - 1].t) / (s.pts[at].t - s.pts[at - 1].t);
        for (int i = s.numPts; i > at; --i) s.pts[i] = s.pts[i - 1];
        s.pts[at] = { t, v, c * (1.0f - part) }; s.pts[at - 1].curve = c * part;
        ++s.numPts;
    });
    draw.slope = std::min (at - 1, shape().numPts - 2); repaint(); if (onDrawEdit) onDrawEdit();
    return at;
}

void ModGraph::placeDrawPoint (int i, float t, float v, bool merge)
{
    const auto& x = shape(); const int n = x.numPts;
    if (! drawEditor() || i < 0 || i >= n) return;
    if (! merge) { pointBends[0] = bendOf (x, i - 1); pointBends[1] = bendOf (x, i); }
    t = snappedT (t); v = snappedV (v);
    if (i == 0) t = 0.0f; else if (i == n - 1) t = 1.0f;
    else
    {
        const float lo = x.pts[i - 1].t, hi = x.pts[i + 1].t, least = std::min (0.002f, (hi - lo) * 0.25f);
        if (draw.snap) { if (t <= lo + 1e-4f || t >= hi - 1e-4f) t = x.pts[i].t; }   // (no room on the grid there: it stays in time)
        else t = juce::jlimit (lo + least, hi - least, t);
    }
    if (merge && t == x.pts[i].t && v == x.pts[i].v) return;
    edit ("LFO POINT", merge, [i, t, v, b0 = pointBends[0], b1 = pointBends[1]] (Modulator& m)
    {
        auto& s = m.x; if (i >= s.numPts) return;
        s.pts[i].t = t; s.pts[i].v = v;
        setBend (s, i - 1, b0); setBend (s, i, b1);   // (a slope that turned over still bends the way it did)
    });
}

void ModGraph::drawLine (float t0, float v0, float t1, float v1, bool merge)
{
    if (! drawEditor()) return;
    t0 = juce::jlimit (0.0f, 1.0f, t0); t1 = juce::jlimit (0.0f, 1.0f, t1);
    if (! draw.snap) { drawFreely (t0, v0, t1, v1, merge); return; }
    struct At { float t, v; };
    std::vector<At> put;
    auto level = [&] (float t) { return snappedV (std::abs (t1 - t0) < 1e-6f ? v1 : v0 + (v1 - v0) * juce::jlimit (0.0f, 1.0f, (t - t0) / (t1 - t0))); };
    // the places the pencil went over: every division (SNAP on; with it off, drawFreely)
    const int steps = draw.grid;
    const int a = juce::roundToInt (t0 * (float) steps), b = juce::roundToInt (t1 * (float) steps);
    for (int k = std::min (a, b); k <= std::max (a, b); ++k) { const float t = (float) k / (float) steps; put.push_back ({ t, k == b ? snappedV (v1) : level (t) }); }
    const float lo = std::min (t0, t1), hi = std::max (t0, t1);
    bool full = false;
    edit ("LFO DRAWN", merge, [&, put, lo, hi] (Modulator& m)
    {
        auto& s = m.x;
        for (int i = 0; i < s.numPts; ++i) if (s.pts[i].t > lo && s.pts[i].t < hi) s.pts[i].v = level (s.pts[i].t);   // (points already there: kept, on the line drawn over them)
        for (const auto& q : put)
        {
            int at = 0; while (at < s.numPts && s.pts[at].t < q.t - 1e-4f) ++at;
            if (at < s.numPts && std::abs (s.pts[at].t - q.t) <= 1e-4f) { s.pts[at].v = q.v; continue; }
            if (s.numPts >= kModPoints) { full = true; continue; }   // (R01: no room for this one; no other point is moved for it)
            for (int i = s.numPts; i > at; --i) s.pts[i] = s.pts[i - 1];
            s.pts[at] = { q.t, q.v, 0.0f }; ++s.numPts;
            if (at > 0 && at + 1 < s.numPts) { const float c = s.pts[at - 1].curve, part = (q.t - s.pts[at - 1].t) / (s.pts[at + 1].t - s.pts[at - 1].t); s.pts[at - 1].curve = c * part; s.pts[at].curve = c * (1.0f - part); }   // (as a point added)
        }
        for (int i = 0; i + 1 < s.numPts; ++i) if (s.pts[i].t >= put.front().t - 1e-4f && s.pts[i + 1].t <= put.back().t + 1e-4f) s.pts[i].curve = 0.0f;   // (what was drawn is straight from place to place; the rest as it was)
    });
    if (full && onStatus) onStatus (juce::String (kModPoints) + " POINTS, THE MOST A SHAPE HOLDS: TAKE SOME OUT TO DRAW MORE");
    draw.slope = slopePicked(); if (onDrawEdit) onDrawEdit();
}

// (PW.8 review R01) SNAP off: the points are places the hand really was - never a grid (it was 63 even steps, with SNAP off too). The whole
// stroke is kept while it is drawn; what goes into the shape is the part of it that matters, within what a shape holds: a place on the line
// between its neighbours is left out, and when there are still too many, the ones that bend the line least go first. Points outside the
// stretch drawn are never touched, and each drag starts again from the shape as it was, so nothing wears away on the way
void ModGraph::drawFreely (float t0, float v0, float t1, float v1, bool merge)
{
    constexpr float same = 1.0e-4f;
    v0 = snappedV (v0); v1 = snappedV (v1);
    if (! merge || stroke.empty()) { strokeBase = shape(); stroke.assign (1, { t0, v0, 0.0f }); }
    // back over itself: what the pencil passes again is drawn again
    const float lo = std::min (t0, t1), hi = std::max (t0, t1);
    stroke.erase (std::remove_if (stroke.begin(), stroke.end(), [&] (const ModPoint& p) { return (p.t > lo + same && p.t < hi - same) || std::abs (p.t - t1) <= same; }), stroke.end());
    stroke.insert (std::upper_bound (stroke.begin(), stroke.end(), t1, [] (float t, const ModPoint& p) { return t < p.t; }), { t1, v1, 0.0f });

    const auto& b = strokeBase; const float from = stroke.front().t, to = stroke.back().t;
    std::vector<ModPoint> before, after;
    for (int i = 0; i < b.numPts; ++i) if (b.pts[i].t < from - same) before.push_back (b.pts[i]); else if (b.pts[i].t > to + same) after.push_back (b.pts[i]);
    const int room = kModPoints - (int) (before.size() + after.size());
    if (room < std::min (2, (int) stroke.size())) { if (onStatus) onStatus (juce::String (kModPoints) + " POINTS ALREADY, ALL OUTSIDE WHAT YOU DRAW - REMOVE SOME FIRST"); return; }
    // how much each place matters: how far the line would go from it if it were left out (Douglas-Peucker, each no more than the one it is under)
    std::vector<float> matters (stroke.size(), 2.0f);
    std::function<void (size_t, size_t, float)> split = [&] (size_t a, size_t c, float most)
    {
        if (c <= a + 1) return;
        size_t at = a + 1; float far = -1.0f;
        for (size_t k = a + 1; k < c; ++k)
        {
            const float on = stroke[a].v + (stroke[c].v - stroke[a].v) * (stroke[k].t - stroke[a].t) / (stroke[c].t - stroke[a].t), d = std::abs (stroke[k].v - on);
            if (d > far) { far = d; at = k; }
        }
        matters[at] = std::min (most, far); split (a, at, matters[at]); split (at, c, matters[at]);
    };
    split (0, stroke.size() - 1, 1.0f);
    float least = std::max (0.004f, 1.25f / std::max (1.0f, plotArea().getHeight()));   // (the steps of the screen's own pixels are not the hand's)
    if (auto order = matters; (int) order.size() > room) { std::nth_element (order.begin(), order.begin() + room, order.end(), std::greater<float>()); least = std::max (least, order[(size_t) room]); }
    std::vector<ModPoint> out = before;
    // the slopes at both ends of the stretch keep their share of the bend they had, as when a point is added on them
    auto shareOf = [&] (float t, bool leftPart) { for (int i = 0; i + 1 < b.numPts; ++i) if (b.pts[i].t <= t && b.pts[i + 1].t >= t) { const float part = (t - b.pts[i].t) / std::max (1.0e-6f, b.pts[i + 1].t - b.pts[i].t); return b.pts[i].curve * (leftPart ? part : 1.0f - part); } return 0.0f; };
    if (! out.empty()) out.back().curve = shareOf (from, true);
    for (size_t k = 0; k < stroke.size(); ++k) if (matters[k] > least || k == 0 || k + 1 == stroke.size()) out.push_back (stroke[k]);
    if (! after.empty()) { out.back().curve = shareOf (to, false); out.insert (out.end(), after.begin(), after.end()); }
    if (out.size() < 2 || (int) out.size() > kModPoints) return;   // (can't be: a shape keeps its two ends)
    edit ("LFO DRAWN", merge, [out] (Modulator& m) { auto& s = m.x; for (auto& p : s.pts) p = ModPoint {}; s.numPts = 0; for (const auto& p : out) s.pts[s.numPts++] = p; });
    draw.slope = slopePicked(); if (onDrawEdit) onDrawEdit();
}

juce::StringArray ModGraph::shapeNames() { return { "TRIANGLE", "RAMP UP", "RAMP DOWN", "PULSE", "STEPS" }; }
void ModGraph::presetShape (ModExt& x, int which)
{
    modDefaultShape (x, ModSource::Lfo); x.sustainPt = -1; x.smooth = false;
    auto set = [&] (std::initializer_list<ModPoint> p) { for (auto& q : x.pts) q = ModPoint {}; x.numPts = 0; for (const auto& q : p) x.pts[x.numPts++] = q; };
    const float e = 1.0f / 32.0f;   // (an edge is one division of 32 wide: no click)
    if (which == 1) set ({ { 0, 0, 0 }, { 1, 1, 0 } });
    if (which == 2) set ({ { 0, 1, 0 }, { 1, 0, 0 } });
    if (which == 3) set ({ { 0, 0, 0 }, { 0.25f, 0, 0 }, { 0.25f + e, 1, 0 }, { 0.75f, 1, 0 }, { 0.75f + e, 0, 0 }, { 1, 0, 0 } });
    if (which == 4) set ({ { 0, 0.15f, 0 }, { 0.25f - e, 0.15f, 0 }, { 0.25f, 0.35f, 0 }, { 0.5f - e, 0.35f, 0 }, { 0.5f, 0.7f, 0 }, { 0.75f - e, 0.7f, 0 }, { 0.75f, 0.4f, 0 }, { 1.0f - e, 0.4f, 0 }, { 1, 0.15f, 0 } });
}
int ModGraph::presetOf (const ModExt& x)
{
    if (x.smooth) return -1;
    for (int k = 0; k < shapeNames().size(); ++k)
    {
        ModExt p; presetShape (p, k); bool same = p.numPts == x.numPts;
        for (int i = 0; same && i < p.numPts; ++i) same = p.pts[i] == x.pts[i];
        if (same) return k;
    }
    return -1;
}

juce::Rectangle<float> ModGraph::toolsRow() const { return getLocalBounds().toFloat().withHeight (modern::live().s (31)); }
juce::Rectangle<float> ModGraph::footRow() const { const auto r = getLocalBounds().toFloat(); return r.withTop (r.getBottom() - (r.getHeight() < modern::live().s (150) ? 0.0f : modern::live().s (21))); }

void ModGraph::showDrawKeys()
{
    const bool on = drawEditor(); const int divs[3] = { 8, 16, 32 };
    snapKey.setButtonText (draw.snap ? "SNAP ON" : "SNAP OFF"); snapLevelKey.setButtonText (draw.snapLevel ? "Y SNAP ON" : "Y SNAP OFF");
    snapKey.setToggleState (draw.snap, juce::dontSendNotification); snapLevelKey.setToggleState (draw.snapLevel, juce::dontSendNotification);
    for (int k = 0; k < 3; ++k) gridKey[k].setToggleState (draw.grid == divs[k], juce::dontSendNotification);
    const auto& T = modern::live(); auto r = toolsRow().reduced (T.s (6), T.s (4));
    for (auto* b : { &snapLevelKey, &snapKey, &gridKey[2], &gridKey[1], &gridKey[0] })
    {
        const juce::String widest = b == &snapLevelKey ? "Y SNAP OFF" : b == &snapKey ? "SNAP OFF" : "16";
        b->setVisible (on); b->setBounds (r.removeFromRight (modern::polar::wordsW (T, widest, 13) + T.s (15)).toNearestInt());
        r.removeFromRight (b == &snapKey ? T.s (15) : T.s (4));
    }
    if (on) repaint();
}

void ModGraph::resized() { rebuild(); showDrawKeys(); }

bool ModGraph::drawDown (const juce::MouseEvent& e)
{
    dragPoint = dragSeg = -1; dragMerged = false; freeDrawing = false; dragFrom = e.position;
    if (! plotArea().expanded (modern::live().s (14)).contains (e.position)) return false;
    const int p = pointAt (e.position), d = p >= 0 ? -1 : slopeAt (e.position);
    if (e.mods.isPopupMenu())
    {
        if (p > 0 && p < shape().numPts - 1)
        {
            edit ("LFO POINT REMOVED", false, [p] (Modulator& m) { auto& s = m.x; for (int k = p; k + 1 < s.numPts; ++k) s.pts[k] = s.pts[k + 1]; s.pts[s.numPts - 1] = ModPoint {}; --s.numPts; s.pts[p - 1].curve = 0.0f; });   // (the slope over the gap: straight)
            draw.slope = std::min (p - 1, shape().numPts - 2); if (onDrawEdit) onDrawEdit();
        }
        else if (d >= 0) bendSlope (d, 0.0f, false);
        else if (p < 0) showPointMenu (-1);
        return true;
    }
    if (draw.free) { freeDrawing = true; drawLine (tAt (e.position.x), vAt (e.position.y), tAt (e.position.x), vAt (e.position.y), false); return true; }
    if (p >= 0) { dragPoint = p; pickSlope (std::min (p, shape().numPts - 2)); }
    else if (d >= 0) { dragSeg = d; pickSlope (d); }
    return p >= 0 || d >= 0;
}

void ModGraph::drawDrag (const juce::MouseEvent& e)
{
    const float t = tAt (e.position.x), v = vAt (e.position.y);
    auto pct = [this] (float u) { const int n = juce::roundToInt ((md.x.unipolar ? u : u * 2.0f - 1.0f) * 100.0f); return (n > 0 ? "+" : "") + juce::String (n) + "%"; };
    const auto dot = juce::String::fromUTF8 (" \xc2\xb7 ");
    if (freeDrawing) { drawLine (tAt (dragFrom.x), vAt (dragFrom.y), t, v, true); dragFrom = e.position; return; }
    if (dragPoint >= 0)
    {
        placeDrawPoint (dragPoint, t, v, dragMerged); dragMerged = true;
        const auto& q = shape().pts[dragPoint];
        told = "POINT " + juce::String (dragPoint + 1) + dot + juce::String (q.t * (float) draw.grid, draw.snap ? 0 : 2) + "/" + juce::String (draw.grid) + dot + pct (q.v); repaint(); return;
    }
    if (dragSeg >= 0)
    {
        // the diamond goes with the hand: the bend whose middle is at that level, by the engine's own curve
        const auto& a = shape().pts[dragSeg]; const auto& b = shape().pts[dragSeg + 1];
        ModExt two; two.numPts = 2; two.smooth = shape().smooth; two.pts[0] = { 0, a.v, 0 }; two.pts[1] = { 1, b.v, 0 };
        float lo = -1.0f, hi = 1.0f;
        for (int k = 0; k < 22; ++k) { const float mid = (lo + hi) * 0.5f; setBend (two, 0, mid); if ((float) modShapeAt (two, 0.5) < v) lo = mid; else hi = mid; }
        float bend = std::round ((lo + hi) * 50.0f) / 100.0f;
        bendSlope (dragSeg, bend, dragMerged); dragMerged = true;
        told = "SLOPE " + juce::String (dragSeg + 1) + dot + (bend > 0 ? "+" : "") + juce::String (juce::roundToInt (bend * 100.0f)) + "%"; repaint();
    }
}

void ModGraph::mouseMove (const juce::MouseEvent& e)
{
    if (! drawEditor()) return;
    const auto a = plotArea(); const bool in = a.contains (e.position);
    setMouseCursor (! in ? juce::MouseCursor::NormalCursor : draw.free ? juce::MouseCursor::CrosshairCursor : pointAt (e.position) >= 0 ? juce::MouseCursor::DraggingHandCursor : slopeAt (e.position) >= 0 ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::CrosshairCursor);
    const float t = in && draw.snap ? snappedT (tAt (e.position.x)) : -1.0f;
    if (t != hoverT) { hoverT = t; repaint(); }
}
void ModGraph::mouseExit (const juce::MouseEvent&) { if (hoverT >= 0.0f) { hoverT = -1.0f; repaint(); } }

void ModGraph::paintDraw (juce::Graphics& g)
{
    namespace M = modern; namespace P = M::polar;
    const auto& T = M::live(); const auto all = getLocalBounds().toFloat(), a = plotArea(), top = toolsRow(), foot = footRow();
    const auto colour = sourceColour.isTransparent() ? T.mod : sourceColour;
    const auto dot = juce::String::fromUTF8 (" \xc2\xb7 ");
    auto put = [&] (const juce::String& s, juce::Rectangle<float> r, float px, juce::Colour c, juce::Justification j) { M::paint::text (g, s, r, T.label (P::css (px)), c, j); };
    P::graph (g, all, T, 1, 1);
    {
        juce::Graphics::ScopedSaveState keep (g); juce::Path clip; clip.addRoundedRectangle (all.reduced (1.0f), T.s (3)); g.reduceClipRegion (clip);
        g.setColour (P::col::of (0x1b2530)); g.fillRect (top); g.setColour (P::col::of (0x394654)); g.fillRect (top.withTop (top.getBottom() - 1.0f));
        if (! foot.isEmpty()) { g.setColour (P::col::of (0x18212b)); g.fillRect (foot); g.setColour (P::col::of (0x33424e)); g.fillRect (foot.withHeight (1.0f)); }
    }
    const float word = P::wordsW (T, "CYCLE GRID", 11), keys = (float) gridKey[0].getX() - T.s (6);
    put (title + dot + modParamText (md, 1), top.withTrimmedLeft (T.s (8)).withRight (keys - word - T.s (4)), 13, colour, juce::Justification::centredLeft);
    put ("CYCLE GRID", top.withLeft (keys - word - 2.0f).withRight (keys), 11, P::col::of (0xaebdca), juce::Justification::centredRight);
    g.setColour (P::col::of (0x445261)); g.fillRect ((float) snapKey.getX() - T.s (8), top.getCentreY() - T.s (9), 1.0f, T.s (18));
    // the divisions of the cycle: its quarters strongest, their halves, then the rest - numbered as far as there is room
    g.setColour (P::col::graph); g.fillRect (a);
    const int n = draw.grid, every = std::max (1, (int) std::ceil ((float) n / (a.getWidth() / T.s (27))));
    int step = 1; while (step < every) step *= 2;
    for (int i = 0; i <= n; ++i)
    {
        const float x = a.getX() + a.getWidth() * (float) i / (float) n; const bool major = i % (n / 4) == 0, mid = i % (n / 8) == 0;
        g.setColour (P::col::of (major ? 0x4a6373 : mid ? 0x30424f : 0x24323e)); const float w = major ? std::max (1.0f, T.s (1.6f)) : 1.0f; g.fillRect (x - w * 0.5f, a.getY(), w, a.getHeight());
        if (i % step == 0) put (juce::String (i), juce::Rectangle<float> (T.s (30), T.s (16)).withCentre ({ x, a.getBottom() + T.s (11) }), 12, P::col::of (major ? 0xaec3d2 : 0x7f95a5), juce::Justification::centred);
    }
    for (int i = 0; i <= 8; ++i)
    {
        const float y = a.getBottom() - a.getHeight() * (float) i / 8.0f, w = i == 4 ? std::max (1.0f, T.s (1.5f)) : 1.0f;
        g.setColour (P::col::of (i == 4 ? 0x496472 : i % 2 == 0 ? 0x344552 : 0x222f3c)); g.fillRect (a.getX(), y - w * 0.5f, a.getWidth(), w);
        if (i % 2 == 0 && (i % 4 == 0 || a.getHeight() > T.s (64))) put (juce::String (md.x.unipolar ? i * 125 / 10 : (i - 4) * 25) + "%", { a.getX() - T.s (43), y - T.s (8), T.s (36), T.s (16) }, 12, P::col::of (0x9fb2c1), juce::Justification::centredRight);
    }
    g.setColour (P::col::of (0x52606b)); g.drawRect (a, 1.0f);
    if (hoverT >= 0.0f && ! livePlaying) { g.setColour (colour.withAlpha (0.45f)); const float x = toLocal (hoverT, 0).x; for (float y = a.getY(); y < a.getBottom(); y += 6.0f) g.fillRect (x, y, 1.0f, 3.0f); }
    // the line, as the engine reads it: each slope from its own points
    const auto& x = shape(); const int sel = slopePicked();
    auto slope = [&] (juce::Path& p, int i, bool start)
    {
        const auto& u = x.pts[i]; const auto& w = x.pts[i + 1];
        if (start) p.startNewSubPath (toLocal (u.t, u.v)); else p.lineTo (toLocal (u.t, u.v));
        const int parts = x.smooth || u.curve != 0.0f ? juce::jlimit (4, 48, (int) ((w.t - u.t) * a.getWidth() / 3.0f)) : 1;
        for (int k = 1; k < parts; ++k) { const float t = u.t + (w.t - u.t) * (float) k / (float) parts; p.lineTo (toLocal (t, (float) modShapeAt (x, t))); }
        p.lineTo (toLocal (w.t, w.v));
    };
    {
        juce::Path fill; fill.startNewSubPath (a.getX(), a.getBottom()); for (int i = 0; i + 1 < x.numPts; ++i) slope (fill, i, false); fill.lineTo (a.getRight(), a.getBottom()); fill.closeSubPath();
        g.setGradientFill (juce::ColourGradient (colour.withAlpha (0.20f), 0, a.getY(), colour.withAlpha (0.02f), 0, a.getBottom(), false)); g.fillPath (fill);
        juce::Path line; for (int i = 0; i + 1 < x.numPts; ++i) slope (line, i, i == 0);
        g.setColour (colour); g.strokePath (line, juce::PathStrokeType (std::max (1.5f, T.s (1.9f)), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        juce::Path one; slope (one, sel, true);
        g.setColour (colour.withAlpha (0.22f)); g.strokePath (one, juce::PathStrokeType (T.s (7), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (colour); g.strokePath (one, juce::PathStrokeType (std::max (2.0f, T.s (2.9f)), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    for (int i = 0; i + 1 < x.numPts; ++i)
    {
        if (slopeFlat (i) || x.pts[i + 1].t - x.pts[i].t <= 0.006f) continue;
        const auto c = diamondPos (i); const float r = T.s (i == sel ? 6.5f : 5.5f);
        juce::Path d; d.addQuadrilateral (c.x, c.y - r, c.x + r, c.y, c.x, c.y + r, c.x - r, c.y);
        g.setColour (i == sel ? P::col::of (0xdcfff8) : P::col::of (0x15313a)); g.fillPath (d); g.setColour (colour); g.strokePath (d, juce::PathStrokeType (std::max (1.2f, T.s (1.5f))));
    }
    for (int i = 0; i < x.numPts; ++i)
    {
        const float d = T.s (x.numPts > 40 ? 8.0f : 11.6f); const auto r = juce::Rectangle<float> (d, d).withCentre (pointPos (i));
        g.setColour (P::col::of (0xd9fff7)); g.fillEllipse (r); g.setColour (colour); g.drawEllipse (r, std::max (1.4f, T.s (2)));
    }
    drawnPos = livePos;
    if (livePlaying && livePos >= 0.0f)
    {
        const float t = livePos - std::floor (livePos); const auto at = toLocal (t, (float) modShapeAt (x, t));   // (where the engine is in the shape, PHASE included)
        g.setColour (juce::Colour (0xffdcecff).withAlpha (0.7f)); g.fillRect (at.x, a.getY(), 1.2f, a.getHeight());
        g.setColour (juce::Colours::white); g.fillEllipse (juce::Rectangle<float> (T.s (8), T.s (8)).withCentre (at));
    }
    if (foot.isEmpty()) return;
    auto f = foot.reduced (T.s (8), 0);
    {
        const auto c = P::col::of (0xa1b3c3); auto m = f.removeFromLeft (T.s (15));
        const auto r = juce::Rectangle<float> (T.s (9), T.s (9)).withCentre ({ m.getX() + T.s (5), m.getCentreY() }); g.setColour (P::col::of (0xdaf7ef)); g.fillEllipse (r); g.setColour (colour); g.drawEllipse (r, std::max (1.2f, T.s (1.8f)));
        put ("POINT", f.removeFromLeft (P::wordsW (T, "POINT", 12) + T.s (10)), 12, c, juce::Justification::centredLeft);
        m = f.removeFromLeft (T.s (17)); const juce::Point<float> q { m.getX() + T.s (6), m.getCentreY() }; const float h = T.s (5.5f); juce::Path d; d.addQuadrilateral (q.x, q.y - h, q.x + h, q.y, q.x, q.y + h, q.x - h, q.y); g.setColour (colour); g.strokePath (d, juce::PathStrokeType (std::max (1.0f, T.s (1.3f))));
        put ("CURVE HANDLE", f.removeFromLeft (P::wordsW (T, "CURVE HANDLE", 12) + T.s (8)), 12, c, juce::Justification::centredLeft);
        put (told.isNotEmpty() ? told : juce::String (n) + " DIVISIONS PER CYCLE", f, 12, told.isNotEmpty() ? P::col::of (0xd9fff7) : c, juce::Justification::centredRight);
    }
}
} // namespace prv::ui
