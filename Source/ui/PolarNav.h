// Paula's Revenge - (PW.6, owner-approved design) POLAR's permanent navigation bar, under the transport row: straight to any of the
// instrument's or the mixer's pages, with the instrument picked at the right. It only goes places: the instrument, the track, the group and
// the slot stay as they are picked, nothing of the song changes and playing goes on. What can't be opened now is greyed, and its tip says why.
#pragma once

#include <JuceHeader.h>
#include "Widgets.h"
#include "DockField.h"
#include <array>

namespace prv::ui
{
class PolarNav : public juce::Component
{
public:
    enum Go { Params = 0, Builtin, Hosted, InstrFx, Groups, TrackFx, GroupFx, SendAFx, SendBFx, MasterFx, Count };
    static const char* nameOf (int g)
    {
        static const char* n[Count] = { "PARAMS", "BUILT-IN EDIT", "AU/VST EDIT", "INSTR FX", "GROUPS", "TRACK FX", "GROUP FX", "SEND A FX", "SEND B FX", "MASTER FX" };
        return n[juce::jlimit (0, (int) Count - 1, g)];
    }
    PolarNav()
    {
        setWantsKeyboardFocus (false);
        for (int k = 0; k < Count; ++k)
        {
            keys[(size_t) k] = std::make_unique<PixButton> (nameOf (k), true);
            auto& b = *keys[(size_t) k];
            b.setClickingTogglesState (false);
            b.setWantsKeyboardFocus (false);
            b.getProperties().set ("prvModern", true);
            b.getProperties().set ("prvKind", (int) modern::KeyKind::Secondary);   // (a lit key: this page; never EDIT's red)
            b.onClick = [this, k] { if (onGo) onGo (k); };
            addAndMakeVisible (b);
        }
        inst.bare = true;
        inst.setTooltip ("THE INSTRUMENT THESE PAGES SHOW");
        addAndMakeVisible (inst);
    }
    std::function<void (int)> onGo;
    struct Tipped : DockField, juce::SettableTooltipClient { using DockField::DockField; } inst { "INSTRUMENT", DockField::Kind::Choice };
    PixButton& key (int k) { return *keys[(size_t) juce::jlimit (0, (int) Count - 1, k)]; }
    // where: the page shown now (-1 none of these); why[k]: empty - it opens
    void show (int where, const std::array<juce::String, Count>& why, const juce::String& instrument)
    {
        for (int k = 0; k < Count; ++k)
        {
            auto& b = *keys[(size_t) k];
            b.setToggleState (k == where, juce::dontSendNotification);
            if (b.isEnabled() != why[(size_t) k].isEmpty()) b.setEnabled (why[(size_t) k].isEmpty());
            if (b.getTooltip() != why[(size_t) k]) b.setTooltip (why[(size_t) k]);
        }
        inst.setText (instrument);
    }
    void resized() override
    {
        auto r = getLocalBounds().toFloat();
        const float gap = r.getHeight() * 0.14f;
        inst.setBounds (r.removeFromRight (juce::jlimit (110.0f, r.getHeight() * 9.0f, r.getWidth() * 0.2f)).toNearestInt());
        r.removeFromRight (gap * 2.0f);
        // each key as wide as its words, all narrowed together where the window is small: never cut, never a second row
        float total = 0; for (int k = 0; k < Count; ++k) total += (float) juce::String (nameOf (k)).length() + 3.0f;
        const float per = std::min (r.getHeight() * 0.36f, (r.getWidth() - gap * (Count - 1)) / total);
        for (int k = 0; k < Count; ++k)
        {
            keys[(size_t) k]->setBounds (r.removeFromLeft (per * ((float) juce::String (nameOf (k)).length() + 3.0f)).toNearestInt());
            fitKeyText (*keys[(size_t) k], 0.72f);
            r.removeFromLeft (gap);
        }
    }

private:
    std::array<std::unique_ptr<PixButton>, Count> keys;
};
} // namespace prv::ui
