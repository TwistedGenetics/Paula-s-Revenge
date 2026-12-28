// Paula's Revenge - sample (instrument waveform) editor
#include "../project/StorageLocations.h"
#include "modern/ModernTheme.h"
#include "SampleEditor.h"
#include "../engine/FxIdentity.h"
#include "../PluginHost.h"
#include "InstrumentDials.h"
#include "modern/PolarPaint.h"
#include "Tooltips.h"
#include "ChoiceBox.h"
#include "../SongFile.h"
#include "../engine/TimeStretch.h"
#include "../engine/Slicer.h"
#include "../engine/SampleTools.h"
#include "../engine/Bounce.h"
#include "../Prefs.h"

namespace prv::ui
{
SampleEditor::Clip SampleEditor::clipboard;

namespace
{
    // keep the loop valid after removing [a, b)
    void loopAfterRemove (Instrument& in, int a, int b)
    {
        if (! (in.loopLength >= 4)) { in.loopStart = in.loopLength = 0; return; }
        const int n = b - a;
        int ls = in.loopStart, le = in.loopStart + in.loopLength;
        auto mapPos = [&] (int p) { return p <= a ? p : (p >= b ? p - n : a); };
        ls = mapPos (ls); le = mapPos (le);
        in.loopStart = ls; in.loopLength = le - ls;
        if (! in.isLooped()) { in.loopStart = in.loopLength = 0; }
    }

    // keep the loop in place after inserting n samples at p
    void loopAfterInsert (Instrument& in, int p, int n)
    {
        if (in.loopLength < 4) return;
        if (p <= in.loopStart) in.loopStart += n;
        else if (p < in.loopStart + in.loopLength) in.loopLength += n;
        if (! in.isLooped()) { in.loopStart = in.loopLength = 0; }
    }

    int16_t clip16 (double v) { return (int16_t) juce::jlimit (-32768, 32767, (int) std::lround (v)); }

    // START / END after [a, b) became newLen long (remove: newLen 0; insert at p: a == b == p)
    void mapRange (Instrument& in, int a, int b, int newLen)
    {
        auto m = [&] (int p) { if (p <= a) return p; if (p >= b) return p + newLen - (b - a); return b > a ? a + (int) std::lround ((double) (p - a) * newLen / (b - a)) : p; };
        const bool hadEnd = in.playEnd > 0;
        in.playStart = m (in.playStart);
        if (hadEnd) in.playEnd = m (in.playEnd);
        const int n = (int) in.data.size();
        in.playStart = juce::jlimit (0, std::max (0, n - 1), in.playStart);
        if (in.playEnd >= n || in.playEnd <= in.playStart) in.playEnd = 0;
    }

    // move slice points after the range [a, b) became newLen samples long
    // (remove: newLen 0, insert at p: a == b == p)
    void mapSlices (Instrument& in, int a, int b, int newLen)
    {
        if (in.slices.empty()) return;
        const double f = b > a ? (double) newLen / (b - a) : 1.0;
        for (auto& p : in.slices)
        {
            if (p < a) continue;
            if (p >= b) p += newLen - (b - a);
            else p = a + (int) std::lround ((p - a) * f);
        }
        tidySlices (in.slices, (int) in.data.size());
    }

    juce::String pitchText (double semis)
    {
        if (std::abs (semis) < 0.005) return "SAME PITCH";
        const int whole = (int) std::lround (semis);
        const int cents = (int) std::lround ((semis - whole) * 100.0);
        const juce::String note = noteName ((uint8_t) juce::jlimit (1, (int) kNoteMax, 37 + whole));
        return juce::String (semis > 0 ? "UP " : "DOWN ") + juce::String (std::abs (semis), std::abs (semis - whole) < 0.005 ? 0 : 2) + " ST (C-3 PLAYS AS "
             + note + (cents != 0 ? juce::String (cents > 0 ? " +" : " ") + juce::String (cents) + " CENTS" : juce::String()) + ")";
    }
}

SampleEditor::SampleEditor (PaulaProcessor& p) : proc (p)
{
    getProperties().set ("prvModern", true);   // (Beta 2: drawn in the MUTATOR / POLAR design system under those skins)
    setWantsKeyboardFocus (true);
    setOpaque (true);

    playBtn.onClick    = [this] { play (false); };
    playSelBtn.onClick = [this] { play (true); };
    stopBtn.onClick    = [this] { stop(); };
    zoomInBtn.onClick  = [this] { zoom (0.5, hasSel() ? (selA + selB) * 0.5 : viewStart + viewLen * 0.5); };
    zoomOutBtn.onClick = [this] { zoom (2.0, viewStart + viewLen * 0.5); };
    showAllBtn.onClick = [this] { viewStart = 0; viewLen = length(); clampView(); repaint(); };
    zoomSelBtn.onClick = [this] { if (hasSel()) { viewStart = selA; viewLen = selB - selA; clampView(); repaint(); } };
    selAllBtn.onClick  = [this] { selectAll(); };
    drawBtn.onClick    = [this] { drawMode = drawBtn.getToggleState(); repaint(); };

    cutBtn.onClick      = [this] { apply (Op::Cut); };
    copyBtn.onClick     = [this] { apply (Op::Copy); };
    pasteBtn.onClick    = [this] { apply (Op::Paste); };
    deleteBtn.onClick   = [this] { apply (Op::Delete); };
    cropBtn.onClick     = [this] { apply (Op::Crop); };
    silenceBtn.onClick  = [this] { apply (Op::Silence); };
    reverseBtn.onClick  = [this] { apply (Op::Reverse); };
    normBtn.onClick     = [this] { apply (Op::Normalise); };
    fadeInBtn.onClick   = [this] { apply (Op::FadeIn); };
    fadeOutBtn.onClick  = [this] { apply (Op::FadeOut); };
    gainUpBtn.onClick   = [this] { apply (Op::GainUp); };
    gainDownBtn.onClick = [this] { apply (Op::GainDown); };
    loopSelBtn.onClick  = [this] { apply (Op::LoopToSel); };
    monoBtn.onClick     = [this] { apply (Op::ToMono); };
    undoBtn.onClick     = [this] { undo(); };
    redoBtn.onClick     = [this] { redo(); };
    closeBtn.onClick    = [this] { stop(); if (onClose) onClose(); };

    selKeysBtn.onClick = [this] { setSelKeys (selKeysBtn.getToggleState()); };
    stretchBtn.onClick = [this] { showStretch (true); };
    rateBox.labelChars = 5; rateBox.valueChars = 5;
    toBox.labelChars = 2; toBox.valueChars = 5;
    rateBox.onChange = [this] (int v) { setRate (v); };
    presetBtn.onClick = [this]
    {
        static const int presets[] = { 8363, 11025, 16574, 22050, 32000, 44100, 48000 };
        const int cur = juce::roundToInt (inst().rate);
        int next = presets[0];
        for (int p2 : presets) if (p2 > cur) { next = p2; break; }
        setRate (next);
    };
    resampleBtn.onClick = [this] { resampleTo (toBox.getValue(), rawBtn.getToggleState()); };

    // loop points
    loopOnBtn.onClick = [this]
    {
        const auto& in = inst();
        if (loopOnBtn.getToggleState())
        {
            // turn on: the selection if there is one, else the whole sample
            if (hasSel()) setLoop (selA, selB, true);
            else setLoop (0, length(), true);
        }
        else setLoop (in.loopStart, in.loopStart + in.loopLength, false);
    };
    pingBtn.onClick = [this] { setPingPong (pingBtn.getToggleState()); };
    toolsBtn.onClick = [this] { showTools(); };
    saveBtn.onClick = [this] { saveSample(); };
    loadBtn.onClick = [this] { stop(); if (onLoadSample) onLoadSample(); };
    loopStartBox.labelChars = 5; loopEndBox.labelChars = 3;
    for (auto* nb : { &loopStartBox, &loopEndBox }) nb->valueChars = 6;
    loopStartBox.onChange = [this] (int v) { const auto& in = inst(); if (in.isLooped()) setLoop (v, in.loopStart + in.loopLength, true); };
    loopEndBox.onChange   = [this] (int v) { const auto& in = inst(); if (in.isLooped()) setLoop (in.loopStart, v, true); };

    // slicer
    sliceBtn.onClick = [this] { showSlicer (true); };
    slSens.labelChars = 4; slSens.valueChars = 3;
    slCount.labelChars = 5; slCount.valueChars = 2;
    slAuto.onClick   = [this] { autoSlice (slSens.getValue() / 100.0f); };
    slEven.onClick   = [this] { evenSlice (slCount.getValue()); };
    slAdd.onClick    = [this] { addSliceAt (hasSel() ? selA : cursor); };
    slRemove.onClick = [this] { removeSlice (selectedSlice >= 0 ? selectedSlice : sliceAt (hasSel() ? selA : cursor)); };
    slClear.onClick  = [this] { clearSlices(); };
    slKeys.onClick   = [this] { setSliceKeys (slKeys.getToggleState()); };
    slSxx.onClick    = [this] { showSxxMenu(); };
    slThru.setClickingTogglesState (false);
    slThru.onClick   = [this] { setPlayThru (! inst().sliceThru); };
    slPlay.onClick   = [this] { selectSlice (selectedSlice >= 0 ? selectedSlice : std::max (0, sliceAt (cursor)), true); };
    slDone.onClick   = [this] { showSlicer (false); };
    for (auto* c : slicerControls()) addChildComponent (c);

    stClassic.setToggleState (true, juce::dontSendNotification);
    auto pickMode = [this] (PixButton* b)
    {
        for (auto* m : { &stClassic, &stRevised, &stHard, &stAkaizer }) m->setToggleState (m == b, juce::dontSendNotification);
        syncAkaizerControls();
        repaint();
    };
    for (auto* m : { &stClassic, &stRevised, &stHard, &stAkaizer }) m->onClick = [pickMode, m] { pickMode (m); };
    for (auto* nb : { &stTime, &stCycle, &stLines, &stSemi, &stCents }) { nb->labelChars = 6; nb->valueChars = 4; nb->onChange = [this] (int) { syncAkaizerControls(); repaint(); }; }
    // AKAIZER: grain frequency linked to the cycle (41000 / cycle) or set by hand; stereo as the original
    stFreqLink.setToggleState (true, juce::dontSendNotification);
    stQuirk.setToggleState (true, juce::dontSendNotification);
    stFreqLink.onClick = [this] { syncAkaizerControls(); repaint(); };
    stQuirk.onClick = [this] { repaint(); };
    stFreq.labelChars = 5; stFreq.valueChars = 4;
    stFreq.onChange = [this] (int) { repaint(); };
    // tempo helper: a loop at one BPM made to fit another
    stBpmFrom.labelChars = 8; stBpmFrom.valueChars = 3;
    stBpmTo.labelChars = 7; stBpmTo.valueChars = 3;
    stBpmSet.onClick = [this]
    {
        const int pct = juce::jlimit (25, 2000, juce::roundToInt (100.0 * stBpmFrom.getValue() / std::max (1, stBpmTo.getValue())));
        stTime.setValue (pct);
        if (onStatus) onStatus ("TIME SET TO " + juce::String (pct) + "% (" + juce::String (stBpmFrom.getValue()) + " TO " + juce::String (stBpmTo.getValue()) + " BPM)");
        repaint();
    };
    syncAkaizerControls();
    stFit.onClick = [this]
    {
        // fit the selection (or whole sample) to N lines at the song's speed and BPM
        const double len = hasSel() ? selB - selA : length();
        if (len <= 0) return;
        const double secs = len / inst().rate;
        const double target = stLines.getValue() * proc.song.speed * 2.5 / std::max (1, proc.song.tempo);
        stTime.setValue (juce::roundToInt (target / secs * 100.0));
        repaint();
    };
    // (Beta 2, workstream C) tooltips - shown under MUTATOR / POLAR and their HERITAGE skins only (Tooltips.h)
    {
        const juce::String range = "\nWorks on the selection, or the whole sample when nothing is selected";
        const std::pair<juce::Component*, const char*> words[] = {
            { &playBtn, "PLAY\nHear the whole sample" }, { &playSelBtn, "PLAY SELECTION\nHear only what is selected" },
            { &loopBtn, "REPEAT\nPLAY keeps going round until STOP" }, { &stopBtn, "STOP\nStop the preview" },
            { &zoomInBtn, "ZOOM IN\nOn the selection's middle, or the view's" }, { &zoomOutBtn, "ZOOM OUT" },
            { &showAllBtn, "FIT ALL\nShow the whole sample" }, { &zoomSelBtn, "FIT SELECTION\nFill the view with the selection" },
            { &selAllBtn, "SELECT ALL" }, { &drawBtn, "DRAW\nDraw the wave by hand with the mouse (zoom in first)" },
            { &cutBtn, "CUT\nRemove the selection and keep it for PASTE" }, { &copyBtn, "COPY\nKeep the selection for PASTE" },
            { &pasteBtn, "PASTE\nPut in what was cut or copied (from any instrument)" }, { &deleteBtn, "DELETE\nRemove the selection" },
            { &cropBtn, "CROP\nKeep only the selection" },
            { &undoBtn, "UNDO\nTake back the last sample edit" }, { &redoBtn, "REDO" }, { &closeBtn, "CLOSE\nBack to the tracker" },
            { &loopSelBtn, "SET LOOP\nLoop the selection" }, { &monoBtn, "TO MONO\nMix a stereo sample down to one channel" },
            { &selKeysBtn, "SEL KEYS\nThe keyboard plays only the selection (looped when REPEAT is on)" },
            { &stretchBtn, "STRETCH\nOpen the old-sampler time-stretch and pitch-shift panel" },
            { &rateBox, "RATE (Hz)\nThe rate the sample plays at for C-3: changing it retunes the sample, the data stays.\nDrag or scroll, double-click to type" },
            { &presetBtn, "PRESET\nStep RATE through 8363, 11025, 16574, 22050, 32000, 44100, 48000 Hz" },
            { &toBox, "TO (Hz)\nThe rate RESAMPLE converts to" },
            { &rawBtn, "RAW\nRESAMPLE without filtering, nearest sample: the rough old-sampler sound" },
            { &resampleBtn, "RESAMPLE\nConvert the sample to the TO rate, keeping its pitch (fewer samples = less memory, more grit)" },
            { &loopOnBtn, "LOOP\nOn: loop the selection, or the whole sample.  Off: play once" },
            { &pingBtn, "PING-PONG\nThe loop plays forwards then backwards" },
            { &loopStartBox, "LOOP start (samples)\nDrag or scroll, double-click to type.  Or drag the LOOP tag on the wave" },
            { &loopEndBox, "LOOP end (samples)\nDrag or scroll, double-click to type.  Or drag the LOOP END tag on the wave" },
            { &sliceBtn, "SLICE\nOpen the slicer: cut a break into hits for the keys or the Sxx command" },
            { &toolsBtn, "TOOLS\nSplit into stems, gain in dB, normalise, remove DC, trim or insert silence, crossfade the loop" },
            { &saveBtn, "SAVE\nWrite this sample as a WAV file" }, { &loadBtn, "LOAD\nLoad a sample file into this instrument" },
            { &slAuto, "AUTO\nPut a slice on each hit it finds (SENS sets how many)" }, { &slSens, "SENS\nHow easily AUTO takes a hit for a slice: higher = more slices" },
            { &slEven, "EVEN\nCOUNT equal slices" }, { &slCount, "COUNT\nHow many slices EVEN makes" },
            { &slAdd, "ADD AT CURSOR\nA slice at the cursor (or the selection's start)" }, { &slRemove, "REMOVE\nThe selected slice, or the one at the cursor" },
            { &slClear, "CLEAR ALL\nNo slices: Sxx plays equal parts of START..END instead" },
            { &slKeys, "SLICE TO KEYS\nNotes play slices: C-3 = slice 1, C#3 = slice 2 ... in patterns too" },
            { &slPlay, "PLAY SLICE\nHear the selected slice" }, { &slSxx, "SXX PARTS\nWith no slices, how many equal parts the Sxx command cuts START..END into, and whether they snap to hits" },
            { &slThru, "PLAY THRU\nOn: a slice or Sxx starts at its point and plays on to the end.  Off: it stops at its own end" },
            { &slDone, "DONE\nClose the slicer" },
            { &stClassic, "CLASSIC\nThe old-sampler cyclic stretch as measured from the real thing: fixed cycles, crossfaded" }, { &stRevised, "REVISED\nAs CLASSIC, but each cycle is lined up with the last by its shape" },
            { &stHard, "HARD\nAs CLASSIC, but the cycles are butted together with no crossfade" }, { &stAkaizer, "AKAIZER\nThe Akaizer method: windowed grains, overlap-added and clipped to 16 bits" },
            { &stTime, "TIME %\nThe new length: 200 = twice as long, 50 = half" }, { &stCycle, "CYCLE\nThe length of each repeated piece: the grain of the stretch" },
            { &stLines, "LINES\nHow many pattern lines FIT TO LINES aims for" }, { &stFit, "FIT TO LINES\nSet TIME so the selection (or the sample) lasts LINES lines at the song's speed and BPM" },
            { &stSemi, "SEMI\nShift the pitch in semitones while stretching" }, { &stCents, "CENTS\nFine pitch shift" },
            { &stFreqLink, "FREQ LINKED\nAKAIZER's grain frequency follows CYCLE; off: set FREQ by hand" }, { &stFreq, "FREQ\nAKAIZER's grain frequency, when not linked" },
            { &stQuirk, "STEREO QUIRK\nAKAIZER processes stereo interleaved, as the original program does" },
            { &stBpmFrom, "LOOP BPM\nThe tempo the loop was made at" }, { &stBpmTo, "TO BPM\nThe tempo it should fit" },
            { &stBpmSet, "SET TIME\nSet TIME % from LOOP BPM and TO BPM" },
            { &stPreview, "PREVIEW\nHear the stretch without changing the sample" }, { &stApply, "APPLY\nStretch the sample (UNDO takes it back)" },
            { &stCancel, "CANCEL\nClose the panel, nothing changed" } };
        for (const auto& w : words) setTip (w.first, w.second);
        const std::pair<juce::Component*, const char*> ranged[] = {
            { &silenceBtn, "SILENCE\nMake it silent" }, { &reverseBtn, "REVERSE\nTurn it backwards" }, { &normBtn, "MAX VOL\nAs loud as it goes without clipping" },
            { &fadeInBtn, "FADE IN" }, { &fadeOutBtn, "FADE OUT" }, { &gainDownBtn, "VOL -\n3 dB quieter" }, { &gainUpBtn, "VOL +\n3 dB louder (clips at full scale)" } };
        for (const auto& w : ranged) setTip (w.first, juce::String (w.second) + range);
    }

    stPreview.onClick = [this] { previewStretch (stretchSettings()); };
    stApply.onClick = [this] { applyStretch (stretchSettings()); showStretch (false); };
    stCancel.onClick = [this] { stop(); showStretch (false); };
    for (auto* c : stretchControls()) addChildComponent (c);

    for (auto* b : { &playBtn, &playSelBtn, &loopBtn, &stopBtn, &zoomInBtn, &zoomOutBtn, &showAllBtn, &zoomSelBtn, &selAllBtn, &drawBtn,
                     &cutBtn, &copyBtn, &pasteBtn, &deleteBtn, &cropBtn, &silenceBtn, &reverseBtn, &normBtn, &fadeInBtn, &fadeOutBtn,
                     &gainDownBtn, &gainUpBtn, &loopSelBtn, &monoBtn, &undoBtn, &redoBtn, &closeBtn,
                     &selKeysBtn, &stretchBtn, &presetBtn, &rawBtn, &resampleBtn, &loopOnBtn, &pingBtn, &sliceBtn, &toolsBtn, &saveBtn, &loadBtn })
        addAndMakeVisible (b);
    addAndMakeVisible (rateBox);
    addAndMakeVisible (toBox);
    addAndMakeVisible (loopStartBox);
    addAndMakeVisible (loopEndBox);

    instrumentSelected();
}

// ------------------------------------------------------------------ helpers
const Instrument& SampleEditor::inst() const
{
    return proc.song.instruments[(size_t) juce::jlimit (0, kMaxInstruments - 1, proc.editorState.instrument)];
}

int SampleEditor::length() const { return (int) inst().data.size(); }

void SampleEditor::instrumentSelected()
{
    if (instrIndex != proc.editorState.instrument)
    {
        instrIndex = proc.editorState.instrument;
        selA = selB = 0; cursor = 0;
        viewStart = 0; viewLen = std::max (1, length());
    }
    rateBox.setValue (juce::roundToInt (inst().rate));
    if (selectedSlice >= inst().numSlices()) selectedSlice = -1;
    syncLoopControls();
    clampView();
    repaint();
}

void SampleEditor::syncLoopControls()
{
    const auto& in = inst();
    const int len = std::max (1, length());
    loopOnBtn.setToggleState (in.isLooped(), juce::dontSendNotification);
    pingBtn.setToggleState (in.pingPong, juce::dontSendNotification);
    loopStartBox.setRange (0, std::max (0, len - 4));
    loopEndBox.setRange (std::min (4, len), len);
    loopStartBox.setValue (in.isLooped() ? in.loopStart : 0);
    loopEndBox.setValue (in.isLooped() ? in.loopStart + in.loopLength : len);
    loopStartBox.setEnabled (in.isLooped());
    loopEndBox.setEnabled (in.isLooped());
    slKeys.setToggleState (in.sliceKeys, juce::dontSendNotification);
    slSxx.setButtonText ("SXX: " + juce::String (in.sxxPartCount()) + " PARTS");
    slThru.setToggleState (in.sliceThru, juce::dontSendNotification);
}

void SampleEditor::clampView()
{
    const double len = std::max (1, length());
    const double minLen = std::min (len, std::max (8.0, (double) waveArea.getWidth() / 24.0));
    viewLen = juce::jlimit (minLen, len, viewLen);
    viewStart = juce::jlimit (0.0, len - viewLen, viewStart);
    selA = juce::jlimit (0, length(), selA);
    selB = juce::jlimit (0, length(), selB);
    cursor = juce::jlimit (0, length(), cursor);
}

void SampleEditor::zoom (double factor, double around)
{
    const double rel = (around - viewStart) / std::max (1.0, viewLen);
    viewLen *= factor;
    clampView();
    viewStart = around - rel * viewLen;
    clampView();
    repaint();
}

double SampleEditor::xToSample (float x) const
{
    return viewStart + (x - waveArea.getX()) / std::max (1.0f, waveArea.getWidth()) * viewLen;
}

float SampleEditor::sampleToX (double s) const
{
    return waveArea.getX() + (float) ((s - viewStart) / std::max (1.0, viewLen)) * waveArea.getWidth();
}

juce::String SampleEditor::fmt (int samples) const { return juce::String (samples); }

void SampleEditor::selectAll() { selA = 0; selB = length(); updateJamRange(); repaint(); }

void SampleEditor::pushUndo()
{
    proc.history.instrument (proc.editorState.instrument, "SAMPLE EDIT");
}

void SampleEditor::commit (Instrument&& edited, const juce::String& what)
{
    stop();
    proc.withLock ([&] { std::swap (proc.song.instruments[(size_t) proc.editorState.instrument], edited); });
    // `edited` now holds the old data and is freed here, off the audio thread
    syncLoopControls();
    clampView();
    repaint();
    if (onChanged) onChanged();
    if (what.isNotEmpty()) proc.history.relabelLast (what);
    if (onStatus && what.isNotEmpty()) onStatus (what);
}

void SampleEditor::undo() { stop(); proc.history.undo(); }
void SampleEditor::redo() { stop(); proc.history.redo(); }

// (PW.9, owner) the highlight (or all of it) as an instrument of its own, in the first free slot: this one's settings and effects, its loop,
// slice points and START / END where they fall inside. This sample and every other instrument stay as they are; one undo step. The new one is
// then the one shown and played
bool SampleEditor::copyToNewInstrument()
{
    const Instrument& cur = inst();
    if (! cur.hasData() || cur.isPlugin()) { if (onStatus) onStatus ("THIS INSTRUMENT HAS NO SAMPLE"); return false; }
    const int src = proc.editorState.instrument, to = firstFreeInstrument (proc.song);
    if (to < 0) { if (onStatus) onStatus ("NOT COPIED: ALL 63 INSTRUMENTS ARE IN USE - CLEAR ONE FIRST"); return false; }
    const bool sel = hasSel();
    const int a = sel ? selA : 0, b = sel ? selB : length();
    Instrument e = cur;
    e.data.assign (cur.data.begin() + a, cur.data.begin() + b);
    if (cur.isStereo()) e.dataR.assign (cur.dataR.begin() + a, cur.dataR.begin() + b); else e.dataR.clear();
    if (e.loopLength >= 4)
    {
        const int ls = juce::jlimit (0, b - a, cur.loopStart - a), le = juce::jlimit (0, b - a, cur.loopStart + cur.loopLength - a);
        e.loopStart = ls; e.loopLength = le - ls;
        if (! e.isLooped()) e.loopStart = e.loopLength = 0;
    }
    e.slices.clear();
    for (int p : cur.slices) if (p > a && p < b) e.slices.push_back (p - a);
    if (! e.slices.empty()) e.slices.insert (e.slices.begin(), 0);
    e.playStart = cur.playStart > a && cur.playStart < b ? cur.playStart - a : 0;
    e.playEnd = cur.playEnd > a + e.playStart && cur.playEnd < b ? cur.playEnd - a : 0;
    e.phrases.clear(); e.layerFrom = e.layerTrack = -1;   // (a phrase plays notes, a layer follows a track: the original's own)
    const juce::String base = cur.name.empty() ? "SAMPLE " + juce::String::toHexString (src + 1).toUpperCase().paddedLeft ('0', 2) : juce::String (cur.name);
    if (sel) { e.name = (base.substring (0, 17).trimEnd() + " PART").toStdString(); e.sourcePath.clear(); e.sourceRel.clear(); }   // (no longer the file it came from)
    // What goes with it (review E02): the sound settings on its pages, EQ, UTILITY, OUT, its TABLE, its own envelopes and filter, and its effects as they are
    // now - a plug-in's settings read from the running plug-in (as SAVE does), not from the last save. The copied effects are NEW effects: no identity
    // here, a free one each below - else, in a slot before the original's, the copy would have kept the number and the original been given another.
    // What stays with the original alone: automation, modulators, its modulation bank and MACROS, MIDI knobs - so nothing ever moves both
    e.bank = {}; e.dials.clear(); for (auto& k : e.knobs) k = AutoTarget {};
    FxSlot fx[kInstInserts];
    for (int k = 0; k < kInstInserts; ++k)
    {
        const int slot = instrumentSlot (src, k);
        fx[k] = proc.song.mixer.slot (slot); fx[k].fxId = 0;
        if (fx[k].type == FxType::Plugin) if (auto* pe = proc.pluginAt (slot)) fx[k].pluginState = pe->state();
    }
    proc.withLock ([&] { fxid::ensure (proc.song); });   // (every effect there with its own first: a free number is then really free)
    stop();
    proc.history.instrument (to, sel ? "COPY SELECTION TO NEW INSTRUMENT" : "COPY SAMPLE TO NEW INSTRUMENT");
    proc.withLock ([&]
    {
        std::swap (proc.song.instruments[(size_t) to], e);
        for (int k = 0; k < kInstInserts; ++k)
        {
            std::swap (proc.song.mixer.inst[to][k], fx[k]);
            if (auto& f = proc.song.mixer.inst[to][k]; f.type != FxType::None) f.fxId = fxid::fresh (proc.song, instrumentSlot (to, k));
        }
        for (auto& m : proc.song.mixer.instMacro[to]) m = InstMacro {};   // (left by whatever was in this slot before)
    });
    proc.updateMixerEffects();
    proc.editorState.instrument = to;
    instrumentSelected();
    if (onChanged) onChanged();
    auto hex = [] (int i) { return juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2); };
    if (onStatus) onStatus (fmt (b - a) + " SAMPLES COPIED TO INSTRUMENT " + hex (to) + " - " + hex (src) + " IS AS IT WAS (UNDO TAKES THE COPY AWAY)");
    return true;
}

// ------------------------------------------------------------------ editing
void SampleEditor::apply (Op op)
{
    const Instrument& cur = inst();
    const int len = length();
    const bool sel = hasSel();
    const int a = sel ? selA : 0, b = sel ? selB : len;
    const bool stereo = cur.isStereo();

    if (op == Op::Copy || op == Op::Cut)
    {
        if (! sel) { if (onStatus) onStatus ("SELECT SOMETHING FIRST (DRAG IN THE WAVEFORM)"); return; }
        clipboard.left.assign (cur.data.begin() + a, cur.data.begin() + b);
        clipboard.right.clear();
        if (stereo) clipboard.right.assign (cur.dataR.begin() + a, cur.dataR.begin() + b);
        if (op == Op::Copy) { if (onStatus) onStatus ("COPIED " + fmt (b - a) + " SAMPLES"); return; }
    }
    if (op == Op::Paste && clipboard.empty()) { if (onStatus) onStatus ("NOTHING TO PASTE"); return; }
    if (len == 0 && op != Op::Paste) { if (onStatus) onStatus ("THIS INSTRUMENT HAS NO SAMPLE"); return; }

    pushUndo();
    Instrument e = cur;
    // (checks for a right channel directly: lengths differ part-way through an edit)
    auto forEachChan = [&] (auto&& fn) { fn (e.data); if (! e.dataR.empty()) fn (e.dataR); };
    juce::String msg;

    switch (op)
    {
        case Op::Cut:
        case Op::Delete:
        {
            if (! sel) { proc.history.dropLast(); if (onStatus) onStatus ("SELECT SOMETHING FIRST"); return; }
            forEachChan ([&] (std::vector<int16_t>& d) { d.erase (d.begin() + a, d.begin() + b); });
            loopAfterRemove (e, a, b);
            mapSlices (e, a, b, 0);
            mapRange (e, a, b, 0);
            cursor = a; selA = selB = 0;
            msg = (op == Op::Cut ? "CUT " : "DELETED ") + fmt (b - a) + " SAMPLES";
            break;
        }
        case Op::Crop:
        {
            if (! sel) { proc.history.dropLast(); if (onStatus) onStatus ("SELECT WHAT TO KEEP FIRST"); return; }
            forEachChan ([&] (std::vector<int16_t>& d) { d = std::vector<int16_t> (d.begin() + a, d.begin() + b); });
            if (e.loopLength >= 4)
            {
                // keep whatever part of the loop survives the crop
                const int ls = juce::jlimit (0, b - a, e.loopStart - a);
                const int le = juce::jlimit (0, b - a, e.loopStart + e.loopLength - a);
                e.loopStart = ls; e.loopLength = le - ls;
                if (! e.isLooped()) e.loopStart = e.loopLength = 0;
            }
            for (auto& p : e.slices) p -= a;
            tidySlices (e.slices, b - a);
            e.playStart = juce::jlimit (0, b - a - 1, e.playStart - a);
            if (e.playEnd > 0) e.playEnd = juce::jlimit (0, b - a, e.playEnd - a);
            if (e.playEnd >= b - a || e.playEnd <= e.playStart) e.playEnd = 0;
            if (e.slices.size() <= 1) e.slices.clear();
            selA = 0; selB = b - a; cursor = 0; viewStart = 0; viewLen = b - a;
            msg = "CROPPED TO " + fmt (b - a) + " SAMPLES";
            break;
        }
        case Op::Paste:
        {
            // match channel counts: mono clip into stereo = same on both sides,
            // stereo clip into mono = sample becomes stereo
            const bool clipStereo = ! clipboard.right.empty();
            const bool wantStereo = clipStereo || e.isStereo();
            if (wantStereo && ! e.isStereo()) e.dataR = e.data;
            const auto& cl = clipboard.left;
            const auto& cr = clipStereo ? clipboard.right : clipboard.left;
            const int at = sel ? a : cursor;
            if (sel)
            {
                forEachChan ([&] (std::vector<int16_t>& d) { d.erase (d.begin() + a, d.begin() + b); });
                loopAfterRemove (e, a, b);
                mapSlices (e, a, b, 0);
                mapRange (e, a, b, 0);
            }
            e.data.insert (e.data.begin() + at, cl.begin(), cl.end());
            if (wantStereo) e.dataR.insert (e.dataR.begin() + at, cr.begin(), cr.end());
            loopAfterInsert (e, at, (int) cl.size());
            mapSlices (e, at, at, (int) cl.size());
            mapRange (e, at, at, (int) cl.size());
            selA = at; selB = at + (int) cl.size(); cursor = selB;
            if (len == 0) { viewStart = 0; viewLen = (double) cl.size(); }
            msg = "PASTED " + fmt ((int) cl.size()) + " SAMPLES";
            break;
        }
        case Op::Silence:
            forEachChan ([&] (std::vector<int16_t>& d) { std::fill (d.begin() + a, d.begin() + b, (int16_t) 0); });
            msg = "SILENCED";
            break;
        case Op::Reverse:
            forEachChan ([&] (std::vector<int16_t>& d) { std::reverse (d.begin() + a, d.begin() + b); });
            msg = "REVERSED";
            break;
        case Op::Normalise:
        {
            int peak = 1;
            forEachChan ([&] (std::vector<int16_t>& d) { for (int i = a; i < b; ++i) peak = std::max (peak, std::abs ((int) d[(size_t) i])); });
            const double g = 32112.0 / peak;
            forEachChan ([&] (std::vector<int16_t>& d) { for (int i = a; i < b; ++i) d[(size_t) i] = clip16 (d[(size_t) i] * g); });
            msg = "NORMALISED (" + juce::String (juce::Decibels::gainToDecibels (g), 1) + " DB)";
            break;
        }
        case Op::FadeIn:
        case Op::FadeOut:
        {
            const int n = std::max (1, b - a);
            forEachChan ([&] (std::vector<int16_t>& d)
            {
                for (int i = a; i < b; ++i)
                {
                    const double t = (i - a) / (double) n;
                    d[(size_t) i] = clip16 (d[(size_t) i] * (op == Op::FadeIn ? t : 1.0 - t));
                }
            });
            msg = op == Op::FadeIn ? "FADED IN" : "FADED OUT";
            break;
        }
        case Op::GainUp:
        case Op::GainDown:
        {
            const double g = op == Op::GainUp ? 1.4125 : 0.7079;   // +/- 3 dB
            forEachChan ([&] (std::vector<int16_t>& d) { for (int i = a; i < b; ++i) d[(size_t) i] = clip16 (d[(size_t) i] * g); });
            msg = op == Op::GainUp ? "VOLUME +3 DB" : "VOLUME -3 DB";
            break;
        }
        case Op::LoopToSel:
            if (! sel) { proc.history.dropLast(); if (onStatus) onStatus ("SELECT THE LOOP FIRST"); return; }
            if (b - a < 4) { proc.history.dropLast(); if (onStatus) onStatus ("LOOP IS TOO SHORT"); return; }
            e.loopStart = a; e.loopLength = b - a;
            msg = "LOOP SET TO " + fmt (a) + " - " + fmt (b);
            break;
        case Op::ToMono:
            if (! stereo) { proc.history.dropLast(); if (onStatus) onStatus ("ALREADY MONO"); return; }
            for (size_t i = 0; i < e.data.size(); ++i) e.data[i] = (int16_t) ((e.data[i] + e.dataR[i]) / 2);
            e.dataR.clear();
            msg = "MIXED TO MONO";
            break;
        case Op::Copy:
            break;
    }
    commit (std::move (e), msg);
}

// ------------------------------------------------------------------ playback
void SampleEditor::play (bool selectionOnly)
{
    const auto& in = inst();
    if (! in.hasData()) return;
    auto audio = std::make_unique<PaulaProcessor::PreviewAudio>();
    audio->rate = in.rate;
    audio->left.resize (in.data.size());
    for (size_t i = 0; i < in.data.size(); ++i) audio->left[i] = in.data[i] / 32768.0f * (in.volume / 64.0f);
    if (in.isStereo())
    {
        audio->right.resize (in.dataR.size());
        for (size_t i = 0; i < in.dataR.size(); ++i) audio->right[i] = in.dataR[i] / 32768.0f * (in.volume / 64.0f);
    }
    int start = 0, end = -1;
    bool loop = loopBtn.getToggleState();
    if (selectionOnly && hasSel()) { start = selA; end = selB; }
    else if (! selectionOnly)
    {
        // from START (or the cursor, when it's between START and END) to END, as a note plays it
        start = hasSel() ? selA : cursor;
        if (start >= length()) start = 0;
        if (! hasSel())
        {
            if (start <= in.rangeStart() || start >= in.rangeEnd()) start = in.rangeStart();
            end = in.rangeEnd() >= length() ? -1 : in.rangeEnd();
        }
    }
    if (! selectionOnly && loop && in.isLooped())
    {
        // play up to the loop end, then loop the loop region
        auto old = proc.startPreview (std::move (audio), start, in.loopStart + in.loopLength, false);
        juce::ignoreUnused (old);
    }
    else
    {
        auto old = proc.startPreview (std::move (audio), start, end, loop);
        juce::ignoreUnused (old);
    }
    previewing = true;
}

void SampleEditor::stop()
{
    if (previewing) { auto old = proc.stopPreview(); juce::ignoreUnused (old); }
    previewing = false;
    repaint();
}

void SampleEditor::tick()
{
    if (dials != nullptr && dials->isVisible()) dials->tick();
    if (previewing)
    {
        if (proc.previewPos.load() < 0) previewing = false;
        repaint();
    }
    bool jamming = false;
    for (int j = 0; j < Player::kJamVoices; ++j) jamming |= proc.player.uiJamPos[j].load() >= 0;
    if (jamming || ! heldKeys.empty()) repaint();
    if (rateBox.getValue() != juce::roundToInt (inst().rate)) rateBox.setValue (juce::roundToInt (inst().rate));
    if (instrIndex != proc.editorState.instrument) instrumentSelected();
}

// ------------------------------------------------------------------ layout & paint
SampleEditor::~SampleEditor() = default;
std::vector<juce::Component*> SampleEditor::mainControls()
{
    return { &playBtn, &playSelBtn, &loopBtn, &stopBtn, &selKeysBtn,
             &zoomInBtn, &zoomOutBtn, &zoomSelBtn, &showAllBtn, &selAllBtn,
             &cutBtn, &copyBtn, &pasteBtn, &deleteBtn, &cropBtn,
             &silenceBtn, &reverseBtn, &normBtn, &gainDownBtn, &gainUpBtn,
             &fadeInBtn, &fadeOutBtn, &loopSelBtn, &monoBtn, &drawBtn,
             &stretchBtn, &undoBtn, &redoBtn, &closeBtn,
             &rateBox, &presetBtn, &toBox, &rawBtn, &resampleBtn,
             &loopOnBtn, &pingBtn, &loopStartBox, &loopEndBox, &sliceBtn, &toolsBtn, &saveBtn, &loadBtn };
}

std::vector<juce::Component*> SampleEditor::slicerControls()
{
    return { &slAuto, &slSens, &slEven, &slCount, &slAdd, &slRemove, &slClear, &slKeys, &slPlay, &slSxx, &slThru, &slDone };
}

std::vector<juce::Component*> SampleEditor::stretchControls()
{
    return { &stClassic, &stRevised, &stHard, &stAkaizer, &stCycle, &stTime, &stLines, &stFit, &stSemi, &stCents,
             &stFreqLink, &stFreq, &stQuirk, &stBpmFrom, &stBpmTo, &stBpmSet, &stPreview, &stApply, &stCancel };
}

void SampleEditor::syncAkaizerControls()
{
    const bool ak = stAkaizer.getToggleState();
    const bool linked = stFreqLink.getToggleState();
    if (linked) stFreq.setValue (akaizerLinkedFreq (stCycle.getValue()));
    stFreqLink.setEnabled (ak);
    stFreq.setEnabled (ak && ! linked);
    stQuirk.setEnabled (ak && inst().isStereo());
}

void SampleEditor::showStretch (bool show)
{
    if (show && slicerOpen) showSlicer (false);
    stretchOpen = show;
    if (show) syncAkaizerControls();
    for (auto* c : mainControls()) c->setVisible (! show);
    for (auto* c : stretchControls()) c->setVisible (show);
    resized();
    repaint();
}

void SampleEditor::showSlicer (bool show)
{
    if (show && stretchOpen) showStretch (false);
    slicerOpen = show;
    for (auto* c : mainControls()) c->setVisible (! show);
    for (auto* c : slicerControls()) c->setVisible (show);
    syncLoopControls();
    resized();
    repaint();
}

bool SampleEditor::polar() const { return modern::appliesTo (*this) && modern::live().polar(); }

// (PW.7) the approved SAMPLE EDIT: its name and the page's own keys on one line; the waveform across the page; under it every editing key (or the
// stretch's or the slicer's, while one is open) beside UTILITY and FILTER & AMPLITUDE - and the instrument's modulation under the page
void SampleEditor::layoutPolar()
{
    namespace P = modern::polar;
    const auto& T = modern::live();
    const int gap = T.si (6), s3 = T.si (3), kh = T.si (25);
    auto r = getLocalBounds().withTrimmedLeft (T.si (2)).withTrimmedRight (T.si (2)).withTrimmedTop (T.si (2));
    auto wide = [&] (juce::Component* c) -> int
    {
        if (auto* b = dynamic_cast<PixButton*> (c)) return std::max (T.si (34), P::keyW (T, b->getButtonText(), 12));
        if (auto* n = dynamic_cast<NumberBox*> (c)) { n->compact = true; return n->preferredWidth (Theme::px); }
        return T.si (60);
    };
    auto top = r.removeFromTop (T.si (29)); r.removeFromTop (T.si (8));
    for (auto* b : { &closeBtn, &saveBtn, &loadBtn, &toolsBtn }) { b->setBounds (top.removeFromRight (P::keyW (T, b->getButtonText()))); top.removeFromRight (s3); }
    headerArea = top.toFloat();
    // the keys in lines, each line's keys sharing its width; as many lines as they need
    auto flow = [&] (juce::Rectangle<int> a, const std::vector<juce::Component*>& cs, int lines, bool place)
    {
        std::vector<std::vector<juce::Component*>> rows (1); int x = 0;
        int all = 0; for (auto* c : cs) all += wide (c) + s3;
        const int aim = lines > 0 ? std::min (a.getWidth(), (int) ((float) all / (float) lines * 1.04f) + T.si (20)) : a.getWidth();
        for (auto* c : cs) { const int w = wide (c); if (x > 0 && x + w > aim) { rows.push_back ({}); x = 0; } rows.back().push_back (c); x += w + s3; }
        if (! place) return (int) rows.size();
        const int n = (int) rows.size(); const float lh = std::min ((float) kh + T.s (4), (float) a.getHeight() / (float) n);
        for (int k = 0; k < n; ++k)
        {
            float need = 0; for (auto* c : rows[(size_t) k]) need += (float) wide (c);
            const float room = (float) (a.getWidth() - s3 * ((int) rows[(size_t) k].size() - 1)), z = room / need; float xx = (float) a.getX();
            for (auto* c : rows[(size_t) k])
            {
                const float w = (float) wide (c) * z;
                c->setBounds (juce::roundToInt (xx), a.getY() + juce::roundToInt (lh * (float) k), juce::roundToInt (xx + w) - juce::roundToInt (xx), juce::roundToInt (lh) - T.si (4));
                xx += w + (float) s3;
            }
        }
        return n;
    };
    std::vector<juce::Component*> keys;
    const bool main = ! stretchOpen && ! slicerOpen;
    if (stretchOpen) keys = stretchControls(); else if (slicerOpen) keys = slicerControls();
    else for (auto* c : mainControls()) if (c != &closeBtn && c != &saveBtn && c != &loadBtn && c != &toolsBtn) keys.push_back (c);
    const bool room = r.getHeight() >= T.si (300) && r.getWidth() >= T.si (1000);
    const int dialsW = juce::jlimit (T.si (520), T.si (820), r.getWidth() * 42 / 100);
    const int keysW = r.getWidth() - (room ? dialsW + gap : 0) - T.si (18);
    const int text = main ? 0 : T.si (stretchOpen ? 36 : 54);
    const int lines = flow ({ 0, 0, keysW, 100 }, keys, 0, false);
    const int need = T.si (33) + lines * (kh + T.si (4)) + T.si (5) + text;
    const int full = room ? T.si (33.0f + P::dialArea (P::dialMax()) + 64.0f) : 0;   // (the dials at the approved size where the waveform keeps nearly two thirds)
    const int low = std::min (std::max ({ need, room ? T.si (158) : need, std::min (full, r.getHeight() * 36 / 100) }), r.getHeight() * 62 / 100);
    auto bottom = r.removeFromBottom (low); r.removeFromBottom (gap);
    dials->setVisible (room);
    if (room) { dials->setBounds (bottom.removeFromRight (dialsW)); bottom.removeFromRight (gap); }
    keysBox = bottom.toFloat();
    auto in = bottom.withTrimmedTop (T.si (33)).reduced (T.si (9), 0).withTrimmedBottom (T.si (3));
    if (! main) { auto t = in.removeFromTop (text).toFloat(); stretchInfoArea = t.removeFromTop (T.s (18)); stretchInfo2Area = t.removeFromTop (T.s (18)); slicerInfoArea = juce::Rectangle<float> (stretchInfoArea).getUnion (stretchInfo2Area); slicerHelpArea = t; }
    flow (in, keys, 0, true);
    waveBox = r.toFloat();
    auto w = waveBox.withTrimmedTop (T.s (31)).reduced (T.s (9), 0).withTrimmedBottom (T.s (4));
    footArea = w.removeFromBottom (T.s (18));
    overviewArea = w.removeFromBottom (T.s (20)); w.removeFromBottom (T.s (4));
    waveArea = w;
    clampView();
}

void SampleEditor::resized()
{
    if (dials == nullptr) { dials = std::make_unique<InstrumentDials> (proc); dials->onChanged = [this] { if (onChanged) onChanged(); }; dials->onStatus = [this] (const juce::String& m) { if (onStatus) onStatus (m); }; addChildComponent (*dials); }
    if (polar()) { layoutPolar(); return; }
    dials->setVisible (false);
    const float px = Theme::px;
    auto r = getLocalBounds();
    const int rowH = (int) (px * 11);
    const int gap = (int) std::max (2.0f, px);

    auto layoutRow = [&] (juce::Rectangle<int> row, std::initializer_list<juce::Component*> comps)
    {
        const int n = (int) comps.size();
        const int w = (row.getWidth() - gap * (n - 1)) / n;
        for (auto* b : comps) { b->setBounds (row.removeFromLeft (w)); row.removeFromLeft (gap); }
    };
    auto inner = r.reduced (gap);
    std::vector<juce::Rectangle<int>> rows;
    for (int i = 0; i < 9; ++i) { rows.insert (rows.begin(), inner.removeFromBottom (rowH)); inner.removeFromBottom (gap); }
    inner.removeFromBottom (gap);
    layoutRow (rows[0], { &playBtn, &playSelBtn, &loopBtn, &stopBtn, &selKeysBtn });
    layoutRow (rows[1], { &zoomInBtn, &zoomOutBtn, &zoomSelBtn, &showAllBtn, &selAllBtn });
    layoutRow (rows[2], { &cutBtn, &copyBtn, &pasteBtn, &deleteBtn, &cropBtn });
    layoutRow (rows[3], { &silenceBtn, &reverseBtn, &normBtn, &gainDownBtn, &gainUpBtn });
    layoutRow (rows[4], { &fadeInBtn, &fadeOutBtn, &monoBtn, &drawBtn, &sliceBtn });
    layoutRow (rows[5], { &loopOnBtn, &pingBtn, &loopSelBtn, &toolsBtn, &loadBtn });   // loop: on/off, mode, from selection; more tools; LOAD... another sample
    layoutRow (rows[6], { &loopStartBox, &loopEndBox });                  // loop points
    layoutRow (rows[7], { &stretchBtn, &saveBtn, &undoBtn, &redoBtn, &closeBtn });
    {
        auto row = rows[8];
        const float unit = (row.getWidth() - gap * 4) / 8.0f;
        rateBox.setBounds (row.removeFromLeft ((int) (unit * 2.45f))); row.removeFromLeft (gap);
        presetBtn.setBounds (row.removeFromLeft ((int) (unit * 1.2f))); row.removeFromLeft (gap);
        toBox.setBounds (row.removeFromLeft ((int) (unit * 2.0f))); row.removeFromLeft (gap);
        rawBtn.setBounds (row.removeFromLeft ((int) (unit * 0.8f))); row.removeFromLeft (gap);
        resampleBtn.setBounds (row);
    }

    // stretch panel uses the same space as the button rows
    stretchInfoArea = rows[0].toFloat();
    layoutRow (rows[1], { &stClassic, &stRevised, &stHard, &stAkaizer });
    layoutRow (rows[2], { &stTime, &stLines, &stFit });
    layoutRow (rows[3], { &stCycle, &stSemi, &stCents });
    layoutRow (rows[4], { &stFreqLink, &stFreq, &stQuirk });
    {
        // the tempo helper: the boxes need room for their labels
        auto row = rows[5];
        const int w = row.getWidth() - gap * 2;
        stBpmFrom.setBounds (row.removeFromLeft (w * 40 / 100)); row.removeFromLeft (gap);
        stBpmTo.setBounds (row.removeFromLeft (w * 34 / 100)); row.removeFromLeft (gap);
        stBpmSet.setBounds (row);
    }
    stretchInfo2Area = rows[6].toFloat();
    layoutRow (rows[7], { &stPreview, &stApply, &stCancel });

    // slicer panel uses the same space too (help text on rows 0, 1 and 5)
    slicerInfoArea = rows[0].toFloat().getUnion (rows[1].toFloat());
    slicerHelpArea = rows[6].toFloat();   // (row 5: SXX PARTS and PLAY THRU)
    layoutRow (rows[2], { &slAuto, &slSens, &slEven, &slCount });
    layoutRow (rows[3], { &slAdd, &slRemove, &slClear });
    layoutRow (rows[4], { &slKeys, &slPlay });
    layoutRow (rows[5], { &slSxx, &slThru });
    layoutRow (rows[7], { &slDone });

    auto area = inner.toFloat();
    headerArea = area.removeFromTop (px * 20);
    area.removeFromTop (px);
    overviewArea = area.removeFromBottom (px * 12);
    area.removeFromBottom (px * 2);
    waveArea = area;
    clampView();
}

juce::Rectangle<float> SampleEditor::loopHandle (int which) const
{
    const auto& in = inst();
    const float px = Theme::px;
    // with no loop the handles wait at the start and end of the sample
    const bool looped = in.isLooped();
    const int pos = which == 1 ? (looped ? in.loopStart : 0) : (looped ? in.loopStart + in.loopLength : length());
    // (v1.01) named in words, so a loop handle isn't taken for START / END
    const float w = polar() ? modern::polar::wordsW (modern::live(), which == 1 ? "LOOP" : "LOOP END", 11) + modern::live().s (10) : PixelFont::textWidth (which == 1 ? "LOOP" : "LOOP END", px) + px * 4, h = tagHeight (px * 11);
    const float x = sampleToX (pos);
    return juce::Rectangle<float> (which == 1 ? x : x - w, waveArea.getY(), w, h);
}

// (Beta 2, MUTATOR / POLAR) the marker tags - LOOP at the top, START / END in the middle, Sxx at the bottom - share the wave's
// height: on a short wave they shrink so the three rows never overlap (their words are fitted to them). The retro skins: as before.
float SampleEditor::tagHeight (float wanted) const
{
    if (polar()) return std::max (6.0f, std::min (modern::live().s (17), (waveArea.getHeight() - 4.0f) / 3.0f));
    if (! modern::appliesTo (*this)) return wanted;
    return std::max (6.0f, std::min (wanted, (waveArea.getHeight() - 4.0f) / 3.0f));
}

juce::Rectangle<float> SampleEditor::playHandle (int which) const
{
    const auto& in = inst();
    const float px = Theme::px;
    const int pos = which == 1 ? in.rangeStart() : in.rangeEnd();
    const float w = polar() ? modern::polar::wordsW (modern::live(), which == 1 ? "START" : "END", 11) + modern::live().s (10) : PixelFont::textWidth (which == 1 ? "START" : "END", px) + px * 4, h = tagHeight (px * 11);
    const float x = sampleToX (pos);
    return juce::Rectangle<float> (which == 1 ? x : x - w, waveArea.getCentreY() - h * 0.5f, w, h);
}

juce::Rectangle<float> SampleEditor::sliceHandle (int i) const
{
    const auto& in = inst();
    const float px = Theme::px;
    if (i < 0 || i >= in.numSlices()) return {};
    const juce::String label = juce::String (i + 1);
    const float w = polar() ? modern::polar::wordsW (modern::live(), label, 11) + modern::live().s (8) : PixelFont::textWidth (label, px) + px * 3, h = polar() ? tagHeight (0) : px * 9;
    return juce::Rectangle<float> (sampleToX (in.slices[(size_t) i]), waveArea.getBottom() - h, w, h);
}

void SampleEditor::paintLane (juce::Graphics& g, juce::Rectangle<float> lane, const std::vector<int16_t>& d, juce::Colour col)
{
    const auto& sk = Theme::skin;
    const float mid = lane.getCentreY();
    const float half = lane.getHeight() * 0.47f;
    g.setColour (sk.rule.withAlpha (0.8f));
    g.fillRect (lane.getX(), mid, lane.getWidth(), 1.0f);
    g.setColour (sk.dim.withAlpha (0.5f));
    g.fillRect (lane.getX(), mid - half * 0.5f, lane.getWidth(), 1.0f);
    g.fillRect (lane.getX(), mid + half * 0.5f, lane.getWidth(), 1.0f);
    if (d.empty()) return;

    g.setColour (col);
    const int n = (int) d.size();
    const double spp = viewLen / std::max (1.0f, lane.getWidth());
    if (spp >= 1.0)
    {
        const int cols = (int) lane.getWidth();
        for (int x = 0; x < cols; ++x)
        {
            const int s0 = juce::jlimit (0, n - 1, (int) (viewStart + x * spp));
            const int s1 = juce::jlimit (s0 + 1, n, (int) (viewStart + (x + 1) * spp) + 1);
            int lo = 32767, hi = -32768;
            for (int i = s0; i < s1; ++i) { lo = std::min (lo, (int) d[(size_t) i]); hi = std::max (hi, (int) d[(size_t) i]); }
            const float y1 = mid - hi / 32768.0f * half, y2 = mid - lo / 32768.0f * half;
            g.fillRect (lane.getX() + x, y1, 1.0f, std::max (1.0f, y2 - y1));
        }
    }
    else
    {
        // zoomed in: draw Paula-style steps with a dot on each sample
        const int i0 = std::max (0, (int) std::floor (viewStart));
        const int i1 = std::min (n, (int) std::ceil (viewStart + viewLen) + 1);
        const float t = std::max (1.5f, Theme::px * 0.6f);
        float prevY = -1;
        for (int i = i0; i < i1; ++i)
        {
            const float x0 = sampleToX (i), x1 = sampleToX (i + 1);
            const float y = mid - d[(size_t) i] / 32768.0f * half;
            g.fillRect (x0, y - t * 0.5f, x1 - x0, t);
            if (prevY >= 0) g.fillRect (x0 - t * 0.5f, std::min (prevY, y) - t * 0.5f, t, std::abs (prevY - y) + t);
            if (x1 - x0 > t * 5) g.fillEllipse (x0 - t, y - t, t * 2, t * 2);
            prevY = y;
        }
    }
    // (Production Workflow item 4, PG-029) POLAR: the zero (silence) line drawn clearly over the wave, in each channel's lane,
    // at every zoom - so a cut point can be seen against it. Nothing else moves; the other skins keep their line under the wave
    if (modern::appliesTo (*this) && modern::live().polar())
    {
        const auto& T = modern::live();
        const float th = std::max (1.0f, std::round (T.s (1.5f)));
        g.setColour (T.text.withAlpha (0.82f));
        g.fillRect (lane.getX(), std::round (mid - th * 0.5f), lane.getWidth(), th);
    }
}

void SampleEditor::paint (juce::Graphics& g)
{
    const auto& sk = Theme::skin;
    const float px = Theme::px;
    const bool modernPage = modern::appliesTo (*this);   // (Beta 2: MUTATOR / POLAR)
    const auto& T = modern::live();
    const bool pol = polar();
    namespace P = modern::polar;
    if (pol)
    {
        g.fillAll (T.window);
        P::module (g, waveBox, T); P::moduleHeading (g, waveBox.withHeight (T.s (31)).reduced (T.s (9), 0).translated (0, T.s (1)), T, "SAMPLE WAVEFORM");
        P::module (g, keysBox, T); P::moduleHeading (g, keysBox.withHeight (T.s (33)).reduced (T.s (9), 0).translated (0, T.s (2)), T, stretchOpen ? "TIME STRETCH" : slicerOpen ? "SLICES" : "EDIT");
    }
    else if (modernPage) modern::paint::window (g, getLocalBounds().toFloat(), T);
    else g.fillAll (Theme::panel);
    // a marker's tag: the pixel font as before; on a modern page the label face sized to its tag, so it stays inside it
    auto tag = [&] (const juce::String& t, juce::Rectangle<float> r, juce::Colour c)
    {
        if (! modernPage) { PixelFont::drawCentred (g, t, r, px, c); return; }
        float h = r.getHeight() * 0.72f;
        while (h > 6.0f && juce::GlyphArrangement::getStringWidth (T.label (h), t) > r.getWidth() - 2.0f) h -= 0.5f;
        modern::paint::text (g, t, r, T.label (h), c, juce::Justification::centred);
    };
    const auto& in = inst();
    const int len = length();

    // header: name and format on top, position / selection / keyboard below
    {
        const juce::String idx = juce::String::toHexString (proc.editorState.instrument + 1).toUpperCase().paddedLeft ('0', 2);
        const juce::String top = "SAMPLE " + idx + "  " + (in.name.empty() ? juce::String ("(NO NAME)") : juce::String (in.name));
        const double shift = in.pitchShift();
        const juce::String topR = juce::String (len) + " SMP  " + juce::String (juce::roundToInt (in.rate)) + " HZ"
                                + (std::abs (shift) >= 0.005 ? " (" + juce::String (shift > 0 ? "+" : "") + juce::String (shift, 1) + " ST)" : juce::String())
                                + "  " + (in.isStereo() ? "STEREO" : "MONO");
        const juce::String bot = hasSel() ? "SEL " + juce::String (selA) + " - " + juce::String (selB) + "  (" + juce::String (selB - selA) + ")"
                                          : "POS " + juce::String (cursor);
        const juce::String botR = "OCT " + juce::String (proc.editorState.octave) + (lastNote > 0 ? "   NOTE " + juce::String (noteName ((uint8_t) lastNote)) : juce::String())
                                + (selKeysBtn.getToggleState() ? "   KEYS: SEL" : "");
        if (pol)
        {
            const auto dot = juce::String::fromUTF8 (" \xc2\xb7 ");
            P::pageTitle (g, headerArea, T, "INSTRUMENT " + idx + dot + (in.name.empty() ? juce::String ("(NO NAME)") : juce::String (in.name)).toUpperCase() + juce::String::fromUTF8 (" \xe2\x80\x94 SAMPLE EDIT"));
            modern::paint::text (g, bot + "   " + botR, footArea, T.label (P::css (12)), P::col::soft, juce::Justification::centredLeft);
            modern::paint::text (g, topR, footArea, T.label (P::css (12)), P::col::soft, juce::Justification::centredRight);
        }
        auto line1 = headerArea.withHeight (headerArea.getHeight() / 2);
        auto line2 = headerArea.withTrimmedTop (headerArea.getHeight() / 2);
        auto drawPair = [&] (juce::Rectangle<float> r, const juce::String& l, const juce::String& rt)
        {
            if (modernPage)
            {
                // the name in the label face, the figures in the mono face; both sized to the line, never cut
                float h = std::min (r.getHeight() * 0.78f, px * 9.0f);
                while (h > px * 4.0f && juce::GlyphArrangement::getStringWidth (T.label (h), l) + juce::GlyphArrangement::getStringWidth (T.mono (h * 0.85f), rt) + px * 6 > r.getWidth()) h -= px * 0.5f;
                modern::paint::text (g, l, r, T.label (h), r.getY() == line1.getY() ? T.accent : T.text, juce::Justification::centredLeft, T.letterSpacing);
                modern::paint::text (g, rt, r, T.mono (h * 0.85f), T.text, juce::Justification::centredRight);
                return;
            }
            float hp = px;
            while (hp > 1.5f && PixelFont::textWidth (l + "  " + rt, hp) > r.getWidth()) hp -= 0.5f;
            PixelFont::drawLeft (g, l, r, hp, Theme::ink);
            PixelFont::draw (g, rt, r.getRight() - PixelFont::textWidth (rt, hp) + hp, std::round (r.getCentreY() - 3.5f * hp), hp, Theme::ink);
        };
        if (! pol) { drawPair (line1, top, topR);
        drawPair (line2, bot, botR); }
    }

    // waveform
    if (pol) P::graph (g, waveArea.expanded (1.0f), T, 8, 4);
    else if (modernPage) modern::paint::well (g, waveArea.expanded (px * 0.5f), T, true);
    else
    {
        g.setColour (sk.bg);
        g.fillRect (waveArea);
    }
    if (len == 0)
    {
        if (pol) modern::paint::text (g, "NO SAMPLE: LOAD ONE, OR PASTE", waveArea, T.label (P::css (14)), P::col::soft, juce::Justification::centred); else PixelFont::drawCentred (g, "NO SAMPLE - LOAD ONE, OR PASTE", waveArea, px, sk.dim);
    }
    else
    {
        // loop region
        if (in.isLooped())
        {
            const float x1 = sampleToX (in.loopStart), x2 = sampleToX (in.loopStart + in.loopLength);
            g.setColour (sk.stripe);
            g.fillRect (juce::Rectangle<float> (x1, waveArea.getY(), x2 - x1, waveArea.getHeight()).getIntersection (waveArea));
        }
        // selection
        if (hasSel())
        {
            const float x1 = sampleToX (selA), x2 = sampleToX (selB);
            g.setColour (sk.band);
            g.fillRect (juce::Rectangle<float> (x1, waveArea.getY(), x2 - x1, waveArea.getHeight()).getIntersection (waveArea));
        }
        g.saveState();
        g.reduceClipRegion (waveArea.toNearestInt());
        if (in.isStereo())
        {
            auto top = waveArea.withHeight (waveArea.getHeight() * 0.5f);
            auto bot = waveArea.withTrimmedTop (waveArea.getHeight() * 0.5f);
            paintLane (g, top.reduced (0, px), in.data, sk.track[0]);
            paintLane (g, bot.reduced (0, px), in.dataR, sk.track[1]);
            g.setColour (sk.rule);
            g.fillRect (waveArea.getX(), bot.getY(), waveArea.getWidth(), 1.0f);
            if (pol) for (int k = 0; k < 2; ++k) modern::paint::text (g, k ? "R" : "L", (k ? bot : top).withTrimmedLeft (T.s (6)).withHeight (T.s (18)), T.label (P::css (11)), P::col::of (0xaebcc9), juce::Justification::centredLeft);
            if (! pol) PixelFont::draw (g, "L", waveArea.getX() + px * 2, top.getY() + px * 2, px, sk.text);
            if (! pol) PixelFont::draw (g, "R", waveArea.getX() + px * 2, bot.getY() + px * 2, px, sk.text);
        }
        else paintLane (g, waveArea.reduced (0, px), in.data, sk.track[0]);

        // slice markers with numbered tabs at the bottom
        if (in.numSlices() > 0)
        {
            float lastRight = -1e9f;
            for (int i = 0; i < in.numSlices(); ++i)
            {
                const float x = sampleToX (in.slices[(size_t) i]);
                const bool sel = i == selectedSlice;
                g.setColour (sel ? sk.hot : sk.track[3]);
                g.fillRect (x - 0.5f, waveArea.getY(), std::max (1.0f, px * (sel ? 0.75f : 0.5f)), waveArea.getHeight());
                auto tab = sliceHandle (i);
                if (tab.getX() < lastRight) continue;   // no room for the number
                g.fillRect (tab);
                tag (juce::String (i + 1), tab, sk.bg);
                lastRight = tab.getRight() + px;
            }
        }
        // (v0.96) no slices: Sxx plays one of 16 (SXX PARTS: up to 64) equal parts of START..END - faint lines and
        // their numbers, as Renoise shows its slices (S00 at START; a bar's start stronger; the labels thin out when
        // there's no room)
        else if (in.hasData() && ! drawMode && showSxx)
        {
            const double lo = in.rangeStart(), hi = in.rangeEnd();
            const int parts = in.sxxPartCount();
            const float h = tagHeight (px * 9);
            // the tags every 1, 2, 4, 8 or 16 parts - whichever is the first to fit - so they land on beats and bars
            const float tagW = pol ? P::wordsW (T, "S00", 11) + T.s (10) : PixelFont::textWidth ("S00", px) + px * 4;
            const float partW = (float) (sampleToX (lo + (hi - lo) / parts) - sampleToX (lo));
            int step = 1;
            while (step < 16 && partW * step < tagW) step *= 2;
            float lastRight = -1e9f;
            // (where each part starts - snapped to its hit - worked out once per change, not every paint)
            const juce::String key = juce::String::toHexString ((juce::pointer_sized_int) in.data.data()) + ":" + juce::String ((int) in.data.size())
                                     + ":" + juce::String (lo) + ":" + juce::String (hi) + ":" + juce::String (parts) + (in.sxxSnap ? "s" : "e");
            if (key != sxxCacheKey)
            {
                sxxCacheKey = key;
                sxxCache.clear();
                for (int k = 0; k < parts; ++k) sxxCache.push_back (in.sxxPoint (k));
            }
            for (int k = 0; k < parts; ++k)
            {
                const float x = sampleToX (k < (int) sxxCache.size() ? sxxCache[(size_t) k] : lo + std::floor (k * (hi - lo) / parts));
                if (x < waveArea.getX() - 1.0f || x > waveArea.getRight()) continue;
                g.setColour (sk.track[3].withAlpha (k % 16 == 0 ? 0.95f : k % 4 == 0 ? 0.7f : 0.4f));
                if (k > 0) g.fillRect (x - 0.5f, waveArea.getY(), std::max (1.0f, px * (k % 16 == 0 ? 0.75f : 0.5f)), waveArea.getHeight());
                const juce::String label = "S" + juce::String::toHexString (k).toUpperCase().paddedLeft ('0', 2);
                const float w = pol ? P::wordsW (T, label, 11) + T.s (8) : PixelFont::textWidth (label, px) + px * 3;
                if (k % step != 0 || x < lastRight || x + w > waveArea.getRight()) continue;   // no room for its number
                const juce::Rectangle<float> tab (x, waveArea.getBottom() - h, w, h);
                g.setColour (sk.track[3].withAlpha (0.85f));
                g.fillRect (tab);
                tag (label, tab, sk.bg);
                lastRight = tab.getRight() + px;
            }
        }
        // START / END: what's outside is shaded, the markers have handles at the middle
        if (in.hasData() && ! drawMode)
        {
            const float xs = sampleToX (in.rangeStart()), xe = sampleToX (in.rangeEnd());
            g.setColour (sk.bg.withAlpha (0.6f));
            if (xs > waveArea.getX()) g.fillRect (juce::Rectangle<float>::leftTopRightBottom (waveArea.getX(), waveArea.getY(), std::min (xs, waveArea.getRight()), waveArea.getBottom()));
            if (xe < waveArea.getRight()) g.fillRect (juce::Rectangle<float>::leftTopRightBottom (std::max (xe, waveArea.getX()), waveArea.getY(), waveArea.getRight(), waveArea.getBottom()));
            const auto mc = sk.track[2];
            for (int which : { 1, 2 })
            {
                const float x = which == 1 ? xs : xe;
                g.setColour (mc);
                if (in.hasRange()) g.fillRect (x - 1.0f, waveArea.getY(), 2.0f, waveArea.getHeight());
                auto hnd = playHandle (which);
                g.fillRect (hnd);
                tag (which == 1 ? "START" : "END", hnd, sk.bg);
            }
        }
        // loop markers with grab handles at the top
        if (! in.isLooped() && in.hasData() && ! drawMode)
        {
            // no loop yet: the S and E handles sit at the ends, ready to drag in
            for (int which : { 1, 2 })
            {
                auto hnd = loopHandle (which);
                g.setColour (Theme::panel);
                g.fillRect (hnd);
                Theme::bevel (g, hnd, true, std::max (1.0f, px * 0.5f));
                tag (which == 1 ? "LOOP" : "LOOP END", hnd, Theme::ink);
            }
            const juce::String lt = "DRAG LOOP OR LOOP END IN TO LOOP";
            if (pol) modern::paint::text (g, lt, loopHandle (1).withX (loopHandle (1).getRight() + T.s (6)).withWidth (T.s (260)), T.label (P::css (11)), P::col::soft, juce::Justification::centredLeft);
            else if (waveArea.getWidth() > PixelFont::textWidth (lt, px) + px * 30)
                PixelFont::draw (g, lt, loopHandle (1).getRight() + px * 3, waveArea.getY() + px * 2.0f, px, sk.text);
        }
        if (in.isLooped())
        {
            for (int which : { 1, 2 })
            {
                g.setColour (sk.hot);
                const int m = which == 1 ? in.loopStart : in.loopStart + in.loopLength;
                const float x = sampleToX (m);
                g.fillRect (x - 1.0f, waveArea.getY(), 2.0f, waveArea.getHeight());
                auto hnd = loopHandle (which);
                g.fillRect (hnd);
                tag (which == 1 ? "LOOP" : "LOOP END", hnd, sk.bg);
            }
            if (in.pingPong)
            {
                const juce::String lt = "PING-PONG";
                if (sampleToX (in.loopStart + in.loopLength) - sampleToX (in.loopStart) > PixelFont::textWidth (lt, px) + loopHandle (1).getWidth() + loopHandle (2).getWidth() + px * 8)
                    PixelFont::draw (g, lt, loopHandle (1).getRight() + px * 3, waveArea.getY() + px * 2.0f, px, sk.hot);
            }
        }
        // cursor + playhead
        g.setColour (sk.text);
        if (! hasSel()) g.fillRect (sampleToX (cursor) - 0.5f, waveArea.getY(), std::max (1.0f, px * 0.5f), waveArea.getHeight());
        if (previewing && proc.previewPos.load() >= 0)
        {
            g.setColour (sk.hot);
            g.fillRect (sampleToX (proc.previewPos.load()) - 1.0f, waveArea.getY(), 2.0f, waveArea.getHeight());
        }
        // a playhead for each note sounding from the keyboard / MIDI
        for (int j = 0; j < Player::kJamVoices; ++j)
        {
            const int jp = proc.player.uiJamPos[j].load();
            if (jp < 0 || proc.player.uiJamInstr[j].load() != proc.editorState.instrument) continue;
            g.setColour (sk.track[(2 + j) % 8]);
            g.fillRect (sampleToX (jp) - 1.0f, waveArea.getY(), 2.0f, waveArea.getHeight());
        }
        g.restoreState();
    }
    if (! pol) Theme::bevel (g, waveArea, false, std::max (1.0f, px * 0.5f));
    if (drawMode) PixelFont::draw (g, "DRAW MODE", waveArea.getRight() - PixelFont::textWidth ("DRAW MODE", px) - px * 2, waveArea.getY() + px * 2, px, sk.hot);

    // overview of the whole sample with the visible window
    g.setColour (sk.bg);
    g.fillRect (overviewArea);
    if (len > 0)
    {
        const float mid = overviewArea.getCentreY(), half = overviewArea.getHeight() * 0.45f;
        g.setColour (sk.dim);
        const int cols = (int) overviewArea.getWidth();
        for (int x = 0; x < cols; ++x)
        {
            const int s0 = (int) ((int64_t) x * len / cols), s1 = std::max (s0 + 1, (int) ((int64_t) (x + 1) * len / cols));
            int lo = 32767, hi = -32768;
            for (int i = s0; i < s1 && i < len; i += std::max (1, (s1 - s0) / 64)) { lo = std::min (lo, (int) in.data[(size_t) i]); hi = std::max (hi, (int) in.data[(size_t) i]); }
            g.fillRect (overviewArea.getX() + x, mid - hi / 32768.0f * half, 1.0f, std::max (1.0f, (hi - lo) / 32768.0f * half));
        }
        const float vx = overviewArea.getX() + (float) (viewStart / len) * overviewArea.getWidth();
        const float vw = std::max (2.0f, (float) (viewLen / len) * overviewArea.getWidth());
        g.setColour (sk.text);
        g.drawRect (juce::Rectangle<float> (vx, overviewArea.getY(), vw, overviewArea.getHeight()), std::max (1.0f, px * 0.5f));
    }
    if (! pol) Theme::bevel (g, overviewArea, false, std::max (1.0f, px * 0.5f)); else { g.setColour (P::col::graphEdge); g.drawRect (overviewArea, 1.0f); }

    if (slicerOpen)
    {
        const juce::String t1 = (in.numSlices() == 0 ? "NO SLICES - SXX PLAYS " + juce::String (in.sxxPartCount()) + " PARTS"
                                                    : juce::String (in.numSlices()) + " SLICES" + (in.sliceKeys ? " - KEYS PLAY SLICES (C-3 = 1)" : " - S00 PLAYS SLICE 1"))
                              + (in.sliceThru ? " - THRU" : "");
        const juce::String t2 = "DRAG A NUMBERED TAB TO MOVE IT";
        const juce::String t3 = "DOUBLE-CLICK ADDS, ALT+CLICK A TAB REMOVES";
        const juce::String t4;
        auto r1 = slicerInfoArea.withHeight (slicerInfoArea.getHeight() / 2), r2 = slicerInfoArea.withTrimmedTop (slicerInfoArea.getHeight() / 2);
        auto r3 = slicerHelpArea, r4 = juce::Rectangle<float>();
        for (auto [t, r] : { std::pair { t1, r1 }, std::pair { t2, r2 }, std::pair { t3, r3 }, std::pair { t4, r4 } })
        {
            float tp = px;
            while (tp > 1.5f && PixelFont::textWidth (t, tp) > r.getWidth()) tp -= 0.5f;
            if (pol) modern::paint::text (g, t, r, T.label (P::css (12)), T.text, juce::Justification::centredLeft); else PixelFont::drawLeft (g, t, r, tp, Theme::ink);
        }
    }
    if (stretchOpen)
    {
        const double sel = hasSel() ? selB - selA : len;
        const double outLen = sel * stTime.getValue() / 100.0;
        const juce::String t = juce::String ("STRETCH ") + (hasSel() ? "SELECTION " : "SAMPLE ")
                             + juce::String ((int) sel) + " > " + juce::String ((int) outLen) + " SMP ("
                             + juce::String (outLen / std::max (1.0, inst().rate), 2) + " S)";
        float tp = px;
        while (tp > 1.5f && PixelFont::textWidth (t, tp) > stretchInfoArea.getWidth()) tp -= 0.5f;
        if (pol) modern::paint::text (g, t, stretchInfoArea, T.label (P::css (12)), T.text, juce::Justification::centredLeft); else PixelFont::drawLeft (g, t, stretchInfoArea, tp, Theme::ink);
        // second line: what the chosen mode does with these settings
        const auto s = stretchSettings();
        juce::String t2;
        if (s.mode == StretchSettings::Mode::Akaizer)
        {
            const int freq = s.cycleFreq > 0 ? s.cycleFreq : akaizerLinkedFreq (s.cycleLength);
            t2 = "GRAIN " + juce::String (s.cycleLength * 2) + " SMP  HOP " + juce::String (inst().rate / std::max (1, freq), 1) + "  " + juce::String (freq) + "/S";
        }
        else t2 = "CYCLE = " + juce::String (cycleSamples (s)) + " SMP AT THIS RATE";
        float tp2 = px;
        while (tp2 > 1.5f && PixelFont::textWidth (t2, tp2) > stretchInfo2Area.getWidth()) tp2 -= 0.5f;
        if (pol) modern::paint::text (g, t2, stretchInfo2Area, T.label (P::css (12)), P::col::soft, juce::Justification::centredLeft); else PixelFont::drawLeft (g, t2, stretchInfo2Area, tp2, Theme::ink);
    }

    if (hasKeyboardFocus (true))
    {
        g.setColour (pol ? P::col::focus.withAlpha (0.8f) : Theme::ink);
        g.drawRect (getLocalBounds().toFloat(), pol ? 1.0f : std::max (2.0f, px * 0.5f));
    }
}

// ------------------------------------------------------------------ mouse
void SampleEditor::drawAt (const juce::MouseEvent& e)
{
    const auto& in = inst();
    if (! in.hasData()) return;
    const int s = juce::jlimit (0, length() - 1, (int) std::floor (xToSample (e.position.x)));
    auto lane = waveArea;
    if (in.isStereo()) lane = drawLane == 0 ? waveArea.withHeight (waveArea.getHeight() * 0.5f) : waveArea.withTrimmedTop (waveArea.getHeight() * 0.5f);
    lane = lane.reduced (0, Theme::px);
    const float half = lane.getHeight() * 0.47f;
    const int v = juce::jlimit (-32768, 32767, (int) std::lround ((lane.getCentreY() - e.position.y) / half * 32768.0f));
    const int from = lastDrawSample < 0 ? s : lastDrawSample;
    const int fromV = lastDrawSample < 0 ? v : lastDrawValue;
    proc.withLock ([&]
    {
        auto& d = (in.isStereo() && drawLane == 1) ? proc.song.instruments[(size_t) proc.editorState.instrument].dataR
                                                   : proc.song.instruments[(size_t) proc.editorState.instrument].data;
        const int lo = std::min (from, s), hi = std::max (from, s);
        for (int i = lo; i <= hi; ++i)
        {
            const double t = hi == lo ? 1.0 : (i - from) / (double) (s - from);
            d[(size_t) i] = clip16 (fromV + (v - fromV) * t);
        }
    });
    lastDrawSample = s; lastDrawValue = v;
    repaint();
}

void SampleEditor::mouseDown (const juce::MouseEvent& e)
{
    grabKeyboardFocus();
    dragOverview = 0;
    if (overviewArea.contains (e.position) && length() > 0)
    {
        dragOverview = 1;
        viewStart = (e.position.x - overviewArea.getX()) / overviewArea.getWidth() * length() - viewLen * 0.5;
        clampView(); repaint();
        return;
    }
    if (! waveArea.contains (e.position)) return;
    if (e.mods.isPopupMenu() && length() > 0)
    {
        // right-click on the waveform: the edits (on the highlight, or the whole sample where that makes sense)
        juce::Component::SafePointer<SampleEditor> safe (this);
        auto click = [safe] (PixButton SampleEditor::* b) { return [safe, b] { if (safe != nullptr && ((*safe).*b).onClick) ((*safe).*b).onClick(); }; };
        showMenu ("SAMPLE", {
            { "CUT", click (&SampleEditor::cutBtn) }, { "COPY", click (&SampleEditor::copyBtn) }, { "PASTE", click (&SampleEditor::pasteBtn) },
            { hasSel() ? "COPY THE HIGHLIGHT TO A NEW INSTRUMENT (CMD+D)" : "COPY IT ALL TO A NEW INSTRUMENT (CMD+D)", [safe] { if (safe != nullptr) safe->copyToNewInstrument(); } },
            { "DELETE", click (&SampleEditor::deleteBtn) }, { "CROP", click (&SampleEditor::cropBtn) }, { "SILENCE", click (&SampleEditor::silenceBtn) },
            { "MAX VOL", click (&SampleEditor::normBtn) }, { "REVERSE", click (&SampleEditor::reverseBtn) },
            { "FADE IN", click (&SampleEditor::fadeInBtn) }, { "FADE OUT", click (&SampleEditor::fadeOutBtn) },
            { "SET LOOP", click (&SampleEditor::loopSelBtn) }, { "SELECT ALL", click (&SampleEditor::selAllBtn) },
            { "SXX: " + juce::String (inst().sxxPartCount()) + " PARTS...", [safe] { if (safe != nullptr) safe->showSxxMenu(); } },
            { juce::String (inst().sliceThru ? "PLAY THRU: ON (SLICES PLAY ON TO END) - TURN OFF" : "PLAY THRU: OFF (SLICES STOP AT THEIR END) - TURN ON"),
              [safe] { if (safe != nullptr) safe->setPlayThru (! safe->inst().sliceThru); } },
        });
        return;
    }

    // (v0.97) a click on an Sxx tag: how many parts
    if (sxxTagAt (e.position) >= 0) { showSxxMenu(); return; }

    // START / END handles (middle)
    dragPlayMarker = 0;
    if (inst().hasData() && length() >= 8 && ! drawMode)
        for (int which : { 2, 1 })
            if (playHandle (which).expanded (Theme::px).contains (e.position))
            {
                dragPlayMarker = which;
                proc.history.instrument (proc.editorState.instrument, "START / END");
                return;
            }
    // loop handles (top) and slice tabs (bottom)
    dragLoopMarker = 0; dragSlice = -1;
    if (inst().hasData() && length() >= 8 && ! drawMode)
        for (int which : { 2, 1 })
            if (loopHandle (which).expanded (Theme::px).contains (e.position))
            {
                dragLoopMarker = which;
                proc.history.instrument (proc.editorState.instrument, "LOOP POINTS");
                if (inst().isLooped())
                {
                    // hear the loop while it's moved
                    const auto& in = inst();
                    const int from = std::max (in.loopStart, in.loopStart + in.loopLength - (int) (in.rate * 0.4));
                    proc.withLock ([&] { proc.player.jamNoteFrom (37, proc.editorState.instrument, which == 1 ? in.loopStart : from); });
                    auditioningLoop = true;
                }
                return;
            }
    if (! drawMode)
        for (int i = inst().numSlices() - 1; i >= 0; --i)
            if (sliceHandle (i).expanded (Theme::px * 0.5f).contains (e.position))
            {
                if (e.mods.isAltDown() || e.mods.isRightButtonDown()) { removeSlice (i); return; }
                selectedSlice = i;
                if (i > 0)   // the first slice always starts at 0
                {
                    dragSlice = i;
                    proc.history.instrument (proc.editorState.instrument, "MOVE SLICE " + juce::String (i + 1));
                }
                else selectSlice (0, true);
                repaint();
                return;
            }

    if (drawMode)
    {
        pushUndo();
        drawLane = (inst().isStereo() && e.position.y > waveArea.getCentreY()) ? 1 : 0;
        lastDrawSample = -1;
        drawAt (e);
        return;
    }
    const int s = juce::jlimit (0, length(), (int) std::lround (xToSample (e.position.x)));
    const float edge = std::max (6.0f, Theme::px * 2.5f);
    pendingInside = false;
    if (hasSel() && ! e.mods.isShiftDown() && std::abs (e.position.x - sampleToX (selA)) <= edge)
    {
        dragAnchor = selB;          // grab the left edge: the right edge stays put
    }
    else if (hasSel() && ! e.mods.isShiftDown() && std::abs (e.position.x - sampleToX (selB)) <= edge)
    {
        dragAnchor = selA;          // grab the right edge
    }
    else if (hasSel() && ! e.mods.isShiftDown() && s > selA && s < selB)
    {
        pendingInside = true;       // keep the selection unless this turns into a drag
        downSample = s;
        dragging = false;
        return;
    }
    else if (e.mods.isShiftDown() && (hasSel() || cursor != s))
    {
        const int anchor = hasSel() ? (std::abs (s - selA) < std::abs (s - selB) ? selB : selA) : cursor;
        dragAnchor = anchor;
        selA = std::min (anchor, s); selB = std::max (anchor, s);
    }
    else
    {
        dragAnchor = s;
        cursor = s;
        selA = selB = 0;
    }
    dragging = true;
    repaint();
}

void SampleEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (dragOverview)
    {
        viewStart = (e.position.x - overviewArea.getX()) / overviewArea.getWidth() * length() - viewLen * 0.5;
        clampView(); repaint();
        return;
    }
    if (dragPlayMarker != 0)
    {
        const int s = juce::jlimit (0, length(), (int) std::lround (xToSample (juce::jlimit (waveArea.getX(), waveArea.getRight(), e.position.x))));
        proc.withLock ([&] {
            auto& in = proc.song.instruments[(size_t) proc.editorState.instrument];
            const int n = (int) in.data.size();
            int a = in.rangeStart(), b = in.rangeEnd();
            if (dragPlayMarker == 1) a = juce::jlimit (0, b - 4, s); else b = juce::jlimit (a + 4, n, s);
            in.playStart = a; in.playEnd = b >= n ? 0 : b;
        });
        repaint();
        return;
    }
    if (dragLoopMarker != 0)
    {
        const int s = juce::jlimit (0, length(), (int) std::lround (xToSample (juce::jlimit (waveArea.getX(), waveArea.getRight(), e.position.x))));
        const int which = dragLoopMarker;
        if (! inst().isLooped())
        {
            if (e.getDistanceFromDragStart() < 3) return;
            // dragging a handle in from the end turns the loop on (the whole sample to start with)
            proc.withLock ([&] {
                auto& in = proc.song.instruments[(size_t) proc.editorState.instrument];
                in.loopStart = 0; in.loopLength = (int) in.data.size();
            });
            proc.withLock ([&] { proc.player.jamNoteFrom (37, proc.editorState.instrument, 0); });
            auditioningLoop = true;
        }
        proc.withLock ([&] {
            auto& in = proc.song.instruments[(size_t) proc.editorState.instrument];
            int a = in.loopStart, b = in.loopStart + in.loopLength;
            if (which == 1) a = juce::jlimit (0, b - 4, s); else b = juce::jlimit (a + 4, (int) in.data.size(), s);
            in.loopStart = a; in.loopLength = b - a;
        });
        syncLoopControls();
        repaint();
        return;
    }
    if (dragSlice >= 0)
    {
        if (e.getDistanceFromDragStart() < 3) return;
        const int s = juce::jlimit (0, length() - 1, (int) std::lround (xToSample (juce::jlimit (waveArea.getX(), waveArea.getRight(), e.position.x))));
        const int i = dragSlice;
        proc.withLock ([&] {
            auto& sl = proc.song.instruments[(size_t) proc.editorState.instrument].slices;
            if (i <= 0 || i >= (int) sl.size()) return;
            const int lo = sl[(size_t) i - 1] + 1;
            const int hi = i + 1 < (int) sl.size() ? sl[(size_t) i + 1] - 1 : length() - 1;
            sl[(size_t) i] = juce::jlimit (lo, std::max (lo, hi), s);
        });
        repaint();
        return;
    }
    if (drawMode) { if (lastDrawSample >= 0 || waveArea.contains (e.position)) drawAt (e); return; }
    if (pendingInside && e.getDistanceFromDragStart() > 3)
    {
        // a drag that starts inside the selection makes a new one
        pendingInside = false;
        dragAnchor = downSample;
        cursor = downSample;
        dragging = true;
    }
    if (! dragging) return;
    // drag past the edges to scroll
    if (e.position.x > waveArea.getRight()) { viewStart += viewLen * 0.02; clampView(); }
    if (e.position.x < waveArea.getX())     { viewStart -= viewLen * 0.02; clampView(); }
    const int s = juce::jlimit (0, length(), (int) std::lround (xToSample (juce::jlimit (waveArea.getX(), waveArea.getRight(), e.position.x))));
    selA = std::min (dragAnchor, s); selB = std::max (dragAnchor, s);
    repaint();
}

void SampleEditor::mouseUp (const juce::MouseEvent& e)
{
    if (dragPlayMarker != 0)
    {
        dragPlayMarker = 0;
        const auto& in = inst();
        proc.history.relabelLast ("START / END " + juce::String (in.rangeStart()) + "-" + juce::String (in.rangeEnd()));
        if (onStatus) onStatus ("PLAYS " + juce::String (in.rangeStart()) + " - " + juce::String (in.rangeEnd())
                                + (in.hasRange() ? " (START / END)" : " (ALL OF IT)"));
        if (onChanged) onChanged();
        repaint();
        return;
    }
    if (dragLoopMarker != 0)
    {
        dragLoopMarker = 0;
        if (auditioningLoop) { proc.withLock ([&] { proc.player.jamNoteOff (37); }); auditioningLoop = false; }
        const auto& in = inst();
        if (! in.isLooped()) { proc.history.dropLast(); repaint(); return; }   // a click on a waiting handle: nothing changed
        proc.history.relabelLast ("LOOP " + juce::String (in.loopStart) + "-" + juce::String (in.loopStart + in.loopLength));
        if (onStatus) onStatus ("LOOP " + juce::String (in.loopStart) + " - " + juce::String (in.loopStart + in.loopLength)
                                + (in.pingPong ? " (PING-PONG)" : ""));
        syncLoopControls();
        if (onChanged) onChanged();
    }
    if (dragSlice >= 0)
    {
        const int i = dragSlice;
        dragSlice = -1;
        if (e.getDistanceFromDragStart() < 3) { proc.history.dropLast(); selectSlice (i, true); }
        else if (onChanged) onChanged();
    }
    if (drawMode && lastDrawSample >= 0)
    {
        lastDrawSample = -1;
        if (onChanged) onChanged();
    }
    dragging = false;
    pendingInside = false;
    dragOverview = 0;
    updateJamRange();
}

void SampleEditor::mouseMove (const juce::MouseEvent& e)
{
    const float edge = std::max (6.0f, Theme::px * 2.5f);
    bool nearEdge = hasSel() && waveArea.contains (e.position) && ! drawMode
                       && (std::abs (e.position.x - sampleToX (selA)) <= edge || std::abs (e.position.x - sampleToX (selB)) <= edge);
    if (inst().hasData() && ! drawMode) for (int w : { 1, 2 }) nearEdge = nearEdge || loopHandle (w).expanded (Theme::px).contains (e.position);
    for (int i = 1; i < inst().numSlices(); ++i) nearEdge = nearEdge || sliceHandle (i).expanded (Theme::px * 0.5f).contains (e.position);
    setMouseCursor (nearEdge ? juce::MouseCursor::LeftRightResizeCursor
                             : (drawMode && waveArea.contains (e.position) ? juce::MouseCursor::CrosshairCursor : juce::MouseCursor::NormalCursor));
}

void SampleEditor::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! waveArea.contains (e.position) || drawMode) return;
    if (slicerOpen) addSliceAt (juce::jlimit (0, std::max (0, length() - 1), (int) std::lround (xToSample (e.position.x))));
    else selectAll();
}

void SampleEditor::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (! waveArea.contains (e.position)) return;
    if (std::abs (w.deltaX) > std::abs (w.deltaY))
    {
        // sideways: scroll calmly (a full swipe moves about a fifth of the view)
        viewStart -= w.deltaX * viewLen * (w.isSmooth ? 0.2 : 0.1);
        clampView(); repaint();
    }
    else
    {
        // up/down: one zoom step per wheel notch; trackpad swipes are scaled down
        const int n = zoomWheel (w);
        for (int i = 0; i < std::abs (n); ++i) zoom (n < 0 ? 0.85 : 1.0 / 0.85, xToSample (e.position.x));
    }
}

// ------------------------------------------------------------------ keys
bool SampleEditor::keyPressed (const juce::KeyPress& k)
{
    const auto m = k.getModifiers();
    const int code = k.getKeyCode();
    if (! m.isCommandDown() && ! m.isCtrlDown() && ! m.isAltDown())
    {
        // play the sample from the computer keyboard, same layout as the pattern
        static const char* lower = "zsxdcvgbhnjm,l.;/";
        static const char* upper = "q2w3er5t6y7ui9o0p";
        const auto ch = juce::CharacterFunctions::toLowerCase (k.getTextCharacter());
        auto& oct = proc.editorState.octave;
        if (ch == '[') { oct = std::max (0, oct - 1); repaint(); return true; }
        if (ch == ']') { oct = std::min (6, oct + 1); repaint(); return true; }
        int note = -1;
        for (int i = 0; lower[i]; ++i) if (ch == (juce::juce_wchar) lower[i]) note = oct * 12 + i + 1;
        for (int i = 0; upper[i]; ++i) if (ch == (juce::juce_wchar) upper[i]) note = (oct + 1) * 12 + i + 1;
        if (note > 0)
        {
            note = juce::jlimit (1, (int) kNoteMax, note);
            if (heldKeys.count (code) == 0) { heldKeys[code] = note; keyNoteOn (note); }
            return true;
        }
    }
    if (m.isCommandDown())
    {
        const auto ch = juce::CharacterFunctions::toLowerCase ((juce::juce_wchar) code);
        if (ch == 'z') { if (m.isShiftDown()) redo(); else undo(); return true; }
        if (ch == 'y') { redo(); return true; }
        if (ch == 'x') { apply (Op::Cut); return true; }
        if (ch == 'c') { apply (Op::Copy); return true; }
        if (ch == 'v') { apply (Op::Paste); return true; }
        if (ch == 'a') { selectAll(); return true; }
        if (ch == 'd' && ! m.isShiftDown() && ! m.isAltDown()) { copyToNewInstrument(); return true; }
        return false;
    }
    if (code == juce::KeyPress::spaceKey)
    {
        // Space stops whatever plays (the song too); when nothing does, it plays the sample
        if (proc.player.isPlaying()) { stop(); if (onStopSong) onStopSong(); return true; }
        if (previewing) stop(); else play (hasSel());
        return true;
    }
    if (code == juce::KeyPress::escapeKey) { if (previewing) stop(); else if (onClose) onClose(); return true; }
    if (code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey) { apply (Op::Delete); return true; }
    if (code == juce::KeyPress::leftKey)  { viewStart -= viewLen * 0.1; clampView(); repaint(); return true; }
    if (code == juce::KeyPress::rightKey) { viewStart += viewLen * 0.1; clampView(); repaint(); return true; }
    if (code == juce::KeyPress::upKey)    { zoom (0.5, hasSel() ? (selA + selB) * 0.5 : viewStart + viewLen * 0.5); return true; }
    if (code == juce::KeyPress::downKey)  { zoom (2.0, viewStart + viewLen * 0.5); return true; }
    return false;
}

bool SampleEditor::keyStateChanged (bool)
{
    for (auto it = heldKeys.begin(); it != heldKeys.end();)
    {
        if (! juce::KeyPress::isKeyCurrentlyDown (it->first)) { keyNoteOff (it->second); it = heldKeys.erase (it); }
        else ++it;
    }
    return false;
}

void SampleEditor::focusLost (FocusChangeType)
{
    for (auto& kv : heldKeys) keyNoteOff (kv.second);
    heldKeys.clear();
}

void SampleEditor::visibilityChanged()
{
    if (isVisible()) updateJamRange();
    else
    {
        proc.jamRangeStart = -1; proc.jamRangeEnd = -1; proc.jamRangeLoop = false;
        for (auto& kv : heldKeys) keyNoteOff (kv.second);
        heldKeys.clear();
    }
}

// --------------------------------------------------------------- keyboard notes
void SampleEditor::updateJamRange()
{
    // MIDI notes follow the same choice as the computer keyboard
    if (selKeysBtn.getToggleState() && hasSel() && isVisible())
    {
        proc.jamRangeStart = selA; proc.jamRangeEnd = selB; proc.jamRangeLoop = loopBtn.getToggleState();
    }
    else { proc.jamRangeStart = -1; proc.jamRangeEnd = -1; proc.jamRangeLoop = false; }
}

void SampleEditor::setSelKeys (bool on)
{
    selKeysBtn.setToggleState (on, juce::dontSendNotification);
    updateJamRange();
    if (onStatus) onStatus (on ? "KEYS PLAY THE SELECTION" + juce::String (loopBtn.getToggleState() ? " (LOOPED)" : "") : "KEYS PLAY THE WHOLE SAMPLE");
}

void SampleEditor::keyNoteOn (int note)
{
    lastNote = note;
    updateJamRange();
    const int a = proc.jamRangeStart.load(), b = proc.jamRangeEnd.load();
    const bool lp = proc.jamRangeLoop.load();
    proc.withLock ([&] { proc.player.jamNoteOn (note, proc.editorState.instrument, 127, a, b, lp); });
    repaint();
}

void SampleEditor::keyNoteOff (int note)
{
    proc.withLock ([&] { proc.player.jamNoteOff (note); });
}

// --------------------------------------------------------------- rate / resample
void SampleEditor::setRate (double hz)
{
    hz = juce::jlimit (500.0, 96000.0, hz);
    if (std::abs (hz - inst().rate) < 0.5) return;
    pushUndo();
    Instrument e = inst();
    const double old = e.rate;
    if (e.natRate <= 0) e.natRate = old;
    e.rate = hz;
    commit (std::move (e), "RATE " + juce::String (juce::roundToInt (old)) + " > " + juce::String (juce::roundToInt (hz)) + " HZ: "
                           + pitchText (12.0 * std::log2 (hz / old)));
    rateBox.setValue (juce::roundToInt (hz));
}

void SampleEditor::resampleTo (double hz, bool raw)
{
    const auto& cur = inst();
    if (! cur.hasData()) return;
    hz = juce::jlimit (500.0, 96000.0, hz);
    const double ratio = cur.rate / hz;          // source samples per new sample
    if (std::abs (ratio - 1.0) < 1e-6) return;
    pushUndo();
    Instrument e = cur;
    auto conv = [&] (const std::vector<int16_t>& d)
    {
        const size_t n = (size_t) std::max (1.0, std::floor (d.size() / ratio));
        std::vector<float> src (d.size() + 8, 0.0f);
        for (size_t i = 0; i < d.size(); ++i) src[i] = d[i] / 32768.0f;
        std::vector<float> out (n);
        if (raw)
        {
            // no filtering, nearest sample: the rough old-sampler sound
            for (size_t i = 0; i < n; ++i) out[i] = src[std::min (d.size() - 1, (size_t) (i * ratio))];
        }
        else
        {
            if (ratio > 1.0)
                for (int pass = 0; pass < 2; ++pass)
                {
                    juce::IIRFilter f;
                    f.setCoefficients (juce::IIRCoefficients::makeLowPass (cur.rate, hz * 0.45, 0.7071));
                    f.processSamples (src.data(), (int) d.size());
                }
            juce::LagrangeInterpolator li;
            li.process (ratio, src.data(), out.data(), (int) n);
        }
        std::vector<int16_t> o (n);
        for (size_t i = 0; i < n; ++i) o[i] = (int16_t) juce::jlimit (-32768, 32767, (int) std::lround (out[i] * 32767.0f));
        return o;
    };
    e.data = conv (cur.data);
    if (cur.isStereo()) e.dataR = conv (cur.dataR);
    e.loopStart = (int) std::lround (cur.loopStart / ratio);
    e.loopLength = (int) std::lround (cur.loopLength / ratio);
    if (! e.isLooped()) e.loopStart = e.loopLength = 0;
    for (auto& p : e.slices) p = (int) std::lround (p / ratio);
    tidySlices (e.slices, (int) e.data.size());
    e.playStart = (int) std::lround (cur.playStart / ratio);
    e.playEnd = cur.playEnd > 0 ? (int) std::lround (cur.playEnd / ratio) : 0;
    mapRange (e, 0, 0, 0);
    if (e.natRate > 0) e.natRate *= hz / cur.rate;   // the pitch doesn't change
    e.rate = hz;
    selA = (int) std::lround (selA / ratio); selB = (int) std::lround (selB / ratio); cursor = (int) std::lround (cursor / ratio);
    viewStart /= ratio; viewLen /= ratio;
    commit (std::move (e), "RESAMPLED TO " + juce::String (juce::roundToInt (hz)) + " HZ" + (raw ? " (RAW)" : "") + " - PITCH KEPT");
    rateBox.setValue (juce::roundToInt (hz));
}

// --------------------------------------------------------------- time stretch
StretchSettings SampleEditor::stretchSettings() const
{
    StretchSettings st;
    st.mode = stRevised.getToggleState() ? StretchSettings::Mode::Revised
            : stHard.getToggleState() ? StretchSettings::Mode::Hard
            : stAkaizer.getToggleState() ? StretchSettings::Mode::Akaizer : StretchSettings::Mode::Classic;
    st.cycleFreq = stFreqLink.getToggleState() ? 0 : stFreq.getValue();
    st.stereoQuirk = stQuirk.getToggleState();
    st.sampleRate = inst().rate;   // CYCLE is in 44.1 kHz samples, like Akaizer
    st.timeFactor = stTime.getValue() / 100.0;
    st.semitones = stSemi.getValue();
    st.cents = stCents.getValue();
    st.cycleLength = stCycle.getValue();
    return st;
}

std::vector<std::vector<float>> SampleEditor::stretchedRegion (const StretchSettings& st) const
{
    const auto& in = inst();
    const int a = hasSel() ? selA : 0, b = hasSel() ? selB : length();
    std::vector<std::vector<float>> chans;
    auto take = [&] (const std::vector<int16_t>& d)
    {
        std::vector<float> v ((size_t) (b - a));
        for (int i = a; i < b; ++i) v[(size_t) (i - a)] = d[(size_t) i] / 32768.0f;
        return v;
    };
    chans.push_back (take (in.data));
    if (in.isStereo()) chans.push_back (take (in.dataR));
    return cyclicStretch (chans, st);
}

void SampleEditor::previewStretch (const StretchSettings& st)
{
    if (! inst().hasData()) return;
    auto out = stretchedRegion (st);
    auto audio = std::make_unique<PaulaProcessor::PreviewAudio>();
    audio->rate = inst().rate;
    audio->left = std::move (out[0]);
    if (out.size() > 1) audio->right = std::move (out[1]);
    auto old = proc.startPreview (std::move (audio), 0, -1, loopBtn.getToggleState());
    old.reset();
    previewing = false;   // the playhead would point at the original, so don't draw it
    if (onStatus) onStatus ("PREVIEWING THE STRETCH - APPLY TO KEEP IT");
}

void SampleEditor::applyStretch (const StretchSettings& st)
{
    const auto& cur = inst();
    if (! cur.hasData()) return;
    const int a = hasSel() ? selA : 0, b = hasSel() ? selB : length();
    auto out = stretchedRegion (st);
    pushUndo();
    Instrument e = cur;
    auto toI = [] (const std::vector<float>& v)
    {
        std::vector<int16_t> o (v.size());
        // (x 32768: exactly the inverse of reading the sample, so AKAIZER stays bit-exact)
        for (size_t i = 0; i < v.size(); ++i) o[i] = (int16_t) juce::jlimit (-32768, 32767, (int) std::lround (v[i] * 32768.0f));
        return o;
    };
    auto splice = [&] (std::vector<int16_t>& d, const std::vector<float>& mid)
    {
        std::vector<int16_t> nd (d.begin(), d.begin() + a);
        auto m = toI (mid);
        nd.insert (nd.end(), m.begin(), m.end());
        nd.insert (nd.end(), d.begin() + b, d.end());
        d.swap (nd);
    };
    splice (e.data, out[0]);
    if (cur.isStereo()) splice (e.dataR, out[1]);
    const int newLen = (int) out[0].size();
    // keep the loop sensible: a stretched whole sample scales its loop, otherwise clamp
    if (! hasSel() && e.loopLength >= 4)
    {
        e.loopStart = (int) std::lround (e.loopStart * st.timeFactor);
        e.loopLength = (int) std::lround (e.loopLength * st.timeFactor);
    }
    if (! e.isLooped()) e.loopStart = e.loopLength = 0;
    mapSlices (e, a, b, newLen);
    mapRange (e, a, b, newLen);
    if (hasSel()) { selB = selA + newLen; }
    else { viewStart = 0; viewLen = newLen; }
    stop();
    commit (std::move (e), juce::String ("STRETCHED ") + (st.mode == StretchSettings::Mode::Classic ? "(CLASSIC) " : st.mode == StretchSettings::Mode::Revised ? "(REVISED) "
                                                          : st.mode == StretchSettings::Mode::Akaizer ? "(AKAIZER) " : "(HARD) ")
                         + juce::String (juce::roundToInt (st.timeFactor * 100)) + "%"
                         + (st.semitones != 0 || st.cents != 0 ? " " + juce::String (st.semitones + st.cents / 100.0, 2) + " ST" : juce::String()));
}
// --------------------------------------------------------------- loop points
template <typename Fn> void SampleEditor::editInPlace (const juce::String& what, bool merge, Fn&& fn)
{
    proc.history.instrument (proc.editorState.instrument, what, merge);
    proc.withLock ([&] { fn (proc.song.instruments[(size_t) proc.editorState.instrument]); });
    syncLoopControls();
    repaint();
    if (onChanged) onChanged();
}

void SampleEditor::setLoop (int start, int end, bool on)
{
    const int len = length();
    if (on && len < 4) { if (onStatus) onStatus ("THE SAMPLE IS TOO SHORT TO LOOP"); syncLoopControls(); return; }
    start = juce::jlimit (0, std::max (0, len - 4), std::min (start, end));
    end = juce::jlimit (start + 4, len, std::max (end, start + 4));
    editInPlace (on ? "LOOP POINTS" : "LOOP OFF", on, [&] (Instrument& in)
    {
        if (on) { in.loopStart = start; in.loopLength = end - start; }
        else { in.loopStart = 0; in.loopLength = 0; }
    });
    if (onStatus) onStatus (on ? "LOOP " + juce::String (start) + " - " + juce::String (end) + (inst().pingPong ? " (PING-PONG)" : "") : juce::String ("LOOP OFF"));
}

void SampleEditor::setPingPong (bool on)
{
    editInPlace (on ? "PING-PONG ON" : "PING-PONG OFF", false, [on] (Instrument& in) { in.pingPong = on; });
    if (onStatus) onStatus (on ? (inst().isLooped() ? "PING-PONG LOOP: PLAYS THE LOOP BACK AND FORTH" : "PING-PONG ON - TURN LOOP ON TO HEAR IT")
                               : juce::String ("FORWARD LOOP"));
}

// --------------------------------------------------------------- START / END, TOOLS..., SAVE...
void SampleEditor::openFit (int lines)
{
    instrumentSelected();
    const auto& in = inst();
    if (! in.hasData()) { if (onStatus) onStatus ("THIS INSTRUMENT HAS NO SAMPLE"); return; }
    if (in.hasRange()) setSelection (in.rangeStart(), in.rangeEnd()); else setSelection (0, 0);
    showStretch (true);
    stLines.setValue (juce::jlimit (1, 256, lines));
    stFit.onClick();
    if (onStatus) onStatus ("STRETCH TO FIT " + juce::String (lines) + " LINES (THE PITCH STAYS) - PREVIEW, THEN APPLY (BEAT SYNC CAN STAY ON: IT THEN PLAYS AS IT IS)");
}

void SampleEditor::setPlayRange (int start, int end)
{
    const int n = length();
    if (n < 8) return;
    start = juce::jlimit (0, n - 4, start);
    end = juce::jlimit (start + 4, n, end <= 0 ? n : end);
    editInPlace ("START / END", false, [&] (Instrument& in) { in.playStart = start; in.playEnd = end >= n ? 0 : end; });
    if (onStatus) onStatus (start == 0 && end == n ? juce::String ("START / END: ALL OF IT PLAYS")
                                                   : "START / END: PLAYS " + juce::String (start) + " - " + juce::String (end) + " (THE REST STAYS)");
}

void SampleEditor::askValue (const juce::String& title, const juce::String& prompt, double def, std::function<void (double)> then)
{
    auto* w = new juce::AlertWindow (title, prompt, juce::MessageBoxIconType::NoIcon);
    w->addTextEditor ("v", juce::String (def));
    w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<SampleEditor> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w, then] (int r)
    {
        if (r != 1 || safe == nullptr) return;
        const auto t = w->getTextEditorContents ("v").trim();
        if (t.containsAnyOf ("0123456789")) then (t.getDoubleValue());
    }), true);
}

void SampleEditor::showTools()
{
    juce::Component::SafePointer<SampleEditor> safe (this);
    auto tool = [safe] (Tool t, double v = 0) { return [safe, t, v] { if (safe != nullptr) safe->applyTool (t, v); }; };
    const juce::String where = hasSel() ? " (THE SELECTION)" : "";
    showMenu ("SAMPLE TOOLS" + where, {
        { "COPY TO A NEW INSTRUMENT" + where + " (CMD+D)", [safe] { if (safe != nullptr) safe->copyToNewInstrument(); } },
        { "SPLIT INTO STEMS... (DRUMS, BASS, OTHER, VOCALS)", [safe] { if (safe != nullptr && safe->onStems) safe->onStems(); } },
        { "GAIN... (DB)", [safe] { if (safe != nullptr) safe->askValue ("Gain", "Gain in dB (-48 to +48)", 3.0, [safe] (double v) { if (safe != nullptr) safe->applyTool (Tool::Gain, v); }); } },
        { "NORMALISE (MAX VOL)", [safe] { if (safe != nullptr) safe->apply (Op::Normalise); } },
        { "REMOVE DC", tool (Tool::RemoveDc) },
        { "TRIM SILENCE (BOTH ENDS)", tool (Tool::TrimSilence) },
        { "INSERT SILENCE... (MS, AT THE CURSOR)", [safe] { if (safe != nullptr) safe->askValue ("Insert silence", "Milliseconds of silence at the cursor", 100.0, [safe] (double v) { if (safe != nullptr) safe->applyTool (Tool::InsertSilence, v); }); } },
        { "CROSSFADE LOOP... (MS)", [safe] { if (safe != nullptr) safe->askValue ("Crossfade loop", "Crossfade length in milliseconds", 20.0, [safe] (double v) { if (safe != nullptr) safe->applyTool (Tool::CrossfadeLoop, v); }); } },
        { "PITCH... (SEMITONES, RESAMPLED)", [safe] { if (safe != nullptr) safe->askValue ("Pitch", "Semitones up (+) or down (-)", 12.0, [safe] (double v) { if (safe != nullptr) safe->applyTool (Tool::Pitch, v); }); } },
        { "SWAP LEFT / RIGHT", tool (Tool::SwapSides) },
        { "START / END = THE SELECTION", tool (Tool::RangeFromSelection) },
        { "START / END = ALL OF IT", tool (Tool::RangeReset) },
        { "SAVE SAMPLE...", [safe] { if (safe != nullptr) safe->saveSample(); } },
    });
}

void SampleEditor::applyTool (Tool t, double v)
{
    const auto& cur = inst();
    if (! cur.hasData()) { if (onStatus) onStatus ("THIS INSTRUMENT HAS NO SAMPLE"); return; }
    const int len = length();
    const bool sel = hasSel();
    const int a = sel ? selA : 0, b = sel ? selB : len;
    if (t == Tool::RangeFromSelection) { if (! sel) { if (onStatus) onStatus ("SELECT SOMETHING FIRST (DRAG IN THE WAVEFORM)"); return; } setPlayRange (a, b); return; }
    if (t == Tool::RangeReset) { setPlayRange (0, len); return; }
    Instrument e = cur;
    juce::String msg;
    switch (t)
    {
        case Tool::Gain:
            v = juce::jlimit (-48.0, 48.0, v);
            sampleGain (e.data, a, b, v);
            if (e.isStereo()) sampleGain (e.dataR, a, b, v);
            msg = "GAIN " + juce::String (v > 0 ? "+" : "") + juce::String (v, 1) + " DB";
            break;
        case Tool::RemoveDc:
            removeDc (e.data, a, b);
            if (e.isStereo()) removeDc (e.dataR, a, b);
            msg = "DC REMOVED";
            break;
        case Tool::TrimSilence:
        {
            int s0 = 0, s1 = 0;
            if (! findSoundBounds (e, -60.0, s0, s1)) { if (onStatus) onStatus ("IT'S ALL SILENCE"); return; }
            if (s0 == 0 && s1 == len) { if (onStatus) onStatus ("NO SILENCE AT THE ENDS"); return; }
            cropTo (e, s0, s1);
            selA = selB = 0; cursor = 0; viewStart = 0; viewLen = s1 - s0;
            msg = "TRIMMED " + fmt (len - (s1 - s0)) + " SAMPLES OF SILENCE";
            break;
        }
        case Tool::InsertSilence:
        {
            const int frames = (int) std::lround (juce::jlimit (1.0, 60000.0, v) / 1000.0 * e.rate);
            const int at = sel ? selA : cursor;
            insertSilence (e, at, frames);
            selA = at; selB = at + frames;
            msg = "INSERTED " + juce::String (v, 0) + " MS OF SILENCE";
            break;
        }
        case Tool::CrossfadeLoop:
        {
            const int frames = (int) std::lround (juce::jlimit (1.0, 5000.0, v) / 1000.0 * e.rate);
            if (! crossfadeLoop (e, frames)) { if (onStatus) onStatus (e.isLooped() ? "NO ROOM: THE LOOP NEEDS SOUND BEFORE IT" : "TURN THE LOOP ON FIRST"); return; }
            msg = "LOOP CROSSFADED (" + juce::String (v, 0) + " MS)";
            break;
        }
        case Tool::Pitch:
            v = juce::jlimit (-48.0, 48.0, v);
            if (std::abs (v) < 0.01) return;
            pitchBy (e, v, a, b);
            if (sel) selB = selA + (int) std::lround ((b - a) / std::pow (2.0, v / 12.0));
            else { viewStart = 0; viewLen = (double) e.data.size(); }
            msg = "PITCH " + juce::String (v > 0 ? "+" : "") + juce::String (v, 2) + " ST (RESAMPLED)";
            break;
        case Tool::SwapSides:
            if (! e.isStereo()) { if (onStatus) onStatus ("IT'S MONO - NOTHING TO SWAP"); return; }
            swapSides (e);
            msg = "LEFT AND RIGHT SWAPPED";
            break;
        default: return;
    }
    pushUndo();
    commit (std::move (e), msg);
}

bool SampleEditor::saveSampleTo (const juce::File& f, juce::String& error)
{
    Instrument copy;
    proc.withLock ([&] { copy = inst(); });
    return prv::writeInstrumentWav (copy, f, error);
}

void SampleEditor::saveSample()
{
    const auto& in = inst();
    if (! in.hasData()) { if (onStatus) onStatus ("THIS INSTRUMENT HAS NO SAMPLE"); return; }
    auto& st = proc.editorState;
    const juce::String name = juce::File::createLegalFileName (in.name.empty() ? juce::String ("SAMPLE") : juce::String (in.name)) + ".wav";
    const juce::File start = (storage::isSet (storage::Place::Bounces) && storage::chosen (storage::Place::Bounces).isDirectory() ? storage::chosen (storage::Place::Bounces) : prv::startFolder (st.lastFolder, "sampleSaveFolder")).getChildFile (name);
    chooser = std::make_unique<juce::FileChooser> ("Save the sample as a WAV", start, "*.wav");
    juce::Component::SafePointer<SampleEditor> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [safe] (const juce::FileChooser& fc)
    {
        if (safe == nullptr) return;
        auto f = fc.getResult();
        if (f == juce::File()) return;
        if (! f.hasFileExtension ("wav")) f = f.withFileExtension ("wav");
        prv::rememberFolder (safe->proc.editorState.lastFolder, "sampleSaveFolder", f.getParentDirectory());
        juce::String err;
        if (safe->saveSampleTo (f, err)) { if (safe->onStatus) safe->onStatus ("SAVED " + f.getFileName() + " IN " + f.getParentDirectory().getFullPathName()); }
        else if (safe->onStatus) safe->onStatus ("ERROR: " + err);
    });
}

// --------------------------------------------------------------- slicing
int SampleEditor::sliceAt (int pos) const
{
    const auto& sl = inst().slices;
    int found = -1;
    for (int i = 0; i < (int) sl.size(); ++i) if (sl[(size_t) i] <= pos) found = i;
    return found;
}

void SampleEditor::selectSlice (int index, bool playIt)
{
    int a = 0, b = 0;
    if (! inst().sliceRange (index, a, b)) return;
    selectedSlice = index;
    selA = a; selB = b; cursor = a;
    updateJamRange();
    if (playIt) play (true);
    if (onStatus) onStatus ("SLICE " + juce::String (index + 1) + " OF " + juce::String (inst().numSlices()) + ": " + juce::String (a) + " - " + juce::String (b)
                            + (inst().sliceKeys ? " (KEY " + juce::String (noteName ((uint8_t) juce::jlimit (1, (int) kNoteMax, 37 + index))) + ")" : juce::String()));
    repaint();
}

void SampleEditor::autoSlice (float sensitivity)
{
    const auto& in = inst();
    if (! in.hasData()) { if (onStatus) onStatus ("THIS INSTRUMENT HAS NO SAMPLE"); return; }
    auto found = detectSlices (in.data, in.dataR, in.rate, sensitivity);
    editInPlace ("AUTO SLICE", false, [&] (Instrument& i2) { std::swap (i2.slices, found); });
    selectedSlice = -1;
    if (onStatus) onStatus ("FOUND " + juce::String (inst().numSlices()) + " SLICES (SENS " + juce::String (juce::roundToInt (sensitivity * 100))
                            + " - HIGHER FINDS QUIETER HITS)");
}

void SampleEditor::evenSlice (int count)
{
    if (! inst().hasData()) { if (onStatus) onStatus ("THIS INSTRUMENT HAS NO SAMPLE"); return; }
    auto sl = evenSlices (length(), count);
    editInPlace ("EVEN SLICES", false, [&] (Instrument& in) { std::swap (in.slices, sl); });
    selectedSlice = -1;
    if (onStatus) onStatus (juce::String (inst().numSlices()) + " EQUAL SLICES");
}

void SampleEditor::addSliceAt (int pos)
{
    if (! inst().hasData() || pos <= 0 || pos >= length()) { if (onStatus) onStatus ("PUT THE CURSOR INSIDE THE SAMPLE TO ADD A SLICE"); return; }
    auto sl = inst().slices;
    if (std::find (sl.begin(), sl.end(), pos) != sl.end()) return;
    sl.push_back (pos);
    tidySlices (sl, length());
    editInPlace ("ADD SLICE", false, [&] (Instrument& in) { std::swap (in.slices, sl); });
    selectedSlice = sliceAt (pos);
    if (onStatus) onStatus ("ADDED SLICE " + juce::String (selectedSlice + 1) + " - " + juce::String (inst().numSlices()) + " SLICES");
}

void SampleEditor::removeSlice (int index)
{
    auto sl = inst().slices;
    if (index <= 0 || index >= (int) sl.size())
    {
        if (onStatus) onStatus (index == 0 ? "SLICE 1 ALWAYS STARTS AT 0 - USE CLEAR ALL" : "PICK A SLICE TAB FIRST");
        return;
    }
    sl.erase (sl.begin() + index);
    if (sl.size() <= 1) sl.clear();
    editInPlace ("REMOVE SLICE", false, [&] (Instrument& in) { std::swap (in.slices, sl); });
    selectedSlice = -1;
    if (onStatus) onStatus ("REMOVED A SLICE - " + juce::String (inst().numSlices()) + " SLICES");
}

void SampleEditor::clearSlices()
{
    editInPlace ("CLEAR SLICES", false, [] (Instrument& in) { in.slices.clear(); in.sliceKeys = false; });
    selectedSlice = -1;
    if (onStatus) onStatus ("NO SLICES - SXX PLAYS 1/16 PARTS");
}

void SampleEditor::setSliceKeys (bool on)
{
    if (on && inst().numSlices() == 0) evenSlice (slCount.getValue());
    editInPlace (on ? "SLICE TO KEYS ON" : "SLICE TO KEYS OFF", false, [on] (Instrument& in) { in.sliceKeys = on; });
    if (on && selKeysBtn.getToggleState()) setSelKeys (false);   // keys play slices, not the selection
    if (onStatus) onStatus (on ? "NOTES PLAY SLICES: C-3 = SLICE 1, C#3 = SLICE 2 ... (IN PATTERNS TOO)" : juce::String ("NOTES PLAY THE WHOLE SAMPLE"));
}

// ---- (v0.97) SXX PARTS
int SampleEditor::sxxTagAt (juce::Point<float> pt) const
{
    const auto& in = inst();
    if (! showSxx || drawMode || in.numSlices() > 0 || ! in.hasData()) return -1;
    const float px = Theme::px, h = px * 9;
    if (pt.y < waveArea.getBottom() - h || pt.y > waveArea.getBottom()) return -1;
    const double lo = in.rangeStart(), hi = in.rangeEnd();
    const int parts = in.sxxPartCount();
    for (int k = parts - 1; k >= 0; --k)
    {
        const float x = sampleToX (lo + std::floor (k * (hi - lo) / parts));
        if (pt.x >= x && pt.x <= x + PixelFont::textWidth ("S00", px) + px * 3) return k;
    }
    return -1;
}

void SampleEditor::setSxxParts (int parts)
{
    parts = parts == 32 || parts == 48 || parts == 64 ? parts : 16;
    editInPlace ("SXX PARTS", false, [parts] (Instrument& in) { in.sxxParts = parts; });
    slSxx.setButtonText ("SXX: " + juce::String (parts) + " PARTS");
    repaint();
    if (onStatus)
        onStatus ("SXX PARTS: " + juce::String (parts) + " - S00 TO S" + juce::String::toHexString (parts - 1).toUpperCase().paddedLeft ('0', 2)
                  + (inst().numSlices() > 0 ? juce::String (" (WHEN IT HAS NO SLICES)") : juce::String (" - A " + juce::String (parts / 16) + "-BAR BREAK IN 16THS")));
}

void SampleEditor::showSxxMenu()
{
    if (! menuHook()) return;
    const int now = inst().sxxPartCount();
    static const int counts[] = { 16, 32, 48, 64 };
    static const char* what[] = { "1 BAR OF 16THS", "2 BARS OF 16THS", "3 BARS OF 16THS", "4 BARS OF 16THS" };
    juce::StringArray items;
    for (int i = 0; i < 4; ++i)
        items.add (juce::String (counts[i]) + " PARTS (" + what[i] + ", S00-S" + juce::String::toHexString (counts[i] - 1).toUpperCase().paddedLeft ('0', 2) + ")"
                   + (counts[i] == now ? "  - NOW" : ""));
    const bool snap = inst().sxxSnap;
    items.add (snap ? "SNAP TO HITS: ON (EACH PART STARTS ON THE NEAREST HIT) - TURN OFF" : "SNAP TO HITS: OFF (EXACT EQUAL PARTS) - TURN ON");
    juce::Component::SafePointer<SampleEditor> safe (this);
    menuHook() ("SXX WITH NO SLICES: HOW MANY PARTS?", items, [safe, snap] (int a)
    {
        if (safe == nullptr) return;
        if (a >= 0 && a < 4) safe->setSxxParts (counts[a]);
        else if (a == 4) safe->setSxxSnap (! snap);
    });
}

void SampleEditor::setSxxSnap (bool on)
{
    editInPlace (on ? "SXX SNAP ON" : "SXX SNAP OFF", false, [on] (Instrument& in) { in.sxxSnap = on; });
    sxxCacheKey.clear();
    repaint();
    if (onStatus) onStatus (on ? "SXX PARTS SNAP TO HITS: EACH STARTS ON THE NEAREST DRUM HIT"
                               : juce::String ("SXX PARTS: EXACT EQUAL CUTS OF START..END"));
}

void SampleEditor::setPlayThru (bool on)
{
    editInPlace (on ? "PLAY THRU ON" : "PLAY THRU OFF", false, [on] (Instrument& in) { in.sliceThru = on; });
    slThru.setToggleState (on, juce::dontSendNotification);
    repaint();
    if (onStatus) onStatus (on ? "PLAY THRU ON: A SLICE OR SXX STARTS AT ITS POINT AND PLAYS ON TO THE END"
                               : juce::String ("PLAY THRU OFF: A SLICE OR SXX STOPS AT ITS END"));
}
} // namespace prv::ui
