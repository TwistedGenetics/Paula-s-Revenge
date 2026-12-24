// Paula's Revenge - (Modulation V4, MOD-V4 B) the banks as the interface edits them (BankEdit.h)
#include "BankEdit.h"
#include "../engine/Modulation.h"
#include "../engine/BuiltinSynths.h"

namespace prv::ui
{
juce::String bankSourceName (int k)
{
    if (k >= 0 && k < kBankLfos) return "LFO " + juce::String (k + 1);
    if (k >= kBankDraw0 && k < kBankEnv0) return "DRAW " + juce::String (k - kBankDraw0 + 1);   // (PW.6)
    if (k >= kBankEnv0 && k < kBankSources) return "ENV " + juce::String (k - kBankEnv0 + 1);
    return "-";
}

juce::String bankName (const Song& s, int bank)
{
    if (bank == kMixerBank) return "MIXER";
    if (bank < 0 || bank >= kMixInstruments) return "-";
    const auto& nm = s.instruments[(size_t) bank].name;
    return "INSTRUMENT " + juce::String::toHexString (bank + 1).paddedLeft ('0', 2).toUpperCase() + (nm.empty() ? juce::String() : " " + juce::String (nm).toUpperCase());
}

int bankFor (int target)
{
    if (target < 0) return -1;
    if (target < kTotalSlots) return isInstrumentSlot (target) ? instrumentOfSlot (target) : kMixerBank;   // (an insert: its owner's scope)
    if (target >= kAutoInstrumentBase && target < kAutoInstrumentBase + kMixInstruments) return target - kAutoInstrumentBase;
    if (isInstStripTarget (target)) return target - kModInstStripBase < kMixInstruments ? target - kModInstStripBase : -1;
    if (isInstEqTarget (target)) return target - kModEqInstBase;
    if (isEqTarget (target)) return kMixerBank;
    if ((target >= kModStripBase && target < kModStripBase + kMixTracks) || isGroupStripTarget (target) || isReturnStripTarget (target) || target == kModMasterStrip) return kMixerBank;
    return -1;   // (a MACRO, a modulator's control, anything else: not a bank's)
}

juce::String stillMovedBy (const Song& s, int target, int param)
{
    juce::StringArray who;
    auto moves = [&] (const Modulator& md) { if (! md.on() || md.x.bypass) return false; for (const auto& r : md.route) if (r.valid() && ! r.missing && r.target == target && r.param == param) return true; return false; };
    for (int m = 0; m < kMods; ++m) if (moves (s.mixer.mods.mod[m])) who.add ("MOD " + juce::String (m + 1));
    auto bank = [&] (const ModBank* b, const juce::String& name) { if (b != nullptr) for (int k = 0; k < kBankSources; ++k) if (moves (b->src[k])) who.add (bankSourceName (k) + " OF " + name); };
    for (int i = 0; i < kMaxInstruments; ++i) bank (s.instruments[(size_t) i].bank.get(), bankName (s, i));
    bank (s.mixer.bank.get(), "MIXER");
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
    if (bank >= 0 && bank < kMixInstruments) return s.instruments[(size_t) bank].bank.get();
    return nullptr;
}

std::vector<BankRouteRef> bankRoutesOn (const Song& s, int bank, int target, int param)
{
    std::vector<BankRouteRef> out;
    if (const auto* b = bankOf (s, bank))
        for (int k = 0; k < kBankSources; ++k)
            for (int r = 0; r < kModRoutes; ++r)
                if (const auto& rt = b->src[k].route[r]; rt.valid() && rt.target == target && rt.param == param) out.push_back ({ k, r, rt.amount });
    return out;
}

BankReach bankReach (const PaulaProcessor& proc, int target, int param)
{
    BankReach r;
    const int bank = bankFor (target);
    const auto* b = bankOf (proc.song, bank);
    if (b == nullptr) return r;
    const auto* eng = const_cast<PaulaProcessor&> (proc).player.mixer().bankMods.get();   // (read only: the sources' outputs)
    for (int k = 0; k < kBankSources; ++k)
    {
        const auto& md = b->src[k];
        if (! md.on() || md.x.bypass) continue;
        for (const auto& rt : md.route)
            if (rt.valid() && rt.target == target && rt.param == param)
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
           && juce::Time::getMillisecondCounterHiRes() - lastRunMs < 500.0;
}

float BankPreview::out (int bank, int source) const
{
    if (eng == nullptr || bank != ranBank || source < 0 || source >= kBankSources) return 0.0f;
    return eng->uiOut[modBankSlot (bank, source)].load (std::memory_order_relaxed);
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
        { eng->notePos = 0; eng->noteOn (-1, 60, 1.0f, bank < kMixInstruments ? bank : -1); gateOn = true; }
        else if (gateOn && std::fmod (beats, 2.0) >= 1.0) { eng->keyOff (60); eng->noteOff (-1); gateOn = false; }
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
        if (bank == kMixerBank) proc.history.mixer (label.toUpperCase(), merge);
        else proc.history.instrument (bank, label.toUpperCase(), merge);
        proc.withLock ([&] { std::swap (bank == kMixerBank ? proc.song.mixer.bank : proc.song.instruments[(size_t) bank].bank, next); });
        return true;
    }
    juce::String pct (float a) { return (a >= 0 ? "+" : "") + juce::String (juce::roundToInt (a * 100.0f)) + "%"; }
}

bool mapBankSource (PaulaProcessor& proc, int bank, int source, int target, int param, float amount, const juce::String& name, juce::String* said)
{
    if (bank < 0 || bank > kMixerBank || bankFor (target) != bank) return refuse (said, "NOT A CONTROL THIS BANK MOVES");
    if (source < 0 || source >= kBankSources || ! bankTargetOk (target, param)) return refuse (said, "NOT A CONTROL MODULATION MOVES");
    if (target >= kAutoInstrumentBase && target < kAutoInstrumentBase + kMixInstruments)   // (a built-in's choice - a mode, a switch - is never moved)
    {
        const auto& ps = builtinParams (proc.song.instruments[(size_t) (target - kAutoInstrumentBase)].pluginKey);
        if (param < (int) ps.size() && ps[(size_t) param].kind == 3) return refuse (said, "A CHOICE (A MODE, A SWITCH) ISN'T MODULATED");
    }
    const uint32_t fx = target < kTotalSlots ? proc.song.mixer.slot (target).fxId : 0u;
    // (MOD-V4 C) a hosted plug-in's parameter is named by its ID
    std::string pid;
    float picked = 0.5f;   // (a hosted plug-in's parameter swings from its value when it was picked - as the MODULATION page's routes do)
    if (auto* inst = proc.hostedInstanceFor (target))
    {
        pid = PluginHost::parameterId (*inst, param).toStdString();
        if (param >= 0 && param < inst->getParameters().size()) picked = std::clamp (inst->getParameters()[param]->getValue(), 0.0f, 1.0f);
    }
    bool full = false;
    const bool ok = commitBank (proc, bank, "MAP " + bankSourceName (source) + " > " + name, false, [&] (ModBank& b)
    {
        auto& md = b.src[source];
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
        if (bank == kMixerBank && source >= kBankEnv0) *said += " - SET WHAT TRIGGERS IT ON MIXER MODULATION";   // (a mixer ENV needs its trigger)
    }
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

bool editBankSource (PaulaProcessor& proc, int bank, int source, const juce::String& label, bool merge, const std::function<void (Modulator&)>& fn)
{
    if (bank < 0 || bank > kMixerBank || source < 0 || source >= kBankSources) return false;
    return commitBank (proc, bank, bankSourceName (source) + " " + label, merge, [&] (ModBank& b) { fn (b.src[source]); return true; });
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
        if (bank == kMixerBank)
            items.push_back ({ shown ? "CLOSE MIXER MODULATION" : "OPEN MIXER MODULATION (THE MIXER'S LFO 1-5 / ENV 1-4)", [shown] { if (dockShowHook()) dockShowHook() (kMixerBank, ! shown); } });
        return items;
    }
    items.push_back ({ shown ? "HIDE THE MODULATION DOCK" : "SHOW THE MODULATION DOCK (THE PAGE FOCUSED, ITS BANK AT THE BOTTOM)", [shown, bank] { if (dockShowHook()) dockShowHook() (bank, ! shown); } });
    return items;
}
std::function<int (int)>& dockSourceHook() { static std::function<int (int)> h; return h; }
std::function<void (int)>& openBankHook() { static std::function<void (int)> h; return h; }

juce::String ringDragBank (PaulaProcessor& proc, int target, int param, const juce::String& name, float total, bool first)
{
    static float start = 0.0f;
    const int bank = bankFor (target);
    const int src = dockSourceHook() && bank >= 0 ? dockSourceHook() (bank) : -1;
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
    if (auto* inst = proc.hostedInstanceFor (target))
    {
        pid = PluginHost::parameterId (*inst, param).toStdString();
        if (param >= 0 && param < inst->getParameters().size()) picked = std::clamp (inst->getParameters()[param]->getValue(), 0.0f, 1.0f);
    }
    bool full = false;
    // the whole drag one undo step (one label, merged): the source mapped on its first move if it wasn't on the control, then its depth
    const bool ok = commitBank (proc, bank, bankSourceName (src) + " DEPTH > " + name, ! first, [&] (ModBank& b)
    {
        auto& md = b.src[src];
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

std::vector<MenuItem> bankMenuItems (PaulaProcessor& proc, int target, int param, const juce::String& name, std::function<void (const juce::String&)> status)
{
    std::vector<MenuItem> items;
    const int bank = bankFor (target);
    if (bank < 0 || ! bankTargetOk (target, param)) return items;
    PaulaProcessor* pp = &proc;
    const juce::String scope = bankName (proc.song, bank);
    items.push_back ({ "MAP MODULATION... (" + scope + ": LFO 1-5 / ENV 1-4)", [pp, target, param, name, status, scope]
    {
        showMenu ("MAP " + name + " - " + scope, bankSourceMenuItems (*pp, target, param, name, status));
    } });
    for (const auto& o : bankRoutesOn (proc.song, bank, target, param))
    {
        const int src = o.source, rt = o.route;
        items.push_back ({ "INVERT " + bankSourceName (src) + " (" + pct (o.amount) + ")", [pp, bank, src, rt, status]
        {
            juce::String said; invertBankRoute (*pp, bank, src, rt, &said); if (status) status (said);
        } });
        items.push_back ({ "REMOVE " + bankSourceName (src) + " MODULATION", [pp, bank, src, target, param, status]
        {
            juce::String said; unmapBankSource (*pp, bank, src, target, param, &said); if (status) status (said);
        } });
    }
    for (auto& d : dockMenuItems (bank)) items.push_back (std::move (d));
    return items;
}
} // namespace prv::ui
