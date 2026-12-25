// Twisted Tracker - (PW-WP3) a page or a dialogue laid out as words, plates, state boxes and keys: built again whenever what it says changes.
// Sizes are the design's (1440 x 940) times the window's scale, so nothing is cut at the smaller sizes. Used by STORAGE, its dialogues and
// the NOTES comparison (the approved prototype: docs/design/production-workflow/PW11_storage_cloud_notes/poc).
#pragma once

#include <JuceHeader.h>
#include "Widgets.h"
#include "DockField.h"
#include "modern/ModernTheme.h"

namespace prv::ui
{
namespace boardcol
{
    const juce::Colour text { 0xffe6eef5 }, soft { 0xffb8c6d4 }, cyan { 0xff39c8f4 }, amber { 0xfff3c06b }, red { 0xfff28b82 }, green { 0xff74dba6 }, back { 0xff13171e };
}
class Board
{
public:
    enum class Tone { Good, Plain, Warn, Bad };
    explicit Board (juce::Component& c) : owner (c) {}
    void clear() { keys.clear(); words.clear(); plates.clear(); chips.clear(); bars.clear(); }
    float S (float v) const { return v * modern::live().scale; }

    static float widthOf (const juce::String& t, float h) { return juce::GlyphArrangement::getStringWidth (modern::live().label (h / modern::live().scale), t); }
    // words: one line (lines 1: made smaller rather than cut) or wrapped over several
    void text (const juce::String& t, juce::Rectangle<float> r, float h, juce::Colour c = boardcol::text, int lines = 1, juce::Justification j = juce::Justification::centredLeft)
    { words.push_back ({ t, r, S (h), c, j, lines, 1.0f }); auto& w = words.back(); for (float k : { 1.16f, 1.08f }) if (fitsAt (w, k)) { w.k = k; break; } }   // (as large as its place allows: the owner's preference)
    void plate (juce::Rectangle<float> r, const juce::String& title = {}, const juce::String& small = {}, bool warn = false) { plates.push_back ({ r, title, small, warn }); }
    void chip (juce::Rectangle<float> r, const juce::String& t, Tone tone) { chips.push_back ({ r, t, tone }); }
    void bar (juce::Rectangle<float> r, double part) { bars.push_back ({ r, part }); }
    static constexpr float kTitleH = 34.0f;

    enum class Look { Normal, On, Main };
    PixButton& key (const juce::String& t, juce::Rectangle<float> r, std::function<void()> fn, Look look = Look::Normal, bool enabled = true)
    {
        auto b = std::make_unique<PixButton> (t, true);
        b->setName (t);
        b->setClickingTogglesState (false);
        b->setToggleState (look != Look::Normal, juce::dontSendNotification);
        b->setEnabled (enabled);
        b->setWantsKeyboardFocus (false);
        b->getProperties().set ("prvModern", true);
        b->getProperties().set ("prvKind", (int) modern::KeyKind::Secondary);
        b->getProperties().set ("prvMain", look == Look::Main);
        // (after the click: what it does may build this board again, and with it this key)
        juce::Component::SafePointer<juce::Component> safe (&owner);
        b->onClick = [safe, fn] { juce::MessageManager::callAsync ([safe, fn] { if (safe != nullptr && fn) fn(); }); };
        b->setBounds (r.toNearestInt());
        fitKeyText (*b, 0.6f);
        owner.addAndMakeVisible (*b);
        keys.push_back (std::move (b));
        return *keys.back();
    }
    // a row of keys from the left; returns what is left of r
    float keyWidth (const juce::String& t, float h) const { return widthOf (t, h * 0.6f) * 1.08f + S (30); }
    PixButton* find (const juce::String& t, int which = 0) const { for (const auto& k : keys) if (k->getButtonText() == t && which-- == 0) return k.get(); return nullptr; }
    int count (const juce::String& t) const { int n = 0; for (const auto& k : keys) n += k->getButtonText() == t; return n; }
    juce::String allText() const   // (tests: every word on it)
    {
        juce::StringArray a;
        for (const auto& p : plates) { a.add (p.title); a.add (p.small); }
        for (const auto& w : words) a.add (w.t);
        for (const auto& c : chips) a.add (c.t);
        return a.joinIntoString ("\n");
    }
    // (tests: words that had to be made much smaller than asked, or that don't fit their box)
    juce::StringArray tooTight() const
    {
        juce::StringArray bad;
        for (const auto& w : words)
        {
            if (w.t.isEmpty()) continue;
            if (w.lines <= 1) { if (widthOf (w.t, w.h) > w.r.getWidth() * 1.35f) bad.add (w.t); continue; }
            juce::AttributedString a; a.append (w.t, modern::live().label (w.h / modern::live().scale)); juce::TextLayout l; l.createLayout (a, w.r.getWidth());
            if (l.getHeight() > w.r.getHeight() * 1.12f) bad.add (w.t);
        }
        for (const auto& k : keys) if (! owner.getLocalBounds().contains (k->getBounds())) bad.add ("KEY " + k->getButtonText());
        return bad;
    }

    void paint (juce::Graphics& g) const
    {
        namespace M = modern; const auto& T = M::live();
        for (const auto& p : plates)
        {
            g.setGradientFill (juce::ColourGradient (p.warn ? juce::Colour (0xff31270f) : juce::Colour (0xff222933), p.r.getX(), p.r.getY(), p.warn ? juce::Colour (0xff2a210c) : juce::Colour (0xff1a2029), p.r.getX(), p.r.getBottom(), false));
            g.fillRoundedRectangle (p.r, S (5));
            g.setColour (p.warn ? juce::Colour (0xffa57c32) : juce::Colour (0xff35707f));
            g.drawRoundedRectangle (p.r.reduced (0.5f), S (5), 1.0f);
            if (p.title.isEmpty()) continue;
            auto t = p.r.withHeight (S (kTitleH)).reduced (1.0f);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff303a47), 0, t.getY(), juce::Colour (0xff25303c), 0, t.getBottom(), false));
            g.fillRoundedRectangle (t, S (4));
            t = t.reduced (S (12), 0);
            const float h = S (19), w = widthOf (p.title, h) * 1.04f + S (14);
            M::paint::text (g, p.title, t.removeFromLeft (w), T.label (h / T.scale), boardcol::cyan, juce::Justification::centredLeft);
            fit (g, p.small, t, S (16), boardcol::soft, juce::Justification::centredLeft);
        }
        for (const auto& b : bars)
        {
            g.setColour (juce::Colour (0xff0f141a)); g.fillRoundedRectangle (b.r, S (3));
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff5fd6ff), 0, b.r.getY(), juce::Colour (0xff1b82ad), 0, b.r.getBottom(), false));
            g.fillRoundedRectangle (b.r.withWidth (b.r.getWidth() * (float) juce::jlimit (0.0, 1.0, b.part)), S (3));
            g.setColour (juce::Colour (0xff42525f)); g.drawRoundedRectangle (b.r.reduced (0.5f), S (3), 1.0f);
        }
        for (const auto& c : chips)
        {
            static const juce::Colour f[] = { juce::Colour (0xff17302b), juce::Colour (0xff1b222c), juce::Colour (0xff392c14), juce::Colour (0xff3c1c1c) }, e[] = { juce::Colour (0xff3d5a56), juce::Colour (0xff445261), juce::Colour (0xff86662c), juce::Colour (0xff8b4744) },
                                      t[] = { juce::Colour (0xff9ff0c8), juce::Colour (0xffc5d1dd), juce::Colour (0xffffd58d), juce::Colour (0xffffb4ad) };
            const int k = (int) c.tone;
            g.setColour (f[k]); g.fillRoundedRectangle (c.r, S (3)); g.setColour (e[k]); g.drawRoundedRectangle (c.r.reduced (0.5f), S (3), 1.0f);
            fit (g, c.t, c.r.reduced (S (4), 0), S (16), t[k], juce::Justification::centred);
        }
        for (const auto& w : words)
        {
            if (w.lines <= 1) { fit (g, w.t, w.r, w.h * w.k, w.c, w.j); continue; }
            juce::AttributedString a; a.append (w.t, T.label (w.h * w.k / T.scale), w.c); a.setJustification (w.j); a.setWordWrap (juce::AttributedString::byWord); a.draw (g, w.r);
        }
    }

private:
    struct Word { juce::String t; juce::Rectangle<float> r; float h; juce::Colour c; juce::Justification j; int lines; float k; };
    static bool fitsAt (const Word& w, float k)
    {
        if (w.lines <= 1) return widthOf (w.t, w.h * k) <= w.r.getWidth() && w.h * k <= w.r.getHeight() * 1.1f;
        juce::AttributedString a; a.append (w.t, modern::live().label (w.h * k / modern::live().scale)); juce::TextLayout l; l.createLayout (a, w.r.getWidth());
        return l.getHeight() <= w.r.getHeight();
    }
    struct Plate { juce::Rectangle<float> r; juce::String title, small; bool warn; };
    struct Chip { juce::Rectangle<float> r; juce::String t; Tone tone; };
    struct Bar { juce::Rectangle<float> r; double part; };
    static void fit (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, float h, juce::Colour c, juce::Justification j)
    {
        const float w = widthOf (t, h);
        if (w > r.getWidth() && w > 0) h = std::max (h * 0.7f, h * r.getWidth() / w);
        g.setColour (c); g.setFont (modern::live().label (h / modern::live().scale));
        g.drawText (t, r, j, true);
    }
    juce::Component& owner;
    std::vector<std::unique_ptr<PixButton>> keys;
    std::vector<Word> words;
    std::vector<Plate> plates;
    std::vector<Chip> chips;
    std::vector<Bar> bars;
};
} // namespace prv::ui
