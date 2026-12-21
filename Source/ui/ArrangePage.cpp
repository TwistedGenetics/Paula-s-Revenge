// Paula's Revenge - full-size song arrangement page
#include "ArrangePage.h"
#include "modern/ModernTheme.h"
#include "InlineEdit.h"
#include "Panels.h"
#include "ChoiceBox.h"
#include "../engine/SongOps.h"

namespace prv::ui
{
ArrangePage::ArrangePage (PaulaProcessor& p) : proc (p)
{
    ops.onDone = [this] (const juce::String& m) { changed (m); };
    setWantsKeyboardFocus (true);
    setOpaque (true);
    upBtn.onClick     = [this] { moveSelection (-1); };
    downBtn.onClick   = [this] { moveSelection (1); };
    copyBtn.onClick   = [this] { copySelection(); };
    cutBtn.onClick    = [this] { cutSelection(); };
    pasteBtn.onClick  = [this] { paste(); };
    repeatBtn.onClick = [this] { repeatSelection(); };
    insertBtn.onClick = [this] { insertBlock (blockBox.getValue()); };
    newBtn.onClick    = [this] { ops.insertNewBlock(); };   // (PF-006)
    pasteBlockBtn.onClick = [this] { ops.pasteToBlock(); };   // (PF-014)
    setBtn.onClick    = [this] { setBlock (blockBox.getValue()); };
    deleteBtn.onClick = [this] { deleteSelection(); };
    undoBtn.onClick   = [this] { proc.history.undo(); opened(); };
    redoBtn.onClick   = [this] { proc.history.redo(); opened(); };
    closeBtn.onClick  = [this] { if (onClose) onClose(); };
    sectionBtn.onClick = [this]
    {
        juce::Component::SafePointer<ArrangePage> safe (this);
        editSectionDialog (proc, selStart(), [safe] (const juce::String& m) { if (safe != nullptr) safe->changed (m); });
    };
    loopSectBtn.onClick = [this]
    {
        proc.editorState.sectionLoop = loopSectBtn.getToggleState();
        syncSectionLoop (proc);
        changed (proc.editorState.sectionLoop ? "LOOPING THE SELECTED POSITION'S SECTION" : "SECTION LOOP OFF");
    };
    blockBox.format = [] (int v) { return juce::String (v).paddedLeft ('0', 3); };
    blockBox.labelChars = 6;
    for (auto* c : std::initializer_list<juce::Component*> { &upBtn, &downBtn, &copyBtn, &cutBtn, &pasteBtn, &repeatBtn,
                                                             &insertBtn, &blockBox, &setBtn, &deleteBtn, &undoBtn, &redoBtn, &closeBtn, &sectionBtn, &loopSectBtn, &newBtn, &pasteBlockBtn })
        addAndMakeVisible (c);
}

void ArrangePage::opened()
{
    const int n = (int) proc.song.sequence.size();
    juce::ignoreUnused (n);
    ops.clamp();   // (keeps a highlight made in the sequence panel)
    blockBox.setRange (0, (int) proc.song.blocks.size() - 1);
    blockBox.setValue (proc.song.sequence[(size_t) cursorPos()]);
    ensureVisible();
    grabKeyboardFocus();
    repaint();
}

void ArrangePage::tick()
{
    if (proc.player.isPlaying()) { repaint (listArea.toNearestInt()); repaint (mapArea.toNearestInt()); }
}

// ------------------------------------------------------------------ editing
void ArrangePage::changed (const juce::String& status)
{
    auto& st = proc.editorState;
    const int n = (int) proc.song.sequence.size();
    juce::ignoreUnused (n);
    ops.clamp();
    st.block = proc.song.safeBlock (proc.song.sequence[(size_t) cursorPos()]);
    syncSectionLoop (proc);
    loopSectBtn.setToggleState (st.sectionLoop, juce::dontSendNotification);
    blockBox.setRange (0, (int) proc.song.blocks.size() - 1);
    blockBox.setValue (proc.song.sequence[(size_t) cursorPos()]);
    ensureVisible();
    repaint();
    if (onChanged) onChanged();
    if (onStatus && status.isNotEmpty()) onStatus (status);
}

void ArrangePage::select (int from, int to) { ops.select (from, to); changed ({}); }
void ArrangePage::moveSelection (int delta)       { ops.moveBy (delta); }
void ArrangePage::moveSelectionTo (int insertBefore) { ops.moveTo (insertBefore); }
void ArrangePage::copySelection()                 { ops.copy(); }
void ArrangePage::cutSelection()                  { ops.cut(); }
void ArrangePage::paste()                         { ops.paste(); }
void ArrangePage::repeatSelection()               { ops.duplicate(); }
void ArrangePage::deleteSelection()               { ops.remove(); }
void ArrangePage::insertBlock (int blk)           { ops.insertBlock (blk); }
void ArrangePage::setBlock (int blk)              { ops.setBlock (blk); }

// ------------------------------------------------------------------ layout / paint
void ArrangePage::resized()
{
    const float px = Theme::px;
    const int rowHgt = (int) (px * 11);
    const int gap = (int) std::max (2.0f, px);
    auto r = getLocalBounds().reduced (gap);
    titleArea = r.removeFromTop (rowHgt).toFloat();
    r.removeFromTop (gap);
    auto row3 = r.removeFromBottom (rowHgt); r.removeFromBottom (gap);
    auto row2 = r.removeFromBottom (rowHgt); r.removeFromBottom (gap);
    auto row1 = r.removeFromBottom (rowHgt); r.removeFromBottom (gap * 2);
    {
        // widths follow the labels so DUPLICATE fits at full size
        std::vector<PixButton*> bs { &upBtn, &downBtn, &copyBtn, &cutBtn, &pasteBtn, &pasteBlockBtn, &repeatBtn };
        float total = 0; for (auto* b : bs) total += (float) b->getButtonText().length() + 2.0f;
        const float unit = (row1.getWidth() - gap * 6) / total;
        for (auto* b : bs)
        {
            const int w = b == bs.back() ? row1.getWidth() : (int) (unit * ((float) b->getButtonText().length() + 2.0f));
            b->setBounds (row1.removeFromLeft (w)); row1.removeFromLeft (gap);
        }
    }
    {
        const int w = (row2.getWidth() - gap * 4) / 6;
        newBtn.setBounds (row2.removeFromLeft (w)); row2.removeFromLeft (gap);
        insertBtn.setBounds (row2.removeFromLeft (w)); row2.removeFromLeft (gap);
        blockBox.setBounds (row2.removeFromLeft (w * 2)); row2.removeFromLeft (gap);
        setBtn.setBounds (row2.removeFromLeft (w)); row2.removeFromLeft (gap);
        deleteBtn.setBounds (row2);
    }
    {
        // LOOP SECTION needs the most room
        const float unit = (row3.getWidth() - gap * 4) / 6.6f;
        sectionBtn.setBounds (row3.removeFromLeft ((int) (unit * 1.3f))); row3.removeFromLeft (gap);
        loopSectBtn.setBounds (row3.removeFromLeft ((int) (unit * 2.2f))); row3.removeFromLeft (gap);
        undoBtn.setBounds (row3.removeFromLeft ((int) unit)); row3.removeFromLeft (gap);
        redoBtn.setBounds (row3.removeFromLeft ((int) unit)); row3.removeFromLeft (gap);
        closeBtn.setBounds (row3);
    }
    mapArea = r.removeFromBottom ((int) (px * 16)).toFloat();
    r.removeFromBottom (gap);
    listArea = r.toFloat();
}

void ArrangePage::scrollFromMap (float x)
{
    const int n = (int) proc.song.sequence.size();
    if (n <= 0) return;
    const int at = juce::jlimit (0, n - 1, (int) ((x - mapArea.getX()) / std::max (1.0f, mapArea.getWidth()) * n));
    scroll = juce::jlimit (0, std::max (0, n - visibleRows()), at - visibleRows() / 2);
    repaint();
}

void ArrangePage::paintMap (juce::Graphics& g)
{
    // every song position as a column: its block's notes per track (in the tracks' colours), the sections,
    // the playing position, and a frame round the positions the list shows
    const auto& sk = Theme::skin;
    const float px = Theme::px;
    g.setColour (sk.bg);
    g.fillRect (mapArea);
    const int n = (int) proc.song.sequence.size();
    const int nt = std::max (1, proc.song.numTracks);
    auto in = mapArea.reduced (px);
    const float colW = in.getWidth() / (float) std::max (1, n);
    const float laneH = in.getHeight() / (float) nt;
    for (int p = 0; p < n; ++p)
    {
        const auto& b = proc.song.blocks[(size_t) proc.song.safeBlock (proc.song.sequence[(size_t) p])];
        for (int t = 0; t < nt; ++t)
        {
            int notes = 0;
            for (int l = 0; l < b.lines; ++l) if (b.at (l, t).note > 0 && b.at (l, t).note <= kNoteMax) ++notes;
            if (notes == 0) continue;
            const float dens = juce::jlimit (0.25f, 1.0f, (float) notes / (float) std::max (1, b.lines / 4));   // (busier = brighter)
            g.setColour (sk.track[t].withAlpha (dens));
            g.fillRect (in.getX() + p * colW, in.getY() + t * laneH, std::max (1.0f, colW - (colW > 3 ? 1.0f : 0.0f)), std::max (1.0f, laneH - 1.0f));
        }
        if (sectionAt (proc.song.sections, p) >= 0 && (p == 0 || sectionAt (proc.song.sections, p) != sectionAt (proc.song.sections, p - 1)))
        {
            g.setColour (sk.hot);
            g.fillRect (in.getX() + p * colW, mapArea.getY(), std::max (1.0f, px * 0.5f), mapArea.getHeight());
        }
    }
    const int playPos = proc.player.getMode() == Player::Mode::Song ? proc.shownPosition().seqPos : -1;
    if (playPos >= 0 && playPos < n)
    {
        g.setColour (sk.text);
        g.fillRect (in.getX() + (playPos + 0.5f) * colW - px * 0.5f, mapArea.getY(), px, mapArea.getHeight());
    }
    if (n > 0)
    {
        const int last = std::min (n, scroll + visibleRows());
        auto view = juce::Rectangle<float> (in.getX() + scroll * colW, mapArea.getY(), std::max (px * 2, (last - scroll) * colW), mapArea.getHeight());
        g.setColour (sk.text);
        g.drawRect (view, std::max (1.0f, px * 0.5f));
    }
    Theme::bevel (g, mapArea, false, std::max (1.0f, px * 0.5f));
}

float ArrangePage::tagX() const
{
    return listArea.getRight() - (PixelFont::textWidth ("WWWWWWWWWWWW", Theme::px) + Theme::px * 4);
}

int ArrangePage::rowAt (float y) const { return scroll + (int) std::floor ((y - listArea.getY()) / rowH()); }

void ArrangePage::ensureVisible()
{
    const int cur = cursorPos();
    if (cur < scroll) scroll = cur;
    else if (cur >= scroll + visibleRows()) scroll = cur - visibleRows() + 1;
    scroll = juce::jlimit (0, std::max (0, (int) proc.song.sequence.size() - visibleRows()), scroll);
}

void ArrangePage::paintPreview (juce::Graphics& g, juce::Rectangle<float> area, int blk)
{
    // one lane per track; a mark wherever a note starts
    const auto& sk = Theme::skin;
    const auto& b = proc.song.blocks[(size_t) proc.song.safeBlock (blk)];
    const int nt = proc.song.numTracks;
    g.setColour (sk.bg.brighter (0.05f));
    g.fillRect (area);
    const float laneH = area.getHeight() / (float) nt;
    const float colW = area.getWidth() / (float) std::max (1, b.lines);
    for (int t = 0; t < nt; ++t)
    {
        g.setColour (sk.track[t]);
        for (int l = 0; l < b.lines; ++l)
        {
            const auto& c = b.at (l, t);
            if (c.note > 0 && c.note <= kNoteMax)
                g.fillRect (area.getX() + l * colW, area.getY() + t * laneH + 1.0f, std::max (1.5f, colW * 0.8f), std::max (1.0f, laneH - 2.0f));
        }
    }
    Theme::bevel (g, area, false, 1.0f);
}

void ArrangePage::mouseMove (const juce::MouseEvent& e) { mousePos = e.position; }

juce::String ArrangePage::laneTip (juce::Point<float> p) const
{
    if (! modern::live().polar()) return {};
    const int nt = std::max (1, proc.song.numTracks);
    for (const auto& [blk, r] : previewRects)
        if (r.contains (p))
        {
            const int t = juce::jlimit (0, nt - 1, (int) ((p.y - r.getY()) / (r.getHeight() / (float) nt)));
            const auto own = juce::String (proc.song.trackNames[(size_t) t]);
            return "TRACK " + juce::String (t + 1) + (own.isNotEmpty() ? ": " + own.toUpperCase() : juce::String()) + " - BLOCK " + juce::String (blk).paddedLeft ('0', 3);
        }
    return {};
}

juce::String ArrangePage::getTooltip() { return laneTip (mousePos); }

void ArrangePage::paint (juce::Graphics& g)
{
    previewRects.clear();
    const auto& sk = Theme::skin;
    const float px = Theme::px;
    g.fillAll (Theme::panel);
    const juce::String title = "SONG VIEW   SONG LENGTH " + juce::String ((int) proc.song.sequence.size())
                             + "   BLOCKS " + juce::String ((int) proc.song.blocks.size());
    PixelFont::drawLeft (g, title, titleArea, px, Theme::ink);

    g.setColour (sk.bg);
    g.fillRect (listArea);
    const int n = (int) proc.song.sequence.size();
    const float rh = rowH();
    const int playPos = proc.player.getMode() == Player::Mode::Song ? proc.shownPosition().seqPos : -1;
    g.saveState();
    g.reduceClipRegion (listArea.toNearestInt());
    for (int i = 0; i <= visibleRows(); ++i)
    {
        const int row = scroll + i;
        if (row >= n) break;
        auto rr = juce::Rectangle<float> (listArea.getX(), listArea.getY() + i * rh, listArea.getWidth(), rh);
        const bool sel = row >= selStart() && row <= selEnd();
        if (sel) { g.setColour (sk.band); g.fillRect (rr); }
        if (row == cursorPos()) { g.setColour (sk.text); g.drawRect (rr.reduced (1.0f), std::max (1.0f, px * 0.75f)); }
        const int blk = proc.song.sequence[(size_t) row];
        const float ty = std::round (rr.getCentreY() - 3.5f * px);
        if (row == playPos) PixelFont::draw (g, juce::String::charToString ((juce::juce_wchar) 1), rr.getX() + px * 2, ty, px, sk.hot);
        PixelFont::draw (g, juce::String (row).paddedLeft ('0', 3) + "   BLOCK " + juce::String (blk).paddedLeft ('0', 3),
                         rr.getX() + px * 9, ty, px, sk.text);
        const float textW = px * PixelFont::kCellW * 19 + px * 12;
        // section: divider line above the row and its name at the right
        const int si = sectionAt (proc.song.sections, row);
        const juce::String tag = si >= 0 ? shownName (juce::String (proc.song.sections[(size_t) si].name)) : juce::String();
        const float tagW = PixelFont::textWidth ("WWWWWWWWWWWW", px) + px * 4;   // room for 12 characters
        auto prev = rr.withTrimmedLeft (textW).withTrimmedRight (tagW);
        // (Production Workflow item 43, POLAR) a block played more than once: a chain link and its count before the preview
        if (const int uses = (int) std::count (proc.song.sequence.begin(), proc.song.sequence.end(), blk); uses > 1 && modern::live().polar())
        {
            auto badge = prev.removeFromLeft (PixelFont::textWidth ("x99", px) + px * 10);
            const float lh = px * 3.2f, lw = px * 5.0f, cy = rr.getCentreY(), bx = badge.getX() + px;
            const float sw = std::max (1.0f, px * 0.7f);
            g.setColour (sk.hot);
            g.drawRoundedRectangle (bx, cy - lh * 0.5f - px * 0.6f, lw, lh, lh * 0.5f, sw);
            g.drawRoundedRectangle (bx + lw * 0.55f, cy - lh * 0.5f + px * 0.6f, lw, lh, lh * 0.5f, sw);
            PixelFont::draw (g, "x" + juce::String (uses), bx + lw * 1.55f + px * 1.5f, ty, px, sk.hot);
        }
        paintPreview (g, prev.reduced (px * 2, px * 2), blk);
        previewRects.push_back ({ blk, prev.reduced (px * 2, px * 2) });   // (item 11)
        if (proc.editorState.sectionLoop && row >= proc.player.songLoopStart() && row <= proc.player.songLoopEnd())
        {
            g.setColour (sk.hot);
            g.fillRect (rr.getX() + px * 6.5f, rr.getY(), px * 1.5f, rh);
        }
        if (si >= 0)
        {
            g.setColour (sk.hot);
            g.fillRect (rr.getX(), rr.getY(), rr.getWidth(), std::max (1.5f, px));
            juce::String t = tag;
            while (t.length() > 1 && PixelFont::textWidth (t, px) > tagW - px * 2) t = t.dropLastCharacters (1);
            PixelFont::draw (g, t, rr.getRight() - PixelFont::textWidth (t, px) - px * 2, ty, px, sk.hot);
        }
    }
    // drop marker while dragging
    if (dragging && ! selecting && dropAt >= 0)
    {
        const float y = listArea.getY() + (dropAt - scroll) * rh;
        g.setColour (sk.hot);
        g.fillRect (listArea.getX(), y - px, listArea.getWidth(), px * 2);
    }
    g.restoreState();
    Theme::bevel (g, listArea, false, std::max (1.0f, px * 0.5f));
    paintMap (g);

    if (hasKeyboardFocus (true))
    {
        g.setColour (Theme::ink);
        g.drawRect (getLocalBounds().toFloat(), std::max (2.0f, px * 0.5f));
    }
}

// ------------------------------------------------------------------ mouse & keys
void ArrangePage::showPositionMenu (int row)
{
    if (row < 0 || row >= (int) proc.song.sequence.size()) return;
    // right-click: the usual edits on the highlighted positions (or this one)
    ops.showMenu (row);   // (PG-005) the same menu as the ARRANGER and the SEQUENCE list
}

void ArrangePage::mouseDown (const juce::MouseEvent& e)
{
    grabKeyboardFocus();
    if (mapArea.contains (e.position)) { mapDragging = true; scrollFromMap (e.position.x); return; }
    if (! listArea.contains (e.position)) return;
    const int row = rowAt (e.position.y);
    const int n = (int) proc.song.sequence.size();
    if (row < 0 || row >= n) return;
    if (e.mods.isPopupMenu()) { showPositionMenu (row); return; }
    // (the label zone at the right: a double-click edits the section's name there - PG-003; SECTION and the right-click still ask)
    selecting = false;
    if (e.mods.isShiftDown()) { ops.select (ops.anchor(), row); changed ({}); return; }
    if (row >= selStart() && row <= selEnd()) { dragFrom = row; return; }   // drag the highlight to move it
    // a new position: dragging from here highlights a range
    ops.select (row, row);
    dragFrom = row;
    selecting = true;
    changed ({});
}

void ArrangePage::mouseDrag (const juce::MouseEvent& e)
{
    if (mapDragging) { scrollFromMap (e.position.x); return; }
    if (dragFrom < 0) return;
    if (! dragging && e.getDistanceFromDragStart() < 6) return;
    dragging = true;
    lastDragY = e.position.y;
    auto place = [this]
    {
        const float y = juce::jlimit (listArea.getY(), listArea.getBottom() - 1.0f, lastDragY);
        if (selecting)
        {
            // highlighting: from where the drag started to the row under the mouse
            const int row = juce::jlimit (0, (int) proc.song.sequence.size() - 1, rowAt (y));
            if (row != cursorPos()) { ops.select (dragFrom, row); changed ({}); }
            return;
        }
        const float rel = (y - listArea.getY()) / rowH();
        dropAt = juce::jlimit (0, (int) proc.song.sequence.size(), scroll + juce::roundToInt (rel));
        repaint();
    };
    // held past the top or bottom: scroll at a steady pace
    edgeScroll.onStep = [this, place] (int dir)
    {
        scroll = juce::jlimit (0, std::max (0, (int) proc.song.sequence.size() - visibleRows()), scroll + dir);
        place();
    };
    edgeScroll.update (e.position.y < listArea.getY() ? e.position.y - listArea.getY()
                         : (e.position.y > listArea.getBottom() ? e.position.y - listArea.getBottom() : 0.0f), rowH());
    place();
}

void ArrangePage::mouseUp (const juce::MouseEvent&)
{
    edgeScroll.stop();
    mapDragging = false;
    if (dragging && ! selecting && dropAt >= 0) moveSelectionTo (dropAt);
    dragging = selecting = false; dragFrom = dropAt = -1;
    repaint();
}

void ArrangePage::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! listArea.contains (e.position)) return;
    const int row = rowAt (e.position.y);
    if (row < 0 || row >= (int) proc.song.sequence.size()) return;
    if (e.position.x >= tagX()) { renameSectionAt (row); return; }   // (PG-003) the section's name, where it stands
    // double-click a position to edit its block in the pattern
    if (onClose) onClose();
}

void ArrangePage::renameSectionAt (int row)
{
    const int n = (int) proc.song.sequence.size();
    if (row < 0 || row >= n || row < scroll || row >= scroll + visibleRows()) return;
    const int i = sectionAt (proc.song.sections, row);
    const auto area = juce::Rectangle<float> (tagX(), listArea.getY() + (float) (row - scroll) * rowH(), listArea.getRight() - tagX(), rowH()).reduced (0.0f, Theme::px).getSmallestIntegerContainer();
    juce::Component::SafePointer<ArrangePage> safe (this);
    openInlineEdit (nameEdit, *this, area, i >= 0 ? juce::String (proc.song.sections[(size_t) i].name) : juce::String(), 16, [safe, row] (const juce::String& typed)
    {
        if (safe == nullptr) return;
        auto& proc = safe->proc;
        auto secs = proc.song.sections;
        const int k = sectionAt (secs, row);
        juce::String msg;
        if (typed.isEmpty())
        {
            if (k < 0) { safe->grabKeyboardFocus(); return; }
            secs.erase (secs.begin() + k);
            msg = "SECTION NAME REMOVED AT POSITION " + juce::String (row).paddedLeft ('0', 3);
        }
        else
        {
            if (k >= 0 && juce::String (secs[(size_t) k].name) == typed) { safe->grabKeyboardFocus(); return; }
            if (k >= 0) secs[(size_t) k].name = typed.toStdString(); else secs.push_back ({ row, typed.toStdString() });
            msg = "SECTION \"" + typed + "\" STARTS AT POSITION " + juce::String (row).paddedLeft ('0', 3);
        }
        tidySections (secs, (int) proc.song.sequence.size());
        proc.history.structure (k >= 0 ? "SECTION NAME" : "NEW SECTION");
        proc.withLock ([&] { std::swap (proc.song.sections, secs); });
        safe->changed (msg);
        safe->grabKeyboardFocus();
    });
}

void ArrangePage::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    const int n = wheel (w);
    if (n == 0) return;
    scroll = juce::jlimit (0, std::max (0, (int) proc.song.sequence.size() - visibleRows()), scroll + n);
    repaint();
}

bool ArrangePage::keyPressed (const juce::KeyPress& k)
{
    const auto m = k.getModifiers();
    const int code = k.getKeyCode();
    const int n = (int) proc.song.sequence.size();
    if (m.isCommandDown())
    {
        const auto ch = juce::CharacterFunctions::toLowerCase ((juce::juce_wchar) code);
        if (ch == 'c') { copySelection(); return true; }
        if (ch == 'x') { cutSelection(); return true; }
        if (ch == 'v') { if (m.isShiftDown()) ops.pasteToBlock(); else paste(); return true; }   // (PF-014: Cmd+Shift+V)
        if (ch == 'd') { repeatSelection(); return true; }
        if (ch == 'a') { select (0, n - 1); return true; }
        if (ch == 'z') { if (m.isShiftDown()) proc.history.redo(); else proc.history.undo(); opened(); return true; }
        return false;
    }
    if (m.isAltDown() && (code == juce::KeyPress::upKey || code == juce::KeyPress::downKey)) { moveSelection (code == juce::KeyPress::upKey ? -1 : 1); return true; }
    if (code == juce::KeyPress::upKey || code == juce::KeyPress::downKey)
    {
        const int c = juce::jlimit (0, n - 1, cursorPos() + (code == juce::KeyPress::upKey ? -1 : 1));
        ops.select (m.isShiftDown() ? ops.anchor() : c, c);
        changed ({});
        return true;
    }
    if (code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey) { deleteSelection(); return true; }
    if (code == juce::KeyPress::returnKey || code == juce::KeyPress::escapeKey) { if (onClose) onClose(); return true; }
    return false;
}
} // namespace prv::ui
