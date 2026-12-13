// Paula's Revenge - (Test Build 6, WP8 / D7) the TREMOLO GATE's step editor (see GateStepEditor.h)
#include "GateStepEditor.h"
#include "Widgets.h"
#include "ChoiceBox.h"
#include "modern/ModernTheme.h"

namespace prv::ui
{
GateStepEditor::GateStepEditor()
{
    setWantsKeyboardFocus (false);
    setMouseClickGrabsKeyboardFocus (false);
}

void GateStepEditor::show (const FxSlot& s)
{
    const uint32_t b = gatePattern (s.p);
    const int c = gateStepCount (s.p), m = gateMode (s.p);
    if (b == bits && c == count && m == mode) return;
    bits = b; count = c; mode = m;
    repaint();
}

void GateStepEditor::tick (int step, bool playing)
{
    if (step == live && playing == livePlaying) return;
    live = step; livePlaying = playing;
    repaint();
}

juce::Rectangle<float> GateStepEditor::cells() const
{
    const float px = Theme::px;
    return getLocalBounds().toFloat().reduced (px * 2.0f, px * 1.5f).withTrimmedLeft (px * 26.0f);   // (its name on the left)
}

int GateStepEditor::stepAt (juce::Point<float> p) const
{
    const auto a = cells();
    if (! a.contains (p) || count <= 0) return -1;
    return juce::jlimit (0, count - 1, (int) ((p.x - a.getX()) / (a.getWidth() / (float) count)));
}

void GateStepEditor::setStepOpen (int step, bool open, bool merge)
{
    if (step < 0 || step >= count) return;
    const uint32_t want = open ? (bits | (1u << step)) : (bits & ~(1u << step));
    if (want == bits && merge) return;
    bits = want;
    if (onEdit) onEdit ("GATE STEP " + juce::String (step + 1) + (open ? " OPEN" : " SHUT"), merge, [step, open] (FxSlot& s)
    {
        uint32_t b = gatePattern (s.p);
        b = open ? (b | (1u << step)) : (b & ~(1u << step));
        setGatePattern (s.p, b);
    });
    repaint();
}

void GateStepEditor::setPattern (uint32_t b, const juce::String& label)
{
    bits = b;
    if (onEdit) onEdit (label, false, [b] (FxSlot& s) { setGatePattern (s.p, b); });
    repaint();
}

void GateStepEditor::copy()
{
    clipboard() = bits; clipboardFull() = true;
    if (onStatus) onStatus ("GATE STEPS COPIED");
}

bool GateStepEditor::paste()
{
    if (! clipboardFull()) return false;
    setPattern (clipboard(), "GATE STEPS PASTED");
    return true;
}

void GateStepEditor::showMenu()
{
    juce::Component::SafePointer<GateStepEditor> safe (this);
    const int n = count;
    const uint32_t mask = n >= 32 ? 0xFFFFFFFFu : ((1u << n) - 1u);
    std::vector<MenuItem> items;
    items.push_back ({ "COPY THE STEPS", [safe] { if (safe) safe->copy(); } });
    if (clipboardFull()) items.push_back ({ "PASTE THE STEPS", [safe] { if (safe) safe->paste(); } });
    items.push_back ({ "RESET (THE ROLLING CHOP)", [safe] { if (safe) safe->setPattern (kGateDefaultPattern, "GATE STEPS RESET"); } });
    items.push_back ({ "ALL OPEN", [safe] { if (safe) safe->setPattern (0xFFFFFFFFu, "GATE STEPS ALL OPEN"); } });
    items.push_back ({ "ALL SHUT", [safe] { if (safe) safe->setPattern (0u, "GATE STEPS ALL SHUT"); } });
    items.push_back ({ "INVERT", [safe, mask] { if (safe) safe->setPattern ((~safe->bits & mask) | (safe->bits & ~mask), "GATE STEPS INVERTED"); } });
    items.push_back ({ "SHIFT ONE STEP LATER", [safe, n, mask] { if (safe) { const uint32_t b = safe->bits & mask; safe->setPattern (((b << 1) | (b >> (n - 1))) & mask | (safe->bits & ~mask), "GATE STEPS SHIFTED"); } } });
    items.push_back ({ "SHIFT ONE STEP EARLIER", [safe, n, mask] { if (safe) { const uint32_t b = safe->bits & mask; safe->setPattern (((b >> 1) | (b << (n - 1))) & mask | (safe->bits & ~mask), "GATE STEPS SHIFTED"); } } });
    prv::ui::showMenu ("GATE STEPS", std::move (items));
}

void GateStepEditor::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { showMenu(); return; }
    const int s = stepAt (e.position);
    if (s < 0) return;
    dragOpen = ((bits >> s) & 1u) == 0;   // (a drag paints what the first click made)
    lastDragStep = s;
    setStepOpen (s, dragOpen, false);
    dragMerged = true;
}

void GateStepEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) return;
    const int s = stepAt (e.position);
    if (s < 0 || s == lastDragStep) return;
    lastDragStep = s;
    setStepOpen (s, dragOpen, dragMerged);
}

void GateStepEditor::paint (juce::Graphics& g)
{
    namespace M = modern;
    const auto& T = M::live();
    const float px = Theme::px;
    const auto all = getLocalBounds().toFloat();
    M::paint::well (g, all, T, true);
    M::paint::text (g, "STEPS", all.withWidth (px * 26.0f).reduced (px * 2.0f, 0), T.mono (px * 5.0f), T.muted, juce::Justification::centredLeft);
    const auto a = cells();
    const float w = a.getWidth() / (float) std::max (1, count);
    for (int i = 0; i < count; ++i)
    {
        auto cell = juce::Rectangle<float> (a.getX() + i * w, a.getY(), w, a.getHeight()).reduced (std::max (0.75f, w * 0.1f), 0);
        const bool open = ((bits >> i) & 1u) != 0;
        const bool now = livePlaying && i == live;
        if (open)
        {
            g.setColour ((now ? T.accent : T.mod).withAlpha (now ? 1.0f : 0.85f));
            g.fillRoundedRectangle (cell, px * 0.8f);
        }
        else
        {
            g.setColour (now ? T.accent.withAlpha (0.5f) : T.grid);
            g.drawRoundedRectangle (cell.reduced (0.5f), px * 0.8f, 1.0f);
        }
        if (i % 4 == 0) { g.setColour (T.muted.withAlpha (0.5f)); g.fillRect (cell.getX(), a.getBottom() + px * 0.4f, cell.getWidth(), 1.0f); }
    }
}
} // namespace prv::ui
