// Paula's Revenge - TWISTED DRUM LAB (see DrumLab.h)
#include "DrumLab.h"
#include "Player.h"
#include "SongOps.h"
#include "BuiltinSynths.h"
#include "ModTypes.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <utility>

namespace prv
{
// ---- the kit with its instrument
KitRef::KitRef() noexcept = default;
KitRef::~KitRef() { delete p; }
KitRef::KitRef (const KitRef& o) : p (o.p != nullptr ? new DrumKit (*o.p) : nullptr) {}
KitRef& KitRef::operator= (const KitRef& o) { if (this != &o) reset (o.p != nullptr ? new DrumKit (*o.p) : nullptr); return *this; }
KitRef::KitRef (KitRef&& o) noexcept : p (std::exchange (o.p, nullptr)) {}
KitRef& KitRef::operator= (KitRef&& o) noexcept { std::swap (p, o.p); return *this; }
void KitRef::reset (DrumKit* k) { if (k != p) delete p; p = k; }

int DrumPattern::lostBy (int newBars) const
{
    int n = 0; for (size_t i = (size_t) (std::max (0, newBars) * kDrumStepsPerBar * kDrumLanes); i < steps.size(); ++i) n += steps[i].on(); return n;
}
void DrumPattern::setBars (int newBars) { bars = newBars <= 1 ? 1 : newBars <= 2 ? 2 : newBars <= 4 ? 4 : 8; steps.resize ((size_t) (lines() * kDrumLanes)); }

void DrumPattern::repeatTo (int newBars)
{
    const size_t had = steps.size(); setBars (newBars); for (size_t i = had; i < steps.size(); ++i) steps[i] = steps[i - had];
}
std::vector<DrumStep> DrumPattern::bar (int b) const { return b >= 0 && b < bars ? std::vector<DrumStep> (steps.begin() + b * kBarSteps, steps.begin() + (b + 1) * kBarSteps) : std::vector<DrumStep> ((size_t) kBarSteps); }
void DrumPattern::setBar (int b, const std::vector<DrumStep>& v) { if (b >= 0 && b < bars && (int) v.size() == kBarSteps) std::copy (v.begin(), v.end(), steps.begin() + b * kBarSteps); }
int DrumPattern::hitsInBar (int b) const { int n = 0; for (const auto& s : bar (b)) n += s.on(); return n; }

DrumKit::DrumKit()
{
    song.name = "DRUM LAB"; song.numTracks = kDrumLanes; song.blocks.assign (kDrumPatterns, Block {}); song.sequence = { 0 }; song.sections.clear();
    song.grooveKind = 0; song.ledFilterAtStart = false;
    for (int l = 0; l < kDrumLanes; ++l) { auto& in = song.instruments[(size_t) l]; in = Instrument {}; in.amigaPan = false; in.pan = 128; }
    compileAll();
}
uint8_t DrumKit::levelOf (int vel) { return (uint8_t) std::clamp ((int) std::lround (vel * 64.0 / 127.0), 1, 64); }
Cell DrumKit::cellFor (const DrumStep& s, int lane)
{
    Cell c; if (! s.on()) return c;
    c.note = (uint8_t) std::clamp (37 + (int) s.pitch, 1, (int) kNoteMax); c.instr = (uint8_t) (lane + 1);
    c.cmd = 0xC; c.param = levelOf (s.vel); c.cmd2 = s.cmd; c.param2 = s.param; return c;
}
void DrumKit::compile (int p)
{
    if (p < 0 || p >= kDrumPatterns) return;
    auto& pt = pattern[(size_t) p]; auto& b = song.blocks[(size_t) p]; b.lines = pt.lines(); auto& t = timing[(size_t) p]; t.assign (pt.steps.size(), StepTiming {});
    for (int s = 0; s < b.lines; ++s) for (int l = 0; l < kDrumLanes; ++l)
    { StepTiming h; const int from = hitsInLine (pt, l, s, h); b.at (s, l) = from >= 0 ? cellFor (pt.at (l, from), l) : Cell {}; t[(size_t) (s * kDrumLanes + l)] = h; }
}
int DrumKit::hitsInLine (const DrumPattern& p, int lane, int line, StepTiming& t)
{
    t = StepTiming {}; const auto over = [] (const DrumStep& s) { return s.hits > 1 && s.over > 1 ? std::min<int> (s.over, kDrumMaxOver) : 1; };
    const auto levels = [&t] (const DrumStep& s, int k0) { if (s.shaped()) for (int k = 0; k < t.hits; ++k) t.level[(size_t) k] = levelOf (s.hitVel (k0 + k)); };
    const auto& own = p.at (lane, line);
    if (own.on() && over (own) == 1) { t.hits = (uint8_t) std::clamp ((int) own.hits, 1, kDrumMaxHits); t.late = (uint8_t) std::clamp ((int) own.late, 0, kDrumMaxLate); levels (own, 0); return line; }
    for (int back = 0; back < kDrumMaxOver && line - back >= 0; ++back)
    {
        const auto& s = p.at (lane, line - back); if (! s.on()) continue;
        const int n = over (s), h = std::clamp ((int) s.hits, 1, kDrumMaxHits); if (back >= n) return -1;
        // hit k is at k * n / h lines from the step: the ones in [back, back + 1)
        const int k0 = (back * h + n - 1) / n, k1 = ((back + 1) * h + n - 1) / n; if (k1 <= k0) return -1;
        t.hits = (uint8_t) (k1 - k0); t.gap = (float) n / (float) h; t.first = (float) (k0 * n - back * h) / (float) h; levels (s, k0); return line - back;
    }
    return -1;
}
DrumRole DrumKit::roleOf (int l) const
{
    if (l < 0 || l >= kDrumLanes) return DrumRole::Percussion;
    if (role[(size_t) l] != DrumRole::FromName) return role[(size_t) l];
    std::string n; for (char c : song.instruments[(size_t) l].name) n += (char) std::tolower ((unsigned char) c);
    auto has = [&] (const char* w) { return n.find (w) != std::string::npos; };
    auto word = [&] (const std::string& w) { for (size_t at = n.find (w); at != std::string::npos; at = n.find (w, at + 1)) { const bool a = at == 0 || ! std::isalpha ((unsigned char) n[at - 1]), b = at + w.size() >= n.size() || ! std::isalpha ((unsigned char) n[at + w.size()]); if (a && b) return true; } return false; };
    if (has ("kick") || word ("bd") || word ("kik")) return DrumRole::Kick;
    if (has ("snare") || word ("sd") || word ("snr")) return DrumRole::Snare;
    return DrumRole::Percussion;
}
bool Song::usesDrumLabPw12() const { for (const auto& in : instruments) if (in.isDrumLab() && in.kit.get()->needsPw12()) return true; return false; }
void Song::newSongChoices() { antiClick = kAntiClickInNewSongs; gritShut = true; noteRelease = true; }
bool Song::gritCanMatter() const
{
    const auto shut = [] (float db) { return db <= -59.9f; }; for (int t = 0; t < kMixTracks; ++t) if (shut (mixer.ch[t].volumeDb)) return true;
    for (const auto& g : mixer.group) if (g.mute || shut (g.volumeDb)) return true;
    const auto level = [] (int target, int param) { return param == 0 && ((target >= kModStripBase && target < kModStripBase + kMixTracks) || isGroupStripTarget (target)); };
    for (const auto& b : blocks) for (const auto& l : b.lanes) if (level (l.target, l.param)) return true;
    for (const auto& t : mixer.trackAuto) for (const auto& a : t) if (level (a.target, a.param)) return true;
    for (const auto& i : mixer.instMacro) for (const auto& m : i) for (const auto& r : m.route) if (level (r.target, r.param)) return true;
    // (ChatGPT, 30 Dec 2026) every modulator: the old pool, the mixer's bank, each mixer channel's and each instrument's. One that can move a fader can close it, whatever its depth now
    const auto closes = [&] (const Modulator& m) { for (const auto& r : m.route) if (level (r.target, r.param)) return true; return false; };
    for (const auto& m : mixer.mods.mod) if (closes (m)) return true;
    const auto bank = [&] (const ModBank* b) { if (b != nullptr) for (const auto& m : b->src) if (closes (m)) return true; return false; };
    if (bank (mixer.bank.get())) return true; for (const auto& c : mixer.chanBank) if (bank (c.get())) return true; for (const auto& in : instruments) if (bank (in.bank.get())) return true;
    return false;
}
bool Song::usesLateLevel() const
{
    const uint8_t M = cmdLetter ('M'); uint8_t p = 0;
    for (const auto& b : blocks) for (int t = 0; t < numTracks; ++t) for (int l = 0; l < b.lines; ++l)
    {
        const Cell& c = b.at (l, t); if (c.note == 0 || c.note > kNoteMax || ! c.has (0xC, p)) continue;
        if (c.has (M, p) && p > 0) { if (p != 0x80) return true; continue; }
        const bool ed = (c.cmd == 0xE && (c.param >> 4) == 0xD && (c.param & 15) > 0) || (c.cmd2 == 0xE && (c.param2 >> 4) == 0xD && (c.param2 & 15) > 0);
        if (grooveKind != 0 && ! ed) return true;
    }
    for (const auto& in : instruments) if (in.isDrumLab()) for (const auto& pt : in.kit.get()->pattern) for (const auto& s : pt.steps) if (s.on() && s.cmd == M && s.param > 0 && s.param != 0x80) return true;
    return false;
}
bool Song::usesDrumLabPw13() const { if (drumLabGroove && usesDrumLab()) return true; for (const auto& in : instruments) if (in.isDrumLab() && in.kit.get()->needsPw13()) return true; return false; }
bool DrumPattern::needsPw13() const { for (const auto& s : steps) if (s.on() && (s.hits > 6 || s.shaped() || (s.over != 1 && s.over != 2 && s.over != 4))) return true; return false; }
bool DrumKit::needsPw13() const { for (const auto& p : pattern) if (p.needsPw13()) return true; return false; }
bool DrumKit::needsPw12() const
{
    for (auto r : role) if (r != DrumRole::FromName) return true;
    for (const auto& p : pattern) { if (p.bars == 1) return true; for (const auto& s : p.steps) if (s.on() && s.over > 1) return true; }
    return false;
}
const StepTiming* DrumKit::row (int block, int line) const
{
    if (block < 0 || block >= kDrumPatterns) return nullptr;
    const auto& t = timing[(size_t) block]; const size_t at = (size_t) (line * kDrumLanes); return line >= 0 && at + kDrumLanes <= t.size() ? t.data() + at : nullptr;
}
void DrumKit::setLane (int lane, const Instrument& from, const std::string& name)
{
    if (lane < 0 || lane >= kDrumLanes) return;
    auto& in = song.instruments[(size_t) lane]; in = from;
    in.name = name; in.plugin = false; in.pluginKey.clear(); in.pluginName.clear(); in.pluginState.clear(); in.midiOut = in.cvOut = false; in.kit.reset (nullptr); in.rom.reset();
    in.phrases.clear(); in.layerFrom = in.layerTrack = -1; in.switchedOff = false; in.mono = false; in.antiClick = 0;   // (the kit goes by the Drum Lab's own)
   
    if (in.amigaPan) { in.amigaPan = false; in.pan = 128; }   // (a lane has no Amiga side: it is placed by its own PAN)
}
void makeDrumLab (Instrument& in)
{
    in = Instrument {}; in.plugin = true; in.pluginKey = kDrumLabKey; in.pluginName = "TWISTED DRUM LAB"; in.name = "DRUM LAB"; in.volume = 64; in.kit.reset (new DrumKit);
}

// ---- a lane's knobs
const char* const kDrumParamNames[kDrumParams] = { "PITCH", "FINE", "VOLUME", "PAN", "START", "END", "CUTOFF", "RESO", "FILTER ENV", "DRIVE", "ATTACK", "DECAY", "SUSTAIN", "RELEASE" };
namespace
{
    float unit (float v) { return std::clamp (v, 0.0f, 1.0f); }
    float time01 (float s) { return unit (std::log10 (std::max (0.001f, s) / 0.001f) / 4.0f); }   // (as PARAMS: 1 ms .. 10 s)
    float timeOf (float v) { return 0.001f * std::pow (10000.0f, unit (v)); }
}
constexpr float kLaneEqHz[3] = { 100.0f, 1000.0f, 8000.0f };
float drumParam01 (const Instrument& x, int k)
{
    const float n = (float) std::max<size_t> (1, x.data.size());
    switch (k)
    {
        case dpPitch: return unit ((float) (x.transpose + 24) / 48.0f);
        case dpFine: return unit ((float) (x.finetune + 8) / 16.0f);
        case dpVolume: return unit ((float) x.volume / 64.0f);
        case dpPan: return unit ((float) x.pan / 255.0f);
        case dpStart: return x.hasData() ? unit ((float) x.rangeStart() / n) : 0.0f;
        case dpEnd: return x.hasData() ? unit ((float) x.rangeEnd() / n) : 1.0f;
        case dpCutoff: return x.filter == FilterType::Off ? 1.0f : unit (std::log10 (std::max (20.0f, x.cutoff) / 20.0f) / 3.0f);
        case dpReso: return unit (x.resonance);
        case dpFilterEnv: return unit ((x.filterEnvAmount + 8.0f) / 16.0f);
        case dpDrive: return unit (x.filterDrive / 24.0f);
        case dpAttack: return x.volEnv.on ? time01 (x.volEnv.attack) : 0.0f;
        case dpDecay: return time01 (x.volEnv.decay);
        case dpSustain: return x.volEnv.on ? unit (x.volEnv.sustain) : 1.0f;
        case dpRelease: return time01 (x.volEnv.release);
        case dpLoopStart: return x.hasData() ? unit ((float) x.loopStart / n) : 0.0f;
        case dpLoopLength: return x.hasData() ? unit ((float) x.loopLength / n) : 0.0f;
        default: break;
    }
    if (k < dpEq || k >= dpFx) return 0.0f;
    const int band = (k - dpEq) / 3; const auto& b = x.eq.band[band];
    switch ((k - dpEq) % 3)   // (as modulation moves an EQ's points: modulatedEq)
    {
        case 0: return unit (std::log (std::max (kEqMinHz, b.used ? b.freq : kLaneEqHz[band]) / kEqMinHz) / std::log (kEqMaxHz / kEqMinHz));
        case 1: return b.used ? unit ((b.gain + kEqMaxDb) / (2.0f * kEqMaxDb)) : 0.5f;
        default: return unit (std::log (std::max (0.1f, b.used ? b.q : 1.0f) / 0.1f) / std::log (100.0f));
    }
}
void setDrumParam (Instrument& x, int k, float v)
{
    v = unit (v); const int len = (int) x.data.size();
    auto filterOn = [&] { if (x.filter == FilterType::Off) { x.filter = FilterType::LowPass; if (k != dpCutoff) x.cutoff = 20000.0f; } };
    switch (k)
    {
        case dpPitch: x.transpose = (int) std::lround (v * 48.0f) - 24; break;
        case dpFine: x.finetune = std::min (7, (int) std::lround (v * 16.0f) - 8); break;
        case dpVolume: x.volume = (int) std::lround (v * 64.0f); break;
        case dpPan: x.amigaPan = false; x.pan = std::abs (v - 0.5f) < 0.008f ? 128 : (int) std::lround (v * 255.0f); break;
        case dpStart: if (len > 0) { const int e = x.rangeEnd(); x.playStart = std::clamp ((int) std::lround (v * (float) len), 0, e - 1); x.playEnd = e; } break;
        case dpEnd: if (len > 0) x.playEnd = std::clamp ((int) std::lround (v * (float) len), std::min (len, x.rangeStart() + 1), len); break;
        case dpCutoff: x.cutoff = 20.0f * std::pow (1000.0f, v); if (v < 0.999f) filterOn(); break;
        case dpReso: x.resonance = v; if (v > 0) filterOn(); break;
        case dpFilterEnv: x.filterEnvAmount = std::abs (v - 0.5f) < 0.005f ? 0.0f : v * 16.0f - 8.0f; if (x.filterEnvAmount != 0) filterOn(); break;
        case dpDrive: x.filterDrive = v * 24.0f; if (v > 0) filterOn(); break;
        case dpAttack: case dpDecay: case dpSustain: case dpRelease:
        {
            auto& e = x.volEnv; if (! e.on) { e.on = true; e.attack = 0.001f; e.sustain = 1.0f; }
            if (k == dpAttack) e.attack = timeOf (v); else if (k == dpDecay) e.decay = timeOf (v); else if (k == dpSustain) e.sustain = v; else e.release = timeOf (v); break;
        }
        case dpLoopStart: x.loopStart = std::clamp ((int) std::lround (v * (float) len), 0, std::max (0, len - 4)); x.loopLength = std::min (x.loopLength, len - x.loopStart); break;
        case dpLoopLength: x.loopLength = std::clamp ((int) std::lround (v * (float) len), 0, std::max (0, len - x.loopStart)); break;
        default: break;
    }
    if (k < dpEq || k >= dpFx) return;
    startDrumEq (x.eq); auto& b = x.eq.band[(k - dpEq) / 3]; b.on = true;
    switch ((k - dpEq) % 3)
    {
        case 0: b.freq = kEqMinHz * std::pow (kEqMaxHz / kEqMinHz, v); break;
        case 1: b.gain = std::abs (v - 0.5f) < 0.006f ? 0.0f : (v * 2.0f - 1.0f) * kEqMaxDb; break;
        default: b.q = 0.1f * std::pow (100.0f, v); break;
    }
}
void startDrumEq (ChannelEq& e)
{
    const EqType ty[] = { EqType::LowShelf, EqType::Bell, EqType::HighShelf };
    for (int b = 0; b < 3; ++b) if (! e.band[b].used) { e.band[b] = {}; e.band[b].used = e.band[b].on = true; e.band[b].type = ty[b]; e.band[b].freq = kLaneEqHz[b]; }
}
float drumParam01 (const DrumKit& k, int l, int p)
{
    if (l < 0 || l >= kDrumLanes || p < 0 || p >= kDrumLaneParams) return 0.0f;
    return p < dpFx ? drumParam01 (k.song.instruments[(size_t) l], p) : unit (k.song.mixer.inst[l][(p - dpFx) / kFxParams].p[(p - dpFx) % kFxParams]);
}
void setDrumParam (DrumKit& k, int l, int p, float v)
{
    if (l < 0 || l >= kDrumLanes || p < 0 || p >= kDrumLaneParams) return;
    if (p < dpFx) setDrumParam (k.song.instruments[(size_t) l], p, v); else k.song.mixer.inst[l][(p - dpFx) / kFxParams].p[(p - dpFx) % kFxParams] = unit (v);
}
const HostDial* drumLaneDial (const DrumKit& k, int l, int p)
{
    if (l < 0 || l >= kDrumLanes || p < dpFx || p >= kDrumLaneParams) return nullptr;
    const auto& f = k.song.mixer.inst[l][(p - dpFx) / kFxParams]; const int n = (p - dpFx) % kFxParams;
    return f.type == FxType::Plugin && n < (int) f.dials.size() && f.dials[(size_t) n].used() ? &f.dials[(size_t) n] : nullptr;
}
bool drumParamThere (const DrumKit& k, int l, int p)
{
    if (l < 0 || l >= kDrumLanes || p < 0 || p >= kDrumLaneParams || ! k.laneUsed (l)) return false;
    if (p == dpEq + 2 || p == dpEq + 8) return false;   // (a shelf has no Q)
    if (p < dpFx) return p < dpLoopStart || p >= dpEq || k.song.instruments[(size_t) l].isLooped();
    const auto& f = k.song.mixer.inst[l][(p - dpFx) / kFxParams]; if (f.type == FxType::Plugin) return drumLaneDial (k, l, p) != nullptr; if (! isBuiltinFx (f.type)) return false;
    const auto& ps = fxParams (f.type); const size_t n = (size_t) ((p - dpFx) % kFxParams); return n < ps.size() && ! ps[n].hidden && ! std::string (ps[n].name).empty();
}
bool drumParamMoves (const DrumKit& k, int l, int p) { return drumParamThere (k, l, p) && (p < dpFx || drumLaneDial (k, l, p) != nullptr || fxParams (k.song.mixer.inst[l][(p - dpFx) / kFxParams].type)[(size_t) ((p - dpFx) % kFxParams)].target()); }
std::string drumParamName (const DrumKit& k, int l, int p)
{
    const std::string lane = "LANE " + std::to_string (l + 1) + " "; if (l < 0 || l >= kDrumLanes || p < 0 || p >= kDrumLaneParams) return lane;
    if (p < kDrumParams) return lane + kDrumParamNames[p]; if (p == dpLoopStart) return lane + "LOOP START"; if (p == dpLoopLength) return lane + "LOOP LENGTH";
    if (p < dpFx) { static const char* const b[] = { "LOW ", "MID ", "HIGH " }; static const char* const w[] = { "FREQ", "GAIN", "Q" }; return lane + b[(p - dpEq) / 3] + w[(p - dpEq) % 3]; }
    const int f = (p - dpFx) / kFxParams, n = (p - dpFx) % kFxParams; const auto& s = k.song.mixer.inst[l][f]; const std::string at = lane + "FX" + std::to_string (f + 1) + " ";
    if (s.type == FxType::Plugin) return at + s.pluginName + " PARAM " + std::to_string (n + 1);
    return drumParamThere (k, l, p) ? lane + fxShortName (s.type) + " " + std::string (fxParams (s.type)[(size_t) n].name) : at + "KNOB " + std::to_string (n + 1);
}
const std::vector<SynthParam>& drumLabParams()
{
    static const std::vector<std::string> sections = [] { std::vector<std::string> v; for (int l = 0; l < kDrumLanes; ++l) v.push_back (std::to_string (l) + ":LANE " + std::to_string (l + 1) + ">SOUND"); return v; }();
    static const auto kit = std::make_unique<DrumKit>();
    static const std::vector<std::string> names = [] { std::vector<std::string> v; for (int l = 0; l < kDrumLanes; ++l) for (int k = 0; k < kDrumLaneParams; ++k) v.push_back (drumParamName (*kit, l, k)); return v; }();
    static const std::vector<SynthParam> all = []
    {
        std::vector<SynthParam> v;
        for (int l = 0; l < kDrumLanes; ++l) for (int k = 0; k < kDrumLaneParams; ++k) v.push_back ({ names[(size_t) (l * kDrumLaneParams + k)].c_str(), sections[(size_t) l].c_str(), 0, 100, drumParam01 (*kit, l, k) * 100.0f, 0, "%", "" });
        return v;
    }();
    return all;
}

// ---- playing
struct DrumLabSynth::Impl
{
    Player::LaneMove move[kDrumLanes]; float at[kDrumLanes][kDrumLaneParams] {}; bool moved[kDrumLanes][kDrumLaneParams] {}; int movedN[kDrumLanes] {}; MixerEngine::OuterMoves outer;   // (what modulation / automation say now: the knob's place)
    void workOut()
    {
        outer.any = false;
        for (int l = 0; l < kDrumLanes; ++l)
        {
            auto& m = move[l]; outer.eqOn[l] = false; for (int f = 0; f < kInstInserts; ++f) outer.slotOn[l * kInstInserts + f] = false;
            if (movedN[l] == 0 || kit == nullptr) { if (m.any) m = {}; continue; }
            const auto& x = kit->song.instruments[(size_t) l]; m = {}; m.any = true; double semis = 0;
            for (int k = 0; k < kDrumLaneParams; ++k)
            {
                if (! moved[l][k]) continue;
                const float b = drumParam01 (*kit, l, k), d = at[l][k] - b;
                if (k >= dpFx) { const int f = l * kInstInserts + (k - dpFx) / kFxParams; if (! outer.slotOn[f]) { outer.slotOn[f] = true; std::fill_n (outer.slot[f], kFxParams, 0.0f); } outer.slot[f][(k - dpFx) % kFxParams] = d; outer.any = true; continue; }
                if (k >= dpEq) { if (! outer.eqOn[l]) { outer.eqOn[l] = true; std::fill_n (outer.eq[l], 9, 0.0f); } outer.eq[l][k - dpEq] = d; outer.any = true; continue; }
                auto shape = [&] (int p) { m.shapeOn |= 1u << (p - kModInstStripGains); m.shape[p - kModInstStripGains] = d; };
                switch (k)
                {
                    case dpPitch: semis += d * 48.0; break; case dpFine: semis += d * 2.0; break; case dpVolume: m.volFull = b <= 0.0f; m.vol = m.volFull ? at[l][k] : at[l][k] / b; break; case dpPan: m.pan = d * 2.0f; break;
                    case dpStart: m.start = d; break; case dpEnd: m.end = d; break; case dpLoopStart: m.loopStart = d; break; case dpLoopLength: m.loopLen = d; break; case dpCutoff: shape (kShapeCutoff); break; case dpReso: shape (kShapeReso); break; case dpFilterEnv: shape (kShapeEnvAmt); break; case dpDrive: shape (kShapeDrive); break;
                    case dpAttack: shape (kShapeVolA); break; case dpDecay: shape (kShapeVolD); break; case dpSustain: shape (kShapeVolS); break; default: shape (kShapeVolR); break;
                }
            }
            if (semis != 0) m.pitch = std::exp2 (semis / 12.0);
        }
    }
    Player player; const DrumKit* kit = nullptr; double rate = 48000; int64_t clock = 0;
    enum Kind { On, Off, AllOff, Tick, Hear };
    struct Ev { Kind kind; int offset, a, b, c; SongTick t; };
    static constexpr int kMaxEv = 512; Ev ev[kMaxEv]; int n = 0;
    struct Later { int64_t at = 0; SongTick t; }; static constexpr int kMaxLater = 64; Later later[kMaxLater]; int nLater = 0;   // (a note that began between two ticks: its ticks follow the song's by as much)
    SongTick last; int64_t lastAt = -1, shift = 0;
    int64_t songClock = 0; bool armedJoins = false;
    bool running = false, now = false; int cur = -1, queued = -1, armed = -1, note = -1;
    float gain = 1, gainTo = 1, gainNext = 1; double selfLeft = 0; int songTempo = 125, songSpeed = 6, ownAntiClick = 0;
    void push (Kind k, int offset, int a = 0, int b = 0, int c = 0, const SongTick* t = nullptr) { if (n < kMaxEv) { ev[n++] = { k, std::max (0, offset), a, b, c, t != nullptr ? *t : SongTick {} }; } }
};

DrumLabSynth::DrumLabSynth() : d (std::make_unique<Impl>()) { d->player.inner = true; d->player.laneMoves = d->move; d->player.mixer().outerMoves = &d->outer; }
void DrumLabSynth::setParameter (int i, float v)
{
    if (i < 0 || i >= kDrumLanes * kDrumLaneParams) return; const int l = i / kDrumLaneParams, k = i % kDrumLaneParams;
    if (k >= dpFx && d->kit != nullptr && d->kit->song.mixer.inst[l][(k - dpFx) / kFxParams].type == FxType::Plugin)
    {
        if (const auto* h = drumLaneDial (*d->kit, l, k); h != nullptr && h->index >= 0) if (auto* e = d->player.mixer().effectAt (instrumentSlot (l, (k - dpFx) / kFxParams))) e->setParameter (h->index, std::clamp (v, 0.0f, 1.0f));
        return;   // (as every hosted plug-in's: from the value it had when the route was made, and left where automation left it)
    }
    d->at[l][k] = std::clamp (v, 0.0f, 1.0f); if (! d->moved[l][k]) { d->moved[l][k] = true; ++d->movedN[l]; }
}
void DrumLabSynth::restoreParameter (int i)
{
    if (i < 0 || i >= kDrumLanes * kDrumLaneParams) return; const int l = i / kDrumLaneParams, k = i % kDrumLaneParams;
    if (d->moved[l][k]) { d->moved[l][k] = false; --d->movedN[l]; }
}
float DrumLabSynth::parameterBase (int i) const { return d->kit != nullptr && i >= 0 && i < kDrumLanes * kDrumLaneParams && ! (i % kDrumLaneParams >= dpFx && d->kit->song.mixer.inst[i / kDrumLaneParams][(i % kDrumLaneParams - dpFx) / kFxParams].type == FxType::Plugin) ? drumParam01 (*d->kit, i / kDrumLaneParams, i % kDrumLaneParams) : -1.0f; }
DrumLabSynth::~DrumLabSynth() = default;
MixerEngine& DrumLabSynth::mixer() { return d->player.mixer(); }
void DrumLabSynth::prepare (double sampleRate, int) { d->rate = sampleRate; d->player.setSampleRate (sampleRate); }
void DrumLabSynth::noteOn (int m, int vel, int offset) { d->push (Impl::On, offset, m, vel, ! live ? 0 : join ? 2 : 1); join = false; }
void DrumLabSynth::blockClock (int64_t c) { d->songClock = c; }
void DrumLabSynth::stampStep (int64_t clock, int pattern, int step)
{
    const uint64_t n = stepCount.load (std::memory_order_relaxed); const auto k = (size_t) (n % kSteps);
    stepClock[k].store ((uint64_t) clock, std::memory_order_relaxed); stepRing[k].store (((uint64_t) (uint32_t) pattern << 32) | (uint32_t) step, std::memory_order_relaxed); stepCount.store (n + 1, std::memory_order_release);
}
DrumLabSynth::Shown DrumLabSynth::shownAt (int64_t clock) const
{
    // (newest first; the oldest, which the writer may be on, aren't read)
    const uint64_t n = stepCount.load (std::memory_order_acquire);
    for (uint64_t k = n; k > 0 && n - k < kSteps - 32; --k)
    {
        const auto at = (size_t) ((k - 1) % kSteps); if ((int64_t) stepClock[at].load (std::memory_order_relaxed) > clock) continue;
        const uint64_t v = stepRing[at].load (std::memory_order_relaxed); return { (int) (uint32_t) (v >> 32), (int) (uint32_t) v };
    }
    return {};
}
void DrumLabSynth::noteOff (int m, int offset) { d->push (Impl::Off, offset, m); }
void DrumLabSynth::allNotesOff (int offset) { d->push (Impl::AllOff, offset); }
void DrumLabSynth::songTick (const SongTick& t) { d->push (Impl::Tick, t.offset, 0, 0, 0, &t); }
void DrumLabSynth::hearLane (int lane, int velocity, int pitch) { d->push (Impl::Hear, 0, lane, velocity, pitch); }
void DrumLabSynth::playerOptions (const PaulaOptions& o) { d->player.options = o; }
void DrumLabSynth::updateSong (const Song& s) { d->songTempo = std::clamp (s.tempo, 32, 255); d->songSpeed = std::clamp (s.speed, 1, 31); d->player.stepGroove = s.drumLabGroove ? s.grooveKind : 0; d->player.stepGrooveAmount = s.grooveAmount; d->player.kitLateLegacy = s.lateLevelLegacy; d->player.kitAntiClick = d->ownAntiClick == 0 ? (int) s.antiClick : std::min (d->ownAntiClick - 1, 2); }
int  DrumLabSynth::latency() const { return d->player.mixer().totalLatency(); }
void DrumLabSynth::update (const Instrument& in)
{
    auto& p = d->player; const auto* k = in.kit.get(); d->ownAntiClick = in.antiClick;   // (updateSong comes next)
    if (k != d->kit) { d->kit = k; p.setSong (k != nullptr ? &k->song : nullptr); p.steps = k; }
    if (k != nullptr) for (int l = 0; l < kDrumLanes; ++l) p.mute[l].store (! k->heard (l), std::memory_order_relaxed);
}

void DrumLabSynth::render (float* left, float* right, int numSamples)
{
    auto& q = *d; auto& p = q.player;
    if (q.kit == nullptr) { std::fill (left, left + numSamples, 0.0f); std::fill (right, right + numSamples, 0.0f); q.n = 0; q.clock += numSamples; return; }
    q.workOut();
    int i = 0, pos = 0;
    auto innerTick = [&] (const SongTick& t)
    {
        if (p.innerAtLine() && q.queued >= 0)
        {
            const int line = p.innerLine(); const auto how = q.kit->change;
            if (q.now || line == 0 || (how == DrumChange::NextBar && line % kDrumStepsPerBar == 0)) { p.startInner (q.queued); q.cur = q.queued; q.queued = -1; q.now = false; q.gainTo = q.gainNext; }
        }
        if (p.innerAtLine()) { stampStep (q.songClock + pos, q.cur, p.innerLine()); uiStep.store (p.innerLine(), std::memory_order_relaxed); uiPattern.store (q.cur, std::memory_order_relaxed); }
        if (p.innerAtLine()) p.stepGrooveLine = songPlays ? t.line : p.innerLine();
        p.runTick (t.speed, t.tempo, t.tempoOverride, t.remain);
    };
    auto own = [&] { SongTick t; t.speed = q.songSpeed; t.tempo = q.songTempo; t.samplesPerTick = q.rate * 2.5 / q.songTempo; return t; };
    auto tickHere = [&] (int offset) { for (int k = i; k < q.n && q.ev[k].offset <= offset; ++k) if (q.ev[k].kind == Impl::Tick) return true; return false; };
    // a pattern from its top, now
    auto start = [&] (int pat, float g, int fromLine = 0)
    {
        if (! q.running) q.gain = g;
        q.running = true; q.cur = pat; q.queued = q.armed = -1; q.now = false; q.gainTo = g; q.nLater = 0; p.startInner (pat, fromLine);
        if (! songPlays || q.lastAt < 0) { q.selfLeft = 0; q.shift = 0; return; }
        if (tickHere (pos)) { q.shift = 0; return; }        // (the song's tick at this sample runs its first line)
        q.shift = std::max<int64_t> (0, q.clock + pos - q.lastAt); innerTick (q.last);
    };
    auto stopPattern = [&] { if (q.running) stampStep (q.songClock + pos, -1, -1); q.running = false; q.cur = q.queued = q.armed = q.note = -1; q.nLater = 0; };
    while (pos < numSamples)
    {
        // everything due at this sample, in the order it was said
        for (; i < q.n && q.ev[i].offset <= pos; ++i)
        {
            const auto e = q.ev[i];
            if (e.kind == Impl::On)
            {
                const int pat = e.a - kDrumFirstNote; if (pat < 0 || pat >= kDrumPatterns) continue;
                const float g = (float) std::clamp (e.b, 1, 127) / 127.0f; q.note = e.a;
                if (! q.running) { if (e.c != 0 && songPlays) { q.armed = pat; q.armedJoins = e.c == 2; q.gainNext = g; } else { ++i; start (pat, g); --i; } }   // (from the keys while the song plays: with its next line)
                else if (q.kit->change == DrumChange::Now && e.c == 0) { ++i; start (pat, g); --i; }
                else { q.queued = pat; q.gainNext = g; q.now = q.kit->change == DrumChange::Now; }
            }
            else if (e.kind == Impl::Off)
            {
                bool again = false; for (int k = i + 1; k < q.n && q.ev[k].offset == e.offset; ++k) again = again || q.ev[k].kind == Impl::On;
                if (! again && e.a == q.note) { stopPattern(); p.haltInner(); }   // (OFF: no more steps; what was struck rings out)
            }
            else if (e.kind == Impl::AllOff) { stopPattern(); p.stop(); }
            else if (e.kind == Impl::Hear) { DrumStep s; s.vel = (uint8_t) std::clamp (e.b, 1, 127); s.pitch = (int8_t) std::clamp (e.c, -24, 24); if (e.a >= 0 && e.a < kDrumLanes) { p.mute[e.a].store (false, std::memory_order_relaxed); if (! q.running) q.gain = q.gainTo = 1.0f; p.strikeTrack (e.a, DrumKit::cellFor (s, e.a)); } }
            else if (e.kind == Impl::Tick)
            {
                q.last = e.t; q.lastAt = q.clock + e.offset;
                if (q.armed >= 0 && e.t.tick == 0) { const int a = q.armed; start (a, q.gainNext, q.armedJoins ? e.t.line % std::max (1, q.kit->pattern[(size_t) a].lines()) : 0); q.shift = 0; }
                if (! q.running) continue;
                if (q.shift == 0) innerTick (e.t);
                else if (q.nLater < Impl::kMaxLater) q.later[q.nLater++] = { q.lastAt + q.shift, e.t };
            }
        }
        while (q.nLater > 0 && q.later[0].at <= q.clock + pos) { innerTick (q.later[0].t); std::copy (q.later + 1, q.later + q.nLater, q.later); --q.nLater; }
        if (q.running && ! songPlays && q.selfLeft <= 0) { auto t = own(); t.remain = q.selfLeft; innerTick (t); q.selfLeft += t.samplesPerTick; }
        // the sound up to whatever comes next
        int to = numSamples; if (i < q.n) to = std::min (to, q.ev[i].offset);
        if (q.nLater > 0) to = std::min<int64_t> (to, q.later[0].at - q.clock);
        if (q.running && ! songPlays) to = std::min (to, pos + std::max (1, (int) std::ceil (q.selfLeft)));
        to = std::max (to, pos + 1); const int len = to - pos;
        p.render (left + pos, right + pos, len); if (! songPlays) q.selfLeft -= len;
        if (q.gain != 1.0f || q.gainTo != 1.0f)
        {
            const float step = 1.0f / (float) (0.005 * q.rate);
            for (int k = pos; k < to; ++k) { q.gain += std::clamp (q.gainTo - q.gain, -step, step); left[k] *= q.gain; right[k] *= q.gain; }
        }
        pos = to;
    }
    q.n = 0; q.clock += numSamples;
    if (! q.running) { uiStep.store (-1, std::memory_order_relaxed); uiPattern.store (-1, std::memory_order_relaxed); }
    uiQueued.store (q.queued >= 0 ? q.queued : q.armed, std::memory_order_relaxed);
    for (int l = 0; l < kDrumLanes; ++l) uiLane[l].store (p.uiLevel[l].load (std::memory_order_relaxed), std::memory_order_relaxed);
}

std::unique_ptr<PluginSynth> createDrumLabSynth (double sampleRate) { auto s = std::make_unique<DrumLabSynth>(); s->prepare (sampleRate, 512); return s; }
} // namespace prv
