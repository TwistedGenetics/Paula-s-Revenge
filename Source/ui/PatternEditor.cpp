// Paula's Revenge - the pattern (block) editor
#include "modern/PolarPaint.h"
#include <map>
#include "PatternEditor.h"
#include "InlineEdit.h"
#include "SeqEditor.h"
#include "../engine/Groove.h"
#include "ChoiceBox.h"
#include "MeterColours.h"
#include "ChordColours.h"
#include "../engine/ChordDetect.h"
#include "../Prefs.h"
#include "../engine/Commands.h"
#include "../engine/SongOps.h"
#include "../engine/DrumLabOps.h"
#include "modern/ModernTheme.h"

namespace prv::ui
{
namespace
{
    constexpr int kColOffset[9] = { 0, 4, 5, 7, 8, 9, 11, 12, 13 };   // char offset of each cursor column in a track
    constexpr int kLineNumChars = 4;

    juce::String hex2 (int v) { return juce::String::toHexString (v).toUpperCase().paddedLeft ('0', 2); }
}

PatternEditor::PatternEditor (PaulaProcessor& p, PaulaProcessor::EditorState& own, int track) : PatternEditor (p, own)
{
    setOnlyTrack (track);
}

void PatternEditor::setOnlyTrack (int track)
{
    onlyTrack = juce::jlimit (0, kMaxTracks - 1, track);
    st.track = onlyTrack;
    resized();
    repaint();
}

PatternEditor::PatternEditor (PaulaProcessor& p) : PatternEditor (p, p.editorState) {}

PatternEditor::PatternEditor (PaulaProcessor& p, PaulaProcessor::EditorState& state) : proc (p), st (state)
{
    setWantsKeyboardFocus (true);
    setOpaque (true);
    wheel.stepsPerUnit = 12.0f;
    // ▲ ● ▼: the view a page up / down (held: on and on), ● to the play line
    viewUpBtn.onClick = [this] { if (pagedView()) gotoPage (pageOf (st.line) - 1); else scrollView (-std::max (1, fullRows() - 2)); };
    viewDownBtn.onClick = [this] { if (pagedView()) gotoPage (pageOf (st.line) + 1); else scrollView (std::max (1, fullRows() - 2)); };
    viewPlayBtn.onClick = [this] { showPlayLine(); };
    halfBtn.onClick = [this] { showOtherHalf(); };
    addTrackBtn.onClick = [this]
    {
        if (proc.song.numTracks < kMaxTracks) setTrackCount (proc.song.numTracks + 1);
        else showTracksMenu();
        grabKeyboardFocus();
    };
    addTrackBtn.onRightClick = [this] { showTracksMenu(); };
    addTrackBtn.setWantsKeyboardFocus (false); addTrackBtn.setMouseClickGrabsKeyboardFocus (false);
    addChildComponent (addTrackBtn);
    halfBtn.setWantsKeyboardFocus (false); halfBtn.setMouseClickGrabsKeyboardFocus (false);
    addChildComponent (halfBtn);
    for (auto* b : { &viewUpBtn, &viewDownBtn }) { b->setRepeatSpeed (400, 120); }
    for (auto* b : { &viewUpBtn, &viewPlayBtn, &viewDownBtn }) { b->setWantsKeyboardFocus (false); b->setMouseClickGrabsKeyboardFocus (false); addAndMakeVisible (*b); }
    edgeScroll.onStep = [this] (int dir)
    {
        if (proc.player.isPlaying() && st.follow) return;
        const float maxTop = (float) std::max (0, blockLines() - fullRows());
        const float nt = juce::jlimit (0.0f, maxTop, viewTop + (float) dir);
        if (nt == viewTop) return;
        viewTop = nt;
        applyDrag (lastDragPos);
        repaint();
    };
}

float PatternEditor::rowsArea() const { return std::max (1.0f, (float) getHeight() - headerH() - helpReserve()); }
int PatternEditor::fullRows() const   { return std::max (1, (int) std::floor (rowsArea() / rowH() + 0.01f)); }

void PatternEditor::updateView (bool fromTick)
{
    const int lines = blockLines();
    const int full = fullRows();
    const float maxTop = (float) std::max (0, lines - full);
    const int blk = proc.song.safeBlock (st.block);
    const bool following = proc.player.isPlaying() && st.follow;
    juce::ignoreUnused (fromTick);
    if (following)
    {
        // FOLLOW moves the cursor with playback, but the view stays where it is: the play line can
        // go off the screen until you scroll (wheel, ▲ / ▼, ● for the play line). A new block
        // starts at its top.
        viewTop = blk != viewBlock ? 0.0f : std::round (viewTop);
    }
    else
    {
        viewTop = std::round (viewTop);
        if (st.line != viewLine || blk != viewBlock || full != viewFull)
        {
            // keep the cursor on screen: keys keep a few lines of context, a click doesn't scroll
            const int m = wantMargin ? std::min (3, (full - 1) / 4) : 0;
            if ((float) st.line < viewTop + (float) m) viewTop = (float) (st.line - m);
            if ((float) st.line > viewTop + (float) (full - 1 - m)) viewTop = (float) (st.line - (full - 1 - m));
        }
    }
    viewTop = juce::jlimit (0.0f, maxTop, viewTop);
    // (PF-004) a paged view shows the page the cursor (or, following, the play line) is on - whole pages, never part of one
    if (pagedView()) viewTop = (float) (pageOf (st.line) * pageLines());
    viewLine = st.line;
    viewBlock = blk;
    viewFull = full;
}

void PatternEditor::resized()
{
    updateView (false);
    if (picker != nullptr && picker->isVisible()) placePicker (*picker);
    if (chordPicker != nullptr && chordPicker->isVisible()) placePicker (*chordPicker);
    placeArrows();
    placeFillBar();
}

float PatternEditor::halfTabW() const
{
    if (! halfTabShown()) return 0.0f;
    const float left = (float) getWidth() - arrowsW() - (lineNumW() + trackW() * (float) visibleTracks()) - Theme::px * 2;
    return std::max (halfTabMinW(), std::min (left, Theme::px * (PixelFont::kCellW * 10)));
}

void PatternEditor::showTracksFrom (int from)
{
    const int nt = proc.song.numTracks, pg = pageTracks();
    from = juce::jlimit (0, std::max (0, nt - 1), (from / pg) * pg);
    const int first = firstTrack();
    if (from == first) return;
    st.track = std::min (nt - 1, from + (st.track - first));
    const int f2 = firstTrack();
    if (onStatus) onStatus ("TRACKS " + juce::String (f2 + 1) + "-" + juce::String (std::min (nt, f2 + pg)));
    changed();
}

// (POLAR proof of concept) ALL 16: every track side by side; the cursor kept on the note and instrument columns
bool PatternEditor::allTracksShown() const
{
    return allMode != kAllOff && onlyTrack < 0 && isModern() && modern::live().polar() && ! st.fourTrackView && proc.song.numTracks > 8;
}
float PatternEditor::gutter() const { return modern::live().s (tightTracks() || polarCells() ? 4.0f : 14.0f); }
bool PatternEditor::noteOnly() const
{
    // (16 CH beside the side panels: note and instrument need 6 characters at 0.8 at least; 1024 x 700 hasn't the room - the note
    // alone there, the instrument in 1-8 / 9-16 / FULL)
    return tightTracks() && (trackW() - gutter() - modern::live().s (4)) < 0.8f * 6.0f * (float) PixelFont::kCellW;
}
void PatternEditor::setAllTracks (int mode)
{
    if (allMode == mode) return;
    allMode = juce::jlimit ((int) kAllOff, (int) kAllFull, mode);
    if (allTracksShown()) st.column = std::min (st.column, numColumns() - 1);
    const int nt = proc.song.numTracks;
    if (onStatus) onStatus (allMode == kAllFull ? "ALL " + juce::String (nt) + " TRACKS, FULL" : allMode == kAll16Ch ? "ALL " + juce::String (nt) + " TRACKS"
                                                : "TRACKS " + juce::String (firstTrack() + 1) + "-" + juce::String (std::min (nt, firstTrack() + pageTracks())));
    changed();
    // (FULL takes the window's width, the side panels folded away as for the mixer; 16 CH keeps them: the editor lays itself out again)
    if (auto* ed = findParentComponentOfClass<juce::AudioProcessorEditor>()) ed->resized();
}

// ---- (Beta 3.1) the track banks bar
// (POLAR) the banks are pages of 8 (BIG VIEW 4) whatever is shown; POLAR adds <n> CH (beside the panels) and FULL after them
static int basePage (const PaulaProcessor& p) { return p.editorState.fourTrackView ? 4 : 8; }
static bool allKeyOffered (const PaulaProcessor& p, const juce::Component& c)
{ return modern::appliesTo (c) && modern::live().polar() && ! p.editorState.fourTrackView && p.song.numTracks > 8; }
bool TrackBankBar::wanted() const { return proc.song.numTracks > basePage (proc); }
int  TrackBankBar::banks() const { const int pg = basePage (proc); return (proc.song.numTracks + pg - 1) / pg + (allKeyOffered (proc, *this) ? 2 : 0); }
int  TrackBankBar::preferredHeight() const { return modern::appliesTo (*this) ? juce::roundToInt (modern::live().s (36)) : juce::roundToInt (Theme::px * 11); }
juce::Rectangle<float> TrackBankBar::bankRect (int i) const
{
    const bool mod = modern::appliesTo (*this);
    const float px = Theme::px;
    if (inlineRow)
    {
        const int n = std::max (1, banks());
        const float gap = modern::live().s (modern::live().polar() ? 2 : 6);
        const float w = ((float) getWidth() - gap * (float) (n - 1)) / (float) n;
        return { (float) i * (w + gap), 0.0f, w, (float) getHeight() };
    }
    const float labelW = mod ? modern::live().s (96) : PixelFont::textWidth ("TRACKS ", px) + px * 2;
    const float w = mod ? modern::live().s (132) : PixelFont::textWidth ("00-00", px) + px * 6;
    const float gap = mod ? modern::live().s (8) : px * 2;
    const float pad = mod ? modern::live().s (4) : px;
    return { labelW + (float) i * (w + gap), pad, w, (float) getHeight() - pad * 2 };
}
void TrackBankBar::paint (juce::Graphics& g)
{
    const int pg = basePage (proc), nt = proc.song.numTracks, pages = (nt + pg - 1) / pg;
    const int cur = pat.fullTracksShown() ? pages + 1 : pat.tightTracks() ? pages : pat.firstTrack() / pg;
    auto name = [&] (int i) { return i > pages ? juce::String ("FULL") : i == pages ? juce::String (nt) + " CH" : juce::String (i * pg + 1) + "-" + juce::String (std::min (nt, (i + 1) * pg)); };
    if (modern::appliesTo (*this))
    {
        const auto& t = modern::live();
        if (inlineRow)
        {
            // the banks as keys of the transport row: the one shown lit in the skin's hot colour, the others as keys at rest
            for (int i = 0; i < banks(); ++i)
            {
                const auto r = bankRect (i).reduced (t.s (1));
                const float th = juce::jlimit (16.0f, 20.0f, r.getWidth() / t.scale * 0.25f);
                if (t.polar()) modern::polar::key (g, r, t, i < pages ? juce::String (i * pg + 1).paddedLeft ('0', 2) + juce::String::fromUTF8 ("\xe2\x80\x93") + juce::String (std::min (nt, (i + 1) * pg)).paddedLeft ('0', 2) : name (i), i == cur, modern::KeyKind::Normal, {}, 0);
                else if (i == cur)
                {
                    g.setColour (t.hot); g.fillRoundedRectangle (r, t.s (t.keyRadius));
                    modern::paint::text (g, name (i), r, t.label (th), pc (0xffffffff), juce::Justification::centred);
                }
                else modern::paint::key (g, r, t, name (i), false, modern::KeyKind::Normal, {}, th);
                // (Production Workflow item 22, POLAR) a bank holding a track that plays the selected instrument: outlined in the accent
                if (t.polar() && i < pages && ((pat.instrumentTracks() >> (i * pg)) & ((pg >= 32 ? 0xffffffffu : (1u << pg) - 1u))) != 0)
                {
                    g.setColour (t.accent);
                    g.drawRoundedRectangle (r.reduced (t.s (0.5f)), t.s (t.keyRadius), std::max (1.5f, t.s (2.0f)));
                }
            }
            return;
        }
        modern::paint::text (g, "TRACKS", juce::Rectangle<float> (t.s (10), 0, t.s (86), (float) getHeight()), t.polar() ? t.label (19) : t.label (15), t.muted, juce::Justification::centredLeft);
        for (int i = 0; i < banks(); ++i)
        {
            const auto r = bankRect (i);
            if (i == cur) { g.setColour (t.hot); g.fillRoundedRectangle (r, t.s (5)); }
            else { g.setColour (t.muted.withAlpha (0.55f)); g.drawRoundedRectangle (r.reduced (0.5f), t.s (5), std::max (1.0f, t.s (1.2f))); }
            if (t.polar() && i < pages && ((pat.instrumentTracks() >> (i * pg)) & ((pg >= 32 ? 0xffffffffu : (1u << pg) - 1u))) != 0)
            {
                g.setColour (t.accent);   // (item 22: as the inline row's banks)
                g.drawRoundedRectangle (r.reduced (t.s (1.5f)), t.s (5), std::max (1.5f, t.s (2.0f)));
            }
            modern::paint::text (g, name (i), r, t.mono (18), i == cur ? t.window : t.text, juce::Justification::centred);
        }
        return;
    }
    const auto& sk = Theme::skin;
    const float px = Theme::px;
    g.fillAll (sk.bg);
    PixelFont::draw (g, "TRACKS", px * 2, ((float) getHeight() - PixelFont::textHeight (px)) * 0.5f, px, sk.dim);
    for (int i = 0; i < banks(); ++i)
    {
        const auto r = bankRect (i);
        g.setColour (i == cur ? sk.hot : sk.stripe);
        g.fillRect (r);
        g.setColour (i == cur ? sk.hot : sk.rule);
        g.drawRect (r, std::max (1.0f, px * 0.5f));
        const auto nm = name (i);
        PixelFont::draw (g, nm, r.getCentreX() - (PixelFont::textWidth (nm, px) - px) * 0.5f, r.getCentreY() - PixelFont::textHeight (px) * 0.5f, px, i == cur ? sk.bg : sk.text);
    }
}
void TrackBankBar::mouseDown (const juce::MouseEvent& e)
{
    const int pg = basePage (proc), pages = (proc.song.numTracks + pg - 1) / pg;
    for (int i = 0; i < banks(); ++i)
        if (bankRect (i).contains (e.position))
        {
            if (i >= pages) pat.setAllTracks (i == pages ? PatternEditor::kAll16Ch : PatternEditor::kAllFull);   // (POLAR: 16 CH / FULL)
            else { pat.setAllTracks (PatternEditor::kAllOff); pat.showTracksFrom (i * pg); }
            repaint(); return;
        }
}

void PatternEditor::showOtherHalf() { stepTracks (1); }

void PatternEditor::stepTracks (int dir)
{
    // the page of tracks after / before (from the last, back to the first), the cursor on the same place there: its line, its column
    const int nt = proc.song.numTracks, pg = pageTracks();
    const int pages = std::max (1, (nt + pg - 1) / pg);
    if (pages <= 1) { if (onStatus) onStatus ("ALL " + juce::String (nt) + " TRACKS ARE SHOWN"); return; }
    const int first = firstTrack(), next = ((first / pg + dir) % pages + pages) % pages * pg;
    st.track = std::min (nt - 1, next + (st.track - first));
    const int f2 = firstTrack();
    if (onStatus) onStatus ("TRACKS " + juce::String (f2 + 1) + "-" + juce::String (std::min (nt, f2 + pg)));
    changed();
    grabKeyboardFocus();
}

// (v0.94) TRACKS: a song has 1 to 16; one more (empty, or as it was when taken away), or the last one taken away (its
// notes stay in the song, hidden, till it's back)
void PatternEditor::setTrackCount (int n)
{
    n = juce::jlimit (1, kMaxTracks, n);
    const int was = proc.song.numTracks;
    if (n == was) return;
    proc.history.settings (n > was ? "ADD A TRACK" : "TAKE A TRACK AWAY");
    proc.withLock ([&] { proc.song.numTracks = n; });
    if (n < was) { proc.muteSolo.dropTracksFrom (n); proc.applyMuteSolo(); for (int t = n; t < was; ++t) proc.player.mute[t] = false; }   // (mixer stage 9)
    st.track = juce::jlimit (0, n - 1, n > was ? n - 1 : st.track);
    if (onStatus) onStatus (n > was ? "TRACK " + juce::String (n) + " ADDED - " + juce::String (n) + " TRACKS" + (n >= kMaxTracks ? " (THE MOST)" : "")
                                    : "TRACK " + juce::String (was) + " TAKEN AWAY (ITS NOTES ARE KEPT - ADD IT BACK TO HAVE THEM) - " + juce::String (n) + " TRACKS");
    if (onTracksChanged) onTracksChanged();
    changed();
}

// (v0.95) FILL: the first note of the highlight (or the cursor's, to the end of the block) every n lines down it -
// on each highlighted track; the lines between are emptied. One undo step
void PatternEditor::fillEvery (int n)
{
    n = std::max (1, n);
    const int blk = proc.song.safeBlock (st.block);
    const auto& b = proc.song.blocks[(size_t) blk];
    int l0 = st.line, l1 = b.lines - 1, t0 = st.track, t1 = st.track;
    if (hasSelection() && sel.block == blk)
    {
        const int gpt = groupsPerTrack();
        l0 = sel.l0; l1 = sel.l1; t0 = sel.c0 / gpt; t1 = sel.c1 / gpt;
    }
    t1 = std::min (t1, proc.song.numTracks - 1);
    int filled = 0;
    std::vector<std::pair<int, Cell>> src;
    for (int t = t0; t <= t1; ++t)
        for (int l = l0; l <= l1; ++l)
            if (const auto& c = b.at (l, t); c.note != 0 && c.note != kNoteOff) { src.push_back ({ t, c }); break; }
    if (src.empty()) { if (onStatus) onStatus ("FILL: PUT A NOTE AT THE TOP FIRST (OR HIGHLIGHT LINES WITH ONE IN)"); return; }
    pushUndo (blk, "FILL EVERY " + juce::String (n));
    proc.withLock ([&]
    {
        auto& bb = proc.song.blocks[(size_t) blk];
        for (const auto& [t, c] : src)
            for (int l = l0; l <= l1; ++l)
            {
                if (hasSelection() && sel.block == blk && ! selLine (l)) continue;   // (PW.4 C10: the lines between matching entries untouched)
                bb.at (l, t) = (l - l0) % n == 0 ? c : Cell {};
                if ((l - l0) % n == 0) ++filled;
            }
    });
    if (onStatus) onStatus ("FILLED: " + juce::String (noteName (src.front().second.note)) + " EVERY " + (n == 1 ? juce::String ("LINE") : juce::String (n) + " LINES")
                            + ", LINES " + juce::String (l0) + "-" + juce::String (l1) + (src.size() > 1 ? " ON " + juce::String ((int) src.size()) + " TRACKS" : juce::String()));
    changed();
}

PatternEditor::FillPlan PatternEditor::planFill (FillKind kind, int fx, bool notesOnly) const
{
    FillPlan plan;
    const int blk = proc.song.safeBlock (st.block);
    const auto& b = proc.song.blocks[(size_t) blk];
    int l0 = st.line, l1 = b.lines - 1, t0 = st.track, t1 = st.track;
    if (hasSelection() && sel.block == blk)
    {
        const int gpt = groupsPerTrack();
        l0 = sel.l0; l1 = sel.l1; t0 = sel.c0 / gpt; t1 = sel.c1 / gpt;
    }
    t1 = std::min (t1, proc.song.numTracks - 1);
    // (PW.4 C10) a highlight of matching entries alone: only those are read and written
    const bool masked = hasSelection() && sel.block == blk && ! sel.lineOn.empty();
    auto onLine = [&] (int l) { return ! masked || selLine (l); };
    const juce::String colName = fx == 0 ? "FX1" : "FX2";
    auto cmdOf = [fx] (const Cell& c) { return std::make_pair (fx == 0 ? c.cmd : c.cmd2, fx == 0 ? c.param : c.param2); };
    auto present = [&] (const Cell& c) { const auto [cm, pa] = cmdOf (c); return cm != 0 || pa != 0; };
    auto isNote = [] (const Cell& c) { return c.note > 0 && c.note <= kNoteMax; };
    auto text = [] (std::pair<uint8_t, uint8_t> v) { return juce::String::charToString ((juce::juce_wchar) commandChar (v.first)) + juce::String::toHexString ((int) v.second).toUpperCase().paddedLeft ('0', 2); };
    auto& writes = plan.writes;
    auto& said = plan.said;
    for (int t = t0; t <= t1; ++t)
    {
        int la = -1;
        for (int l = l0; l <= l1 && la < 0; ++l) if (onLine (l) && present (b.at (l, t))) la = l;
        if (la < 0) continue;
        const auto va = cmdOf (b.at (la, t));
        if (kind != FillKind::Alternate)
        {
            // FADE: to the last line with the same command; the lines between (or their notes) take the value in proportion
            int lb = -1;
            for (int l = l1; l > la && lb < 0; --l) if (onLine (l) && present (b.at (l, t)) && cmdOf (b.at (l, t)).first == va.first) lb = l;
            if (lb < 0) continue;
            const auto vb = cmdOf (b.at (lb, t));
            if (kind == FillKind::Random)
            {
                std::string no;
                const auto values = valuesBetween (va.first, va.second, vb.second, instrumentAt (la, t) >= 0 && proc.song.instruments[(size_t) instrumentAt (la, t)].isChoppage(), no);
                if (values.empty()) { if (plan.why.isEmpty()) plan.why = text (va) + " TO " + text (vb) + ": " + juce::String (no); continue; }
                int mine = 0;
                for (int l = la + 1; l < lb; ++l)
                {
                    if ((notesOnly && ! isNote (b.at (l, t))) || ! onLine (l)) continue;
                    // (another command on the way is another command's business: left as it is, and counted)
                    if (present (b.at (l, t)) && cmdOf (b.at (l, t)).first != va.first) { ++plan.kept; continue; }
                    writes.push_back ({ l, t, va.first, values.front() });
                    plan.pool.push_back ((int) plan.from.size());
                    ++mine;
                }
                if (mine == 0) { if (plan.why.isEmpty()) plan.why = notesOnly ? "NO NOTES BETWEEN THE TWO VALUES" : "NO LINES BETWEEN THE TWO VALUES"; continue; }
                plan.from.push_back (values);
                if (said.isEmpty()) said = "RANDOM " + colName + " " + text (va) + " TO " + text (vb) + ", LINES " + juce::String (la) + "-" + juce::String (lb);
                ++plan.tracks;
                continue;
            }
            for (int l = la + 1; l < lb; ++l)
            {
                if (notesOnly && ! isNote (b.at (l, t))) continue;
                if (! onLine (l)) continue;
                const double f = (double) (l - la) / (double) (lb - la);
                writes.push_back ({ l, t, va.first, (uint8_t) juce::jlimit (0, 255, (int) std::lround (va.second + (vb.second - va.second) * f)) });
            }
            if (said.isEmpty()) said = "FADED " + colName + " " + text (va) + " TO " + text (vb) + ", LINES " + juce::String (la) + "-" + juce::String (lb);
        }
        else
        {
            // ALTERNATE: its first two values, one after the other, from the first down to the end (every line, or every note)
            int l2 = -1;
            for (int l = la + 1; l <= l1 && l2 < 0; ++l) if (onLine (l) && present (b.at (l, t))) l2 = l;
            if (l2 < 0) continue;
            const std::pair<uint8_t, uint8_t> v[2] = { va, cmdOf (b.at (l2, t)) };
            int k = 0;
            for (int l = la; l <= l1; ++l)
            {
                if (notesOnly && ! isNote (b.at (l, t))) continue;
                if (! onLine (l)) continue;
                writes.push_back ({ l, t, v[k % 2].first, v[k % 2].second });
                ++k;
            }
            if (said.isEmpty()) said = "ALTERNATED " + colName + " " + text (v[0]) + " / " + text (v[1]) + ", LINES " + juce::String (la) + "-" + juce::String (l1);
        }
        ++plan.tracks;
    }
    return plan;
}

int PatternEditor::fillCommand (int fx, bool alternate, bool notesOnly)
{
    const auto kind = alternate ? FillKind::Alternate : FillKind::Fade;
    return writeFill (planFill (kind, fx, notesOnly), kind, fx, notesOnly);
}

static juce::String fillHow (PatternEditor::FillKind k, const juce::String& col)
{
    return k == PatternEditor::FillKind::Alternate ? "ALTERNATE: PUT TWO VALUES IN " + col + " AT THE TOP FIRST (E.G. C40 ON THE FIRST HIT, C20 ON THE NEXT)"
         : k == PatternEditor::FillKind::Fade ? "FADE: PUT THE FIRST VALUE IN " + col + " AT THE TOP AND THE LAST ONE (THE SAME COMMAND) LOWER DOWN (E.G. C10 ... C40)"
                                              : "RANDOM: PUT ONE LIMIT IN " + col + " AT THE TOP AND THE OTHER (THE SAME COMMAND) LOWER DOWN (E.G. C10 ... C40)";
}

int PatternEditor::writeFill (const FillPlan& plan, FillKind kind, int fx, bool notesOnly)
{
    const int blk = proc.song.safeBlock (st.block);
    const juce::String colName = fx == 0 ? "FX1" : "FX2";
    if (plan.tracks == 0) { if (onStatus) onStatus (plan.why.isNotEmpty() ? "NOTHING TO FILL: " + plan.why : fillHow (kind, colName)); return 0; }
    pushUndo (blk, (kind == FillKind::Alternate ? "ALTERNATE " : kind == FillKind::Fade ? "FADE " : "RANDOM ") + colName);
    proc.withLock ([&]
    {
        auto& bb = proc.song.blocks[(size_t) blk];
        for (const auto& w : plan.writes)
        {
            auto& c = bb.at (w.line, w.track);
            if (fx == 0) { c.cmd = w.cmd; c.param = w.param; } else { c.cmd2 = w.cmd; c.param2 = w.param; }
        }
    });
    if (onStatus) onStatus (plan.said + (notesOnly ? " (ON THE NOTES)" : " (EVERY LINE)") + (plan.tracks > 1 ? " ON " + juce::String (plan.tracks) + " TRACKS" : juce::String())
                            + " - " + juce::String ((int) plan.writes.size()) + (plan.writes.size() == 1 ? " LINE" : " LINES") + " WRITTEN (UNDO PUTS THEM BACK)"
                            + (plan.kept > 0 ? " - " + juce::String (plan.kept) + " WITH ANOTHER COMMAND LEFT AS THEY ARE" : juce::String()));
    changed();
    return (int) plan.writes.size();
}

// ---- (PW-WP3, item 48) the preview: what the fill would write, drawn in place of the cells it would change. The song isn't touched
void PatternEditor::rollPlan (FillPlan& p) { for (size_t i = 0; i < p.pool.size(); ++i) { const auto& v = p.from[(size_t) p.pool[i]]; p.writes[i].param = v[(size_t) fillRandom.nextInt ((int) v.size())]; } }

bool PatternEditor::previewFill (FillKind kind, int fx, bool notesOnly)
{
    cancelFill();
    auto s = std::make_unique<FillShown>();
    s->plan = planFill (kind, fx, notesOnly); s->kind = kind; s->fx = fx; s->notesOnly = notesOnly; s->block = proc.song.safeBlock (st.block); s->change = proc.history.changeId();
    if (s->plan.tracks == 0) { if (onStatus) onStatus (s->plan.why.isNotEmpty() ? "NOTHING TO FILL: " + s->plan.why : fillHow (kind, fx == 0 ? "FX1" : "FX2")); return false; }
    if (kind == FillKind::Random) rollPlan (s->plan);
    for (const auto& w : s->plan.writes) s->at[w.line * kMaxTracks + w.track] = w;
    fillShown = std::move (s);
    placeFillBar();
    if (onStatus) onStatus (fillShown->plan.said + ": A PREVIEW - THE SONG IS UNCHANGED UNTIL YOU APPLY IT");
    grabKeyboardFocus();
    repaint();
    return true;
}
bool PatternEditor::rollFill()
{
    if (fillShown == nullptr || fillShown->kind != FillKind::Random || ! fillStillFits()) return false;
    rollPlan (fillShown->plan);
    for (const auto& w : fillShown->plan.writes) fillShown->at[w.line * kMaxTracks + w.track] = w;
    if (onStatus) onStatus ("ROLLED AGAIN - NOTHING IS WRITTEN YET");
    repaint();
    return true;
}
int PatternEditor::applyFill()
{
    if (fillShown == nullptr || ! fillStillFits()) return 0;
    const auto s = std::move (fillShown);
    fillBar.setVisible (false);
    return writeFill (s->plan, s->kind, s->fx, s->notesOnly);
}
void PatternEditor::cancelFill (const juce::String& why)
{
    if (fillShown == nullptr) return;
    fillShown.reset();
    fillBar.setVisible (false);
    if (onStatus) onStatus (why.isNotEmpty() ? why : juce::String ("CANCELLED: NOTHING WAS CHANGED"));
    repaint();
}
bool PatternEditor::fillStillFits()
{
    if (fillShown == nullptr) return false;
    // (worked out for the block and the song as they were: anything changed since, and it goes)
    if (fillShown->block == proc.song.safeBlock (st.block) && fillShown->change == proc.history.changeId()) return true;
    cancelFill ("THE PREVIEW IS GONE: THE SONG OR THE BLOCK CHANGED - NOTHING WAS WRITTEN");
    return false;
}
juce::String PatternEditor::fillPreviewAt (int line, int track) const
{
    if (fillShown == nullptr) return {};
    const auto it = fillShown->at.find (line * kMaxTracks + track);
    return it == fillShown->at.end() ? juce::String() : juce::String::charToString ((juce::juce_wchar) commandChar (it->second.cmd)) + juce::String::toHexString ((int) it->second.param).toUpperCase().paddedLeft ('0', 2);
}
void PatternEditor::placeFillBar()
{
    if (fillShown == nullptr) return;
    auto& bd = fillBar.board;
    if (fillBar.getParentComponent() == nullptr) { fillBar.getProperties().set ("prvModern", true); addChildComponent (fillBar); }
    const float h = bd.S (52);
    // (over the end of the rows the highlight is furthest from)
    int lo = 1 << 20, hi = -1; for (const auto& w : fillShown->plan.writes) { lo = std::min (lo, w.line); hi = std::max (hi, w.line); }
    const bool top = (float) (lo + hi) * 0.5f - viewTop > rowsArea() / std::max (1.0f, rowH()) * 0.5f;
    fillBar.setBounds (juce::Rectangle<float> (0, top ? headerH() : headerH() + rowsArea() - h, (float) getWidth() - arrowsW(), h).toNearestInt());
    fillBar.setVisible (true); fillBar.toFront (false);
    bd.clear();
    auto r = fillBar.getLocalBounds().toFloat();
    bd.plate (r, {}, {}, true);
    r = r.reduced (bd.S (10), bd.S (6));
    juce::Component::SafePointer<PatternEditor> safe (this);
    const float kh = bd.S (40);
    const bool narrow = r.getWidth() < bd.keyWidth ("CANCEL (ESC)", kh) + bd.keyWidth ("ROLL AGAIN (R)", kh) + bd.keyWidth ("APPLY (ENTER)", kh) + bd.S (420);   // (the short form: the status line has the whole of it)
    auto key = [&] (const juce::String& t, std::function<void()> fn, bool main) { const float w = bd.keyWidth (t, kh); bd.key (t, r.removeFromRight (w).withSizeKeepingCentre (w, kh), std::move (fn), main ? Board::Look::Main : Board::Look::Normal); r.removeFromRight (bd.S (8)); };
    key ("CANCEL (ESC)", [safe] { if (safe != nullptr) safe->cancelFill(); }, false);
    if (fillShown->kind == FillKind::Random) key ("ROLL AGAIN (R)", [safe] { if (safe != nullptr) safe->rollFill(); }, false);
    key ("APPLY (ENTER)", [safe] { if (safe != nullptr) safe->applyFill(); }, true);
    const auto& p = fillShown->plan;
    bd.text (narrow ? p.said.upToFirstOccurrenceOf (",", false, false) : p.said + (fillShown->notesOnly ? ", ON THE NOTES" : ", EVERY LINE"), r.removeFromTop (r.getHeight() * 0.52f), 18, boardcol::amber);
    bd.text (juce::String ((int) p.writes.size()) + (p.writes.size() == 1 ? " line" : " lines") + (p.kept > 0 ? ", " + juce::String (p.kept) + " with another command left alone" : juce::String()) + (narrow ? "" : ". Not in the song yet"), r, 16);
    fillBar.repaint();
}

void PatternEditor::showFillMenu()
{
    juce::Component::SafePointer<PatternEditor> safe (this);
    std::vector<MenuItem> items;
    for (int n : { 1, 2, 3, 4, 8, 16 })
        items.push_back ({ n == 1 ? juce::String ("EVERY LINE") : "EVERY " + juce::String (n) + " LINES", [safe, n] { if (safe != nullptr) safe->fillEvery (n); } });
    // (Production Workflow item 48) an effect column: fade between two values, or alternate two (a hi-hat's accents every other hit)
    for (int fx = 0; fx < (st.showFx2 ? 2 : 1); ++fx)
    {
        const juce::String c = fx == 0 ? "FX1" : "FX2";
        items.push_back ({ c + ": FADE ITS FIRST VALUE TO ITS LAST - EVERY LINE", [safe, fx] { if (safe != nullptr) safe->previewFill (FillKind::Fade, fx, false); } });
        items.push_back ({ c + ": FADE ITS FIRST VALUE TO ITS LAST - ON THE NOTES", [safe, fx] { if (safe != nullptr) safe->previewFill (FillKind::Fade, fx, true); } });
        items.push_back ({ c + ": ALTERNATE ITS FIRST TWO VALUES - ON THE NOTES", [safe, fx] { if (safe != nullptr) safe->previewFill (FillKind::Alternate, fx, true); } });
        items.push_back ({ c + ": ALTERNATE ITS FIRST TWO VALUES - EVERY LINE", [safe, fx] { if (safe != nullptr) safe->previewFill (FillKind::Alternate, fx, false); } });
        items.push_back ({ c + ": RANDOM BETWEEN TWO VALUES (ITS FIRST AND LAST) - ON THE NOTES", [safe, fx] { if (safe != nullptr) safe->previewFill (FillKind::Random, fx, true); } });
        items.push_back ({ c + ": RANDOM BETWEEN TWO VALUES (ITS FIRST AND LAST) - EVERY LINE", [safe, fx] { if (safe != nullptr) safe->previewFill (FillKind::Random, fx, false); } });
    }
    showMenu (hasSelection() ? "FILL THE HIGHLIGHT: ITS FIRST NOTE EVERY..., OR AN EFFECT COLUMN" : "FILL DOWN FROM THE CURSOR: ITS NOTE EVERY..., OR AN EFFECT COLUMN", std::move (items));
}

void PatternEditor::showTracksMenu()
{
    juce::Component::SafePointer<PatternEditor> safe (this);
    const int nt = proc.song.numTracks;
    std::vector<MenuItem> items;
    if (nt < kMaxTracks) items.push_back ({ "ADD A TRACK (TRACK " + juce::String (nt + 1) + ")", [safe, nt] { if (safe != nullptr) safe->setTrackCount (nt + 1); } });
    if (nt < kMaxTracks) items.push_back ({ "ALL 16 TRACKS", [safe] { if (safe != nullptr) safe->setTrackCount (kMaxTracks); } });
    if (nt > 1) items.push_back ({ "TAKE AWAY TRACK " + juce::String (nt) + " (ITS NOTES ARE KEPT)", [safe, nt] { if (safe != nullptr) safe->setTrackCount (nt - 1); } });
    if (nt > 8) items.push_back ({ "BACK TO 8 TRACKS (9-" + juce::String (nt) + "'S NOTES ARE KEPT)", [safe] { if (safe != nullptr) safe->setTrackCount (8); } });
    showMenu ("TRACKS: " + juce::String (nt) + " OF 16", std::move (items));
}

void PatternEditor::placeArrows()
{
    // BIG VIEW: the tab to the other 4 tracks, after the ones shown
    halfBtn.setVisible (halfTabShown());
    if (halfTabShown())
    {
        // the next page of tracks ("TRACKS 5-8 >", "TRACKS 9-12 >"...), from the last back to the first ("< TRACKS 1-4")
        const int nt = proc.song.numTracks, pg = pageTracks(), first = firstTrack();
        const bool upper = first + pg >= nt;
        const int nf = upper ? 0 : first + pg, nl = std::min (nt, nf + pg);
        const juce::String nums = juce::String (nf + 1) + (nl > nf + 1 ? "-" + juce::String (nl) : juce::String());
        // as much of it as fits the room beside the tracks (the text stays full size)
        const float w = halfTabW() - Theme::px * 3;
        const juce::String arrow = upper ? "\x08" : "\x01";
        juce::String t;
        if (w >= PixelFont::textWidth ("TRACKS", Theme::px) && w >= PixelFont::textWidth (nums, Theme::px)) t = upper ? arrow + "\nTRACKS\n" + nums : "TRACKS\n" + nums + "\n" + arrow;
        else if (w >= PixelFont::textWidth (nums, Theme::px)) t = upper ? arrow + "\n" + nums : nums + "\n" + arrow;
        else
        {
            juce::String down;   // (one character a line)
            for (int i = 0; i < nums.length(); ++i) down += (i > 0 ? "\n" : "") + nums.substring (i, i + 1);
            t = upper ? arrow + "\n\n" + down : down + "\n\n" + arrow;
        }
        if (halfBtn.getButtonText() != t) halfBtn.setButtonText (t);
        const float x = lineNumW() + trackW() * (float) visibleTracks() + Theme::px;
        halfBtn.setBounds ((int) x, (int) (fontPx() * 0.5f), (int) halfTabW(), (int) (headerH() + rowsArea() - fontPx()));   // (a tall tab beside the tracks)
    }
    // the ▲ ● ▼ column at the right of the rows; above it, + : a track more (right-click: the TRACKS menu)
    const float aw = arrowsW();
    addTrackBtn.setVisible (onlyTrack < 0);
    addTrackBtn.setBounds ((int) ((float) getWidth() - aw), (int) (fontPx() * 0.5f), (int) aw, (int) std::max (fontPx() * 6, tabH() - fontPx()));
    const float top = headerH();
    const float h = std::max (aw, rowsArea());
    const int x = (int) ((float) getWidth() - aw);
    const int bh = (int) std::min (aw * 1.6f, h / 3.0f);
    viewUpBtn.setBounds (x, (int) top, (int) aw, bh);
    viewDownBtn.setBounds (x, (int) (top + h) - bh, (int) aw, bh);
    viewPlayBtn.setBounds (x, (int) (top + h * 0.5f) - bh / 2, (int) aw, bh);
}

void PatternEditor::scrollView (int lines)
{
    const bool following = proc.player.isPlaying() && st.follow;
    if (! following)
    {
        // stopped: the cursor goes with it (the view follows the cursor)
        wantMargin = true;
        moveLine (juce::jlimit (-st.line, blockLines() - 1 - st.line, lines));
        return;
    }
    const float maxTop = (float) std::max (0, blockLines() - fullRows());
    viewTop = juce::jlimit (0.0f, maxTop, std::round (viewTop) + (float) lines);
    repaint();
}

void PatternEditor::showPlayLine()
{
    const int line = proc.player.isPlaying() ? proc.shownPosition().line : st.line;   // (item 55, VDC: the line heard)
    const float maxTop = (float) std::max (0, blockLines() - fullRows());
    viewTop = juce::jlimit (0.0f, maxTop, (float) (line - (int) std::floor (fullRows() * 0.4f)));
    repaint();
}

int PatternEditor::playLineOffScreen() const
{
    if (! proc.player.isPlaying()) return 0;
    const int line = proc.shownPosition().line;
    if ((float) line < viewTop) return -1;
    if ((float) line >= viewTop + (float) fullRows()) return 1;
    return 0;
}

// ---------------------------------------------------------------- VU colour (MeterColours.h)
juce::StringArray PatternEditor::vuColourNames()   { return meters::names (false); }
int PatternEditor::vuColourChoice()                { return meters::vuChoice(); }
void PatternEditor::setVuColourChoice (int i)      { meters::setVuChoice (i); }
juce::Colour PatternEditor::vuColour (int track) const { return meters::vu (track); }

bool PatternEditor::isOnVu (juce::Point<float> p) const
{
    const float px = fontPx(), cw = px * PixelFont::kCellW;
    const float tw = trackW(), lnw = lineNumW();
    if (p.y < headerH()) return false;
    if (isModern())
    {
        const auto& t = modern::live();
        for (int s = 0; s < visibleTracks(); ++s)
        {
            const float x = trackLeft (s) + tw - t.s (tightTracks() ? 3 : allTracksShown() ? 6 : 12);
            if (p.x >= x - t.s (3) && p.x <= x + t.s (9)) return true;
        }
        return false;
    }
    for (int s = 0; s < visibleTracks(); ++s)
    {
        const float x = lnw + s * tw + (st.showFx2 ? 14.4f : 10.4f) * cw;
        if (p.x >= x - px && p.x <= x + 1.4f * cw + px) return true;
    }
    return false;
}

// ---------------------------------------------------------------- geometry
int PatternEditor::trackChars() const { return st.showFx2 ? 17 : 13; }   // "C-3 01 C20 L40" + gap + VU bar
int PatternEditor::numColumns() const { return allTracksShown() ? (noteOnly() ? 1 : 3) : (st.showFx2 ? 9 : 6); }   // (16 CH / FULL: note and instrument)

// (v0.94) up to 16 tracks: shown a page at a time - 4 in BIG VIEW, else 8 - the page the cursor's track is on
int PatternEditor::pageTracks() const
{
    // (PF-008 / PB-003) 8 tracks a page, 4 in BIG VIEW - in every skin. (The modern skins used to show "as many as fit", 4 at
    // the usual window size, so the normal 8-track view could not be had there: PB-003.) Banks: 1-8 / 9-16, or 1-4 ... 13-16.
    if (allTracksShown()) return 16;   // (POLAR proof of concept: ALL 16)
    return st.fourTrackView ? 4 : 8;
}

bool PatternEditor::isModern() const { return onlyTrack < 0 && modern::appliesTo (*this); }
bool PatternEditor::scopesShown() const { return isModern() ? st.modernScopes : st.scopes; }
bool PatternEditor::polarCells() const { return isModern() && modern::live().polar(); }
float PatternEditor::rowHeadW() const { return modern::live().s (polarCells() ? 36.0f : 82.0f); }
juce::Rectangle<float> PatternEditor::cellArea (int slot, int group) const
{
    static const float weight[4] = { 1.6f, 0.95f, 1.45f, 1.45f };   // (the reference's columns; its VL is part of a command here)
    const float x = trackLeft (slot) + modern::live().s (3), w = trackW() - modern::live().s (allTracksShown() ? 8 : 13);   // (the meter at the right)
    float all = 0, before = 0; for (int k = 0; k < cellGroups(); ++k) { all += weight[k]; if (k < group) before += weight[k]; }
    return { x + w * before / all, 0.0f, w * weight[juce::jlimit (0, 3, group)] / all, 1.0f };
}
float PatternEditor::arrowsW() const { return isModern() ? modern::live().s (modern::live().polar() ? 22 : 26) : Theme::px * 10.0f; }

float PatternEditor::trackLeft (int slot) const
{
    if (isModern()) return lineNumW() - gutter() + (float) slot * trackW();
    return lineNumW() + (float) slot * trackW() - fontPx() * PixelFont::kCellW * 0.75f;
}

int PatternEditor::slotAt (float x) const
{
    if (isModern()) return (int) std::floor ((x - trackLeft (0)) / trackW());
    return (int) std::floor ((x - lineNumW() + fontPx() * PixelFont::kCellW * 0.5f) / trackW());
}

juce::Rectangle<float> PatternEditor::muteRect (int slot) const
{
    const auto& t = modern::live(); auto h = headerRect (slot);
    if (polarCells()) return h.getWidth() < t.s (88) ? juce::Rectangle<float>() : juce::Rectangle<float> (h.getRight() - t.s (45), h.getY() + t.s (7), t.s (20), t.s (21));
    if (allTracksShown())   // (ALL 16: smaller keys; none - and nothing to click - where even those don't fit: the mixer has them)
        return h.getWidth() < t.s (66) ? juce::Rectangle<float>() : juce::Rectangle<float> (h.getRight() - t.s (44), h.getY() + t.s (6), t.s (20), t.s (20));
    return { h.getRight() - t.s (60) - t.s (4), h.getY() + t.s (5), t.s (28), t.s (24) };
}
juce::Rectangle<float> PatternEditor::soloRect (int slot) const
{
    const auto& t = modern::live(); auto h = headerRect (slot);
    if (polarCells()) return h.getWidth() < t.s (88) ? juce::Rectangle<float>() : juce::Rectangle<float> (h.getRight() - t.s (24), h.getY() + t.s (7), t.s (20), t.s (21));
    if (allTracksShown())
        return h.getWidth() < t.s (66) ? juce::Rectangle<float>() : juce::Rectangle<float> (h.getRight() - t.s (22), h.getY() + t.s (6), t.s (20), t.s (20));
    return { h.getRight() - t.s (30) - t.s (4), h.getY() + t.s (5), t.s (28), t.s (24) };
}
juce::Rectangle<float> PatternEditor::pageReadout() const
{
    const auto& t = modern::live(); auto c = cornerRect();
    return c.withTrimmedTop (t.s (46)).withHeight (t.s (16));
}

int PatternEditor::visibleTracks() const
{
    if (onlyTrack >= 0) return 1;
    const int nt = proc.song.numTracks;
    if (nt <= pageTracks()) return nt;
    return std::max (1, std::min (pageTracks(), nt - firstTrack()));
}

int PatternEditor::firstTrack() const
{
    if (onlyTrack >= 0) return onlyTrack;
    const int nt = proc.song.numTracks, pg = pageTracks();
    if (nt <= pg) return 0;
    return (juce::jlimit (0, nt - 1, st.track) / pg) * pg;
}

float PatternEditor::fontPx() const
{
    if (isModern())
    {
        // (UI-2) JetBrains Mono at the approved 19.5 px a 1440 x 940 window, smaller only if a track would not hold it
        const auto& t = modern::live();
        if (polarCells())
        {
            // (PW.7) the approved 14 px type; narrower only when the tightest column can't hold its digits
            const int n = cellGroups(); const int chars[4] = { 3, 2, 3, 3 };
            float cell = t.s (7.4f);
            for (int k = 0; k < n; ++k) cell = std::min (cell, (cellArea (0, k).getWidth() - 1.0f) / (float) chars[k]);
            float p = std::max (t.s (4.0f), cell) / (float) PixelFont::kCellW;
            if (blockView() > 0 && viewFitsPage()) p = juce::jlimit (std::min (p, t.s (0.74f)), p, viewRowTarget() / 11.6f);
            return p;
        }
        const float avail = tightTracks() ? trackW() - gutter() - t.s (4) : trackW() - t.s (14) - t.s (18);   // (16 CH: a slim gutter and meter)
        // (ALL 16: the note and instrument only - 6 characters; the effect mark sits in the gutter - so the text keeps a readable size)
        float px = juce::jlimit (tightTracks() ? 0.8f : 1.0f, t.s (2.0f), avail / (float) (PixelFont::kCellW * (allTracksShown() ? (noteOnly() ? 3 : 6) : (st.showFx2 ? 14 : 10))));   // (16 CH beside the panels: down to 0.8 - the panels' room is the cost)
        if (blockView() > 0 && viewFitsPage()) px = juce::jlimit (std::min (px, t.s (0.74f)), px, viewRowTarget() / 10.8f);   // (PF-004: smaller for a page to fit; the smallest is about 7 px type)
        return px;
    }
    const int chars = kLineNumChars + visibleTracks() * trackChars();
    const float maxPx = onlyTrack >= 0 ? Theme::px : Theme::px * 1.5f;   // (one track: the page's own text size)
    float px = PixelFont::fitPx (chars, (float) getWidth() - 8.0f - arrowsW() - halfTabMinW(), maxPx);
    if (blockView() > 0)
    {
        // (a page of few lines: the text may grow to what the width holds, up to twice the usual limit)
        if (viewFitsPage()) px = PixelFont::fitPx (chars, (float) getWidth() - 8.0f - arrowsW() - halfTabMinW(), maxPx * 2.0f);
        // (PF-004) the text as large as lets a page fill the rows' area: the header (24 px units, the scopes 20) and each
        // row (kCellH + 3) scale with it. In quarter-pixel steps (crisp), never under 1 (below that it can't be read:
        // a page that still doesn't fit scrolls)
        // (the rows may close up from kCellH + 3 to kCellH + 1 when that is what lets the page fit)
        const float units = (float) pageLines() * (float) (PixelFont::kCellH + 1) + 24.0f + (scopesShown() ? 20.0f : 0.0f);
        const float fit = std::floor (((float) getHeight() - helpReserve()) / units * 4.0f) / 4.0f;
        if (fit >= std::min (px, 1.0f)) px = std::min (px, fit);   // (a page that can't fit even at the smallest: the usual size, scrolling)
    }
    return px;
}

// ---------------------------------------------------------------- (PF-004 / PF-005) paged views
juce::String PatternEditor::blockViewName (int d) { return d == 1 ? "FULL" : d == 2 ? "1/2" : d == 4 ? "1/4" : d == 8 ? "1/8" : "SCROLL"; }

int PatternEditor::pageLines() const
{
    const int d = blockView();
    return d <= 0 ? 0 : std::max (1, (blockLines() + d - 1) / d);
}
int PatternEditor::pageCount() const { const int pl = pageLines(); return pl <= 0 ? 1 : (blockLines() + pl - 1) / pl; }
int PatternEditor::pageOf (int line) const { const int pl = pageLines(); return pl <= 0 ? 0 : juce::jlimit (0, pageCount() - 1, line / pl); }
bool PatternEditor::pagedView() const { return pageLines() > 0 && viewFitsPage() && fullRows() >= pageLines(); }

// can a page be shown whole at a size that can be read? (if not, the view is the usual one, scrolling)
bool PatternEditor::viewFitsPage() const
{
    if (blockView() <= 0) return false;
    if (isModern()) return viewRowTarget() >= modern::live().s (8.0f);
    const float units = (float) pageLines() * (float) (PixelFont::kCellH + 1) + 24.0f + (scopesShown() ? 20.0f : 0.0f);
    return std::floor (((float) getHeight() - helpReserve()) / units * 4.0f) / 4.0f >= 1.0f;
}

float PatternEditor::viewRowTarget() const
{
    // (modern skins: the header doesn't scale with the text, so the rows' area is known first)
    return std::max (1.0f, (float) getHeight() - headerH() - helpReserve()) / (float) std::max (1, pageLines());
}

void PatternEditor::setBlockView (int d)
{
    d = (d == 1 || d == 2 || d == 4 || d == 8) ? d : 0;
    st.blockView = d;
    if (d == 0 && st.pageLoop) setPageLoop (false);
    if (onViewChanged) onViewChanged();
    resized();
    if (st.pageLoop) setPageLoop (true);   // (the pages are another size: the loop is the page the cursor is on now)
    if (onStatus)
    {
        if (d == 0) onStatus ("VIEW: SCROLL - THE BLOCK AT ITS USUAL SIZE, SCROLLING");
        else if (pagedView()) onStatus ("VIEW: " + juce::String (d == 1 ? "FULL - THE WHOLE BLOCK" : d == 2 ? "HALF THE BLOCK" : d == 4 ? "A QUARTER OF THE BLOCK" : "AN EIGHTH OF THE BLOCK")
                                        + " (" + juce::String (pageLines()) + " LINES) AT ONCE" + (pageCount() > 1 ? " - PAGE UP / PAGE DOWN, " + juce::String::charToString ((juce::juce_wchar) 3) + " " + juce::String::charToString ((juce::juce_wchar) 4) + " OR THE BAR AT THE RIGHT FOR THE OTHERS; LOOP LOOPS THE PAGE" : juce::String()));
        else onStatus ("VIEW: " + blockViewName (d) + " - " + juce::String (pageLines()) + " LINES DON'T FIT THIS WINDOW AT A SIZE THAT CAN BE READ: IT SCROLLS (A TALLER WINDOW, OR A SMALLER PART OF THE BLOCK, FITS)");
    }
    changed();
}

void PatternEditor::gotoPage (int page)
{
    if (! pagedView()) return;
    const int pl = pageLines(), n = pageCount();
    page = ((page % n) + n) % n;   // (round, as the cursor goes round the block)
    const int line = std::min (blockLines() - 1, page * pl + st.line % pl);
    const bool following = proc.player.isPlaying() && st.follow;
    if (st.pageLoop)
    {
        st.loopBlock = proc.song.safeBlock (st.block); st.loopFrom = page * pl; st.loopTo = std::min (blockLines() - 1, page * pl + pl - 1); st.loopOn = true;
        syncLoop();
    }
    if (! following) st.line = line;
    else viewTop = (float) (page * pl);
    if (onStatus) onStatus ("PAGE " + juce::String (page + 1) + " OF " + juce::String (n) + ": LINES " + juce::String (page * pl).paddedLeft ('0', 3) + "-" + juce::String (std::min (blockLines() - 1, page * pl + pl - 1)).paddedLeft ('0', 3)
                            + (st.pageLoop ? (following ? " - LOOPS HERE NEXT (WHEN THE PLAY LINE GETS TO THE LOOP'S END OR THE BLOCK'S)" : " - LOOPED") : ""));
    changed();
}

void PatternEditor::setPageLoop (bool on)
{
    if (on && ! (pagedView() && pageCount() > 1))
    {
        st.pageLoop = false;
        if (onStatus) onStatus (pagedView() ? "LOOP PAGE: THE WHOLE BLOCK IS ONE PAGE (BLOCK PLAY LOOPS IT ANYWAY)" : "LOOP PAGE: PICK A PAGED VIEW FIRST (VIEW IN THE BLOCK PANEL: 1/2, 1/4, 1/8)");
        changed();
        return;
    }
    st.pageLoop = on;
    if (on)
    {
        const int pl = pageLines(), page = pageOf (st.line);
        st.loopBlock = proc.song.safeBlock (st.block); st.loopFrom = page * pl; st.loopTo = std::min (blockLines() - 1, page * pl + pl - 1); st.loopOn = true;
        if (onStatus) onStatus ("LOOP PAGE " + juce::String (page + 1) + " OF " + juce::String (pageCount()) + ": BLOCK PLAY LOOPS LINES " + juce::String (st.loopFrom).paddedLeft ('0', 3) + "-" + juce::String (st.loopTo).paddedLeft ('0', 3) + " - ANOTHER PAGE PICKED, THE LOOP GOES WITH IT");
    }
    else
    {
        st.loopOn = false; st.loopBlock = -1;
        if (onStatus) onStatus ("LOOP PAGE: OFF");
    }
    syncLoop();
    changed();
}

juce::Rectangle<float> PatternEditor::scrollBarRect() const
{
    // only when there is more of the block than is shown
    if (onlyTrack >= 0 || blockLines() <= fullRows()) return {};
    const float w = isModern() ? modern::live().s (6) : std::max (3.0f, std::min (6.0f, Theme::px * 2.0f));
    return { (float) getWidth() - arrowsW() - w - 1.0f, headerH(), w, rowsArea() };
}

void PatternEditor::scrollBarTo (float y)
{
    const auto r = scrollBarRect();
    if (r.isEmpty()) return;
    const int lines = blockLines();
    const float f = juce::jlimit (0.0f, 1.0f, (y - r.getY()) / std::max (1.0f, r.getHeight()));
    if (pagedView()) { const int p = juce::jlimit (0, pageCount() - 1, (int) (f * (float) pageCount())); if (p != pageOf (proc.player.isPlaying() && st.follow ? (int) viewTop : st.line)) gotoPage (p); return; }
    const int full = fullRows();
    const int top = juce::jlimit (0, std::max (0, lines - full), (int) std::lround (f * (float) lines - (float) full * 0.5f));
    if (proc.player.isPlaying() && st.follow) { viewTop = (float) top; repaint(); return; }
    // stopped: the cursor goes with the view (the view follows the cursor), keeping its place on the screen
    const int offset = juce::jlimit (0, full - 1, st.line - (int) viewTop);
    viewTop = (float) top;
    st.line = juce::jlimit (0, lines - 1, top + offset);
    viewLine = st.line;
    changed();
}

void PatternEditor::paintOverChildren (juce::Graphics& g)
{
    // (Production Workflow item 9) a track being dragged: its header lit and outlined, a bar the height of the pattern where it would go -
    // over everything (the modern skins' header keys included)
    if (trackDragging && trackDragFrom >= 0 && trackDragTo >= 0)
    {
        const bool mod = isModern();
        const auto hot = mod ? modern::live().accent : Theme::ink;
        const float w = mod ? modern::live().s (3) : std::max (2.0f, fontPx() * 0.75f);
        const int first = firstTrack(), nVis = visibleTracks();
        const int fs = trackDragFrom - first, ts = trackDragTo - first;
        if (fs >= 0 && fs < nVis) { g.setColour (hot.withAlpha (0.3f)); g.fillRect (headerRect (fs)); g.setColour (hot); g.drawRect (headerRect (fs), w); }
        if (ts >= 0 && ts < nVis && trackDragTo != trackDragFrom)
        {
            const auto hr = headerRect (ts);
            const float bx = trackDragTo > trackDragFrom ? hr.getRight() : hr.getX();
            g.setColour (hot);
            g.fillRect (juce::Rectangle<float> (bx - w, hr.getY(), w * 2.0f, (float) getHeight() - helpReserve() - hr.getY()));
        }
    }
    const auto r = scrollBarRect();
    if (r.isEmpty()) return;
    const auto& sk = Theme::skin;
    const int lines = blockLines();
    const float shown = pagedView() ? (float) pageLines() : (float) fullRows();
    const float y0 = r.getY() + r.getHeight() * juce::jlimit (0.0f, 1.0f, viewTop / (float) lines);
    const float h = std::max (r.getWidth() * 2.0f, r.getHeight() * juce::jlimit (0.0f, 1.0f, shown / (float) lines));
    g.setColour (sk.rule.withAlpha (0.55f));
    g.fillRect (r);
    if (pagedView())   // (a tick between pages)
    {
        g.setColour (sk.bg);
        for (int p = 1; p < pageCount(); ++p) g.fillRect (r.getX(), std::round (r.getY() + r.getHeight() * (float) (p * pageLines()) / (float) lines), r.getWidth(), 1.0f);
    }
    g.setColour (isModern() ? modern::live().accent : sk.text);
    g.fillRect (juce::Rectangle<float> (r.getX(), std::min (y0, r.getBottom() - h), r.getWidth(), h));
}

float PatternEditor::helpHeight() const { return st.column >= 3 ? (isModern() ? modern::live().s (36) : Theme::px * 12) : 0.0f; }
// (Beta 3.1) a block view (FULL, 1/2, 1/4, 1/8) keeps the command help's room at all times: the rows were sized from what
// was left after it, and it is only shown on the FX columns - so the whole page changed size each time the cursor crossed
// between the note and the FX columns. The scrolling view is as it was.
float PatternEditor::helpReserve() const { return blockView() > 0 ? (isModern() ? modern::live().s (36) : Theme::px * 12) : helpHeight(); }

float PatternEditor::rowH() const
{
    if (blockView() > 0 && viewFitsPage())
    {
        // (PF-004) automatic vertical sizing: the rows share out the area a page has - never smaller than the text needs,
        // (the rows of a page share out all of the area: a quarter or an eighth of the block uses the whole height)
        if (isModern()) return std::max (modern::live().s (8.0f), viewRowTarget());
        const float usual = fontPx() * (PixelFont::kCellH + 3), tight = fontPx() * (PixelFont::kCellH + 1);
        const float area = std::max (1.0f, (float) getHeight() - (tabH() + scopeH()) - helpReserve());
        return std::max (tight, area / (float) std::max (1, pageLines()));
    }
    if (polarCells()) return std::round (modern::live().s (24.0f));
    return isModern() ? std::max (modern::live().s (22.4f), fontPx() * 10.5f) : fontPx() * (PixelFont::kCellH + 3);
}
float PatternEditor::tabH() const     { return isModern() ? modern::live().s (polarCells() ? 54 : 64) : fontPx() * 24; }
float PatternEditor::scopeH() const   { return scopesShown() ? (isModern() ? modern::live().s (52) : fontPx() * 20) : 0.0f; }
float PatternEditor::headerH() const  { return tabH() + scopeH(); }

juce::Rectangle<float> PatternEditor::scopeRect (int slot) const
{
    if (isModern())
    {
        const auto& t = modern::live();
        return juce::Rectangle<float> (trackLeft (slot), tabH(), trackW(), scopeH()).reduced (t.s (4), t.s (4));
    }
    const float cw = fontPx() * PixelFont::kCellW;
    return juce::Rectangle<float> (lineNumW() + slot * trackW() - cw * 0.5f, tabH(), trackW() - cw * 0.5f, scopeH()).reduced (fontPx() * 0.5f, fontPx());
}

juce::Rectangle<float> PatternEditor::headerRect (int slot) const
{
    if (isModern())
    {
        const auto& t = modern::live();
        if (polarCells()) return { trackLeft (slot), 0.0f, trackW(), t.s (34) };
        return juce::Rectangle<float> (trackLeft (slot), t.s (3), trackW(), t.s (60)).reduced (t.s (4), t.s (3));
    }
    const float cw = fontPx() * PixelFont::kCellW;
    return juce::Rectangle<float> (lineNumW() + slot * trackW() - cw * 0.5f, 0, trackW() - cw * 0.5f, tabH()).reduced (fontPx() * 0.5f, fontPx());
}

juce::Rectangle<float> PatternEditor::panRect (int slot) const
{
    // the trough sits to the right of a 4-character label
    auto r = headerRect (slot);
    if (isModern())
    {
        const auto& t = modern::live();
        return { r.getX() + t.s (66), r.getY() + t.s (30), std::max (t.s (8), r.getWidth() - t.s (78)), t.s (18) };
    }
    auto row = r.withTrimmedTop (r.getHeight() * 0.5f).reduced (fontPx() * 1.5f, fontPx() * 3.0f);
    return row.withTrimmedLeft (fontPx() * PixelFont::kCellW * 4.5f);
}

namespace
{
    juce::String panText (int p)
    {
        if (p < 0) return "AUTO";
        if (std::abs (p - 128) <= 2) return "C";
        const int pct = juce::roundToInt (std::abs (p - 128) / 127.0 * 100.0);
        return juce::String (p < 128 ? "L" : "R") + juce::String (std::min (pct, 99));
    }
}

void PatternEditor::setPanFromX (int t, float x)
{
    auto pr = panRect (t - firstTrack());
    int v = juce::jlimit (0, 255, juce::roundToInt ((x - pr.getX()) / std::max (1.0f, pr.getWidth()) * 255.0f));
    if (std::abs (v - 128) <= 6) v = 128;   // snap to centre
    proc.history.settings ("TRACK " + juce::String (t + 1) + " PAN", true);
    proc.withLock ([&] { proc.song.trackPan[t] = v; });
    repaint();
}
juce::Rectangle<float> PatternEditor::cornerRect() const
{
    if (isModern()) return { 0, 0, rowHeadW(), tabH() };
    const float px = fontPx();
    const float cw = px * PixelFont::kCellW;
    return juce::Rectangle<float> (0, 0, lineNumW() - cw * 0.75f, headerH()).reduced (px * 0.75f, px);
}

int PatternEditor::lineAtY (float y) const
{
    return (int) std::floor (viewTop + (y - headerH()) / rowH());
}

float PatternEditor::trackW() const
{
    if (isModern())   // (the tracks share the width: no TRACKS 5-8 tab beside them - D4)
        return std::max (1.0f, ((float) getWidth() - lineNumW() + gutter() - arrowsW()) / (float) std::max (1, visibleTracks()));
    return fontPx() * PixelFont::kCellW * trackChars();
}
float PatternEditor::lineNumW() const { return polarCells() ? rowHeadW() + gutter() : isModern() ? modern::live().s (96) : fontPx() * (PixelFont::kCellW * kLineNumChars + 3); }
int   PatternEditor::colChars (int column) const { return column == 0 ? 3 : 1; }

float PatternEditor::colX (int slot, int column) const
{
    if (polarCells())
    {
        static const int groupOf[9] = { 0, 1, 1, 2, 2, 2, 3, 3, 3 }, inGroup[9] = { 0, 0, 1, 0, 1, 2, 0, 1, 2 }, chars[4] = { 3, 2, 3, 3 };
        const int gr = groupOf[column]; const float cw = fontPx() * PixelFont::kCellW; const auto a = cellArea (slot, gr);
        return a.getX() + (a.getWidth() - cw * (float) chars[gr]) * 0.5f + cw * (float) inGroup[column];
    }
    return lineNumW() + slot * trackW() + kColOffset[column] * fontPx() * PixelFont::kCellW;
}

int PatternEditor::blockLines() const
{
    return proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].lines;
}

// ---------------------------------------------------------------- painting
// a track's scope, the ProTracker way: its sound as a line of pixels, held still on a rising zero crossing
void PatternEditor::paintScope (juce::Graphics& g, juce::Rectangle<float> r, int t)
{
    const auto& sk = Theme::skin;
    const bool mod = isModern();
    const float px = fontPx();
    const float dot = std::max (1.0f / Theme::deviceScale, Theme::snap (px * 0.5f));
    if (mod) modern::paint::well (g, r, modern::live(), true);
    else
    {
        g.setColour (sk.bg);
        g.fillRect (r);
        Theme::bevel (g, r, false, std::max (1.0f, px * 0.5f));
    }
    auto in = r.reduced (mod ? modern::live().s (4) : px);
    const bool muted = proc.player.mute[t].load();
    g.setColour (sk.text.withAlpha (0.18f));
    g.fillRect (in.getX(), Theme::snap (in.getCentreY()), in.getWidth(), dot);       // (the zero line)
    if (muted) return;
    const auto& ring = proc.player.uiScope[t];
    constexpr int mask = Player::kScopeLen - 1;
    const uint32_t w = proc.player.uiScopeWrite.load (std::memory_order_relaxed);
    const int span = 768;                                                            // (16 ms at 48 kHz)
    uint32_t start = w - (uint32_t) span;
    for (int k = 0; k < 700; ++k)                                                    // (a trigger: the latest rising crossing that still leaves a full span)
    {
        const uint32_t a = start - (uint32_t) k;
        if (ring[(a - 1) & mask] < 0.0f && ring[a & mask] >= 0.0f) { start = a; break; }
    }
    const int cols = std::max (2, (int) (in.getWidth() / dot));
    const float half = in.getHeight() * 0.5f - dot;
    g.setColour (mod ? modern::live().trackColour[t % 16] : sk.track[t]);
    float lastY = 0;
    for (int c = 0; c < cols; ++c)
    {
        const float v = juce::jlimit (-1.0f, 1.0f, ring[(start + (uint32_t) (c * span / cols)) & mask] * 1.4f);
        const float y = Theme::snap (in.getCentreY() - v * half);
        const float x = in.getX() + c * dot;
        if (c > 0 && std::abs (y - lastY) > dot) g.fillRect (x, std::min (y, lastY), dot, std::abs (y - lastY));   // (joined, no gaps)
        else g.fillRect (x, y, dot, dot);
        lastY = y;
    }
}

bool PatternEditor::setInstrumentTracks (uint32_t tracks)
{
    if (tracks == instrTracks) return false;
    instrTracks = tracks;
    repaint (0, 0, getWidth(), (int) std::ceil (headerH()));
    return true;
}

PatternEditor::ShownName PatternEditor::shownTrackName (int slot, double now) const
{
    ShownName out;
    const bool cells = polarCells();
    if (! isModern() || ! modern::live().polar() || (! cells && (! tightTracks() || ! nameRow())) || slot < 0 || slot >= visibleTracks()) return out;
    const auto& t = modern::live();
    const int tr = firstTrack() + slot;
    const auto own = juce::String (proc.song.trackNames[(size_t) tr]);
    if (own.isEmpty()) return out;                                    // ("TRACK 12" cut says nothing: the number shows)
    const auto nr = nameRowRect (slot);
    const auto whole = t.caps (own);
    auto fit = cells ? polarNameFont (nr.getWidth(), whole) : t.label (18);
    if (const float w = juce::GlyphArrangement::getStringWidth (fit, whole); ! cells && w > nr.getWidth()) fit = fit.withHorizontalScale (std::max (0.82f, nr.getWidth() / w));
    const float w = juce::GlyphArrangement::getStringWidth (fit, whole);
    if (w <= nr.getWidth()) return out;                               // (it fits: drawn whole, as before)
    if (tr == st.track || tr == hoverHeaderTrack)
    {
        // a pause at its start, slowly to its end (28 units a second), a pause, then its start again
        const float over = w - nr.getWidth() + t.s (2);
        const double speed = t.s (28), travel = over / speed, pause = 1.5;
        const double ph = std::fmod (std::max (0.0, now), pause + travel + pause);
        out.text = whole;
        out.offset = ph < pause ? 0.0f : ph < pause + travel ? (float) ((ph - pause) * speed) : over;
        out.scrolling = true;
        return out;
    }
    juce::String cut = whole;
    while (cut.length() > 1 && juce::GlyphArrangement::getStringWidth (fit, cut + "..") > nr.getWidth()) cut = cut.dropLastCharacters (1);
    if (cut.trim().length() >= 2) { out.text = cut.trimEnd() + ".."; out.cut = true; }
    return out;
}

juce::String PatternEditor::getTooltip()
{
    // (item 51, POLAR) over a header: the track's whole name
    if (hoverHeaderTrack < 0 || ! isModern() || ! modern::live().polar()) return {};
    const auto own = juce::String (proc.song.trackNames[(size_t) hoverHeaderTrack]);
    return "TRACK " + juce::String (hoverHeaderTrack + 1) + (own.isNotEmpty() ? ": " + own.toUpperCase() : juce::String());
}

void PatternEditor::mouseMove (const juce::MouseEvent& e)
{
    int now = -1;
    if (e.position.y < headerH())
        for (int s = 0; s < visibleTracks(); ++s) if (headerRect (s).contains (e.position)) now = firstTrack() + s;
    if (now != hoverHeaderTrack) { hoverHeaderTrack = now; repaint (0, 0, getWidth(), (int) std::ceil (headerH())); }
}

void PatternEditor::mouseExit (const juce::MouseEvent&)
{
    if (hoverHeaderTrack >= 0) { hoverHeaderTrack = -1; repaint (0, 0, getWidth(), (int) std::ceil (headerH())); }
}

// (PW.7) the approved track heads: the number in the track's colour and the name, a line of that colour over it; M and S; the columns' names
void PatternEditor::paintPolarHeader (juce::Graphics& g)
{
    namespace P = modern::polar;
    const auto& t = modern::live();
    auto S = [&] (float v) { return t.s (v); };
    const int nVis = visibleTracks(), first = firstTrack();
    const float headH = S (34);
    g.setColour (P::col::of (0x232e39)); g.fillRect (0.0f, 0.0f, (float) getWidth(), headH);
    g.setColour (P::col::of (0x18212b)); g.fillRect (0.0f, headH, (float) getWidth(), tabH() - headH);
    if (proc.player.fill.load()) { g.setColour (P::col::hex); g.fillRect (cornerRect()); modern::paint::text (g, "FILL", cornerRect(), t.label (P::css (13)), t.window, juce::Justification::centred); }
    else modern::paint::text (g, "ROW", cornerRect().withHeight (headH), t.label (P::css (10)), P::col::of (0x93a5b5), juce::Justification::centred);
    const auto live = proc.player.isPlaying() && st.editMode;
    for (int s = 0; s < nVis; ++s)
    {
        const int tr = first + s;
        const auto h = headerRect (s).toNearestInt().toFloat();
        const bool muted = proc.player.mute[tr].load(), on = tr == st.track;
        const auto col = muted ? P::col::of (0x657783) : t.trackColour[tr % 16];
        g.setGradientFill (juce::ColourGradient (on ? P::col::of (0x173b4d) : P::col::of (0x34434e), 0, h.getY(), on ? P::col::of (0x15313e) : P::col::of (0x202832), 0, h.getBottom(), false)); g.fillRect (h);
        if (! muted && flash[tr] > 0.02f) { g.setColour (col.withAlpha (0.20f * flash[tr])); g.fillRect (h); }
        g.setColour (P::col::of (0x465561)); g.drawRect (h, 1.0f);
        g.setColour (col); g.fillRect (h.withHeight (std::max (2.0f, S (2))));
        const auto own = juce::String (proc.song.trackNames[(size_t) tr]);
        const auto num = juce::String (tr + 1).paddedLeft ('0', 2); const auto nf = t.label (P::css (12));
        modern::paint::text (g, num, h.withTrimmedLeft (S (5)), nf, col, juce::Justification::centredLeft);
        const auto a = nameRowRect (s); const auto name = own.isNotEmpty() ? own.toUpperCase() : nVis > 8 ? juce::String() : "TRACK " + juce::String (tr + 1);
        const auto ink = muted ? t.muted : on ? P::col::of (0xbaf3ff) : t.text; const auto f = polarNameFont (a.getWidth(), name);
        const auto shown = shownTrackName (s, juce::Time::getMillisecondCounterHiRes() / 1000.0);   // (item 51: a name that doesn't fit moves on the track picked or pointed at)
        if (a.getWidth() <= S (8)) {}
        else if (shown.scrolling)
        {
            juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (a.toNearestInt());
            modern::paint::text (g, shown.text, a.withX (a.getX() - shown.offset).withWidth (juce::GlyphArrangement::getStringWidth (f, shown.text) + S (4)), f, ink, juce::Justification::centredLeft);
            marqueeShown = true;
        }
        else { g.setFont (f); g.setColour (ink); g.drawText (shown.cut ? shown.text : name, a, juce::Justification::centredLeft, true); }
        if (! muteRect (s).isEmpty()) P::key (g, muteRect (s), t, "M", proc.muteSolo.trackMute[tr], modern::KeyKind::Record, {}, P::css (11));
        if (! soloRect (s).isEmpty()) P::key (g, soloRect (s), t, "S", proc.muteSolo.trackSolo[tr], modern::KeyKind::Secondary, {}, P::css (11));
        if (((instrTracks >> tr) & 1u) != 0) { g.setColour (t.accent.withAlpha (0.8f)); g.fillRect (h.withTop (h.getBottom() - std::max (2.0f, S (2)))); }   // (item 22: the picked instrument plays on this track)
        if (live && on) { g.setColour (P::col::record.withAlpha (recordOutlineAlpha())); g.drawRect (h, S (2)); }
        static const char* heads[] = { "NOTE", "IN", "FX", "FX2" };
        for (int k = 0; k < cellGroups(); ++k)
            if (const auto c = cellArea (s, k); c.getWidth() > S (13)) modern::paint::text (g, k == 2 && ! st.showFx2 ? "FX" : heads[k], c.withY (headH).withHeight (tabH() - headH), t.mono (std::min (13.0f, c.getWidth() / t.scale * 0.5f)), P::col::of (0xa2b3c1), juce::Justification::centred);
        g.setColour (P::col::of (0x34495a)); g.fillRect (h.getX(), headH, 1.0f, tabH() - headH);
    }
}

void PatternEditor::paintModernHeader (juce::Graphics& g)
{
    marqueeShown = false;
    if (polarCells()) { paintPolarHeader (g); return; }
    // (UI-2) as approved in UI-1: each track a key with an LED in its colour, its name, M and S, AUTO / pan and its bar,
    // a lit line at its foot; BLK and the block number in the corner, the page of tracks under it
    // (PG-018 / PG-019, Beta 3.1) no pan bar; in the normal view the lower row shows the name, the top row the number
    const auto& t = modern::live();
    auto S = [&] (float v) { return t.s (v); };
    const int nVis = visibleTracks(), first = firstTrack();
    for (int s = 0; s < nVis; ++s)
    {
        const int tr = first + s;
        auto h = headerRect (s);
        const bool muted = proc.player.mute[tr].load();       // (heard or not)
        const bool solo = proc.muteSolo.trackSolo[tr];        // (mixer stage 9: its own SOLO)
        const auto col = t.trackColour[tr % 16];
        modern::paint::key (g, h, t, {}, false, modern::KeyKind::Normal, {});
        if (! muted && flash[tr] > 0.02f)
        {
            g.setColour (col.withAlpha (0.22f * flash[tr]));
            g.fillRoundedRectangle (h.reduced (S (1)), t.keyRadius * t.scale);
        }
        auto foot = h.withY (h.getBottom() - S (3)).withHeight (S (3)).reduced (S (4), 0);
        const auto fc = muted ? t.dim : col;
        if (! muted) { juce::Path fp; fp.addRectangle (foot); modern::paint::glowFill (g, fp, fc, S (3), 0.5f); }
        g.setColour (fc); g.fillRect (foot);
        const auto nf = t.polar() ? t.label (24) : t.label (18.5f);
        const float msX = muteRect (s).isEmpty() ? h.getRight() - S (2) : muteRect (s).getX();   // (ALL 16: no M / S where they don't fit)
        auto nameArea = juce::Rectangle<float> (h.getX() + S (28), h.getY() + S (4), msX - h.getX() - S (32), S (26));
        const auto own = juce::String (proc.song.trackNames[(size_t) tr]);   // (Beta 3: its own name, when it has one)
        juce::String name = muted ? t.caps ("Muted") : t.caps (own.isNotEmpty() ? own : "Track " + juce::String (tr + 1));
        if (nameRow())
        {
            // (PG-019) the normal view: the name has the row PAN had (PG-018), the whole width of the key; the top row keeps
            // the lamp and the track's number (or the number alone where the lamp does not fit, as before)
            auto nr = nameRowRect (s);
            const auto rf = t.polar() ? t.label (18) : t.label (14.5f);
            juce::String full = t.caps (own.isNotEmpty() ? own : "Track " + juce::String (tr + 1));
            auto fit = rf;
            if (const float w = juce::GlyphArrangement::getStringWidth (fit, full); w > nr.getWidth())
                fit = fit.withHorizontalScale (std::max (0.82f, nr.getWidth() / w));   // (a little narrower first)
            const int fullLen = full.length();
            while (full.length() > 1 && juce::GlyphArrangement::getStringWidth (fit, full) > nr.getWidth()) full = full.dropLastCharacters (1);
            // (16 CH: a name that doesn't fit whole is left out - "TR" says nothing; the number above it does)
            if (! (tightTracks() && full.length() < fullLen))
                modern::paint::text (g, full, nr, fit, muted ? t.muted : t.text, juce::Justification::centredLeft);
            else if (const auto sn = shownTrackName (s, juce::Time::getMillisecondCounterHiRes() / 1000.0); sn.text.isNotEmpty())
            {
                // (item 51, POLAR) a name of its own: scrolling (the selected or hovered track) or its start cut with ".."
                g.saveState();
                g.reduceClipRegion (nr.toNearestInt());
                const float w = juce::GlyphArrangement::getStringWidth (fit, sn.text) + S (2);
                modern::paint::text (g, sn.text, juce::Rectangle<float> (nr.getX() - sn.offset, nr.getY(), std::max (w, nr.getWidth()), nr.getHeight()), fit,
                                     muted ? t.muted : t.text, juce::Justification::centredLeft);
                g.restoreState();
                if (sn.scrolling) marqueeShown = true;
            }
            name = juce::String (tr + 1);
        }
        while (! nameRow() && ! muted && own.isNotEmpty() && name.length() > 3 && juce::GlyphArrangement::getStringWidth (nf, name) > nameArea.getWidth()) name = name.dropLastCharacters (1);
        if (juce::GlyphArrangement::getStringWidth (nf, name) > nameArea.getWidth()) name = (muted ? "M" : "T") + juce::String (tr + 1);
        if (juce::GlyphArrangement::getStringWidth (nf, name) > nameArea.getWidth())
        {
            // (PF-008: 8 tracks beside the side panels leave no room for a name: the track's number, in its colour, where its
            // lamp was - so a track can always be told from the next)
            // (Beta 3.1: tracks 10-16 showed only their first digit, "1" - two digits did not fit the type. They are set
            // narrower so the whole number shows.)
            const juce::Rectangle<float> numArea { h.getX() + S (1), h.getY() + S (4), msX - h.getX() - S (2), S (26) };
            const auto num = juce::String (tr + 1);
            auto numFont = nf;
            const float nw = juce::GlyphArrangement::getStringWidth (numFont, num);
            if (nw > numArea.getWidth() - S (1)) numFont = numFont.withHorizontalScale (std::max (0.5f, (numArea.getWidth() - S (1)) / nw));
            g.setColour (muted ? t.muted : col.brighter (0.25f));
            g.setFont (numFont);
            g.drawText (num, numArea, juce::Justification::centred, false);
        }
        else
        {
            modern::paint::led (g, { h.getX() + S (16), h.getY() + S (17) }, S (11), t, ! muted, col, 0.5f + 0.5f * flash[tr]);
            modern::paint::text (g, name, nameArea, nf, muted ? t.muted : t.text, juce::Justification::centredLeft);
        }
        // M and S: lit when that track is muted / is the only one playing
        const float kh = allTracksShown() ? 12.0f : (t.polar() ? 15 : 12);
        if (! muteRect (s).isEmpty()) modern::paint::key (g, muteRect (s), t, "M", proc.muteSolo.trackMute[tr], modern::KeyKind::Record, {}, kh);   // (stage 9: its own MUTE)
        if (! soloRect (s).isEmpty()) modern::paint::key (g, soloRect (s), t, "S", solo, modern::KeyKind::Secondary, {}, kh);
        // (PG-018) no PAN here any more: panning (AUTO included) is the mixer's, and songs, commands and automation keep theirs
        if (t.polar() && ((instrTracks >> tr) & 1u) != 0)
        {
            // (Production Workflow item 22) the selected instrument is played on this track somewhere in the song: an outline in the
            // accent colour round the whole header, over everything in it
            const auto o = h.reduced (S (0.5f));
            juce::Path op; op.addRoundedRectangle (o, t.keyRadius * t.scale);
            g.setColour (t.accent);
            g.strokePath (op, juce::PathStrokeType (std::max (1.5f, S (2.5f))));
        }
    }
    // BLK, the block number, the page of tracks (a click shows the next page)
    auto cr = cornerRect();
    if (proc.player.fill.load())
    {
        g.setColour (t.hot); g.fillRoundedRectangle (cr.reduced (S (6)), S (4));
        modern::paint::text (g, "FILL", cr, t.mono (21), t.window, juce::Justification::centred);
        return;
    }
    modern::paint::text (g, "BLK", juce::Rectangle<float> (cr.getX(), S (6), cr.getWidth(), S (22)), t.polar() ? t.label (19) : t.label (14), t.muted, juce::Justification::centred);
    modern::paint::text (g, juce::String (proc.song.safeBlock (st.block)).paddedLeft ('0', 3), juce::Rectangle<float> (cr.getX(), S (26), cr.getWidth(), S (24)),
                         t.mono (21), t.text, juce::Justification::centred);
    const int nt = proc.song.numTracks;
    if (nt > nVis)
        modern::paint::text (g, juce::String (first + 1) + "-" + juce::String (first + nVis) + " / " + juce::String (nt), pageReadout(), t.mono (12.5f),
                             t.muted, juce::Justification::centred);
}

void PatternEditor::paint (juce::Graphics& g)
{
    const auto& sk = Theme::skin;
    const bool mod = isModern();
    const auto& tk = modern::live();
    const bool compact = allTracksShown();   // (POLAR: 16 CH / FULL - note and instrument)
    const bool noteAlone = noteOnly();
    if (compact && st.column >= numColumns()) st.column = numColumns() - 1;   // (the cursor on a column shown)
    const float px = fontPx();
    const float rh = rowH();
    const float hh = headerH();
    const auto bounds = getLocalBounds().toFloat();
    const float line = std::max (1.0f, px * 0.5f);

    const int nVis = visibleTracks();
    const int first = firstTrack();
    const float tw = trackW();
    const float lnw = lineNumW();
    const float cw = px * PixelFont::kCellW;
    auto trackCol = [&] (int t) { return mod ? tk.trackColour[t % 16] : sk.track[t % 16]; };

    if (mod)
    {
        // the screen: a well in its bezel (the plate around it is the editor's)
        g.fillAll (tk.bezel);   // (the bezel round it is the editor's, as are the plate and POLAR's lit edge)
        if (polarCells()) g.fillAll (modern::polar::col::of (0x121a23)); else modern::paint::well (g, bounds, tk, true);
        paintModernHeader (g);
    }
    else g.fillAll (sk.bg);

    // ---- track headers: name/mute on top, pan control below
    if (! mod) g.setColour (Theme::panel);
    if (! mod) g.fillRect (bounds.withHeight (hh));
    for (int s = 0; s < (mod ? 0 : nVis); ++s)
    {
        const int t = first + s;
        auto r = headerRect (s);
        const bool muted = proc.player.mute[t].load();
        auto top = r.withHeight (r.getHeight() * 0.5f);
        if (sk.custom())
        {
            // MUTATOR / POLAR: a key face, a lit foot in the track's colour, a chip by the name
            const auto key = r.reduced (px * 0.5f, px * 0.5f);
            Theme::customKey (g, key, false, muted, false, sk.track[t]);
            if (! muted && flash[t] > 0.02f)
            {
                g.setColour (sk.track[t].withAlpha (0.35f * flash[t]));
                g.fillRoundedRectangle (key, px);
            }
            auto foot = top.removeFromBottom (px * 1.2f).reduced (px * 2, 0);
            const auto tc = muted ? Theme::faint : sk.track[t];
            if (! muted) Theme::softGlow (g, foot, px * 0.5f, tc, px * 1.2f, 0.9f);
            g.setColour (tc);
            g.fillRoundedRectangle (foot, px * 0.5f);
        }
        else
        {
            g.setColour (muted ? Theme::pressed : Theme::panel);
            g.fillRect (r);
            if (! muted && flash[t] > 0.02f)
            {
                g.setColour (sk.track[t].withAlpha (0.45f * flash[t]));   // a new note: the header lights up in the track's colour
                g.fillRect (r);
            }
            Theme::bevel (g, r, ! muted, line);
            g.setColour (muted ? Theme::faint : sk.track[t]);
            g.fillRect (top.removeFromBottom (px * 1.5f).reduced (px, 0));
        }
        const auto own = juce::String (proc.song.trackNames[(size_t) t]);   // (Beta 3: its own name, when it has one)
        juce::String label = muted ? "MUTED" : own.isNotEmpty() ? own.toUpperCase() : (sk.ledTitles ? "Track " : "TRACK ") + juce::String (t + 1);
        while (! muted && own.isNotEmpty() && label.length() > 2 && PixelFont::textWidth (label, px) > top.getWidth() - px * 2) label = label.dropLastCharacters (1);
        if (PixelFont::textWidth (label, px) > top.getWidth() - px * 2) label = muted ? "M" + juce::String (t + 1) : "T" + juce::String (t + 1);
        PixelFont::drawCentred (g, label, top, px, Theme::ink);

        // pan: a small trough with a marker; text above it
        const int pan = proc.song.trackPan[t];
        auto pr = panRect (s);
        const juce::String pt = panText (pan);
        auto txt = juce::Rectangle<float> (r.getX() + px * 1.5f, pr.getY(), pr.getX() - r.getX() - px * 2.0f, pr.getHeight());
        PixelFont::drawLeft (g, pt, txt, px, pan < 0 ? Theme::faint : Theme::ink);
        auto trough = pr.withSizeKeepingCentre (pr.getWidth(), std::max (4.0f, px * 3.0f));
        g.setColour (Theme::paper);
        g.fillRect (trough);
        Theme::bevel (g, trough, false, 1.0f);
        g.setColour (Theme::faint);
        g.fillRect (trough.getCentreX() - 0.5f, trough.getY(), 1.0f, trough.getHeight());
        const float mx = trough.getX() + trough.getWidth() * (pan < 0 ? 0.5f : pan / 255.0f);
        g.setColour (pan < 0 ? Theme::faint : Theme::ink);
        g.fillRect (mx - px * 0.75f, trough.getY() - px * 0.5f, px * 1.5f, trough.getHeight() + px);
    }

    // ---- the scopes
    if (scopesShown())
        for (int s = 0; s < nVis; ++s) paintScope (g, scopeRect (s), first + s);

    // ---- corner: the block being edited
    if (! mod)
    {
        auto cr = cornerRect();
        g.setColour (Theme::panel);
        g.fillRect (cr);
        Theme::bevel (g, cr, true, line);
        auto top = cr.withHeight (cr.getHeight() * 0.42f);
        PixelFont::drawCentred (g, "BLK", top, px, Theme::ink);
        const juce::String num = juce::String (proc.song.safeBlock (st.block)).paddedLeft ('0', 3);
        float np = px * 1.6f;
        while (np > px && PixelFont::textWidth (num, np) > cr.getWidth() - px) np -= px * 0.1f;
        PixelFont::drawCentred (g, num, cr.withTrimmedTop (top.getHeight()).withTrimmedBottom (px * 0.5f), np, Theme::ink);
        if (proc.player.fill.load())
        {
            // FILL held: the corner says so
            g.setColour (Theme::skin.hot);
            g.fillRect (cr.reduced (line));
            // (the corner is three characters wide: FI over LL, full size)
            if (PixelFont::textWidth ("FILL", px) - px <= cr.getWidth() - px) PixelFont::drawCentred (g, "FILL", cr, px, Theme::skin.bg);
            else
            {
                PixelFont::drawCentred (g, "FI", cr.withHeight (cr.getHeight() * 0.5f).withTrimmedTop (px), px, Theme::skin.bg);
                PixelFont::drawCentred (g, "LL", cr.withTrimmedTop (cr.getHeight() * 0.5f).withTrimmedBottom (px), px, Theme::skin.bg);
            }
        }
    }

    // ---- rows
    const auto& song = proc.song;
    const int blk = song.safeBlock (st.block);
    const auto& b = song.blocks[(size_t) blk];
    const int lines = b.lines;
    const float helpH = helpHeight();
    const float area = bounds.getHeight() - hh - helpH;
    if (! (proc.player.isPlaying() && st.follow)) updateView (false);
    const int firstRow = (int) std::floor (viewTop);
    // (PF-004) a paged view draws its page and nothing of the next one
    const int visRows = pagedView() ? pageLines() : (int) std::ceil (area / rh) + 1;
    auto rowY = [&] (int l) { return std::round (hh + ((float) l - viewTop) * rh); };
    g.saveState();
    g.reduceClipRegion (juce::Rectangle<float> (0, hh, bounds.getWidth(), area).toNearestInt());
    PixelFont::TextList lnAccent, lnMuted;   // (modern: the cursor's line number in the accent, the grid's muted)

    bool playing = proc.player.isPlaying();
    const auto shownNow = proc.shownPosition();   // (item 55, VDC: the play line where the sound is, not where it's scheduled)
    int playBlock = shownNow.block;
    int playLine  = shownNow.line;
    if (playLineOverride)
    {
        // (a phrase: the line its owner says is playing)
        playLine = playLineOverride();
        playing = playLine >= 0;
        playBlock = proc.song.safeBlock (st.block);
    }

    PixelFont::TextList text, dimText, fillText;    // (fillText: a fill's preview, item 48)
    if (fillShown != nullptr && ! (fillShown->block == proc.song.safeBlock (st.block) && fillShown->change == proc.history.changeId())) { juce::Component::SafePointer<PatternEditor> safe (this); juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->fillStillFits(); }); }
    const bool fillHere = fillShown != nullptr && onlyTrack < 0 && fillShown->block == proc.song.safeBlock (st.block);
    PixelFont::TextList chordText[kChordColours];   // #xy drawn in its slot's group colour
    PixelFont::TextList onBar;                      // (note bars: the note and instrument, dark on the bar's colour)
    PixelFont::TextList trackText[8], trackFx[8];   // (coloured notes: each track's notes, and its effects a lighter shade)
    // NOTE BARS (PRISM): which line's note is sounding on each visible line, per track (-1 none)
    std::vector<int> heldFrom;
    const int barRows = std::max (0, std::min (lines, firstRow + visRows + 1));   // (one past the view: does a bar go on)
    if (sk.noteBars)
    {
        heldFrom.assign ((size_t) (nVis * std::max (1, barRows)), -1);
        for (int s = 0; s < nVis; ++s)
        {
            int cur = -1;
            for (int l = 0; l < barRows; ++l)
            {
                const auto n = b.at (l, first + s).note;
                if (n == kNoteOff) cur = -1;
                else if (n != 0) cur = l;
                heldFrom[(size_t) (s * barRows + l)] = cur;
            }
        }
    }
    // (v0.95) the GRID's lines and the cursor's line clear to see in every skin: at least this far from the background
    auto atLeast = [&] (juce::Colour c, float amount)
    {
        const float d = std::abs (c.getPerceivedBrightness() - sk.bg.getPerceivedBrightness());
        return d >= amount * 0.6f ? c : sk.bg.interpolatedWith (sk.text, amount);
    };
    const auto stripeCol = atLeast (sk.stripe, 0.10f), bandCol = atLeast (sk.band, 0.22f);
    // (PW.7) POLAR's cells: the type in the column's own colour - note, instrument, command; an empty one three quiet dots
    const bool pol = polarCells();
    enum { kNote, kInst, kFx, kDimWords, kHead, kHeadOn, kPolarColours };
    juce::GlyphArrangement cells[kPolarColours], chordCells[kChordColours], fillCells;
    juce::RectangleList<float> dots[4];
    const auto cellFont = tk.label (juce::jlimit (7.0f, modern::polar::css (14), modern::polar::css (14) * cw / tk.s (7.4f)));
    struct Shaped { float w = 0; juce::GlyphArrangement at0; };   // (NEW-092: each character shaped once a paint, then placed; it was shaped again for every cell)
    std::map<juce::juce_wchar, Shaped> charW;
    auto cellWord = [&] (juce::GlyphArrangement& ga, const juce::String& w, float x, float y)
    {
        const float base = y + (rh + cellFont.getAscent() - cellFont.getDescent()) * 0.5f - tk.s (0.5f);
        int k = 0;
        for (auto ch : w)
        {
            auto it = charW.find (ch); if (it == charW.end()) { const auto one = juce::String::charToString (ch); it = charW.emplace (ch, Shaped()).first; it->second.w = juce::GlyphArrangement::getStringWidth (cellFont, one); it->second.at0.addLineOfText (cellFont, one, 0.0f, 0.0f); }
            if (ch != ' ') for (auto glyph : it->second.at0) { glyph.moveBy (x + (float) k * cw + (cw - it->second.w) * 0.5f, base); ga.addGlyph (glyph); }
            ++k;
        }
    };
    auto cellDots = [&] (int slot, int group, float y)
    {
        const auto a = cellArea (slot, group); const int n = group == 1 ? 2 : 3; const float d = std::max (1.2f, tk.s (1.6f)), gap = tk.s (3.8f), cxm = a.getCentreX();
        for (int k = 0; k < n; ++k) dots[juce::jmin (group, 2)].addWithoutMerging ({ cxm + ((float) k - (float) (n - 1) * 0.5f) * gap - d * 0.5f, y + rh * 0.5f - d * 0.5f, d, d });
    };
    for (int r = 0; r < visRows; ++r)
    {
        const int l = firstRow + r;
        if (l < 0 || l >= lines) continue;
        const float y = rowY (l);
        auto rowRect = juce::Rectangle<float> (0, y, bounds.getWidth(), rh);
        const bool cursorRow = l == st.line;

        if (mod)
        {
            if (! pol) rowRect = rowRect.reduced (tk.s (3), 0);
            if (pol && cursorRow)
            {
                g.setColour (modern::polar::col::rowActive); g.fillRect (rowRect);
                g.setColour (modern::polar::col::rowActiveEdge); g.fillRect (rowRect.withHeight (1.0f)); g.fillRect (rowRect.withY (rowRect.getBottom() - 1.0f).withHeight (1.0f));
            }
            else if (pol) { if (l % gridLines() == 0) { g.setColour (modern::polar::col::rowBeat); g.fillRect (rowRect); } }
            else if (cursorRow)
            {
                g.setColour (tk.accent.withAlpha (tk.polar() ? 0.10f : 0.14f)); g.fillRect (rowRect);
                g.setColour (tk.accent.withAlpha (0.7f));
                g.fillRect (rowRect.withHeight (tk.s (1))); g.fillRect (rowRect.withY (rowRect.getBottom() - tk.s (1)).withHeight (tk.s (1)));
            }
            else if (l % gridLines() == 0) { g.setColour (pc (0xffffffff).withAlpha (0.035f)); g.fillRect (rowRect); }
        }
        else if (cursorRow)
        {
            g.setColour (bandCol); g.fillRect (rowRect);
            g.setColour (sk.cursorEdge.withAlpha (0.55f));   // (edged, top and bottom)
            g.fillRect (rowRect.withHeight (std::max (1.0f, px * 0.4f)));
            g.fillRect (rowRect.withHeight (std::max (1.0f, px * 0.4f)).withBottomY (rowRect.getBottom()));
        }
        else if (l % gridLines() == 0) { g.setColour (stripeCol); g.fillRect (rowRect); }   // (GRID: every 2 / 4 / 8 / 16)
        if (pol && playing && playBlock == blk && playLine == l)
        {
            // (the line playing: its own mark, apart from the cursor's; red while it is recorded)
            const auto pc = st.editMode ? modern::polar::col::record : modern::polar::col::of (0xdaf3ff).withAlpha (0.65f);
            if (! cursorRow) { g.setColour (st.editMode ? modern::polar::col::of (0x40252f) : modern::polar::col::of (0x253949)); g.fillRect (rowRect); }
            g.setColour (pc); g.fillRect (rowRect.withHeight (1.0f)); g.fillRect (rowRect.withY (rowRect.getBottom() - 1.0f).withHeight (1.0f));
        }
        else if (playing && playBlock == blk && playLine == l && ! (st.follow && cursorRow))
        {
            g.setColour (mod ? tk.text.withAlpha (0.75f) : sk.text);
            g.fillRect (rowRect.withHeight (line));
            g.fillRect (rowRect.withHeight (line).withBottomY (rowRect.getBottom()));
        }

        if (st.loopBlock == blk && l >= st.loopFrom && l <= st.loopTo)
        {
            auto lr = rowRect.withWidth (mod ? rowHeadW() - rowRect.getX() : lnw - cw * 0.75f - line);
            const auto hot = mod ? tk.hot : sk.hot, dm = mod ? tk.dim : sk.dim;
            g.setColour (st.loopOn ? hot.withAlpha (mod ? 0.25f : 0.45f) : dm.withAlpha (0.35f));
            g.fillRect (lr);
            g.setColour (st.loopOn ? hot : dm);
            g.fillRect (lr.withWidth (px));
            if (l == st.loopFrom) g.fillRect (lr.withHeight (line));
            if (l == st.loopTo)   g.fillRect (lr.withHeight (line).withBottomY (lr.getBottom()));
        }
        const float ty = std::round (y + (rh - 7 * px) * 0.5f);
        if (pol)
        {
            const auto rf = tk.mono (std::min (14.5f, rh / tk.scale * 0.72f)); const auto num = juce::String::toHexString (l).toUpperCase().paddedLeft ('0', 2);   // (PW.7: the approved line numbers are hexadecimal, as the commands' own digits are; the foot says the line in decimal)
            cells[cursorRow ? kHeadOn : kHead].addLineOfText (rf, num, (rowHeadW() - juce::GlyphArrangement::getStringWidth (rf, num)) * 0.5f, y + (rh + rf.getAscent() - rf.getDescent()) * 0.5f);
        }
        else if (mod) PixelFont::addText (cursorRow ? lnAccent : (l % gridLines() == 0 ? lnMuted : dimText), juce::String (l).paddedLeft ('0', 3), (tk.s (82) - 3 * cw) * 0.5f, ty, px);
        else PixelFont::addText (text, juce::String (l).paddedLeft ('0', 3), px * 2.5f, ty, px);

        for (int s = 0; s < nVis; ++s)
        {
            const int t = first + s;
            const auto& c = b.at (l, t);
            const float x = lnw + s * tw;
            const juce::String note = noteName (c.note);
            const juce::String ins = c.instr ? hex2 (c.instr) : "--";
            auto fx = [] (uint8_t cm, uint8_t pa) { return (cm == 0 && pa == 0) ? juce::String ("---") : juce::String::charToString ((juce::juce_wchar) commandChar (cm)) + hex2 (pa); };
            if (pol)
            {
                const bool off = c.muted();
                if (c.note) cellWord (cells[off ? kDimWords : kNote], note, colX (s, 0), y); else cellDots (s, 0, y);
                if (! noteAlone) { if (c.instr) cellWord (cells[off ? kDimWords : kInst], ins, colX (s, 1), y); else cellDots (s, 1, y); }
                const FillWrite* pre2 = nullptr;
                if (fillHere) if (const auto it = fillShown->at.find (l * kMaxTracks + t); it != fillShown->at.end()) pre2 = &it->second;
                if (compact)
                {
                    // (all 16 tracks: a dot for a command, in the gutter before the note; a fill's preview in amber)
                    const float dr = std::max (1.5f, tk.s (2.0f));
                    if (pre2 != nullptr || ! c.fx1Empty() || (st.showFx2 && ! c.fx2Empty())) { g.setColour (pre2 != nullptr ? boardcol::amber : modern::polar::col::fx); g.fillEllipse (trackLeft (s) + tk.s (2), y + rh * 0.5f - dr, dr * 2, dr * 2); }
                    continue;
                }
                for (int k = 0; k < (st.showFx2 ? 2 : 1); ++k)
                {
                    const uint8_t cm = k ? c.cmd2 : c.cmd, pa = k ? c.param2 : c.param;
                    if (pre2 != nullptr && fillShown->fx == k)
                    {
                        const auto a = cellArea (s, 2 + k); g.setColour (pc (0xff4a3510)); g.fillRect (juce::Rectangle<float> (a.getX(), y + 1.0f, a.getWidth(), rh - 2.0f));
                        cellWord (fillCells, fx (pre2->cmd, pre2->param), colX (s, k ? 6 : 3), y);
                        continue;
                    }
                    if (k ? c.fx2Empty() : c.fx1Empty()) { cellDots (s, 2 + k, y); continue; }
                    auto* ga = &cells[off ? kDimWords : kFx];
                    if (! off && cm == kCmdChord && pa > 0) if (const int ch = proc.song.chords[(size_t) pa].colour; ch >= 1 && ch <= kChordColours) ga = &chordCells[ch - 1];
                    cellWord (*ga, fx (cm, pa), colX (s, k ? 6 : 3), y);
                }
                if (off) { g.setColour (tk.trackColour[t % 16].withAlpha (0.8f)); g.fillRect (juce::Rectangle<float> (colX (s, 0), y + rh * 0.5f - 0.5f, colX (s, st.showFx2 ? 8 : 5) + cw - colX (s, 0), std::max (1.0f, tk.s (1.2f)))); }
                continue;
            }
            bool barStart = false;
            if (sk.noteBars && l < barRows)
            {
                // the note as a bar in its track's colour, lasting until the next note or OFF
                const int from = heldFrom[(size_t) (s * barRows + l)];
                if (from >= 0)
                {
                    const bool last = l + 1 >= barRows || heldFrom[(size_t) (s * barRows + l + 1)] != from;
                    barStart = from == l;
                    const auto col = sk.track[t % 16];
                    auto bar = juce::Rectangle<float> (x - px * 0.75f, y, (noteAlone ? 3 : 6) * cw + px * 0.5f, rh);
                    const float rad = std::min (px * 1.4f, rh * 0.4f);
                    if (barStart) bar = bar.withTrimmedTop (px * 0.5f);
                    if (last)     bar = bar.withTrimmedBottom (px * 0.5f);
                    g.setColour (barStart ? col : col.withAlpha (0.38f));
                    if (barStart || last)
                    {
                        juce::Path p;
                        p.addRoundedRectangle (bar.getX(), bar.getY(), bar.getWidth(), bar.getHeight(), rad, rad,
                                               barStart, barStart, last, last);
                        g.fillPath (p);
                    }
                    else g.fillRect (bar);
                }
            }
            if (barStart)
            {
                PixelFont::addText (onBar, note, x, ty, px);
                if (! noteAlone) PixelFont::addText (onBar, ins, x + 4 * cw, ty, px);
            }
            else
            {
                // (coloured notes: the note and instrument in the track's colour; item 24: a muted note dimmed, as its commands)
                auto& on = c.muted() ? dimText : (sk.colourNotes || mod) ? trackText[t % 8] : text;
                PixelFont::addText (c.note ? on : dimText, note, x, ty, px);
                if (! noteAlone) PixelFont::addText (c.instr ? on : dimText, ins, x + 4 * cw, ty, px);
            }
            // a #xy in its chord group's colour
            auto fxList = [&] (uint8_t cm, uint8_t pa, bool empty) -> PixelFont::TextList&
            {
                if (empty || c.muted()) return dimText;   // (item 24: a muted note's commands play nothing either)
                if (cm == kCmdChord && pa > 0)
                    if (const int col = proc.song.chords[(size_t) pa].colour; col >= 1 && col <= kChordColours) return chordText[col - 1];
                return (sk.colourNotes || mod) ? trackFx[t % 8] : text;
            };
            const FillWrite* pre = nullptr;
            if (fillHere) if (const auto it = fillShown->at.find (l * kMaxTracks + t); it != fillShown->at.end()) pre = &it->second;
            if (compact && pre != nullptr)
            {
                const float dr = std::max (2.0f, std::min (tk.s (3.5f), gutter() * 0.48f));
                g.setColour (boardcol::amber);
                g.fillEllipse (x - std::max (gutter() * 0.5f, tk.s (2)) - dr, y + rh * 0.5f - dr, dr * 2, dr * 2);
                continue;
            }
            if (compact)
            {
                // (ALL 16) the effect columns folded away: a dot in the track's colour, in the gutter before the note, where the line
                // has a command (it takes none of the note's and instrument's room)
                if (! c.fx1Empty() || (st.showFx2 && ! c.fx2Empty()))
                {
                    const float dr = std::max (1.5f, std::min (tk.s (2.5f), gutter() * 0.42f));
                    g.setColour (tk.trackColour[t % 16].withAlpha (0.9f));
                    g.fillEllipse (x - std::max (gutter() * 0.5f, tk.s (2)) - dr, y + rh * 0.5f - dr, dr * 2, dr * 2);
                }
                continue;
            }
            if (pre != nullptr && (fillShown->fx == 0 || st.showFx2))
            {
                const float fxX = x + (fillShown->fx == 0 ? 7 : 11) * cw;
                g.setColour (pc (0xff4a3510)); g.fillRect (juce::Rectangle<float> (fxX - px * 0.8f, y + 1.0f, 3 * cw + px * 0.8f, rh - 2.0f));
                PixelFont::addText (fillText, fx (pre->cmd, pre->param), fxX, ty, px);
            }
            if (pre == nullptr || fillShown->fx != 0) PixelFont::addText (fxList (c.cmd, c.param, c.fx1Empty()), fx (c.cmd, c.param), x + 7 * cw, ty, px);
            if (st.showFx2 && (pre == nullptr || fillShown->fx != 1)) PixelFont::addText (fxList (c.cmd2, c.param2, c.fx2Empty()), fx (c.cmd2, c.param2), x + 11 * cw, ty, px);
            if (c.muted())
            {
                // (item 24) struck through: the note, its number and its commands play nothing
                g.setColour ((mod ? tk.trackColour[t % 16] : Theme::skin.hot).withAlpha (0.85f));
                g.fillRect (juce::Rectangle<float> (x - px * 0.5f, y + rh * 0.5f - std::max (1.0f, px * 0.3f), (float) (st.showFx2 ? 14 : 10) * cw, std::max (1.5f, px * 0.6f)));
            }
        }

        if (cursorRow && st.track >= first && st.track < first + nVis)
        {
            const float cx = colX (st.track - first, st.column) - px * 0.5f;
            auto cr = juce::Rectangle<float> (cx, y + px * 0.5f, colChars (st.column) * cw, rh - px);
            if (mod)
            {
                // a rounded, lit outline (heavier while editing); the cell's text stays readable through it
                auto cell = cr.expanded (tk.s (3), 0).withTrimmedTop (tk.s (0.5f));
                juce::Path cp; cp.addRoundedRectangle (cell, tk.s (3));
                g.setColour (tk.accent.withAlpha (0.16f)); g.fillPath (cp);
                const float sw = tk.s (st.editMode ? 2.0f : 1.5f);
                if (! pol) modern::paint::glowStroke (g, cp, st.editMode ? tk.hot : tk.accent, sw, tk.s (3), 0.4f);
                g.setColour (st.editMode ? tk.hot : tk.accent); g.strokePath (cp, juce::PathStrokeType (sw));
            }
            else
            {
            g.setColour (sk.cursor);
            g.fillRect (cr);
            g.setColour (sk.cursorEdge);
            g.drawRect (cr, std::max (1.0f, px * (st.editMode ? 0.75f : 0.4f)));
            }
        }
    }

    // (v0.95) the cursor's track: a wash of its colour down the whole column, edged both sides
    if (st.track >= first && st.track < first + nVis && onlyTrack < 0)
    {
        if (! pol) {
        const float cx = mod ? trackLeft (st.track - first) : lnw + (float) (st.track - first) * tw - cw * 0.5f;
        auto col = juce::Rectangle<float> (cx, headerH(), mod ? tw : tw - cw * 0.5f, rowsArea());
        const auto tc = mod ? trackCol (st.track) : sk.track[st.track % 16];
        g.setColour (tc.withAlpha (mod ? 0.06f : 0.13f)); g.fillRect (col);
        g.setColour (tc.withAlpha (mod ? 0.35f : 0.75f));
        const float edge = std::max (1.0f, px * 0.5f);
        g.fillRect (col.withWidth (edge)); g.fillRect (col.withWidth (edge).withRightX (col.getRight()));
        }
        else
        {
            const auto col = juce::Rectangle<float> (trackLeft (st.track - first), hh, tw, rowsArea());
            const bool rec = playing && st.editMode;
            g.setColour (rec ? modern::polar::col::of (0x4b2233).withAlpha (0.22f) : modern::polar::col::of (0x20313f).withAlpha (0.30f)); g.fillRect (col);
            g.setColour (rec ? modern::polar::col::record.withAlpha (recordOutlineAlpha()) : modern::polar::col::of (0x329bbb).withAlpha (0.28f));
            g.fillRect (col.withWidth (tk.s (2))); g.fillRect (col.withX (col.getRight() - tk.s (rec ? 2 : 1)).withWidth (tk.s (rec ? 2 : 1)));
        }
    }

    // ---- mouse selection
    if (hasSelection())
    {
        const int gpt = groupsPerTrack();
        static const int groupCol[3] = { 0, 3, 6 };
        static const int groupChars[3] = { 6, 3, 3 };
        g.setColour ((mod ? tk.hot : sk.hot).withAlpha (0.28f));
        for (int r = 0; r < visRows; ++r)
        {
            const int l = firstRow + r;
            if (l < sel.l0 || l > sel.l1 || ! selLine (l)) continue;   // (PW.4 C10: the lines between matching entries not highlighted)
            const float y = rowY (l);
            for (int c = sel.c0; c <= sel.c1; ++c)
            {
                const int slot = c / gpt - first, grp = c % gpt;
                if (slot < 0 || slot >= nVis) continue;
                if (sel.instr)
                {
                    // (items 23 + 49) the instrument lane alone: its two digits on each highlighted track
                    if (grp != 0) continue;
                    const float xa = colX (slot, 1) - px * 0.75f;
                    g.fillRect (juce::Rectangle<float> (xa, y, 2 * cw + px * 1.5f, rh));
                    continue;
                }
                // join neighbouring groups so the selection reads as one block
                const float xa = colX (slot, groupCol[grp]) - px * 0.75f;
                const float xb = (c < sel.c1 && (c + 1) / gpt == c / gpt) ? colX (slot, groupCol[grp + 1]) - px * 0.75f
                                                                           : xa + groupChars[grp] * cw + px;
                g.fillRect (juce::Rectangle<float> (xa, y, xb - xa, rh));
            }
        }
        if (sel.instr)
        {
            // (items 23 + 49) two digits wide is narrow: the lane's highlight is also outlined, once per track, so it reads at a glance
            const int lTop = std::max (sel.l0, firstRow), lBot = std::min (sel.l1, firstRow + visRows - 1);
            if (lTop <= lBot)
            {
                g.setColour ((mod ? tk.hot : sk.hot).withAlpha (0.9f));
                for (int t = sel.c0 / gpt; t <= sel.c1 / gpt; ++t)
                {
                    const int slot = t - first;
                    if (slot < 0 || slot >= nVis) continue;
                    const float xa = colX (slot, 1) - px * 0.75f;
                    g.drawRect (juce::Rectangle<float> (xa, rowY (lTop), 2 * cw + px * 1.5f, rowY (lBot) + rh - rowY (lTop)), std::max (1.0f, px * 0.5f));
                }
            }
        }
    }

    // the rows' text, clipped to the rows area
    if (pol)
    {
        namespace P = modern::polar;
        g.setColour (P::col::of (0x465c6f)); g.fillRectList (dots[0]);
        g.setColour (P::col::inst.withAlpha (0.55f)); g.fillRectList (dots[1]); g.setColour (P::col::fx.withAlpha (0.55f)); g.fillRectList (dots[2]);
        const juce::Colour ink[kPolarColours] = { P::col::note, P::col::inst, P::col::fx, P::col::of (0x65798a), P::col::of (0x6f8ba0), P::col::of (0xc1f4ff) };
        for (int k = 0; k < kPolarColours; ++k) { g.setColour (ink[k]); cells[k].draw (g); }
        for (int k = 0; k < kChordColours; ++k) { g.setColour (chordColours::colour (k + 1)); chordCells[k].draw (g); }
        g.setColour (pc (0xffffd58d)); fillCells.draw (g);
    }
    g.setColour (mod ? tk.dim : sk.dim);
    dimText.fill (g);
    g.setColour (mod ? tk.text : sk.text);
    text.fill (g);
    if (! fillText.isEmpty()) { g.setColour (pc (0xffffd58d)); fillText.fill (g); }
    if (! lnAccent.isEmpty()) { g.setColour (tk.accent); lnAccent.fill (g); }
    if (! lnMuted.isEmpty())  { g.setColour (tk.muted); lnMuted.fill (g); }
    for (int k = 0; k < kChordColours; ++k)
        if (! chordText[k].isEmpty()) { g.setColour (chordColours::colour (k + 1)); chordText[k].fill (g); }
    if (! onBar.isEmpty()) { g.setColour (pc (0xff14161a)); onBar.fill (g); }
    for (int k = 0; k < 8; ++k)
    {
        if (! trackText[k].isEmpty()) { g.setColour (trackCol (k)); trackText[k].fill (g); }
        if (! trackFx[k].isEmpty())   { g.setColour (mod ? trackCol (k) : sk.track[k].interpolatedWith (sk.text, 0.45f)); trackFx[k].fill (g); }
    }
    g.restoreState();

    if (mod)
    {
        // ---- the tracks' dividers and their VU meters: segmented, at each track's right (UI-1)
        const float top = hh + tk.s (4), bottom = bounds.getBottom() - helpH - tk.s (8);
        for (int s = 0; s < nVis; ++s)
        {
            const int t = first + s;
            const float x = trackLeft (s);
            if (s > 0) { g.setColour (tk.grid); g.fillRect (juce::Rectangle<float> (x, hh, tk.s (1), bottom - hh + tk.s (4))); }
            const float db = juce::Decibels::gainToDecibels (vu[t], -100.0f);
            const float lvl = juce::jlimit (0.0f, 1.0f, (db + 42.0f) / 39.0f);
            const auto vc = vuColourChoice() == meters::count() - 1 ? trackCol (t) : vuColour (t);
            if (pol) { modern::polar::meter (g, juce::Rectangle<float> (x + tw - tk.s (compact ? 4 : 7), hh + tk.s (1), tk.s (compact ? 2.5f : 4.0f), bounds.getBottom() - helpH - hh - tk.s (2)), tk, lvl, lvl); continue; }
            // (ALL 16: a slimmer meter at the track's edge, so the note and instrument keep their room)
            modern::paint::meter (g, tightTracks() ? juce::Rectangle<float> (x + tw - tk.s (3), top, tk.s (2.5f), bottom - top)
                                     : compact ? juce::Rectangle<float> (x + tw - tk.s (6), top, tk.s (4), bottom - top) : juce::Rectangle<float> (x + tw - tk.s (12), top, tk.s (6), bottom - top), tk, lvl, lvl, vc);
        }
        g.setColour (tk.grid); g.fillRect (juce::Rectangle<float> (trackLeft (0), hh, tk.s (1), bottom - hh + tk.s (4)));
        if (helpH > 0)
        {
            auto hr = bounds.withTop (bounds.getBottom() - helpH).reduced (tk.s (6), tk.s (3));
            if (pol) { g.setColour (modern::polar::col::of (0x1a2530)); g.fillRoundedRectangle (hr, tk.s (3)); g.setColour (modern::polar::col::panelEdge); g.drawRoundedRectangle (hr.reduced (0.5f), tk.s (3), 1.0f); }
            else modern::paint::key (g, hr, tk, {}, false, modern::KeyKind::Normal, {});
            const auto& c = b.at (st.line, st.track);
            const bool second = st.column >= 6;
            const uint8_t cm = second ? c.cmd2 : c.cmd, pa = second ? c.param2 : c.param;
            juce::String help = (cm == 0 && pa == 0)
                ? juce::String ("FX ") + (second ? "2" : "1") + ": TYPE 0-F (CLASSIC) OR G-Z (EXTRA), THEN TWO HEX DIGITS"
                : contextDescribe (st.line, st.track, cm, pa);
            auto f = tk.polar() ? tk.label (modern::polar::css (13)) : tk.label (15);
            while (f.getHeight() > tk.s (9) && juce::GlyphArrangement::getStringWidth (f, help) > hr.getWidth() - tk.s (20)) f = f.withHeight (f.getHeight() * 0.95f);
            modern::paint::text (g, help, hr.reduced (tk.s (10), 0), f, tk.text, juce::Justification::centredLeft);
        }
        if (pol)
        {
            // (PW.7) EDIT: a thin red edge; recording: a clear one
            if (st.editMode) { const bool rec = proc.player.isPlaying(); g.setColour (modern::polar::col::record.withAlpha (rec ? recordOutlineAlpha() : 0.53f)); g.drawRoundedRectangle (bounds.reduced (rec ? 1.0f : 0.5f), rec ? tk.s (3) : 0.0f, rec ? 2.0f : 1.0f); }
            return;
        }
        if (st.editMode)
        {
            // EDIT: the screen's edge lit in the record colour
            auto e = bounds.reduced (tk.s (2));
            juce::Path ep; ep.addRoundedRectangle (e, tk.s (5));
            modern::paint::glowStroke (g, ep, tk.hot, tk.s (2), tk.s (3), 0.35f);
            g.setColour (tk.hot); g.strokePath (ep, juce::PathStrokeType (tk.s (2)));
        }
        if (const auto ro = recordOutlineRect(); ! ro.isEmpty())
        {
            // (item 37, POLAR) the track being recorded: a red outline round its header and column, over everything in it
            const float a = recordOutlineAlpha();
            const auto red = tk.recRim.brighter (0.25f);
            juce::Path rp; rp.addRoundedRectangle (ro, tk.s (6));
            modern::paint::glowStroke (g, rp, red.withAlpha (a), tk.s (3), tk.s (5), 0.5f * a);
            g.setColour (red.withAlpha (a)); g.strokePath (rp, juce::PathStrokeType (tk.s (3)));
        }
        return;
    }
    // ---- per-track VU bars: a segmented column at the right edge of each track
    const float segH = std::max (2.0f, px * 3);
    const float vuTop = hh + px * 2, vuBottom = bounds.getBottom() - px * 2;
    const int segs = std::max (4, (int) ((vuBottom - vuTop) / segH));
    for (int s = 0; s < nVis; ++s)
    {
        const int t = first + s;
        const float x = lnw + s * tw + (st.showFx2 ? 14.4f : 10.4f) * cw;
        const float w = 1.4f * cw;
        // dB scale: -42 dB .. -3 dB fills the column
        const float db = juce::Decibels::gainToDecibels (vu[t], -100.0f);
        const int lit = juce::roundToInt (juce::jlimit (0.0f, 1.0f, (db + 42.0f) / 39.0f) * segs);
        const auto vc = vuColour (t);   // one colour (right-click a meter to change it)
        g.setColour (vc.withAlpha (sk.dark ? 0.16f : 0.12f));
        g.fillRect (x, vuTop, w, vuBottom - vuTop);
        g.setColour (vc);
        for (int k = 0; k < lit; ++k)
        {
            const float yy = vuBottom - (k + 1) * segH;
            g.fillRect (x, yy + 1.0f, w, segH - 2.0f);
        }
    }

    // ---- coloured rules between tracks
    for (int s = 0; s <= nVis; ++s)
    {
        const float x = std::round (lnw + s * tw - cw * 0.75f);
        g.setColour (s == 0 ? sk.rule : sk.track[first + s - 1]);
        g.fillRect (x - line * 0.5f, hh, line * 2.0f, bounds.getHeight() - hh);
    }

    // effect help: what the command under the cursor does, in full-size text
    if (helpH > 0)
    {
        auto hr = bounds.withTop (bounds.getBottom() - helpH);
        g.setColour (Theme::panel);
        g.fillRect (hr);
        Theme::bevel (g, hr.reduced (1.0f), true, std::max (1.0f, Theme::px * 0.5f));
        const auto& c = b.at (st.line, st.track);
        const bool second = st.column >= 6;
        const uint8_t cm = second ? c.cmd2 : c.cmd, pa = second ? c.param2 : c.param;
        juce::String help = (cm == 0 && pa == 0)
            ? juce::String ("FX ") + (second ? "2" : "1") + ": TYPE 0-F (CLASSIC) OR G-Z (EXTRA), THEN TWO HEX DIGITS"
            : contextDescribe (st.line, st.track, cm, pa);
        float hp = Theme::px;
        while (hp > 1.5f && PixelFont::textWidth (help, hp) > hr.getWidth() - Theme::px * 4) hp -= 0.25f;
        PixelFont::drawLeft (g, help, hr.reduced (Theme::px * 2, 0), hp, Theme::ink);
    }

    g.setColour (Theme::ink);
    if (st.editMode) g.drawRect (bounds.reduced (1.0f), std::max (2.0f, px));
    else             g.drawRect (bounds, 1.0f);

}

// (Production Workflow item 9) a track moved to another place - by its name dragged, or MOVE THIS TRACK LEFT / RIGHT
bool PatternEditor::moveTrackTo (int from, int to)
{
    if (proc.player.isPlaying())
    {
        if (onStatus) onStatus ("MOVE TRACK: STOP PLAYBACK FIRST (NOTHING MOVED)");
        return false;
    }
    if (! proc.moveTrack (from, to)) { if (onStatus) onStatus ("TRACK " + juce::String (from + 1) + " STAYS WHERE IT IS"); return false; }
    changed();
    // (each track keeps its Paula channel - its automatic side, its 8CH GRIT partner - so the song plays the same)
    if (onStatus) onStatus ("TRACK " + juce::String (from + 1) + " MOVED TO " + juce::String (to + 1)
                            + " - ITS NOTES, NAME, MIXER, EFFECTS, AUTOMATION AND MODULATION WITH IT; THE SONG PLAYS THE SAME (UNDO PUTS IT BACK)");
    return true;
}

// ---------------------------------------------------------------- refresh
void PatternEditor::tick()
{
    placeArrows();   // (the ▲ ● ▼ column follows the header's size: 4 / 8 tracks, text size)
    bool dirty = false;
    // (item 37) the recording outline: flashing - its column redrawn 15 times a second; shown / moved / gone - redrawn where it was and is
    {
        const auto ro = recordOutlineRect();
        if (ro != lastRecordOutline) { repaint (lastRecordOutline.getSmallestIntegerContainer().expanded (8)); repaint (ro.getSmallestIntegerContainer().expanded (8)); lastRecordOutline = ro; }
        else if (! ro.isEmpty() && recordFlash() && (++recordFlashTick & 3) == 0) repaint (ro.getSmallestIntegerContainer().expanded (8));
    }
    // (item 51) a name scrolling in a header: the header redrawn 30 times a second while it does (one or two names - not all of them)
    if (marqueeShown && (recordFlashTick++ & 1) == 0) repaint (0, 0, getWidth(), (int) std::ceil (headerH()));
    // (stages 10 / 11; item 39) the shared meters as heard now: the track after its strip - the same values as the mixer's strip meters
    const auto hm = proc.heardMeters (meterClock);
    for (int t = 0; t < kMaxTracks; ++t)
    {
        const float lv = hm.track[t];
        const float nv = std::max (lv, vu[t] * 0.906f);   // (60 frames a second)
        if (std::abs (nv - vu[t]) > 0.004f) dirty = true;
        vu[t] = nv < 0.002f ? 0.0f : nv;
    }

    // (a block waiting to play - picked while another plays - stays on screen till it starts)
    const int waiting = proc.player.queuedBlock();
    if (proc.player.isPlaying() && st.follow && ! (waiting >= 0 && waiting == st.block))
    {
        const auto heard = proc.shownPosition();   // (item 55, VDC: FOLLOW goes with the sound)
        const int b = heard.block, l = heard.line;
        // (PW.8 review E01, the owner's BLOCK arrows) block play: the block picked has just taken over in the engine, but the one before is
        // still being heard (the sound card's delay). The view stays on the one picked till it is heard: going back to the old block for that
        // moment counted as picking it, so it was lined up to play again, and the two took turns for ever - the arrows seemed to do nothing
        const bool takingOver = proc.player.getMode() == Player::Mode::Block && b != st.block && proc.player.uiBlock.load() == st.block;
        if (! takingOver && (b != st.block || l != st.line))
        {
            st.block = b; st.line = l;
            if (proc.player.getMode() == Player::Mode::Song) st.seqPos = heard.seqPos;
            const juce::ScopedValueSetter<bool> mine (followMoved, true);
            changed();
        }
    }

    // MIDI notes from the host or a MIDI keyboard (and their releases)
    PaulaProcessor::InputNote in;
    while (proc.popMidiNote (in))
    {
        if (onInputNote && onInputNote (in.note, in.on)) continue;   // (RECORD CHORD on the CHORDS page)
        if (! in.on) { recordRelease (in.note, in.pos); continue; }
        if (! st.editMode) continue;
        recordNote (in.note, in.timeMs, &in.pos);
    }

    const float oldTop = viewTop;
    if (proc.player.isPlaying() && st.follow) updateView (true);
    if (viewTop != oldTop) dirty = true;

    // the play-line marker: redraw whenever the playing line moves (with FOLLOW off, or on
    // silent tracks, nothing else would - the marker looked stuck while the song played on)
    const bool playingNow = proc.player.isPlaying();
    const auto heardNow = proc.shownPosition();   // (item 55, VDC)
    const int playBlockNow = playingNow ? heardNow.block : -1;
    const int playLineNow  = playingNow ? heardNow.line : -1;
    if (playBlockNow != lastPlayBlock || playLineNow != lastPlayLine) dirty = true;
    if (playLineOverride)
    {
        const int o = playLineOverride();
        if (o != lastOverrideLine) { lastOverrideLine = o; dirty = true; }
    }
    lastPlayBlock = playBlockNow; lastPlayLine = playLineNow;

    // note flashes, and the scopes moving: just the header
    bool headerDirty = false;
    for (int t = 0; t < kMaxTracks; ++t)
    {
        const int n = proc.player.uiNotes[t].load (std::memory_order_relaxed);
        if (n != notesSeen[t]) { notesSeen[t] = n; flash[t] = 1.0f; headerDirty = true; }
        else if (flash[t] > 0) { flash[t] = flash[t] < 0.03f ? 0.0f : flash[t] * 0.86f; headerDirty = true; }
    }
    if (scopesShown())
    {
        bool live = false;
        const uint32_t w = proc.player.uiScopeWrite.load (std::memory_order_relaxed);
        for (int t = 0; t < kMaxTracks && ! live; ++t)
            for (int k = 1; k <= 256 && ! live; k += 8)
                live = proc.player.uiScope[t][(w - (uint32_t) k) & (Player::kScopeLen - 1)] != 0.0f;
        if (live || scopeLive) headerDirty = true;   // (once more after it goes quiet: a flat line)
        scopeLive = live;
    }
    if (dirty || st.line != lastDrawnLine || st.block != lastDrawnBlock) { repaint(); ++repaintsAsked; }
    else if (headerDirty) { repaint (0, 0, getWidth(), (int) std::ceil (headerH())); ++headerRepaints; }
    lastDrawnLine = st.line; lastDrawnBlock = st.block;
}

void PatternEditor::openCommandMenu (int line, int track, int group)
{
    if (picker == nullptr)
    {
        picker = std::make_unique<CommandPicker>();
        picker->onPick = [this] (const CommandInfo& c) { applyPickedCommand (c); };
        picker->onLive = [this] (const CommandInfo& c) { applyLiveCommand (c); };   // (PF-012)
        picker->onCancel = [this] { cancelLiveCommand(); closeCommandMenu(); };
        picker->onClose = [this] { liveEditing = false; closeCommandMenu(); };   // (a click outside: what was changed in place stays)
        // over the whole window, so the descriptions have room
        if (auto* top = getParentComponent()) top->addChildComponent (*picker);
        else addChildComponent (*picker);
    }
    if (group == 2 && ! st.showFx2) group = 1;
    pickLine = juce::jlimit (0, blockLines() - 1, line);
    pickTrack = juce::jlimit (0, proc.song.numTracks - 1, track);
    pickGroup = group;
    // the cursor goes to that effect cell
    st.line = pickLine; st.track = pickTrack; st.column = group == 2 ? 6 : 3;
    changed();
    const auto& c = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].at (pickLine, pickTrack);
    placePicker (*picker);
    const int L = pickLine, T = pickTrack;
    picker->nameFor = [this, L, T] (const CommandInfo& ci) { return contextName (L, T, ci.cmd); };
    picker->overviewFor = [this, L, T] (const CommandInfo& ci) { return contextOverview (L, T, ci.cmd); };
    picker->describe = [this, L, T] (uint8_t cm, uint8_t pa) { return contextDescribe (L, T, cm, pa); };
    // (PW.4 C10) SELECT ALL MATCHING FX COMMANDS: when the cell holds a command - every entry of that command in this column, track and block
    {
        const uint8_t cm = group == 2 ? c.cmd2 : c.cmd, pa = group == 2 ? c.param2 : c.param;
        picker->onSelectMatching = (cm != 0 || pa != 0) ? std::function<void()> ([this] { cancelLiveCommand(); closeCommandMenu(); selectAllMatchingSaid(); }) : nullptr;
    }
    picker->partsFor = [this, L, T, group] (const CommandInfo& ci)
    {
        // CHOPPAGE: its own U / S / 9 (a 9 goes with the U in the other effect column)
        const int ins = instrumentAt (L, T);
        const bool chop = ins >= 0 && proc.song.instruments[(size_t) ins].isChoppage();
        int pad = -1;
        const auto& cell = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].at (L, T);
        const uint8_t oc = group == 2 ? cell.cmd : cell.cmd2, op = group == 2 ? cell.param : cell.param2;
        if (oc == cmdLetter ('U') && (op >> 4) >= 1 && (op >> 4) <= 8) pad = (op >> 4) - 1;
        return commandParts (ci, chop, pad);
    };
    picker->examplesFor = [this, L, T, group] (const CommandInfo& ci)
    {
        const int ins = instrumentAt (L, T);
        const bool chop = ins >= 0 && proc.song.instruments[(size_t) ins].isChoppage();
        int pad = -1;
        const auto& cell = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].at (L, T);
        const uint8_t oc = group == 2 ? cell.cmd : cell.cmd2, op = group == 2 ? cell.param : cell.param2;
        if (oc == cmdLetter ('U') && (op >> 4) >= 1 && (op >> 4) <= 8) pad = (op >> 4) - 1;
        if (ci.cmd == kCmdChord)
        {
            // the song's chords (the filled slots): click one to put it in
            std::vector<uint8_t> v;
            for (int i = 1; i < kChordSlots; ++i) if (! proc.song.chords[(size_t) i].empty()) v.push_back ((uint8_t) i);
            if (! v.empty()) return v;
        }
        if (ci.cmd == kCmdBank)
        {
            // (Test Build 4) the TABLE BANK's tables, by name: click one to put it in
            std::vector<uint8_t> v;
            for (int i = 0; i < kBankSlots; ++i) if (proc.song.tableBank[(size_t) i].present()) v.push_back ((uint8_t) (i + 1));
            if (! v.empty()) return v;
        }
        return commandExamples (ci, chop, pad);
    };
    liveEditing = false;
    picker->open (group == 2 ? c.cmd2 : c.cmd, group == 2 ? c.param2 : c.param);
    if (picker->live && onStatus) onStatus ("EDITING THIS COMMAND IN PLACE: EVERY CHANGE IS IN THE PATTERN AT ONCE AND PLAYS ON ITS NEXT TRIGGER - RETURN KEEPS IT, ESC PUTS BACK WHAT WAS THERE");
    if (onStatus) onStatus ("PICK A COMMAND (CLICK, OR ARROWS + ENTER; TYPE ITS LETTER TO JUMP) - ESC CANCELS");
}

// ---------------------------------------------------------------- command context
int PatternEditor::instrumentAt (int line, int track) const
{
    const auto& b = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)];
    for (int l = std::min (line, b.lines - 1); l >= 0; --l)
        if (b.at (l, track).instr > 0) return b.at (l, track).instr - 1;
    return -1;
}

namespace
{
    const uint8_t kKnobCmds[kInstrumentKnobs] = { cmdLetter ('L'), cmdLetter ('Q'), cmdLetter ('H'), cmdLetter ('W') };
    int knobForCmd (uint8_t c) { for (int k = 0; k < kInstrumentKnobs; ++k) if (kKnobCmds[k] == c) return k; return -1; }
    bool sampleOnly (uint8_t c)
    {
        return c == 0x9 || c == cmdLetter ('P') || c == cmdLetter ('S') || c == cmdLetter ('U') || c == cmdLetter ('Z');
    }
}

juce::String PatternEditor::contextName (int line, int track, uint8_t cmd) const
{
    const int ins = instrumentAt (line, track);
    const bool plug = ins >= 0 && proc.song.instruments[(size_t) ins].isPlugin();
    if (ins >= 0 && proc.song.instruments[(size_t) ins].isChoppage() && ! choppageCommandName (cmd).empty()) return "CHOP " + juce::String (choppageCommandName (cmd));
    if (plug && knobForCmd (cmd) >= 0) return "KNOB " + juce::String::charToString ((juce::juce_wchar) commandChar (cmd));
    if (plug && cmd == cmdLetter ('O')) return "MOD WHEEL";
    return {};
}

juce::String PatternEditor::contextOverview (int line, int track, uint8_t cmd) const
{
    const int ins = instrumentAt (line, track);
    const bool plug = ins >= 0 && proc.song.instruments[(size_t) ins].isPlugin();
    if (cmd == cmdLetter ('V') || cmd == cmdLetter ('J'))
    {
        const auto& t = proc.song.mixer.trackAuto[juce::jlimit (0, kMaxTracks - 1, track)][cmd == cmdLetter ('V') ? 0 : 1];
        return t.valid() ? juce::String (t.name) : juce::String ("NOT SET: LEARN IT IN THE MIXER (EFFECT PAGE)");
    }
    if (ins >= 0 && proc.song.instruments[(size_t) ins].isChoppage() && ! choppageOverview (cmd).empty()) return juce::String (choppageOverview (cmd));
    if (plug)
    {
        const int k = knobForCmd (cmd);
        if (k >= 0)
        {
            const auto& t = proc.song.instruments[(size_t) ins].knobs[k];
            return t.param >= 0 ? juce::String (t.name) : juce::String ("NOT SET: LEARN IT ON THE INSTRUMENT'S PAGE (PARAMS)");
        }
        if (cmd == cmdLetter ('O')) return "SENDS THE MOD WHEEL (CC1), 00-FF";
        if (sampleOnly (cmd)) return "NOT USED BY PLUG-IN INSTRUMENTS";
    }
    return {};
}

juce::String PatternEditor::contextDescribe (int line, int track, uint8_t cmd, uint8_t param) const
{
    const juce::String head = juce::String::charToString ((juce::juce_wchar) commandChar (cmd)) + juce::String::toHexString ((int) param).toUpperCase().paddedLeft ('0', 2) + ": ";
    const int pct = juce::roundToInt (param / 255.0 * 100.0);
    if (cmd == kCmdBank && param > 0)
    {
        // (Test Build 4) the bank table by name, or that the slot is empty (the note plays as if there were no &)
        const auto& b = proc.song.tableBank[(size_t) param - 1];
        if (! b.table.used())
            return head + (b.present() ? "BANK TABLE " + juce::String (b.name).toUpperCase() + " HAS NO ROWS YET: NO EFFECT" : juce::String ("BANK SLOT ") + juce::String::toHexString ((int) param).toUpperCase().paddedLeft ('0', 2) + " IS EMPTY: NO EFFECT");
        return head + "BANK TABLE " + (b.name.empty() ? juce::String ("(NO NAME)") : juce::String (b.name).toUpperCase())
                    + (b.category.empty() ? juce::String() : " - " + juce::String (b.category).toUpperCase()) + ", THIS NOTE ONLY";
    }
    const int ins = instrumentAt (line, track);
    const bool plug = ins >= 0 && proc.song.instruments[(size_t) ins].isPlugin();
    if (ins >= 0 && proc.song.instruments[(size_t) ins].isChoppage() && ! choppageCommandName (cmd).empty())
    {
        // 9xx goes with the U beside it (the other effect column)
        int pad = -1;
        const auto& b = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)];
        if (line >= 0 && line < b.lines && track >= 0 && track < proc.song.numTracks)
        {
            const auto& c = b.at (line, track);
            uint8_t u = 0;
            if (c.has (cmdLetter ('U'), u) && (u >> 4) >= 1 && (u >> 4) <= 8) pad = (u >> 4) - 1;
        }
        return juce::String (describeChoppageCommand (cmd, param, pad));
    }
    if (cmd == cmdLetter ('V') || cmd == cmdLetter ('J'))
    {
        const bool a = cmd == cmdLetter ('V');
        const auto& t = proc.song.mixer.trackAuto[juce::jlimit (0, kMaxTracks - 1, track)][a ? 0 : 1];
        if (! t.valid()) return head + "AUTO " + (a ? "A" : "B") + " ISN'T SET - LEARN IT ON AN EFFECT PAGE IN THE MIXER";
        if (t.param == kAutoOnOff) return head + juce::String (t.name) + (param == 0 ? " - OFF" : " - ON");
        return head + juce::String (t.name) + " " + juce::String (pct) + "%";
    }
    if (cmd == kCmdChord)
    {
        // #xy: the slot's chord from the song's table
        const auto& d = proc.song.chords[param];
        juce::String t = head + (param == 0 ? juce::String ("CHORD 00: JUST THE NOTE")
                                            : d.empty() ? "CHORD " + juce::String::toHexString ((int) param).toUpperCase().paddedLeft ('0', 2) + " IS EMPTY - JUST THE NOTE (SET IT ON THE CHORDS PAGE)"
                                                        : "CHORD " + juce::String (d.name) + "  " + juce::String (notesText (d)) + ", HELD"
                                                          + (d.note.empty() ? juce::String() : "  (" + juce::String (d.note) + ")"));
        if (ins >= 0 && ! plug && param != 0) t << "  (A SAMPLE INSTRUMENT: JUST THE NOTE)";
        return t;
    }
    if (plug)
    {
        const int k = knobForCmd (cmd);
        if (k >= 0)
        {
            const auto& t = proc.song.instruments[(size_t) ins].knobs[k];
            if (t.param < 0) return head + "KNOB " + juce::String::charToString ((juce::juce_wchar) commandChar (cmd)) + " ISN'T SET - LEARN IT ON THE INSTRUMENT'S PAGE";
            if (t.param == kAutoOnOff) return head + juce::String (t.name) + (param == 0 ? " - OFF" : " - ON");
            return head + juce::String (t.name) + " " + juce::String (pct) + "%";
        }
        if (cmd == cmdLetter ('O')) return head + "MOD WHEEL " + juce::String (param >> 1);
        if (sampleOnly (cmd)) return head + "NOT USED BY PLUG-IN INSTRUMENTS";
    }
    return juce::String (describeCommand (cmd, param));
}

bool PatternEditor::isChordCell (int line, int track, int group) const
{
    const auto& b = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)];
    if (line < 0 || line >= b.lines || track < 0 || track >= proc.song.numTracks) return false;
    const int ins = instrumentAt (line, track);
    const auto& c = b.at (line, track);
    return (group == 2 ? c.cmd2 : c.cmd) == kCmdChord;
}

void PatternEditor::openChordMenu (int line, int track, int group)
{
    if (picker != nullptr) picker->setVisible (false);
    if (chordPicker == nullptr)
    {
        chordPicker = std::make_unique<ChordPicker>();
        chordPicker->onPick = [this] (int slot) { applyPickedChord (slot); };
        chordPicker->onCancel = [this]
        {
            const bool fromList = chordFromCommandList;
            closeCommandMenu();
            if (fromList && onStatus)
            {
                const auto& c = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].at (pickLine, pickTrack);
                onStatus (contextDescribe (pickLine, pickTrack, kCmdChord, pickGroup == 2 ? c.param2 : c.param) + "  -  RIGHT-CLICK IT TO CHANGE THE CHORD");
            }
        };
        chordPicker->onCommands = [this] { const int l = pickLine, t = pickTrack, g = pickGroup; closeCommandMenu(); openCommandMenu (l, t, g); };
        chordPicker->onEdit = [this]
        {
            const auto& c = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].at (pickLine, pickTrack);
            const int slot = pickGroup == 2 ? c.param2 : c.param;
            closeCommandMenu();
            if (onEditChords) onEditChords (slot);
        };
        // AUDITION: the chord under the mouse / keys, on this cell's note, with the track's instrument
        chordPicker->onAudition = [this] (int slot)
        {
            proc.withLock ([&] { for (int n : pickerNotes) proc.player.jamNoteOff (n); });
            pickerNotes.clear();
            if (slot <= 0) return;
            const auto& blk = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)];
            int root = 0;
            for (int l = pickLine; l >= 0 && root == 0; --l)   // (the cell's note, or the last one above it)
                if (const int n = blk.at (l, pickTrack).note; n >= 1 && n <= (int) kNoteMax) root = n;
            if (root == 0) root = 37;   // C-3
            int ins = instrumentAt (pickLine, pickTrack);
            if (ins < 0) ins = st.instrument;
            const auto& d = proc.song.chords[(size_t) slot];
            for (int i = 0; i < d.count; ++i)
                if (const int n = root + d.notes[(size_t) i]; n >= 1 && n <= (int) kNoteMax) pickerNotes.push_back (n);
            proc.withLock ([&] { for (int n : pickerNotes) proc.player.jamNoteOn (n, ins); });
        };
        if (auto* top = getParentComponent()) top->addChildComponent (*chordPicker);
        else addChildComponent (*chordPicker);
    }
    chordPicker->audition = prv::prefs().getBoolValue ("chordAudition", true);
    if (group == 2 && ! st.showFx2) group = 1;
    pickLine = juce::jlimit (0, blockLines() - 1, line);
    pickTrack = juce::jlimit (0, proc.song.numTracks - 1, track);
    pickGroup = group;
    st.line = pickLine; st.track = pickTrack; st.column = group == 2 ? 6 : 3;
    changed();
    const auto& c = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].at (pickLine, pickTrack);
    placePicker (*chordPicker);
    chordPicker->open (proc.song.chords, group == 2 ? c.param2 : c.param);
    if (onStatus) onStatus (proc.song.chordsLegacy ? juce::String ("AN OLD SONG: 0XY ARE INTERVALS - CONVERT ON THE CHORDS PAGE")
                                                   : juce::String ("PICK A CHORD (TYPE ITS SLOT TO JUMP) - ESC CANCELS"));
}

void PatternEditor::applyPickedChord (int slot)
{
    chordFromCommandList = false;
    const int blk = proc.song.safeBlock (st.block);
    pushUndo (blk, "CHORD " + juce::String::toHexString (slot).toUpperCase().paddedLeft ('0', 2));
    proc.withLock ([&]
    {
        auto& c = proc.song.blocks[(size_t) blk].at (pickLine, pickTrack);
        if (pickGroup == 2) { c.cmd2 = kCmdChord; c.param2 = (uint8_t) slot; }
        else { c.cmd = kCmdChord; c.param = (uint8_t) slot; }
    });
    closeCommandMenu();
    st.line = pickLine; st.track = pickTrack;
    st.column = pickGroup == 2 ? 7 : 4;
    changed();
    if (onStatus) onStatus (contextDescribe (pickLine, pickTrack, kCmdChord, (uint8_t) slot));
}

void PatternEditor::placePicker (juce::Component& pk)
{
    // across the window, from the top of the pattern down
    const float px = Theme::px;
    auto* parent = pk.getParentComponent();
    if (parent != this && PixelFont::polar && modern::live().polar())
    {
        // (PW.7) the approved window: over the whole app, saying where the command goes
        const auto at = "TRK " + juce::String (pickTrack + 1).paddedLeft ('0', 2) + " / ROW " + juce::String::toHexString (pickLine).toUpperCase().paddedLeft ('0', 2) + (pickGroup == 2 ? " / FX2" : " / FX");
        if (auto* c = dynamic_cast<CommandPicker*> (&pk)) c->place = at;
        if (auto* c = dynamic_cast<ChordPicker*> (&pk)) c->place = at;
        pk.setBounds (parent->getLocalBounds()); return;
    }
    juce::Rectangle<int> r = parent == this ? getLocalBounds() : parent->getLocalBounds().withTop (getY()).withBottom (getBottom());
    r = r.reduced ((int) (px * 3));
    const int want = (int) (px * PixelFont::kCellW * 100 + px * 16);   // (v1.01: the list and the builder side by side)
    r = r.withSizeKeepingCentre (std::min (r.getWidth(), want), r.getHeight());
    pk.setBounds (r);
}

void PatternEditor::closeCommandMenu()
{
    chordFromCommandList = false;
    if (picker != nullptr) picker->setVisible (false);
    if (chordPicker != nullptr) chordPicker->setVisible (false);
    grabKeyboardFocus();
    repaint();
}

void PatternEditor::applyPickedCommand (const CommandInfo& info)
{
    const int blk = proc.song.safeBlock (st.block);
    const auto& cur = proc.song.blocks[(size_t) blk].at (pickLine, pickTrack);
    const uint8_t oldCmd = pickGroup == 2 ? cur.cmd2 : cur.cmd, oldParam = pickGroup == 2 ? cur.param2 : cur.param;
    // the value built in the list (it starts from the one already in the cell when it's the same command)
    const uint8_t param = info.param;
    juce::ignoreUnused (oldCmd, oldParam);
    if (info.cmd == kCmdChord)
    {
        // # CHORD: the cell becomes #xy (the slot already there, else the first filled one), then the chord list
        // (an example clicked on the card: that chord, straight in)
        if (picker != nullptr && picker->fromExample && info.param > 0 && info.param < kChordSlots && ! proc.song.chords[(size_t) info.param].empty())
        {
            pushUndo (blk, "COMMAND # CHORD");
            proc.withLock ([&]
            {
                auto& c = proc.song.blocks[(size_t) blk].at (pickLine, pickTrack);
                if (pickGroup == 2) { c.cmd2 = kCmdChord; c.param2 = info.param; } else { c.cmd = kCmdChord; c.param = info.param; }
            });
            closeCommandMenu();
            changed();
            if (onStatus) onStatus (contextDescribe (pickLine, pickTrack, kCmdChord, info.param));
            return;
        }
        uint8_t slot = oldCmd == kCmdChord ? oldParam : 0;
        for (int i = 1; i < kChordSlots && slot == 0; ++i) if (! proc.song.chords[(size_t) i].empty()) slot = (uint8_t) i;
        pushUndo (blk, "COMMAND # CHORD");
        proc.withLock ([&]
        {
            auto& c = proc.song.blocks[(size_t) blk].at (pickLine, pickTrack);
            if (pickGroup == 2) { c.cmd2 = kCmdChord; c.param2 = slot; } else { c.cmd = kCmdChord; c.param = slot; }
        });
        const int l = pickLine, t = pickTrack, g = pickGroup;
        closeCommandMenu();
        openChordMenu (l, t, g);
        chordFromCommandList = true;
        return;
    }
    if (info.cmd == kCmdDub) ensureDubEcho();
    if (! liveEditing) pushUndo (blk, "COMMAND " + juce::String (info.code) + " " + juce::String (info.name));   // (edited in place: its undo step is already there)
    liveEditing = false;
    proc.withLock ([&]
    {
        auto& c = proc.song.blocks[(size_t) blk].at (pickLine, pickTrack);
        if (pickGroup == 2) { c.cmd2 = info.cmd; c.param2 = param; }
        else { c.cmd = info.cmd; c.param = param; }
    });
    closeCommandMenu();
    // the cursor sits on the value, ready to type over it (on the low digit for Exy)
    st.line = pickLine; st.track = pickTrack;
    st.column = (pickGroup == 2 ? 7 : 4) + (info.extended ? 1 : 0);
    changed();
    if (onStatus) onStatus (contextDescribe (pickLine, pickTrack, info.cmd, param) + "  -  TYPE HEX TO CHANGE THE VALUE");
}

// (PF-012) REAL-TIME FX EDITING. The command window, opened on a cell that already holds a command, writes every change
// straight into that cell (either effect column), under the song lock, as whole bytes: the player reads the cell when the
// line next plays, so the change is heard on the command's next trigger with the block or song still playing and the
// window still open. The whole visit is one undo step; Esc puts back what the cell held.
void PatternEditor::applyLiveCommand (const CommandInfo& info)
{
    const int blk = proc.song.safeBlock (st.block);
    if (pickLine < 0 || pickLine >= proc.song.blocks[(size_t) blk].lines || info.cmd == kCmdChord) return;
    const auto& cur = proc.song.blocks[(size_t) blk].at (pickLine, pickTrack);
    const uint8_t oldCmd = pickGroup == 2 ? cur.cmd2 : cur.cmd, oldParam = pickGroup == 2 ? cur.param2 : cur.param;
    if (oldCmd == info.cmd && oldParam == info.param) return;
    if (! liveEditing)
    {
        liveEditing = true; liveBlock = blk; liveCmd = oldCmd; liveParam = oldParam;
        pushUndo (blk, "EDIT COMMAND " + juce::String (info.code) + " " + juce::String (info.name));
    }
    if (info.cmd == kCmdDub) ensureDubEcho();
    proc.withLock ([&]
    {
        auto& c = proc.song.blocks[(size_t) blk].at (pickLine, pickTrack);
        if (pickGroup == 2) { c.cmd2 = info.cmd; c.param2 = info.param; } else { c.cmd = info.cmd; c.param = info.param; }
    });
    repaint();
    if (onStatus) onStatus (contextDescribe (pickLine, pickTrack, info.cmd, info.param) + "  -  IN THE PATTERN NOW (PLAYS ON ITS NEXT TRIGGER)");
}

void PatternEditor::cancelLiveCommand()
{
    if (! liveEditing) return;
    liveEditing = false;
    if (liveBlock < (int) proc.song.blocks.size() && pickLine < proc.song.blocks[(size_t) liveBlock].lines)
        proc.withLock ([&]
        {
            auto& c = proc.song.blocks[(size_t) liveBlock].at (pickLine, pickTrack);
            if (pickGroup == 2) { c.cmd2 = liveCmd; c.param2 = liveParam; } else { c.cmd = liveCmd; c.param = liveParam; }
        });
    if (onStatus) onStatus ("COMMAND AS IT WAS");
    changed();
}

void PatternEditor::changed()
{
    repaint();
    if (onStateChanged) onStateChanged();
}

// ---------------------------------------------------------------- mouse
void PatternEditor::mouseDown (const juce::MouseEvent& e)
{
    grabKeyboardFocus();
    scrollDragging = false;
    if (! e.mods.isPopupMenu() && scrollBarRect().expanded (3.0f, 0.0f).contains (e.position)) { scrollDragging = true; scrollBarTo (e.position.y); return; }   // (PF-004)
    // hit-test against the view as it's shown (the cursor may have moved since the last paint)
    if (! (proc.player.isPlaying() && st.follow)) updateView (false);
    wantMargin = false;
    lastDragPos = e.position;
    panDragTrack = -1;
    const float px = fontPx();
    const float hh = headerH();
    const int nVis = visibleTracks();
    const int first = firstTrack();

    loopDragFrom = -1;
    trackDragFrom = trackDragTo = -1; trackDragging = false;
    if (onlyTrack >= 0 && (e.position.y < hh || e.position.x < lineNumW() - px * PixelFont::kCellW * 0.75f)) { grabKeyboardFocus(); return; }   // (one track: no mute / pan / block number / loop marking)
    if (isModern() && pageReadout().contains (e.position) && proc.song.numTracks > visibleTracks()) { showOtherHalf(); return; }   // (D4: the next page of tracks)
    if (cornerRect().contains (e.position)) { askBlockNumber(); return; }
    const int slot = slotAt (e.position.x);
    if (e.position.y < hh)
    {
        if (! isModern() && slot >= 0 && slot < nVis && e.position.y > headerRect (slot).getCentreY() && e.position.y < tabH())
        {
            // pan row (the scopes under it mute / solo, like the name): drag to pan, double-click for automatic (Amiga) panning
            // (PG-018: the retro skins only - MUTATOR and POLAR pan in the mixer; a click there selects the track, like the name)
            panDragTrack = first + slot;
            setPanFromX (panDragTrack, e.position.x);
            return;
        }
        // (PG-008) a click on the track's name selects the track; it no longer mutes it. Mute and solo: the M and S keys in
        // the modern skins' header; in the retro skins the scopes under the name (click: mute, right-click or Alt: solo),
        // and the mixer's MUTE / SOLO in every skin.
        if (slot >= 0 && slot < nVis && e.position.y < tabH()
            && ! (isModern() && (muteRect (slot).contains (e.position) || soloRect (slot).contains (e.position))))
        {
            st.track = first + slot;
            // (Production Workflow item 9) and, dragged sideways, the track goes to another place
            if (! e.mods.isPopupMenu()) trackDragFrom = trackDragTo = first + slot;
            grabKeyboardFocus();
            changed();
            return;
        }
        if (slot >= 0 && slot < nVis)
        {
            // (mixer stage 9) MUTE and SOLO kept apart (MuteSolo.h): SOLO is that track alone (again: no solo), CMD / CTRL adds or removes
            // it; its groups and the master stay heard; leaving SOLO brings the MUTEs back as they were
            if (e.mods.isRightButtonDown() || e.mods.isAltDown() || (isModern() && soloRect (slot).contains (e.position)))
                proc.muteSolo.toggleTrackSolo (first + slot, e.mods.isCommandDown() || e.mods.isCtrlDown());
            else proc.muteSolo.toggleMute (first + slot);
            proc.applyMuteSolo();
            repaint();
        }
        return;
    }

    const int l = juce::jlimit (0, blockLines() - 1, lineAtY (e.position.y));
    if (e.position.x < trackLeft (0))
    {
        // line numbers: drag marks a loop; shift+click loops from the cursor line to here
        if (e.mods.isShiftDown()) { setLoopRange (st.line, l); return; }
        loopDragFrom = l;   // (the view stays put)
        return;
    }
    if (e.mods.isPopupMenu() && isOnVu (e.position) && onVuMenu) { onVuMenu(); return; }
    int line = 0, track = 0, column = 0;
    if (! cellAt (e.position, line, track, column)) return;
    if (e.mods.isPopupMenu())
    {
        // right-click inside the highlighted area: what to do with it (bounce...)
        const int gpt = groupsPerTrack(), c = track * gpt + std::min (groupOfColumn (column), gpt - 1);
        if (hasSelection() && sel.instr && line >= sel.l0 && line <= sel.l1 && c >= sel.c0 && c <= sel.c1 && onInstrumentSelectionMenu)
        {
            onInstrumentSelectionMenu (line, track);   // (items 23 + 49: CHANGE INSTRUMENT... first)
            return;
        }
        if (hasSelection() && line >= sel.l0 && line <= sel.l1 && selLine (line) && c >= sel.c0 && c <= sel.c1 && onSelectionMenu)
        {
            onSelectionMenu (line, track, groupOfColumn (column) == 2 ? 2 : 1);
            return;
        }
        // right-click on the note column: the track / line menu
        if (groupOfColumn (column) == 0)
        {
            st.line = line; st.track = track; st.column = 0;
            changed();
            juce::Component::SafePointer<PatternEditor> safe (this);
            auto act = [safe] (std::function<void (PatternEditor&)> f) { return [safe, f] { if (safe != nullptr) f (*safe); }; };
            const auto title = "TRACK " + juce::String (track + 1) + ", LINE " + juce::String (line).paddedLeft ('0', 3);
            std::vector<MenuItem> items {
                { "COPY TRACK", act ([] (PatternEditor& p) { p.copyTrack (false); p.lastCopy = LastCopy::Track; }) },
                { "CUT TRACK", act ([] (PatternEditor& p) { p.copyTrack (true); p.lastCopy = LastCopy::Track; }) },
                { "PASTE TRACK", act ([] (PatternEditor& p) { p.pasteTrack(); }) } };
            // (Production Workflow item 9) the track to another place, everything with it (or drag its name)
            if (track > 0) items.push_back ({ "MOVE THIS TRACK LEFT (EVERYTHING WITH IT)", act ([track] (PatternEditor& p) { p.moveTrackTo (track, track - 1); }) });
            if (track < proc.song.numTracks - 1) items.push_back ({ "MOVE THIS TRACK RIGHT (EVERYTHING WITH IT)", act ([track] (PatternEditor& p) { p.moveTrackTo (track, track + 1); }) });
            // (item 24) the note here muted / unmuted
            if (const auto& here = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].at (line, track); here.muted() || (here.note > 0 && here.note <= kNoteMax))
                items.push_back ({ here.muted() ? "UNMUTE THIS NOTE (CMD+SHIFT+U)" : "MUTE THIS NOTE (CMD+SHIFT+U - IT PLAYS NOTHING, NOR ITS COMMANDS)", act ([] (PatternEditor& p) { p.clearSelection(); p.muteNotes(); }) });
            for (auto& it : std::vector<MenuItem> {
                { "FILL DOWN FROM HERE... (THE NOTE EVERY n LINES, OR FADE / ALTERNATE AN EFFECT COLUMN)", act ([] (PatternEditor& p) { p.clearSelection(); p.showFillMenu(); }) },
                { proc.song.numTracks < kMaxTracks ? "ADD A TRACK / TAKE ONE AWAY..." : "TAKE A TRACK AWAY...", act ([] (PatternEditor& p) { p.showTracksMenu(); }) },
                { "CLEAR THIS LINE", act ([] (PatternEditor& p)
                    {
                        const int blk = p.proc.song.safeBlock (p.st.block);
                        p.pushUndo (blk, "CLEAR LINE");
                        p.proc.withLock ([&] { p.proc.song.blocks[(size_t) blk].at (p.st.line, p.st.track) = Cell {}; });
                        p.changed();
                    }) },
                { "INSERT A LINE", act ([] (PatternEditor& p) { p.insertLine(); }) },
                { "DELETE THE LINE", act ([] (PatternEditor& p) { p.deleteLine(); }) },
                { "CLEAR BLOCK...", act ([] (PatternEditor& p) { if (p.onClearBlock) p.onClearBlock(); }) },   // (Production Workflow item 20)
                { "EFFECT COMMANDS...", act ([line, track] (PatternEditor& p) { p.openCommandMenu (line, track, 1); }) },
                { "VU METER COLOUR...", act ([] (PatternEditor& p) { if (p.onVuMenu) p.onVuMenu(); }) },
                { "SPECTRUM COLOUR...", act ([] (PatternEditor& p) { if (p.onSpectrumMenu) p.onSpectrumMenu(); }) } })
                items.push_back (std::move (it));
            showMenu (title, std::move (items));
            return;
        }
        // right-click: a chord from the song's table (a chord cell), else an effect command from a list (FX2 when clicked there)
        const int group = groupOfColumn (column) == 2 ? 2 : 1;
        if (groupOfColumn (column) > 0 && isChordCell (line, track, group)) openChordMenu (line, track, group);   // (a #xy cell)
        else openCommandMenu (line, track, group);
        return;
    }
    // AUTO INST on: clicking a note (or its commands) picks its instrument in the list (FOLLOW INSTRUMENT as it was).
    // Off (the default, D13): only a click on the instrument number (columns 1-2) picks it - C-3 07: C-3 no, 07 instrument 07
    if (onFollowInstrument)
    {
        const bool onNumber = column == 1 || column == 2;
        const int ins = followInstrument() ? followInstrumentAt (line, track) : onNumber ? numberInstrumentAt (line, track) : -1;
        if (ins >= 0) onFollowInstrument (ins);
    }
    // (v0.79) ALT+DRAG: move the highlighted notes - or just the note clicked - somewhere else; ALT+SHIFT+DRAG copies
    if (e.mods.isAltDown() && ! e.mods.isCommandDown())
    {
        const int gpt = groupsPerTrack(), c = track * gpt + std::min (groupOfColumn (column), gpt - 1);
        if (! (hasSelection() && line >= sel.l0 && line <= sel.l1 && selLine (line) && c >= sel.c0 && c <= sel.c1))
        {
            const auto& cell = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].at (line, track);
            if (cell.note == 0 && cell.instr == 0 && cell.cmd == 0 && cell.param == 0 && cell.cmd2 == 0 && cell.param2 == 0)
            {
                if (onStatus) onStatus ("ALT+DRAG MOVES NOTES: CLICK ON ONE (OR INSIDE A HIGHLIGHT) - ALT+SHIFT+DRAG COPIES");
                return;
            }
            selectRange (line, line, track, 0, track, gpt - 1);   // (the whole of that track's line: note and effects)
        }
        moveFrom = sel;
        moveDragging = true; moveCopy = e.mods.isShiftDown();
        moveDL = moveDT = 0;
        downLine = line; downTrack = track;
        setMouseCursor (moveCopy ? juce::MouseCursor::CopyingCursor : juce::MouseCursor::DraggingHandCursor);
        return;
    }
    if (e.mods.isShiftDown())
    {
        // shift+click: select from the cursor to here (items 23 + 49: from the instrument numbers to the instrument numbers - that lane alone)
        selectRange (st.line, line, st.track, groupOfColumn (st.column), track, groupOfColumn (column));
        if ((st.column == 1 || st.column == 2) && (column == 1 || column == 2)) { sel.instr = true; repaint(); }
        return;
    }
    // a click moves the cursor; a drag selects (decided on mouse up / first drag)
    downInGrid = true; selDragging = false;
    downLine = line; downTrack = track; downColumn = column;
}

bool PatternEditor::cellAt (juce::Point<float> p, int& line, int& track, int& column) const
{
    const float px = fontPx();
    const int slot = slotAt (p.x);
    if (slot < 0 || slot >= visibleTracks() || p.y < headerH()) return false;
    line = juce::jlimit (0, blockLines() - 1, lineAtY (p.y));
    track = firstTrack() + slot;
    if (polarCells())
    {
        // (the column whose place is nearest: a click anywhere in a cell takes its first digit, or the digit under it)
        column = 0;
        const float cw = px * PixelFont::kCellW;
        for (int k = cellGroups() - 1; k >= 0; --k)
            if (const auto a = cellArea (slot, k); p.x >= a.getX() || k == 0)
            {
                static const int firstCol[4] = { 0, 1, 3, 6 }, digits[4] = { 1, 2, 3, 3 };
                column = std::min (numColumns() - 1, firstCol[k] + (k == 0 ? 0 : juce::jlimit (0, digits[k] - 1, (int) std::floor ((p.x - colX (slot, firstCol[k])) / cw))));
                break;
            }
        return true;
    }
    const float rel = p.x - colX (slot, 0);
    const int ch = (int) std::floor (rel / (px * PixelFont::kCellW));
    column = 0;
    for (int c = numColumns() - 1; c >= 0; --c) if (ch >= kColOffset[c]) { column = c; break; }
    return true;
}

void PatternEditor::mouseUp (const juce::MouseEvent&)
{
    if (scrollDragging) { scrollDragging = false; return; }
    if (trackDragFrom >= 0)
    {
        const int from = trackDragFrom, to = trackDragTo;
        const bool dragged = trackDragging;
        trackDragFrom = trackDragTo = -1; trackDragging = false;
        repaint();
        if (dragged && to != from) moveTrackTo (from, to);
        else if (dragged && onStatus) onStatus ("TRACK " + juce::String (from + 1) + " STAYS WHERE IT IS");
        return;
    }
    edgeScroll.stop();
    if (moveDragging) { finishMove(); return; }
    if (downInGrid && ! selDragging)
    {
        // plain click: move the cursor there and drop any selection
        clearSelection();
        if (! (proc.player.isPlaying() && st.follow)) st.line = downLine;
        st.track = downTrack;
        st.column = downColumn;
        changed();
    }
    downInGrid = selDragging = false;
}

void PatternEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (scrollDragging) { scrollBarTo (e.position.y); return; }
    if (panDragTrack >= 0) { setPanFromX (panDragTrack, e.position.x); return; }
    if (trackDragFrom >= 0)
    {
        // (Production Workflow item 9) the place the dragged track would go: the shown track under the pointer
        if (! trackDragging && std::abs (e.getDistanceFromDragStartX()) <= 6) return;
        trackDragging = true;
        const int nVis = visibleTracks(), first = firstTrack();
        const float x = juce::jlimit (lineNumW(), lineNumW() + trackW() * nVis - 1.0f, e.position.x);
        const int slot = juce::jlimit (0, nVis - 1, slotAt (x));
        trackDragTo = juce::jlimit (0, proc.song.numTracks - 1, first + slot);
        if (onStatus)
            onStatus (trackDragTo == trackDragFrom ? "MOVE TRACK " + juce::String (trackDragFrom + 1) + ": DRAG IT LEFT OR RIGHT - ESC CANCELS"
                                                   : "MOVE TRACK " + juce::String (trackDragFrom + 1) + " TO " + juce::String (trackDragTo + 1)
                                                     + " - LET GO TO PUT IT THERE (ESC CANCELS)");
        repaint();
        return;
    }
    if (moveDragging)
    {
        // where the notes would land: whole lines, whole tracks, kept inside the block
        auto p = e.position;
        p.x = juce::jlimit (lineNumW(), lineNumW() + trackW() * visibleTracks() - 1.0f, p.x);
        p.y = juce::jlimit (headerH() + 1.0f, (float) getHeight() - helpReserve() - 1.0f, p.y);
        int line = 0, track = 0, column = 0;
        if (! cellAt (p, line, track, column)) return;
        const int gpt = groupsPerTrack();
        moveDL = juce::jlimit (-moveFrom.l0, blockLines() - 1 - moveFrom.l1, line - downLine);
        moveDT = juce::jlimit (-(moveFrom.c0 / gpt), proc.song.numTracks - 1 - moveFrom.c1 / gpt, track - downTrack);
        sel = moveFrom;
        sel.l0 += moveDL; sel.l1 += moveDL; sel.c0 += moveDT * gpt; sel.c1 += moveDT * gpt;
        if (onStatus) onStatus (juce::String (moveCopy ? "COPY" : "MOVE") + " BY " + juce::String (moveDL) + (std::abs (moveDL) == 1 ? " LINE" : " LINES")
                                + (moveDT != 0 ? ", " + juce::String (moveDT) + (std::abs (moveDT) == 1 ? " TRACK" : " TRACKS") : juce::String())
                                + " - LET GO TO PUT THEM THERE");
        repaint();
        return;
    }
    if (e.getDistanceFromDragStart() <= 3 && ! selDragging) return;
    if (downInGrid) selDragging = true;
    if (! selDragging && loopDragFrom < 0) return;
    lastDragPos = e.position;
    applyDrag (e.position);
    // held past the top or bottom: scroll at a steady pace (faster further out)
    const float top = headerH() + rowH() * 0.5f, bottom = (float) getHeight() - helpReserve() - rowH() * 0.5f;
    const float over = e.position.y < top ? e.position.y - top : (e.position.y > bottom ? e.position.y - bottom : 0.0f);
    edgeScroll.update (over, rowH());
}

void PatternEditor::applyDrag (juce::Point<float> pos)
{
    const float top = headerH(), bottom = (float) getHeight() - helpReserve();
    auto p = pos;
    p.y = juce::jlimit (top + 1.0f, bottom - 1.0f, p.y);
    if (loopDragFrom >= 0)
    {
        const int l = juce::jlimit (0, blockLines() - 1, lineAtY (p.y));
        setLoopRange (loopDragFrom, l);
    }
    if (downInGrid && selDragging)
    {
        p.x = juce::jlimit (lineNumW(), lineNumW() + trackW() * visibleTracks() - 1.0f, p.x);
        int line = 0, track = 0, column = 0;
        if (cellAt (p, line, track, column))
        {
            selectRange (downLine, line, downTrack, groupOfColumn (downColumn), track, groupOfColumn (column));
            // (items 23 + 49) a drag that starts and stays in the instrument numbers highlights that lane alone
            if ((downColumn == 1 || downColumn == 2) && (column == 1 || column == 2)) { sel.instr = true; repaint(); }
        }
    }
}

// ---------------------------------------------------------------- selection
bool PatternEditor::hasSelection() const { return sel.block >= 0 && sel.block == proc.song.safeBlock (st.block); }

bool PatternEditor::cursorHasNote() const
{
    const auto& c = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].at (st.line, st.track);
    return c.instr != 0 || (c.note > 0 && c.note <= kNoteMax);
}
void PatternEditor::highlightCursorCell()
{
    if (st.column == 1 || st.column == 2) selectInstrumentRange (st.line, st.line, st.track, st.track);
    else selectRange (st.line, st.line, st.track, 0, st.track, 0);
}

bool PatternEditor::selectionArea (int& block, int& line0, int& line1, int& track0, int& track1) const
{
    if (! hasSelection()) return false;
    const int gpt = groupsPerTrack();
    block = sel.block; line0 = sel.l0; line1 = sel.l1; track0 = sel.c0 / gpt; track1 = sel.c1 / gpt;
    return true;
}

void PatternEditor::selectRange (int line0, int line1, int track0, int group0, int track1, int group1)
{
    const int gpt = groupsPerTrack();
    const int lines = blockLines();
    sel.block = proc.song.safeBlock (st.block);
    sel.l0 = juce::jlimit (0, lines - 1, std::min (line0, line1));
    sel.l1 = juce::jlimit (0, lines - 1, std::max (line0, line1));
    const int a = track0 * gpt + std::min (group0, gpt - 1), b = track1 * gpt + std::min (group1, gpt - 1);
    sel.c0 = std::max (0, std::min (a, b));
    sel.c1 = std::min (proc.song.numTracks * gpt - 1, std::max (a, b));
    sel.instr = false;
    sel.lineOn.clear();
    repaint();
}

void PatternEditor::clearSelection() { if (sel.block >= 0) { sel.block = -1; sel.lineOn.clear(); repaint(); } }

void PatternEditor::selectAllMatchingSaid()
{
    const int col = st.column;
    const auto& c = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].at (st.line, st.track);
    const uint8_t cm = col <= 5 ? c.cmd : c.cmd2;
    const int n = selectMatchingCommands();
    if (onStatus)
        onStatus (n > 0 ? "SELECTED ALL " + juce::String (n) + " " + juce::String::charToString ((juce::juce_wchar) commandChar (cm)) + "XX IN " + (col <= 5 ? "FX1" : "FX2")
                          + " OF TRACK " + juce::String (st.track + 1) + " IN THIS BLOCK - COPY, CUT, DELETE AND FILL TOUCH THOSE ALONE"
                        : juce::String ("NOTHING TO MATCH - PUT THE CURSOR ON AN EFFECT COMMAND"));
}

// (PW.4 C10) SELECT ALL MATCHING FX COMMANDS
int PatternEditor::selectMatchingCommands()
{
    if (st.column < 3) return 0;
    const int fx = st.column <= 5 ? 0 : 1;
    const int blk = proc.song.safeBlock (st.block);
    const auto& b = proc.song.blocks[(size_t) blk];
    const auto& here = b.at (st.line, st.track);
    const uint8_t want = fx == 0 ? here.cmd : here.cmd2;
    const uint8_t wantP = fx == 0 ? here.param : here.param2;
    if (want == 0 && wantP == 0) return 0;   // (an empty entry: nothing to match)
    int first = -1, last = -1, n = 0;
    for (int l = 0; l < b.lines; ++l)
    {
        const auto& c = b.at (l, st.track);
        const uint8_t cm = fx == 0 ? c.cmd : c.cmd2, pa = fx == 0 ? c.param : c.param2;
        if (cm == want && (cm != 0 || pa != 0)) { if (first < 0) first = l; last = l; ++n; }
    }
    if (n == 0) return 0;
    selectRange (first, last, st.track, 1 + fx, st.track, 1 + fx);
    sel.lineOn.assign ((size_t) (last - first + 1), 0);
    for (int l = first; l <= last; ++l)
    {
        const auto& c = b.at (l, st.track);
        const uint8_t cm = fx == 0 ? c.cmd : c.cmd2, pa = fx == 0 ? c.param : c.param2;
        if (cm == want && (cm != 0 || pa != 0)) sel.lineOn[(size_t) (l - first)] = 1;
    }
    if (n == last - first + 1) sel.lineOn.clear();   // (every line between: an ordinary highlight)
    repaint();
    return n;
}

void PatternEditor::selectAll()
{
    selectRange (0, blockLines() - 1, 0, 0, proc.song.numTracks - 1, groupsPerTrack() - 1);
}

template <typename Fn> void PatternEditor::forEachSelected (Fn&& fn) const
{
    const int gpt = groupsPerTrack();
    for (int l = sel.l0; l <= sel.l1; ++l)
        if (selLine (l))   // (PW.4 C10: a highlight of the matching entries alone - the lines between untouched)
        for (int c = sel.c0; c <= sel.c1; ++c)
            if (const int g = selGroup (c); g >= 0) fn (l, c / gpt, g);   // (items 23 + 49: the instrument lane - its numbers alone, group 3)
}

namespace
{
    // groups: 0 note + instrument, 1 FX1, 2 FX2, 3 the instrument number alone (items 23 + 49)
    void clearGroup (Cell& c, int g)
    {
        if (g == 0) { c.note = 0; c.instr = 0; }
        else if (g == 1) { c.cmd = 0; c.param = 0; }
        else if (g == 3) c.instr = 0;
        else { c.cmd2 = 0; c.param2 = 0; }
    }
    void copyGroup (Cell& to, const Cell& from, int g)
    {
        if (g == 0) { to.note = from.note; to.instr = from.instr; }
        else if (g == 1) { to.cmd = from.cmd; to.param = from.param; }
        else if (g == 3) to.instr = from.instr;
        else { to.cmd2 = from.cmd2; to.param2 = from.param2; }
    }
}

// (Production Workflow items 23 + 49, PF-041) the instrument lane, and changing / transposing what's highlighted
void PatternEditor::selectInstrumentRange (int line0, int line1, int track0, int track1)
{
    selectRange (line0, line1, track0, 0, track1, 0);
    sel.instr = true;
    repaint();
}

int PatternEditor::selectedInstrument() const
{
    if (! hasSelection()) return -1;
    const auto& b = proc.song.blocks[(size_t) sel.block];
    int found = -1;
    bool several = false;
    forEachSelected ([&] (int l, int t, int g)
    {
        if (g != 0 && g != 3) return;
        const int i = b.at (l, t).instr;
        if (i == 0) return;
        if (found < 0) found = i - 1; else if (found != i - 1) several = true;
    });
    return several ? -1 : found;
}

int PatternEditor::setSelectedInstrument (int instrument)
{
    if (! hasSelection() || instrument < 0 || instrument >= kMaxInstruments) return 0;
    const int blk = sel.block;
    int n = 0;
    {
        const auto& b = proc.song.blocks[(size_t) blk];
        forEachSelected ([&] (int l, int t, int g)
        {
            const auto& c = b.at (l, t);
            if ((g == 0 || g == 3) && (c.instr != 0 || (c.note > 0 && c.note <= kNoteMax)) && c.instr != instrument + 1) ++n;
        });
    }
    if (n == 0) return 0;
    pushUndo (blk, "CHANGE INSTRUMENT TO " + juce::String::toHexString (instrument + 1).toUpperCase().paddedLeft ('0', 2));
    proc.withLock ([&]
    {
        auto& b = proc.song.blocks[(size_t) blk];
        forEachSelected ([&] (int l, int t, int g)
        {
            auto& c = b.at (l, t);
            // a number, or a note without one (it would play the track's last instrument): both take the new one; an OFF line keeps none
            if ((g == 0 || g == 3) && (c.instr != 0 || (c.note > 0 && c.note <= kNoteMax))) c.instr = (uint8_t) (instrument + 1);
        });
    });
    changed();
    return n;
}

int PatternEditor::stepSelectedInstrument (int delta)
{
    if (! hasSelection() || delta == 0) return 0;
    const int blk = sel.block;
    int n = 0;
    const auto& b0 = proc.song.blocks[(size_t) blk];
    forEachSelected ([&] (int l, int t, int g)
    {
        const auto& c = b0.at (l, t);
        if ((g == 0 || g == 3) && c.instr != 0 && juce::jlimit (1, kMaxInstruments, c.instr + delta) != c.instr) ++n;
    });
    if (n == 0) return 0;
    pushUndo (blk, "INSTRUMENT " + juce::String (delta > 0 ? "+" : "") + juce::String (delta));
    proc.withLock ([&]
    {
        auto& b = proc.song.blocks[(size_t) blk];
        forEachSelected ([&] (int l, int t, int g)
        {
            auto& c = b.at (l, t);
            if ((g == 0 || g == 3) && c.instr != 0) c.instr = (uint8_t) juce::jlimit (1, kMaxInstruments, c.instr + delta);   // (stops at 01 / 3F)
        });
    });
    changed();
    return n;
}

int PatternEditor::transposeSelection (int semis)
{
    if (! hasSelection() || semis == 0 || sel.instr) return 0;
    const int blk = sel.block;
    int n = 0;
    const auto& b0 = proc.song.blocks[(size_t) blk];
    forEachSelected ([&] (int l, int t, int g) { const auto& c = b0.at (l, t); const int pn = pitchOf (c.note); if (g == 0 && (c.muted() || (c.note > 0 && c.note <= kNoteMax)) && juce::jlimit (1, (int) kNoteMax, pn + semis) != pn) ++n; });
    if (n == 0) return 0;
    pushUndo (blk, "TRANSPOSE " + juce::String (semis > 0 ? "+" : "") + juce::String (semis));
    proc.withLock ([&]
    {
        auto& b = proc.song.blocks[(size_t) blk];
        forEachSelected ([&] (int l, int t, int g)
        {
            auto& c = b.at (l, t);
            if (g == 0 && c.note > 0 && c.note <= kNoteMax) c.note = (uint8_t) juce::jlimit (1, (int) kNoteMax, c.note + semis);   // (an OFF stays; instruments untouched)
            else if (g == 0 && c.muted()) c.note = (uint8_t) (kNoteMuted + juce::jlimit (1, (int) kNoteMax, pitchOf (c.note) + semis));   // (item 24: muted, it moves too)
        });
    });
    changed();
    return n;
}

// (v0.79) ALT+DRAG let go: the notes go (or are copied) where they were dropped - one undo
void PatternEditor::finishMove()
{
    moveDragging = false;
    setMouseCursor (juce::MouseCursor::NormalCursor);
    if (moveDL == 0 && moveDT == 0) { sel = moveFrom; repaint(); return; }
    const int gpt = groupsPerTrack();
    const int blk = moveFrom.block;
    if (blk < 0 || blk >= (int) proc.song.blocks.size()) return;
    pushUndo (blk, moveCopy ? "COPY NOTES (ALT+SHIFT+DRAG)" : "MOVE NOTES (ALT+DRAG)");
    const int dl = moveDL, dt = moveDT;
    const auto from = moveFrom;
    const bool copy = moveCopy;
    int count = 0;
    proc.withLock ([&]
    {
        auto& b = proc.song.blocks[(size_t) blk];
        std::vector<ClipCell> cells;
        for (int l = from.l0; l <= from.l1; ++l)
            for (int c = from.c0; c <= from.c1; ++c)
            {
                if (from.instr && c % gpt != 0) continue;   // (items 23 + 49: the instrument lane moves its numbers alone)
                cells.push_back ({ l, c / gpt, from.instr ? 3 : c % gpt, b.at (l, c / gpt) });
            }
        if (! copy) for (const auto& cc : cells) clearGroup (b.at (cc.line, cc.track), cc.group);
        for (const auto& cc : cells)
        {
            const int l = cc.line + dl, t = cc.track + dt;
            if (l < 0 || l >= b.lines || t < 0 || t >= kMaxTracks) continue;
            copyGroup (b.at (l, t), cc.cell, cc.group);
            if (cc.group == 0 && cc.cell.note != 0) ++count;
        }
    });
    sel = from;
    sel.l0 += dl; sel.l1 += dl; sel.c0 += dt * gpt; sel.c1 += dt * gpt;
    if (onStatus) onStatus (juce::String (copy ? "COPIED " : "MOVED ") + juce::String (count) + (count == 1 ? " NOTE" : " NOTES") + " (UNDO TO PUT THEM BACK)");
    changed();
}

void PatternEditor::copySelection (bool cut)
{
    if (! hasSelection()) return;
    const auto& b = proc.song.blocks[(size_t) sel.block];
    const int gpt = groupsPerTrack();
    selClip.cells.clear();
    selClip.lines = sel.l1 - sel.l0 + 1;
    const int t0 = sel.c0 / gpt;
    forEachSelected ([&] (int l, int t, int g) { selClip.cells.push_back ({ l - sel.l0, t - t0, g, b.at (l, t) }); });
    selClip.instr = sel.instr;   // (items 23 + 49: the instrument numbers alone - pasted alone)
    lastCopy = LastCopy::Selection;
    if (onStatus) onStatus ((cut ? "CUT " : "COPIED ") + juce::String (selClip.lines) + " LINES - CMD+V PASTES AT THE CURSOR");
    if (cut) deleteSelection();
}

void PatternEditor::deleteSelection()
{
    if (! hasSelection()) return;
    pushUndo (sel.block, "DELETE SELECTION");
    proc.withLock ([&] {
        auto& b = proc.song.blocks[(size_t) sel.block];
        forEachSelected ([&] (int l, int t, int g) { clearGroup (b.at (l, t), g); });
    });
    changed();
}

void PatternEditor::pasteSelection()
{
    if (selClip.cells.empty()) return;
    const int blk = proc.song.safeBlock (st.block);
    pushUndo (blk, "PASTE SELECTION");
    const int lines = blockLines();
    proc.withLock ([&] {
        auto& b = proc.song.blocks[(size_t) blk];
        for (const auto& c : selClip.cells)
        {
            const int l = st.line + c.line, t = st.track + c.track;
            if (l < lines && t < proc.song.numTracks) copyGroup (b.at (l, t), c.cell, c.group);
        }
    });
    // the pasted area becomes the selection
    int maxT = 0, minG = 2, maxG = 0;
    for (const auto& c : selClip.cells) maxT = std::max (maxT, c.track);
    for (const auto& c : selClip.cells) { if (c.track == 0) minG = std::min (minG, c.group); if (c.track == maxT) maxG = std::max (maxG, c.group); }
    if (selClip.instr) selectInstrumentRange (st.line, st.line + selClip.lines - 1, st.track, st.track + maxT);
    else selectRange (st.line, st.line + selClip.lines - 1, st.track, minG, st.track + maxT, maxG);
    changed();
}

void PatternEditor::askBlockNumber()
{
    auto* w = new juce::AlertWindow ("Go to block", "Block number (0-" + juce::String ((int) proc.song.blocks.size() - 1) + ")", juce::MessageBoxIconType::NoIcon);
    w->addTextEditor ("num", juce::String (proc.song.safeBlock (st.block)));
    w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<PatternEditor> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r)
    {
        if (r != 1 || safe == nullptr) return;
        const auto txt = w->getTextEditorContents ("num").trim();
        if (txt.isEmpty() || ! txt.containsOnly ("0123456789")) return;
        auto& self = *safe;
        self.st.block = self.proc.song.safeBlock (txt.getIntValue());
        self.st.line = std::min (self.st.line, self.blockLines() - 1);
        self.changed();
        self.grabKeyboardFocus();
    }), true);
}

// ---------------------------------------------------------------- loop
void PatternEditor::setLoopRange (int from, int to)
{
    st.loopBlock = proc.song.safeBlock (st.block);
    st.loopFrom = juce::jlimit (0, blockLines() - 1, std::min (from, to));
    st.loopTo = juce::jlimit (0, blockLines() - 1, std::max (from, to));
    st.loopOn = true;
    syncLoop();
    if (onStatus) onStatus ("LOOP LINES " + juce::String (st.loopFrom).paddedLeft ('0', 3) + "-" + juce::String (st.loopTo).paddedLeft ('0', 3)
                            + " OF BLOCK " + juce::String (st.loopBlock).paddedLeft ('0', 3) + " (LOOP BUTTON TURNS IT OFF)");
    changed();
}

void PatternEditor::moveLoop (int dir)
{
    if (st.loopBlock < 0 || st.loopBlock >= (int) proc.song.blocks.size())
    {
        if (onStatus) onStatus ("MARK A LOOP FIRST: DRAG OVER THE LINE NUMBERS, OR SHIFT+CLICK A LINE");
        return;
    }
    const int lines = proc.song.blocks[(size_t) st.loopBlock].lines;
    const int len = st.loopTo - st.loopFrom + 1;
    const int from = st.loopFrom + (dir > 0 ? len : -len);
    if (from < 0 || from + len > lines)
    {
        if (onStatus) onStatus (dir > 0 ? "THE LOOP IS AT THE END OF THE BLOCK" : "THE LOOP IS AT THE START OF THE BLOCK");
        return;
    }
    st.loopFrom = from; st.loopTo = from + len - 1; st.loopOn = true;
    syncLoop();
    if (onStatus) onStatus ("LOOP LINES " + juce::String (st.loopFrom).paddedLeft ('0', 3) + "-" + juce::String (st.loopTo).paddedLeft ('0', 3)
                            + " (CMD+ALT+UP / DOWN MOVE IT, LEFT / RIGHT HALVE / DOUBLE IT)");
    changed();
}

void PatternEditor::resizeLoop (bool twice)
{
    if (st.loopBlock < 0 || st.loopBlock >= (int) proc.song.blocks.size())
    {
        if (onStatus) onStatus ("MARK A LOOP FIRST: DRAG OVER THE LINE NUMBERS, OR SHIFT+CLICK A LINE");
        return;
    }
    const int lines = proc.song.blocks[(size_t) st.loopBlock].lines;
    const int len = st.loopTo - st.loopFrom + 1;
    const int want = twice ? len * 2 : std::max (1, len / 2);
    if (twice && st.loopFrom + want > lines)
    {
        if (onStatus) onStatus ("NO ROOM TO DOUBLE THE LOOP (IT WOULD RUN PAST THE BLOCK'S END)");
        return;
    }
    if (want == len) { if (onStatus) onStatus ("THE LOOP IS ONE LINE"); return; }
    st.loopTo = st.loopFrom + want - 1; st.loopOn = true;
    syncLoop();
    if (onStatus) onStatus ("LOOP LINES " + juce::String (st.loopFrom).paddedLeft ('0', 3) + "-" + juce::String (st.loopTo).paddedLeft ('0', 3)
                            + " (" + juce::String (want) + " LINES)");
    changed();
}

void PatternEditor::setLoopOn (bool on)
{
    if (on && st.loopBlock < 0 && pagedView() && pageCount() > 1) { setPageLoop (true); return; }   // (PF-005) nothing marked, a paged view: the page
    if (! on && st.pageLoop) { setPageLoop (false); return; }
    if (on && st.loopBlock < 0)
    {
        if (onStatus) onStatus ("MARK A LOOP FIRST: DRAG OVER THE LINE NUMBERS, OR SHIFT+CLICK A LINE (OR PICK A PAGED VIEW - VIEW IN THE BLOCK PANEL - AND LOOP LOOPS THE PAGE)");
        st.loopOn = false;
        changed();
        return;
    }
    st.loopOn = on;
    syncLoop();
    changed();
}

void PatternEditor::syncLoop()
{
    if (st.loopBlock >= (int) proc.song.blocks.size()) { st.loopBlock = -1; st.loopOn = false; }
    proc.withLock ([&] { proc.player.setLineLoop (st.loopOn ? st.loopBlock : -1, st.loopFrom, st.loopTo); });
}

// (PG-006, Beta 3) a track's name, typed in its header. An empty name: "TRACK n" again.
bool PatternEditor::nameRow() const { return isModern() && ! polarCells() && ! st.fourTrackView; }   // (BIG VIEW: the name stays in the top row, as before)
juce::Font PatternEditor::polarNameFont (float width, const juce::String& name) const
{
    const auto f = modern::live().label (modern::polar::css (15)); const float w = juce::GlyphArrangement::getStringWidth (f, name);
    return w > width && width > 8 ? f.withHorizontalScale (std::max (0.8f, width / w)) : f;
}
juce::Rectangle<float> PatternEditor::nameRowRect (int slot) const
{
    const auto& t = modern::live(); auto h = headerRect (slot);
    if (polarCells())   // (PW.7: beside its number, up to M)
    {
        const float x = h.getX() + t.s (10) + juce::GlyphArrangement::getStringWidth (t.label (modern::polar::css (12)), "00"), end = muteRect (slot).isEmpty() ? h.getRight() - t.s (2) : muteRect (slot).getX() - t.s (3);
        return { x, h.getY() + t.s (2), std::max (0.0f, end - x), t.s (31) };
    }
    return { h.getX() + t.s (10), h.getY() + t.s (29), std::max (t.s (8), h.getWidth() - t.s (18)), t.s (20) };
}

juce::Rectangle<int> PatternEditor::trackNameRect (int slot) const
{
    auto h = headerRect (slot);
    if (nameRow()) return nameRowRect (slot).expanded (0, modern::live().s (2)).toNearestInt();   // (PG-019: the box opens where the name is)
    if (polarCells()) return juce::Rectangle<float> (h.getX() + modern::live().s (2), h.getY() + modern::live().s (4), std::max (modern::live().s (30), (muteRect (slot).isEmpty() ? h.getRight() : muteRect (slot).getX()) - h.getX() - modern::live().s (4)), modern::live().s (27)).toNearestInt();
    if (isModern()) return juce::Rectangle<float> (h.getX() + modern::live().s (2), h.getY() + modern::live().s (3), std::max (modern::live().s (14), (muteRect (slot).isEmpty() ? h.getRight() : muteRect (slot).getX()) - h.getX() - modern::live().s (4)), modern::live().s (28)).toNearestInt();
    return h.withHeight (h.getHeight() * 0.5f).toNearestInt();
}

void PatternEditor::renameTrack (int track)
{
    if (track < firstTrack() || track >= firstTrack() + visibleTracks()) return;
    juce::Component::SafePointer<PatternEditor> safe (this);
    auto box = trackNameRect (track - firstTrack());
    box = box.withWidth (std::max (box.getWidth(), (int) headerRect (track - firstTrack()).getWidth() - 4));   // (a narrow header: the box takes its width while typing)
    openInlineEdit (trackNameEdit, *this, box, juce::String (proc.song.trackNames[(size_t) track]), 16, [safe, track] (const juce::String& typed)
    {
        if (safe == nullptr) return;
        auto& proc = safe->proc;
        if (typed.toStdString() != proc.song.trackNames[(size_t) track])
        {
            const bool first = ! proc.song.hasTrackNames() && typed.isNotEmpty();
            proc.history.settings ("TRACK " + juce::String (track + 1) + " NAME");
            proc.withLock ([&] { proc.song.trackNames[(size_t) track] = typed.toStdString(); });
            if (safe->onStatus)
                safe->onStatus (typed.isEmpty() ? "TRACK " + juce::String (track + 1) + ": ITS NAME REMOVED"
                                : "TRACK " + juce::String (track + 1) + " IS NOW \"" + typed + "\""
                                  + (first ? juce::String (" - A SONG WITH TRACK NAMES IS SAVED IN A NEWER FORMAT: ONCE SAVED IT WON'T OPEN IN BETA 1 OR BETA 2") : juce::String()));
            safe->changed();
        }
        safe->grabKeyboardFocus();
    });
}

void PatternEditor::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.position.y >= headerH())
    {
        // (Beta 3.1) a double-click on an FX command opens its editor on that command, with the value the cell holds
        // (heard as it is changed, also while the song plays). Beta 3 did nothing here; the editor was the right-click's.
        int line = 0, track = 0, column = 0;
        if (e.mods.isPopupMenu() || e.position.x < trackLeft (0) || ! cellAt (e.position, line, track, column)) return;
        const int g = groupOfColumn (column);
        if (const auto& c = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].at (line, track); g <= 0 && onOpenDrumLab && c.instr > 0 && c.note >= 37 && c.note < 37 + kDrumPatterns && drumLabAt (proc.song, c.instr - 1)) { onOpenDrumLab (c.instr - 1, c.note - 37); return; }
        if (g <= 0) return;
        const int group = g == 2 ? 2 : 1;
        st.line = line; st.track = track; st.column = column;
        changed();
        if (isChordCell (line, track, group)) openChordMenu (line, track, group); else openCommandMenu (line, track, group);
        return;
    }
    for (int s = 0; s < visibleTracks(); ++s)
        if ((trackNameRect (s).toFloat().contains (e.position) || (isModern() && headerRect (s).contains (e.position)))   // (PG-019: anywhere on the key but M / S)
            && ! (isModern() && (muteRect (s).contains (e.position) || soloRect (s).contains (e.position)))) { renameTrack (firstTrack() + s); return; }
    const int slot = (int) std::floor ((e.position.x - lineNumW() + fontPx() * PixelFont::kCellW * 0.5f) / trackW());
    if (! isModern() && slot >= 0 && slot < visibleTracks() && e.position.y > headerRect (slot).getCentreY() && e.position.y < tabH())   // (PG-018)
    {
        const int t = firstTrack() + slot;
        proc.history.settings ("TRACK " + juce::String (t + 1) + " PAN AUTO");
        proc.withLock ([&] { proc.song.trackPan[t] = -1; });
        panDragTrack = -1;
        repaint();
    }
}

void PatternEditor::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (pagedView() && proc.player.isPlaying() && st.follow)
    {
        if (const int d = wheel (w); d != 0) gotoPage (pageOf (st.line) + (d > 0 ? 1 : -1));   // (following: the wheel turns the page)
        return;
    }
    if (proc.player.isPlaying() && st.follow)
    {
        // following: the wheel scrolls the view (the cursor goes on with playback)
        if (const int d = wheel (w); d != 0) scrollView (d * 3);
        return;
    }
    // one line per wheel notch; trackpad swipes are scaled down. No wrap-around.
    const int d = wheel (w);
    if (d == 0) return;
    wantMargin = true;
    const int nl = juce::jlimit (0, blockLines() - 1, st.line + d);
    if (nl != st.line) { st.line = nl; changed(); }
}

void PatternEditor::focusLost (FocusChangeType)
{
    for (const auto& kv : heldKeys)
    {
        const int jam = kv.second;
        proc.withLock ([&] { proc.player.jamNoteOff (jam); });
    }
    heldKeys.clear();
    repaint();
}

// ---------------------------------------------------------------- movement
void PatternEditor::moveLine (int delta)
{
    const int lines = blockLines();
    st.line = ((st.line + delta) % lines + lines) % lines;
    changed();
}

void PatternEditor::moveColumn (int delta)
{
    st.column += delta;
    if (st.column < 0) { st.column = numColumns() - 1; moveTrack (-1); return; }
    if (st.column >= numColumns()) { st.column = 0; moveTrack (1); return; }
    changed();
}

void PatternEditor::moveTrack (int delta)
{
    if (onlyTrack >= 0) { st.track = onlyTrack; return; }   // (one track)
    const int nt = proc.song.numTracks;
    st.track = ((st.track + delta) % nt + nt) % nt;
    changed();
}

void PatternEditor::advance()
{
    if (proc.player.isPlaying() && st.follow) return; // the play position moves the cursor
    if (st.step > 0) moveLine (st.step);
}

// ---------------------------------------------------------------- editing
void PatternEditor::pushUndo (int blockIndex, const juce::String& what)
{
    proc.history.block (blockIndex, what);
}

void PatternEditor::pushStructureUndo (const juce::String& what)
{
    proc.history.structure (what);
}

void PatternEditor::undo() { proc.history.undo(); }
void PatternEditor::redo() { proc.history.redo(); }

void PatternEditor::enterNote (int note)
{
    note = juce::jlimit (1, (int) kNoteMax, note);
    proc.withLock ([&] { proc.player.jamNoteOn (note, st.instrument); });
    proc.keyNoteInput (note, true);
    if (! st.editMode) return;
    const auto now = proc.player.playPos();
    recordNote (note, juce::Time::getMillisecondCounterHiRes(), &now);
}

void PatternEditor::padDown()
{
    if (padHeld >= 0) padUp();
    padHeld = juce::jlimit (1, (int) kNoteMax, st.octave * 12 + 1);
    enterNote (padHeld);
}

void PatternEditor::padUp()
{
    if (padHeld < 0) return;
    const int n = padHeld;
    padHeld = -1;
    Player::PlayPos pos;
    proc.withLock ([&] { proc.player.jamNoteOff (n); pos = proc.player.playPos(); });
    proc.keyNoteInput (n, false);
    recordRelease (n, pos);
}

bool PatternEditor::detectChords()        { return prv::prefs().getBoolValue ("detectChords", true); }
void PatternEditor::setDetectChords (bool on) { prv::prefs().setValue ("detectChords", on); }

void PatternEditor::recordNote (int note, double timeMs, const Player::PlayPos* at)
{
    note = juce::jlimit (1, (int) kNoteMax, note);
    const int blk = proc.song.safeBlock (st.block);
    // (v0.93) QUANTISE, recording while playing: onto the nearest line (or every 2nd / 4th / 8th) of the block playing -
    // a note hit a little early lands on the beat it was meant for, not the line before (OFF: the line playing, as before).
    // Only with FOLLOW on: with it off the cursor stays put while the block plays, and the note goes where the cursor is
    if (at != nullptr && at->playing && st.follow && proc.song.safeBlock (at->block) == blk && captureQuantise() > 0)
    {
        const int q = captureQuantise();
        const int snapped = (int) std::lround (at->line / q) * q;
        if (snapped >= 0 && snapped < proc.song.blocks[(size_t) blk].lines)
        {
            st.line = snapped;
            // ahead of playback: heard already, so not played again when playback gets there
            if (snapped > (int) std::floor (at->line)) proc.player.skipOnce (st.track, blk, snapped);
        }
    }
    // recording while playing: an OFF just written on this track, on this line (or just before) -
    // the new note ends the old one anyway, and the OFF would only overlap it, so it goes (step
    // entry's OFFs are asked for, and stay)
    if (st.track >= 0 && st.track < kMaxTracks)
    {
        auto& lo = lastOff[st.track];
        // (the line before counts when the key went down less than half a line after the other was let go)
        const double lineMs = 2500.0 / std::max (1, proc.player.uiTempo.load()) * std::max (1, proc.player.uiSpeed.load());
        const bool close = lo.line == st.line || (lo.line == st.line - 1 && timeMs - lo.ms < lineMs * 0.5);
        if (proc.player.isPlaying() && lo.block == blk && close && lo.line >= 0 && lo.line < proc.song.blocks[(size_t) blk].lines
            && proc.song.blocks[(size_t) blk].at (lo.line, st.track).note == kNoteOff)
            proc.withLock ([&] { auto& c = proc.song.blocks[(size_t) blk].at (lo.line, st.track); c.note = 0; c.instr = 0; });
        lo = {};
    }
    const bool plugIn = st.instrument >= 0 && st.instrument < kMaxInstruments && proc.song.instruments[(size_t) st.instrument].isPlugin();
    auto& g = chordGroup;
    // another note of a chord being played?
    if (g.active && detectChords() && plugIn && g.instrument == st.instrument && g.block == blk
        && timeMs - g.firstMs <= kChordWindowMs && std::find (g.notes.begin(), g.notes.end(), note) == g.notes.end())
    {
        g.notes.push_back (note);
        applyChordGroup();   // (the undo step from its first note covers it)
        changed();
        return;
    }
    pushUndo (st.block, "NOTE " + juce::String (noteName ((uint8_t) note)));
    g = {};
    if (detectChords() && plugIn)
    {
        g.active = true; g.firstMs = timeMs; g.instrument = st.instrument; g.id = nextGroupId++;
        g.block = blk; g.line = st.line; g.track = st.track;
        g.notes = { note };
        applyChordGroup();
        changed();
        return;
    }
    proc.withLock ([&] {
        auto& c = proc.song.blocks[(size_t) blk].at (st.line, st.track);
        c.note = (uint8_t) note;
        c.instr = (uint8_t) (st.instrument + 1);
    });
    noteRecorded (note);
    advance();
    changed();
}

void PatternEditor::applyChordGroup()
{
    // (re)write the group from scratch: put back what was there, then the chord - or the notes
    auto& g = chordGroup;
    auto& block = proc.song.blocks[(size_t) proc.song.safeBlock (g.block)];
    proc.withLock ([&] {
        for (auto it = g.touched.rbegin(); it != g.touched.rend(); ++it) block.at (it->line, it->track) = it->before;
    });
    g.touched.clear();
    for (int n : g.notes) held.erase (n);
    st.block = g.block; st.line = g.line; st.track = g.track;
    const uint8_t ins = (uint8_t) (g.instrument + 1);

    const auto match = g.notes.size() >= 2 ? matchChord (proc.song.chords, g.notes) : ChordMatch {};
    const Cell here = block.at (st.line, st.track);
    if (match && match.root >= 1 && match.root <= (int) kNoteMax && (here.fx1Empty() || here.fx2Empty()))
    {
        g.touched.push_back ({ st.line, st.track, here });
        proc.withLock ([&] {
            auto& c = block.at (st.line, st.track);
            c.note = (uint8_t) match.root; c.instr = ins;
            if (c.fx1Empty()) { c.cmd = kCmdChord; c.param = (uint8_t) match.slot; }
            else { c.cmd2 = kCmdChord; c.param2 = (uint8_t) match.slot; }
        });
        for (int n : g.notes) noteRecorded (n, g.id);
        advance();
        if (onStatus)
        {
            const auto& d = proc.song.chords[(size_t) match.slot];
            onStatus ("CHORD " + juce::String (d.name) + " (#" + juce::String::toHexString (match.slot).toUpperCase().paddedLeft ('0', 2) + ") ON "
                      + juce::String (noteName ((uint8_t) match.root))
                      + (match.exact ? juce::String() : juce::String (" - MATCHED BY NOTE NAMES, THE VOICING MAY DIFFER")));
        }
        return;
    }
    if (match && onStatus) onStatus ("CHORD FOUND, BUT NO FREE EFFECT COLUMN FOR THE # - THE NOTES WENT IN ONE BY ONE");
    for (int n : g.notes)
    {
        g.touched.push_back ({ st.line, st.track, block.at (st.line, st.track) });
        proc.withLock ([&] {
            auto& c = block.at (st.line, st.track);
            c.note = (uint8_t) n; c.instr = ins;
        });
        noteRecorded (n);
        advance();
    }
}

void PatternEditor::enterHex (int v)
{
    if (! st.editMode) return;
    pushUndo (st.block, st.column <= 2 ? "INSTRUMENT NUMBER" : "EFFECT");
    proc.withLock ([&] {
        auto& c = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].at (st.line, st.track);
        switch (st.column)
        {
            case 1: c.instr = (uint8_t) std::min (kMaxInstruments, (v << 4) | (c.instr & 15)); break;
            case 2: c.instr = (uint8_t) std::min (kMaxInstruments, (c.instr & 0xF0) | v); break;
            case 3: c.cmd = (uint8_t) v; break;
            case 4: c.param = (uint8_t) (((v & 15) << 4) | (c.param & 15)); break;
            case 5: c.param = (uint8_t) ((c.param & 0xF0) | (v & 15)); break;
            case 6: c.cmd2 = (uint8_t) v; break;
            case 7: c.param2 = (uint8_t) (((v & 15) << 4) | (c.param2 & 15)); break;
            case 8: c.param2 = (uint8_t) ((c.param2 & 0xF0) | (v & 15)); break;
            default: break;
        }
    });
    // (PW.4 C08) in FX1 and FX2 the cursor moves along the command as it is typed - C, then 4, then 0 - and after its last digit goes back to
    // the command's first column and takes the edit step, as a finished entry always did. The instrument number's digits as before
    if (st.column == 3 || st.column == 4 || st.column == 6 || st.column == 7) { ++st.column; changed(); return; }
    if (st.column == 5 || st.column == 8) st.column -= 2;
    advance();
    changed();
}

void PatternEditor::clearField()
{
    if (! st.editMode) return;
    pushUndo (st.block, "CLEAR");
    proc.withLock ([&] {
        auto& c = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].at (st.line, st.track);
        if (st.column == 0) { c.note = 0; c.instr = 0; }
        else if (st.column <= 2) c.instr = 0;
        else if (st.column <= 5) { c.cmd = 0; c.param = 0; }
        else { c.cmd2 = 0; c.param2 = 0; }
    });
    advance();
    changed();
}

void PatternEditor::insertLine()
{
    if (! st.editMode) return;
    pushUndo (st.block, "INSERT LINE");
    proc.withLock ([&] {
        auto& b = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)];
        for (int l = b.lines - 1; l > st.line; --l) b.at (l, st.track) = b.at (l - 1, st.track);
        b.at (st.line, st.track) = Cell{};
    });
    changed();
}

void PatternEditor::deleteLine()
{
    if (! st.editMode) return;
    pushUndo (st.block, "DELETE LINE");
    proc.withLock ([&] {
        auto& b = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)];
        for (int l = st.line; l < b.lines - 1; ++l) b.at (l, st.track) = b.at (l + 1, st.track);
        b.at (b.lines - 1, st.track) = Cell{};
    });
    changed();
}

void PatternEditor::copyTrack (bool cut)
{
    const auto& b = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)];
    trackClip.clear();
    for (int l = 0; l < b.lines; ++l) trackClip.push_back (b.at (l, st.track));
    trackClipLines = b.lines;
    if (cut)
    {
        pushUndo (st.block, "CUT TRACK");
        proc.withLock ([&] {
            auto& bb = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)];
            for (int l = 0; l < bb.lines; ++l) bb.at (l, st.track) = Cell{};
        });
        changed();
    }
}

void PatternEditor::pasteTrack()
{
    if (trackClip.empty()) return;
    pushUndo (st.block, "PASTE TRACK");
    proc.withLock ([&] {
        auto& b = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)];
        for (int l = 0; l < b.lines && l < (int) trackClip.size(); ++l) b.at (l, st.track) = trackClip[(size_t) l];
    });
    changed();
}

void PatternEditor::copyBlock (bool cut)
{
    const int b = proc.song.safeBlock (st.block);
    st.blockClip = std::make_shared<Block> (proc.song.blocks[(size_t) b]);
    st.blockClipFrom = b; st.blockClipPositions = 0;
    if (cut)
    {
        pushUndo (st.block, "CUT BLOCK");
        proc.withLock ([&] { proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].clear(); });
        changed();
    }
}

// (PF-014) PASTE TO BLOCK: the copied block's contents into this block, which keeps its name and its places in the song
void PatternEditor::pasteBlock()
{
    juce::Component::SafePointer<PatternEditor> safe (this);
    pasteClipToBlock (proc, st.block, [safe] (const juce::String& m)
    {
        if (safe == nullptr) return;
        safe->st.line = std::min (safe->st.line, safe->blockLines() - 1);
        safe->changed();
        if (safe->onStatus && m.isNotEmpty()) safe->onStatus (m);
    });
}

void PatternEditor::transposeTrack (int semis)
{
    pushUndo (st.block, "TRANSPOSE TRACK " + juce::String (semis > 0 ? "+" : "") + juce::String (semis));
    proc.withLock ([&] {
        auto& b = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)];
        for (int l = 0; l < b.lines; ++l)
        {
            auto& c = b.at (l, st.track);
            if (c.note > 0 && c.note <= kNoteMax) c.note = (uint8_t) juce::jlimit (1, (int) kNoteMax, c.note + semis);
        }
    });
    changed();
}

void PatternEditor::togglePlayStop (bool songMode, bool record, bool fromCursor)
{
    if (proc.player.isPlaying())
    {
        stopPlayback();
        if (record && st.editMode) { st.editMode = false; changed(); }
        return;
    }
    syncLoop();
    const bool loopHere = st.loopOn && st.loopBlock == proc.song.safeBlock (st.block);
    proc.withLock ([&] {
        if (songMode) proc.player.playSong (st.seqPos, 0);
        else proc.player.playBlock (st.block, fromCursor ? st.line : (loopHere ? st.loopFrom : 0));
    });
    if (record) st.editMode = true;
    changed();
}

void PatternEditor::toggleEdit()
{
    st.editMode = ! st.editMode;
    changed();
}

void PatternEditor::doubleBlock()
{
    const int b = proc.song.safeBlock (st.block);
    const int n = proc.song.blocks[(size_t) b].lines;
    if (n * 2 > kMaxLines) { if (onStatus) onStatus ("CAN'T DOUBLE: BLOCKS CAN HAVE UP TO 256 LINES"); return; }
    pushUndo (b, "DOUBLE BLOCK LENGTH");
    Block copy = proc.song.blocks[(size_t) b];
    doubleBlockLength (copy);
    proc.withLock ([&] { std::swap (proc.song.blocks[(size_t) b], copy); });
    if (onStatus) onStatus ("BLOCK " + juce::String (b).paddedLeft ('0', 3) + " IS NOW " + juce::String (n * 2) + " LINES: LINES "
                            + juce::String (n).paddedLeft ('0', 3) + "-" + juce::String (n * 2 - 1).paddedLeft ('0', 3) + " REPEAT THE FIRST HALF");
    changed();
}

void PatternEditor::halveBlock()
{
    const int b = proc.song.safeBlock (st.block);
    const int n = proc.song.blocks[(size_t) b].lines;
    if (n < 2) { if (onStatus) onStatus ("CAN'T HALVE A 1-LINE BLOCK"); return; }
    Block copy = proc.song.blocks[(size_t) b];
    bool differed = false;
    halveBlockLength (copy, differed);
    auto doIt = [this, b, n, copy = std::make_shared<Block> (std::move (copy)), differed]
    {
        pushUndo (b, "HALVE BLOCK LENGTH");
        proc.withLock ([&] { std::swap (proc.song.blocks[(size_t) b], *copy); });
        st.line = std::min (st.line, blockLines() - 1);
        if (onStatus) onStatus ("BLOCK " + juce::String (b).paddedLeft ('0', 3) + " IS NOW " + juce::String ((n + 1) / 2) + " LINES"
                                + (differed ? juce::String (" - UNDO TO GET THE SECOND HALF BACK") : juce::String()));
        changed();
    };
    if (! differed) { doIt(); return; }
    juce::Component::SafePointer<PatternEditor> safe (this);
    juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::WarningIcon, "Halve block",
        "The second half of this block is different from the first half and will be removed.", "Halve", "Cancel", this,
        juce::ModalCallbackFunction::create ([safe, doIt] (int r) { if (r == 1 && safe != nullptr) doIt(); }));
}

void PatternEditor::stopPlayback()
{
    proc.withLock ([&] { proc.player.stop(); proc.player.jamAllOff(); });
    changed();
}

// ---------------------------------------------------------------- keys
int PatternEditor::noteForKey (const juce::KeyPress& k) const
{
    static const char* lower = "zsxdcvgbhnjm,l.;/";
    static const char* upper = "q2w3er5t6y7ui9o0p";
    const juce::juce_wchar ch = juce::CharacterFunctions::toLowerCase (k.getTextCharacter());
    if (ch == 0 || k.getModifiers().isCommandDown() || k.getModifiers().isCtrlDown()) return -1;
    for (int i = 0; lower[i]; ++i) if (ch == (juce::juce_wchar) lower[i]) return st.octave * 12 + i + 1;
    for (int i = 0; upper[i]; ++i) if (ch == (juce::juce_wchar) upper[i]) return (st.octave + 1) * 12 + i + 1;
    return -1;
}

// (PW6-C01) playing with FOLLOW on: the cursor taken from the line being played and FOLLOW switched off (the song plays on). Else nothing
void PatternEditor::letGoOfFollow()
{
    if (! st.follow || ! proc.player.isPlaying()) return;
    st.follow = false;
    if (onStatus) onStatus ("FOLLOW OFF - THE CURSOR IS YOURS WHILE IT PLAYS ON (CMD+F OR FOLLOW TO FOLLOW AGAIN)");
    changed();
}

bool PatternEditor::keyPressed (const juce::KeyPress& k)
{
    // (PB-002, Beta 3.1 checkpoint 2) a second lock on the same door: while a side section has the keyboard, the pattern
    // acts on NO key, however the key reached it. It goes back up to the window, which hands it to that section.
    if (onlyTrack < 0 && st.focus != PaulaProcessor::FocusSection::Page) return false;
    const auto mods = k.getModifiers();
    const int code = k.getKeyCode();
    const bool cmd = mods.isCommandDown();
    const bool shift = mods.isShiftDown();
    wantMargin = true;

    // (PW-WP3, item 48) a fill's preview is up: Enter writes it, R rolls again, Esc leaves it. Playing, moving about and the window's own
    // keys go on; a key that would type into the pattern does nothing until it is answered
    if (fillShown != nullptr && fillStillFits())
    {
        if (code == juce::KeyPress::escapeKey) { cancelFill(); return true; }
        if (code == juce::KeyPress::returnKey && ! cmd && ! shift) { applyFill(); return true; }
        if ((code == 'R' || code == 'r') && ! cmd) { if (! rollFill() && onStatus) onStatus ("ENTER WRITES IT, ESC LEAVES IT"); return true; }
        const bool moves = code == juce::KeyPress::upKey || code == juce::KeyPress::downKey || code == juce::KeyPress::pageUpKey || code == juce::KeyPress::pageDownKey || code == juce::KeyPress::homeKey || code == juce::KeyPress::endKey || code == juce::KeyPress::spaceKey;
        if (! cmd && ! mods.isAltDown() && ! moves) return true;
    }

    // --- the line loop: Cmd+Alt+Down / Up moves it on by its length, Right / Left doubles / halves it
    if (mods.isAltDown() && cmd)
    {
        if (code == juce::KeyPress::downKey)  { moveLoop (1); return true; }
        if (code == juce::KeyPress::upKey)    { moveLoop (-1); return true; }
        if (code == juce::KeyPress::rightKey) { resizeLoop (true); return true; }
        if (code == juce::KeyPress::leftKey)  { resizeLoop (false); return true; }
    }
    // --- move the current song position (Alt+Up/Down)
    if (mods.isAltDown() && ! cmd && (code == juce::KeyPress::upKey || code == juce::KeyPress::downKey))
    {
        if (onMoveSequence) onMoveSequence (code == juce::KeyPress::upKey ? -1 : 1);
        return true;
    }

    // --- (PW.9, owner) the pages, without the mouse: Alt+Left / Right the tracks before / after (1-8, 9-16); with Shift the part of the block
    // before / after in VIEW 1/2, 1/4 and 1/8 (Page Up / Down's own, for a keyboard without them; 16 lines where nothing is paged)
    if (mods.isAltDown() && ! cmd && ! mods.isCtrlDown() && (code == juce::KeyPress::leftKey || code == juce::KeyPress::rightKey))
    {
        const int d = code == juce::KeyPress::leftKey ? -1 : 1;
        if (! shift) stepTracks (d);
        else if (pagedView()) gotoPage (pageOf (st.line) + d);
        else { letGoOfFollow(); moveLine (16 * d); }
        return true;
    }

    // --- navigation
    // (Production Workflow items 23 + 49) the instrument lane: Shift+Up / Down in its numbers marks it line by line; with it highlighted,
    // Up / Down step its instrument numbers (the instrument list follows when they're all one instrument)
    if ((code == juce::KeyPress::upKey || code == juce::KeyPress::downKey) && ! cmd && ! mods.isAltDown())
    {
        const int d = code == juce::KeyPress::upKey ? -1 : 1;
        // (PW.4 C09) the same in FX1 and FX2: Shift+Up / Down marks that column alone, line by line (past the rows shown - the view follows);
        // copy, paste, clear and fill then touch that column's entries only (not the notes, the instrument numbers or the other column)
        if (shift && st.column >= 3 && st.column <= 8 && (st.column <= 5 || st.showFx2))
        {
            const int grp = st.column <= 5 ? 1 : 2;
            const int gpt = groupsPerTrack();
            const bool going = hasSelection() && ! sel.instr && sel.lineOn.empty() && sel.c0 == sel.c1 && sel.c0 == st.track * gpt + std::min (grp, gpt - 1) && fxAnchor >= 0;
            const int anchor = going ? fxAnchor : st.line;
            fxAnchor = anchor;
            st.line = juce::jlimit (0, blockLines() - 1, st.line + d);
            selectRange (anchor, st.line, st.track, grp, st.track, grp);
            changed();
            return true;
        }
        if (shift && (st.column == 1 || st.column == 2))
        {
            const int anchor = instrumentSelection() && instrAnchor >= 0 ? instrAnchor : st.line;
            instrAnchor = anchor;
            st.line = juce::jlimit (0, blockLines() - 1, st.line + d);
            selectInstrumentRange (anchor, st.line, st.track, st.track);
            changed();
            return true;
        }
        if (! shift && instrumentSelection())
        {
            const int n = stepSelectedInstrument (d);   // (as in the INSTRUMENTS list: Down the next instrument, Up the one before)
            const int now = selectedInstrument();
            if (now >= 0 && onFollowInstrument) onFollowInstrument (now);
            if (onStatus) onStatus (n > 0 ? "INSTRUMENT " + juce::String (d > 0 ? "+1" : "-1") + " ON " + juce::String (n) + (n == 1 ? " NOTE" : " NOTES")
                                            + (now >= 0 ? " - NOW " + juce::String::toHexString (now + 1).toUpperCase().paddedLeft ('0', 2) : juce::String()) + " (UNDO PUTS IT BACK)"
                                          : juce::String ("THE HIGHLIGHTED INSTRUMENT NUMBERS CAN'T GO FURTHER (01 - 3F)"));
            return true;
        }
    }
    // (PW6-C01, the owner's failed tests 36 and 42: "Up/down arrows do not work on the BLOCK page") while anything played with FOLLOW on -
    // and it is on unless switched off - these keys were taken and did nothing. They now let go of FOLLOW and move the cursor from the
    // line being played, as the BLOCK section's arrows let go of it; playing goes on, Cmd+F or FOLLOW follows again
    if ((code == juce::KeyPress::upKey || code == juce::KeyPress::downKey) && ! cmd)
    {
        letGoOfFollow();
        moveLine ((code == juce::KeyPress::upKey ? -1 : 1) * (shift ? 4 : 1));
        return true;
    }
    if (((code == juce::KeyPress::pageUpKey || code == juce::KeyPress::pageDownKey) && ! pagedView()) || code == juce::KeyPress::homeKey || code == juce::KeyPress::endKey) letGoOfFollow();   // (pages: they turn while it follows, as before)
    if (code == juce::KeyPress::leftKey)  { if (shift) moveTrack (-1); else moveColumn (-1); return true; }
    if (code == juce::KeyPress::rightKey) { if (shift) moveTrack (1);  else moveColumn (1);  return true; }
    if (code == juce::KeyPress::tabKey)   { st.column = 0; moveTrack (shift ? -1 : 1); return true; }
    // (PF-004) a paged view: the page before / after; else 16 lines, as before
    if (code == juce::KeyPress::pageUpKey)   { if (pagedView()) gotoPage (pageOf (st.line) - 1); else moveLine (-16); return true; }
    if (code == juce::KeyPress::pageDownKey) { if (pagedView()) gotoPage (pageOf (st.line) + 1); else moveLine (16); return true; }
    if (code == juce::KeyPress::homeKey) { st.line = 0; changed(); return true; }
    if (code == juce::KeyPress::endKey)  { st.line = blockLines() - 1; changed(); return true; }

    // --- transport: space plays/stops (shift = song), esc toggles edit mode
    // (PG-011: the two exchanged) Space: play / stop, EDIT as it is; Return: play and record (EDIT on) / stop (EDIT off).
    // Shift: the song. Cmd+Return: play from the cursor's line (as before; Cmd+Space is the system's on a Mac).
    if (code == juce::KeyPress::spaceKey) { togglePlayStop (shift, false); return true; }
    // EDIT on/off: Esc, or \ (by key code: on a UK Mac keyboard it's the key next to Return)
    if (code == juce::KeyPress::escapeKey && trackDragFrom >= 0)   // (Production Workflow item 9: a track drag cancelled)
    {
        trackDragFrom = trackDragTo = -1; trackDragging = false; repaint();
        if (onStatus) onStatus ("MOVE TRACK: CANCELLED, NOTHING MOVED");
        return true;
    }
    if (code == juce::KeyPress::escapeKey || (code == '\\' && ! mods.isCommandDown()) || k.getTextCharacter() == '\\') { toggleEdit(); return true; }
    if (code == juce::KeyPress::returnKey) { togglePlayStop (shift, ! cmd, cmd); return true; }   // (Cmd: play from the cursor line, no record)

    // --- clipboard / undo
    if (cmd)
    {
        const auto ch = juce::CharacterFunctions::toLowerCase ((juce::juce_wchar) code);
        if (ch == 'z') { if (shift) redo(); else undo(); return true; }
        if (ch == 'y') { redo(); return true; }
        const auto tc = k.getTextCharacter();
        if (code == '[' || tc == '[') { setLoopRange (st.line, st.loopBlock == proc.song.safeBlock (st.block) ? std::max (st.line, st.loopTo) : st.line); return true; }
        if (code == ']' || tc == ']') { setLoopRange (st.loopBlock == proc.song.safeBlock (st.block) ? std::min (st.line, st.loopFrom) : st.line, st.line); return true; }
        // with a mouse selection, copy/cut work on it; paste puts back whatever was copied last
        if (ch == 'c') { if (hasSelection() && ! shift) copySelection (false); else if (shift) { copyBlock (false); lastCopy = LastCopy::Block; } else { copyTrack (false); lastCopy = LastCopy::Track; } return true; }
        if (ch == 'x') { if (hasSelection() && ! shift) copySelection (true);  else if (shift) { copyBlock (true); lastCopy = LastCopy::Block; } else { copyTrack (true); lastCopy = LastCopy::Track; } return true; }
        if (ch == 'v') { if (shift) pasteBlock(); else if (lastCopy == LastCopy::Selection) pasteSelection(); else pasteTrack(); return true; }
        if (ch == 'a') { selectAll(); return true; }
        if (ch == 'b' && shift) { if (onResample) onResample(); return true; }   // RESAMPLE (the selection, or the whole block)
        if (ch == 'b')
        {
            if (hasSelection() && onBounce) onBounce();
            else if (onStatus) onStatus ("HIGHLIGHT SOME NOTES FIRST (DRAG OVER THEM), THEN CMD+B BOUNCES THEM TO A NEW INSTRUMENT");
            return true;
        }
        // (items 23 + 49) with notes highlighted, Cmd+Up / Down transpose them; otherwise the track, as before
        if ((code == juce::KeyPress::upKey || code == juce::KeyPress::downKey) && hasSelection() && ! sel.instr)
        {
            const int s = (code == juce::KeyPress::upKey ? 1 : -1) * (shift ? 12 : 1);
            const int n = transposeSelection (s);
            if (onStatus) onStatus (n > 0 ? "TRANSPOSED " + juce::String (n) + (n == 1 ? " NOTE " : " NOTES ") + (s > 0 ? "+" : "") + juce::String (s) + " (UNDO PUTS THEM BACK)"
                                          : juce::String ("NOTHING TO TRANSPOSE (OR AT THE TOP / BOTTOM NOTE)"));
            return true;
        }
        if ((code == juce::KeyPress::upKey || code == juce::KeyPress::downKey) && instrumentSelection())
        {
            // the instrument lane alone: no notes to transpose (and not the whole track behind it)
            if (onStatus) onStatus ("THE INSTRUMENT NUMBERS ARE HIGHLIGHTED: UP / DOWN CHANGE THEM - HIGHLIGHT NOTES TO TRANSPOSE THEM");
            return true;
        }
        if (code == juce::KeyPress::upKey)   { transposeTrack (shift ? 12 : 1); return true; }
        if (code == juce::KeyPress::downKey) { transposeTrack (shift ? -12 : -1); return true; }
        return false; // let the host have other shortcuts
    }

    // --- line edits
    // the Mac "delete" key is backspace: plain = clear field, shift = remove line, alt = insert line
    if (hasSelection() && (code == juce::KeyPress::deleteKey || (code == juce::KeyPress::backspaceKey && ! shift && ! mods.isAltDown())))
    {
        deleteSelection();
        return true;
    }
    if (code == juce::KeyPress::deleteKey) { clearField(); return true; }
    if (code == juce::KeyPress::backspaceKey)
    {
        if (mods.isAltDown()) insertLine();
        else if (shift) deleteLine();
        else clearField();
        return true;
    }
    if (code == juce::KeyPress::insertKey) { insertLine(); return true; }

    const juce::juce_wchar ch = juce::CharacterFunctions::toLowerCase (k.getTextCharacter());

    // --- octave / instrument / step
    if (ch == '[') { st.octave = std::max (0, st.octave - 1); changed(); return true; }
    if (ch == ']') { st.octave = std::min (6, st.octave + 1); changed(); return true; }
    if (ch == '-') { st.instrument = std::max (0, st.instrument - 1); proc.jamInstrument = st.instrument; changed(); return true; }
    if (ch == '=') { st.instrument = std::min (kMaxInstruments - 1, st.instrument + 1); proc.jamInstrument = st.instrument; changed(); return true; }

    if (st.column == 0)
    {
        if (ch == '1' || ch == '`')
        {
            if (! st.editMode) return true;
            pushUndo (st.block, "NOTE OFF");
            proc.withLock ([&] {
                auto& c = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].at (st.line, st.track);
                c.note = kNoteOff; c.instr = 0;
            });
            advance(); changed();
            return true;
        }
        const int note = noteForKey (k);
        if (note > 0)
        {
            if (heldKeys.count (code) == 0)
            {
                heldKeys[code] = juce::jlimit (1, (int) kNoteMax, note);
                enterNote (note);
            }
            return true;
        }
        return false;
    }

    // command columns take 0-9, A-Z and # (Shift+3 by key position: on a UK Mac keyboard that's £); the others are hex
    int hv = -1;
    if (st.column == 3 || st.column == 6)
    {
        hv = (k.getModifiers().isShiftDown() && k.getKeyCode() == '3') || k.getTextCharacter() == '#' ? (int) kCmdChord
           : (k.getModifiers().isShiftDown() && k.getKeyCode() == '1') || k.getTextCharacter() == '!' ? (int) kCmdDub
           : (k.getModifiers().isShiftDown() && k.getKeyCode() == '5') || k.getTextCharacter() == '%' ? (int) kCmdVerb
           : commandFromChar ((char) ch);
        if (hv == kCmdHop) hv = -1;   // (>xy belongs in a TABLE, not the pattern)
        if ((hv == kCmdDub || hv == kCmdVerb) && st.editMode)
        {
            // ! or %: a DUB THROW, a REVERB THROW - F0 (all of it, to the track's next note) to start with, the cursor on the value
            const uint8_t cm = (uint8_t) hv; const bool madeDub = hv == kCmdDub && ensureDubEcho();
            pushUndo (st.block, hv == kCmdDub ? "COMMAND ! DUB THROW" : "COMMAND % REVERB THROW");
            const int col = st.column;
            proc.withLock ([&] {
                auto& c = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].at (st.line, st.track);
                if (col == 6) { if (c.cmd2 != cm) c.param2 = 0xF0; c.cmd2 = cm; }
                else { if (c.cmd != cm) c.param = 0xF0; c.cmd = cm; }
            });
            st.column = col + 1;
            changed();
            if (onStatus)
            {
                const auto& c = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].at (st.line, st.track);
                onStatus (contextDescribe (st.line, st.track, cm, col == 6 ? c.param2 : c.param)
                          + (madeDub ? "  -  SEND B IS NOW A DUB ECHO (DUB DELAY + SPRING)" : cm == kCmdVerb && std::none_of (std::begin (proc.song.mixer.ret[0].inserts), std::end (proc.song.mixer.ret[0].inserts), [] (const FxSlot& f) { return f.active(); })
                                       ? "  -  BUT SEND A HAS NO EFFECT ON IT: LOAD A REVERB THERE (MIXER, SEND A)" : "  -  TYPE X (HOW MUCH) AND Y (LINES)"));
            }
            return true;
        }
        if (hv == kCmdChord && st.editMode)
        {
            // #: a chord - start it on the first filled slot, the cursor stays to type the slot
            uint8_t slot = 0;
            for (int i = 1; i < kChordSlots && slot == 0; ++i) if (! proc.song.chords[(size_t) i].empty()) slot = (uint8_t) i;
            pushUndo (st.block, "COMMAND # CHORD");
            const int col = st.column;
            proc.withLock ([&] {
                auto& c = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].at (st.line, st.track);
                if (col == 6) { if (c.cmd2 != kCmdChord) c.param2 = slot; c.cmd2 = kCmdChord; }
                else { if (c.cmd != kCmdChord) c.param = slot; c.cmd = kCmdChord; }
            });
            st.column = col + 1;
            changed();
            if (onStatus)
            {
                const auto& c = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].at (st.line, st.track);
                onStatus (contextDescribe (st.line, st.track, kCmdChord, col == 6 ? c.param2 : c.param) + "  -  TYPE THE SLOT, OR RIGHT-CLICK FOR THE LIST");
            }
            return true;
        }
    }
    else if (ch >= '0' && ch <= '9') hv = (int) (ch - '0');
    else if (ch >= 'a' && ch <= 'f') hv = (int) (ch - 'a' + 10);
    if (hv >= 0) { enterHex (hv); return true; }
    return false;
}

bool PatternEditor::ensureDubEcho()
{
    // a DUB THROW wants a dub echo on SEND B: a song's own B left as it came becomes DUB DELAY + SPRING (an undo step)
    MixerSettings m = proc.song.mixer;
    if (! m.setUpDub()) return false;
    proc.history.mixer ("DUB ECHO ON SEND B");
    proc.withLock ([&] { proc.song.mixer.setUpDub(); });
    proc.updateMixerEffects();
    if (onStatus) onStatus ("SEND B IS NOW THE DUB ECHO (DUB DELAY + SPRING) - !XY THROWS A HIT INTO IT, !0Y RIDES ITS FEEDBACK");
    return true;
}

void PatternEditor::noteRecorded (int note, int group)
{
    // (a chord's notes share one serial: the newest note on a track is the one its OFF may end)
    const int serial = group != 0 ? -group : ++noteSerial;
    if (st.track >= 0 && st.track < kMaxTracks) trackSerial[st.track] = serial;
    held[note] = { proc.song.safeBlock (st.block), st.line, st.track, st.instrument, group, serial };
}

juce::String PatternEditor::breakTool (int tool)
{
    if (! hasSelection()) return "HIGHLIGHT SOME LINES FIRST";
    const int gpt = groupsPerTrack();
    const int blk = proc.song.safeBlock (sel.block >= 0 ? sel.block : st.block);
    const int l0 = sel.l0, l1 = sel.l1, t0 = sel.c0 / gpt, t1 = sel.c1 / gpt;
    if (! sel.lineOn.empty()) return "THE BREAK TOOLS MOVE WHOLE LINES - HIGHLIGHT THE LINES (NOT ONLY THE MATCHING COMMANDS)";   // (PW.4 C10)
    static const char* names[] = { "REVERSE LINES", "STUTTER", "RATCHET", "RE-SEQUENCE SLICES" };
    if (tool < 0 || tool > 3) return {};
    pushUndo (blk, names[tool]);
    juce::String m;
    proc.withLock ([&]
    {
        auto& b = proc.song.blocks[(size_t) blk];
        const int n = l1 - l0 + 1;
        switch (tool)
        {
            case 0: prv::reverseLines (b, l0, l1, t0, t1); m = "REVERSED " + juce::String (n) + " LINES (THE LAST FIRST)"; break;
            case 1: prv::stutterLines (b, l0, l1, t0, t1); m = "STUTTER: THE FIRST " + juce::String (std::max (1, n / 4)) + " LINES OVER AND OVER"; break;
            case 2: { const int k = prv::ratchetNotes (b, l0, l1, t0, t1); m = juce::String (k) + " NOTES RATCHETED (ROLLS SPEEDING UP: R40 TO R10)"; break; }
            case 3:
            {
                const int k = prv::resequenceSlices (b, l0, l1, t0, t1, (uint32_t) juce::Time::getMillisecondCounter() ^ (uint32_t) ++reseqCount * 7919u);
                m = k > 0 ? "RE-SEQUENCED: " + juce::String (k) + " SLICES SHUFFLED (AGAIN FOR ANOTHER, UNDO TO GO BACK)"
                          : juce::String ("NO SLICE NOTES THERE (CHOP A BREAK TO THE PATTERN FIRST)");
                break;
            }
            default: break;
        }
    });
    changed();
    if (onStatus) onStatus (m);
    return m;
}

juce::String PatternEditor::setCondition (uint8_t param)
{
    if (! hasSelection()) return "HIGHLIGHT SOME NOTES FIRST";
    const int gpt = groupsPerTrack();
    const int blk = proc.song.safeBlock (sel.block >= 0 ? sel.block : st.block);
    const int l0 = sel.l0, l1 = sel.l1, t0 = sel.c0 / gpt, t1 = sel.c1 / gpt;
    pushUndo (blk, param ? "CONDITION" : "NO CONDITION");
    int n = 0, full = 0;
    proc.withLock ([&]
    {
        auto& b = proc.song.blocks[(size_t) blk];
        for (int l = l0; l <= l1 && l < b.lines; ++l)
            if (selLine (l))   // (PW.4 C10: the matching entries' lines alone)
            for (int t = t0; t <= t1 && t < kMaxTracks; ++t)
            {
                auto& c = b.at (l, t);
                if (c.note == 0 || c.note == kNoteOff) continue;
                // in the column that has one already, else a free one (an occupied pair: left alone)
                if (c.cmd == kCmdCond || (param != 0 && c.fx1Empty())) { c.cmd = param ? kCmdCond : 0; c.param = param; ++n; }
                else if (c.cmd2 == kCmdCond || (param != 0 && c.fx2Empty())) { c.cmd2 = param ? kCmdCond : 0; c.param2 = param; ++n; }
                else if (param != 0) ++full;
            }
    });
    changed();
    juce::String m = param == 0 ? "CONDITION TAKEN OFF " + juce::String (n) + " NOTES"
                                : juce::String (n) + " NOTES: " + juce::String (describeCommand (kCmdCond, param)).fromFirstOccurrenceOf (": ", false, false);
    if (full > 0) m << " (" << full << " WITH BOTH EFFECT COLUMNS IN USE LEFT ALONE)";
    if (onStatus) onStatus (m);
    return m;
}

juce::String PatternEditor::muteNotes()
{
    // (item 24) the highlighted notes - or the note under the cursor - muted; when they are all muted already, unmuted. One undo step
    auto say = [this] (const juce::String& m) { if (onStatus) onStatus (m); return m; };
    const int gpt = groupsPerTrack();
    const int blk = proc.song.safeBlock (hasSelection() && sel.block >= 0 ? sel.block : st.block);
    auto& b = proc.song.blocks[(size_t) blk];
    std::vector<std::pair<int, int>> cells;
    if (hasSelection())
    {
        for (int l = sel.l0; l <= sel.l1 && l < b.lines; ++l)
            if (selLine (l))
                for (int t = sel.c0 / gpt; t <= sel.c1 / gpt && t < kMaxTracks; ++t) cells.push_back ({ l, t });
    }
    else cells.push_back ({ st.line, st.track });
    int notes = 0, playing = 0;
    for (const auto& [l, t] : cells)
    {
        const auto& c = b.at (l, t);
        if (c.muted()) ++notes;
        else if (c.note > 0 && c.note <= kNoteMax) { ++notes; ++playing; }
    }
    if (notes == 0) return say (hasSelection() ? "MUTE: NO NOTES IN THE HIGHLIGHT (AN OFF OR A COMMAND ALONE CAN'T BE MUTED)" : "MUTE: NO NOTE UNDER THE CURSOR");
    const bool mute = playing > 0;   // (any still playing: mute them all; else unmute)
    pushUndo (blk, mute ? "MUTE NOTES" : "UNMUTE NOTES");
    proc.withLock ([&]
    {
        for (const auto& [l, t] : cells)
        {
            auto& c = b.at (l, t);
            if (mute && c.note > 0 && c.note <= kNoteMax) c.note = (uint8_t) (c.note + kNoteMuted);
            else if (! mute && c.muted()) c.note = pitchOf (c.note);
        }
    });
    changed();
    return say (juce::String (mute ? playing : notes) + (mute ? (playing == 1 ? " NOTE MUTED" : " NOTES MUTED") : (notes == 1 ? " NOTE UNMUTED" : " NOTES UNMUTED"))
                + (mute ? " - THEY PLAY NOTHING, NOR THEIR COMMANDS; THE SAME AGAIN UNMUTES (CMD+SHIFT+U)" : " (CMD+SHIFT+U)")
                + (mute ? juce::String (" - SAVED LIKE THIS, THE SONG WON'T OPEN IN EARLIER BUILDS") : juce::String()));
}

juce::String PatternEditor::tripletsSelection (int span)
{
    auto say = [this] (const juce::String& m) { if (onStatus) onStatus (m); return m; };
    if (span != 4 && span != 8 && span != 16) return say ("TRIPLETS: 3 IN 4, 8 OR 16 LINES");
    if (! hasSelection()) return say ("TRIPLETS: HIGHLIGHT THE NOTES OF ONE LANE FIRST");
    const int gpt = groupsPerTrack();
    const int t0 = sel.c0 / gpt, t1 = sel.c1 / gpt;
    if (t0 != t1) return say ("TRIPLETS: HIGHLIGHT ONE LANE ONLY (ONE TRACK)");
    const int blk = proc.song.safeBlock (sel.block >= 0 ? sel.block : st.block);
    const auto& b = proc.song.blocks[(size_t) blk];
    const uint8_t kM = cmdLetter ('M');
    auto ownTiming = [kM] (const Cell& c)
    {
        uint8_t p = 0;
        return c.has (kM, p) || c.has (3, p) || c.has (5, p) || (c.cmd == 0xE && (c.param >> 4) == 0xD) || (c.cmd2 == 0xE && (c.param2 >> 4) == 0xD);
    };
    // the highlighted notes, in order: those keeping their own timing stay where they are
    std::vector<int> moving; int kept = 0;
    for (int l = sel.l0; l <= sel.l1 && l < b.lines; ++l)
    {
        const auto& c = b.at (l, t0);
        if (c.note == 0 || c.note == kNoteOff) continue;
        if (ownTiming (c)) { ++kept; continue; }
        moving.push_back (l);
    }
    if (moving.empty()) return say (kept > 0 ? "TRIPLETS: THE HIGHLIGHTED NOTES ALL HAVE A TIMING OF THEIR OWN (MXX, EDX OR A SLIDE) - LEFT AS THEY ARE" : "TRIPLETS: NO NOTES IN THE HIGHLIGHT");
    // where each goes: the k-th on l0 + k x span / 3, on its nearest line, the rest as Mxx
    struct Move { int from, to; int m; };
    std::vector<Move> mv;
    for (size_t k = 0; k < moving.size(); ++k)
    {
        const double at = (double) sel.l0 + (double) k * (double) span / 3.0;
        const int line = (int) std::lround (at);
        const int xx = (int) std::lround ((at - (double) line) * 128.0);   // (-64 .. 64)
        if (line >= b.lines) return say ("TRIPLETS: " + juce::String ((int) moving.size()) + " NOTES NEED " + juce::String ((int) std::ceil ((double) moving.size() * span / 3.0)) + " LINES - MORE THAN THE BLOCK HAS FROM HERE");
        mv.push_back ({ moving[k], line, xx });
    }
    // a destination with another note on it (not one of those moving): refused, nothing changed
    for (const auto& m : mv)
    {
        const auto& c = b.at (m.to, t0);
        const bool movingToo = std::find (moving.begin(), moving.end(), m.to) != moving.end();
        if (! movingToo && ! c.isEmpty()) return say ("TRIPLETS: LINE " + juce::String (m.to) + " HAS ANOTHER NOTE OR COMMAND ON IT - NOTHING MOVED (CLEAR IT OR HIGHLIGHT FROM ELSEWHERE)");
    }
    pushUndo (blk, "TRIPLETS 3 IN " + juce::String (span));
    int noRoom = 0;
    proc.withLock ([&]
    {
        auto& bb = proc.song.blocks[(size_t) blk];
        std::vector<Cell> cells;
        for (const auto& m : mv) { cells.push_back (bb.at (m.from, t0)); bb.at (m.from, t0) = Cell {}; }
        for (size_t k = 0; k < mv.size(); ++k)
        {
            Cell c = cells[k];
            if (mv[k].m != 0)
            {
                const uint8_t p = (uint8_t) (mv[k].m > 0 ? mv[k].m : 0x80 + (-mv[k].m));
                if (c.fx1Empty()) { c.cmd = kM; c.param = p; }
                else if (c.fx2Empty()) { c.cmd2 = kM; c.param2 = p; }
                else ++noRoom;
            }
            bb.at (mv[k].to, t0) = c;
        }
    });
    changed();
    juce::String m = juce::String ((int) mv.size()) + " NOTES IN TRIPLETS: 3 IN " + juce::String (span) + " LINES (MXX ON EACH THAT ISN'T ON A LINE)";
    if (kept > 0) m << " - " << kept << " WITH A TIMING OF THEIR OWN LEFT AS THEY WERE";
    if (noRoom > 0) m << " - " << noRoom << " WITH BOTH EFFECT COLUMNS IN USE ON THE NEAREST LINE ONLY";
    return say (m);
}

// AUTO INST (Production Workflow items 31 / 52, D13: off by default). It replaces FOLLOW INSTRUMENT's setting ("followInstrument",
// on by default, no longer read), so every user starts with it off as the owner decided
bool PatternEditor::recordFlash()               { return prv::prefs().getBoolValue ("recordFlash", true); }
void PatternEditor::setRecordFlash (bool on)     { prv::prefs().setValue ("recordFlash", on); prv::prefs().saveIfNeeded(); }

juce::Rectangle<float> PatternEditor::recordOutlineRect() const
{
    if (! st.editMode || ! isModern() || ! modern::live().polar() || onlyTrack >= 0) return {};
    const int first = firstTrack(), slot = st.track - first;
    if (slot < 0 || slot >= visibleTracks()) return {};
    const auto h = headerRect (slot);
    return juce::Rectangle<float> (trackLeft (slot), h.getY(), trackW(), headerH() + rowsArea() - h.getY()).reduced (modern::live().s (1.5f));
}

float PatternEditor::recordOutlineAlpha() const
{
    if (! recordFlash()) return 1.0f;
    const double ph = std::fmod (juce::Time::getMillisecondCounterHiRes(), 1000.0) / 1000.0;   // (once a second)
    return 0.4f + 0.6f * (float) (0.5 + 0.5 * std::cos (ph * juce::MathConstants<double>::twoPi));
}

bool PatternEditor::followInstrument()          { return prv::prefs().getBoolValue ("autoInst", false); }
void PatternEditor::setFollowInstrument (bool on) { prv::prefs().setValue ("autoInst", on); prv::prefs().saveIfNeeded(); }

int PatternEditor::numberInstrumentAt (int line, int track) const
{
    // the instrument number written in this cell (none: -1) - what a click on its two digits picks with AUTO INST off
    const auto& b = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)];
    if (track < 0 || track >= kMaxTracks || line < 0 || line >= b.lines) return -1;
    const int n = (int) b.at (line, track).instr;
    return n >= 1 && n <= kMaxInstruments ? n - 1 : -1;
}

int PatternEditor::followInstrumentAt (int line, int track) const
{
    const auto& b = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)];
    if (track < 0 || track >= kMaxTracks || line < 0 || line >= b.lines) return -1;
    const auto& c = b.at (line, track);
    if (c.note == 0 && c.instr == 0 && c.cmd == 0 && c.param == 0 && c.cmd2 == 0 && c.param2 == 0) return -1;   // (an empty cell)
    const int i = instrumentAt (line, track);
    return i >= 0 && i < kMaxInstruments ? i : -1;
}

bool PatternEditor::recordNoteOffs()          { return prv::prefs().getBoolValue ("recordNoteOffs", true); }
void PatternEditor::setRecordNoteOffs (bool on) { prv::prefs().setValue ("recordNoteOffs", on); }
namespace { int gridCache = -1; }
int  PatternEditor::gridLines()
{
    if (gridCache < 0) { const int g = prv::prefs().getIntValue ("gridLines", 4); gridCache = (g == 2 || g == 4 || g == 8 || g == 16) ? g : 4; }
    return gridCache;
}
void PatternEditor::setGridLines (int g) { gridCache = (g == 2 || g == 4 || g == 8 || g == 16) ? g : 4; prv::prefs().setValue ("gridLines", gridCache); prv::prefs().saveIfNeeded(); }
int  PatternEditor::captureQuantise()           { const int q = prv::prefs().getIntValue ("captureQuantise", 1); return (q == 0 || q == 1 || q == 2 || q == 4 || q == 8) ? q : 1; }
void PatternEditor::setCaptureQuantise (int q) { prv::prefs().setValue ("captureQuantise", q); prv::prefs().saveIfNeeded(); }

void PatternEditor::recordRelease (int note, const Player::PlayPos& pos)
{
    // a key let go: with EDIT on, a plug-in / MIDI-out note gets its OFF
    auto it = held.find (note);
    if (it == held.end()) return;
    const Held h = it->second;
    held.erase (it);
    // a key of the chord being played let go: the chord is complete
    if (chordGroup.active && std::find (chordGroup.notes.begin(), chordGroup.notes.end(), note) != chordGroup.notes.end())
        chordGroup.active = false;
    // a chord ends when its last key is let go
    if (h.group != 0)
        for (const auto& kv : held) if (kv.second.group == h.group) return;
    if (! st.editMode || h.instrument < 0 || h.instrument >= kMaxInstruments) return;
    if (! proc.song.instruments[(size_t) h.instrument].isPlugin()) return;   // (samples play out by themselves)
    if (! recordNoteOffs()) return;                                          // (NOTE-OFFS switched off)
    // a newer note on the track already ends this one (legato): an OFF now would cut the new note
    if (h.track < 0 || h.track >= kMaxTracks || trackSerial[h.track] != h.serial) return;
    int blk = h.block, line = -1;
    const bool live = pos.playing && st.follow;   // (FOLLOW off: the cursor's line, as when stopped)
    if (live)
    {
        // the line playing when it was let go (the next one if that's the note's own line)
        blk = proc.song.safeBlock (pos.block);
        line = (int) std::floor (pos.line);
        if (blk == h.block && line <= h.line) line = h.line + 1;
    }
    else
    {
        if (! st.recNoteOffs) return;
        blk = proc.song.safeBlock (st.block);
        line = st.line;
        if (blk == h.block && line == h.line) line = h.line + 1;
    }
    const auto& b = proc.song.blocks[(size_t) blk];
    if (line < 0 || line >= b.lines || h.track < 0 || h.track >= proc.song.numTracks) return;
    if (b.at (line, h.track).note != 0) return;   // (never over another note)
    pushUndo (blk, "NOTE OFF");
    proc.withLock ([&] {
        auto& c = proc.song.blocks[(size_t) blk].at (line, h.track);
        c.note = kNoteOff; c.instr = 0;
    });
    lastOff[h.track] = { blk, line, juce::Time::getMillisecondCounterHiRes() };
    if (! live && blk == proc.song.safeBlock (st.block) && line == st.line) advance();
    changed();
}

bool PatternEditor::keyStateChanged (bool)
{
    for (auto it = heldKeys.begin(); it != heldKeys.end();)
    {
        if (! juce::KeyPress::isKeyCurrentlyDown (it->first))
        {
            const int n = it->second;
            Player::PlayPos pos;
            proc.withLock ([&] { proc.player.jamNoteOff (n); pos = proc.player.playPos(); });
            proc.keyNoteInput (n, false);
            it = heldKeys.erase (it);
            recordRelease (n, pos);
        }
        else ++it;
    }
    return false;
}
} // namespace prv::ui
