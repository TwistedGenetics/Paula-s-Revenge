// Paula's Revenge - instrument parameters page (envelopes, filter, pan)
#include "ParamsPage.h"
#include "modern/PolarGrid.h"
#include "DockField.h"
#include "BankEdit.h"   // (MOD-V4 B)
#include "Tooltips.h"
#include "ChoiceBox.h"
#include "../engine/SampleTools.h"
#include "../engine/MegaFilter.h"
#include "MixerPage.h"            // (MF-006: the FX page's dial size)
#include "modern/ModernTheme.h"

namespace prv::ui
{
float ParamsPage::sliderToTime (float v)   { return 0.001f * std::pow (10000.0f, juce::jlimit (0.0f, 1.0f, v)); }   // 1 ms .. 10 s
float ParamsPage::timeToSlider (float s)   { return juce::jlimit (0.0f, 1.0f, std::log10 (std::max (0.001f, s) / 0.001f) / 4.0f); }
float ParamsPage::sliderToCutoff (float v) { return 20.0f * std::pow (1000.0f, juce::jlimit (0.0f, 1.0f, v)); }   // 20 Hz .. 20 kHz
float ParamsPage::cutoffToSlider (float hz) { return juce::jlimit (0.0f, 1.0f, std::log10 (std::max (20.0f, hz) / 20.0f) / 3.0f); }

namespace
{
    juce::String fmtTime (float v)
    {
        const float s = ParamsPage::sliderToTime (v);
        return s < 1.0f ? juce::String (juce::roundToInt (s * 1000.0f)) + "MS" : juce::String (s, 2) + "S";
    }
    juce::String fmtPct (float v) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; }
    juce::String fmtHz (float v)
    {
        const float hz = ParamsPage::sliderToCutoff (v);
        return hz < 1000.0f ? juce::String (juce::roundToInt (hz)) + "HZ" : juce::String (hz / 1000.0f, 1) + "K";
    }
    juce::String fmtOct (float v)
    {
        const float o = v * 16.0f - 8.0f;
        return (o >= 0 ? "+" : "") + juce::String (o, 1);
    }
    juce::String fmtPan (float v)
    {
        const int p = juce::roundToInt (v * 255.0f);
        if (std::abs (p - 128) <= 2) return "C";
        return juce::String (p < 128 ? "L" : "R") + juce::String (juce::roundToInt (std::abs (p - 128) / 127.0 * 100.0));
    }
}

float FilterScope::response (FilterType t, float fc, float res, float hz)
{
    // the state-variable filter's own curve (damping k as the player sets it from RES)
    if (t == FilterType::Off) return 1.0f;
    const double w = hz / std::max (1.0, (double) fc), k = 2.0 - 1.94 * juce::jlimit (0.0, 1.0, (double) res);
    const double d = std::sqrt ((1.0 - w * w) * (1.0 - w * w) + (k * w) * (k * w));
    const double h = t == FilterType::LowPass ? 1.0 / d : t == FilterType::HighPass ? (w * w) / d : (k * w) / d;
    return (float) h;
}

juce::String FilterScope::curveLabel (const Instrument& in)
{
    const bool on = in.filter != FilterType::Off;
    return ! on ? juce::String ("FILTER OFF")
                : (in.filterModel > 0 ? juce::String (filterModelName (in.filterModel)) + " " : juce::String())
                  + juce::String (filterIsCharModel (in.filterModel) ? "" : in.filter == FilterType::LowPass ? "LOW " : in.filter == FilterType::HighPass ? "HIGH " : in.filter == FilterType::BandPass ? "BAND "
                                  : in.filter == FilterType::Notch ? "NOTCH " : in.filter == FilterType::Peak ? "PEAK " : "ALL PASS ")
                  + (in.cutoff < 1000.0f ? juce::String (juce::roundToInt (in.cutoff)) + "HZ" : juce::String (in.cutoff / 1000.0f, 1) + "K");
}

void FilterScope::drawCurve (juce::Graphics& g, juce::Rectangle<float> r, const Instrument& in, double sampleRate, double loHz, double hiHz, bool label)
{
    const auto& sk = Theme::skin;
    const float px = Theme::px;
    // the spectrum's own frequency scale: loHz (40 Hz; MF-007: 20 Hz in POLAR's trace) to 16 kHz, logarithmic; 0 dB two thirds of
    // the way up, +12 at the top, -36 at the foot
    const double rate = sampleRate > 0 ? sampleRate : 48000.0;
    const double lo = loHz, hi = std::min (hiHz, rate * 0.45);
    auto yOf = [&] (float gain) { const float db = juce::jlimit (-36.0f, 12.0f, juce::Decibels::gainToDecibels (gain, -60.0f)); return r.getBottom() - (db + 36.0f) / 48.0f * r.getHeight(); };
    juce::Path p;
    const int steps = std::max (32, (int) r.getWidth() / 3);
    // (v0.96) a Mega Synth filter: its real response, from the same code the voices run
    std::vector<float> megaGains;
    if (usesMegaFilter (in, in.filter))
    {
        std::vector<double> fs;
        for (int i = 0; i <= steps; ++i) fs.push_back (lo * std::pow (hi / lo, i / (double) steps));
        // (worked out again only when something about it changes: the picture redraws all the time)
        static std::vector<float> cached;
        static juce::String cachedKey;
        const juce::String key = juce::String (in.filterModel) + "/" + juce::String ((int) in.filter) + "/" + juce::String (in.filterSlope) + "/" + juce::String (in.cutoff)
                               + "/" + juce::String (in.resonance) + "/" + juce::String (in.filterChar) + "/" + juce::String (in.filterMix) + "/" + juce::String (rate) + "/" + juce::String (steps);
        if (key != cachedKey) { cached = megaFilterResponse (in, rate, fs); cachedKey = key; }
        megaGains = cached;
    }
    for (int i = 0; i <= steps; ++i)
    {
        const double hz = lo * std::pow (hi / lo, i / (double) steps);
        const float x = r.getX() + r.getWidth() * (float) i / (float) steps;
        const float y = yOf (megaGains.empty() ? response (in.filter, in.cutoff, in.resonance, (float) hz) : megaGains[(size_t) i]);
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    const bool on = in.filter != FilterType::Off;
    g.setColour (sk.bg.withAlpha (0.6f));
    g.strokePath (p, juce::PathStrokeType (std::max (3.0f, px * 1.6f)));
    g.setColour (on ? sk.accentSel : sk.dim);
    g.strokePath (p, juce::PathStrokeType (std::max (1.5f, px * 0.7f)));
    if (on)
    {
        // where the cutoff is
        const float x = r.getX() + r.getWidth() * (float) (std::log (juce::jlimit (lo, hi, (double) in.cutoff) / lo) / std::log (hi / lo));
        g.setColour (sk.accentSel.withAlpha (0.5f));
        g.fillRect (x, r.getY(), std::max (1.0f, px * 0.4f), r.getHeight());
    }
    // what it is, at the top right
    const juce::String t = curveLabel (in);
    if (label && r.getHeight() >= PixelFont::textHeight (px) * 2)
    {
        auto box = juce::Rectangle<float> (PixelFont::textWidth (t, px) + px * 4, PixelFont::textHeight (px) + px * 3).withPosition (r.getRight() - PixelFont::textWidth (t, px) - px * 4, r.getY());
        g.setColour (sk.bg);
        g.fillRect (box);
        PixelFont::draw (g, t, box.getX() + px * 2, box.getY() + px * 1.5f, px, on ? sk.accentSel : sk.dim);
    }
}

ParamsPage::ParamsPage (PaulaProcessor& p) : proc (p)
{
    getProperties().set ("prvModern", true);   // (Beta 2: drawn in the MUTATOR / POLAR design system under those skins)
    addChildComponent (filterScope);
    fxRow.onOpen = [this] (int slot) { if (onOpenFx) onOpenFx (slot); };
    fxRow.onReplace = [this] (int slot) { if (onReplaceFx) onReplaceFx (slot); else if (onOpenFx) onOpenFx (slot); };   // (items 5 + 36)
    fxRow.onPresets = [this] (int slot) { if (onPresetsFx) onPresetsFx (slot); else if (onOpenFx) onOpenFx (slot); };
    fxRow.onOpenPage = [this] { if (onOpenEqFx) onOpenEqFx(); };
    fxRow.onStatus = [this] (const juce::String& m) { if (onStatus) onStatus (m); };
    utility.onChanged = [this] { if (onChanged) onChanged(); };
    utility.onStatus = [this] (const juce::String& m) { if (onStatus) onStatus (m); };
    addAndMakeVisible (utility);
    addChildComponent (fxRow);   // (not shown: the instrument's EQ and effects have their own EQ/FX button on the instruments panel)
    Theme::markDarkPage (*this);   // (dark with light text in the dark skin)
    setWantsKeyboardFocus (true);
    setOpaque (true);

    for (auto* s : { &atk, &dec, &rel, &fAtk, &fDec, &fRel }) { s->format = fmtTime; s->labelChars = 4; }
    for (auto* s : { &sus, &fSus, &reso, &keyTrk }) { s->format = fmtPct; s->labelChars = 4; }
    cutoff.format = fmtHz; cutoff.labelChars = 4;
    envAmt.format = fmtOct; envAmt.labelChars = 4; envAmt.defaultValue = 0.5f;
    pan.format = fmtPan; pan.labelChars = 4; pan.defaultValue = 128.0f / 255.0f;
    for (auto* s : { &atk, &dec, &sus, &rel, &cutoff, &reso, &envAmt, &keyTrk, &fAtk, &fDec, &fSus, &fRel, &pan }) s->valueChars = 6.5f;
    atk.defaultValue = timeToSlider (0.005f); dec.defaultValue = timeToSlider (0.3f); sus.defaultValue = 1.0f; rel.defaultValue = timeToSlider (0.2f);
    fAtk.defaultValue = timeToSlider (0.005f); fDec.defaultValue = timeToSlider (0.3f); fSus.defaultValue = 0.0f; fRel.defaultValue = timeToSlider (0.2f);
    cutoff.defaultValue = 1.0f; reso.defaultValue = 0.0f; keyTrk.defaultValue = 0.0f;

    envOnBtn.onClick = [this] { const bool on = envOnBtn.getToggleState(); edit ([on] (Instrument& in) { in.volEnv.on = on; }); };
    atk.onChange = [this] (float v) { edit ([v] (Instrument& in) { in.volEnv.attack  = sliderToTime (v); }); };
    dec.onChange = [this] (float v) { edit ([v] (Instrument& in) { in.volEnv.decay   = sliderToTime (v); }); };
    sus.onChange = [this] (float v) { edit ([v] (Instrument& in) { in.volEnv.sustain = v; }); };
    rel.onChange = [this] (float v) { edit ([v] (Instrument& in) { in.volEnv.release = sliderToTime (v); }); };

    auto setType = [this] (FilterType t) { edit ([t] (Instrument& in) { in.filter = t; }); refresh(); };
    fOff.onClick = [setType] { setType (FilterType::Off); };
    fLp.onClick  = [setType] { setType (FilterType::LowPass); };
    fHp.onClick  = [setType] { setType (FilterType::HighPass); };
    fBp.onClick  = [setType] { setType (FilterType::BandPass); };
    fMore.onClick = [this] { refresh(); showMoreTypes(); };
    modelBtn.onClick = [this] { showModelMenu(); };
    slopeBtn.onClick = [this]
    {
        // the next slope this type allows (6 / 12 / 18 / 24 dB)
        const auto& in = inst();
        const auto ty = in.filter == FilterType::Off ? FilterType::LowPass : in.filter;
        int s = in.filterSlope;
        for (int k = 0; k < 4; ++k) { s = (s + 1) % 4; if (filterTypeAllowsSlope (ty, s)) break; }
        edit ([s] (Instrument& i) { i.filterSlope = s; });
        refresh();
        if (onStatus) onStatus ("FILTER SLOPE: " + juce::String (6 * (s + 1)) + " DB AN OCTAVE");
    };
    fDrive.format = [] (float v) { return v <= 0.001f ? juce::String ("CLEAN") : "+" + juce::String (v * 24.0f, 1) + "DB"; };
    fMix.format = fmtPct; fChar.format = fmtPct;
    for (auto* s : { &fDrive, &fMix, &fChar }) { s->labelChars = 4; s->valueChars = 6.5f; }
    fChar.labelChars = 6;   // (its label says what it does on the model: VOWEL, DECAY, STAGES...)
    fDrive.defaultValue = 0.0f; fMix.defaultValue = 1.0f; fChar.defaultValue = 0.5f;
    fDrive.onChange = [this] (float v) { edit ([v] (Instrument& in) { in.filterDrive = v * 24.0f; }); };
    fMix.onChange   = [this] (float v) { edit ([v] (Instrument& in) { in.filterMix = v; }); };
    fChar.onChange  = [this] (float v) { edit ([v] (Instrument& in) { in.filterChar = v; }); };
    cutoff.onChange = [this] (float v) { edit ([v] (Instrument& in) { in.cutoff = sliderToCutoff (v); }); };
    reso.onChange   = [this] (float v) { edit ([v] (Instrument& in) { in.resonance = v; }); };
    envAmt.onChange = [this] (float v) { edit ([v] (Instrument& in) { in.filterEnvAmount = v * 16.0f - 8.0f; }); };
    keyTrk.onChange = [this] (float v) { edit ([v] (Instrument& in) { in.keyTrack = v; }); };
    fAtk.onChange = [this] (float v) { edit ([v] (Instrument& in) { in.filterEnv.attack  = sliderToTime (v); }); };
    fDec.onChange = [this] (float v) { edit ([v] (Instrument& in) { in.filterEnv.decay   = sliderToTime (v); }); };
    fSus.onChange = [this] (float v) { edit ([v] (Instrument& in) { in.filterEnv.sustain = v; }); };
    fRel.onChange = [this] (float v) { edit ([v] (Instrument& in) { in.filterEnv.release = sliderToTime (v); }); };

    amigaBtn.onClick = [this] { const bool on = amigaBtn.getToggleState(); edit ([on] (Instrument& in) { in.amigaPan = on; }); refresh(); };
    monoBtn.onClick = [this] { setMono (monoBtn.getToggleState()); };
    setTip (&monoBtn, "POLY / MONO\nPOLY: notes overlap and ring on, as always. MONO: one note at a time - a new note (on any track, or from the keys) takes over from the one before, so tails don't overlap\nIn the sequencer a new note lets the one before it on its track release, as from the keys - with the song's NOTE RELEASE on (right-click here). New songs have it on; a song saved before it cuts that note until you turn it on");
    monoBtn.onRightClick = [this]
    {
        juce::Component::SafePointer<ParamsPage> safe (this); const bool on = proc.song.noteRelease;
        showMenu ("NOTE RELEASE, FOR THE WHOLE SONG", {
            { juce::String (on ? "> " : "") + "ON: A NEW NOTE LETS THE ONE BEFORE IT RELEASE (POLY), OR TAKES OVER SMOOTHLY (MONO)", [safe] { if (safe && safe->onNoteRelease) safe->onNoteRelease (true); } },
            { juce::String (on ? "" : "> ") + "OFF: A NEW NOTE CUTS THE ONE BEFORE IT ON ITS TRACK, AS EARLIER BUILDS", [safe] { if (safe && safe->onNoteRelease) safe->onNoteRelease (false); } },
        });
    };
    pan.onChange = [this] (float v) { edit ([v] (Instrument& in) { in.pan = juce::roundToInt (v * 255.0f); in.amigaPan = false; }); refresh(); };
    // (MOD-V4 B, M-11) its PAN as a modulation destination (a balance after OUT): right-click MAP MODULATION - the instrument's bank
    pan.onRightClick = [this]
    {
        const int i = proc.editorState.instrument;
        if (i < 0 || i >= kMixInstruments) return;
        juce::Component::SafePointer<ParamsPage> safe (this);
        showMenu ("PAN", bankMenuItems (proc, kModInstStripBase + i, 2, bankName (proc.song, i) + ": PAN", [safe] (const juce::String& m) { if (safe && safe->onStatus) safe->onStatus (m); }));
    };

    pan.onRingDrag = [this] (float total, bool first) -> juce::String   // (PW.6: as VOL's and OUT's)
    {
        const int i = proc.editorState.instrument;
        return i < 0 || i >= kMixInstruments ? juce::String() : ringDragBank (proc, kModInstStripBase + i, 2, bankName (proc.song, i) + ": PAN", total, first);
    };
    setModTarget (pan, [this] (juce::Point<float>) -> ModTargetRef
    {
        const int i = proc.editorState.instrument;
        if (i < 0 || i >= kMixInstruments) return {};
        return { kModInstStripBase + i, 2, bankName (proc.song, i) + ": PAN", {} };
    });

    for (const auto& kp : shapeKnobs())   // (R01: the filter's and the envelopes' knobs - right-click, a tab dropped, the ring dragged)
    {
        PixSlider* const s = kp.first; const int p = kp.second;
        auto name = [this, p] { return bankName (proc.song, proc.editorState.instrument) + ": " + instStripParamName (p); };
        auto here = [this] { const int i = proc.editorState.instrument; return i >= 0 && i < kMixInstruments; };
        s->onRightClick = [this, p, name, here]
        {
            if (! here()) return;
            if (const auto why = whyNotMoved (proc.song, kModInstStripBase + proc.editorState.instrument, p); why.isNotEmpty()) { if (onStatus) onStatus (why); return; }
            juce::Component::SafePointer<ParamsPage> safe (this);
            showMenu (instStripParamName (p), bankMenuItems (proc, kModInstStripBase + proc.editorState.instrument, p, name(), [safe] (const juce::String& m) { if (safe && safe->onStatus) safe->onStatus (m); }));
        };
        s->onRingDrag = [this, p, name, here] (float total, bool first) { return here() ? ringDragBank (proc, kModInstStripBase + proc.editorState.instrument, p, name(), total, first) : juce::String(); };
        setModTarget (*s, [this, p, name, here] (juce::Point<float>) { return here() ? ModTargetRef { kModInstStripBase + proc.editorState.instrument, p, name(), {} } : ModTargetRef {}; });
    }

    playBtn.onStateChange = [this]
    {
        const bool down = playBtn.isDown();
        if (down == playingHeld) return;
        playingHeld = down;
        const int note = proc.editorState.octave * 12 + 1;
        proc.withLock ([&] { if (down) proc.player.jamNoteOn (note, proc.editorState.instrument); else proc.player.jamNoteOff (note); });
        proc.keyNoteInput (note, down);
    };
    resetBtn.onClick = [this]
    {
        edit ([] (Instrument& in)
        {
            const Instrument d;
            in.volEnv = d.volEnv; in.filter = d.filter; in.cutoff = d.cutoff; in.resonance = d.resonance;
            in.filterEnv = d.filterEnv; in.filterEnvAmount = d.filterEnvAmount; in.keyTrack = d.keyTrack;
            in.filterModel = d.filterModel; in.filterSlope = d.filterSlope; in.filterDrive = d.filterDrive; in.filterMix = d.filterMix; in.filterChar = d.filterChar;
            in.amigaPan = d.amigaPan; in.pan = d.pan;
        });
        refresh();
    };
    closeBtn.onClick = [this] { if (onClose) onClose(); };
    // tuning, BEAT SYNC
    for (auto* nb : { &pitchBox, &fineBox, &linesBox }) nb->compact = true;
    pitchBox.valueChars = 3; fineBox.valueChars = 4; linesBox.valueChars = 3;
    pitchBox.format = [] (int v) { return (v > 0 ? "+" : "") + juce::String (v); };
    fineBox.format = [] (int v) { return (v > 0 ? "+" : "") + juce::String (v) + "C"; };
    pitchBox.onChange = [this] (int v) { setPitch (v); };
    fineBox.onChange = [this] (int v) { setFine (v); };
    linesBox.onChange = [this] (int v) { setSyncLines (v); };
    tuneBtn.onClick = [this] { tuneToC(); };
    syncBtn.onClick = [this] { setBeatSync (syncBtn.getToggleState()); };
    fitBtn.onClick = [this] { if (onFitStretch) onFitStretch (linesBox.getValue()); };
    keepBtn.setClickingTogglesState (false);
    keepBtn.onClick = [this] { setKeepPitch (inst().stretchMode == 0 ? 1 : 0); };
    keepModeBtn.onClick = [this] { setKeepPitch (inst().stretchMode == 1 ? 2 : 1); };
    keepBtn.onRightClick = [this]
    {
        juce::Component::SafePointer<ParamsPage> safe (this);
        const int m = inst().stretchMode;
        showMenu ("KEEP PITCH", {
            { juce::String (m == 1 ? "> " : "") + "CLASSIC (THE AKAI S-SERIES SOUND)", [safe] { if (safe) safe->setKeepPitch (1); } },
            { juce::String (m == 2 ? "> " : "") + "AKAIZER (SMOOTHER GRAINS)", [safe] { if (safe) safe->setKeepPitch (2); } },
            { juce::String (m == 0 ? "> " : "") + "OFF (BEAT SYNC REPITCHES)", [safe] { if (safe) safe->setKeepPitch (0); } },
        });
    };
    semiBox.compact = true; semiBox.valueChars = 3; semiBox.labelChars = 4;
    semiBox.format = [] (int v) { return v > 0 ? "+" + juce::String (v) : juce::String (v); };
    semiBox.onChange = [this] (int v) { setStretchSemis (v); };
    pluginBtn.onClick = [this]
    {
        if (pluginMode()) { if (onBackToPlugin) onBackToPlugin(); }
        else if (onUsePlugin) onUsePlugin();
    };
    // PHRASES: the page shows them instead of the sound
    phraseBtn.setClickingTogglesState (false);
    phraseBtn.onClick = [this] { showPhrases (true); };
    addAndMakeVisible (phraseBtn);
    phrases.onBack = [this] { showPhrases (false); };
    phrases.onStatus = [this] (const juce::String& m) { if (onStatus) onStatus (m); };
    phrases.onChanged = [this] { if (onChanged) onChanged(); };
    phrases.onEditInPattern = [this] (int b, int t) { if (onEditPhrase) onEditPhrase (b, t); };
    addChildComponent (phrases);
    onBtn.onClick = [this] { toggleOn(); };
    learnA.onClick = [this] { armLearn (0); };
    learnB.onClick = [this] { armLearn (1); };
    trackBox.labelChars = 5; trackBox.valueChars = 1;
    trackBox.onChange = [this] (int) { learning = -1; refresh(); };

    for (auto* c : std::initializer_list<juce::Component*> { &envOnBtn, &atk, &dec, &sus, &rel, &fOff, &fLp, &fHp, &fBp, &fMore, &modelBtn, &slopeBtn, &fDrive, &fMix, &fChar, &cutoff, &reso, &envAmt, &keyTrk,
                                                             &fAtk, &fDec, &fSus, &fRel, &amigaBtn, &monoBtn, &pan, &playBtn, &resetBtn, &closeBtn, &pluginBtn,
                                                             &onBtn, &learnA, &learnB, &trackBox, &pitchBox, &fineBox, &linesBox, &tuneBtn, &syncBtn, &fitBtn, &keepBtn, &semiBox })
        addAndMakeVisible (c);
    refresh();
}

ParamsPage::~ParamsPage()
{
    filterScope.release();
    proc.withLock ([&] { proc.player.jamAllOff(); });
}

Instrument& ParamsPage::inst()
{
    return proc.song.instruments[(size_t) juce::jlimit (0, kMaxInstruments - 1, proc.editorState.instrument)];
}

template <typename Fn> void ParamsPage::edit (Fn&& fn)
{
    proc.history.instrument (proc.editorState.instrument, "SOUND SHAPING", true);
    proc.withLock ([&] { fn (inst()); });
    repaint();
    if (onChanged) onChanged();
}

// (Production Workflow item 28) POLY / MONO - one undo step; the status line says what it does
void ParamsPage::setMono (bool on)
{
    edit ([on] (Instrument& in) { in.mono = on; });
    refresh();
    if (onStatus) onStatus (on ? "MONO: ONE NOTE AT A TIME - A NEW NOTE (ANY TRACK, OR THE KEYS) TAKES OVER FROM THE ONE BEFORE, SO TAILS DON'T OVERLAP"
                               : proc.song.noteRelease ? "POLY: NOTES OVERLAP AND RING ON" : "POLY: NOTES OVERLAP FROM THE KEYS AND ACROSS TRACKS. ON ONE TRACK THIS SONG CUTS THE OLD NOTE: RIGHT-CLICK FOR NOTE RELEASE");
}

void ParamsPage::setPitch (int v)
{
    v = juce::jlimit (-48, 48, v);
    edit ([v] (Instrument& in) { in.transpose = v; });
    if (onStatus) onStatus ("PITCH " + juce::String (v > 0 ? "+" : "") + juce::String (v) + " SEMITONES");
    refresh();
}

void ParamsPage::setFine (int c)
{
    c = juce::jlimit (-100, 100, c);
    edit ([c] (Instrument& in) { in.cents = c; });
    if (onStatus) onStatus ("FINE " + juce::String (c > 0 ? "+" : "") + juce::String (c) + " CENTS");
    refresh();
}

bool ParamsPage::tuneToC()
{
    const auto& in = inst();
    if (! in.hasData()) { if (onStatus) onStatus ("THIS INSTRUMENT HAS NO SAMPLE"); return false; }
    const double hz = detectPitch (in.data, in.rangeStart(), in.rangeEnd(), in.rate);
    int st = 0, ct = 0;
    if (! prv::tuneToC (hz, st, ct)) { if (onStatus) onStatus ("NO CLEAR PITCH FOUND (A DRUM? TUNE IT BY EAR WITH PITCH AND FINE)"); return false; }
    proc.history.instrument (proc.editorState.instrument, "TUNE TO C");   // (its own undo step)
    proc.withLock ([&] { inst().transpose = st; inst().cents = ct; });
    if (onChanged) onChanged();
    if (onStatus) onStatus ("FOUND " + juce::String (hz, 1) + " HZ - PITCH " + juce::String (st > 0 ? "+" : "") + juce::String (st)
                            + ", FINE " + juce::String (ct > 0 ? "+" : "") + juce::String (ct) + " CENTS: C-3 NOW PLAYS A C");
    refresh();
    return true;
}

void ParamsPage::setBeatSync (bool on)
{
    const auto& in = inst();
    if (on && ! in.hasData()) { if (onStatus) onStatus ("THIS INSTRUMENT HAS NO SAMPLE"); refresh(); return; }
    int lines = 0;
    if (on)
    {
        // a sensible number of lines for its length at the song's tempo, to start with
        const double lineSec = 2.5 / std::max (1, proc.song.tempo) * std::max (1, proc.song.speed);
        lines = suggestSyncLines ((in.rangeEnd() - in.rangeStart()) / std::max (1.0, in.rate), lineSec);
    }
    edit ([lines] (Instrument& i) { i.syncLines = lines; });
    if (onStatus) onStatus (on ? "BEAT SYNC: C-3 PLAYS IT OVER " + juce::String (lines) + " LINES AT ANY TEMPO (REPITCHED) - CHANGE LINES TO FIT"
                               : juce::String ("BEAT SYNC OFF"));
    refresh();
}

void ParamsPage::setKeepPitch (int mode)
{
    mode = juce::jlimit (0, 2, mode);
    if (mode > 0 && inst().syncLines == 0) setBeatSync (true);   // (KEEP PITCH works through BEAT SYNC)
    edit ([mode] (Instrument& i) { i.stretchMode = mode; });
    if (onStatus) onStatus (mode == 0 ? juce::String ("KEEP PITCH OFF: BEAT SYNC REPITCHES AGAIN (THE ORIGINAL SAMPLE IS BACK)")
                                      : "KEEP PITCH (" + juce::String (mode == 1 ? "CLASSIC" : "AKAIZER") + "): BEAT SYNC STRETCHES IT TO " + juce::String (inst().syncLines)
                                        + " LINES, REDONE WHEN THE TEMPO CHANGES - THE ORIGINAL IS KEPT");
    refresh();
}

void ParamsPage::setStretchSemis (int s)
{
    s = juce::jlimit (-24, 24, s);
    edit ([s] (Instrument& i) { i.stretchSemis = s; });
    if (onStatus) onStatus ("KEEP PITCH: " + juce::String (s > 0 ? "+" : "") + juce::String (s) + " SEMITONES, THE SAME LENGTH" + (inst().stretchMode == 0 ? juce::String (" (SWITCH KEEP PITCH ON)") : juce::String()));
    refresh();
}

void ParamsPage::setSyncLines (int lines)
{
    lines = juce::jlimit (1, 512, lines);
    if (inst().syncLines == 0) { linesBox.setValue (lines); return; }   // (off: just the number for STRETCH TO FIT)
    edit ([lines] (Instrument& i) { i.syncLines = lines; });
    if (onStatus) onStatus ("BEAT SYNC: " + juce::String (lines) + " LINES");
    refresh();
}

void ParamsPage::toggleOn()
{
    const int i = proc.editorState.instrument;
    if (learning >= 0)
    {
        // LEARN armed: the track's knob switches this instrument on and off
        const int k = learning, tr = trackBox.getValue() - 1;
        learning = -1;
        const juce::String name = (inst().name.empty() ? "INSTRUMENT " + juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2)
                                                      : juce::String (inst().name).toUpperCase()) + ": ON/OFF";
        proc.history.mixer ("TRACK " + juce::String (tr + 1) + (k == 0 ? " AUTO A = " : " AUTO B = ") + name);
        proc.withLock ([&] { proc.song.mixer.trackAuto[tr][k] = AutoTarget { kAutoInstrumentBase + i, kAutoOnOff, name.toStdString() }; });
        if (onStatus) onStatus ("TRACK " + juce::String (tr + 1) + (k == 0 ? " AUTO A (VXX) NOW SWITCHES " : " AUTO B (JXX) NOW SWITCHES ") + name + " (00 = OFF, 01-FF = ON)");
        refresh();
        return;
    }
    const bool off = ! inst().switchedOff;
    proc.history.instrument (i, off ? "INSTRUMENT OFF" : "INSTRUMENT ON");
    proc.withLock ([&] { inst().switchedOff = off; proc.player.setInstrumentOn (i, -1); });   // (the button wins over V / J switching)
    if (onStatus) onStatus (off ? "INSTRUMENT SWITCHED OFF - ITS NOTES ARE SILENT" : "INSTRUMENT SWITCHED ON");
    if (onChanged) onChanged();
    refresh();
}

void ParamsPage::armLearn (int knob)
{
    if (learning == knob) { learning = -1; if (onStatus) onStatus ("LEARN CANCELLED"); refresh(); return; }
    learning = knob;
    if (onStatus) onStatus ("NOW CLICK ON: TRACK " + juce::String (trackBox.getValue()) + (knob == 0 ? " AUTO A (VXX)" : " AUTO B (JXX)")
                            + " WILL SWITCH THIS INSTRUMENT ON AND OFF (LEARN AGAIN CANCELS)");
    refresh();
}

bool ParamsPage::pluginMode() const
{
    const auto& in = proc.song.instruments[(size_t) juce::jlimit (0, kMaxInstruments - 1, proc.editorState.instrument)];
    return in.isPlugin() && ! in.isMidiOut() && ! in.isCvOut();
}

// (v0.96) MODEL: Paula's own filter, or one of Mega Synth's, by family
void ParamsPage::showModelMenu()
{
    juce::Component::SafePointer<ParamsPage> safe (this);
    std::vector<MenuItem> groups;
    const int cur = inst().filterModel;
    for (size_t gi = 0; gi < filterGroups().size(); ++gi)
    {
        const auto& gr = filterGroups()[gi];
        bool here = false; for (int m : gr.models) here = here || m == cur;
        groups.push_back ({ (here ? "> " : "") + juce::String (gr.name) + (gr.models.size() > 1 ? " (" + juce::String ((int) gr.models.size()) + ")..." : juce::String()), [safe, gi]
            {
                if (safe == nullptr) return;
                const auto& g = filterGroups()[gi];
                if (g.models.size() == 1) { safe->setFilterModel (g.models[0]); return; }
                juce::MessageManager::callAsync ([safe, gi]
                {
                    if (safe == nullptr) return;
                    std::vector<MenuItem> items;
                    const int now = safe->inst().filterModel;
                    for (int m : filterGroups()[gi].models)
                        items.push_back ({ (m == now ? "> " : "") + juce::String (filterModelName (m)), [safe, m] { if (safe != nullptr) safe->setFilterModel (m); } });
                    showMenu (juce::String (filterGroups()[gi].name) + " FILTERS", std::move (items));
                });
            } });
    }
    showMenu ("FILTER MODEL (FROM MEGA SYNTH)", std::move (groups));
}

void ParamsPage::setFilterModel (int m)
{
    m = juce::jlimit (0, kFilterModels - 1, m);
    edit ([m] (Instrument& in)
    {
        in.filterModel = m;
        if (m >= 1 && m <= kFilterClassicModels) in.filterSlope = filterNativeSlope (m);   // (a classic model: its own circuit, at its own slope)
        if (in.filter == FilterType::Off) in.filter = FilterType::LowPass;
        if (m > kFilterClassicModels || (m >= 1 && in.filter == FilterType::Off)) in.filter = FilterType::LowPass;
    });
    refresh();
    if (onStatus) onStatus ("FILTER: " + juce::String (filterModelName (m)) + " - " + juce::String (filterModelAbout (m)).toUpperCase());
}

void ParamsPage::showMoreTypes()
{
    juce::Component::SafePointer<ParamsPage> safe (this);
    std::vector<MenuItem> items;
    const auto cur = inst().filter;
    auto add = [&] (const char* n, FilterType t) { items.push_back ({ (cur == t ? "> " : "") + juce::String (n), [safe, t] { if (safe != nullptr) { safe->edit ([t] (Instrument& in) { in.filter = t; }); safe->refresh(); } } }); };
    add ("NOTCH (A GAP AT THE CUTOFF)", FilterType::Notch);
    add ("PEAK (A BOOST AT THE CUTOFF; RES = HOW MUCH)", FilterType::Peak);
    add ("ALL PASS (PHASE: MIX IT WITH THE DRY SOUND)", FilterType::AllPass);
    showMenu ("MORE FILTER TYPES", std::move (items));
}

std::vector<juce::Component*> ParamsPage::soundControls()
{
    return { &envOnBtn, &atk, &dec, &sus, &rel, &fOff, &fLp, &fHp, &fBp, &fMore, &modelBtn, &slopeBtn, &fDrive, &fMix, &fChar, &cutoff, &reso, &envAmt, &keyTrk, &fAtk, &fDec, &fSus, &fRel,
             &pitchBox, &fineBox, &linesBox, &tuneBtn, &syncBtn, &fitBtn, &keepBtn, &semiBox, &amigaBtn, &monoBtn, &pan, &utility, &phraseBtn };
}

void ParamsPage::showPhrases (bool on)
{
    if (! on) phrases.play (false);
    const bool changed = showingPhrases != on; showingPhrases = on;
    if (changed && onPhrases) onPhrases();   // (PW.13: the modulation dock gives the phrase its room)
    refresh();
    if (on)
    {
        phrases.refresh();
        if (onStatus) onStatus (inst().hasPhrase() ? "PHRASES: CLICK ONE TO WRITE IT ON THE RIGHT; RIGHT-CLICK FOR MORE - SOUND GOES BACK"
                                                   : "PHRASES: ADD ONE - ITS NOTES THEN PLAY INSTEAD OF THE SAMPLE (@XX ON A NOTE PICKS ONE)");
    }
}

void ParamsPage::refresh()
{
    fxRow.refresh();
    {
        // a VST3 / AU instrument: no sample tuning, BEAT SYNC or pan here; back to its page instead
        const bool pm = pluginMode();
        for (auto* c : soundControls()) c->setVisible (! showingPhrases);
        if (! showingPhrases)
            for (auto* c : std::initializer_list<juce::Component*> { &fineBox, &tuneBtn, &syncBtn, &linesBox, &fitBtn, &keepBtn, &semiBox, &amigaBtn, &pan })
                c->setVisible (! pm);
        phrases.setVisible (showingPhrases);
        filterScope.setVisible (! showingPhrases && ! filterScope.getBounds().isEmpty());
        pluginBtn.setButtonText (pm ? "BACK TO THE PLUG-IN" : "PLUG-IN / MIDI OUT...");
    }
    utility.refresh();
    {
        const auto& in = inst();
        phraseBtn.setToggleState (in.hasPhrase(), juce::dontSendNotification);
        phraseBtn.setButtonText (in.hasPhrase() ? "PHRASES " + juce::String ((int) in.phrases.size()) : juce::String ("PHRASES..."));
    }
    if (shownInstrument != proc.editorState.instrument) { learning = -1; trackBox.setValue (proc.editorState.track + 1); }
    shownInstrument = proc.editorState.instrument;
    const auto& in = inst();
    const bool on = proc.player.instrumentIsOn (proc.editorState.instrument);
    onBtn.setToggleState (on, juce::dontSendNotification);
    onBtn.setButtonText (on ? "ON" : "OFF");
    learnA.setToggleState (learning == 0, juce::dontSendNotification);
    learnB.setToggleState (learning == 1, juce::dontSendNotification);
    envOnBtn.setToggleState (in.volEnv.on, juce::dontSendNotification);
    atk.setValue (timeToSlider (in.volEnv.attack)); dec.setValue (timeToSlider (in.volEnv.decay));
    sus.setValue (in.volEnv.sustain);               rel.setValue (timeToSlider (in.volEnv.release));
    for (auto* s : { &atk, &dec, &sus, &rel }) s->setAlpha (in.volEnv.on ? 1.0f : 0.45f);

    fOff.setToggleState (in.filter == FilterType::Off, juce::dontSendNotification);
    fLp.setToggleState (in.filter == FilterType::LowPass, juce::dontSendNotification);
    fHp.setToggleState (in.filter == FilterType::HighPass, juce::dontSendNotification);
    fBp.setToggleState (in.filter == FilterType::BandPass, juce::dontSendNotification);
    cutoff.setValue (cutoffToSlider (in.cutoff)); reso.setValue (in.resonance);
    envAmt.setValue ((in.filterEnvAmount + 8.0f) / 16.0f); keyTrk.setValue (in.keyTrack);
    fAtk.setValue (timeToSlider (in.filterEnv.attack)); fDec.setValue (timeToSlider (in.filterEnv.decay));
    fSus.setValue (in.filterEnv.sustain);               fRel.setValue (timeToSlider (in.filterEnv.release));
    const bool fOn = in.filter != FilterType::Off;
    for (auto* s : { &cutoff, &reso, &envAmt, &keyTrk, &fAtk, &fDec, &fSus, &fRel }) s->setAlpha (fOn ? 1.0f : 0.45f);
    // (v0.96) the Mega Synth filters
    const bool more = in.filter == FilterType::Notch || in.filter == FilterType::Peak || in.filter == FilterType::AllPass;
    fMore.setToggleState (more, juce::dontSendNotification);
    fMore.setButtonText (in.filter == FilterType::Notch ? "NOTCH" : in.filter == FilterType::Peak ? "PEAK" : in.filter == FilterType::AllPass ? "ALL P" : "MORE");
    modelName = juce::String (filterModelName (in.filterModel));
    fitModelText();
    const bool mega = usesMegaFilter (in, in.filter), charM = filterIsCharModel (in.filterModel);
    const auto ty = in.filter == FilterType::Off ? FilterType::LowPass : in.filter;
    int sl = juce::jlimit (0, 3, in.filterSlope);
    if (! filterTypeAllowsSlope (ty, sl)) sl = sl <= 1 ? 1 : 3;
    slopeBtn.setButtonText (ty == FilterType::Peak ? juce::String ("-- DB") : juce::String (6 * (sl + 1)) + " DB");
    slopeBtn.setEnabled (mega && ! charM && ty != FilterType::Peak);
    slopeBtn.setAlpha (slopeBtn.isEnabled() ? 1.0f : 0.45f);
    fDrive.setValue (in.filterDrive / 24.0f); fMix.setValue (in.filterMix); fChar.setValue (in.filterChar);
    fDrive.setAlpha (mega ? 1.0f : 0.45f); fMix.setAlpha (mega ? 1.0f : 0.45f);
    fChar.setLabel (charM ? juce::String (filterCharName (in.filterModel)) : juce::String ("CHAR"));
    fChar.setAlpha (mega && charM ? 1.0f : 0.45f);
    for (auto* b : { &fLp, &fHp, &fBp, &fMore }) b->setAlpha (charM ? 0.45f : 1.0f);   // (a character model is its own type)

    pitchBox.setValue (in.transpose);
    fineBox.setValue (in.cents);
    syncBtn.setToggleState (in.syncLines > 0, juce::dontSendNotification);
    keepBtn.setToggleState (in.stretchMode > 0, juce::dontSendNotification);
    keepModeBtn.setButtonText (in.stretchMode == 2 ? "AKAIZER" : "CLASSIC");
    keepModeBtn.setAlpha (in.stretchMode > 0 ? 1.0f : 0.6f);
    semiBox.setValue (in.stretchSemis);
    semiBox.setAlpha (in.stretchMode > 0 ? 1.0f : 0.6f);
    if (in.syncLines > 0) linesBox.setValue (in.syncLines);
    linesBox.setAlpha (in.syncLines > 0 ? 1.0f : 0.6f);
    amigaBtn.setToggleState (in.amigaPan, juce::dontSendNotification);
    monoBtn.setToggleState (in.mono, juce::dontSendNotification);
    monoBtn.setButtonText (in.mono ? "MONO" : "POLY");
    pan.setValue (in.pan / 255.0f);
    pan.setAlpha (in.amigaPan ? 0.45f : 1.0f);
    repaint();
}

void ParamsPage::tick()
{
    if (showingPhrases) phrases.tick();
    else if (filterScope.isVisible()) filterScope.tick (proc.editorState.instrument);
    if (shownInstrument != proc.editorState.instrument) refresh();
    utility.tickMods();   // (PW.6: VOL's and OUT's rings)
    // (PW.6) PAN's ring, its reach round the value set
    if (const int i = proc.editorState.instrument; pan.isVisible() && i >= 0 && i < kMixInstruments)
    {
        const auto br = bankReach (proc, kModInstStripBase + i, 2);
        auto at = [this] (float v) { return juce::jlimit (0.0f, 1.0f, pan.value + v * 0.5f); };
        const bool live = modulationMoves (proc, i);
        if (br.any) pan.setMod (at (br.lo), at (br.hi), live ? at (br.now) : -2.0f); else pan.setMod (-1, -1, -1);
        dressModKnob (proc, pan, kModInstStripBase + i, 2);
    }
    if (const int i = proc.editorState.instrument; i >= 0 && i < kMixInstruments)   // (R01)
        for (const auto& kp : shapeKnobs()) if (kp.first->isVisible()) ringRoundValue (proc, *kp.first, kModInstStripBase + i, kp.second);
    // the ON button follows V / J switching while the song plays
    if (shownInstrument == proc.editorState.instrument && (onBtn.getToggleState() != proc.player.instrumentIsOn (proc.editorState.instrument))) refresh();
}

void ParamsPage::resized()
{
    const float px = Theme::px;
    const int rowH = (int) (px * 11);
    const int gap = (int) std::max (2.0f, px);
    auto r = getLocalBounds().reduced (gap);

    if (polar()) { layoutPolar (getLocalBounds()); return; }   // (PW.7: the approved page)
    for (auto* nb : { &pitchBox, &fineBox, &linesBox, &semiBox }) nb->getProperties().remove ("prvTextH");
    titleArea = r.removeFromTop (rowH).toFloat();
    r.removeFromTop (gap);
    auto charsW = [px] (int chars) { return (int) (px * 6 * chars + px * 4); };
    // (PW.6) the modulation dock under the page: it is wide and short - its keys in one row, all of them, so the knobs keep their size
    wideShort = polar() && (float) getWidth() > (float) getHeight() * 2.3f;
    PixButton* const pageKeys[] = { &playBtn, &resetBtn, &pluginBtn, &onBtn, &learnA, &learnB, &closeBtn };
    for (auto* b : pageKeys) b->getProperties().remove ("prvTextH");
    if (wideShort)
    {
        auto row = r.removeFromBottom (rowH);
        const float share[] = { 14, 9, 15, 5, 12, 12, 6 };
        const int track = trackBox.preferredWidth (px);
        float total = 0; for (float w : share) total += w;
        const float unit = std::min (px * 6.4f, (float) (row.getWidth() - track - gap * 7) / total);
        closeBtn.setBounds (row.removeFromRight ((int) (unit * share[6]))); row.removeFromRight (gap);
        for (int k = 0; k < 6; ++k)
        {
            pageKeys[k]->setBounds (row.removeFromLeft ((int) (unit * share[k]))); row.removeFromLeft (gap);
            if (k == 3) { trackBox.setBounds (row.removeFromLeft (track)); row.removeFromLeft (gap); }
        }
        for (auto* b : pageKeys) fitKeyText (*b);
        r.removeFromBottom (gap);
        phrases.setBounds (r);
        polarShown = true;
        layoutPolar (r);
        return;
    }
    // bottom: ON, the track and LEARN A / B for switching it, CLOSE
    auto bottom = r.removeFromBottom (rowH);
    {
        closeBtn.setBounds (bottom.removeFromRight (charsW (5))); bottom.removeFromRight (gap * 2);
        onBtn.setBounds (bottom.removeFromLeft (charsW (4))); bottom.removeFromLeft (gap);
        trackBox.setBounds (bottom.removeFromLeft (trackBox.preferredWidth (px))); bottom.removeFromLeft (gap);
        learnA.setBounds (bottom.removeFromLeft (charsW (11))); bottom.removeFromLeft (gap);
        learnB.setBounds (bottom.removeFromLeft (std::min (bottom.getWidth(), charsW (11))));
    }
    r.removeFromBottom (gap);
    // play, reset, and a plug-in or MIDI out instead of the sample
    auto row2 = r.removeFromBottom (rowH);
    {
        playBtn.setBounds (row2.removeFromLeft (charsW (14))); row2.removeFromLeft (gap);
        resetBtn.setBounds (row2.removeFromLeft (charsW (9))); row2.removeFromLeft (gap);
        pluginBtn.setBounds (row2);
    }
    r.removeFromBottom (gap * 2);
    phrases.setBounds (r);   // (PHRASES: all of the middle)
    // (Mac feedback MF-006) POLAR: the modules and rotaries; other skins: the page as before
    polarShown = polar();
    if (polarShown) { layoutPolar (r); return; }
    for (auto* sl : pageSliders()) { sl->rotary = false; sl->knob = false; sl->nameBelow = false; }
    utility.knobs = false; utility.placed = false;
    for (auto* nb : { &pitchBox, &fineBox, &linesBox, &semiBox }) if (nb->noSteppers) { nb->noSteppers = false; nb->resized(); }   // (MF-006: as before)

    // pan and the UTILITY: two rows in a box without a title (the filter envelope above keeps its room)
    auto panRow = r.removeFromBottom (rowH * 2 + gap * 6);
    panBox = panRow.toFloat();
    {
        auto inner = panRow.reduced (gap * 2);
        auto top = inner.removeFromTop (rowH); inner.removeFromTop (gap * 2);
        amigaBtn.setBounds (top.removeFromLeft (top.getWidth() / 3)); top.removeFromLeft (gap * 3);
        monoBtn.setBounds (top.removeFromLeft (top.getWidth() / 4)); top.removeFromLeft (gap * 3);   // (item 28)
        pan.setBounds (top);
        utility.setBounds (inner.removeFromTop (rowH));
    }
    r.removeFromBottom (gap * 2);
    fxRow.setBounds ({});   // (the instrument's EQ and effects: the EQ/FX button on the instruments panel)

    const int colGap = gap * 3;
    auto left = r.removeFromLeft ((r.getWidth() - colGap) / 2);
    r.removeFromLeft (colGap);
    auto right = r;

    auto title = (int) (px * 11);
    auto stack = [&] (juce::Rectangle<int> area, std::initializer_list<juce::Component*> comps)
    {
        for (auto* c : comps) { c->setBounds (area.removeFromTop (rowH)); area.removeFromTop (gap); }
        return area;
    };

    // the instrument's own effects, tuning and BEAT SYNC: under the volume envelope (its graph has the room)
    {
        phraseBtn.setBounds (left.removeFromBottom (rowH)); left.removeFromBottom (gap);   // (PHRASES: the bottom of the left side)
        auto row = left.removeFromBottom (rowH); left.removeFromBottom (gap);
        // KEEP PITCH  SEMI -0+   (CLASSIC / AKAIZER: right-click KEEP PITCH)
        semiBox.setBounds (row.removeFromRight (std::min (row.getWidth() / 2, semiBox.preferredWidth (px)))); row.removeFromRight (gap);
        keepBtn.setBounds (row);
        keepModeBtn.setBounds ({});
        row = left.removeFromBottom (rowH); left.removeFromBottom (gap);
        linesBox.setBounds (row.removeFromLeft (linesBox.preferredWidth (px))); row.removeFromLeft (gap);
        fitBtn.setBounds (row);
        row = left.removeFromBottom (rowH); left.removeFromBottom (gap);
        const int hw = (row.getWidth() - gap) / 2;
        tuneBtn.setBounds (row.removeFromLeft (hw)); row.removeFromLeft (gap);
        syncBtn.setBounds (row);
        row = left.removeFromBottom (rowH); left.removeFromBottom (gap * 2);
        pitchBox.setBounds (row.removeFromLeft (pitchBox.preferredWidth (px))); row.removeFromLeft (gap * 2);
        fineBox.setBounds (row.removeFromLeft (std::min (row.getWidth(), fineBox.preferredWidth (px))));
    }
    // volume envelope (left)
    envBox = left.toFloat();
    {
        auto in = left.reduced (gap * 2).withTrimmedTop (title);
        envOnBtn.setBounds (in.removeFromTop (rowH)); in.removeFromTop (gap * 2);
        in = stack (in, { &atk, &dec, &sus, &rel });
        envGraph = in.toFloat().reduced (0, (float) gap);
    }

    // filter + filter envelope (right), sized to their contents
    const int boxPad = gap * 4 + title;
    auto fTop = right.removeFromTop (boxPad + rowH * 7 + gap * 9);
    right.removeFromTop (gap * 2);
    filterBox = fTop.toFloat();
    {
        auto in = fTop.reduced (gap * 2).withTrimmedTop (title);
        auto types = in.removeFromTop (rowH); in.removeFromTop (gap);
        const int w = (types.getWidth() - gap * 4) / 5;
        for (auto* b : { &fOff, &fLp, &fHp, &fBp, &fMore }) { b->setBounds (types.removeFromLeft (w)); types.removeFromLeft (gap); }
        // MODEL (from Mega Synth) and its SLOPE
        auto mrow = in.removeFromTop (rowH); in.removeFromTop (gap * 2);
        slopeBtn.setBounds (mrow.removeFromRight (std::max (w, (int) (PixelFont::textWidth ("24 DB", px) + px * 6)))); mrow.removeFromRight (gap);
        modelBtn.setBounds (mrow);
        fitModelText();
        in = stack (in, { &cutoff, &reso });
        auto half = [&] (PixSlider& a, PixSlider& b)
        {
            auto row = in.removeFromTop (rowH); in.removeFromTop (gap);
            const int hw = (row.getWidth() - gap * 2) / 2;
            a.setBounds (row.removeFromLeft (hw)); row.removeFromLeft (gap * 2);
            b.setBounds (row);
        };
        half (envAmt, keyTrk);
        half (fDrive, fMix);
        fChar.setBounds (in.removeFromTop (rowH));
    }
    // the filter's picture (the instrument's spectrum, the curve over it) with the room the right side has spare
    const int fenvH = std::min (right.getHeight(), boxPad + rowH * 2 + gap * 3);   // (v0.96: two to a row - the filter box has grown)
    {
        // (only when there's room for a proper picture: otherwise the spectrum strip under the page shows the curve)
        const int spare = right.getHeight() - fenvH - gap * 2;
        if (spare >= rowH * 2)
        {
            auto graph = right.removeFromTop (std::min (spare, rowH * 4));
            right.removeFromTop (gap * 2);
            filterScope.setBounds (graph);
        }
        else filterScope.setBounds ({});
    }
    filterScope.setVisible (! showingPhrases && ! filterScope.getBounds().isEmpty());
    auto fBottom = right.removeFromTop (fenvH);
    fenvBox = fBottom.toFloat();
    {
        auto in = fBottom.reduced (gap * 2).withTrimmedTop (title);
        for (auto pr : { std::make_pair (&fAtk, &fDec), std::make_pair (&fSus, &fRel) })
        {
            auto row = in.removeFromTop (rowH); in.removeFromTop (gap);
            const int hw = (row.getWidth() - gap * 2) / 2;
            pr.first->setBounds (row.removeFromLeft (hw)); row.removeFromLeft (gap * 2);
            pr.second->setBounds (row);
        }
        fenvGraph = {};
    }
}

void ParamsPage::drawEnvelope (juce::Graphics& g, juce::Rectangle<float> area, const Envelope& e, bool active)
{
    if (area.getHeight() < 20) return;
    const auto& sk = Theme::skin;
    g.setColour (sk.bg);
    g.fillRect (area);
    const float total = e.attack + e.decay + 0.4f + e.release;
    auto x = [&] (float t) { return area.getX() + area.getWidth() * t / total; };
    auto y = [&] (float lv) { return area.getBottom() - 3.0f - (area.getHeight() - 6.0f) * lv; };
    juce::Path p;
    p.startNewSubPath (x (0), y (0));
    p.lineTo (x (e.attack), y (1));
    p.lineTo (x (e.attack + e.decay), y (e.sustain));
    p.lineTo (x (e.attack + e.decay + 0.4f), y (e.sustain));
    p.lineTo (x (total), y (0));
    g.setColour (active ? sk.track[2] : sk.dim);
    g.strokePath (p, juce::PathStrokeType (std::max (2.0f, Theme::px * 0.75f)));
    Theme::bevel (g, area, false, 1.0f, Theme::palFor (*this));
}

void ParamsPage::paint (juce::Graphics& g)
{
    const float px = Theme::px;
    g.fillAll (Theme::palFor (*this).panel);
    const auto& in = inst();
    const juce::String idx = juce::String::toHexString (proc.editorState.instrument + 1).toUpperCase().paddedLeft ('0', 2);
    juce::String t = "INSTRUMENT " + idx + "  " + (in.name.empty() ? juce::String (in.hasData() ? "(NO NAME)" : "(EMPTY)") : juce::String (in.name));
    if (pluginMode()) t = "INSTRUMENT " + idx + "  " + juce::String (in.name.empty() ? in.pluginName : in.name) + " - FILTER AND ENVELOPES";
    if (polar())
    {
        // (PW.7) the approved heading
        const auto& T = modern::live();
        g.fillAll (modern::live().window);
        const auto dot = juce::String::fromUTF8 (" \xc2\xb7 "), dash = juce::String::fromUTF8 (" \xe2\x80\x94 ");
        modern::polar::pageTitle (g, titleArea, T, "INSTRUMENT " + idx + dot + (in.name.empty() ? juce::String (pluginMode() ? in.pluginName : in.hasData() ? "(NO NAME)" : "(EMPTY)") : juce::String (in.name)).toUpperCase() + dash + (showingPhrases ? "PHRASES" : "PARAMS"));
        if (! showingPhrases) paintPolar (g);
        return;
    }
    float tp = px;
    while (tp > 1.5f && PixelFont::textWidth (t, tp) > titleArea.getWidth()) tp -= 0.5f;
    PixelFont::drawLeft (g, t, titleArea, tp, Theme::palFor (*this).ink);

    if (showingPhrases)
    {
        if (hasKeyboardFocus (true)) { g.setColour (Theme::palFor (*this).ink); g.drawRect (getLocalBounds().toFloat(), std::max (2.0f, px * 0.5f)); }
        return;
    }
    if (polarShown) { paintPolar (g); return; }   // (MF-006)
    Theme::panelBox (g, envBox, "VOLUME", Theme::palFor (*this));
    Theme::panelBox (g, filterBox, "FILTER", Theme::palFor (*this));
    Theme::panelBox (g, fenvBox, "FILTER ENVELOPE", Theme::palFor (*this));
    Theme::panelBox (g, panBox, {}, Theme::palFor (*this));
    if (pluginMode())
    {
        // (where PAN goes for a sample: what these do to a plug-in)
        auto r = amigaBtn.getBounds().getUnion (pan.getBounds()).toFloat();
        juce::String h = "ON THE PLUG-IN'S SOUND: THEY START WITH EACH NOTE";
        const int n = (int) (r.getWidth() / (px * PixelFont::kCellW));
        if (h.length() > n) h = "THEY START WITH EACH NOTE";
        PixelFont::drawLeft (g, h, r, px, Theme::palFor (*this).ink);
    }
    drawEnvelope (g, envGraph, in.volEnv, in.volEnv.on);

    if (hasKeyboardFocus (true))
    {
        g.setColour (Theme::palFor (*this).ink);
        g.drawRect (getLocalBounds().toFloat(), std::max (2.0f, px * 0.5f));
    }
}

// play the instrument from the computer keyboard (same layout as the pattern)
bool ParamsPage::keyPressed (const juce::KeyPress& k)
{
    if (k.getKeyCode() == juce::KeyPress::escapeKey) { if (onClose) onClose(); return true; }
    if (k.getModifiers().isCommandDown() || k.getModifiers().isCtrlDown()) return false;   // undo etc. go to the main window
    static const char* lower = "zsxdcvgbhnjm,l.;/";
    static const char* upper = "q2w3er5t6y7ui9o0p";
    const auto ch = juce::CharacterFunctions::toLowerCase (k.getTextCharacter());
    int note = -1;
    for (int i = 0; lower[i]; ++i) if (ch == (juce::juce_wchar) lower[i]) note = proc.editorState.octave * 12 + i + 1;
    for (int i = 0; upper[i]; ++i) if (ch == (juce::juce_wchar) upper[i]) note = (proc.editorState.octave + 1) * 12 + i + 1;
    if (note <= 0) return false;
    note = juce::jlimit (1, (int) kNoteMax, note);
    if (heldKeys.count (k.getKeyCode()) == 0)
    {
        heldKeys[k.getKeyCode()] = note;
        proc.withLock ([&] { proc.player.jamNoteOn (note, proc.editorState.instrument); });
        proc.keyNoteInput (note, true);   // (CAPTURE hears it)
    }
    return true;
}

bool ParamsPage::keyStateChanged (bool)
{
    for (auto it = heldKeys.begin(); it != heldKeys.end();)
    {
        if (! juce::KeyPress::isKeyCurrentlyDown (it->first))
        {
            const int n = it->second;
            proc.withLock ([&] { proc.player.jamNoteOff (n); });
            proc.keyNoteInput (n, false);   // (CAPTURE hears it)
            it = heldKeys.erase (it);
        }
        else ++it;
    }
    return false;
}
} // namespace prv::ui

namespace prv::ui
{
// "MODEL: SWITCHED CAPACITOR" when it fits, just the model's name when it doesn't (never cut short)
void ParamsPage::fitModelText()
{
    const juce::String full = "MODEL: " + modelName;
    modelBtn.setButtonText (modelBtn.getWidth() <= 0 || PixelFont::textWidth (full, Theme::px) + Theme::px * 6 <= (float) modelBtn.getWidth() ? full : modelName);
}

// ---- (Mac feedback MF-006; POLAR) the page in POLAR's built-in FX design
bool ParamsPage::polar() const { return modern::appliesTo (*this) && modern::live().polar(); }

std::vector<PixSlider*> ParamsPage::pageSliders()
{
    return { &atk, &dec, &sus, &rel, &cutoff, &reso, &envAmt, &keyTrk, &fDrive, &fMix, &fChar, &fAtk, &fDec, &fSus, &fRel, &pan };
}

std::vector<juce::Component*> ParamsPage::polarControls()
{
    auto v = soundControls();
    for (auto* c : std::initializer_list<juce::Component*> { &playBtn, &resetBtn, &pluginBtn, &onBtn, &trackBox, &learnA, &learnB, &closeBtn })
        v.push_back (c);
    return v;
}

void ParamsPage::layoutPolar (juce::Rectangle<int> r)
{
    // (PW.7) the approved PARAMS: its name and keys on one line, then FILTER, FILTER ENVELOPE, VOLUME, AMPLITUDE ENVELOPE and PITCH AND TIME as
    // modules in rows that fill the page, every dial one size (docs/design/approved-polar-v3-2026-12-25)
    namespace P = modern::polar;
    const auto& T = modern::live();
    const float px = Theme::px;
    polarShown = true; wideShort = false; chromeScale = 1.0f; typeLabelP = bottomBarP = {};
    r = r.withTrimmedLeft (T.si (2)).withTrimmedRight (T.si (2)).withTrimmedTop (T.si (2));
    const int gap = T.si (6), s3 = T.si (3);
    const bool pm = pluginMode();
    auto top = r.removeFromTop (T.si (29)); r.removeFromTop (T.si (8));
    PixButton* const pageKeys[] = { &playBtn, &resetBtn, &pluginBtn, &onBtn, &learnA, &learnB, &closeBtn };
    for (auto* b : pageKeys) { b->getProperties().remove ("prvTextH"); b->getProperties().set ("prvModern", true); }
    auto keyW = [&] (const PixButton& b) { return P::keyW (T, b.getButtonText()); };
    auto put = [&] (juce::Component& c, int w) { c.setBounds (top.removeFromRight (std::min (w, top.getWidth()))); top.removeFromRight (s3); };
    put (closeBtn, keyW (closeBtn)); top.removeFromRight (s3 * 2);
    put (learnB, std::max (keyW (learnB), T.si (96))); put (learnA, std::max (keyW (learnA), T.si (96))); put (trackBox, trackBox.preferredWidth (px)); put (onBtn, T.si (44)); top.removeFromRight (s3 * 2);
    put (pluginBtn, keyW (pluginBtn)); put (resetBtn, keyW (resetBtn)); put (playBtn, keyW (playBtn));
    titleArea = top.toFloat();
    phrases.setBounds (r);

    std::vector<PixSlider*> kFilter { &cutoff, &reso, &envAmt, &keyTrk, &fDrive, &fMix, &fChar }, kFenv { &fAtk, &fDec, &fSus, &fRel },
                            kVol { &utility.vol, &utility.out, &utility.width, &utility.mono }, kEnv { &atk, &dec, &sus, &rel };
    if (! pm) kVol.push_back (&pan);
    const float line = T.s (31);
    std::vector<P::ModuleSpec> specs (5);
    specs[0].cells = 7; specs[0].extra = line; specs[0].minW = T.s (336);
    specs[1].cells = 4; specs[1].graph = T.s (52);
    specs[2].cells = (int) kVol.size(); specs[2].extra = line;
    specs[3].cells = 4; specs[3].graph = T.s (52); specs[3].extra = line;
    const int pitchRows = pm ? 2 : 5;
    specs[4].extra = line * (float) pitchRows; specs[4].minW = T.s (200);
    auto plan = P::planModules (r.toFloat(), specs, T, (float) gap);
    {
        // (the filter's own picture over its knobs, where the dials needn't shrink for it)
        auto with = specs; with[0].graph = T.s (74); with[0].graphUnits = 2.2f;
        const auto p2 = P::planModules (r.toFloat(), with, T, (float) gap);
        if (p2.fits && p2.dial >= plan.dial - 0.1f && ! p2.at[0].graph.isEmpty()) plan = p2;
    }
    const auto& at = plan.at;
    dialLargePx = dialPx = T.s (plan.dial); polarZ = plan.dial / 62.0f;
    auto dials = [&] (const std::vector<PixSlider*>& v, const P::ModulePlace& m, juce::Point<int> off = {})
    {
        for (size_t k = 0; k < v.size() && k < m.cells.size(); ++k)
        {
            v[k]->rotary = v[k]->knob = v[k]->nameBelow = true; v[k]->dialLimit = plan.dial; v[k]->dialPx = T.s (plan.dial) / px;
            v[k]->setBounds (m.cells[k].toNearestInt() - off);
        }
    };
    auto rowOf = [&] (const juce::Rectangle<float>& e, int n, int of) { return juce::Rectangle<float> (e.getX(), e.getY() + e.getHeight() * (float) n / (float) of, e.getWidth(), e.getHeight() / (float) of).toNearestInt().withTrimmedBottom (T.si (5)); };
    auto share = [&] (juce::Rectangle<int> a, std::initializer_list<std::pair<juce::Component*, float>> keys)
    {
        float all = 0; for (const auto& k : keys) all += k.second;
        const float w = (float) (a.getWidth() - s3 * ((int) keys.size() - 1)); float x = (float) a.getX();
        for (const auto& k : keys) { const float ww = w * k.second / all; k.first->setBounds (juce::roundToInt (x), a.getY(), juce::roundToInt (x + ww) - juce::roundToInt (x), a.getHeight()); x += ww + (float) s3; k.first->getProperties().remove ("prvTextH"); }
    };
    // ---- FILTER
    filterBox = at[0].box; scopeBox = at[0].graph;
    filterScope.setBounds (scopeBox.isEmpty() ? juce::Rectangle<int>() : scopeBox.reduced (1.0f).toNearestInt());
    filterScope.setVisible (! showingPhrases && ! scopeBox.isEmpty());
    share (rowOf (at[0].extra, 0, 1), { { &fOff, 1.0f }, { &fLp, 1.0f }, { &fHp, 1.05f }, { &fBp, 1.1f }, { &fMore, 1.15f }, { &modelBtn, 2.3f }, { &slopeBtn, 1.3f } });
    fitModelText();
    dials (kFilter, at[0]);
    // ---- FILTER ENVELOPE
    fenvBox = at[1].box; fenvGraph = at[1].graph; dials (kFenv, at[1]);
    // ---- VOLUME: VOL into the instrument's EQ and effects, OUT what leaves; WIDTH, MONO (STEEP its slope); PAN
    panBox = at[2].box;
    {
        const auto ub = at[2].box.toNearestInt(); const auto o = ub.getPosition();
        utility.knobs = true; utility.placed = true; utility.dialUnits = utility.volDialUnits = T.s (plan.dial) / px;
        for (auto* sl : { &utility.width, &utility.mono, &utility.vol, &utility.out }) { sl->rotary = sl->knob = sl->nameBelow = true; sl->dialLimit = plan.dial; }
        utility.volR = at[2].cells[0].toNearestInt() - o; utility.outR = at[2].cells[1].toNearestInt() - o; utility.widthR = at[2].cells[2].toNearestInt() - o; utility.monoR = at[2].cells[3].toNearestInt() - o;
        auto keys = rowOf (at[2].extra, 0, 1);
        utility.steepR = (pm ? keys : keys.removeFromLeft ((keys.getWidth() - s3) / 2)) - o; if (! pm) { keys.removeFromLeft (s3); amigaBtn.setBounds (keys); }
        utility.setBounds (ub); utility.resized(); utility.toBack(); utility.setInterceptsMouseClicks (false, true);   // (under PAN and AMIGA L/R, which share its module)
        if (! pm) dials ({ &pan }, { {}, {}, {}, { at[2].cells[4] } });
    }
    // ---- AMPLITUDE ENVELOPE: its ON key and POLY / MONO over it
    envBox = at[3].box; envGraph = at[3].graph; share (rowOf (at[3].extra, 0, 1), { { &envOnBtn, 2.0f }, { &monoBtn, 1.0f } }); dials (kEnv, at[3]);
    // ---- PITCH AND TIME
    tuneBoxP = at[4].box;
    const auto pe = at[4].extra.getHeight() < at[4].box.getHeight() ? at[4].extra : at[4].extra;
    auto pair = [&] (int n, juce::Component& a, juce::Component* b) { auto l = rowOf (pe, n, pitchRows); if (b == nullptr) { a.setBounds (l); return; } a.setBounds (l.removeFromLeft ((l.getWidth() - s3) / 2)); l.removeFromLeft (s3); b->setBounds (l); };
    if (pm) { pair (0, pitchBox, nullptr); pair (1, phraseBtn, nullptr); }
    else { pair (0, pitchBox, &fineBox); pair (1, tuneBtn, &fitBtn); pair (2, syncBtn, &linesBox); pair (3, keepBtn, &semiBox); pair (4, phraseBtn, nullptr); }
    for (auto* nb : { &pitchBox, &fineBox, &linesBox, &semiBox }) { const bool narrow = nb->getWidth() < nb->preferredWidth (px); if (nb->noSteppers != narrow) { nb->noSteppers = narrow; nb->resized(); nb->repaint(); } }
    keepModeBtn.setBounds ({}); fxRow.setBounds ({});
}

void ParamsPage::paintPolar (juce::Graphics& g)
{
    namespace M = modern; namespace P = M::polar;
    const auto& T = M::live(); const auto& in = inst();
    auto module = [&] (juce::Rectangle<float> a, const juce::String& name) { if (a.isEmpty()) return; P::module (g, a, T); P::moduleHeading (g, a.withHeight (T.s (33)).reduced (T.s (9), 0).translated (0, T.s (2)), T, name); };
    module (filterBox, "FILTER"); module (fenvBox, "FILTER ENVELOPE"); module (panBox, "VOLUME"); module (envBox, "AMPLITUDE ENVELOPE"); module (tuneBoxP, pluginMode() ? "PITCH" : "PITCH AND TIME");
    if (! scopeBox.isEmpty()) P::graph (g, scopeBox, T);
    const auto quiet = P::col::of (0x657a8a);
    if (! envGraph.isEmpty()) P::adsr (g, envGraph, T, in.volEnv.attack, in.volEnv.decay, in.volEnv.sustain, in.volEnv.release, in.volEnv.on ? P::col::of (0x3dc6f2) : quiet, in.volEnv.on ? "AMPLITUDE" : "OFF");
    if (! fenvGraph.isEmpty()) P::adsr (g, fenvGraph, T, in.filterEnv.attack, in.filterEnv.decay, in.filterEnv.sustain, in.filterEnv.release, in.filter != FilterType::Off ? P::col::of (0x3dc6f2) : quiet, in.filter != FilterType::Off ? "FILTER" : "FILTER OFF");
    if (pluginMode())
    {
        const auto a = juce::Rectangle<int> (phraseBtn.getX(), phraseBtn.getBottom() + T.si (4), phraseBtn.getWidth(), T.si (44));
        g.setFont (T.label (P::css (12))); g.setColour (P::col::soft); g.drawFittedText ("ON THE PLUG-IN'S SOUND: THEY START WITH EACH NOTE", a, juce::Justification::topLeft, 3, 0.9f);
    }
    if (hasKeyboardFocus (true)) { g.setColour (P::col::focus.withAlpha (0.8f)); g.drawRect (getLocalBounds().toFloat(), 1.0f); }
}

} // namespace prv::ui
