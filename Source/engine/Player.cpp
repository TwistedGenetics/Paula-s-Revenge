// Paula's Revenge - replayer and Paula-style output stage
#include "Player.h"
#include "DrumLab.h"
#include "DrumLayers.h"
#include "Commands.h"
#include "FxIdentity.h"
#include "Groove.h"
#include <bit>      // (PB-008 active-tail study: std::countr_zero / countr_one over the busy masks)

namespace prv
{
namespace
{
    constexpr double kMinPeriod = 14.0;
    constexpr double kMaxPeriod = 7000.0;

    const uint8_t kSine[32] = { 0, 24, 49, 74, 97, 120, 141, 161, 180, 197, 212, 224, 235, 244, 250, 253,
                                255, 253, 250, 244, 235, 224, 212, 197, 180, 161, 141, 120, 97, 74, 49, 24 };

    // transparent below 0.8, smoothly limits towards 1.0 above
    inline float softClip (float x)
    {
        // (v0.73: the knee at 0.9, where the limiter holds things - from 0.8 it bent every loud sub's peaks, a
        // buzz that came and went with the wobble)
        const float a = std::abs (x);
        if (a <= 0.9f) return x;
        const float over = (a - 0.9f) / 0.1f;
        return std::copysign (0.9f + 0.1f * over / (1.0f + over), x);
    }

    inline float quant8 (float s) { return std::round (std::clamp (s, -1.0f, 1.0f) * 127.0f) / 127.0f; }
    // OctaMED's 8-channel mix of a pair of tracks: halved into one 8-bit channel, then (here) back up
    inline float grit (float s) { return quant8 (s * 0.5f) * 2.0f; }

    // CHOPPAGE's MIDI (third_party/choppage Model.h): FX pads from G#1, CC 102 a slice, CC 103+ a pad's setting
    namespace choppage { constexpr int kFirstPadNote = 44, kCcPlaySlice = 102, kCcPadSetting = 103; }
    constexpr uint8_t C_G = cmdLetter ('G'), C_H = cmdLetter ('H'), C_K = cmdLetter ('K'), C_L = cmdLetter ('L'),
                      C_M = cmdLetter ('M'), C_N = cmdLetter ('N'), C_O = cmdLetter ('O'), C_P = cmdLetter ('P'),
                      C_Q = cmdLetter ('Q'), C_R = cmdLetter ('R'), C_S = cmdLetter ('S'), C_T = cmdLetter ('T'),
                      C_U = cmdLetter ('U'), C_W = cmdLetter ('W'), C_X = cmdLetter ('X'), C_Z = cmdLetter ('Z'),
                      C_I = cmdLetter ('I'), C_V = cmdLetter ('V'), C_J = cmdLetter ('J'), C_Y = cmdLetter ('Y');

    float cutoffFromParam (uint8_t p) { return (float) (20.0 * std::pow (1000.0, p / 255.0)); }

    // advance one sample; returns false when a release has finished
    bool stepEnv (int& stage, float& level, float relStep, const Envelope& e, double sr)
    {
        switch (stage)
        {
            case 1:
                level += 1.0f / (float) std::max (1.0, (double) std::max (0.0005f, e.attack) * sr);
                if (level >= 1.0f) { level = 1.0f; stage = 2; }
                break;
            case 2:
                level -= (1.0f - e.sustain) / (float) std::max (1.0, (double) std::max (0.0005f, e.decay) * sr);
                if (level <= e.sustain) { level = e.sustain; stage = 3; }
                break;
            case 3: level = e.sustain; break;
            case 4:
                level -= relStep;
                if (level <= 0.0f) { level = 0.0f; stage = 0; return false; }
                break;
            default: break;
        }
        return true;
    }
}

Player::Player()
{
    std::fill (std::begin (outSoloNow), std::end (outSoloNow), 1.0f);   // (item 41: nothing soloed out until it is; item 29: OUT at unity until a song says otherwise)
    std::fill (std::begin (outSoloWas), std::end (outSoloWas), 1.0f);
    for (auto& g : outGl) g.set (1.0f, 1);
    for (float* a : { modVolNow, modVolWas, modOutNow, modOutWas }) std::fill (a, a + kMaxInstruments, 1.0f);   // (MOD-V4: unmoved)
    for (int i = 0; i < kVoices; ++i) { uiTblSource[i].store (-1, std::memory_order_relaxed); uiTblRow[i].store (-1, std::memory_order_relaxed); }   // (NEW-032)
    megaVoice = std::make_unique<MegaFilter[]> ((size_t) kVoices); megaTail = std::make_unique<MegaFilter[]> ((size_t) (kTailPool + kQuickTails));
    megaShape = std::make_unique<MegaFilter[]> ((size_t) kMaxInstruments);
    resetVoices();
    for (auto& j : uiJamPos) j = -1;
    for (auto& t : uiTrackInstr) t = -1;
    for (auto& t : synthTrack) t = 99;
    for (auto& o : instOnOv) o = -1;
    for (auto& d : sampleAlign) d.setMax (MixerEngine::kMaxSlotDelay);
    for (auto& d : instAlign) d.setMax (MixerEngine::kMaxSlotDelay);
    for (auto& d : breakAlign) d.setMax (kLayerLateMost);
}

// ---------------------------------------------------------------------------
// plug-in instruments
bool Player::isSynthVoice (const Voice& v) const
{
    return song != nullptr && v.instr >= 0 && v.instr < kMaxInstruments && song->instruments[(size_t) v.instr].isPlugin();
}

int Player::keysTrackNow() const
{
    if (song == nullptr || directAudition.load (std::memory_order_relaxed)) return -1;
    const int nt = std::clamp (song->numTracks, 1, kMaxTracks);
    const int jt = jamTrack.load (std::memory_order_relaxed);
    return jt >= 0 && jt < nt && ! mute[jt].load (std::memory_order_relaxed) ? jt : -1;   // (a muted track: direct, so the key is heard)
}

void Player::routeKeysOf (int instr)
{
    if (song == nullptr || instr < 0 || instr >= kMaxInstruments) return;
    const int nt = std::clamp (song->numTracks, 1, kMaxTracks);
    if (mode != Mode::Stopped && synthBySong[instr] && synthTrack[instr] < nt) return;   // (the song is playing it: keys sound there too)
    if (song->instruments[(size_t) instr].isDrumLab()) { routeLab (instr, true); return; }
    // no track selected (no editor - the engine on its own, the tests): as before, the instrument's own track (synthOutputTrack)
    if (jamTrack.load (std::memory_order_relaxed) < 0 && ! directAudition.load (std::memory_order_relaxed)) { synthDirect[instr] = false; return; }
    const int kt = keysTrackNow();
    synthDirect[instr] = kt < 0;
    if (kt >= 0) synthTrack[instr] = kt;
    synthBySong[instr] = false;
}

void Player::routeLab (int instr, bool follows)
{
    if (song == nullptr || instr < 0 || instr >= kMaxInstruments) return;
    const int nt = std::clamp (song->numTracks, 1, kMaxTracks); const bool playing = mode != Mode::Stopped;
    if (playing && synthBySong[instr] && synthTrack[instr] < nt) return;   // (the song is playing it: in time with it, on its track)
    const int jt = jamTrack.load (std::memory_order_relaxed); if (jt < 0 && ! directAudition.load (std::memory_order_relaxed) && playing && follows) return;   // (the engine on its own: its own track)
    const int kt = jt < 0 ? std::min (synthTrack[instr], nt - 1) : std::min (jt, nt - 1); const bool shut = kt < 0 || mute[kt].load (std::memory_order_relaxed);
    synthBySong[instr] = false; labHeld[instr] = playing && follows && shut;
    if (playing && follows && ! shut) { synthDirect[instr] = labStraight[instr] = false; synthTrack[instr] = kt; return; }
    const bool wait = mixerEngine.totalLatency() - mixerEngine.returnStemOffset() > (int) (0.005 * sampleRate);
    const bool direct = shut || directAudition.load (std::memory_order_relaxed) || wait;
    synthDirect[instr] = direct; labStraight[instr] = direct && ! (playing && follows); if (kt >= 0) synthTrack[instr] = kt;
    labLevel = wait && ! shut && ! directAudition.load (std::memory_order_relaxed) ? (song->mixer.ch[kt].volumeDb <= -60.0f ? 0.0f : (float) std::pow (10.0, song->mixer.ch[kt].volumeDb / 20.0)) : 1.0f;
}

int Player::synthOutputTrack (int i) const
{
    if (song == nullptr || i < 0 || i >= kMaxInstruments) return 0;
    const int nt = std::clamp (song->numTracks, 1, kMaxTracks);
    const int o = song->instruments[(size_t) i].pluginOutput;
    if (o >= 0) return std::min (o, nt - 1);
    if (synthTrack[i] < nt) return synthTrack[i];   // AUTO: the track that played its latest note
    const int jt = jamTrack.load (std::memory_order_relaxed);
    return jt >= 0 && jt < nt ? jt : 0;              // (no note yet: the track you're on)
}

void Player::permuteTracks (const std::array<int, kMaxTracks>& perm)
{
    auto swapAtomic = [] (auto& a, auto& b) { const auto x = a.load (std::memory_order_relaxed); a.store (b.load (std::memory_order_relaxed), std::memory_order_relaxed); b.store (x, std::memory_order_relaxed); };
    bool done[kMaxTracks] {};
    for (int s = 0; s < kMaxTracks; ++s)
    {
        if (done[s]) continue;
        done[s] = true;
        for (int j = perm[(size_t) s]; j != s; j = perm[(size_t) j])
        {
            using std::swap;
            swap (voices[s], voices[j]); swap (blepCh[s], blepCh[j]);
            swap (trackLanes[s], trackLanes[j]); swap (pendingGlide[s], pendingGlide[j]); swap (throwLines[s], throwLines[j]); swap (verbLines[s], verbLines[j]);
            swap (chopPad[s], chopPad[j]); swap (chopPadLines[s], chopPadLines[j]); swap (chopPadInstr[s], chopPadInstr[j]);
            swap (cvTrig[s], cvTrig[j]); swap (cvRel[s], cvRel[j]); swap (cvKnobA[s], cvKnobA[j]); swap (cvKnobB[s], cvKnobB[j]);
            swap (sampleAlign[s], sampleAlign[j]); swap (sampleDelay[s], sampleDelay[j]);
            swap (chunkTrackPk[s], chunkTrackPk[j]); swap (chunkTrackInPk[s], chunkTrackInPk[j]);
            swapAtomic (uiLevel[s], uiLevel[j]); swapAtomic (uiNotes[s], uiNotes[j]); swapAtomic (uiTrackInstr[s], uiTrackInstr[j]);
            done[j] = true;
        }
    }
    for (auto& t : synthTrack) if (t >= 0 && t < kMaxTracks) t = perm[(size_t) t];
    eachLayer ([&] (LayerVoice& y) { if (y.owner < kMaxTracks) y.owner = perm[(size_t) y.owner]; });   // (PW.20)
    mixerEngine.permuteTracks (perm);
}

bool Player::instrumentIsOn (int i) const
{
    if (song == nullptr || i < 0 || i >= kMaxInstruments) return false;
    return instOnOv[i] >= 0 ? instOnOv[i] == 1 : ! song->instruments[(size_t) i].switchedOff;
}

bool Player::instrumentSends (int i) const
{
    if (! instrumentIsOn (i)) return false;
    const auto& in = song->instruments[(size_t) i];
    return ! ((in.isMidiOut() || in.isCvOut()) && soloedOut (i));   // (item 41: external gear can't be silenced after it - it gets no notes)
}

void Player::setInstrumentOn (int i, int state)
{
    if (i < 0 || i >= kMaxInstruments) return;
    instOnOv[i] = std::clamp (state, -1, 1);
    if (instrumentIsOn (i)) return;
    stopInstrumentNotes (i);   // switched off: its notes stop now
}

void Player::stopInstrumentNotes (int i)
{
    if (i < 0 || i >= kMaxInstruments) return;
    // (samples fade out over 5 ms, so there's no click)
    for (auto& v : voices)
        if (v.active && v.instr == i && v.fadeOut == 0) { v.fadeLen = v.fadeOut = std::max (1, (int) (sampleRate * 0.005)); }
    for (auto& v : voices) if (v.synthNote >= 0 && v.synthInstr == i) synthRelease (v);
    for (auto& j : jamSynth) if (j.note >= 0 && j.instr == i) { if (auto* s = rack.at (i)) s->noteOff (j.midi, chunkPos); j = JamSynth {}; }
    if (auto* s = rack.at (i)) s->allNotesOff (chunkPos);
    releaseLayers (0, kVoices, i, 5.0);   // (PW.20)
}

void Player::releaseForTail()
{
    for (int t = 0; t < kMaxTracks; ++t)
    {
        Voice& v = voices[t];
        synthRelease (v);
        if (! v.active || v.instr < 0 || song == nullptr) continue;
        const auto& in = song->instruments[(size_t) v.instr];
        if (in.isLooped() || v.regionLoop) releaseVoice (v);   // (a looped sound would go on for ever)
    }
}

void Player::resetSwitches()
{
    // a new start: the tracks' Paula channels start from silence (a stop's last steps are dropped)
    for (int t = 0; t < kMaxTracks; ++t) blepCh[t].reset();
    // play / stop start again from the BYPASS and ON buttons
    for (auto& o : instOnOv) o = -1;
    mixerEngine.clearOnOff();
}

void Player::synthRelease (Voice& v)
{
    if (v.synthNote < 0) return;
    if (auto* s = rack.at (v.synthInstr))
    {
        if (v.synthRootOn) s->noteOff (v.synthNote, chunkPos);
        for (int& c : v.synthChord) if (c >= 0) s->noteOff (c, chunkPos);
    }
    v.synthNote = -1;
    v.synthRootOn = true;
    for (int& c : v.synthChord) c = -1;
}

// (Production Workflow item 28) MONO: a new note of a MONO instrument - on a track or from the keys - takes over from every other note of
// it still sounding: a sample voice fades out over the 5 ms the ON switch uses (the new note itself is never touched); a plug-in's or
// built-in synth's other notes get their note-off, so its own release follows. POLY (every instrument until set): nothing changes
void Player::monoTakeOver (int instr, const Voice* keep)
{
    if (song == nullptr || instr < 0 || instr >= kMaxInstruments || ! song->instruments[(size_t) instr].mono) return;
    const int fade = std::max (1, (int) (sampleRate * 0.005));
    for (int i = 0; i < kVoices; ++i)
    {
        Voice& o = voices[i];
        if (&o == keep) continue;
        if (o.active && o.instr == instr && o.fadeOut == 0) { o.fadeLen = o.fadeOut = fade; o.fadeShape = 0; }
        if (o.synthNote >= 0 && o.synthInstr == instr) synthRelease (o);
    }
    if (noteReleaseOn())   // (PW.15: and what is still releasing under other notes)
        for (uint64_t m = tailBusy; m != 0; m &= m - 1)
            if (Voice& t = tails[std::countr_zero (m)]; t.active && t.instr == instr && t.released) { if (t.fadeOut > 0) shortenFade (t, fade); else { t.fadeLen = t.fadeOut = fade; t.fadeShape = 0; } }
    for (auto& j : jamSynth)
        if (j.note >= 0 && j.instr == instr) { if (auto* s = rack.at (instr)) s->noteOff (j.midi, chunkPos); j = JamSynth {}; }
    if (layersSound) releaseLayers (0, kVoices, instr, 5.0, keep);   // (PW.20)
}

namespace
{
    // #xy on a line: the chord slot it plays (-1 = no chord command; 0 = just the note)
    int chordOf (const Cell& c)
    {
        if (c.cmd == kCmdChord) return c.param;
        if (c.cmd2 == kCmdChord) return c.param2;
        return -1;
    }
    // (an old v0.11 song that couldn't be converted: 0xy on a CHORD instrument, two intervals)
    int legacyChordOf (const Cell& c)
    {
        if (c.cmd == 0 && c.param != 0) return c.param;
        if (c.cmd2 == 0 && c.param2 != 0) return c.param2;
        return 0;
    }
}

void Player::synthTrigger (Voice& v, const Cell& cell, int ch)
{
    const auto& in = song->instruments[(size_t) v.instr];
    if (ch >= 0 && ch < kMaxTracks && ! mute[ch].load (std::memory_order_relaxed)) { synthTrack[v.instr] = ch; synthDirect[v.instr] = labStraight[v.instr] = labHeld[v.instr] = false; synthBySong[v.instr] = true; }   // AUTO: out of this track from now on (and its inserts'; a muted track's note doesn't take it)
    if (ch >= 0 && ch < kMaxTracks) cvTrig[ch] = true;
    if (ch >= 0 && ch < kMaxTracks) { mixerEngine.allMods ([&] (auto& e) { e.noteOn (ch, (int) cell.note, (float) v.volume / 64.0f, v.instr); }); logNote ((int) cell.note, (float) v.volume / 64.0f); uiNotes[ch].fetch_add (1, std::memory_order_relaxed); }   // (MODULATION: retrigger, KEY, VELOCITY - item 32: AUTO by its instrument; the UI's note flash)
    if (ch >= 0 && ch < kMaxTracks) mixerEngine.noteHit (ch, v.instr);   // (Test Build 6, D7: a GATE's RETRIG / ONE-SHOT)
    synthRelease (v);   // one note at a time on a track, as with samples
    monoTakeOver (v.instr, &v);   // (item 28: MONO - one note at a time across the tracks and the keys)
    uint8_t p = 0;
    int note = (int) cell.note + in.transpose;
    if (cell.has (C_I, p) && p != 0) note += std::clamp ((int) p - 128, -48, 48);
    v.note = std::clamp (note, 1, (int) kNoteMax);
    v.period = v.outPeriod = v.targetPeriod = periodFor (v.note, v.finetune);
    v.glideTicks = 0; v.gateTicks = -1; v.rollEvery = 0; v.pitchMul = 1.0;
    if (v.vibWave < 4)  v.vibPos = 0;
    if (v.tremWave < 4) v.tremPos = 0;
    // Cxx on the note's own line sets the velocity (C40 = 127)
    int vol = v.volume;
    if (cell.cmd == 0xC) vol = std::min ((int) cell.param, 64);
    else if (cell.cmd2 == 0xC) vol = std::min ((int) cell.param2, 64);
    v.synthVel = std::clamp ((int) std::lround (vol * 127.0 / 64.0), 1, 127);
    v.synthLineVol = cell.cmd == 0xC || cell.cmd2 == 0xC ? 1 : 0;
    v.active = false;   // (no sample to play)
    auto* s = rack.at (v.instr);
    if (s == nullptr || (ch < kMaxTracks && mute[ch].load (std::memory_order_relaxed)) || ! instrumentSends (v.instr)) return;
    if (v.lastBend != 8192) { s->pitchBend (8192, chunkPos); v.lastBend = 8192; }
    v.synthNote = midiNoteFor (v.note);
    v.synthInstr = v.instr;
    // CHORD: #xy plays chord slot xy from the song's own table, held (the played note is its root)
    const Cell& src = chordSource != nullptr ? *chordSource : cell;
    const int slot = song->chordsLegacy ? (in.chord ? legacyChordOf (src) : 0) : std::max (0, chordOf (src));
    v.synthRootOn = true;
    if (slot != 0)
    {
        int k = 0;
        auto add = [&] (int n)
        {
            if (n == v.synthNote) return;    // (the root itself: synthNote)
            if (n < 0 || n > 127 || k >= kMaxChordNotes) return;
            for (int j = 0; j < k; ++j) if (v.synthChord[j] == n) return;
            v.synthChord[k++] = n;
        };
        if (song->chordsLegacy)
        {
            // a v0.11 song: x and y semitones up, with the note
            add (v.synthNote + (slot >> 4)); add (v.synthNote + (slot & 15));
        }
        else
        {
            const ChordDef& d = song->chords[(size_t) slot];
            bool root = d.empty();
            for (int i = 0; i < d.count; ++i)
            {
                if (d.notes[(size_t) i] == 0) root = true;
                add (v.synthNote + d.notes[(size_t) i]);
            }
            v.synthRootOn = root;
        }
        v.chordLine = true;
    }
    s->lineVolume (v.synthLineVol);
    if (v.synthRootOn) s->noteOn (v.synthNote, v.synthVel, chunkPos);
    for (int j = 0; j < kMaxChordNotes; ++j)
        if (v.synthChord[j] >= 0) s->noteOn (v.synthChord[j], v.synthVel, chunkPos);
    ++synthOnSerial[v.instr]; synthShape[v.instr].note = v.note;   // (its filter / envelopes start again)
    synthBend (v);
}

void Player::synthRetrigger (Voice& v, int velocityChange)
{
    if (v.synthNote < 0) return;
    auto* s = rack.at (v.synthInstr);
    if (s == nullptr) return;
    v.synthVel = std::clamp (v.synthVel + velocityChange, 1, 127);
    if (v.synthRootOn) s->noteOff (v.synthNote, chunkPos);
    for (int c : v.synthChord) if (c >= 0) s->noteOff (c, chunkPos);
    s->lineVolume (v.synthLineVol);
    if (v.synthRootOn) s->noteOn (v.synthNote, v.synthVel, chunkPos);
    for (int c : v.synthChord) if (c >= 0) s->noteOn (c, v.synthVel, chunkPos);
    ++synthOnSerial[v.synthInstr];
}

void Player::synthBend (Voice& v)
{
    // slides, vibrato, arpeggio and finetune reach a plug-in as pitch bend
    if (v.synthNote < 0) return;
    auto* s = rack.at (v.synthInstr);
    if (s == nullptr) return;
    const int range = std::max (1, song->instruments[(size_t) v.synthInstr].bendRange);
    // (a TABLE's NOTE: bent, within the synth's BEND range; past it the note itself is moved - synthShift)
    const double semis = 12.0 * std::log2 (periodFor (v.synthNote - v.synthShift - 23, 0) / std::max (kMinPeriod, v.outPeriod)) + 1200.0 * std::log2 (v.pitchMul) / 100.0
                       + (v.tblSemis - v.synthShift) + v.tblGlideSemis + v.tblModSemis;   // (Test Build 6: the table lane, 0 when off)
    const int bend = std::clamp ((int) std::lround (8192.0 + semis / range * 8191.0), 0, 16383);
    if (bend != v.lastBend) { s->pitchBend (bend, chunkPos); v.lastBend = bend; }
}

void Player::synthAllOff()
{
    for (auto& v : voices) synthRelease (v);
    for (auto& j : jamSynth) if (j.note >= 0) { if (auto* s = rack.at (j.instr)) s->noteOff (j.midi, chunkPos); j = JamSynth {}; }
    for (int i = 0; i < kMaxInstruments; ++i) if (auto* s = rack.at (i)) s->allNotesOff (chunkPos);
}

// ---------------------------------------------------------------------------
// automation knobs
void Player::applyLane (int kind, int a, int b, float v)
{
    if (song == nullptr) return;
    if (kind == 0)
    {
        const auto& t = song->mixer.trackAuto[a][b];
        if (! t.valid()) return;
        if (t.target < kTotalSlots && ! fxid::live (song->mixer, t.target, t.fxId)) return;   // (mixer stage 1: its effect gone - not redirected)
        if (t.target < kAutoInstrumentBase) mixerEngine.setAutomation (t.target, t.param, v);
        else if (t.target >= kModMacroBase && t.target < kModMacroBase + kMods) mixerEngine.mods.setMacro (t.target - kModMacroBase, v);   // a MACRO
        else if (isModModTarget (t.target)) mixerEngine.mods.setParamAuto (t.target - kModModBase, t.param, v);   // (D8) a modulator's control
        else if (t.target >= kInstMacroBase && t.target < kInstMacroBase + kMixInstruments * kInstMacros)
            mixerEngine.mods.setInstMacro ((t.target - kInstMacroBase) / kInstMacros, (t.target - kInstMacroBase) % kInstMacros, v);   // an instrument's MACRO
        else if (t.param == kAutoOnOff) setInstrumentOn (t.target - kAutoInstrumentBase, autoValueOn (v) ? 1 : 0);
        else if (t.target < kAutoInstrumentBase + kMaxInstruments) setInstAuto (t.target - kAutoInstrumentBase, t.param, v, chunkPos);
    }
    else
    {
        const auto& t = song->instruments[(size_t) a].knobs[b];
        if (t.param == kAutoOnOff) setInstrumentOn (a, autoValueOn (v) ? 1 : 0);
        else if (t.param >= 0) setInstAuto (a, t.param, v, chunkPos);
    }
}

void Player::setInstAuto (int ins, int param, float v, int at)
{
    if (ins < 0 || ins >= kMaxInstruments) return;
    int k = 0;
    while (k < autoBaseN && ! (autoBase[k].ins == ins && autoBase[k].param == param)) ++k;
    if (k < autoBaseN) autoBase[k].v = v;
    else if (autoBaseN < kModHeldMax) autoBase[autoBaseN++] = { ins, param, v };
    if (instModHeld (ins, param)) return;   // (modulation sets base + offset before the instrument plays)
    if (auto* s = rack.at (ins)) s->setParameterAt (param, v, at);
}

void Player::releaseInstAuto (int ins, int param)
{
    for (int k = 0; k < autoBaseN; ++k)
        if (autoBase[k].ins == ins && autoBase[k].param == param) { autoBase[k] = autoBase[--autoBaseN]; break; }
    if (instModHeld (ins, param)) return;   // (modulation goes on from the parameter's own setting)
    if (auto* s = rack.at (ins)) s->restoreParameter (param);
}

void Player::releaseEnvelope (int target, int param)
{
    if (target >= 0 && target < kTotalSlots) mixerEngine.releaseAutomation (target, param);
    else if (target >= kModStripBase && target < kModStripBase + kMixTracks) mixerEngine.setStripAutomation (target - kModStripBase, param, -1.0f);
    else if (isGroupStripTarget (target)) mixerEngine.setGroupStripAutomation (target - kModGroupStripBase, param, -1.0f);   // (CP16 review s7)
    else if (target >= kModMacroBase && target < kModMacroBase + kMods) mixerEngine.mods.setMacro (target - kModMacroBase, -1.0f);
    else if (isModModTarget (target)) mixerEngine.mods.setParamAuto (target - kModModBase, param, -1.0f);   // (D8)
    else if (target >= kInstMacroBase && target < kInstMacroBase + kMixInstruments * kInstMacros)
        mixerEngine.mods.setInstMacro ((target - kInstMacroBase) / kInstMacros, (target - kInstMacroBase) % kInstMacros, -1.0f);
    else if (target >= kAutoInstrumentBase && target < kAutoInstrumentBase + kMaxInstruments && param >= 0 && param < 512)   // (512 up: a GEAR control, sent by MIDI)
        releaseInstAuto (target - kAutoInstrumentBase, param);   // (a built-in synth's control)
}

bool Player::applyEnvelopes()
{
    const bool playing = song != nullptr && mode != Mode::Stopped && rowBlock >= 0 && rowBlock < (int) song->blocks.size();
    int count = 0;
    EnvTarget now[kMaxEnvTargets];
    if (playing)
    {
        const Block& b = song->blocks[(size_t) rowBlock];
        const double spt = samplesPerTick();
        double pos;
        if (song->automationLegacy)
        {
            // (NEW-062 legacy: as every build before - rowTicks already counts the tick being heard, so a tick early, and held at the
            // line's end through its last tick. A song from before plays its lanes exactly as it did)
            const double frac = spt > 0 ? std::clamp (1.0 - tickRemain / spt, 0.0, 1.0) : 0.0;
            pos = rowLine + std::clamp ((rowTicks + frac) / std::max (1, speed), 0.0, 0.9999);
        }
        else
        {
            // (NEW-062 corrected, Option B) the heard position - playPos()'s, the one the screen shows
            const double into = std::clamp ((double) rowTicks - std::max (0.0, tickRemain) / std::max (1.0, spt), 0.0, (double) std::max (1, speed));
            pos = rowLine + std::clamp (into / std::max (1, speed), 0.0, 0.9999);
        }
        uiEnvBlock.store (rowBlock, std::memory_order_relaxed);
        uiEnvPos.store ((float) pos, std::memory_order_relaxed);
        for (const auto& l : b.lanes)
        {
            if (! l.valid() || l.bypass || l.missing || l.points.empty() || count >= kMaxEnvTargets) continue;   // (Test Build 4, PF-025: a bypassed lane is kept, not played; MOD-V4 C: nor one whose parameter ID is missing)
            if (l.target < kTotalSlots && ! fxid::live (song->mixer, l.target, l.fxId)) continue;   // (mixer stage 1: its effect gone - not redirected)
            const float v = l.valueAt (pos);
            if (l.target < kTotalSlots)
            {
                if (song->mixer.slot (l.target).type == FxType::Plugin) { if (auto* fx = mixerEngine.effectAt (l.target)) fx->setParameter (l.param, v); }
                else mixerEngine.setAutomation (l.target, l.param, v);
            }
            else if (l.target >= kModStripBase && l.target < kModStripBase + kMixTracks) mixerEngine.setStripAutomation (l.target - kModStripBase, l.param, v);
            else if (isGroupStripTarget (l.target)) mixerEngine.setGroupStripAutomation (l.target - kModGroupStripBase, l.param, v);   // (CP16 review s7)
            else if (l.target >= kModMacroBase && l.target < kModMacroBase + kMods) mixerEngine.mods.setMacro (l.target - kModMacroBase, v);
            else if (isModModTarget (l.target)) mixerEngine.mods.setParamAuto (l.target - kModModBase, l.param, v);   // (D8)
            else if (l.target >= kInstMacroBase && l.target < kInstMacroBase + kMixInstruments * kInstMacros)
                mixerEngine.mods.setInstMacro ((l.target - kInstMacroBase) / kInstMacros, (l.target - kInstMacroBase) % kInstMacros, v);
            else if (l.target >= kAutoInstrumentBase && l.target < kAutoInstrumentBase + kMaxInstruments) setInstAuto (l.target - kAutoInstrumentBase, l.param, v, 0);
            now[count++] = { l.target, l.param };
        }
    }
    else { uiEnvBlock.store (-1, std::memory_order_relaxed); uiEnvPos.store (-1.0f, std::memory_order_relaxed); }
    // what had an envelope last time and hasn't now goes back to its own setting
    for (int i = 0; i < envSetCount; ++i)
    {
        bool still = false;
        for (int j = 0; j < count && ! still; ++j) still = now[j].target == envSet[i].target && now[j].param == envSet[i].param;
        if (! still) releaseEnvelope (envSet[i].target, envSet[i].param);
    }
    std::copy (now, now + count, envSet);
    envSetCount = count;
    return count > 0;
}

void Player::setLane (Lane& l, float value, int glide, int kind, int a, int b)
{
    knobSetThisRow = true;
    if (glide > 0 && l.cur >= 0.0f)
    {
        l.target = value; l.ticks = glide; l.step = (value - l.cur) / (float) glide;
        return;
    }
    l.cur = l.target = value; l.ticks = 0;
    applyLane (kind, a, b, value);
}

void Player::advanceAutomation()
{
    auto run = [this] (Lane& l, int kind, int a, int b)
    {
        if (l.ticks <= 0) return;
        l.cur = --l.ticks == 0 ? l.target : l.cur + l.step;
        applyLane (kind, a, b, l.cur);
    };
    for (int t = 0; t < kMaxTracks; ++t) for (int k = 0; k < kTrackKnobs; ++k) run (trackLanes[t][k], 0, t, k);
    for (int i = 0; i < kMaxInstruments; ++i) for (int k = 0; k < kInstrumentKnobs; ++k) run (instLanes[i][k], 1, i, k);
}

void Player::setSampleRate (double sr)
{
    sampleRate = sr > 0 ? sr : 44100.0;
    glideLen = gainGlideLength (sampleRate);
    limRelease = (float) (1.0 - std::exp (-1.0 / (0.15 * sampleRate)));
    cvRunner.prepare (sampleRate);
    limGain = 1.0f;
    limHoldLen = (int) (0.05 * sampleRate); limHold = 0;
    updateFilters();
    mixerEngine.prepare (sampleRate);
    for (auto& u : util) u.prepare (sampleRate);
    for (auto& e : instEq) e.prepare (sampleRate);
    rack.prepare (sampleRate, MixerEngine::kMaxBlock);
    live.prepare (sampleRate);
    lpL.reset(); lpR.reset(); hpL.reset(); hpR.reset(); ledL.reset(); ledR.reset();
    if (blepTable.rate() != sampleRate) blepTable.build (sampleRate);
    for (auto& b : blepCh) b.reset();
    blepClock = 0;
    for (auto& b : akL) b.reset();
    for (auto& b : akR) b.reset();
}

void Player::updateFilters()
{
    lastModel = options.model;
    const double nyq = sampleRate * 0.45;
    // The fixed output filter, from Henryk Richter's "Amiga Paula vs. System Theory":
    //  A500 / A600 / A2000: RC low-pass 4.42 kHz (100 nF, 360 ohm)
    //  A1200: its whole output measured -3 dB around 14-15.5 kHz, falling to about -4.4 dB
    //         (a shelf: the inverse of the paper's compensation filter (1 - 0.125/z) / (1 + 0.125/z) at 44.3 kHz)
    //  A4000: measured, the inverse of (4 - 2/z) / (1 + 0.5/z) at 44.3 kHz: about 4.6 kHz, falling faster near 20 kHz
    //  (the band-limited steps then cut everything above 20 kHz, as the real output does)
    switch (options.model)
    {
        case PaulaOptions::Model::A1200: lpL.set (10976.0, 18139.0, sampleRate); break;
        case PaulaOptions::Model::A4000: lpL.set (4703.0, 42332.0, sampleRate); break;
        default:                         lpL.set (std::min (4420.0, nyq), 0.0, sampleRate); break;
    }
    lpR = lpL;
    hpL.setLowpass (5.2, sampleRate); hpR = hpL;
    // "LED" filter: 12 dB/oct Butterworth at about 3.2 kHz (the paper; OpenMPT uses 3275 Hz)
    ledL.setLowpass (std::min (3200.0, nyq), 0.70710678, sampleRate); ledR = ledL;

    // Akai: a Butterworth low-pass built from 2-pole sections
    //  S950: the voice filter (6th-order Butterworth switched-capacitor, MF6 type) fully open
    //  S1000: the DAC's steep reconstruction filter (8th order) just below 20 kHz
    akStages = 0;
    if (options.isAkai())
    {
        static const double q6[] = { 0.5176, 0.7071, 1.9319 };
        static const double q8[] = { 0.5098, 0.6013, 0.9000, 2.5629 };
        const bool s950 = options.model == PaulaOptions::Model::S950;
        const double fc = std::min (s950 ? kS950Cutoff : kS1000Cutoff, nyq);
        akStages = s950 ? 3 : 4;
        for (int k = 0; k < akStages; ++k) { akL[k].setLowpass (fc, s950 ? q6[k] : q8[k], sampleRate); akR[k] = akL[k]; }
        hpL.setLowpass (s950 ? 12.0 : 4.0, sampleRate); hpR = hpL;   // output coupling
    }
}

// (PW.15, NEW-110) another song: nothing of the last one's sound waits in the instruments' and tracks' own lines, and no instrument number keeps where the last one's was heard
void Player::forgetLines()
{
    if (inner) return;   // (a DRUM LAB's own player is handed its kit again as it plays)
    for (auto& d : sampleAlign) d.forget();
    for (auto& d : instAlign) d.forget();
    for (auto& d : breakAlign) d.forget();
    for (int i = 0; i < kMaxInstruments; ++i) { synthDirect[i] = synthBySong[i] = labStraight[i] = labHeld[i] = false; synthTrack[i] = 0; songOnTrack[i] = 0; ring[i].track = -1; }
    labLevel = 1;
}

void Player::resetVoices()
{
    for (auto& v : voices) v = Voice{};
    for (auto& t : tails) t = Voice{};
    for (auto& b : tailBlep) b.reset();
    for (auto& t : quick) t = Voice{};
    for (auto& b : quickBlep) b.reset();
    tailBusy = 0; quickBusy = 0;
    eachLayer ([this] (LayerVoice& l) { dropLayer (l); });
}

double Player::positionInBeats (int pos, int ln) const
{
    // 4 lines a beat, from the start of the song
    long long lines = ln;
    if (song != nullptr)
        for (int i = 0; i < pos && i < (int) song->sequence.size(); ++i) lines += song->blocks[(size_t) song->safeBlock (song->sequence[(size_t) i])].lines;
    return (double) lines / 4.0;
}

void Player::sendClock (int kind, int offset)
{
    for (int i = 0; i < kMaxInstruments; ++i)
        if (clockOwner[i]) if (auto* s = rack.at (i)) s->clock (kind, ppq, offset);
}

void Player::playSong (int pos, int startLine)
{
    if (song == nullptr || song->sequence.empty()) return;
    if (stopReleaseApplies()) releaseSounding (kMaxTracks); else endTails (false); releaseLayers (0, kMaxTracks, -1, kLayerStopMs);   // (DSP-Lab round 15 STOP study: a restart over sounding voices)
    if (mode != Mode::Stopped) sendClock (2, chunkPos);
    synthAllOff();
    resetSwitches();
    for (auto& g : pendingGlide) g = 0;
    for (int i = 0; i < kMaxTracks; ++i) { voices[i] = Voice{}; phrase[i] = PhraseRun {}; }
    clearJump();
    seqPos = std::clamp (pos, 0, (int) song->sequence.size() - 1);
    block  = song->safeBlock (song->sequence[(size_t) seqPos]);
    line   = std::clamp (startLine, 0, song->blocks[(size_t) block].lines - 1);
    tick = 0; tickRemain = 0;
    speed = std::clamp (song->speed, 1, 31);
    tempo = std::clamp (song->tempo, 32, 255);
    ledOn = song->ledFilterAtStart;
    breakLine = jumpPos = loopJumpLine = -1; rowDelayCount = 0; firstTickOfRow = true;
    rng = 0x9E3779B9u;
    setMode (Mode::Song);
    ++pass; lastRowOrder = -1;   // (a fresh start is a new take)
    std::fill (blockPass.begin(), blockPass.end(), 0); condBlock = condLine = condSeq = -1;
    uiSeqPos = seqPos; uiBlock = block; uiLine = line;
    ppq = positionInBeats (seqPos, line);
    clockStartPending = true;
}

void Player::playBlock (int b, int startLine)
{
    if (song == nullptr || song->blocks.empty()) return;
    clearJump();
    if (stopReleaseApplies()) releaseSounding (kMaxTracks); else endTails (false); releaseLayers (0, kMaxTracks, -1, kLayerStopMs);   // (DSP-Lab round 15 STOP study: a restart over sounding voices)
    if (mode != Mode::Stopped) sendClock (2, chunkPos);
    synthAllOff();
    resetSwitches();
    for (auto& g : pendingGlide) g = 0;
    for (int i = 0; i < kMaxTracks; ++i) { voices[i] = Voice{}; phrase[i] = PhraseRun {}; }
    block = song->safeBlock (b);
    line  = std::clamp (startLine, 0, song->blocks[(size_t) block].lines - 1);
    tick = 0; tickRemain = 0;
    speed = std::clamp (song->speed, 1, 31);
    tempo = std::clamp (song->tempo, 32, 255);
    ledOn = song->ledFilterAtStart;
    breakLine = jumpPos = loopJumpLine = -1; rowDelayCount = 0; firstTickOfRow = true;
    rng = 0x9E3779B9u;
    setMode (Mode::Block);
    ++pass; lastRowOrder = -1;   // (a fresh start is a new take)
    std::fill (blockPass.begin(), blockPass.end(), 0); condBlock = condLine = condSeq = -1;
    uiBlock = block; uiLine = line;
    ppq = line / 4.0;
    clockStartPending = true;
}

bool Player::switchBlock (int b)
{
    if (mode != Mode::Block || song == nullptr || song->blocks.empty()) return false;
    b = song->safeBlock (b);
    if (b == block) return false;
    // carry on from the same line and tick, so the groove doesn't stop
    block = b;
    const int lines = song->blocks[(size_t) block].lines;
    if (line >= lines) line %= lines;
    breakLine = jumpPos = loopJumpLine = -1;
    for (auto& v : voices) v.earlyDone = false;
    uiBlock = block; uiLine = line;
    return true;
}

// (Modulation V4, MOD-V4 A) the instruments' own parameters (a built-in synth's) moved by modulation: last block's offsets - the pool's and the
// banks' added - on the synth's own setting, before it plays this block; one no longer moved goes back to its own setting (restoreParameter,
// as an envelope let go). A synth that can't say its own setting (a hosted plug-in: MOD-V4 C, by parameter ID) swings from the value the
// parameter had when the route was picked (the route's base, as a plug-in effect's does) and goes back to it when no longer moved
// (PW.5 native validation: before this, a route on a plug-in instrument's parameter moved nothing)
void Player::applyInstrumentModulation()
{
    ModHeld* now = modNow;   // (scratch kept in the player: off the audio thread's stack)
    int n = 0;
    for (const auto& is : mixerEngine.mods.instSets)
    {
        if (is.ins < 0 || is.ins >= kMaxInstruments) continue;
        if (song != nullptr && synthstart::isSwitch (song->instruments[(size_t) is.ins].pluginKey, is.param)) continue;   // (PW.21: a switch: not with automation as its base either)
        int k = 0;
        while (k < n && ! (now[k].ins == is.ins && now[k].param == is.param)) ++k;
        if (k < n) { now[k].v += is.v; if (now[k].base < 0.0f) now[k].base = is.base; continue; }
        if (n < kModHeldMax) now[n++] = { is.ins, is.param, is.v, is.base };
    }
    for (int h = 0; h < modHeldN; ++h)
    {
        bool still = false;
        for (int k = 0; k < n && ! still; ++k) still = now[k].ins == modHeld[h].ins && now[k].param == modHeld[h].param;
        if (still) continue;
        if (auto* s = rack.at (modHeld[h].ins))
        {
            // (no longer moved: back to what automation says, if it has the parameter, else to its own setting)
            if (const auto* ab = findAutoBase (modHeld[h].ins, modHeld[h].param)) s->setParameterAt (modHeld[h].param, ab->v, 0);
            else if (s->parameterBase (modHeld[h].param) < 0.0f && modHeld[h].base >= 0.0f) s->setParameterAt (modHeld[h].param, modHeld[h].base, 0);   // (a hosted plug-in: its picked value)
            else s->restoreParameter (modHeld[h].param);
        }
    }
    for (int k = 0; k < n; ++k)
        if (auto* s = rack.at (now[k].ins))
        {
            const auto* ab = findAutoBase (now[k].ins, now[k].param);   // (automation's value is the base while it has the parameter)
            float base = ab != nullptr ? ab->v : s->parameterBase (now[k].param);
            if (base < 0.0f) base = std::min (now[k].base, 1.0f);   // (a hosted plug-in: the route's picked value; -1 when there is none)
            if (base >= 0.0f) s->setParameterAt (now[k].param, std::clamp (base + now[k].v, 0.0f, 1.0f), 0);
        }
    std::copy (now, now + n, modHeld);
    modHeldN = n;
}

bool Player::cueSongPos (int pos, bool now)
{
    if (pos < 0 || song == nullptr || song->sequence.empty() || mode != Mode::Song) { clearJump(); return false; }
    const int p = std::clamp (pos, 0, std::min ((int) song->sequence.size() - 1, 0xFFFF));
    cuedJump.store (packJump (p, now, song->sequence[(size_t) p]), std::memory_order_release);   // (a whole replacement: one word)
    return true;
}

bool Player::cueBlock (int b)
{
    clearJump();   // (block play from here: a song jump waiting is called off)
    if (mode == Mode::Stopped || song == nullptr || song->blocks.empty()) return false;
    b = song->safeBlock (b);
    if (b == block)
    {
        queued = -1;
        if (mode == Mode::Song) { setMode (Mode::Block); uiBlock = block; }   // (it loops from here: same line, same tick)
        return true;
    }
    queueQuant = 1 << 30;   // (only the block's end)
    queued = b;
    return true;
}

void Player::stop()
{
    // (DSP-Lab round 15 STOP study; off: nothing happens) first, while each track's band-limited channel still holds the
    // level it is at: resetSwitches below starts the channels again from silence
    if (stopReleaseApplies()) releaseSounding (kMaxTracks, true);
    if (mode != Mode::Stopped && ! clockStartPending) sendClock (2, chunkPos);
    clockStartPending = false;
    synthAllOff();
    queued = -1;
    clearJump();
    resetSwitches();
    for (auto& ph : phrase) ph = PhraseRun {};
    if (mode != Mode::Stopped) stampPosition (clockTotal, seqPos, block, line, false);   // (item 55, VDC: heard until here)
    if (feed != nullptr && feed->lines > 0 && mode != Mode::Stopped) feedOff();   // (PW.20: the preview stops with the song)
    setMode (Mode::Stopped);
    releaseLayers (0, kMaxTracks, -1, kLayerStopMs);   // (PW.20: let go, not cut)
    // the throws close (the echoes ring on), a feedback ride goes back
    mixerEngine.endThrows();
    for (auto& t : throwLines) t = 0;
    for (auto& t : verbLines) t = 0;
    for (int i = 0; i < kMaxTracks; ++i) { chopPad[i] = -1; chopPadLines[i] = 0; }   // (synthAllOff let the pads go)
    if (feedbackRidden && song != nullptr) { mixerEngine.setFeedbackRide (song->mixer, -1.0f); feedbackRidden = false; }
    for (int i = 0; i < kMaxTracks; ++i) { voices[i].active = false; voices[i].microDelay = voices[i].microNextDelay = -1; }
    if (! stopReleaseApplies())   // (PF-007: a written fade under way stops with the song, as the notes do)
    {
        endTails (true);
    }
}

// what goes on under the notes ends with them: the releases (PW.15), and with `written` a written fade under way
void Player::endTails (bool written, int from, bool offOnly)
{
    const auto goes = [&] (const Voice& t, int ch) { return ch >= from && ! (offOnly && cutOn (t.instr)) && (t.released || (written && t.fadeCmd)); };
    for (uint64_t m = tailBusy; m != 0; m &= m - 1) if (const int k = std::countr_zero (m); goes (tails[k], tailCh[k])) { tails[k].active = false; tailBlep[k].reset(); tailBusy &= ~((uint64_t) 1 << k); }
    for (uint32_t m = quickBusy; m != 0; m &= m - 1) if (const int q = std::countr_zero (m); goes (quick[q], quickCh[q])) { quick[q].active = false; quickBlep[q].reset(); quickBusy &= ~(1u << q); }
}

// (DSP-Lab round 15, PB-008 STOP study) Each sounding track voice carries on in a tail and ends over stopReleaseMs. Only a
// voice that has rendered sound: a delayed note that has not started never starts.
void Player::releaseSounding (int count, bool written)
{
    endTails (written, 0, true);   // (an instrument whose own ANTI-CLICK is OFF: its sounds end here as they do in a song without it)
    // a tail already running (an anti-click release, or a long creative fade) finishes within the release too, from the
    // gain it has: the fade keeps its position x = fadeOut / fadeLen and covers the rest in n samples (no step)
    const int n = std::max (1, (int) std::lround (sampleRate * stopReleaseMs / 1000.0));
    for (uint64_t m = tailBusy; m != 0; m &= m - 1)
    {
        Voice& t = tails[std::countr_zero (m)];
        if (! cutOn (t.instr)) continue;
        if (t.active && t.released && t.fadeOut == 0) { t.fadeLen = t.fadeOut = n; t.fadeShape = 1; }   // (PW.15)
        else if (t.active) shortenFade (t, n);
    }
    for (int i = 0; i < count && i < kVoices; ++i)
        if (voices[i].active && voices[i].sounded && cutOn (voices[i].prevInstr >= 0 ? voices[i].prevInstr : voices[i].instr)) startTail (voices[i], i, stopReleaseMs);
}

// A new song: tails and take-over fades index its instruments, so they would play the next song's data. They go at once
// (with no tails, as in the app, this changes nothing).
void Player::dropTails()
{
    for (uint64_t m = tailBusy; m != 0; m &= m - 1) { const int k = std::countr_zero (m); tails[k].active = false; tailBlep[k].reset(); }
    for (uint32_t m = quickBusy; m != 0; m &= m - 1) { const int q = std::countr_zero (m); quick[q].active = false; quickBlep[q].reset(); }
    tailBusy = 0; quickBusy = 0;
    eachLayer ([this] (LayerVoice& l) { dropLayer (l); });   // (PW.20)
}

// (checkpoint 8, review of round 15) the published counters must never take a lock on the audio thread
static_assert (std::atomic<int>::is_always_lock_free && std::atomic<bool>::is_always_lock_free, "tail counters need lock-free atomics");

void Player::publishTailStats()
{
    // (checkpoint 8) with every study off and no tail or take-over fade running (the app) the counters cannot change: the
    // block costs one relaxed load and nothing is written. A reset still applies (and publishes zeros) whenever it is asked.
    const bool reset = resetStatsPending.load (std::memory_order_relaxed) && resetStatsPending.exchange (false, std::memory_order_relaxed);
    if (reset) { tailsStolen = tailsCut = tailsShortened = endGuardsArmed = stopReleases = 0; quickPeak = tailPeak = 0; }
    else if (tailStudyMs <= 0.0 && endGuardMs <= 0.0 && stopReleaseMs <= 0.0 && tailBusy == 0 && quickBusy == 0) return;
    pubStolen.store (tailsStolen, std::memory_order_relaxed); pubCut.store (tailsCut, std::memory_order_relaxed);
    pubShortened.store (tailsShortened, std::memory_order_relaxed); pubGuards.store (endGuardsArmed, std::memory_order_relaxed);
    pubStops.store (stopReleases, std::memory_order_relaxed); pubQuickPeak.store (quickPeak, std::memory_order_relaxed);
    pubTailPeak.store (tailPeak, std::memory_order_relaxed);
}

// ---------------------------------------------------------------------------
void Player::jamNoteOn (int note, int instrIndex, int velocity127, int start, int end, bool loopRegion)
{
    if (song == nullptr || instrIndex < 0 || instrIndex >= kMaxInstruments) return;
    if (holdKeys && note >= 0 && note < 256)
    {
        if (latched[(size_t) note]) { latched[(size_t) note] = false; releaseJam (note); return; }   // (again: it lets go)
        latched[(size_t) note] = true;
    }
    mixerEngine.allMods ([&] (auto& e) { e.noteOn (-1, note, velocity127 / 127.0f, instrIndex); });   // (MODULATION on ANY TRACK hears what you play; item 32: AUTO on its instrument too)
    const auto& in = song->instruments[(size_t) instrIndex];
    if (! instrumentSends (instrIndex)) return;   // switched off (item 41: or external and soloed out)
    if (in.isPlugin())
    {
        // a plug-in instrument plays the note itself
        auto* s = rack.at (instrIndex);
        if (s == nullptr) return;
        // AUTO: a note played on the keys comes out of the track you're on, as a note there would - or out of the tracks with DIRECT
        // AUDITION (live audition, PW CP3 review s3: as a sample instrument's keys)
        routeKeysOf (instrIndex);
        monoTakeOver (instrIndex, nullptr);   // (item 28: MONO - the key takes over from its other notes)
        for (auto& j : jamSynth)
            if (j.note < 0)
            {
                j.note = note; j.instr = instrIndex; j.midi = midiNoteFor (note + in.transpose);
                s->lineVolume (-1);
                s->noteOn (j.midi, std::clamp (velocity127, 1, 127), chunkPos);
                ++synthOnSerial[instrIndex]; synthShape[instrIndex].note = note + in.transpose;
                markTriggered (instrIndex);   // (items 22 + 54)
                return;
            }
        return;
    }
    if (! in.hasData()) return;

    const int slot = jamNext;
    Voice& v = voices[kMaxTracks + slot];
    jamNext = (jamNext + 1) % kJamVoices;
    if (v.active) v.prevInstr = -1;
    if (! releaseUnder (v, kMaxTracks + slot) && tailsOn() && v.active) startTail (v, kMaxTracks + slot);   // (candidate: key-voice take-over)
    v = Voice{};
    v.instr = instrIndex;
    monoTakeOver (instrIndex, &v);   // (item 28: MONO - the key takes over from its other notes)
    v.keyRoute = keysTrackNow();   // (live audition: fixed for this note - its tail too - whatever track is selected later)
    routeKeysOf (instrIndex);      // (an instrument with its own inserts: they have one output, decided as a synth's)
    v.finetune = in.finetune;
    v.note = std::clamp (note + in.transpose, 1, (int) kNoteMax);
    v.period = v.outPeriod = periodFor (v.note, v.finetune);
    v.volume = v.outVolume = std::clamp (64 * velocity127 / 127, 0, 64);   // the instrument's VOL is applied as a level
    v.jamNote = note;
    const int len = (int) in.data.size();
    if (start < 0 && in.sliceKeys && in.numSlices() > 0)
    {
        // slice to keys: C-3 = slice 1, C#3 = slice 2... each at its own pitch
        int a = 0, b = 0;
        // (v0.73: any note plays one - they wrap round, so C-2 is the last slice but eleven, not silence)
        const int ns = in.numSlices();
        if (! in.sliceRange (((note - 37) % ns + ns) % ns, a, b)) { v.active = false; return; }
        v.note = std::clamp (37 + in.transpose, 1, (int) kNoteMax);
        v.period = v.outPeriod = periodFor (v.note, v.finetune);
        v.regionStart = a; v.regionEnd = b; v.pos = a;
        if (in.sliceThru) v.regionStart = v.regionEnd = -1;   // (PLAY THRU: on to END)
    }
    else if (start >= 0 && start < len)
    {
        v.regionStart = start;
        v.regionEnd = (end > start && end <= len) ? end : len;
        v.regionLoop = loopRegion && v.regionEnd - v.regionStart >= 4;
        v.pos = start;
    }
    else v.pos = in.rangeStart();   // (START / END)
    v.active = true;
    markTriggered (instrIndex);   // (items 22 + 54)
    startShaping (v);
    startLayers (v);
    uiJamInstr[slot] = instrIndex;
    startTable (v, -1, in.table.on && in.table.used() ? instrIndex : -1);   // (v0.99) its TABLE runs from the keys too
}

void Player::jamNoteFrom (int note, int instrIndex, int pos)
{
    jamNoteOn (note, instrIndex, 127, -1, -1, false);
    if (song == nullptr || instrIndex < 0 || instrIndex >= kMaxInstruments) return;
    const auto& in = song->instruments[(size_t) instrIndex];
    const int slot = (jamNext + kJamVoices - 1) % kJamVoices;
    Voice& v = voices[kMaxTracks + slot];
    if (! v.active || v.instr != instrIndex) return;
    v.regionStart = v.regionEnd = -1;
    v.note = std::clamp (note + in.transpose, 1, (int) kNoteMax);
    v.period = v.outPeriod = periodFor (v.note, v.finetune);
    v.pos = std::clamp ((double) pos, 0.0, std::max (0.0, (double) in.data.size() - 1.0));
    eachLayer ([&] (LayerVoice& y) { if (y.owner == kMaxTracks + slot && y.hit == v.layerHit && ! y.v.sounded) dropLayer (y); }); startLayers (v);   // (PW.20: those of where it really starts)
}

void Player::jamNoteOff (int note)
{
    if (holdKeys) return;   // (HOLD KEYS: it stays on until played again)
    releaseJam (note);
}

void Player::releaseJam (int note)
{
    mixerEngine.allMods ([&] (auto& e) { e.noteOff (-1); });   // (Test Build 6: an ENV's / MSEG's gate on ANY TRACK lets go with the key)
    mixerEngine.allMods ([&] (auto& e) { e.keyOff (note); });  // (item 32: and its instrument's AUTO gate)
    for (auto& j : jamSynth)
        if (j.note == note) { if (auto* s = rack.at (j.instr)) s->noteOff (j.midi, chunkPos); j = JamSynth {}; }
    for (int i = kMaxTracks; i < kVoices; ++i)
        if (voices[i].jamNote == note) { releaseVoice (voices[i]); voices[i].jamNote = -1; }
}

void Player::jamAllOff()
{
    latched.fill (false);
    mixerEngine.allMods ([] (auto& e) { e.keysOff(); });   // (Test Build 6: no played key holds a gate)
    for (auto& j : jamSynth) if (j.note >= 0) { if (auto* s = rack.at (j.instr)) s->noteOff (j.midi, chunkPos); j = JamSynth {}; }
    for (int i = kMaxTracks; i < kVoices; ++i) { voices[i].active = false; voices[i].jamNote = -1; }
    endTails (false, kMaxTracks);
    releaseLayers (kMaxTracks, kVoices, -1, kLayerStopMs);
}

// ---------------------------------------------------------------------------
double Player::samplesPerTick() const
{
    const double bpm = tempoOverride > 0 ? tempoOverride : (double) tempo;
    return sampleRate * 2.5 / std::max (1.0, bpm);
}

double Player::lineSamples() const { return samplesPerTick() * speed; }

void Player::doTick()
{
    if (song == nullptr) return;

    // keep positions valid if the song was edited while playing
    if (mode == Mode::Song)
    {
        if (song->sequence.empty()) { stop(); return; }
        if (seqPos >= (int) song->sequence.size()) seqPos = 0;
        block = song->safeBlock (song->sequence[(size_t) seqPos]);
    }
    block = song->safeBlock (block);
    if (line >= song->blocks[(size_t) block].lines) line = 0;

    if (tick == 0 && firstTickOfRow)
    {
        processRow(); rowSeq = seqPos; rowBlock = block; rowLine = line; rowTicks = 0;
        songLine = rowLine; stampPosition (chunkClock + chunkPos, rowSeq, rowBlock, rowLine, true);   // (item 55, VDC: this row's first sample)
        // back to an earlier row (the end of the song or block, loop lines, a jump back): a new pass
        const long order = (long) rowSeq * 4096L + rowLine;
        if (lastRowOrder >= 0 && order < lastRowOrder) ++pass;
        lastRowOrder = order;
    }
    else for (int ch = 0; ch < kMaxTracks; ++ch) tickEffects (ch);
    // (v0.99) TABLES step on every tick: the tracks' notes, and notes played from the keys
    for (int i = 0; i < kVoices; ++i) if (voices[i].tblInstr >= 0) stepTable (voices[i], i < kMaxTracks ? i : -1);
    ++rowTicks;
    advanceAutomation();

    if (mode == Mode::Stopped) return;

    if (++tick >= speed)
    {
        tick = 0;
        advanceLine();
    }
}

Player::PlayPos Player::playPos() const
{
    PlayPos p;
    p.playing = mode != Mode::Stopped;
    p.speed = std::max (1, speed);
    if (! p.playing) { p.seqPos = seqPos; p.block = block; p.line = line; return p; }
    const double spt = std::max (1.0, samplesPerTick());
    const double into = std::clamp ((double) rowTicks - std::max (0.0, tickRemain) / spt, 0.0, (double) p.speed);
    p.seqPos = rowSeq; p.block = rowBlock;
    p.line = rowLine + into / p.speed;
    p.pass = pass;
    return p;
}

void Player::processRow()
{
    breakLine = jumpPos = loopJumpLine = -1;
    const Block& b = song->blocks[(size_t) block];
    // CONDITIONS: a block starts a new pass when it's entered (another block or position before it) or
    // playback goes back into it (a looping block, the song's end); a repeated line (EEx) isn't one
    {
        const int order = (mode == Mode::Song ? seqPos : 0) * 4096 + line;
        if (block != condBlock || seqPos != condSeq || order < condLine)
            if (block >= 0 && block < kMaxBlocks) ++blockPass[(size_t) block];
        condBlock = block; condLine = order; condSeq = seqPos;
    }
    const int passNo = block >= 0 && block < kMaxBlocks ? blockPass[(size_t) block] : 1;
    const bool fillNow = fill.load (std::memory_order_relaxed);
    // which steps play this time (Kxx chance, ?xy conditions) - decided before any of them, so a LAYER follows its track's
    bool plays[kMaxTracks] {};
    const int nt = std::min (song->numTracks, kMaxTracks);
    for (int ch = 0; ch < nt; ++ch)
    {
        const Cell& c = b.at (line, ch);
        uint8_t chance = 0, cond = 0;
        plays[ch] = ! c.muted()                                                           // (item 24) a muted note: nothing of the cell plays
                 && ! (c.has (C_K, chance) && (nextRandom() % 255u) >= chance)          // Kxx: this step doesn't play this time
                 && ! (c.has (kCmdCond, cond) && ! conditionPlays (cond, passNo, fillNow));   // ?xy: not on this pass
    }
    // (PF-007) how long this step lasts, for E30: the last speed, tempo and line delay written on it count from its first tick
    {
        int sp = speed, bpm = tempo, again = 0;
        auto timing = [&] (uint8_t cm, uint8_t pa) { if (cm == 0xF && pa > 0) { if (pa < 0x20) sp = pa; else bpm = pa; } else if (cm == 0xE && (pa >> 4) == 0xE) again = pa & 15; };
        for (int ch = 0; ch < nt; ++ch) if (plays[ch]) { const Cell& c = b.at (line, ch); timing (c.cmd, c.param); timing (c.cmd2, c.param2); }
        rowLen = sampleRate * 2.5 / std::max (1.0, tempoOverride > 0 ? tempoOverride : (double) bpm) * std::max (1, sp) * (1 + again);
    }
    // (v0.95) LAYER: an instrument playing another track's notes on its own track
    int layerOf[kMaxTracks];
    std::fill (std::begin (layerOf), std::end (layerOf), -1);
    for (int i = 0; i < kMaxInstruments; ++i)
    {
        const auto& in = song->instruments[(size_t) i];
        if (in.layered() && in.layerTrack < nt && in.layerFrom < nt && layerOf[in.layerTrack] < 0) layerOf[in.layerTrack] = i;
    }
    const StepTiming* stepRowNow = steps != nullptr ? steps->row (block, line) : nullptr;
    if (steps != nullptr) { for (auto& t : stepHits) for (auto& h : t) h.left = -1; stepBusy = false; }
    for (int ch = 0; ch < kMaxTracks; ++ch)
    {
        if (ch < song->numTracks)
        {
            const Cell* cp = &b.at (line, ch);
            Cell layerCell;
            if (const int li = layerOf[ch]; li >= 0 && cp->note == 0 && cp->instr == 0)
            {
                const int from = song->instruments[(size_t) li].layerFrom;
                const Cell& s = b.at (line, from);
                if (plays[from] && s.note != 0 && (s.note == kNoteOff || s.note <= kNoteMax))
                {
                    // the note (or OFF), with its volume and its timing (a micro-move, a note delay) - this track's own effects stay
                    layerCell = *cp;
                    layerCell.note = s.note;
                    layerCell.instr = s.note == kNoteOff ? 0 : (uint8_t) (li + 1);
                    auto timing = [] (uint8_t cm, uint8_t pa) { return cm == 0xC || cm == C_M || (cm == 0xE && (pa >> 4) == 0xD); };
                    if (layerCell.cmd == 0 && layerCell.param == 0 && timing (s.cmd, s.param)) { layerCell.cmd = s.cmd; layerCell.param = s.param; }
                    else if (layerCell.cmd2 == 0 && layerCell.param2 == 0 && timing (s.cmd, s.param)) { layerCell.cmd2 = s.cmd; layerCell.param2 = s.param; }
                    if (layerCell.cmd2 == 0 && layerCell.param2 == 0 && timing (s.cmd2, s.param2)) { layerCell.cmd2 = s.cmd2; layerCell.param2 = s.param2; }
                    cp = &layerCell;
                }
            }
            const Cell& c = *cp;
            if (const int sk = skipCell[(size_t) ch].load (std::memory_order_relaxed); sk != 0)
            {
                if (sk == block * 1024 + line + 1) { skipCell[(size_t) ch].store (0, std::memory_order_relaxed); continue; }   // (heard already)
                else if ((sk - 1) / 1024 != block || (sk - 1) % 1024 < line) skipCell[(size_t) ch].store (0, std::memory_order_relaxed);   // (gone past it)
            }
            static const Cell silent {};
            dubLine (ch, c.muted() ? silent : c);   // (item 24: a muted note doesn't close a throw "until the next note")
            chopLine (ch);
            if (cp == &b.at (line, ch) && ! plays[ch]) continue;   // (Kxx / ?xy: not this time)
            if (feedHolds (ch))   // (PW.20: the preview is heard here instead; what the cell does to the song as a whole stays)
            {
                const auto whole = [] (uint8_t cm, uint8_t pa) { return cm == 0xB || cm == 0xD || cm == 0xF || (cm == 0xE && ((pa >> 4) == 0x6 || (pa >> 4) == 0xE)); };
                Cell g; if (whole (c.cmd, c.param)) { g.cmd = c.cmd; g.param = c.param; } if (whole (c.cmd2, c.param2)) { g.cmd2 = c.cmd2; g.param2 = c.param2; } processCell (ch, g); continue;
            }
            if (stepRowNow != nullptr) { stepRow (ch, c, stepRowNow[ch]); continue; }   // (item 34)
            processCell (ch, c);
        }
        else voices[ch].active = false;
    }
    scheduleEarlyNotes();
    uiSeqPos = seqPos; uiBlock = block; uiLine = line;
    uiSpeed = speed; uiTempo = tempo; uiLed = ledOn;
}

// (item 34) a step of a DRUM LAB: its note after `late` ticks, and a roll's hits evenly over what is left of the line - each at its own sample, whatever SPD is
void Player::stepRow (int ch, const Cell& c, const StepTiming& t)
{
    const int hits = t.hits, late = t.late;
    // (PW.13) FOLLOW SONG GROOVE: a step is as late as a note on that line of the song; a roll's hits share what is left of the line, as after a DELAY. A step with a DELAY of its own keeps that, as a note with EDx does
    const double off = stepGroove != 0 && late == 0 && c.note > 0 && c.note <= kNoteMax ? grooveOffset ((GrooveKind) stepGroove, stepGrooveAmount, stepGrooveLine, ch) : 0.0; const bool pushed = off > 0.004;
    // (PW.13: a roll that fades - each hit at its own level)
    const auto hit = [&] (int k) { Cell x = c; if (t.level[(size_t) k] > 0 && x.cmd == 0xC) x.param = t.level[(size_t) k]; return x; };
    if (c.note == 0 || (hits <= 1 && late <= 0 && t.first <= 0 && ! pushed)) { processCell (ch, hit (0)); return; }
    // (PW.12) a roll over several steps: this line's share of its hits, at their own places in it
    const double push = pushed ? off * rowLen : 0.0, rest = (rowLen - push) / rowLen;
    const double from = t.gap > 0 ? push + t.first * rowLen * rest : pushed ? push : std::min (rowLen, late * samplesPerTick()), gap = t.gap > 0 ? t.gap * rowLen * rest : (rowLen - from) / std::max (1, hits);
    const bool later = late > 0 || t.first > 0 || pushed;
    if (later) processCell (ch, Cell {}); else processCell (ch, hit (0));
    for (int k = later ? 0 : 1; k < std::min (hits, kDrumMaxHits); ++k)
    {
        const double at = from + k * gap; if (at >= rowLen) break;   // (a delay past its own line never sounds, as EDx)
        // on a tick: the very sample the song's tick comes at, counted as render() counts it. Between two: rounded up, as a tick is
        const double ticks = at / samplesPerTick(); const int whole = (int) std::lround (ticks); long long left = 0;
        if (std::abs (ticks - whole) < 1e-6) { double r = tickRemain; for (int t = 0; t < whole; ++t) { r += samplesPerTick(); while (r > 0.0) { r -= 1.0; ++left; } } }
        else left = std::max (0ll, (long long) std::ceil (at + tickRemain - 1e-6));
        if (pushed && k == 0 && t.first <= 0) left = (long long) (lineSamples() * off);   // (the very sample the tracker's note comes at)
        stepHits[ch][k] = { hit (k), left, at }; stepBusy = true;
    }
}
void Player::startInner (int newBlock, int fromLine)
{
    if (song == nullptr || song->blocks.empty()) return;
    if (mode == Mode::Stopped) { rng = 0x9E3779B9u; std::fill (blockPass.begin(), blockPass.end(), 0); condBlock = condLine = condSeq = -1; ppq = 0.0; }
    block = song->safeBlock (newBlock); line = std::clamp (fromLine, 0, std::max (0, song->blocks[(size_t) block].lines - 1)); tick = 0; firstTickOfRow = true; breakLine = jumpPos = loopJumpLine = -1; rowDelayCount = 0; ledOn = song->ledFilterAtStart;
    for (auto& v : voices) v.earlyDone = false;
    setMode (Mode::Block); ++pass; lastRowOrder = -1;
}

// M81-MFF on the next line: start that note early, inside this line
// a note part-way through the line. (NEW-102) One waiting already - this line's late note, when the next line's comes early - keeps its place: both sound,
// each at its own time. A song on the legacy timing loses it, as every build before did
void Player::queueMicro (Voice& v, const Cell& c, long long delay, double lateBy)
{
    v.microNextDelay = -1;
    if (song->noteTimingLegacy || v.microDelay < 0) { v.microCell = c; v.microDelay = v.microAt = delay; v.lateBy = lateBy; return; }
    if (delay >= v.microDelay) { v.microNext = c; v.microNextDelay = delay; v.microNextLate = lateBy; return; }
    v.microNext = v.microCell; v.microNextDelay = v.microDelay; v.microNextLate = v.lateBy;
    v.microCell = c; v.microDelay = v.microAt = delay; v.lateBy = lateBy;
}

void Player::scheduleEarlyNotes()
{
    const Block& b = song->blocks[(size_t) block];
    const int next = (inLineLoop() && line == lpTo) ? lpFrom : line + 1;
    if (next >= b.lines) return;   // not across block boundaries
    for (int ch = 0; ch < std::min (song->numTracks, kMaxTracks); ++ch)
    {
        if (feedHolds (ch)) continue;
        const Cell& c = b.at (next, ch);
        uint8_t m = 0;
        if (! c.has (C_M, m) || m <= 0x80) continue;
        if (c.note == 0 || c.note > kNoteMax) continue;
        Voice& v = voices[ch];
        const double early = std::min (1.0, (m - 0x80) / 128.0);
        queueMicro (v, c, (long long) std::max (0.0, lineSamples() * (1.0 - early)), -lineSamples() * early);
        v.earlyDone = true;
    }
}

void Player::setInstrument (Voice& v, int instrNumber)
{
    if (instrNumber <= 0 || instrNumber > kMaxInstruments) return;
    const auto& in = song->instruments[(size_t) instrNumber - 1];
    if (v.active) v.prevInstr = v.instr;   // (PB-008 study: what a release tail would carry on playing)
    v.instr = instrNumber - 1;
    v.volume = 64;   // note volume (Cxx etc.); the instrument's VOL scales it at the output
    v.finetune = in.finetune;
}

void Player::triggerNote (Voice& v, const Cell& cell, int ch, bool ownTable, int forceSource)
{
    // (v0.99) TABLE: whose table this note plays with - then the note - then the table, from its first row
    const auto* forced = forceSource >= 0 ? song->tableAt (forceSource) : nullptr;
    const int tbl = v.instr < 0 ? -1
                  : forced != nullptr ? (forced->used() ? forceSource : -1)                         // (the TABLE BANK's audition)
                  : ownTable ? (song->instruments[(size_t) v.instr].table.used() ? v.instr : -1)   // (the TABLE page: on or not)
                  : tableSource (v, cell);
    triggerNoteInner (v, cell, ch);
    if (v.instr >= 0 && (v.active || v.synthNote >= 0)) markTriggered (v.instr);   // (items 22 + 54: a note of it started)
    if (v.instr >= 0 && (v.active || v.synthNote >= 0) && ! (ch >= 0 && ch < kMaxTracks && phrase[ch].instr >= 0 && ! phraseTriggering))
        startTable (v, ch, tbl);
    else { v.tblInstr = -1; v.tblSemis = 0; v.tblVol = 64; v.tblPitch = 1.0; v.synthShift = 0; tableLaneClear (v); }
}

// (NEW-065) nothing of what this track's voice plays now gets out. Its instrument's own inserts put it into the strip of the track that instrument plays through: that one's ways out count
bool Player::shutInMixer (int t) const
{
    if (song == nullptr || t < 0 || t >= kMixTracks) return false;
    int at = t; if (const int vi = voices[t].instr; vi >= 0 && vi < kMaxInstruments && instChain[vi]) { if (synthDirect[vi]) return false; at = synthOutputTrack (vi); }
    return at >= 0 && at < kMixTracks && ! mixerEngine.trackHeard (song->mixer, at, gritRoutes);
}

void Player::toQuick (int slot, double ms)
{
    ++tailsStolen;
    int q = quickBusy == kQuickFull ? -1 : std::countr_one (quickBusy);
    if (q < 0)
    {
        q = 0;
        for (int k = 1; k < kQuickTails; ++k) if (quickLeft[k] < quickLeft[q]) q = k;
        ++tailsCut;
    }
    quick[q] = tails[slot]; quickCh[q] = tailCh[slot];
    quickLen[q] = quickLeft[q] = std::max (1, (int) std::lround (sampleRate * ms / 1000.0));
    quickBlep[q].reset(); std::swap (quickBlep[q], tailBlep[slot]); megaTail[(size_t) (kTailPool + q)].swap (megaTail[(size_t) slot]);
    quickBusy |= 1u << q;
    quickPeak = std::max (quickPeak, std::popcount (quickBusy));
    tails[slot].active = false;
}

// (PW.15) a voice for a release of track ch's: one of its own two, then one no other track needs now, up to kReleasesPerTrack; then its own quietest gives way, over 5 ms
int Player::releaseSlot (int ch)
{
    int mine = 0, quietest = -1; float least = 0.0f;
    for (uint64_t m = tailBusy; m != 0; m &= m - 1)
        if (const int k = std::countr_zero (m); tailCh[k] == ch)
        {
            ++mine; const float l = tails[k].active ? tails[k].shaped * (tails[k].fadeOut > 0 ? fadeGain (tails[k]) : 1.0f) : 0.0f;
            if (quietest < 0 || l < least) { quietest = k; least = l; }
        }
    for (int j = 0; j < kTailsPerVoice; ++j) if (const int k = ch * kTailsPerVoice + j; ((tailBusy >> k) & 1u) == 0) return k;
    if (mine < kReleasesPerTrack) for (int k = kTailPool - 1; k >= 0; --k) if (((tailBusy >> k) & 1u) == 0) return k;
    const int k = quietest >= 0 ? quietest : ch * kTailsPerVoice;
    if (tails[k].active) { toQuick (k, 5.0); ++releasesTakenOver; }
    return k;
}

// (PW.15, NOTE RELEASE) v's sound goes into its own release, under the note about to take its place. False: there is none to let go (the note cuts it, as ever)
bool Player::releaseUnder (Voice& v, int ch)
{
    if (! noteReleaseOn() || ! v.active || ! v.sounded || ch < 0 || ch >= kVoices || faded (v)) return false;
    const int old = v.prevInstr >= 0 ? v.prevInstr : v.instr;
    if (old < 0) return false;
    const auto& in = song->instruments[(size_t) old];
    const bool over = in.mono && old == v.instr;   // (MONO: its own next note. Another instrument's lets it release)
    if (in.isPlugin() || ! in.hasData() || ! (in.volEnv.on || over || v.fadeOut > 0)) return false;
    const int slot = releaseSlot (ch);
    Voice& t = tails[slot];
    t = v; t.instr = old; t.prevInstr = -1; t.released = true;
    tailCh[slot] = (int8_t) ch; tailBusy |= (uint64_t) 1 << slot; tailPeak = std::max (tailPeak, std::popcount (tailBusy));
    t.jamNote = -1; t.microDelay = t.microNextDelay = -1; t.delayTick = -1; t.tblInstr = -1; t.synthNote = -1;
    t.cmd = t.cmd2 = 0; t.param = t.param2 = 0;
    if (in.volEnv.on && t.ampEnv.stage != 4) startRelease (t);   // (after an OFF: the release under way goes on)
    if (const int n = std::max (1, (int) (sampleRate * 0.005)); over) { if (t.fadeOut > 0) shortenFade (t, n); else { t.fadeLen = t.fadeOut = n; t.fadeShape = 0; } }
    tailBlep[slot].reset();
    if (options.usesBlep()) std::swap (tailBlep[slot], blepCh[ch]);   // (its band-limited steps go with it; the new note starts on a fresh channel)
    megaTail[(size_t) slot].swap (megaVoice[(size_t) ch]);
    v.active = false; v.prevInstr = -1;
    return true;
}

void Player::startRelease (Voice& v)
{
    const auto& in = song->instruments[(size_t) v.instr];
    auto rel = [sr = sampleRate] (Voice::EnvState& e, float seconds)
    {
        if (e.stage == 0) return;
        e.stage = 4;
        e.relStep = e.level / (float) std::max (1.0, (double) std::max (0.001f, seconds) * sr);
    };
    const auto* sm = shapeNow (v.instr, chunkPos);   // (PW.6 corrections, R01: RELEASE as it is when the note is let go)
    rel (v.ampEnv, sm != nullptr ? sm->vol.release : in.volEnv.release);
    rel (v.fltEnv, sm != nullptr ? sm->flt.release : in.filterEnv.release);
}

// (PB-008 study) The sound of v - about to be replaced by a new note, or cut - carries on in a tail voice and fades out.
void Player::startTail (Voice& v, int ch, double ms, bool written)
{
    const int old = v.prevInstr >= 0 ? v.prevInstr : v.instr;
    v.prevInstr = -1;
    const bool stopping = ms >= 0.0;        // (DSP-Lab round 15 STOP study: the release length is given)
    const double relMs = stopping ? ms : tailsOn() ? cutMs (old) : 0.0;
    if (relMs <= 0.0 || ! v.active || (v.fadeOut > 0 && ! stopping) || song == nullptr || old < 0 || ch < 0 || ch >= kVoices) return;
    if ((tailStudySkipUnsounded || stopping) && ! v.sounded) return;   // (checkpoint 6 option: never heard, nothing to release)
    const auto& in = song->instruments[(size_t) old];
    if (in.isPlugin() || ! in.hasData()) return;
    const int slot = ch * kTailsPerVoice + tailNext[ch];
    tailNext[ch] = (tailNext[ch] + 1) % kTailsPerVoice;
    Voice& t = tails[slot];
    if (t.active) toQuick (slot, t.released ? 5.0 : 1.0);   // (candidate) the tail being taken over fades out over 1 ms in a quick slot instead of being cut dead
    tailCh[slot] = (int8_t) ch;
    tailBusy |= (uint64_t) 1 << slot;
    tailPeak = std::max (tailPeak, std::popcount (tailBusy));
    const bool fading = v.fadeOut > 0;      // (STOP study: a voice already fading keeps its own fade)
    t = v;
    t.instr = old;
    const int relLen = std::max (1, (int) std::lround (sampleRate * relMs / 1000.0));
    if (! fading)
    {
        t.fadeLen = t.fadeOut = relLen;
        if (tailStudyOnset && cutOn (old))
            if (const int n = onsetLimitedFade (t, t.fadeLen); n < t.fadeLen) { t.fadeLen = t.fadeOut = n; ++tailsShortened; }
        t.fadeShape = stopping ? 1 : (tailStudyCos ? 1 : 0);
    }
    else if (stopping)
        shortenFade (t, relLen);   // (checkpoint 8, DSP-Lab round 15 point 1) ... but ends within the release if it is longer
    if (written) t.fadeCmd = true;   // (PF-007)
    else if (stopping) ++stopReleases;
    t.jamNote = -1; t.microDelay = t.microNextDelay = -1; t.delayTick = -1; t.tblInstr = -1; t.synthNote = -1;
    t.cmd = t.cmd2 = 0; t.param = t.param2 = 0;
    if (options.usesBlep() && ch < kVoices)
    {
        // the tail takes the track's band-limited-step channel with it - so the old sound carries on from the level it
        // was at, with no step of its own - and the track's voice starts the new note on a fresh channel, from silence
        tailBlep[slot].reset();
        std::swap (tailBlep[slot], blepCh[ch]);
    }
}

// (NEW-117, ANTI-CLICK) E9x and the R roll start the sample again inside a line, without a new note: what they cut fades out under the repeat, over the song's own length, as under a new note.
// Only with ANTI-CLICK on, in CLEAN; the repeat itself, its place, level and envelopes are as they were. Never twice at one place: what has not sounded since the last repeat leaves nothing
void Player::repeatTail (Voice& v)
{
    if (! tailsOn() || ! cutOn (v.instr) || ! v.active || ! v.sounded || &v < voices || &v >= voices + kVoices) return;
    v.prevInstr = -1;                                   // (what sounds is the instrument it has now; the one from before the line is long gone)
    const bool fading = v.fadeOut > 0;                  // (an E3x / EFx under way: what is cut keeps its own fade and ends within the same length)
    startTail (v, (int) (&v - voices), fading ? cutMs (v.instr) : -1.0, fading);
    v.sounded = false;
    v.svf = {}; megaVoice[(size_t) (&v - voices)].reset();   // (the filter's memory goes with the old sound: it would sound twice. A new note starts so as well)
}

// (PF-007, docs/engineering/PF_007_FADE_COMMAND_SPEC.md) The lengths of EF1-EFF; the shorter wins where both columns hold a fade
double Player::fadeSamples (const Cell& c, double lateBy) const
{
    double n = -1.0;
    auto one = [&] (uint8_t cm, uint8_t pa)
    {
        if (! isFadeCommand (cm, pa)) return;
        const int y = pa & 15;
        double s = -1.0;
        if ((pa >> 4) == 0xF) { if (y > 0) s = sampleRate * kFadeMs[y] / 1000.0; }     // (EF0: nothing)
        else s = y > 0 ? samplesPerTick() * y : rowLen - lateBy;                        // (E30: to the end of the step)
        if (s >= 1.0 && (n < 0.0 || s < n)) n = s;
    };
    one (c.cmd, c.param); one (c.cmd2, c.param2);
    return n;
}

void Player::fadeSounding (Voice& v, int ch, double samples, int newInstr)
{
    if (samples >= 1.0 && ch >= 0) releaseLayers (ch, ch + 1, -1, samples * 1000.0 / sampleRate);   // (PW.20: a written fade takes the layers with it, rung on or not)
    if (samples < 1.0 || ! v.active || v.instr < 0) return;
    if (newInstr > 0 && newInstr - 1 != v.instr)
    {
        // (the step names another instrument, without a note: the sound ends as the one it is)
        v.prevInstr = -1;
        startTail (v, ch, samples * 1000.0 / sampleRate, true);
        v.active = false;
        return;
    }
    const int n = std::max (1, (int) std::lround (samples));
    if (v.fadeOut > 0) shortenFade (v, n);                       // (one under way: the shorter)
    else { v.fadeLen = v.fadeOut = n; v.fadeShape = 1; }
    v.fadeCmd = true; v.tblReleased = true;                      // (its table goes on, and doesn't start it again)
}

void Player::triggerNoteInner (Voice& v, const Cell& cell, int ch)
{
    if (v.instr < 0) { v.active = false; return; }
    bool letGo = false;   // (it is in a tail already)
    // (PF-007) a fade on the note's step: what was sounding fades in a tail, under this note, which starts as it would without it
    if (! phraseTriggering && ch >= 0 && ch < kMaxTracks && v.active)
        if (const double fd = fadeSamples (chordSource != nullptr ? *chordSource : cell, v.lateBy); fd >= 1.0)
        {
            startTail (v, ch, fd * 1000.0 / sampleRate, true); letGo = true; releaseLayers (ch, ch + 1, -1, fd * 1000.0 / sampleRate);   // (not twice: with ANTI-CLICK on it went into a second tail as well)
            const auto& nin = song->instruments[(size_t) v.instr];
            if (nin.hasPhrase() || ! nin.hasData() || ! instrumentIsOn (v.instr)) v.active = false;   // (nothing takes its place here: it is in the tail only)
        }
    if (! phraseTriggering && ch >= 0 && ch < kMaxTracks)
    {
        phrase[ch].instr = -1;   // (a new note ends the phrase that was playing)
        const auto& pin = song->instruments[(size_t) v.instr];
        uint8_t pick = 0;
        const int pi = pin.hasPhrase() && instrumentIsOn (v.instr) ? pin.phraseFor (cell.note, cell.has (kCmdPhrase, pick) ? (int) pick : -1) : -1;
        if (pi >= 0 && pin.phrases[(size_t) pi].block >= 0 && pin.phrases[(size_t) pi].block < (int) song->blocks.size())
        {
            // this note plays one of the instrument's phrases, starting now
            phrase[ch] = { v.instr, (int) cell.note, 0, 1.0, pi };
            stepPhrase (ch);
            return;
        }
    }
    if (! letGo) letGo = releaseUnder (v, ch >= 0 ? ch : (int) (&v - voices));   // (PW.15: NOTE RELEASE; nothing without the song's setting)
    if (isSynthVoice (v)) { synthTrigger (v, cell, ch); return; }
    if (v.synthNote >= 0 && song->instruments[(size_t) v.synthInstr].isDrumLab()) synthRelease (v);   // (item 34: another instrument's note on its channel ends a drum pattern. Other synths ring on, as they always have)
    const auto& in = song->instruments[(size_t) v.instr];
    if (! in.hasData()) { v.active = false; return; }
    if (! instrumentIsOn (v.instr))
    {
        // switched off: no new note (what's sounding fades out)
        if (v.active && v.fadeOut == 0) v.fadeLen = v.fadeOut = std::max (1, (int) (sampleRate * 0.005));
        if (ch >= 0) releaseLayers (ch, ch + 1, -1, 5.0);
        return;
    }
    if (! letGo) startTail (v, ch >= 0 ? ch : (int) (&v - voices));   // (PB-008 study only: does nothing in the product)
    v.fadeOut = 0; v.fadeShape = 0; v.fadeCmd = false;
    monoTakeOver (v.instr, &v);   // (item 28: MONO - the instrument's notes on other tracks and the keys end)
    if (ch < kMaxTracks && ! mute[ch].load (std::memory_order_relaxed)) { synthTrack[v.instr] = ch; synthDirect[v.instr] = labStraight[v.instr] = labHeld[v.instr] = false; synthBySong[v.instr] = true; songOn[v.instr] = chunkClock; songOnTrack[v.instr] = (int8_t) (ch + 1); }   // (its inserts' output goes to this track; not a muted one)
    if (ch >= 0 && ch < kMaxTracks) cvTrig[ch] = true;   // (CV SOURCES: an ENV starts)
    if (ch >= 0 && ch < kMaxTracks) { mixerEngine.allMods ([&] (auto& e) { e.noteOn (ch, (int) cell.note, (float) v.volume / 64.0f, v.instr); }); logNote ((int) cell.note, (float) v.volume / 64.0f); uiNotes[ch].fetch_add (1, std::memory_order_relaxed); }   // (MODULATION - item 32: AUTO by its instrument; the UI's note flash)
    if (ch >= 0 && ch < kMaxTracks) mixerEngine.noteHit (ch, v.instr);   // (Test Build 6, D7: a GATE's RETRIG / ONE-SHOT)
    const double len = (double) in.data.size();

    int note = (int) cell.note + in.transpose;
    uint8_t p = 0;
    // reset per-note state
    v.regionStart = v.regionEnd = -1; v.regionLoop = false;
    v.reverse = false; v.pingBack = false; v.pitchMul = 1.0;

    // slice to keys: the note picks the slice (C-3 = slice 1) and plays it at its own pitch
    int keySlice = -1;
    if (in.sliceKeys && in.numSlices() > 0)
    {
        const int ns = in.numSlices();
        keySlice = (((int) cell.note - 37) % ns + ns) % ns;   // (v0.73: wraps round - any note plays a slice)
        int a = 0, b = 0;
        if (! in.sliceRange (keySlice, a, b)) { v.active = false; return; }
        note = 37 + in.transpose;
    }
    // Ixx: transpose just this note (I80 = none, I8C = +12, I74 = -12)
    if (cell.has (C_I, p) && p != 0) note += std::clamp ((int) p - 128, -48, 48);
    v.glideTicks = 0; v.gateTicks = -1; v.rollEvery = 0;
    v.fltType = -1; v.fltRes = -1.0f; v.drive = 0.0f; v.crushBits = 0;

    if (cell.has (C_X, p))
    {
        const int what = p >> 4, amt = p & 15;
        const int r = amt ? (int) (nextRandom() % (uint32_t) (amt * 2 + 1)) - amt : 0;
        if (what == 0) note += r;
    }
    v.note = std::clamp (note, 1, (int) kNoteMax);
    v.period = v.outPeriod = v.targetPeriod = periodFor (v.note, v.finetune);
    // START / END: what plays (offsets count from START)
    double lo = in.rangeStart(), hi = in.rangeEnd();
    if (laneMoves != nullptr && v.instr >= 0 && v.instr < kLaneMoves) { const auto* lm = laneMove (v.instr); laneLoop[v.instr][0] = lm != nullptr ? lm->loopStart : 0.0f; laneLoop[v.instr][1] = lm != nullptr ? lm->loopLen : 0.0f; }
    if (const auto* lm = laneMove (v.instr); lm != nullptr && (lm->start != 0.0f || lm->end != 0.0f))   // (item 34: START / END moved - as they are when the drum is struck)
    {
        hi = std::clamp (hi + std::floor (lm->end * len), 1.0, len); lo = std::clamp (lo + std::floor (lm->start * len), 0.0, hi - 1.0);
        v.regionStart = lo; v.regionEnd = hi;
    }
    v.pos = lo;

    if (cell.cmd == 0x9 || cell.cmd2 == 0x9)
    {
        const uint8_t off = cell.cmd == 0x9 ? cell.param : cell.param2;
        if (off) v.offsetMem = off;
        v.pos = lo + v.offsetMem * 256.0;
        if (v.pos >= hi)
        {
            if (in.isLooped() && in.loopStart < hi) v.pos = in.loopStart;
            else { v.active = false; return; }
        }
    }
    if (cell.has (C_P, p)) v.pos = lo + std::floor (p / 256.0 * (hi - lo));
    if (keySlice >= 0)
    {
        int a = 0, b = 0;
        in.sliceRange (keySlice, a, b);
        v.regionStart = a; v.regionEnd = b; v.pos = a;
    }
    else if (cell.has (C_S, p))
    {
        int a = 0, b = 0;
        if (in.numSlices() > 0)
        {
            // the instrument's own slice points (S00 = slice 1)
            if (! in.sliceRange (p % in.numSlices(), a, b)) { a = 0; b = (int) len; }
            v.regionStart = a; v.regionEnd = b;
        }
        else
        {
            // (SXX PARTS: 16, 32, 48 or 64 equal parts of START..END)
            const int parts = in.sxxPartCount(), sl = p % parts;
            v.regionStart = in.sxxPoint (sl);
            v.regionEnd = std::max (v.regionStart + 1.0, (double) in.sxxPoint (sl + 1));
        }
        v.pos = v.regionStart;
    }
    // (v0.98) PLAY THRU: a slice / Sxx part starts at its point and plays on to END (and the loop), not stopping at its end
    if ((keySlice >= 0 || cell.has (C_S, p)) && in.sliceThru && v.regionStart >= 0) { v.pos = v.regionStart; v.regionStart = v.regionEnd = -1; }
    if (cell.has (C_X, p) && (p >> 4) == 3 && (p & 15))
        v.pos = lo + std::floor ((nextRandom() % 1000u) / 1000.0 * (p & 15) / 16.0 * (hi - lo));
    if (cell.has (C_U, p) && (p & 1))
    {
        // play backwards from the end of the slice/sample (an offset counts from the end)
        v.reverse = true;
        const double rhi = v.regionEnd > 0 ? v.regionEnd : hi;
        const double rlo = v.regionStart > 0 ? v.regionStart : lo;
        v.pos = std::clamp (rhi - 1.0 - (v.pos - rlo), rlo, rhi - 1.0);
    }
    if (v.vibWave < 4)  v.vibPos = 0;
    if (v.tremWave < 4) v.tremPos = 0;
    v.active = true;
    startShaping (v);
    startLayers (v);
}

// ---------------------------------------------------------------------------
// (PW.20) LIVE DRUM LAYERS
int Player::lateFor (const BreakLayers* l) const { return l == nullptr ? 0 : std::min (kLayerLateMost, (int) std::lround (l->earliest() * sampleRate / 1000.0)); }
void Player::prepareLayers()
{
    layersWait = false; layersSound = layersSounding() > 0;
    for (int i = 0; i < kMaxInstruments; ++i)
    {
        const auto* l = song != nullptr && i < (int) song->instruments.size() ? song->instruments[(size_t) i].layers.get() : nullptr;
        const int late = lateFor (l);
        if (layerLate[i] > 0 && late == 0) breakAlign[i].forget();
        if (l != nullptr) { breakGl[i].set (l->breakGain() * l->trimGain(), glideLen); } else if (breakSet[i]) breakGl[i].snap(); breakSet[i] = l != nullptr; layerLate[i] = late; layersWait = layersWait || late > 0;
    }
}

double Player::layerRelease (const LayerVoice& y) const
{
    const auto* l = song->instruments[(size_t) y.ins].layers.get(); const double own = l != nullptr ? l->slot[(size_t) y.slot].release : 0.0;
    return std::max (own, tailsOn() && cutOn (y.ins) ? cutMs (y.ins) : 0.0);   // (never shorter than its instrument's ANTI-CLICK)
}

void Player::letGo (LayerVoice& y, double ms)
{
    if (! y.v.sounded) { dropLayer (y); return; }
    const double own = layerRelease (y), use = ms < 0.0 ? own : ms; if (use <= 0.0) { dropLayer (y); return; }
    const float step = y.v.ampEnv.level / (float) std::max (1.0, use * sampleRate / 1000.0);
    if (y.letting) { y.v.ampEnv.relStep = std::max (y.v.ampEnv.relStep, step); return; }   // (two reasons: the sooner)
    y.letting = true; y.v.ampEnv.stage = 4; y.v.ampEnv.relStep = step; y.letIn = -1;
}

void Player::dropLayer (LayerVoice& y, bool eased)
{
    if (eased && y.ins >= 0) ease (y.outL, y.outR, y.owner, y.ins);
    const auto k = (size_t) (&y - layerVoices); layerBusy[k / 64] &= ~((uint64_t) 1 << (k % 64)); y.v.active = false; y.ins = -1; layerBlep[k].reset();
}

// those started by voices from .. to - 1 (ins: of that instrument; -1 any), but not keep's
void Player::releaseLayers (int from, int to, int ins, double ms, const Voice* keep)
{
    eachLayer ([&] (LayerVoice& y) { if (y.owner >= from && y.owner < to && (ins < 0 || y.ins == ins) && ! (keep != nullptr && &voices[y.owner] == keep)) letGo (y, ms); });
}

Player::Feed::Feed() = default;
Player::Feed::~Feed() = default;

void Player::ease (float l, float r, int ch, int ins, double ms)
{
    if ((std::abs (l) < 1.0e-5f && std::abs (r) < 1.0e-5f) || easeN >= kEases) return;
    const int n = std::max (1, (int) (sampleRate * ms / 1000.0)); eases[easeN++] = { l, r, n, n, ch, ins };
}

// (PW.21, the review's finding A) an instrument's effects have one way out. While the song itself plays it on another track, that track keeps it, and the preview is heard there too; the page says so
int Player::feedShares() const
{
    if (feed == nullptr || mode == Mode::Stopped || song == nullptr || ! instChain[feed->instr]) return -1;
    for (int c = 0; c < std::min (song->numTracks, kMaxTracks); ++c) if (c != feed->track && voices[c].active && voices[c].instr == feed->instr && ! mute[c].load (std::memory_order_relaxed)) return c;
    const int c = songOnTrack[feed->instr] - 1;   // (between its notes as well, for four seconds: what rings in the effects is that track's)
    return c >= 0 && c != feed->track && c < song->numTracks && ! mute[c].load (std::memory_order_relaxed) && chunkClock - songOn[feed->instr] < (int64_t) (4.0 * sampleRate) ? c : -1;
}

void Player::feedOff()
{
    uiFeedShared.store (-1, std::memory_order_relaxed);
    if (feed == nullptr) { uiFeedPos.store (-1, std::memory_order_relaxed); return; }
    ease (feedL, feedR, feed->track, feed->instr); feedL = feedR = 0.0f;
    if (synthTrack[feed->instr] == feed->track && feedWas >= 0)   // (its instrument goes where it went: when its effects have rung out)
    {
        if (instChain[feed->instr] && (feedWas != feed->track || feedWasDirect)) ring[feed->instr] = { (int8_t) feed->track, (int8_t) feedWas, feedWasDirect, 0 };
        else { synthTrack[feed->instr] = feedWas; synthDirect[feed->instr] = feedWasDirect; }
    }
    feed = nullptr; feedRuns = false; feedTickN = 0; uiFeedPos.store (-1, std::memory_order_relaxed);
}

void Player::ringBack (int ins, int numSamples)
{
    auto& x = ring[ins]; if (x.track < 0) return;
    if (synthTrack[ins] != x.track || synthDirect[ins]) { x.track = -1; return; }   // (a note has taken it since)
    float pk = 0; if (instChain[ins]) for (int i = 0; i < numSamples; ++i) pk = std::max ({ pk, std::abs (instL[ins][i]), std::abs (instR[ins][i]) });
    x.quiet = pk > 1.0e-5f ? 0 : x.quiet + numSamples;
    if (! instChain[ins] || x.quiet > (int) (4.0 * sampleRate)) { synthTrack[ins] = x.was; synthDirect[ins] = x.direct; x.track = -1; }   // (four seconds: longer than an echo's wait)
}

void Player::setFeed (const Feed* f, bool goOn)
{
    const bool live = f != nullptr && f->player != nullptr;
    if (f == nullptr || (! live && (f->l.empty() || f->r.size() != f->l.size())) || f->instr < 0 || f->instr >= kMaxInstruments || f->track < 0 || f->track >= kMaxTracks) { feedOff(); return; }
    const bool on = goOn && live && feed != nullptr && feed->player != nullptr && feed->track == f->track && feed->instr == f->instr;
    if (on) f->player->carryOn (*feed->player);
    else { feedOff(); feedLeft = feedAge = 0; feedAt = 0; feedWas = synthTrack[f->instr]; feedWasDirect = synthDirect[f->instr]; if (auto& x = ring[f->instr]; x.track >= 0) { if (x.track == feedWas && ! feedWasDirect) { feedWas = x.was; feedWasDirect = x.direct; } x.track = -1; } uiFeedPeak.store (0.0f, std::memory_order_relaxed); uiFeedPos.store (0, std::memory_order_relaxed); }
    feed = f; if (feedShares() < 0) { synthTrack[f->instr] = f->track; synthDirect[f->instr] = labStraight[f->instr] = labHeld[f->instr] = false; } if (! live || on) return;
    // what the track plays now gives way, as under a MONO note
    auto& v = voices[f->track]; if (v.active && v.fadeOut == 0) { v.fadeLen = v.fadeOut = std::max (1, (int) (sampleRate * 0.005)); v.fadeShape = 0; }
    synthRelease (v); v.microDelay = v.microNextDelay = -1; v.delayTick = -1; v.rollEvery = 0; v.tblInstr = -1; phrase[f->track].instr = -1; releaseLayers (f->track, f->track + 1, -1, 5.0);
}

void Player::carryOn (Player& o)
{
    using std::swap; const double was = o.song != nullptr ? (double) o.song->instruments[0].data.size() : 0.0, now = (double) song->instruments[0].data.size(), by = was > 0 && now > 0 ? now / was : 1.0;
    swap (voices, o.voices); swap (blepCh, o.blepCh); swap (tails, o.tails); swap (tailBlep, o.tailBlep); swap (tailCh, o.tailCh); swap (tailNext, o.tailNext); swap (tailBusy, o.tailBusy);
    swap (quick, o.quick); swap (quickBlep, o.quickBlep); swap (quickCh, o.quickCh); swap (quickLeft, o.quickLeft); swap (quickLen, o.quickLen); swap (quickBusy, o.quickBusy); swap (megaVoice, o.megaVoice); swap (megaTail, o.megaTail);
    swap (layerVoices, o.layerVoices); swap (layerBlep, o.layerBlep); swap (layerBusy, o.layerBusy); layerSerial = o.layerSerial; swap (eases, o.eases); swap (easeN, o.easeN); swap (sampleAlign, o.sampleAlign); swap (instAlign, o.instAlign); swap (breakAlign, o.breakAlign);
    auto scale = [by] (Voice* v, int n) { for (int k = 0; k < n; ++k) { v[k].pos *= by; if (v[k].regionStart >= 0) { v[k].regionStart *= by; v[k].regionEnd *= by; } } }; if (by != 1.0) { scale (voices, kVoices); scale (tails, kTailPool); scale (quick, kQuickTails); }
    for (auto& v : voices) if (v.layerNext != -1) v.layerNext = -2;   // (worked out again from where it is)
    const int lines = std::max (1, song->blocks[0].lines); mode = o.mode; block = 0; line = o.line % lines; tick = o.tick; speed = o.speed; tempo = o.tempo; tempoOverride = o.tempoOverride; firstTickOfRow = o.firstTickOfRow; rowTicks = o.rowTicks; rowLen = o.rowLen; rowLine = o.rowLine % lines; rng = o.rng;
    blepClock = o.blepClock; blepWasOn = o.blepWasOn; tickRemain = o.tickRemain; rowDelay = o.rowDelay; rowDelayCount = o.rowDelayCount; innerTick = o.innerTick; innerRemain = o.innerRemain;
}

// the preview's part of this chunk: on the song's ticks, or its own while the song is stopped, into its instrument's bus or its track
float Player::playFeed (int numSamples, int nt)
{
    const auto& f = *feed; auto& p = *f.player; const int ins = f.instr, t = f.track; float* L = synthL; float* R = synthR; const bool on = mode != Mode::Stopped; int k = 0, pos = 0; p.options = options;
    const int other = feedShares(); uiFeedShared.store (other, std::memory_order_relaxed);
    synthTrack[ins] = other >= 0 ? other : t; synthDirect[ins] = false; const double spt = sampleRate * 2.5 / std::max (1, song->tempo);
    while (pos < numSamples)
    {
        if (on)
            for (; k < feedTickN && feedTicks[k].at <= pos; ++k)
            {
                const auto& e = feedTicks[k]; if (e.row) { const int want = e.line % f.lines; if (! feedRuns || ! p.innerAtLine() || p.innerLine() != want) p.startInner (0, want); feedRuns = true; feedAge = 0; }
                if (feedRuns) p.runTick (e.speed, e.tempo, e.over, e.remain);
            }
        else if (feedLeft <= 0) { if (! feedRuns) { p.startInner (0, 0); feedRuns = true; } if (p.innerAtLine()) feedAge = 0; p.runTick (std::max (1, song->speed), song->tempo, 0.0, feedLeft); feedLeft += spt; }
        int to = numSamples; if (on) { if (k < feedTickN) to = std::min (to, feedTicks[k].at); } else to = std::min (to, pos + std::max (1, (int) std::ceil (feedLeft)));
        const int m = to - pos; p.noteLogN = 0; p.render (L + pos, R + pos, m); if (! on) feedLeft -= m; feedAge += m;
        for (int q = 0; q < p.noteLogN; ++q)
        {
            const auto& e = p.noteLog[q]; const int at = pos + e.at; mixerEngine.allMods ([&] (auto& x) { x.notePos = at; if (e.vel < 0) x.noteOff (t); else x.noteOn (t, e.note, e.vel, ins); });   // (at the very sample: late, early and rolled notes too)
            if (e.vel >= 0) { mixerEngine.noteHit (t, ins); uiNotes[t].fetch_add (1, std::memory_order_relaxed); }
        }
        pos = to;
    }
    mixerEngine.allMods ([numSamples] (auto& x) { x.notePos = numSamples; }); feedTickN = 0;
    const bool heard = t < nt && ! mute[t].load (std::memory_order_relaxed), chain = instChain[ins], early = layerLate[ins] > 0; float top = 0, pk = 0;
    float* toL = ! chain ? trkL[t] : early ? layL[ins] : instL[ins]; float* toR = ! chain ? trkR[t] : early ? layR[ins] : instR[ins];   // (a layer before its hit: the preview has that wait in it already)
    for (int i = 0; i < numSamples; ++i)
    {
        top = std::max ({ top, std::abs (L[i]), std::abs (R[i]) }); chunkPos = i; const float g = volGl[ins].at (i) / 64.0f * voiceOut (ins), l = heard ? L[i] * g : 0.0f, r = heard ? R[i] * g : 0.0f;
        toL[i] += l; toR[i] += r; feedL = l; feedR = r; pk = std::max ({ pk, std::abs (l), std::abs (r) }); uiScope[t][(uiScopeWrite.load (std::memory_order_relaxed) + (uint32_t) i) & (kScopeLen - 1)] += (l + r) * 0.5f;
    }
    chunkPos = 0; if (pk > 0.0f) markSounding (ins, pk, pk); if (top > uiFeedPeak.load (std::memory_order_relaxed)) uiFeedPeak.store (top, std::memory_order_relaxed);
    uiFeedPos.store (feedRuns ? (int) (1000.0 * (p.rowLine + std::min (0.999, feedAge / std::max (1.0, spt * std::max (1, p.speed))))) : 0, std::memory_order_relaxed); return pk;
}

// how near a hit's own place a note has to start to be that hit: 10 ms
static double nearHit (const Instrument& in, double len) { return 0.01 * (in.natRate > 0 ? in.natRate : in.rate) / len; }
static const BreakLayers* layersOf (const Instrument& in) { const auto* l = in.layers.get(); return l == nullptr || l->hits.empty() || l->frames != (int) (in.stretchSrc.empty() ? in.data.size() : in.stretchSrc.data.size()) ? nullptr : l; }

void Player::startLayers (Voice& v)
{
    v.layerHit = 0; v.layerNext = -1;
    if (song == nullptr || ! v.active || v.instr < 0 || &v < voices || &v >= voices + kVoices) return;
    const auto& in = song->instruments[(size_t) v.instr]; const auto* l = layersOf (in); if (l == nullptr) return;
    const double len = std::max (1.0, (double) in.data.size()), at = v.regionStart >= 0 ? v.regionStart : v.reverse ? (double) in.rangeStart() : v.pos; const auto* hit = l->hitAt (at / len, nearHit (in, len));
    // (PW.21) the whole break backwards: each hit as it gets down to it. A slice backwards has its own hit's at once, as before
    v.layerBack = false; if (v.reverse && v.regionStart < 0) { v.layerBack = true; v.layerNext = -2; v.layerWas = v.pos; return; }
    // (whole-break playback: the hits after this one, as it gets to them. A slice ends before them)
    if (! v.reverse) { const int n = (int) l->hits.size(); int k = hit != nullptr ? (int) (hit - l->hits.data()) + 1 : 0; if (hit == nullptr) while (k < n && l->hits[(size_t) k].at * len < v.pos) ++k; v.layerNext = k; v.layerWas = v.pos; }
    if (hit != nullptr) startHit (v, (int) hit->kind);
}

// v plays on through the break: the layers start on the first sample heard of each hit it reaches, whatever its speed, the tempo or its offset; round a loop too
void Player::reachLayers (Voice& v)
{
    const auto& in = song->instruments[(size_t) v.instr]; const auto* l = layersOf (in); if (l == nullptr || v.fadeCmd) return;
    const int n = (int) l->hits.size(); const double len = std::max (1.0, (double) in.data.size()); auto place = [&] (int k) { return std::ceil (l->hits[(size_t) k].at * len - 1.0e-6); };
    if (v.reverse)   // (PW.21: down through the break, a loop's way back too: each hit's layers start, forwards, on the first sample heard of its beginning)
    {
        if (v.regionStart >= 0) return; const double p = std::floor (v.pos);
        if (! v.layerBack || v.layerNext < 0 || v.layerNext > n || v.pos > v.layerWas) { int k = n; while (k > 0 && (v.layerBack || v.layerNext < 0 ? place (k - 1) > p : place (k - 1) >= p)) --k; v.layerNext = k; v.layerBack = true; }   // (starting, a loop gone round, or turned round: not the hit it has just played forwards)
        v.layerWas = v.pos; int at = -1; while (v.layerNext > 0 && place (v.layerNext - 1) >= p) at = --v.layerNext; if (at >= 0) startHit (v, (int) l->hits[(size_t) at].kind); return;
    }
    if (v.layerBack) { v.layerBack = false; int k = 0; while (k < n && place (k) <= std::floor (v.pos)) ++k; v.layerNext = k; v.layerWas = v.pos; }   // (turned round again: on from the next one)
    if (v.layerNext < 0 || v.layerNext > n || v.pos < v.layerWas) { const bool round = v.layerNext >= 0; int k = 0; while (k < n && (round ? place (k) < std::floor (v.pos) : place (k) <= v.pos)) ++k; v.layerNext = k; }   // (a loop went round, or the break was changed)
    v.layerWas = v.pos; int at = -1; while (v.layerNext < n && v.pos + 1.0e-9 >= place (v.layerNext)) at = v.layerNext++; if (at >= 0) startHit (v, (int) l->hits[(size_t) at].kind);
}

void Player::cutLayers (Voice& v) { if (const auto k = &v - voices; layersSound && k >= 0 && k < kVoices) releaseLayers ((int) k, (int) k + 1, -1, 1.0); }

void Player::startHit (Voice& v, int kind)
{
    const auto* l = song->instruments[(size_t) v.instr].layers.get();
    v.layerHit = ++layerSerial == 0 ? ++layerSerial : layerSerial;
    for (int s = 0; s < kLayerSlots; ++s)
    {
        const auto& set = l->slot[(size_t) s]; if (! set.sounds() || (int) layerSlotKind (s) != kind) continue;
        int k = -1; for (size_t w = 0; w < layerBusy.size() && k < 0; ++w) if (const int b = std::countr_one (layerBusy[w]); b < 64 && (int) w * 64 + b < kLayerVoices) k = (int) w * 64 + b;
        if (k < 0)   // (every voice taken: the one that is letting go, else the quietest, gives way)
        {
            float least = 1.0e9f; for (int j = 0; j < kLayerVoices; ++j) { const auto& o = layerVoices[j]; const float q = o.v.ampEnv.level * std::max (0.0f, o.follow) - (o.letting ? 10.0f : 0.0f); if (o.v.sounded && q < least) { least = q; k = j; } }
            if (k < 0) return; ++layersCut; dropLayer (layerVoices[k], true);
        }
        auto& y = layerVoices[k]; y = LayerVoice {}; layerBlep[k].reset(); layerBusy[(size_t) k / 64] |= (uint64_t) 1 << (k % 64); layersSound = true; layersPeak = std::max (layersPeak, layersSounding());
        y.owner = (int) (&v - voices); y.ins = v.instr; y.slot = s; y.hit = v.layerHit; y.smp = set.sample.get(); y.late = lateFor (l); y.wait = std::max (0, y.late + (int) std::lround (set.align * sampleRate / 1000.0));
        const double n = (double) y.smp->data.size(); y.v.instr = v.instr; y.v.volume = y.v.outVolume = 64; y.v.pan = v.pan; y.v.pos = std::floor (n * set.start / 100.0); if (set.end < 100.0f) { y.v.regionStart = y.v.pos; y.v.regionEnd = std::max (y.v.pos + 1.0, std::floor (n * set.end / 100.0)); }   // (to the sample's own end: as any sample ends, with ANTI-CLICK's guard where it stops away from zero)
       
        y.v.active = true; y.v.ampEnv.stage = set.attack > 0.0f ? 1 : 2; y.v.ampEnv.level = set.attack > 0.0f ? 0.0f : 1.0f;
    }
}

bool Player::renderLayer (LayerVoice& y, float& outL, float& outR)
{
    const auto k = (size_t) (&y - layerVoices); auto& v = y.v; auto& own = voices[y.owner]; const auto& in = song->instruments[(size_t) y.ins]; const auto* l = in.layers.get();
    if (l == nullptr || l->slot[(size_t) y.slot].sample.get() != y.smp) { dropLayer (y, true); return false; }   // (taken out or replaced while it sounded)
    const auto& set = l->slot[(size_t) y.slot]; const bool with = own.layerHit == y.hit && own.instr == y.ins;   // (its hit is still the track's)
    const bool over = ! with || ! own.active || own.ampEnv.stage == 4;
    // GATED goes with its hit (as much later as the break itself is heard); ONE SHOT rings on until its own slot sounds again, or another instrument takes the track
    if (! y.letting && y.letIn < 0 && ((set.gated && over) || ! set.on || (own.instr != y.ins && (own.active || own.synthNote >= 0)))) y.letIn = y.late;
    if (y.wait > 0) { --y.wait; if (y.letIn > 0) --y.letIn; if (set.gated && y.letIn == 0) return false; return true; }
    if (! v.sounded)
        eachLayer ([&] (LayerVoice& o) { if (&o != &y && o.ins == y.ins && o.slot == y.slot && o.v.sounded && ! o.letting && (o.owner == y.owner || (o.owner >= kMaxTracks && y.owner >= kMaxTracks))) letGo (o); });
    if (y.letIn == 0) { y.letIn = -1; letGo (y, set.on ? -1.0 : std::max (5.0, layerRelease (y)));   // (M, by hand: never dead)
        if (y.ins < 0) return false; } else if (y.letIn > 0) --y.letIn;
    if (y.look-- <= 0)
    {
        y.look = 15; const auto& smp = *y.smp; y.level = (set.volume <= kLayerSilent ? 0.0f : std::pow (10.0f, set.volume / 20.0f)) * l->trimGain() * (set.invert ? -1.0f : 1.0f); y.inc = smp.rate / sampleRate * std::pow (2.0, (set.coarse + set.fine / 100.0) / 12.0);
        if (v.fltType < 0 || (int) set.filter != v.fltType) { v.svf = {}; v.fltType = (int) set.filter; }
        if (set.filter != FilterType::Off)
        {
            auto& f = v.svf; const double g = std::tan (kPi * std::clamp ((double) set.cutoff, 20.0, sampleRate * 0.45) / sampleRate); f.k = (float) (2.0 - 1.94 * std::clamp (set.resonance / 100.0, 0.0, 1.0));
            f.a1 = (float) (1.0 / (1.0 + g * (g + f.k))); f.a2 = (float) (g * f.a1); f.a3 = (float) (g * f.a2);
        }
        // END before the sample's own: it lets go in time to be over there
        if (set.end >= 100.0f) v.regionStart = v.regionEnd = -1; else if (v.regionStart < 0) v.regionStart = std::floor ((double) smp.data.size() * set.start / 100.0);
        if (! y.letting && set.end < 100.0f) { v.regionEnd = std::max (v.regionStart + 1.0, std::floor ((double) smp.data.size() * set.end / 100.0)); const double left = (v.regionEnd - v.pos) / y.inc - 16.0, rel = layerRelease (y) * sampleRate / 1000.0; if (rel > 0.0 && left <= rel) letGo (y, std::max (1.0, left) * 1000.0 / sampleRate); if (y.ins < 0) return false; }
    }
    layerIn = y.smp; blepBank = &layerBlep[k]; float a = 0, b = 0;
    if (v.active) renderVoice (v, y.inc, a, b, 0);
    else if (! layerBlep[k].idle()) { layerBlep[k].begin ((long long) blepClock + 1); layerBlep[k].set (blepTable, blepClock, 0.0f, 0.0f); layerBlep[k].out (a, b); if (layerBlep[k].settled() && std::abs (a) < 1.0e-7f && std::abs (b) < 1.0e-7f) layerBlep[k].reset(); }
    layerIn = nullptr; blepBank = nullptr;
    const Envelope e { true, set.attack / 1000.0f, set.decay / 1000.0f, set.sustain / 100.0f, 0.0f };
    const float level = v.ampEnv.level; const bool goes = stepEnv (v.ampEnv.stage, v.ampEnv.level, v.ampEnv.relStep, e, sampleRate);
    // FOLLOW HIT: the hit's own level as its track has it now - accents, Cxx, slides, tremolo, its TABLE; what it had last once it is over
    if (with && own.active) y.follow = set.follow ? (float) own.outVolume / 64.0f * (float) std::clamp (own.tblVol + own.tblTrem, 0, 64) / 64.0f : 1.0f;
    const float want = y.follow * y.level, step = (float) (1000.0 / sampleRate); y.gain = y.begun ? y.gain + std::clamp (want - y.gain, -step, step) : want; y.begun = true;   // (a dial or a slide glides, 1 ms; the hit itself never)
    const float g = y.gain * (v.ampEnv.stage == 1 ? v.ampEnv.level : level) * voiceVol (y.ins, in) / 64.0f; a *= g; b *= g;
    if (v.fltType > 0)
    {
        auto& f = v.svf; auto run = [&f, type = (FilterType) v.fltType] (float x, float& i1, float& i2) { const float v3 = x - i2, v1 = f.a1 * i1 + f.a2 * v3, v2 = i2 + f.a2 * i1 + f.a3 * v3; i1 = 2.0f * v1 - i1; i2 = 2.0f * v2 - i2; return type == FilterType::HighPass ? x - f.k * v1 - v2 : type == FilterType::BandPass ? v1 : v2; };
        a = run (a, f.ic1L, f.ic2L); b = run (b, f.ic1R, f.ic2R);
    }
    outL = a; outR = b; return goes && (v.active || ! layerBlep[k].idle());
}

// ---------------------------------------------------------------------------
double Player::rateFactor (const Instrument& in) const
{
    // the sample's rate, FINE in cents, and BEAT SYNC: START to END lasting syncLines lines at C-3
    // (PW08 AS RECORDED: against C-3's exact Paula rate, so C-3 plays it at its own rate exactly - no slow drift over a long bounce)
    double f = in.rate / (in.asRecorded ? kPaulaClock / periodFor (37, 0) : kAmigaC3Rate);
    if (in.cents != 0) f *= std::pow (2.0, std::clamp (in.cents, -100, 100) / 1200.0);
    if (in.syncLines > 0 && in.rate > 0)
    {
        const double bpm = tempoOverride > 0 ? tempoOverride : (double) tempo;
        const double lineSec = 2.5 / std::max (1.0, bpm) * std::max (1, speed);
        const double natural = (double) (in.rangeEnd() - in.rangeStart()) / in.rate;   // seconds at C-3 as it is
        if (natural > 0) f *= natural / (in.syncLines * lineSec);
    }
    return f;
}

void Player::startShaping (Voice& v)
{
    v.sounded = false; v.endGuard = -1; v.endGuardGain = 1.0f;   // (PB-008 studies: a new note)
    v.ampEnv = {}; v.fltEnv = {};
    v.ampEnv.stage = 1; v.fltEnv.stage = 1;
    v.svf = {};
    if (const auto i = &v - voices; i >= 0 && i < kVoices) megaVoice[(size_t) i].reset();
}

// ---------------------------------------------------------------------------
// (v0.99) TABLES
int Player::tableSource (const Voice& v, const Cell& cell) const
{
    // (Test Build 4, PF-027) &xx: TABLE BANK slot xx, for this note only. It wins over $xx and the instrument's own table;
    // &00, or a slot with no rows: as if there were no & (the validator lists the empty slot). Nothing is written: the
    // instrument's TABLE ON stays as it is, and the next note picks its table again.
    uint8_t b = 0;
    if (cell.has (kCmdBank, b) && b > 0 && b <= kBankSlots && song->tableBank[(size_t) b - 1].table.used())
        return kTableSourceBank + (int) b - 1;
    // $xx: instrument xx's table ($00: none); otherwise the instrument's own, when it's on
    uint8_t p = 0;
    if (cell.has (kCmdTable, p))
    {
        if (p == 0 || p > kMaxInstruments) return -1;
        return song->instruments[(size_t) p - 1].table.used() ? (int) p - 1 : -1;
    }
    const auto& t = song->instruments[(size_t) v.instr].table;
    return t.on && t.used() ? v.instr : -1;
}

void Player::startTable (Voice& v, int ch, int instr)
{
    v.tblSemis = 0; v.tblVol = 64; v.tblPitch = 1.0; v.synthShift = 0;
    v.tblBaseVel = v.synthVel;
    v.tblInstr = instr;   // (a table source: an instrument, or kTableSourceBank + a bank slot)
    v.tblReleased = false;
    tableLaneClear (v);
    if (song == nullptr || song->tableAt (instr) == nullptr) { v.tblInstr = -1; return; }
    for (auto& h : v.tblHops) h = -1;
    v.tblRow = 0;
    applyTableRow (v, ch);   // (row 0 sounds with the note)
    v.tblFresh = true;       // (this tick's step was row 0)
}

void Player::stepTable (Voice& v, int ch)
{
    if (v.tblInstr < 0 || song == nullptr) return;
    if (v.tblFresh) { v.tblFresh = false; return; }
    if (--v.tblWait > 0)
    {
        if (song->tableCommands2)
        {
            // (Test Build 6, D1) between rows: a row held back by EDy lands, and the lane's tick
            if (v.tblDelayTicks > 0 && --v.tblDelayTicks == 0 && v.tblDelayRow >= 0) { const int r = v.tblDelayRow; v.tblDelayRow = -1; tableRowContent (v, ch, r); }
            tableLaneStep (v);
        }
        return;
    }
    if (v.tblRow < 0 || v.tblRow >= kTableRows)
    {
        // (past the last row: it holds what it set - but not a vibrato or tremolo caught mid-swing)
        if (song->tableCommands2 && (v.tblModSemis != 0.0 || v.tblTrem != 0))
        {
            v.tblModSemis = 0.0; v.tblTrem = 0;
            v.tblPitch = std::pow (2.0, (v.tblSemis + v.tblGlideSemis) / 12.0);
            synthBend (v);
        }
        v.tblInstr = -1;
        return;
    }
    applyTableRow (v, ch);
}

void Player::setTableSemis (Voice& v, int semis)
{
    v.tblSemis = std::clamp (semis, -48, 48);
    v.tblPitch = std::pow (2.0, v.tblSemis / 12.0);
    if (v.synthNote < 0) return;
    // a synth: bent within its BEND range; further, the note itself moves (and the bend covers the rest)
    const int range = std::max (1, song->instruments[(size_t) v.synthInstr].bendRange);
    if (std::abs (v.tblSemis - v.synthShift) > range)
        if (auto* s = rack.at (v.synthInstr))
        {
            const int d = v.tblSemis - v.synthShift;
            if (v.synthRootOn) s->noteOff (v.synthNote, chunkPos);
            for (int c : v.synthChord) if (c >= 0) s->noteOff (c, chunkPos);
            v.synthNote = std::clamp (v.synthNote + d, 0, 127);
            for (int& c : v.synthChord) if (c >= 0) c = std::clamp (c + d, 0, 127);
            v.synthShift = v.tblSemis;
            s->lineVolume (v.synthLineVol);
            if (v.synthRootOn) s->noteOn (v.synthNote, v.synthVel, chunkPos);
            for (int c : v.synthChord) if (c >= 0) s->noteOn (c, v.synthVel, chunkPos);
            ++synthOnSerial[v.synthInstr];
        }
    synthBend (v);
}

void Player::tableRetrigger (Voice& v, double pos)
{
    // the note again (RET), from pos (samples; -1: where it started). (NEW-034, approved at the Checkpoint 12 review) never
    // after the note was ended on purpose - OFF in the pattern, N, a live key let go, the page's preview let go
    if (v.tblReleased) return;
    if (v.synthNote >= 0) { synthRetrigger (v, 0); return; }
    if (v.instr < 0 || ! song->instruments[(size_t) v.instr].hasData()) return;
    const auto& in = song->instruments[(size_t) v.instr];
    const double lo = v.regionStart >= 0 ? v.regionStart : (double) in.rangeStart();
    const double hi = v.regionEnd > 0 ? v.regionEnd : (double) in.rangeEnd();
    v.pos = pos >= 0 ? std::clamp (pos, lo, std::max (lo, hi - 1.0)) : lo;
    if (v.reverse) v.pos = std::clamp (hi - 1.0 - (v.pos - lo), lo, std::max (lo, hi - 1.0));
    v.active = true; v.fadeOut = 0;
    startShaping (v);
    startLayers (v);
}

void Player::applyTableRow (Voice& v, int ch)
{
    const auto* tp = song->tableAt (v.tblInstr);
    if (tp == nullptr) { v.tblInstr = -1; return; }
    const auto& t = *tp;
    const int row = std::clamp (v.tblRow, 0, kTableRows - 1);
    const TableRow& r = t.rows[row];
    int next = row + 1;
    // >xy HOP, FX1 then FX2: to row y - for ever (x 0), or x more times and then on
    auto hop = [&] (uint8_t cmd, uint8_t param)
    {
        if (cmd != kCmdHop) return;
        const int x = param >> 4, y = param & 15;
        if (x == 0) next = y;
        else
        {
            if (v.tblHops[row] < 0) v.tblHops[row] = x;
            if (v.tblHops[row] > 0) { --v.tblHops[row]; next = y; }
            else v.tblHops[row] = -1;   // (done: the next time round counts again)
        }
    };
    hop (r.cmd, r.param);
    hop (r.cmd2, r.param2);
    const int speedTicks = t.speed <= 0 ? std::max (1, speed) : std::clamp (t.speed, 1, 64);
    // (Test Build 6, D1) EDy: the row's NOTE, VOL and commands land y ticks late (fewer than the row lasts); its hop is now
    int late = 0;
    if (song->tableCommands2)
        for (const auto& [c, p] : { std::pair<uint8_t, uint8_t> { r.cmd, r.param }, std::pair<uint8_t, uint8_t> { r.cmd2, r.param2 } })
            if (c == 0xE && (p >> 4) == 0xD && (p & 15) > 0) late = std::min (p & 15, speedTicks - 1);
    if (late > 0) { v.tblDelayRow = row; v.tblDelayTicks = late; }
    else tableRowContent (v, ch, row);
    v.tblRow = next;
    v.tblWait = speedTicks;
    if (v.tblRow >= kTableRows) v.tblRow = kTableRows;   // (the end: it stops after this row's time)
    if (song->tableCommands2) tableLaneStep (v);         // (Test Build 6: the lane's first tick of this row)
}

void Player::tableLaneClear (Voice& v)
{
    v.tblLaneCmd[0] = v.tblLaneCmd[1] = 0; v.tblLaneParam[0] = v.tblLaneParam[1] = 0;
    v.tblTicks = 0; v.tblGlideSemis = 0.0; v.tblModSemis = 0.0; v.tblGlideStep = 0.0; v.tblGlideTarget = 0; v.tblTrem = 0;
    v.tblVibPos = v.tblTremPos = 0; v.tblVibSpeed = v.tblVibDepth = v.tblTremSpeed = v.tblTremDepth = 0;
    v.tblDelayTicks = 0; v.tblDelayRow = -1;
}

void Player::tableRowContent (Voice& v, int ch, int rowIndex)
{
    const auto* tp = song->tableAt (v.tblInstr);
    if (tp == nullptr) return;
    const int row = std::clamp (rowIndex, 0, kTableRows - 1);
    const TableRow& r = tp->rows[row];
    const bool v2 = song->tableCommands2;
    const std::pair<uint8_t, uint8_t> cols[2] { { r.cmd, r.param }, { r.cmd2, r.param2 } };
    // (Test Build 6, D1) the row's own switches: Kxx (the row plays xx/FF of the time - the player's random numbers, so a
    // render repeats exactly), 3xx / 5xy / Gxx (its NOTE is glided to, not jumped to), Yxx (its V / J glide over xx ticks)
    bool glideRow = false;
    int glideTicks = -1, glideSpeed = -1, knobGlide = -1;
    if (v2)
    {
        for (const auto& [c, p] : cols)
            if (c == C_K && (nextRandom() % 255u) >= p) { v.tblLaneCmd[0] = v.tblLaneCmd[1] = 0; v.tblLaneParam[0] = v.tblLaneParam[1] = 0; return; }
        // (NEW-048: the values go with the commands - a lane command 0 with a value left behind is an arpeggio)
        v.tblLaneCmd[0] = v.tblLaneCmd[1] = 0; v.tblLaneParam[0] = v.tblLaneParam[1] = 0;
        for (const auto& [c, p] : cols)
        {
            if (c == 0x3) { glideRow = true; if (p) glideSpeed = p; }
            else if (c == 0x5) glideRow = true;
            else if (c == C_G) { glideRow = true; glideTicks = std::max (1, (int) p); }
            else if (c == C_Y) knobGlide = p;
        }
    }
    if (r.vol != kTableNoVol)
    {
        v.tblVol = std::clamp (r.vol, 0, 64);
        if (v.synthNote >= 0) v.synthVel = std::clamp ((int) std::lround (v.tblBaseVel * v.tblVol / 64.0), 1, 127);
    }
    if (v2 && r.note != kTableNoNote)
    {
        const double now = v.tblSemis + v.tblGlideSemis;
        if (glideRow && std::abs (r.note - now) > 1e-9)
        {
            // a glide from where the pitch is to the row's NOTE: over Gxx ticks, or at 3xx sixteenths of a semitone a tick
            if (glideSpeed > 0) v.tblGlideSpeed = glideSpeed;
            v.tblGlideTarget = r.note;
            v.tblGlideStep = glideTicks > 0 ? std::abs (r.note - now) / glideTicks : v.tblGlideSpeed / 16.0;
        }
        else if (! glideRow) { v.tblGlideSemis = 0.0; v.tblGlideStep = 0.0; }
    }
    if (r.note != kTableNoNote && r.note != v.tblSemis && ! (v2 && glideRow)) setTableSemis (v, r.note);
    const int track = ch >= 0 && ch < kMaxTracks ? ch : -1;
    const Cell none;
    for (int k = 0; k < 2; ++k)
    {
        const uint8_t cmd = cols[k].first, param = cols[k].second;
        if (cmd == 0 && param == 0) continue;
        const int x = param >> 4, y = param & 15;
        const auto& in = song->instruments[(size_t) std::max (0, v.instr)];
        const double lo = in.rangeStart(), hi = in.rangeEnd();
        if (v2 && tableCommandIsNew (cmd, param))
        {
            // (Test Build 6, D1) the commands NEW TABLE COMMANDS adds (BETA_3_1_TB6_PHASE1_SPECIFICATIONS.md s2.2)
            switch (cmd)
            {
                case 0x4: if (x) v.tblVibSpeed = (uint8_t) x; if (y) v.tblVibDepth = (uint8_t) y; break;
                case 0x7: if (x) v.tblTremSpeed = (uint8_t) x; if (y) v.tblTremDepth = (uint8_t) y; break;
                case 0xE: if (x == 0x4) v.vibWave = (uint8_t) y; else if (x == 0x7) v.tremWave = (uint8_t) y; continue;   // (ED: applyTableRow)
                case C_K: case C_Y: continue;   // (read above)
                case C_X:
                {
                    const int rnd = y ? (int) (nextRandom() % (uint32_t) (y * 2 + 1)) - y : 0;
                    if (x == 0) { if (rnd != 0) setTableSemis (v, std::clamp (v.tblSemis + rnd, -48, 48)); }   // X0y: NOTE moved up to y semitones
                    else tableRetrigger (v, lo + std::floor ((nextRandom() % 1024u) / 1024.0 * y / 15.0 * (hi - lo)));   // X3y: again, from a random place
                    continue;
                }
                case kCmdDub: if (track >= 0) applyRowCommand (v, cmd, param, none); continue;   // (a track's notes only, as V / J)
                default: break;
            }
            v.tblLaneCmd[k] = cmd; v.tblLaneParam[k] = param;   // 0 / 3 / 4 / 5 / 6 / 7 / A / G: the lane, every tick of the row
            continue;
        }
        switch (cmd)
        {
            case kCmdHop: continue;   // (applyTableRow)
            case 0x9: tableRetrigger (v, lo + param * 256.0); continue;                                  // the note again, xx x 256 in
            case C_P: tableRetrigger (v, lo + std::floor (param / 256.0 * (hi - lo))); continue;           // the note again, xx/256 of the way
            case C_S:
                if (v.synthNote < 0 && in.hasData())
                {
                    // a slice (or Sxx part) of its own, from here on
                    int a = 0, b = 0;
                    if (in.numSlices() > 0) { if (! in.sliceRange (param % in.numSlices(), a, b)) continue; }
                    else { const int parts = in.sxxPartCount(), sl = param % parts; a = in.sxxPoint (sl); b = std::max (a + 1, in.sxxPoint (sl + 1)); }
                    v.regionStart = a; v.regionEnd = in.sliceThru ? -1 : b;
                    tableRetrigger (v, a);
                }
                continue;
            case 0x1: v.period = std::max (kMinPeriod, v.period - param); v.outPeriod = v.period; synthBend (v); continue;   // pitch up / down a step
            case 0x2: v.period = std::min (kMaxPeriod, v.period + param); v.outPeriod = v.period; synthBend (v); continue;
            case 0xE:
                if (x == 0x9) { tableRetrigger (v, -1.0); continue; }                                   // E9x: the note again
                if (x == 0xC) { v.volume = 0; v.outVolume = 0; synthRelease (v); cutLayers (v); continue; }             // ECx: cut
                if (x == 0x1 || x == 0x2 || x == 0x8 || x == 0xA || x == 0xB) break;
                continue;
            case C_R:
                if (v.tblReleased) continue;   // (NEW-034: a ROLL would start the ended note again too)
                break;
            case 0x8: case 0xC: case C_H: case C_L: case C_W: case C_Q: case C_N: case C_O: case C_Z: case C_T: case C_U: case C_X:
                break;
            case C_V: case C_J:
                if (track < 0) continue;
                break;
            default: continue;   // (the rest mean nothing in a table: jumps, tempo, conditions...)
        }
        const int saveGlide = rowGlide;
        rowGlide = knobGlide >= 0 && (cmd == C_V || cmd == C_J) ? knobGlide : 0;   // (Test Build 6: Yxx in the row; else none, as before)
        // (only on the track's own voices: the lanes and knobs are a track's)
        if (track >= 0 || ! (cmd == C_V || cmd == C_J)) applyRowCommand (v, cmd, param, none);
        rowGlide = saveGlide;
        if (cmd == 0xC) v.outVolume = v.volume;
        if (cmd == C_T) synthBend (v);
    }
}

void Player::tableLaneStep (Voice& v)
{
    // (Test Build 6, D1) the table's lane on this tick: pitch (arpeggio, vibrato, glide) on top of the table's NOTE, tremolo
    // on top of its level, volume slides on its level. Added to the pattern's own effects, never in their place.
    double mod = 0.0;
    int trem = 0;
    bool glide = false;
    const int step3 = v.tblTicks % 3;
    for (int k = 0; k < 2; ++k)
    {
        const uint8_t c = v.tblLaneCmd[k], p = v.tblLaneParam[k];
        const int x = p >> 4, y = p & 15;
        auto volSlide = [&]
        {
            v.tblVol = x ? std::min (64, v.tblVol + x) : std::max (0, v.tblVol - y);
            if (v.synthNote >= 0) v.synthVel = std::clamp ((int) std::lround (v.tblBaseVel * v.tblVol / 64.0), 1, 127);   // (a synth: its next note)
        };
        auto vibrato = [&]
        {
            const double P = std::max ((double) kMinPeriod, (double) v.period);
            const double d = vibratoDelta (v.tblVibPos, v.tblVibDepth, v.vibWave, 7);
            mod += -12.0 * std::log2 (std::max (1.0, P + d) / P);
            v.tblVibPos = (uint8_t) ((v.tblVibPos + v.tblVibSpeed) & 63);
        };
        switch (c)
        {
            case 0x0: if (p) mod += step3 == 1 ? x : step3 == 2 ? y : 0; break;
            case 0x3: case C_G: glide = true; break;
            case 0x5: glide = true; volSlide(); break;
            case 0x4: vibrato(); break;
            case 0x6: vibrato(); volSlide(); break;
            case 0x7: trem += (int) vibratoDelta (v.tblTremPos, v.tblTremDepth, v.tremWave, 6); v.tblTremPos = (uint8_t) ((v.tblTremPos + v.tblTremSpeed) & 63); break;
            case 0xA: volSlide(); break;
            default: break;
        }
    }
    ++v.tblTicks;
    if (glide && v.tblGlideStep > 0.0)
    {
        const double rem = v.tblGlideTarget - (v.tblSemis + v.tblGlideSemis);
        if (std::abs (rem) <= v.tblGlideStep) { v.tblGlideSemis = 0.0; v.tblGlideStep = 0.0; setTableSemis (v, v.tblGlideTarget); }
        else v.tblGlideSemis += rem > 0 ? v.tblGlideStep : -v.tblGlideStep;
    }
    v.tblModSemis = mod;
    v.tblTrem = trem;
    v.tblPitch = std::pow (2.0, (v.tblSemis + v.tblGlideSemis + v.tblModSemis) / 12.0);
    synthBend (v);
}

void Player::previewTable (int instrIndex, int note)
{
    if (song == nullptr || instrIndex < 0 || instrIndex >= kMaxInstruments) return;
    Voice& v = phraseVoice (kPreviewRun);
    if (v.active || v.synthNote >= 0) releaseVoice (v);
    Cell c; c.note = (uint8_t) std::clamp (note, 1, (int) kNoteMax); c.instr = (uint8_t) (instrIndex + 1);
    setInstrument (v, c.instr);
    v.volume = 64;
    triggerNote (v, c, kPreviewRun, true);   // (the page plays its table, on or not - without touching the song: PR-AUD-001)
    tblFreeRemain = samplesPerTick();
}

void Player::previewBankTable (int slot, int instrIndex, int note)
{
    // (Test Build 4) the TABLE BANK's audition: instrument instrIndex's note with bank slot `slot`'s table, on the same
    // preview voice as previewTable - nothing in the song is written (PR-AUD-001)
    if (song == nullptr || slot < 0 || slot >= kBankSlots || instrIndex < 0 || instrIndex >= kMaxInstruments) return;
    Voice& v = phraseVoice (kPreviewRun);
    if (v.active || v.synthNote >= 0) releaseVoice (v);
    Cell c; c.note = (uint8_t) std::clamp (note, 1, (int) kNoteMax); c.instr = (uint8_t) (instrIndex + 1);
    setInstrument (v, c.instr);
    v.volume = 64;
    triggerNote (v, c, kPreviewRun, false, kTableSourceBank + slot);
    tblFreeRemain = samplesPerTick();
}

void Player::stopTablePreview()
{
    Voice& v = phraseVoice (kPreviewRun);
    v.tblInstr = -1;
    if (v.active || v.synthNote >= 0) releaseVoice (v);
}

void Player::previewPhrase (int instrIndex, int phraseIndex, int note)
{
    if (song == nullptr || instrIndex < 0 || instrIndex >= kMaxInstruments) return;
    const auto& in = song->instruments[(size_t) instrIndex];
    if (phraseIndex < 0 || phraseIndex >= (int) in.phrases.size()) return;
    phrase[kPreviewRun] = { instrIndex, std::clamp (note, 1, (int) kNoteMax), 0, 1.0, phraseIndex };
    stepPhrase (kPreviewRun);
}

void Player::stopPhrasePreview()
{
    phrase[kPreviewRun] = PhraseRun {};
    Voice& v = phraseVoice (kPreviewRun);
    if (v.active) releaseVoice (v);
}

void Player::stepPhrases()
{
    if (song == nullptr) return;
    for (int ch = 0; ch < kMaxTracks; ++ch) if (phrase[ch].instr >= 0) stepPhrase (ch);
}

void Player::stepPhrase (int ch)
{
    {
        auto& ph = phrase[ch];
        if (ph.instr < 0) return;
        ph.until -= 1.0;
        if (ph.until > 0) return;
        const auto& in = song->instruments[(size_t) ph.instr];
        if (ph.index < 0 || ph.index >= (int) in.phrases.size()) { ph.instr = -1; return; }
        const Phrase& pr = in.phrases[(size_t) ph.index];
        if (pr.block < 0 || pr.block >= (int) song->blocks.size()) { ph.instr = -1; return; }
        const Block& b = song->blocks[(size_t) pr.block];
        if (b.lines <= 0) { ph.instr = -1; return; }
        // the loop: round from its END back to its START (END -1 = the last line)
        const int last = pr.loopEnd < 0 ? b.lines - 1 : std::min (pr.loopEnd, b.lines - 1);
        if (pr.loop ? ph.line > last : ph.line >= b.lines)
        {
            if (! pr.loop) { ph.instr = -1; return; }
            ph.line = std::clamp (pr.loopStart, 0, last);
        }
        const Cell& raw = b.at (ph.line, std::clamp (pr.track, 0, kMaxTracks - 1));
        const Cell c = raw.muted() ? Cell {} : raw;   // (item 24: a muted note in a phrase plays nothing either)
        Voice& v = phraseVoice (ch);
        phraseTriggering = true;
        if (c.note == kNoteOff) releaseVoice (v);
        else if (c.note > 0)
        {
            Cell t = c;
            if (pr.transpose) t.note = (uint8_t) std::clamp ((int) c.note + ph.root - 37, 1, (int) kNoteMax);
            setInstrument (v, c.instr > 0 ? c.instr : (uint8_t) (ph.instr + 1));
            if (c.cmd == 0xC) v.volume = std::min (64, (int) c.param);
            else if (c.cmd2 == 0xC) v.volume = std::min (64, (int) c.param2);
            triggerNote (v, t, ch);
        }
        phraseTriggering = false;
        ++ph.line;
        const double mul = 4.0 / std::clamp (pr.lpb, 1, 32);   // (the song plays 4 lines a beat)
        ph.until += samplesPerTick() * std::max (1, speed) * mul;
    }
}

void Player::releaseVoice (Voice& v)
{
    v.tblReleased = true;   // (NEW-034: from here its table's rows still step, but none of them starts the note again)
    if (! phraseTriggering)
        for (int ch = 0; ch < kMaxTracks; ++ch) if (&voices[ch] == &v) phrase[ch].instr = -1;   // (OFF ends a phrase)
    if (&v >= voices && &v < voices + kMaxTracks) { cvRel[&v - voices] = true; mixerEngine.allMods ([&] (auto& e) { e.noteOff ((int) (&v - voices)); }); logNote (0, -1.0f); }   // (CV SOURCES: an ENV's release; Test Build 6: MODULATION's ENV / MSEG gate)
    synthRelease (v);
    if (! v.active || v.instr < 0 || song == nullptr) { v.active = false; return; }
    const auto& in = song->instruments[(size_t) v.instr];
    if (! in.volEnv.on)
    {
        // classic tracker: OFF cuts. (PB-008 study only: the cut fades in a tail instead)
        if (v.fadeCmd && v.fadeOut > 0) return;   // (PF-007: a fade under way finishes instead of the cut)
        if (tailsOn() && cutOn (v.instr) && tailStudyOff && &v >= voices && &v < voices + kVoices) { v.prevInstr = -1; startTail (v, (int) (&v - voices), tailStudyOffMs); }
        v.active = false; return;
    }
    startRelease (v);
}

// (PW.6 corrections, R01) the instrument's PARAMS knobs moved by modulation
void Player::beginShapeMod (int ins, bool live, int n)
{
    auto& s = shapeMod[ins];
    const auto& md = mixerEngine.mods;
    const auto* lm = laneMove (ins);   // (item 34)
    const uint32_t bank = live && ins < kMixInstruments ? md.instShapeOn[ins] : 0u, now = bank | (lm != nullptr ? lm->shapeOn : 0u);
    shapeLen = std::max (1, n);
    s.step = -1;
    if ((now | s.on) == 0) return;
    uint32_t on = now;
    for (int k = 0; k < kModInstShapes; ++k)
    {
        s.was[k] = s.now[k];
        s.now[k] = (bank >> k & 1u) != 0 ? md.instShape[ins][k] : 0.0f;
        if (lm != nullptr && (lm->shapeOn >> k & 1u) != 0) s.now[k] += lm->shape[k];
        if (s.was[k] != 0.0f) on |= 1u << k;   // (let go: back to its knob across this block)
    }
    s.on = on;
}

const Player::ShapeMod* Player::shapeNow (int ins, int i)
{
    if (ins < 0 || ins >= kMaxInstruments || shapeMod[ins].on == 0) return nullptr;
    auto& s = shapeMod[ins];
    const auto& in = song->instruments[(size_t) ins];
    // VOL ENVELOPE's SUSTAIN is a level: moved every sample. Everything else every 16 (as the filter's own settings are)
    if (s.moves (kShapeVolS)) s.vol.sustain = std::clamp (in.volEnv.sustain + s.at (kShapeVolS, std::min (1.0f, (float) (i + 1) / (float) shapeLen)), 0.0f, 1.0f);
    const int step = i >> 4;
    if (step == s.step) return &s;
    s.step = step;
    const float f = std::min (1.0f, (float) (i + 16) / (float) shapeLen);
    auto time = [&] (int p, float set) { return s.moves (p) ? std::clamp (set * std::pow (10000.0f, s.at (p, f)), 0.001f, 10.0f) : set; };   // (the knob: 1 ms .. 10 s, by ratio)
    auto unit = [&] (int p, float set) { return s.moves (p) ? std::clamp (set + s.at (p, f), 0.0f, 1.0f) : set; };
    const float volS = s.vol.sustain;
    s.vol = in.volEnv; s.flt = in.filterEnv;
    if (s.moves (kShapeVolS)) s.vol.sustain = volS;
    s.vol.attack = time (kShapeVolA, in.volEnv.attack); s.vol.decay = time (kShapeVolD, in.volEnv.decay); s.vol.release = time (kShapeVolR, in.volEnv.release);
    s.flt.attack = time (kShapeFltA, in.filterEnv.attack); s.flt.decay = time (kShapeFltD, in.filterEnv.decay); s.flt.release = time (kShapeFltR, in.filterEnv.release);
    s.flt.sustain = unit (kShapeFltS, in.filterEnv.sustain);
    s.cutMul = s.moves (kShapeCutoff) ? std::pow (1000.0f, s.at (kShapeCutoff, f)) : 1.0f;   // (the knob: 20 Hz .. 20 kHz)
    s.res = s.moves (kShapeReso) ? s.at (kShapeReso, f) : 0.0f;                               // (added: a pattern command's RES moves too)
    s.amt = s.moves (kShapeEnvAmt) ? std::clamp (in.filterEnvAmount + 16.0f * s.at (kShapeEnvAmt, f), -8.0f, 8.0f) : in.filterEnvAmount;
    s.key = unit (kShapeKeyTrack, in.keyTrack);
    s.drive = s.moves (kShapeDrive) ? std::clamp (in.filterDrive + 24.0f * s.at (kShapeDrive, f), 0.0f, 24.0f) : in.filterDrive;
    s.mix = unit (kShapeMix, in.filterMix);
    s.chr = unit (kShapeChar, in.filterChar);
    return &s;
}

namespace
{
    // a filter's CUTOFF (Hz) and RES with what moves them; exactly as set when nothing does
    float movedCutoff (float hz, float mul) { return mul == 1.0f ? hz : std::clamp (hz * mul, 20.0f, 20000.0f); }
    float movedReso (float res, float by) { return by == 0.0f ? res : std::clamp (res + by, 0.0f, 1.0f); }
}

void Player::shapeSynth (int ins, float* L, float* R, int n)
{
    // a VST3 / AU instrument through the PARAMS page's VOL ENVELOPE and filter: the envelopes start
    // with each new note of it (from where they are, so no click) and release when its last note ends
    const auto& in = song->instruments[(size_t) ins];
    auto& sh = synthShape[ins];
    const double sr = sampleRate;
    auto release = [sr] (Voice::EnvState& e, float seconds)
    {
        if (e.stage == 0 || e.stage == 4) return;
        e.stage = 4;
        e.relStep = e.level / (float) std::max (1.0, (double) std::max (0.001f, seconds) * sr);
    };
    for (int i = 0; i < n; ++i)
    {
        const uint8_t ev = shapeEvt[ins][i];
        shapeEvt[ins][i] = 0;
        const auto* sm = shapeNow (ins, i);   // (PW.6 corrections, R01; null - nothing moves it - is every setting as before)
        const Envelope& ve = sm != nullptr ? sm->vol : in.volEnv;
        const Envelope& fe = sm != nullptr ? sm->flt : in.filterEnv;
        if (ev & 2) { sh.amp.stage = 1; sh.flt.stage = 1; }
        else if (! (ev & 1)) { release (sh.amp, ve.release); release (sh.flt, fe.release); }
        float l = L[i], r = R[i];
        if (in.volEnv.on)
        {
            stepEnv (sh.amp.stage, sh.amp.level, sh.amp.relStep, ve, sr);
            l *= sh.amp.level; r *= sh.amp.level;
        }
        if (usesMegaFilter (in, in.filter))
        {
            // (v0.96) a Mega Synth filter
            stepEnv (sh.flt.stage, sh.flt.level, sh.flt.relStep, fe, sr);
            auto& mf = megaShape[(size_t) ins];
            auto& f = sh.svf;
            if (f.count-- <= 0)
            {
                f.count = 15;
                const float cut = sm != nullptr ? movedCutoff (in.cutoff, sm->cutMul) : in.cutoff, res = sm != nullptr ? movedReso (in.resonance, sm->res) : in.resonance;
                const double oct = (sm != nullptr ? sm->amt : in.filterEnvAmount) * sh.flt.level + (sm != nullptr ? sm->key : in.keyTrack) * (sh.note - 37) / 12.0;
                if (sm != nullptr) mf.setup (in, in.filter, sr, sm->drive, sm->mix, sm->chr); else mf.setup (in, in.filter, sr);
                mf.setCutoff ((float) std::clamp ((double) cut * std::pow (2.0, oct), 20.0, sr * 0.45), res);
            }
            mf.process (l, r);
        }
        else if (in.filter != FilterType::Off)
        {
            stepEnv (sh.flt.stage, sh.flt.level, sh.flt.relStep, fe, sr);
            auto& f = sh.svf;
            if (f.count-- <= 0)
            {
                f.count = 15;
                const float cut = sm != nullptr ? movedCutoff (in.cutoff, sm->cutMul) : in.cutoff, res = sm != nullptr ? movedReso (in.resonance, sm->res) : in.resonance;
                const double oct = (sm != nullptr ? sm->amt : in.filterEnvAmount) * sh.flt.level + (sm != nullptr ? sm->key : in.keyTrack) * (sh.note - 37) / 12.0;
                const double fc = std::clamp ((double) cut * std::pow (2.0, oct), 20.0, sr * 0.45);
                const double g = std::tan (kPi * fc / sr);
                f.k = (float) (2.0 - 1.94 * std::clamp ((double) res, 0.0, 1.0));
                f.a1 = (float) (1.0 / (1.0 + g * (g + f.k)));
                f.a2 = (float) (g * f.a1);
                f.a3 = (float) (g * f.a2);
            }
            const auto type = in.filter;
            auto run = [&f, type] (float x, float& ic1, float& ic2)
            {
                const float v3 = x - ic2;
                const float v1 = f.a1 * ic1 + f.a2 * v3;
                const float v2 = ic2 + f.a2 * ic1 + f.a3 * v3;
                ic1 = 2.0f * v1 - ic1;
                ic2 = 2.0f * v2 - ic2;
                switch (type)
                {
                    case FilterType::HighPass: return x - f.k * v1 - v2;
                    case FilterType::BandPass: return v1;
                    default:                   return v2;
                }
            };
            l = run (l, f.ic1L, f.ic2L);
            r = run (r, f.ic1R, f.ic2R);
        }
        L[i] = l; R[i] = r;
    }
}

void Player::shapeVoice (Voice& v, float& l, float& r)
{
    const auto& in = song->instruments[(size_t) v.instr];
    const auto* sm = shapeNow (v.instr, chunkPos);   // (PW.6 corrections, R01; null - nothing moves it - is every setting as before)
    const Envelope& ve = sm != nullptr ? sm->vol : in.volEnv;
    const Envelope& fe = sm != nullptr ? sm->flt : in.filterEnv;
    if (in.volEnv.on)
    {
        if (! stepEnv (v.ampEnv.stage, v.ampEnv.level, v.ampEnv.relStep, ve, sampleRate))
            v.active = false;
        l *= v.ampEnv.level; r *= v.ampEnv.level;
    }
    v.shaped = in.volEnv.on ? v.ampEnv.level : 1.0f;

    const FilterType type = v.fltType >= 0 ? (FilterType) v.fltType : in.filter;
    MegaFilter* own = &v >= voices && &v < voices + kVoices ? &megaVoice[(size_t) (&v - voices)] : ! v.released ? nullptr   // (PB-008 study: its tails have no Mega filter of their own)
                    : &v >= tails && &v < tails + kTailPool ? &megaTail[(size_t) (&v - tails)] : &megaTail[(size_t) (kTailPool + (&v - quick))];
    if (usesMegaFilter (in, type) && own != nullptr)
    {
        // (v0.96) a Mega Synth filter
        stepEnv (v.fltEnv.stage, v.fltEnv.level, v.fltEnv.relStep, fe, sampleRate);
        auto& mf = *own;
        auto& f = v.svf;
        if (f.count-- <= 0)
        {
            f.count = 15;
            const float setCut = v.fltType >= 0 ? v.fltCutoff : in.cutoff, baseCut = sm != nullptr ? movedCutoff (setCut, sm->cutMul) : setCut;
            const float setRes = v.fltRes >= 0.0f ? v.fltRes : in.resonance, res = sm != nullptr ? movedReso (setRes, sm->res) : setRes;
            const double oct = (sm != nullptr ? sm->amt : in.filterEnvAmount) * v.fltEnv.level + (sm != nullptr ? sm->key : in.keyTrack) * (v.note - 37) / 12.0;
            if (sm != nullptr) mf.setup (in, type, sampleRate, sm->drive, sm->mix, sm->chr); else mf.setup (in, type, sampleRate);
            mf.setCutoff ((float) std::clamp ((double) baseCut * std::pow (2.0, oct), 20.0, sampleRate * 0.45), res);
        }
        mf.process (l, r);
    }
    else if (type != FilterType::Off)
    {
        stepEnv (v.fltEnv.stage, v.fltEnv.level, v.fltEnv.relStep, fe, sampleRate);
        auto& f = v.svf;
        if (f.count-- <= 0)
        {
            f.count = 15;
            const float setCut = v.fltType >= 0 ? v.fltCutoff : in.cutoff, baseCut = sm != nullptr ? movedCutoff (setCut, sm->cutMul) : setCut;
            const float setRes = v.fltRes >= 0.0f ? v.fltRes : in.resonance, res = sm != nullptr ? movedReso (setRes, sm->res) : setRes;
            const double oct = (sm != nullptr ? sm->amt : in.filterEnvAmount) * v.fltEnv.level + (sm != nullptr ? sm->key : in.keyTrack) * (v.note - 37) / 12.0;
            const double fc = std::clamp ((double) baseCut * std::pow (2.0, oct), 20.0, sampleRate * 0.45);
            const double g = std::tan (kPi * fc / sampleRate);
            f.k = (float) (2.0 - 1.94 * std::clamp ((double) res, 0.0, 1.0));
            f.a1 = (float) (1.0 / (1.0 + g * (g + f.k)));
            f.a2 = (float) (g * f.a1);
            f.a3 = (float) (g * f.a2);
        }
        auto run = [&f, type] (float x, float& ic1, float& ic2)
        {
            const float v3 = x - ic2;
            const float v1 = f.a1 * ic1 + f.a2 * v3;
            const float v2 = ic2 + f.a2 * ic1 + f.a3 * v3;
            ic1 = 2.0f * v1 - ic1;
            ic2 = 2.0f * v2 - ic2;
            switch (type)
            {
                case FilterType::HighPass: return x - f.k * v1 - v2;
                case FilterType::BandPass: return v1;
                default:                   return v2;
            }
        };
        l = run (l, f.ic1L, f.ic2L);
        r = run (r, f.ic1R, f.ic2R);
    }

    if (v.drive > 0.0f)
    {
        const float k = 1.0f + 15.0f * v.drive;
        const float norm = 1.0f / std::tanh (k);
        l = std::tanh (l * k) * norm;
        r = std::tanh (r * k) * norm;
    }
    if (v.crushBits > 0 && v.crushBits < 16)
    {
        const float q = (float) (1 << (v.crushBits - 1));
        l = std::round (l * q) / q;
        r = std::round (r * q) / q;
    }
}

bool Player::fixedPan (int ch, float& pos) const { return fixedPanOf (voices[ch], ch, pos); }
bool Player::fixedPanOf (const Voice& v, int ch, float& pos) const
{
    auto toPos = [] (int p) { return std::clamp ((float) p / 127.5f - 1.0f, -1.0f, 1.0f); };
    if (v.pan >= 0) { pos = toPos (v.pan); return true; }                                   // 8xx / E8x / X2y
    if (ch < kMaxTracks && song->trackPan[ch] >= 0) { pos = toPos (song->trackPan[ch]); return true; }
    if (v.instr >= 0 && ! song->instruments[(size_t) v.instr].amigaPan) { pos = toPos (song->instruments[(size_t) v.instr].pan); return true; }
    return false;
}

// ---------------------------------------------------------------------------
void Player::processCell (int ch, const Cell& cell)
{
    Voice& v = voices[ch];
    v.prevInstr = -1;
    // Yxx: the next knob change on this track glides over xx ticks (this line or a later one)
    uint8_t yp = 0;
    const bool hasY = cell.has (C_Y, yp);
    rowGlide = hasY ? yp : pendingGlide[ch];
    knobSetThisRow = false;
    v.chordLine = false;
    v.cmd = cell.cmd; v.param = cell.param;
    v.cmd2 = cell.cmd2; v.param2 = cell.param2;
    v.delayTick = -1;
    uint8_t p = 0;

    const bool edDelay = (cell.cmd == 0xE && (cell.param >> 4) == 0xD && (cell.param & 15) > 0)
                      || (cell.cmd2 == 0xE && (cell.param2 >> 4) == 0xD && (cell.param2 & 15) > 0);
    const bool hasNotePart = cell.note != 0 || cell.instr != 0;
    const bool early = v.earlyDone;        // the note was already started early (M81-MFF)
    v.earlyDone = false;
    const bool late = cell.has (C_M, p) && p > 0 && p < 0x80 && cell.note > 0 && cell.note <= kNoteMax;
    if (! early) v.lateBy = 0.0;

    if (early)
    {
        // note/instrument already handled
    }
    else if (late)
    {
        v.microCell = cell;
        v.microDelay = (long long) (lineSamples() * (p / 128.0)); v.microAt = v.microDelay; v.microNextDelay = -1; v.lateBy = (double) v.microDelay;
    }
    else if (const double gro = (! (edDelay && hasNotePart) && cell.note > 0 && cell.note <= kNoteMax && song->grooveKind != 0
                                       && ! (song->drumLabGroove && cell.instr > 0 && cell.instr <= kMaxInstruments && song->instruments[(size_t) cell.instr - 1].isDrumLab()))   // (its steps follow it themselves: never twice)
                                    ? grooveOffset ((GrooveKind) song->grooveKind, song->grooveAmount, line, ch) : 0.0;
             gro > 0.004 && ! (cell.cmd == 0x3 || cell.cmd == 0x5 || cell.cmd2 == 0x3 || cell.cmd2 == 0x5))
    {
        // GROOVE: this line's notes a little late (as a micro-move would)
        v.microCell = cell;
        v.microDelay = (long long) (lineSamples() * gro); v.microAt = v.microDelay; v.microNextDelay = -1; v.lateBy = (double) v.microDelay;
    }
    else if (edDelay && hasNotePart)
    {
        v.delayTick = (cell.cmd == 0xE ? cell.param : cell.param2) & 15;
        v.delayedCell = cell;
    }
    else
    {
        // (PF-007) a fade with no note to take the sound's place - or one that slides to it: the sound itself ends over it
        if (uint8_t g = 0; cell.note == 0 || cell.note > kNoteMax || cell.cmd == 0x3 || cell.cmd == 0x5 || cell.cmd2 == 0x3 || cell.cmd2 == 0x5 || cell.has (C_G, g))
            fadeSounding (v, ch, fadeSamples (cell, 0.0), cell.note == 0 || cell.note > kNoteMax ? cell.instr : 0);
        setInstrument (v, cell.instr);
        if (cell.note == kNoteOff) releaseVoice (v);
        else if (cell.note > 0 && cell.note <= kNoteMax)
        {
            uint8_t g = 0;
            const bool porta = (cell.cmd == 0x3 || cell.cmd == 0x5 || cell.cmd2 == 0x3 || cell.cmd2 == 0x5);
            const bool glide = cell.has (C_G, g);
            if ((porta || glide) && (v.active || v.synthNote >= 0) && v.instr >= 0)
            {
                const auto& in = song->instruments[(size_t) v.instr];
                v.targetPeriod = periodFor (std::clamp ((int) cell.note + in.transpose, 1, (int) kNoteMax), v.finetune);
                v.note = std::clamp ((int) cell.note + in.transpose, 1, (int) kNoteMax);
                if (glide)
                {
                    v.glideTicks = std::max (1, (int) g);
                    v.glideStep = (v.targetPeriod - v.period) / v.glideTicks;
                }
            }
            else triggerNote (v, cell, ch);
        }
    }

    applyRowCommand (v, cell.cmd, cell.param, cell);
    if (mode == Mode::Stopped) return;
    applyRowCommand (v, cell.cmd2, cell.param2, cell);
    v.outPeriod = v.period;
    v.outVolume = v.volume;
    synthBend (v);
    if (knobSetThisRow) pendingGlide[ch] = 0;
    else if (hasY) pendingGlide[ch] = yp;
}

void Player::dubLine (int ch, const Cell& c)
{
    // a throw open "until the next note" closes at a note without its own !; one open for y lines counts them down
    uint8_t p = 0;
    const bool own = c.has (kCmdDub, p) && (p >> 4) > 0;
    if (throwLines[ch] == -1 && c.note != 0 && ! own) { mixerEngine.setThrow (ch, 0.0f); throwLines[ch] = 0; }
    else if (throwLines[ch] > 0 && --throwLines[ch] == 0) mixerEngine.setThrow (ch, 0.0f);
    const bool ownVerb = c.has (kCmdVerb, p) && (p >> 4) > 0;   // (PF-013: the same for %)
    if (verbLines[ch] == -1 && c.note != 0 && ! ownVerb) { mixerEngine.setThrow (ch, 0.0f, true); verbLines[ch] = 0; }
    else if (verbLines[ch] > 0 && --verbLines[ch] == 0) mixerEngine.setThrow (ch, 0.0f, true);
}

void Player::chopRelease (int ch)
{
    if (ch < 0 || ch >= kMaxTracks || chopPad[ch] < 0) return;
    if (auto* s = rack.at (chopPadInstr[ch])) s->noteOff (choppage::kFirstPadNote + chopPad[ch], chunkPos);
    chopPad[ch] = -1;
    chopPadLines[ch] = 0;
}

void Player::chopLine (int ch)
{
    if (ch >= 0 && ch < kMaxTracks && chopPad[ch] >= 0 && chopPadLines[ch] > 0 && --chopPadLines[ch] == 0) chopRelease (ch);
}

// CHOPPAGE's own commands (the sample-only ones, which mean nothing to a plug-in, put to use):
//   Uxy  hold FX pad x (1-8: STUTTER ROLL REVERSE TAPE STOP HALF-TIME AKAIZE FILT DIVE S950 DROP) for y lines (0: until
//        the next U on the track); U00 lets go
//   9xx  that pad's setting for this press (with the U, or on the pad held): STUTTER / ROLL 00-03 = 1/8 1/16 1/32 1/64,
//        TAPE STOP 00-FF = 0.1-3 s, HALF-TIME 00-04 = 1/2 3/4 2/3 1/4 1/2 TAPE, AKAIZE 00-03 = stretch 1.5 2 3 4,
//        FILT DIVE 00-FF = resonance, S950 DROP 00-FF = 4-15.6 kHz
//   Sxx  play slice xx+1 (00-3F) of the break playing
bool Player::chopCommand (Voice& v, int ch, uint8_t cmd, uint8_t param, const Cell& cell)
{
    if (ch < 0 || ch >= kMaxTracks || ! isSynthVoice (v) || v.instr < 0 || ! song->instruments[(size_t) v.instr].isChoppage()) return false;
    if (cmd != C_U && cmd != C_S && cmd != 0x9) return false;
    auto* s = rack.at (v.instr);
    if (s == nullptr) return true;
    auto setting = [&] (int pad, uint8_t p9)
    {
        int val = 0;
        switch (pad)
        {
            case 0: case 1: case 5: val = std::min ((int) p9, 3) + 1; break;           // a rate / a stretch
            case 4:                 val = std::min ((int) p9, 4) + 1; break;           // a HALF-TIME mode
            case 3: case 6: case 7: val = 1 + (int) p9 * 126 / 255; break;             // a time, a resonance, a rate
            default: return;                                                           // (REVERSE has none)
        }
        s->controller (choppage::kCcPadSetting + pad, val, chunkPos);
    };
    if (cmd == C_S) { s->controller (choppage::kCcPlaySlice, std::min ((int) param, 63), chunkPos); return true; }
    if (cmd == 0x9)
    {
        uint8_t u = 0;
        if (! cell.has (C_U, u) && chopPad[ch] >= 0) setting (chopPad[ch], param);   // (with a U: the U sends it first)
        return true;
    }
    const int x = param >> 4, y = param & 15;
    chopRelease (ch);
    if (x < 1 || x > 8) return true;                       // U00: let go
    uint8_t p9 = 0;
    if (cell.has (0x9, p9)) setting (x - 1, p9);
    s->noteOn (choppage::kFirstPadNote + x - 1, 100, chunkPos);
    markTriggered (v.instr);   // (items 22 + 54)
    chopPad[ch] = x - 1;
    chopPadInstr[ch] = v.instr;
    chopPadLines[ch] = y > 0 ? y : -1;
    return true;
}

void Player::applyRowCommand (Voice& v, uint8_t cmd, uint8_t param, const Cell& cell)
{
    const int x = param >> 4, y = param & 15;
    if (cmd == 0 && param == 0) return;
    const int ch = (int) (&v - voices);
    if (chopCommand (v, ch, cmd, param, cell)) return;
    // !xy DUB THROW: the track into the dub echo (return B) at x/F, for y lines (0: to its next note);
    // !0y: the echo's feedback ridden to y/F (!00: back to its own setting)
    if (cmd == kCmdDub && ch >= 0 && ch < kMaxTracks && song != nullptr)
    {
        if (x > 0) { mixerEngine.setThrow (ch, x / 15.0f); throwLines[ch] = y > 0 ? y : -1; }
        else { mixerEngine.setFeedbackRide (song->mixer, y > 0 ? 0.35f + 0.6f * y / 15.0f : -1.0f); feedbackRidden = y > 0; }
        return;
    }
    // %xy REVERB THROW (PF-013): the track into return A at x/F, for y lines (0: to its next note); %0y nothing yet
    if (cmd == kCmdVerb)
    {
        if (x > 0 && ch >= 0 && ch < kMaxTracks) { mixerEngine.setThrow (ch, x / 15.0f, true); verbLines[ch] = y > 0 ? y : -1; }
        return;
    }
    // automation: the track's knobs, and a plug-in instrument's own knobs / mod wheel
    if (ch >= 0 && ch < kMaxTracks && (cmd == C_V || cmd == C_J))
    {
        const int k = cmd == C_V ? 0 : 1;
        setLane (trackLanes[ch][k], param / 255.0f, rowGlide, 0, ch, k);
        return;
    }
    if (isSynthVoice (v) && (cmd == C_L || cmd == C_Q || cmd == C_H || cmd == C_W || cmd == C_O))
    {
        if (cmd == C_O) { if (auto* s = rack.at (v.instr)) s->controller (1, param >> 1, chunkPos); return; }
        const int k = cmd == C_L ? 0 : cmd == C_Q ? 1 : cmd == C_H ? 2 : 3;
        if (ch >= 0 && ch < kMaxTracks) setLane (instLanes[v.instr][k], param / 255.0f, rowGlide, 1, v.instr, k);
        return;
    }
    switch (cmd)
    {
        case 0x3: if (param) v.portaSpeed = param; break;
        case 0x4: if (x) v.vibSpeed = (uint8_t) x; if (y) v.vibDepth = (uint8_t) y; break;
        case 0x7: if (x) v.tremSpeed = (uint8_t) x; if (y) v.tremDepth = (uint8_t) y; break;
        case 0x8: v.pan = param; break;
        case 0xB: jumpPos = param; break;
        case 0xC:
            if (! song->noteTimingLegacy && v.delayTick >= 0 && cell.note > 0 && cell.note <= kNoteMax) break;   // (NEW-103: the delayed note's own, not the one before it's)
            if (v.microDelay >= 0 && cell.note > 0 && cell.note <= kNoteMax && v.microCell.note == cell.note && lateLevels()) break;   // (NEW-105: the same for one GROOVE or Mxx makes late)
            v.volume = std::min ((int) param, 64); break;
        case 0xD: breakLine = x * 10 + y; break;
        case 0xE:
            switch (x)
            {
                case 0x0: ledOn = (y == 0); break;
                case 0x1: v.period = std::max (kMinPeriod, v.period - y); break;
                case 0x2: v.period = std::min (kMaxPeriod, v.period + y); break;
                case 0x4: v.vibWave = (uint8_t) y; break;
                case 0x5: v.finetune = y > 7 ? y - 16 : y; break;
                case 0x6:
                    if (y == 0) v.loopRow = line;
                    else if (v.loopCount == 0) { v.loopCount = y; loopJumpLine = v.loopRow; }
                    else if (--v.loopCount > 0) loopJumpLine = v.loopRow;
                    break;
                case 0x7: v.tremWave = (uint8_t) y; break;
                case 0x8: v.pan = y * 17; break;
                case 0xA: v.volume = std::min (64, v.volume + y); break;
                case 0xB: v.volume = std::max (0, v.volume - y); break;
                case 0xC: if (y == 0) { v.volume = 0; cutLayers (v); } break;
                case 0xE: rowDelay = y; break;
                default: break;
            }
            break;
        case 0xF:
            if (param == 0) { stop(); ++songWraps; return; }
            if (param < 0x20) speed = param; else tempo = param;
            break;
        default: break;
    }

    if (cmd < 16) return;
    if (cmd == C_H || cmd == C_L || cmd == C_W)
    {
        v.fltType = (int) (cmd == C_H ? FilterType::HighPass : cmd == C_L ? FilterType::LowPass : FilterType::BandPass);
        v.fltCutoff = cutoffFromParam (param);
    }
    else if (cmd == C_Q) { v.fltRes = param / 255.0f; if (v.fltType < 0 && v.instr >= 0 && song->instruments[(size_t) v.instr].filter == FilterType::Off) { v.fltType = (int) FilterType::LowPass; v.fltCutoff = 20000.0f; } }
    else if (cmd == C_N) v.gateTicks = param ? param : -1;
    else if (cmd == C_O) v.drive = param / 255.0f;
    else if (cmd == C_Z) v.crushBits = (param > 0 && param < 16) ? param : 0;
    else if (cmd == C_T) v.pitchMul = std::pow (2.0, ((int) param - 128) / 1200.0);
    else if (cmd == C_R) { v.rollEvery = std::max (1, x); v.rollVolStep = y == 0 || y == 8 ? 0 : y < 8 ? -y * 4 : (y - 8) * 4; }
    else if (cmd == C_U && cell.note == 0) v.reverse = (param & 1) != 0;   // flip a note that's already playing
    else if (cmd == C_X)
    {
        const int amt = y;
        const int r = amt ? (int) (nextRandom() % (uint32_t) (amt * 2 + 1)) - amt : 0;
        if (x == 1) v.volume = std::clamp (v.volume + r * 4, 0, 64);
        else if (x == 2) v.pan = std::clamp (128 + r * 16, 0, 255);
    }
}

double Player::vibratoDelta (uint8_t pos, uint8_t depth, uint8_t wave, int shift) const
{
    const int idx = pos & 31;
    int val = 0;
    switch (wave & 3)
    {
        case 0: val = kSine[idx]; break;
        case 1: val = (pos & 32) ? 255 - idx * 8 : idx * 8; break;
        default: val = 255; break;
    }
    double d = (double) (val * depth >> shift);
    return (pos & 32) ? -d : d;
}

void Player::tickCommand (Voice& v, uint8_t cmd, uint8_t param, double& vib, int& trem, int& arp)
{
    const int x = param >> 4, y = param & 15;
    auto volSlide = [&] { if (x) v.volume = std::min (64, v.volume + x); else v.volume = std::max (0, v.volume - y); };
    auto porta = [&]
    {
        if (v.targetPeriod <= 0) return;
        if (v.period < v.targetPeriod) v.period = std::min (v.targetPeriod, v.period + v.portaSpeed);
        else                           v.period = std::max (v.targetPeriod, v.period - v.portaSpeed);
    };
    switch (cmd)
    {
        case 0x0: if (param && ! v.chordLine) arp = (tick % 3 == 1) ? x : (tick % 3 == 2 ? y : 0); break;   // (CHORD: held instead)
        case 0x1: v.period = std::max (kMinPeriod, v.period - param); break;
        case 0x2: v.period = std::min (kMaxPeriod, v.period + param); break;
        case 0x3: porta(); break;
        case 0x4: vib = vibratoDelta (v.vibPos, v.vibDepth, v.vibWave, 7); v.vibPos = (uint8_t) ((v.vibPos + v.vibSpeed) & 63); break;
        case 0x5: porta(); volSlide(); break;
        case 0x6: vib = vibratoDelta (v.vibPos, v.vibDepth, v.vibWave, 7); v.vibPos = (uint8_t) ((v.vibPos + v.vibSpeed) & 63); volSlide(); break;
        case 0x7: trem = (int) vibratoDelta (v.tremPos, v.tremDepth, v.tremWave, 6); v.tremPos = (uint8_t) ((v.tremPos + v.tremSpeed) & 63); break;
        case 0xA: volSlide(); break;
        case 0xE:
            if (x == 0x9 && y > 0 && tick % y == 0 && v.synthNote >= 0) synthRetrigger (v, 0);
            if (x == 0x9 && y > 0 && tick % y == 0 && v.instr >= 0 && ! faded (v) && song->instruments[(size_t) v.instr].hasData()) { repeatTail (v); v.pos = v.regionStart > 0 ? v.regionStart : 0; v.active = true; v.endGuardGain = 1.0f; startLayers (v); }
            if (x == 0xC && tick == y) { v.volume = 0; synthRelease (v); cutLayers (v); }
            break;
        default: break;
    }
}

void Player::tickEffects (int ch)
{
    Voice& v = voices[ch];

    if (v.delayTick >= 0 && tick == v.delayTick)
    {
        v.delayTick = -1;
        Cell c = v.delayedCell; c.cmd = 0; c.param = 0;
        if (! song->noteTimingLegacy && v.delayedCell.cmd == 0xC) { c.cmd = 0xC; c.param = v.delayedCell.param; }   // (NEW-103: its Cxx, for a plug-in's velocity too)
        v.lateBy = samplesPerTick() * tick;
        if (c.note == 0 || c.note > kNoteMax) fadeSounding (v, ch, fadeSamples (v.delayedCell, v.lateBy), c.instr);   // (PF-007: with the delayed note, not before)
        setInstrument (v, c.instr);
        if (c.note == kNoteOff) releaseVoice (v);
        else if (c.note > 0)
        {
            chordSource = &v.delayedCell; triggerNote (v, c, ch); chordSource = nullptr;
            if (uint8_t vol = 0; ! song->noteTimingLegacy && v.delayedCell.has (0xC, vol)) v.volume = std::min ((int) vol, 64);
        }
    }

    double vib = 0; int trem = 0; int arpSemis = 0;
    tickCommand (v, v.cmd, v.param, vib, trem, arpSemis);
    tickCommand (v, v.cmd2, v.param2, vib, trem, arpSemis);

    // G: glide to the new note over N ticks
    if (v.glideTicks > 0)
    {
        v.period = std::clamp (v.period + v.glideStep, kMinPeriod, kMaxPeriod);
        if (--v.glideTicks == 0) v.period = v.targetPeriod;
    }
    // N: release after N ticks
    if (v.gateTicks > 0 && --v.gateTicks == 0) { releaseVoice (v); v.gateTicks = -1; }
    // R: roll / retrigger
    if (v.rollEvery > 0 && tick > 0 && tick % v.rollEvery == 0 && v.synthNote >= 0)
        synthRetrigger (v, v.rollVolStep * 2);
    if (v.rollEvery > 0 && tick > 0 && tick % v.rollEvery == 0 && v.instr >= 0 && ! faded (v) && song->instruments[(size_t) v.instr].hasData())
    {
        repeatTail (v);
        const auto& ri = song->instruments[(size_t) v.instr];
        v.pos = v.reverse ? (v.regionEnd > 0 ? v.regionEnd : (double) ri.rangeEnd()) - 1.0 : (v.regionStart > 0 ? v.regionStart : (double) ri.rangeStart());
        v.volume = std::clamp (v.volume + v.rollVolStep, 0, 64);
        v.active = true;
        startShaping (v);
        startLayers (v);
    }

    v.outPeriod = std::clamp (v.period + vib, kMinPeriod, kMaxPeriod);
    if (arpSemis) v.outPeriod = std::max (kMinPeriod, v.period * std::pow (2.0, -arpSemis / 12.0));
    v.outVolume = std::clamp (v.volume + trem, 0, 64);
    synthBend (v);
}

void Player::setLineLoop (int b, int from, int to)
{
    if (b < 0 || song == nullptr || b >= (int) song->blocks.size()) { lpBlock = -1; return; }
    const int lines = song->blocks[(size_t) b].lines;
    lpFrom = std::clamp (std::min (from, to), 0, lines - 1);
    lpTo = std::clamp (std::max (from, to), 0, lines - 1);
    lpBlock = b;
}

int Player::nextSongPos (int prev, int wanted)
{
    const int seqLen = (int) song->sequence.size();
    if (songLoopFrom < 0 || songLoopFrom >= seqLen) return wanted;
    const int to = std::min (songLoopTo, seqLen - 1);
    const bool wasInside = prev >= songLoopFrom && prev <= to;
    const bool staysInside = wanted >= songLoopFrom && wanted <= to;
    if (wasInside && staysInside) return wanted;
    return songLoopFrom;   // end of the loop, or outside it: go (back) to its start
}

void Player::advanceLine()
{
    if (rowDelay > 0) { rowDelayCount = rowDelay; rowDelay = 0; }
    if (rowDelayCount > 0) { --rowDelayCount; firstTickOfRow = false; return; }
    firstTickOfRow = true;

    const int lines = song->blocks[(size_t) block].lines;
    const int seqLen = (int) song->sequence.size();

    // LIVE MODE: a launched block takes over on the line it's due (it then loops, as a played block does)
    if (queued >= 0)
    {
        const int next = line + 1;
        if (queueQuant <= 0 || next >= lines || next % queueQuant == 0)
        {
            block = song->safeBlock (queued);
            queued = -1;
            line = 0;
            if (mode == Mode::Song) setMode (Mode::Block);
            breakLine = jumpPos = loopJumpLine = -1;
            uiSeqPos = seqPos; uiBlock = block; uiLine = line;
            return;
        }
    }

    // (items 16 + 50, D11) a song position waiting: now, or where the block playing ends - its last line, a Dxx / Bxx ending it
    // early, the end of a marked line loop (an E6x loop going round isn't an end). The song goes on from its top
    if (uint64_t w = cuedJump.load (std::memory_order_acquire); (w & kJumpWaits) != 0 && mode == Mode::Song)
    {
        const auto cj = unpackJump (w);
        if (cj.pos >= seqLen || song->sequence[(size_t) cj.pos] != cj.block)
            cuedJump.compare_exchange_strong (w, 0, std::memory_order_acq_rel);   // (the arrangement changed under it: called off)
        else if (const bool loopEnd = inLineLoop() && loopJumpLine < 0 && line >= std::min (lpTo, lines - 1),
                            blockEnd = loopJumpLine < 0 && (jumpPos >= 0 || breakLine >= 0 || line + 1 >= lines);
                 (cj.now || loopEnd || (blockEnd && ! inLineLoop())) && cuedJump.compare_exchange_strong (w, 0, std::memory_order_acq_rel))
        {
            seqPos = cj.pos;
            block = song->safeBlock (song->sequence[(size_t) seqPos]);
            line = 0;
            for (auto& v : voices) if (v.earlyDone) v.earlyDone = false;   // (as a jump: an early note belongs to the line it was meant for)
            breakLine = jumpPos = loopJumpLine = -1;
            uiSeqPos = seqPos; uiBlock = block; uiLine = line;
            return;
        }
    }

    if (inLineLoop() && loopJumpLine < 0)
    {
        // the marked loop wins over block ends and pattern jumps
        line = line >= std::min (lpTo, lines - 1) ? lpFrom : line + 1;
        breakLine = jumpPos = -1;
        uiSeqPos = seqPos; uiBlock = block; uiLine = line;
        return;
    }
    if (loopJumpLine >= 0)
    {
        line = std::clamp (loopJumpLine, 0, lines - 1);
    }
    else if (jumpPos >= 0 || breakLine >= 0)
    {
        if (mode == Mode::Song)
        {
            const int prev = seqPos;
            seqPos = jumpPos >= 0 ? jumpPos : seqPos + 1;
            if (seqPos >= seqLen || seqPos < 0) seqPos = 0;
            if (seqPos <= prev && songLoopFrom < 0) ++songWraps;
            seqPos = nextSongPos (prev, seqPos);
            block = song->safeBlock (song->sequence[(size_t) seqPos]);
        }
        line = breakLine >= 0 ? std::clamp (breakLine, 0, song->blocks[(size_t) block].lines - 1) : 0;
    }
    else if (++line >= lines)
    {
        line = 0;
        if (mode == Mode::Song)
        {
            const int prev = seqPos;
            if (++seqPos >= seqLen) { seqPos = 0; if (songLoopFrom < 0) ++songWraps; }
            seqPos = nextSongPos (prev, seqPos);
            block = song->safeBlock (song->sequence[(size_t) seqPos]);
        }
    }
    // an early-scheduled note only counts for the line it was meant for
    if (loopJumpLine >= 0 || jumpPos >= 0 || breakLine >= 0)
        for (auto& v : voices) if (v.earlyDone) { v.earlyDone = false; }
    breakLine = jumpPos = loopJumpLine = -1;
    uiSeqPos = seqPos; uiBlock = block; uiLine = line;
}

// ---------------------------------------------------------------------------
// ---- (PB-008, checkpoint 6) NATURAL-TERMINATION GUARD - a study, off unless a study tool sets it (setEndGuardStudy).
// A one-shot that stops while its data is away from zero ends on a step. DSP-Lab round 13 (product test 07 section 3):
// a raised-cosine gain over the last G ms of OUTPUT time (source frames shrink as the pitch rises: -11 dB left at C-5,
// against -38 dB in output time), armed at the note's first sample only when the end's value or slope is above the
// 'edge' thresholds (-60 dBFS value, or a -40 dBFS step a sample), at most a quarter of the note's played length, never
// on a loop. A voice gain after the sample's quantisation, like Paula's volume: the sample data is never touched.
// Forward ends at END (or a slice's end), reverse at START. Heritage models (all but CLEAN) only if asked.
float Player::endGuardGain (Voice& v, const Instrument& in, double p0, double inc, double begin, double end, bool looped)
{
    if (v.endGuard < 0)
    {
        v.endGuard = 0; v.endGuardGain = 1.0f;
        if (looped || inc <= 0.0 || (options.model != PaulaOptions::Model::Clean && ! endGuardHeritage)) return 1.0f;
        if (v.regionStart >= 0 && v.regionEnd > v.regionStart && ! endGuardRegions) return 1.0f;   // (round 15: region ends only when switched on)
        const int last = (int) in.data.size() - 1;
        if (last < 1) return 1.0f;
        const int e  = v.reverse ? std::clamp ((int) std::floor (begin), 0, last) : std::clamp ((int) std::ceil (end) - 1, 0, last);
        const int e2 = v.reverse ? std::min (e + 1, last) : std::max (e - 1, 0);
        auto edge = [&] (const std::vector<int16_t>& x)
        {
            if ((int) x.size() <= std::max (e, e2)) return false;
            return std::abs ((int) x[(size_t) e]) > 33 || std::abs ((int) x[(size_t) e] - (int) x[(size_t) e2]) > 328;   // (-60 dBFS, -40 dBFS)
        };
        if (! edge (in.data) && ! (in.isStereo() && edge (in.dataR))) return 1.0f;
        const double toEnd = std::max (1.0, (v.reverse ? p0 - begin : end - p0) / inc);   // the note's played length, in output samples
        const double G = sampleRate * endGuardMs / 1000.0;
        if (endGuardShortRule == 1 && toEnd < 4.0 * G) return 1.0f;   // (round 14's rule: a note under 4 G is left as it is)
        v.endGuardLen = std::max (1, (int) std::lround (endGuardShortRule == 1 ? G : std::min (G, 0.25 * toEnd)));
        v.endGuard = 1;
        ++endGuardsArmed;
    }
    if (v.endGuard != 1) return 1.0f;
    const double left = (v.reverse ? p0 - begin : end - p0) / inc;   // output samples to the end, at the pitch of now
    if (left < (double) v.endGuardLen)
    {
        const float x = (float) std::max (0.0, left / (double) v.endGuardLen);
        // (never back up: a pitch that falls inside the guard does not raise it again)
        v.endGuardGain = std::min (v.endGuardGain, 0.5f - 0.5f * std::cos (3.14159265f * x));
    }
    return v.endGuardGain;
}

// ---- (PB-008, checkpoint 6) the "flam" at break slice points - a study option (setTailStudyOptions). A release that
// starts at a slice point carries the first milliseconds of the outgoing sample's NEXT hit. The outgoing sample's data
// is known, so the release can end just before a sharp onset that it would otherwise play: a rise to 4 times the level
// of the millisecond before the cut and at least -30 dBFS. Never shorter than 0.5 ms; nothing is looked at past 5 ms.
// No latency: it reads data that is already there.
int Player::onsetLimitedFade (const Voice& v, int fadeLen) const
{
    if (song == nullptr || v.instr < 0) return fadeLen;
    const auto& in = song->instruments[(size_t) v.instr];
    const auto& d = in.data;
    const int last = (int) d.size() - 1;
    if (last < 1) return fadeLen;
    const double inc = kPaulaClock / std::max (kMinPeriod, v.outPeriod) / sampleRate * rateFactor (in) * v.pitchMul * v.tblPitch * lanePitch (v.instr);
    const double dir = v.reverse ? -1.0 : 1.0;
    const int ms = std::max (1, (int) std::lround (sampleRate * 0.001));
    auto at = [&] (double p) -> int
    {
        const int i = std::clamp ((int) std::floor (p), 0, last);
        int a = std::abs ((int) d[(size_t) i]);
        if (in.isStereo() && (int) in.dataR.size() > i) a = std::max (a, std::abs ((int) in.dataR[(size_t) i]));
        return a;
    };
    int pre = 0;
    for (int k = 1; k <= ms; ++k) pre = std::max (pre, at (v.pos - dir * inc * k));
    const int threshold = std::max (4 * pre, 983);   // (-30 dBFS)
    const int scan = std::min (fadeLen, 5 * ms), shortest = std::max (1, ms / 2);
    for (int k = 0; k < scan; ++k)
    {
        const double p = v.pos + dir * inc * k;
        if (p < 0.0 || p > (double) last) break;
        if (at (p) > threshold) return std::min (fadeLen, std::max (shortest, k));
    }
    return fadeLen;
}

void Player::renderVoice (Voice& v, double inc, float& outL, float& outR, int ch)
{
    outL = outR = 0.0f;
    if (! v.active || v.instr < 0 || song == nullptr) return;
    const auto& in = layerIn != nullptr ? *layerIn : song->instruments[(size_t) v.instr];
    const auto& d = in.data;
    if (d.empty()) { v.active = false; return; }
    const bool stereo = in.isStereo();
    const auto& dr = stereo ? in.dataR : in.data;
    const int last = (int) d.size() - 1;
    const bool straight = in.asRecorded;   // (PW08 AS RECORDED: the machine's voice character is already in the sample - read straight)
    const int drop = straight ? 0 : options.dropBits();

    // playback window: a slice/selection region, or the instrument's loop
    // START / END: the part that plays; a loop is cut at END
    const double rs = in.rangeStart(), re = in.rangeEnd();
    int loopAt = in.loopStart, loopFor = in.loopLength;
    if (laneMoves != nullptr && v.instr >= 0 && v.instr < kLaneMoves && in.isLooped() && (laneLoop[v.instr][0] != 0.0f || laneLoop[v.instr][1] != 0.0f))   // (item 34)
    {
        const int len = (int) in.data.size(); loopAt = std::clamp (loopAt + (int) std::lround (laneLoop[v.instr][0] * (float) len), 0, std::max (0, len - 32)); loopFor = std::clamp (loopFor + (int) std::lround (laneLoop[v.instr][1] * (float) len), std::min (32, len), std::max (1, len - loopAt));
    }
    bool looped = in.isLooped() && loopAt < re - 4;
    double loopStart = looped ? std::max ((double) loopAt, rs) : 0.0;
    double end = looped ? std::min ((double) (loopAt + loopFor), re) : re;
    double begin = rs;
    if (v.regionStart >= 0 && v.regionEnd > v.regionStart)
    {
        begin = v.regionStart;
        end = std::min ((double) d.size(), v.regionEnd);
        looped = v.regionLoop;
        loopStart = begin;
    }
    const double loopLen = end - loopStart;
    const bool ping = looped && in.pingPong && v.regionStart < 0 && loopLen >= 2.0;
    // (PB-008 natural-termination guard study: with endGuardMs 0, the default and what the app runs, guardG stays 1 and
    // is never applied)
    const float guardG = endGuardMs > 0.0 && cutOn (v.instr) ? endGuardGain (v, in, v.pos, inc, begin, end, looped) : 1.0f;
    v.sounded = true;

    auto conv = [drop] (int s) -> float
    {
        if (drop > 0) s = (s >> drop) * (1 << drop);   // 8-bit Paula / 12-bit S950
        return (float) s / 32768.0f;
    };

    float L = 0.0f, R = 0.0f;
    if (options.usesBlep() && ch >= 0 && ch < kVoices && ! straight)
    {
        // Paula's staircase as band-limited steps: each change of level at its exact time
        // (on the 55.4 kHz grid below volume 64, as a real Paula does), nothing folding back
        float g = (float) v.outVolume / 64.0f * voiceVol (v.instr, in) / 64.0f * (float) std::clamp (v.tblVol + v.tblTrem, 0, 64) / 64.0f;
        g *= voiceOut (v.instr);   // (item 29: OUT - here when the instrument has no bus of its own; 1 as before)
    if (layerIn == nullptr && in.layers != nullptr) g *= breakGl[v.instr].at (chunkPos);   // (PW.20: the break beside its layers)
        if (guardG != 1.0f) g *= guardG;
        if (v.fadeOut > 0)
        {
            g *= fadeGain (v);
            if (--v.fadeOut == 0) v.active = false;
        }
        auto& bc = blepBank != nullptr ? *blepBank : blepCh[ch];
        const double t0 = blepClock;
        bc.begin ((long long) t0 + 1);
        const bool snap = options.snapsVolume() && g * 64.0f < 63.5f;
        const double grid = sampleRate / kPaulaDacRate;
        auto when = [&] (double tau)
        {
            const double t = t0 + tau;
            return snap ? std::ceil (t / grid - 1e-9) * grid : t;
        };
        auto level = [&] (double pos, double tau)
        {
            const size_t idx = (size_t) std::clamp ((int) std::floor (pos), 0, last);
            const float l = conv (d[idx]) * g;
            bc.set (blepTable, when (tau), l, stereo ? conv (dr[idx]) * g : l);
        };
        if (! v.active) bc.set (blepTable, when (0.0), 0.0f, 0.0f);   // (faded out)
        else if (v.reverse)
        {
            level (v.pos, 0.0);
            v.pos -= inc;
            if (v.pingBack && v.pos < loopStart)
            {
                v.pos = std::min (end - 1.0, loopStart + (loopStart - v.pos));
                v.reverse = v.pingBack = false;
            }
            else if (v.pos < begin) { if (looped && loopLen >= 4) v.pos = end - 1.0; else { v.active = false; bc.set (blepTable, when (1.0), 0.0f, 0.0f); } }
        }
        else
        {
            level (v.pos, 0.0);   // (a new note, or the volume changed)
            double p = v.pos, remaining = inc;
            int guard = 0;
            while (remaining > 1e-12 && guard++ < 4096)
            {
                const double fl = std::floor (p);
                const double step = std::min (fl + 1.0 - p, remaining);
                p += step; remaining -= step;
                const double tau = (inc - remaining) / inc;
                if (p >= end)
                {
                    if (! looped || loopLen < 1.0) { v.active = false; bc.set (blepTable, when (tau), 0.0f, 0.0f); break; }
                    if (in.pingPong && v.regionStart < 0 && loopLen >= 2.0)
                    {
                        p = std::max (loopStart, end - 1.0 - (p - end));
                        v.reverse = v.pingBack = true;
                        level (p, tau);
                        break;
                    }
                    while (p >= end) p -= loopLen;
                }
                if (step > 0.0 && p == std::floor (p)) level (p, tau);   // crossed into the next sample
            }
            v.pos = p;
        }
        bc.out (outL, outR);
        return;
    }
    if (v.reverse)
    {
        // backwards: step down through the sample, stop at the start
        const size_t idx = (size_t) std::clamp ((int) std::floor (v.pos), 0, last);
        L = conv (d[idx]);
        R = stereo ? conv (dr[idx]) : L;
        v.pos -= inc;
        if (v.pingBack && v.pos < loopStart)
        {
            // ping-pong: bounce off the loop start and go forwards again
            v.pos = std::min (end - 1.0, loopStart + (loopStart - v.pos));
            v.reverse = v.pingBack = false;
        }
        else if (v.pos < begin) { if (looped && loopLen >= 4) v.pos = end - 1.0; else v.active = false; }
    }
    else
    {
        bool bounced = false;
        auto wrap = [&] (double& p) -> bool
        {
            if (p < end) return true;
            if (! looped || loopLen < 1.0) return false;
            if (ping)
            {
                // ping-pong: bounce off the loop end and play backwards
                p = std::max (loopStart, end - 1.0 - (p - end));
                v.reverse = v.pingBack = true;
                bounced = true;
                return true;
            }
            while (p >= end) p -= loopLen;
            return true;
        };
        if (options.stepped() && ! straight)
        {
            // Integrate the stepped (sample-and-hold) waveform across this output
            // sample: keeps Paula's stepped character but tames host-rate aliasing.
            double remaining = inc, accL = 0.0, accR = 0.0, p = v.pos;
            bool alive = true;
            int guard = 0;
            while (remaining > 1e-12 && guard++ < 4096)
            {
                const double fl = std::floor (p);
                const double step = std::min (fl + 1.0 - p, remaining);
                const size_t idx = (size_t) std::clamp ((int) fl, 0, last);
                accL += conv (d[idx]) * step;
                if (stereo) accR += conv (dr[idx]) * step;
                p += step; remaining -= step;
                if (! wrap (p)) { alive = false; break; }
                if (bounced) break;
            }
            const double used = std::max (1e-9, inc - remaining);   // less than inc if a ping-pong bounce cut it short
            L = (float) (accL / used);
            R = stereo ? (float) (accR / used) : L;
            v.pos = p;
            if (! alive) v.active = false;
        }
        else
        {
            const int i = std::clamp ((int) v.pos, 0, last);
            const float frac = (float) (v.pos - std::floor (v.pos));
            int n = i + 1;
            if (n >= (int) end) n = looped ? (int) loopStart : i;
            n = std::clamp (n, 0, last);
            const float a = conv (d[(size_t) i]), b = conv (d[(size_t) n]);
            L = a + (b - a) * frac;
            if (stereo)
            {
                const float ar = conv (dr[(size_t) i]), br = conv (dr[(size_t) n]);
                R = ar + (br - ar) * frac;
            }
            else R = L;
            v.pos += inc;
            if (! wrap (v.pos)) v.active = false;
        }
    }
    // note volume (Cxx, slides, tremolo) times the instrument's level
    float g = (float) v.outVolume / 64.0f * voiceVol (v.instr, in) / 64.0f * (float) std::clamp (v.tblVol + v.tblTrem, 0, 64) / 64.0f;
    g *= voiceOut (v.instr);   // (item 29: OUT - here when the instrument has no bus of its own; 1 as before)
    if (layerIn == nullptr && in.layers != nullptr) g *= breakGl[v.instr].at (chunkPos);   // (PW.20: the break beside its layers)
    if (guardG != 1.0f) g *= guardG;
    if (v.fadeOut > 0)
    {
        g *= fadeGain (v);
        if (--v.fadeOut == 0) v.active = false;
    }
    outL = L * g;
    outR = R * g;
}

void Player::render (float* left, float* right, int numSamples)
{
    if (const int want = antiClickWanted(); want != antiClickOn) { antiClickOn = want; setAntiClickProposal (want != 0, want); }   // (PB-008: the song's setting)
    // in blocks the mixer can take
    for (int done = 0; done < numSamples;)
    {
        const int n = std::min (numSamples - done, MixerEngine::kMaxBlock);
        cv.base = done;
        masterPkL = masterPkR = 0.0f;
        renderChunk (left + done, right + done, n);
        stampActivity (clockTotal);                         // (items 22 + 54: what each instrument did in this chunk)
        clockTotal += n;                                    // (item 55, VDC: the sample clock)
        live.process (left + done, right + done, n, (double) uiTempo.load());   // (LIVE MODE's held effects: a pass-through when none)
        stampMeters (clockTotal - n, left + done, right + done, n);   // (stages 10 / 11: the shared meters, after everything)
        done += n;
    }
    clockPublished.store (clockTotal, std::memory_order_release);   // (item 55, VDC)
    publishTailStats();   // (DSP-Lab round 15: seven relaxed stores a block, for Diagnostics)
    // (NEW-032, approved at the Checkpoint 12 review) each voice's table source and row for the TABLE page, as relaxed atomics:
    // the page reads these, never the voices
    for (int i = 0; i < kVoices; ++i)
    {
        uiTblSource[i].store (voices[i].tblInstr, std::memory_order_relaxed);
        uiTblRow[i].store (voices[i].tblInstr >= 0 ? voices[i].tblRow : -1, std::memory_order_relaxed);
    }
}

void Player::outputStage (float& L, float& R, bool led)
{
    masterPkL = std::max (masterPkL, std::abs (L)); masterPkR = std::max (masterPkR, std::abs (R));   // (PW.8 review E02: the master as it leaves its fader)
    if (akStages > 0)
    {
        for (int k = 0; k < akStages; ++k) { L = akL[k].process (L); R = akR[k].process (R); }
        L = hpL.hp (L);
        R = hpR.hp (R);
    }
    else if (options.model != PaulaOptions::Model::Clean)
    {
        L = hpL.hp (lpL.process (L));
        R = hpR.hp (lpR.process (R));
    }
    if (led && ! options.isAkai())
    {
        L = ledL.process (L);
        R = ledR.process (R);
    }
    const float g = options.studyGain;   // (PW.4 C04: the tools' level only - MONITOR is the processor's; 1 in the app)
    L *= g; R *= g;
    // a safety limiter (eight loud tracks at full level): instant down, back up over ~150 ms
    const float pk = std::max (std::abs (L), std::abs (R));
    const float want = pk > 0.9f ? 0.9f / pk : 1.0f;
    if (want < limGain) { limGain = want; limHold = limHoldLen; }
    else if (limHold > 0) --limHold;
    else limGain += (want - limGain) * limRelease;
    L = softClip (L * limGain);
    R = softClip (R * limGain);
}

void Player::alignInstruments (int nt)
{
    // plug-in delay compensation for what the instruments play: each plug-in instrument's own latency, plus its own
    // inserts' (any instrument with a chain). Everything the instruments play waits for the latest of them - the plain
    // samples by sampleDelay, each instrument by its pad - so they all line up whichever track they play on (an
    // instrument moves to the track of its latest note, and its first note would be late otherwise). The mixer then
    // lines the tracks' own inserts up from there.
    int late = 0;
    int over = 0, overWorst = 0;   // (PR-AUD-008: a synth or an instrument's inserts later than an instrument can be delayed)
    for (int ins = 0; ins < kMaxInstruments; ++ins)
    {
        instLate[ins] = 0;
        if (song == nullptr) continue;
        const auto& in = song->instruments[(size_t) ins];
        auto* s = rack.at (ins);
        const bool synth = s != nullptr && ! in.isMidiOut() && instrumentIsOn (ins);
        if (! synth && ! instChain[ins]) continue;
        // (PW.20: layerLate - its break waits for a layer that comes before the hit)
        const int said = synth ? std::max (0, s->latency()) : 0;
        int l = std::min (said + layerLate[ins], MixerEngine::kMaxSlotDelay);
        if (instChain[ins] && ! skipInstrumentFx)
        {
            l += mixerEngine.instrumentLatency (song->mixer, ins);
            for (int k = 0; k < kInstInserts && ins < kMixInstruments; ++k)
                if (const int r = mixerEngine.slotLatencyReported (instrumentSlot (ins, k)); r > MixerEngine::kMaxSlotDelay) { ++over; overWorst = std::max (overWorst, r); }
        }
        if (said > MixerEngine::kMaxSlotDelay || l > MixerEngine::kMaxSlotDelay) { ++over; overWorst = std::max ({ overWorst, said, l }); }
        instLate[ins] = std::min (l, MixerEngine::kMaxSlotDelay);
        late = std::max (late, instLate[ins]);
    }
    (void) nt;
    mixerEngine.instOverLimit.store (over, std::memory_order_relaxed);
    mixerEngine.instOverWorst.store (overWorst, std::memory_order_relaxed);
    for (int t = 0; t < kMaxTracks; ++t) { sampleDelay[t] = late; mixerEngine.setInputLatency (t, late); }
    for (int ins = 0; ins < kMaxInstruments; ++ins) instPad[ins] = late - instLate[ins];
    uiInstLate.store (late, std::memory_order_relaxed);   // (D16: what keys played straight out (DIRECT) still wait for)
}

// (item 34) the tick just run, for an instrument that follows it (DRUM LAB): `remain` - how far into it this sample is (a part of a sample, 0 or less)
void Player::tickSynths()
{
    if (mode == Mode::Stopped) return;
    SongTick t; t.offset = chunkPos; t.tick = rowTicks - 1; t.speed = std::max (1, speed); t.samplesPerTick = samplesPerTick(); t.remain = tickRemain - t.samplesPerTick; t.tempo = tempo; t.tempoOverride = tempoOverride; t.line = songLine;
    for (int i = 0; i < kMaxInstruments; ++i) if (auto* s = rack.at (i)) s->songTick (t);
}

void Player::updateSynths (int numSamples)
{
    (void) numSamples;
    if (song == nullptr) return;
    // settings, which instrument sends each device's clock, latencies
    int lead = 0;
    for (int i = 0; i < kMaxInstruments; ++i)
    {
        clockOwner[i] = false;
        auto* s = rack.at (i);
        if (s == nullptr) continue;
        const auto& in = song->instruments[(size_t) i];
        s->update (in);
        s->updateSong (*song);
        s->playerOptions (options);   // (item 34)
        s->blockClock (clockTotal);
        if (in.isMidiOut())
        {
            lead = std::max (lead, -in.midiDelayMs);
            if (in.midiClock)
            {
                bool first = true;
                for (int j = 0; j < i && first; ++j)
                {
                    const auto& o = song->instruments[(size_t) j];
                    if (rack.at (j) != nullptr && o.isMidiOut() && o.midiClock && o.midiDevice == in.midiDevice) first = false;
                }
                clockOwner[i] = first;
            }
        }
    }
    // (the instruments' latencies: alignInstruments, once their inserts are known)
    mixerEngine.setExtraDelay ((int) std::lround (lead * sampleRate / 1000.0));
}

void Player::stampPosition (int64_t clock, int seq, int blk, int ln, bool playing)
{
    // (item 55, VDC) one writer at a time: the audio thread, or a call under the processor's lock (which the audio thread also holds)
    const uint64_t n = posCount.load (std::memory_order_relaxed);
    auto& e = posRing[n % (uint64_t) kPosRing];
    e.seq.store (2 * n + 1, std::memory_order_relaxed);      // (odd: being written)
    std::atomic_thread_fence (std::memory_order_release);
    e.clock.store (clock, std::memory_order_relaxed);
    e.seqPos.store (seq, std::memory_order_relaxed); e.block.store (blk, std::memory_order_relaxed); e.line.store (ln, std::memory_order_relaxed);
    e.playing.store (playing ? 1 : 0, std::memory_order_relaxed);
    e.seq.store (2 * n + 2, std::memory_order_release);
    posCount.store (n + 1, std::memory_order_release);
}

void Player::stampMeters (int64_t clock, const float* L, const float* R, int n)
{
    // (stages 10 / 11) one writer: the audio thread. Each value with how far before the output it was measured - a track's output waits for
    // the groups, returns and master after it; its input also for its own inserts and the tracks' lining up; a group's for what follows it
    // (PW.8 review E02) the MASTER's value: after its fader, as every other strip's - before the machine's output stage (the model's filter
    // and the safety limiter). It was measured after them: the limiter holds the sound just under 0 dB, so a track at +6 read far over the
    // master it fed, and the master could never show an overload. Display only: the sound is the same. LIVE's held effects come after the
    // output stage; while one is on, what leaves them is measured
    float pl = masterPkL, pr = masterPkR;
    if (live.busy() || meterPlantAfterLimiter)
    {
        pl = pr = 0.0f;
        for (int i = 0; i < n; ++i) { pl = std::max (pl, std::abs (L[i])); pr = std::max (pr, std::abs (R[i])); }
    }
    const uint64_t k = meterCount.load (std::memory_order_relaxed);
    auto& e = meterRing[k % (uint64_t) kMeterRing];
    e.seq.store (2 * k + 1, std::memory_order_relaxed);
    std::atomic_thread_fence (std::memory_order_release);
    e.clock.store (clock, std::memory_order_relaxed);
    e.len.store (n, std::memory_order_relaxed);
    const int after = chunkMixed ? mixerEngine.trackStemOffset() : 0;
    e.offTrack.store (after, std::memory_order_relaxed);
    e.offIn.store (chunkMixed ? mixerEngine.totalLatency() : 0, std::memory_order_relaxed);
    e.offRet.store (chunkMixed ? mixerEngine.returnStemOffset() : 0, std::memory_order_relaxed);
    for (int g = 0; g < kGroups; ++g)
    {
        e.offGroup[g].store (chunkMixed ? std::max (0, after - mixerEngine.groupArrival (g)) : 0, std::memory_order_relaxed);
        e.group[g].store (chunkMixed ? mixerEngine.blockGroupPeak (g) : 0.0f, std::memory_order_relaxed);
    }
    for (int t = 0; t < kMaxTracks; ++t)
    {
        e.track[t].store (chunkTrackPk[t], std::memory_order_relaxed);
        e.trackIn[t].store (chunkTrackInPk[t], std::memory_order_relaxed);
    }
    for (int r = 0; r < kReturns; ++r) e.ret[r].store (chunkMixed ? mixerEngine.blockReturnPeak (r) : 0.0f, std::memory_order_relaxed);
    // (item 39) the diagnostic points: with the mixer flat, a track before its fader is its output (its fader at 0 dB, nothing after it)
    const bool pts = mixerEngine.meterPoints;
    for (int t = 0; t < kMaxTracks; ++t)
        e.trackPre[t].store (! pts ? 0.0f : chunkMixed ? (t < kMixTracks ? mixerEngine.blockTrackPrePeak (t) : 0.0f) : chunkTrackPk[t], std::memory_order_relaxed);
    for (int g = 0; g < kGroups; ++g)
    {
        e.groupIn[g].store (pts && chunkMixed ? mixerEngine.blockGroupInPeak (g) : 0.0f, std::memory_order_relaxed);
        e.groupPre[g].store (pts && chunkMixed ? mixerEngine.blockGroupPrePeak (g) : 0.0f, std::memory_order_relaxed);
        e.offGroupIn[g].store (chunkMixed ? std::max (0, after - mixerEngine.groupArrival (g)) + mixerEngine.groupLatency (g) : 0, std::memory_order_relaxed);
    }
    for (int r = 0; r < kReturns; ++r)
    {
        e.retIn[r].store (pts && chunkMixed ? mixerEngine.blockReturnInPeak (r) : 0.0f, std::memory_order_relaxed);
        e.retPre[r].store (pts && chunkMixed ? mixerEngine.blockReturnPrePeak (r) : 0.0f, std::memory_order_relaxed);
        e.offRetIn[r].store (chunkMixed ? mixerEngine.returnInputOffset (r) : 0, std::memory_order_relaxed);
    }
    e.outL.store (pl, std::memory_order_relaxed); e.outR.store (pr, std::memory_order_relaxed);
    // (CP11 review B) how late anything of this chunk - or of any older one - is heard: the reader stops only past all of it. A newer
    // chunk can be heard before an older one (the latency fell, or a route handed over): the latest so far, never this chunk's alone.
    // The mixer reset (a song replaced): nothing measured before is heard after - placed no later than here
    if (mixerEngine.resetCount() != mixerResetsSeen)
    {
        mixerResetsSeen = mixerEngine.resetCount();
        meterCut.store (clock, std::memory_order_relaxed);
        meterReach = std::min (meterReach, clock);
    }
    int maxOff = std::max ({ e.offTrack.load (std::memory_order_relaxed), e.offIn.load (std::memory_order_relaxed), e.offRet.load (std::memory_order_relaxed) });
    for (int g = 0; g < kGroups; ++g) maxOff = std::max (maxOff, e.offGroup[g].load (std::memory_order_relaxed));
    for (int g = 0; g < kGroups; ++g) maxOff = std::max (maxOff, e.offGroupIn[g].load (std::memory_order_relaxed));   // (item 39: the inputs too)
    for (int r = 0; r < kReturns; ++r) maxOff = std::max (maxOff, e.offRetIn[r].load (std::memory_order_relaxed));
    meterReach = std::max (meterReach, clock + n + maxOff);
    e.reach.store (meterReach, std::memory_order_relaxed);
    e.seq.store (2 * k + 2, std::memory_order_release);
    meterCount.store (k + 1, std::memory_order_release);
}

Player::Meters Player::meterSpan (int64_t from, int64_t to) const
{
    // newest first: every chunk whose output reaches (from, to] - each value placed at its chunk's clock + its offset; entries the writer
    // may be reusing are not read. The loudest of each over that span (a frame between two screen refreshes).
    // (CP11 review B) the scan ends only where nothing older can still be heard in the span (MeterStamp::reach: the latest of that chunk
    // and every older one) - a newer chunk's own delay is no limit, since after the latency falls (or a route hands over) older chunks are
    // heard later than newer ones. Nothing measured before the mixer last reset is placed after it (meterCut)
    Meters out;
    if (to <= from) from = to - 1;
    const uint64_t n = meterCount.load (std::memory_order_acquire);
    const uint64_t keep = (uint64_t) kMeterRing - 64;
    const int64_t cut = meterCut.load (std::memory_order_relaxed);
    auto within = [&] (int64_t c, int len, int off)
    {
        const int64_t a = c + off;
        int64_t b = a + len;
        if (c < cut && ! meterPlantOldScan) b = std::min (b, cut);
        return a < to && b > from && b > a;
    };
    for (uint64_t k = n; k > 0 && n - k < keep; --k)
    {
        const uint64_t idx = k - 1;
        const auto& e = meterRing[idx % (uint64_t) kMeterRing];
        const uint64_t s1 = e.seq.load (std::memory_order_acquire);
        if (s1 != 2 * idx + 2) break;
        const int64_t c = e.clock.load (std::memory_order_relaxed);
        const int len = e.len.load (std::memory_order_relaxed);
        const int offT = e.offTrack.load (std::memory_order_relaxed), offI = e.offIn.load (std::memory_order_relaxed), offR = e.offRet.load (std::memory_order_relaxed);
        const int64_t reach = e.reach.load (std::memory_order_relaxed);
        Meters m;
        for (int t = 0; t < kMaxTracks; ++t) { m.track[t] = e.track[t].load (std::memory_order_relaxed); m.trackIn[t] = e.trackIn[t].load (std::memory_order_relaxed); }
        int offG[kGroups];
        for (int g = 0; g < kGroups; ++g) { m.group[g] = e.group[g].load (std::memory_order_relaxed); offG[g] = e.offGroup[g].load (std::memory_order_relaxed); }
        for (int r = 0; r < kReturns; ++r) m.ret[r] = e.ret[r].load (std::memory_order_relaxed);
        m.outL = e.outL.load (std::memory_order_relaxed); m.outR = e.outR.load (std::memory_order_relaxed);
        int offGI[kGroups], offRI[kReturns];   // (item 39)
        for (int t = 0; t < kMaxTracks; ++t) m.trackPre[t] = e.trackPre[t].load (std::memory_order_relaxed);
        for (int g = 0; g < kGroups; ++g) { m.groupIn[g] = e.groupIn[g].load (std::memory_order_relaxed); m.groupPre[g] = e.groupPre[g].load (std::memory_order_relaxed); offGI[g] = e.offGroupIn[g].load (std::memory_order_relaxed); }
        for (int r = 0; r < kReturns; ++r) { m.retIn[r] = e.retIn[r].load (std::memory_order_relaxed); m.retPre[r] = e.retPre[r].load (std::memory_order_relaxed); offRI[r] = e.offRetIn[r].load (std::memory_order_relaxed); }
        std::atomic_thread_fence (std::memory_order_acquire);
        if (e.seq.load (std::memory_order_relaxed) != s1) break;
        int maxOff = std::max ({ offT, offI, offR }); for (int o : offG) maxOff = std::max (maxOff, o);   // (the planted old scan's end, as it was before item 39)
        if (meterPlantOldScan ? c + len + maxOff <= from : reach <= from) break;   // (nothing of this chunk or an older one is heard in the span)
        if (! meterPlantOldScan && c + len <= cut && cut <= from) break;          // (all before the mixer's reset: none of it heard since)
        bool any = false;
        if (within (c, len, offT)) { any = true; for (int t = 0; t < kMaxTracks; ++t) out.track[t] = std::max (out.track[t], m.track[t]); }
        if (within (c, len, offI)) { any = true; for (int t = 0; t < kMaxTracks; ++t) out.trackIn[t] = std::max (out.trackIn[t], m.trackIn[t]); }
        for (int g = 0; g < kGroups; ++g) if (within (c, len, offG[g])) { any = true; out.group[g] = std::max (out.group[g], m.group[g]); }
        if (within (c, len, offR)) { any = true; for (int r = 0; r < kReturns; ++r) { out.ret[r] = std::max (out.ret[r], m.ret[r]); out.retPre[r] = std::max (out.retPre[r], m.retPre[r]); } }
        if (within (c, len, offT)) for (int t = 0; t < kMaxTracks; ++t) out.trackPre[t] = std::max (out.trackPre[t], m.trackPre[t]);   // (item 39: lined up, as the output)
        for (int g = 0; g < kGroups; ++g)
        {
            if (within (c, len, offG[g])) out.groupPre[g] = std::max (out.groupPre[g], m.groupPre[g]);
            if (within (c, len, offGI[g])) { any = true; out.groupIn[g] = std::max (out.groupIn[g], m.groupIn[g]); }
        }
        for (int r = 0; r < kReturns; ++r) if (within (c, len, offRI[r])) { any = true; out.retIn[r] = std::max (out.retIn[r], m.retIn[r]); }
        if (within (c, len, 0)) { any = true; out.outL = std::max (out.outL, m.outL); out.outR = std::max (out.outR, m.outR); }
        out.valid = out.valid || any;
    }
    return out;
}

Player::Meters Player::meterSpanReference (int64_t from, int64_t to) const
{
    // newest first: every chunk whose output reaches (from, to] - each value placed at its chunk's clock + its offset; entries the writer
    // may be reusing are not read. The loudest of each over that span (a frame between two screen refreshes).
    // (CP11 review B) the scan ends only where nothing older can still be heard in the span (MeterStamp::reach: the latest of that chunk
    // and every older one) - a newer chunk's own delay is no limit, since after the latency falls (or a route hands over) older chunks are
    // heard later than newer ones. Nothing measured before the mixer last reset is placed after it (meterCut)
    Meters out;
    if (to <= from) from = to - 1;
    const uint64_t n = meterCount.load (std::memory_order_acquire);
    const uint64_t keep = (uint64_t) kMeterRing - 64;
    const int64_t cut = meterCut.load (std::memory_order_relaxed);
    auto within = [&] (int64_t c, int len, int off)
    {
        const int64_t a = c + off;
        int64_t b = a + len;
        if (c < cut) b = std::min (b, cut);
        return a < to && b > from && b > a;
    };
    for (uint64_t k = n; k > 0 && n - k < keep; --k)
    {
        const uint64_t idx = k - 1;
        const auto& e = meterRing[idx % (uint64_t) kMeterRing];
        const uint64_t s1 = e.seq.load (std::memory_order_acquire);
        if (s1 != 2 * idx + 2) break;
        const int64_t c = e.clock.load (std::memory_order_relaxed);
        const int len = e.len.load (std::memory_order_relaxed);
        const int offT = e.offTrack.load (std::memory_order_relaxed), offI = e.offIn.load (std::memory_order_relaxed), offR = e.offRet.load (std::memory_order_relaxed);
        const int64_t reach = e.reach.load (std::memory_order_relaxed);
        Meters m;
        for (int t = 0; t < kMaxTracks; ++t) { m.track[t] = e.track[t].load (std::memory_order_relaxed); m.trackIn[t] = e.trackIn[t].load (std::memory_order_relaxed); }
        int offG[kGroups];
        for (int g = 0; g < kGroups; ++g) { m.group[g] = e.group[g].load (std::memory_order_relaxed); offG[g] = e.offGroup[g].load (std::memory_order_relaxed); }
        for (int r = 0; r < kReturns; ++r) m.ret[r] = e.ret[r].load (std::memory_order_relaxed);
        m.outL = e.outL.load (std::memory_order_relaxed); m.outR = e.outR.load (std::memory_order_relaxed);
        int offGI[kGroups], offRI[kReturns];   // (item 39)
        for (int t = 0; t < kMaxTracks; ++t) m.trackPre[t] = e.trackPre[t].load (std::memory_order_relaxed);
        for (int g = 0; g < kGroups; ++g) { m.groupIn[g] = e.groupIn[g].load (std::memory_order_relaxed); m.groupPre[g] = e.groupPre[g].load (std::memory_order_relaxed); offGI[g] = e.offGroupIn[g].load (std::memory_order_relaxed); }
        for (int r = 0; r < kReturns; ++r) { m.retIn[r] = e.retIn[r].load (std::memory_order_relaxed); m.retPre[r] = e.retPre[r].load (std::memory_order_relaxed); offRI[r] = e.offRetIn[r].load (std::memory_order_relaxed); }
        std::atomic_thread_fence (std::memory_order_acquire);
        if (e.seq.load (std::memory_order_relaxed) != s1) break;
        int maxOff = std::max ({ offT, offI, offR }); for (int o : offG) maxOff = std::max (maxOff, o);   // (the planted old scan's end, as it was before item 39)
        (void) reach; (void) maxOff;   // (the reference: no early end)
        bool any = false;
        if (within (c, len, offT)) { any = true; for (int t = 0; t < kMaxTracks; ++t) out.track[t] = std::max (out.track[t], m.track[t]); }
        if (within (c, len, offI)) { any = true; for (int t = 0; t < kMaxTracks; ++t) out.trackIn[t] = std::max (out.trackIn[t], m.trackIn[t]); }
        for (int g = 0; g < kGroups; ++g) if (within (c, len, offG[g])) { any = true; out.group[g] = std::max (out.group[g], m.group[g]); }
        if (within (c, len, offR)) { any = true; for (int r = 0; r < kReturns; ++r) { out.ret[r] = std::max (out.ret[r], m.ret[r]); out.retPre[r] = std::max (out.retPre[r], m.retPre[r]); } }
        if (within (c, len, offT)) for (int t = 0; t < kMaxTracks; ++t) out.trackPre[t] = std::max (out.trackPre[t], m.trackPre[t]);   // (item 39: lined up, as the output)
        for (int g = 0; g < kGroups; ++g)
        {
            if (within (c, len, offG[g])) out.groupPre[g] = std::max (out.groupPre[g], m.groupPre[g]);
            if (within (c, len, offGI[g])) { any = true; out.groupIn[g] = std::max (out.groupIn[g], m.groupIn[g]); }
        }
        for (int r = 0; r < kReturns; ++r) if (within (c, len, offRI[r])) { any = true; out.retIn[r] = std::max (out.retIn[r], m.retIn[r]); }
        if (within (c, len, 0)) { any = true; out.outL = std::max (out.outL, m.outL); out.outR = std::max (out.outR, m.outR); }
        out.valid = out.valid || any;
    }
    return out;
}

void Player::stampActivity (int64_t clock)
{
    // (items 22 + 54) one writer: the audio thread (render), as stampPosition. The planted control (tests only) shows the checks can
    // fail: SOUNDING taken from the note-ons, the counter the CP2 review rules out
    if (actPlantCounter) actPlantHeld |= chunkTriggered;
    const uint64_t snd = actPlantCounter ? (chunkSounding | actPlantHeld) : chunkSounding;
    const uint64_t n = actCount.load (std::memory_order_relaxed);
    auto& e = actRing[n % (uint64_t) kActRing];
    e.seq.store (2 * n + 1, std::memory_order_relaxed);
    std::atomic_thread_fence (std::memory_order_release);
    e.clock.store (clock, std::memory_order_relaxed);
    e.sounding.store (snd, std::memory_order_relaxed);
    e.triggered.store (chunkTriggered, std::memory_order_relaxed);
    e.seq.store (2 * n + 2, std::memory_order_release);
    actCount.store (n + 1, std::memory_order_release);
    chunkSounding = chunkTriggered = 0;
}

Player::Activity Player::activityAt (int64_t audibleClock, int64_t flashSamples) const
{
    // newest first: SOUNDING from the chunk being heard (the newest that starts at or before audibleClock); TRIGGERED from every chunk
    // heard within flashSamples before it. Chunks not heard yet are passed over; entries the writer may be reusing are not read
    Activity out;
    const uint64_t n = actCount.load (std::memory_order_acquire);
    const uint64_t keep = (uint64_t) kActRing - 64;
    for (uint64_t k = n; k > 0 && n - k < keep; --k)
    {
        const uint64_t idx = k - 1;
        const auto& e = actRing[idx % (uint64_t) kActRing];
        const uint64_t s1 = e.seq.load (std::memory_order_acquire);
        if (s1 != 2 * idx + 2) break;
        const int64_t c = e.clock.load (std::memory_order_relaxed);
        const uint64_t snd = e.sounding.load (std::memory_order_relaxed), trg = e.triggered.load (std::memory_order_relaxed);
        std::atomic_thread_fence (std::memory_order_acquire);
        if (e.seq.load (std::memory_order_relaxed) != s1) break;
        if (c > audibleClock) continue;                      // (not heard yet)
        if (! out.valid) { out.valid = true; out.sounding = snd; }
        out.triggered |= trg;
        if (c <= audibleClock - flashSamples) break;         // (this chunk began before the window: nothing older is in it)
    }
    return out;
}

Player::ShownPos Player::shownAt (int64_t audibleClock) const
{
    // newest first: the latest row whose first sample is heard by then. Before the first row of a start is heard, that start's row
    // (the display waits on it rather than showing the stop). Entries the writer may be reusing (the oldest) are not read
    ShownPos out, later;
    const uint64_t n = posCount.load (std::memory_order_acquire);
    const uint64_t keep = (uint64_t) kPosRing - 64;
    for (uint64_t k = n; k > 0 && n - k < keep; --k)
    {
        const uint64_t idx = k - 1;
        const auto& e = posRing[idx % (uint64_t) kPosRing];
        const uint64_t s1 = e.seq.load (std::memory_order_acquire);
        if (s1 != 2 * idx + 2) break;                        // (overwritten or being written: nothing older is trustworthy)
        ShownPos p;
        p.clock = e.clock.load (std::memory_order_relaxed);
        p.seqPos = e.seqPos.load (std::memory_order_relaxed); p.block = e.block.load (std::memory_order_relaxed); p.line = e.line.load (std::memory_order_relaxed);
        p.playing = e.playing.load (std::memory_order_relaxed) != 0;
        std::atomic_thread_fence (std::memory_order_acquire);
        if (e.seq.load (std::memory_order_relaxed) != s1) break;
        p.valid = true;
        if (p.clock <= audibleClock)
        {
            if (! p.playing && later.valid && later.playing) return later;   // (stopped, and a start not heard yet: its first row)
            return p;
        }
        later = p;
    }
    if (later.valid) return later;                          // (nothing heard yet: the first row scheduled)
    return out;
}

void Player::renderChunk (float* left, float* right, int numSamples)
{
    chunkClock = clockTotal;
    ++chunkNo;   // (CP11 review A: which instrument lines ran in the last chunk)
    if (options.model != lastModel) updateFilters();
    if (options.usesBlep() != blepWasOn)
    {
        blepWasOn = options.usesBlep();
        for (auto& b : blepCh) b.reset();
    }
    if (blepClock > 1.0e12) { blepClock = 0; for (auto& b : blepCh) b.reset(); }   // (after years of playing)
    const uint32_t scopeBase = uiScopeWrite.load (std::memory_order_relaxed);
    if (rack.any()) updateSynths (numSamples);
    else mixerEngine.setExtraDelay (0);
    // (PR-AUD-019 / -022 / -028, PR-DSP-027) one musical timeline: the song's own position in beats at the start of this
    // chunk (it already follows jumps, loops and tempo changes - the MIDI clock and modulation use it) goes to the
    // hosted plug-ins' play head and to every instrument, with the tempo and whether the song is playing
    {
        const double bb = (tempoOverride > 0 ? tempoOverride : (double) tempo) * 6.0 / std::max (1, speed);
        const bool playingNow = mode != Mode::Stopped;
        if (transportListener != nullptr) transportListener->chunkTransport (ppq, bb, playingNow, sampleRate);
        if (rack.any()) for (int i = 0; i < kMaxInstruments; ++i) if (auto* s = rack.at (i)) s->transport (ppq, bb, playingNow);
    }
    bool anyClock = false;
    for (bool o : clockOwner) anyClock = anyClock || o;
    if (clockStartPending && mode != Mode::Stopped)
    {
        clockStartPending = false;
        if (anyClock) sendClock (1, 0);
        nextClock = (long long) std::ceil (ppq * 24.0 - 1e-9);
    }
    // with a mixer in use each track goes to its own buffer first
    // (plug-in instruments always go through the mixer: they play into a track's strip)
    // (an instrument's UTILITY needs its sound on its own, so it goes that way too)
    // (and its own EQ, and a plug-in instrument's filter / envelopes)
    bool anyUtility = false;
    int shaped[kMaxInstruments], numShaped = 0;
    if (song != nullptr)
        for (int ins = 0; ins < kMaxInstruments; ++ins)
        {
            const auto& in = song->instruments[(size_t) ins];
            anyUtility = anyUtility || in.hasUtility() || in.hasEq() || in.shapesSynth();
            if (in.shapesSynth() && rack.at (ins) != nullptr) shaped[numShaped++] = ins;
        }
    // (and while the EQ's spectrum shows a channel: it's taken from the channel's strip)
    const bool envelopes = applyEnvelopes();   // (AUTOMATION: before anything plays this chunk)
    // (CP11 review A) and while the mixer still holds audio on its way or a tail ringing (routing just switched off, a latent effect just
    // removed, a group or return left with its tail): it comes out, never cut off when the settings alone stop needing the mixer
    prepareLayers();   // (PW.20)
    bool banksMove = false;   // (MOD-V4: an instrument's bank moves something - the mixer path runs its modulation)
    if (song != nullptr) for (const auto& bi : song->instruments) if (bi.bank && bi.bank.get()->any()) { banksMove = true; break; }
    const bool mixActive = song != nullptr && (forceMixPath || inner || layersWait || (feed != nullptr && feed->player != nullptr) || ! song->mixer.isFlat() || rack.any() || anyUtility || envelopes || banksMove || mixerEngine.dubEver
                                               || mixerEngine.chTap.source.load (std::memory_order_relaxed) >= 0 || mixerEngine.holdsAudio());
    // the EQ's spectrum display: one instrument's sound (tapIns), copied as it goes past - while the song or a note plays, and (MF-007)
    // while the output is still heard after them (tails) and a quarter of a second more
    const bool byHand = [&]
    {
        for (int j = kMaxTracks; j < kVoices; ++j) if (voices[j].active) return true;
        for (const auto& js : jamSynth) if (js.note >= 0) return true;
        return false;
    }();
    uiKeySounding.store (byHand, std::memory_order_relaxed);
    const bool tapsLive = mode != Mode::Stopped || tapTail > 0 || byHand;
    mixerEngine.tapsLive = tapsLive;
    const int tapIns = tapsLive && song != nullptr ? insTap.source.load (std::memory_order_relaxed) : -1;
    if (tapIns >= 0) { std::fill (tapL, tapL + numSamples, 0.0f); std::fill (tapR, tapR + numSamples, 0.0f); }
    // instruments with their own inserts (or a UTILITY): gathered on their own first
    bool anyChain = false;
    outRampInv = 1.0f / (float) std::max (1, numSamples);
    const uint64_t soloNow = instSolo.load (std::memory_order_relaxed);
    auto outOf = [] (uint64_t m, int ins) { return m != 0 && ((m >> ins) & 1) == 0; };   // (item 41: soloed out by mask m)
    if (soloNow != soloSeen)
    {
        // (item 41) an external instrument (MIDI / CV OUT) just soloed out: its sounding notes end - nothing comes back to silence after it
        const int was = chunkPos; chunkPos = 0;
        for (int ins = 0; ins < kMaxInstruments; ++ins)
            if (const auto& ein = song->instruments[(size_t) ins]; (ein.isMidiOut() || ein.isCvOut()) && outOf (soloNow, ins) && ! outOf (soloSeen, ins))
                stopInstrumentNotes (ins);
        chunkPos = was;
        soloSeen = soloNow;
    }
    for (int ins = 0; ins < kMaxInstruments; ++ins)
    {
        const auto& cin = song->instruments[(size_t) ins];
        // (item 29: OUT is after its effects - left out with them; item 41: an instrument soloed out goes silent here, after its effects)
        const float soloTarget = outOf (soloNow, ins) ? 0.0f : 1.0f;
        outSoloWas[ins] = outSnap ? soloTarget : outSoloNow[ins];
        outSoloNow[ins] = soloTarget;
        if (outSnap) outGl[ins].snap();
        outGl[ins].set (skipInstrumentFx ? 1.0f : cin.outGain(), glideLen);   // (PW.4 C03: OUT glides; at rest exactly as before)
        if (outSnap) volGl[ins].snap();
        volGl[ins].set ((float) std::clamp (cin.volume, 0, 64), glideLen);   // (PW.4: VOL glides; at rest exactly as before)
        {
            // (MOD-V4, M-11) VOL / OUT / PAN moved by modulation - what the engine worked out last block, ramped across this one; while moved (or
            // coming back to where it's set) the instrument runs through its bus. Unmoved: exactly as before
            const auto& md = mixerEngine.mods;
            const bool moved = mixActive && ins < kMixInstruments && md.instModded[ins];
            modVolWas[ins] = modVolNow[ins]; modOutWas[ins] = modOutNow[ins]; modPanWas[ins] = modPanNow[ins];
            modVolNow[ins] = moved ? md.instMul[ins][0] : 1.0f;
            modOutNow[ins] = moved ? md.instMul[ins][1] : 1.0f;
            modPanNow[ins] = moved ? std::clamp (md.instPan[ins], -1.0f, 1.0f) : 0.0f;
            if (laneMoves != nullptr && ins < kLaneMoves)
            {
                // a lane whose VOLUME is set to 0, raised: the lane plays at full VOL with the level asked for as its gain - in from silence, and out to it before VOL is 0 again
                const auto* lm = laneMove (ins); const bool full = lm != nullptr && lm->volFull; auto level = [&] (float v) { volGl[ins].snap(); volGl[ins].set (v, glideLen); };
                if (full && ! laneFull[ins]) modVolWas[ins] *= volGl[ins].start / 64.0f;
                if (full) level (64.0f);
                else if (laneFull[ins] && cin.volume > 0) { modVolWas[ins] *= 64.0f / (float) std::min (64, (int) cin.volume); level ((float) std::min (64, (int) cin.volume)); }
                else if (laneFull[ins]) { level (64.0f); modVolNow[ins] = 0.0f; }
                else if (cin.volume <= 0 && modVolWas[ins] == 0.0f) level (0.0f);
                laneFull[ins] = full;
            }
            if (const auto* lm = laneMove (ins)) { modVolNow[ins] *= lm->vol; modPanNow[ins] = std::clamp (modPanNow[ins] + lm->pan, -1.0f, 1.0f); }   // (item 34)
            modStrip[ins] = moved || modVolNow[ins] != 1.0f || modPanNow[ins] != 0.0f || modVolWas[ins] != 1.0f || modOutWas[ins] != 1.0f || modPanWas[ins] != 0.0f;
        }
        beginShapeMod (ins, mixActive, numSamples);   // (PW.6 corrections, R01: its filter, envelopes and WIDTH, the same way)
        const bool widthMoves = shapeMod[ins].moves (kShapeWidth) && ! cin.isMidiOut() && ! cin.isCvOut();
        instChain[ins] = mixActive && ((! skipInstrumentFx && song->mixer.instrumentChain (ins)) || cin.hasUtility() || cin.hasEq() || modStrip[ins] || widthMoves || layerLate[ins] > 0);
        if (! instChain[ins]) continue;
        anyChain = true;
        std::fill (instL[ins], instL[ins] + numSamples, 0.0f);
        std::fill (instR[ins], instR[ins] + numSamples, 0.0f);
        if (layerLate[ins] > 0) { std::fill (layL[ins], layL[ins] + numSamples, 0.0f); std::fill (layR[ins], layR[ins] + numSamples, 0.0f); }
    }
    outSnap = false;
    auto chainOf = [&] (int ch) { const int vi = voices[ch].instr; return anyChain && vi >= 0 && vi < kMaxInstruments && instChain[vi] ? vi : -1; };
    alignInstruments (song ? std::clamp (song->numTracks, 1, kMaxTracks) : 0);

    float peaks[kMaxTracks] = {};
    const int nt = song ? std::clamp (song->numTracks, 1, kMaxTracks) : 0;
    const bool cvOn = song != nullptr && cv.any();
    if (cvOn)
        for (int t = 0; t < kMaxTracks; ++t) { cvKnobA[t] = trackLanes[t][0].cur; cvKnobB[t] = trackLanes[t][1].cur; }
    const float sep = std::clamp (options.stereoSep, 0.0f, 1.0f);

    auto addPanned = [&] (float s, float pos, float& L, float& R)
    {
        L += s * (1.0f - pos) * 0.5f;
        R += s * (1.0f + pos) * 0.5f;
    };
    // (tracks 1, 4, 5, 8 left - by the Paula channel a track plays on, which a moved track keeps: Production Workflow item 9)
    auto sidePan = [&] (int t) { return (song->autoSide (t) == 0 ? -1.0f : 1.0f) * sep; };
    for (int i = 0; i < numSamples; ++i)
    {
        chunkPos = i;
        mixerEngine.allMods ([i] (auto& e) { e.notePos = i; });   // (CP12 review B: where in the block a note comes, for linked modulators)
        if (phrase[kPreviewRun].instr >= 0 && song != nullptr) stepPhrase (kPreviewRun);   // (a phrase played from its editor)
        if (mode == Mode::Stopped && song != nullptr)
        {
            // (v0.99) stopped: the tables of notes played from the keys and the TABLE page still step, at the song's tick
            tblFreeRemain -= 1.0;
            if (tblFreeRemain <= 0.0)
            {
                tblFreeRemain += samplesPerTick();
                for (int k = kMaxTracks; k < kVoices; ++k) if (voices[k].tblInstr >= 0) stepTable (voices[k], k == kMaxTracks + kJamVoices - 1 ? kPreviewRun : -1);
            }
        }
        if (mode != Mode::Stopped && song != nullptr)
        {
            if (inner) { if (innerTick) { innerTick = false; tickRemain = innerRemain; doTick(); } }
            else
            {
                tickRemain -= 1.0;
                if (tickRemain <= 0.0)
                {
                    doTick();
                    if (feed != nullptr && feed->player != nullptr && mode != Mode::Stopped && feedTickN < 64) feedTicks[feedTickN++] = { i, rowLine, std::max (1, speed), tempo, rowTicks == 1, tempoOverride, tickRemain };   // (PW.20)
                    tickRemain += samplesPerTick();
                    if (rack.any()) tickSynths();
                }
            }
            // MIDI clock: 24 a beat (4 lines a beat)
            if (mode != Mode::Stopped)
            {
                const double beatBpm = (tempoOverride > 0 ? tempoOverride : (double) tempo) * 6.0 / std::max (1, speed);
                ppq += beatBpm / 60.0 / sampleRate;
                if (anyClock) while (ppq * 24.0 >= (double) nextClock) { sendClock (0, i); ++nextClock; }
                else nextClock = (long long) std::ceil (ppq * 24.0 - 1e-9);
            }
            stepPhrases();   // (PHRASE: their next lines)
            if (stepBusy)   // (item 34)
            {
                bool more = false;
                for (int ch = 0; ch < kMaxTracks; ++ch) for (auto& h : stepHits[ch]) if (h.left >= 0) { if (h.left-- == 0) { voices[ch].lateBy = h.lateBy; processCell (ch, h.cell); } else more = true; }
                stepBusy = more;
            }
            // micro-moved notes (Mxx) start part-way through a line
            for (int ch = 0; ch < kMaxTracks; ++ch)
            {
                Voice& v = voices[ch];
                if (v.microDelay >= 0 && v.microDelay-- == 0)
                {
                    Cell c = v.microCell;
                    const long long at = v.microAt;
                    setInstrument (v, c.instr);
                    if (c.note == kNoteOff) releaseVoice (v);
                    else if (c.note > 0) { triggerNote (v, c, ch); if (uint8_t vol = 0; c.has (0xC, vol) && lateLevels()) v.volume = v.outVolume = std::min ((int) vol, 64); }   // (NEW-105)
                    v.microDelay = -1;
                    if (v.microNextDelay >= 0) { v.microCell = v.microNext; v.microDelay = std::max<long long> (0, v.microNextDelay - at - 1); v.lateBy = v.microNextLate; v.microNextDelay = -1; v.microAt = at + 1 + v.microDelay; }
                }
            }
        }

        // CV SOURCES (a modular on the interface's outputs): clock, reset, run, LFO, envelope, knob
        if (cvOn)
        {
            const bool playing = mode != Mode::Stopped;
            const double beatBpm = (tempoOverride > 0 ? tempoOverride : (double) tempo) * 6.0 / std::max (1, speed);
            cvRunner.process (*song, cv, i, ppq, beatBpm / 60.0 / sampleRate, playing, playing && ! cvWasPlaying, cvTrig, cvRel, cvKnobA, cvKnobB);
            cvWasPlaying = playing;
            for (int t = 0; t < kMaxTracks; ++t) cvTrig[t] = cvRel[t] = false;
        }

        // plug-in instruments with a filter / envelopes: their gate and new notes, sample by sample
        for (int k = 0; k < numShaped; ++k)
        {
            const int ins = shaped[k];
            bool gate = false;
            for (int t = 0; t < kVoices && ! gate; ++t) gate = voices[t].synthNote >= 0 && voices[t].synthInstr == ins;
            for (const auto& j : jamSynth) gate = gate || (j.note >= 0 && j.instr == ins);
            const bool trig = synthOnSerial[ins] != synthShape[ins].seen;
            synthShape[ins].seen = synthOnSerial[ins];
            shapeEvt[ins][i] = (uint8_t) ((gate ? 1 : 0) | (trig ? 2 : 0));
        }

        float valL[kVoices] = {}, valR[kVoices] = {};
        float ljL = 0, ljR = 0, fdL[kMaxTracks] = {}, fdR[kMaxTracks] = {}; bool anyFd = false;   // (PF-007: fades that go their own way, already placed)
        bool  st[kVoices] = {};
        auto toWay = [&] (int ch, int ins, float l, float r)   // (PW.20: already placed, the way instrument ins goes from voice ch)
        {
            const bool chain = mixActive && ins >= 0 && instChain[ins]; if (chain) { if (layerLate[ins] > 0) { layL[ins][i] += l; layR[ins][i] += r; } else { instL[ins][i] += l; instR[ins][i] += r; } } else if (ch < kMaxTracks) { fdL[ch] += l; fdR[ch] += r; anyFd = true; } else { ljL += l; ljR += r; }
            if (! chain && ins >= 0 && ins == tapIns) { tapL[i] += l; tapR[i] += r; }
        };
        if (song != nullptr)
        {
            for (int ch = 0; ch < kVoices; ++ch)
            {
                Voice& v = voices[ch];
                if (v.layerNext != -1 && v.active && v.instr >= 0) reachLayers (v);   // (PW.20)
                if (! v.active)
                {
                    // a stopped note's last band-limited step still has to finish
                    if (ch < kVoices && ! blepCh[ch].idle())
                    {
                        float tl = 0, tr = 0;
                        blepCh[ch].begin ((long long) blepClock + 1);
                        blepCh[ch].set (blepTable, blepClock, 0.0f, 0.0f);
                        blepCh[ch].out (tl, tr);
                        if (noteReleaseOn()) { tl *= v.shaped; tr *= v.shaped; }   // (PW.15: the last step was outside the VOL ENVELOPE - a release that had reached nothing ended in a full-level click)
                        if (blepCh[ch].settled() && std::abs (tl) < 1e-7f && std::abs (tr) < 1e-7f) blepCh[ch].reset();
                        if (ch >= kMaxTracks || ! (mute[ch].load (std::memory_order_relaxed) || ch >= nt)) { valL[ch] = tl; valR[ch] = tr; }
                    }
                    continue;
                }
                const double rateMul = v.instr >= 0 ? rateFactor (song->instruments[(size_t) v.instr]) : 1.0;
                const double inc = kPaulaClock / std::max (kMinPeriod, v.outPeriod) / sampleRate * rateMul * v.pitchMul * v.tblPitch * lanePitch (v.instr);
                float sl, sr;
                renderVoice (v, inc, sl, sr, ch);
                if (v.active || sl != 0.0f || sr != 0.0f)
                    if (v.instr >= 0) shapeVoice (v, sl, sr);
                if (ch < kMaxTracks)
                {
                    if (mute[ch].load (std::memory_order_relaxed) || ch >= nt) continue;
                    peaks[ch] = std::max ({ peaks[ch], std::abs (sl), std::abs (sr) });
                }
                markSounding (v.instr, sl, sr);   // (items 22 + 54: heard - after the mute; reads the output, changes nothing)
                valL[ch] = sl; valR[ch] = sr;
                st[ch] = v.instr >= 0 && song->instruments[(size_t) v.instr].isStereo();
            }
            // (PB-008 study) the release tails: each adds what is left of the sound it took over, to its own track
            // (candidate: only the busy ones, in the same order; then the 1 ms take-over fades)
            if ((tailBusy | quickBusy) != 0)
            {
                auto one = [&] (Voice& t, BlepChannel& tb, int ch, float ramp) -> bool   // false: nothing left
                {
                    if (! t.active && tb.idle()) return false;
                    float sl = 0, sr = 0;
                    if (! t.active)
                    {
                        tb.begin ((long long) blepClock + 1);
                        tb.set (blepTable, blepClock, 0.0f, 0.0f);
                        tb.out (sl, sr);
                        if (t.released || noteReleaseOn()) { sl *= t.shaped; sr *= t.shaped; }
                        if (tb.settled() && std::abs (sl) < 1e-7f && std::abs (sr) < 1e-7f) tb.reset();
                    }
                    else
                    {
                        const auto& tin = song->instruments[(size_t) t.instr];
                        const double inc = kPaulaClock / std::max (kMinPeriod, t.outPeriod) / sampleRate * rateFactor (tin) * t.pitchMul * t.tblPitch * lanePitch (t.instr);
                        blepBank = &tb;
                        renderVoice (t, inc, sl, sr, ch);
                        blepBank = nullptr;
                        if (t.active || sl != 0.0f || sr != 0.0f) shapeVoice (t, sl, sr);
                        if (! tin.isStereo()) sr = sl;
                        if (ramp != 1.0f) { sl *= ramp; sr *= ramp; }
                    }
                    if (! (ch < kMaxTracks && (mute[ch].load (std::memory_order_relaxed) || ch >= nt)))
                    {
                        if (t.active) markSounding (t.instr, sl, sr);   // (items 22 + 54: a release tail is its instrument sounding)
                        if ((t.fadeCmd || t.released) && ch < kMaxTracks)
                        {
                            // (PF-007) the old sound keeps its own pan and its own instrument's effects, whatever took its place
                            float tp = 0, vp = 0; const bool tf = fixedPanOf (t, ch, tp), vf = fixedPan (ch, vp);
                            const int tc = anyChain && instChain[t.instr] ? t.instr : -1, vc = chainOf (ch);
                            if (tc != vc || tf != vf || (tf && tp != vp) || (t.released && song->instruments[(size_t) t.instr].isStereo() != st[ch]))
                            {
                                const auto& ti = song->instruments[(size_t) t.instr]; const bool two = ti.isStereo();
                                const float ps = tf ? tp : two || ti.asRecorded ? 0.0f : sidePan (ch); float l = 0, r = 0;
                                if (ti.asRecorded) { l = sl * std::min (1.0f, 1.0f - ps); r = sr * std::min (1.0f, 1.0f + ps); }
                                else if (two) { l = sl * 0.7f * std::min (1.0f, 1.0f - ps); r = sr * 0.7f * std::min (1.0f, 1.0f + ps); }
                                else addPanned (sl, ps, l, r);
                                if (tc >= 0 && mixActive) { instL[tc][i] += l; instR[tc][i] += r; } else { fdL[ch] += l; fdR[ch] += r; anyFd = true; }
                                peaks[ch] = std::max ({ peaks[ch], std::abs (sl), std::abs (sr) });
                                return t.active || ! tb.idle();
                            }
                        }
                        if (st[ch]) { valL[ch] += sl; valR[ch] += sr; }
                        else if (voices[ch].active || valL[ch] != 0.0f) valL[ch] += (sl + sr) * 0.5f;
                        else { valL[ch] = sl; valR[ch] = sr; st[ch] = t.active && song->instruments[(size_t) t.instr].isStereo(); if (! st[ch]) valL[ch] = (sl + sr) * 0.5f; }
                        if (ch < kMaxTracks) peaks[ch] = std::max ({ peaks[ch], std::abs (valL[ch]), std::abs (valR[ch]) });
                    }
                    return t.active || ! tb.idle();
                };
                for (uint64_t m = tailBusy; m != 0; m &= m - 1)
                {
                    const int k = std::countr_zero (m);
                    if (! one (tails[k], tailBlep[k], tailCh[k], 1.0f)) tailBusy &= ~((uint64_t) 1 << k);
                }
                for (uint32_t m = quickBusy; m != 0; m &= m - 1)
                {
                    const int q = std::countr_zero (m);
                    const float x = (float) quickLeft[q] / (float) quickLen[q];
                    const bool alive = one (quick[q], quickBlep[q], quickCh[q], 0.5f - 0.5f * std::cos (3.14159265f * x));
                    if (--quickLeft[q] <= 0 || ! alive)
                    {
                        // the fade has reached (almost) nothing: drop the voice AND its band-limited step channel, whose
                        // pending level change was never faded (letting it settle would put back what the fade removed)
                        quick[q].active = false; quickBlep[q].reset();
                        quickBusy &= ~(1u << q);
                    }
                }
            }
        }
        if (feed != nullptr && feed->player == nullptr)   // (PW.20: one hit, or the break once)
        {
            const auto& f = *feed; const int ins = f.instr, t = f.track; const float g = volGl[ins].at (i) / 64.0f * voiceOut (ins), l = f.l[feedAt] * g, r = f.r[feedAt] * g; if (feedAt == 0) { mixerEngine.allMods ([&] (auto& e) { e.noteOn (t, 37, 1.0f, ins); }); mixerEngine.noteHit (t, ins); }
            feedL = feedR = 0.0f; if (t < nt && ! mute[t].load (std::memory_order_relaxed)) { feedL = l; feedR = r; toWay (t, ins, l, r); peaks[t] = std::max ({ peaks[t], std::abs (l), std::abs (r) }); markSounding (ins, l, r); }
            if (++feedAt >= f.l.size()) feedOff(); else if (i == numSamples - 1) uiFeedPos.store ((int) feedAt, std::memory_order_relaxed);
        }
        float lyS[kMaxTracks]; bool anyLy = false; float lkL[kMaxTracks], lkR[kMaxTracks]; bool anyLk = false;   // (PW.20: the scopes; keys out of the tracks, and through one)
        if (layersSound)
        {
            std::fill (lyS, lyS + kMaxTracks, 0.0f); std::fill (lkL, lkL + kMaxTracks, 0.0f); std::fill (lkR, lkR + kMaxTracks, 0.0f);
            eachLayer ([&] (LayerVoice& y)
            {
                float a = 0, b = 0; const int ch = y.owner, ins = y.ins; bool put = false; const bool more = renderLayer (y, a, b); const auto& bi = song->instruments[(size_t) std::max (0, ins)];
                if ((a != 0.0f || b != 0.0f) && ! (ch < kMaxTracks && (mute[ch].load (std::memory_order_relaxed) || ch >= nt)))
                {
                    // where the break is: its side or pan by the same law and level as its own voice (addVoice), the layer's own PAN from there
                    const bool two = bi.isStereo(), rec = bi.asRecorded, key = ch >= kMaxTracks; float p = 0; if (! fixedPanOf (y.v, ch, p)) p = two || rec || key ? 0.0f : sidePan (ch);
                    p = std::clamp (p + bi.layers->slot[(size_t) y.slot].pan / 100.0f, -1.0f, 1.0f); float l, r;
                    if (two || rec) { const float g = key ? (rec ? 0.5f / 0.7f : 0.5f) : rec ? 1.0f : 0.7f; l = a * g * std::min (1.0f, 1.0f - p); r = b * g * std::min (1.0f, 1.0f + p); }
                    else { const float g = key ? 0.35f : 0.5f, mid = (a + b) * 0.5f, side = (a - b) * 0.5f * (1.0f - std::abs (p)); l = (mid + side) * g * (1.0f - p); r = (mid - side) * g * (1.0f + p); }
                    y.outL = l; y.outR = r; put = true; markSounding (ins, a, b); const int kt = key ? voices[ch].keyRoute : -1;
                    if (mixActive && instChain[ins]) { if (layerLate[ins] > 0) { layL[ins][i] += l; layR[ins][i] += r; } else { instL[ins][i] += l; instR[ins][i] += r; } }
                    else { if (! key) { fdL[ch] += l; fdR[ch] += r; anyFd = true; } else if (mixActive && kt >= 0 && kt < nt) { lkL[kt] += l; lkR[kt] += r; anyLk = true; } else { ljL += l; ljR += r; } if (ins == tapIns) { tapL[i] += l; tapR[i] += r; } }
                    if (! key) { lyS[ch] += (a + b) * 0.5f; anyLy = true; peaks[ch] = std::max (peaks[ch], std::abs ((st[ch] ? (valL[ch] + valR[ch]) * 0.5f : valL[ch]) + lyS[ch])); }
                }
                if (! put) y.outL = y.outR = 0.0f; if (! more) dropLayer (y);
            });
        }
        for (int k = 0; k < easeN;)
        {
            auto& e = eases[k]; const float x = 0.5f - 0.5f * std::cos (3.14159265f * (float) e.left / (float) (e.len + 1)); toWay (e.ch, e.ins, e.l * x, e.r * x); if (--e.left <= 0) e = eases[--easeN]; else ++k;
        }
        blepClock += 1.0;
        {
            // the scopes: each track's voice, as it sounds (silent when muted)
            const uint32_t at = (scopeBase + (uint32_t) i) & (kScopeLen - 1);
            for (int t = 0; t < kMaxTracks; ++t)
                uiScope[t][at] = (t < nt && ! mute[t].load (std::memory_order_relaxed)) ? (st[t] ? (valL[t] + valR[t]) * 0.5f : valL[t]) : 0.0f;
            if (anyLy) for (int t = 0; t < nt; ++t) uiScope[t][at] += lyS[t];
        }

        // Pans: 8xx in the pattern, then the track's pan, then the instrument's
        // pan; otherwise mono voices follow the Amiga L-R-R-L layout scaled by
        // SEP and stereo samples play centred with their own stereo image.
        float fixedPos[kVoices] = {};
        bool  isFixed[kVoices] = {};
        for (int ch = 0; ch < kVoices; ++ch)
            if (voices[ch].active || valL[ch] != 0.0f) isFixed[ch] = song != nullptr && fixedPan (ch, fixedPos[ch]);

        auto asRec = [&] (int ch) { const int vi = voices[ch].instr; return song != nullptr && vi >= 0 && vi < kMaxInstruments && song->instruments[(size_t) vi].asRecorded; };
        auto addVoice = [&] (int ch, float scale, float sidePos, float& L, float& R)
        {
            const float p = isFixed[ch] ? fixedPos[ch] : (st[ch] ? 0.0f : sidePos);
            if (asRec (ch))
            {
                // (PW08 AS RECORDED: full level, centred - its sides are in the sample; an instrument pan still places it)
                const float q = isFixed[ch] ? fixedPos[ch] : 0.0f;
                L += valL[ch] * scale * std::min (1.0f, 1.0f - q);
                R += (st[ch] ? valR[ch] : valL[ch]) * scale * std::min (1.0f, 1.0f + q);
            }
            else if (st[ch])
            {
                L += valL[ch] * scale * 0.7f * std::min (1.0f, 1.0f - p);
                R += valR[ch] * scale * 0.7f * std::min (1.0f, 1.0f + p);
            }
            else addPanned (valL[ch] * scale, p, L, R);
        };

        // preview (jam) notes
        float jl = 0, jr = 0;
        float kls[kMaxTracks] = {}, krs[kMaxTracks] = {};   // (live audition: each key voice through the track fixed at its note-on)
        bool anyKeyRoute = false;
        for (int j = kMaxTracks; j < kVoices; ++j)
        {
            const float p = isFixed[j] ? fixedPos[j] : 0.0f;
            float vl = 0, vr = 0;
            if (asRec (j)) { vl = valL[j] * (0.5f / 0.7f) * std::min (1.0f, 1.0f - p); vr = (st[j] ? valR[j] : valL[j]) * (0.5f / 0.7f) * std::min (1.0f, 1.0f + p); }   // (AS RECORDED: the keys' level beside a track's)
            else if (st[j]) { vl = valL[j] * 0.5f * std::min (1.0f, 1.0f - p); vr = valR[j] * 0.5f * std::min (1.0f, 1.0f + p); }
            else addPanned (valL[j] * 0.7f, p, vl, vr);
            // (an instrument with inserts: through them, like its notes in the pattern)
            if (const int vi = chainOf (j); vi >= 0) { instL[vi][i] += vl; instR[vi][i] += vr; }
            else
            {
                const int kt = voices[j].keyRoute;
                if (mixActive && kt >= 0 && kt < nt) { kls[kt] += vl; krs[kt] += vr; anyKeyRoute = true; } else { jl += vl; jr += vr; }
                if (tapIns >= 0 && voices[j].instr == tapIns) { tapL[i] += vl; tapR[i] += vr; }
            }
        }

        jl += ljL; jr += ljR; if (layersSound) { if (anyLk) { for (int t = 0; t < nt; ++t) { kls[t] += lkL[t]; krs[t] += lkR[t]; } anyKeyRoute = true; } }

        if (mixActive)
        {
            // each track on its own, at full level; 8CH GRIT: what OctaMED's 8-channel mixing does to
            // a pair of tracks sharing one Paula channel, its error shared between the two
            float tls[kMaxTracks] = {}, trs[kMaxTracks] = {};
            float rls[kMaxTracks] = {}, rrs[kMaxTracks] = {};   // (PW08 AS RECORDED voices: their 8CH GRIT is in the sample - added after it)
            bool anyRec = false;
            for (int t = 0; t < nt; ++t)
                if (asRec (t)) { addVoice (t, 1.0f, 0.0f, rls[t], rrs[t]); anyRec = true; }
                else addVoice (t, 1.0f, sidePan (t), tls[t], trs[t]);
            if (options.crunches())
            {
                // (1+5, 2+6, 3+7, 4+8; then 9+13, 10+14... - each Paula channel's tracks: by their places, or the channel a moved track
                // kept, Production Workflow item 9. A channel holds at most two of the song's tracks; one alone is crunched alone)
                int firstOn[Song::kPaulaChannels], secondOn[Song::kPaulaChannels];
                for (int c = 0; c < Song::kPaulaChannels; ++c) firstOn[c] = secondOn[c] = -1;
                float shutL[kMaxTracks], shutR[kMaxTracks]; bool shut[kMaxTracks] {};
                if (gritClosedStudy || song->gritShut)
                {
                    if (i == 0) gritRoutes = mixroute::valid (song->mixer);
                    if ((i & 31) == 0) { gritShutNow = 0; for (int t = 0; t < nt; ++t) if (shutInMixer (t)) gritShutNow |= 1u << t; }   // (its faders, sends and groups as they are played now, automation and modulation in)
                    for (int t = 0; t < nt; ++t) if ((gritShutNow >> t) & 1u) { shut[t] = true; shutL[t] = tls[t]; shutR[t] = trs[t]; tls[t] = trs[t] = 0; }
                }
                for (int t = 0; t < nt; ++t) { const int c = song->channelOf (t); (firstOn[c] < 0 ? firstOn[c] : secondOn[c]) = t; }
                for (int c = 0; c < Song::kPaulaChannels; ++c)
                {
                    const int a = firstOn[c], b = secondOn[c];
                    if (a < 0) continue;
                    if (b < 0) { tls[a] = grit (tls[a]); trs[a] = grit (trs[a]); continue; }
                    const float sl = tls[a] + tls[b], sr = trs[a] + trs[b];
                    const float el = (grit (sl) - sl) * 0.5f, er = (grit (sr) - sr) * 0.5f;
                    tls[a] += el; tls[b] += el; trs[a] += er; trs[b] += er;
                }
                for (int t = 0; t < nt; ++t) if (shut[t]) { tls[t] = shutL[t] + (grit (shutL[t]) - shutL[t]) * 0.5f; trs[t] = shutR[t] + (grit (shutR[t]) - shutR[t]) * 0.5f; }   // (its own roughness, as beside a silent partner)
            }
            if (anyRec) for (int t = 0; t < nt; ++t) { tls[t] += rls[t]; trs[t] += rrs[t]; }
            for (int t = 0; t < kMaxTracks; ++t)
            {
                float tl = tls[t], tr = trs[t];
                if (t < nt)
                {
                    if (const int vi = chainOf (t); vi >= 0) { instL[vi][i] += tl; instR[vi][i] += tr; tl = tr = 0; }
                    else if (tapIns >= 0 && voices[t].instr == tapIns) { tapL[i] += tl; tapR[i] += tr; }
                }
                trkL[t][i] = tl; trkR[t][i] = tr;
            }
            if (anyFd) for (int t = 0; t < nt; ++t) { trkL[t][i] += fdL[t]; trkR[t][i] += fdR[t]; }
            if (anyKeyRoute) for (int t = 0; t < nt; ++t) { trkL[t][i] += kls[t]; trkR[t][i] += krs[t]; }   // (live audition: the keys' tracks)
            jamL[i] = jl; jamR[i] = jr;
            ledBuf[i] = ledOn;
            continue;
        }

        // all the tracks at full level, on the Amiga's L-R-R-L sides (tracks 1-4, then 5-8 the same);
        // 8CH GRIT: each pair sharing a Paula channel (1+5, 2+6, 3+7, 4+8) mixed the OctaMED way -
        // halved into 8 bits together - then brought back up to full level
        float L = 0, R = 0;
        if (tapIns >= 0)
            for (int t = 0; t < nt; ++t)
                if (voices[t].instr == tapIns) addVoice (t, 1.0f, sidePan (t), tapL[i], tapR[i]);
        if (options.crunches())
        {
            // (each Paula channel's tracks - 1 + 5, 2 + 6 ... by their places, or the channel a moved track kept: Production Workflow
            // item 9 - added in track order, the channels in order: as before for a song whose tracks never moved)
            float cl[Song::kPaulaChannels] {}, cr[Song::kPaulaChannels] {};
            bool used[Song::kPaulaChannels] {};
            for (int t = 0; t < nt; ++t)
            {
                if (asRec (t)) { addVoice (t, 1.0f, 0.0f, L, R); continue; }   // (PW08 AS RECORDED: its 8CH GRIT is in the sample)
                const int c = song->channelOf (t);
                addVoice (t, 1.0f, sidePan (t), cl[c], cr[c]);
                used[c] = true;
            }
            for (int c = 0; c < Song::kPaulaChannels; ++c) if (used[c]) { L += grit (cl[c]); R += grit (cr[c]); }
        }
        else
        {
            for (int t = 0; t < nt; ++t) addVoice (t, 1.0f, sidePan (t), L, R);
        }
        L += jl; R += jr;
        if (anyFd) for (int t = 0; t < nt; ++t) { L += fdL[t]; R += fdR[t]; }
        if (! bare) outputStage (L, R, ledOn);
        left[i] = L; right[i] = R;
    }

    chunkPos = 0;
    mixerEngine.allMods ([numSamples] (auto& e) { e.notePos = numSamples; });   // (a note from here until the mixer runs: at the block's end; the engine's run sets 0 again)
    if (feed != nullptr && feed->player != nullptr && mixActive) { const int t = feed->track; peaks[t] = std::max (peaks[t], playFeed (numSamples, nt)); }   // (PW.20)
    // samples on a track wait for its plug-in instrument's latency
    if (mixActive)
        for (int t = 0; t < nt; ++t)
            if (sampleDelay[t] > 0 || sampleAlign[t].maxDelay() > 0) sampleAlign[t].process (trkL[t], trkR[t], numSamples, sampleDelay[t]);
    if (mixActive && rack.any()) applyInstrumentModulation();   // (MOD-V4: before they play)
    if (mixActive && rack.any())
    {
        // plug-in instruments: each into its track's strip, at the instrument's VOL
        for (int ins = 0; ins < kMaxInstruments; ++ins)
        {
            auto* s = rack.at (ins);
            if (s == nullptr) continue;
            s->render (synthL, synthR, numSamples);
            if (cvOn) s->renderCv (cv, numSamples);   // (a CV OUT instrument: its voltages)
            if (song->instruments[(size_t) ins].shapesSynth()) shapeSynth (ins, synthL, synthR, numSamples);
            const int t = synthOutputTrack (ins);
            if (! instrumentIsOn (ins)) continue;   // (still run, so it's ready when switched back on)
            const bool direct = synthDirect[ins];   // (live audition: out of the tracks)
            if (! direct && (t >= nt || mute[t].load (std::memory_order_relaxed))) continue;
            float o = instChain[ins] ? 1.0f : outGl[ins].value() * outSoloNow[ins];   // (item 29: OUT; item 41: SOLO)
            if (! instChain[ins] && outSoloMoves (ins))
            {
                // a change of OUT (gliding, PW.4 C03) or SOLO (across the block): here on the synth's own output (no bus of its own)
                for (int i = 0; i < numSamples; ++i) { const float gi = outSoloAt (ins, i); synthL[i] *= gi; synthR[i] *= gi; }
                o = 1.0f;
            }
            float volF = (float) std::clamp (song->instruments[(size_t) ins].volume, 0, 64);
            if (volGl[ins].moving())
            {
                // (PW.4 owner testing: volume zipper noise) VOL moved by hand: its glide on the synth's output, here
                for (int i = 0; i < numSamples; ++i) { const float gi = volGl[ins].at (i) / 64.0f; synthL[i] *= gi; synthR[i] *= gi; }
                volF = 64.0f;
            }
            const float g = volF / 64.0f * o;
            if (g > 0.0f && ((chunkSounding >> ins) & 1) == 0)   // (items 22 + 54: the plug-in's own output, heard; reads only)
                for (int i = 0; i < numSamples; ++i)
                    if (std::abs (synthL[i]) * g > kActivityFloor || std::abs (synthR[i]) * g > kActivityFloor) { chunkSounding |= (uint64_t) 1 << ins; break; }
            if (instChain[ins])
            {
                // through its own inserts first
                for (int i = 0; i < numSamples; ++i) { instL[ins][i] += synthL[i] * g; instR[ins][i] += synthR[i] * g; }
                continue;
            }
            alignInstrument (ins, synthL, synthR, numSamples);   // (lined up with the slowest thing on its track)
            if (ins == tapIns) for (int i = 0; i < numSamples; ++i) { tapL[i] += synthL[i] * g; tapR[i] += synthR[i] * g; }
            if (direct) { const float gd = labStraight[ins] ? g * labLevel : g; for (int i = 0; i < numSamples; ++i) { jamL[i] += synthL[i] * gd; jamR[i] += synthR[i] * gd; } continue; }
            float pk = 0;
            for (int i = 0; i < numSamples; ++i)
            {
                const float l = synthL[i] * g, r = synthR[i] * g;
                trkL[t][i] += l; trkR[t][i] += r;
                pk = std::max ({ pk, std::abs (l), std::abs (r) });
                uiScope[t][(scopeBase + (uint32_t) i) & (kScopeLen - 1)] += (l + r) * 0.5f;   // (its scope too)
            }
            peaks[t] = std::max (peaks[t], pk);
        }
    }
    if (anyChain)
    {
        // each instrument's inserts, then into the strip of the track that played its latest note
        const double bpm = (tempoOverride > 0 ? tempoOverride : (double) tempo) * 6.0 / std::max (1, speed);
        mixerEngine.setTransport (ppq, mode != Mode::Stopped);   // (Test Build 6, D7: the instruments' GATEs follow the song too)
        for (int ins = 0; ins < kMaxInstruments; ++ins)
        {
            if (! instChain[ins]) continue;
            const auto& in = song->instruments[(size_t) ins];
            if (layerLate[ins] > 0)   // (PW.20: a layer comes before the hit, so the break waits for it here; everything else of the song by alignInstruments)
            {
                breakAlign[ins].process (instL[ins], instR[ins], numSamples, layerLate[ins]);
                for (int i = 0; i < numSamples; ++i) { instL[ins][i] += layL[ins][i]; instR[ins][i] += layR[ins][i]; }
            }
            auto ramp = [numSamples] (float* L, float* R, float a, float b)   // (a gain moving from a to b across the block)
            {
                if (a == 1.0f && b == 1.0f) return;
                const float step = (b - a) / (float) numSamples;
                for (int i = 0; i < numSamples; ++i) { const float g = a + step * (float) (i + 1); L[i] *= g; R[i] *= g; }
            };
            if (modStrip[ins]) ramp (instL[ins], instR[ins], modVolWas[ins], modVolNow[ins]);   // (MOD-V4: VOL - into its effects)
            if (shapeMod[ins].moves (kShapeWidth) && ! in.isMidiOut() && ! in.isCvOut())   // (PW.6 corrections, R01: WIDTH moved - 16 samples at a time)
                for (int i = 0; i < numSamples; i += 16)
                {
                    const int m = std::min (16, numSamples - i);
                    const float w = std::clamp (in.utilWidth + 2.0f * shapeMod[ins].at (kShapeWidth, (float) (i + m) / (float) numSamples), 0.0f, 2.0f);
                    util[ins].process (instL[ins] + i, instR[ins] + i, m, w, in.utilMonoHz, in.utilSteep);
                }
            else if (in.hasUtility()) util[ins].process (instL[ins], instR[ins], numSamples, in.utilWidth, in.utilMonoHz, in.utilSteep);
            if (in.hasEq())
            {
                // (MOD-V4) its EQ as set - exactly as before - or with its points moved by modulation, gliding (and back once let go)
                const int ec = kEqChannels + ins;
                const bool now = ins < kMixInstruments && mixerEngine.mods.eqModded[ec];
                if (! now && ! instEqModWas[ins]) instEq[ins].process (instL[ins], instR[ins], numSamples, in.eq);
                else if (now) { modulatedEq (in.eq, mixerEngine.mods.eqOff[ec], instEqScratch); instEq[ins].processGliding (instL[ins], instR[ins], numSamples, instEqScratch); }
                else instEq[ins].processGliding (instL[ins], instR[ins], numSamples, in.eq);
                instEqModWas[ins] = now;
            }
            else instEqModWas[ins] = false;
            if (! skipInstrumentFx) mixerEngine.processInstrument (song->mixer, ins, instL[ins], instR[ins], numSamples, bpm);
            if (outSoloMoves (ins) || outGl[ins].value() * outSoloNow[ins] != 1.0f)
            {
                // (item 29) OUT: the level leaving the instrument, after its EQ and effects - a change glides (PW.4 C03; SOLO across the block)
                for (int i = 0; i < numSamples; ++i) { const float gi = outSoloAt (ins, i); instL[ins][i] *= gi; instR[ins][i] *= gi; }
            }
            if (modStrip[ins])
            {
                // (MOD-V4) OUT, then PAN as a balance (the groups' law: the far side down, the near side kept)
                ramp (instL[ins], instR[ins], modOutWas[ins], modOutNow[ins]);
                const float p0 = modPanWas[ins], p1 = modPanNow[ins];
                if (p0 != 0.0f || p1 != 0.0f)
                    for (int i = 0; i < numSamples; ++i)
                    {
                        const float pan = p0 + (p1 - p0) * (float) (i + 1) / (float) numSamples;
                        instL[ins][i] *= std::min (1.0f, 1.0f - pan); instR[ins][i] *= std::min (1.0f, 1.0f + pan);
                    }
            }
            alignInstrument (ins, instL[ins], instR[ins], numSamples);   // (lined up with the slowest thing on its track)
            if (ins == tapIns) { std::copy (instL[ins], instL[ins] + numSamples, tapL); std::copy (instR[ins], instR[ins] + numSamples, tapR); }
            ringBack (ins, numSamples);
            const int t = synthOutputTrack (ins);
            if (synthDirect[ins]) { const float gd = labStraight[ins] ? labLevel : 1.0f; for (int i = 0; i < numSamples; ++i) { jamL[i] += instL[ins][i] * gd; jamR[i] += instR[ins][i] * gd; } continue; }   // (live audition)
            if (t >= nt || mute[t].load (std::memory_order_relaxed)) continue;
            float pk = 0;
            for (int i = 0; i < numSamples; ++i)
            {
                trkL[t][i] += instL[ins][i]; trkR[t][i] += instR[ins][i];
                pk = std::max ({ pk, std::abs (instL[ins][i]), std::abs (instR[ins][i]) });
                if (rack.at (ins) != nullptr) uiScope[t][(scopeBase + (uint32_t) i) & (kScopeLen - 1)] += (instL[ins][i] + instR[ins][i]) * 0.5f;
            }
            peaks[t] = std::max (peaks[t], pk);
        }
    }
    if (mixActive)
    {
        float* tl[kMaxTracks]; float* tr[kMaxTracks];
        for (int t = 0; t < kMaxTracks; ++t) { tl[t] = trkL[t]; tr[t] = trkR[t]; }
        // the song's beat tempo (4 lines a beat) for synced delays
        const double bpm = (tempoOverride > 0 ? tempoOverride : (double) tempo) * 6.0 / std::max (1, speed);
        if (stemTap != nullptr && stemsBeforeMixer)
            for (int t = 0; t < nt; ++t) stemTap->add (t, trkL[t], trkR[t], numSamples);
        mixerEngine.setTransport (ppq, mode != Mode::Stopped);
        mixerEngine.meterPoints = meterPointsWanted.load (std::memory_order_relaxed);   // (item 39: measured only while the MIXER shows one)
        // (MOD-V4) a track's PAN moved by modulation: a balance on the track before the mixer (the groups' law), from the last block's value
        for (int t = 0; t < nt && t < kMixTracks; ++t)
        {
            modTrackPanWas[t] = modTrackPanNow[t];
            modTrackPanNow[t] = mixerEngine.mods.stripPanModded[t] ? std::clamp (mixerEngine.mods.stripPan[t], -1.0f, 1.0f) : 0.0f;
            const float p0 = modTrackPanWas[t], p1 = modTrackPanNow[t];
            if (p0 == 0.0f && p1 == 0.0f) continue;
            for (int i = 0; i < numSamples; ++i)
            {
                const float pan = p0 + (p1 - p0) * (float) (i + 1) / (float) numSamples;
                trkL[t][i] *= std::min (1.0f, 1.0f - pan); trkR[t][i] *= std::min (1.0f, 1.0f + pan);
            }
        }
        for (int b = 0; b < kMixInstruments; ++b) mixerEngine.bankOf[b] = b < kMaxInstruments ? song->instruments[(size_t) b].bank.get() : nullptr;   // (MOD-V4)
        mixerEngine.bankOf[kMixerWideBank] = song->mixer.bank.get();
        for (int c = 0; c < kChanBanks; ++c) mixerEngine.bankOf[kChanBank0 + c] = song->mixer.chanBank[c].get();   // (PW.6)
        {
            // (PW.4 C01) the player's own compensation lines' latency changes, for the DIAGNOSTIC page with the mixer's
            int pz = 0, sk = 0; int64_t pzs = 0, sks = 0;
            auto add = [&] (const XLine& d) { pz += d.pauses; sk += d.skips; pzs = std::max (pzs, d.pausedSamples); sks = std::max (sks, d.skippedSamples); };
            for (const auto& d : sampleAlign) add (d);
            for (const auto& d : instAlign) add (d);
            mixerEngine.extPauses = pz; mixerEngine.extSkips = sk; mixerEngine.extPaused = pzs; mixerEngine.extSkipped = sks;
        }
        mixerEngine.process (song->mixer, tl, tr, nt, jamL, jamR, left, right, numSamples, bpm);
        if (! inner && ! bare) for (int i = 0; i < numSamples; ++i) outputStage (left[i], right[i], ledBuf[i]);
        if (stemTap != nullptr && ! stemsBeforeMixer)
        {
            if (stemAlign == nullptr)
            {
                stemAlign = std::make_unique<StemAlign>();
                for (auto& d : stemAlign->line) d.setMax (MixerEngine::kMaxRouteDelay + 2 * MixerEngine::kMaxSlotDelay * kChannelInserts);   // (stage 6: 8 return and 8 master inserts, and a routed song's lining up)
                stemAlign->l.assign ((size_t) MixerEngine::kMaxBlock, 0.0f); stemAlign->r.assign ((size_t) MixerEngine::kMaxBlock, 0.0f);
            }
            const int tOff = mixerEngine.trackStemOffset();
            for (int t = 0; t < nt; ++t)
            {
                stemAlign->line[t].process (trkL[t], trkR[t], numSamples, tOff);   // (trkL isn't used after the mixer)
                stemTap->add (t, trkL[t], trkR[t], numSamples);
            }
            for (int r = 0; r < kReturns; ++r)
            {
                std::copy_n (mixerEngine.returnLeft (r), numSamples, stemAlign->l.data());
                std::copy_n (mixerEngine.returnRight (r), numSamples, stemAlign->r.data());
                stemAlign->line[kMaxTracks + r].process (stemAlign->l.data(), stemAlign->r.data(), numSamples, mixerEngine.returnStemOffsetOf (r));   // (CP15 review s5: each its own)
                stemTap->add (kMaxTracks + r, stemAlign->l.data(), stemAlign->r.data(), numSamples);
            }
            // (Production Workflow PW08, CP12 review priority 2) each group's output, lined up with the master - while the groups run
            if (mixerEngine.groupsRan())
                for (int g = 0; g < kGroups; ++g)
                {
                    std::copy_n (mixerEngine.groupLeft (g), numSamples, stemAlign->l.data());
                    std::copy_n (mixerEngine.groupRight (g), numSamples, stemAlign->r.data());
                    stemAlign->line[kGroupStem0 + g].process (stemAlign->l.data(), stemAlign->r.data(), numSamples, mixerEngine.groupStemOffset (g));
                    stemTap->add (kGroupStem0 + g, stemAlign->l.data(), stemAlign->r.data(), numSamples);
                }
        }
    }
    else if (song != nullptr) mixerEngine.restGlides (song->mixer);   // (PW.4: the mixer flat - its levels rest on the settings, so the first move glides)
    if (stemTap != nullptr && ! stemsBeforeMixer) stemTap->add (kStems - 1, left, right, numSamples);
    if (tapIns >= 0) insTap.push (tapL, tapR, numSamples);

    uiScopeWrite.store (scopeBase + (uint32_t) numSamples, std::memory_order_relaxed);
    if (! mixActive && chunkMixed) mixerEngine.restLatency();   // (PW.15, NEW-110)
    chunkMixed = mixActive;   // (stages 10 / 11: the shared meters - a track's output after its strip; with the mixer flat, its sum is that)
    for (int t = 0; t < kMaxTracks; ++t)
    {
        chunkTrackInPk[t] = peaks[t];
        chunkTrackPk[t] = mixActive && t < kMixTracks ? mixerEngine.blockTrackPeak (t) : peaks[t];
        uiLevel[t].store (peaks[t], std::memory_order_relaxed);
        uiTrackInstr[t].store (voices[t].instr, std::memory_order_relaxed);
    }
    for (int j = 0; j < kJamVoices; ++j)
        uiJamPos[j].store (voices[kMaxTracks + j].active ? (int) voices[kMaxTracks + j].pos : -1, std::memory_order_relaxed);
    float pkL = 0, pkR = 0;
    for (int i = 0; i < numSamples; ++i) { pkL = std::max (pkL, std::abs (left[i])); pkR = std::max (pkR, std::abs (right[i])); }
    uiOutL.store (pkL, std::memory_order_relaxed);
    uiOutR.store (pkR, std::memory_order_relaxed);
    // (MF-007) the taps' tail: renewed while the output is heard (-96 dBFS), then counted down
    tapTail = std::max (pkL, pkR) > 1.6e-5f ? (int) (0.25 * sampleRate) : std::max (0, tapTail - numSamples);
    uiLed = ledOn;
    uiSpeed = speed; uiTempo = tempo;
    for (auto& g : volGl) g.advance (numSamples);   // (PW.4: the VOL and OUT glides move on by this chunk)
    for (auto& g : outGl) g.advance (numSamples);
    for (int i = 0; i < kMaxInstruments; ++i) if (breakSet[i]) breakGl[i].advance (numSamples);
}

} // namespace prv
