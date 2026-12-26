// Twisted Tracker - (PW.8 A) a mixer channel's eight insert slots over the window: what COMPACT's one key for slots 4-8 opens. Click a slot:
// as its key in the strip (an effect's page or a plug-in's window; an empty one: the effects to choose from); right-click: its menu; REMOVE.
// Everything it does is the mixer's own command. ESC, DONE or a click beside it: closed, the keyboard back where it was.
#pragma once

#include "Board.h"
#include "FxSlotMenu.h"

namespace prv::ui
{
class SlotChooser : public juce::Component
{
public:
    explicit SlotChooser (PaulaProcessor& p) : proc (p), board (*this) { setWantsKeyboardFocus (true); setAlwaysOnTop (true); getProperties().set ("prvModern", true); }
    std::function<void (int slot, bool shift)> onClick;
    std::function<void (int slot)> onMenu, onRemove;

    void open (juce::Component& parent, int slot, const juce::String& title)
    {
        slots = fxSlotSiblings (slot); name = title;
        if (! isVisible()) before = juce::Component::getCurrentlyFocusedComponent();
        if (getParentComponent() != &parent) parent.addChildComponent (this);
        setBounds (parent.getLocalBounds()); setVisible (true); toFront (false); build(); grabKeyboardFocus();
    }
    void close()
    {
        if (! isVisible()) return;
        setVisible (false); board.clear();
        if (auto* b = before.getComponent(); b != nullptr && b->isShowing()) b->grabKeyboardFocus();
        before = nullptr;
    }
    void refresh() { if (isVisible() && key() != built) build(); }   // (the song changed under it: undo, its menu)
    const Board& shown() const { return board; }
    void resized() override { if (isVisible()) build(); }
    bool keyPressed (const juce::KeyPress& k) override { if (k != juce::KeyPress::escapeKey) return false; close(); return true; }
    void mouseDown (const juce::MouseEvent& e) override { if (! box.contains (e.position)) close(); }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0x99070d16)); board.paint (g);
        g.setColour (boardcol::cyan); g.setFont (modern::live().label (22)); g.drawText (name + juce::String::fromUTF8 (" \xc2\xb7 INSERT SLOTS"), titleArea, juce::Justification::centredLeft, true);
    }

private:
    juce::String word (int slot) const
    {
        const auto& s = proc.song.mixer.slot (slot);
        return s.type == FxType::None ? juce::String ("+ EMPTY - LOAD EFFECT") : (s.type == FxType::Plugin ? juce::String (s.pluginName) : juce::String (fxName (s.type))).toUpperCase() + (s.bypass ? " (BYPASSED)" : "");
    }
    juce::String key() const { juce::String k; for (int s : slots) k << word (s) << fxSlotBadge (proc.song, s) << "|"; return k; }
    void build()
    {
        board.clear(); built = key();
        auto S = [this] (float v) { return board.S (v); };
        const float rowH = std::min (S (38), ((float) getHeight() - S (130)) / (float) std::max (1, (int) slots.size()));
        box = juce::Rectangle<float> (std::min (S (560), (float) getWidth() - S (24)), S (52) + S (62) + rowH * (float) slots.size()).withCentre (getLocalBounds().toFloat().getCentre());
        board.plate (box);
        auto r = box.reduced (S (16), 0); titleArea = r.removeFromTop (S (50));
        for (int k = 0; k < (int) slots.size(); ++k)
        {
            auto row = r.removeFromTop (rowH).withTrimmedBottom (S (5)); const int s = slots[(size_t) k]; const bool empty = proc.song.mixer.slot (s).type == FxType::None;
            board.text (juce::String (k + 1), row.removeFromLeft (S (26)), 18, boardcol::soft);
            board.key ("REMOVE", row.removeFromRight (S (92)), [this, s] { if (onRemove) onRemove (s); refresh(); }, Board::Look::Normal, ! empty); row.removeFromRight (S (6));
            auto& b = board.key (word (s), row, [this, s] { const bool shift = juce::ModifierKeys::currentModifiers.isShiftDown(); close(); if (onClick) onClick (s, shift); }, empty ? Board::Look::Normal : Board::Look::On);
            b.onRightClick = [this, s] { if (onMenu) onMenu (s); };
            setSlotBadge (b, fxSlotBadge (proc.song, s));
        }
        auto foot = box.reduced (S (16), 0).removeFromBottom (S (54)).withSizeKeepingCentre (box.getWidth() - S (32), S (36));
        board.key ("DONE", foot.removeFromRight (S (100)), [this] { close(); }, Board::Look::Main);
        repaint();
    }
    PaulaProcessor& proc;
    Board board;
    std::vector<int> slots;
    juce::String name, built;
    juce::Rectangle<float> box, titleArea;
    juce::Component::SafePointer<juce::Component> before;
};
} // namespace prv::ui
