// Paula's Revenge - side panels
#include "PolarMenu.h"
#include "../project/StorageLocations.h"
#include "Panels.h"
#include "BankEdit.h"   // (MOD-V4 B)
#include "InlineEdit.h"
#include "../SongFile.h"
#include "../engine/SongOps.h"
#include "../engine/Groove.h"
#include "../engine/Slicer.h"
#include "../engine/BreakTools.h"
#include "ChoiceBox.h"
#include "Tooltips.h"
#include "LoadAsk.h"
#include "modern/ModernTheme.h"
#include "modern/PolarPaint.h"

namespace prv::ui
{
// =========================================================================== PixList
int PixList::maxScroll() const { return std::max (0, (getNumRows ? getNumRows() : 0) - visibleRows()); }

juce::Rectangle<float> PixList::thumb() const
{
    const auto t = track();
    const int n = getNumRows ? getNumRows() : 0;
    if (n <= visibleRows()) return t;
    const float h = std::max (barWidth(), t.getHeight() * visibleRows() / (float) n);
    const float y = t.getY() + (t.getHeight() - h) * scroll / (float) std::max (1, maxScroll());
    return { t.getX(), y, t.getWidth(), h };
}

bool PixList::isModern() const { return modernRowH > 0 && modern::appliesTo (*this); }
bool PixList::isPolarRows() const { return modern::live().polar() && modern::appliesTo (*this) && (paintPolarRow != nullptr || (modernRowH <= 0 && getRowText != nullptr)); }
void PixList::plainPolarRow (juce::Graphics& g, int row, juce::Rectangle<float> r)
{
    // (PW.7) any other list's row in the approved look: its stripe, star or play mark, its words, its picture, its status
    namespace P = modern::polar; const auto& T = modern::live();
    auto a = r.reduced (T.s (7), 0);
    if (getRowStripe) if (const auto c = getRowStripe (row); ! c.isTransparent()) { g.setColour (c); g.fillRect (r.withWidth (T.s (3))); }
    if (getRowStar) { const auto m = a.removeFromLeft (T.s (16)); if (const auto c = getRowStar (row); ! c.isTransparent()) { juce::Path s; s.addStar (m.getCentre(), 5, T.s (2.6f), T.s (5.8f), 0.0f); g.setColour (c); g.fillPath (s); } }
    if (playing >= 0) { const auto m = a.removeFromLeft (T.s (13)); if (row == playing) { juce::Path t; t.addTriangle (m.getX(), m.getCentreY() - T.s (4), m.getX(), m.getCentreY() + T.s (4), m.getX() + T.s (7), m.getCentreY()); g.setColour (P::col::value); g.fillPath (t); } }
    const auto words = getRowText (row).replaceCharacter ((juce::juce_wchar) 7, 'b'); const auto f = T.label (P::css (13)); const float w = juce::GlyphArrangement::getStringWidth (f, words);
    if (paintRowPicture && rowPictureW > 0 && w + rowPictureW + T.s (12) < a.getWidth()) paintRowPicture (g, row, a.removeFromRight (rowPictureW).reduced (0, T.s (4)));
    if (paintRowStatus && rowStatusW > 0) paintRowStatus (g, row, a.removeFromRight (std::min (rowStatusW, std::max (0.0f, a.getWidth() - w - T.s (6)))));
    g.setFont (f); g.setColour (isRowDim (row) ? P::col::of (0x7c8f9f) : row == selected ? P::col::of (0xdff7ff) : T.text); g.drawText (words, a, juce::Justification::centredLeft, true);
}
float PixList::nameWidth (const juce::String& n) const
{
    if (! isPolarRows()) return PixelFont::textWidth (n, pxText());
    return juce::GlyphArrangement::getStringWidth (modern::live().label (modern::polar::css (14)), n.toUpperCase());
}
float PixList::rowHeight() const { return isModern() ? modernRowH : isPolarRows() ? std::round (modern::live().s (polarRowH)) : Theme::px * 11; }
float PixList::barWidth() const { return isModern() || isPolarRows() ? modern::live().s (modern::live().polar() ? 8 : 12) : Theme::px * 9; }

void PixList::paint (juce::Graphics& g)
{
    const bool mod = isModern();
    const float px = pxText();
    const float rh = rowHeight();
    auto r = getLocalBounds().toFloat();
    if (mod) modern::paint::well (g, r, modern::live(), true);
    else { g.setColour (Theme::skin.bg); g.fillRect (r); }
    const float listW = r.getWidth() - barWidth();

    const int n = getNumRows ? getNumRows() : 0;
    scroll = juce::jlimit (0, maxScroll(), scroll);
    if (isPolarRows())
    {
        namespace P = modern::polar;
        const auto& T = modern::live();
        bool moving = false;
        for (int row = scroll; row < n; ++row)
        {
            const auto o = rowOrigin (row);
            if (columns <= 1 ? o.y >= r.getHeight() : row - scroll >= columns * rowsPerColumn()) break;
            const float w = columns > 1 ? columnWidth() - T.s (4) : listW;
            const auto rr = juce::Rectangle<float> (o.x + 1.0f, o.y + 1.0f, w - 2.0f, rh - T.s (2)).toNearestInt().toFloat();
            juce::Graphics::ScopedSaveState keep (g);
            g.reduceClipRegion (rr.getSmallestIntegerContainer());
            P::listRow (g, rr, T, row == selected);
            if (isRowInRange && isRowInRange (row) && row != selected) { g.setColour (T.accent.withAlpha (0.20f)); g.fillRect (rr); }
            if (row == hoverRow && row != selected) { g.setColour (pc (0xffffffff).withAlpha (0.04f)); g.fillRect (rr); }
            if (isRowLooped && isRowLooped (row)) { g.setColour (P::col::reused); g.fillRect (rr.withWidth (T.s (2.5f))); }
            if (paintPolarRow) paintPolarRow (g, row, rr); else plainPolarRow (g, row, rr);
            if (getRowName && nameX >= 0 && (row == playing || row == selected || row == hoverRow) && nameWidth (getRowName (row)) > nameEndX - nameX) moving = true;
        }
        if (moving && testClockMs() < 0) { if (! ticker.isTimerRunning()) { ticker.fn = [this] { repaint(); }; ticker.startTimerHz (30); } }
        else ticker.stopTimer();
        if (reordering && ! rangeDragging && dropRow >= 0) { const auto o = rowOrigin (dropRow); g.setColour (T.accent); g.fillRect (o.x, o.y + (dropRow > dragRow ? rh : 0.0f) - T.s (1), columns > 1 ? columnWidth() : listW, T.s (2)); }
        if (n > visibleRows()) { const auto bar = barArea().reduced (T.s (2), T.s (3)); g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (bar, T.s (2)); g.setColour (P::col::of (0x465866)); g.fillRoundedRectangle (thumb().withX (bar.getX()).withWidth (bar.getWidth()), T.s (2)); }
        return;
    }
    PixelFont::TextList text, dim;
    bool anyScroll = false;
    const float fullW = listW;
    const bool multi = columns > 1;
    for (int i = 0; i < visibleRows() + (multi ? 0 : 1); ++i)
    {
        const int row = scroll + i;
        if (row >= n) break;
        // (each row drawn in its column's own coordinates)
        const auto o = rowOrigin (row);
        const float listW = multi ? columnWidth() : fullW;
        juce::Graphics::ScopedSaveState colState (g);
        if (multi)
        {
            g.reduceClipRegion (juce::Rectangle<float> (o.x, 0, listW, r.getHeight()).toNearestInt());
            g.addTransform (juce::AffineTransform::translation (o.x, 0));
        }
        auto rr = juce::Rectangle<float> (0, o.y, listW, rh);
        if (isRowInRange && isRowInRange (row) && row != selected)
        {
            g.setColour (Theme::skin.hot.withAlpha (0.30f));
            g.fillRect (rr);
        }
        if (row == selected && mod)
        {
            // (UI-2) as approved in UI-1: MUTATOR colour A fading to B, POLAR a raised key face; a glowing bar at the left
            const auto& t = modern::live();
            // (Test Build 4, Feature Update 5) POLAR: the selected row in the selected key's treatment, restrained (the halo
            // follows the row's height)
            if (t.polar()) modern::paint::key (g, rr.reduced (t.s (1), t.s (1)), t, {}, true, modern::KeyKind::Normal, {});
            else
            {
                g.setGradientFill (juce::ColourGradient (t.accent.withAlpha (0.22f), rr.getX(), 0, t.second.withAlpha (0.10f), rr.getRight(), 0, false));
                g.fillRect (rr);
            }
            auto bar = rr.withWidth (t.s (3));
            juce::Path bp; bp.addRectangle (bar); modern::paint::glowFill (g, bp, t.accent, t.s (3), 0.6f);
            g.setColour (t.accent); g.fillRect (bar);
        }
        else if (row == selected && Theme::skin.custom())
        {
            // MUTATOR: colour A fading to colour B, a lit bar at its left; POLAR: a raised key face, a glowing cyan bar
            const auto& K = Theme::skin;
            if (K.ledTitles)
            {
                g.setGradientFill (juce::ColourGradient (K.accentSel.withAlpha (0.22f), rr.getX(), 0, K.accentB.withAlpha (0.10f), rr.getRight(), 0, false));
                g.fillRect (rr);
            }
            else
            {
                g.setGradientFill (juce::ColourGradient (pc (0xff3a4250), 0, rr.getY(), pc (0xff262c37), 0, rr.getBottom(), false));
                g.fillRect (rr);
                g.setColour (pc (0xffffffff).withAlpha (0.10f));
                g.fillRect (rr.getX(), rr.getY(), rr.getWidth(), 1.0f / Theme::deviceScale);
            }
            const float bw = std::max (2.0f, px);
            if (! K.ledTitles) Theme::softGlow (g, rr.withWidth (bw), 0.0f, K.accentSel, px * 1.2f, 0.6f);
            g.setColour (K.accentSel);
            g.fillRect (rr.withWidth (bw));
        }
        else if (row == selected)
        {
            g.setColour (Theme::skin.band);
            g.fillRect (rr);
            g.setColour (Theme::skin.text);
            g.drawRect (rr.reduced (1.0f), std::max (1.0f, px * 0.5f));
        }
        if (getRowStripe)
            if (auto c = getRowStripe (row); ! c.isTransparent())
            {
                g.setColour (c);
                g.fillRect (rr.getX() + px * 0.5f, rr.getY() + 1.0f, px * 4.0f, rh - 2.0f);
            }
        const float ty = std::round (rr.getY() + (rh - 7 * px) * 0.5f);
        if (getRowStar)
            if (auto c = getRowStar (row); ! c.isTransparent())
            {
                // (Test Build 4, issue #3) a five-pointed star, drawn (not a character), so its colour reads in every skin
                juce::Path star;
                const float r = std::min (px * 3.2f, rh * 0.36f);
                star.addStar ({ rr.getX() + px * 4.0f, rr.getCentreY() }, 5, r * 0.45f, r, 0.0f);
                g.setColour (c);
                g.fillPath (star);
            }
        if (row == playing) PixelFont::addText (text, juce::String::charToString ((juce::juce_wchar) 1), px * 1.0f, ty, px);
        PixelFont::addText (isRowDim (row) ? dim : text, getRowText (row), px * 8.0f, ty, px);
        const float statusW = paintRowStatus ? rowStatusW : 0.0f;   // (items 22 + 54)
        const float textEnd = px * 8.0f + PixelFont::textWidth (getRowText (row), px) + px * 3;
        bool picShown = false;
        if (paintRowPicture && rowPictureW > 0)
        {
            auto pic = juce::Rectangle<float> (listW - rowPictureW - px * 2, rr.getY() + px * 1.5f, rowPictureW, rh - px * 3);
            if (pic.getX() > textEnd + statusW) { paintRowPicture (g, row, pic); picShown = true; }
        }
        if (statusW > 0)
        {
            // (the status before the picture; with a long name the picture goes first, then the status shrinks to what is left)
            const float right = listW - (picShown ? rowPictureW + px * 4 : px * 2);
            const float left = std::max (right - statusW, textEnd);
            if (right - left >= px * 5) paintRowStatus (g, row, { left, rr.getY(), right - left, rh });
        }
        if (isRowLooped && isRowLooped (row))
        {
            g.setColour (Theme::skin.hot);
            g.fillRect (px * 5.5f, rr.getY(), px * 1.5f, rh);
        }
        const juce::String tag = getRowTag ? getRowTag (row) : juce::String();
        if (getRowName && getRowNumber && nameX >= 0)
        {
            // the name in its zone (scrolling when it doesn't fit), then the block number
            const juce::String nm = getRowName (row);
            const float zoneW = nameEndX - nameX;
            if (nm.isNotEmpty() && zoneW > px * 6)
            {
                const float off = nameScroll (row, nm);
                if (PixelFont::textWidth (nm, px) > zoneW && (row == playing || row == selected || row == hoverRow)) anyScroll = true;
                g.saveState();
                g.reduceClipRegion (juce::Rectangle<float> (nameX, rr.getY(), zoneW, rh).toNearestInt());
                PixelFont::draw (g, nm, nameX - off, ty, px, isRowDim (row) ? Theme::skin.dim : Theme::skin.text);
                g.restoreState();
                if (PixelFont::textWidth (nm, px) > zoneW && off < PixelFont::textWidth (nm, px) - zoneW - 0.5f)
                {
                    g.setColour (Theme::skin.dim);   // (more to come: a mark at the zone's right edge)
                    g.fillRect (nameEndX - px * 0.5f, rr.getY() + px * 2, px * 0.5f, rh - px * 4);
                }
            }
            PixelFont::addText (isRowDim (row) ? dim : text, getRowNumber (row), numberX, ty, px);
            if (const auto badge = getRowBadge ? getRowBadge (row) : juce::String(); badge.isNotEmpty())
            {
                // (item 43) a chain link, then "x3", in the accent colour, after the block number
                const float bx = numberX + PixelFont::textWidth (getRowNumber (row), px) + px * 3;
                const float lh = px * 3.2f, lw = px * 5.0f, cy = rr.getCentreY();
                g.setColour (Theme::skin.hot);
                const float sw = std::max (1.0f, px * 0.7f);
                g.drawRoundedRectangle (bx, cy - lh * 0.5f - px * 0.6f, lw, lh, lh * 0.5f, sw);
                g.drawRoundedRectangle (bx + lw * 0.55f, cy - lh * 0.5f + px * 0.6f, lw, lh, lh * 0.5f, sw);
                PixelFont::draw (g, badge, bx + lw * 1.55f + px * 1.5f, ty, px, Theme::skin.hot);
            }
        }
        else if (getRowName && tagZoneX >= 0)
        {
            // the block's name, cut short so it never runs into the section label
            juce::String nm = getRowName (row);
            if (nm.isNotEmpty())
            {
                const juce::String shownTag = tag.isNotEmpty() ? tag : (row == hoverTagRow ? juce::String ("+ SECTION") : juce::String());
                const float tagW = shownTag.isNotEmpty() ? PixelFont::textWidth (shownTag, px) + px * 4 : 0.0f;
                const float room = listW - tagZoneX - tagW - px * 2;
                if (PixelFont::textWidth (nm, px) > room)
                {
                    while (nm.length() > 1 && PixelFont::textWidth (nm + "..", px) > room) nm = nm.dropLastCharacters (1);
                    nm = room > PixelFont::textWidth ("A..", px) ? nm + ".." : juce::String();
                }
                if (nm.isNotEmpty()) PixelFont::draw (g, nm, tagZoneX, ty, px, Theme::skin.text);
            }
        }
        if (tag.isNotEmpty() || (row == hoverTagRow && tagZoneX >= 0))
        {
            g.setColour (Theme::skin.hot);
            if (tag.isNotEmpty()) g.fillRect (rr.getX(), rr.getY(), listW, std::max (1.5f, px * 0.75f));   // the divider
            juce::String t = tag.isNotEmpty() ? tag : juce::String ("+ SECTION");
            const float zoneW = listW - std::max (0.0f, tagZoneX) - px * 2;
            while (t.length() > 1 && PixelFont::textWidth (t, px) > zoneW) t = t.dropLastCharacters (1);
            PixelFont::draw (g, t, listW - PixelFont::textWidth (t, px) - px * 2, ty, px,
                             tag.isNotEmpty() ? Theme::skin.hot : Theme::skin.dim);
        }
        if (multi)
        {
            // (in columns, each row's text goes down with its column's transform)
            g.setColour (Theme::skin.dim);  dim.fill (g);  dim.clear();
            g.setColour (Theme::skin.text); text.fill (g); text.clear();
        }
    }
    if (multi)
        for (int c = 1; c < columns; ++c)
        {
            g.setColour (Theme::skin.rule.withAlpha (0.6f));   // (the columns' dividers)
            g.fillRect (Theme::snap (c * columnWidth()) - px * 0.25f, 0.0f, std::max (1.0f, px * 0.5f), r.getHeight());
        }
    g.saveState();
    g.reduceClipRegion (juce::Rectangle<float> (0, 0, listW, r.getHeight()).toNearestInt());
    g.setColour (Theme::skin.dim);
    dim.fill (g);
    g.setColour (Theme::skin.text);
    text.fill (g);
    g.restoreState();
    // a long name on the playing / selected / hovered row scrolls: keep repainting while it does
    if (anyScroll && testClockMs() < 0) { if (! ticker.isTimerRunning()) { ticker.fn = [this] { repaint(); }; ticker.startTimerHz (30); } }
    else ticker.stopTimer();

    // drop marker while dragging a row
    if (reordering && ! rangeDragging && dropRow >= 0)
    {
        const auto o = rowOrigin (dropRow);
        const float y = o.y + (dropRow > dragRow ? rh : 0.0f);
        g.setColour (Theme::skin.hot);
        g.fillRect (o.x, y - px * 0.75f, columns > 1 ? columnWidth() : listW, px * 1.5f);
    }

    if (mod)
    {
        // (UI-2) a slim scrollbar; its ends still scroll by a row when clicked, as the arrows do
        const auto& tk = modern::live();
        auto bar = barArea().reduced (tk.s (3), tk.s (6));
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (bar, tk.s (2));
        if (n > visibleRows())
        {
            auto th = thumb().withX (bar.getX()).withWidth (bar.getWidth());
            g.setColour (tk.dim); g.fillRoundedRectangle (th, tk.s (2));
        }
        return;
    }
    // scrollbar: arrow buttons + track + thumb
    const float t = std::max (1.0f, px * 0.5f);
    for (int dir : { -1, 1 })
    {
        auto a = dir < 0 ? upArrow() : downArrow();
        const bool down = repeatDir == dir;
        g.setColour (down ? Theme::pressed : Theme::panel);
        g.fillRect (a);
        Theme::bevel (g, a.reduced (1.0f), ! down, t);
        PixelFont::drawCentred (g, juce::String::charToString ((juce::juce_wchar) (dir < 0 ? 3 : 4)), a, std::max (1.5f, px * 0.75f), Theme::ink);
    }
    g.setColour (Theme::skin.stripe);
    g.fillRect (track());
    if (n > visibleRows())
    {
        auto th = thumb().reduced (1.0f, 0.0f);
        g.setColour (Theme::panel);
        g.fillRect (th);
        Theme::bevel (g, th, true, t);
    }
    Theme::bevel (g, r, false, t);
}

int PixList::rowAt (float y) const { return scroll + (int) std::floor (y / rowHeight()); }

int PixList::rowAtPoint (juce::Point<float> p) const
{
    if (columns <= 1) return rowAt (p.y);
    const int c = juce::jlimit (0, columns - 1, (int) std::floor (p.x / columnWidth()));
    const int line = juce::jlimit (0, rowsPerColumn() - 1, (int) std::floor (p.y / rowHeight()));
    return scroll + c * rowsPerColumn() + line;
}

void PixList::scrollBy (int rows)
{
    userScrollAt = juce::Time::getMillisecondCounter();   // (the list's own following waits a moment)
    scroll = juce::jlimit (0, maxScroll(), scroll + rows);
    repaint();
}

bool PixList::onTag (int row, float x) const
{
    if (columns > 1) x -= rowOrigin (row).x;   // (in the row's own column)
    if (tagZoneX < 0 || x < tagZoneX || ! getRowTag) return false;
    // only on the label itself (or where "+ SECTION" shows), at the right
    const float px = Theme::px;
    const float listW = columns > 1 ? columnWidth() : (float) getWidth() - barWidth();
    const auto tag = getRowTag (row);
    const float w = isPolarRows() ? juce::GlyphArrangement::getStringWidth (modern::live().label (modern::polar::css (11)), tag.isNotEmpty() ? tag : juce::String ("+ SECTION")) : PixelFont::textWidth (tag.isNotEmpty() ? tag : juce::String ("+ SECTION"), px);
    return x >= listW - w - px * 4 && x < listW;
}

float PixList::nameScroll (int row, const juce::String& name) const
{
    // only the playing, selected or hovered row scrolls: wait, glide to the end, wait, jump back
    const float px = Theme::px;
    const float over = isPolarRows() ? nameWidth (name) - (nameEndX - nameX) : PixelFont::textWidth (name, px) - (nameEndX - nameX);
    if (over <= 0.0f || ! (row == playing || row == selected || row == hoverRow)) return 0.0f;
    const double speed = px * 6.0 / 0.16;              // a character every 0.16 s
    const double wait = 1200.0, glide = over / speed * 1000.0;
    const double now = testClockMs() >= 0 ? testClockMs() : juce::Time::getMillisecondCounterHiRes();
    const double t = std::fmod (now, wait * 2.0 + glide);
    if (t < wait) return 0.0f;
    if (t < wait + glide) return (float) ((t - wait) / glide * over);
    return over;
}

void PixList::timerCallback()
{
    if (repeatDir == 0) { stopTimer(); return; }
    scrollBy (repeatDir);
    startTimer (60);
}

void PixList::mouseDown (const juce::MouseEvent& e)
{
    if (barArea().contains (e.position))
    {
        if (upArrow().contains (e.position))        { repeatDir = -1; scrollBy (-1); startTimer (350); }
        else if (downArrow().contains (e.position)) { repeatDir = 1;  scrollBy (1);  startTimer (350); }
        else if (thumb().contains (e.position))     thumbGrab = e.position.y - thumb().getY();
        else scrollBy (e.position.y < thumb().getY() ? -visibleRows() : visibleRows());
        repaint();
        return;
    }
    const int row = rowAtPoint (e.position);
    dragRow = -1; reordering = false; rangeDragging = false;
    if (getNumRows && row >= 0 && row < getNumRows() && onTagClick && ! e.mods.isPopupMenu() && ! e.mods.isShiftDown() && onTag (row, e.position.x))
    {
        onTagClick (row);
        return;
    }
    if (getNumRows && row >= 0 && row < getNumRows())
    {
        // decided before the click changes the selection: does a drag from here move rows, or highlight a range?
        // (Beta 3.1, grabSelects - the SEQUENCE list, as in the ARRANGER: a drag on a row MOVES it; a drag begun on its
        // position number highlights a range. Otherwise as before: the grab column moves, the rest highlights.)
        const bool onGrab = grabX < 0 || e.position.x - rowOrigin (row).x < grabX;
        const bool moves = grabSelects ? ! onGrab && ! e.mods.isShiftDown() && ! e.mods.isPopupMenu() : onGrab && (! dragMoves || dragMoves (row));
        if (onClick) onClick (row, e);
        if (onMove && moves) dragRow = row;
        else if (onDragSelect && ! e.mods.isShiftDown()) { dragRow = row; rangeDragging = true; }
    }
}

void PixList::mouseDrag (const juce::MouseEvent& e)
{
    if (thumbGrab >= 0)
    {
        const auto t = track();
        const float h = thumb().getHeight();
        const float frac = (e.position.y - thumbGrab - t.getY()) / std::max (1.0f, t.getHeight() - h);
        scroll = juce::jlimit (0, maxScroll(), juce::roundToInt (frac * maxScroll()));
        userScrollAt = juce::Time::getMillisecondCounter();
        repaint();
        return;
    }
    if (dragRow < 0 || (! onMove && ! rangeDragging)) return;
    if (! reordering && e.getDistanceFromDragStart() < 6) return;
    reordering = true;
    // held past the ends: scroll at a steady pace
    lastDragPos = e.position;
    auto place = [this]
    {
        dropRow = juce::jlimit (0, getNumRows() - 1, rowAtPoint ({ lastDragPos.x, juce::jlimit (0.0f, (float) getHeight() - 1, lastDragPos.y) }));
        if (rangeDragging && onDragSelect) onDragSelect (dropRow);
        repaint();
    };
    edgeScroll.onStep = [this, place] (int dir) { scrollBy (dir); place(); };
    edgeScroll.update (e.position.y < 0 ? e.position.y : (e.position.y > getHeight() ? e.position.y - (float) getHeight() : 0.0f), Theme::px * 11);
    place();
}

void PixList::mouseUp (const juce::MouseEvent&)
{
    if (onRelease && thumbGrab < 0 && repeatDir == 0) onRelease();
    if (reordering && ! rangeDragging && dropRow >= 0 && dropRow != dragRow && onMove) onMove (dragRow, dropRow);
    edgeScroll.stop();
    reordering = rangeDragging = false; dragRow = dropRow = -1;
    repeatDir = 0; thumbGrab = -1.0f;
    stopTimer();
    repaint();
}

void PixList::mouseMove (const juce::MouseEvent& e)
{
    const int row = rowAtPoint (e.position);
    const int n = getNumRows ? getNumRows() : 0;
    const int hr = row >= 0 && row < n && ! barArea().contains (e.position) ? row : -1;
    if (hr != hoverRow) { hoverRow = hr; repaint(); }
    const int h = (row >= 0 && row < n && ! barArea().contains (e.position) && onTag (row, e.position.x)) ? row : -1;
    if (h != hoverTagRow) { hoverTagRow = h; repaint(); }
    // the grab column: a hand (a drag there moves the highlighted positions)
    const bool onGrabCol = grabX >= 0 && hr >= 0 && e.position.x - rowOrigin (hr).x < grabX;
    const bool grab = grabSelects ? (hr >= 0 && ! onGrabCol && onMove != nullptr && ! onTag (hr, e.position.x)) : (onGrabCol && onMove && (! dragMoves || dragMoves (hr)));
    setMouseCursor (grab ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
    if (onHover) onHover (row >= 0 && row < n && ! barArea().contains (e.position) ? row : -1);
}

void PixList::mouseExit (const juce::MouseEvent&)
{
    if (hoverRow >= 0) { hoverRow = -1; repaint(); }
    if (hoverTagRow >= 0) { hoverTagRow = -1; repaint(); }
}

void PixList::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (barArea().contains (e.position)) return;
    const int row = rowAtPoint (e.position);
    if (getNumRows && row >= 0 && row < getNumRows())
    {
        if (onDoubleClickAt) onDoubleClickAt (row, e.position.x - rowOrigin (row).x);
        else if (onDoubleClick) onDoubleClick (row);
    }
}

void PixList::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    const int n = wheel (w);
    if (n != 0) scrollBy (n);
}

void PixList::follow (int row)
{
    if (isMouseOver (true) || (userScrollAt != 0 && juce::Time::getMillisecondCounter() - userScrollAt < 4000)) return;
    ensureVisible (row);
}

void PixList::ensureVisible (int row)
{
    if (row < scroll) scroll = row;
    else if (row >= scroll + visibleRows()) scroll = row - visibleRows() + 1;
    repaint();
}

// =========================================================================== Sequence
std::vector<int> SequencePanel::occurrencesOf (int pos) const
{
    std::vector<int> out;
    if (pos < 0 || pos >= (int) proc.song.sequence.size()) return out;
    const int b = proc.song.sequence[(size_t) pos];
    for (int i = 0; i < (int) proc.song.sequence.size(); ++i) if (proc.song.sequence[(size_t) i] == b) out.push_back (i);
    return out;
}

void SequencePanel::showOccurrences()
{
    // (item 43) the positions that play this block, highlighted from the first to the last and said in the status line
    const int pos = proc.editorState.seqPos;
    const auto at = occurrencesOf (pos);
    if (at.empty()) return;
    juce::StringArray ps;
    for (int p : at) ps.add (juce::String (p).paddedLeft ('0', 3));
    if (onStatus) onStatus ("BLOCK " + juce::String (proc.song.sequence[(size_t) pos]).paddedLeft ('0', 3) + (at.size() > 1 ? " IS PLAYED AT " : " IS PLAYED ONLY AT ")
                            + ps.joinIntoString (", ") + (at.size() > 1 ? " - GO TO ITS NEXT OCCURRENCE: RIGHT-CLICK" : ""));
    list.repaint();
}

void SequencePanel::nextOccurrence()
{
    const int pos = proc.editorState.seqPos;
    const auto at = occurrencesOf (pos);
    if (at.size() < 2) { showOccurrences(); return; }
    int next = at.front();
    for (int p : at) if (p > pos) { next = p; break; }
    selectPosition (next);
    if (onStatus) onStatus ("POSITION " + juce::String (next).paddedLeft ('0', 3) + ": THE SAME BLOCK (" + juce::String ((int) (std::find (at.begin(), at.end(), next) - at.begin()) + 1)
                            + " OF " + juce::String ((int) at.size()) + ")");
}

SequencePanel::SequencePanel (PaulaProcessor& p, std::function<void()> c) : proc (p), changed (std::move (c))
{
    auto& st = proc.editorState;
    list.getNumRows = [this] { return (int) proc.song.sequence.size(); };
    list.getRowText = [this] (int r)
    {
        return juce::String (r).paddedLeft ('0', 3);   // (then the block's name and number: getRowName / getRowNumber)
    };
    ops.onDone = [this] (const juce::String& m) { this->changed(); if (onStatus && m.isNotEmpty()) onStatus (m); };
    setWantsKeyboardFocus (true);
    {
        juce::Component::SafePointer<SequencePanel> safe (this);
        SeqEditor::sharedMenuLines() = [safe] (int menuPos) -> std::vector<MenuItem>
        {
            if (safe == nullptr) return {};
            auto act = [safe] (std::function<void (SequencePanel&)> f) { return [safe, f] { if (safe != nullptr) f (*safe); }; };
            std::vector<MenuItem> lines {
                { ! safe->proc.editorState.seqPicked.empty() ? "CLONE IN PLACE (EACH PICKED POSITION ITS OWN COPY)"
                  : safe->ops.hasRange() ? "CLONE IN PLACE (EACH HIGHLIGHTED POSITION ITS OWN COPY)" : "CLONE IN PLACE (THIS POSITION GETS ITS OWN COPY)",
                  act ([] (SequencePanel& s) { s.cloneInPlace(); }) },   // (item 42: the highlight, when there is one)
                { "SHOW ALL OCCURRENCES OF THIS BLOCK", act ([] (SequencePanel& s) { s.showOccurrences(); }) },        // (item 43)
                { "GO TO ITS NEXT OCCURRENCE", act ([] (SequencePanel& s) { s.nextOccurrence(); }) },
                { "COMBINE INTO ONE BLOCK", act ([] (SequencePanel& s) { s.combineSelection(); }) },
                { safe->proc.editorState.selectionLoop ? "LOOP SELECTION: OFF" : "LOOP SELECTION", act ([] (SequencePanel& s) { s.setLoopSelection (! s.proc.editorState.selectionLoop); }) },
            };
            if (safe->onJumpClickSetting)
                lines.push_back ({ "A CLICK WHILE THE SONG PLAYS: " + (safe->jumpClickName ? safe->jumpClickName() : juce::String()) + "...", [safe] { if (safe != nullptr && safe->onJumpClickSetting) safe->onJumpClickSetting(); } });
            return lines;
        };
        SeqEditor::sharedTopLines() = [safe] (int menuPos) -> std::vector<MenuItem>
        {
            // (Production Workflow items 16 + 50, D11) while the song plays the menu leads with going to this position - when the
            // block playing ends, or now (the position right-clicked: while the song plays the selection is the player's)
            std::vector<MenuItem> jumps;
            if (safe == nullptr || ! safe->songPlaying() || ! safe->onSongJump) return jumps;
            const int p = menuPos;
            jumps.push_back ({ "PLAY THIS POSITION WHEN THIS BLOCK ENDS (THE SONG GOES ON FROM IT)", [safe, p] { if (safe != nullptr && safe->onSongJump) safe->onSongJump (p, 0); } });
            jumps.push_back ({ "JUMP TO THIS POSITION NOW", [safe, p] { if (safe != nullptr && safe->onSongJump) safe->onSongJump (p, 1); } });
            if (const int waiting = safe->proc.player.cuedSongPos(); waiting >= 0)
                jumps.push_back ({ "CALL OFF THE JUMP WAITING (TO " + juce::String (waiting).paddedLeft ('0', 3) + ")", [safe] { if (safe != nullptr && safe->onSongJump) safe->onSongJump (-1, -1); } });
            return jumps;
        };
    }
    list.onClick = [this] (int r, const juce::MouseEvent& e)
    {
        grabKeyboardFocus();   // so CUT/COPY/PASTE/DUP keys work here; other keys go on to the pattern
        if (e.mods.isPopupMenu())
        {
            // (PG-005) right-click: the same menu as the ARRANGER and the SONG VIEW page
            ops.showMenu (r);
            return;
        }
        if (e.mods.isShiftDown()) { ops.select (ops.anchor(), r); this->changed(); return; }
        if (e.mods.isCommandDown()) { pickPosition (r); return; }   // (PW.4 C07: positions one by one, not only a run)
        // (Beta 3.1) inside the highlight: it stays while the mouse is down, so a drag moves all of it; let go without
        // dragging and this position alone is picked (list.onRelease)
        const bool onNumber = e.position.x - list.rowOrigin (r).x < list.grabX;
        if (ops.hasRange() && r >= ops.selStart() && r <= ops.selEnd() && ! onNumber) { pressedInRange = r; return; }
        pressedInRange = -1;
        if (songPlaying() && onPlayingClick && onPlayingClick (r)) { this->changed(); return; }   // (items 16 + 50: a song jump)
        selectPosition (r);
    };
    list.grabSelects = true;
    list.onRelease = [this]
    {
        const int r = pressedInRange;
        pressedInRange = -1;
        if (r >= 0 && ! list.dragged())
        {
            if (songPlaying() && onPlayingClick && onPlayingClick (r)) { this->changed(); return; }   // (items 16 + 50)
            selectPosition (r);
        }
    };
    list.isRowInRange = [this] (int r)
    {
        const auto& pk = proc.editorState.seqPicked;
        if (! pk.empty()) return std::binary_search (pk.begin(), pk.end(), r);   // (PW.4 C07: the picked positions)
        return ops.hasRange() && r >= ops.selStart() && r <= ops.selEnd();
    };
    list.dragMoves = [this] (int r) { return r >= ops.selStart() && r <= ops.selEnd(); };
    list.onDragSelect = [this] (int r)
    {
        const int a = ops.anchor();
        if (r != proc.editorState.seqPos) { ops.select (a, r); this->changed(); }
    };
    cutBtn.onClick   = [this] { ops.cut(); };
    copyBtn.onClick  = [this] { ops.copy(); };
    pasteBtn.onClick = [this] { ops.paste(); };
    dupBtn.onClick   = [this] { ops.duplicate(); };
    for (auto* b : { &cutBtn, &copyBtn, &pasteBtn, &dupBtn }) addAndMakeVisible (b);
    list.getRowTag = [this] (int r)
    {
        const int i = sectionAt (proc.song.sections, r);
        return i < 0 ? juce::String() : shownName (juce::String (proc.song.sections[(size_t) i].name));
    };
    list.isRowLooped = [this] (int r)
    {
        if (! proc.editorState.sectionLoop && ! proc.editorState.selectionLoop) return false;
        return r >= proc.player.songLoopStart() && r <= proc.player.songLoopEnd();
    };
    list.getRowName = [this] (int r)
    {
        if (r < 0 || r >= (int) proc.song.sequence.size()) return juce::String();
        const auto nm = shownName (juce::String (proc.song.blocks[(size_t) proc.song.safeBlock (proc.song.sequence[(size_t) r])].name)).trim();
        return nm.isEmpty() ? juce::String ("BLOCK") : nm;   // (the name takes the place of the word BLOCK)
    };
    list.getRowNumber = [this] (int r)
    {
        if (r < 0 || r >= (int) proc.song.sequence.size()) return juce::String();
        return juce::String (proc.song.sequence[(size_t) r]).paddedLeft ('0', 3);
    };
    // (PW.7) the approved row: position, block (and how often the song plays it), its name; the section it starts, and the play mark, at the right
    list.paintPolarRow = [this] (juce::Graphics& g, int row, juce::Rectangle<float> r)
    {
        namespace P = modern::polar;
        const auto& T = modern::live();
        const bool on = row == list.selected;
        auto word = [&] (const juce::String& s2, float x0, float x1, float px2, juce::Colour c) { modern::paint::text (g, s2, { r.getX() + x0, r.getY(), x1 - x0, r.getHeight() }, T.label (P::css (px2)), c, juce::Justification::centredLeft); };
        word (juce::String (row).paddedLeft ('0', 3), T.s (6), list.numberX, 13, P::col::of (0x85c8e5));
        const auto num = list.getRowNumber (row), badge = list.getRowBadge (row).replaceCharacter ('x', (juce::juce_wchar) 0xd7);
        word (num, list.numberX, list.nameX, 13, P::col::of (0xd9e1e9));
        if (badge.isNotEmpty()) word (badge, list.numberX + juce::GlyphArrangement::getStringWidth (T.label (P::css (13)), num) + T.s (3), list.nameX, 11, P::col::reused);
        float right = r.getWidth() - T.s (6);
        if (row == list.playing)
        {
            const bool rec = proc.editorState.editMode && proc.player.isPlaying();
            const juce::String m = juce::String::fromUTF8 (rec ? "\xe2\x97\x8f REC" : "\xe2\x96\xb6");
            const float w = juce::GlyphArrangement::getStringWidth (T.label (P::css (12)), m) + T.s (2);
            word (m, right - w, right, 12, rec ? P::col::record : P::col::of (0x9deac0)); right -= w + T.s (6);
        }
        auto tag = list.getRowTag ? list.getRowTag (row) : juce::String();
        const auto name = list.getRowName (row).toUpperCase();
        if (tag.trim().equalsIgnoreCase (name) && row != list.hoverTagRow) tag = {};   // (the block's own name says it already)
        if (tag.isEmpty() && row == list.hoverTagRow) tag = "+ SECTION";
        if (tag.isNotEmpty())
        {
            const float w = std::min (right - list.nameX, juce::GlyphArrangement::getStringWidth (T.label (P::css (11)), tag) + T.s (2));
            word (tag, right - w, right, 11, tag == "+ SECTION" ? P::col::soft : P::col::of (0x7fb7cc)); right -= w + T.s (8);
        }
        const float x0 = list.nameX, x1 = std::max (x0, std::min (right, list.nameEndX));
        juce::Graphics::ScopedSaveState keep (g);
        g.reduceClipRegion (juce::Rectangle<float> (r.getX() + x0, r.getY(), x1 - x0, r.getHeight()).getSmallestIntegerContainer());
        const float off = list.nameScroll (row, name);
        g.setFont (T.label (P::css (14))); g.setColour (on ? P::col::of (0xe0f7ff) : P::col::of (0xd9e1e9));
        g.drawText (name, juce::Rectangle<float> (r.getX() + x0 - off, r.getY(), std::max (x1 - x0, list.nameWidth (name) + 4), r.getHeight()), juce::Justification::centredLeft, false);
    };
    // (Production Workflow item 43, POLAR) a block the song plays more than once: a chain link and its count; the tooltip says where
    list.getRowBadge = [this] (int r) -> juce::String
    {
        if (! modern::live().polar() || r < 0 || r >= (int) proc.song.sequence.size()) return {};
        const int n = (int) std::count (proc.song.sequence.begin(), proc.song.sequence.end(), proc.song.sequence[(size_t) r]);
        return n > 1 ? "x" + juce::String (n) : juce::String();
    };
    list.getRowTooltip = [this] (int r) -> juce::String
    {
        if (r < 0 || r >= (int) proc.song.sequence.size()) return {};
        const auto others = occurrencesOf (r);
        if (others.size() < 2) return {};
        juce::StringArray ps;
        for (int p : others) if (p != r) ps.add (juce::String (p).paddedLeft ('0', 3));
        return "BLOCK " + juce::String (proc.song.sequence[(size_t) r]).paddedLeft ('0', 3) + " IS PLAYED " + juce::String ((int) others.size())
               + " TIMES - ALSO AT " + ps.joinIntoString (", ") + ". AN EDIT CHANGES EVERY ONE (CLONE IN PLACE: THIS ONE ITS OWN)";
    };
    // (v0.79) a double-click goes to that block - its pattern; BLOCK NAME... is the right-click's, or Cmd+R
    // (Beta 3.1) a double-click on the block's NAME edits it there (Beta 3: it only went to the block, which on the pattern
    // page looked like nothing happening); anywhere else on the row it goes to that block's pattern, as before
    list.onDoubleClickAt = [this] (int r, float x)
    {
        const auto zone = blockNameZone (r).toFloat();
        const float lx = x + list.rowOrigin (r).x + (float) list.getX();
        if (lx >= zone.getX() && lx < zone.getRight()) { renameBlockAtRow (r); return; }
        selectPosition (r);
        if (openBlock) openBlock();
    };
    // a marker's name (or + SECTION where there is none): typed in the row, not in a dialog
    list.onTagClick = [this] (int r) { renameMarkerAtRow (r); };
    loopSelBtn.onClick = [this] { setLoopSelection (loopSelBtn.getToggleState()); };
    addAndMakeVisible (loopSelBtn);
    loopSectBtn.onClick = [this, &st]
    {
        st.sectionLoop = loopSectBtn.getToggleState();
        if (st.sectionLoop) st.selectionLoop = false;
        syncSectionLoop (proc);
        int a = 0, b = 0; sectionRange (proc.song, st.seqPos, a, b);
        if (onStatus) onStatus (st.sectionLoop ? "SONG PLAY LOOPS POSITIONS " + juce::String (a).paddedLeft ('0', 3) + "-" + juce::String (b).paddedLeft ('0', 3)
                                                 + " (CLICK ANOTHER SECTION TO GO THERE NEXT)" : juce::String ("SECTION LOOP OFF"));
        changed();
    };
    addAndMakeVisible (loopSectBtn);
    list.onMove = [this] (int from, int to)
    {
        // moves the highlighted range (or the one position) to where it was dropped
        pressedInRange = -1;
        const int at = to > from ? to + 1 : to;
        if (at >= ops.selStart() && at <= ops.selEnd() + 1) return;   // (dropped on itself)
        ops.moveTo (at);
    };
    addAndMakeVisible (list);
    upBtn.onClick = [this] { moveSelected (-1); };
    downBtn.onClick = [this] { moveSelected (1); };
    cloneInPlaceBtn.onClick = [this] { cloneInPlace(); };
    arrangeBtn.onClick = [this] { if (openArrange) openArrange(); };
    addChildComponent (arrangeBtn);   // (Beta 3.1: SONG VIEW is consolidated into the ARRANGER; the key is no longer shown)
    addAndMakeVisible (wholeBtn);
    addAndMakeVisible (arrangerBtn);
    wholeBtn.setClickingTogglesState (false);
    wholeBtn.onClick = [this] { if (onShowAll) onShowAll (! wholeBtn.getToggleState()); };
    addAndMakeVisible (upBtn);
    addAndMakeVisible (downBtn);
    addAndMakeVisible (cloneInPlaceBtn);

    insBtn.onClick = [this] { insertPosition (false); };
    newBtn.onClick = [this] { insertPosition (true); };
    delBtn.onClick = [this] { ops.remove(); };   // the highlighted positions (or the one selected)
    blockBox.valueChars = 3;
    blockBox.labelChars = 6;
    blockBox.format = [] (int v) { return juce::String (v).paddedLeft ('0', 3); };
    blockBox.onChange = [this, &st] (int v)
    {
        if (pushStructUndo) pushStructUndo ("SEQUENCE BLOCK NUMBER");
        proc.withLock ([&] { proc.song.sequence[(size_t) st.seqPos] = proc.song.safeBlock (v); });
        st.block = proc.song.safeBlock (v);
        st.line = std::min (st.line, proc.song.blocks[(size_t) st.block].lines - 1);
        changed();
    };
    addAndMakeVisible (insBtn);
    addAndMakeVisible (newBtn);
    addAndMakeVisible (delBtn);
    addAndMakeVisible (blockBox);
}

// ADD: a new position after the current one, playing the same block (pick another with BLOCK - / +)
// NEW: a new empty block (as long as the current one), placed in a new position after the current one
void SequencePanel::insertPosition (bool newBlock)
{
    auto& st = proc.editorState;
    auto& song = proc.song;
    if (song.sequence.size() >= (size_t) kMaxSequence) { if (onStatus) onStatus ("THE SEQUENCE IS FULL"); return; }
    if (newBlock && song.blocks.size() >= (size_t) kMaxBlocks) { if (onStatus) onStatus ("CAN'T ADD A NEW BLOCK: THE SONG HAS 256 BLOCKS"); return; }
    if (pushStructUndo) pushStructUndo (newBlock ? "NEW BLOCK IN SEQUENCE" : "ADD SEQUENCE POSITION");
    const int at = st.seqPos + 1;
    int b = song.sequence[(size_t) st.seqPos];
    Block fresh;
    if (newBlock) fresh.lines = song.blocks[(size_t) song.safeBlock (b)].lines;
    proc.withLock ([&] {
        if (newBlock) { song.blocks.push_back (fresh); b = (int) song.blocks.size() - 1; }
        song.sequence.insert (song.sequence.begin() + at, b);
        sectionsInserted (song.sections, at, 1, (int) song.sequence.size());
    });
    st.seqPos = at;
    st.block = b;
    selectPosition (at);
    if (onStatus)
        onStatus ("POSITION " + juce::String (at).paddedLeft ('0', 3) + " ADDED, PLAYING "
                  + (newBlock ? "NEW EMPTY BLOCK " : "BLOCK ") + juce::String (b).paddedLeft ('0', 3)
                  + (newBlock ? juce::String() : juce::String (" - CHANGE IT WITH BLOCK - / +")));
}

bool SequencePanel::songPlaying() const { return proc.player.isPlaying() && proc.player.getMode() == Player::Mode::Song; }

void SequencePanel::selectPosition (int r)
{
    auto& st = proc.editorState;
    if (r < 0 || r >= (int) proc.song.sequence.size()) return;
    ops.select (r, r);
    // while a block plays, the new block carries on from the same line (see PaulaEditor::refreshAll)
    if (! (proc.player.getMode() == Player::Mode::Block)) st.line = 0;
    changed();
}

// the arrows' own step: picks the position (never starts, queues or jumps anything) and shows it. While the song plays with FOLLOW on the view
// would go straight back to what plays, so stepping lets go of FOLLOW, as in the BLOCK section
void SequencePanel::stepTo (int r, bool stretch)
{
    auto& st = proc.editorState;
    const auto num = [] (int v) { return juce::String (v).paddedLeft ('0', 3); };
    if (r == st.seqPos && ! stretch)
    {
        if (onStatus) onStatus (r == 0 ? "POSITION 000 IS THE FIRST" : "POSITION " + num (r) + " IS THE LAST");
        return;
    }
    const bool letGo = st.follow && songPlaying();
    if (letGo) st.follow = false;
    if (stretch) { ops.select (ops.anchor(), r); if (! (proc.player.getMode() == Player::Mode::Block)) st.line = 0; changed(); }
    else selectPosition (r);
    list.ensureVisible (r);
    const auto nm = shownName (juce::String (proc.song.blocks[(size_t) proc.song.safeBlock (proc.song.sequence[(size_t) r])].name)).trim();
    if (onStatus) onStatus ("POSITION " + num (r) + ": BLOCK " + num (proc.song.sequence[(size_t) r]) + (nm.isEmpty() ? juce::String() : " " + nm)
                            + (letGo ? " - FOLLOW OFF WHILE THE SONG PLAYS ON (CMD+F OR FOLLOW TO FOLLOW AGAIN)" : ""));
}

void SequencePanel::moveSelected (int delta)
{
    ops.moveBy (delta);   // the highlighted range, or the one position
}

bool SequencePanel::keyPressed (const juce::KeyPress& k)
{
    const auto m = k.getModifiers();
    const int code = k.getKeyCode();
    if (m.isCommandDown() && m.isShiftDown() && ! m.isAltDown() && juce::CharacterFunctions::toLowerCase ((juce::juce_wchar) code) == 'v') { ops.pasteToBlock(); return true; }   // (PF-014)
    if (m.isCommandDown() && ! m.isShiftDown())
    {
        const auto ch = juce::CharacterFunctions::toLowerCase ((juce::juce_wchar) code);
        if (ch == 'x') { ops.cut(); return true; }
        if (ch == 'c') { ops.copy(); return true; }
        if (ch == 'v') { ops.paste(); return true; }
        if (ch == 'd') { ops.duplicate(); return true; }
        if (ch == 'a') { ops.select (0, (int) proc.song.sequence.size() - 1); changed(); return true; }
        if (ch == 'r') { nameBlockAt (proc.editorState.seqPos); return true; }   // (v0.79) Cmd+R: BLOCK NAME...
    }
    // (PB-002, Beta 3.1) this list has the keyboard once it is clicked: Delete / Backspace take the highlighted position(s)
    // out of the song - the positions only, never a block, and never a note in the pattern (Beta 3 passed the key on to the
    // pattern, which deleted the note under its cursor). Return or Esc hands the keyboard back to the page.
    const bool del = code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey;
    if (del && ! m.isShiftDown() && ! m.isAltDown())
    {
        const int before = (int) proc.song.sequence.size();
        ops.remove();
        const int gone = before - (int) proc.song.sequence.size();
        if (onStatus && gone > 0) onStatus (juce::String (gone) + (gone == 1 ? " POSITION" : " POSITIONS") + " TAKEN OUT OF THE SONG - THE BLOCK ITSELF IS KEPT (UNDO PUTS IT BACK)");
        return true;
    }
    // (PW.12, the owner's failed test 03) Up / Down: the position before / after, whichever block it plays - six positions in a row may all play
    // block 000. Until now the list had no arrow keys at all: they were used up and nothing moved. Shift stretches the highlight
    {
        using KP = juce::KeyPress;
        const int page = std::max (1, list.shownRows() - 1), n = (int) proc.song.sequence.size(), at = proc.editorState.seqPos;
        const int to = code == KP::upKey || code == KP::leftKey ? at - 1 : code == KP::downKey || code == KP::rightKey ? at + 1 : code == KP::pageUpKey ? at - page : code == KP::pageDownKey ? at + page
                       : code == KP::homeKey ? 0 : code == KP::endKey ? n - 1 : -9999;
        if (to != -9999 && ! m.isCommandDown() && ! m.isAltDown() && ! m.isCtrlDown()) { stepTo (juce::jlimit (0, n - 1, to), m.isShiftDown()); return true; }
    }
    if (! m.isAnyModifierKeyDown() && (code == juce::KeyPress::returnKey || code == juce::KeyPress::escapeKey)) { if (openBlock) openBlock(); return true; }
    return false;   // (the window's own keys - play, undo, save - still work; nothing goes on to the pattern)
}

// (Beta 3.1) names edited in the list's own rows
juce::Rectangle<int> SequencePanel::blockNameZone (int row) const
{
    const float px = list.pxText();
    const auto o = list.rowOrigin (row);
    const float listW = list.columns > 1 ? list.columnWidth() : list.columnWidth();
    const float x0 = list.nameX >= 0 ? list.nameX : std::max (0.0f, list.tagZoneX);
    const float x1 = list.nameX >= 0 && list.nameEndX > list.nameX ? list.nameEndX : listW * 0.62f;
    return juce::Rectangle<float> (o.x + x0 - px, o.y, std::max (px * 30, x1 - x0 + px), list.rowHeight()).toNearestInt() + list.getPosition();
}

juce::Rectangle<int> SequencePanel::markerZone (int row) const
{
    const float px = list.pxText();
    const auto o = list.rowOrigin (row);
    const float listW = list.columns > 1 ? list.columnWidth() : list.columnWidth();
    const float w = std::min (listW * 0.6f, PixelFont::textWidth ("0000000000000000", px) + px * 4);
    return juce::Rectangle<float> (o.x + listW - w, o.y, w, list.rowHeight()).toNearestInt() + list.getPosition();
}

void SequencePanel::renameBlockAtRow (int row)
{
    if (row < 0 || row >= (int) proc.song.sequence.size()) return;
    selectPosition (row);
    const int blk = proc.song.safeBlock (proc.song.sequence[(size_t) row]);
    juce::Component::SafePointer<SequencePanel> safe (this);
    openInlineEdit (nameEdit, *this, blockNameZone (row), juce::String (proc.song.blocks[(size_t) blk].name).trim(), 24, [safe, blk] (const juce::String& typed)
    {
        if (safe == nullptr) return;
        const juce::String was (safe->proc.song.blocks[(size_t) blk].name);
        setBlockName (safe->proc, blk, typed);
        const juce::String now (safe->proc.song.blocks[(size_t) blk].name);
        safe->changed();
        const auto num = juce::String (blk).paddedLeft ('0', 3);
        if (safe->onStatus && now != was) safe->onStatus (now.isEmpty() ? "BLOCK " + num + ": NO NAME" : "BLOCK " + num + " IS \"" + now + "\"");
        safe->grabKeyboardFocus();
    });
}

void SequencePanel::renameMarkerAtRow (int row)
{
    if (row < 0 || row >= (int) proc.song.sequence.size()) return;
    const int i = sectionAt (proc.song.sections, row);
    juce::Component::SafePointer<SequencePanel> safe (this);
    openInlineEdit (nameEdit, *this, markerZone (row), i >= 0 ? juce::String (proc.song.sections[(size_t) i].name) : juce::String(), 16, [safe, row] (const juce::String& typed)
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
            msg = "MARKER REMOVED AT POSITION " + juce::String (row).paddedLeft ('0', 3);
        }
        else
        {
            if (k >= 0 && juce::String (secs[(size_t) k].name) == typed) { safe->grabKeyboardFocus(); return; }
            if (k >= 0) secs[(size_t) k].name = typed.toStdString(); else secs.push_back ({ row, typed.toStdString() });
            msg = "MARKER \"" + typed + "\" STARTS AT POSITION " + juce::String (row).paddedLeft ('0', 3);
        }
        tidySections (secs, (int) proc.song.sequence.size());
        proc.history.structure (k >= 0 ? "MARKER NAME" : "NEW MARKER");
        proc.withLock ([&] { std::swap (proc.song.sections, secs); });
        safe->changed();
        if (safe->onStatus) safe->onStatus (msg);
        safe->grabKeyboardFocus();
    });
}

// (PW.4 C07) Cmd-click: this position into the picked set, or out of it (the range highlighted so far starts the set)
void SequencePanel::pickPosition (int r)
{
    auto& st = proc.editorState;
    const int n = (int) proc.song.sequence.size();
    if (r < 0 || r >= n) return;
    auto& pk = st.seqPicked;
    pk.erase (std::remove_if (pk.begin(), pk.end(), [n] (int p) { return p < 0 || p >= n; }), pk.end());
    if (pk.empty()) for (int p = ops.selStart(); p <= ops.selEnd(); ++p) if (p >= 0 && p < n) pk.push_back (p);
    if (auto it = std::lower_bound (pk.begin(), pk.end(), r); it != pk.end() && *it == r) pk.erase (it); else pk.insert (it, r);
    st.seqAnchor = -1; st.seqPos = r; st.seqSelCursor = r;
    this->changed();
    if (onStatus)
    {
        juce::StringArray ps;
        for (size_t i = 0; i < pk.size() && i < 10; ++i) ps.add (juce::String (pk[i]).paddedLeft ('0', 3));
        onStatus (pk.empty() ? juce::String ("NO POSITION PICKED") : juce::String ((int) pk.size()) + (pk.size() == 1 ? " POSITION" : " POSITIONS") + " PICKED (" + ps.joinIntoString (", ")
                  + (pk.size() > 10 ? ", ..." : "") + ") - CMD-CLICK ADDS / TAKES AWAY; CLONE IN PLACE GIVES EACH ITS OWN COPY");
    }
}

void SequencePanel::cloneInPlace()
{
    auto& st = proc.editorState;
    if (! st.seqPicked.empty()) { clonePickedInPlace(); return; }   // (PW.4 C07)
    if (ops.hasRange()) { cloneRangeInPlace(); return; }   // (Production Workflow item 42)
    if (nextFreeBlock (proc.song) < 0) { if (onStatus) onStatus ("CAN'T CLONE: NO FREE BLOCK (THE SONG HAS 256 BLOCKS)"); return; }
    if (pushStructUndo) pushStructUndo ("CLONE IN PLACE");
    int nb = -1;
    // build the new song structure off the audio thread, then swap it in
    std::vector<Block> blocks = proc.song.blocks;
    std::vector<int> seq = proc.song.sequence;
    {
        auto tmpHeld = std::make_unique<Song>(); auto& tmp = *tmpHeld;   // (TB4: a Song is ~265 KB with the TABLE BANK - kept off the stack; macOS gives a thread 512 KB)
        tmp.blocks = std::move (blocks);
        tmp.sequence = std::move (seq);
        nb = prv::cloneInPlace (tmp, st.seqPos);
        blocks = std::move (tmp.blocks);
        seq = std::move (tmp.sequence);
    }
    if (nb < 0) return;
    const int oldBlock = proc.song.sequence[(size_t) st.seqPos];
    proc.withLock ([&] { std::swap (proc.song.blocks, blocks); std::swap (proc.song.sequence, seq); });
    st.block = nb;
    changed();
    if (onStatus)
        onStatus ("POSITION " + juce::String (st.seqPos).paddedLeft ('0', 3) + " NOW PLAYS ITS OWN COPY OF BLOCK "
                  + juce::String (oldBlock).paddedLeft ('0', 3) + ": BLOCK " + juce::String (nb).paddedLeft ('0', 3) + " (NEXT FREE BLOCK)");
}

// (PW.4 C07) CLONE IN PLACE on the picked positions (any of them, not only a run): each its own copy, in song order, one undo step,
// all or nothing; the positions not picked and the song's order as they were
void SequencePanel::clonePickedInPlace()
{
    auto& st = proc.editorState;
    std::vector<int> ps;
    for (int p : st.seqPicked) if (p >= 0 && p < (int) proc.song.sequence.size()) ps.push_back (p);
    const int n = (int) ps.size();
    if (n == 0) { st.seqPicked.clear(); return; }
    std::vector<int> made;
    std::vector<Block> blocks = proc.song.blocks;
    std::vector<int> seq = proc.song.sequence;
    int done = -1;
    {
        auto tmpHeld = std::make_unique<Song>(); auto& tmp = *tmpHeld;   // (off the stack)
        tmp.blocks = std::move (blocks);
        tmp.sequence = std::move (seq);
        done = prv::cloneSetInPlace (tmp, ps, &made);
        blocks = std::move (tmp.blocks);
        seq = std::move (tmp.sequence);
    }
    if (done != n)
    {
        if (onStatus) onStatus ("CAN'T CLONE " + juce::String (n) + " POSITIONS: NOT ENOUGH FREE BLOCKS (A SONG HOLDS 256) - NOTHING CHANGED");
        return;
    }
    if (pushStructUndo) pushStructUndo ("CLONE IN PLACE (" + juce::String (n) + " PICKED POSITIONS)");
    proc.withLock ([&] { std::swap (proc.song.blocks, blocks); std::swap (proc.song.sequence, seq); });
    st.block = proc.song.sequence[(size_t) juce::jlimit (0, (int) proc.song.sequence.size() - 1, st.seqPos)];
    changed();
    juce::StringArray pos, blk;
    for (int i = 0; i < n && i < 8; ++i) { pos.add (juce::String (ps[(size_t) i]).paddedLeft ('0', 3)); blk.add (juce::String (made[(size_t) i]).paddedLeft ('0', 3)); }
    if (onStatus) onStatus ("POSITIONS " + pos.joinIntoString (", ") + (n > 8 ? ", ..." : "") + " NOW PLAY THEIR OWN COPIES: BLOCKS " + blk.joinIntoString (", ") + (n > 8 ? ", ..." : "")
                            + " - ONE UNDO PUTS THEM BACK");
}

// (Production Workflow item 42) CLONE IN PLACE on the highlighted positions: each its own copy, one undo step, all or nothing
void SequencePanel::cloneRangeInPlace()
{
    auto& st = proc.editorState;
    const int a = ops.selStart(), b = ops.selEnd(), n = b - a + 1;
    std::vector<int> made;
    std::vector<Block> blocks = proc.song.blocks;
    std::vector<int> seq = proc.song.sequence;
    int done = -1;
    {
        auto tmpHeld = std::make_unique<Song>(); auto& tmp = *tmpHeld;   // (off the stack, as above)
        tmp.blocks = std::move (blocks);
        tmp.sequence = std::move (seq);
        done = prv::cloneRangeInPlace (tmp, a, b, &made);
        blocks = std::move (tmp.blocks);
        seq = std::move (tmp.sequence);
    }
    if (done != n)
    {
        if (onStatus) onStatus ("CAN'T CLONE " + juce::String (n) + " POSITIONS: NOT ENOUGH FREE BLOCKS (A SONG HOLDS 256) - NOTHING CHANGED");
        return;
    }
    if (pushStructUndo) pushStructUndo ("CLONE IN PLACE (" + juce::String (n) + " POSITIONS)");
    proc.withLock ([&] { std::swap (proc.song.blocks, blocks); std::swap (proc.song.sequence, seq); });
    st.block = proc.song.sequence[(size_t) juce::jlimit (0, (int) proc.song.sequence.size() - 1, st.seqPos)];
    changed();
    if (onStatus)
        onStatus ("POSITIONS " + juce::String (a).paddedLeft ('0', 3) + "-" + juce::String (b).paddedLeft ('0', 3) + " NOW PLAY THEIR OWN COPIES: BLOCKS "
                  + juce::String (made.front()).paddedLeft ('0', 3) + (n > 1 ? "-" + juce::String (made.back()).paddedLeft ('0', 3) : juce::String())
                  + (made.back() - made.front() + 1 == n ? juce::String() : juce::String (" (THE FREE ONES)")) + " - ONE UNDO PUTS THEM BACK");
}

void SequencePanel::refresh()
{
    auto& st = proc.editorState;
    st.seqPos = juce::jlimit (0, (int) proc.song.sequence.size() - 1, st.seqPos);
    list.selected = st.seqPos;
    if (wholeBtn.getToggleState()) layoutList();   // (more positions: perhaps another column)
    list.playing = proc.player.getMode() == Player::Mode::Song ? proc.shownPosition().seqPos : -1;
    list.follow (list.playing >= 0 ? list.playing : st.seqPos);   // (the list follows the song as it plays - not while you scroll it)
    syncSectionLoop (proc);
    loopSectBtn.setToggleState (st.sectionLoop, juce::dontSendNotification);
    loopSelBtn.setToggleState (st.selectionLoop, juce::dontSendNotification);
    blockBox.setRange (0, (int) proc.song.blocks.size() - 1);
    blockBox.setValue (proc.song.sequence[(size_t) st.seqPos]);
    list.repaint();
}

// (PW.7) the approved panel: its heading at the left over a rule; the room under it
static juce::Rectangle<float> polarPanel (const juce::Component& c, float headH)
{
    const auto& t = modern::live();
    auto r = c.getLocalBounds().toFloat().reduced (t.s (6));
    r.removeFromTop (t.s (headH) + t.s (5));
    return r;
}
static void paintPolarPanel (juce::Graphics& g, const juce::Component& c, const juce::String& title, float headH, float titleRight)
{
    namespace P = modern::polar;
    const auto& t = modern::live();
    P::panel (g, c.getLocalBounds().toFloat(), t);
    auto r = c.getLocalBounds().toFloat().reduced (t.s (6)).removeFromTop (t.s (headH));
    g.setColour (P::col::of (0x36495a)); g.fillRect (r.getX(), std::round (r.getBottom()) - 1.0f, r.getWidth(), 1.0f);
    r = r.withTrimmedLeft (t.s (3)).withTrimmedBottom (t.s (3)).withRight (titleRight - t.s (4));
    auto f = t.label (P::css (16)).withExtraKerningFactor (0.045f);
    if (const float w = juce::GlyphArrangement::getStringWidth (f, title); w > r.getWidth() && r.getWidth() > 4) f = f.withHorizontalScale (std::max (0.75f, r.getWidth() / w));
    g.setFont (f); g.setColour (P::col::heading); g.drawText (title, r, juce::Justification::centredLeft, true);
}

void SequencePanel::paint (juce::Graphics& g)
{
    if (modern::appliesTo (*this) && modern::live().polar()) { const bool all = proc.editorState.sidebarFold == 6; paintPolarPanel (g, *this, all ? juce::String::fromUTF8 ("SEQUENCE \xc2\xb7 SHOW ALL") : juce::String ("SEQUENCE"), 28, (float) (arrangerBtn.isVisible() ? arrangerBtn.getX() : wholeBtn.getX())); return; }
    if (modern::appliesTo (*this)) { modern::paint::plate (g, getLocalBounds().toFloat().reduced (modern::live().s (2)), modern::live(), "Sequence"); return; }
    Theme::panelBox (g, getLocalBounds().toFloat(), "SEQUENCE");
}

void SequencePanel::combineSelection()
{
    const int a = ops.selStart(), b = ops.selEnd();
    if (a == b) { if (onStatus) onStatus ("HIGHLIGHT TWO OR MORE POSITIONS TO COMBINE (DRAG OVER THEM, OR SHIFT+CLICK)"); return; }
    int total = 0;
    for (int p = a; p <= b; ++p) total += proc.song.blocks[(size_t) proc.song.safeBlock (proc.song.sequence[(size_t) p])].lines;
    if (total > kMaxLines) { if (onStatus) onStatus ("CAN'T COMBINE: THAT'S " + juce::String (total) + " LINES (A BLOCK HOLDS 256)"); return; }
    proc.history.structure ("COMBINE " + juce::String (b - a + 1) + " POSITIONS");
    int made = -1;
    proc.withLock ([&] { made = combinePositions (proc.song, a, b); });
    if (made < 0) { proc.history.dropLast(); if (onStatus) onStatus ("CAN'T COMBINE: NO ROOM FOR ANOTHER BLOCK"); return; }
    if (proc.editorState.selectionLoop) setLoopSelection (false);
    selectPosition (a);
    if (onStatus) onStatus ("COMBINED POSITIONS " + juce::String (a).paddedLeft ('0', 3) + "-" + juce::String (b).paddedLeft ('0', 3)
                            + " INTO BLOCK " + juce::String (made).paddedLeft ('0', 3) + " (" + juce::String (total) + " LINES)");
}

void SequencePanel::setLoopSelection (bool on)
{
    auto& st = proc.editorState;
    st.selectionLoop = on;
    if (on)
    {
        st.sectionLoop = false;
        st.selLoopFrom = ops.selStart(); st.selLoopTo = ops.selEnd();
    }
    syncSectionLoop (proc);
    changed();
    if (onStatus) onStatus (on ? "SONG PLAY LOOPS POSITIONS " + juce::String (st.selLoopFrom).paddedLeft ('0', 3) + "-" + juce::String (st.selLoopTo).paddedLeft ('0', 3)
                               : juce::String ("LOOP SELECTION OFF"));
}


// (UI-2) MUTATOR / POLAR: the panels laid out as approved in UI-1 (docs/gui/accepted/ui1). Geometry in the modern
// tokens' scale; the plate's content box as the painter draws it.
static juce::Rectangle<float> modernContent (const juce::Component& c, bool polar)
{
    const auto& t = modern::live();
    auto r = c.getLocalBounds().toFloat().reduced (t.s (2)).reduced (t.s (16), t.s (6));
    r.removeFromTop (t.s (polar ? 30 : 24) + t.s (8));
    return r;
}
// a list's row: 33 at the approved size; when the room holds a whole number of rows only by closing up, down to 28
static float modernRowFit (float h, const modern::Tokens& t)
{
    const int rows = std::max (2, (int) std::floor (h / t.s (33) + 0.0001f));
    return std::floor (juce::jlimit (t.s (28), t.s (33), (h - 1.0f) / (float) rows) * 8.0f) / 8.0f;   // (whole rows, never a hair short)
}
// a row whose keys share its width by their words (the reference's flex: 1 1 auto)
static void shareRow (juce::Rectangle<float> r, std::initializer_list<PixButton*> keys, float px = 12.0f, float gap = 3.0f)
{
    const auto& t = modern::live();
    const auto f = t.label (modern::polar::css (px));
    std::vector<float> w; float all = t.s (gap) * (float) (keys.size() - 1);
    for (auto* b : keys) { const auto& p = b->getProperties(); w.push_back (juce::GlyphArrangement::getStringWidth (f, t.caps (modern::symbols (p.contains ("prvShort") ? p["prvShort"].toString() : b->getButtonText()))) + t.s (14)); all += w.back(); }
    const float extra = (r.getWidth() - all) / (float) keys.size();
    size_t i = 0;
    for (auto* b : keys) { b->getProperties().remove ("prvTextH"); b->setVisible (true); b->setBounds (r.removeFromLeft (w[i++] + extra).toNearestInt()); r.removeFromLeft (t.s (gap)); }
}
static void modernKey (PixButton& b, juce::Rectangle<float> r, const juce::String& text = {})
{
    b.getProperties().set ("prvModern", true);
    if (text.isNotEmpty()) b.setButtonText (text);
    b.setVisible (true);
    b.setBounds (r.toNearestInt());
}
static void popupOf (juce::Component& target, std::vector<std::pair<juce::String, std::function<void()>>> items)
{
    juce::PopupMenu m;
    for (size_t i = 0; i < items.size(); ++i) m.addItem ((int) i + 1, items[i].first);
    auto shared = std::make_shared<decltype (items)> (std::move (items));
    prv::ui::styleMenu (m); auto at = juce::PopupMenu::Options().withTargetComponent (&target); if (modern::appliesTo (target) && modern::live().polar() && target.getTopLevelComponent() != nullptr && target.getTopLevelComponent()->getLocalPoint (&target, juce::Point<int>()).y > target.getTopLevelComponent()->getHeight() / 2) at = at.withPreferredPopupDirection (juce::PopupMenu::Options::PopupDirection::upwards);   // (PW.7: as approved, over the window)
    m.showMenuAsync (at, [shared] (int r) { if (r > 0 && (*shared)[(size_t) r - 1].second) (*shared)[(size_t) r - 1].second(); });
}

std::vector<std::pair<juce::String, std::function<void()>>> SequencePanel::editMenuItems()
{
    std::vector<std::pair<juce::String, std::function<void()>>> items;
    // (item 46) POLAR with no room for NOTES beside EDIT: the song's notes lead this menu instead
    if (modern::appliesTo (*this) && modern::live().polar() && ! notesBtn.isVisible())
        items.push_back ({ "SONG NOTES (KEPT IN THE SONG)...", [this] { if (openNotes) openNotes(); } });
    items.push_back ({ "CUT", [this] { cutBtn.onClick(); } });
    items.push_back ({ "COPY", [this] { copyBtn.onClick(); } });
    items.push_back ({ "PASTE", [this] { pasteBtn.onClick(); } });
    items.push_back ({ "PASTE TO BLOCK", [this] { ops.pasteToBlock(); } });
    items.push_back ({ "DUPLICATE", [this] { dupBtn.onClick(); } });
    items.push_back ({ loopSelBtn.getToggleState() ? "LOOP SELECTION: OFF" : "LOOP SELECTION", [this] { loopSelBtn.triggerClick(); } });
    return items;
}

void SequencePanel::resized()
{
    editMenuBtn.setVisible (false);
    notesBtn.setVisible (false);
    if (modern::appliesTo (*this) && modern::live().polar())
    {
        const auto& t = modern::live();
        auto S = [&] (float v) { return t.s (v); };
        auto c = polarPanel (*this, 28);
        const float ty = S (7.5f), th = S (22);
        auto key = [&] (PixButton& b, float& right) { b.getProperties().remove ("prvTextH"); const float w = juce::GlyphArrangement::getStringWidth (t.label (modern::polar::css (11)), b.getButtonText()) + S (12); b.setVisible (true); b.setBounds (juce::Rectangle<float> (right - w, ty, w, th).toNearestInt()); right -= w + S (4); };
        float right = (float) getWidth() - S (9);
        key (wholeBtn, right); if (! wholeBtn.getToggleState()) key (arrangerBtn, right); else arrangerBtn.setVisible (false);
        auto row2 = c.removeFromBottom (S (29)); c.removeFromBottom (S (5));
        auto row1 = c.removeFromBottom (S (29)); c.removeFromBottom (S (5));
        blockBox.modernLabelW = 0;
        blockBox.setBounds (row1.removeFromLeft (row1.getWidth() * 0.422f).toNearestInt()); blockBox.resized(); row1.removeFromLeft (S (3));
        shareRow (row1, { &insBtn, &newBtn, &delBtn });
        loopSectBtn.getProperties().set ("prvShort", "LOOP SECT");
        for (auto* b : { &editMenuBtn, &notesBtn }) { if (b->getParentComponent() == nullptr) addChildComponent (b); b->getProperties().set ("prvModern", true); b->getProperties().set ("prvKind", (int) modern::KeyKind::Normal); }
        editMenuBtn.setButtonText (juce::String::fromUTF8 ("EDIT \xe2\x96\xbe")); notesBtn.setButtonText ("NOTES");
        editMenuBtn.onClick = [this] { popupOf (editMenuBtn, editMenuItems()); };
        notesBtn.setClickingTogglesState (false);
        notesBtn.setTooltip ("SONG NOTES: YOUR NOTES ABOUT THIS SONG, KEPT IN IT AND SAVED WITH IT (THE MAIN MENU'S SONG NOTES; NOT BUGS & REQUESTS)");
        notesBtn.onClick = [this] { if (openNotes) openNotes(); };
        shareRow (row2, { &upBtn, &downBtn, &cloneInPlaceBtn, &loopSectBtn, &editMenuBtn, &notesBtn });
        for (auto* b : { &cutBtn, &copyBtn, &pasteBtn, &dupBtn, &loopSelBtn }) b->setVisible (false);
        list.modernRowH = S (34); list.modernTextPx = S (1.8f);
        list.setBounds (c.toNearestInt());
        layoutList();
        return;
    }
    if (modern::appliesTo (*this))
    {
        const auto& t = modern::live();
        auto S = [&] (float v) { return t.s (v); };
        auto c = modernContent (*this, t.polar());
        // SHOW ALL in the title row
        wholeBtn.getProperties().set ("prvTextH", t.polar() ? 19 : 14);
        wholeBtn.setBounds (juce::Rectangle<float> (c.getRight() - S (96), S (8), S (96), S (26)).toNearestInt());
        arrangerBtn.getProperties().set ("prvTextH", t.polar() ? 19 : 14);
        arrangerBtn.setVisible (true);
        arrangerBtn.setBounds (juce::Rectangle<float> (c.getRight() - S (96) - S (8) - S (108), S (8), S (108), S (26)).toNearestInt());
        const float rowH = std::min (S (38), std::max (S (24), (c.getHeight() - S (33) * 2 - S (22)) / 2));
        auto row2 = c.removeFromBottom (rowH); c.removeFromBottom (S (7));
        auto row1 = c.removeFromBottom (rowH); c.removeFromBottom (S (6));
        blockBox.modernLabelW = S (64);
        blockBox.setBounds (row1.removeFromLeft (S (262)).toNearestInt()); row1.removeFromLeft (S (7));
        for (auto* b : { &insBtn, &newBtn, &delBtn }) { b->setBounds (row1.removeFromLeft (S (84)).toNearestInt()); row1.removeFromLeft (S (7)); }
        const std::pair<PixButton*, float> keys2[] = { { &upBtn, 46 }, { &downBtn, 46 }, { &cloneInPlaceBtn, 150 }, { &loopSectBtn, 104 } };   // (Beta 3.1: no SONG VIEW key - the ARRANGER has what that page had)
        for (auto& [b, w] : keys2) { b->setBounds (row2.removeFromLeft (S (w)).toNearestInt()); row2.removeFromLeft (S (5)); }
        loopSectBtn.getProperties().set ("prvShort", "LOOP SECT");
        if (editMenuBtn.getParentComponent() == nullptr) addChildComponent (editMenuBtn);
        editMenuBtn.getProperties().set ("prvKind", (int) modern::KeyKind::Normal);
        modernKey (editMenuBtn, row2.removeFromLeft (S (82)), juce::String::fromUTF8 ("EDIT \xe2\x96\xbe"));
        editMenuBtn.onClick = [this] { popupOf (editMenuBtn, editMenuItems()); };
        if (t.polar() && row2.getWidth() >= S (5 + 72))
        {
            // (item 46, POLAR) NOTES beside EDIT, where the row has room for it
            if (notesBtn.getParentComponent() == nullptr) addChildComponent (notesBtn);
            row2.removeFromLeft (S (5));
            notesBtn.getProperties().set ("prvKind", (int) modern::KeyKind::Normal);
            modernKey (notesBtn, row2.removeFromLeft (std::min (S (90), row2.getWidth())), "NOTES");
            notesBtn.setClickingTogglesState (false);
            notesBtn.setTooltip ("SONG NOTES: YOUR NOTES ABOUT THIS SONG, KEPT IN IT AND SAVED WITH IT (THE MAIN MENU'S SONG NOTES; NOT BUGS & REQUESTS)");
            notesBtn.onClick = [this] { if (openNotes) openNotes(); };
        }
        for (auto* b : { &cutBtn, &copyBtn, &pasteBtn, &dupBtn, &loopSelBtn }) b->setVisible (false);
        list.modernRowH = modernRowFit (c.getHeight(), t); list.modernTextPx = S (1.8f);
        list.setBounds (c.toNearestInt());
        layoutList();
        return;
    }
    for (auto* b : { &cutBtn, &copyBtn, &pasteBtn, &dupBtn, &loopSelBtn }) b->setVisible (true);
    list.modernRowH = -1;
    // four rows of buttons under the list:
    //   BLOCK [-] 000 [+]   ADD  NEW  DEL
    //   [UP] [DOWN]  CUT  COPY  PASTE  ARRANGE
    //   CLONE IN PLACE   DUPLICATE
    //   LOOP SELECTION   LOOP SECTION
    const float px = Theme::px;
    auto r = getLocalBounds().reduced ((int) (px * 2));
    const int rowH = (int) (px * 11);
    const int gap = (int) px;
    auto charsW = [px] (int chars) { return (int) (px * 6 * chars + px * 4); };
    {
        // SHOW ALL sits at the right end of the title bar
        auto titleRow = r.removeFromTop ((int) (PixelFont::textHeight (px) + px * 2));
        wholeBtn.setBounds (titleRow.removeFromRight (charsW (8)).withTrimmedTop (-(int) px).withTrimmedBottom ((int) (px * 0.5f)));
        // ARRANGER at the left end (the title is in the middle); not when the panel is too narrow for it beside the title
        const int aw2 = charsW (8);
        const bool room = (titleRow.getWidth() + charsW (8)) / 2 - (int) (PixelFont::textWidth ("SEQUENCE", px) * 0.5f) - (int) (px * 4) >= aw2;
        arrangerBtn.setVisible (room);
        arrangerBtn.setBounds (titleRow.removeFromLeft (aw2).withTrimmedTop (-(int) px).withTrimmedBottom ((int) (px * 0.5f)));
    }

    auto row4 = r.removeFromBottom (rowH); r.removeFromBottom (gap);
    auto row3 = r.removeFromBottom (rowH); r.removeFromBottom (gap);
    auto row2 = r.removeFromBottom (rowH); r.removeFromBottom (gap);
    auto row1 = r.removeFromBottom (rowH); r.removeFromBottom ((int) px * 2);
    // (spread wide by SHOW ALL: the buttons keep their sidebar size, at the left)
    const int btnW = charsW (31);
    for (auto* row : { &row1, &row2, &row3, &row4 }) if (row->getWidth() > btnW + charsW (4)) *row = row->withWidth (btnW);

    delBtn.setBounds (row1.removeFromRight (charsW (4))); row1.removeFromRight (gap);
    newBtn.setBounds (row1.removeFromRight (charsW (4))); row1.removeFromRight (gap);
    insBtn.setBounds (row1.removeFromRight (charsW (4))); row1.removeFromRight (gap * 2);
    blockBox.setBounds (row1);

    const int aw = (int) (px * 6 * 3);
    upBtn.setBounds (row2.removeFromLeft (aw)); row2.removeFromLeft (gap);
    downBtn.setBounds (row2.removeFromLeft (aw)); row2.removeFromLeft (gap * 2);
    // widths follow the labels; whatever is left over is shared out
    auto share = [&] (juce::Rectangle<int> row, std::vector<PixButton*> bs)
    {
        int need = gap * ((int) bs.size() - 1);
        for (auto* b : bs) need += charsW (b->getButtonText().length());
        const int extra = std::max (0, row.getWidth() - need) / (int) bs.size();
        for (auto* b : bs)
        {
            b->setBounds (b == bs.back() ? row : row.removeFromLeft (charsW (b->getButtonText().length()) + extra));
            row.removeFromLeft (gap);
        }
    };
    share (row2, { &cutBtn, &copyBtn, &pasteBtn });   // (Beta 3.1: the SONG VIEW key is gone; ARRANGER is in the title bar)
    share (row3, { &cloneInPlaceBtn, &dupBtn });
    share (row4, { &loopSelBtn, &loopSectBtn });

    list.setBounds (r);
    layoutList();
}

void SequencePanel::layoutList()
{
    const float px = list.pxText();
    // SHOW ALL: as many columns as the song needs, each wide enough for a row (at least 22 characters)
    {
        const float all = (float) list.getWidth() - px * 9;
        const int n = std::max (1, (int) proc.song.sequence.size());
        const int fit = std::max (1, (int) (all / (px * PixelFont::kCellW * 22)));
        const int want = (n + list.rowsPerColumn() - 1) / list.rowsPerColumn();
        const int cols = wholeBtn.getToggleState() ? juce::jlimit (1, fit, want) : 1;
        if (cols != list.columns) { list.columns = cols; list.repaint(); }
    }
    if (list.isPolarRows())
    {
        const auto& t = modern::live();
        const float all = (float) list.getWidth() - t.s (8);
        const int n = std::max (1, (int) proc.song.sequence.size()), fit = std::max (1, (int) (all / t.s (260)));
        const int cols = wholeBtn.getToggleState() ? juce::jlimit (1, fit, std::max (std::min (4, n), (n + list.rowsPerColumn() - 1) / list.rowsPerColumn())) : 1;
        if (cols != list.columns) { list.columns = cols; list.repaint(); }
        const float listW = list.columns > 1 ? list.columnWidth() : (float) list.getWidth() - t.s (8);
        list.numberX = t.s (42); list.nameX = t.s (100); list.nameEndX = listW - t.s (10); list.tagZoneX = list.nameX; list.grabX = t.s (39);
        return;
    }
    // each row: "000  NAME....  000  SECTION": the position, the block's name (BLOCK when it has none) in a zone
    // that takes about half of what's left, the block number (it never changes), then the section label
    {
        const float cell = px * PixelFont::kCellW;
        const float listW = list.columns > 1 ? list.columnWidth() : (float) list.getWidth() - (list.isModern() ? modern::live().s (12) : px * 9);   // (less the scrollbar)
        list.nameX = px * 8.0f + PixelFont::textWidth ("000  ", px);
        const float rest = listW - list.nameX - PixelFont::textWidth (" 000  ", px);
        const int nameChars = juce::jlimit (5, 18, (int) (rest * 0.55f / cell));
        list.nameEndX = list.nameX + nameChars * cell;
        list.numberX = list.nameEndX + cell;
        list.tagZoneX = list.numberX + PixelFont::textWidth ("000 ", px);
        list.grabX = list.nameX - cell;   // (the position numbers: drag there to move)
    }
}

// =========================================================================== Sections
void syncSectionLoop (PaulaProcessor& proc)
{
    auto& st = proc.editorState;
    int a = -1, b = -1;
    const int n = (int) proc.song.sequence.size();
    if (st.selectionLoop)
    {
        a = juce::jlimit (0, n - 1, std::min (st.selLoopFrom, st.selLoopTo));
        b = juce::jlimit (0, n - 1, std::max (st.selLoopFrom, st.selLoopTo));
    }
    else if (st.sectionLoop) sectionRange (proc.song, st.seqPos, a, b);
    if (a != proc.player.songLoopStart() || b != proc.player.songLoopEnd())
        proc.withLock ([&] { proc.player.setSongLoop (a, b); });
}

void editSectionDialog (PaulaProcessor& proc, int pos, std::function<void (const juce::String&)> done)
{
    const int idx = sectionAt (proc.song.sections, pos);
    const juce::String current = idx >= 0 ? juce::String (proc.song.sections[(size_t) idx].name)
                                          : "SECTION " + juce::String ((int) proc.song.sections.size() + 1);
    auto* w = new juce::AlertWindow (idx >= 0 ? "Section" : "New section",
                                     (idx >= 0 ? "Rename the section starting at position " : "Start a section at position ") + juce::String (pos).paddedLeft ('0', 3),
                                     juce::MessageBoxIconType::NoIcon);
    w->addTextEditor ("name", current);
    w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    if (idx >= 0) w->addButton ("Remove", 2);
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    auto* p = &proc;
    w->enterModalState (true, juce::ModalCallbackFunction::create ([p, w, pos, done] (int r)
    {
        if (r == 0) return;
        auto& song = p->song;
        p->history.structure (r == 2 ? "REMOVE SECTION" : "SECTION");
        auto secs = song.sections;
        const int i = sectionAt (secs, pos);
        juce::String msg;
        if (r == 2) { if (i >= 0) secs.erase (secs.begin() + i); msg = "SECTION REMOVED"; }
        else
        {
            auto name = capitalisedName (w->getTextEditorContents ("name"), 16).toStdString();
            if (name.empty()) name = "SECTION";
            if (i >= 0) secs[(size_t) i].name = name; else secs.push_back ({ pos, name });
            msg = "SECTION \"" + juce::String (name) + "\" STARTS AT POSITION " + juce::String (pos).paddedLeft ('0', 3);
        }
        tidySections (secs, (int) song.sequence.size());
        p->withLock ([&] { std::swap (song.sections, secs); });
        syncSectionLoop (*p);
        if (done) done (msg);
    }), true);
}

void SequencePanel::nameBlockAt (int row)
{
    if (row < 0 || row >= (int) proc.song.sequence.size()) return;
    juce::Component::SafePointer<SequencePanel> safe (this);
    editBlockNameDialog (proc, proc.song.sequence[(size_t) row], [safe] (const juce::String& m)
    {
        if (safe == nullptr) return;
        safe->changed(); safe->repaint();
        if (safe->onStatus) safe->onStatus (m);
    });
}

void editBlockNameDialog (PaulaProcessor& proc, int block, std::function<void (const juce::String&)> done)
{
    block = proc.song.safeBlock (block);
    const juce::String num = juce::String (block).paddedLeft ('0', 3);
    auto* w = new juce::AlertWindow ("Block name", "Name block " + num + " (empty: no name)", juce::MessageBoxIconType::NoIcon);
    w->addTextEditor ("name", juce::String (proc.song.blocks[(size_t) block].name));
    w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    auto* p = &proc;
    w->enterModalState (true, juce::ModalCallbackFunction::create ([p, w, block, num, done] (int r)
    {
        if (r != 1) return;
        setBlockName (*p, block, w->getTextEditorContents ("name"));
        const juce::String n (p->song.blocks[(size_t) block].name);
        if (done) done (n.isEmpty() ? "BLOCK " + num + ": NO NAME" : "BLOCK " + num + " IS \"" + n + "\"");
    }), true);
}

void setBlockName (PaulaProcessor& proc, int block, const juce::String& name)
{
    block = proc.song.safeBlock (block);
    const auto n = capitalisedName (name, 24).toStdString();
    if (n == proc.song.blocks[(size_t) block].name) return;
    proc.history.block (block, "BLOCK NAME");
    proc.withLock ([&] { proc.song.blocks[(size_t) block].name = n; });
}

// =========================================================================== Block
BlockPanel::BlockPanel (PaulaProcessor& p, std::function<void()> c)
    : proc (p), changed (std::move (c))
{
    setWantsKeyboardFocus (true);   // (PB-002, Beta 3.1: a click here gives this section the keyboard)
    auto& st = proc.editorState;
    current.format = [] (int v) { return juce::String (v).paddedLeft ('0', 3); };
    current.onChange = [this, &st] (int v)
    {
        st.block = proc.song.safeBlock (v);
        st.line = std::min (st.line, proc.song.blocks[(size_t) st.block].lines - 1);
        changed();
    };
    lines.onChange = [this, &st] (int v)
    {
        proc.history.block (st.block, "BLOCK LINES", true);
        proc.withLock ([&] { proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].lines = juce::jlimit (1, kMaxLines, v); });
        st.line = std::min (st.line, v - 1);
        changed();
    };
    newBtn.onClick = [this, &st]
    {
        if (proc.song.blocks.size() >= (size_t) kMaxBlocks) return;
        if (pushStructUndo) pushStructUndo ("NEW BLOCK");
        proc.withLock ([&] { proc.song.blocks.push_back (Block{}); });
        st.block = (int) proc.song.blocks.size() - 1;
        st.line = 0;
        changed();
    };
    cloneBtn.onClick = [this, &st]
    {
        if (proc.song.blocks.size() >= (size_t) kMaxBlocks) return;
        if (pushStructUndo) pushStructUndo ("CLONE BLOCK");
        proc.withLock ([&] { proc.song.blocks.push_back (proc.song.blocks[(size_t) proc.song.safeBlock (st.block)]); });
        st.block = (int) proc.song.blocks.size() - 1;
        changed();
    };
    delBtn.onClick = [this, &st]
    {
        if (proc.song.blocks.size() <= 1) return;
        if (pushStructUndo) pushStructUndo ("DELETE BLOCK");
        const int del = proc.song.safeBlock (st.block);
        proc.withLock ([&] {
            proc.song.blocks.erase (proc.song.blocks.begin() + del);
            for (auto& s : proc.song.sequence)
                if (s > del) --s;
                else if (s == del) s = std::max (0, del - 1);
            for (auto& in : proc.song.instruments)   // (PHRASEs keep pointing at the same block; its own goes)
            {
                for (auto& ph : in.phrases) { if (ph.block == del) ph.block = -1; else if (ph.block > del) --ph.block; }
                in.phrases.erase (std::remove_if (in.phrases.begin(), in.phrases.end(), [] (const Phrase& ph) { return ph.block < 0; }), in.phrases.end());
            }
        });
        st.block = std::max (0, del - 1);
        st.line = std::min (st.line, proc.song.blocks[(size_t) st.block].lines - 1);
        changed();
    };
    auto swapWith = [this, &st] (int delta)
    {
        const int a = proc.song.safeBlock (st.block), b = a + delta;
        if (b < 0 || b >= (int) proc.song.blocks.size()) return;
        if (pushStructUndo) pushStructUndo ("CHANGE BLOCK NUMBER");
        proc.withLock ([&] { swapBlockNumbers (proc.song, a, b); });
        st.block = b;
        changed();
    };
    numDownBtn.onClick = [swapWith] { swapWith (-1); };
    numUpBtn.onClick = [swapWith] { swapWith (1); };
    doubleBtn.onClick = [this] { if (onDouble) onDouble(); };
    gridBtn.onClick = [this] { if (onGrid) onGrid(); };
    gridBtn.onRightClick = [this] { if (onGridMenu) onGridMenu(); };
    pageViewBtn.onClick = [this] { if (onPageView) onPageView(); };
    pageViewBtn.onRightClick = [this] { if (onPageViewMenu) onPageViewMenu(); };
    pageViewBtn.getProperties().set ("prvTip", "How much of the block the pattern shows: SCROLL (its usual size), FULL, 1/2, 1/4 or 1/8 of the block to a page. Right-click to pick, and for LOOP PAGE");
    halveBtn.onClick = [this] { if (onHalve) onHalve(); };
    for (auto* c2 : std::initializer_list<juce::Component*> { &doubleBtn, &halveBtn, &gridBtn, &pageViewBtn, &current, &lines, &newBtn, &cloneBtn, &delBtn, &countLabel, &numDownBtn, &numUpBtn })
        addAndMakeVisible (c2);
}

void BlockPanel::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) showBlockMenu();
}

// (PF-016) PURGE UNUSED BLOCKS: shows which blocks nothing plays, asks, then takes them out, closes the numbers up and
// changes every reference (song positions, phrases) in one step that UNDO takes back whole. Nothing on disk is touched.
void BlockPanel::purgeUnusedBlocks()
{
    auto say = [this] (const juce::String& m) { if (onStatus) onStatus (m); };
    if (proc.player.isPlaying()) { say ("PURGE UNUSED BLOCKS: STOP PLAYBACK FIRST (THE BLOCKS ARE RENUMBERED)"); return; }
    const auto plan = planBlockPurge (proc.song);
    const int n = (int) proc.song.blocks.size();
    if (plan.unused.empty()) { say ("NO UNUSED BLOCKS: EVERY ONE OF THE " + juce::String (n) + " IS PLAYED BY A SONG POSITION OR A PHRASE"); return; }
    // the preview: each block that would go, by number and name, and whether it holds anything
    juce::String list;
    const int shown = std::min ((int) plan.unused.size(), 10);
    for (int i = 0; i < shown; ++i)
    {
        const int b = plan.unused[(size_t) i];
        const auto& blk = proc.song.blocks[(size_t) b];
        const bool empty = std::find (plan.emptyUnused.begin(), plan.emptyUnused.end(), b) != plan.emptyUnused.end();
        list << (i > 0 ? ", " : "") << juce::String (b).paddedLeft ('0', 3) << (blk.name.empty() ? juce::String() : " " + juce::String (blk.name)) << (empty ? " (EMPTY)" : " (HAS NOTES)");
    }
    if ((int) plan.unused.size() > shown) list << " AND " << ((int) plan.unused.size() - shown) << " MORE";
    const int all = (int) plan.unused.size(), empties = (int) plan.emptyUnused.size();
    juce::Component::SafePointer<BlockPanel> safe (this);
    std::vector<MenuItem> items;
    items.push_back ({ "DELETE " + juce::String (all == 1 ? "THIS BLOCK" : "THESE " + juce::String (all) + " BLOCKS") + " - THE REST ARE RENUMBERED, THE SONG PLAYS THE SAME (UNDO BRINGS THEM BACK)", [safe] { if (safe != nullptr) safe->applyPurge (false); } });
    if (empties > 0 && empties < all)
        items.push_back ({ "DELETE ONLY THE " + juce::String (empties) + (empties == 1 ? " EMPTY ONE" : " EMPTY ONES") + " (KEEP THE ONES WITH NOTES)", [safe] { if (safe != nullptr) safe->applyPurge (true); } });
    items.push_back ({ "CANCEL (NOTHING DELETED)", [safe] { if (safe != nullptr && safe->onStatus) safe->onStatus ("PURGE UNUSED BLOCKS: CANCELLED, NOTHING CHANGED"); } });
    showMenu ("NO SONG POSITION OR PHRASE PLAYS " + juce::String (all) + " OF THE " + juce::String (n) + " BLOCKS: " + list, std::move (items));
}

int BlockPanel::applyPurge (bool onlyEmpty)
{
    auto say = [this] (const juce::String& m) { if (onStatus) onStatus (m); };
    if (proc.player.isPlaying()) { say ("PURGE UNUSED BLOCKS: STOP PLAYBACK FIRST"); return 0; }
    auto& st = proc.editorState;
    // worked out on a copy (blocks, positions, phrases), checked, then swapped in under the lock as one undo step
    auto workHeld = std::make_unique<Song>(); auto& work = *workHeld;   // (TB4: a Song is ~265 KB with the TABLE BANK - kept off the stack; macOS gives a thread 512 KB)
    work.blocks = proc.song.blocks;
    work.sequence = proc.song.sequence;
    work.sections = proc.song.sections;
    for (size_t i = 0; i < work.instruments.size(); ++i) work.instruments[i].phrases = proc.song.instruments[i].phrases;
    const auto plan = planBlockPurge (work, onlyEmpty);   // (planned again here: the song as it is now)
    const int before = (int) work.blocks.size();
    const int gone = applyBlockPurge (work, plan);
    if (gone <= 0) { say ("PURGE UNUSED BLOCKS: NOTHING TO DELETE"); return 0; }
    const auto wrong = checkBlockReferences (work);
    if (! wrong.empty()) { say ("PURGE UNUSED BLOCKS: NOT DONE - THE CHECK FOUND " + juce::String (wrong.front()).toUpperCase() + " (NOTHING CHANGED)"); return 0; }
    proc.history.structure ("PURGE " + juce::String (gone) + (gone == 1 ? " UNUSED BLOCK" : " UNUSED BLOCKS"));
    proc.withLock ([&]
    {
        std::swap (proc.song.blocks, work.blocks);
        std::swap (proc.song.sequence, work.sequence);
        for (size_t i = 0; i < work.instruments.size(); ++i) std::swap (proc.song.instruments[i].phrases, work.instruments[i].phrases);
        proc.player.setLineLoop (-1, 0, 0);
    });
    // what the editor points at follows its block; one that went: the block of the song position
    const int cur = juce::jlimit (0, before - 1, st.block);
    st.block = plan.newNumber[(size_t) cur] >= 0 ? plan.newNumber[(size_t) cur] : proc.song.safeBlock (proc.song.sequence[(size_t) juce::jlimit (0, (int) proc.song.sequence.size() - 1, st.seqPos)]);
    st.line = std::min (st.line, proc.song.blocks[(size_t) st.block].lines - 1);
    if (st.loopBlock >= 0) { const int lb = st.loopBlock < before ? plan.newNumber[(size_t) st.loopBlock] : -1; st.loopBlock = lb; if (lb < 0) { st.loopOn = false; st.pageLoop = false; } }
    changed();
    say (juce::String (gone) + (gone == 1 ? " UNUSED BLOCK" : " UNUSED BLOCKS") + " DELETED - " + juce::String ((int) proc.song.blocks.size()) + " LEFT, RENUMBERED 000-"
         + juce::String ((int) proc.song.blocks.size() - 1).paddedLeft ('0', 3) + "; EVERY POSITION AND PHRASE PLAYS WHAT IT DID (UNDO BRINGS THEM BACK)");
    return gone;
}

juce::Rectangle<int> BlockPanel::titleArea() const
{
    // the title row, left of GRID
    if (modern::appliesTo (*this))
    {
        const auto& t = modern::live();
        return juce::Rectangle<float> (t.s (10), t.s (5), (float) pageViewBtn.getX() - t.s (18), t.s (30)).toNearestInt();
    }
    const float px = Theme::px;
    return juce::Rectangle<float> ((float) pageViewBtn.getRight() + px, 0.0f, (float) (gridBtn.getX() - pageViewBtn.getRight()) - px * 2, PixelFont::textHeight (px) + px * 3).toNearestInt();
}

// (PG-002) a double-click on the title: the block's name, typed where it stands
void BlockPanel::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (titleArea().contains (e.getPosition())) renameBlock();
}

void BlockPanel::renameBlock()
{
    const int b = proc.song.safeBlock (proc.editorState.block);
    juce::Component::SafePointer<BlockPanel> safe (this);
    openInlineEdit (nameEdit, *this, titleArea(), juce::String (proc.song.blocks[(size_t) b].name).trim(), 24, [safe, b] (const juce::String& typed)
    {
        if (safe == nullptr) return;
        const bool same = typed == juce::String (safe->proc.song.blocks[(size_t) safe->proc.song.safeBlock (b)].name);
        setBlockName (safe->proc, b, typed);
        safe->changed();
        if (! same && safe->onStatus)
            safe->onStatus (typed.isEmpty() ? "BLOCK " + juce::String (b).paddedLeft ('0', 3) + ": NAME REMOVED"
                                            : "BLOCK " + juce::String (b).paddedLeft ('0', 3) + " IS NOW \"" + typed + "\"");
        if (safe->returnFocus) safe->returnFocus();
    });
}

// (PB-002, Beta 3.1) the BLOCK section with the keyboard: Delete asks before deleting the block itself (which is not the
// same as taking a position out of the song - that is the SEQUENCE list's and the ARRANGER's Delete); copy, cut and paste
// are the block's; the arrows step through the blocks. Nothing here reaches the pattern's notes.
bool BlockPanel::keyPressed (const juce::KeyPress& k)
{
    const auto m = k.getModifiers();
    const int code = k.getKeyCode();
    auto& st = proc.editorState;
    if (m.isCommandDown() && ! m.isAltDown())
    {
        const auto ch = juce::CharacterFunctions::toLowerCase ((juce::juce_wchar) code);
        if (ch == 'c' && ! m.isShiftDown()) { if (onCopyBlock) onCopyBlock (false); return true; }
        if (ch == 'x' && ! m.isShiftDown()) { if (onCopyBlock) onCopyBlock (true); return true; }
        if (ch == 'v') { if (onPasteBlock) onPasteBlock(); return true; }
        if (ch == 'r' && ! m.isShiftDown()) { renameBlock(); return true; }
        return false;
    }
    if (m.isAltDown() || m.isCtrlDown()) return false;
    if (code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey) { askDeleteBlock(); return true; }
    if (code == juce::KeyPress::upKey || code == juce::KeyPress::leftKey || code == juce::KeyPress::downKey || code == juce::KeyPress::rightKey)
    {
        const int d = (code == juce::KeyPress::upKey || code == juce::KeyPress::leftKey) ? -1 : 1;
        const int nb = juce::jlimit (0, (int) proc.song.blocks.size() - 1, st.block + d);
        if (nb != st.block)
        {
            // (PW.4 C11, the owner's failed test 36: "Up/down arrows do not work on the BLOCK page") while the song plays with FOLLOW on, the
            // view went straight back to the block playing - the arrows seemed to do nothing. Stepping the block here now lets go of FOLLOW
            // (the block chosen stays shown, the song plays on; Cmd+F or FOLLOW follows again). Block play keeps its own rule: the block
            // picked plays next and stays shown till then
            const bool letGo = st.follow && proc.player.isPlaying() && proc.player.getMode() == Player::Mode::Song;
            if (letGo) st.follow = false;
            st.block = nb; st.line = std::min (st.line, proc.song.blocks[(size_t) nb].lines - 1);
            changed();
            if (letGo && onStatus) onStatus ("BLOCK " + juce::String (nb).paddedLeft ('0', 3) + " SHOWN - FOLLOW OFF WHILE THE SONG PLAYS ON (CMD+F OR FOLLOW TO FOLLOW AGAIN)");
        }
        else if (onStatus) onStatus (d < 0 ? "BLOCK 000 IS THE FIRST" : "BLOCK " + juce::String (st.block).paddedLeft ('0', 3) + " IS THE LAST (NEW OR CLONE MAKES ANOTHER)");   // (PW6-C01: never silent)
        return true;
    }
    if (code == juce::KeyPress::returnKey || code == juce::KeyPress::escapeKey) { if (toPage) toPage(); return true; }
    return false;
}

void BlockPanel::askDeleteBlock()
{
    auto& st = proc.editorState;
    if (proc.song.blocks.size() <= 1) { if (onStatus) onStatus ("CAN'T DELETE THE ONLY BLOCK"); return; }
    const int b = proc.song.safeBlock (st.block);
    int used = 0; for (int s : proc.song.sequence) used += s == b;
    const auto& blk = proc.song.blocks[(size_t) b];
    const juce::String what = "BLOCK " + juce::String (b).paddedLeft ('0', 3) + (blk.name.empty() ? juce::String() : " " + juce::String (blk.name).toUpperCase());
    juce::Component::SafePointer<BlockPanel> safe (this);
    std::vector<MenuItem> items;
    items.push_back ({ "DELETE THE BLOCK ITSELF, WITH ITS NOTES (UNDO BRINGS IT BACK)", [safe] { if (safe != nullptr) safe->delBtn.onClick(); } });
    items.push_back ({ "CANCEL (NOTHING DELETED)", [safe, what] { if (safe != nullptr && safe->onStatus) safe->onStatus (what + ": NOT DELETED"); } });
    showMenu ("DELETE " + what + "? " + (used == 0 ? juce::String ("THE SONG DOESN'T PLAY IT.") : "THE SONG PLAYS IT AT " + juce::String (used) + (used == 1 ? " POSITION" : " POSITIONS") + ".")
              + " (TO TAKE A POSITION OUT OF THE SONG AND KEEP THE BLOCK: DELETE IN THE SEQUENCE LIST OR THE ARRANGER)", std::move (items));
}

void BlockPanel::clearBlockAsk()
{
    const int b = proc.song.safeBlock (proc.editorState.block);
    std::vector<int> at;
    for (int i = 0; i < (int) proc.song.sequence.size(); ++i) if (proc.song.sequence[(size_t) i] == b) at.push_back (i);
    const auto& blk = proc.song.blocks[(size_t) b];
    const juce::String what = "BLOCK " + juce::String (b).paddedLeft ('0', 3) + (blk.name.empty() ? juce::String() : " " + juce::String (blk.name).toUpperCase());
    juce::String where;
    if (at.size() > 1)
    {
        juce::StringArray ps;
        for (size_t i = 0; i < at.size() && i < 8; ++i) ps.add (juce::String (at[i]).paddedLeft ('0', 3));
        where = " THE SONG PLAYS IT AT " + juce::String ((int) at.size()) + " POSITIONS (" + ps.joinIntoString (", ") + (at.size() > 8 ? ", ..." : "")
                + "): ALL OF THEM WILL PLAY IT EMPTY.";
    }
    else if (at.size() == 1) where = " THE SONG PLAYS IT AT POSITION " + juce::String (at[0]).paddedLeft ('0', 3) + ".";
    else where = " THE SONG DOESN'T PLAY IT.";
    juce::Component::SafePointer<BlockPanel> safe (this);
    std::vector<MenuItem> items;
    items.push_back ({ "CLEAR ITS NOTES AND COMMANDS (UNDO BRINGS THEM BACK)", [safe, b] { if (safe != nullptr) safe->clearBlockNow (b); } });
    items.push_back ({ "CANCEL (NOTHING CLEARED)", [safe, what] { if (safe != nullptr && safe->onStatus) safe->onStatus (what + ": NOT CLEARED"); } });
    showMenu ("CLEAR " + what + "?" + where + " (THE BLOCK, ITS LINES AND NAME STAY - TO REMOVE THE BLOCK: DELETE BLOCK)", std::move (items));
}

void BlockPanel::clearBlockNow (int b)
{
    b = proc.song.safeBlock (b);
    proc.history.block (b, "CLEAR BLOCK");
    proc.withLock ([&] { auto& blk = proc.song.blocks[(size_t) b]; for (int l = 0; l < blk.lines; ++l) for (int t = 0; t < kMaxTracks; ++t) blk.at (l, t) = Cell {}; });
    changed();
    if (onStatus) onStatus ("BLOCK " + juce::String (b).paddedLeft ('0', 3) + " CLEARED (CMD+Z: UNDO)");
}

void BlockPanel::showBlockMenu()
{
    const int b = proc.song.safeBlock (proc.editorState.block);
    juce::Component::SafePointer<BlockPanel> safe (this);
    auto act = [safe] (std::function<void (BlockPanel&)> f) { return [safe, f] { if (safe != nullptr) f (*safe); }; };
    showMenu ("BLOCK " + juce::String (b).paddedLeft ('0', 3), {
        { "COPY BLOCK", act ([] (BlockPanel& p) { if (p.onCopyBlock) p.onCopyBlock (false); }) },
        { "CUT BLOCK", act ([] (BlockPanel& p) { if (p.onCopyBlock) p.onCopyBlock (true); }) },
        { "PASTE TO BLOCK (THE COPIED BLOCK'S CONTENTS INTO THIS ONE)", act ([] (BlockPanel& p) { if (p.onPasteBlock) p.onPasteBlock(); }) },
        { "CLEAR BLOCK...", act ([] (BlockPanel& p) { p.clearBlockAsk(); }) },
        { "DUPLICATE BLOCK", act ([] (BlockPanel& p) { p.cloneBtn.onClick(); }) },
        { "NEW BLOCK", act ([] (BlockPanel& p) { p.newBtn.onClick(); }) },
        { "DELETE BLOCK", act ([] (BlockPanel& p) { p.delBtn.onClick(); }) },
        { "DOUBLE LENGTH", act ([] (BlockPanel& p) { if (p.onDouble) p.onDouble(); }) },
        { "HALVE LENGTH", act ([] (BlockPanel& p) { if (p.onHalve) p.onHalve(); }) },
        { "BLOCK NAME (OR DOUBLE-CLICK THE TITLE)", act ([] (BlockPanel& p) { p.renameBlock(); }) },
        { "PURGE UNUSED BLOCKS...", act ([] (BlockPanel& p) { p.purgeUnusedBlocks(); }) },
    });
}

void BlockPanel::refresh()
{
    auto& st = proc.editorState;
    current.setRange (0, (int) proc.song.blocks.size() - 1);
    current.setValue (proc.song.safeBlock (st.block));
    lines.setValue (proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].lines);
    countLabel.setText ("OF " + juce::String ((int) proc.song.blocks.size()).paddedLeft ('0', 3));
    repaint();   // (the title shows the block's name)
}

void BlockPanel::paint (juce::Graphics& g)
{
    // the title carries the block's name when it has one and it fits
    const auto& blk = proc.song.blocks[(size_t) proc.song.safeBlock (proc.editorState.block)];
    const auto nm = shownName (juce::String (blk.name)).trim();
    // (PG-001) and its length in bars (16 lines to the bar): after the name when both fit, else in place of it
    const auto bars = juce::String (blockBarsText (blk.lines));
    juce::String title = "BLOCK";
    if (modern::appliesTo (*this) && modern::live().polar())
    {
        const auto& t = modern::live();
        paintPolarPanel (g, *this, juce::String::fromUTF8 ("BLOCK \xc2\xb7 ") + bars, 36, (float) pageViewBtn.getX());
        modern::paint::text (g, "OF " + juce::String ((int) proc.song.blocks.size()).paddedLeft ('0', 3), modernCountArea, t.label (modern::polar::css (11)), t.fieldLabel, juce::Justification::centredRight);
        return;
    }
    if (modern::appliesTo (*this))
    {
        const auto& t = modern::live();
        const auto tf = t.label (t.polar() ? 24 : 17.5f);
        // (Beta 3.1: on POLAR "BLOCK - 4 BARS" ran under the VIEW key. POLAR centres a panel's title across the whole plate,
        // and this panel has two keys in its title row. The title is now set in the room there really is - from the plate's
        // edge to the VIEW key - and only as much of it as fits there, its letter spacing allowed for.)
        const auto row = juce::Rectangle<float> (t.s (18), t.s (8), (float) pageViewBtn.getX() - t.s (18) - t.s (12), t.s (t.polar() ? 30 : 24));
        const auto fits = [&] (const juce::String& s) { return juce::GlyphArrangement::getStringWidth (tf, t.caps (s)) * (t.polar() ? 1.25f : 1.12f) + (t.polar() ? t.s (40) : t.s (28)) < row.getWidth(); };
        if (nm.isNotEmpty() && fits ("BLOCK: " + nm + "  -  " + bars)) title = "BLOCK: " + nm + "  -  " + bars;
        else if (fits ("BLOCK  -  " + bars)) title = "BLOCK  -  " + bars;
        else if (nm.isNotEmpty() && fits ("BLOCK: " + nm)) title = "BLOCK: " + nm;
        else if (fits (bars)) title = bars;
        modern::paint::plate (g, getLocalBounds().toFloat().reduced (t.s (2)), t, {});
        modern::paint::sectionTitle (g, row, t, title);
        // OF and the block count in a well (the retro count label is not shown)
        auto a = modernCountArea;
        modern::paint::text (g, t.caps ("OF"), a.removeFromLeft (t.s (34)), t.label (t.polar() ? 23 : 16.5f), t.fieldLabel, juce::Justification::centredLeft);
        modern::paint::well (g, a, t);
        modern::paint::text (g, juce::String ((int) proc.song.blocks.size()).paddedLeft ('0', 3), a, t.mono (std::min (26.0f, a.getHeight() / t.scale * 0.72f)), t.text, juce::Justification::centred);
        return;
    }
    {
        // (the title is centred between VIEW, at the left, and GRID: what fits between them)
        const float room = (float) getWidth() - Theme::px * 12 - 2.0f * (float) std::max (gridBtn.getWidth(), pageViewBtn.getWidth());
        const auto fits = [&] (const juce::String& s) { return PixelFont::textWidth (s, Theme::px) < room; };
        if (nm.isNotEmpty() && fits ("BLOCK: " + nm + " - " + bars)) title = "BLOCK: " + nm + " - " + bars;
        else if (fits ("BLOCK - " + bars)) title = "BLOCK - " + bars;
        else if (nm.isNotEmpty() && PixelFont::textWidth ("BLOCK: " + nm, Theme::px) < getWidth() - Theme::px * 24 - gridBtn.getWidth() * 2) title = "BLOCK: " + nm;
    }
    Theme::panelBox (g, getLocalBounds().toFloat(), title);
}

void BlockPanel::resized()
{
    moreBtn.setVisible (false);
    if (modern::appliesTo (*this) && modern::live().polar())
    {
        const auto& t = modern::live();
        auto S = [&] (float v) { return t.s (v); };
        auto c = polarPanel (*this, 36);
        gridBtn.getProperties().set ("prvDropdown", true); pageViewBtn.getProperties().set ("prvDropdown", true);
        const float right = (float) getWidth() - S (9);
        gridBtn.setBounds (juce::Rectangle<float> (right - S (76), S (7.5f), S (76), S (30)).toNearestInt());
        pageViewBtn.setBounds (juce::Rectangle<float> (right - S (76 + 4 + 88), S (7.5f), S (88), S (30)).toNearestInt());
        auto row1 = c.removeFromTop (S (29)); c.removeFromTop (S (5));
        modernCountArea = row1.removeFromRight (S (34)); row1.removeFromRight (S (3));
        current.modernLabelW = S (28); current.setBounds (row1.toNearestInt()); current.resized();
        countLabel.setVisible (false);
        auto row2 = c.removeFromTop (S (29));
        lines.modernLabelW = S (26); lines.setBounds (row2.removeFromLeft (row2.getWidth() * 0.345f).toNearestInt()); lines.resized(); row2.removeFromLeft (S (3));
        doubleBtn.getProperties().set ("prvShort", juce::String::fromUTF8 ("\xc3\x97" "2"));
        halveBtn.getProperties().set ("prvShort", juce::String::fromUTF8 ("\xc2\xbd"));
        if (moreBtn.getParentComponent() == nullptr) addChildComponent (moreBtn);
        moreBtn.getProperties().set ("prvModern", true); moreBtn.setButtonText (juce::String::fromUTF8 ("MORE \xe2\x96\xbe"));
        moreBtn.onClick = [this]
        {
            popupOf (moreBtn, { { "RENAME BLOCK... (CMD+R)", [this] { renameBlock(); } }, { "CLEAR BLOCK... (ITS NOTES; THE BLOCK STAYS)", [this] { clearBlockAsk(); } }, { "DELETE BLOCK", [this] { delBtn.onClick(); } }, { "NUM - (SWAP WITH THE BLOCK BEFORE)", [this] { numDownBtn.onClick(); } },
                                { "NUM + (SWAP WITH THE BLOCK AFTER)", [this] { numUpBtn.onClick(); } }, { "PURGE UNUSED BLOCKS...", [this] { purgeUnusedBlocks(); } } });
        };
        shareRow (row2, { &doubleBtn, &halveBtn, &newBtn, &cloneBtn, &moreBtn });
        for (auto* b : { &delBtn, &numDownBtn, &numUpBtn }) b->setVisible (false);
        return;
    }
    if (modern::appliesTo (*this))
    {
        const auto& t = modern::live();
        auto S = [&] (float v) { return t.s (v); };
        auto c = modernContent (*this, t.polar());
        // GRID as a dropdown in the title row
        gridBtn.getProperties().set ("prvDropdown", true);
        gridBtn.setBounds (juce::Rectangle<float> (c.getRight() - S (112), S (6), S (112), S (28)).toNearestInt());
        pageViewBtn.getProperties().set ("prvDropdown", true);
        // (POLAR Design A revision 2 review: POLAR's wider capitals cut "VIEW FULL" to "VIEW FUL" - 14 more there, POLAR only)
        const float viewW = modern::live().polar() ? 138.0f : 124.0f;
        pageViewBtn.setBounds (juce::Rectangle<float> (c.getRight() - S (112) - S (8) - S (viewW), S (6), S (viewW), S (28)).toNearestInt());
        const float rowH = std::min (S (34), (c.getHeight() - S (7)) / 2);
        auto row1 = c.removeFromTop (rowH); c.removeFromTop (S (7));
        current.modernLabelW = S (64);
        current.setBounds (row1.removeFromLeft (S (290)).toNearestInt()); row1.removeFromLeft (S (12));
        modernCountArea = row1.removeFromLeft (S (120));
        countLabel.setVisible (false);
        auto row2 = c.removeFromTop (rowH);
        lines.modernLabelW = S (64);
        lines.setBounds (row2.removeFromLeft (S (220)).toNearestInt()); row2.removeFromLeft (S (6));
        doubleBtn.getProperties().set ("prvShort", juce::String::fromUTF8 ("\xc3\x97" "2"));
        halveBtn.getProperties().set ("prvShort", juce::String::fromUTF8 ("\xc2\xbd"));
        const std::pair<PixButton*, float> keys2[] = { { &doubleBtn, 48 }, { &halveBtn, 48 }, { &newBtn, 62 }, { &cloneBtn, 78 } };
        for (auto& [b, w] : keys2) { b->setBounds (row2.removeFromLeft (S (w)).toNearestInt()); row2.removeFromLeft (S (5)); }
        if (moreBtn.getParentComponent() == nullptr) addChildComponent (moreBtn);
        modernKey (moreBtn, row2.removeFromLeft (S (82)), juce::String::fromUTF8 ("MORE \xe2\x96\xbe"));
        moreBtn.onClick = [this]
        {
            popupOf (moreBtn, { { "CLEAR BLOCK... (ITS NOTES; THE BLOCK STAYS)", [this] { clearBlockAsk(); } }, { "DELETE BLOCK", [this] { delBtn.onClick(); } }, { "NUM - (SWAP WITH THE BLOCK BEFORE)", [this] { numDownBtn.onClick(); } },
                                { "NUM + (SWAP WITH THE BLOCK AFTER)", [this] { numUpBtn.onClick(); } }, { "PURGE UNUSED BLOCKS...", [this] { purgeUnusedBlocks(); } } });
        };
        for (auto* b : { &delBtn, &numDownBtn, &numUpBtn }) b->setVisible (false);
        return;
    }
    for (auto* b : { &delBtn, &numDownBtn, &numUpBtn }) b->setVisible (true);
    countLabel.setVisible (true);
    gridBtn.getProperties().remove ("prvDropdown");
    pageViewBtn.getProperties().remove ("prvDropdown");
    const float px = Theme::px;
    auto r = getLocalBounds().reduced ((int) (px * 2));
    {
        // GRID at the right end of the title bar (as SEQUENCE's SHOW ALL)
        auto titleRow = r.removeFromTop ((int) (PixelFont::textHeight (px) + px * 2));
        gridBtn.setBounds (titleRow.removeFromRight ((int) (px * 6 * 7 + px * 4)).withTrimmedTop (-(int) px).withTrimmedBottom ((int) (px * 0.5f)));
        // VIEW at the left end of the title bar (as ARRANGER on SEQUENCE's)
        pageViewBtn.setBounds (titleRow.removeFromLeft ((int) (px * 6 * pageViewBtn.getButtonText().length() + px * 4)).withTrimmedTop (-(int) px).withTrimmedBottom ((int) (px * 0.5f)));
    }
    const int rowH = (int) (px * 11);
    auto row1 = r.removeFromTop (rowH);
    countLabel.setBounds (row1.removeFromRight ((int) (px * 6 * 7)));
    row1.removeFromRight ((int) (px * 3));
    current.setBounds (row1);
    r.removeFromTop ((int) px * 2);
    auto row2 = r.removeFromTop (rowH);
    const int sb = (int) (px * 6 * 3 + px * 4);
    halveBtn.setBounds (row2.removeFromRight (sb)); row2.removeFromRight ((int) px);
    doubleBtn.setBounds (row2.removeFromRight (sb)); row2.removeFromRight ((int) px * 2);
    lines.setBounds (row2);
    r.removeFromTop ((int) px * 2);
    auto row3 = r.removeFromTop (rowH);
    const int bw = (row3.getWidth() - (int) px * 4) / 5;
    for (auto* b : { &newBtn, &cloneBtn, &delBtn, &numDownBtn, &numUpBtn })
    {
        b->setBounds (row3.removeFromLeft (bw));
        row3.removeFromLeft ((int) px);
    }
}

// =========================================================================== Wave view
int WaveView::sampleAt (float x) const
{
    const auto& in = proc.song.instruments[(size_t) proc.editorState.instrument];
    const float w = (float) std::max (1, getWidth() - 4);
    return juce::jlimit (0, (int) in.data.size(), (int) std::lround ((x - 2.0f) / w * (float) in.data.size()));
}

void WaveView::paint (juce::Graphics& g)
{
    if (modern::appliesTo (*this))
    {
        // (UI-2) a screen well with the sample's own min / max outline in the accent, its rate at the right
        const auto& t = modern::live();
        auto r = getLocalBounds().toFloat();
        modern::paint::well (g, r, t, true);
        const auto& in = proc.song.instruments[(size_t) proc.editorState.instrument];
        auto inner = r.reduced (t.s (6), t.s (4));
        if (! in.hasData())
        {
            modern::paint::text (g, openSample ? "NO SAMPLE - CLICK TO RECORD" : "NO SAMPLE", inner, t.polar() ? t.label (18) : t.label (14), t.dim, juce::Justification::centred);
            return;
        }
        const juce::String rateText = juce::String (juce::roundToInt (in.rate)) + " HZ" + (in.isStereo() ? " ST" : "");
        const auto rf = t.mono (std::min (19.0f, inner.getHeight() / t.scale * 0.7f));
        auto rateArea = inner.removeFromRight (juce::GlyphArrangement::getStringWidth (rf, rateText) + t.s (10));
        const float n = (float) in.data.size();
        if (in.isLooped())
        {
            const float x1 = inner.getX() + inner.getWidth() * in.loopStart / n, x2 = inner.getX() + inner.getWidth() * (in.loopStart + in.loopLength) / n;
            g.setColour (t.accent.withAlpha (0.08f)); g.fillRect (x1, inner.getY(), x2 - x1, inner.getHeight());
            g.setColour (t.second); g.fillRect (x1, inner.getY(), t.s (1), inner.getHeight()); g.fillRect (x2 - t.s (1), inner.getY(), t.s (1), inner.getHeight());
        }
        const int cols = std::max (2, (int) (inner.getWidth() / t.s (1.5f)));
        juce::Path p;
        for (int x = 0; x < cols; ++x)
        {
            const int a = (int) ((int64_t) x * (int64_t) in.data.size() / cols);
            const int b = std::max (a + 1, (int) ((int64_t) (x + 1) * (int64_t) in.data.size() / cols));
            int lo = 32767, hi = -32768;
            for (int i = a; i < b && i < (int) in.data.size(); ++i) { lo = std::min (lo, (int) in.data[(size_t) i]); hi = std::max (hi, (int) in.data[(size_t) i]); }
            const float xx = inner.getX() + inner.getWidth() * (float) x / (float) (cols - 1);
            p.startNewSubPath (xx, inner.getCentreY() - hi / 32768.0f * inner.getHeight() * 0.48f);
            p.lineTo (xx, inner.getCentreY() - lo / 32768.0f * inner.getHeight() * 0.48f + t.s (0.5f));
        }
        // (one soft underlay, not the full glow: a few hundred strokes - see UI2_REPORT, GUI performance)
        g.setColour (t.accent.withAlpha (0.22f)); g.strokePath (p, juce::PathStrokeType (t.s (3.0f)));
        g.setColour (t.accent); g.strokePath (p, juce::PathStrokeType (t.s (1.2f)));
        modern::paint::text (g, rateText, rateArea, rf, t.text, juce::Justification::centredRight);
        return;
    }
    const float px = Theme::px;
    auto r = getLocalBounds().toFloat();
    g.setColour (Theme::skin.bg);
    g.fillRect (r);
    const auto& in = proc.song.instruments[(size_t) proc.editorState.instrument];
    auto inner = r.reduced (2.0f);
    if (! in.hasData())
    {
        PixelFont::drawCentred (g, openSample ? "NO SAMPLE - CLICK TO RECORD" : "NO SAMPLE", inner, px, Theme::skin.dim);
        Theme::bevel (g, r, false, std::max (1.0f, px * 0.5f));
        return;
    }
    const float n = (float) in.data.size();
    if (in.isLooped())
    {
        const float x1 = inner.getX() + inner.getWidth() * in.loopStart / n;
        const float x2 = inner.getX() + inner.getWidth() * (in.loopStart + in.loopLength) / n;
        g.setColour (Theme::skin.stripe);
        g.fillRect (x1, inner.getY(), x2 - x1, inner.getHeight());
        g.setColour (Theme::skin.track[0]);
        g.fillRect (x1, inner.getY(), std::max (1.0f, px * 0.5f), inner.getHeight());
        g.fillRect (x2 - std::max (1.0f, px * 0.5f), inner.getY(), std::max (1.0f, px * 0.5f), inner.getHeight());
    }
    g.setColour (Theme::skin.text);
    const float mid = inner.getCentreY();
    g.fillRect (inner.getX(), mid, inner.getWidth(), 1.0f);
    const int cols = (int) inner.getWidth();
    for (int x = 0; x < cols; ++x)
    {
        const int a = (int) ((int64_t) x * (int64_t) in.data.size() / cols);
        const int b = std::max (a + 1, (int) ((int64_t) (x + 1) * (int64_t) in.data.size() / cols));
        int lo = 32767, hi = -32768;
        for (int i = std::max (0, a - 1); i < b && i < (int) in.data.size(); ++i) { lo = std::min (lo, (int) in.data[(size_t) i]); hi = std::max (hi, (int) in.data[(size_t) i]); }
        const float y1 = mid - hi / 32768.0f * inner.getHeight() * 0.48f;
        const float y2 = mid - lo / 32768.0f * inner.getHeight() * 0.48f;
        g.fillRect (inner.getX() + x, y1, 1.0f, std::max (1.0f, y2 - y1));
    }
    const juce::String rateText = juce::String (juce::roundToInt (in.rate)) + "HZ" + (in.isStereo() ? " ST" : "");
    {
        auto box = juce::Rectangle<float> (PixelFont::textWidth (rateText, px) + px * 2, px * 9)
                       .withPosition (r.getRight() - PixelFont::textWidth (rateText, px) - px * 5, r.getY() + px);
        g.setColour (Theme::skin.bg.withAlpha (0.85f));
        g.fillRect (box);
        PixelFont::drawCentred (g, rateText, box, px, Theme::skin.text);
    }
    Theme::bevel (g, r, false, std::max (1.0f, px * 0.5f));
}

void WaveView::mouseDoubleClick (const juce::MouseEvent&) { if (openEditor) openEditor(); }

void WaveView::mouseDown (const juce::MouseEvent& e)
{
    const auto& in = proc.song.instruments[(size_t) proc.editorState.instrument];
    dragging = 0;
    if (! in.hasData() && openSample && ! e.mods.isPopupMenu()) { openSample(); return; }
    if (! in.isLooped()) return;
    const float w = (float) std::max (1, getWidth() - 4);
    const float n = (float) in.data.size();
    const float xs = 2.0f + w * in.loopStart / n;
    const float xe = 2.0f + w * (in.loopStart + in.loopLength) / n;
    dragging = std::abs (e.position.x - xs) < std::abs (e.position.x - xe) ? 1 : 2;
    proc.history.instrument (proc.editorState.instrument, "LOOP POINTS");
    mouseDrag (e);
}

void WaveView::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging == 0) return;
    const int s = sampleAt (e.position.x);
    proc.withLock ([&] {
        auto& in = proc.song.instruments[(size_t) proc.editorState.instrument];
        int start = in.loopStart, end = in.loopStart + in.loopLength;
        if (dragging == 1) start = juce::jlimit (0, end - 4, s);
        else end = juce::jlimit (start + 4, (int) in.data.size(), s);
        in.loopStart = start; in.loopLength = end - start;
    });
    if (changed) changed();
}

// =========================================================================== Instruments
InstrumentPanel::InstrumentPanel (PaulaProcessor& p, std::function<void()> c, std::function<void (const juce::String&)> s)
    : proc (p), changed (std::move (c)), status (std::move (s)), wave (p)
{
    wave.openSample = [this] { if (openSample) openSample(); };
    auto& st = proc.editorState;
    list.getNumRows = [] { return kMaxInstruments; };
    // PICTURES: each sample's waveform at the row's right end
    list.paintRowPicture = [this] (juce::Graphics& g, int r, juce::Rectangle<float> area)
    {
        const auto& in = proc.song.instruments[(size_t) r];
        if (in.isPlugin() || in.data.empty()) return;
        const auto& sk = Theme::skin;
        const float dot = std::max (1.0f / Theme::deviceScale, Theme::snap (Theme::px * 0.5f));
        const int cols = std::max (2, (int) (area.getWidth() / dot));
        const size_t n = in.data.size();
        const float mid = area.getCentreY(), half = area.getHeight() * 0.5f;
        juce::RectangleList<float> bars;
        for (int c = 0; c < cols; ++c)
        {
            const size_t a = n * (size_t) c / (size_t) cols, b = std::max (a + 1, n * (size_t) (c + 1) / (size_t) cols);
            const size_t step = std::max<size_t> (1, (b - a) / 24);   // (a few dozen looks per column: quick for long samples)
            int lo = 0, hi = 0;
            for (size_t i = a; i < b && i < n; i += step) { lo = std::min<int> (lo, in.data[i]); hi = std::max<int> (hi, in.data[i]); }
            const float y0 = Theme::snap (mid - hi / 32768.0f * half), y1 = Theme::snap (mid - lo / 32768.0f * half);
            bars.addWithoutMerging ({ area.getX() + c * dot, y0, dot, std::max (dot, y1 - y0) });
        }
        g.setColour ((proc.player.instrumentIsOn (r) && ! proc.player.soloedOut (r) ? sk.text : sk.dim).withAlpha (0.75f));
        g.fillRectList (bars);
    };
    list.getRowText = [this] (int r)
    {
        const auto& in = proc.song.instruments[(size_t) r];
        const juce::String hex = juce::String::toHexString (r + 1).toUpperCase().paddedLeft ('0', 2)
                               + (proc.player.instrumentIsOn (r) || (! in.hasData() && ! in.isPlugin()) ? " " : " OFF ")   // switched off
                               + (proc.instrumentSoloed (r) ? "SOLO " : "");   // (item 41: soloed - every other one is dimmed)
        if (in.isPlugin())   // a plug-in / MIDI-out instrument: a note mark, and "!" when it isn't loaded
            return hex + juce::String::charToString ((juce::juce_wchar) 6) + (proc.pluginLoadedInstrument (r) ? "" : "!")
                 + (in.name.empty() ? juce::String (in.pluginName) : juce::String (in.name));
        return hex + (in.name.empty() ? (in.hasData() ? juce::String ("(NO NAME)") : juce::String ("-")) : juce::String (in.name));
    };
    list.isRowDim = [this] (int r)
    {
        const auto& in = proc.song.instruments[(size_t) r];
        return (! in.hasData() && ! in.isPlugin()) || ! proc.player.instrumentIsOn (r) || proc.player.soloedOut (r);   // (item 41: soloed out)
    };
    // (items 22 + 54, POLAR proof) the row's status: its tracks, then its lamp (rowStatusW is 0 - no zone - until setActivity turns it on)
    list.paintRowStatus = [this] (juce::Graphics& g, int r, juce::Rectangle<float> z)
    {
        if (! actOn || r < 0 || r >= kMaxInstruments) return;
        const auto& t = modern::live();
        const uint32_t inSong = actUsage.song[(size_t) r], inBlock = actUsage.block[(size_t) r];
        const bool sounding = ((actSounding >> r) & 1) != 0, triggered = ((actTriggered >> r) & 1) != 0;
        // the lamp: filled (the accent, glowing) while it sounds; a ring in the hot colour round it when a note starts
        const float d = std::min (z.getHeight() * 0.40f, t.s (12));
        const juce::Point<float> c { z.getRight() - d * 0.5f - t.s (5), z.getCentreY() };
        const auto lamp = juce::Rectangle<float> (d, d).withCentre (c);
        if (sounding)
        {
            juce::Path lp; lp.addEllipse (lamp);
            modern::paint::glowFill (g, lp, t.accent, t.s (4), 0.7f);
            g.setColour (t.accent); g.fillEllipse (lamp);
        }
        else
        {
            g.setColour (t.muted.withAlpha (inSong != 0 ? 0.70f : 0.30f));
            g.drawEllipse (lamp.reduced (t.s (0.75f)), std::max (1.0f, t.s (1.5f)));
        }
        if (triggered)
        {
            g.setColour (t.hot);
            g.drawEllipse (lamp.expanded (t.s (3.5f)), std::max (1.5f, t.s (2.0f)));
        }
        // the tracks that play it, right-aligned before the lamp: bright in this block, dim elsewhere in the song; "-" if none
        const float px = list.pxText();
        const float right = lamp.getX() - t.s (9), room = right - z.getX();
        if (room < px * 4) return;
        const float ty = std::round (z.getY() + (z.getHeight() - 7 * px) * 0.5f);
        if (inSong == 0) { PixelFont::draw (g, "-", right - PixelFont::textWidth ("-", px), ty, px, t.muted.withAlpha (0.6f)); return; }
        std::vector<int> tr;
        for (int k = 0; k < kMaxTracks; ++k) if ((inSong >> k) & 1u) tr.push_back (k);
        const float gap = PixelFont::textWidth (" ", px);
        auto widthOf = [&] (int n, bool more)
        {
            float w = 0;
            for (int k = 0; k < n; ++k) w += PixelFont::textWidth (juce::String (tr[(size_t) k] + 1), px) + (k > 0 ? gap : 0.0f);
            if (more) w += gap + PixelFont::textWidth ("+" + juce::String ((int) tr.size() - n), px);
            return w;
        };
        int shown = (int) tr.size();
        while (shown > 0 && widthOf (shown, shown < (int) tr.size()) > room) --shown;
        float x = right - widthOf (shown, shown < (int) tr.size());
        for (int k = 0; k < shown; ++k)
        {
            const auto n = juce::String (tr[(size_t) k] + 1);
            const bool here = ((inBlock >> tr[(size_t) k]) & 1u) != 0;
            PixelFont::draw (g, n, x, ty, px, here ? t.text : t.muted);
            x += PixelFont::textWidth (n, px) + gap;
        }
        if (shown < (int) tr.size()) PixelFont::draw (g, "+" + juce::String ((int) tr.size() - shown), x, ty, px, t.muted);
    };
    // (PW.7) the approved row: number, name, what it is, and a bar lit while it sounds - with (items 22 + 54) the tracks that play it before that
    list.paintPolarRow = [this] (juce::Graphics& g, int row, juce::Rectangle<float> r)
    {
        namespace P = modern::polar;
        const auto& T = modern::live();
        const auto& in = proc.song.instruments[(size_t) row];
        const bool on = row == list.selected, dimmed = list.isRowDim (row), empty = ! in.hasData() && ! in.isPlugin();
        const auto f13 = T.label (P::css (13)), f12 = T.label (P::css (12)), f11 = T.label (P::css (11));
        auto text = [&] (const juce::String& s2, juce::Rectangle<float> a, const juce::Font& f, juce::Colour c, juce::Justification j = juce::Justification::centredLeft) { modern::paint::text (g, s2, a, f, c, j); };
        auto a = r.reduced (T.s (6), 0);
        text (juce::String::toHexString (row + 1).toUpperCase().paddedLeft ('0', 2), a.removeFromLeft (T.s (30)), f13, P::col::of (0x85c8e5).withMultipliedAlpha (empty ? 0.55f : 1.0f));
        // the activity bar
        const auto bar = a.removeFromRight (T.s (25)).withSizeKeepingCentre (T.s (25), T.s (6)); a.removeFromRight (T.s (6));
        const bool sounding = actOn && ((actSounding >> row) & 1) != 0, triggered = actOn && ((actTriggered >> row) & 1) != 0;
        g.setColour (P::col::of (0x2a3a45)); g.fillRect (bar);
        if (sounding) { g.setColour (P::col::of (0x50cdf0)); g.fillRect (triggered ? bar : bar.withWidth (bar.getWidth() * 0.72f)); }
        if (empty) return;
        const juce::String kind = polarKind (in);
        const float kw = std::min (T.s (62), juce::GlyphArrangement::getStringWidth (f12, kind) + T.s (4));
        text (kind, a.removeFromRight (std::max (T.s (49), kw)), f12, P::col::of (0xa0afbd)); a.removeFromRight (T.s (4));
        // the tracks that play it: bright in this block, dim elsewhere in the song
        if (actOn && actUsage.song[(size_t) row] != 0)
        {
            std::vector<int> tr; for (int k = 0; k < kMaxTracks; ++k) if ((actUsage.song[(size_t) row] >> k) & 1u) tr.push_back (k);
            const float nameNeeds = juce::GlyphArrangement::getStringWidth (T.label (P::css (14)), juce::String (in.name).toUpperCase()) + T.s (6), room = std::min (T.s (56), a.getWidth() - nameNeeds);
            int shown = 0; float w = 0;
            while (shown < (int) tr.size()) { const float q = juce::GlyphArrangement::getStringWidth (f11, juce::String (tr[(size_t) shown] + 1)) + T.s (5); if (w + q > room) break; w += q; ++shown; }
            auto z = a.removeFromRight (w);
            for (int k = 0; k < shown; ++k) { const auto n2 = juce::String (tr[(size_t) k] + 1); const float q = juce::GlyphArrangement::getStringWidth (f11, n2) + T.s (5); text (n2, z.removeFromLeft (q), f11, ((actUsage.block[(size_t) row] >> tr[(size_t) k]) & 1u) != 0 ? P::col::of (0x8bdcf0) : P::col::of (0x6d7f8f)); }
        }
        juce::String mark;
        if (! proc.player.instrumentIsOn (row)) mark = "OFF"; else if (proc.instrumentSoloed (row)) mark = "SOLO"; else if (in.isPlugin() && ! proc.pluginLoadedInstrument (row)) mark = "!";
        if (mark.isNotEmpty()) { const float w = juce::GlyphArrangement::getStringWidth (f11, mark) + T.s (5); text (mark, a.removeFromLeft (w), f11, mark == "SOLO" ? P::col::of (0x69d6dd) : P::col::of (0xe7a071)); }
        const auto nm = (in.name.empty() ? (in.isPlugin() ? juce::String (in.pluginName) : juce::String ("(NO NAME)")) : juce::String (in.name)).toUpperCase();
        g.setFont (T.label (P::css (14))); g.setColour (dimmed ? P::col::of (0x7f8d9a) : on ? P::col::of (0xe0f7ff) : P::col::of (0xdce8f3)); g.drawText (nm, a, juce::Justification::centredLeft, true);
    };
    list.getRowTooltip = [this] (int r) { return activityTooltip (r); };
    list.onClick = [this, &st] (int r, const juce::MouseEvent& e)
    {
        st.instrument = r;
        proc.jamInstrument = r;
        // (Production Workflow item 38: the list keeps the keyboard - the window's click listener makes it the INSTRUMENTS section;
        // before, PB-002 sent it back to the page, so the arrows moved the pattern's cursor)
        grabKeyboardFocus();
        if (e.mods.isPopupMenu()) { changed(); showInstrumentMenu (r); return; }
        if (e.mods.isAltDown()) proc.withLock ([&] { proc.player.jamNoteOn (37, r); });
        changed();
    };
    // (v0.79) a double-click opens it - its EDIT page (an empty one: LOAD's kinds); RENAME is the right-click's, or Cmd+R
    // (PG-006, Beta 3) ... and a double-click on its NAME edits the name there. On its number, or its picture at the right,
    // it opens the instrument as before.
    list.onDoubleClickAt = [this] (int r, float x)
    {
        const auto& in = proc.song.instruments[(size_t) proc.editorState.instrument];
        if (! in.hasData() && ! in.isPlugin()) { loadBtn.onClick(); return; }
        const auto zone = nameZone (r);
        if (x >= (float) zone.getX() - list.rowOrigin (r).x && x < (float) zone.getRight() - list.rowOrigin (r).x) renameInstrument (r);
        else editBtn.onClick();
    };
    addAndMakeVisible (list);

    // (PG-010) LOAD opens the sample browser (its tabs go on to synths, plug-ins, MIDI and CV out). The WHAT KIND? list it
    // used to open is on the instrument's right-click and in MORE.
    loadBtn.onClick = [this] { if (openSource) openSource (0); else if (openBrowser) openBrowser(); else if (openLoadMenu) openLoadMenu(); else loadSample(); };
    editBtn.onClick = [this] { if (openSampleEditor) openSampleEditor(); };
    paramsBtn.onClick = [this] { if (openParams) openParams(); };
    fxBtn.onClick = [this] { if (openEqFx) openEqFx(); };
    eqOnlyBtn.onClick = [this] { if (openEq) openEq(); else if (openEqFx) openEqFx(); };
    fxOnlyBtn.onClick = [this] { if (openFx) openFx(); else if (openEqFx) openEqFx(); };
    eqOnlyBtn.setClickingTogglesState (false); fxOnlyBtn.setClickingTogglesState (false);
    eqOnlyBtn.setTooltip ("THE INSTRUMENT'S EQ, FULL WIDTH");
    fxOnlyBtn.setTooltip ("THE INSTRUMENT'S THREE EFFECT SLOTS, THEIR EDITORS AND ITS MACROS");
    addChildComponent (eqOnlyBtn);
    addChildComponent (fxOnlyBtn);
    clearBtn.onClick = [this] { clearInstrument(); };
    setWantsKeyboardFocus (true);
    setupRest();
}

// what an instrument is, in a word: SAMPLE, its built-in synth, AU / VST3, MIDI, CV
juce::String InstrumentPanel::polarKind (const Instrument& in)
{
    if (in.isMidiOut()) return "MIDI";
    if (in.isCvOut()) return "CV";
    if (! in.isPlugin()) return "SAMPLE";
    if (in.pluginKey == "SYN:ACID") return "BL-3";
    if (in.isBuiltin()) return juce::String (in.pluginKey).fromFirstOccurrenceOf (":", false, false).toUpperCase();
    const juce::String k (in.pluginKey);
    return k.startsWithIgnoreCase ("AudioUnit") ? "AU" : k.startsWithIgnoreCase ("VST3") ? "VST3" : "PLUG-IN";
}

void InstrumentPanel::setActivity (bool on, const prv::InstrumentUsage& u, uint64_t sounding, uint64_t triggered)
{
    const float w = on ? modern::live().s (modern::live().polar() ? 1.0f : 132.0f) : 0.0f;
    if (on == actOn && w == list.rowStatusW && sounding == actSounding && triggered == actTriggered && u.song == actUsage.song && u.block == actUsage.block) return;
    const bool resize = w != list.rowStatusW;
    actOn = on; actUsage = u; actSounding = sounding; actTriggered = triggered;
    list.rowStatusW = w;
    if (resize && nameEdit != nullptr) nameEdit->setBounds (nameZone (proc.editorState.instrument));   // (a name being typed keeps clear of it)
    list.repaint();
}

juce::String InstrumentPanel::activityTooltip (int r) const
{
    if (! actOn || r < 0 || r >= kMaxInstruments) return {};
    const auto& in = proc.song.instruments[(size_t) r];
    const juce::String hex = juce::String::toHexString (r + 1).toUpperCase().paddedLeft ('0', 2);
    const juce::String nm = in.name.empty() ? (in.isPlugin() ? juce::String (in.pluginName) : juce::String()) : juce::String (in.name);
    auto tracks = [] (uint32_t m)
    {
        juce::StringArray a;
        for (int k = 0; k < kMaxTracks; ++k) if ((m >> k) & 1u) a.add (juce::String (k + 1));
        return (a.size() == 1 ? "TRACK " : "TRACKS ") + a.joinIntoString (", ");
    };
    const uint32_t s = actUsage.song[(size_t) r], b = actUsage.block[(size_t) r];
    juce::String out = hex + (nm.isNotEmpty() ? " " + nm.toUpperCase() : juce::String()) + ": ";
    out << (s == 0 ? juce::String ("NOT PLAYED IN THE SONG")
                   : "PLAYED ON " + tracks (s) + " IN THE SONG - " + (b != 0 ? tracks (b) + " IN THIS BLOCK (THE BRIGHT NUMBERS)" : juce::String ("NOT IN THIS BLOCK")));
    out << ". THE LAMP IS LIT WHILE IT SOUNDS, AS YOU HEAR IT; A RING FLASHES WHEN A NOTE OF IT STARTS (A MUTED TRACK'S OR A SILENT NOTE TOO)";
    return out;
}

void InstrumentPanel::askClearInstrument()
{
    const int idx = proc.editorState.instrument;
    const auto& in = proc.song.instruments[(size_t) idx];
    const juce::String what = "INSTRUMENT " + juce::String::toHexString (idx + 1).toUpperCase().paddedLeft ('0', 2) + (in.name.empty() ? juce::String() : " " + juce::String (in.name).toUpperCase());
    if (! instrumentHoldsSomething (in) && ! proc.song.mixer.instrumentChain (idx)) { status (what + " IS EMPTY - NOTHING TO CLEAR"); return; }
    int notes = 0;
    for (const auto& b : proc.song.blocks) for (const auto& row : b.rows) for (const auto& c : row) notes += c.instr == idx + 1;
    juce::Component::SafePointer<InstrumentPanel> safe (this);
    std::vector<MenuItem> items;
    items.push_back ({ "CLEAR " + what + ": ITS SOUND, SETTINGS AND EFFECTS (UNDO BRINGS IT BACK)", [safe] { if (safe != nullptr) safe->clearInstrument(); } });
    items.push_back ({ "CANCEL (NOTHING CLEARED)", [safe, what] { if (safe != nullptr) safe->status (what + ": NOT CLEARED"); } });
    showMenu ("CLEAR " + what + "? " + (notes == 0 ? juce::String ("NO NOTE IN THE SONG PLAYS IT.") : juce::String (notes) + (notes == 1 ? " NOTE" : " NOTES") + " IN THE SONG PLAY IT - THEY STAY, SILENT."),
              std::move (items));
}

void InstrumentPanel::clearInstrument (const juce::String& what)
{
    {
        Instrument empty;
        const int idx = proc.editorState.instrument;
        proc.history.instrument (idx, what);
        proc.withLock ([&]
        {
            std::swap (proc.song.instruments[(size_t) idx], empty);
            for (auto& sl : proc.song.mixer.inst[idx]) sl = FxSlot {};   // (and its own inserts)
            proc.player.jamAllOff();
        });
        proc.updateMixerEffects();
        changed();
        status ("INSTRUMENT " + juce::String::toHexString (idx + 1).toUpperCase().paddedLeft ('0', 2) + " CLEARED (UNDO BRINGS IT BACK)");
    }
}

bool InstrumentPanel::keyPressed (const juce::KeyPress& k)
{
    const int code = k.getKeyCode();
    // (v0.79) Cmd+R: RENAME the instrument
    if (k.getModifiers().isCommandDown() && ! k.getModifiers().isShiftDown() && juce::CharacterFunctions::toLowerCase ((juce::juce_wchar) code) == 'r')
    {
        nameBtn.onClick();
        return true;
    }
    if (k.getModifiers().isCommandDown() && ! k.getModifiers().isShiftDown() && ! k.getModifiers().isAltDown())
    {
        // (PW.12) the instrument's own clipboard, the right-click's COPY and PASTE: never the pattern's or the sequence's
        const auto c = juce::CharacterFunctions::toLowerCase ((juce::juce_wchar) code);
        if (c == 'c') { copyInstrument (proc.editorState.instrument); return true; }
        if (c == 'x') { cutInstrument (proc.editorState.instrument); return true; }
        if (c == 'v') { pasteInstrument (proc.editorState.instrument); return true; }
    }
    if (k.getModifiers().isCommandDown() || k.getModifiers().isCtrlDown() || k.getModifiers().isAltDown()) return false;
    auto& st = proc.editorState;
    if (code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey)
    {
        // (PW.4 C11, the owner's failed test 36: "Delete does not work on the INSTRUMENT page") Delete in this list is the list's:
        // it asks before clearing the instrument (CLEAR or CANCEL - the safeguard), and never reaches the pattern behind it.
        // (PB-002's earlier rule sent it to the page; before that it cleared the instrument at once - both superseded)
        askClearInstrument();
        return true;
    }
    if (code == juce::KeyPress::upKey || code == juce::KeyPress::downKey || code == juce::KeyPress::pageUpKey || code == juce::KeyPress::pageDownKey
        || code == juce::KeyPress::homeKey || code == juce::KeyPress::endKey)
    {
        // (Production Workflow item 38) the list's own navigation: Up / Down one, Page Up / Down a list's height, Home / End
        const int page = std::max (1, list.shownRows() - 1);
        int to = st.instrument;
        if (code == juce::KeyPress::upKey) --to; else if (code == juce::KeyPress::downKey) ++to;
        else if (code == juce::KeyPress::pageUpKey) to -= page; else if (code == juce::KeyPress::pageDownKey) to += page;
        else if (code == juce::KeyPress::homeKey) to = 0; else to = kMaxInstruments - 1;
        st.instrument = juce::jlimit (0, kMaxInstruments - 1, to);
        proc.jamInstrument = st.instrument;
        changed();
        return true;
    }
    if (code == juce::KeyPress::leftKey || code == juce::KeyPress::rightKey || code == juce::KeyPress::tabKey) return true;   // (navigation the list has no use for: never the pattern's)
    if (code == juce::KeyPress::returnKey || code == juce::KeyPress::escapeKey) { if (toPage) toPage(); return true; }   // (the page has the keyboard again)
    if (code == juce::KeyPress::spaceKey) return false;   // (play / stop: the window's, as from any section)
    if (playKey (k)) return true;
    return false;   // (everything else: the window's keys)
}

// (PW.12) the musical keys play the instrument picked, as they do on its own pages: heard, given to CAPTURE, and never written into the
// pattern. (They were handed to the pattern, which since item 38 takes no key while a side list has the keyboard: silence)
bool InstrumentPanel::playKey (const juce::KeyPress& k)
{
    if (k.getModifiers().isCommandDown() || k.getModifiers().isCtrlDown() || k.getModifiers().isAltDown()) return false;
    auto& st = proc.editorState; const int code = k.getKeyCode();
    const auto ch = juce::CharacterFunctions::toLowerCase (k.getTextCharacter());
    if (ch == '[' || ch == ']') { st.octave = juce::jlimit (0, 6, st.octave + (ch == ']' ? 1 : -1)); changed(); status ("OCTAVE " + juce::String (st.octave) + " ([ DOWN, ] UP)"); return true; }
    if (const int note = noteOfKey (k, st.octave); note > 0)
    {
        if (heldKeys.count (code) == 0)
        {
            heldKeys[code] = note; proc.jamInstrument = st.instrument;
            proc.withLock ([&] { proc.player.jamNoteOn (note, st.instrument); });
            proc.keyNoteInput (note, true);
        }
        return true;
    }
    return false;
}

// the same two rows of keys as the pattern's (Z = C, Q = C an octave up)
int InstrumentPanel::noteOfKey (const juce::KeyPress& k, int octave)
{
    static const juce::String lower ("zsxdcvgbhnjm,l.;/"), upper ("q2w3er5t6y7ui9o0p");
    const auto ch = juce::CharacterFunctions::toLowerCase (k.getTextCharacter());
    if (ch == 0) return -1;
    if (const int i = lower.indexOfChar (ch); i >= 0) return juce::jlimit (1, (int) kNoteMax, octave * 12 + i + 1);
    if (const int i = upper.indexOfChar (ch); i >= 0) return juce::jlimit (1, (int) kNoteMax, (octave + 1) * 12 + i + 1);
    return -1;
}

void InstrumentPanel::letGoOfKeys (bool all)
{
    for (auto it = heldKeys.begin(); it != heldKeys.end();)
    {
        if (! all && juce::KeyPress::isKeyCurrentlyDown (it->first)) { ++it; continue; }
        const int n = it->second;
        proc.withLock ([&] { proc.player.jamNoteOff (n); });
        proc.keyNoteInput (n, false);
        it = heldKeys.erase (it);
    }
}
bool InstrumentPanel::keyStateChanged (bool) { letGoOfKeys (false); return false; }
void InstrumentPanel::focusLost (FocusChangeType) { letGoOfKeys (true); }   // (nothing left sounding when another part of the window, or another app, has the keyboard)

void InstrumentPanel::setupRest()
{
    nameBtn.onClick = [this] { renameInstrument (proc.editorState.instrument); };   // (NAME..., Cmd+R, the right-click: in place too)

    // (PW.4 C05) OUT, as EDIT / PARAMS' OUT sets it: the same value, the same undo step ("INSTRUMENT OUT"), 0.1 dB steps; VOL untouched
    vol.format = [] (int v) { return v <= -600 ? juce::String ("-INF") : (v > 0 ? "+" : "") + juce::String (v / 10.0, 1); };
    vol.parse = [] (const juce::String& t) { return t.containsIgnoreCase ("INF") ? -600 : juce::jlimit (-600, 120, juce::roundToInt (t.getDoubleValue() * 10.0)); };
    vol.typeHint = "OUT in dB, after the instrument's EQ and effects (-60 = -INF to +12)";
    vol.wheelStep = 5;   // (0.5 dB a notch)
    vol.valueChars = 5;
    vol.onChange   = [this] (int v)
    {
        const float db = v <= -600 ? Instrument::kOutMinDb : (std::abs (v) < 1 ? 0.0f : (float) v / 10.0f);
        editInstrument ("INSTRUMENT OUT", [db] (Instrument& in) { in.outDb = db; });
        status ("OUT " + vol.format (v) + (v <= -600 ? "" : " DB") + ": THE LEVEL LEAVING THE INSTRUMENT, AFTER ITS EQ AND EFFECTS (VOL, THE DRIVE INTO THEM, IS ON PARAMS)");
    };
    vol.onRightClick = [this]   // (MOD-V4 B, M-11) OUT as a modulation destination: MAP MODULATION - the instrument's bank
    {
        const int i = proc.editorState.instrument;
        if (i < 0 || i >= kMixInstruments) return;
        showMenu ("OUT", bankMenuItems (proc, kModInstStripBase + i, 1, bankName (proc.song, i) + ": OUT", [this] (const juce::String& m) { status (m); }));
    };
    setTip (&vol, "OUT\nThe instrument's output level, after its EQ and effects - the same OUT as on its EDIT / PARAMS page (dB, 0.0 = as it is). "
                  "For balancing instruments while you produce. VOL, the level going into its effects (gain staging, drive), is on PARAMS and doesn't change here. "
                  "Drag or wheel it (Shift: fine), double-click to type");
    fine.onChange  = [this] (int v) { editInstrument ("FINETUNE", [v] (Instrument& in) { in.finetune = v; }); };
    trans.onChange = [this] (int v) { editInstrument ("TRANSPOSE", [v] (Instrument& in) { in.transpose = v; }); };
    loopBtn.onClick = [this]
    {
        const bool on = loopBtn.getToggleState();
        editInstrument ("LOOP", [on] (Instrument& in)
        {
            if (on && in.hasData()) { in.loopStart = 0; in.loopLength = (int) in.data.size(); }
            else { in.loopStart = 0; in.loopLength = 0; }
        });
    };
    loopStart.onChange = [this] (int v) { editInstrument ("LOOP START", [v] (Instrument& in) {
        if (! in.isLooped()) return;
        const int end = in.loopStart + in.loopLength;
        in.loopStart = juce::jlimit (0, end - 4, v); in.loopLength = end - in.loopStart; }); };
    loopLen.onChange = [this] (int v) { editInstrument ("LOOP LENGTH", [v] (Instrument& in) {
        if (! in.isLooped()) return;
        in.loopLength = juce::jlimit (4, (int) in.data.size() - in.loopStart, v); }); };
    loopStart.labelChars = loopLen.labelChars = 5;
    loopStart.valueChars = loopLen.valueChars = 6;
    vol.labelChars = fine.labelChars = trans.labelChars = 4;
    wave.changed = [this] { changed(); };
    wave.openEditor = [this] { if (openSampleEditor) openSampleEditor(); };

    for (auto* comp : std::initializer_list<juce::Component*> { &loadBtn, &editBtn, &fxBtn, &paramsBtn, &loopBtn, &vol, &fine, &trans, &loopStart, &loopLen, &wave })
        addAndMakeVisible (comp);
    // (Production Workflow item 41) SOLO: this instrument alone, wherever it plays (CMD / CTRL: add or remove it); its key beside LOOP (POLAR)
    soloBtn.setClickingTogglesState (false);
    soloBtn.onClick = [this]
    {
        const auto m = juce::ModifierKeys::currentModifiers;
        soloInstrument (proc.editorState.instrument, m.isCommandDown() || m.isCtrlDown());
    };
    soloBtn.setTooltip ("SOLO\nClick: this instrument alone, wherever it plays - every track, the keys, its groups, sends and effects "
                        "(again: no solo). CMD / CTRL-click: add it to (or take it from) the soloed ones.\n"
                        "Not saved with the song. A track's own MUTE still wins");
    addChildComponent (soloBtn);
}

void InstrumentPanel::soloInstrument (int r, bool additive)
{
    if (r < 0 || r >= kMaxInstruments) return;
    proc.toggleInstrumentSolo (r, additive);
    const uint64_t m = proc.player.instSolo.load();
    juce::StringArray on;
    for (int i = 0; i < kMaxInstruments; ++i) if (((m >> i) & 1) != 0) on.add (juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2));
    status (on.isEmpty() ? juce::String ("SOLO OFF - EVERY INSTRUMENT HEARD")
                         : "SOLO " + on.joinIntoString (" + ") + " - ONLY " + (on.size() == 1 ? "IT" : "THEM")
                           + ", WHEREVER " + (on.size() == 1 ? "IT PLAYS" : "THEY PLAY") + " (THE OTHER INSTRUMENTS DIMMED)");
    changed();
}

template <typename Fn> void InstrumentPanel::editInstrument (const juce::String& what, Fn&& fn)
{
    proc.history.instrument (proc.editorState.instrument, what, true);
    proc.withLock ([&] { fn (proc.song.instruments[(size_t) proc.editorState.instrument]); });
    changed();
}

void InstrumentPanel::loadSample()
{
    auto& st = proc.editorState;
    juce::File start = st.lastFolder.isNotEmpty() ? juce::File (st.lastFolder) : juce::File::getSpecialLocation (juce::File::userMusicDirectory);
    chooser = std::make_unique<juce::FileChooser> ("Load a sample into instrument " + juce::String (st.instrument + 1), start,
                                                   "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg;*.8svx;*.iff;*.svx");
    juce::Component::SafePointer<InstrumentPanel> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe] (const juce::FileChooser& fc)
    {
        if (safe == nullptr) return;
        const auto file = fc.getResult();
        if (! file.existsAsFile()) return;
        auto& self = *safe;
        self.proc.editorState.lastFolder = file.getParentDirectory().getFullPathName();
        auto made = std::make_shared<Instrument>();
        juce::String err;
        if (! importSample (file, *made, err)) { self.status ("ERROR: " + err); return; }   // (a failed load: the instrument untouched)
        const int idx = self.proc.editorState.instrument;
        const auto hex = juce::String::toHexString (idx + 1).toUpperCase().paddedLeft ('0', 2);
        const auto name = file.getFileName().toUpperCase();
        // (PW.4 C06) into an instrument that has a sound: KEEP SETTINGS & LOAD / CLEAR SETTINGS & LOAD / CANCEL; an empty one as always
        prv::ui::askLoadInto (self.proc.song.instruments[(size_t) idx], idx, "THE SAMPLE " + name,
            [safe, made, idx, file] { if (safe == nullptr) return; juce::String said; safe->proc.replaceKeepingSettings (idx, *made, said); safe->proc.noteSampleSource (idx, file); safe->status (said); safe->changed(); },
            [safe, made, idx, file, hex, name] { if (safe == nullptr) return; safe->proc.loadClearingSettings (idx, *made, "LOAD SAMPLE (SETTINGS CLEARED)"); safe->proc.noteSampleSource (idx, file);
                                                 safe->status ("LOADED " + name + " INTO " + hex + " - A NEW INSTRUMENT, ITS SETTINGS AND EFFECTS CLEARED (UNDO BRINGS THEM BACK)"); safe->changed(); },
            [safe, hex] { if (safe != nullptr) safe->status ("NOTHING LOADED - INSTRUMENT " + hex + " AS IT WAS"); },
            [safe, made, idx, file, hex, name]
            {
                if (safe == nullptr) return;
                auto& self2 = *safe;
                self2.proc.history.instrument (idx, "LOAD SAMPLE");
                // (Production Workflow item 17, PB-011: a sample replaced keeps the instrument's settings; the message is made outside the lock)
                const std::string gone = prv::sampleLoadClears (self2.proc.song.instruments[(size_t) idx]);
                self2.proc.withLock ([&] { self2.proc.player.jamAllOff(); prv::loadSampleInto (self2.proc.song.instruments[(size_t) idx], *made); });
                self2.proc.noteSampleSource (idx, file);   // (item 30)
                self2.status ("LOADED " + name + " INTO " + hex + (gone.empty() ? juce::String() : " - SETTINGS KEPT; THE OLD SAMPLE'S " + juce::String (gone) + " CLEARED (UNDO BRINGS THEM BACK)"));
                self2.changed();
            });
    });
}

void InstrumentPanel::refresh()
{
    auto& st = proc.editorState;
    st.instrument = juce::jlimit (0, kMaxInstruments - 1, st.instrument);
    // (only when the instrument changes: refreshing while the song plays mustn't pull the list back)
    if (list.selected != st.instrument || shownInstrument != st.instrument) list.ensureVisible (st.instrument);
    shownInstrument = st.instrument;
    list.selected = st.instrument;
    if (modern::appliesTo (*this) && modern::live().polar() && ! polarDetail.isEmpty())   // (PW.7: a sample's waveform comes and goes with the instrument; the line under the list says which)
    {
        const bool sample = ! proc.song.instruments[(size_t) st.instrument].isPlugin();
        if (wave.isVisible() && ! sample) resized(); else if (sample != polarSample) resized();
        polarSample = sample;
        repaint (polarDetail.getSmallestIntegerContainer());
    }
    const auto& in = proc.song.instruments[(size_t) st.instrument];
    vol.setValue (in.outDb <= Instrument::kOutMinDb ? -600 : juce::roundToInt (in.outDb * 10.0f));   // (PW.4 C05: OUT)
    fine.setValue (in.finetune);
    trans.setValue (in.transpose);
    loopBtn.setToggleState (in.isLooped(), juce::dontSendNotification);
    if (soloBtn.getToggleState() != proc.instrumentSoloed (st.instrument)) soloBtn.setToggleState (proc.instrumentSoloed (st.instrument), juce::dontSendNotification);
    const int len = std::max (4, (int) in.data.size());
    loopStart.setRange (0, len);
    loopLen.setRange (0, len);
    loopStart.setValue (in.isLooped() ? in.loopStart : 0);
    loopLen.setValue (in.isLooped() ? in.loopLength : 0);
    loopStart.setEnabled (in.isLooped());
    loopLen.setEnabled (in.isLooped());
    list.repaint();
    wave.repaint();
}

void InstrumentPanel::paint (juce::Graphics& g)
{
    if (modern::appliesTo (*this) && modern::live().polar())
    {
        namespace P = modern::polar;
        const auto& t = modern::live();
        paintPolarPanel (g, *this, "INSTRUMENTS", 28, (float) loadBtn.getX());
        auto r = polarDetail;
        g.setColour (P::col::of (0x161e28)); g.fillRect (r);
        r = r.reduced (t.s (3), 0);
        const auto& in = proc.song.instruments[(size_t) proc.editorState.instrument];
        const juce::String out = "OUT " + (in.outDb <= Instrument::kOutMinDb ? juce::String ("-INF") : juce::String (in.outDb, 1)) + " DB";
        modern::paint::text (g, out, r, t.label (P::css (12)), P::col::of (0x4bd0f2), juce::Justification::centredRight);
        modern::paint::textFit (g, juce::String::toHexString (proc.editorState.instrument + 1).toUpperCase().paddedLeft ('0', 2) + juce::String::fromUTF8 (" \xc2\xb7 ") + (in.name.empty() ? juce::String (in.isPlugin() ? in.pluginName : std::string ("-")) : juce::String (in.name)).toUpperCase(),
                                r.withTrimmedRight (t.s (80)), t, false, P::col::of (0xb6c8d4), juce::Justification::centredLeft, t.s (P::css (11)));
        return;
    }
    if (modern::appliesTo (*this)) { modern::paint::plate (g, getLocalBounds().toFloat().reduced (modern::live().s (2)), modern::live(), "Instruments"); return; }
    Theme::panelBox (g, getLocalBounds().toFloat(), "INSTRUMENTS");
}

void InstrumentPanel::resized()
{
    moreBtn.setVisible (false);
    if (modern::appliesTo (*this) && modern::live().polar())
    {
        const auto& t = modern::live();
        auto S = [&] (float v) { return t.s (v); };
        auto c = polarPanel (*this, 28);
        loadBtn.getProperties().remove ("prvTextH");
        {
            const float w = juce::GlyphArrangement::getStringWidth (t.label (modern::polar::css (11)), "LOAD") + S (12);
            const float x = S (9) + juce::GlyphArrangement::getStringWidth (t.label (modern::polar::css (16)).withExtraKerningFactor (0.045f), "INSTRUMENTS") + S (8);
            loadBtn.setBounds (juce::Rectangle<float> (x, S (7.5f), w, S (22)).toNearestInt());
        }
        const auto& in = proc.song.instruments[(size_t) proc.editorState.instrument];
        // (the waveform: a sample's, where the list keeps four rows)
        const bool showWave = ! in.isPlugin() && c.getHeight() - S (29 + 29 + 27 + 15 + 41) >= S (34) * 4;
        wave.setVisible (showWave);
        if (showWave) { wave.setBounds (c.removeFromBottom (S (36)).toNearestInt()); c.removeFromBottom (S (5)); }
        auto r2 = c.removeFromBottom (S (29)); c.removeFromBottom (S (5));
        auto r1 = c.removeFromBottom (S (29)); c.removeFromBottom (S (5));
        polarDetail = c.removeFromBottom (S (27)); c.removeFromBottom (S (5));
        loopStart.setVisible (false); loopLen.setVisible (false); fxBtn.setVisible (false);
        if (moreBtn.getParentComponent() == nullptr) addChildComponent (moreBtn);
        moreBtn.getProperties().set ("prvModern", true); moreBtn.setButtonText (juce::String::fromUTF8 ("MORE \xe2\x96\xbe"));
        moreBtn.onClick = [this] { popupOf (moreBtn, moreItems()); };
        loopBtn.getProperties().set ("prvKind", (int) modern::KeyKind::Secondary);
        soloBtn.getProperties().set ("prvKind", (int) modern::KeyKind::Secondary);
        editBtn.getProperties().set ("prvKind", (int) modern::KeyKind::Normal);   // (the sample editor, not record)
        shareRow (r1, { &editBtn, &paramsBtn, &eqOnlyBtn, &fxOnlyBtn, &loopBtn, &soloBtn, &moreBtn });
        soloBtn.setSize (loopBtn.getWidth(), soloBtn.getHeight());   // (item 41: SOLO the same size as LOOP, also where a system's type makes the words a pixel apart)
        const float third = (r2.getWidth() - S (6)) / 3.0f;
        for (auto [nb, lw] : { std::pair<NumberBox*, float> { &vol, 18 }, { &fine, 21 }, { &trans, 23 } }) { nb->modernLabelW = S (lw); nb->setBounds (r2.removeFromLeft (third).toNearestInt()); nb->resized(); r2.removeFromLeft (S (3)); }
        list.modernRowH = S (34); list.modernTextPx = S (1.8f);
        list.rowPictureW = 0;
        list.setBounds (c.toNearestInt());
        return;
    }
    if (modern::appliesTo (*this))
    {
        const auto& t = modern::live();
        auto S = [&] (float v) { return t.s (v); };
        auto c = modernContent (*this, t.polar());
        // bottom up: the waveform (folded away when the list would drop under two rows), the value boxes, the keys
        const bool showWave = c.getHeight() - S (36 + 6 + 32 + 6 + 32 + 8) >= S (28) * 2 + 2;   // (rows close up to 28 first, as approved)
        wave.setVisible (showWave);
        if (showWave) { wave.setBounds (c.removeFromBottom (S (36)).toNearestInt()); c.removeFromBottom (S (6)); }
        auto r2 = c.removeFromBottom (S (32)); c.removeFromBottom (S (6));
        auto r1 = c.removeFromBottom (S (32)); c.removeFromBottom (S (8));
        loopStart.setVisible (false); loopLen.setVisible (false);
        // (Test Build 4, PG-022) POLAR: EQ and FX in EQ/FX's place - LOAD | EDIT | PARAMS | EQ | FX | LOOP | MORE; MUTATOR keeps EQ/FX
        const bool split = t.polar();
        fxBtn.setVisible (! split); eqOnlyBtn.setVisible (split); fxOnlyBtn.setVisible (split); soloBtn.setVisible (split);   // (item 41: MORE elsewhere)
        if (split)
        {
            // (item 41) SOLO beside LOOP, as the owner placed it: LOAD | EDIT | PARAMS | EQ | FX | LOOP | SOLO | MORE
            const std::pair<PixButton*, float> keys1[] = { { &loadBtn, 66 }, { &editBtn, 60 }, { &paramsBtn, 82 }, { &eqOnlyBtn, 48 }, { &fxOnlyBtn, 48 }, { &loopBtn, 66 }, { &soloBtn, 66 } };
            const float want = 66 + 60 + 82 + 48 + 48 + 66 + 66 + 84 + 7 * 6, sc = std::min (1.0f, r1.getWidth() / S (want));
            for (auto& [b, w] : keys1) { b->setBounds (r1.removeFromLeft (S (w) * sc).toNearestInt()); r1.removeFromLeft (S (6) * sc); }
        }
        else
        {
            const std::pair<PixButton*, float> keys1[] = { { &loadBtn, 76 }, { &editBtn, 70 }, { &paramsBtn, 92 }, { &fxBtn, 80 }, { &loopBtn, 80 } };
            for (auto& [b, w] : keys1) { b->setBounds (r1.removeFromLeft (S (w)).toNearestInt()); r1.removeFromLeft (S (6)); }
        }
        loopBtn.getProperties().set ("prvKind", (int) modern::KeyKind::Secondary);
        soloBtn.getProperties().set ("prvKind", (int) modern::KeyKind::Secondary);
        editBtn.getProperties().set ("prvKind", (int) modern::KeyKind::Normal);   // (the sample editor, not record)
        if (moreBtn.getParentComponent() == nullptr) addChildComponent (moreBtn);
        modernKey (moreBtn, r1.removeFromLeft (std::min (S (split ? 84 : 96), r1.getWidth())), juce::String::fromUTF8 ("MORE \xe2\x96\xbe"));
        moreBtn.onClick = [this]
        {
            popupOf (moreBtn, moreItems());
        };
        for (auto* nb : { &vol, &fine, &trans })
        {
            nb->modernLabelW = S (nb == &vol ? 44 : nb == &fine ? 52 : 58);
            nb->setBounds (r2.removeFromLeft (S (180)).toNearestInt()); r2.removeFromLeft (S (6));
        }
        list.modernRowH = modernRowFit ((float) c.toNearestInt().getHeight(), t); list.modernTextPx = S (1.8f);
        list.rowPictureW = S (64);
        list.setBounds (c.toNearestInt());
        return;
    }
    wave.setVisible (true);
    eqOnlyBtn.setVisible (false); fxOnlyBtn.setVisible (false); fxBtn.setVisible (true); soloBtn.setVisible (false);
    list.modernRowH = -1;
    loopBtn.getProperties().remove ("prvKind");
    editBtn.getProperties().remove ("prvKind");
    const float px = Theme::px;
    list.rowPictureW = px * 20;
    auto r = getLocalBounds().reduced ((int) (px * 2));
    r.removeFromTop ((int) (PixelFont::textHeight (px) + px * 2));
    const int rowH = (int) (px * 11);
    const int gap = (int) (px * 2);

    // bottom up: wave, params, buttons. (Exact loop points are set in the sample
    // editor now; the loop markers can still be dragged in the little waveform.)
    wave.setBounds (r.removeFromBottom ((int) (px * 14)));
    r.removeFromBottom (gap);
    loopStart.setVisible (false);
    loopLen.setVisible (false);
    auto pRow2 = r.removeFromBottom (rowH);
    trans.setBounds (pRow2.removeFromLeft (pRow2.getWidth() / 2 - (int) px));
    pRow2.removeFromLeft ((int) px * 2);
    loopBtn.setBounds (pRow2);
    r.removeFromBottom (gap);
    auto pRow1 = r.removeFromBottom (rowH);
    vol.setBounds (pRow1.removeFromLeft (pRow1.getWidth() / 2 - (int) px));
    pRow1.removeFromLeft ((int) px * 2);
    fine.setBounds (pRow1);
    r.removeFromBottom (gap);
    auto bRow = r.removeFromBottom (rowH);
    {
        // widths follow the label lengths so every label stays full size
        // (PG-010) MORE on the original skins too: SAVE / LOAD INSTRUMENT, NAME, CLEAR, the WHAT KIND? list
        if (moreBtn.getParentComponent() == nullptr) addChildComponent (moreBtn);
        moreBtn.setVisible (true);
        moreBtn.onClick = [this] { juce::Component::SafePointer<InstrumentPanel> safe (this); std::vector<MenuItem> items; for (auto& [n, f] : moreItems()) items.push_back ({ n, f }); showMenu ("INSTRUMENT " + juce::String::toHexString (proc.editorState.instrument + 1).toUpperCase().paddedLeft ('0', 2) + ": MORE", std::move (items)); };
        const std::pair<PixButton*, int> btns[] = { { &loadBtn, 4 }, { &editBtn, 4 }, { &fxBtn, 5 }, { &paramsBtn, 6 }, { &moreBtn, 4 } };
        const int total = 4 + 4 + 5 + 6 + 4 + 5 * 2;
        const int avail = bRow.getWidth() - (int) px * 4;
        for (auto& [b, chars] : btns)
        {
            b->setBounds (bRow.removeFromLeft (avail * (chars + 2) / total));
            bRow.removeFromLeft ((int) px);
        }
    }
    r.removeFromBottom (gap);
    list.setBounds (r);
}

// (PG-006) the instrument's name, typed in its row of the list
juce::Rectangle<int> InstrumentPanel::nameZone (int row) const
{
    if (list.isPolarRows())
    {
        const auto& T = modern::live(); const auto o = list.rowOrigin (row);
        return juce::Rectangle<float> (T.s (34), o.y, std::max (T.s (60), (float) list.getWidth() - T.s (34 + 8 + 6 + 31 + 53)), list.modernRowH).toNearestInt() + list.getPosition();
    }
    const float px = list.pxText(), cell = px * PixelFont::kCellW;
    const auto o = list.rowOrigin (row);
    const float x0 = list.textX() + cell * 3.0f;                                   // (after "01 ")
    const float x1 = (float) list.getWidth() - (list.isModern() ? modern::live().s (12) : px * 9) - list.rowPictureW - px * 2
                   - (list.paintRowStatus ? list.rowStatusW : 0.0f);   // (items 22 + 54: and the status zone)
    const float h = list.isModern() && list.modernRowH > 0 ? list.modernRowH : px * (PixelFont::kCellH + 4);
    return juce::Rectangle<float> (x0 - px, o.y, std::max (cell * 6.0f, x1 - x0), h).toNearestInt() + list.getPosition();
}

void InstrumentPanel::renameInstrument (int idx)
{
    if (idx < 0 || idx >= kMaxInstruments) return;
    auto area = nameZone (idx);
    if (! list.getBounds().contains (area.getCentre())) area = nameZone (list.selected).withY (list.getY());   // (off the list: at its top)
    juce::Component::SafePointer<InstrumentPanel> safe (this);
    openInlineEdit (nameEdit, *this, area, juce::String (proc.song.instruments[(size_t) idx].name), 22, [safe, idx] (const juce::String& typed)
    {
        if (safe == nullptr) return;
        auto& proc = safe->proc;
        if (typed.toStdString() != proc.song.instruments[(size_t) idx].name)
        {
            proc.history.instrument (idx, "INSTRUMENT NAME");
            proc.withLock ([&] { proc.song.instruments[(size_t) idx].name = typed.toStdString(); });
            safe->changed();
            safe->status ("INSTRUMENT " + juce::String::toHexString (idx + 1).toUpperCase().paddedLeft ('0', 2) + (typed.isEmpty() ? juce::String (": NAME REMOVED") : " IS NOW \"" + typed + "\""));
        }
        if (safe->returnFocus) safe->returnFocus();
    });
}

// ---- MY INSTRUMENTS
void InstrumentPanel::askSaveInstrument (int r)
{
    const auto& in = proc.song.instruments[(size_t) r];
    if (! in.hasData() && ! in.isPlugin()) { status ("NOTHING IN THIS INSTRUMENT TO SAVE"); return; }
    juce::Component::SafePointer<InstrumentPanel> safe (this);
    auto* w = new juce::AlertWindow ("Save instrument", "A name for it (it goes in your instruments folder)", juce::MessageBoxIconType::NoIcon);
    w->addTextEditor ("name", juce::String (in.name).toUpperCase());
    w->addButton ("SAVE", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w, r] (int result)
    {
        if (result == 1 && safe != nullptr) safe->saveInstrument (r, w->getTextEditorContents ("name"));
    }), true);
}

// (PF-015) PURGE UNUSED INSTRUMENTS: shows the instruments that hold something nothing plays, asks, then takes them out,
// closes the numbers up from 01 and moves every reference with them (SongOps: applyInstrumentPurge). Done on a copy of the
// song, checked, then exchanged for the song whole - so the plug-ins are made again from their saved settings, as when a
// song is loaded - and one undo step puts the whole song back. No file on disk is touched.
void InstrumentPanel::purgeUnusedInstruments()
{
    if (proc.player.isPlaying()) { status ("PURGE UNUSED INSTRUMENTS: STOP PLAYBACK FIRST (THE INSTRUMENTS ARE RENUMBERED)"); return; }
    const auto plan = planInstrumentPurge (proc.song);
    auto hex = [] (int i) { return juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2); };
    if (plan.unused.empty() && plan.renumbered == 0) { status ("NO UNUSED INSTRUMENTS: ALL " + juce::String (plan.kept) + " ARE PLAYED, AND THEIR NUMBERS HAVE NO GAPS"); return; }
    juce::String list;
    const int shown = std::min ((int) plan.unused.size(), 10);
    for (int k = 0; k < shown; ++k)
    {
        const auto& in = proc.song.instruments[(size_t) plan.unused[(size_t) k]];
        list << (k > 0 ? ", " : "") << hex (plan.unused[(size_t) k]) << " " << (in.name.empty() ? juce::String (in.isPlugin() ? juce::String (in.pluginName) : juce::String ("(NO NAME)")) : juce::String (in.name).toUpperCase());
    }
    if ((int) plan.unused.size() > shown) list << " AND " << ((int) plan.unused.size() - shown) << " MORE";
    const int n = (int) plan.unused.size();
    juce::Component::SafePointer<InstrumentPanel> safe (this);
    const juce::String after = juce::String (plan.kept) + (plan.kept == 1 ? " INSTRUMENT STAYS" : " INSTRUMENTS STAY") + (plan.kept > 0 ? ", AS 01-" + hex (plan.kept - 1) : juce::String())
                             + (plan.renumbered > 0 ? " (" + juce::String (plan.renumbered) + (plan.renumbered == 1 ? " CHANGES NUMBER" : " CHANGE NUMBER") + ")" : juce::String());
    std::vector<MenuItem> items;
    items.push_back ({ (n > 0 ? "DELETE " + juce::String (n == 1 ? "IT" : "THESE " + juce::String (n)) + " AND CLOSE UP THE NUMBERS" : juce::String ("CLOSE UP THE NUMBERS"))
                       + " - EVERY NOTE, $ COMMAND AND AUTOMATION FOLLOWS; THE SONG PLAYS THE SAME (UNDO BRINGS IT ALL BACK)", [safe] { if (safe != nullptr) safe->applyInstrumentPurgeNow(); } });
    items.push_back ({ "CANCEL (NOTHING DELETED)", [safe] { if (safe != nullptr) safe->status ("PURGE UNUSED INSTRUMENTS: CANCELLED, NOTHING CHANGED"); } });
    showMenu ((n > 0 ? "NOTHING PLAYS " + juce::String (n) + (n == 1 ? " INSTRUMENT: " : " INSTRUMENTS: ") + list + ". " : juce::String ("EVERY INSTRUMENT IS PLAYED, BUT THE NUMBERS HAVE GAPS. ")) + after, std::move (items));
}

int InstrumentPanel::applyInstrumentPurgeNow()
{
    if (proc.player.isPlaying()) { status ("PURGE UNUSED INSTRUMENTS: STOP PLAYBACK FIRST"); return 0; }
    auto& st = proc.editorState;
    proc.history.wholeSong ("PURGE UNUSED INSTRUMENTS");   // (takes the plug-ins' own settings into the song, then copies it)
    auto workHeld = std::make_unique<Song> (proc.song); auto& work = *workHeld;   // (TB4: a Song is ~265 KB with the TABLE BANK - kept off the stack; macOS gives a thread 512 KB)
    const auto plan = planInstrumentPurge (work);            // (planned again: the song as it is now)
    const int gone = (int) plan.unused.size();
    if (! applyInstrumentPurge (work, plan)) { proc.history.dropLast(); status ("PURGE UNUSED INSTRUMENTS: NOTHING TO DO"); return 0; }
    auto wrong = checkInstrumentReferences (work);
    for (const auto& w : checkBlockReferences (work)) wrong.push_back (w);
    if (! wrong.empty()) { proc.history.dropLast(); status ("PURGE UNUSED INSTRUMENTS: NOT DONE - THE CHECK FOUND " + juce::String (wrong.front()).toUpperCase() + " (NOTHING CHANGED)"); return 0; }
    const int cur = juce::jlimit (0, kMaxInstruments - 1, st.instrument);
    proc.exchangeSong (work);                                 // (`work` now holds the song as it was; it goes with this function)
    st.instrument = plan.newIndex[(size_t) cur] >= 0 ? plan.newIndex[(size_t) cur] : 0;
    proc.jamInstrument = st.instrument;
    changed();
    auto hex = [] (int i) { return juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2); };
    status ((gone > 0 ? juce::String (gone) + (gone == 1 ? " UNUSED INSTRUMENT DELETED" : " UNUSED INSTRUMENTS DELETED") : juce::String ("THE NUMBERS CLOSED UP"))
            + " - " + juce::String (plan.kept) + " LEFT" + (plan.kept > 0 ? ", 01-" + hex (plan.kept - 1) : juce::String()) + "; EVERY NOTE AND COMMAND PLAYS THE INSTRUMENT IT DID (UNDO BRINGS IT ALL BACK)");
    return std::max (gone, plan.renumbered > 0 ? 1 : 0);
}

// (PG-010) what MORE holds, in every skin
std::vector<std::pair<juce::String, std::function<void()>>> InstrumentPanel::moreItems()
{
    juce::Component::SafePointer<InstrumentPanel> safe (this);
    auto cur = [safe] { return safe != nullptr ? safe->proc.editorState.instrument : 0; };
    return {
        { "SAVE INSTRUMENT...", [safe, cur] { if (safe != nullptr) safe->askSaveInstrument (cur()); } },
        { "LOAD INSTRUMENT... (ONE YOU SAVED)", [safe, cur] { if (safe != nullptr) safe->showLoadInstrument (cur()); } },
        { "NAME... (CMD+R)", [safe] { if (safe != nullptr) safe->nameBtn.onClick(); } },
        { "CLEAR", [safe] { if (safe != nullptr) safe->clearBtn.onClick(); } },
        { "PURGE UNUSED INSTRUMENTS...", [safe] { if (safe != nullptr) safe->purgeUnusedInstruments(); } },
        { proc.instrumentSoloed (cur()) ? juce::String ("SOLO OFF") : juce::String ("SOLO (THIS INSTRUMENT ALONE)"),
          [safe, cur] { if (safe != nullptr) safe->soloInstrument (cur(), false); } },
        { "REPLACE - KEEP SETTINGS...", [safe, cur] { if (safe != nullptr && safe->openReplaceKeep) safe->openReplaceKeep (cur()); } },
        { "OPEN / LOAD: WHAT KIND? (SAMPLE, SYNTH, PLUG-IN, SAVED, MIDI, CV, RECORD)...", [safe] { if (safe != nullptr && safe->openLoadMenu) safe->openLoadMenu(); } },
    };
}

juce::String InstrumentPanel::fileNameFor (const juce::String& name)
{
    auto n = juce::File::createLegalFileName (name.toUpperCase().trim()).trim();
    if (n.isEmpty()) n = "INSTRUMENT";
    return n + kInstrumentExt;
}

bool InstrumentPanel::saveInstrument (int r, const juce::String& name)
{
    if (r < 0 || r >= kMaxInstruments) return false;
    const auto& in = proc.song.instruments[(size_t) r];
    if (! in.hasData() && ! in.isPlugin()) { status ("NOTHING IN THIS INSTRUMENT TO SAVE"); return false; }
    if (storage::fromDefault (storage::Place::Instruments) && instrumentFolder() == storage::chosen (storage::Place::Instruments)) storage::ready (storage::Place::Instruments);
    const auto file = instrumentFolder().getChildFile (fileNameFor (name));
    if (storage::isSet (storage::Place::Instruments) && ! instrumentFolder().isDirectory()) { status ("NOT SAVED: THE INSTRUMENTS' FOLDER ISN'T THERE (" + instrumentFolder().getFullPathName().toUpperCase() + ") - SEE STORAGE LOCATIONS IN THE MENU"); return false; }
    const bool had = file.existsAsFile();
    juce::String err;
    if (! saveInstrumentFile (proc.song, r, file, err)) { status ("COULDN'T SAVE IT: " + err); return false; }
    status ("SAVED " + file.getFileNameWithoutExtension() + (had ? " (REPLACING THE OLD ONE)" : "")
            + " - LOAD INSTRUMENT... BRINGS IT INTO ANY SONG");
    return true;
}

// (PW.9) an instrument file over a synth, a plug-in, MIDI OUT or CV OUT asks first
void InstrumentPanel::askLoadInstrument (int r, const juce::File& f)
{
    if (r < 0 || r >= kMaxInstruments) return;
    juce::Component::SafePointer<InstrumentPanel> safe (this);
    askReplaceSynth (proc.song.instruments[(size_t) r], r, "THE INSTRUMENT " + f.getFileNameWithoutExtension(), [safe, r, f] { if (safe != nullptr) safe->loadInstrument (r, f); },
                     [safe] { if (safe != nullptr) safe->status ("NOTHING LOADED - THE INSTRUMENT IS AS IT WAS"); });
}

bool InstrumentPanel::loadInstrument (int r, const juce::File& f)
{
    if (r < 0 || r >= kMaxInstruments) return false;
    InstrumentFile inf;
    juce::String err;
    if (! loadInstrumentFile (f, inf, err)) { status ("COULDN'T LOAD " + f.getFileNameWithoutExtension().toUpperCase() + ": " + err); return false; }
    proc.history.instrument (r, "LOAD INSTRUMENT " + f.getFileNameWithoutExtension().toUpperCase());
    prepareInstrument (inf, r);
    proc.withLock ([&]
    {
        proc.player.jamAllOff();
        placeInstrument (proc.song, r, inf); adoptInstrument (proc.song, r, -1);   // (NEW-101: its modulation was saved with the number it had; NEW-030: a swap; the old instrument is freed with `inf`, after the lock)
    });
    inf = InstrumentFile {};
    proc.updateMixerEffects();   // (a VST / AU instrument: its plug-in loads)
    proc.editorState.instrument = r;
    changed();
    status ("LOADED " + f.getFileNameWithoutExtension().toUpperCase() + " INTO INSTRUMENT " + juce::String::toHexString (r + 1).toUpperCase().paddedLeft ('0', 2) + " - UNDO TO GO BACK");
    return true;
}

void InstrumentPanel::browseInstrument (int r)
{
    juce::Component::SafePointer<InstrumentPanel> safe (this);
    chooser = std::make_unique<juce::FileChooser> ("Load an instrument", instrumentFolder(), juce::String ("*") + kInstrumentExt);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe, r] (const juce::FileChooser& fc)
    {
        if (safe != nullptr && fc.getResult().existsAsFile()) safe->askLoadInstrument (r, fc.getResult());
    });
}

void InstrumentPanel::showLoadInstrument (int r)
{
    if (onShowSaved && onShowSaved (r)) return;
    juce::Component::SafePointer<InstrumentPanel> safe (this);
    auto files = instrumentFolder().findChildFiles (juce::File::findFiles, false, juce::String ("*") + kInstrumentExt);
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b) { return a.getFileName().compareIgnoreCase (b.getFileName()) < 0; });
    std::vector<MenuItem> items;
    for (const auto& f : files)
        items.push_back ({ f.getFileNameWithoutExtension().toUpperCase(), [safe, r, f] { if (safe != nullptr) safe->askLoadInstrument (r, f); } });
    items.push_back ({ "ANOTHER FILE...", [safe, r] { if (safe != nullptr) safe->browseInstrument (r); } });
    items.push_back ({ "SHOW THE INSTRUMENTS FOLDER", [] { auto d = instrumentFolder(); d.createDirectory(); d.revealToUser(); } });
    showMenu ("LOAD INTO INSTRUMENT " + juce::String::toHexString (r + 1).toUpperCase().paddedLeft ('0', 2)
              + (files.isEmpty() ? juce::String (" (NONE SAVED YET)") : juce::String()), std::move (items));
}

// ---- right-click on an instrument
namespace { Instrument instrumentClip; FxSlot instrumentFxClip[kInstInserts]; InstMacro instrumentMacroClip[kInstMacros]; bool haveInstrumentClip = false; int instrumentClipFrom = -1; }

// (v0.95) LAYER: this instrument plays every note of one track, on a track of its own (with its own mixer strip)
void InstrumentPanel::showLayerMenu (int r)
{
    juce::Component::SafePointer<InstrumentPanel> safe (this);
    const auto& song = proc.song;
    const auto& in = song.instruments[(size_t) r];
    const juce::String who = "INSTRUMENT " + juce::String::toHexString (r + 1).toUpperCase().paddedLeft ('0', 2);
    std::vector<MenuItem> items;
    if (in.layered())
        items.push_back ({ "LAYER OFF", [safe, r] { if (safe != nullptr) safe->setLayer (r, -1, -1); } });
    for (int t = 0; t < song.numTracks; ++t)
        items.push_back ({ (in.layered() && in.layerFrom == t ? "> " : "") + juce::String ("FOLLOW TRACK ") + juce::String (t + 1) + "'S NOTES...",
                           [safe, r, t] { if (safe != nullptr) juce::MessageManager::callAsync ([safe, r, t] { if (safe != nullptr) safe->showLayerTrackMenu (r, t); }); } });
    showMenu (who + " LAYER: WHICH TRACK'S NOTES?", std::move (items));
}

void InstrumentPanel::showLayerTrackMenu (int r, int from)
{
    juce::Component::SafePointer<InstrumentPanel> safe (this);
    const auto& song = proc.song;
    std::vector<MenuItem> items;
    for (int t = 0; t < song.numTracks; ++t)
    {
        if (t == from) continue;
        bool empty = true;
        for (const auto& b : song.blocks)
            for (int l = 0; l < b.lines && empty; ++l) if (b.at (l, t).note != 0) empty = false;
        items.push_back ({ "PLAY ON TRACK " + juce::String (t + 1) + (empty ? " (EMPTY)" : " (ITS OWN NOTES PLAY INSTEAD)"),
                           [safe, r, from, t] { if (safe != nullptr) safe->setLayer (r, from, t); } });
    }
    if (song.numTracks < kMaxTracks)
        items.push_back ({ "ON A NEW TRACK (TRACK " + juce::String (song.numTracks + 1) + ")", [safe, r, from]
            {
                if (safe == nullptr) return;
                const int t = safe->proc.song.numTracks;
                safe->proc.history.settings ("ADD A TRACK");
                safe->proc.withLock ([&] { safe->proc.song.numTracks = t + 1; });
                safe->setLayer (r, from, t);
            } });
    showMenu ("PLAY TRACK " + juce::String (from + 1) + "'S NOTES ON WHICH TRACK? (ITS MIXER STRIP)", std::move (items));
}

void InstrumentPanel::setLayer (int r, int from, int track)
{
    proc.history.instrument (r, from < 0 ? "LAYER OFF" : "LAYER");
    proc.withLock ([&]
    {
        auto& in = proc.song.instruments[(size_t) r];
        in.layerFrom = from; in.layerTrack = track;
        if (from >= 0) for (int i = 0; i < kMaxInstruments; ++i)   // (one layer a track)
            if (i != r && proc.song.instruments[(size_t) i].layerTrack == track) { proc.song.instruments[(size_t) i].layerFrom = -1; proc.song.instruments[(size_t) i].layerTrack = -1; }
    });
    const juce::String who = "INSTRUMENT " + juce::String::toHexString (r + 1).toUpperCase().paddedLeft ('0', 2);
    status (from < 0 ? who + ": LAYER OFF"
                     : who + " NOW PLAYS EVERY NOTE OF TRACK " + juce::String (from + 1) + ", ON TRACK " + juce::String (track + 1) + " (TRNS SETS ITS OCTAVE)");
    changed();
}

void InstrumentPanel::putInstrument (int idx, const Instrument& in, const FxSlot* fx, const InstMacro* macros, int from, const juce::String& what)
{
    Instrument copy = in;
    FxSlot fxCopy[kInstInserts];
    for (int k = 0; k < kInstInserts; ++k) fxCopy[k] = fx[k];   // (its own inserts go with it)
    InstMacro mc[kInstMacros]; for (int k = 0; k < kInstMacros; ++k) mc[k] = macros[k];
    proc.history.instrument (idx, what);
    proc.withLock ([&]
    {
        proc.player.jamAllOff();
        std::swap (proc.song.instruments[(size_t) idx], copy);
        for (int k = 0; k < kInstInserts; ++k) std::swap (proc.song.mixer.inst[idx][k], fxCopy[k]);
        for (int k = 0; k < kInstMacros; ++k) std::swap (proc.song.mixer.instMacro[idx][k], mc[k]);
        adoptInstrument (proc.song, idx, from == idx ? -1 : from);   // (NEW-101: what it moves is itself, not the one it came from)
    });
    proc.updateMixerEffects();   // (plug-in instruments: load / drop their plug-in)
    changed();
}

static juce::String instrumentHex (int r) { return juce::String::toHexString (r + 1).toUpperCase().paddedLeft ('0', 2); }

bool InstrumentPanel::copyInstrument (int r)
{
    if (! instrumentHoldsSomething (proc.song.instruments[(size_t) r]) && ! proc.song.mixer.instrumentChain (r)) { status ("INSTRUMENT " + instrumentHex (r) + " IS EMPTY - NOTHING COPIED"); return false; }
    proc.capturePluginStates();   // (plug-ins as they are set now)
    instrumentClipFrom = r; instrumentClip = proc.song.instruments[(size_t) r];
    for (int k = 0; k < kInstMacros; ++k) instrumentMacroClip[k] = proc.song.mixer.instMacro[r][k];
    for (int k = 0; k < kInstInserts; ++k) instrumentFxClip[k] = proc.song.mixer.inst[r][k];
    haveInstrumentClip = true;
    status ("INSTRUMENT " + instrumentHex (r) + " COPIED");
    return true;
}

// (PW.12) copied, then its place emptied: one undo step brings it back; the notes that play it stay, silent
void InstrumentPanel::cutInstrument (int r)
{
    if (! copyInstrument (r)) return;
    proc.editorState.instrument = r; proc.jamInstrument = r;
    clearInstrument ("CUT INSTRUMENT");
    status ("INSTRUMENT " + instrumentHex (r) + " CUT - CMD+V PUTS IT IN THE INSTRUMENT PICKED (UNDO BRINGS IT BACK)");
}

void InstrumentPanel::pasteInstrument (int r)
{
    if (! haveInstrumentClip) { status ("NOTHING COPIED YET"); return; }
    juce::Component::SafePointer<InstrumentPanel> safe (this);
    const auto hex = instrumentHex (r);
    // (PW.10 s4D) a synth, a plug-in, MIDI OUT or CV OUT there: asked first, as every other way to put something in its place
    askReplaceSynth (proc.song.instruments[(size_t) r], r, "THE COPIED INSTRUMENT",
                     [safe, r, hex] { if (safe == nullptr) return; safe->putInstrument (r, instrumentClip, instrumentFxClip, instrumentMacroClip, instrumentClipFrom, "PASTE INSTRUMENT"); safe->status ("PASTED INTO INSTRUMENT " + hex); },
                     [safe, hex] { if (safe != nullptr) safe->status ("NOTHING PASTED - INSTRUMENT " + hex + " IS AS IT WAS"); });
}

void InstrumentPanel::showInstrumentMenu (int r)
{
    const auto name = juce::String::toHexString (r + 1).toUpperCase().paddedLeft ('0', 2);
    juce::Component::SafePointer<InstrumentPanel> safe (this);
    showMenu ("INSTRUMENT " + name, {
        { "COPY (CMD+C)", [safe, r] { if (safe != nullptr) safe->copyInstrument (r); } },
        { "CUT (CMD+X)", [safe, r] { if (safe != nullptr) safe->cutInstrument (r); } },
        { "PASTE (CMD+V)", [safe, r] { if (safe != nullptr) safe->pasteInstrument (r); } },
        { "DUPLICATE TO NEXT FREE", [safe, r]
            {
                if (safe == nullptr) return;
                auto& song = safe->proc.song;
                for (int i = 0; i < kMaxInstruments; ++i)
                {
                    const auto& in = song.instruments[(size_t) i];
                    if (i == r || in.hasData() || in.isPlugin() || ! in.name.empty()) continue;
                    safe->proc.capturePluginStates();
                    FxSlot fx[kInstInserts];
                    for (int k = 0; k < kInstInserts; ++k) fx[k] = song.mixer.inst[r][k];
                    safe->putInstrument (i, song.instruments[(size_t) r], fx, song.mixer.instMacro[r], r, "DUPLICATE INSTRUMENT");
                    safe->proc.editorState.instrument = i;
                    safe->status ("DUPLICATED TO INSTRUMENT " + juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2));
                    safe->changed();
                    return;
                }
                safe->status ("NO FREE INSTRUMENT SLOT");
            } },
        { "CLEAR", [safe] { if (safe != nullptr) safe->clearBtn.onClick(); } },
        { "RENAME... (CMD+R)", [safe] { if (safe != nullptr) safe->nameBtn.onClick(); } },
        { "SAVE INSTRUMENT...", [safe, r] { if (safe != nullptr) safe->askSaveInstrument (r); } },
        { "PURGE UNUSED INSTRUMENTS...", [safe] { if (safe != nullptr) safe->purgeUnusedInstruments(); } },
        { "OPEN / LOAD: WHAT KIND? (SAMPLE, SYNTH, PLUG-IN, SAVED, MIDI, CV, RECORD)...", [safe, r] { if (safe != nullptr && safe->openLoadMenu) { safe->proc.editorState.instrument = r; safe->changed(); safe->openLoadMenu(); } } },
        { "LOAD INSTRUMENT...", [safe, r] { if (safe != nullptr) safe->showLoadInstrument (r); } },
        { "LOAD SAMPLE...", [safe] { if (safe != nullptr) { if (safe->openBrowser) safe->openBrowser(); else safe->loadSample(); } } },
        { "LOAD A BUILT-IN SYNTH (SUB, REESE, RAVE, ROM, MORPH, ACID, TG 101, HELIX, CRAFTY, PAD...)...", [safe, r] { if (safe != nullptr && safe->openSource) { safe->proc.editorState.instrument = r; safe->openSource (4); } } },
        { "LOAD A VST / AU SYNTH...", [safe, r] { if (safe != nullptr && safe->openSource) { safe->proc.editorState.instrument = r; safe->openSource (1); } } },
        { "MIDI OUT TO HARDWARE...", [safe, r] { if (safe != nullptr && safe->openSource) { safe->proc.editorState.instrument = r; safe->openSource (2); } } },
        { "CV OUT TO A MODULAR...", [safe, r] { if (safe != nullptr && safe->openSource) { safe->proc.editorState.instrument = r; safe->openSource (3); } } },
        { "SAMPLE (RECORD AUDIO)...", [safe] { if (safe != nullptr && safe->openSample) safe->openSample(); } },
        { proc.song.instruments[(size_t) r].layered()
              ? "LAYER: FOLLOWS TRACK " + juce::String (proc.song.instruments[(size_t) r].layerFrom + 1) + " ON TRACK " + juce::String (proc.song.instruments[(size_t) r].layerTrack + 1) + " (CHANGE / OFF)..."
              : juce::String ("LAYER: PLAY ANOTHER TRACK'S NOTES (A SUB UNDER A BASSLINE)..."), [safe, r] { if (safe != nullptr) safe->showLayerMenu (r); } },
        { "REPLACE - KEEP SETTINGS... (A SAMPLE, A BUILT-IN SYNTH OR A VST / AU IN ITS PLACE)", [safe, r] { if (safe != nullptr && safe->openReplaceKeep) safe->openReplaceKeep (r); } },
        { "PLAY C-3", [safe, r] { if (safe != nullptr) safe->proc.withLock ([&] { safe->proc.player.jamNoteOn (37, r); }); } },
        { proc.instrumentSoloed (r) ? juce::String ("SOLO OFF") : juce::String ("SOLO (THIS INSTRUMENT ALONE, WHEREVER IT PLAYS)"),
          [safe, r] { if (safe != nullptr) safe->soloInstrument (r, false); } },
        { "CHOP TO PHRASE...", [safe, r]
            {
                if (safe == nullptr) return;
                const auto& w = safe->proc.song.instruments[(size_t) r];
                std::vector<MenuItem> opts;
                opts.push_back ({ "BY ITS HITS (AUTO)", [safe, r] { if (safe != nullptr) safe->chopToPhrase (r, 0); } });
                if (w.numSlices() >= 2)
                    opts.push_back ({ "ITS OWN SLICES (" + juce::String (w.numSlices()) + ")", [safe, r] { if (safe != nullptr) safe->chopToPhrase (r, -1); } });
                for (int d : { 4, 8, 16, 32, 64 })
                    opts.push_back ({ juce::String (d) + " EQUAL SLICES", [safe, r, d] { if (safe != nullptr) safe->chopToPhrase (r, d); } });
                showMenu ("CHOP " + juce::String::toHexString (r + 1).toUpperCase().paddedLeft ('0', 2) + " TO A PHRASE", std::move (opts));
            } },
        { "CHOP TO PATTERN (TRACK " + juce::String (proc.editorState.track + 1) + ")", [safe, r] { if (safe != nullptr) safe->chopToPattern (r); } },
        { "BREAK PAGE...", [safe, r] { if (safe != nullptr && safe->openBreak) { safe->proc.editorState.instrument = r; safe->openBreak(); } } },
        { "TABLE... (ARPS, RATCHETS, STEPS)", [safe, r] { if (safe != nullptr && safe->openTable) { safe->proc.editorState.instrument = r; safe->openTable(); } } },
    });
}

int InstrumentPanel::chopToPhrase (int r, int division)
{
    const auto hex = juce::String::toHexString (r + 1).toUpperCase().paddedLeft ('0', 2);
    const auto& in = proc.song.instruments[(size_t) r];
    if (! in.hasData()) { status ("INSTRUMENT " + hex + " HAS NO SAMPLE TO CHOP"); return -1; }
    if ((int) in.phrases.size() >= kMaxPhrases) { status ("16 PHRASES IS THE MOST AN INSTRUMENT CAN HAVE"); return -1; }
    proc.history.instrument (r, "CHOP TO PHRASE");
    int k = -1;
    const double lineSec = 2.5 / std::max (1, proc.song.tempo) * std::max (1, proc.song.speed);
    proc.withLock ([&] { proc.player.jamAllOff(); k = prv::chopToPhrase (proc.song, r, division, lineSec); });
    if (k < 0) { status ("NOTHING TO CHOP"); return -1; }
    const auto& w = proc.song.instruments[(size_t) r];
    const auto n = juce::String::toHexString (k + 1).toUpperCase().paddedLeft ('0', 2);
    changed();
    if (openPhrase) openPhrase (k);   // (first: its own message, then what was made)
    status ("PHRASE " + n + ": " + hex + " CHOPPED INTO " + juce::String (w.numSlices()) + " HITS, EACH A NOTE (C-3 = HIT 1) - "
            + (k == 0 ? juce::String ("ANY NOTE PLAYS THE CHOPPED BREAK") : "@" + n + " ON A NOTE PLAYS IT")
            + (w.numSlices() > 60 ? juce::String (" (HITS 61 ON ARE PAST B-7)") : juce::String()));
    return k;
}

int InstrumentPanel::chopToPattern (int r)
{
    // a break, sliced (found by its hits when it has no slices yet), laid out as notes on the
    // cursor's track of the current block, each slice where it falls in the break
    auto& st = proc.editorState;
    const auto& in = proc.song.instruments[(size_t) r];
    const auto hex = juce::String::toHexString (r + 1).toUpperCase().paddedLeft ('0', 2);
    if (! in.hasData()) { status ("INSTRUMENT " + hex + " HAS NO SAMPLE TO CHOP"); return 0; }
    if (in.numSlices() < 2)
    {
        auto sl = detectSlices (in.data, in.dataR, in.rate > 0 ? in.rate : kAmigaC3Rate, 0.5f, 32);
        if (sl.size() < 2) sl = evenSlices ((int) in.data.size(), 16);
        proc.history.instrument (r, "SLICE FOR CHOP");
        proc.withLock ([&] { proc.song.instruments[(size_t) r].slices = sl; });
    }
    const int blk = proc.song.safeBlock (st.block);
    proc.history.block (blk, "CHOP TO PATTERN");
    int placed = 0;
    const int lines = in.syncLines > 0 ? in.syncLines : 0;
    proc.withLock ([&] { placed = prv::chopToPattern (proc.song, r, blk, st.track, lines); });
    status (placed > 0 ? "CHOPPED " + hex + " INTO " + juce::String (placed) + " SLICES ON TRACK " + juce::String (st.track + 1)
                         + " (SLICE TO KEYS ON: C-3 = SLICE 1) - HIGHLIGHT THEM AND RIGHT-CLICK TO RE-SEQUENCE"
                       : juce::String ("NOTHING TO CHOP"));
    changed();
    return placed;
}
void InstrumentPanel::showPageKeys (bool load, bool edit, bool params, bool eq, bool fx)
{
    if (eqOnlyBtn.getToggleState() != eq) eqOnlyBtn.setToggleState (eq, juce::dontSendNotification);
    if (fxOnlyBtn.getToggleState() != fx) fxOnlyBtn.setToggleState (fx, juce::dontSendNotification);
    // (Production Workflow item 3, PG-024 extended) POLAR: LOAD, EDIT and PARAMS lit like EQ and FX while their page is up -
    // one key at most. The other skins keep these keys unlit, as before (INTERFACE_ALIGNMENT_REGISTER)
    const bool polar = modern::appliesTo (*this) && modern::live().polar();
    const std::pair<PixButton*, bool> keys[] = { { &loadBtn, polar && load }, { &editBtn, polar && edit }, { &paramsBtn, polar && params } };
    for (auto& k : keys)
        if (k.first->getToggleState() != k.second) k.first->setToggleState (k.second, juce::dontSendNotification);
}
} // namespace prv::ui
