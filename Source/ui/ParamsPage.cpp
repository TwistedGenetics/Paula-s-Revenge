// Paula's Revenge - instrument parameters page (envelopes, filter, pan)
#include "ParamsPage.h"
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

void FilterScope::paintOverChildren (juce::Graphics& g)
{
    const auto& in = proc.song.instruments[(size_t) juce::jlimit (0, kMaxInstruments - 1, proc.editorState.instrument)];
    drawCurve (g, getLocalBounds().toFloat().reduced (Theme::px * 2), in, proc.getSampleRate());
}

void FilterScope::drawCurve (juce::Graphics& g, juce::Rectangle<float> r, const Instrument& in, double sampleRate)
{
    const auto& sk = Theme::skin;
    const float px = Theme::px;
    // the spectrum's own frequency scale: 40 Hz to 16 kHz, logarithmic; 0 dB two thirds of the way up, +12 at the top, -36 at the foot
    const double rate = sampleRate > 0 ? sampleRate : 48000.0;
    const double lo = 40.0, hi = std::min (16000.0, rate * 0.45);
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
    const juce::String t = ! on ? juce::String ("FILTER OFF")
                         : (in.filterModel > 0 ? juce::String (filterModelName (in.filterModel)) + " " : juce::String())
                           + juce::String (filterIsCharModel (in.filterModel) ? "" : in.filter == FilterType::LowPass ? "LOW " : in.filter == FilterType::HighPass ? "HIGH " : in.filter == FilterType::BandPass ? "BAND "
                                           : in.filter == FilterType::Notch ? "NOTCH " : in.filter == FilterType::Peak ? "PEAK " : "ALL PASS ")
                           + (in.cutoff < 1000.0f ? juce::String (juce::roundToInt (in.cutoff)) + "HZ" : juce::String (in.cutoff / 1000.0f, 1) + "K");
    if (r.getHeight() >= PixelFont::textHeight (px) * 2)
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
    pan.onChange = [this] (float v) { edit ([v] (Instrument& in) { in.pan = juce::roundToInt (v * 255.0f); in.amigaPan = false; }); refresh(); };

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
                                                             &fAtk, &fDec, &fSus, &fRel, &amigaBtn, &pan, &playBtn, &resetBtn, &closeBtn, &pluginBtn,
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
             &pitchBox, &fineBox, &linesBox, &tuneBtn, &syncBtn, &fitBtn, &keepBtn, &semiBox, &amigaBtn, &pan, &utility, &phraseBtn };
}

void ParamsPage::showPhrases (bool on)
{
    if (! on) phrases.play (false);
    showingPhrases = on;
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
    pan.setValue (in.pan / 255.0f);
    pan.setAlpha (in.amigaPan ? 0.45f : 1.0f);
    repaint();
}

void ParamsPage::tick()
{
    if (showingPhrases) phrases.tick();
    else if (filterScope.isVisible()) filterScope.tick (proc.editorState.instrument);
    if (shownInstrument != proc.editorState.instrument) refresh();
    // the ON button follows V / J switching while the song plays
    else if (onBtn.getToggleState() != proc.player.instrumentIsOn (proc.editorState.instrument)) refresh();
}

void ParamsPage::resized()
{
    const float px = Theme::px;
    const int rowH = (int) (px * 11);
    const int gap = (int) std::max (2.0f, px);
    auto r = getLocalBounds().reduced (gap);

    titleArea = r.removeFromTop (rowH).toFloat();
    r.removeFromTop (gap);
    auto charsW = [px] (int chars) { return (int) (px * 6 * chars + px * 4); };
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
    for (auto* sl : pageSliders()) { sl->rotary = false; sl->knob = false; }
    utility.knobs = false;
    for (auto* nb : { &pitchBox, &fineBox, &linesBox, &semiBox }) if (nb->noSteppers) { nb->noSteppers = false; nb->resized(); }   // (MF-006: as before)

    // pan and the UTILITY: two rows in a box without a title (the filter envelope above keeps its room)
    auto panRow = r.removeFromBottom (rowH * 2 + gap * 6);
    panBox = panRow.toFloat();
    {
        auto inner = panRow.reduced (gap * 2);
        auto top = inner.removeFromTop (rowH); inner.removeFromTop (gap * 2);
        amigaBtn.setBounds (top.removeFromLeft (top.getWidth() / 3)); top.removeFromLeft (gap * 3);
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
    const float px = Theme::px;
    const int rowH = (int) (px * 11);
    const int gap = (int) std::max (2.0f, px);
    const int title = (int) (px * 11), pad = gap * 3;
    auto charsW = [px] (int chars) { return (int) (px * 6 * chars + px * 4); };
    // the cell: the FX page's dial (MixerPage::fxDialUnits, the approved 12 units) with its name over it and its value under it,
    // at their full size; narrower than an effect's cell (the names here are short). The modules (two bands):
    //   VOLUME ENVELOPE (its ON key the title; the ADSR graph; ATK DEC SUS REL) | FILTER (types; MODEL, SLOPE; the seven knobs in a row)
    //   FILTER ENVELOPE (graph; the knobs 2 x 2) | PITCH AND TIME (five rows) | STEREO AND VOLUME (AMIGA L/R over PAN; WIDTH MONO / VOL STEEP)
    // The cells shrink together only when the page is too small for them (the dial never grows past the standard)
    const float dialU = MixerPage::fxDialUnits;
    float unit = px;
    int cw = 0, ch = 0;
    auto cells = [&] { cw = (int) (unit * std::max (dialU / 0.9f + 6.0f, 22.0f)); ch = (int) (unit * (dialU / 0.9f + 19.5f)); };
    const int moduleTop = title + pad, kg = gap * 2;
    const int graphMin = (int) (px * 20);
    auto band1H = [&] { return moduleTop + rowH * 2 + gap + gap * 3 + ch + pad; };
    auto band2H = [&] { return moduleTop + std::max ({ ch * 2 + kg, rowH * 5 + gap * 4, graphMin + gap * 2 + ch }) + pad; };
    // PITCH AND TIME's narrowest: PITCH and FINE side by side, or TUNE TO C and BEAT SYNC (whichever is wider)
    const int pitchMin = pad * 2 + charsW (7) * 2 + gap;   // (TUNE TO C and BEAT SYNC side by side; the knobs never shrink for its keys)
    auto band1W = [&] { return (cw * 4 + kg * 3 + pad * 2) + gap * 3 + (cw * 7 + kg * 6 + pad * 2); };
    auto band2W = [&] { return (cw * 4 + kg * 3 + pad * 2) + gap * 3 + pitchMin + gap * 3 + (cw * 3 + kg * 2 + pad * 2); };
    cells();
    for (int k = 0; k < 14 && (band1H() + gap * 3 + band2H() > r.getHeight() || band1W() > r.getWidth() || band2W() > r.getWidth()) && unit > px * 0.55f; ++k)
    { unit *= 0.95f; cells(); }
    for (auto* sl : pageSliders()) { sl->rotary = true; sl->knob = true; sl->dialPx = dialU * unit / px; }
    utility.knobs = true; utility.dialUnits = dialU * unit / px;
    utility.cellW = cw; utility.cellH = ch;

    auto inside = [&] (juce::Rectangle<int> m) { return m.reduced (pad, 0).withTrimmedTop (moduleTop).withTrimmedBottom (pad); };
    auto knobRow = [&] (juce::Rectangle<int> row, std::initializer_list<juce::Component*> comps)
    {
        for (auto* c : comps) { c->setBounds (row.removeFromLeft (cw).withHeight (ch)); row.removeFromLeft (kg); }
    };
    // any height to spare goes to the second band (its graph and rows); width to spare to FILTER and PITCH AND TIME
    auto top = r.removeFromTop (band1H());
    r.removeFromTop (gap * 3);
    auto mid = r;

    // ---- band 1
    {
        auto envM = top.removeFromLeft (cw * 4 + kg * 3 + pad * 2);
        top.removeFromLeft (gap * 3);
        envBox = envM.toFloat();
        envOnBtn.setBounds (envM.withHeight (rowH).withSizeKeepingCentre (std::min (envM.getWidth() - pad * 2, charsW (14)), rowH).translated (0, pad));
        auto in = inside (envM);
        knobRow (in.removeFromBottom (ch), { &atk, &dec, &sus, &rel });
        in.removeFromBottom (gap * 2);
        envGraph = in.toFloat();

        filterBox = top.toFloat();
        auto f = inside (top);
        auto types = f.removeFromTop (rowH); f.removeFromTop (gap);
        const int tw = (types.getWidth() - gap * 4) / 5;
        for (auto* b : { &fOff, &fLp, &fHp, &fBp, &fMore }) { b->setBounds (types.removeFromLeft (tw)); types.removeFromLeft (gap); }
        auto mrow = f.removeFromTop (rowH); f.removeFromTop (gap * 3);
        slopeBtn.setBounds (mrow.removeFromRight (std::max (tw, charsW (6)))); mrow.removeFromRight (gap);
        modelBtn.setBounds (mrow);
        fitModelText();
        auto knobs = f.removeFromTop (ch);
        knobRow (knobs, { &cutoff, &reso, &envAmt, &keyTrk, &fDrive, &fMix, &fChar });
        // the scope (the instrument's sound and the filter's curve) beside the knobs, when the module has the width to spare
        // (the spectrum strip under the page shows the same curve)
        auto spare = knobs.withTrimmedLeft (cw * 7 + kg * 7);
        filterScope.setBounds (spare.getWidth() >= charsW (18) ? spare.reduced (0, gap) : juce::Rectangle<int>());
    }
    filterScope.setVisible (! showingPhrases && ! filterScope.getBounds().isEmpty());

    // ---- band 2: FILTER ENVELOPE (graph; ATK DEC SUS REL) | PITCH AND TIME | STEREO AND VOLUME (AMIGA L/R its title key; PAN beside
    // WIDTH MONO / VOL STEEP)
    {
        const int sideW = cw * 3 + kg * 2 + pad * 2;
        auto fenvM = mid.removeFromLeft (cw * 4 + kg * 3 + pad * 2);
        mid.removeFromLeft (gap * 3);
        fenvBox = fenvM.toFloat();
        auto in = inside (fenvM);
        knobRow (in.removeFromBottom (ch), { &fAtk, &fDec, &fSus, &fRel });
        in.removeFromBottom (gap * 2);
        fenvGraph = in.toFloat();

        auto sideM = mid.removeFromRight (sideW);
        mid.removeFromRight (gap * 3);
        panBox = sideM.toFloat();
        amigaBtn.setBounds (sideM.withHeight (rowH).withSizeKeepingCentre (sideM.getWidth() - pad * 2, rowH).translated (0, pad));
        auto o = inside (sideM);
        auto grid = o.withHeight (std::min (o.getHeight(), ch * 2 + kg));
        auto col = grid.removeFromLeft (cw); grid.removeFromLeft (kg);
        pan.setBounds (col.withSizeKeepingCentre (cw, ch));
        utility.setBounds (grid.withWidth (cw * 2 + kg));

        tuneBoxP = mid.toFloat();
        auto t = inside (mid);
        auto row = [&] { auto x = t.removeFromTop (rowH); t.removeFromTop (gap); return x; };
        // (a narrow page: the boxes without their - / + keys - the number dragged, wheeled or typed, as POLAR's transport boxes - so
        // their numbers stay readable)
        const bool narrow = t.getWidth() < pitchBox.preferredWidth (px) + fineBox.preferredWidth (px) + gap * 2;
        for (auto* nb : { &pitchBox, &fineBox, &linesBox, &semiBox }) if (nb->noSteppers != narrow) { nb->noSteppers = narrow; nb->resized(); nb->repaint(); }
        auto r1 = row();
        const int pw = pitchBox.preferredWidth (px), fw = fineBox.preferredWidth (px);
        const float k = std::min (1.0f, (float) (r1.getWidth() - gap * 2) / (float) std::max (1, pw + fw));
        pitchBox.setBounds (r1.removeFromLeft ((int) (pw * k))); r1.removeFromLeft (gap * 2);
        fineBox.setBounds (r1.removeFromLeft (std::min (r1.getWidth(), (int) (fw * k))));
        auto r2 = row();
        const int hw = (r2.getWidth() - gap) / 2;
        tuneBtn.setBounds (r2.removeFromLeft (hw)); r2.removeFromLeft (gap);
        syncBtn.setBounds (r2);
        auto r3 = row();
        linesBox.setBounds (r3.removeFromLeft (std::min (r3.getWidth() / 2, linesBox.preferredWidth (px)))); r3.removeFromLeft (gap);
        fitBtn.setBounds (r3);
        auto r4 = row();
        semiBox.setBounds (r4.removeFromRight (std::min (r4.getWidth() / 2, semiBox.preferredWidth (px)))); r4.removeFromRight (gap);
        keepBtn.setBounds (r4);
        keepModeBtn.setBounds ({});
        phraseBtn.setBounds (row());
    }
    fxRow.setBounds ({});
}

void ParamsPage::paintPolar (juce::Graphics& g)
{
    namespace M = modern;
    const auto& T = M::live();
    const float px = Theme::px;
    const auto& in = inst();
    // a module: the plate darkened, the restrained accent border with its faint glow (as an effect's knobs on the FX page), the
    // section's title centred between hairlines
    auto module = [&] (juce::Rectangle<float> a, const juce::String& name, juce::Colour accent)
    {
        if (a.isEmpty()) return;
        g.setColour (juce::Colours::black.withAlpha (0.22f));
        g.fillRoundedRectangle (a, px * 2.0f);
        juce::Path edge; edge.addRoundedRectangle (a, px * 2.0f);
        M::paint::glowStroke (g, edge, accent, T.s (1), T.s (4), 0.10f);
        g.setColour (accent.withAlpha (0.38f));
        g.strokePath (edge, juce::PathStrokeType (std::max (1.0f, T.s (1.1f))));
        if (name.isNotEmpty()) M::paint::sectionTitle (g, a.withHeight (px * 11).translated (0, px * 1.5f).reduced (px * 3, 0), T, T.caps (name));
    };
    // an ADSR graph in a well: the shape filled faintly under its line, its four corners marked; dim while the envelope is off
    auto adsr = [&] (juce::Rectangle<float> a, const Envelope& e, bool active, juce::Colour c)
    {
        if (a.getHeight() < px * 8) return;
        M::paint::well (g, a, T, true);
        auto r = a.reduced (px * 3.0f, px * 2.5f);
        const float hold = 0.25f * std::max (0.05f, e.attack + e.decay + e.release);
        const float total = e.attack + e.decay + hold + e.release;
        auto x = [&] (float t) { return r.getX() + r.getWidth() * t / total; };
        auto y = [&] (float lv) { return r.getBottom() - r.getHeight() * lv; };
        const juce::Point<float> p0 (x (0), y (0)), p1 (x (e.attack), y (1)), p2 (x (e.attack + e.decay), y (e.sustain)),
                                 p3 (x (e.attack + e.decay + hold), y (e.sustain)), p4 (x (total), y (0));
        juce::Path line; line.startNewSubPath (p0); line.lineTo (p1); line.lineTo (p2); line.lineTo (p3); line.lineTo (p4);
        auto fill = line; fill.lineTo (p0); fill.closeSubPath();
        const auto col = active ? c : T.muted;
        g.setGradientFill (juce::ColourGradient (col.withAlpha (active ? 0.30f : 0.12f), 0, r.getY(), col.withAlpha (0.02f), 0, r.getBottom(), false));
        g.fillPath (fill);
        g.setColour (col.withAlpha (active ? 0.95f : 0.6f));
        g.strokePath (line, juce::PathStrokeType (std::max (1.5f, px * 0.6f), juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
        for (auto p : { p1, p2, p3 })
        {
            g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillEllipse (juce::Rectangle<float> (px * 3.2f, px * 3.2f).withCentre (p));
            g.setColour (col); g.fillEllipse (juce::Rectangle<float> (px * 2.0f, px * 2.0f).withCentre (p));
        }
    };
    const auto cyan = T.onRim, violet = T.mod;
    module (envBox, {}, cyan);   // (its title is its ON key: VOL ENVELOPE, lit while on)
    module (filterBox, "FILTER", cyan);
    module (fenvBox, "FILTER ENVELOPE", violet);
    module (tuneBoxP, "PITCH AND TIME", cyan);
    module (panBox, {}, cyan);   // (its title is its AMIGA L/R key: the pan mode; off - the PAN knob)
    adsr (envGraph, in.volEnv, in.volEnv.on, cyan);
    adsr (fenvGraph, in.filterEnv, in.filter != FilterType::Off, violet);
    if (pluginMode())
    {
        // (where PITCH AND TIME and PAN go for a sample: what these do to a plug-in)
        auto a = tuneBoxP.withTrimmedTop (px * 14).reduced (px * 4, px * 2);
        M::paint::textFit (g, "ON THE PLUG-IN'S SOUND: THEY START WITH EACH NOTE", a.removeFromTop (px * 10), T, false, T.muted,
                           juce::Justification::centredLeft, px * 7.0f);
    }
    if (hasKeyboardFocus (true))
    {
        g.setColour (T.accent.withAlpha (0.8f));
        g.drawRect (getLocalBounds().toFloat(), std::max (2.0f, px * 0.5f));
    }
}

} // namespace prv::ui
