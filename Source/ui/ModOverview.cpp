// Paula's Revenge - (Modulation V4, MOD-V4 B) the song's modulation at a glance (ModOverview.h)
#include "ModOverview.h"
#include "BankEdit.h"
#include "modern/ModernTheme.h"

namespace prv::ui
{
ModOverview::ModOverview (PaulaProcessor& p) : proc (p) { setOpaque (true); }

PixButton* ModOverview::openKey (int bank) const
{
    for (const auto& [b, btn] : openBtns) if (b == bank) return btn.get();
    return nullptr;
}

void ModOverview::refresh()
{
    shown.clear();
    for (auto& [b, btn] : openBtns) removeChildComponent (btn.get());
    openBtns.clear();
    auto addBank = [&] (int bank)
    {
        const auto* bk = bankOf (proc.song, bank);
        if (bk == nullptr) return;
        std::vector<Line> body;
        for (int k = 0; k < kBankSources; ++k)
        {
            juce::String moves;
            int n = 0;
            for (const auto& r : bk->src[k].route)
                if (r.valid())
                {
                    const int pc = juce::roundToInt (r.amount * 100.0f);
                    moves += (n++ > 0 ? ", " : "") + juce::String (r.name).toUpperCase() + " (" + (pc > 0 ? "+" : "") + juce::String (pc) + "%)";
                }
            if (n > 0) body.push_back ({ bank, false, bankSourceName (k) + (bk->src[k].x.bypass ? " (OFF)" : "") + ": " + moves });
        }
        if (body.empty()) return;
        shown.push_back ({ bank, true, bankName (proc.song, bank) });
        for (auto& l : body) shown.push_back (std::move (l));
        auto btn = std::make_unique<PixButton> ("OPEN");
        btn->setClickingTogglesState (false);
        btn->textScale = 0.8f;
        btn->onClick = [bank] { if (openBankHook()) openBankHook() (bank); };
        addAndMakeVisible (*btn);
        openBtns.push_back ({ bank, std::move (btn) });
    };
    addBank (kMixerBank);
    for (int c = kChanBank0; c < kAllBanks; ++c) addBank (c);   // (PW.6: every mixer channel's own)
    for (int i = 0; i < kMixInstruments; ++i) addBank (i);
    // (MOD-V4 C) hosted parameters a route names that its plug-in no longer has: kept, moving nothing, listed here
    if (! proc.hostedMissing.empty())
    {
        shown.push_back ({ -1, true, "MISSING HOSTED PARAMETERS (KEPT, MOVING NOTHING)" });
        for (const auto& m : proc.hostedMissing) shown.push_back ({ -1, false, m });
    }
    emptyText = shown.empty() ? "NO INSTRUMENT OR MIXER MODULATION YET - RIGHT-CLICK A CONTROL: MAP MODULATION (LFO 1-8 / DRAW 1-4 / ENV 1-8). "
                                "THE LIST ON THE LEFT IS THE SONG MODULATORS: FOLLOWER, STEPPER, RANDOM, MSEG, MACRO, KEY, VELOCITY" : juce::String();
    resized();
    repaint();
}

void ModOverview::resized()
{
    const float px = Theme::px;
    const float rowH = px * 12.0f;
    float y = px * 14.0f;   // (under the title)
    for (const auto& l : shown)
    {
        if (l.header)
            if (auto* b = openKey (l.bank)) b->setBounds (juce::Rectangle<float> ((float) getWidth() - px * 34.0f, y + px * 0.5f, px * 32.0f, rowH - px).toNearestInt());
        y += rowH;
    }
}

void ModOverview::paint (juce::Graphics& g)
{
    namespace M = modern;
    const auto& T = M::live();
    const float px = Theme::px;
    g.fillAll (juce::Colour (0xff101317));
    g.setColour (T.text);
    g.setFont (T.label (std::min (px * 11.0f / T.scale, 20.0f)));
    g.drawFittedText ("MODULATION OVERVIEW - THE BANKS (LFO 1-8 / DRAW 1-4 / ENV 1-8)", juce::Rectangle<float> (px * 2, 0, (float) getWidth() - px * 4, px * 13).toNearestInt(), juce::Justification::centredLeft, 1);
    const float rowH = px * 12.0f;
    float y = px * 14.0f;
    for (const auto& l : shown)
    {
        auto r = juce::Rectangle<float> (px * (l.header ? 2.0f : 8.0f), y, (float) getWidth() - px * (l.header ? 40.0f : 10.0f), rowH);
        g.setColour (l.header ? T.mod : T.text.withAlpha (0.9f));
        g.setFont (T.label (std::min (rowH / T.scale * (l.header ? 0.9f : 0.8f), l.header ? 19.0f : 16.0f)));
        g.drawFittedText (l.text, r.toNearestInt(), juce::Justification::centredLeft, 2);
        y += rowH;
        if (y > (float) getHeight()) break;
    }
    if (emptyText.isNotEmpty())
    {
        g.setColour (T.text.withAlpha (0.65f));
        g.setFont (T.label (std::min (px * 10.0f / T.scale, 18.0f)));
        g.drawFittedText (emptyText, getLocalBounds().reduced ((int) (px * 6)).withTrimmedTop ((int) (px * 12)), juce::Justification::centredTop, 4);
    }
}
} // namespace prv::ui
