#include "LanePads.h"
#include "PixelFont.h"
#include "InlineEdit.h"
#include "Panels.h"
#include "../engine/SongOps.h"

namespace prv::ui
{
// ============================================================================ THE ARRANGER (was THE LANE)
ArrangeLane::ArrangeLane (PaulaProcessor& p) : proc (p)
{
    setOpaque (true);
    setWantsKeyboardFocus (true);
    setMouseClickGrabsKeyboardFocus (false);   // (taken in mouseDown, so a click that only scrolls doesn't)
    ops.onDone = [this] (const juce::String& m) { keepVisible (proc.editorState.seqPos); changed (m); };
}

float ArrangeLane::colW() const    { return PixelFont::textWidth ("0000000", Theme::px); }   // (room for a short section name)
float ArrangeLane::headerH() const { return PixelFont::textHeight (Theme::px) * 2 + Theme::px * 4; }   // (section names over position numbers)
int ArrangeLane::tracksShown() const { return juce::jlimit (1, kMaxTracks, proc.song.numTracks); }

int ArrangeLane::preferredHeight() const
{
    return (int) std::ceil (headerH() + (float) std::min (tracksShown(), 8) * Theme::px * 5.0f + Theme::px * 2);   // (more than 8: thinner rows)
}

int ArrangeLane::visibleColumns() const
{
    return std::max (1, (int) ((float) getWidth() / colW()));
}

int ArrangeLane::currentPos() const
{
    if (proc.player.isPlaying() && proc.player.getMode() == Player::Mode::Song) return proc.player.uiSeqPos.load();
    return proc.editorState.seqPos;
}

void ArrangeLane::keepVisible (int pos)
{
    const int n = (int) proc.song.sequence.size();
    const int vis = visibleColumns();
    if (pos < first) first = pos;
    else if (pos >= first + vis) first = pos - vis + 1;
    first = juce::jlimit (0, std::max (0, n - vis), first);
}

juce::Rectangle<float> ArrangeLane::columnRect (int pos) const
{
    const int vis = visibleColumns();
    if (pos < first || pos >= first + vis || pos >= (int) proc.song.sequence.size()) return {};
    return { (float) (pos - first) * colW(), 0.0f, colW(), (float) getHeight() };
}

int ArrangeLane::columnAt (float x) const
{
    if (x < 0) return -1;
    const int pos = first + (int) (x / colW());
    return pos < (int) proc.song.sequence.size() && (pos - first) < visibleColumns() ? pos : -1;
}

juce::String ArrangeLane::sectionNameAt (int pos) const
{
    for (auto& s : proc.song.sections) if (s.pos == pos) return juce::String (s.name);
    return {};
}

juce::Colour ArrangeLane::sectionColour (int pos, int track) const
{
    // the colour of the section this position is in (by the section's number), or the track's own before any section
    const auto& sk = Theme::skin;
    int idx = -1;
    for (int i = 0; i < (int) proc.song.sections.size(); ++i)
        if (proc.song.sections[(size_t) i].pos <= pos) idx = i;
    return idx < 0 ? sk.track[track % 8] : sk.track[idx % 8];
}

void ArrangeLane::tick()
{
    const int pos = currentPos();
    const bool playing = proc.player.isPlaying();
    const int key = pos * 4096 + (playing ? proc.player.uiLine.load() : 0) + (playing ? 1 << 30 : 0);
    if (key == lastKey) return;
    lastKey = key;
    keepVisible (pos);
    repaint();
}

void ArrangeLane::paint (juce::Graphics& g)
{
    const auto& sk = Theme::skin;
    const float px = Theme::px;
    const auto& song = proc.song;
    g.fillAll (sk.bg);
    const float hh = headerH();
    const int nT = tracksShown();
    const float rowH = std::max (px * 2, ((float) getHeight() - hh - px * 2) / (float) nT);
    const float cw = colW();
    const int n = (int) song.sequence.size();
    const int cur = currentPos();
    const bool playing = proc.player.isPlaying() && proc.player.getMode() == Player::Mode::Song;
    const float gapX = std::max (1.0f, px * 0.5f), gapY = std::max (1.0f, px * 0.4f);
    const float rad = std::min (px * Theme::skin.round, rowH * 0.4f);

    // (PF-001) the highlighted positions: a band behind their clips
    const int selA = ops.selStart(), selB = ops.selEnd();
    if (ops.hasRange())
    {
        const float x0 = (float) (std::max (selA, first) - first) * cw, x1 = (float) (selB + 1 - first) * cw;
        if (x1 > 0 && x0 < (float) getWidth())
        {
            g.setColour (sk.hot.withAlpha (0.22f));
            g.fillRect (juce::Rectangle<float> (x0, 0.0f, x1 - x0, (float) getHeight() - 1.0f));
            g.setColour (sk.hot);
            g.drawRect (juce::Rectangle<float> (x0, 0.0f, x1 - x0, (float) getHeight() - 1.0f), std::max (1.0f, px * 0.5f));
        }
    }
    for (int pos = first; pos < n && pos < first + visibleColumns() + 1; ++pos)
    {
        const float x = (float) (pos - first) * cw;
        const bool isCur = pos == cur;
        // the header: a section's name where it starts (running on until the next), the position under it
        const auto name = sectionNameAt (pos);
        const auto num = juce::String (pos).paddedLeft ('0', 3);
        const float nameY = px * 1.0f, numY = px * 2.0f + PixelFont::textHeight (px);
        PixelFont::draw (g, num, x + px, numY, px, isCur ? sk.text : sk.dim);
        if (name.isNotEmpty())
        {
            int span = 1;
            while (pos + span < n && sectionNameAt (pos + span).isEmpty()) ++span;
            const float room = (float) span * cw - px * 2;
            juce::String shown = name.toUpperCase();
            while (shown.isNotEmpty() && PixelFont::textWidth (shown, px) - px > room) shown = shown.dropLastCharacters (1);
            g.setColour (sectionColour (pos, 0));
            g.fillRect (x + px * 0.25f, nameY, std::max (1.0f, px * 0.5f), PixelFont::textHeight (px));   // (a tick where it starts)
            PixelFont::draw (g, shown, x + px, nameY, px, sectionColour (pos, 0));
        }
        // the clips
        const int blk = song.safeBlock (song.sequence[(size_t) pos]);
        const auto& b = song.blocks[(size_t) blk];
        const int lines = std::max (1, b.lines);
        for (int t = 0; t < nT; ++t)
        {
            auto clip = juce::Rectangle<float> (x + gapX, hh + (float) t * rowH + gapY, cw - gapX * 2, rowH - gapY * 2);
            if (t >= song.numTracks) continue;
            int lo = 1000, hi = -1;
            for (int l = 0; l < b.lines; ++l)
            {
                const int nn = b.at (l, t).note;
                if (nn != 0 && nn != kNoteOff) { lo = std::min (lo, nn); hi = std::max (hi, nn); }
            }
            if (hi < 0)
            {
                g.setColour (sk.stripe);
                g.fillRoundedRectangle (clip, rad);
                continue;
            }
            const auto col = sectionColour (pos, t);
            g.setColour (col);
            g.fillRoundedRectangle (clip, rad);
            // its notes, small: across = when, up = how high (within the clip's own range)
            juce::RectangleList<float> dashes;
            const float dh = std::max (1.0f, std::min (px * 0.8f, clip.getHeight() * 0.25f));
            const float inner = clip.getHeight() - dh - gapY * 2;
            for (int l = 0; l < b.lines; ++l)
            {
                const int nn = b.at (l, t).note;
                if (nn == 0 || nn == kNoteOff) continue;
                int len = 1;
                while (l + len < b.lines && b.at (l + len, t).note == 0 && len < lines / 4) ++len;
                const float fx = clip.getX() + px * 0.5f + (clip.getWidth() - px) * (float) l / (float) lines;
                const float fw = std::max (1.0f, (clip.getWidth() - px) * (float) len / (float) lines - std::max (1.0f, px * 0.3f));
                const float fy = clip.getY() + gapY + (hi == lo ? inner * 0.5f : inner * (1.0f - (float) (nn - lo) / (float) (hi - lo)));
                dashes.addWithoutMerging ({ fx, fy, fw, dh });
            }
            g.setColour (juce::Colour (0xff14161a).withAlpha (0.6f));
            g.fillRectList (dashes);
        }
        if (isCur)
        {
            // the position being edited (or playing): ringed
            g.setColour (sk.text);
            g.drawRoundedRectangle (juce::Rectangle<float> (x + gapX * 0.5f, hh - gapY, cw - gapX, (float) nT * rowH + gapY * 2), rad + 1.0f, std::max (1.5f, px * 0.6f));
            if (playing)
            {
                const float frac = (float) proc.player.uiLine.load() / (float) lines;
                const float phx = std::round (x + gapX + (cw - gapX * 2) * juce::jlimit (0.0f, 1.0f, frac));
                g.setColour (sk.text);
                g.fillRect (phx, hh, std::max (1.0f, px * 0.5f), (float) nT * rowH);
            }
        }
    }
    // (PF-002) where the dragged highlight would go: a bar between two columns
    if (dragging && ! selecting && dropAt >= 0)
    {
        const float x = juce::jlimit (0.0f, (float) getWidth() - px, (float) (dropAt - first) * cw - px * 0.5f);
        g.setColour (sk.text);
        g.fillRect (x, 0.0f, std::max (2.0f, px), (float) getHeight());
    }
    // a hairline under the strip, between it and the pattern (the keyboard here: in the highlight colour)
    g.setColour (hasKeyboardFocus (false) ? sk.hot : sk.rule);
    g.fillRect (0.0f, (float) getHeight() - 1.0f, (float) getWidth(), 1.0f);
}

void ArrangeLane::mouseDown (const juce::MouseEvent& e)
{
    const int pos = columnAt ((float) e.x);
    dragFrom = dropAt = -1; dragging = selecting = pressedInside = false;
    if (pos < 0) return;
    grabKeyboardFocus();
    if (e.mods.isPopupMenu())
    {
        // (PG-005) the same menu as the SONG VIEW page and the SEQUENCE list
        ops.showMenu (pos);
        return;
    }
    if ((float) e.y < headerH() && ! e.mods.isShiftDown())
    {
        // (PF-001) the header: a click selects the whole section this position is in
        ops.selectSection (pos);
        dragFrom = pos; pressedInside = true;
        return;
    }
    if (e.mods.isShiftDown()) { ops.select (ops.anchor(), pos); changed ({}); return; }
    if (ops.hasRange() && pos >= ops.selStart() && pos <= ops.selEnd()) { dragFrom = pos; pressedInside = true; return; }   // (drag the highlight to move it)
    // a new position: go there (as before); dragging from here highlights a range
    if (onPick) onPick (pos); else { ops.select (pos, pos); changed ({}); }
    dragFrom = pos;
    selecting = true;
}

void ArrangeLane::mouseDrag (const juce::MouseEvent& e)
{
    if (dragFrom < 0) return;
    if (! dragging && e.getDistanceFromDragStart() < 6) return;
    dragging = true;
    const int n = (int) proc.song.sequence.size();
    const float x = juce::jlimit (0.0f, (float) getWidth() - 1.0f, (float) e.x);
    // held past an edge: the strip moves along
    if (e.x < 0 && first > 0) --first;
    else if (e.x > getWidth() && first + visibleColumns() < n) ++first;
    if (selecting)
    {
        const int pos = juce::jlimit (0, n - 1, first + (int) (x / colW()));
        if (pos != proc.editorState.seqPos || ! ops.hasRange()) { ops.select (dragFrom, pos); changed ({}); }
        return;
    }
    dropAt = juce::jlimit (0, n, first + juce::roundToInt (x / colW()));
    repaint();
}

void ArrangeLane::mouseUp (const juce::MouseEvent& e)
{
    const bool wasDrag = dragging, wasSelecting = selecting;
    const int drop = dropAt, from = dragFrom;
    dragging = selecting = false; dragFrom = dropAt = -1;
    if (wasDrag && ! wasSelecting && drop >= 0) { ops.moveTo (drop); repaint(); return; }
    // a plain click inside the highlight (no drag): that position alone
    if (! wasDrag && pressedInside && from >= 0 && (float) e.y >= headerH() && ! e.mods.isPopupMenu())
    {
        if (onPick) onPick (from); else { ops.select (from, from); changed ({}); }
    }
    pressedInside = false;
    repaint();
}

void ArrangeLane::mouseDoubleClick (const juce::MouseEvent& e)
{
    // (PG-003) the header: the section's name, edited where it stands
    const int pos = columnAt ((float) e.x);
    if (pos >= 0 && (float) e.y < headerH()) renameSectionAt (pos);
}

void ArrangeLane::renameSectionAt (int pos)
{
    const int n = (int) proc.song.sequence.size();
    if (pos < 0 || pos >= n) return;
    // the section this position is in: its name is edited at its first position. Before the first section (or with
    // none): a new section starting at this position.
    int start = -1;
    for (const auto& s : proc.song.sections) if (s.pos <= pos && s.pos > start) start = s.pos;
    const bool fresh = start < 0;
    if (fresh) start = pos;
    keepVisible (start);
    int span = 1;
    while (start + span < n && sectionNameAt (start + span).isEmpty()) ++span;
    const float px = Theme::px;
    const float x = (float) (start - first) * colW();
    const float w = juce::jlimit (colW() * 2.0f, std::max (colW() * 2.0f, (float) getWidth() - x), (float) span * colW());
    const auto area = juce::Rectangle<float> (x, 0.0f, w, PixelFont::textHeight (px) + px * 2.0f).getSmallestIntegerContainer();
    juce::Component::SafePointer<ArrangeLane> safe (this);
    openInlineEdit (nameEdit, *this, area, fresh ? juce::String() : sectionNameAt (start), 16, [safe, start, fresh] (const juce::String& typed)
    {
        if (safe == nullptr) return;
        auto& proc = safe->proc;
        auto secs = proc.song.sections;
        const int i = sectionAt (secs, start);
        juce::String msg;
        if (typed.isEmpty())
        {
            if (i < 0) { if (safe->returnFocus) safe->returnFocus(); return; }   // (nothing typed, nothing there)
            secs.erase (secs.begin() + i);
            msg = "SECTION NAME REMOVED AT POSITION " + juce::String (start).paddedLeft ('0', 3);
        }
        else
        {
            if (i >= 0 && juce::String (secs[(size_t) i].name) == typed) { if (safe->returnFocus) safe->returnFocus(); return; }
            if (i >= 0) secs[(size_t) i].name = typed.toStdString(); else secs.push_back ({ start, typed.toStdString() });
            msg = "SECTION \"" + typed + "\" STARTS AT POSITION " + juce::String (start).paddedLeft ('0', 3);
        }
        tidySections (secs, (int) proc.song.sequence.size());
        proc.history.structure (fresh ? "NEW SECTION" : "SECTION NAME");
        proc.withLock ([&] { std::swap (proc.song.sections, secs); });
        safe->changed (msg);
        if (safe->returnFocus) safe->returnFocus();
    });
}

bool ArrangeLane::keyPressed (const juce::KeyPress& k)
{
    const auto m = k.getModifiers();
    const int code = k.getKeyCode();
    const int n = (int) proc.song.sequence.size();
    if (m.isCommandDown() && ! m.isAltDown())
    {
        const auto ch = juce::CharacterFunctions::toLowerCase ((juce::juce_wchar) code);
        if (m.isShiftDown())
        {
            if (ch == 'v') { ops.pasteToBlock(); return true; }   // (PF-014)
        }
        else
        {
            if (ch == 'x') { ops.cut(); return true; }
            if (ch == 'c') { ops.copy(); return true; }
            if (ch == 'v') { ops.paste(); return true; }
            if (ch == 'd') { ops.duplicate(); return true; }
            if (ch == 'a') { ops.select (0, n - 1); changed ({}); return true; }
        }
    }
    const bool del = code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey;
    // (PB-002's rule, as in the SEQUENCE list: Cmd+Backspace takes positions out; a plain Delete is the page's)
    if (del && m.isCommandDown() && ! m.isShiftDown() && ! m.isAltDown()) { ops.remove(); return true; }
    if (del && ! m.isAnyModifierKeyDown()) { if (returnFocus) returnFocus(); if (keyToPage) keyToPage (k); return true; }
    if (code == juce::KeyPress::leftKey || code == juce::KeyPress::rightKey)
    {
        const int d = code == juce::KeyPress::leftKey ? -1 : 1;
        if (m.isAltDown()) { ops.moveBy (d); return true; }   // (PF-002 by key)
        if (! m.isCommandDown())
        {
            const int c = juce::jlimit (0, n - 1, proc.editorState.seqPos + d);
            ops.select (m.isShiftDown() ? ops.anchor() : c, c);
            keepVisible (c);
            changed ({});
            return true;
        }
    }
    if (code == juce::KeyPress::escapeKey || code == juce::KeyPress::returnKey) { if (returnFocus) returnFocus(); return code == juce::KeyPress::escapeKey; }
    // anything else (notes, space, undo ...) goes on to the pattern, which gets the keyboard back
    if (returnFocus) returnFocus();
    return false;
}

void ArrangeLane::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    const float d = std::abs (w.deltaX) > std::abs (w.deltaY) ? -w.deltaX : -w.deltaY;
    const int step = d > 0 ? 1 : d < 0 ? -1 : 0;
    const int n = (int) proc.song.sequence.size();
    first = juce::jlimit (0, std::max (0, n - visibleColumns()), first + step * 2);
    repaint();
}

// ============================================================================ THE PADS
PadPanel::PadPanel (PaulaProcessor& p) : proc (p)
{
    addAndMakeVisible (bankDown);
    addAndMakeVisible (bankUp);
    bankDown.setClickingTogglesState (false);
    bankUp.setClickingTogglesState (false);
    bankDown.onClick = [this] { setBank (bank() - 1); };
    bankUp.onClick = [this] { setBank (bank() + 1); };
    for (int t = 0; t < kMaxTracks; ++t) lastNotes[t] = proc.player.uiNotes[t].load();
    startTimerHz (30);
}

PadPanel::~PadPanel() { stopTimer(); }

int PadPanel::bank() const { return juce::jlimit (0, 3, proc.editorState.padBank); }

void PadPanel::setBank (int b)
{
    b = juce::jlimit (0, 3, b);
    if (b == proc.editorState.padBank) return;
    proc.editorState.padBank = b;
    for (auto& f : flash) f = 0;
    if (onBank) onBank();
    repaint();
}

float PadPanel::titleH() const { return PixelFont::textHeight (Theme::px) + Theme::px * 3; }

float PadPanel::sideW() const
{
    // the strip (two rows of eight): the title and the bank down the left, not over the top
    return isStrip() ? PixelFont::textWidth ("PADS A", Theme::px) + Theme::px * 4 : 0.0f;
}

bool PadPanel::isStrip() const { return getWidth() >= getHeight() * 3; }

void PadPanel::resized()
{
    const float px = Theme::px;
    const float th = titleH();
    const int bw = (int) (PixelFont::textWidth ("+", px) + px * 4);
    const int bh = (int) (th - px);
    if (isStrip())
    {
        const int x0 = (int) px * 2;
        bankDown.setBounds (x0, (int) (th + px), bw, bh);
        bankUp.setBounds (bankDown.getRight() + (int) px, (int) (th + px), bw, bh);
        return;
    }
    bankUp.setBounds (getWidth() - bw - (int) px, (int) (px * 0.5f), bw, bh);
    bankDown.setBounds (bankUp.getX() - bw - (int) px, (int) (px * 0.5f), bw, bh);
}

int PadPanel::columns() const
{
    // four by four, or (a strip under the pattern) two rows of eight
    return isStrip() ? 8 : 4;
}

juce::Rectangle<float> PadPanel::padArea() const
{
    auto r = isStrip() ? getLocalBounds().toFloat().withTrimmedLeft (sideW()).reduced (Theme::px)
                       : getLocalBounds().toFloat().withTrimmedTop (titleH() + Theme::px).reduced (Theme::px);
    const int cols = columns(), rows = 16 / cols;
    // square four by four; two rows of eight may be wider than tall (a strip under the pattern)
    const float cw = r.getWidth() / (float) cols;
    const float ch = std::min (cw, r.getHeight() / (float) rows);
    const float w = cols == 4 ? std::min (cw, ch) * 4.0f : r.getWidth();
    return { r.getCentreX() - w * 0.5f, r.getY(), w, ch * (float) rows };
}

juce::Rectangle<float> PadPanel::padRect (int i) const
{
    if (i < 0 || i >= 16) return {};
    const auto a = padArea();
    const int cols = columns(), rows = 16 / cols;
    const float cw = a.getWidth() / (float) cols, ch = a.getHeight() / (float) rows, g = std::max (2.0f, Theme::px);
    // pad 1 at the bottom left, like a drum machine: 1-4 (1-8) along the bottom, 13-16 (9-16) along the top
    const int col = i % cols, row = rows - 1 - i / cols;
    return { a.getX() + (float) col * cw + g * 0.5f, a.getY() + (float) row * ch + g * 0.5f, cw - g, ch - g };
}

int PadPanel::preferredHeightFor (int width) const
{
    // two rows of eight across this width: each as tall as its number and name
    const float cell = std::min (((float) width - Theme::px * 2) / 8.0f, PixelFont::textHeight (Theme::px) * 2 + Theme::px * 5);
    return (int) std::ceil (Theme::px * 2 + cell * 2);
}

int PadPanel::padAt (juce::Point<float> p) const
{
    for (int i = 0; i < 16; ++i) if (padRect (i).contains (p)) return i;
    return -1;
}

void PadPanel::paint (juce::Graphics& g)
{
    const auto& P = Theme::palFor (*this);
    const auto& sk = Theme::skin;
    const float px = Theme::px;
    Theme::panelBox (g, getLocalBounds().toFloat(), {}, P);
    // the title and the bank
    const auto title = juce::String ("PADS ") + juce::String::charToString ((juce::juce_wchar) ('A' + bank()));
    if (isStrip()) PixelFont::drawLeft (g, title, juce::Rectangle<float> (px * 2, px * 0.5f, sideW() - px * 2, titleH()), px, P.ink);
    else PixelFont::drawLeft (g, title, juce::Rectangle<float> (px * 2, 0, (float) bankDown.getX() - px * 3, titleH()), px, P.ink);
    for (int i = 0; i < 16; ++i)
    {
        const auto r = padRect (i);
        const int ins = bank() * 16 + i;
        const bool exists = ins < kMaxInstruments;
        const auto& in = proc.song.instruments[(size_t) std::min (ins, kMaxInstruments - 1)];
        const bool used = exists && (! in.data.empty() || in.isPlugin());
        const float lit = std::max (flash[i], held == i ? 1.0f : 0.0f);
        const auto col = sk.track[i % 8];
        const float rad = std::max (1.0f, px * std::max (0.6f, sk.round));
        auto face = used ? P.light : P.panel.darker (0.1f);
        if (! exists) face = P.panel;
        face = face.interpolatedWith (col, lit * 0.85f);
        g.setColour (face);
        g.fillRoundedRectangle (r, rad);
        if (! sk.smoothType) Theme::bevel (g, r, held != i, std::max (1.0f, px * 0.5f), P);
        if (! exists) continue;
        // its colour along the foot (a lit LED on HARDWARE's pads)
        const float fh = std::max (2.0f, px * 0.7f);
        g.setColour (col.withAlpha (used ? (sk.leds ? 0.45f + 0.55f * lit : 0.9f) : 0.3f));
        g.fillRoundedRectangle (r.getX() + px * 1.5f, r.getBottom() - fh - px * 1.2f, r.getWidth() - px * 3, fh, fh * 0.5f);
        // the number, and the name as far as it fits
        const auto ink = lit > 0.5f ? juce::Colour (0xff14161a) : (used ? P.ink : P.faint);
        PixelFont::draw (g, juce::String (ins + 1).paddedLeft ('0', 2), r.getX() + px * 1.5f, r.getY() + px * 1.5f, px, ink);
        if (used)
        {
            juce::String nm = juce::String (in.name).toUpperCase().trim();
            const float room = r.getWidth() - px * 3;
            const float npx = px;
            while (nm.isNotEmpty() && PixelFont::textWidth (nm, npx) - npx > room) nm = nm.dropLastCharacters (1);
            if (r.getHeight() >= PixelFont::textHeight (px) * 2 + px * 4)
                PixelFont::draw (g, nm, r.getX() + px * 1.5f, r.getY() + px * 3.0f + PixelFont::textHeight (px), npx, ink);
        }
    }
}

void PadPanel::mouseDown (const juce::MouseEvent& e)
{
    const int i = padAt (e.position);
    if (i < 0) return;
    const int ins = bank() * 16 + i;
    if (ins >= kMaxInstruments) return;
    held = i;
    flash[i] = 1.0f;
    repaint();
    if (onPadDown) onPadDown (ins);
}

void PadPanel::mouseUp (const juce::MouseEvent&)
{
    if (held < 0) return;
    held = -1;
    repaint();
    if (onPadUp) onPadUp();
}

void PadPanel::timerCallback()
{
    bool changed = false;
    // a pad lights when its instrument plays on any track
    for (int t = 0; t < kMaxTracks; ++t)
    {
        const int n = proc.player.uiNotes[t].load();
        if (n != lastNotes[t])
        {
            lastNotes[t] = n;
            const int ins = proc.player.uiTrackInstr[t].load() - bank() * 16;
            if (ins >= 0 && ins < 16) { flash[ins] = 1.0f; changed = true; }
        }
    }
    for (auto& f : flash)
        if (f > 0.0f) { f = f < 0.04f ? 0.0f : f * 0.82f; changed = true; }
    if (changed) repaint();
}
} // namespace prv::ui
