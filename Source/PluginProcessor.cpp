// Paula's Revenge - audio processor
#include "engine/Numeric.h"
#include "engine/BuiltinSynths.h"
#include "PluginProcessor.h"
#include "engine/SongOps.h"
#include "engine/DrumLabOps.h"
#include "engine/FxIdentity.h"
#include "engine/StretchSync.h"
#include "Diagnostics.h"
#include "PluginEditor.h"
#include "SongFile.h"
#include <new>

namespace
{
    // A few tiny looped chip waveforms so a new song makes sound straight away
    void addStarterInstruments (prv::Song& s)
    {
        auto make = [&] (int idx, const char* name, int len, auto fn, int vol)
        {
            auto& in = s.instruments[(size_t) idx];
            in.clear();
            in.name = name;
            in.data.resize ((size_t) len);
            for (int i = 0; i < len; ++i) in.data[(size_t) i] = (int16_t) juce::jlimit (-32768, 32767, (int) std::lround (fn (i, len) * 30000.0));
            in.loopStart = 0; in.loopLength = len; in.volume = vol;
        };
        make (0, "CHIP SQUARE", 32, [] (int i, int n) { return i < n / 2 ? 1.0 : -1.0; }, 40);
        make (1, "CHIP SAW",    32, [] (int i, int n) { return 1.0 - 2.0 * i / (double) n; }, 44);
        make (2, "CHIP TRI",    32, [] (int i, int n) { const double p = i / (double) n; return p < 0.5 ? 4 * p - 1 : 3 - 4 * p; }, 56);
        make (3, "CHIP PULSE",  32, [] (int i, int n) { return i < n / 8 ? 1.0 : -1.0; }, 40);
        // short noise hit (one-shot)
        auto& nz = s.instruments[4];
        nz.clear(); nz.name = "NOISE HIT"; nz.volume = 48;
        juce::Random rng (7);
        nz.data.resize (3000);
        for (int i = 0; i < 3000; ++i)
            nz.data[(size_t) i] = (int16_t) ((rng.nextFloat() * 2.0f - 1.0f) * 30000.0f * std::pow (1.0f - i / 3000.0f, 2.0f));
        // sine-ish sub bass
        s.instruments[5].clear();
        make (5, "SUB BASS", 64, [] (int i, int n) { return std::sin (2.0 * juce::MathConstants<double>::pi * i / n); }, 64);
    }
}

PaulaProcessor::PaulaProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                        .withInput ("CV In", juce::AudioChannelSet::discreteChannels (prv::kCvOutputs - 2), true)
                                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                                        .withOutput ("CV Out", juce::AudioChannelSet::discreteChannels (prv::kCvOutputs - 2), true))
{
    addStarterInstruments (song); song.newSongChoices();
    song.chords = globalChords;
    fullVelocity = prv::prefs().getBoolValue ("fullVelocity", false);
    followClock = prv::prefs().getBoolValue ("followMidiClock", false);
    monitorLevel.store (juce::jlimit (0.0f, 1.0f, (float) prv::prefs().getDoubleValue ("monitorLevel", 1.0)), std::memory_order_relaxed);   // (PW.4 C04)
    player.setSong (&song);
    static_assert (prv::kLanePluginBase > prv::kTotalSlots && prv::lanePluginPlace (prv::kMaxInstruments, 0) < (1 << 20));   // (PluginHost's instruments start there)
    player.mixer().pluginFactory = [this] (int slot, const prv::FxSlot& s, double sr) { return pluginHost.create (slot, s, sr); };
    pluginHost.onAsyncReady = [this] (int slot)
    {
        if (slot < prv::kLanePluginBase) { reloadMixerSlot (slot); return; }
        const int i = (slot - prv::kLanePluginBase) / prv::kTotalSlots; if (auto* lab = labAt (i)) { withLock ([&] { lab->mixer().invalidate ((slot - prv::kLanePluginBase) % prv::kTotalSlots); }); syncLab (i); }   // (item 34)
    };
    pluginHost.onAsyncSynthReady = [this] (int i) { reloadInstrumentPlugin (i); };   // (NEW-039: an AUv3 instrument loaded in the background)
    player.synths().factory = [this] (int i, const prv::Instrument& in, double sr)
    {
        if (in.isCvOut()) return std::unique_ptr<prv::PluginSynth> (std::make_unique<prv::CvOutSynth>());
        if (in.isBuiltin()) return prv::createBuiltinSynth (in, sr, lanePlugins (i));
        return in.isMidiOut() ? midiHost.createSynth (in, sr) : pluginHost.createSynth (i, in, sr);
    };
    // (only with a message loop: the command-line tools have none)
    if (juce::MessageManager::getInstanceWithoutCreating() != nullptr) pluginUndo.start();
}

prv::PaulaOptions PaulaProcessor::renderOptions()
{
    prv::PaulaOptions o; withLock ([&] { o = player.options; }); const int heard = steadyBlock.load (std::memory_order_relaxed);
    o.heardBlock = heard > 0 ? heard : getBlockSize(); o.heardRate = currentRate; return o;
}

std::function<std::unique_ptr<prv::PluginSynth> (int, const prv::Instrument&, double)> PaulaProcessor::synthFactory()
{
    // (renders leave MIDI-out instruments out)
    return [this] (int i, const prv::Instrument& in, double sr) -> std::unique_ptr<prv::PluginSynth>
    {
        if (in.isBuiltin()) return prv::createBuiltinSynth (in, sr, pluginFactory());
        if (in.isMidiOut() || in.isCvOut()) return nullptr;
        juce::ignoreUnused (i);
        auto s = pluginHost.createSynth (-1, in, sr);   // (NEW-039: a render's own copy - never a background load of the live one's)
        if (auto* ps = dynamic_cast<prv::PluginSynthImpl*> (s.get())) { ps->setOffline (true); ps->waitLoaded (prv::PluginSynthImpl::breakWaitMs); }   // (PR-AUD-025: these are for renders; NEW-106: with its breaks in it - incomplete() names those that aren't)
        return s;
    };
}

prv::MidiOutSynth* PaulaProcessor::midiAt (int i) const
{
    return dynamic_cast<prv::MidiOutSynth*> (const_cast<PaulaProcessor*> (this)->player.synths().at (i));
}

juce::String PaulaProcessor::instrumentError (int i) const
{
    if (i < 0 || i >= prv::kMaxInstruments) return {};
    const auto& in = song.instruments[(size_t) i];
    return in.isMidiOut() ? midiHost.lastError (in.midiDevice) : pluginHost.lastError (in.pluginKey);
}

void PaulaProcessor::midiPanic()
{
    withLock ([&] {
        for (int i = 0; i < prv::kMaxInstruments; ++i)
        {
            if (auto* m = midiAt (i)) m->allNotesOff (0);
            if (auto* c = cvAt (i)) { c->allNotesOff (0); c->setTesting (false, 0); }   // (CV: gates low)
        }
    });
}

prv::PluginSynthImpl* PaulaProcessor::synthAt (int i) const
{
    return dynamic_cast<prv::PluginSynthImpl*> (const_cast<PaulaProcessor*> (this)->player.synths().at (i));
}

void PaulaProcessor::reloadInstrumentPlugin (int i)
{
    withLock ([&] { player.synths().invalidate (i); });
    updateMixerEffects();
}

std::function<std::unique_ptr<prv::Effect> (int, const prv::FxSlot&, double)> PaulaProcessor::pluginFactory()
{
    return [this] (int, const prv::FxSlot& s, double sr)
    {
        auto e = pluginHost.create (-1, s, sr);
        if (auto* pe = dynamic_cast<prv::PluginEffect*> (e.get())) pe->setOffline (true);   // (PR-AUD-025: these are for renders)
        return e;
    };
}

juce::AudioPluginInstance* PaulaProcessor::hostedInstanceFor (int target) const
{
    if (target >= 0 && target < prv::kTotalSlots)
    {
        if (song.mixer.slot (target).type != prv::FxType::Plugin) return nullptr;
        auto* pe = pluginAt (target);
        return pe != nullptr ? &pe->instance() : nullptr;
    }
    if (target >= prv::kAutoInstrumentBase && target < prv::kAutoInstrumentBase + prv::kMaxInstruments)
    {
        const int i = target - prv::kAutoInstrumentBase;
        const auto& in = song.instruments[(size_t) i];
        if (! in.isPlugin() || prv::isBuiltinKey (in.pluginKey)) return nullptr;
        auto* syn = dynamic_cast<prv::PluginSynthImpl*> (const_cast<PaulaProcessor*> (this)->player.synths().at (i));
        return syn != nullptr ? &syn->instance() : nullptr;
    }
    if (const int at = target - prv::kLanePluginBase; at >= 0 && at < prv::kMaxInstruments * prv::kTotalSlots)   // (item 34: an effect on a DRUM LAB's lane)
        for (int i = at / prv::kTotalSlots, s = at % prv::kTotalSlots, l = 0; l < prv::kDrumLanes; ++l)
            for (int k = 0; k < prv::kInstInserts; ++k)
                if (prv::instrumentSlot (l, k) == s)
                {
                    if (! prv::drumLabAt (song, i) || song.instruments[(size_t) i].kit.get()->song.mixer.inst[l][k].type != prv::FxType::Plugin) return nullptr;
                    auto* pe = const_cast<PaulaProcessor*> (this)->lanePluginAt (i, l, k); return pe != nullptr ? &pe->instance() : nullptr;
                }
    return nullptr;
}

std::pair<juce::AudioPluginInstance*, int> PaulaProcessor::laneDialAt (int target, int param) const
{
    const int i = target - prv::kAutoInstrumentBase, l = param / prv::kDrumLaneParams, k = param % prv::kDrumLaneParams;
    if (param < 0 || ! prv::drumLabAt (song, i)) return { nullptr, -1 };
    const auto* h = prv::drumLaneDial (*song.instruments[(size_t) i].kit.get(), l, k); if (h == nullptr) return { nullptr, -1 };
    auto* inst = hostedInstanceFor (prv::lanePluginPlace (i, prv::instrumentSlot (l, (k - prv::dpFx) / prv::kFxParams)));
    return inst != nullptr && h->index >= 0 && h->index < inst->getParameters().size() ? std::make_pair (inst, h->index) : std::pair<juce::AudioPluginInstance*, int> { nullptr, -1 };
}
float PaulaProcessor::hostedValueNow (int target, int param) const
{
    auto* inst = hostedInstanceFor (target); int p = param;
    if (inst == nullptr) std::tie (inst, p) = laneDialAt (target, param);
    return inst != nullptr && p >= 0 && p < inst->getParameters().size() ? std::clamp (inst->getParameters()[p]->getValue(), 0.0f, 1.0f) : -1.0f;
}

std::vector<juce::String> PaulaProcessor::resolveHostedRoutes()
{
    std::vector<juce::String> missing;
    auto each = [&] (prv::ModBank* b)
    {
        if (b == nullptr) return;
        for (auto& md : b->src)
            for (auto& r : md.route)
            {
                if (! r.valid() || r.paramId.empty()) continue;
                auto* inst = hostedInstanceFor (r.target);
                if (inst == nullptr) continue;   // (not loaded yet: as it was saved)
                const int idx = prv::PluginHost::parameterIndexForId (*inst, juce::String (r.paramId));
                const bool gone = idx < 0;
                if (gone != r.missing || (! gone && idx != r.param))
                    withLock ([&] { r.missing = gone; if (! gone) r.param = idx; });   // (plain values: nothing allocated under the lock)
                if (gone) missing.push_back (juce::String (r.name).toUpperCase() + " - NO PARAMETER " + juce::String (r.paramId) + " IN " + inst->getName().toUpperCase());
            }
    };
    song.mixer.eachMixerBank ([&] (prv::ModBank& b) { each (&b); });
    for (auto& in : song.instruments) each (in.bank.get());
    // the lanes drawn on hosted parameters, the same way (their index brought up to date, or kept and not played)
    for (int b = 0; b < (int) song.blocks.size(); ++b)
        for (auto& l : song.blocks[(size_t) b].lanes)
        {
            if (! l.valid() || l.paramId.empty()) continue;
            auto* inst = hostedInstanceFor (l.target);
            if (inst == nullptr) continue;
            const int idx = prv::PluginHost::parameterIndexForId (*inst, juce::String (l.paramId));
            const bool gone = idx < 0;
            if (gone != l.missing || (! gone && idx != l.param))
                withLock ([&] { l.missing = gone; if (! gone) l.param = idx; });
            if (gone) missing.push_back ("BLOCK " + juce::String (b).paddedLeft ('0', 3) + " LANE " + juce::String (l.name).toUpperCase() + " - NO PARAMETER " + juce::String (l.paramId)
                                         + " IN " + inst->getName().toUpperCase());
        }
    hostedMissing = missing;
    return missing;
}

std::string PaulaProcessor::hostedParamId (int target, int param) const
{
    if (auto* inst = hostedInstanceFor (target))
        if (param >= 0 && param < inst->getParameters().size()) return prv::PluginHost::parameterId (*inst, param).toStdString();
    return {};
}

prv::PluginEffect* PaulaProcessor::pluginAt (int slot) const
{
    return dynamic_cast<prv::PluginEffect*> (const_cast<PaulaProcessor*> (this)->player.mixer().effectAt (slot));
}

bool PaulaProcessor::pluginLoaded (int slot) const { return pluginAt (slot) != nullptr; }

void PaulaProcessor::capturePluginStates()
{
    for (int i = 0; i < prv::kTotalSlots; ++i)
    {
        if (song.mixer.slot (i).type != prv::FxType::Plugin) continue;
        if (auto* p = pluginAt (i))
        {
            auto st = p->state();
            withLock ([&] { song.mixer.slot (i).pluginState = std::move (st); });
        }
    }
    for (int i = 0; i < prv::kMaxInstruments; ++i)
    {
        if (! song.instruments[(size_t) i].isPlugin()) continue;
        if (song.instruments[(size_t) i].isDrumLab())   // (item 34: its lanes' own)
        {
            for (int l = 0; l < prv::kDrumLanes; ++l) for (int k = 0; k < prv::kInstInserts; ++k)
                if (auto* p = lanePluginAt (i, l, k)) { auto st = p->state(); withLock ([&] { song.instruments[(size_t) i].kit.get()->song.mixer.inst[l][k].pluginState = std::move (st); }); }
            continue;
        }
        if (auto* s = synthAt (i))
        {
            auto st = s->state();
            withLock ([&] { song.instruments[(size_t) i].pluginState = std::move (st); });
        }
    }
}

void PaulaProcessor::reloadMixerSlot (int slot)
{
    withLock ([&] { player.mixer().invalidate (slot); });
    updateMixerEffects();
}

bool PaulaProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // stereo only: a mono layout would put everything on one side of some setups
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    // the input (SAMPLE): stereo, mono or none
    const auto in = layouts.getMainInputChannelSet();
    if (! (in.isDisabled() || in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono())) return false;
    // CV In / CV Out (an ES-9's other channels): off, or up to 14 more
    for (const auto* list : { &layouts.inputBuses, &layouts.outputBuses })
        for (int b = 1; b < list->size(); ++b)
            if ((*list)[b].size() > prv::kCvOutputs - 2) return false;
    return true;
}

void PaulaProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentRate = sampleRate; steadyBlock.store (0, std::memory_order_relaxed); lastBlock = sameBlocks = 0;
    radio.prepare (sampleRate);   // (outside the lock: it may wait for its thread)
    const juce::SpinLock::ScopedLockType sl (lock);
    player.setSampleRate (sampleRate);
    lowEnd.prepare (sampleRate);
    scratchSize = std::max (samplesPerBlock, 512);
    pieceMidi.ensureSize (8192);   // (PR-AUD-002: the pieces' MIDI, made here, not on the audio thread)
    scratchL.allocate ((size_t) scratchSize, true);
    inL.allocate ((size_t) scratchSize, true);
    inR.allocate ((size_t) scratchSize, true);
    scratchR.allocate ((size_t) scratchSize, true);
    radL.allocate ((size_t) scratchSize, true);
    radR.allocate ((size_t) scratchSize, true);
    allocateVintage (scratchSize);
    vintage.prepare (sampleRate, scratchSize);
    for (auto& b : cvBuf) b.allocate ((size_t) scratchSize, true);
    {
        const int maxD = (int) (sampleRate * 0.1) + 1;   // CV DELAY: up to 100 ms either way
        for (auto& d : cvDelayLine) d.setMax (maxD);
        musicDelayLine.setMax (maxD);
    }
}

void PaulaProcessor::allocateVintage (int n)
{
    vMonL.allocate ((size_t) n, true); vMonR.allocate ((size_t) n, true);
    vDecL.allocate ((size_t) n * 4 + 16, true); vDecR.allocate ((size_t) n * 4 + 16, true);   // (up to 48 kHz from 12 kHz)
}

void PaulaProcessor::setVintage (const prv::VintageSettings& v)
{
    withLock ([&] { vintage.prepare (currentRate > 0 ? currentRate : 48000.0, scratchSize); vintage.set (v); });
}

namespace
{
// (Test Build 4 owner feedback, NEW-037) plug-ins were made, replaced or removed: the pages showing plug-in editors look
// again - once the old plug-ins have gone (declared before them, so it is the last thing to happen)
struct InstancesChangedNotice
{
    prv::PluginHost& host;
    bool newSong = false, any = false;
    ~InstancesChangedNotice() { if (any) host.instancesChanged (newSong); }
};
}

// ---- (Production Workflow D16) STUDIO / PERFORMANCE
std::vector<int> PaulaProcessor::highLatencySlots()
{
    std::vector<int> out;
    const double rate = std::max (1.0, currentRate);
    const int limit = (int) std::lround (kPerfHighLatencyMs * rate / 1000.0);
    auto& mx = player.mixer();
    for (int s = 0; s < prv::kTotalSlots; ++s)
        if (song.mixer.slot (s).type != prv::FxType::None && mx.hasEffect (s))
            if (const auto* e = mx.effectAt (s); e != nullptr && e->latency() > limit) out.push_back (s);
    return out;
}

void PaulaProcessor::refreshPerformanceSkip()
{
    bool skip[prv::kTotalSlots] {};
    bool any = false;
    if (performing())
        for (int s = 0; s < prv::kTotalSlots; ++s)
        {
            const auto& fx = song.mixer.slot (s);
            if (fx.fxId == 0) continue;
            for (const auto& k : perfSkippedIds)
                if (k.id == fx.fxId && k.type == fx.type && k.key == fx.pluginKey) { skip[s] = true; any = true; }
        }
    bool same = true;
    for (int s = 0; s < prv::kTotalSlots && same; ++s) same = player.mixer().performanceSkipped (s) == skip[s];
    if (! same) withLock ([&] { player.mixer().setPerformanceSkip (any ? skip : nullptr); });
}

void PaulaProcessor::enterPerformance (bool takeOutHighLatency)
{
    if (! performing()) perfDirectBefore = player.directAudition.load();
    perfSkippedIds.clear();
    if (takeOutHighLatency)
    {
        withLock ([this] { prv::fxid::ensure (song); });
        for (int s : highLatencySlots()) { const auto& fx = song.mixer.slot (s); perfSkippedIds.push_back ({ fx.fxId, fx.type, fx.pluginKey }); }
    }
    latencyMode = 1;
    player.directAudition.store (true);   // (the keys straight out: the least latency)
    refreshPerformanceSkip();
}

void PaulaProcessor::leavePerformance()
{
    if (! performing()) return;
    latencyMode = 0;
    perfSkippedIds.clear();
    player.directAudition.store (perfDirectBefore);
    refreshPerformanceSkip();
}

int PaulaProcessor::playingLatencySamples() const
{
    // a key played DIRECT waits only for its own instrument (a plug-in instrument: lined up with the slowest one; a sample: nothing - PW.4
    // C02, measured by EngineTest keylatency); through a track, for the whole compensation; the device on top
    const int ins = juce::jlimit (0, prv::kMaxInstruments - 1, editorState.instrument);
    const int engine = player.directAudition.load() ? (song.instruments[(size_t) ins].isPlugin() ? player.instrumentsLate() : 0) : player.latencySamples();
    return engine + deviceOutLatency.load (std::memory_order_relaxed);
}

juce::String PaulaProcessor::bufferAdvice() const
{
    const int buf = deviceBuffer.load (std::memory_order_relaxed);
    const double rate = std::max (1.0, currentRate);
    const int want = rate > 60000.0 ? 256 : 128;   // (about 2.7 ms: a key feels immediate)
    if (buf <= 0) return "THE BUFFER ISN'T KNOWN HERE (NO DEVICE OPEN)";
    if (buf <= want) return "BUFFER " + juce::String (buf) + " - GOOD FOR PLAYING";
    return "BUFFER " + juce::String (buf) + " (" + juce::String (buf * 1000.0 / rate, 1) + " MS) - FOR PLAYING, " + juce::String (want) + " OR LESS (IF THE COMPUTER KEEPS UP WITHOUT DROPOUTS)";
}

// (CP11 review A) effects that finished fading out after being removed or replaced while playing: freed here, on the message thread
// (never on the audio thread), and the editors told as when they were swapped out
prv::DrumLabSynth* PaulaProcessor::labAt (int i) { return prv::drumLabAt (song, i) ? dynamic_cast<prv::DrumLabSynth*> (player.synths().at (i)) : nullptr; }

// (item 34) a DRUM LAB's lanes have effects of their own: made outside the lock and swapped in, as the mixer's are
std::function<std::unique_ptr<prv::Effect> (int, const prv::FxSlot&, double)> PaulaProcessor::lanePlugins (int i)
{
    return [this, i] (int slot, const prv::FxSlot& s, double sr) { return pluginHost.create (prv::lanePluginPlace (i, slot), s, sr); };
}
prv::PluginEffect* PaulaProcessor::lanePluginAt (int i, int lane, int k)
{
    auto* lab = labAt (i); return lab != nullptr ? dynamic_cast<prv::PluginEffect*> (lab->mixer().effectAt (prv::instrumentSlot (lane, k))) : nullptr;
}
void PaulaProcessor::syncLab (int i)
{
    auto* lab = labAt (i);
    if (lab == nullptr) return;
    auto changes = lab->mixer().plan (song.instruments[(size_t) i].kit.get()->song.mixer);
    if (! changes.empty()) { std::vector<std::unique_ptr<prv::Effect>> gone; withLock ([&] { lab->mixer().apply (changes, gone); }); }
    // (each dial where its plug-in has that parameter now, by its ID; not there any more: it turns nothing)
    for (int l = 0; l < prv::kDrumLanes; ++l)
        for (int k = 0; k < prv::kInstInserts; ++k)
            if (auto& f = song.instruments[(size_t) i].kit.get()->song.mixer.inst[l][k]; f.type == prv::FxType::Plugin && ! f.dials.empty())
                if (auto* pe = lanePluginAt (i, l, k))
                    for (auto& h : f.dials)
                        if (! h.id.empty()) if (const int at = prv::PluginHost::parameterId (pe->instance(), h.index).toStdString() == h.id ? h.index : prv::PluginHost::parameterIndexForId (pe->instance(), juce::String (h.id)); at != h.index) withLock ([&] { h.index = at; });
}

void PaulaProcessor::collectFadedEffects()
{
    for (int i = 0; i < prv::kMaxInstruments; ++i)
        if (auto* lab = labAt (i))   // (item 34: a DRUM LAB's lanes' effects, the same way)
        {
            if (lab->mixer().changesDeferred()) { lab->mixer().clearDeferred(); syncLab (i); }
            if (lab->mixer().fadedToCollect()) { std::vector<std::unique_ptr<prv::Effect>> gone; withLock ([&] { lab->mixer().collectFaded (gone); }); }
        }
    // (CP12 review A) changes that waited for a slot's fade (or a free one): made now
    if (player.mixer().changesDeferred()) { player.mixer().clearDeferred(); updateMixerEffects(); }
    if (! player.mixer().fadedToCollect()) return;
    InstancesChangedNotice notice { pluginHost };
    std::vector<std::unique_ptr<prv::Effect>> old;
    withLock ([&] { player.mixer().collectFaded (old); });
    notice.any = ! old.empty();
}

void PaulaProcessor::updateMixerEffects()
{
    withLock ([this] { prv::fxid::ensure (song); for (auto& in : song.instruments) if (in.isDrumLab()) prv::fxid::ensure (in.kit.get()->song); });   // (mixer stage 1: a new effect's id, copies told apart, new targets bound)
    for (int i = 0; i < prv::kMaxInstruments; ++i) syncLab (i);
    if (performing() || ! perfSkippedIds.empty()) refreshPerformanceSkip();   // (D16: by identity - another effect in a skipped one's slot is never taken out)
    InstancesChangedNotice notice { pluginHost };
    std::vector<std::unique_ptr<prv::Effect>> old;
    std::vector<std::unique_ptr<prv::PluginSynth>> oldSynths;
    auto changes = player.mixer().plan (song.mixer);   // (loads plug-ins: outside the lock)
    auto synthChanges = player.synths().plan (song, currentRate);
    if (changes.empty() && synthChanges.empty()) { collectFadedEffects(); return; }
    notice.any = true;
    withLock ([&] { player.mixer().apply (changes, old); player.synths().apply (synthChanges, oldSynths); });
    // `old` is freed here, outside the audio lock
}

// STRETCH: keep each stretched instrument fitted to the song's tempo (the message thread, a few times a second).
// Rendering happens outside the lock; only the swap is inside. Returns what changed, for the status line.
juce::StringArray PaulaProcessor::refreshStretches()
{
    juce::StringArray said;
    const double bpm = song.tempo;
    const int spd = song.speed;
    for (int i = 0; i < prv::kMaxInstruments; ++i)
    {
        auto& in = song.instruments[(size_t) i];
        const bool want = prv::stretch::wanted (in);
        const auto hex = juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2);
        if (! want && ! in.stretchSrc.empty())
        {
            { decltype (in.data) l, r; withLock ([&] { l.swap (in.data); r.swap (in.dataR); prv::stretch::restore (in); }); }   // (PR-AUD-001 rank 5: the stretched copy freed after the lock)
            said.add ("STRETCH OFF: INSTRUMENT " + hex + " IS ITS ORIGINAL AGAIN");
            continue;
        }
        if (! want) continue;
        if (prv::stretch::edited (in))
        {
            { decltype (in.stretchSrc) was; withLock ([&] { std::swap (was, in.stretchSrc); prv::stretch::bake (in); }); }
            said.add ("INSTRUMENT " + hex + " WAS EDITED: ITS STRETCH IS KEPT AS THE SAMPLE (STRETCH OFF)");
            continue;
        }
        if (in.stretchSrc.empty())
        {
            // (PR-AUD-001) the copy of the sample is made here; only the swap happens under the lock
            auto src = prv::stretch::sourceOf (in);
            withLock ([&] { std::swap (in.stretchSrc, src); });
        }
        if (! prv::stretch::needsRender (in, bpm, spd)) continue;
        // (the render reads the source, which only this thread changes)
        auto r = prv::stretch::make (in, bpm, spd);
        if (! r) continue;
        const double f = r->factor;
        withLock ([&] { prv::stretch::apply (in, std::move (*r)); });
        said.add ("STRETCH (" + juce::String (prv::stretch::modeName (in.stretchMode)) + "): INSTRUMENT " + hex + " FITTED TO " + juce::String (in.syncLines)
                  + " LINES AT " + juce::String ((int) bpm) + " BPM (x" + juce::String (f, 2) + (in.stretchSemis != 0 ? ", " + juce::String (in.stretchSemis > 0 ? "+" : "") + juce::String (in.stretchSemis) + " SEMITONES" : juce::String()) + ")");
    }
    return said;
}

namespace
{
// (NEW-031, Test Build 5 review) std::swap of two Songs with its temporary off the stack: std::swap keeps a whole Song
// (~265 KB with the TABLE BANK) in the caller's frame - the app's largest (GCC -fstack-usage), on a main thread that has
// 1 MB on Windows. The space is taken before the audio lock; under it, exactly std::swap's three moves - no allocation and
// no free (the temporary is moved from, so its destructor frees nothing); the space is released after the lock
class SongSwapSpace
{
public:
    SongSwapSpace() : raw (::operator new (sizeof (prv::Song), std::align_val_t (alignof (prv::Song)))) {}
    ~SongSwapSpace() { ::operator delete (raw, std::align_val_t (alignof (prv::Song))); }
    void swap (prv::Song& a, prv::Song& b)
    {
        auto* t = new (raw) prv::Song (std::move (a));
        a = std::move (b);
        b = std::move (*t);
        t->~Song();
    }
private:
    void* raw;
    JUCE_DECLARE_NON_COPYABLE (SongSwapSpace)
};
} // namespace

void PaulaProcessor::fadeForSwap()
{
    bool wanted = false; withLock ([&] { wanted = player.antiClickInUse(); }); if (! wanted) return;
    const auto was = chunksRun.load(); swapFade.store (1, std::memory_order_release);
    // (NEW-109: by the clock - a 1 ms sleep can take 8 on a Mac)
    for (const auto from = juce::Time::getMillisecondCounterHiRes(); swapFade.load (std::memory_order_acquire) != 2; juce::Thread::sleep (swapNapMs)) { const auto ms = juce::Time::getMillisecondCounterHiRes() - from; if (ms >= 80 || (ms >= 40 && chunksRun.load() == was)) break; }
}

void PaulaProcessor::replaceSong (prv::Song&& newSong)
{
    songInstance = nextSongInstance();   // (CP8 review A: another song - a CUT effect from the last one pastes as a new effect)
    perfSkippedIds.clear();              // (D16: ids are a song's own)
    InstancesChangedNotice notice { pluginHost, true, true };   // (after the old song's plug-ins have gone)
    std::vector<std::unique_ptr<prv::Effect>> oldEffects;   // declared first: freed after the lock is released
    std::vector<std::unique_ptr<prv::PluginSynth>> oldSynths;
    SongSwapSpace swapSpace;                                 // (NEW-031: released after the lock, as the vectors above)
    if (! newSong.chordsSaved) { newSong.chords = globalChords; newSong.chordsSaved = true; }
    // STRETCH: the song keeps the originals; make the stretches for its tempo before it plays
    for (auto& in : newSong.instruments)
        if (prv::stretch::wanted (in) && in.stretchSrc.empty())
        {
            prv::stretch::begin (in);
            if (auto r = prv::stretch::make (in, newSong.tempo, newSong.speed)) prv::stretch::apply (in, std::move (*r));
            else prv::stretch::restore (in);
        }
    // make the new song's effects (and load its plug-ins) before taking the lock
    auto changes = player.mixer().plan (newSong.mixer, true);
    auto synthChanges = player.synths().plan (newSong, currentRate, true);
    fadeForSwap();
    {
        const juce::SpinLock::ScopedLockType sl (lock);
        swapFade.store (0, std::memory_order_release);
        player.stop();
        player.jamAllOff();
        swapSpace.swap (song, newSong);   // the old song is freed by the caller's temporary, outside the audio path
        player.setSong (&song);
        player.setLineLoop (-1, 0, 0);
        editorState.loopOn = false;
        editorState.loopBlock = -1;
        player.mixer().resetExcept (changes);   // (PR-AUD-001 rank 2: not the old effects apply() is about to swap out)
        player.mixer().clearAutomation();
        player.resetSwitches();
        player.mixer().apply (changes, oldEffects, false);   // (CP11 review A: a song replaced - everything at once)
        player.synths().apply (synthChanges, oldSynths);
        player.mixer().setPerformanceSkip (nullptr);   // (D16: the effects taken out were the last song's - none of this one's)
        player.songReplaced();   // (NEW-029 study only: nothing unless a study tool switched it on)
        player.instSolo = 0;     // (item 41: another song's instruments - no SOLO carried over to them)
        // (MF-007) the spectrum displays' taps start again empty: nothing of the last song shows in the new one's displays (they see
        // the count go back and start again)
        player.insTap.clear();
        player.mixer().chTap.clear();
        songLoads.fetch_add (1);
    }
    applyMuteSolo();   // (item 41: the mixer's own SOLOs back in force, if any)
    // (PR-AUD-018) the undo history is the message thread's alone (the audio never reads it): freeing it - possibly a
    // lot of memory - no longer happens while the audio waits for the lock
    history.clear();
}

bool PaulaProcessor::replaceKeepingSettings (int i, const prv::Instrument& made, juce::String& said)
{
    prv::ReplaceKeep plan;
    std::string why;
    if (! prv::planReplaceKeep (song, i, made, plan, &why)) { said = juce::String (why); return false; }
    const auto hex = juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2);
    const juce::String label = "REPLACE " + hex + " - KEEP SETTINGS";
    capturePluginStates();
    if (! plan.lanes.empty() || ! plan.trackKnobs.empty()) history.wholeSong (label);   // (automation in blocks and the mixer changes too)
    else history.instrument (i, label);
    withLock ([&] { player.jamAllOff(); prv::applyReplaceKeep (song, i, plan); });
    said = hex + ": " + juce::String (plan.from) + " REPLACED BY " + juce::String (plan.to) + " - SETTINGS KEPT"
         + (plan.cleared.empty() ? juce::String() : "; NOT CARRIED OVER: " + juce::String (plan.cleared)) + " (UNDO BRINGS IT ALL BACK)";
    plan = prv::ReplaceKeep {};   // (the old instrument freed here, after the lock)
    updateMixerEffects();         // (a synth or plug-in came or went)
    return true;
}

void PaulaProcessor::loadClearingSettings (int i, prv::Instrument& made, const juce::String& label)
{
    if (i < 0 || i >= prv::kMaxInstruments) return;
    capturePluginStates();
    history.instrument (i, label);
    prv::FxSlot were[prv::kInstInserts];
    withLock ([&]
    {
        player.jamAllOff();
        std::swap (song.instruments[(size_t) i], made);
        if (i < prv::kMixInstruments) for (int k = 0; k < prv::kInstInserts; ++k) std::swap (song.mixer.inst[i][k], were[k]);
    });
    made = prv::Instrument {};   // (the old instrument freed here, after the lock)
    updateMixerEffects();
}

void PaulaProcessor::exchangeSong (prv::Song& other)
{
    InstancesChangedNotice notice { pluginHost, true, true };
    std::vector<std::unique_ptr<prv::Effect>> oldEffects;   // (freed after the lock is released)
    std::vector<std::unique_ptr<prv::PluginSynth>> oldSynths;
    SongSwapSpace swapSpace;                                 // (NEW-031)
    auto changes = player.mixer().plan (other.mixer, true);
    auto synthChanges = player.synths().plan (other, currentRate, true);
    fadeForSwap();
    {
        const juce::SpinLock::ScopedLockType sl (lock);
        swapFade.store (0, std::memory_order_release);
        player.stop();
        player.jamAllOff();
        swapSpace.swap (song, other);
        player.setSong (&song);
        player.setLineLoop (-1, 0, 0);
        editorState.loopOn = false; editorState.pageLoop = false;
        editorState.loopBlock = -1;
        player.mixer().resetExcept (changes);
        player.mixer().clearAutomation();
        player.resetSwitches();
        player.mixer().apply (changes, oldEffects, false);   // (CP11 review A: a song exchanged - everything at once)
        player.synths().apply (synthChanges, oldSynths);
        player.insTap.clear();             // (MF-007: as replaceSong - a whole song exchanged starts the displays again empty)
        player.mixer().chTap.clear();
        songLoads.fetch_add (1);
    }
}

bool PaulaProcessor::moveTrack (int from, int to)
{
    if (player.isPlaying()) return false;
    const auto perm = prv::trackMovePerm (from, to, song.numTracks);
    if (! prv::isTrackPerm (perm) || perm[(size_t) std::clamp (from, 0, prv::kMaxTracks - 1)] == from) return false;
    if (! applyTrackOrder (perm)) return false;
    history.trackOrder (perm, "MOVE TRACK " + juce::String (from + 1) + " TO " + juce::String (to + 1));
    return true;
}

bool PaulaProcessor::applyTrackOrder (const std::array<int, prv::kMaxTracks>& perm)
{
    // (the new song made off the lock; under it only swaps - the old one is freed after, with `work`)
    auto work = std::make_unique<prv::Song> (song);
    if (! prv::applyTrackOrder (*work, perm)) return false;
    // (the plug-in editors' places are slots: every place attached again, as for a new song - a detached window never shows another
    // track's plug-in after the move; no instance is made, reset or changed)
    InstancesChangedNotice notice { pluginHost, true, true };
    SongSwapSpace swapSpace;
    {
        const juce::SpinLock::ScopedLockType sl (lock);
        player.stop();
        player.jamAllOff();
        swapSpace.swap (song, *work);
        player.permuteTracks (perm);
        // MUTE / SOLO go with their tracks
        prv::MuteSolo ms = muteSolo;
        for (int t = 0; t < prv::kMixTracks; ++t) { muteSolo.trackMute[perm[(size_t) t]] = ms.trackMute[t]; muteSolo.trackSolo[perm[(size_t) t]] = ms.trackSolo[t]; }
        applyMuteSolo();
    }
    auto& st = editorState;
    if (st.track >= 0 && st.track < prv::kMaxTracks) st.track = perm[(size_t) st.track];
    for (int s = 0; s < prv::kTotalSlots; ++s) if (prv::isTrackSlot (s) && pluginAt (s) != nullptr) pluginUndo.rebaseline (true, s);
    refreshPerformanceSkip();
    updateMixerEffects();   // (finds nothing to make: every effect moved with its slot - kept as the check that it did)
    return true;
}

juce::String PaulaProcessor::chordReport (const prv::Song& s) const
{
    if (s.chordsLegacy) return "CHORDS: OLD 0XY INTERVALS - CONVERT THEM ON THE CHORDS PAGE";
    if (! s.chordsSaved) return "CHORDS: THE GLOBAL SET";
    const auto diff = prv::differingSlots (s.chords, globalChords);
    if (diff.empty()) return "CHORDS: SAME AS THE GLOBAL SET";
    return "CHORDS: THE SONG'S OWN - SLOTS " + prv::slotList (diff, 6) + " DIFFER FROM THE GLOBAL SET";
}

bool PaulaProcessor::popMidiNote (InputNote& n)
{
    int got = 0;
    midiFifo.read (1).forEach ([&] (int idx) { n = midiNotes[idx]; got = 1; });
    if (got) logInput (n);
    return got != 0;
}

void PaulaProcessor::keyNoteInput (int note, bool on, int velocity)
{
    InputNote n;
    n.timeMs = juce::Time::getMillisecondCounterHiRes();
    n.note = note; n.on = on; n.velocity = velocity; n.fromMidi = false;
    n.instrument = editorState.instrument;
    withLock ([&] { n.pos = player.playPos(); });
    logInput (n);
}

void PaulaProcessor::logInput (const InputNote& n)
{
    if (n.on) lastPlayedNote = n.note;
    captureLog.push_back (n);
    while (! captureLog.empty() && n.timeMs - captureLog.front().timeMs > 120000.0) captureLog.pop_front();
    while (captureLog.size() > 20000) captureLog.pop_front();
}

std::unique_ptr<PaulaProcessor::PreviewAudio> PaulaProcessor::startPreview (std::unique_ptr<PreviewAudio> audio, int start, int end, bool loop,
                                                                            double pitch, bool playNow)
{
    if (audio == nullptr || audio->left.empty()) return stopPreview();
    const int len = (int) audio->left.size();
    if (! audio->right.empty()) audio->right.resize ((size_t) len, 0.0f);
    start = juce::jlimit (0, len - 1, start);
    end = (end < 0 || end > len) ? len : end;
    if (end <= start) end = len;
    PreviewBin bin;   // (PB-008 audition study: finished fades' buffers, freed here after the lock, on this thread)
    {
        const juce::SpinLock::ScopedLockType sl (lock);
        if (auditionReleaseMs > 0.0) { releasePreviewNow(); collectPreviewReleases (bin); }
        std::swap (preview, audio);
        if (auditionReleaseMs > 0.0) adoptPreviewBuffer (audio);
        prevPos = start; prevStart = start; prevEnd = end; prevLoop = loop; prevPlaying = playNow;
        prevPitch = juce::jlimit (0.01, 64.0, pitch);
    }
    previewPos = playNow ? start : -1;
    return audio;
}

void PaulaProcessor::restartPreview (int start, double pitch)
{
    PreviewBin bin;
    {
        const juce::SpinLock::ScopedLockType sl (lock);
        if (preview == nullptr) return;
        if (auditionReleaseMs > 0.0) { releasePreviewNow(); collectPreviewReleases (bin); }
        const int len = (int) preview->left.size();
        prevStart = juce::jlimit (0, std::max (0, len - 1), start);
        prevPos = prevStart; prevEnd = len; prevLoop = false; prevPlaying = true;
        prevPitch = juce::jlimit (0.01, 64.0, pitch);
    }
    previewPos = start;
}

void PaulaProcessor::pausePreview()
{
    PreviewBin bin;
    {
        const juce::SpinLock::ScopedLockType sl (lock);
        if (auditionReleaseMs > 0.0) { releasePreviewNow(); collectPreviewReleases (bin); }
        prevPlaying = false;
    }
    previewPos = -1;
}

std::unique_ptr<PaulaProcessor::PreviewAudio> PaulaProcessor::stopPreview()
{
    std::unique_ptr<PreviewAudio> old;
    PreviewBin bin;
    {
        const juce::SpinLock::ScopedLockType sl (lock);
        if (auditionReleaseMs > 0.0) { releasePreviewNow(); collectPreviewReleases (bin); }
        std::swap (preview, old);
        if (auditionReleaseMs > 0.0) adoptPreviewBuffer (old);
        prevPlaying = false;
    }
    previewPos = -1;
    return old;
}

// ---- (PB-008 audition study, checkpoint 6; checkpoint 8: take-over and deferred reclamation. None of this runs unless
// auditionReleaseMs > 0, which only the study tool sets)
bool PaulaProcessor::previewBufferRead (const PreviewAudio* a) const
{
    if (a == nullptr) return false;
    for (const auto& r : prevRel)   if (r.left > 0 && r.audio == a) return true;
    for (const auto& q : prevQuick) if (q.left > 0 && q.audio == a) return true;
    return false;
}

void PaulaProcessor::collectPreviewReleases (PreviewBin& bin)
{
    int b = 0;
    for (auto& e : prevRetire)
        if (e != nullptr && ! previewBufferRead (e.get())) bin[b++] = std::move (e);
}

int PaulaProcessor::reclaimPreviewBuffers()
{
    PreviewBin bin;
    {
        const juce::SpinLock::ScopedLockType sl (lock);
        collectPreviewReleases (bin);
    }
    int n = 0;
    for (auto& e : bin) n += e != nullptr ? 1 : 0;
    return n;   // (bin frees them here, on this thread, after the lock)
}

int PaulaProcessor::previewBuffersKept()
{
    const juce::SpinLock::ScopedLockType sl (lock);
    int n = 0;
    for (auto& e : prevRetire) n += e != nullptr ? 1 : 0;
    return n;
}

void PaulaProcessor::releasePreviewNow()
{
    if (! prevPlaying || preview == nullptr || prevPos >= prevEnd) return;
    int s = -1;
    for (int k = 0; k < kPreviewReleases && s < 0; ++k) if (prevRel[k].left == 0) s = k;
    if (s < 0)
    {
        // both tails busy: the one nearest its end makes room. With the take-over it carries on in a quick slot from the
        // gain it has and ends over at most 1 ms (only a pointer moves: whoever owns its buffer still does); without it
        // (checkpoint 6), or with both quick slots busy too, a fade is cut short (counted)
        s = prevRel[0].left <= prevRel[1].left ? 0 : 1;
        if (auditionTakeover)
        {
            int q = -1;
            for (int k = 0; k < kPreviewQuick && q < 0; ++k) if (prevQuick[k].left == 0) q = k;
            if (q < 0) { q = prevQuick[0].left <= prevQuick[1].left ? 0 : 1; ++auditionReleasesCut; }
            const auto& t = prevRel[s];
            auto& Q = prevQuick[q];
            const float x = (float) t.left / (float) t.len;
            Q = t;
            Q.from = t.from * (0.5f - 0.5f * std::cos (3.14159265f * x));
            Q.len = Q.left = std::max (1, std::min (t.left, (int) std::lround (currentRate * 0.001)));
            ++auditionTakeovers;
        }
        else ++auditionReleasesCut;
    }
    auto& r = prevRel[s];
    r.audio = preview.get(); r.pos = prevPos; r.pitch = prevPitch; r.start = prevStart; r.end = prevEnd; r.loop = prevLoop;
    r.from = 1.0f;
    r.len = r.left = std::max (1, (int) std::lround (currentRate * auditionReleaseMs / 1000.0));
    ++auditionReleases;
}

void PaulaProcessor::adoptPreviewBuffer (std::unique_ptr<PreviewAudio>& old)
{
    if (old == nullptr || ! previewBufferRead (old.get())) return;   // (nothing reads it: the caller frees it, as today)
    int kept = 0, slot = -1;
    for (int k = 0; k < kPreviewRetire; ++k) { if (prevRetire[k] == nullptr) { if (slot < 0) slot = k; } else ++kept; }
    if (slot >= 0)
    {
        prevRetire[slot] = std::move (old);
        if (kept + 1 > auditionRetirePeak.load()) auditionRetirePeak = kept + 1;
        return;
    }
    // (cannot happen after collectPreviewReleases: at most 4 fades read at most 4 buffers) the fades reading it end now,
    // before the caller frees it - never a free under a running fade
    for (auto& r : prevRel)   if (r.audio == old.get()) { r.left = 0; r.audio = nullptr; }
    for (auto& q : prevQuick) if (q.audio == old.get()) { q.left = 0; q.audio = nullptr; }
    ++auditionRetireFallbacks;
}

void PaulaProcessor::renderPreviewReleases (float* l, float* r, int n)
{
    const float g = previewGain.load();
    auto play = [&] (PreviewRelease& rel)
    {
        if (rel.left <= 0 || rel.audio == nullptr) return;
        const auto& a = *rel.audio;
        const bool stereo = ! a.right.empty();
        const double inc = a.rate * rel.pitch / std::max (1.0, currentRate);
        for (int i = 0; i < n && rel.left > 0; ++i)
        {
            if (rel.pos >= rel.end)
            {
                if (rel.loop) rel.pos = rel.start + std::fmod (rel.pos - rel.start, (double) std::max (1, rel.end - rel.start));
                else { rel.left = 0; break; }   // (the sample itself ended inside the fade)
            }
            const int k = (int) rel.pos;
            const float f = (float) (rel.pos - k);
            const int k2 = std::min (k + 1, (int) a.left.size() - 1);
            const float sl = a.left[(size_t) k] + (a.left[(size_t) k2] - a.left[(size_t) k]) * f;
            const float sr = stereo ? a.right[(size_t) k] + (a.right[(size_t) k2] - a.right[(size_t) k]) * f : sl;
            const float x = (float) rel.left / (float) rel.len;
            const float w = g * rel.from * (0.5f - 0.5f * std::cos (3.14159265f * x));
            l[i] += sl * w;
            r[i] += sr * w;
            rel.pos += inc;
            --rel.left;
        }
    };
    for (auto& rel : prevRel) play (rel);
    for (auto& q : prevQuick) play (q);
}

void PaulaProcessor::renderPreview (float* l, float* r, int n)
{
    if (auditionReleaseMs > 0.0) renderPreviewReleases (l, r, n);
    if (! prevPlaying || preview == nullptr) return;
    const auto& a = *preview;
    const bool stereo = ! a.right.empty();
    const double inc = a.rate * prevPitch / std::max (1.0, currentRate);
    const float g = previewGain.load();
    for (int i = 0; i < n; ++i)
    {
        if (prevPos >= prevEnd)
        {
            if (prevLoop) prevPos = prevStart + std::fmod (prevPos - prevStart, (double) std::max (1, prevEnd - prevStart));
            else { prevPlaying = false; previewPos = -1; return; }
        }
        const int k = (int) prevPos;
        const float f = (float) (prevPos - k);
        const int k2 = std::min (k + 1, (int) a.left.size() - 1);
        const float sl = a.left[(size_t) k] + (a.left[(size_t) k2] - a.left[(size_t) k]) * f;
        const float sr = stereo ? a.right[(size_t) k] + (a.right[(size_t) k2] - a.right[(size_t) k]) * f : sl;
        l[i] += sl * g;
        r[i] += sr * g;
        prevPos += inc;
    }
    previewPos = (int) prevPos;
}

void PaulaProcessor::pushSysex (const uint8_t* d, int n)
{
    // [length: 3 bytes, low first; bytes...]; a message that doesn't fit is dropped
    if (d == nullptr || n <= 0 || n > (1 << 22) - 16 || sysexFifo.getFreeSpace() < n + 3) return;
    int k = 0;
    sysexFifo.write (n + 3).forEach ([&] (int idx) { sysexBuf[(size_t) idx] = k < 3 ? (uint8_t) ((n >> (8 * k)) & 255) : d[k - 3]; ++k; });
}

bool PaulaProcessor::readSysex (std::vector<uint8_t>& msg)
{
    if (sysexFifo.getNumReady() < 3) return false;
    int len = 0, k = 0;
    // the length (peeked), then the bytes
    int s1, n1, s2, n2;
    sysexFifo.prepareToRead (3, s1, n1, s2, n2);
    for (int i = 0; i < 3; ++i) len |= sysexBuf[(size_t) (i < n1 ? s1 + i : s2 + (i - n1))] << (8 * i);
    if (sysexFifo.getNumReady() < len + 3) return false;
    msg.resize ((size_t) len);
    sysexFifo.read (len + 3).forEach ([&] (int idx) { if (k >= 3) msg[(size_t) (k - 3)] = sysexBuf[(size_t) idx]; ++k; });
    return true;
}

int PaulaProcessor::readScope (float* dest, int maxSamples)
{
    int got = 0;
    scopeFifo.read (std::min (maxSamples, scopeFifo.getNumReady())).forEach ([&] (int idx) { dest[got++] = scopeBuf[idx]; });
    return got;
}

int64_t PaulaProcessor::audibleClock (bool betweenBlocks) const
{
    int64_t a = player.sampleClock();
    const double rate = std::max (1.0, currentRate);
    if (betweenBlocks)
    {
        // (the screen draws between blocks: the time since the last one, never past its length)
        const double since = juce::Time::getMillisecondCounterHiRes() - vdcBlockMs.load (std::memory_order_relaxed);
        a += (int64_t) juce::jlimit (0.0, (double) vdcBlockLen.load (std::memory_order_relaxed), since * rate / 1000.0);
    }
    a -= player.latencySamples();                                                       // delay compensation (PDC)
    a -= deviceOutLatency.load (std::memory_order_relaxed);                              // the device (native)
    a -= (int64_t) std::llround (visualOffsetMs.load (std::memory_order_relaxed) * rate / 1000.0);   // the manual calibration
    return a;
}

void PaulaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    // (PR-AUD-002) a host block longer than prepareToPlay said: rendered in prepared-size pieces, each with its own MIDI
    // (offsets moved to the piece), instead of growing the scratch buffers on the audio thread
    const int total = buffer.getNumSamples();
    if (total == lastBlock) { if (++sameBlocks == 32) steadyBlock.store (std::min (total, std::max (1, scratchSize)), std::memory_order_relaxed); } else { lastBlock = total; sameBlocks = 0; }   // (NEW-108: what really arrives, once it is steady)
    if (total <= scratchSize || scratchSize <= 0) { processChunk (buffer, midi); return; }
    for (int start = 0; start < total; start += scratchSize)
    {
        const int len = std::min (scratchSize, total - start);
        juce::AudioBuffer<float> piece (buffer.getArrayOfWritePointers(), buffer.getNumChannels(), start, len);   // (refers; no copy)
        pieceMidi.clear();
        // (RT-003) an event outside the block (out of the host's contract) goes in the first or last piece, as
        // processChunk clamps it in a normal block - not dropped (a lost note-off is a stuck note)
        for (const auto meta : midi)
        {
            const int at = juce::jlimit (0, total - 1, meta.samplePosition);
            if (at >= start && at < start + len)
                pieceMidi.addEvent (meta.data, meta.numBytes, at - start);
        }
        processChunk (piece, pieceMidi);
    }
    oversizedBlocks.fetch_add (1, std::memory_order_relaxed);
}

void PaulaProcessor::processChunk (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    // DIAGNOSTICS: how long this block takes against how long it lasts (and the wait for the lock)
    struct Timing
    {
        int64_t start = juce::Time::getHighResolutionTicks(), lockAsked = 0, lockGot = 0;
        int n; double rate;
        ~Timing()
        {
            const auto end = juce::Time::getHighResolutionTicks();
            const double tick = 1000.0 / (double) juce::Time::getHighResolutionTicksPerSecond();
            prv::Diagnostics::get().audioBlock ((double) (end - start) * tick, rate > 0 ? n * 1000.0 / rate : 0.0, (double) (lockGot - lockAsked) * tick);
        }
    } timing { .n = n, .rate = currentRate };

    if (n > scratchSize)   // (only before prepareToPlay has run: processBlock splits anything longer)
    {
        scratchSize = n;
        scratchL.allocate ((size_t) n, true);
        scratchR.allocate ((size_t) n, true);
        inL.allocate ((size_t) n, true);
        inR.allocate ((size_t) n, true);
        radL.allocate ((size_t) n, true);
        radR.allocate ((size_t) n, true);
        allocateVintage (n);
        for (auto& b : cvBuf) b.allocate ((size_t) n, true);
    }
    // the input (SAMPLE), before the buffer becomes the output: mono goes to both sides
    {
        const int ins = std::min (getMainBusNumInputChannels(), buffer.getNumChannels());
        inputChannels.store (ins, std::memory_order_relaxed);
        // AUTO-TUNE / the tuner: the input the modular comes back on
        const int tin = cvTuneInput.load (std::memory_order_relaxed) - 1;
        if (tin >= 0 && tin < std::min (getTotalNumInputChannels(), buffer.getNumChannels()))
        {
            const float* src = buffer.getReadPointer (tin);
            int w = tuneWrite.load (std::memory_order_relaxed);
            for (int i = 0; i < n; ++i) { tuneRing[(size_t) w] = src[i]; w = (w + 1) % kTuneRing; }
            tuneWrite.store (w, std::memory_order_release);
        }
        const float g = inputGain.load (std::memory_order_relaxed);
        if (ins >= 1) juce::FloatVectorOperations::multiply (inL.get(), buffer.getReadPointer (0), g, n);
        else juce::FloatVectorOperations::clear (inL.get(), n);
        if (ins >= 2) juce::FloatVectorOperations::multiply (inR.get(), buffer.getReadPointer (1), g, n);
        else juce::FloatVectorOperations::copy (inR.get(), inL.get(), n);
    }
    audioRunning.store (true, std::memory_order_relaxed);
    buffer.clear();

    midiHost.outputLatencyMs = 1000.0 * n / std::max (1.0, currentRate);

    timing.lockAsked = juce::Time::getHighResolutionTicks();
    const juce::SpinLock::ScopedLockType sl (lock);
    timing.lockGot = juce::Time::getHighResolutionTicks();
    player.synths().feedInput (inL.get(), inR.get(), n);   // (GRANULAR's live recording)

    // (hosted plug-ins are told where the song is by the Player, chunk by chunk: HostPlayHead::chunkTransport)
    player.transportListener = &pluginHost.playHead;

    // CV out (an ES-9): the voltages go to the interface's outputs 3-16, when the song uses any
    bool cvUsed = false;
    for (const auto& c : song.cvSources) cvUsed = cvUsed || (c.kind != prv::CvKind::Off && c.out >= 3);
    for (const auto& in : song.instruments) cvUsed = cvUsed || in.isCvOut();
    const int devOuts = buffer.getNumChannels();
    if (cvUsed) for (int k = 2; k < prv::kCvOutputs; ++k) juce::FloatVectorOperations::clear (cvBuf[k].get(), n);
    for (int k = 0; k < prv::kCvOutputs; ++k) player.cv.out[k] = nullptr;
    cvActive.store (cvUsed && devOuts > 2, std::memory_order_relaxed);

    // render in slices between MIDI events so notes land sample-accurately
    int done = 0;
    auto renderTo = [&] (int end)
    {
        if (end > done)
        {
            if (cvUsed) for (int k = 2; k < prv::kCvOutputs; ++k) player.cv.out[k] = cvBuf[k].get() + done;
            player.render (scratchL.get() + done, scratchR.get() + done, end - done);
            done = end;
        }
    };
    // (the block started when it's heard; a note's time is its place in the block after that)
    const double blockMs = juce::Time::getMillisecondCounterHiRes();
    auto pushMidiInput = [&] (int note, bool on, int vel, int at)
    {
        InputNote in;
        in.timeMs = blockMs + 1000.0 * juce::jlimit (0, n, at) / std::max (1.0, currentRate);
        in.note = note; in.on = on; in.velocity = vel; in.fromMidi = true;
        in.instrument = jamInstrument.load();
        in.pos = player.playPos();   // (rendered up to this message already)
        midiFifo.write (1).forEach ([&] (int idx) { midiNotes[idx] = in; });
    };
    for (const auto meta : midi)
    {
        renderTo (juce::jlimit (0, n, meta.samplePosition));
        // (RT-002) System Exclusive straight from the buffer's bytes: a juce::MidiMessage longer than 8 bytes allocates
        // (and frees) on the heap, here on the audio thread
        if (meta.numBytes > 0 && meta.data[0] == 0xF0) { pushSysex (meta.data, meta.numBytes); continue; }
        const auto msg = meta.getMessage();   // (every other message fits inside it: no allocation)
        if (msg.isNoteOn() && midiToPreview.load() && preview != nullptr)
        {
            // sample browser: play the highlighted file at this note's pitch
            if (auditionReleaseMs > 0.0) releasePreviewNow();   // (PB-008 audition study; audio thread: frees nothing)
            prevStart = 0; prevPos = 0; prevEnd = (int) preview->left.size(); prevLoop = false; prevPlaying = true;
            prevPitch = std::pow (2.0, (msg.getNoteNumber() - 60) / 12.0);
            previewPos = 0;
        }
        else if (msg.isNoteOn())
        {
            const int note = juce::jlimit (1, (int) prv::kNoteMax, msg.getNoteNumber() - 23); // MIDI 60 -> C-3
            const int vel = fullVelocity.load (std::memory_order_relaxed) ? 127 : (int) msg.getVelocity();
            player.jamNoteOn (note, jamInstrument.load(), vel, jamRangeStart.load(), jamRangeEnd.load(), jamRangeLoop.load());
            pushMidiInput (note, true, vel, meta.samplePosition);
        }
        else if (msg.isNoteOff())
        {
            const int note = juce::jlimit (1, (int) prv::kNoteMax, msg.getNoteNumber() - 23);
            player.jamNoteOff (note);
            pushMidiInput (note, false, 0, meta.samplePosition);
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            player.jamAllOff();
        }
        // FOLLOW MIDI CLOCK: the tempo from its ticks; start, continue, stop and position too
        else if (followClock.load (std::memory_order_relaxed) && (msg.isMidiClock() || msg.isMidiStart() || msg.isMidiContinue() || msg.isMidiStop() || msg.isSongPositionPointer()))
        {
            const double t = (clockSamples + meta.samplePosition) / std::max (1.0, currentRate);
            if (msg.isMidiClock())
            {
                clockIn.tick (t);
                if (clockIn.locked (t)) { player.setBeatTempo (clockIn.bpm()); clockBpm.store ((float) clockIn.bpm(), std::memory_order_relaxed); }
            }
            else if (msg.isMidiStart()) { player.playSong (0, 0); sppPos = sppLine = 0; }
            else if (msg.isMidiContinue()) player.playSong (sppPos, sppLine);
            else if (msg.isMidiStop()) player.stop();
            else if (msg.isSongPositionPointer()) prv::songPositionAt (song, msg.getSongPositionPointerMidiBeat(), sppPos, sppLine);
        }
        else if (msg.isController())
        {
            lastCcNumber = msg.getControllerNumber();
            ++ccSerial;
        }
    }
    renderTo (n);
    chunksRun.fetch_add (1, std::memory_order_relaxed);
    if (const bool ac = player.antiClickWanted() != 0; ac != auditionWithSong) { auditionWithSong = ac; auditionReleaseMs = ac ? 5.0 : 0.0; auditionTakeover = true; }
    if (swapFade.load (std::memory_order_acquire) != 0)
    {
        const int len = std::max (1, (int) (currentRate * 0.005)); swapPos = std::max (0, swapPos);
        for (int i = 0; i < n; ++i) { const float g = swapPos >= len ? 0.0f : 0.5f + 0.5f * std::cos (3.14159265f * (float) ++swapPos / (float) len); scratchL[i] *= g; scratchR[i] *= g; }
        if (swapPos >= len) { int asked = 1; swapFade.compare_exchange_strong (asked, 2, std::memory_order_acq_rel); }
    }
    else swapPos = -1;
    vdcBlockMs.store (blockMs, std::memory_order_relaxed); vdcBlockLen.store (n, std::memory_order_relaxed);   // (item 55, VDC)
    lowEnd.process (scratchL.get(), scratchR.get(), n);
    clockSamples += n;
    if (followClock.load (std::memory_order_relaxed) && ! clockIn.locked (clockSamples / std::max (1.0, currentRate))) clockBpm.store (0.0f, std::memory_order_relaxed);
    renderPreview (scratchL.get(), scratchR.get(), n);

    {
        const int space = std::min (n, scopeFifo.getFreeSpace());
        const float* l = scratchL.get() + (n - space);
        const float* r = scratchR.get() + (n - space);
        int k = 0;
        scopeFifo.write (space).forEach ([&] (int idx) { scopeBuf[idx] = 0.5f * (l[k] + r[k]); ++k; });
    }

    // a short fade (switching the output device): no clicks
    {
        const float target = outputGainTarget.load (std::memory_order_relaxed);
        if (outputGain != target || target < 1.0f)
        {
            const float step = (float) (1.0 / (0.010 * std::max (1.0, currentRate)));   // 10 ms
            float* l = scratchL.get();
            float* r = scratchR.get();
            for (int i = 0; i < n; ++i)
            {
                outputGain = target > outputGain ? std::min (target, outputGain + step) : std::max (target, outputGain - step);
                l[i] *= outputGain; r[i] *= outputGain;
            }
        }
    }

    // SAMPLE: the monitor (the input, heard through the app), then what the recorder takes -
    // the input, or everything the app plays (RESAMPLE)
    {
        // (AMIGA / S950: through the vintage sampler - heard like that, recorded at its rate and bits)
        const int source = recSource.load (std::memory_order_relaxed);
        const bool resampling = source == SourceResample;
        const bool old = vintage.active();
        if (source == SourceInput)
        {
            if (old)
            {
                const int k = vintage.process (inL.get(), inR.get(), n, vMonL.get(), vMonR.get(), vDecL.get(), vDecR.get());
                recorder.process (vDecL.get(), vDecR.get(), k, player.isPlaying());
            }
            else recorder.process (inL.get(), inR.get(), n, player.isPlaying());
        }
        if (monitorInput.load (std::memory_order_relaxed))
        {
            const bool through = old && ! resampling;
            juce::FloatVectorOperations::add (scratchL.get(), through ? vMonL.get() : inL.get(), n);
            juce::FloatVectorOperations::add (scratchR.get(), through ? vMonR.get() : inR.get(), n);
        }
        if (resampling)
        {
            if (old)
            {
                const int k = vintage.process (scratchL.get(), scratchR.get(), n, vMonL.get(), vMonR.get(), vDecL.get(), vDecR.get());
                recorder.process (vDecL.get(), vDecR.get(), k, player.isPlaying());
            }
            else recorder.process (scratchL.get(), scratchR.get(), n, player.isPlaying());
        }
        // INTERNET RADIO: added to what goes out (after RESAMPLE: it's not part of the music), and
        // recorded as it came in when SAMPLE's source is RADIO
        radio.process (scratchL.get(), scratchR.get(), radL.get(), radR.get(), n);
        if (source == SourceRadio)
        {
            if (old)
            {
                const int k = vintage.process (radL.get(), radR.get(), n, vMonL.get(), vMonR.get(), vDecL.get(), vDecR.get());
                recorder.process (vDecL.get(), vDecR.get(), k, player.isPlaying());
            }
            else recorder.process (radL.get(), radR.get(), n, player.isPlaying());
        }
    }

    // (PR-AUD-015) the last line of defence: nothing non-finite reaches the device (the preview, the monitor, the radio
    // and the mixer all summed by now); the voltages too
    if (prv::containNonFinite (scratchL.get(), scratchR.get(), n) > 0) nonFiniteOut.fetch_add (1, std::memory_order_relaxed);
    // (PW.4 C04) MONITOR, the listening level: last, on outputs 1-2 only (not the voltages), after everything measured, recorded and
    // exported - gliding to a new value (15 ms), exactly the level at rest; unity changes nothing
    {
        monitorGl.set (juce::jlimit (0.0f, 1.0f, monitorLevel.load (std::memory_order_relaxed)), prv::gainGlideLength (currentRate));
        float* l = scratchL.get();
        float* r = scratchR.get();
        if (monitorGl.moving()) for (int i = 0; i < n; ++i) { const float g = monitorGl.next(); l[i] *= g; r[i] *= g; }
        else if (const float g = monitorGl.value(); g != 1.0f) for (int i = 0; i < n; ++i) { l[i] *= g; r[i] *= g; }
    }
    if (cvUsed) for (int k = 2; k < prv::kCvOutputs; ++k) prv::containNonFinite (cvBuf[k].get(), n);

    if (buffer.getNumChannels() >= 2)
    {
        buffer.copyFrom (0, 0, scratchL.get(), n);
        buffer.copyFrom (1, 0, scratchR.get(), n);
    }
    else if (buffer.getNumChannels() == 1)
    {
        buffer.copyFrom (0, 0, scratchL.get(), n, 0.5f);
        buffer.addFrom (0, 0, scratchR.get(), n, 0.5f);
    }
    // the voltages: outputs 3-16 (the device's channels, in order)
    // CV DELAY: the voltages later (positive), or the music on 1-2 later (negative), to line a modular up
    const int cvDelay = (int) std::lround (std::abs (song.cvDelayMs) * 0.001 * currentRate);
    if (cvUsed && song.cvDelayMs > 0)
        for (int k = 2; k + 1 < prv::kCvOutputs; k += 2) cvDelayLine[k / 2].process (cvBuf[k].get(), cvBuf[k + 1].get(), n, cvDelay);
    if (cvUsed && song.cvDelayMs < 0 && buffer.getNumChannels() >= 2)
        musicDelayLine.process (buffer.getWritePointer (0), buffer.getWritePointer (1), n, cvDelay);
    if (cvUsed) for (int k = 2; k < std::min (devOuts, prv::kCvOutputs); ++k) buffer.copyFrom (k, 0, cvBuf[k].get(), n);
    for (int k = 0; k < prv::kCvOutputs; ++k) player.cv.out[k] = nullptr;
}

void PaulaProcessor::setMonitor (float level)
{
    level = juce::jlimit (0.0f, 1.0f, level);
    monitorLevel.store (level, std::memory_order_relaxed);
    prv::prefs().setValue ("monitorLevel", (double) level);
}

juce::AudioProcessorEditor* PaulaProcessor::createEditor()
{
    return new PaulaEditor (*this);
}

void PaulaProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree st ("PaulasRevenge");
    juce::MemoryBlock songData;
    if (juce::MessageManager::existsAndIsCurrentThread())
    {
        capturePluginStates();
        // (PR-AUD-016) on the message thread - the only thread that changes the song (see Autosave) - the song is packed
        // without the audio lock: the audio thread only reads it, so it never waits for the compression
        songData = prv::writeSong (song);
    }
    else
    {
        // another thread (a host asking): a copy under the lock (a memory copy, not the compression), packed outside it
        std::unique_ptr<prv::Song> copy;
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            copy = std::make_unique<prv::Song> (song);
        }
        songData = prv::writeSong (*copy);
    }
    st.setProperty ("song", songData, nullptr);
    const auto& o = player.options;
    st.setProperty ("model", (int) o.model, nullptr);
    st.setProperty ("zoh", o.zeroOrderHold, nullptr);
    st.setProperty ("eightBit", o.eightBit, nullptr);
    st.setProperty ("crunch", o.crunch8ch, nullptr);
    st.setProperty ("sep3", o.stereoSep, nullptr);   // new key: the old 75% default isn't carried over
    const auto& e = editorState;
    st.setProperty ("instrument", e.instrument, nullptr);
    st.setProperty ("octave", e.octave, nullptr);
    st.setProperty ("step", e.step, nullptr);
    st.setProperty ("block", e.block, nullptr);
    st.setProperty ("seqPos", e.seqPos, nullptr);
    st.setProperty ("fourTrack", e.fourTrackView, nullptr);
    st.setProperty ("blockView", e.blockView, nullptr);
    st.setProperty ("dark", e.darkSkin, nullptr);
    st.setProperty ("skin", e.skin, nullptr);
    st.setProperty ("crt", e.crt, nullptr);
    st.setProperty ("scopes", e.scopes, nullptr);
    st.setProperty ("modernScopes", e.modernScopes, nullptr);
    st.setProperty ("sidebarFold", e.sidebarFold, nullptr);
    st.setProperty ("sidebarTabs", e.sidebarTabs, nullptr);
    st.setProperty ("showLane", e.showLane, nullptr);
    st.setProperty ("showPads", e.showPads, nullptr);
    st.setProperty ("padBank", e.padBank, nullptr);
    st.setProperty ("spectrum", e.showSpectrum, nullptr);
    st.setProperty ("automation", e.showAutomation, nullptr);
    st.setProperty ("autoHeight", e.autoHeight, nullptr);
    st.setProperty ("fx2", e.showFx2, nullptr);
    st.setProperty ("zoom", e.uiZoom, nullptr);
    st.setProperty ("follow", e.follow, nullptr);
    st.setProperty ("folder", e.lastFolder, nullptr);
    st.setProperty ("sampleFolder", e.sampleFolder, nullptr);
    st.setProperty ("file", e.currentFile, nullptr);
    st.setProperty ("fileSha", e.fileSha, nullptr);

    juce::MemoryOutputStream mos (destData, false);
    st.writeToStream (mos);
}

void PaulaProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto st = juce::ValueTree::readFromData (data, (size_t) sizeInBytes);
    if (! st.isValid() || ! st.hasType ("PaulasRevenge")) return;

    if (auto* mb = st["song"].getBinaryData())
    {
        auto sHeld = std::make_unique<prv::Song>(); auto& s = *sHeld;   // (TB4: a Song is ~265 KB with the TABLE BANK - kept off the stack; macOS gives a thread 512 KB)
        juce::String err;
        if (prv::readSong (mb->getData(), mb->getSize(), s, err))
            replaceSong (std::move (s));
    }
    {
        const juce::SpinLock::ScopedLockType sl (lock);
        auto& o = player.options;
        o.model = (prv::PaulaOptions::Model) juce::jlimit (0, 5, (int) st.getProperty ("model", 0));
        o.zeroOrderHold = st.getProperty ("zoh", true);
        o.eightBit = st.getProperty ("eightBit", true);
        o.crunch8ch = st.getProperty ("crunch", true);
        o.stereoSep = st.getProperty ("sep3", 0.2f);
    }
    // (PW.4 C04) the old MASTER level, saved with the app's state by builds before: carried over once as MONITOR (capped at unity - MONITOR
    // adds no gain) when no MONITOR preference exists yet
    if (st.hasProperty ("master") && ! prv::prefs().containsKey ("monitorLevel")) setMonitor ((float) st.getProperty ("master", 1.0f));
    auto& e = editorState;
    e.instrument = st.getProperty ("instrument", 0);
    e.octave = st.getProperty ("octave", 3);
    e.step = st.getProperty ("step", 1);
    e.block = st.getProperty ("block", 0);
    e.seqPos = st.getProperty ("seqPos", 0);
    { const int v = st.getProperty ("blockView", 0); e.blockView = (v == 1 || v == 2 || v == 4 || v == 8) ? v : 0; }
    e.fourTrackView = st.getProperty ("fourTrack", false);   // (PF-008: a new set-up starts in the normal 8-track view; a saved choice is kept)
    e.darkSkin = st.getProperty ("dark", true);
    e.skin = juce::jlimit (0, prv::ui::Theme::kSkins - 1, (int) st.getProperty ("skin", e.darkSkin ? 1 : 0));
    if (e.darkSkin != prv::ui::Theme::skinIsDark (e.skin)) e.skin = e.darkSkin ? 1 : 0;   // (an older DARK setting wins)
    e.skin = prv::ui::Theme::allowedSkin (e.skin); e.darkSkin = prv::ui::Theme::skinIsDark (e.skin);   // (POLAR only: whatever was saved)
    e.crt = st.getProperty ("crt", false);
    e.scopes = st.getProperty ("scopes", true);
    e.modernScopes = st.getProperty ("modernScopes", false);
    e.sidebarFold = juce::jlimit (0, 7, (int) st.getProperty ("sidebarFold", 0));
    e.sidebarTabs = st.getProperty ("sidebarTabs", false);
    e.showLane = st.getProperty ("showLane", false);
    e.showPads = st.getProperty ("showPads", false);
    e.padBank = juce::jlimit (0, 3, (int) st.getProperty ("padBank", 0));
    e.showSpectrum = st.getProperty ("spectrum", true);
    e.showAutomation = st.getProperty ("automation", false);
    e.autoHeight = st.getProperty ("autoHeight", 0);
    e.showFx2 = st.getProperty ("fx2", false);
    e.uiZoom = st.getProperty ("zoom", 0);
    e.follow = st.getProperty ("follow", true);
    e.lastFolder = st.getProperty ("folder", juce::String());
    e.sampleFolder = st.getProperty ("sampleFolder", juce::String());
    e.currentFile = st.getProperty ("file", juce::String());
    e.fileSha = st.getProperty ("fileSha", juce::String());
    jamInstrument = e.instrument;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PaulaProcessor();
}

void PaulaProcessor::setFollowClock (bool on)
{
    followClock = on;
    prv::prefs().setValue ("followMidiClock", on);
    if (! on) withLock ([&] { player.setBeatTempo (0); clockIn.reset(); clockBpm = 0; });
}

void PaulaProcessor::setFullVelocity (bool on)
{
    fullVelocity = on;
    prv::prefs().setValue ("fullVelocity", on);
}

// ---------------------------------------------------------------------------
// AUTO-TUNE / the tuner
int PaulaProcessor::tuneSamples (std::vector<float>& out, int count) const
{
    count = juce::jlimit (0, kTuneRing, count);
    out.resize ((size_t) count);
    const int w = tuneWrite.load (std::memory_order_acquire);
    for (int i = 0; i < count; ++i) out[(size_t) i] = tuneRing[(size_t) ((w - count + i + kTuneRing) % kTuneRing)];
    return count;
}

prv::CvOutSynth* PaulaProcessor::cvAt (int i) const
{
    return dynamic_cast<prv::CvOutSynth*> (const_cast<PaulaProcessor*> (this)->player.synths().at (i));
}

void PaulaProcessor::setCvTest (int instrument, bool on, double volts)
{
    withLock ([&] { if (auto* c = cvAt (instrument)) c->setTesting (on, volts); });
}

