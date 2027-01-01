// Paula's Revenge - (PW.6; PW.7: the approved arrangement) POLAR's one navigation bar, under the transport row: HOME, PARAMS,
// EDIT (its sample, its built-in synth or its AU / VST, whichever it is), INSTR FX and the instrument they show | MIXER, GROUPS, MODULATION and the mixer's effect pages (PW.15, the owner's order). It only goes places: the instrument, the track, the group and
// the slot stay as they are picked, nothing of the song changes and playing goes on. What can't be opened now is greyed, and its tip says why.
#pragma once

#include <JuceHeader.h>
#include "Widgets.h"
#include "DockField.h"
#include "ChoiceBox.h"
#include "modern/PolarPaint.h"
#include <array>

namespace prv::ui
{
class PolarNav : public juce::Component
{
public:
    enum Go { Params = 0, Builtin, Hosted, InstrFx, Groups, TrackFx, GroupFx, SendAFx, SendBFx, MasterFx, BreakLab, Count };
    static const char* nameOf (int g)
    {
        static const char* n[Count] = { "PARAMS", "EDIT", "EDIT", "INSTR FX", "GROUPS", "TRACK FX", "GROUP FX", "SEND A FX", "SEND B FX", "MASTER FX", "BREAK LAB" };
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
        mixFx.setTooltip ("AN EFFECT PAGE OF THE MIXER: THIS TRACK, THIS GROUP, SEND A, SEND B OR THE MASTER");
        mixFx.bare = true;
        mixFx.onClick = [this] { showMixerFxMenu(); };
        addAndMakeVisible (mixFx);
        for (int k : { (int) TrackFx, (int) GroupFx, (int) SendAFx, (int) SendBFx, (int) MasterFx }) keys[(size_t) k]->setVisible (false);   // (in MIXER FX's list; each still opens its page when pressed)
    }
    std::function<void (int)> onGo;
    struct Tipped : DockField, juce::SettableTooltipClient { using DockField::DockField; } inst { "INSTRUMENT", DockField::Kind::Choice }, mixFx { "MIXER FX", DockField::Kind::Choice };
    juce::Rectangle<float> homeSpot, mixerSpot, modSpot;   // where the window puts its own HOME, MIXER and MODULATION keys (this bar's coordinates)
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
        const bool hosted = why[Hosted].isEmpty();
        if (keys[Hosted]->isVisible() != hosted) { keys[Hosted]->setVisible (hosted); keys[Builtin]->setVisible (! hosted); }
        const bool fx = where >= TrackFx && where <= MasterFx;
        mixFx.setText (fx ? nameOf (where) : "MIXER FX...");
        if (mixFx.lit != fx) { mixFx.lit = fx; mixFx.repaint(); }
    }
    void showMixerFxMenu()
    {
        std::vector<MenuItem> items;
        juce::Component::SafePointer<PolarNav> safe (this);
        for (int k : { (int) TrackFx, (int) GroupFx, (int) SendAFx, (int) SendBFx, (int) MasterFx }) items.push_back ({ nameOf (k), [safe, k] { if (safe != nullptr && safe->onGo) safe->onGo (k); } });
        showMenu ("MIXER FX", std::move (items));
    }
    void layoutFor (const modern::Tokens& t, float homeW, float mixerW, float modW)
    {
        const float h = t.s (30.3f), y = ((float) getHeight() - h) * 0.5f, gap = t.s (3), H = (float) getHeight();
        auto keyW = [&] (const char* s) { return juce::GlyphArrangement::getStringWidth (t.label (modern::polar::css (13)), s) + t.s (24); };
        float x = 0;
        auto take = [&] (float w) { const juce::Rectangle<float> r (x, y, w, h); x += w + gap; return r; };
        // (PW.15, the owner) HOME and the instrument's pages | the instrument | the mixer's
        homeSpot = take (homeW);
        keys[Params]->setBounds (take (keyW ("PARAMS")).toNearestInt());
        const auto edit = take (keyW ("EDIT")).toNearestInt(); keys[Builtin]->setBounds (edit); keys[Hosted]->setBounds (edit);
        keys[InstrFx]->setBounds (take (keyW ("INSTR FX")).toNearestInt());
        inst.setBounds (juce::Rectangle<float> (x, 0, t.s (150), H).toNearestInt()); x += t.s (150);
        divider = x + t.s (8); x = divider + t.s (8);
        mixerSpot = take (mixerW);
        keys[Groups]->setBounds (take (keyW ("GROUPS")).toNearestInt());
        modSpot = take (modW);
        keys[BreakLab]->setBounds (take (keyW ("BREAK LAB")).toNearestInt());   // (PW.19, the approved design)
        x += t.s (4);
        mixFx.setBounds (juce::Rectangle<float> (x, 0, t.s (124), H).toNearestInt());
        repaint();
    }
    void paint (juce::Graphics& g) override { g.setColour (modern::polar::col::of (0x445364)); g.fillRect (divider, (float) getHeight() * 0.08f, 1.0f, (float) getHeight() * 0.84f); }
private:
    std::array<std::unique_ptr<PixButton>, Count> keys;
    float divider = 0;
};
} // namespace prv::ui
