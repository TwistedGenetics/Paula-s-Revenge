// Paula's Revenge - an instrument's own effects: 4 insert slots (3 before mixer stage 6; the mixer's built-in effects or
// a VST3 / AU plug-in) that its sound goes through before the strip of the track it plays on.
// A row on the instrument's pages; clicking a slot opens it on the mixer's effect page. EQ (and
// the FX label) open the instrument's EQ AND EFFECTS page: its own EQ points and these 4 slots.
#pragma once
#include "FxSlotMenu.h"   // (Production Workflow items 5 + 36)

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "Widgets.h"
#include "ChoiceBox.h"

namespace prv::ui
{
class InstrumentFxRow : public juce::Component
{
public:
    explicit InstrumentFxRow (PaulaProcessor& p) : proc (p)
    {
        for (int k = 0; k < kInstInserts; ++k)
        {
            auto& b = slots[k];
            b.onClick = [this, k] { if (onOpen) onOpen (instrumentSlot (instrument(), k)); };
            b.onRightClick = [this, k] { menu (k); };
            addAndMakeVisible (b);
        }
        eqBtn.setClickingTogglesState (false);
        eqBtn.onClick = [this] { if (onOpenPage) onOpenPage(); };
        addAndMakeVisible (eqBtn);
    }

    std::function<void (int slot)> onOpen;                    // the slot (in the mixer's numbering) to edit
    std::function<void (int slot)> onReplace, onPresets;      // (items 5 + 36) the right-click's REPLACE... and PRESETS...
    std::function<void()> onOpenPage;                         // EQ: the instrument's EQ AND EFFECTS page
    bool showEq = true;                                       // (not for a CV OUT instrument)
    std::function<void (const juce::String&)> onStatus;

    int instrument() const { return juce::jlimit (0, kMixInstruments - 1, proc.editorState.instrument); }

    // the button's text: "1 VERB", "2 ---", the start of a plug-in's name (lit = on; bypassed = not lit)
    static juce::String slotText (const FxSlot& s, int k)
    {
        juce::String t;
        if (s.type == FxType::None) t = "---";
        else if (s.type == FxType::Plugin) t = juce::String (s.pluginName).toUpperCase().trim().substring (0, 5);
        else t = juce::String (fxShortName (s.type));
        return juce::String (k + 1) + " " + t;
    }

    void refresh()
    {
        const int i = instrument();
        for (int k = 0; k < kInstInserts; ++k)
        {
            const auto& s = proc.song.mixer.inst[i][k];
            setSlotBadge (slots[k], fxSlotBadge (proc.song, instrumentSlot (i, k)));   // (stage 6: A / M)
            slots[k].setButtonText (slotText (s, k));
            slots[k].setToggleState (s.active(), juce::dontSendNotification);
        }
        const auto& in = proc.song.instruments[(size_t) i];
        showEq = ! in.isCvOut() && ! in.isMidiOut();
        eqBtn.setVisible (showEq);
        eqBtn.setToggleState (in.hasEq(), juce::dontSendNotification);   // (lit: it has points switched on)
        resized();
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        PixelFont::drawLeft (g, "FX", labelArea.toFloat(), Theme::px, Theme::palFor (*this).ink);
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (labelArea.contains (e.getPosition()) && showEq && onOpenPage) onOpenPage();   // (FX: the whole page too)
    }

    void resized() override
    {
        const float px = Theme::px;
        auto r = getLocalBounds();
        const int gap = (int) std::max (2.0f, px);
        if (showEq) { eqBtn.setBounds (r.removeFromLeft ((int) (px * 6 * 3 + px * 4))); r.removeFromLeft (gap * 2); }
        labelArea = r.removeFromLeft ((int) (px * 6 * 3 + px * 2));
        const int w = (r.getWidth() - gap * (kInstInserts - 1)) / kInstInserts;
        for (int k = 0; k < kInstInserts; ++k) { slots[k].setBounds (r.removeFromLeft (w)); r.removeFromLeft (gap); }
    }

private:
    PaulaProcessor& proc;
    PixButton eqBtn { "EQ", true };
public:
    PixButton& eqButton() { return eqBtn; }   // (tests)
    PixButton& slotButton (int k) { return slots[juce::jlimit (0, kInstInserts - 1, k)]; }   // (tests)
private:
    PixButton slots[kInstInserts] { PixButton ("1 ---", true), PixButton ("2 ---", true), PixButton ("3 ---", true), PixButton ("4 ---", true) };
    juce::Rectangle<int> labelArea;
    int slotIndex = 0;

    void menu (int k)
    {
        // (Production Workflow items 5 + 36) the shared FX-slot menu (as the mixer strips'): one clipboard, one undo per change
        slotIndex = k;
        const int i = instrument();
        const int slot = instrumentSlot (i, k);
        const juce::String who = "INSTRUMENT " + juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + " FX " + juce::String (k + 1);
        juce::Component::SafePointer<InstrumentFxRow> safe (this);
        FxSlotMenuHooks h;
        h.open = [safe] (int sl) { if (safe != nullptr && safe->onOpen) safe->onOpen (sl); };
        h.replace = [safe] (int sl) { if (safe != nullptr) { if (safe->onReplace) safe->onReplace (sl); else if (safe->onOpen) safe->onOpen (sl); } };
        h.presets = [safe] (int sl) { if (safe != nullptr) { if (safe->onPresets) safe->onPresets (sl); else if (safe->onOpen) safe->onOpen (sl); } };
        h.modulation = h.open;
        h.status = [safe] (const juce::String& m) { if (safe != nullptr && safe->onStatus) safe->onStatus (m); };
        h.changed = [safe] { if (safe != nullptr) safe->refresh(); };
        showMenu (who, fxSlotMenuItems (proc, slot, who, std::move (h)));
    }
};
} // namespace prv::ui
