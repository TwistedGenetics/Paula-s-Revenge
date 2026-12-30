// Paula's Revenge - TWISTED DRUM LAB's page (see DrumLabPage.h)
#include "DrumLabBody.h"

namespace prv::ui
{
// ---- as audio: rendered on a thread of its own from a copy of the kit, as BOUNCE's are
struct DrumLabPage::Render : RenderJob
{
    Render() : RenderJob ("DRUM LAB EXPORT") {}
    std::vector<DrumBounce> parts; std::vector<BounceResult> made; std::vector<juce::String> names; std::vector<std::unique_ptr<HeldPlugins>> plug;
    std::vector<std::function<std::unique_ptr<Effect> (int, const FxSlot&, double)>> fx; std::vector<std::function<std::unique_ptr<PluginSynth> (int, const Instrument&, double)>> synths;
    PaulaOptions opts; double rate = 48000; int what = 0, lines = 0; bool tails = false, ok = false; std::string error; juce::File to; juce::String name;
    void render() override
    {
        made.resize (parts.size());
        for (size_t i = 0; i < parts.size(); ++i)
        {
            parts[i].range.progress = [this, i] (double p) { prog.store ((p + (double) i) / (double) parts.size()); return ! stop.load(); };
            if (! bounceRange (*parts[i].song, opts, rate, parts[i].range, made[i], synths[i], error, fx[i])) return;
            trimDrumBounce (made[i], rate, lines, tails);
        }
        levelDrumStems (made); ok = true;
    }
};

DrumLabPage::DrumLabPage (PaulaProcessor& p) : proc (p) { setDrumInstrumentTwin(); Theme::markDarkPage (*this); setWantsKeyboardFocus (true); setOpaque (true); body = std::make_unique<Body> (*this); view.setViewedComponent (body.get(), false); view.setScrollBarsShown (true, false); addAndMakeVisible (view); }
DrumLabPage::~DrumLabPage() { RenderJob::release (std::move (job)); view.setViewedComponent (nullptr, false); }
DrumLabSynth* DrumLabPage::synth() const { return dynamic_cast<DrumLabSynth*> (const_cast<PaulaProcessor&> (proc).player.synths().at (proc.editorState.instrument)); }
void DrumLabPage::paint (juce::Graphics& g) { const auto& T = modern::live(); g.fillAll (P::col::of (0x151a22)); auto r = getLocalBounds().toFloat().removeFromTop (T.s (44)); const int i = proc.editorState.instrument; P::pageTitle (g, r.reduced (T.s (12), 0), T, "TWISTED DRUM LAB", isLab() ? "Instrument " + hex2 (i + 1) + ", " + juce::String (proc.song.instruments[(size_t) i].name) : juce::String()); }
void DrumLabPage::resized()
{
    auto r = getLocalBounds(); const auto& T = modern::live(); auto top = r.removeFromTop (T.si (44)).reduced (T.si (12), T.si (4)); auto* b = body.get();
    static const char* const n[] = { "CLOSE", "KIT", "STOP", "PLAY" }; if (tops.empty()) for (int k = 0; k < 4; ++k) { tops.push_back (std::make_unique<PixButton> (n[k])); auto& x = *tops.back(); x.getProperties().set ("prvModern", true); x.setWantsKeyboardFocus (false); x.setMouseClickGrabsKeyboardFocus (false); x.setClickingTogglesState (false); addAndMakeVisible (x); x.onClick = [this, k] { if (k == 0) { if (onClose) onClose(); } else if (k == 1) kitMenu(); else if (k == 2) stop(); else if (playing) stop(); else play(); }; }
    for (auto& x : tops) { x->setBounds (top.removeFromRight (P::keyW (T, x->getButtonText(), 14.0f) + T.si (6))); top.removeFromRight (T.si (8)); }
    view.setBounds (r); const int w = std::max (100, view.getWidth() - view.getScrollBarThickness()); b->refresh(); const int h = b->layOut (w); b->setSize (w, h);
}
void DrumLabPage::refresh() { if (! isLab()) return; body->refresh(); const int h = body->layOut (std::max (100, view.getWidth() - view.getScrollBarThickness())); body->setSize (body->getWidth(), h); body->repaint(); repaint(); }
void DrumLabPage::tick()
{
    if (job != nullptr && job->finished()) finishAudio();
    if (! isLab() || ! isShowing()) return; const auto* s = synth(); const auto heard = s != nullptr ? s->shownAt (proc.audibleClock() + proc.player.latencySamples() - proc.player.labLatency (proc.editorState.instrument)) : DrumLabSynth::Shown {};   // (PW.13: the step you hear, not the one being worked out)
    const int step = heard.step, cur = heard.pattern, q = s != nullptr ? s->uiQueued.load() : -1;
    if (playing && cur < 0 && q < 0 && ++idle > 20) { playing = false; heldNote = -1; } else if (cur >= 0) idle = 0;
    if (tops.size() == 4) tops[3]->setToggleState (cur >= 0, juce::dontSendNotification);
    body->dressDials(); if (step == wasStep && cur == wasCur && q == wasQueued) return; wasStep = step; if (cur != wasCur || q != wasQueued) { wasCur = cur; wasQueued = q; body->refresh(); }
    if (follow && step >= 0 && cur == pat && step / 16 != page) { page = step / 16; body->refresh(); } body->repaint (body->grid.toNearestInt());
}
void DrumLabPage::edit (const juce::String& what, bool merge, std::function<void (DrumKit&)> fn, bool effects)
{
    if (! isLab()) return; proc.history.instrument (proc.editorState.instrument, what, merge); proc.withLock ([&] { fn (*kit()); }); if (effects) proc.updateMixerEffects(); refresh(); if (onChanged) onChanged();
}
void DrumLabPage::editWhole (const juce::String& what, std::function<void (DrumKit&)> fn)
{
    if (! isLab()) return; const int i = proc.editorState.instrument; proc.capturePluginStates(); proc.history.instrument (i, what, false);
    KitRef next; next.reset (new DrumKit (*kit())); fn (*next.get()); proc.withLock ([&] { std::swap (proc.song.instruments[(size_t) i].kit, next); });
    proc.updateMixerEffects(); refresh(); if (onChanged) onChanged();
}
void DrumLabPage::hear (int l, int v, int pitch) { if (auto* s = synth()) proc.withLock ([&] { if (s->uiPattern.load() < 0) proc.player.routeLab (proc.editorState.instrument, false); s->hearLane (l, v, pitch); }); sayStraight(); }
// (PW.14, brief s3) what a tried drum skips is said where it is heard: once when it starts, and in the page's hint while it is so. Only the ears' way out: the song, bounces and exports never go through here
void DrumLabPage::sayStraight()
{
    const bool now = proc.player.labIsStraight (proc.editorState.instrument); if (now == straightNow) return; straightNow = now; if (body != nullptr) body->repaint();
    if (now) say ("DRUM LAB: HEARD AT ONCE, WITHOUT THE TRACK'S EFFECTS AND SENDS - THE SONG, BOUNCES AND EXPORTS HAVE THEM");
}
void DrumLabPage::play() { if (! isLab()) return; if (heldNote >= 0) stop(); heldNote = 37 + pat; playing = true; idle = 0; proc.withLock ([&] { if (auto* s = synth()) s->joinSong(); proc.player.jamNoteOn (heldNote, proc.editorState.instrument); }); sayStraight(); }
void DrumLabPage::stop() { if (heldNote >= 0) proc.withLock ([&] { proc.player.jamNoteOff (heldNote); }); heldNote = -1; playing = false; refresh(); }
void DrumLabPage::showPattern (int p)
{
    pat = juce::jlimit (0, kDrumPatterns - 1, p); selLane = selStep = -1;
    if (playing && isLab()) proc.withLock ([&] { const int was = heldNote; heldNote = 37 + pat; if (was != heldNote) { proc.player.jamNoteOn (heldNote, proc.editorState.instrument); if (was >= 0) proc.player.jamNoteOff (was); } });
    refresh();
}
bool DrumLabPage::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::spaceKey && ! proc.player.isPlaying()) { playing ? stop() : play(); return true; }
    if (const auto c = k.getTextCharacter(); c >= '1' && c <= '8' && ! k.getModifiers().isAnyModifierKeyDown()) { showPattern (c - '1'); return true; }
    if ((k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey) && selLane >= 0) { edit ("DRUM LAB: STEP OFF", false, [this] (DrumKit& q) { auto& p = q.pattern[(size_t) pat]; if (selStep < p.lines()) p.at (selLane, selStep) = DrumStep {}; q.compile (pat); }); return true; }
    return false;
}
// where a file window starts: the place set for that kind of file (said when it can't be used)
juce::File DrumLabPage::place (storage::Place p, const juce::File& usual) { juce::String said; const auto f = storage::startAt (p, usual, said); if (said.isNotEmpty()) say (said); return f; }
// ---- lengths and bars
void DrumLabPage::lengthen (int bars, bool repeat)
{
    if (! isLab() || bars <= kit()->pattern[(size_t) pat].bars) return; const int p = pat, was = kit()->pattern[(size_t) p].bars; const bool empty = kit()->pattern[(size_t) p].empty();
    edit ("DRUM LAB: PATTERN LENGTH", false, [=] (DrumKit& q) { auto& t = q.pattern[(size_t) p]; if (repeat) t.repeatTo (bars); else t.setBars (bars); q.compile (p); });
    say ("PATTERN " + juce::String (p + 1) + ": " + juce::String (kit()->pattern[(size_t) p].bars) + " BARS" + (empty ? juce::String() : repeat ? (was == 1 ? juce::String (", BAR 1 REPEATED") : ", BARS 1 TO " + juce::String (was) + " REPEATED") + " (MORE HAS EMPTY BARS INSTEAD)" : juce::String (", THE NEW ONES EMPTY")));
}
// (as the BAR keys: FOLLOW is let go, so the bar worked on stays the bar shown)
void DrumLabPage::copyBar()
{
    if (! isLab()) return; follow = false; const auto& p = kit()->pattern[(size_t) pat]; barClip = p.bar (page); const int n = p.hitsInBar (page);
    say ("BAR " + juce::String (page + 1) + " OF PATTERN " + juce::String (pat + 1) + " COPIED, ALL 16 LANES (" + juce::String (n) + (n == 1 ? " STEP)" : " STEPS)")); refresh();
}
void DrumLabPage::pasteBar()
{
    if (! isLab() || barClip.empty()) return; follow = false; refresh(); const int p = pat, b = page, ins = proc.editorState.instrument; const auto& t = kit()->pattern[(size_t) p]; const auto name = "BAR " + juce::String (b + 1) + " OF PATTERN " + juce::String (p + 1);
    if (t.bar (b) == barClip) { say (name + " IS THE SAME ALREADY"); return; }
    juce::Component::SafePointer<DrumLabPage> s (this); auto now = [s, p, b, ins, name, v = barClip] { if (! s || ! s->isLab() || s->proc.editorState.instrument != ins || b >= s->kit()->pattern[(size_t) p].bars) return; s->edit ("DRUM LAB: PASTE BAR", false, [=] (DrumKit& q) { q.pattern[(size_t) p].setBar (b, v); q.compile (p); }); s->say ("PASTED INTO " + name); };
    const int n = t.hitsInBar (b); if (n == 0) { now(); return; }
    showMenu (name + " HAS " + juce::String (n) + (n == 1 ? " STEP" : " STEPS"), { { "REPLACE THE BAR WITH THE COPIED ONE (UNDO BRINGS IT BACK)", now }, { "CANCEL", [] {} } });
}
void DrumLabPage::clearBar()
{
    if (! isLab()) return; follow = false; const int p = pat, b = page; edit ("DRUM LAB: CLEAR BAR", false, [=] (DrumKit& q) { q.pattern[(size_t) p].setBar (b, std::vector<DrumStep> ((size_t) DrumPattern::kBarSteps)); q.compile (p); });
    say ("BAR " + juce::String (b + 1) + " OF PATTERN " + juce::String (p + 1) + " CLEARED - THE OTHER BARS AND THE KIT STAY (UNDO BRINGS IT BACK)");
}
// ---- as audio
void DrumLabPage::askAudio()
{
    if (job != nullptr) { job->requestStop(); say ("STOPPING THE EXPORT - NOTHING WILL BE MADE"); return; }
    if (audioWhat == 0) { startAudio (0); return; }
    juce::Component::SafePointer<DrumLabPage> s (this); const int w = audioWhat; const auto name = juce::File::createLegalFileName (juce::String (proc.song.instruments[(size_t) proc.editorState.instrument].name) + " " + juce::String (pat + 1) + ".wav");
    chooser = std::make_unique<juce::FileChooser> (w == 2 ? "Export stems: each lane's name goes after this one" : "Export the pattern", place (storage::Place::Exports, startFolder ({}, "drumAudioFolder")).getChildFile (name), "*.wav");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [s, w] (const juce::FileChooser& c) { if (s && c.getResult() != juce::File()) { prefs().setValue ("drumAudioFolder", c.getResult().getParentDirectory().getFullPathName()); s->startAudio (w, c.getResult().withFileExtension ("wav")); } });
}
bool DrumLabPage::startAudio (int w, const juce::File& to)
{
    const auto* k = kit(); if (k == nullptr) return false; const int ins = proc.editorState.instrument; const auto& p = k->pattern[(size_t) pat];
    if (job != nullptr || RenderJob::live() > 0) { say ("NOT STARTED: " + RenderJob::busyText()); return false; }
    if (w == 0 && firstFreeInstrument (proc.song) < 0) { say ("CAN'T BOUNCE: ALL 63 INSTRUMENTS ARE IN USE"); return false; }
    if (w == 3 && k->solo == 0) { say ("NO LANE IS IN SOLO: PRESS S ON THE LANES TO EXPORT"); return false; }
    proc.capturePluginStates(); auto j = std::make_unique<Render>(); j->what = w; j->to = to; j->tails = tails; j->lines = p.lines(); j->name = juce::String (proc.song.instruments[(size_t) ins].name) + " " + juce::String (pat + 1);
    j->rate = w == 0 ? 44100.0 : proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0; proc.withLock ([&] { j->opts = proc.player.options; });
    if (w == 2) { for (int l = 0; l < kDrumLanes; ++l) if (p.hitsIn (l) > 0 && k->laneUsed (l) && k->heard (l)) { j->parts.push_back (drumBounceSong (proc.song, ins, pat, (uint16_t) (1 << l))); j->names.push_back (juce::String (l + 1).paddedLeft ('0', 2) + " " + juce::File::createLegalFileName (juce::String (k->song.instruments[(size_t) l].name))); } }
    else { j->parts.push_back (drumBounceSong (proc.song, ins, pat, w == 3 ? k->solo : (uint16_t) 0)); j->names.push_back ({}); }
    if (j->parts.empty()) { say ("NOTHING TO EXPORT: NO LANE THAT IS HEARD HAS A HIT AND A SAMPLE"); return false; }
    std::vector<juce::String> missing; j->fx.resize (j->parts.size()); j->synths.resize (j->parts.size());
    for (size_t i = 0; i < j->parts.size(); ++i) { j->plug.push_back (std::make_unique<HeldPlugins>()); const auto needs = renderNeeds (*j->parts[i].song, j->parts[i].range); holdPlugins (*j->plug.back(), *j->parts[i].song, j->rate, proc.pluginFactory(), proc.synthFactory(), missing, j->fx[i], j->synths[i], &needs); }
    if (! missing.empty()) { j->requestStop(); j->go (true); say ("NOT EXPORTED: " + missing.front() + " COULDN'T BE LOADED, AND IT WOULDN'T SOUND THE SAME WITHOUT IT"); return false; }
    job = std::move (j); job->go (false); say ("RENDERING PATTERN " + juce::String (pat + 1) + " AWAY FROM THE PLAYING SOUND"); refresh(); return true;
}
void DrumLabPage::finishAudio()
{
    auto j = std::move (job); refresh();
    if (j->cancelled || j->stopAsked()) { say ("EXPORT CANCELLED - NOTHING MADE"); return; }
    if (! j->ok) { say ("NOT EXPORTED: " + juce::String (j->error)); return; }
    float peak = 0; for (const auto& r : j->made) { float one = 0; if (! renderAudioValid (r, &one)) { say ("NOTHING MADE: THE RENDER HAD BROKEN AUDIO"); return; } peak = std::max (peak, one); }
    if (peak < 1.0e-5f) { say ("NOTHING MADE: IT CAME OUT SILENT"); return; }
    if (j->what == 0)
    {
        const int slot = firstFreeInstrument (proc.song); if (slot < 0) { say ("CAN'T BOUNCE: ALL 63 INSTRUMENTS ARE IN USE"); return; }
        auto made = bouncedInstrument (j->made[0], j->rate, j->name.substring (0, 22).toStdString()); proc.history.instrument (slot, "BOUNCE " + j->name); proc.withLock ([&] { std::swap (proc.song.instruments[(size_t) slot], made); });
        say (j->name.toUpperCase() + " IS INSTRUMENT " + hex2 (slot + 1) + " NOW: C-3 PLAYS IT AS IT WAS"); if (onBounced) onBounced (slot); refresh(); return;
    }
    std::vector<std::pair<juce::File, const BounceResult*>> out;
    for (size_t i = 0; i < j->made.size(); ++i) out.push_back ({ j->names[i].isEmpty() ? j->to : j->to.getSiblingFile (j->to.getFileNameWithoutExtension() + " " + j->names[i] + ".wav"), &j->made[i] });
    // (the stems' own names weren't in the save dialog: one that is there already is never written over)
    if (j->what == 2) for (auto& [f, r] : out) if (f.existsAsFile()) { say ("NOTHING WRITTEN: " + f.getFileName().toUpperCase() + " IS THERE ALREADY - GIVE THE STEMS ANOTHER NAME"); return; }
    juce::String e; if (! writeBounceWavs (out, j->rate, e)) { say ("NOTHING WRITTEN: " + e); return; }
    stemsWritten = (int) out.size(); say (out.size() == 1 ? "WRITTEN: " + out[0].first.getFileName().toUpperCase() : juce::String ((int) out.size()) + " STEMS WRITTEN, ALL THE SAME LENGTH");
}
// ---- samples
bool DrumLabPage::isInterestedInFileDrag (const juce::StringArray& f) { return isLab() && f.size() > 0; }
void DrumLabPage::filesDropped (const juce::StringArray& files, int x, int y)
{
    const auto p = body->getLocalPoint (this, juce::Point<int> (x, y)).toFloat(); int l = body->laneAt (p); if (l < 0) l = lane; int put = 0;
    for (int k = 0; k < files.size() && l + k < kDrumLanes; ++k) put += loadFile (l + k, juce::File (files[k])); if (put > 1) say (juce::String (put) + " SAMPLES INTO LANES " + juce::String (l + 1) + " TO " + juce::String (l + put)); lane = l; refresh();
}
bool DrumLabPage::loadFile (int l, const juce::File& f) { Instrument made; juce::String err; if (! importSample (f, made, err)) { say ("ERROR: " + err); return false; } return putSample (l, made, f, kit() != nullptr && kit()->laneUsed (l)); }
bool DrumLabPage::putSample (int l, const Instrument& made, const juce::File& from, bool keep)
{
    if (! isLab() || l < 0 || l >= kDrumLanes || ! made.hasData()) return false; const auto name = (made.name.empty() ? from.getFileNameWithoutExtension() : juce::String (made.name)).substring (0, 22).toStdString();
    editWhole ("DRUM LAB: SAMPLE INTO LANE " + juce::String (l + 1), [&] (DrumKit& q)
    {
        if (! keep) { q.setLane (l, made, name); q.song.instruments[(size_t) l].sourcePath = from.getFullPathName().toStdString(); return; }
        auto& x = q.song.instruments[(size_t) l]; x.data = made.data; x.dataR = made.dataR; x.rate = made.rate; x.natRate = made.natRate; x.playStart = x.playEnd = 0; x.loopStart = made.loopStart; x.loopLength = made.loopLength; x.slices.clear(); x.stretchSrc = {}; x.name = name; x.sourcePath = from.getFullPathName().toStdString();   // (its settings, effects and modulation stay)
    });
    lane = l; refresh(); if (! proc.player.isPlaying()) hear (l); say ("LANE " + juce::String (l + 1) + ": " + juce::String (name).toUpperCase() + (keep ? " (THE LANE'S SETTINGS KEPT)" : "")); return true;
}
bool DrumLabPage::copyFrom (int l, int i)
{
    if (! isLab() || i < 0 || i >= kMaxInstruments || ! proc.song.instruments[(size_t) i].hasData() || proc.song.instruments[(size_t) i].isPlugin()) return false; bool ok = false;
    editWhole ("DRUM LAB: INSTRUMENT INTO LANE " + juce::String (l + 1), [&] (DrumKit& q) { ok = copyInstrumentToLane (proc.song, i, q, l); }); lane = l; refresh(); say (ok ? "LANE " + juce::String (l + 1) + " IS A COPY OF INSTRUMENT " + hex2 (i + 1) + " - CHANGING ONE DOESN'T CHANGE THE OTHER" : juce::String ("IT COULDN'T BE COPIED")); return ok;
}
// ---- kits, patterns, commands
void DrumLabPage::kitMenu()
{
    juce::Component::SafePointer<DrumLabPage> s (this); const auto dir = place (storage::Place::DrumKits, storage::standard (storage::Place::DrumKits)); const auto name = isLab() ? juce::File::createLegalFileName (juce::String (proc.song.instruments[(size_t) proc.editorState.instrument].name)) : juce::String ("KIT");
    showMenu ("DRUM LAB KIT", { { "SAVE KIT... (SAMPLES, PATTERNS, SETTINGS, EFFECTS, MODULATION)", [s, dir, name] { if (! s) return; if (! storage::isSet (storage::Place::DrumKits)) dir.createDirectory(); s->chooser = std::make_unique<juce::FileChooser> ("Save drum kit", dir.getChildFile (name + ".prvkit"), "*.prvkit"); s->chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [s] (const juce::FileChooser& c) { if (! s || c.getResult() == juce::File() || ! s->isLab()) return; juce::String e; const auto f = c.getResult().withFileExtension ("prvkit"); s->say (saveKitFile (*s->kit(), f, e) ? "KIT SAVED: " + f.getFileName().toUpperCase() : "NOT SAVED: " + e); }); } },
                                { "LOAD KIT... (THIS KIT AND ITS PATTERNS GO; UNDO BRINGS THEM BACK)", [s, dir] { if (! s) return; s->chooser = std::make_unique<juce::FileChooser> ("Load drum kit", dir, "*.prvkit"); s->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [s] (const juce::FileChooser& c) { if (! s || ! c.getResult().existsAsFile()) return; auto k = std::make_shared<DrumKit>(); juce::String e; if (! loadKitFile (c.getResult(), *k, e)) { s->say ("NOT LOADED: " + e); return; } s->editWhole ("DRUM LAB: LOAD KIT", [k] (DrumKit& q) { q = *k; }); s->say ("KIT LOADED: " + c.getResult().getFileName().toUpperCase()); }); } } });
}
void DrumLabPage::patternMenu()
{
    juce::Component::SafePointer<DrumLabPage> s (this); const auto dir = place (storage::Place::DrumPatterns, storage::standard (storage::Place::DrumPatterns)); const int p = pat;
    std::vector<MenuItem> m {
        { "DUPLICATE TO THE NEXT EMPTY PATTERN", [s, p] { if (! s || ! s->isLab()) return; int to = -1; for (int k = 0; k < kDrumPatterns && to < 0; ++k) if (k != p && s->kit()->pattern[(size_t) k].empty()) to = k; if (to < 0) { s->say ("ALL EIGHT PATTERNS HAVE STEPS - CLEAR ONE FIRST"); return; } s->edit ("DRUM LAB: DUPLICATE PATTERN", false, [p, to] (DrumKit& q) { q.pattern[(size_t) to] = q.pattern[(size_t) p]; q.compile (to); }); s->showPattern (to); s->say ("PATTERN " + juce::String (p + 1) + " DUPLICATED TO " + juce::String (to + 1)); } },
        { "SAVE PATTERN...", [s, p, dir] { if (! s) return; if (! storage::isSet (storage::Place::DrumPatterns)) dir.createDirectory(); s->chooser = std::make_unique<juce::FileChooser> ("Save pattern", dir.getChildFile ("Pattern " + juce::String (p + 1) + ".prvpat"), "*.prvpat"); s->chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [s, p] (const juce::FileChooser& c) { if (! s || c.getResult() == juce::File() || ! s->isLab()) return; juce::String e; const auto f = c.getResult().withFileExtension ("prvpat"); s->say (savePatternFile (s->kit()->pattern[(size_t) p], f, e) ? "PATTERN SAVED: " + f.getFileName().toUpperCase() : "NOT SAVED: " + e); }); } },
        { "LOAD PATTERN... (OVER THIS ONE; UNDO BRINGS IT BACK)", [s, p, dir] { if (! s) return; s->chooser = std::make_unique<juce::FileChooser> ("Load pattern", dir, "*.prvpat"); s->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [s, p] (const juce::FileChooser& c) { if (! s || ! c.getResult().existsAsFile()) return; auto d = std::make_shared<DrumPattern>(); juce::String e; if (! loadPatternFile (c.getResult(), *d, e)) { s->say ("NOT LOADED: " + e); return; } s->edit ("DRUM LAB: LOAD PATTERN", false, [d, p] (DrumKit& q) { q.pattern[(size_t) p] = *d; q.compile (p); }); }); } } };
    if (isLab()) for (int b = 2; b <= kDrumMaxBars; b *= 2) if (b > kit()->pattern[(size_t) p].bars) m.push_back ({ "EXTEND WITH EMPTY BARS, TO " + juce::String (b) + " BARS", [s, b] { if (s) s->lengthen (b, false); } });
    showMenu ("PATTERN " + juce::String (p + 1), std::move (m));
}
void DrumLabPage::commandMenu()
{
    // (what works on one drum. F, B, D, E6 and EE move the whole song, ! and % are the channel's sends: on the note that plays the lab, not in it)
    struct C { const char* n; int cmd, param; }; const int K = cmdLetter ('K'), U = cmdLetter ('U'), Pp = cmdLetter ('P'); const C all[] = { { "NO COMMAND", 0, 0 }, { "EF5  FADE OUT OVER 5 MS", 0xE, 0xF5 }, { "E33  FADE OUT OVER 3 TICKS", 0xE, 0x33 }, { "K80  CHANCE 50%", K, 0x80 }, { "KC0  CHANCE 75%", K, 0xC0 }, { "U01  REVERSE", U, 1 }, { "P40  FROM A QUARTER IN", Pp, 0x40 }, { "P80  FROM HALF WAY", Pp, 0x80 }, { "A04  VOLUME DOWN", 0xA, 4 }, { "?12  EVERY OTHER TIME ROUND", kCmdCond, 0x12 }, { "EC2  CUT AFTER 2 TICKS", 0xE, 0xC2 } };
    juce::Component::SafePointer<DrumLabPage> s (this); std::vector<MenuItem> m; for (const auto& c : all) m.push_back ({ c.n, [s, c] { if (s) s->edit ("DRUM LAB: STEP COMMAND", false, [s, c] (DrumKit& q) { auto& p = q.pattern[(size_t) s->pat]; if (s->selLane < 0 || s->selStep >= p.lines()) return; auto& t = p.at (s->selLane, s->selStep); t.cmd = (uint8_t) c.cmd; t.param = (uint8_t) c.param; q.compile (s->pat); }); } });
    showMenu ("THE STEP'S COMMAND", std::move (m));
}
}
