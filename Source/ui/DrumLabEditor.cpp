// Paula's Revenge - TWISTED DRUM LAB in the app (item 34): its page beside the other views, a pattern dragged into a track, its export
#include "../PluginEditor.h"
#include "../engine/SongOps.h"
#include "modern/ModernTheme.h"
#include "modern/PolarPaint.h"

using View = PaulaProcessor::EditorState::View;

void PaulaEditor::showEnginePages()
{
    const bool on = proc.editorState.view == View::Engine, lab = on && drumLab.isLab();
    enginePage.setVisible (on && ! lab); drumLab.setVisible (lab); if (lab) drumLab.refresh();
}

void PaulaEditor::DragNote::paint (juce::Graphics& g)
{
    const auto& T = prv::ui::modern::live(); auto r = getLocalBounds().toFloat().reduced (1);
    g.setColour (prv::ui::modern::polar::col::of (0x163b4d)); g.fillRoundedRectangle (r, 4); g.setColour (prv::ui::modern::polar::col::focus); g.drawRoundedRectangle (r, 4, 2);
    g.setColour (prv::ui::modern::polar::col::of (0xe8edf1)); g.setFont (T.label (15.0f)); g.drawFittedText (text, getLocalBounds().reduced (8, 2), juce::Justification::centred, 1, 0.8f);
}

void PaulaEditor::setUpDrumLab()
{
    addChildComponent (drumLab);
    drumDrag.setInterceptsMouseClicks (false, false);
    drumLab.onStatus = [this] (const juce::String& m) { setStatus (m); };
    drumLab.onChanged = [this] { instruments.refresh(); };
    drumLab.onModulation = [this] { resized(); drumLab.refresh(); };
    drumLab.onClose = [this] { setView (View::Pattern); };
    drumLab.onBounced = [this] (int) { instruments.refresh(); };
    drumLab.onBrowse = [this] (int lane)
    {
        openLoad (0); browser.drumLane = lane;
        setStatus ("PICK A SAMPLE FOR DRUM LAB LANE " + juce::String (lane + 1) + " - CLICK TO HEAR IT, DOUBLE-CLICK OR LOAD INTO LOADS IT");
    };
    browser.onDrumLane = [this] (int lane, const prv::Instrument& made, const juce::File& f) { auto* k = drumLab.kit(); return drumLab.putSample (lane, made, f, k != nullptr && k->laneUsed (lane)); };
    drumLab.onInsertAtCursor = [this] (int p) { const auto& st = proc.editorState; dropDrumPattern (p, proc.song.safeBlock (st.block), st.line, st.track, false); };
    drumLab.onExport = [this] (const prv::DrumExportAsk& a) { exportDrumPattern (a); };
    pattern.onOpenDrumLab = [this] (int instrument, int p) { proc.editorState.instrument = instrument; setView (View::Engine); drumLab.showPattern (p); };
    // a pattern's key taken out of the page: the tracker comes up to drop it on, and the page is back when it is dropped anywhere else
    drumLab.onDragPattern = [this] (int p, juce::Point<int> screen, bool dropped)
    {
        const auto at = getLocalPoint (nullptr, screen);
        if (drumDrag.getParentComponent() == nullptr)
        {
            if (dropped) return;
            // (the page stays where it is under the drag - it has the mouse - and the pattern is shown over it)
            addAndMakeVisible (drumDrag); pattern.setBounds (drumLab.getBounds()); pattern.setVisible (true); pattern.toFront (false); drumDrag.toFront (false);
        }
        int line = 0, track = 0, column = 0; const bool on = pattern.cellAt (pattern.getLocalPoint (nullptr, screen).toFloat(), line, track, column) && pattern.getLocalBounds().contains (pattern.getLocalPoint (nullptr, screen));
        const int block = proc.song.safeBlock (proc.editorState.block);
        if (! dropped)
        {
            if (on && (proc.editorState.line != line || proc.editorState.track != track) && ! (proc.player.isPlaying() && proc.editorState.follow)) { proc.editorState.track = track; pattern.repaint(); }
            drumDrag.text = "PATTERN " + juce::String (p + 1) + (on ? " ON TRACK " + juce::String (track + 1) + ", LINE " + juce::String (line) : juce::String (": DROP IT ON A LINE OF A TRACK"));
            drumDrag.setBounds (juce::Rectangle<int> (at.x + 14, at.y + 14, prv::ui::modern::live().si (320), prv::ui::modern::live().si (32)).constrainedWithin (getLocalBounds())); drumDrag.repaint(); return;
        }
        removeChildComponent (&drumDrag);
        if (on) dropDrumPattern (p, block, line, track, false);
        setView (proc.editorState.view); resized();
        if (! on) setStatus ("PATTERN " + juce::String (p + 1) + " NOT PLACED - DROP IT ON A LINE OF A TRACK");
    };
}

// one note on one track: the lab plays the whole pattern from it, through that track's mixer channel
void PaulaEditor::dropDrumPattern (int p, int block, int line, int track, bool replace)
{
    const int ins = proc.editorState.instrument; if (! prv::drumLabAt (proc.song, ins)) return;
    const auto where = "TRACK " + juce::String (track + 1) + ", LINE " + juce::String (line);
    auto r = prv::canInsertDrumPattern (proc.song, ins, p, block, line, track, replace);
    if (r.occupied)
    {
        juce::Component::SafePointer<PaulaEditor> safe (this);
        choice.show (*this, "THERE IS A NOTE ON " + where + " ALREADY", { "REPLACE IT WITH PATTERN " + juce::String (p + 1), "CANCEL" }, [safe, p, block, line, track, ins] (int a) { if (safe != nullptr && a == 0 && safe->proc.editorState.instrument == ins) safe->dropDrumPattern (p, block, line, track, true); });
        return;
    }
    if (! r.ok) { setStatus ("NOT PLACED: " + juce::String (r.why)); return; }
    proc.history.block (block, "DRUM LAB PATTERN INTO TRACK " + juce::String (track + 1));
    proc.withLock ([&] { r = prv::insertDrumPattern (proc.song, ins, p, block, line, track, replace); });
    static const char* const notes[] = { "C-3", "C#3", "D-3", "D#3", "E-3", "F-3", "F#3", "G-3" };
    refreshAll(); if (drumLab.isVisible()) drumLab.refresh();
    setStatus ("PATTERN " + juce::String (p + 1) + " IS ON " + where + " (" + notes[p] + "): IT PLAYS UNTIL A NOTE-OFF OR ANOTHER PATTERN. DOUBLE-CLICK THE NOTE TO EDIT IT");
}

void PaulaEditor::exportDrumPattern (const prv::DrumExportAsk& a)
{
    const auto plan = prv::planDrumExport (proc.song, a); if (! plan.ok) { drumLab.refresh(); return; }
    bool ok = false; proc.history.wholeSong ("DRUM LAB PATTERN TO TRACKER"); proc.withLock ([&] { proc.player.jamAllOff(); ok = prv::applyDrumExport (proc.song, a, plan); }); proc.updateMixerEffects();
    refreshAll(); drumLab.refresh();
    const int n = (int) plan.lanes.size(); setStatus (ok ? "PATTERN " + juce::String (a.pattern + 1) + " IS IN BLOCK " + juce::String (a.block) + " NOW: " + juce::String (n) + (n == 1 ? " LANE" : " LANES") + " ON " + (a.how == prv::DrumExport::SingleTrack ? juce::String ("ONE TRACK") : juce::String (n) + (n == 1 ? " TRACK" : " TRACKS")) + ". THE KIT STAYS AS IT IS (UNDO TAKES IT ALL BACK)" : juce::String ("NOTHING WRITTEN: THE SONG CHANGED"));
}
