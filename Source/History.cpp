#include <algorithm>
// Paula's Revenge - one undo/redo history for every page
#include "engine/DrumLab.h"
#include "History.h"
#include "PluginProcessor.h"
#include "engine/SongOps.h"
#include "engine/DuckRules.h"

History::Entry History::capture (Kind kind, int index) const
{
    const auto& song = proc.song;
    const auto& st = proc.editorState;
    Entry e;
    e.kind = kind;
    e.index = index;
    e.time = juce::Time::getMillisecondCounterHiRes() * 0.001;
    e.seqPos = st.seqPos; e.blockSel = st.block; e.instrument = st.instrument;
    switch (kind)
    {
        case Kind::Block:
            e.index = song.safeBlock (index);
            e.block = std::make_shared<prv::Block> (song.blocks[(size_t) e.index]);
            e.bytes = sizeof (prv::Cell) * prv::kMaxTracks * (size_t) prv::kMaxLines;
            break;
        case Kind::Structure:
            e.structure = std::make_shared<Structure> (Structure { song.blocks, song.sequence, song.sections, song.chords, song.chordsLegacy, {} });
            for (const auto& in : song.instruments) e.structure->phrases.push_back (in.phrases);   // (chords: converting old ones changes both)
            e.bytes = sizeof (prv::Cell) * prv::kMaxTracks * (size_t) prv::kMaxLines * song.blocks.size();
            break;
        case Kind::Instrument:
            e.index = juce::jlimit (0, prv::kMaxInstruments - 1, index);
            e.inst = std::make_shared<prv::Instrument> (song.instruments[(size_t) e.index]);
            // (NEW-022) a plug-in instrument's own settings as they are now, not as the last save / autosave captured them:
            // every caller gets it, so UNDO of BACK TO A SAMPLE, CLEAR or LOAD INSTRUMENT brings the plug-in back as it was
            if (e.inst->isPlugin())
                if (auto* sy = proc.synthAt (e.index)) e.inst->pluginState = sy->state();
            e.instFx = std::make_shared<std::array<prv::FxSlot, prv::kInstInserts>>();
            for (int k = 0; k < prv::kInstInserts; ++k) (*e.instFx)[(size_t) k] = song.mixer.inst[e.index][k];
            if (e.index < prv::kMixInstruments)
            {
                e.instMacro = std::make_shared<std::array<prv::InstMacro, prv::kInstMacros>>();
                for (int k = 0; k < prv::kInstMacros; ++k) (*e.instMacro)[(size_t) k] = song.mixer.instMacro[e.index][k];
            }
            e.bytes = (e.inst->data.size() + e.inst->dataR.size()) * sizeof (int16_t) + 256;
            if (const auto* k = e.inst->kit.get()) { e.bytes += 700000; for (const auto& l : k->song.instruments) e.bytes += (l.data.size() + l.dataR.size()) * sizeof (int16_t); }   // (item 34: a kit goes whole, its lanes' samples with it)
            break;
        case Kind::Mixer:
            e.mix = std::make_shared<prv::MixerSettings> (song.mixer);
            for (int i = 0; i < prv::kTotalSlots; ++i)   // (NEW-022: the effect plug-ins' settings as they are now)
                if (e.mix->slot (i).type == prv::FxType::Plugin)
                    if (auto* p = proc.pluginAt (i)) e.mix->slot (i).pluginState = p->state();
            e.bytes = sizeof (prv::MixerSettings);
            break;
        case Kind::Plugin:
        {
            const bool fx = index >= 100000;
            const int i = fx ? index - 100000 : index;
            std::vector<uint8_t> st;
            if (fx) { if (auto* p = proc.pluginAt (i)) st = p->state(); }
            else if (auto* sy = proc.synthAt (i)) st = sy->state();
            e.plug = std::make_shared<std::vector<uint8_t>> (std::move (st));
            e.bytes = e.plug->size() + 64;
            break;
        }
        case Kind::WholeSong:
        {
            proc.capturePluginStates();   // (the plug-ins' settings as they are now go into the copy)
            e.whole = std::make_shared<prv::Song> (song);
            size_t bytes = sizeof (prv::Song) + sizeof (prv::Cell) * prv::kMaxTracks * (size_t) prv::kMaxLines * song.blocks.size();
            for (const auto& in : song.instruments) bytes += (in.data.size() + in.dataR.size()) * sizeof (int16_t);
            e.bytes = bytes;
            break;
        }
        case Kind::Bank:
            e.index = juce::jlimit (-1, prv::kBankSlots - 1, index);
            e.bankTables = e.index < 0 ? std::make_shared<std::vector<prv::BankTable>> (song.tableBank.begin(), song.tableBank.end())
                                       : std::make_shared<std::vector<prv::BankTable>> (1, song.tableBank[(size_t) e.index]);
            e.bytes = sizeof (prv::BankTable) * e.bankTables->size();
            break;
        case Kind::TrackOrder:
            break;   // (made by trackOrder: the order alone)
        case Kind::Settings:
        {
            auto s = std::make_shared<Settings>();
            s->name = song.name; s->numTracks = song.numTracks; s->tempo = song.tempo; s->speed = song.speed;
            s->led = song.ledFilterAtStart;
            std::copy (std::begin (song.trackPan), std::end (song.trackPan), s->trackPan);
            std::copy (std::begin (song.trackChannel), std::end (song.trackChannel), s->trackChannel);
            s->trackNames = song.trackNames;
            s->notes = song.notes;
            s->tableCommands2 = song.tableCommands2;
            s->automationLegacy = song.automationLegacy; s->noteTimingLegacy = song.noteTimingLegacy; s->lateLevelLegacy = song.lateLevelLegacy; s->antiClick = song.antiClick; s->gritShut = song.gritShut; s->noteRelease = song.noteRelease;
            s->chords = song.chords; s->chordsLegacy = song.chordsLegacy;
            std::copy (std::begin (song.cvSources), std::end (song.cvSources), s->cvSources);
            s->cvFullScale = song.cvFullScale; s->cvDelayMs = song.cvDelayMs;
            s->grooveKind = song.grooveKind; s->grooveAmount = song.grooveAmount; s->drumLabGroove = song.drumLabGroove;
            e.settings = s;
            e.bytes = sizeof (Settings);
            break;
        }
    }
    return e;
}

void History::record (Kind kind, int index, const juce::String& label, bool merge)
{
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    if (merge && redoStack.empty() && ! undoStack.empty())
    {
        auto& last = undoStack.back();
        const int idx = kind == Kind::Block ? proc.song.safeBlock (index) : index;
        if (last.kind == kind && last.index == idx && last.label == label && now - last.time < 1.0)
        {
            last.time = now;          // keep the state from before the first change
            current = nextId++;
            return;
        }
    }
    auto e = capture (kind, index);
    e.label = label.toUpperCase();
    e.state = current;
    current = nextId++;
    undoStack.push_back (std::move (e));
    redoStack.clear();
    trim();
}

void History::trackOrder (const std::array<int, prv::kMaxTracks>& perm, const juce::String& label)
{
    Entry e;
    e.kind = Kind::TrackOrder;
    e.perm = prv::inverseTrackPerm (perm);   // (undo: back to where they were)
    e.label = label.toUpperCase();
    e.time = juce::Time::getMillisecondCounterHiRes() * 0.001;
    e.state = current;
    e.seqPos = proc.editorState.seqPos; e.blockSel = proc.editorState.block; e.instrument = proc.editorState.instrument;
    e.bytes = sizeof (Entry);
    current = nextId++;
    undoStack.push_back (std::move (e));
    redoStack.clear();
    trim();
}

void History::block (int b, const juce::String& label, bool merge)      { record (Kind::Block, b, label, merge); }
void History::structure (const juce::String& label)                      { record (Kind::Structure, 0, label, false); }
void History::instrument (int i, const juce::String& label, bool merge)  { record (Kind::Instrument, i, label, merge); }
void History::settings (const juce::String& label, bool merge)           { record (Kind::Settings, 0, label, merge); }
void History::mixer (const juce::String& label, bool merge)              { record (Kind::Mixer, 0, label, merge); }
void History::bank (int slot, const juce::String& label, bool merge)     { record (Kind::Bank, slot, label, merge); }
void History::wholeSong (const juce::String& label)                      { record (Kind::WholeSong, 0, label, false); }

void History::pluginState (bool fx, int index, std::vector<uint8_t> before, const juce::String& label)
{
    Entry e;
    e.kind = Kind::Plugin;
    e.index = fx ? 100000 + index : index;
    e.time = juce::Time::getMillisecondCounterHiRes() * 0.001;
    const auto& st = proc.editorState;
    e.seqPos = st.seqPos; e.blockSel = st.block; e.instrument = st.instrument;
    e.plug = std::make_shared<std::vector<uint8_t>> (std::move (before));
    e.bytes = e.plug->size() + 64;
    e.label = label.toUpperCase();
    e.state = current;
    current = nextId++;
    undoStack.push_back (std::move (e));
    redoStack.clear();
    trim();
}

void History::relabelLast (const juce::String& label)
{
    if (! undoStack.empty()) undoStack.back().label = label.toUpperCase();
}

void History::dropLast()
{
    if (undoStack.empty()) return;
    current = undoStack.back().state;
    undoStack.pop_back();
}

void History::trim()
{
    size_t total = 0;
    for (const auto& e : undoStack) total += e.bytes;
    for (const auto& e : redoStack) total += e.bytes;
    while (undoStack.size() > 1 && ((int) undoStack.size() > kMaxSteps || total > kMaxBytes))
    {
        total -= undoStack.front().bytes;
        undoStack.erase (undoStack.begin());
    }
}

void History::apply (Entry& e)
{
    auto& song = proc.song;
    auto& st = proc.editorState;
    // swap under the lock; the replaced data ends up in `e` and is freed here, off the audio thread
    switch (e.kind)
    {
        case Kind::Block:
            if (e.index >= (int) song.blocks.size()) return;
            proc.withLock ([&] { std::swap (song.blocks[(size_t) e.index], *e.block); });
            // (the pattern goes to the block undone - not to a phrase's block, which isn't in the song)
            if (std::find (song.sequence.begin(), song.sequence.end(), e.index) != song.sequence.end()) st.block = e.index;
            break;
        case Kind::Structure:
            proc.withLock ([&] {
                std::swap (song.blocks, e.structure->blocks);
                std::swap (song.sequence, e.structure->sequence);
                std::swap (song.sections, e.structure->sections);
                std::swap (song.chords, e.structure->chords);
                std::swap (song.chordsLegacy, e.structure->chordsLegacy);
                for (size_t i = 0; i < song.instruments.size() && i < e.structure->phrases.size(); ++i) std::swap (song.instruments[i].phrases, e.structure->phrases[i]);
                // (PB-004) playback carries on, as it does through the same edit made forwards: the player puts its
                // position back inside the song at its next tick (Player::doTick). It used to be stopped here.
            });
            st.seqPos = juce::jlimit (0, (int) song.sequence.size() - 1, e.seqPos);
            st.block = song.safeBlock (e.blockSel);
            break;
        case Kind::Instrument:
            proc.withLock ([&]
            {
                proc.player.jamAllOff();
                std::swap (song.instruments[(size_t) e.index], *e.inst);
                if (e.instFx) for (int k = 0; k < prv::kInstInserts; ++k) std::swap (song.mixer.inst[e.index][k], (*e.instFx)[(size_t) k]);
                if (e.instMacro) for (int k = 0; k < prv::kInstMacros; ++k) std::swap (song.mixer.instMacro[e.index][k], (*e.instMacro)[(size_t) k]);
            });
            // (PW.19) an instrument made while another was worked on (BREAK LAB's SAVE NEW) and taken back: back to that one, not to the slot that is empty now
            { const auto& r = proc.song.instruments[(size_t) e.index]; const bool empty = ! r.hasData() && ! r.isPlugin() && ! r.isMidiOut() && ! r.isCvOut(); st.instrument = empty ? juce::jlimit (0, prv::kMaxInstruments - 1, e.instrument) : e.index; }
            proc.updateMixerEffects();   // (a plug-in instrument may have come or gone)
            break;
        case Kind::Mixer:
            proc.withLock ([&] { std::swap (song.mixer, *e.mix); });
            proc.updateMixerEffects();
            break;
        case Kind::Bank:
            // (Test Build 4) the TABLE BANK: swapped under the lock (no allocation there: the strings and rows trade places)
            if (e.bankTables == nullptr) break;
            proc.withLock ([&]
            {
                if (e.index < 0) { for (size_t i = 0; i < song.tableBank.size() && i < e.bankTables->size(); ++i) std::swap (song.tableBank[i], (*e.bankTables)[i]); }
                else if (! e.bankTables->empty()) std::swap (song.tableBank[(size_t) e.index], e.bankTables->front());
            });
            if (e.index >= 0) st.bankSlot = e.index;
            break;
        case Kind::WholeSong:
            if (e.whole != nullptr)
            {
                proc.exchangeSong (*e.whole);   // (what was there is in e.whole now, and is freed with the step)
                st.seqPos = juce::jlimit (0, (int) song.sequence.size() - 1, e.seqPos);
                st.block = song.safeBlock (e.blockSel);
                st.instrument = juce::jlimit (0, prv::kMaxInstruments - 1, e.instrument);
                proc.jamInstrument = st.instrument;
            }
            break;
        case Kind::TrackOrder:
            proc.applyTrackOrder (e.perm);   // (stops playback first, as a whole-song step does)
            break;
        case Kind::Plugin:
        {
            // the plug-in takes its settings back (on the message thread, as plug-ins expect)
            const bool fx = e.index >= 100000;
            const int i = fx ? e.index - 100000 : e.index;
            if (e.plug && ! e.plug->empty())
            {
                juce::AudioPluginInstance* inst = nullptr;
                if (fx) { if (auto* p = proc.pluginAt (i)) inst = &p->instance(); }
                else if (auto* sy = proc.synthAt (i)) inst = &sy->instance();
                if (inst != nullptr) inst->setStateInformation (e.plug->data(), (int) e.plug->size());
            }
            proc.pluginUndo.rebaseline (fx, i);
            if (! fx) st.instrument = i;
            break;
        }
        case Kind::Settings:
        {
            auto& s = *e.settings;
            proc.withLock ([&] {
                song.tempo = s.tempo; song.speed = s.speed;   // (the name comes from the file)
                song.numTracks = juce::jlimit (1, prv::kMaxTracks, s.numTracks);
                song.ledFilterAtStart = s.led;
                std::copy (std::begin (s.trackPan), std::end (s.trackPan), song.trackPan);
                std::copy (std::begin (s.trackChannel), std::end (s.trackChannel), song.trackChannel);
                song.trackNames = s.trackNames;
                song.notes = s.notes;
                song.tableCommands2 = s.tableCommands2;
                song.automationLegacy = s.automationLegacy; song.noteTimingLegacy = s.noteTimingLegacy; song.lateLevelLegacy = s.lateLevelLegacy; song.antiClick = s.antiClick; song.gritShut = s.gritShut; song.noteRelease = s.noteRelease;
                song.chords = s.chords; song.chordsLegacy = s.chordsLegacy;
                std::copy (std::begin (s.cvSources), std::end (s.cvSources), song.cvSources);
                song.cvFullScale = s.cvFullScale; song.cvDelayMs = s.cvDelayMs;
                song.grooveKind = s.grooveKind; song.grooveAmount = s.grooveAmount; song.drumLabGroove = s.drumLabGroove;
                if (! proc.player.isPlaying()) proc.player.setLed (s.led);
            });
            break;
        }
    }
    st.block = song.safeBlock (st.block);
    st.line = juce::jlimit (0, song.blocks[(size_t) st.block].lines - 1, st.line);
    st.track = juce::jlimit (0, song.numTracks - 1, st.track);
}

bool History::step (std::vector<Entry>& from, std::vector<Entry>& to, const char* verb)
{
    if (from.empty()) return false;
    auto e = std::move (from.back());
    from.pop_back();
    // keep what's there now so the step can be reversed
    auto back = e.kind == Kind::TrackOrder ? Entry {} : capture (e.kind, e.kind == Kind::Structure || e.kind == Kind::Settings || e.kind == Kind::Mixer || e.kind == Kind::WholeSong ? 0 : e.index);   // (Plugin: its index keeps fx + slot)
    if (e.kind == Kind::TrackOrder) { back.kind = Kind::TrackOrder; back.perm = prv::inverseTrackPerm (e.perm); back.seqPos = e.seqPos; back.blockSel = e.blockSel; back.instrument = e.instrument; }
    back.label = e.label;
    back.state = current;
    apply (e);
    current = e.state;
    to.push_back (std::move (back));
    // (CP18 review s2, rule 1) every state restored was valid when it was made - but one restored part (a lane on a send, a routing) can
    // meet another part changed since: a group duck that could then dip twice or duck its own trigger is SUSPENDED (kept, shown, named)
    std::string notes;
    proc.withLock ([&] { prv::duckrules::suspendConflicts (proc.song.mixer, proc.song.movedTrackSends(), proc.song.movedGroupSends(), &notes); });
    if (onRestored) onRestored (juce::String (verb) + ": " + e.label + (notes.empty() ? juce::String() : " - " + juce::String (notes)));
    return true;
}

bool History::undo() { return step (undoStack, redoStack, "UNDO"); }
bool History::redo() { return step (redoStack, undoStack, "REDO"); }

void History::clear()
{
    undoStack.clear();
    redoStack.clear();
    current = saved = nextId++;
}
