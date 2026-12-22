// Paula's Revenge - (PW08, D4; CP16 review s8) the BOUNCE dialog - see BouncePanel.h
#include "BouncePanel.h"
#include <map>
#include <set>
#include "../engine/BuiltinSynths.h"
#include "ChoiceBox.h"
#include "modern/ModernTheme.h"
#include "Tooltips.h"
#include "../PluginProcessor.h"
#include "../SongFile.h"

namespace prv::ui
{
// the render, away from the playing sound: its own Player on a copy of the song, on a thread of its own (progress after each piece;
// CANCEL stops it at once and nothing is made)
struct BouncePanel::Job : private juce::Thread
{
    Job() : juce::Thread ("PRV BOUNCE") {}
    ~Job() override { stop = true; stopThread (10000); }
    std::unique_ptr<Song> song;
    PaulaOptions opts;
    double rate = 48000.0;
    BounceRange range;
    std::function<std::unique_ptr<PluginSynth> (int, const Instrument&, double)> synths;
    std::function<std::unique_ptr<Effect> (int, const FxSlot&, double)> plugins;
    std::atomic<bool> stop { false }, finished { false };
    std::atomic<bool>* hold = nullptr;
    std::atomic<bool> offMessageThread { false };
    std::atomic<double> prog { 0.0 };
    bool ok = false;
    std::string error;
    std::unique_ptr<BounceResult> result = std::make_unique<BounceResult>();
    void go (bool thisThread)
    {
        range.progress = [this] (double p) { prog.store (p); return ! stop.load(); };
        if (thisThread) { run(); return; }
        startThread();
    }
    void run() override
    {
        offMessageThread.store (! juce::MessageManager::existsAndIsCurrentThread());
        while (hold != nullptr && hold->load() && ! stop.load()) juce::Thread::sleep (1);
        if (stop.load()) { ok = false; error = "CANCELLED"; finished.store (true); return; }
        ok = bounceRange (*song, opts, rate, range, *result, synths, error, plugins);
        finished.store (true);
    }
};

// ---- (CP17 review s6) hosted plug-ins for a render. Their lifecycle - made (with their saved state), prepared at the render's rate and
// destroyed - happens on the message thread, where AU and VST3 expect it; the render thread only plays them (process / reset /
// parameters, as an audio thread does). Each instance is handed out once; its stand-in owns nothing, so the render's player can end on
// its own thread and the instance is released here afterwards.
struct HeldEffect : Effect
{
    Effect* in;
    explicit HeldEffect (Effect* e) : in (e) {}
    void prepare (double) override {}   // (prepared at the render's rate on the message thread)
    void reset() override { in->reset(); }
    void process (float* l, float* r, int n, const float* p, double bpm) override { in->process (l, r, n, p, bpm); }
    void setParameter (int i, float v) override { in->setParameter (i, v); }
    int latency() const override { return in->latency(); }
    void setTransport (double ppq, bool playing, bool hit) override { in->setTransport (ppq, playing, hit); }
    int position() const override { return in->position(); }
    void setEnhanced (bool on) override { in->setEnhanced (on); }
    float gainReductionDb() const override { return in->gainReductionDb(); }
};
struct HeldSynth : PluginSynth
{
    PluginSynth* in;
    explicit HeldSynth (PluginSynth* s) : in (s) {}
    void prepare (double, int) override {}   // (prepared on the message thread)
    void noteOn (int n, int v, int o) override { in->noteOn (n, v, o); }
    void noteOff (int n, int o) override { in->noteOff (n, o); }
    void allNotesOff (int o) override { in->allNotesOff (o); }
    void pitchBend (int v, int o) override { in->pitchBend (v, o); }
    void controller (int c, int v, int o) override { in->controller (c, v, o); }
    void setParameter (int i, float v) override { in->setParameter (i, v); }
    void setParameterAt (int i, float v, int o) override { in->setParameterAt (i, v, o); }
    void render (float* l, float* r, int n) override { in->render (l, r, n); }
    int latency() const override { return in->latency(); }
    void update (const Instrument& x) override { in->update (x); }
    void restoreParameter (int i) override { in->restoreParameter (i); }
    void lineVolume (int c) override { in->lineVolume (c); }
    void updateSong (const Song& s) override { in->updateSong (s); }
    void transport (double ppq, double bpm, bool playing) override { in->transport (ppq, bpm, playing); }
};
struct BouncePanel::Held
{
    std::map<int, std::unique_ptr<Effect>> fx;
    std::map<int, std::unique_ptr<PluginSynth>> synths;
    std::set<int> fxGiven, synthsGiven;   // (touched by the render thread only, while it runs)
};

BouncePanel::BouncePanel (PaulaProcessor& p) : proc (p)
{
    setWantsKeyboardFocus (true);
    getProperties().set ("prvModern", true);   // (MUTATOR / POLAR: drawn the modern way; the pixel skins as theirs)
    for (int k = 0; k < 3; ++k)
    {
        whatBtn[k].setClickingTogglesState (false); whatBtn[k].onClick = [this, k] { setWhat (k); }; addAndMakeVisible (whatBtn[k]);
        modeBtn[k].setClickingTogglesState (false); modeBtn[k].onClick = [this, k] { setMode (k); }; addAndMakeVisible (modeBtn[k]);
        normBtn[k].setClickingTogglesState (false); normBtn[k].onClick = [this, k] { setNormalise (k); }; addAndMakeVisible (normBtn[k]);
    }
    for (int k = 0; k < 4; ++k) { fxBtn[k].setClickingTogglesState (false); fxBtn[k].onClick = [this, k] { setFx (k); }; addChildComponent (fxBtn[k]); }
    cloneBtn.setClickingTogglesState (false); cloneBtn.onClick = [this] { setRemap (0); }; addChildComponent (cloneBtn);
    everywhereBtn.setClickingTogglesState (false); everywhereBtn.onClick = [this] { setRemap (1); }; addChildComponent (everywhereBtn);
    choiceBtn.onClick = [this]
    {
        juce::Component::SafePointer<BouncePanel> safe (this);
        std::vector<MenuItem> items;
        if (what == Group) for (int g : groupsHere()) items.push_back ({ groupLabel (g), [safe, g] { if (safe) safe->setGroup (g); } });
        else for (int i : instrumentsHere()) items.push_back ({ instrumentLabel (i), [safe, i] { if (safe) safe->setInstrument (i); } });
        showMenu (what == Group ? "WHICH GROUP?" : "WHICH INSTRUMENT?", std::move (items));
    };
    addAndMakeVisible (choiceBtn);
    bounceBtn.onClick = [this] { bounce(); };
    cancelBtn.onClick = [this] { cancel(); };
    resampleBtn.onClick = [this] { if (onClose) onClose(); if (onResample) onResample(); };
    addAndMakeVisible (bounceBtn); addAndMakeVisible (cancelBtn); addChildComponent (resampleBtn);
    setTip (&bounceBtn, "BOUNCE\nRender it now (away from the playing sound) and put the result in the song - one undo step");
    setTip (&cancelBtn, "CANCEL\nWhile rendering: stop at once, nothing made. Otherwise: close, nothing changed");
    setTip (&cloneBtn, "CLONE AND REMAP\nA new instrument (the bounce, with this one's EQ and effects) for this range only - this instrument and every other part stay as they are");
    setTip (&everywhereBtn, "REPLACE EVERYWHERE\nThis instrument becomes its bounce in every part listed - those parts will sound different");
    for (int k = 0; k < 3; ++k) setTip (&modeBtn[k], k == 0 ? "A  PROCESSED - NEW INSTRUMENT\nPrinted with its EQ and effects; nothing copied; the notes unchanged"
                                                  : k == 1 ? "B  RAW + ITS PROCESSING - NEW INSTRUMENT\nIts raw sound, its EQ and effects copied to the new one; the notes unchanged"
                                                           : "C  REPLACE IN PLACE\nThe instrument becomes its bounce and its notes here one note - the pattern changes (undo puts it back)");
}

BouncePanel::~BouncePanel() { stopTimer(); job.reset(); releaseHeld(); }   // (the render stopped and joined first; then its plug-ins go, here)

void BouncePanel::releaseHeld() { held.reset(); }

void BouncePanel::open (int block, int line0, int line1, int track0, int track1, bool hasSel, int inst)
{
    job.reset();
    scope = {};
    hasSelection = hasSel;
    scope.block = proc.song.safeBlock (block);
    const auto& b = proc.song.blocks[(size_t) scope.block];
    scope.line0 = hasSel ? line0 : 0; scope.line1 = hasSel ? line1 : b.lines - 1;
    scope.track0 = hasSel ? track0 : 0; scope.track1 = hasSel ? track1 : std::max (0, proc.song.numTracks - 1);
    const auto here = instrumentsHere();
    instrument = std::find (here.begin(), here.end(), inst) != here.end() ? inst : (here.empty() ? -1 : here.front());
    const auto gs = groupsHere();
    group = gs.empty() ? -1 : gs.front();
    what = hasSel && here.size() > 1 ? Highlighted : (instrument >= 0 ? OneInstrument : Highlighted);
    mode = 0; remap = -1; normalise = 0;   // (A: nothing in the pattern changes - D4; a replacement is chosen, never preselected; NORMALISE OFF - CP17 review s8)
    refresh();
    grabKeyboardFocus();
}

std::vector<int> BouncePanel::instrumentsHere() const { return scopeValid() ? instrumentsInRange (proc.song, scope) : std::vector<int>(); }

std::vector<int> BouncePanel::groupsHere() const
{
    std::vector<int> out;
    for (int g = 0; g < kGroups; ++g) if (mixroute::fed (proc.song.mixer, g)) out.push_back (g);
    return out;
}

juce::String BouncePanel::instrumentLabel (int i) const
{
    if (i < 0 || i >= kMaxInstruments || ! scopeValid()) return "NO INSTRUMENT HERE";
    juce::StringArray tr;
    for (int t = scope.track0; t <= scope.track1; ++t)
    {
        BounceRange one = scope; one.track0 = one.track1 = t;
        const auto ins = instrumentsInRange (proc.song, one);
        if (std::find (ins.begin(), ins.end(), i) != ins.end()) tr.add (juce::String (t + 1));
    }
    return juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + " " + juce::String (proc.song.instruments[(size_t) i].name).toUpperCase()
         + (tr.isEmpty() ? juce::String() : " (TRACK" + juce::String (tr.size() > 1 ? "S " : " ") + tr.joinIntoString (", ") + ")");
}

juce::String BouncePanel::groupLabel (int g) const
{
    if (g < 0) return "NO GROUP HAS ANYTHING GOING INTO IT";
    const auto& nm = proc.song.mixer.group[(size_t) g].name;
    return nm.empty() ? "GROUP " + juce::String (g + 1) : juce::String (nm).toUpperCase() + " (GROUP " + juce::String (g + 1) + ")";
}

void BouncePanel::setWhat (int w) { if (rendering()) return; what = juce::jlimit (0, 2, w); remap = -1; refresh(); }
void BouncePanel::setMode (int m) { if (rendering()) return; mode = juce::jlimit (0, 2, m); remap = -1; refresh(); }
void BouncePanel::setFx (int f) { if (rendering()) return; fx = juce::jlimit (0, 3, f); refresh(); }
void BouncePanel::setNormalise (int n) { if (rendering()) return; normalise = juce::jlimit (0, 2, n); refresh(); }
void BouncePanel::setRemap (int r) { if (rendering()) return; remap = juce::jlimit (-1, 1, r); refresh(); }
void BouncePanel::setInstrument (int i) { if (rendering()) return; instrument = i; remap = -1; refresh(); }
void BouncePanel::setGroup (int g) { if (rendering()) return; group = g; refresh(); }

BounceRange BouncePanel::renderRange() const
{
    BounceRange r = scope;
    r.normaliseDb = normalise == 0 ? 1.0f : normalise == 1 ? -0.3f : -1.0f;
    if (what == Group) { r.group = group; r.withFx = true; r.instrumentFx = true; return r; }
    r.onlyInstrument = instrument;
    r.instrumentFx = mode == 0; r.instrumentEq = mode == 0;   // (A: printed; B / C: its raw sound - its processing goes on the copy / slot)
    if (mode == 2)
    {
        const auto place = oneNotePlace (proc.song, instrument, scope);
        if (place.track >= 0) { auto rr = place.renderRange; rr.normaliseDb = r.normaliseDb; rr.onlyInstrument = instrument; rr.instrumentFx = false; rr.instrumentEq = false; return rr; }
    }
    return r;
}

std::vector<BouncePanel::Line> BouncePanel::happens() const
{
    std::vector<Line> out;
    if (! scopeValid()) { out.push_back ({ "THE SONG CHANGED SINCE THIS WAS OPENED - CLOSE AND OPEN BOUNCE AGAIN", 2 }); return out; }
    auto& song = proc.song;
    const int free = firstFreeInstrument (song);
    const juce::String freeName = free < 0 ? juce::String ("(NONE FREE - ALL 63 IN USE)") : juce::String::toHexString (free + 1).toUpperCase().paddedLeft ('0', 2);
    if (what == Highlighted)
    {
        out.push_back ({ "THE HIGHLIGHTED NOTES (EVERY INSTRUMENT IN THEM) BECOME A NEW SAMPLE INSTRUMENT " + freeName, 0 });
        out.push_back ({ fx == 0 ? "DRY: NO EFFECTS IN IT" : fx == 1 ? "IN IT: THE INSTRUMENTS' OWN INSERTS" : fx == 2 ? "IN IT: THE TRACKS' EQ, INSERTS, FADERS AND SENDS" : "IN IT: THE INSTRUMENTS' AND THE MIXER'S EFFECTS", 0 });
        out.push_back ({ "NOTHING IN THE PATTERN CHANGES; THE INSTRUMENTS THAT PLAYED IT STAY AS THEY ARE", 1 });
        return out;
    }
    if (what == Group)
    {
        if (group < 0) { out.push_back ({ "NO GROUP HAS ANYTHING GOING INTO IT HERE", 2 }); return out; }
        out.push_back ({ groupLabel (group) + "'S OUTPUT (AFTER ITS EQ, INSERTS AND FADER) BECOMES NEW INSTRUMENT " + freeName + ", AS RECORDED", 0 });
        out.push_back ({ "THE TRACKS ROUTED INTO IT (NESTED GROUPS' TOO), LINED UP AS THE LIVE MIX IS", 0 });
        out.push_back ({ "NOTHING IN THE PATTERN CHANGES; THE GROUP AND ITS TRACKS STAY AS THEY ARE", 1 });
        return out;
    }
    if (instrument < 0) { out.push_back ({ "NO INSTRUMENT PLAYS IN THIS RANGE", 2 }); return out; }
    const juce::String nm = instrumentLabel (instrument).upToFirstOccurrenceOf (" (", false, false);
    const auto moves = instrumentProcessingMoves (song, instrument, scope);
    const bool hosted = song.instruments[(size_t) instrument].isPlugin() && ! song.instruments[(size_t) instrument].isBuiltin();
    if (mode == 0)
    {
        out.push_back ({ "NEW INSTRUMENT " + freeName + ": " + nm + " WITH ITS EQ AND EFFECTS PRINTED IN, AS RECORDED (NO AMIGA SIDES OR VOICE MODEL A SECOND TIME)", 0 });
        if (moves.any()) out.push_back ({ "PRINTED TOO: WHAT MOVES ITS EFFECTS - " + juce::StringArray::fromLines (juce::String (moves.modulators.empty() ? "" : moves.modulators.front())).joinIntoString ("") + (moves.automation.empty() ? juce::String() : (moves.modulators.empty() ? "" : ", ") + juce::String (moves.automation.front())), 0 });
        out.push_back ({ "C-3 PLAYS IT. NOTHING IN THE PATTERN CHANGES - PUT IT WHERE YOU LIKE", 1 });
        return out;
    }
    if (mode == 1)
    {
        out.push_back ({ "NEW INSTRUMENT " + freeName + ": " + nm + "'S RAW SOUND, AS RECORDED", 0 });
        out.push_back ({ "COPIED TO IT: ITS EQ, UTILITY, INSERTS (PLUG-INS WITH THEIR SETTINGS, NEW EFFECT IDS) AND MACRO KNOBS", 0 });
        for (const auto& m : moves.modulators) out.push_back ({ "NOT COPIED - STAYS WITH " + nm + ": " + juce::String (m) + " (THE COPY'S EFFECTS STAY WHERE THEY ARE SET)", 2 });
        for (const auto& a : moves.automation) out.push_back ({ "NOT COPIED - STAYS WITH " + nm + ": " + juce::String (a), 2 });
        if (hosted) out.push_back ({ "THE PLUG-IN IS RENDERED INTO THE SAMPLE - NEVER LEFT PLAYING AS A SECOND SOUND", 1 });
        out.push_back ({ "NOTHING IN THE PATTERN CHANGES", 1 });
        return out;
    }
    const auto place = oneNotePlace (song, instrument, scope);
    if (place.track < 0) { out.push_back ({ "C CAN'T KEEP THIS PERFORMANCE: ANOTHER INSTRUMENT PLAYS ON EVERY TRACK IT USES HERE - CHOOSE A OR B", 2 }); return out; }
    const auto rep = instrumentOutsideScope (song, instrument, scope);
    const juce::String at = "LINE " + juce::String (place.line).paddedLeft ('0', 3) + ", TRACK " + juce::String (place.track + 1);
    if (rep.safe())
    {
        out.push_back ({ "SAFE: " + nm + " IS USED ONLY HERE (THE BLOCK IS AT " + juce::String (rep.blockPositions) + " SONG POSITION" + (rep.blockPositions == 1 ? ")" : "S)"), 3 });
        out.push_back ({ "REPLACED: " + nm + " BECOMES ITS RAW BOUNCE; ITS NOTES HERE BECOME ONE C-3 AT " + at + (place.tracks.size() > 1 ? "; ON ITS OTHER TRACKS ITS NOTES BECOME OFFS" : ""), 0 });
        out.push_back ({ "KEPT ON ITS SLOT, LIVE: ITS EQ, UTILITY, INSERTS, MACROS, MODULATORS AND AUTOMATION", 0 });
        for (const auto& c : rep.changes) out.push_back ({ juce::String (c), 2 });
        out.push_back ({ "EVERY OTHER INSTRUMENT'S NOTE AND EVERY COMMAND STAY. UNDO PUTS IT ALL BACK IN ONE STEP", 1 });
        return out;
    }
    out.push_back ({ nm + " IS ALSO USED OUTSIDE THIS RANGE - REPLACING IT WOULD CHANGE THOSE PARTS TOO:", 2 });
    for (const auto& o : rep.outside) out.push_back ({ "    " + juce::String (o), 2 });
    for (const auto& c : rep.changes) out.push_back ({ "    " + juce::String (c), 2 });
    if (rep.blockPositions > 1) out.push_back ({ "    THIS BLOCK PLAYS AT " + juce::String (rep.blockPositions) + " SONG POSITIONS: EACH WOULD PLAY THE ONE NOTE", 2 });
    out.push_back ({ remap == 0 ? "CHOSEN: CLONE AND REMAP - NEW INSTRUMENT " + freeName + " FOR THIS RANGE (ONE C-3 AT " + at + "); " + nm + " AND THE OTHER PARTS UNTOUCHED"
                   : remap == 1 ? "CHOSEN: REPLACE EVERYWHERE - " + nm + " BECOMES ITS BOUNCE IN EVERY PART LISTED ABOVE"
                                : "CHOOSE ONE BELOW - NOTHING IS REPLACED UNTIL YOU DO", remap < 0 ? 1 : 0 });
    return out;
}

bool BouncePanel::scopeValid() const
{
    if (scope.block < 0 || scope.block >= (int) proc.song.blocks.size()) return false;
    const auto& b = proc.song.blocks[(size_t) scope.block];
    return scope.line0 >= 0 && scope.line1 < b.lines && scope.line0 <= scope.line1 && scope.track0 >= 0 && scope.track1 < std::max (1, proc.song.numTracks) && scope.track0 <= scope.track1;
}

bool BouncePanel::canBounce (juce::String* why) const
{
    auto no = [why] (const juce::String& w) { if (why) *why = w; return false; };
    if (rendering()) return no ("RENDERING");
    if (! scopeValid()) return no ("THE SONG CHANGED - CLOSE AND OPEN BOUNCE AGAIN");
    if (what == Highlighted) return hasSelection ? true : no ("HIGHLIGHT SOME NOTES FIRST (DRAG OVER THEM)");
    if (what == Group) return group >= 0 ? true : no ("NO GROUP HAS ANYTHING GOING INTO IT");
    if (instrument < 0) return no ("NO INSTRUMENT PLAYS IN THIS RANGE");
    if (mode == 2)
    {
        if (oneNotePlace (proc.song, instrument, scope).track < 0) return no ("C CAN'T KEEP THIS PERFORMANCE - CHOOSE A OR B");
        if (! instrumentOutsideScope (proc.song, instrument, scope).safe() && remap < 0) return no ("CHOOSE CLONE AND REMAP OR REPLACE EVERYWHERE FIRST");
        if ((remap == 0 || ! instrumentOutsideScope (proc.song, instrument, scope).safe()) && remap != 1 && firstFreeInstrument (proc.song) < 0) return no ("ALL 63 INSTRUMENTS ARE IN USE");
        return true;
    }
    return firstFreeInstrument (proc.song) >= 0 ? true : no ("ALL 63 INSTRUMENTS ARE IN USE");
}

juce::String BouncePanel::applyLabel() const
{
    if (what != OneInstrument || mode != 2 || ! scopeValid()) return "BOUNCE";
    if (instrument >= 0 && ! instrumentOutsideScope (proc.song, instrument, scope).safe())
        return remap == 0 ? "BOUNCE (CLONE AND REMAP)" : remap == 1 ? "BOUNCE AND REPLACE EVERYWHERE" : "BOUNCE (CHOOSE ABOVE)";
    return "BOUNCE AND REPLACE";
}

bool BouncePanel::rendering() const { return job != nullptr && ! job->finished.load(); }
double BouncePanel::progress() const { return job != nullptr ? job->prog.load() : 0.0; }


void BouncePanel::bounce()
{
    juce::String why;
    if (! canBounce (&why)) { if (onStatus) onStatus ("CAN'T BOUNCE YET: " + why); return; }
    if (what == Highlighted)
    {
        const int f = fx;
        if (onClose) onClose();
        if (onBounceHighlighted) onBounceHighlighted (f);   // (as it always did: its own render, a new instrument)
        return;
    }
    proc.capturePluginStates();   // (plug-ins render with their current settings)
    job = std::make_unique<Job>();
    job->song = std::make_unique<Song> (proc.song);   // (a copy: the message thread is the song's only writer)
    startBytes = writeSong (*job->song);              // (CP17 review s7: the song as it was rendered - checked again before anything changes)
    proc.withLock ([&] { job->opts = proc.player.options; });
    job->rate = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
    renderRate = job->rate;
    job->range = renderRange();
    // (CP17 review s6) every hosted plug-in the render can use, made and prepared now, here; the render thread only plays them
    held = std::make_unique<Held>();
    pluginsLeftOut.clear();
    const auto realFx = testPluginFactory ? testPluginFactory : proc.pluginFactory();
    const auto realSynth = proc.synthFactory();
    const double rate = job->rate;
    for (int s = 0; s < kTotalSlots; ++s)
    {
        const auto& sl = job->song->mixer.slot (s);
        if (sl.type != FxType::Plugin) continue;
        if (auto e = realFx (s, sl, rate)) { e->prepare (rate); held->fx[s] = std::move (e); }
        else pluginsLeftOut.push_back (juce::String (sl.pluginName).toUpperCase());
    }
    for (int i = 0; i < kMaxInstruments; ++i)
    {
        const auto& in = job->song->instruments[(size_t) i];
        if (! in.isPlugin() || in.isBuiltin() || in.isMidiOut() || in.isCvOut()) continue;
        if (auto sy = realSynth (i, in, rate)) { sy->prepare (rate, MixerEngine::kMaxBlock); held->synths[i] = std::move (sy); }
        else pluginsLeftOut.push_back (juce::String (in.pluginName).toUpperCase());
    }
    heldPlugins = (int) (held->fx.size() + held->synths.size());
    auto* h = held.get();
    job->plugins = [h] (int s, const FxSlot&, double) -> std::unique_ptr<Effect>
    {
        auto it = h->fx.find (s);
        if (it == h->fx.end() || ! h->fxGiven.insert (s).second) return nullptr;   // (never one instance played twice)
        return std::make_unique<HeldEffect> (it->second.get());
    };
    job->synths = [h] (int i, const Instrument& in, double sr) -> std::unique_ptr<PluginSynth>
    {
        if (in.isBuiltin()) return createBuiltinSynth (in, sr);   // (a built-in synth: plain C++, made where it plays)
        auto it = h->synths.find (i);
        if (it == h->synths.end() || ! h->synthsGiven.insert (i).second) return nullptr;
        return std::make_unique<HeldSynth> (it->second.get());
    };
    job->hold = &holdForTest;
    if (onStatus) onStatus ("RENDERING AWAY FROM THE PLAYING SOUND - CANCEL STOPS AT ONCE");
    refresh();
    job->go (false);
    startTimerHz (30);
}

void BouncePanel::cancel()
{
    if (rendering()) { job->stop = true; if (onStatus) onStatus ("BOUNCE CANCELLED - NOTHING MADE"); return; }
    if (onClose) onClose();
}

void BouncePanel::timerCallback()
{
    repaint();
    if (job == nullptr || ! job->finished.load()) return;
    stopTimer();
    auto j = std::move (job);
    ranOffMessageThread = j->offMessageThread.load();
    const bool ok = j->ok;
    const std::string err = j->error;
    auto res = std::move (j->result);
    j.reset();          // (its thread has ended: joined)
    releaseHeld();      // (the render's plug-ins released here, on the message thread)
    finish (ok, err, std::move (res));
}

void BouncePanel::finish (bool ok, const std::string& error, std::unique_ptr<BounceResult> res)
{
    refresh();
    if (! ok || res == nullptr)
    {
        if (onStatus) onStatus (error == "CANCELLED" ? juce::String ("BOUNCE CANCELLED - NOTHING MADE") : "CAN'T BOUNCE: " + juce::String (error));
        return;
    }
    // (CP17 review s7) nothing is committed from a stale render: the live song must be exactly the one rendered (its plug-ins' settings
    // taken again first). An edit, an undo or redo, another song loaded - anything - while it rendered: the result is thrown away, the
    // song and the undo list stay as they are, and the user bounces again (WHAT HAPPENS then says what would happen now)
    proc.capturePluginStates();
    if (! scopeValid() || writeSong (proc.song) != startBytes)
    {
        startBytes.reset();
        if (onStatus) onStatus ("NOTHING MADE: THE SONG CHANGED WHILE IT RENDERED - BOUNCE AGAIN TO SEE WHAT WOULD HAPPEN NOW");
        if (onClose) onClose();
        return;
    }
    startBytes.reset();
    const bool replace = what == OneInstrument && mode == 2;
    const bool safe = replace && instrumentOutsideScope (proc.song, instrument, scope).safe();
    const BounceApply how = what != OneInstrument ? BounceApply::NewInstrument : mode == 0 ? BounceApply::NewInstrument : mode == 1 ? BounceApply::NewWithProcessing
                          : (safe || remap == 1) ? BounceApply::ReplaceInPlace : BounceApply::CloneAndRemap;
    const juce::String src = what == Group ? groupLabel (group) : instrumentLabel (instrument).upToFirstOccurrenceOf (" (", false, false);
    const juce::String name = (juce::String (what == Group ? "BOUNCE G " : mode == 0 ? "BOUNCE A " : mode == 1 ? "BOUNCE B " : "BOUNCE C ") + src.fromFirstOccurrenceOf (" ", false, false)).substring (0, 22);
    auto next = std::make_unique<Song> (proc.song);
    int slot = -1; std::string err;
    if (! applyBounce (*next, how, what == Group ? -1 : instrument, scope, *res, renderRate, name.toStdString(), slot, err))
    {
        if (onStatus) onStatus ("CAN'T BOUNCE: " + juce::String (err));
        return;
    }
    const juce::String label = how == BounceApply::ReplaceInPlace ? "BOUNCE AND REPLACE " + src : how == BounceApply::CloneAndRemap ? "BOUNCE (CLONE AND REMAP) " + src : "BOUNCE " + src;
    proc.history.wholeSong (label);
    proc.exchangeSong (*next);   // (one undo step puts it all back)
    proc.updateMixerEffects();
    const juce::String num = juce::String::toHexString (slot + 1).toUpperCase().paddedLeft ('0', 2);
    juce::String m = how == BounceApply::ReplaceInPlace ? "BOUNCED AND REPLACED: INSTRUMENT " + num + " IS ITS BOUNCE, ITS NOTES HERE ONE C-3"
                   : how == BounceApply::CloneAndRemap ? "BOUNCED TO NEW INSTRUMENT " + num + " - THIS RANGE PLAYS IT (ONE C-3); THE ORIGINAL AND THE OTHER PARTS UNTOUCHED"
                   : "BOUNCED TO NEW INSTRUMENT " + num + " (" + juce::String (res->left.size() / renderRate, 2) + " S) - C-3 PLAYS IT AS RECORDED; THE PATTERN UNCHANGED";
    if (res->gainDb != 0.0f) m << " - NORMALISED " << juce::String (res->gainDb, 1) << " DB";
    if (res->tailCut) m << " - ITS TAIL WAS CUT AT 20 S";
    if (! res->leftOut.empty()) m << " - MIDI OUT ISN'T IN IT (HARDWARE)";
    if (onStatus) onStatus (m);
    if (onDone) onDone (slot);
    if (onClose) onClose();
}

void BouncePanel::refresh()
{
    const bool busy = rendering();
    for (int k = 0; k < 3; ++k) { whatBtn[k].setToggleState (what == k, juce::dontSendNotification); whatBtn[k].setEnabled (! busy); }
    for (int k = 0; k < 3; ++k) { modeBtn[k].setToggleState (mode == k, juce::dontSendNotification); modeBtn[k].setVisible (what == OneInstrument); modeBtn[k].setEnabled (! busy); }
    for (int k = 0; k < 4; ++k) { fxBtn[k].setToggleState (fx == k, juce::dontSendNotification); fxBtn[k].setVisible (what == Highlighted); fxBtn[k].setEnabled (! busy); }
    for (int k = 0; k < 3; ++k) { normBtn[k].setToggleState (normalise == k, juce::dontSendNotification); normBtn[k].setEnabled (! busy && what != Highlighted); }
    const bool askRemap = scopeValid() && what == OneInstrument && mode == 2 && instrument >= 0 && oneNotePlace (proc.song, instrument, scope).track >= 0
                          && ! instrumentOutsideScope (proc.song, instrument, scope).safe();
    cloneBtn.setVisible (askRemap); everywhereBtn.setVisible (askRemap);
    cloneBtn.setToggleState (remap == 0, juce::dontSendNotification); everywhereBtn.setToggleState (remap == 1, juce::dontSendNotification);
    choiceBtn.setVisible (what != Highlighted);
    choiceBtn.setButtonText (! scopeValid() ? juce::String ("-") : what == Group ? groupLabel (group) : instrumentLabel (instrument));
    resampleBtn.setVisible (what == Highlighted);
    bounceBtn.setButtonText (applyLabel());
    bounceBtn.setEnabled (canBounce());
    cancelBtn.setButtonText (busy ? "CANCEL (STOP)" : "CANCEL");
    resized();
    repaint();
}

bool BouncePanel::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey) { cancel(); return true; }
    if (k == juce::KeyPress::returnKey) { bounce(); return true; }
    return false;
}

void BouncePanel::resized()
{
    const bool mod = modern::appliesTo (*this);
    const float s = mod ? modern::live().scale : Theme::px / 3.0f;
    auto S = [s] (float v) { return v * s; };
    auto area = getLocalBounds().toFloat().reduced (S (16));
    titleArea = area.removeFromTop (S (52)); area.removeFromTop (S (8));
    whatArea = area.removeFromTop (S (112)); area.removeFromTop (S (8));
    modeArea = area.removeFromTop (S (200)); area.removeFromTop (S (8));
    footArea = area.removeFromBottom (S (64));
    optionsArea = area.removeFromBottom (S (100)); area.removeFromBottom (S (8));
    happensArea = area;
    auto inner = [&] (juce::Rectangle<float> r) { return r.withTrimmedTop (S (34)).reduced (S (16), S (8)); };
    {
        auto row = inner (whatArea).withHeight (S (54));
        for (int k = 0; k < 3; ++k) { whatBtn[k].setBounds (row.removeFromLeft (S (300)).reduced (S (4), 0).toNearestInt()); }
        row.removeFromLeft (S (16));
        choiceBtn.setBounds (row.toNearestInt());
    }
    {
        auto row = inner (modeArea);
        const float w3 = (row.getWidth() - S (24)) / 3.0f, w4 = (row.getWidth() - S (36)) / 4.0f;
        auto r3 = row;
        for (int k = 0; k < 3; ++k)
        {
            auto col = r3.removeFromLeft (w3); if (k < 2) r3.removeFromLeft (S (12));
            modeBtn[k].setBounds (col.removeFromTop (S (54)).toNearestInt());
            col.removeFromTop (S (8));
            modeText[k] = col;
        }
        auto r4 = row;
        for (int k = 0; k < 4; ++k) { fxBtn[k].setBounds (r4.removeFromLeft (w4).withHeight (S (54)).toNearestInt()); r4.removeFromLeft (S (12)); }
    }
    {
        auto box = inner (happensArea);
        auto keys = box.removeFromBottom (S (54));
        cloneBtn.setBounds (keys.removeFromLeft (keys.getWidth() * 0.55f).reduced (S (4), 0).toNearestInt());
        everywhereBtn.setBounds (keys.reduced (S (4), 0).toNearestInt());
    }
    {
        auto row = inner (optionsArea).withHeight (S (50));
        row.removeFromLeft (S (150));
        for (int k = 0; k < 3; ++k) normBtn[k].setBounds (row.removeFromLeft (S (130)).reduced (S (3), 0).toNearestInt());
        row.removeFromLeft (S (16));
        resampleBtn.setBounds (row.removeFromRight (S (420)).toNearestInt());
    }
    {
        auto row = footArea.reduced (0, S (6));
        cancelBtn.setBounds (row.removeFromRight (S (200)).toNearestInt());
        row.removeFromRight (S (12));
        bounceBtn.setBounds (row.removeFromRight (S (380)).toNearestInt());
    }
}

void BouncePanel::paint (juce::Graphics& g)
{
    const bool mod = modern::appliesTo (*this);
    const juce::String scopeText = "BLOCK " + juce::String (scope.block).paddedLeft ('0', 3) + "   LINES " + juce::String (scope.line0).paddedLeft ('0', 3) + " - "
                                 + juce::String (scope.line1).paddedLeft ('0', 3) + "   TRACKS " + juce::String (scope.track0 + 1) + " - " + juce::String (scope.track1 + 1)
                                 + (hasSelection ? "" : "   (THE WHOLE BLOCK)");
    const char* modeSays[3] = { "Its EQ, effects and what moves them printed into the sample. Nothing copied, so nothing twice. Your notes stay as they are.",
                                "Its sound before its EQ and effects; those copied to the new instrument (plug-ins with their states). Your notes stay as they are.",
                                "The instrument becomes its bounce, keeping its EQ and effects. Its notes here become one note. Undo puts it all back." };
    const auto lines = happens();
    const double p = progress();
    const bool busy = rendering();
    const juce::String opts = what == Highlighted ? "AS BOUNCE ALWAYS DID: 44100 HZ, A PLAIN SAMPLE INSTRUMENT"
                                                  : "TAIL: UNTIL QUIET (-90 DB FOR 1 S, AT MOST 20 S)   THE SESSION'S RATE   STEREO (MONO WHEN BOTH SIDES MATCH)   PLUG-IN DELAY TRIMMED";
    if (mod)
    {
        namespace M = modern;
        const auto& t = M::live();
        M::paint::window (g, getLocalBounds().toFloat(), t);
        auto title = titleArea;
        M::paint::text (g, "BOUNCE", title.removeFromLeft (t.s (220)), t.label (34), t.text, juce::Justification::centredLeft);
        M::paint::textFit (g, scopeText, title, t, true, t.muted, juce::Justification::centredRight, t.s (22));
        M::paint::plate (g, whatArea, t, "WHAT TO BOUNCE");
        M::paint::plate (g, modeArea, t, what == Highlighted ? "EFFECTS IN IT" : what == Group ? "WHAT IT MAKES" : "MODE");
        if (what == OneInstrument)
            for (int k = 0; k < 3; ++k)
            {
                g.setFont (t.labelLight (t.s (19))); g.setColour (mode == k ? t.text : t.muted);
                g.drawFittedText (modeSays[k], modeText[k].reduced (t.s (4), 0).toNearestInt(), juce::Justification::topLeft, 4, 1.0f);
            }
        else if (what == Group)
            M::paint::textFit (g, "A NEW INSTRUMENT FROM THE GROUP'S OUTPUT - NOTHING IN THE PATTERN CHANGES (A GROUP HAS NO MODES B OR C: IT HAS NO NOTES OF ITS OWN)",
                               modeArea.withTrimmedTop (t.s (34)).reduced (t.s (16), t.s (8)).withHeight (t.s (54)), t, false, t.text, juce::Justification::centredLeft, t.s (20));
        auto happensBox = M::paint::plate (g, happensArea, t, "WHAT HAPPENS").reduced (t.s (12), t.s (6));
        if (cloneBtn.isVisible()) happensBox.removeFromBottom (t.s (60));
        M::paint::well (g, happensBox, t, true);
        auto box = happensBox.reduced (t.s (14), t.s (8));
        const float lh = std::min (t.s (30), box.getHeight() / (float) std::max<size_t> (1, lines.size()));
        for (const auto& l : lines)
            M::paint::textFit (g, l.text, box.removeFromTop (lh), t, false, l.tone == 2 ? t.amber : l.tone == 1 ? t.muted : l.tone == 3 ? t.accent : t.text,
                               juce::Justification::centredLeft, std::min (t.s (21), lh * 0.8f));
        auto op = M::paint::plate (g, optionsArea, t, "OPTIONS").reduced (t.s (16), t.s (8)).withHeight (t.s (50));
        M::paint::text (g, "NORMALISE", op.removeFromLeft (t.s (150)), t.label (20), what == Highlighted ? t.disabledText : t.muted, juce::Justification::centredLeft);
        op.removeFromLeft (t.s (3 * 130 + 16));
        if (resampleBtn.isVisible()) op.removeFromRight (t.s (436));
        M::paint::textFit (g, opts, op, t, false, t.text, juce::Justification::centredLeft, t.s (18));
        auto foot = footArea.reduced (0, t.s (6));
        foot.removeFromRight (t.s (200 + 12 + 380 + 16));
        if (busy)
        {
            auto bar = foot.removeFromLeft (foot.getWidth() * 0.6f);
            M::paint::well (g, bar.reduced (0, t.s (16)), t);
            g.setColour (t.accent); g.fillRoundedRectangle (bar.reduced (0, t.s (16)).withWidth (bar.getWidth() * (float) juce::jlimit (0.0, 1.0, p)), t.s (3));
            foot.removeFromLeft (t.s (16));
            M::paint::textFit (g, "RENDERING " + juce::String ((int) std::lround (p * 100.0)) + "% - CANCEL STOPS AT ONCE, NOTHING MADE", foot, t, false, t.text, juce::Justification::centredLeft, t.s (20));
        }
        else
        {
            juce::String why;
            M::paint::textFit (g, canBounce (&why) ? juce::String ("RENDERED AWAY FROM THE PLAYING SOUND") : why, foot, t, false, canBounce() ? t.muted : t.amber, juce::Justification::centredLeft, t.s (19));
        }
        return;
    }
    // the pixel skins: the same words, plainly
    const float px = Theme::px;
    const auto& pal = Theme::palFor (*this);
    g.fillAll (pal.paper);
    PixelFont::drawLeft (g, "BOUNCE  " + scopeText, titleArea, px, pal.ink);
    for (auto* r : { &whatArea, &modeArea, &happensArea, &optionsArea }) { g.setColour (pal.faint); g.drawRect (*r, 1.0f); }
    auto box = happensArea.withTrimmedTop (px * 12).reduced (px * 4, px * 2);
    if (cloneBtn.isVisible()) box.removeFromBottom (px * 20);
    for (const auto& l : lines) PixelFont::drawLeft (g, l.text, box.removeFromTop (px * 9), px, l.tone == 2 ? pal.pressedInk : l.tone == 1 ? pal.faint : pal.ink);
    if (busy) PixelFont::drawLeft (g, "RENDERING " + juce::String ((int) std::lround (p * 100.0)) + "%", footArea, px, pal.ink);
}
} // namespace prv::ui
