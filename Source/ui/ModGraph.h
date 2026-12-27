// Paula's Revenge - (Test Build 6, WP8) a modulator's graph on a device modulation panel (POLAR): what the engine does, drawn
// from the engine's own functions (never a separate drawing of it), and edited in place:
//  - LFO: one cycle of its wave (modLfoWave / modLfoFinish); a DRAWN wave's points dragged, added, removed, bent
//  - ENV: its ADSR as ModEngine runs it (modPreview: a note held, then let go), handles for ATTACK, DECAY + SUSTAIN, RELEASE
//  - MSEG: its points (up to 16, kept in order, the first at the start and the last at the end), bends, the SUSTAIN point
//  - STEPPER: its 1-32 steps, drawn with the mouse, the one playing lit
// Edits go through onEdit (an undo step per gesture: merge = false on the first call, true for the rest of the drag).
// Nothing repaints unless something it shows changed (tick).
#pragma once

#include <JuceHeader.h>
#include "../engine/ModTypes.h"
#include "Widgets.h"
#include <functional>
#include <vector>

namespace prv::ui
{
class ModGraph : public juce::Component
{
public:
    ModGraph();
    enum class Mode { None, Lfo, Env, Mseg, Steps };
    // the modulator shown (a copy is kept for drawing), its number, the song's tempo (synced times) and whether it is shown
    // as able to swing both ways
    void show (const Modulator& md, int index, double bpm);
    void clear();
    Mode mode() const { return gmode; }
    int  index() const { return modIndex; }
    // live values from the engine (the page's timer): a STEPPER's step, the output; repaints only on a change
    void tick (int step, float out, bool playing);

    std::function<void (const juce::String& label, bool merge, std::function<void (Modulator&)> fn)> onEdit;
    std::function<void (const juce::String&)> onStatus;

    // ---- editing, as the mouse does it (public for tests); positions 0 .. 1 across, levels 0 .. 1 up
    bool editsPoints() const;                       // MSEG, or an LFO's DRAWN wave
    int  pointAt (juce::Point<float> local) const;  // a point under the mouse (-1 none)
    int  addPoint (float t, float v);               // in order; the new point's number, -1 when there are 16 or it can't go there
    bool removePoint (int i);                       // not the first or the last
    void movePoint (int i, float t, float v, bool merge);   // kept between its neighbours; the first stays at 0, the last at 1
    void bendSegment (int i, float curve, bool merge);       // the line from point i to the next (-1 .. 1)
    void setSustain (int i);                        // MSEG: the point it holds at (-1 none)
    void resetShape();                              // its default shape again
    void setStep (int step, float v, bool merge);   // STEPPER
    void dragEnvHandle (int handle, float dx01, float dy01, bool merge);   // 0 ATTACK, 1 DECAY / SUSTAIN, 2 RELEASE
    static float snapT (float t) { return std::round (t * 16.0f) / 16.0f; }   // positions to sixteenths
    static float snapV (float v) { return std::round (v * 8.0f) / 8.0f; }     // levels to eighths
    // (PW.6) a bank's source: up to 64 points, placed freely (SHIFT snaps), FREEHAND drawing, its own colour, a marker where it is now
    bool bankSource = false;
    juce::String title;                             // (PW.7) the source's name, along its top
    juce::Colour sourceColour { 0x00000000 };
    float livePos = -1.0f;
    int maxPoints() const { return bankSource ? kModPoints : kModPointsPool; }
    // (PW.8 B, docs/design/approved-polar-draw-lfo-2026-12-26) a bank's DRAW 1-4: a grid over the cycle, SNAP in time and in level, a bend of its
    // own for every slope, FREE DRAW. DrawEdit is how the source is being edited - this computer's, never the song's: nothing in it changes a
    // point or the sound. A bend is as it looks: + up, - down, whichever way the slope runs (the engine's curve is slow-then-fast: bendOf)
    struct DrawEdit { int grid = 16; bool snap = true, snapLevel = false, free = false; int slope = 0; };
    DrawEdit draw;
    std::function<void()> onDrawKeys;               // (R04) the grid or a snap key pressed by hand: remembered
    std::function<void()> onDrawEdit;               // DrawEdit changed here (the slope picked, a grid or snap key)
    bool drawEditor() const;                        // the DRAW editor is what is shown
    static float bendOf (const ModExt&, int slope);
    static void  setBend (ModExt&, int slope, float bend);
    bool  slopeFlat (int slope) const;
    float slopeBend() const { return bendOf (shape(), slopePicked()); }
    int   slopePicked() const { return juce::jlimit (0, std::max (0, shape().numPts - 2), draw.slope); }
    int   numPoints() const { return shape().numPts; }
    void  pickSlope (int slope);
    void  bendSlope (int slope, float bend, bool merge);
    int   slopeAt (juce::Point<float> local) const; // a slope's diamond under the mouse (-1 none)
    juce::Point<float> pointPos (int i) const { return toLocal (shape().pts[i].t, shape().pts[i].v); }
    juce::Point<float> diamondPos (int slope) const;
    int   addDrawPoint (float t, float v);          // as a double-click: snapped, in order, one a place; its slope keeps its line's bend on both sides
    void  placeDrawPoint (int i, float t, float v, bool merge);   // as a drag: the ends stay at 0 and 1, never past a neighbour, its slopes' bends as they were
    void  drawFreely (float t0, float v0, float t1, float v1, bool merge);   // (R01) SNAP off: the hand's own places
    ModExt strokeBase; std::vector<ModPoint> stroke;   // (R01) the shape before this stroke, and where the pencil has been
    void  drawLine (float t0, float v0, float t1, float v1, bool merge);   // FREE DRAW over that stretch
    float snappedT (float t) const { return draw.snap ? std::round (juce::jlimit (0.0f, 1.0f, t) * (float) draw.grid) / (float) draw.grid : juce::jlimit (0.0f, 1.0f, t); }
    float snappedV (float v) const { return draw.snapLevel ? std::round (juce::jlimit (0.0f, 1.0f, v) * 8.0f) / 8.0f : juce::jlimit (0.0f, 1.0f, v); }
    static juce::StringArray shapeNames();          // SHAPE's drawn starting points
    static void presetShape (ModExt&, int which);
    static int  presetOf (const ModExt&);           // -1: a shape of its own
    PixButton gridKey[3] { PixButton ("8", true), PixButton ("16", true), PixButton ("32", true) }, snapKey { "SNAP ON", true }, snapLevelKey { "Y SNAP OFF", true };
    bool snapping = true;                           // (Shift held while dragging: free)

    // what is drawn (tests): the curve's values across the graph (0 .. 1 up), and the ENV preview's note-off point (0 .. 1)
    const std::vector<float>& curve() const { return drawn; }
    float noteOffAt() const { return envOff; }
    juce::Rectangle<float> plotArea() const;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

private:
    Mode gmode = Mode::None;
    Modulator md;
    int modIndex = -1;
    double tempo = 120.0;
    std::vector<float> drawn;      // the curve, one value per column
    float envOff = -1.0f;          // ENV: where the note ends in the preview (0 .. 1), -1 none
    float envA = 0, envD = 0, envR = 0;   // ENV: where the attack, decay and release end (0 .. 1 across)
    float drawnPos = -1.0f;
    int liveStep = -1; float liveOut = 0; bool livePlaying = false;
    // the drag
    int dragPoint = -1, dragSeg = -1, dragHandle = -1, dragStepIdx = -1;
    bool dragMerged = false;
    juce::Point<float> dragFrom;
    float dragCurve0 = 0;
    void rebuild();                // the curve again from the engine's functions
    juce::Point<float> toLocal (float t, float v) const;
    float tAt (float x) const;
    float vAt (float y) const;
    void edit (const juce::String& label, bool merge, std::function<void (Modulator&)> fn);
    ModExt& shape() { return md.x; }
    const ModExt& shape() const { return md.x; }
    void showPointMenu (int i);
    // the DRAW editor
    juce::Rectangle<float> toolsRow() const, footRow() const;
    void showDrawKeys();
    void paintDraw (juce::Graphics&);
    bool drawDown (const juce::MouseEvent&);
    void drawDrag (const juce::MouseEvent&);
    float pointBends[2] {};        // (a drag: its two slopes' bends as they were)
    float hoverT = -1.0f;
    bool freeDrawing = false;
    juce::String told;             // the foot's words while something is moved
};
} // namespace prv::ui
