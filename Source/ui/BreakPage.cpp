// Paula's Revenge - the BREAK page (see BreakPage.h)
#include "BreakPage.h"
#include "ChoiceBox.h"
#include "../engine/Groove.h"
#include "../engine/Slicer.h"

namespace prv::ui
{
namespace
{
    juce::String hex2 (int v) { return juce::String::toHexString (v).toUpperCase().paddedLeft ('0', 2); }
    juce::Colour kindColour (HitKind k)
    {
        const auto& sk = Theme::skin;
        switch (k)
        {
            case HitKind::Kick:  return sk.hot;
            case HitKind::Snare: return sk.accentMod;
            case HitKind::Hat:   return sk.accentSel;
            default:             return sk.dim;
        }
    }
}

BreakPage::BreakPage (PaulaProcessor& p) : proc (p)
{
    Theme::markDarkPage (*this);
    setWantsKeyboardFocus (true);
    setOpaque (true);
    for (auto* b : { &closeBtn, &insDown, &insUp, &autoBtn, &evenBtn, &sensDown, &sensUp, &barsDown, &barsUp, &trackDown, &trackUp,
                     &makeBtn, &chopBtn, &playBtn, &stopBtn, &fitBtn, &keepBtn, &shuffleBtn, &ghostBtn, &halfBtn, &doubleBtn, &variationsBtn, &fillBtn,
                     &styleBtn, &wildDown, &wildUp, &editMeBtn, &mutateBtn, &rerollBtn })
        addAndMakeVisible (*b);
    for (auto& b : rebuildBtns) addAndMakeVisible (b);
    closeBtn.onClick = [this] { if (onClose) onClose(); };
    auto& st = proc.editorState;
    auto syncKeep = [this] { keepBtn.setToggleState (proc.song.instruments[(size_t) instrument()].stretchMode > 0, juce::dontSendNotification); };
    insDown.onClick = [this, &st, syncKeep] { st.instrument = (st.instrument + kMaxInstruments - 1) % kMaxInstruments; syncKeep(); changed(); };
    insUp.onClick   = [this, &st, syncKeep] { st.instrument = (st.instrument + 1) % kMaxInstruments; syncKeep(); changed(); };
    autoBtn.onClick = [this] { sliceAuto(); };
    evenBtn.onClick = [this] { sliceEven(); };
    sensDown.onClick = [this] { sens = std::max (1, sens - 5); repaint(); };
    sensUp.onClick   = [this] { sens = std::min (100, sens + 5); repaint(); };
    barsDown.onClick = [this] { bars = std::max (1, bars / 2); repaint(); };
    barsUp.onClick   = [this] { bars = std::min (4, bars * 2); repaint(); };
    trackDown.onClick = [this, &st] { st.track = std::max (0, st.track - 1); changed(); };
    trackUp.onClick   = [this, &st] { st.track = std::min (proc.song.numTracks - 1, st.track + 1); changed(); };
    makeBtn.onClick = [this] { makeBlock(); };
    chopBtn.onClick = [this] { chopHere(); };
    phraseBtn.onClick = [this] { toPhrase(); };
    addAndMakeVisible (phraseBtn);
    playBtn.onClick = [this, &st] { proc.withLock ([&] { proc.player.playBlock (proc.song.safeBlock (st.block)); }); status ("PLAYING BLOCK " + juce::String (st.block).paddedLeft ('0', 3)); };
    stopBtn.onClick = [this] { proc.withLock ([&] { proc.player.stop(); }); };
    fitBtn.setToggleState (true, juce::dontSendNotification);
    shuffleBtn.onClick = [this] { reEdit (0); };
    ghostBtn.onClick   = [this] { reEdit (1); };
    halfBtn.onClick    = [this] { reEdit (2); };
    doubleBtn.onClick  = [this] { reEdit (3); };
    for (int i = 0; i < kRebuilds; ++i) rebuildBtns[i].onClick = [this, i] { rebuildAs (i); };
    // BREAK LAB
    styleBtn.onClick = [this] { setLabStyle ((labStyle + 1) % kLabStyles); };
    wildDown.onClick = [this] { labWild = std::max (0, labWild - 10); repaint(); };
    wildUp.onClick   = [this] { labWild = std::min (100, labWild + 10); repaint(); };
    editMeBtn.onClick = [this] { editMe(); };
    mutateBtn.onClick = [this] { mutate(); };
    rerollBtn.onClick = [this] { rerollBar(); };
    variationsBtn.onClick = [this] { variations(); };
}

int BreakPage::instrument() const { return juce::jlimit (0, kMaxInstruments - 1, proc.editorState.instrument); }

juce::String BreakPage::insName (int i) const
{
    const auto& in = proc.song.instruments[(size_t) i];
    return hex2 (i + 1) + " " + (in.name.empty() ? juce::String (in.hasData() ? "(NO NAME)" : "(EMPTY)") : juce::String (in.name).toUpperCase());
}

void BreakPage::opened()
{
    // (the cursor's instrument; when that's empty, the first one with a sample)
    auto& st = proc.editorState;
    if (! proc.song.instruments[(size_t) instrument()].hasData())
        for (int i = 0; i < kMaxInstruments; ++i) if (proc.song.instruments[(size_t) i].hasData()) { st.instrument = i; break; }
    keepBtn.setToggleState (proc.song.instruments[(size_t) instrument()].stretchMode > 0, juce::dontSendNotification);
    grabKeyboardFocus();
    status ("BREAK: SLICE IT, MAKE BLOCK, THEN RE-EDIT - RIGHT-CLICK A SLICE TO SAY WHAT IT IS");
    repaint();
}

void BreakPage::tick()
{
    // (the cursor's block can change under us: the grid follows it)
    static int lastBlock = -1, lastPlayLine = -1;
    const int line = proc.player.isPlaying() ? proc.shownPosition().line : -1;
    if (proc.editorState.block != lastBlock || line != lastPlayLine) { lastBlock = proc.editorState.block; lastPlayLine = line; repaint (gridArea.toNearestInt().expanded (4)); }
}

const std::vector<HitKind>& BreakPage::kinds()
{
    const int ins = instrument();
    const auto& in = proc.song.instruments[(size_t) ins];
    if (ins != kindIns || in.slices != kindSlices)
    {
        kindCache = classifySlices (in);
        kindSlices = in.slices;
        kindIns = ins;
    }
    return kindCache;
}

void BreakPage::setKind (int slice, HitKind k)
{
    kinds();
    if (slice >= 0 && slice < (int) kindCache.size()) { kindCache[(size_t) slice] = k; repaint(); }
}

bool BreakPage::ensureSlices (int ins)
{
    const auto& in = proc.song.instruments[(size_t) ins];
    if (! in.hasData()) { status ("INSTRUMENT " + hex2 (ins + 1) + " HAS NO SAMPLE - LOAD A BREAK FIRST"); return false; }
    if (in.numSlices() >= 2 && in.sliceKeys) return true;
    proc.history.instrument (ins, "BREAK: SLICE");
    proc.withLock ([&]
    {
        auto& w = proc.song.instruments[(size_t) ins];
        if (w.numSlices() < 2)
        {
            auto sl = detectSlices (w.data, w.dataR, w.rate > 0 ? w.rate : kAmigaC3Rate, sens / 100.0f, 32);
            if (sl.size() < 2) sl = evenSlices ((int) w.data.size(), 16);
            w.slices = sl;
        }
        w.sliceKeys = true;
    });
    return true;
}

void BreakPage::sliceAuto()
{
    const int ins = instrument();
    const auto& in = proc.song.instruments[(size_t) ins];
    if (! in.hasData()) { status ("NO SAMPLE IN INSTRUMENT " + hex2 (ins + 1)); return; }
    proc.history.instrument (ins, "BREAK: AUTO SLICE");
    int n = 0;
    // (PR-AUD-001) the detection runs here (it reads the song, which only this thread changes); only the result is swapped
    // in under the lock - it used to run with the audio waiting
    auto found = detectSlices (in.data, in.dataR, in.rate > 0 ? in.rate : kAmigaC3Rate, sens / 100.0f, 64);
    proc.withLock ([&]
    {
        auto& w = proc.song.instruments[(size_t) ins];
        std::swap (w.slices, found);
        w.sliceKeys = true;
        n = w.numSlices();
    });
    const auto& k = kinds();
    int kk = 0, ss = 0, hh = 0;
    for (auto x : k) { kk += x == HitKind::Kick; ss += x == HitKind::Snare; hh += x == HitKind::Hat; }
    status ("FOUND " + juce::String (n) + " HITS: " + juce::String (kk) + " KICKS, " + juce::String (ss) + " SNARES, " + juce::String (hh) + " HATS (SENS " + juce::String (sens) + ")");
    changed();
}

void BreakPage::sliceEven()
{
    const int ins = instrument();
    const auto& in = proc.song.instruments[(size_t) ins];
    if (! in.hasData()) { status ("NO SAMPLE IN INSTRUMENT " + hex2 (ins + 1)); return; }
    proc.history.instrument (ins, "BREAK: EVEN SLICES");
    proc.withLock ([&] { auto& w = proc.song.instruments[(size_t) ins]; w.slices = evenSlices ((int) w.data.size(), 16 * bars); w.sliceKeys = true; });
    status ("SLICED INTO " + juce::String (16 * bars) + " EVEN 16THS");
    changed();
}

int BreakPage::partLines() const
{
    return proc.song.blocks[(size_t) proc.song.safeBlock (proc.editorState.block)].lines;
}

int BreakPage::chopHere()
{
    const int ins = instrument();
    if (! ensureSlices (ins)) return 0;
    auto& st = proc.editorState;
    const int blk = proc.song.safeBlock (st.block);
    proc.history.block (blk, "BREAK: CHOP");
    int placed = 0;
    proc.withLock ([&]
    {
        auto& b = proc.song.blocks[(size_t) blk];
        const int span = std::min (b.lines, 16 * bars);
        placed = prv::chopToPattern (proc.song, ins, blk, st.track, span);
        for (int l = span; l < b.lines; ++l) b.at (l, st.track) = b.at (l % span, st.track);   // (again to the block's end)
        auto& w = proc.song.instruments[(size_t) ins];
        if (fitBtn.getToggleState()) w.syncLines = span;
        // KEEP PITCH: fitted by stretching (the window's timer makes the stretch)
        if (fitBtn.getToggleState() && keepBtn.getToggleState() && w.stretchMode == 0) w.stretchMode = 1;
    });
    status ("CHOPPED " + juce::String (placed) + " SLICES INTO BLOCK " + juce::String (blk).paddedLeft ('0', 3) + ", TRACK " + juce::String (st.track + 1)
            + (fitBtn.getToggleState() ? " - FITTED TO THE TEMPO (BEAT SYNC " + juce::String (std::min (partLines(), 16 * bars)) + " LINES)" : juce::String()));
    changed();
    return placed;
}

int BreakPage::toPhrase()
{
    const int ins = instrument();
    if (! ensureSlices (ins)) return -1;
    if ((int) proc.song.instruments[(size_t) ins].phrases.size() >= kMaxPhrases) { status ("16 PHRASES IS THE MOST AN INSTRUMENT CAN HAVE"); return -1; }
    proc.history.instrument (ins, "BREAK: TO PHRASE");
    int k = -1;
    proc.withLock ([&]
    {
        const auto& w = proc.song.instruments[(size_t) ins];
        const double secs = (double) w.data.size() / std::max (1.0, w.rate);
        k = prv::chopToPhrase (proc.song, ins, -1, secs / (16.0 * std::max (1, bars)));   // (its own slices, over BARS)
    });
    if (k < 0) { status ("NOTHING TO CHOP"); return -1; }
    const auto n = juce::String::toHexString (k + 1).toUpperCase().paddedLeft ('0', 2);
    changed();
    if (onOpenPhrase) onOpenPhrase (k);
    status ("PHRASE " + n + " OF INSTRUMENT " + juce::String::toHexString (ins + 1).toUpperCase().paddedLeft ('0', 2)
            + ": THE BREAK, CHOPPED - " + (k == 0 ? juce::String ("ANY NOTE PLAYS IT") : "@" + n + " ON A NOTE PLAYS IT"));
    return k;
}

int BreakPage::makeBlock()
{
    const int ins = instrument();
    if (! proc.song.instruments[(size_t) ins].hasData()) { status ("INSTRUMENT " + hex2 (ins + 1) + " HAS NO SAMPLE - LOAD A BREAK FIRST"); return -1; }
    if (proc.song.blocks.size() >= (size_t) kMaxBlocks) { status ("THE SONG HAS 256 BLOCKS ALREADY"); return -1; }
    proc.history.structure ("BREAK: MAKE BLOCK");
    ensureSlices (ins);
    auto& st = proc.editorState;
    int nb = -1;
    proc.withLock ([&]
    {
        Block fresh;
        fresh.lines = std::max (16 * bars, 64);
        proc.song.blocks.push_back (fresh);
        nb = (int) proc.song.blocks.size() - 1;
        const int at = juce::jlimit (0, (int) proc.song.sequence.size(), st.seqPos + 1);
        proc.song.sequence.insert (proc.song.sequence.begin() + at, nb);
        st.seqPos = at;
        st.block = nb;
    });
    chopHere();
    status ("NEW BLOCK " + juce::String (nb).paddedLeft ('0', 3) + " AT POSITION " + juce::String (st.seqPos).paddedLeft ('0', 3) + ": THE BREAK ON TRACK " + juce::String (st.track + 1)
            + " - NOW RE-EDIT IT");
    changed();
    return nb;
}

void BreakPage::reEdit (int which)
{
    const int ins = instrument();
    if (! ensureSlices (ins)) return;
    auto& st = proc.editorState;
    const int blk = proc.song.safeBlock (st.block);
    static const char* names[] = { "SHUFFLE", "GHOST ROLL", "HALF-TIME", "DOUBLE-TIME" };
    which = juce::jlimit (0, 3, which);
    const auto& k = kinds();
    proc.history.block (blk, juce::String ("BREAK: ") + names[which]);
    int n = 0;
    proc.withLock ([&]
    {
        auto& b = proc.song.blocks[(size_t) blk];
        switch (which)
        {
            case 0: n = resequenceSlices (b, 0, b.lines - 1, st.track, st.track, shuffleSeed++ * 2654435761u); break;
            case 1: n = ghostRoll (b, st.track, ins, k, b.lines); break;
            case 2: n = halfTime (b, st.track, b.lines); break;
            default: n = doubleTime (b, st.track, b.lines); break;
        }
    });
    status (juce::String (names[which]) + ": " + juce::String (n) + " NOTES ON TRACK " + juce::String (st.track + 1) + (which == 0 ? " (AGAIN FOR ANOTHER ORDER)" : "") + " - UNDO GOES BACK");
    changed();
}

void BreakPage::rebuildAs (int i)
{
    const int ins = instrument();
    if (! ensureSlices (ins)) return;
    auto& st = proc.editorState;
    const int blk = proc.song.safeBlock (st.block);
    const auto& k = kinds();
    proc.history.block (blk, juce::String ("BREAK: ") + rebuildName (i));
    int n = 0;
    proc.withLock ([&]
    {
        auto& b = proc.song.blocks[(size_t) blk];
        n = rebuild (b, st.track, ins, k, b.lines, std::max (1, b.lines / 16), rebuildTemplate (i), 0);
    });
    status (juce::String (rebuildName (i)) + ": REBUILT FROM ITS KICKS, SNARES AND HATS (" + juce::String (n) + " NOTES)");
    changed();
}

void BreakPage::setLabStyle (int s)
{
    labStyle = juce::jlimit (0, kLabStyles - 1, s);
    styleBtn.setButtonText (labStyleName (labStyle));
    status (juce::String ("BREAK LAB STYLE: ") + labStyleName (labStyle) + " - EDIT ME TO HEAR IT");
    repaint();
}

LabReport BreakPage::editMe()
{
    LabReport rep;
    const int ins = instrument();
    if (! ensureSlices (ins)) return rep;
    auto& st = proc.editorState;
    const int blk = proc.song.safeBlock (st.block);
    const auto& k = kinds();
    proc.history.block (blk, juce::String ("BREAK LAB: EDIT ME (") + labStyleName (labStyle) + ")");
    const uint32_t seed = labSeed++ * 7919u + (uint32_t) juce::Time::getMillisecondCounter();
    proc.withLock ([&]
    {
        auto& b = proc.song.blocks[(size_t) blk];
        rep = breakLab (b, st.track, ins, k, b.lines, std::max (1, b.lines / 16), labStyle, labWild, seed);
    });
    status (juce::String (labStyleName (labStyle)) + " (WILD " + juce::String (labWild) + "): " + juce::String (rep.text()) + " - EDIT ME AGAIN FOR ANOTHER, UNDO TO GO BACK");
    changed();
    return rep;
}

LabReport BreakPage::mutate()
{
    LabReport rep;
    const int ins = instrument();
    if (! ensureSlices (ins)) return rep;
    auto& st = proc.editorState;
    const int blk = proc.song.safeBlock (st.block);
    const auto& k = kinds();
    proc.history.block (blk, "BREAK LAB: MUTATE");
    const uint32_t seed = labSeed++ * 104729u + (uint32_t) juce::Time::getMillisecondCounter();
    proc.withLock ([&]
    {
        auto& b = proc.song.blocks[(size_t) blk];
        rep = mutateBreak (b, st.track, ins, k, b.lines, std::max (1, b.lines / 16), labStyle, labWild, seed);
    });
    status ("MUTATE: " + juce::String (rep.text()) + " - AGAIN FOR MORE, UNDO TO GO BACK");
    changed();
    return rep;
}

void BreakPage::pickBar (int bar)
{
    pickedBar = bar;
    status ("BAR " + juce::String (bar + 1) + " PICKED - RE-ROLL BAR WRITES IT AGAIN (" + juce::String (labStyleName (labStyle)) + ")");
    repaint();
}

LabReport BreakPage::rerollBar()
{
    LabReport rep;
    const int ins = instrument();
    if (! ensureSlices (ins)) return rep;
    auto& st = proc.editorState;
    const int blk = proc.song.safeBlock (st.block);
    const auto& k = kinds();
    const int bars = std::max (1, proc.song.blocks[(size_t) blk].lines / 16);
    const int bar = pickedBar >= 0 && pickedBar < bars ? pickedBar : bars - 1;
    proc.history.block (blk, "BREAK LAB: RE-ROLL BAR " + juce::String (bar + 1));
    const uint32_t seed = labSeed++ * 15485863u + (uint32_t) juce::Time::getMillisecondCounter();
    proc.withLock ([&]
    {
        auto& b = proc.song.blocks[(size_t) blk];
        rep = prv::rerollBar (b, st.track, ins, k, b.lines, bars, bar, labStyle, labWild, seed);
    });
    status ("BAR " + juce::String (bar + 1) + " RE-ROLLED (" + juce::String (labStyleName (labStyle)) + "): " + juce::String (rep.text()) + " - AGAIN FOR ANOTHER, CLICK THE GRID FOR ANOTHER BAR");
    changed();
    return rep;
}

int BreakPage::variations()
{
    const int ins = instrument();
    if (! ensureSlices (ins)) return 0;
    if (proc.song.blocks.size() + 4 > (size_t) kMaxBlocks) { status ("NO ROOM FOR 4 MORE BLOCKS"); return 0; }
    auto& st = proc.editorState;
    const auto k = kinds();
    proc.history.structure ("BREAK: 4 VARIATIONS");
    int first = -1;
    proc.withLock ([&]
    {
        const int src = proc.song.safeBlock (st.block);
        int at = juce::jlimit (0, (int) proc.song.sequence.size(), st.seqPos + 1);
        for (int v = 0; v < 4; ++v)
        {
            Block b = proc.song.blocks[(size_t) src];
            const int lines = b.lines;
            // each a different rebuild, with a different choice of hits; the last ends in a ghost roll
            rebuild (b, st.track, ins, k, lines, std::max (1, lines / 16), rebuildTemplate (v), v);
            if (v == 3) ghostRoll (b, st.track, ins, k, lines);
            proc.song.blocks.push_back (b);
            const int nb = (int) proc.song.blocks.size() - 1;
            if (first < 0) first = nb;
            proc.song.sequence.insert (proc.song.sequence.begin() + at++, nb);
        }
    });
    status ("4 VARIATIONS: BLOCKS " + juce::String (first).paddedLeft ('0', 3) + "-" + juce::String (first + 3).paddedLeft ('0', 3)
            + " AFTER POSITION " + juce::String (st.seqPos).paddedLeft ('0', 3) + " (" + rebuildName (0) + ", " + rebuildName (1) + ", " + rebuildName (2) + ", " + rebuildName (3) + " + GHOST ROLL)");
    changed();
    return 4;
}

juce::Rectangle<float> BreakPage::waveInner() const
{
    // (as paintWave draws it: inside the frame, the full width)
    return waveArea.reduced (Theme::px);
}

double BreakPage::xToSample (float x) const
{
    const auto& in = proc.song.instruments[(size_t) instrument()];
    const auto w = waveInner();
    return juce::jlimit (0.0, (double) in.data.size(), (x - w.getX()) / std::max (1.0f, w.getWidth()) * (double) in.data.size());
}

float BreakPage::markerX (int i) const
{
    const auto& in = proc.song.instruments[(size_t) instrument()];
    if (i < 0 || i >= in.numSlices() || in.data.empty()) return -1.0f;
    const auto w = waveInner();
    return w.getX() + (float) in.slices[(size_t) i] / (float) in.data.size() * w.getWidth();
}

int BreakPage::sliceAt (float x) const
{
    const auto& in = proc.song.instruments[(size_t) instrument()];
    if (! in.hasData() || in.numSlices() < 1 || ! waveArea.contains (x, waveArea.getCentreY())) return -1;
    const double pos = xToSample (x);
    int found = -1;
    for (int i = 0; i < in.numSlices(); ++i) if (in.slices[(size_t) i] <= pos) found = i;
    return found;
}

int BreakPage::markerAt (float x) const
{
    const auto& in = proc.song.instruments[(size_t) instrument()];
    if (! in.hasData()) return -1;
    const float reach = std::max (4.0f, Theme::px * 1.5f);
    int best = -1; float bestD = reach;
    for (int i = 0; i < in.numSlices(); ++i)
    {
        const float d = std::abs (markerX (i) - x);
        if (d <= bestD) { bestD = d; best = i; }
    }
    return best;
}

void BreakPage::markersChanged (const juce::String& what)
{
    // (the notes play slices; the page's kinds are worked out again for the new slices)
    changed();
    status (what + " - " + juce::String (proc.song.instruments[(size_t) instrument()].numSlices()) + " SLICES"
            + " (DRAG A MARKER TO MOVE IT, DOUBLE-CLICK THE WAVE TO ADD ONE, DOUBLE-CLICK ONE TO DELETE IT)");
}

int BreakPage::addMarker (int pos)
{
    const int ins = instrument();
    const auto& in = proc.song.instruments[(size_t) ins];
    const int len = (int) in.data.size();
    if (! in.hasData() || len < 16) return -1;
    // to the nearest zero crossing (a few milliseconds either way) so the slice starts without a click
    {
        const int reach = std::max (8, (int) ((in.rate > 0 ? (double) in.rate : (double) kAmigaC3Rate) / 500.0));
        int best = -1;
        for (int d = 0; d <= reach && best < 0; ++d)
            for (int p : { pos - d, pos + d })
                if (p > 0 && p < len && ((in.data[(size_t) p - 1] <= 0) != (in.data[(size_t) p] <= 0))) { best = p; break; }
        if (best > 0) pos = best;
    }
    pos = juce::jlimit (1, len - 1, pos);
    auto sl = in.slices;
    if (sl.empty()) sl.push_back (0);
    const int minGap = 16;
    for (int p : sl) if (std::abs (p - pos) < minGap) { status ("THERE'S A MARKER THERE ALREADY"); return -1; }
    sl.push_back (pos);
    tidySlices (sl, len);
    proc.history.instrument (ins, "BREAK: ADD MARKER");
    proc.withLock ([&] { auto& w = proc.song.instruments[(size_t) ins]; w.slices = sl; w.sliceKeys = true; });
    const int idx = (int) (std::find (sl.begin(), sl.end(), pos) - sl.begin());
    selectedMarker = idx < (int) sl.size() ? idx : -1;
    markersChanged ("ADDED MARKER " + juce::String (idx + 1));
    return selectedMarker;
}

bool BreakPage::deleteMarker (int i)
{
    const int ins = instrument();
    auto sl = proc.song.instruments[(size_t) ins].slices;
    if (i == 0) { status ("THE FIRST MARKER ALWAYS STAYS AT THE START"); return false; }
    if (i < 0 || i >= (int) sl.size()) return false;
    sl.erase (sl.begin() + i);
    proc.history.instrument (ins, "BREAK: DELETE MARKER");
    proc.withLock ([&] { auto& w = proc.song.instruments[(size_t) ins]; w.slices = sl; if (sl.size() <= 1) w.sliceKeys = false; });
    selectedMarker = -1;
    markersChanged ("DELETED MARKER " + juce::String (i + 1));
    return true;
}

bool BreakPage::moveMarker (int i, int pos)
{
    // (between its neighbours; no undo point of its own - a drag makes one when it starts)
    const int ins = instrument();
    const auto& in = proc.song.instruments[(size_t) ins];
    if (i <= 0 || i >= in.numSlices()) return false;
    const int len = (int) in.data.size();
    const int lo = in.slices[(size_t) i - 1] + 16;
    const int hi = (i + 1 < in.numSlices() ? in.slices[(size_t) i + 1] : len) - 16;
    if (hi < lo) return false;
    const int p = juce::jlimit (lo, hi, pos);
    proc.withLock ([&] { proc.song.instruments[(size_t) ins].slices[(size_t) i] = p; });
    repaint();
    return true;
}

void BreakPage::mouseMove (const juce::MouseEvent& e)
{
    const bool over = waveArea.contains (e.position) && markerAt (e.position.x) > 0;
    setMouseCursor (over ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
}

void BreakPage::mouseDown (const juce::MouseEvent& e)
{
    grabKeyboardFocus();
    dragMarker = -1; dragMoved = false;
    if (gridArea.contains (e.position))
    {
        // a row of the grid is a bar: pick it for RE-ROLL BAR
        const auto& b = proc.song.blocks[(size_t) proc.song.safeBlock (proc.editorState.block)];
        const int rows = (b.lines + 15) / 16;
        const float ch = std::min (Theme::px * 12, (gridArea.getHeight() - Theme::px * 2) / std::max (1, rows));
        const int row = (int) ((e.position.y - gridArea.getY() - Theme::px) / std::max (1.0f, ch));
        if (row >= 0 && row < rows) pickBar (row);
        return;
    }
    if (! waveArea.contains (e.position)) return;
    const int m = markerAt (e.position.x);
    const int s = sliceAt (e.position.x);
    if (e.mods.isPopupMenu())
    {
        juce::Component::SafePointer<BreakPage> safe (this);
        std::vector<MenuItem> items;
        const int pos = (int) xToSample (e.position.x);
        if (m > 0) items.push_back ({ "DELETE MARKER " + juce::String (m + 1), [safe, m] { if (safe) safe->deleteMarker (m); } });
        else items.push_back ({ "ADD A MARKER HERE", [safe, pos] { if (safe) safe->addMarker (pos); } });
        if (s >= 0)
            for (auto k : { HitKind::Kick, HitKind::Snare, HitKind::Hat, HitKind::Other })
                items.push_back ({ juce::String ("SLICE ") + juce::String (s + 1) + " IS A " + hitName (k), [safe, s, k] { if (safe) safe->setKind (s, k); } });
        showMenu (m > 0 ? "MARKER " + juce::String (m + 1) : "SLICE " + juce::String (s + 1), items);
        return;
    }
    if (m > 0)
    {
        if (e.mods.isAltDown()) { deleteMarker (m); return; }
        // pick it up: a drag moves it
        selectedMarker = m;
        dragMarker = m;
        proc.history.instrument (instrument(), "BREAK: MOVE MARKER " + juce::String (m + 1));
        repaint();
        status ("MARKER " + juce::String (m + 1) + ": DRAG TO MOVE, DELETE KEY OR DOUBLE-CLICK TO TAKE IT AWAY");
        return;
    }
    if (s < 0) return;
    selectedMarker = -1;
    // a click: hear it (slices play from C-3 up)
    const int ins = instrument();
    if (! proc.song.instruments[(size_t) ins].sliceKeys) ensureSlices (ins);
    proc.withLock ([&] { proc.player.jamNoteOn (std::min ((int) kNoteMax, kSliceC3 + s), ins); });
    const auto& k = kinds();
    status ("SLICE " + juce::String (s + 1) + ": " + (s < (int) k.size() ? hitName (k[(size_t) s]) : "?") + " (RIGHT-CLICK TO CHANGE; DOUBLE-CLICK TO ADD A MARKER)");
    repaint();
}

void BreakPage::mouseDrag (const juce::MouseEvent& e)
{
    if (dragMarker <= 0) return;
    if (! dragMoved && e.getDistanceFromDragStart() < 3) return;
    dragMoved = true;
    moveMarker (dragMarker, (int) std::lround (xToSample (e.position.x)));
}

void BreakPage::mouseUp (const juce::MouseEvent&)
{
    if (dragMarker <= 0) return;
    const int m = dragMarker;
    dragMarker = -1;
    if (! dragMoved) { proc.history.dropLast(); return; }   // (just picked: nothing moved)
    markersChanged ("MOVED MARKER " + juce::String (m + 1));
}

void BreakPage::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! waveArea.contains (e.position) || e.mods.isPopupMenu()) return;
    const auto& in = proc.song.instruments[(size_t) instrument()];
    if (! in.hasData()) return;
    const int m = markerAt (e.position.x);
    if (m > 0) { deleteMarker (m); return; }
    if (m == 0) { status ("THE FIRST MARKER ALWAYS STAYS AT THE START"); return; }
    addMarker ((int) std::lround (xToSample (e.position.x)));
}

bool BreakPage::keyPressed (const juce::KeyPress& k)
{
    if ((k.getKeyCode() == juce::KeyPress::deleteKey || k.getKeyCode() == juce::KeyPress::backspaceKey) && selectedMarker > 0)
        return deleteMarker (selectedMarker) || true;
    if ((k.getKeyCode() == juce::KeyPress::leftKey || k.getKeyCode() == juce::KeyPress::rightKey) && selectedMarker > 0)
    {
        // nudge the picked marker (Shift: further)
        const auto& in = proc.song.instruments[(size_t) instrument()];
        const int step = std::max (1, (int) (in.data.size() / std::max (1.0f, waveInner().getWidth()))) * (k.getModifiers().isShiftDown() ? 10 : 1);
        proc.history.instrument (instrument(), "BREAK: NUDGE MARKER", true);
        moveMarker (selectedMarker, in.slices[(size_t) selectedMarker] + (k.getKeyCode() == juce::KeyPress::leftKey ? -step : step));
        markersChanged ("NUDGED MARKER " + juce::String (selectedMarker + 1));
        return true;
    }
    if (k.getKeyCode() == juce::KeyPress::escapeKey) { if (onClose) onClose(); return true; }
    if (k.getKeyCode() == juce::KeyPress::spaceKey) { (proc.player.isPlaying() ? stopBtn : playBtn).triggerClick(); return true; }
    return false;
}

void BreakPage::resized()
{
    const float px = Theme::px;
    auto charsW = [px] (int c) { return (int) (px * 6 * c + px * 4); };
    const int rowH = (int) (px * 11), gap = (int) px;
    auto r = getLocalBounds().reduced ((int) (px * 3));
    auto top = r.removeFromTop (rowH);
    closeBtn.setBounds (top.removeFromRight (charsW (5)));
    titleArea = top.toFloat();
    r.removeFromTop (gap * 2);

    // instrument, slicing, bars
    auto row = r.removeFromTop (rowH);
    insDown.setBounds (row.removeFromLeft (charsW (1))); row.removeFromLeft (gap);
    insArea = row.removeFromLeft (charsW (22)).toFloat(); row.removeFromLeft (gap);
    insUp.setBounds (row.removeFromLeft (charsW (1))); row.removeFromLeft (gap * 4);
    autoBtn.setBounds (row.removeFromLeft (charsW (4))); row.removeFromLeft (gap);
    evenBtn.setBounds (row.removeFromLeft (charsW (7))); row.removeFromLeft (gap * 3);
    sensDown.setBounds (row.removeFromLeft (charsW (1)));
    sensArea = row.removeFromLeft (charsW (8)).toFloat();
    sensUp.setBounds (row.removeFromLeft (charsW (1))); row.removeFromLeft (gap * 3);
    barsDown.setBounds (row.removeFromLeft (charsW (1)));
    barsArea = row.removeFromLeft (charsW (7)).toFloat();
    barsUp.setBounds (row.removeFromLeft (charsW (1)));
    r.removeFromTop (gap * 2);

    // the bottom: three rows of buttons, then the grid of the block
    auto rows = r;
    waveArea = rows.removeFromTop ((int) (rows.getHeight() * 0.36f)).toFloat();
    rows.removeFromTop (gap * 2);
    row = rows.removeFromTop (rowH);
    trackDown.setBounds (row.removeFromLeft (charsW (1)));
    trackArea = row.removeFromLeft (charsW (8)).toFloat();
    trackUp.setBounds (row.removeFromLeft (charsW (1))); row.removeFromLeft (gap * 3);
    makeBtn.setBounds (row.removeFromLeft (charsW (10))); row.removeFromLeft (gap);
    chopBtn.setBounds (row.removeFromLeft (charsW (9))); row.removeFromLeft (gap);
    fitBtn.setBounds (row.removeFromLeft (charsW (12))); row.removeFromLeft (gap);
    keepBtn.setBounds (row.removeFromLeft (charsW (10))); row.removeFromLeft (gap * 3);
    playBtn.setBounds (row.removeFromLeft (charsW (4))); row.removeFromLeft (gap);
    stopBtn.setBounds (row.removeFromLeft (charsW (4))); row.removeFromLeft (gap);
    fillBtn.setBounds (row.removeFromLeft (charsW (4)));
    rows.removeFromTop (gap);
    row = rows.removeFromTop (rowH);
    reLabel = row.removeFromLeft (charsW (8)).toFloat();
    for (auto* b : { &shuffleBtn, &ghostBtn, &halfBtn, &doubleBtn }) { b->setBounds (row.removeFromLeft (charsW (b->getButtonText().length()))); row.removeFromLeft (gap); }
    row.removeFromLeft (gap * 2);
    phraseBtn.setBounds (row.removeFromLeft (std::min (row.getWidth(), charsW (9))));
    rows.removeFromTop (gap);
    row = rows.removeFromTop (rowH);
    rbLabel = row.removeFromLeft (charsW (8)).toFloat();
    for (auto& b : rebuildBtns) { b.setBounds (row.removeFromLeft (charsW (b.getButtonText().length()))); row.removeFromLeft (gap); }
    row.removeFromLeft (gap * 3);
    variationsBtn.setBounds (row.removeFromLeft (charsW (12)));
    // BREAK LAB
    rows.removeFromTop (gap);
    row = rows.removeFromTop (rowH);
    labLabel = row.removeFromLeft (charsW (8)).toFloat();
    styleBtn.setBounds (row.removeFromLeft (charsW (12))); row.removeFromLeft (gap * 3);
    wildDown.setBounds (row.removeFromLeft (charsW (1)));
    wildArea = row.removeFromLeft (charsW (9)).toFloat();
    wildUp.setBounds (row.removeFromLeft (charsW (1))); row.removeFromLeft (gap * 3);
    editMeBtn.setBounds (row.removeFromLeft (charsW (7))); row.removeFromLeft (gap);
    mutateBtn.setBounds (row.removeFromLeft (charsW (6))); row.removeFromLeft (gap);
    rerollBtn.setBounds (row.removeFromLeft (std::min (row.getWidth(), charsW (11))));
    rows.removeFromTop (gap * 2);
    gridTitle = rows.removeFromTop ((int) (PixelFont::textHeight (px) + px * 2)).toFloat();
    gridArea = rows.toFloat();
}

void BreakPage::paintWave (juce::Graphics& g)
{
    const auto& sk = Theme::skin;
    const float px = Theme::px;
    const auto& pal = Theme::palFor (*this);
    g.setColour (sk.bg);
    g.fillRect (waveArea);
    const auto& in = proc.song.instruments[(size_t) instrument()];
    auto w = waveArea.reduced (px);
    const float tabH = PixelFont::textHeight (px) + px * 2;
    auto wave = w.withTrimmedBottom (tabH);
    if (! in.hasData())
    {
        PixelFont::drawCentred (g, "NO SAMPLE - PICK AN INSTRUMENT WITH A BREAK IN IT, OR LOAD ONE", wave, px, sk.dim);
        Theme::bevel (g, waveArea, false, std::max (1.0f, px * 0.5f), pal);
        return;
    }
    const auto& k = kinds();
    const size_t n = in.data.size();
    const float mid = wave.getCentreY(), half = wave.getHeight() * 0.5f - px;
    // the slices' backgrounds, tinted by kind
    for (int i = 0; i < in.numSlices(); ++i)
    {
        int a = 0, e = 0; in.sliceRange (i, a, e);
        const float x0 = wave.getX() + (float) a / n * wave.getWidth(), x1 = wave.getX() + (float) e / n * wave.getWidth();
        const auto c = i < (int) k.size() ? kindColour (k[(size_t) i]) : sk.dim;
        g.setColour (c.withAlpha (0.10f));
        g.fillRect (x0, wave.getY(), x1 - x0, wave.getHeight());
        // its tab: number and letter
        auto tab = juce::Rectangle<float> (x0, w.getBottom() - tabH, std::max (px * 2, x1 - x0), tabH);
        g.setColour (c.withAlpha (0.85f));
        g.fillRect (x0, wave.getY(), std::max (1.0f, px * 0.5f), wave.getHeight() + tabH);
        if (i == selectedMarker || i == dragMarker)
        {
            // the picked marker: thick, in the text colour, with a grip at the top
            g.setColour (sk.text);
            g.fillRect (x0 - px * 0.5f, wave.getY(), std::max (2.0f, px), wave.getHeight() + tabH);
            g.fillRect (x0 - px * 1.5f, wave.getY(), px * 3.0f, px * 2.0f);
        }
        const juce::String label = juce::String (i + 1) + (i < (int) k.size() ? juce::String::charToString ((juce::juce_wchar) hitLetter (k[(size_t) i])) : juce::String());
        if (PixelFont::textWidth (label, px) + px * 2 < tab.getWidth()) PixelFont::drawLeft (g, label, tab.withTrimmedLeft (px * 1.5f), px, c);
        else if (PixelFont::textWidth (label.getLastCharacters (1), px) + px < tab.getWidth()) PixelFont::drawLeft (g, label.getLastCharacters (1), tab.withTrimmedLeft (px), px, c);
    }
    // the wave
    const int cols = std::max (2, (int) (wave.getWidth() / std::max (1.0f, px * 0.5f)));
    const float cw = wave.getWidth() / cols;
    juce::RectangleList<float> bars;
    for (int c = 0; c < cols; ++c)
    {
        const size_t a = n * (size_t) c / (size_t) cols, b = std::max (a + 1, n * (size_t) (c + 1) / (size_t) cols);
        const size_t step = std::max<size_t> (1, (b - a) / 64);
        int lo = 0, hi = 0;
        for (size_t i = a; i < b && i < n; i += step) { lo = std::min<int> (lo, in.data[i]); hi = std::max<int> (hi, in.data[i]); }
        bars.addWithoutMerging ({ wave.getX() + c * cw, mid - hi / 32768.0f * half, std::max (1.0f, cw), std::max (1.0f, (hi - lo) / 32768.0f * half) });
    }
    g.setColour (sk.text.withAlpha (0.85f));
    g.fillRectList (bars);
    Theme::bevel (g, waveArea, false, std::max (1.0f, px * 0.5f), pal);
}

void BreakPage::paintGrid (juce::Graphics& g)
{
    // the cursor's block, the cursor's track: every line as a step (16 to a row = a bar), its slice and kind
    const auto& sk = Theme::skin;
    const float px = Theme::px;
    const auto& pal = Theme::palFor (*this);
    const int blk = proc.song.safeBlock (proc.editorState.block);
    const auto& b = proc.song.blocks[(size_t) blk];
    const int t = proc.editorState.track;
    PixelFont::drawLeft (g, "BLOCK " + juce::String (blk).paddedLeft ('0', 3) + "  TRACK " + juce::String (t + 1) + "  (" + juce::String (b.lines) + " LINES, 16 A ROW)", gridTitle, px, pal.ink);
    g.setColour (sk.bg);
    g.fillRect (gridArea);
    const auto& k = kinds();
    const int rows = (b.lines + 15) / 16;
    auto in = gridArea.reduced (px);
    const float cw = in.getWidth() / 16.0f, ch = std::min (px * 12, in.getHeight() / std::max (1, rows));
    const auto heard = proc.shownPosition();   // (item 55, VDC)
    const int playLine = proc.player.isPlaying() && heard.block == blk ? heard.line : -1;
    for (int l = 0; l < b.lines; ++l)
    {
        auto cell = juce::Rectangle<float> (in.getX() + (l % 16) * cw, in.getY() + (l / 16) * ch, cw, ch).reduced (px * 0.5f);
        if (cell.getBottom() > in.getBottom() + 1) break;
        g.setColour ((l % 4 == 0 ? sk.band : sk.stripe));
        g.fillRect (cell);
        const auto& c = b.at (l, t);
        if (c.note >= kSliceC3 && c.note <= kNoteMax && c.instr == instrument() + 1)
        {
            const int s = c.note - kSliceC3;
            const auto col = s < (int) k.size() ? kindColour (k[(size_t) s]) : sk.text;
            const bool quiet = c.cmd == 0x0C && c.param < 0x20;
            g.setColour (col.withAlpha (quiet ? 0.35f : 0.75f));
            g.fillRect (cell.reduced (px * 0.5f));
            // its edits after it: R a roll, < reversed, P pitched, X cut short (BREAK LAB's, or yours)
            juce::String edits;
            uint8_t pv = 0;
            if (c.has (cmdLetter ('R'), pv)) edits << "R";
            if (c.has (cmdLetter ('U'), pv) && (pv & 1)) edits << "<";
            if (c.has (cmdLetter ('I'), pv) && pv != 0x80) edits << "P";
            if (c.has (0x0E, pv) && (pv >> 4) == 0x0C) edits << "X";
            const juce::String kind = s < (int) k.size() ? juce::String::charToString ((juce::juce_wchar) hitLetter (k[(size_t) s])) : juce::String();
            for (const auto& label : { kind + juce::String (s + 1) + edits, kind + edits, kind })
                if (PixelFont::textWidth (label, px) < cell.getWidth()) { PixelFont::drawCentred (g, label, cell, px, sk.bg); break; }
        }
        else if (c.note > 0)
        {
            g.setColour (sk.dim);
            g.fillRect (cell.reduced (cell.getWidth() * 0.3f, cell.getHeight() * 0.3f));
        }
        if (l == playLine) { g.setColour (sk.text); g.drawRect (cell, std::max (1.0f, px * 0.5f)); }
    }
    // the bar RE-ROLL BAR works on (picked, or the last)
    {
        const int bar = pickedBar >= 0 && pickedBar < rows ? pickedBar : rows - 1;
        const auto r = juce::Rectangle<float> (in.getX(), in.getY() + bar * ch, in.getWidth(), ch);
        if (r.getBottom() <= in.getBottom() + 1) { g.setColour (sk.text); g.drawRect (r, std::max (1.0f, px * 0.75f)); }
    }
    Theme::bevel (g, gridArea, false, std::max (1.0f, px * 0.5f), pal);
}

void BreakPage::paint (juce::Graphics& g)
{
    const auto& pal = Theme::palFor (*this);
    const float px = Theme::px;
    g.fillAll (pal.panel);
    PixelFont::drawLeft (g, "BREAK", titleArea, px, pal.ink);
    // the instrument
    g.setColour (Theme::skin.bg);
    g.fillRect (insArea);
    Theme::bevel (g, insArea, false, std::max (1.0f, px * 0.5f), pal);
    auto nm = insName (instrument());
    while (nm.length() > 3 && PixelFont::textWidth (nm, px) > insArea.getWidth() - px * 3) nm = nm.dropLastCharacters (1);
    PixelFont::drawLeft (g, nm, insArea.withTrimmedLeft (px * 2), px, Theme::skin.text);
    PixelFont::drawCentred (g, "SENS " + juce::String (sens), sensArea, px, pal.ink);
    PixelFont::drawCentred (g, juce::String (bars) + (bars == 1 ? " BAR" : " BARS"), barsArea, px, pal.ink);
    PixelFont::drawCentred (g, "TRACK " + juce::String (track() + 1), trackArea, px, pal.ink);
    PixelFont::drawLeft (g, "RE-EDIT", reLabel, px, pal.ink);
    PixelFont::drawLeft (g, "REBUILD", rbLabel, px, pal.ink);
    PixelFont::drawLeft (g, "LAB", labLabel, px, pal.ink);
    PixelFont::drawCentred (g, "WILD " + juce::String (labWild), wildArea, px, pal.ink);
    paintWave (g);
    paintGrid (g);
}
} // namespace prv::ui
