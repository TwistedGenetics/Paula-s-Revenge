#include "LanePads.h"
#include "modern/PolarPaint.h"
#include "PixelFont.h"
#include "InlineEdit.h"
#include "Panels.h"
#include "../engine/SongOps.h"

namespace prv::ui
{
// ============================================================================ THE ARRANGER (was THE LANE)
ArrangeLane::ArrangeLane (PaulaProcessor& p) : proc (p)
{
    wheel.maxPerEvent = 2;   // (PG-017; its rate is set from the column's width at each event: a column per column's width moved)
    setOpaque (true);
    hideBtn.getProperties().set ("prvModern", true);
    hideBtn.setClickingTogglesState (false); hideBtn.setToggleState (true, juce::dontSendNotification);
    hideBtn.setWantsKeyboardFocus (false); hideBtn.setMouseClickGrabsKeyboardFocus (false);
    hideBtn.onClick = [this] { if (onHide) onHide(); };
    addChildComponent (hideBtn);
    setWantsKeyboardFocus (true);
    setMouseClickGrabsKeyboardFocus (true);
    setMouseClickGrabsKeyboardFocus (false);   // (taken in mouseDown, so a click that only scrolls doesn't)
    ops.onDone = [this] (const juce::String& m) { keepVisible (proc.editorState.seqPos); changed (m); };
}

bool ArrangeLane::polar() const { return modern::live().polar() && Theme::skin.custom() && ! Theme::skin.ledTitles; }
float ArrangeLane::x0() const { return polar() ? modern::live().s (7) : 0.0f; }
float ArrangeLane::markerRowTop() const { return polar() ? modern::live().s (34) : 0.0f; }
void ArrangeLane::resized()
{
    hideBtn.setVisible (polar());
    if (! polar()) return;
    const auto& t = modern::live();
    hideBtn.setBounds (juce::Rectangle<float> ((float) getWidth() - t.s (7 + 36), t.s (7), t.s (36), t.s (23)).toNearestInt());
}
// (PW.7) POLAR: the approved strip - a title row, then a cell of 112 for each position; a short song's cells share the width
float ArrangeLane::colW() const
{
    if (! polar()) return PixelFont::textWidth ("0000000", Theme::px);   // (room for a short section name)
    const float cell = modern::live().s (114), room = (float) getWidth() - 2.0f * x0();
    const int n = (int) proc.song.sequence.size() + 1;
    return room > cell * (float) n ? std::min (cell * 1.6f, room / (float) n) : cell;
}
// (Beta 3.1) the header has three rows: the marker (section) name, the position number, and the block's name
float ArrangeLane::markerRowH() const { return polar() ? markerRowTop() + modern::live().s (22) : PixelFont::textHeight (Theme::px) + Theme::px * 2; }
float ArrangeLane::headerH() const { return polar() ? markerRowTop() + modern::live().s (60) : PixelFont::textHeight (Theme::px) * 3 + Theme::px * 5; }
float ArrangeLane::scrollH() const { return polar() ? modern::live().s (8) : Theme::px * 3; }   // (the scroll bar under the clips)
juce::Rectangle<float> ArrangeLane::scrollThumb() const
{
    const int n = (int) proc.song.sequence.size() + 1, vis = visibleColumns();   // (+1: the new-block cell)
    if (n <= vis) return {};
    const float w = (float) getWidth(), y = (float) getHeight() - scrollH();
    const float tw = std::max (Theme::px * 8, w * (float) vis / (float) n);
    if (polar()) { const float inset = x0(), ww = w - inset * 2, t2 = std::max (modern::live().s (30), ww * (float) vis / (float) n); return { inset + (ww - t2) * (float) first / (float) std::max (1, n - vis), y + modern::live().s (2), t2, modern::live().s (3.5f) }; }
    return { (w - tw) * (float) first / (float) std::max (1, n - vis), y + Theme::px * 0.5f, tw, scrollH() - Theme::px * 1.5f };
}
juce::Rectangle<float> ArrangeLane::newBlockCell() const
{
    const int n = (int) proc.song.sequence.size();
    if (n < first || n >= first + visibleColumns()) return {};
    return { x0() + (float) (n - first) * colW(), headerH(), colW(), (float) getHeight() - headerH() - scrollH() };
}
void ArrangeLane::scrollTo (int f)
{
    const int n = (int) proc.song.sequence.size() + 1;
    f = juce::jlimit (0, std::max (0, n - visibleColumns()), f);
    if (f != first) { first = f; repaint(); }
}
int ArrangeLane::tracksShown() const { return juce::jlimit (1, kMaxTracks, proc.song.numTracks); }

int ArrangeLane::preferredHeight() const
{
    if (polar()) return juce::roundToInt (modern::live().s (175));
    return (int) std::ceil (headerH() + (float) std::min (tracksShown(), 8) * Theme::px * 5.0f + Theme::px * 2 + scrollH());   // (more than 8: thinner rows)
}

int ArrangeLane::visibleColumns() const
{
    return std::max (1, (int) (((float) getWidth() - 2.0f * x0() + 1.0f) / colW()));
}

int ArrangeLane::currentPos() const
{
    if (proc.player.isPlaying() && proc.player.getMode() == Player::Mode::Song) return proc.shownPosition().seqPos;
    return proc.editorState.seqPos;
}

void ArrangeLane::keepVisible (int pos)
{
    const int n = (int) proc.song.sequence.size();
    const int vis = visibleColumns();
    if (pos < first) first = pos;
    else if (pos >= first + vis) first = pos - vis + 1;
    first = juce::jlimit (0, std::max (0, n + 1 - vis), first);   // (+1: the new-block cell after the last position)
}

juce::Rectangle<float> ArrangeLane::columnRect (int pos) const
{
    const int vis = visibleColumns();
    if (pos < first || pos >= first + vis || pos >= (int) proc.song.sequence.size()) return {};
    return { x0() + (float) (pos - first) * colW(), 0.0f, colW(), (float) getHeight() };
}

int ArrangeLane::columnAt (float x) const
{
    x -= x0();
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
    if (idx >= 0 && scheme::active) return scheme::section (juce::String (proc.song.sections[(size_t) idx].name), idx, sk.track[idx % 8].getARGB());   // (PW.9)
    return idx < 0 ? sk.track[track % 16] : sk.track[idx % 8];
}

void ArrangeLane::tick()
{
    const int pos = currentPos();
    const bool playing = proc.player.isPlaying();
    const int key = pos * 4096 + (playing ? proc.shownPosition().line : 0) + (playing ? 1 << 30 : 0) + (proc.player.cuedSongPos() + 1) * 7919 + (proc.player.cuedSongNow() ? 3 : 0);   // (a jump waiting too)
    if (key == lastKey) return;
    lastKey = key;
    keepVisible (pos);
    repaint();
}

// the approved sections' colours by their names; another name: the next of the same colours, by its number in the song
juce::Colour ArrangeLane::polarSection (int pos) const
{
    namespace P = modern::polar;
    static const std::pair<const char*, juce::uint32> named[] = { { "INTRO", 0x47cdec }, { "BUILD", 0x70adea }, { "SECOND DROP", 0xb6a1ed }, { "DROP A", 0xb69af1 }, { "DROP B", 0x5bd6b1 }, { "DROP", 0x5bd6b1 }, { "BREAK", 0xd9bf89 }, { "OUTRO", 0x8ea7d3 }, { "BRIDGE", 0x86b6f4 } };
    int idx = -1;
    for (int i = 0; i < (int) proc.song.sections.size(); ++i) if (proc.song.sections[(size_t) i].pos <= pos) idx = i;
    if (idx < 0) return P::col::of (0x77b6d0);
    const auto name = juce::String (proc.song.sections[(size_t) idx].name).trim().toUpperCase();
    for (const auto& [n, c] : named) if (name == n) return P::col::of (c);
    static const juce::uint32 more[] = { 0x47cdec, 0x70adea, 0x5bd6b1, 0xd9bf89, 0xb6a1ed, 0xe79bb9, 0x8ea7d3, 0xb69af1 };
    return P::col::of (more[idx % 8]);
}

void ArrangeLane::paintPolar (juce::Graphics& g)
{
    namespace P = modern::polar;
    const auto& T = modern::live();
    auto S = [&] (float v) { return T.s (v); };
    const auto& song = proc.song;
    const int n = (int) song.sequence.size(), cur = currentPos(), nT = std::max (tracksShown(), 8), selA = ops.selStart(), selB = ops.selEnd();
    const bool running = proc.player.isPlaying() && proc.player.getMode() == Player::Mode::Song, rec = running && proc.editorState.editMode;
    g.fillAll (P::col::of (0x111923));
    {
        const auto row = juce::Rectangle<float> (S (7), S (7), (float) getWidth() - S (14), S (23));
        modern::paint::text (g, "SONG ARRANGER", row, T.label (P::css (13)), hasKeyboardFocus (false) ? P::col::of (0xa8eeff) : P::col::of (0x7ed5f3), juce::Justification::centredLeft);
        modern::paint::text (g, "CLICK A SECTION TO SELECT ITS BLOCK", row.withRight ((float) hideBtn.getX() - S (8)), T.label (P::css (11)), P::col::of (0x9fb4c4), juce::Justification::centredRight);
    }
    juce::Graphics::ScopedSaveState keep (g);
    g.reduceClipRegion (juce::Rectangle<float> (x0(), markerRowTop(), (float) getWidth() - 2 * x0(), (float) getHeight() - markerRowTop()).getSmallestIntegerContainer());
    const float top = markerRowTop(), bottom = (float) getHeight() - scrollH(), cw = colW();
    juce::String lastName;
    for (int pos = first; pos < n && pos < first + visibleColumns() + 1; ++pos)
    {
        auto c = juce::Rectangle<float> (x0() + (float) (pos - first) * cw, top, cw - S (2), bottom - top).toNearestInt().toFloat();
        const bool on = pos == proc.editorState.seqPos, play = running && pos == cur, picked = ops.hasRange() && pos >= selA && pos <= selB;
        const auto colour = polarSection (pos);
        g.setColour (on ? P::col::of (0x193443) : picked ? P::col::of (0x1b2f3c) : P::col::of (0x171f29)); g.fillRoundedRectangle (c, S (2));
        if (on || picked) { g.setColour (on ? P::col::of (0x66d5f5) : P::col::of (0x3f8ca6)); g.drawRoundedRectangle (c.reduced (0.5f), S (2), std::max (1.0f, S (1))); }
        if (play) { g.setColour (rec ? P::col::record : P::col::of (0x79d9ad)); g.fillRect (c.withWidth (S (3))); }
        const auto in = c.reduced (S (5), 0);
        auto word = [&] (const juce::String& s2, float y, float h, const juce::Font& f, juce::Colour k, juce::Justification j) { g.setFont (f); g.setColour (k); g.drawText (s2, juce::Rectangle<float> (in.getX(), top + S (y), in.getWidth(), S (h)), j, true); };
        const auto name = sectionNameAt (pos);
        if (name.isNotEmpty()) word (shownName (name).toUpperCase(), 3, 19, T.label (P::css (14)), colour, juce::Justification::centredLeft);
        const auto num = juce::String (pos).paddedLeft ('0', 3);
        word (num, 23, 17, T.mono (15.0f), P::col::of (0xb8c9d6), juce::Justification::centredLeft);
        if (play) word (juce::String::repeatedString (" ", 0) + juce::String::fromUTF8 (rec ? "\xe2\x97\x8f REC" : "\xe2\x96\xb6"), 23, 17, T.label (P::css (11)), rec ? P::col::record : P::col::of (0x9deac0), juce::Justification::centred);
        const int blk = song.safeBlock (song.sequence[(size_t) pos]);
        const auto& b = song.blocks[(size_t) blk];
        word ("BLK " + juce::String (blk).paddedLeft ('0', 3), 23, 17, T.mono (11.5f), P::col::of (0x9eaebe), juce::Justification::centredRight);
        word (b.name.empty() ? "#" + juce::String (blk).paddedLeft ('0', 3) : shownName (juce::String (b.name)).toUpperCase(), 41, 18, T.label (P::css (13)), b.name.empty() ? P::col::of (0x8b9aa8) : P::col::of (0xdce8ef), juce::Justification::centredLeft);
        // a bar for each track that plays in this block
        const float ty = top + S (63), pitch = (bottom - S (4) - ty) / (float) nT, bh = std::max (1.5f, pitch - std::min (S (3), pitch * 0.36f));
        for (int t = 0; t < std::min (nT, song.numTracks); ++t)
        {
            bool notes = false;
            for (int l = 0; l < b.lines && ! notes; ++l) { const int nn = b.at (l, t).note; notes = nn != 0 && nn != kNoteOff; }
            if (! notes) continue;
            g.setColour (colour.withAlpha (t % 3 == 0 ? 0.9f : 0.6f));
            g.fillRoundedRectangle (in.getX(), ty + pitch * (float) t, in.getWidth(), bh, 1.0f);
        }
        if (play)
        {
            const float at = juce::jlimit (0.0f, 1.0f, (float) proc.shownPosition().line / (float) std::max (1, b.lines));
            g.setColour (P::col::of (0xdffaff)); g.fillRect (std::round (in.getX() + in.getWidth() * at), top + S (60), std::max (1.0f, S (1.5f)), bottom - S (3) - top - S (60));
        }
        if (const auto cued = proc.player.cuedSong(); running && pos == cued.pos)   // (items 16 + 50: a song jump waits for it)
        {
            g.setColour (P::col::hex); g.drawRoundedRectangle (c.reduced (1.0f), S (2), S (2));
            const auto chip = juce::Rectangle<float> (S (40), S (17)).withCentre (c.withTrimmedTop (S (60)).getCentre());
            g.setColour (P::col::of (0x111923).withAlpha (0.92f)); g.fillRoundedRectangle (chip, S (3));
            modern::paint::text (g, cued.now ? "NOW" : "NEXT", chip, T.label (P::css (12)), P::col::hex, juce::Justification::centred);
        }
    }
    if (const auto nb = newBlockCell(); ! nb.isEmpty())
    {
        const auto c = nb.withTop (top).withTrimmedRight (S (2)).reduced (0.5f);
        g.setColour (P::col::of (0x2f3f4d)); g.drawRoundedRectangle (c, S (2), 1.0f);
        modern::paint::text (g, "+", c, T.label (P::css (20)), P::col::of (0x9fb4c4), juce::Justification::centred);
    }
    if (dragging && ! selecting && dropAt >= 0 && ! (dropAt >= selA && dropAt <= selB + 1))
    {
        const float x = x0() + (float) (dropAt - first) * cw - S (2);
        g.setColour (P::col::focus); g.fillRect (x, top, S (3), bottom - top);
        juce::Path a; const float q = S (6); a.addTriangle (x + S (1.5f) - q, top, x + S (1.5f) + q, top, x + S (1.5f), top + q * 1.2f); a.addTriangle (x + S (1.5f) - q, bottom, x + S (1.5f) + q, bottom, x + S (1.5f), bottom - q * 1.2f); g.fillPath (a);
    }
    if (const auto th = scrollThumb(); ! th.isEmpty())
    {
        g.setColour (P::col::of (0x1c2733)); g.fillRoundedRectangle (th.withX (x0()).withWidth ((float) getWidth() - 2 * x0()), S (2));
        g.setColour (scrollDrag ? P::col::focus : P::col::of (0x51687a)); g.fillRoundedRectangle (th, S (2));
    }
}

void ArrangeLane::paint (juce::Graphics& g)
{
    if (polar()) { paintPolar (g); return; }
    const auto& sk = Theme::skin;
    const float px = Theme::px;
    const auto& song = proc.song;
    g.fillAll (sk.bg);
    const float hh = headerH();
    const int nT = tracksShown();
    const float rowH = std::max (px * 2, ((float) getHeight() - hh - px * 2 - scrollH()) / (float) nT);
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
            g.fillRect (juce::Rectangle<float> (x0, 0.0f, x1 - x0, (float) getHeight() - scrollH()));
            g.setColour (sk.hot);
            g.drawRect (juce::Rectangle<float> (x0, 0.0f, x1 - x0, (float) getHeight() - scrollH()), std::max (1.0f, px * 0.5f));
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
            juce::String shown = shownName (name);
            while (shown.isNotEmpty() && PixelFont::textWidth (shown, px) - px > room) shown = shown.dropLastCharacters (1);
            g.setColour (sectionColour (pos, 0));
            g.fillRect (x + px * 0.25f, nameY, std::max (1.0f, px * 0.5f), PixelFont::textHeight (px));   // (a tick where it starts)
            PixelFont::draw (g, shown, x + px, nameY, px, sectionColour (pos, 0));
        }
        // the clips
        const int blk = song.safeBlock (song.sequence[(size_t) pos]);
        const auto& b = song.blocks[(size_t) blk];
        {
            // (Beta 3.1) the block's name under the position (its number when it has no name); a double-click edits it
            juce::String bn = b.name.empty() ? "#" + juce::String (blk).paddedLeft ('0', 3) : shownName (juce::String (b.name));
            while (bn.isNotEmpty() && PixelFont::textWidth (bn, px) - px > cw - px * 2) bn = bn.dropLastCharacters (1);
            PixelFont::draw (g, bn, x + px, px * 3.0f + PixelFont::textHeight (px) * 2, px, b.name.empty() ? sk.dim : sk.text);
        }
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
            g.setColour (pc (0xff14161a).withAlpha (0.6f));
            g.fillRectList (dashes);
        }
        if (const auto cued = proc.player.cuedSong(); playing && pos == cued.pos)   // (one read: position and NOW / NEXT together)
        {
            // (items 16 + 50) the position a song jump waits for: ringed in the highlight colour, NOW / NEXT above its clips
            g.setColour (sk.hot);
            g.drawRoundedRectangle (juce::Rectangle<float> (x + gapX * 0.5f, hh - gapY, cw - gapX, (float) nT * rowH + gapY * 2), rad + 1.0f, std::max (2.0f, px * 0.9f));
            const juce::String tag = cued.now ? "NOW" : "NEXT";
            const auto chip = juce::Rectangle<float> (x + gapX + px * 0.5f, hh + px * 0.5f, PixelFont::textWidth (tag, px) + px * 2.0f, px * (PixelFont::kCellH + 2.0f));
            g.setColour (sk.bg.withAlpha (0.9f));   // (on a dark chip, so it reads over any clip colour)
            g.fillRoundedRectangle (chip, px);
            PixelFont::draw (g, tag, chip.getX() + px, chip.getY() + px, px, sk.hot);
        }
        if (isCur)
        {
            // the position being edited (or playing): ringed
            g.setColour (sk.text);
            g.drawRoundedRectangle (juce::Rectangle<float> (x + gapX * 0.5f, hh - gapY, cw - gapX, (float) nT * rowH + gapY * 2), rad + 1.0f, std::max (1.5f, px * 0.6f));
            if (playing)
            {
                const float frac = (float) proc.shownPosition().line / (float) lines;
                const float phx = std::round (x + gapX + (cw - gapX * 2) * juce::jlimit (0.0f, 1.0f, frac));
                g.setColour (sk.text);
                g.fillRect (phx, hh, std::max (1.0f, px * 0.5f), (float) nT * rowH);
            }
        }
    }
    // (PF-002) where the dragged highlight would go: a bar between two columns
    if (dragging && ! selecting && dropAt >= 0 && ! (dropAt >= selA && dropAt <= selB + 1))
    {
        // (Beta 3.1) the destination: a bar in the highlight colour with an arrowhead at each end, a dark line each side of
        // it so it shows on any clip colour
        const float w = std::max (3.0f, px * 1.5f);
        const float x = juce::jlimit (0.0f, (float) getWidth() - w, (float) (dropAt - first) * cw - w * 0.5f);
        const float bottom = (float) getHeight() - scrollH();
        g.setColour (sk.bg);
        g.fillRect (x - 1.0f, 0.0f, w + 2.0f, bottom);
        g.setColour (sk.hot);
        g.fillRect (x, 0.0f, w, bottom);
        juce::Path head;
        const float a = px * 3.0f, cx = x + w * 0.5f;
        head.addTriangle (cx - a, 0.0f, cx + a, 0.0f, cx, a * 1.2f);
        head.addTriangle (cx - a, bottom, cx + a, bottom, cx, bottom - a * 1.2f);
        g.fillPath (head);
    }
    // (Beta 3.1) after the last position: a cell that adds a new empty block there
    if (const auto nb = newBlockCell(); ! nb.isEmpty())
    {
        g.setColour (sk.rule);
        g.drawRoundedRectangle (nb.reduced (gapX, gapY), rad, 1.0f);
        const float c = px * 1.5f, t = std::max (1.0f, px * 0.5f);
        g.setColour (sk.dim);
        g.fillRect (nb.getCentreX() - c, nb.getCentreY() - t * 0.5f, c * 2, t);
        g.fillRect (nb.getCentreX() - t * 0.5f, nb.getCentreY() - c, t, c * 2);
    }
    // (Beta 3.1) the scroll bar: where the part shown is in the song; drag it, or click beside it for a page
    if (const auto th = scrollThumb(); ! th.isEmpty())
    {
        g.setColour (sk.stripe);
        g.fillRect (0.0f, (float) getHeight() - scrollH() + px * 0.5f, (float) getWidth(), scrollH() - px * 1.5f);
        g.setColour (scrollDrag ? sk.hot : sk.dim);
        g.fillRoundedRectangle (th, std::min (px, th.getHeight() * 0.5f));
    }
    // a hairline under the strip, between it and the pattern (the keyboard here: in the highlight colour)
    g.setColour (hasKeyboardFocus (false) ? sk.hot : sk.rule);
    g.fillRect (0.0f, (float) getHeight() - 1.0f, (float) getWidth(), 1.0f);
}

void ArrangeLane::mouseDown (const juce::MouseEvent& e)
{
    dragFrom = dropAt = -1; dragging = selecting = pressedInside = false; scrollDrag = false;
    grabKeyboardFocus();
    if ((float) e.y < markerRowTop()) return;   // (POLAR's title row: the keyboard, nothing else)
    // (Beta 3.1) the scroll bar: on the thumb, drag; beside it, a page that way
    if ((float) e.y >= (float) getHeight() - scrollH())
    {
        const auto th = scrollThumb();
        if (th.isEmpty()) return;
        if ((float) e.x < th.getX()) scrollTo (first - visibleColumns());
        else if ((float) e.x > th.getRight()) scrollTo (first + visibleColumns());
        else { scrollDrag = true; scrollGrab = (float) e.x - th.getX(); repaint(); }
        return;
    }
    const int pos = columnAt ((float) e.x);
    if (pos < 0)
    {
        // (Beta 3.1) past the last position: the + cell (or a right-click anywhere there) adds a new empty block at the end
        const int n = (int) proc.song.sequence.size();
        auto add = [this, n] { ops.select (n - 1, n - 1); ops.insertNewBlock(); keepVisible (proc.editorState.seqPos); repaint(); };
        if (e.mods.isPopupMenu()) { ui::showMenu ("AFTER THE LAST POSITION", { { "NEW EMPTY BLOCK AT THE END OF THE SONG", add } }); return; }
        if (newBlockCell().contains (e.position)) add();
        return;
    }
    if (e.mods.isPopupMenu())
    {
        // (PG-005) the same menu as the SEQUENCE list
        ops.showMenu (pos);
        return;
    }
    // (Beta 3.1) a marker made from the highlight: positions highlighted, then a click in the marker row over them
    if ((float) e.y < markerRowH() && ! e.mods.isShiftDown() && ops.hasRange() && pos >= ops.selStart() && pos <= ops.selEnd() && sectionNameAt (ops.selStart()).isEmpty())
    {
        editMarker (ops.selStart(), ops.selEnd());
        return;
    }
    if (e.mods.isShiftDown()) { ops.select (ops.anchor(), pos); changed ({}); return; }   // (shift-click: from the last one clicked to here)
    // (Beta 3.1, owner testing of Beta 3: "dragging blocks to rearrange them does not work and selecting individual blocks is
    // difficult". Beta 3: a drag from a clip highlighted a range - it only moved a clip that was already highlighted - and a
    // click in the header took the whole section.) Now, the same in the SEQUENCE list:
    //   a clip            click: that position alone. Drag: it MOVES (inside a highlight: the whole highlight moves).
    //   the number rows   click: that position alone. Drag: highlights a range.
    //   a marker's name   click: its whole section.
    if ((float) e.y < markerRowH() && markerNameAt ((float) e.x) >= 0)
    {
        // (Production Workflow items 16 + 50) while the song plays: the section's first position, by the click setting
        if (proc.player.isPlaying() && proc.player.getMode() == Player::Mode::Song && onPlayingPick && onPlayingPick (markerNameAt ((float) e.x))) { repaint(); return; }
        ops.selectSection (markerNameAt ((float) e.x));
        changed ({});
        return;
    }
    const bool inside = ops.hasRange() && pos >= ops.selStart() && pos <= ops.selEnd();
    if ((float) e.y < headerH())
    {
        ops.select (pos, pos);
        if (onPick) onPick (pos);
        changed ({});
        dragFrom = pos; selecting = true;
        return;
    }
    if (inside) { dragFrom = pos; pressedInside = true; return; }   // (the highlight: a drag moves all of it; a click picks this one)
    ops.select (pos, pos);   // (any highlight elsewhere is dropped: this position alone)
    if (onPick) onPick (pos);
    changed ({});
    dragFrom = pos;   // (a drag from here moves this position)
}

void ArrangeLane::mouseDrag (const juce::MouseEvent& e)
{
    if (scrollDrag)
    {
        const int n = (int) proc.song.sequence.size() + 1, vis = visibleColumns();
        const auto th = scrollThumb();
        const float span = (float) getWidth() - 2.0f * x0() - th.getWidth();
        if (span > 0) scrollTo (juce::roundToInt (((float) e.x - x0() - scrollGrab) / span * (float) std::max (1, n - vis)));
        return;
    }
    if (dragFrom < 0) return;
    if (! dragging && e.getDistanceFromDragStart() < 6) return;
    dragging = true;
    lastDragX = (float) e.x;
    // (Beta 3.1) near or past an edge: the strip scrolls at a steady pace for as long as the pointer is held there (it used to
    // move one column for each mouse movement, so it stopped whenever the hand did)
    const float zone = colW() * 0.5f;
    const float over = lastDragX < zone ? lastDragX - zone : (lastDragX > (float) getWidth() - zone ? lastDragX - ((float) getWidth() - zone) : 0.0f);
    edgeScroll.onStep = [this] (int dir) { const int was = first; scrollTo (first + dir); if (first != was) placeDrag(); };
    edgeScroll.update (over, colW() * 0.6f);   // (PG-017: full speed further out than before - 3.6 columns, was 2.1 - so it builds up gently)
    placeDrag();
}

// where the drag is now: the range being highlighted, or where the moved positions would go
void ArrangeLane::placeDrag()
{
    const int n = (int) proc.song.sequence.size();
    const float x = juce::jlimit (0.0f, (float) getWidth() - 1.0f, lastDragX - x0());
    if (selecting)
    {
        const int pos = juce::jlimit (0, n - 1, first + (int) (x / colW()));
        if (pos != proc.editorState.seqPos || ! ops.hasRange()) { ops.select (dragFrom, pos); changed ({}); }
        return;
    }
    const int d = juce::jlimit (0, n, first + juce::roundToInt (x / colW()));
    if (d != dropAt)
    {
        dropAt = d;
        const int a = ops.selStart(), b = ops.selEnd();
        const bool stays = d >= a && d <= b + 1;   // (dropped on itself: nothing moves)
        const auto what = a == b ? "POSITION " + juce::String (a).paddedLeft ('0', 3) : "POSITIONS " + juce::String (a).paddedLeft ('0', 3) + "-" + juce::String (b).paddedLeft ('0', 3);
        if (onChanged) onChanged (stays ? what + ": LET GO HERE TO LEAVE IT WHERE IT IS" : "MOVING " + what + (d >= n ? juce::String (" TO THE END OF THE SONG") : " TO BEFORE POSITION " + juce::String (d).paddedLeft ('0', 3)) + " - LET GO TO DROP");
    }
    repaint();
}

void ArrangeLane::mouseUp (const juce::MouseEvent& e)
{
    edgeScroll.stop();
    if (scrollDrag) { scrollDrag = false; repaint(); return; }
    const bool wasDrag = dragging, wasSelecting = selecting;
    const int drop = dropAt, from = dragFrom;
    dragging = selecting = false; dragFrom = dropAt = -1;
    if (wasDrag && ! wasSelecting && drop >= 0)
    {
        if (drop >= ops.selStart() && drop <= ops.selEnd() + 1) { changed ("NOT MOVED"); pressedInside = false; return; }   // (dropped on itself)
        ops.moveTo (drop); pressedInside = false; repaint(); return;
    }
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
    const int pos = columnAt ((float) e.x);
    if (pos < 0 || (float) e.y >= (float) getHeight() - scrollH() || (float) e.y < markerRowTop()) return;
    if ((float) e.y < markerRowH())
    {
        // (PG-003, corrected in Beta 3.1) on a marker's name: that name is edited. Anywhere else in the marker row: a NEW
        // marker starting at the position clicked. (Beta 3 went to the name of the section the position was in - the
        // previous marker - instead of making one here.)
        const int named = markerNameAt ((float) e.x);
        if (named >= 0) editMarker (named, -1); else editMarker (pos, -1);
        return;
    }
    renameBlockAt (pos);   // (the position number, the block's name, or a clip: the block's name, where it stands)
}

// the marker whose drawn name is under x (-1: none)
int ArrangeLane::markerNameAt (float x) const
{
    const float px = Theme::px;
    for (const auto& s : proc.song.sections)
    {
        if (s.pos < first || s.name.empty()) continue;
        const float from = x0() + (float) (s.pos - first) * colW();
        const float w = polar() ? colW() : std::max (colW(), PixelFont::textWidth (shownName (juce::String (s.name)), px) + px * 2);
        if (x >= from && x < from + w) return s.pos;
    }
    return -1;
}

void ArrangeLane::renameBlockAt (int pos)
{
    const int n = (int) proc.song.sequence.size();
    if (pos < first || pos >= n) return;
    const int blk = proc.song.safeBlock (proc.song.sequence[(size_t) pos]);
    const float px = Theme::px;
    const float x = x0() + (float) (pos - first) * colW();
    const float w = std::min (std::max (colW() * 2.5f, PixelFont::textWidth ("000000000000", px)), std::max (colW(), (float) getWidth() - x));
    const auto area = polar() ? juce::Rectangle<float> (std::min (x, (float) getWidth() - w), markerRowTop() + modern::live().s (38), w, modern::live().s (24)).getSmallestIntegerContainer() : juce::Rectangle<float> (std::min (x, (float) getWidth() - w), px * 2.0f + PixelFont::textHeight (px) * 2, w, PixelFont::textHeight (px) + px * 2.0f).getSmallestIntegerContainer();
    juce::Component::SafePointer<ArrangeLane> safe (this);
    openInlineEdit (nameEdit, *this, area, juce::String (proc.song.blocks[(size_t) blk].name).trim(), 24, [safe, blk] (const juce::String& typed)
    {
        if (safe == nullptr) return;
        const juce::String was (safe->proc.song.blocks[(size_t) blk].name);
        setBlockName (safe->proc, blk, typed);
        const juce::String now (safe->proc.song.blocks[(size_t) blk].name);
        const auto num = juce::String (blk).paddedLeft ('0', 3);
        safe->changed (now == was ? juce::String() : now.isEmpty() ? "BLOCK " + num + ": NO NAME" : "BLOCK " + num + " IS \"" + now + "\" (EVERY POSITION THAT PLAYS IT SHOWS THE NAME)");
        if (safe->returnFocus) safe->returnFocus();
    });
}

void ArrangeLane::renameSectionAt (int pos)
{
    // (kept for the menu and for tests: the section this position is in; none: a new one here)
    int start = -1;
    for (const auto& s : proc.song.sections) if (s.pos <= pos && s.pos > start) start = s.pos;
    editMarker (start < 0 ? pos : start, -1);
}

// A marker's name in a box where it stands. `start`: where the marker starts (one already there is renamed; none: a new
// one). `end` >= start: the marker was made from a highlight start..end - the positions after it go back to the marker they
// were in before (so the new marker covers the highlight, not the rest of the song).
void ArrangeLane::editMarker (int start, int end)
{
    const int n = (int) proc.song.sequence.size();
    if (start < 0 || start >= n) return;
    const bool fresh = sectionNameAt (start).isEmpty();
    juce::String before;   // (the marker the highlight was inside)
    { int at = -1; for (const auto& s : proc.song.sections) if (s.pos < start && s.pos > at) { at = s.pos; before = juce::String (s.name); } }
    if (start < first) { first = start; repaint(); }
    int span = 1;
    while (start + span < n && sectionNameAt (start + span).isEmpty()) ++span;
    if (end >= start) span = end - start + 1;
    const float px = Theme::px;
    const float x = x0() + (float) (start - first) * colW();
    const float w = juce::jlimit (colW() * 2.0f, std::max (colW() * 2.0f, (float) getWidth() - x), (float) span * colW());
    const auto area = polar() ? juce::Rectangle<float> (x, markerRowTop(), w, modern::live().s (24)).getSmallestIntegerContainer() : juce::Rectangle<float> (x, 0.0f, w, PixelFont::textHeight (px) + px * 2.0f).getSmallestIntegerContainer();
    juce::Component::SafePointer<ArrangeLane> safe (this);
    openInlineEdit (nameEdit, *this, area, fresh ? juce::String() : sectionNameAt (start), 16, [safe, start, fresh, end, before] (const juce::String& typed)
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
            msg = "MARKER \"" + typed + "\" STARTS AT POSITION " + juce::String (start).paddedLeft ('0', 3);
            // (made from a highlight inside another marker: that marker carries on after the highlight)
            if (fresh && end >= start && end + 1 < (int) proc.song.sequence.size() && before.isNotEmpty() && sectionAt (secs, end + 1) < 0)
            {
                secs.push_back ({ end + 1, before.toStdString() });
                msg << " AND RUNS TO " << juce::String (end).paddedLeft ('0', 3);
            }
        }
        tidySections (secs, (int) proc.song.sequence.size());
        proc.history.structure (fresh ? "NEW MARKER" : "MARKER NAME");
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
    // (PB-002, Beta 3.1) as in the SEQUENCE list: Delete / Backspace take the highlighted position(s) out of the song -
    // positions only, never a block, never a note in the pattern
    if (del && ! m.isShiftDown() && ! m.isAltDown())
    {
        const int before = (int) proc.song.sequence.size();
        ops.remove();
        const int gone = before - (int) proc.song.sequence.size();
        if (gone > 0) changed (juce::String (gone) + (gone == 1 ? " POSITION" : " POSITIONS") + " TAKEN OUT OF THE SONG - THE BLOCK ITSELF IS KEPT (UNDO PUTS IT BACK)");
        return true;
    }
    // (Beta 3.1) Home / End: the first / last position; Page Up / Down: a screenful along
    if (! m.isCommandDown() && ! m.isAltDown() && (code == juce::KeyPress::homeKey || code == juce::KeyPress::endKey || code == juce::KeyPress::pageUpKey || code == juce::KeyPress::pageDownKey))
    {
        const int vis = visibleColumns(), at = proc.editorState.seqPos;
        const int c = juce::jlimit (0, n - 1, code == juce::KeyPress::homeKey ? 0 : code == juce::KeyPress::endKey ? n - 1 : at + (code == juce::KeyPress::pageUpKey ? -vis : vis));
        ops.select (m.isShiftDown() ? ops.anchor() : c, c);
        keepVisible (c);
        changed ({});
        return true;
    }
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
    if (! m.isAnyModifierKeyDown() && (code == juce::KeyPress::escapeKey || code == juce::KeyPress::returnKey)) { if (toPage) toPage(); return true; }
    return false;   // (the window's own keys - play, undo, save - still work; nothing goes on to the pattern)
}

void ArrangeLane::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    // (PG-017) It moved two columns for every wheel event, whatever its size: a trackpad or Magic Mouse sends dozens a
    // swipe (and more as it coasts), so the song flew past. Now: a column per wheel notch; a trackpad, a column per
    // finger movement of about a column's width; no coasting; at most two columns for any one event. Up / down and
    // left / right both move along the song, one gesture on one axis.
    wheel.stepsPerUnit = juce::jlimit (2.0f, 8.0f, 512.0f / std::max (1.0f, colW()));   // (a unit: 512 points; the strip follows the fingers)
    if (const int n = wheel (w); n != 0) scrollTo (first + n);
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
        const auto ink = lit > 0.5f ? pc (0xff14161a) : (used ? P.ink : P.faint);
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
