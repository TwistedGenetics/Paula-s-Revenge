// Paula's Revenge - (PW.7, the approved POLAR sample page) an instrument's own level, filter and amplitude dials beside its waveform: UTILITY (VOL, OUT,
// WIDTH) and FILTER & AMPLITUDE (CUTOFF, RESONANCE, ATTACK, RELEASE). The same settings PARAMS shows, read from the song and written through the
// same undo steps, moved by the same modulation bank - a second place to reach them, never a second copy of them.
#pragma once
#include "BankEdit.h"
#include "ParamsPage.h"
#include "UtilityStrip.h"
#include "modern/PolarGrid.h"

namespace prv::ui
{
class InstrumentDials : public juce::Component
{
public:
    static constexpr int kDials = 7;
    explicit InstrumentDials (PaulaProcessor& p) : proc (p)
    {
        setInterceptsMouseClicks (false, true);
        static const int bankParam[kDials] = { 0, 1, kShapeWidth, kShapeCutoff, kShapeReso, kShapeVolA, kShapeVolR };
        auto pct = [] (float v) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; };
        auto time = [] (float v) { const float s = ParamsPage::sliderToTime (v); return s < 1.0f ? juce::String (juce::roundToInt (s * 1000.0f)) + " MS" : juce::String (s, 2) + " S"; };
        d[0].format = [] (float v) { return juce::String (juce::roundToInt (v * 64.0f)); };
        d[1].format = [] (float v) { return UtilityStrip::outText (UtilityStrip::sliderToDb (v)); };
        d[2].format = [] (float v) { return juce::String (juce::roundToInt (v * 200.0f)) + "%"; };
        d[3].format = [] (float v) { const float hz = ParamsPage::sliderToCutoff (v); return hz >= 1000.0f ? juce::String (hz / 1000.0f, 1) + " KHZ" : juce::String (juce::roundToInt (hz)) + " HZ"; };
        d[4].format = pct; d[5].format = time; d[6].format = time;
        d[0].defaultValue = 1.0f; d[1].defaultValue = UtilityStrip::dbToSlider (0.0f); d[2].defaultValue = 0.5f; d[3].defaultValue = 1.0f; d[4].defaultValue = 0.0f;
        d[5].defaultValue = ParamsPage::timeToSlider (0.005f); d[6].defaultValue = ParamsPage::timeToSlider (0.2f);
        for (int k = 0; k < kDials; ++k)
        {
            auto& s = d[k]; const int bp = bankParam[k];
            s.rotary = s.knob = s.nameBelow = true;
            s.getProperties().set ("prvModern", true);
            s.onChange = [this, k] (float v) { set (k, v); };
            auto name = [this, bp] { return bankName (proc.song, proc.editorState.instrument) + ": " + instStripParamName (bp); };
            auto here = [this] { const int i = proc.editorState.instrument; return i >= 0 && i < kMixInstruments; };
            s.onRightClick = [this, bp, name, here]
            {
                if (! here()) return;
                if (const auto why = whyNotMoved (proc.song, kModInstStripBase + proc.editorState.instrument, bp); why.isNotEmpty()) { if (onStatus) onStatus (why); return; }
                juce::Component::SafePointer<InstrumentDials> safe (this);
                showMenu (instStripParamName (bp), bankMenuItems (proc, kModInstStripBase + proc.editorState.instrument, bp, name(), [safe] (const juce::String& m) { if (safe && safe->onStatus) safe->onStatus (m); }));
            };
            s.onRingDrag = [this, bp, name, here] (float total, bool first) { return here() ? ringDragBank (proc, kModInstStripBase + proc.editorState.instrument, bp, name(), total, first) : juce::String(); };
            setModTarget (s, [this, bp, name, here] (juce::Point<float>) { return here() ? ModTargetRef { kModInstStripBase + proc.editorState.instrument, bp, name(), {} } : ModTargetRef {}; });
            param[k] = bp;
            addAndMakeVisible (s);
        }
        refresh();
    }
    std::function<void()> onChanged;
    std::function<void (const juce::String&)> onStatus;
    PixSlider d[kDials] { PixSlider ("VOL"), PixSlider ("OUT"), PixSlider ("WIDTH"), PixSlider ("FILTER CUTOFF"), PixSlider ("RESONANCE"), PixSlider ("ATTACK"), PixSlider ("RELEASE") };

    void refresh()
    {
        const auto& in = inst();
        const float v[kDials] = { (float) in.volume / 64.0f, UtilityStrip::dbToSlider (in.outDb), in.utilWidth * 0.5f, ParamsPage::cutoffToSlider (in.cutoff), in.resonance,
                                  ParamsPage::timeToSlider (in.volEnv.attack), ParamsPage::timeToSlider (in.volEnv.release) };
        for (int k = 0; k < kDials; ++k) d[k].setValue (v[k]);
        for (int k : { 3, 4 }) d[k].setAlpha (in.filter != FilterType::Off ? 1.0f : 0.45f);   // (as PARAMS shows them: set, but not in use)
        for (int k : { 5, 6 }) d[k].setAlpha (in.volEnv.on ? 1.0f : 0.45f);
    }
    void tick()
    {
        refresh();
        const int i = proc.editorState.instrument;
        if (i < 0 || i >= kMixInstruments) return;
        const bool live = proc.player.isPlaying() || BankPreview::get().live (proc, i);
        for (int k = 0; k < kDials; ++k)
        {
            auto& s = d[k];
            if (k >= 2) { ringRoundValue (proc, s, kModInstStripBase + i, param[k]); continue; }
            const auto br = bankReach (proc, kModInstStripBase + i, param[k]);   // (VOL and OUT: a part of the level set, as on PARAMS)
            auto at = [&] (float v) { const float m = std::max (0.0f, 1.0f + v); return juce::jlimit (0.0f, 1.0f, k == 0 ? s.value * m : UtilityStrip::dbToSlider (UtilityStrip::sliderToDb (s.value) + juce::Decibels::gainToDecibels (m, -100.0f))); };
            if (br.any) s.setMod (at (br.lo), at (br.hi), live ? at (br.now) : -2.0f); else s.setMod (-1, -1, -1);
            dressModKnob (proc, s, kModInstStripBase + i, param[k]);
        }
    }
    void resized() override
    {
        const auto& T = modern::live();
        std::vector<modern::polar::ModuleSpec> m (2); m[0].cells = 3; m[1].cells = 4;
        plan = modern::polar::planModules (getLocalBounds().toFloat(), m, T, T.s (6), 34.0f, 33.0f, getHeight() > getWidth() ? 2 : 1);
        for (int k = 0; k < kDials; ++k) { d[k].dialLimit = plan.dial; d[k].setBounds ((k < 3 ? plan.at[0].cells[(size_t) k] : plan.at[1].cells[(size_t) (k - 3)]).toNearestInt()); }
    }
    void paint (juce::Graphics& g) override
    {
        const auto& T = modern::live();
        for (size_t k = 0; k < plan.at.size(); ++k)
        {
            modern::polar::module (g, plan.at[k].box, T);
            modern::polar::moduleHeading (g, plan.at[k].box.withHeight (T.s (33)).reduced (T.s (9), 0).translated (0, T.s (2)), T, k == 0 ? "UTILITY" : "FILTER & AMPLITUDE");
        }
    }
private:
    PaulaProcessor& proc;
    int param[kDials] {};
    modern::polar::GridPlan plan;
    Instrument& inst() { return proc.song.instruments[(size_t) juce::jlimit (0, kMaxInstruments - 1, proc.editorState.instrument)]; }
    void set (int k, float v)
    {
        static const char* const step[kDials] = { "INSTRUMENT VOLUME", "INSTRUMENT OUT", "UTILITY WIDTH", "SOUND SHAPING", "SOUND SHAPING", "SOUND SHAPING", "SOUND SHAPING" };
        proc.history.instrument (proc.editorState.instrument, step[k], true);
        proc.withLock ([&]
        {
            auto& in = inst();
            if (k == 0) in.volume = juce::jlimit (0, 64, juce::roundToInt (v * 64.0f));
            if (k == 1) { float db = UtilityStrip::sliderToDb (v); db = db <= Instrument::kOutMinDb + 0.05f ? Instrument::kOutMinDb : juce::jlimit (Instrument::kOutMinDb, Instrument::kOutMaxDb, std::round (db * 10.0f) / 10.0f); in.outDb = std::abs (db) < 0.05f ? 0.0f : db; }
            if (k == 2) in.utilWidth = juce::jlimit (0.0f, 2.0f, std::round (v * 200.0f) / 100.0f);
            if (k == 3) in.cutoff = ParamsPage::sliderToCutoff (v);
            if (k == 4) in.resonance = v;
            if (k == 5) in.volEnv.attack = ParamsPage::sliderToTime (v);
            if (k == 6) in.volEnv.release = ParamsPage::sliderToTime (v);
        });
        refresh();
        if (onChanged) onChanged();
    }
};
} // namespace prv::ui
