// Paula's Revenge - (Modulation V4, MOD-V4 B) the banks as the interface edits them (BankEdit.h)
#include "BankEdit.h"
#include "../engine/Modulation.h"
#include "../engine/BuiltinSynths.h"
#include "../engine/MegaFilter.h"
#include <set>
#include <algorithm>

namespace prv::ui
{
juce::String bankSourceName (int k)
{
    if (k >= 0 && k < kBankLfos) return "LFO " + juce::String (k + 1);
    if (k >= kBankDraw0 && k < kBankEnv0) return "DRAW " + juce::String (k - kBankDraw0 + 1);   // (PW.6)
    if (k >= kBankEnv0 && k < kBankSources) return "ENV " + juce::String (k - kBankEnv0 + 1);
    return "-";
}

juce::Colour bankSourceColour (int k)
{
    // (PW.7: the approved POLAR V3 design's twenty)
    static const juce::uint32 c[kBankSources] = { 0xffb691fa, 0xff5ecded, 0xff78d7b8, 0xffedc075, 0xffe0a7de, 0xff9baef7, 0xffb1d48a, 0xffefad9a, 0xff9f8dfa, 0xff5bc4b2, 0xffdb92d7, 0xffe1ac82, 0xffaf98ed, 0xff93c3ea, 0xff7adbb6, 0xffe7a5c7, 0xffe2cb74, 0xffa0b5ed, 0xff9bdba1, 0xffe6a8e3 };
    return scheme::source (k, c[juce::jlimit (0, kBankSources - 1, k)]);
}

void preparedBankSource (Modulator& m, int k, int bank)
{
    static const ModBank plain = makeModBank();
    if (k < 0 || k >= kBankSources || ! (m == plain.src[k])) return;   // (used, or edited: left as it is)
    // a track's own bank: its notes, unless another track (or ANY) is picked
    const bool ofTrack = bank >= kChanBank0 && bank < kChanBank0 + kChanBankGroup;
    if (ofTrack) if (const int nf = notesFromParam (m.source); nf >= 0) m.p[nf] = (float) (bank - kChanBank0 + 1) / (float) kMixTracks;
    if (k >= kBankEnv0) { if (ofTrack) m.x.trig = ModTrig::Track; return; }
    m.x.trig = ModTrig::Free; m.x.fullDivs = true; m.p[1] = modFullDivisionAt (1.0);
}

const Modulator& shownBankSource (const ModBank* b, int k, int bank)
{
    static const ModBank plain = makeModBank();
    thread_local Modulator fresh;   // (the message thread's: read at once, never kept)
    k = juce::jlimit (0, kBankSources - 1, k);
    if (b != nullptr && ! (b->src[k] == plain.src[k])) return b->src[k];
    fresh = plain.src[k]; preparedBankSource (fresh, k, bank);
    return fresh;
}

ModTrig effectiveTrigger (const Modulator& m, int bank)
{
    if (m.x.trig != ModTrig::AsBefore) return m.x.trig;
    const bool byInstr = bank < kMixInstruments || m.x.notesInstr >= 0;
    if (m.source == ModSource::Lfo && m.p[3] <= 0.5f) return m.p[2] > 0.5f ? ModTrig::Song : ModTrig::Free;
    return byInstr ? ModTrig::Instrument : ModTrig::Track;
}

juce::String triggerName (ModTrig t)
{
    switch (t)
    {
        case ModTrig::Free: return "FREE";
        case ModTrig::Song: return "SONG";
        case ModTrig::Track: return "TRACK";
        case ModTrig::Instrument: return "INSTRUMENT";
        case ModTrig::Manual: return "MANUAL";
        default: return "-";
    }
}

juce::String bankName (const Song& s, int bank)
{
    if (bank == kMixerBank) return "MIXER (PW.5)";
    if (isChannelBank (bank))
    {
        const int c = bank - kChanBank0;
        auto named = [] (juce::String what, const std::string& nm) { return nm.empty() ? what : what + " " + juce::String (nm).toUpperCase(); };
        if (c < kChanBankGroup) return named ("TRACK " + juce::String (c + 1), c < kMaxTracks ? s.trackNames[(size_t) c] : std::string());
        if (c < kChanBankReturn) return named ("GROUP " + juce::String (c - kChanBankGroup + 1), s.mixer.group[c - kChanBankGroup].name);
        return c < kChanBankMaster ? "SEND " + juce::String::charToString ((juce::juce_wchar) ('A' + c - kChanBankReturn)) : juce::String ("MASTER");
    }
    if (bank < 0 || bank >= kMixInstruments) return "-";
    const auto& nm = s.instruments[(size_t) bank].name;
    return "INSTRUMENT " + juce::String::toHexString (bank + 1).paddedLeft ('0', 2).toUpperCase() + (nm.empty() ? juce::String() : " " + juce::String (nm).toUpperCase());
}

int bankFor (int target)
{
    if (target < 0) return -1;
    if (target < kTotalSlots)   // (an insert: its owner's)
    {
        const auto p = slotPlace (target);
        switch (p.owner)
        {
            case SlotOwner::Instrument: return p.index;
            case SlotOwner::Track:      return kChanBank0 + p.index;
            case SlotOwner::Group:      return kChanBank0 + kChanBankGroup + p.index;
            case SlotOwner::Return:     return kChanBank0 + kChanBankReturn + p.index;
            case SlotOwner::Master:     return kChanBank0 + kChanBankMaster;
            default:                    return -1;
        }
    }
    if (target >= kAutoInstrumentBase && target < kAutoInstrumentBase + kMixInstruments) return target - kAutoInstrumentBase;
    if (isInstStripTarget (target)) return target - kModInstStripBase < kMixInstruments ? target - kModInstStripBase : -1;
    if (isInstEqTarget (target)) return target - kModEqInstBase;
    static_assert (kEqChannelGroup0 == kChanBankGroup && kEqChannelReturn0 == kChanBankReturn && kEqChannelMaster == kChanBankMaster);
    if (isEqTarget (target)) return kChanBank0 + target - kModEqBase;   // (the EQ pages' channels, in the banks' order)
    if (target >= kModStripBase && target < kModStripBase + kMixTracks) return kChanBank0 + target - kModStripBase;
    if (isGroupStripTarget (target)) return kChanBank0 + kChanBankGroup + target - kModGroupStripBase;
    if (isReturnStripTarget (target)) return kChanBank0 + kChanBankReturn + target - kModReturnStripBase;
    if (target == kModMasterStrip) return kChanBank0 + kChanBankMaster;
    return -1;   // (a MACRO, a modulator's control, anything else: not a bank's)
}

juce::String instStripParamName (int p)
{
    static const char* n[] = { "VOL", "OUT", "PAN", "FILTER CUTOFF", "FILTER RESONANCE", "FILTER ENV AMOUNT", "FILTER KEY TRACK", "FILTER DRIVE", "FILTER MIX", "FILTER CHARACTER",
                               "FILTER ENV ATTACK", "FILTER ENV DECAY", "FILTER ENV SUSTAIN", "FILTER ENV RELEASE", "VOL ENV ATTACK", "VOL ENV DECAY", "VOL ENV SUSTAIN", "VOL ENV RELEASE", "WIDTH" };
    static_assert (std::size (n) == kModInstStripParams);
    return p >= 0 && p < kModInstStripParams ? n[p] : "";
}

juce::String whyNotMoved (const Song& s, int target, int param)
{
    // (DRIVE, MIX and CHARACTER belong to the filter MODELs: Paula's own filter has none of them)
    if (! isInstStripTarget (target) || target - kModInstStripBase >= kMixInstruments) return {};
    const auto& in = s.instruments[(size_t) (target - kModInstStripBase)];
    if ((param == kShapeDrive || param == kShapeMix) && in.filterModel == 0 && in.filter < FilterType::Notch) return "PAULA'S OWN FILTER HAS NO DRIVE OR MIX: PICK ANOTHER MODEL FIRST";
    if (param == kShapeChar && ! filterIsCharModel (in.filterModel)) return "ONLY THE CHARACTER FILTER MODELS HAVE THIS KNOB: PICK ONE FIRST";
    return {};
}

juce::String stillMovedBy (const Song& s, int target, int param)
{
    juce::StringArray who;
    auto moves = [&] (const Modulator& md) { if (! md.on() || md.x.bypass) return false; for (const auto& r : md.route) if (r.valid() && ! r.missing && r.target == target && r.param == param) return true; return false; };
    for (int m = 0; m < kMods; ++m) if (moves (s.mixer.mods.mod[m])) who.add ("MOD " + juce::String (m + 1));
    auto bank = [&] (const ModBank* b, const juce::String& name) { if (b != nullptr) for (int k = 0; k < kBankSources; ++k) if (moves (b->src[k])) who.add (bankSourceName (k) + " OF " + name); };
    for (int i = 0; i < kMaxInstruments; ++i) bank (s.instruments[(size_t) i].bank.get(), bankName (s, i));
    bank (s.mixer.bank.get(), "MIXER (PW.5)");
    for (int c = 0; c < kChanBanks; ++c)
        bank (s.mixer.chanBank[c].get(), c < kChanBankGroup ? "TRACK " + juce::String (c + 1) : c < kChanBankReturn ? "GROUP " + juce::String (c - kChanBankGroup + 1)
                                         : c < kChanBankMaster ? "SEND " + juce::String::charToString ((juce::juce_wchar) ('A' + c - kChanBankReturn)) : juce::String ("MASTER"));
    return who.isEmpty() ? juce::String() : " - STILL MOVED BY " + who.joinIntoString (", ");
}

bool bankTargetOk (int target, int param)
{
    if (bankFor (target) < 0 || param < 0) return false;
    if (target < kTotalSlots) return true;
    if (target >= kAutoInstrumentBase && target < kAutoInstrumentBase + kMixInstruments) return param < 512;   // (512 up: a GEAR control - MIDI)
    if (isInstStripTarget (target)) return param < kModInstStripParams;
    if (isEqTarget (target)) return param < kModEqParams;
    if (target >= kModStripBase && target < kModStripBase + kMixTracks) return param < kModStripParams || param == kModStripPan;
    if (isGroupStripTarget (target)) return param < kModGroupStripParams;
    if (isReturnStripTarget (target)) return param < kModReturnStripParams;
    if (target == kModMasterStrip) return param == 0;
    return false;
}

const ModBank* bankOf (const Song& s, int bank)
{
    if (bank == kMixerBank) return s.mixer.bank.get();
    if (isChannelBank (bank)) return s.mixer.chanBank[bank - kChanBank0].get();
    if (bank >= 0 && bank < kMixInstruments) return s.instruments[(size_t) bank].bank.get();
    return nullptr;
}

std::vector<BankRouteRef> bankRoutesOn (const Song& s, int bank, int target, int param)
{
    std::vector<BankRouteRef> out;
    if (const auto* b = bankOf (s, bank))
        for (int k = 0; k < kBankSources; ++k)
            for (int r = 0; r < kModRoutes; ++r)
                if (const auto& rt = b->src[k].route[r]; rt.valid() && rt.target == target && rt.param == param) out.push_back ({ k, r, rt.amount, rt.off, bank });
    return out;
}

std::vector<BankRouteRef> allRoutesOn (const Song& s, int target, int param)
{
    const int bank = bankFor (target);
    auto out = bankRoutesOn (s, bank, target, param);
    if (isMixerBank (bank)) for (auto& o : bankRoutesOn (s, kMixerBank, target, param)) out.push_back (o);
    return out;
}

BankReach bankReach (const PaulaProcessor& proc, int target, int param)
{
    BankReach r;
    const int own = bankFor (target);
    const auto* eng = const_cast<PaulaProcessor&> (proc).player.mixer().bankMods.get();   // (read only: the sources' outputs)
    for (const int bank : { own, isMixerBank (own) ? (int) kMixerBank : -1 })   // (PW.6: its channel's, and PW.5's for the whole mixer)
    if (const auto* b = bankOf (proc.song, bank))
    for (int k = 0; k < kBankSources; ++k)
    {
        const auto& md = b->src[k];
        if (! md.on() || md.x.bypass) continue;
        for (const auto& rt : md.route)
            if (rt.valid() && ! rt.off && ! rt.missing && rt.target == target && rt.param == param)
            {
                r.any = true;
                const bool bi = modBipolar (md);
                r.lo += std::min (rt.amount * (bi ? -1.0f : 0.0f), rt.amount);
                r.hi += std::max (rt.amount * (bi ? -1.0f : 0.0f), rt.amount);
                if (BankPreview::get().live (proc, bank)) r.now += rt.amount * BankPreview::get().out (bank, k);   // (M-10: stopped, PREVIEW on)
                else if (eng != nullptr) r.now += rt.amount * eng->uiOut[modBankSlot (bank, k)].load (std::memory_order_relaxed);
            }
    }
    return r;
}

bool modulationEngineRuns (const PaulaProcessor& proc)
{
    static const void* of = nullptr; static uint32_t seen = 0; static double at = -1.0e9;   // (message thread)
    auto& p = const_cast<PaulaProcessor&> (proc).player;
    const uint32_t now = p.mixer().uiModRuns.load (std::memory_order_relaxed);
    const double ms = juce::Time::getMillisecondCounterHiRes();
    if (of != &proc) { of = &proc; seen = now; at = -1.0e9; }
    if (now != seen) { seen = now; at = ms; }
    return p.isPlaying() || ms - at < 400.0;
}
bool modulationMoves (const PaulaProcessor& proc, int bank) { return modulationEngineRuns (proc) || BankPreview::get().live (proc, bank); }

// ---- (MOD-V4 D, M-10) PREVIEW
BankPreview& BankPreview::get() { static BankPreview p; return p; }
BankPreview::BankPreview() = default;
BankPreview::~BankPreview() = default;

void BankPreview::setOn (bool o)
{
    isOn = o;
    ranBank = -1;   // (starts afresh: its sources from their beginning)
    lastMs = juce::Time::getMillisecondCounterHiRes();
}

bool BankPreview::live (const PaulaProcessor& proc, int bank) const
{
    return isOn && bank >= 0 && bank == ranBank && eng != nullptr && ! const_cast<PaulaProcessor&> (proc).player.isPlaying()
           && ! proc.player.uiKeySounding.load (std::memory_order_relaxed)   // (a key played: what it really does, never the preview's)
           && juce::Time::getMillisecondCounterHiRes() - lastRunMs < 500.0;
}

float BankPreview::out (int bank, int source) const
{
    if (eng == nullptr || bank != ranBank || source < 0 || source >= kBankSources) return 0.0f;
    return eng->uiOut[modBankSlot (bank, source)].load (std::memory_order_relaxed);
}

float BankPreview::position (int bank, int source) const
{
    if (eng == nullptr || bank != ranBank || source < 0 || source >= kBankSources) return -1.0f;
    return eng->uiPos[modBankSlot (bank, source)].load (std::memory_order_relaxed);
}

void BankPreview::tick (const PaulaProcessor& proc, int bank)
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const double secs = std::clamp ((now - lastMs) / 1000.0, 0.0, 0.1);   // (a stall never jumps it far)
    lastMs = now;
    if (! isOn || const_cast<PaulaProcessor&> (proc).player.isPlaying()) { ranBank = -1; return; }
    run (proc, bank, secs);
}

void BankPreview::stepForTests (const PaulaProcessor& proc, int bank, double seconds)
{
    for (double t = 0.0; t < seconds; t += 0.05) run (proc, bank, std::min (0.05, seconds - t));
}

void BankPreview::run (const PaulaProcessor& proc, int bank, double secs)
{
    const auto* b = bankOf (proc.song, bank);
    if (b == nullptr) { ranBank = -1; return; }
    const double sr = 48000.0;
    if (eng == nullptr) eng = std::make_unique<BankEngine>();
    if (bank != ranBank) { eng->prepare (sr); eng->reset(); ranBank = bank; beats = 0.0; gateOn = false; }
    static const Modulator off {};
    static std::array<const Modulator*, kModBankSlots> view {};
    static std::array<int, kModBankSlots> instrOf {}, linkBase {};
    for (int s = 0; s < kModBankSlots; ++s) { view[(size_t) s] = &off; instrOf[(size_t) s] = -1; linkBase[(size_t) s] = 0; }
    for (int k = 0; k < kBankSources; ++k)
    {
        const int s = modBankSlot (bank, k);
        view[(size_t) s] = &b->src[k];
        instrOf[(size_t) s] = bank < kMixInstruments ? bank : -1;
        linkBase[(size_t) s] = modBankSlot (bank, 0);
    }
    eng->uiWatch.store (modBankSlot (bank, watched), std::memory_order_relaxed);
    lastRunMs = juce::Time::getMillisecondCounterHiRes();
    const double bpm = std::max (32, proc.song.tempo);
    int left = (int) std::lround (secs * sr);
    while (left > 0)
    {
        const int n = std::min (left, 256);
        // its envelopes struck every two beats, held for one (as a note on the bank's instrument would; the mixer's: a played key)
        const double was = beats;
        beats += (double) n / sr * bpm / 60.0;
        if (std::floor (was / 2.0) != std::floor (beats / 2.0) || (was == 0.0 && ! gateOn))
        {
            eng->notePos = 0; gateOn = true;
            eng->noteOn (-1, 60, 1.0f, bank < kMixInstruments ? bank : -1);
            for (int k = 0; k < kBankSources; ++k)   // (PW.6: a source with a trigger of its own - that track's or instrument's note, its key)
            {
                const auto& md = b->src[k];
                if (md.x.trig == ModTrig::Manual) eng->manualTrigger (modBankSlot (bank, k), true);
                else if (md.x.notesInstr >= 0) eng->noteOn (-1, 60, 1.0f, md.x.notesInstr);
                if (md.on() && modNotesFrom (md) >= 0) eng->noteOn (modNotesFrom (md), 60, 1.0f, -1);
            }
        }
        else if (gateOn && std::fmod (beats, 2.0) >= 1.0) { eng->keyOff (60); eng->noteOff (-1); for (int t = 0; t < kMixTracks; ++t) eng->noteOff (t); for (int k = 0; k < kBankSources; ++k) eng->manualTrigger (modBankSlot (bank, k), false); gateOn = false; }
        eng->setTransport (beats, true);
        eng->runView (view.data(), instrOf.data(), linkBase.data(), n, bpm, nullptr);
        left -= n;
    }
}

namespace
{
    bool refuse (juce::String* said, const juce::String& why) { if (said) *said = why; return false; }
    // one undo step: the bank changed on a copy (made here, off the audio thread), swapped in under the lock; the old one leaves with `next`
    bool commitBank (PaulaProcessor& proc, int bank, const juce::String& label, bool merge, const std::function<bool (ModBank&)>& change)
    {
        const auto* cur = bankOf (proc.song, bank);
        BankRef next;
        next.p = std::make_unique<ModBank> (cur != nullptr ? *cur : makeModBank());
        if (! change (*next.p)) return false;
        if (isMixerBank (bank)) proc.history.mixer (label.toUpperCase(), merge);
        else proc.history.instrument (bank, label.toUpperCase(), merge);
        proc.withLock ([&] { std::swap (bank == kMixerBank ? proc.song.mixer.bank : isChannelBank (bank) ? proc.song.mixer.chanBank[bank - kChanBank0] : proc.song.instruments[(size_t) bank].bank, next); });
        return true;
    }
    juce::String pct (float a) { return (a >= 0 ? "+" : "") + juce::String (juce::roundToInt (a * 100.0f)) + "%"; }
}

bool mapBankSource (PaulaProcessor& proc, int bank, int source, int target, int param, float amount, const juce::String& name, juce::String* said)
{
    if (bank < 0 || bank >= kAllBanks || bankFor (target) != bank) return refuse (said, bank == kMixerBank ? juce::String ("PW.5'S MIXER BANK TAKES NOTHING NEW: MAP IT IN ITS CHANNEL'S OWN") : juce::String ("NOT A CONTROL THIS BANK MOVES"));
    if (source < 0 || source >= kBankSources || ! bankTargetOk (target, param)) return refuse (said, "NOT A CONTROL MODULATION MOVES");
    if (target >= kAutoInstrumentBase && target < kAutoInstrumentBase + kMixInstruments)   // (a built-in's choice - a mode, a switch - is never moved)
    {
        const auto& ps = builtinParams (proc.song.instruments[(size_t) (target - kAutoInstrumentBase)].pluginKey);
        if (param < (int) ps.size() && ps[(size_t) param].kind == 3) return refuse (said, "A CHOICE (A MODE, A SWITCH) ISN'T MODULATED");
    }
    if (const auto why = whyNotMoved (proc.song, target, param); why.isNotEmpty()) return refuse (said, why);   // (R01)
    const uint32_t fx = target < kTotalSlots ? proc.song.mixer.slot (target).fxId : 0u;
    // (MOD-V4 C) a hosted plug-in's parameter is named by its ID
    std::string pid;
    float picked = 0.5f;   // (a hosted plug-in's parameter swings from its value when it was picked - as the MODULATION page's routes do)
    if (auto* inst = proc.hostedInstanceFor (target)) pid = PluginHost::parameterId (*inst, param).toStdString();
    if (const float v = proc.hostedValueNow (target, param); v >= 0.0f) picked = v;
    bool full = false;
    const bool ok = commitBank (proc, bank, "MAP " + bankSourceName (source) + " > " + name, false, [&] (ModBank& b)
    {
        auto& md = b.src[source];
        preparedBankSource (md, source, bank);
        for (auto& r : md.route) if (r.valid() && r.target == target && r.param == param) { r.amount = std::clamp (amount, -1.0f, 1.0f); return true; }   // (on it already)
        for (auto& r : md.route)
            if (! r.valid())
            {
                r = ModRoute {};
                r.target = target; r.param = param; r.amount = std::clamp (amount, -1.0f, 1.0f); r.base = picked; r.name = name.toStdString(); r.fxId = fx; r.paramId = pid;
                return true;
            }
        full = true;
        return false;
    });
    if (! ok) return refuse (said, full ? bankSourceName (source) + " OF " + bankName (proc.song, bank) + " MOVES " + juce::String (kModRoutes) + " CONTROLS ALREADY: REMOVE ONE FIRST" : "NOT MAPPED");
    if (said)
    {
        *said = bankSourceName (source) + " OF " + bankName (proc.song, bank) + " NOW MOVES " + name + " (" + pct (amount) + ")";
        if (isInstStripTarget (target))   // (R01: mapped, and heard once its module is on)
        {
            const auto& in = proc.song.instruments[(size_t) (target - kModInstStripBase)];
            if (param >= kShapeCutoff && param <= kShapeFltR && in.filter == FilterType::Off) *said += " - SWITCH THE FILTER ON TO HEAR IT";
            if (param >= kShapeVolA && param <= kShapeVolR && ! in.volEnv.on) *said += " - SWITCH VOL ENVELOPE ON TO HEAR IT";
        }
        if (isMixerBank (bank) && source >= kBankEnv0) *said += " - CHOOSE WHAT TRIGGERS IT IN THE DOCK";   // (a mixer ENV needs its trigger)
    }
    return true;
}

bool linkBankSource (PaulaProcessor& proc, int bank, int source, int toSource, int param, const juce::String& name, juce::String* said)
{
    if (bank < 0 || bank >= kAllBanks || source < 0 || source >= kBankSources || toSource < 0 || toSource >= kBankSources) return refuse (said, "NOT A CONTROL MODULATION MOVES");
    if (! (param >= kModParams && param < kModModParams) && ! modLinkable (shownBankSource (bankOf (proc.song, bank), toSource, bank).source, param)) return refuse (said, "A SWITCH OR A CHOICE ISN'T MODULATED");
    juce::String why = "NOT MAPPED";
    const bool ok = commitBank (proc, bank, "MAP " + bankSourceName (source) + " > " + name, false, [&] (ModBank& b)
    {
        if (b.linkWouldCycle (source, toSource)) { why = "THAT WOULD MAKE A CIRCLE: " + bankSourceName (toSource) + " ALREADY MOVES " + bankSourceName (source); return false; }
        preparedBankSource (b.src[source], source, bank); preparedBankSource (b.src[toSource], toSource, bank);
        for (const auto& r : b.src[source].route) if (r.valid() && r.target == kModModBase + toSource && r.param == param) { why = "ALREADY MAPPED"; return false; }
        for (auto& r : b.src[source].route)
            if (! r.valid()) { r = ModRoute {}; r.target = kModModBase + toSource; r.param = param; r.amount = 0.35f; r.name = name.toStdString(); return true; }
        why = bankSourceName (source) + " MOVES " + juce::String (kModRoutes) + " CONTROLS ALREADY: REMOVE ONE FIRST";
        return false;
    });
    if (! ok) return refuse (said, why);
    if (said) *said = bankSourceName (source) + " NOW MOVES " + name + " (+35%)";
    return true;
}

bool unmapBankSource (PaulaProcessor& proc, int bank, int source, int target, int param, juce::String* said)
{
    if (bankOf (proc.song, bank) == nullptr || source < 0 || source >= kBankSources) return refuse (said, "NOTHING TO REMOVE");
    juce::String nm;
    const bool ok = commitBank (proc, bank, "REMOVE " + bankSourceName (source) + " MODULATION", false, [&] (ModBank& b)
    {
        bool any = false;
        for (auto& r : b.src[source].route) if (r.valid() && r.target == target && r.param == param) { nm = r.name; r = ModRoute {}; any = true; }
        return any;
    });
    if (! ok) return refuse (said, "NOTHING TO REMOVE");
    if (said) *said = bankSourceName (source) + " NO LONGER MOVES " + nm + stillMovedBy (proc.song, target, param);
    return true;
}

bool setBankRouteAmount (PaulaProcessor& proc, int bank, int source, int route, float amount, bool merge, juce::String* said)
{
    const auto* b = bankOf (proc.song, bank);
    if (b == nullptr || source < 0 || source >= kBankSources || route < 0 || route >= kModRoutes || ! b->src[source].route[route].valid()) return refuse (said, "NO SUCH ROUTE");
    const float a = std::clamp (amount, -1.0f, 1.0f);
    const juce::String nm = b->src[source].route[route].name;
    if (! commitBank (proc, bank, bankSourceName (source) + " AMOUNT", merge, [&] (ModBank& nb) { nb.src[source].route[route].amount = a; return true; })) return false;
    if (said) *said = bankSourceName (source) + " > " + nm + ": " + pct (a);
    return true;
}

bool invertBankRoute (PaulaProcessor& proc, int bank, int source, int route, juce::String* said)
{
    const auto* b = bankOf (proc.song, bank);
    if (b == nullptr || source < 0 || source >= kBankSources || route < 0 || route >= kModRoutes || ! b->src[source].route[route].valid()) return refuse (said, "NO SUCH ROUTE");
    return setBankRouteAmount (proc, bank, source, route, -b->src[source].route[route].amount, false, said);
}

bool switchBankRoute (PaulaProcessor& proc, int bank, int source, int route, bool on, juce::String* said)
{
    const auto* b = bankOf (proc.song, bank);
    if (b == nullptr || source < 0 || source >= kBankSources || route < 0 || route >= kModRoutes || ! b->src[source].route[route].valid()) return refuse (said, "NO SUCH ROUTE");
    const juce::String nm = b->src[source].route[route].name;
    if (! commitBank (proc, bank, bankSourceName (source) + (on ? " ROUTE ON" : " ROUTE OFF"), false, [&] (ModBank& nb) { nb.src[source].route[route].off = ! on; return true; })) return false;
    if (said) *said = bankSourceName (source) + " > " + nm + (on ? ": ON" : ": OFF (KEPT)");
    return true;
}

bool moveBankRoute (PaulaProcessor& proc, int bank, int source, int route, int toSource, int toTarget, int toParam, const juce::String& name, juce::String* said)
{
    const auto* b = bankOf (proc.song, bank);
    if (b == nullptr || source < 0 || source >= kBankSources || toSource < 0 || toSource >= kBankSources || route < 0 || route >= kModRoutes || ! b->src[source].route[route].valid()) return refuse (said, "NO SUCH ROUTE");
    const ModRoute was = b->src[source].route[route];
    const bool sameTarget = toTarget == was.target && toParam == was.param;
    if (toSource == source && sameTarget) return true;
    if (! sameTarget && (bankFor (toTarget) != bank || ! bankTargetOk (toTarget, toParam))) return refuse (said, "NOT A CONTROL THIS BANK MOVES");
    for (const auto& r : b->src[toSource].route) if (r.valid() && r.target == toTarget && r.param == toParam) return refuse (said, "THAT SOURCE / DESTINATION PAIR ALREADY EXISTS");
    if (! sameTarget) if (const auto why = whyNotMoved (proc.song, toTarget, toParam); why.isNotEmpty()) return refuse (said, why);
    if (toSource != source && isModModTarget (was.target) && b->linkWouldCycle (toSource, was.target - kModModBase)) return refuse (said, "THAT WOULD MAKE A CIRCLE OF MODULATORS");
    ModRoute next = was;
    if (! sameTarget)
    {
        next.target = toTarget; next.param = toParam; next.name = name.toStdString(); next.missing = false;
        next.fxId = toTarget < kTotalSlots ? proc.song.mixer.slot (toTarget).fxId : 0u; next.paramId.clear(); next.base = 0.5f;
        if (auto* inst = proc.hostedInstanceFor (toTarget)) next.paramId = PluginHost::parameterId (*inst, toParam).toStdString();
        if (const float v = proc.hostedValueNow (toTarget, toParam); v >= 0.0f) next.base = v;
    }
    bool full = false;
    const bool ok = commitBank (proc, bank, "ROUTE CHANGED", false, [&] (ModBank& nb)
    {
        if (toSource == source) { nb.src[source].route[route] = next; return true; }
        preparedBankSource (nb.src[toSource], toSource, bank);
        for (auto& r : nb.src[toSource].route) if (! r.valid()) { r = next; nb.src[source].route[route] = ModRoute {}; return true; }
        full = true; return false;
    });
    if (! ok) return refuse (said, full ? bankSourceName (toSource) + " MOVES " + juce::String (kModRoutes) + " CONTROLS ALREADY" : juce::String ("NOT CHANGED"));
    if (said) *said = bankSourceName (toSource) + " NOW MOVES " + juce::String (next.name) + " (" + pct (next.amount) + ")";
    return true;
}

bool editBankSource (PaulaProcessor& proc, int bank, int source, const juce::String& label, bool merge, const std::function<void (Modulator&)>& fn)
{
    if (bank < 0 || bank >= kAllBanks || (bank == kMixerBank && ! proc.song.mixer.bank) || source < 0 || source >= kBankSources) return false;
    return commitBank (proc, bank, bankSourceName (source) + " " + label, merge, [&] (ModBank& b) { preparedBankSource (b.src[source], source, bank); fn (b.src[source]); return true; });
}

std::function<bool (int)>& dockShownHook() { static std::function<bool (int)> h; return h; }
std::function<void (int, bool)>& dockShowHook() { static std::function<void (int, bool)> h; return h; }

std::vector<MenuItem> dockMenuItems (int bank)
{
    std::vector<MenuItem> items;
    if (! dockShowHook() || bank < 0) return items;
    const bool shown = dockShownHook() && dockShownHook() (bank);
    if (modV4Default())
    {
        // (M-5) an instrument's dock is fixed on its pages; the mixer's bank has its own page
        if (isMixerBank (bank))
            items.push_back ({ shown ? "CLOSE THE MIXER'S MODULATION" : "OPEN ITS MODULATION (" + juce::String ("THIS CHANNEL'S LFO / DRAW / ENV)"), [shown, bank] { if (dockShowHook()) dockShowHook() (bank, ! shown); } });
        return items;
    }
    items.push_back ({ shown ? "HIDE THE MODULATION DOCK" : "SHOW THE MODULATION DOCK (THE PAGE FOCUSED, ITS BANK AT THE BOTTOM)", [shown, bank] { if (dockShowHook()) dockShowHook() (bank, ! shown); } });
    return items;
}
std::function<void (int)>& dockFollowHook() { static std::function<void (int)> h; return h; }
std::function<void()>& openMatrixHook() { static std::function<void()> h; return h; }
std::function<void (int, int)>& dockPickHook() { static std::function<void (int, int)> h; return h; }
std::function<int (int)>& dockSourceHook() { static std::function<int (int)> h; return h; }
std::function<void (int)>& openBankHook() { static std::function<void (int)> h; return h; }

juce::String ringDragBank (PaulaProcessor& proc, int target, int param, const juce::String& name, float total, bool first)
{
    static float start = 0.0f;
    const int bank = bankFor (target);
    if (first && isMixerBank (bank) && dockFollowHook()) dockFollowHook() (bank);
    // (PW.6, brief s13) the ring dragged is the one shown: the dock's source when it moves this control, else the source the control names - then
    // picked in the dock, so both say the same. Nothing on it yet: the dock's source is mapped by the drag, as before
    static int dragged = -1;
    if (first)
    {
        dragged = dockSourceHook() && bank >= 0 ? dockSourceHook() (bank) : -1;
        if (dragged >= 0)
            if (const auto on = bankRoutesOn (proc.song, bank, target, param); ! on.empty()
                && std::none_of (on.begin(), on.end(), [] (const BankRouteRef& o) { return o.source == dragged; }))
            {
                dragged = on.front().source;
                if (dockPickHook()) dockPickHook() (bank, dragged);
            }
    }
    const int src = dragged;
    if (src < 0 || ! bankTargetOk (target, param)) return {};
    if (target >= kAutoInstrumentBase && target < kAutoInstrumentBase + kMixInstruments)   // (a built-in's choice: never)
    {
        const auto& ps = builtinParams (proc.song.instruments[(size_t) (target - kAutoInstrumentBase)].pluginKey);
        if (param < (int) ps.size() && ps[(size_t) param].kind == 3) return {};
    }
    if (first)
    {
        start = 0.0f;
        for (const auto& o : bankRoutesOn (proc.song, bank, target, param)) if (o.source == src) start = o.amount;
    }
    const float a = std::clamp (start + total, -1.0f, 1.0f);
    const uint32_t fx = target < kTotalSlots ? proc.song.mixer.slot (target).fxId : 0u;
    std::string pid;
    float picked = 0.5f;   // (a hosted plug-in's parameter swings from its value when it was picked - as the MODULATION page's routes do)
    if (auto* inst = proc.hostedInstanceFor (target)) pid = PluginHost::parameterId (*inst, param).toStdString();
    if (const float v = proc.hostedValueNow (target, param); v >= 0.0f) picked = v;
    bool full = false;
    // the whole drag one undo step (one label, merged): the source mapped on its first move if it wasn't on the control, then its depth
    const bool ok = commitBank (proc, bank, bankSourceName (src) + " DEPTH > " + name, ! first, [&] (ModBank& b)
    {
        auto& md = b.src[src];
        preparedBankSource (md, src, bank);
        for (auto& r : md.route) if (r.valid() && r.target == target && r.param == param) { r.amount = a; return true; }
        for (auto& r : md.route)
            if (! r.valid())
            {
                r = ModRoute {};
                r.target = target; r.param = param; r.amount = a; r.base = picked; r.name = name.toStdString(); r.fxId = fx; r.paramId = pid;
                return true;
            }
        full = true;
        return false;
    });
    if (! ok) return full ? bankSourceName (src) + " MOVES " + juce::String (kModRoutes) + " CONTROLS ALREADY: REMOVE ONE FIRST" : juce::String ("NOT MAPPED");
    return bankSourceName (src) + " > " + name + " " + pct (a);
}

std::vector<MenuItem> bankSourceMenuItems (PaulaProcessor& proc, int target, int param, const juce::String& name, std::function<void (const juce::String&)> status)
{
    std::vector<MenuItem> items;
    const int bank = bankFor (target);
    if (bank < 0 || ! bankTargetOk (target, param)) return items;
    const auto on = bankRoutesOn (proc.song, bank, target, param);
    PaulaProcessor* pp = &proc;
    for (int k = 0; k < kBankSources; ++k)
    {
        juce::String label = bankSourceName (k);
        for (const auto& o : on) if (o.source == k) label += "  (ON IT: " + pct (o.amount) + ")";
        items.push_back ({ label, [pp, bank, k, target, param, name, status]
        {
            juce::String said;
            mapBankSource (*pp, bank, k, target, param, 0.5f, name, &said);
            if (status) status (said);
        } });
    }
    return items;
}

bool automatedNow (const PaulaProcessor& proc, int target, int param)
{
    static std::set<std::pair<int, int>> on;
    static juce::uint32 made = 0; static const void* from = nullptr;
    const auto now = juce::Time::getMillisecondCounter();
    if (from != &proc || now - made > 250 || now < made)
    {
        on.clear(); made = now; from = &proc;
        for (const auto& b : proc.song.blocks) for (const auto& l : b.lanes) if (l.target >= 0 && ! l.bypass) on.insert ({ l.target, l.param });
        for (const auto& t : proc.song.mixer.trackAuto) for (const auto& k : t) if (k.target >= 0) on.insert ({ k.target, k.param });
    }
    return on.count ({ target, param }) > 0;
}

void dressModKnob (PaulaProcessor& proc, PixSlider& k, int target, int param)
{
    auto on = allRoutesOn (proc.song, target, param);
    juce::Colour c { 0x00000000 }; bool neg = false;
    const int picked = dockSourceHook() ? dockSourceHook() (bankFor (target)) : -1;
    std::stable_sort (on.begin(), on.end(), [picked] (const BankRouteRef& a, const BankRouteRef& b) { return (a.source == picked) > (b.source == picked); });
    juce::StringArray t;
    for (const auto& o : on) t.add (bankSourceName (o.source) + " " + pct (o.amount) + (o.off ? " OFF" : ""));
    if (! on.empty()) { c = bankSourceColour (on.front().source); neg = on.front().amount < 0; }
    // the song's older modulators on it too: never hidden (MOD-02)
    for (int m = 0; m < kMods; ++m)
        if (const auto& md = proc.song.mixer.mods.mod[m]; md.on())
            for (const auto& r : md.route) if (r.valid() && r.target == target && r.param == param) { t.add ("MOD " + juce::String (m + 1) + " " + pct (r.amount) + (md.x.bypass ? " OFF" : "")); if (c.isTransparent()) c = pc (0xffc9b9a1); }
    k.setModSource (c, t.size() > 2 ? t[0] + " +" + juce::String (t.size() - 1) + " MORE" : t.joinIntoString ("  "), automatedNow (proc, target, param), neg);
}

void ringRoundValue (PaulaProcessor& proc, PixSlider& k, int target, int param)
{
    const auto br = bankReach (proc, target, param);
    auto at = [&k] (float v) { return juce::jlimit (0.0f, 1.0f, k.value + v); };
    const bool live = modulationMoves (proc, bankFor (target));
    if (br.any) k.setMod (at (br.lo), at (br.hi), live ? at (br.now) : -2.0f); else k.setMod (-1, -1, -1);
    dressModKnob (proc, k, target, param);
}

float hostedBase (const Song& s, int target, int param)
{
    for (const auto& o : allRoutesOn (s, target, param)) return bankOf (s, o.bank)->src[o.source].route[o.route].base;
    for (const auto& m : s.mixer.mods.mod) if (m.on()) for (const auto& r : m.route) if (r.valid() && r.target == target && r.param == param) return r.base;
    return -1.0f;
}

bool setHostedBase (PaulaProcessor& proc, int target, int param, float v, bool merge)
{
    v = std::clamp (v, 0.0f, 1.0f);
    bool any = false;
    std::set<int> banks;
    for (const auto& o : allRoutesOn (proc.song, target, param)) banks.insert (o.bank);
    for (int b : banks)
        any = commitBank (proc, b, "BASE VALUE", merge, [&] (ModBank& nb) { for (auto& m : nb.src) for (auto& r : m.route) if (r.valid() && r.target == target && r.param == param) r.base = v; return true; }) || any;
    bool pool = false;
    for (const auto& m : proc.song.mixer.mods.mod) for (const auto& r : m.route) pool = pool || (r.valid() && r.target == target && r.param == param);
    if (pool)
    {
        if (! any) proc.history.mixer ("BASE VALUE", merge);
        proc.withLock ([&] { for (auto& m : proc.song.mixer.mods.mod) for (auto& r : m.route) if (r.valid() && r.target == target && r.param == param) r.base = v; });
        any = true;
    }
    return any;
}

juce::String routeTagText (const Song& s, int target, int param)
{
    juce::StringArray t;
    for (const auto& o : allRoutesOn (s, target, param)) t.add (bankSourceName (o.source) + " " + pct (o.amount) + (o.off ? " OFF" : ""));
    return t.joinIntoString (juce::String::fromUTF8 (" \xc2\xb7 "));
}

std::vector<MenuItem> bankMenuItems (PaulaProcessor& proc, int target, int param, const juce::String& name, std::function<void (const juce::String&)> status)
{
    std::vector<MenuItem> items;
    const int bank = bankFor (target);
    if (bank < 0 || ! bankTargetOk (target, param)) return items;
    PaulaProcessor* pp = &proc;
    const juce::String scope = bankName (proc.song, bank);
    items.push_back ({ "MAP MODULATION... (" + scope + ")", [pp, target, param, name, status, scope]
    {
        showMenu ("MAP " + name + " - " + scope, bankSourceMenuItems (*pp, target, param, name, status));
    } });
    for (const auto& o : allRoutesOn (proc.song, target, param))
    {
        const int src = o.source, rt = o.route, bank = o.bank;   // (PW.6: PW.5's mixer bank's too)
        const juce::String whose = bank == kMixerBank ? " (PW.5 MIXER BANK)" : "";
        items.push_back ({ (o.off ? "SWITCH ON " : "SWITCH OFF ") + bankSourceName (src) + " (" + pct (o.amount) + ")" + whose, [pp, bank, src, rt, off = o.off, status]
        {
            juce::String said; switchBankRoute (*pp, bank, src, rt, off, &said); if (status) status (said);
        } });
        items.push_back ({ "INVERT " + bankSourceName (src) + " (" + pct (o.amount) + ")" + whose, [pp, bank, src, rt, status]
        {
            juce::String said; invertBankRoute (*pp, bank, src, rt, &said); if (status) status (said);
        } });
        items.push_back ({ "REMOVE " + bankSourceName (src) + " MODULATION" + whose, [pp, bank, src, target, param, status]
        {
            juce::String said; unmapBankSource (*pp, bank, src, target, param, &said); if (status) status (said);
        } });
    }
    if (openMatrixHook()) items.push_back ({ "SHOW IT IN THE MODULATION MATRIX", [] { if (openMatrixHook()) openMatrixHook()(); } });
    for (auto& d : dockMenuItems (bank)) items.push_back (std::move (d));
    return items;
}
} // namespace prv::ui
