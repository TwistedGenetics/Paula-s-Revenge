// Twisted Tracker - (PW.15) LOAD, as the owner's approved picture has it (docs/design/approved-load-screen-2026-12-31): NEW SONG and BROWSE FILES, the ten songs last opened or saved with the
// latest first, CANCEL and OPEN SONG. A double click (or RETURN) opens one; one that isn't where it was says so and isn't tried. Playing goes on under it.
#pragma once

#include "Widgets.h"
#include "LogoMark.h"
#include "modern/ModernTheme.h"
#include "modern/PolarPaint.h"

namespace prv::ui
{
class LoadPanel : public juce::Component
{
public:
    LoadPanel()
    {
        setWantsKeyboardFocus (true); setAlwaysOnTop (true); getProperties().set ("prvModern", true); setVisible (false);
        for (auto* b : { &newKey, &browseKey, &cancelKey, &openKey }) { b->owner = this; b->setWantsKeyboardFocus (false); addAndMakeVisible (*b); }
        newKey.small = "Start an empty project"; browseKey.small = "Open an existing song"; newKey.lit = openKey.lit = true;
        newKey.onClick = [this] { close(); if (onNew) onNew(); };
        browseKey.onClick = [this] { close(); if (onBrowse) onBrowse(); };
        cancelKey.onClick = [this] { close(); };
        openKey.onClick = [this] { open (picked); };
    }
    std::function<void (const juce::File&)> onOpen;
    std::function<void()> onNew, onBrowse;
    struct Row { juce::File file; bool there = false; juce::String when, folder; };
    struct Recent { juce::File file; juce::Time opened; };

    void show (juce::Component& parent, const std::vector<Recent>& recent)
    {
        rows.clear(); picked = -1; said = {};
        for (const auto& p : recent)
        {
            Row r; r.file = p.file; r.there = p.file.existsAsFile(); r.when = r.there ? whenText (p.opened, juce::Time::getCurrentTime()) : juce::String ("NOT FOUND");
            const auto d = p.file.getParentDirectory(), up = d.getParentDirectory(); r.folder = up != d && up.getFileName().isNotEmpty() ? up.getFileName() + " / " + d.getFileName() : d.getFileName();
            if (picked < 0 && r.there) picked = (int) rows.size();
            rows.push_back (r);
        }
        if (getParentComponent() != &parent) parent.addChildComponent (this);
        setBounds (parent.getLocalBounds()); setVisible (true); toFront (false); build(); grabKeyboardFocus();
    }
    static juce::String whenText (juce::Time t, juce::Time now)
    {
        auto day = [] (juce::Time x) { return juce::Time (x.getYear(), x.getMonth(), x.getDayOfMonth(), 12, 0); };
        const auto days = juce::roundToInt ((day (now) - day (t)).inDays());
        return days == 0 ? "Today, " + t.formatted ("%H:%M") : days == 1 ? juce::String ("Yesterday") : juce::String (t.getDayOfMonth()) + " " + t.getMonthName (true) + (t.getYear() == now.getYear() || (days > 0 && days < 180) ? juce::String() : " " + juce::String (t.getYear()));
    }
    void close() { rows.clear(); areas.clear(); setVisible (false); }
    const std::vector<Row>& shownRows() const { return rows; }
    juce::Rectangle<float> rowArea (int k) const { return k >= 0 && k < (int) areas.size() ? areas[(size_t) k] : juce::Rectangle<float>(); }
    int  selected() const { return picked; }
    void select (int k) { if (k < 0 || k >= (int) rows.size()) return; picked = k; said = {}; build(); }
    void open (int k)
    {
        if (k < 0 || k >= (int) rows.size()) return;
        const auto f = rows[(size_t) k].file;
        if (! f.existsAsFile()) { rows[(size_t) k].there = false; rows[(size_t) k].when = "NOT FOUND"; picked = k; said = "It isn't there any more: moved, renamed, deleted, or on a drive that isn't connected. BROWSE FILES finds it where it is now."; build(); return; }
        close(); if (onOpen) onOpen (f);
    }
    juce::Button* key (const juce::String& t) { for (auto* b : { &newKey, &browseKey, &cancelKey, &openKey }) if (b->getName() == t) return b; return nullptr; }
    juce::Rectangle<int> panel() const { return box.toNearestInt(); }
    const juce::String& message() const { return said; }
    void pretend() { static const char* const w[] = { "Today, 21:37", "Today, 20:12", "Yesterday", "NOT FOUND", "28 Dec", "27 Dec" }; for (size_t i = 0; i < rows.size() && i < 6; ++i) { rows[i].there = i != 3; rows[i].when = w[i]; } picked = 0; build(); }   // (the manual's picture)

    void paint (juce::Graphics& g) override
    {
        g.fillAll (pc (0xb8080b0f));
        const auto cyan = pc (0xff6fcbe6), line = pc (0xff33444f), quiet = pc (0xff9aa6b0);
        g.setColour (pc (0xff0d1115)); g.fillRoundedRectangle (box, u * 6); g.setColour (line); g.drawRoundedRectangle (box.reduced (0.5f), u * 6, 1.0f);
        const auto at = [this] (float x, float y, float w, float h) { return juce::Rectangle<float> (box.getX() + x * u, box.getY() + y * u, w * u, h * u); };
        // the mark and the name, as the header's; where this is
        g.setColour (cyan); g.strokePath (LogoMark::outline (at (4, 0, 100, 46), u * 0.8f), juce::PathStrokeType (u * 1.6f, juce::PathStrokeType::mitered));
        words (g, "TWISTED TRACKER", at (39, 0, 400, 47), 27, cyan, false, 0.06f); words (g, "PROJECTS", at (500, 0, 212, 47), 19, quiet, true, 0.04f);
        g.setColour (line); g.fillRect (at (16, 56, 696, 1));
        const auto list = at (16, 172, 696, 681); g.setColour (line); g.drawRoundedRectangle (list, u * 5, 1.0f);
        words (g, "RECENT SONGS", at (26, 176, 400, 38), 30, cyan, false); words (g, "LAST OPENED", at (400, 176, 303, 38), 19, quiet, true);
        g.setColour (line); g.fillRect (at (26, 218, 677, 1));
        if (rows.empty()) words (g, "Nothing opened or saved yet. BROWSE FILES finds a song or a module.", at (36, 232, 660, 57), 21, quiet, false);
        for (size_t i = 0; i < rows.size(); ++i)
        {
            const auto& w = rows[i]; auto a = areas[i]; const bool on = (int) i == picked;
            g.setColour (on ? pc (0xff1f3a47) : i % 2 == 0 ? pc (0xff171f26) : pc (0xff1c232b)); g.fillRoundedRectangle (a, u * 5);
            g.setColour (on ? cyan : pc (0xff28323b)); g.drawRoundedRectangle (a.reduced (0.5f), u * 5, on ? std::max (1.0f, u * 1.2f) : 1.0f);
            // a small waveform: a song
            { g.setColour (on ? cyan : pc (0xff71808c)); static const float hs[] = { 4, 10, 5, 8, 4 }; for (int k = 0; k < 5; ++k) g.fillRoundedRectangle (juce::Rectangle<float> (u * 1.7f, hs[k] * u).withCentre ({ a.getX() + u * (12.0f + 3.1f * (float) k), a.getCentreY() }), u * 0.8f); }
            auto t = a.withTrimmedLeft (u * 35).withTrimmedRight (u * 10); const auto date = t.removeFromRight (u * 140); t.removeFromRight (u * 8);
            words (g, w.when, date, 19, w.there ? pc (0xffa3afb9) : pc (0xfff3c06b), true);
            words (g, w.file.getFileNameWithoutExtension().toUpperCase(), t.removeFromTop (t.getHeight() * 0.54f).withTrimmedTop (u * 5), 23, w.there ? pc (0xffe6eef5) : quiet, false);
            words (g, w.folder, t.withTrimmedBottom (u * 5), 19, w.there ? pc (0xff8fa3b1) : pc (0xff71808c), false);
        }
        if (said.isNotEmpty()) { g.setColour (pc (0xfff3c06b)); g.setFont (font (18)); g.drawFittedText (said, at (18, 860, 436, 54).toNearestInt(), juce::Justification::centredLeft, 3, 0.85f); }
    }
    void resized() override { if (isVisible()) build(); }
    void mouseDown (const juce::MouseEvent& e) override { grabKeyboardFocus(); select (at (e)); }
    void mouseDoubleClick (const juce::MouseEvent& e) override { open (at (e)); }
    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey) close();
        else if (k == juce::KeyPress::returnKey) open (picked);
        else if (k == juce::KeyPress::upKey) select (std::max (0, picked - 1));
        else if (k == juce::KeyPress::downKey) select (std::min ((int) rows.size() - 1, picked + 1));
        else return false;   // (Space, the transport keys: playing goes on being yours)
        return true;
    }

private:
    enum class Icon { None, New, Folder };
    struct Key : juce::Button
    {
        Key (const juce::String& n, Icon i) : juce::Button (n), icon (i) {}
        LoadPanel* owner = nullptr; juce::String small; Icon icon; bool lit = false;
        void paintButton (juce::Graphics& g, bool over, bool down) override
        {
            const auto r = getLocalBounds().toFloat(); const float u = owner->u; const auto cyan = pc (0xff6fcbe6); const float dim = isEnabled() ? 1.0f : 0.4f;
            auto back = lit ? (small.isNotEmpty() ? pc (0xff1f3a47) : pc (0xff264b5d)) : small.isNotEmpty() ? pc (0xff232c36) : pc (0xff29323d); if (over && isEnabled()) back = back.brighter (0.12f); if (down) back = back.darker (0.15f);
            g.setColour (back.withMultipliedAlpha (dim)); g.fillRoundedRectangle (r, u * 5); g.setColour ((lit ? cyan : pc (0xff43525f)).withMultipliedAlpha (dim)); g.drawRoundedRectangle (r.reduced (0.5f), u * 5, lit ? std::max (1.0f, u * 1.2f) : 1.0f);
            const auto ink = pc (0xffe6eef5).withMultipliedAlpha (dim);
            if (small.isEmpty()) { owner->words (g, getName(), r.reduced (u * 6, 0), 22, ink, false, 0.0f, juce::Justification::centred); return; }
            // (drawn for a 24-unit square)
            juce::Path p; if (icon == Icon::New) { p.startNewSubPath (15, 3); p.lineTo (9, 3); p.lineTo (4, 8); p.lineTo (4, 19); p.quadraticTo (4, 21, 6, 21); p.lineTo (10, 21); p.startNewSubPath (9, 3); p.lineTo (9, 8); p.lineTo (4, 8); p.startNewSubPath (15, 3); p.quadraticTo (20, 3, 20, 6); p.lineTo (20, 10); p.startNewSubPath (17, 14); p.lineTo (17, 22); p.startNewSubPath (13, 18); p.lineTo (21, 18); }
            else { p.startNewSubPath (3, 18); p.lineTo (3, 6); p.quadraticTo (3, 4, 5, 4); p.lineTo (9, 4); p.lineTo (11, 7); p.lineTo (18, 7); p.quadraticTo (20, 7, 20, 9); p.lineTo (20, 11); p.startNewSubPath (3, 18); p.lineTo (6, 11); p.lineTo (23, 11); p.lineTo (20, 18); p.quadraticTo (19.5f, 20, 18, 20); p.lineTo (5, 20); p.quadraticTo (3, 20, 3, 18); }
            g.setColour (cyan); g.strokePath (p, juce::PathStrokeType (1.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), juce::AffineTransform::scale (u * 0.95f).translated (u * 16, u * 17));
            owner->words (g, getName(), { u * 46, u * 10, r.getWidth() - u * 54, u * 40 }, 36, ink, false); owner->words (g, small, { u * 18, u * 47, r.getWidth() - u * 26, u * 24 }, 20, pc (0xffb8c6d0), false);
        }
    };
    Key newKey { "NEW SONG", Icon::New }, browseKey { "BROWSE FILES", Icon::Folder }, cancelKey { "CANCEL", Icon::None }, openKey { "OPEN SONG", Icon::None };
    std::vector<Row> rows; std::vector<juce::Rectangle<float>> areas; juce::Rectangle<float> box; juce::String said; int picked = -1; float u = 1.0f;
    int at (const juce::MouseEvent& e) const { for (size_t i = 0; i < areas.size(); ++i) if (areas[i].contains (e.position)) return (int) i; return -1; }
    juce::Font font (float h) const { const auto& T = modern::live(); return T.label (h * u / T.scale); }
    void words (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, float h, juce::Colour c, bool right, float spread = 0.0f, juce::Justification j = juce::Justification::centredLeft) const
    {
        auto f = font (h).withExtraKerningFactor (spread); const float w = juce::GlyphArrangement::getStringWidth (f, t); if (w > r.getWidth() && w > 0) f = f.withHeight (f.getHeight() * std::max (0.8f, r.getWidth() / w));
        g.setColour (c); g.setFont (f); g.drawText (t, r, right ? juce::Justification (juce::Justification::centredRight) : j, true);
    }
    void build()
    {
        // (the picture's own sizes, 728 x 926, at the window's scale; smaller where the window is lower)
        u = std::min ({ modern::live().scale, ((float) getHeight() - 8.0f) / 926.0f, ((float) getWidth() - 16.0f) / 728.0f });
        box = juce::Rectangle<float> (728 * u, 926 * u).withCentre (getLocalBounds().toFloat().getCentre()); areas.clear();
        const auto put = [this] (float x, float y, float w, float h) { return juce::Rectangle<float> (box.getX() + x * u, box.getY() + y * u, w * u, h * u); };
        for (size_t i = 0; i < rows.size() && i < 10; ++i) areas.push_back (put (26, 231.5f + 61.6f * (float) i, 677, 57.5f));
        newKey.setBounds (put (16, 77, 344, 83).toNearestInt()); browseKey.setBounds (put (368, 77, 344, 83).toNearestInt()); cancelKey.setBounds (put (466, 865, 106, 45).toNearestInt()); openKey.setBounds (put (580, 865, 132, 45).toNearestInt());
        openKey.setEnabled (picked >= 0 && picked < (int) rows.size() && rows[(size_t) picked].there); repaint();
    }
};
} // namespace prv::ui
