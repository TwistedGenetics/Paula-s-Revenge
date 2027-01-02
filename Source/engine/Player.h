// Paula's Revenge - replayer and Paula-style output stage
#pragma once

#include "Song.h"
#include "Mixer.h"
#include "LiveFx.h"
#include "PluginSynth.h"
#include "CvOut.h"
#include "DelayLine.h"
#include "Blep.h"
#include "MegaFilter.h"
#include <atomic>
#include <array>

namespace prv
{
static_assert (kMixTracks == kMaxTracks, "one mixer strip per track");

// Akai output filter corners (Hz); see README for where these come from
constexpr double kS950Cutoff  = 16000.0;
constexpr double kS1000Cutoff = 19500.0;

struct PaulaOptions
{
    // A500/A1200/A4000/Clean: Amiga Paula. S950/S1000: Akai samplers (see README)
    // (new models go on the end: the number is saved)
    enum class Model { A500, A1200, Clean, S950, S1000, A4000 };
    Model model        = Model::A500;   // analogue output filter model
    bool isAkai() const { return model == Model::S950 || model == Model::S1000; }
    bool isAmiga() const { return model == Model::A500 || model == Model::A1200 || model == Model::A4000; }
    // Paula's staircase as band-limited steps (every Paula model with STEPPED on)
    bool usesBlep() const  { return ! isAkai() && zeroOrderHold; }
    // below volume 64 a real Paula moves sample changes onto its 55.4 kHz grid
    bool snapsVolume() const { return isAmiga() && zeroOrderHold; }
    // what the model actually does with the Amiga options
    bool stepped() const   { return model == Model::S950 ? true : model == Model::S1000 ? false : zeroOrderHold; }
    int  dropBits() const  { return model == Model::S950 ? 4 : model == Model::S1000 ? 0 : (eightBit ? 8 : 0); }   // 16 - bit depth
    bool crunches() const  { return isAmiga() && crunch8ch && eightBit; }   // 8CH GRIT in effect
    bool  zeroOrderHold = true;         // stepped Paula playback (vs. linear interpolation)
    bool  eightBit      = true;         // quantise sample data to 8 bits
    bool  crunch8ch     = true;         // 8CH GRIT: tracks 1+5, 2+6... mixed the OctaMED 8-channel way (at full level)
    float stereoSep     = 0.2f;         // 0 = everything centred, 1 = hard Amiga L-R-R-L panning
    // (PW.4 C04) the old top-right MASTER (0 .. 2, applied here in the output stage - so in every render and export too) is MONITOR now:
    // the listening level, applied by the processor after everything and never in a render (PaulaProcessor::monitor). What is left
    // here is a level for the test and study tools only (before the safety limiter, where MASTER was); the app never sets it
    float studyGain     = 1.0f;
    // (PW.14 review, NEW-108) for a render only: the buffer the song is being heard with, and the rate. Automation, modulation and glides move once a buffer, so a
    // render works in the same ones - as long in time at another sample rate. 0: not known (no sound card has run): kNoDeviceBlock, as every export was before
    int    heardBlock   = 0;
    double heardRate    = 0.0;
    static constexpr int kNoDeviceBlock = 1024;
    int renderBlock (double rate) const { return heardBlock <= 0 ? kNoDeviceBlock : std::clamp (heardRate > 0.0 && rate > 0.0 ? (int) std::lround (heardBlock * rate / heardRate) : heardBlock, 16, 8192); }
};

// Simple filters used by the output stage
struct OnePole
{
    float a = 0, z = 0;
    void setLowpass (double fc, double fs) { a = (float) (1.0 - std::exp (-2.0 * kPi * fc / fs)); }
    float lp (float x) { z += a * (x - z); return z; }
    float hp (float x) { z += a * (x - z); return x - z; }
    void reset() { z = 0; }
};

// first-order section from an analogue prototype H(s) = (1 + s/wz) / (1 + s/wp), bilinear
// (wz = 0: a plain RC low-pass). Used for the measured Amiga output responses.
struct FirstOrder
{
    double b0 = 1, b1 = 0, a1 = 0, z1 = 0;
    void set (double poleHz, double zeroHz, double fs)
    {
        const double k = 2.0 * fs;
        const double wp = 2.0 * kPi * poleHz;
        const double cz = zeroHz > 0 ? 1.0 / (2.0 * kPi * zeroHz) : 0.0, cp = 1.0 / wp;
        // (1 + cz s) / (1 + cp s), s = k (1 - z^-1) / (1 + z^-1)
        const double a0 = 1.0 + cp * k;
        b0 = (1.0 + cz * k) / a0; b1 = (1.0 - cz * k) / a0; a1 = (1.0 - cp * k) / a0;
    }
    float process (float x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y; return (float) y; }
    void reset() { z1 = 0; }
};

struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1 = 0, z2 = 0;
    void setLowpass (double fc, double q, double fs)
    {
        const double w = 2.0 * kPi * fc / fs, cw = std::cos (w), alpha = std::sin (w) / (2.0 * q);
        const double a0 = 1.0 + alpha;
        b0 = (1.0 - cw) * 0.5 / a0; b1 = (1.0 - cw) / a0; b2 = b0;
        a1 = -2.0 * cw / a0; a2 = (1.0 - alpha) / a0;
    }
    float process (float x)
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return (float) y;
    }
    void reset() { z1 = z2 = 0; }
};

class Player
{
public:
    static constexpr int kJamVoices = 4;
    static constexpr int kVoices    = kMaxTracks + kJamVoices;

    enum class Mode { Stopped, Song, Block };

    Player();

    void setSampleRate (double sr);
    // (PW.20) BREAK LAB's MIX: its preview in place of the destination track's own notes - through the instrument's VOL, effects and OUT, the track, sends, groups and master there are. The
    // preview's pattern is played live by a player of its own, as a DRUM LAB's is, on the song's ticks: groove, tempo, rolls and late notes are the song's own, nothing is made beforehand and
    // nothing jumps. By itself while the song is stopped. No note, mute or route of the song is touched: it is gone with setFeed (nullptr), STOP, or another song. One hit, or the break once:
    // l / r, over the track's notes, not instead of them. The caller keeps the feed alive, and swaps it under the lock
    static constexpr int kLayerLateMost = 1920;           // (the earliest a layer comes before its hit: 10 ms at 192 kHz)
    struct Feed { Feed(); ~Feed(); std::vector<float> l, r; int instr = 0, track = 0, lines = 0; std::unique_ptr<Song> song; std::unique_ptr<Player> player; };
    void setFeed (const Feed* f, bool goOn = false);      // goOn: from where the last one is, with what sounds
    std::atomic<int> uiFeedPos { -1 }; std::atomic<float> uiFeedPeak { 0.0f };   // (a pattern: thousandths of a line; else samples. The peak: since the page last took it)
    std::atomic<int> uiFeedShared { -1 };   // (PW.21) the song plays the preview's instrument on this track too, through the effects they share: the preview is heard there as well. -1: it isn't so
    bool bare = false;                                    // (the preview's own making) without the machine's output filter and the safety limiter: they come after the mixer
private:
    int feedShares() const;   // (PW.21: the track the song itself plays the preview's instrument on, which keeps its bus; -1: none)
    int64_t songOn[kMaxInstruments] {}; int8_t songOnTrack[kMaxInstruments] {};   // (when the song last started a sample of it, and on which track + 1; 0: never)
    const Feed* feed = nullptr; size_t feedAt = 0; double feedLeft = 0, feedAge = 0; bool feedRuns = false; int feedWas = -1; bool feedWasDirect = false; float feedL = 0, feedR = 0;   // (feedWas: where its instrument's bus went before)
    struct FeedTick { int at = 0, line = 0, speed = 6, tempo = 125; bool row = false; double over = 0, remain = 0; } feedTicks[64]; int feedTickN = 0;
    struct NoteAt { int at; int note; float vel; } noteLog[64]; int noteLogN = 0;   // (a preview's own player: what its notes set off in the song's modulators; vel < 0: a note-off)
    void logNote (int note, float vel) { if (bare && inner && noteLogN < 64) noteLog[noteLogN++] = { chunkPos, note, vel }; }
    void carryOn (Player& from);              // (under the lock; `from` is about to go) the same preview changed: what sounds goes on, and the place in the pattern
    float playFeed (int numSamples, int nt);
    // what is stopped by hand while it sounds - a layer's sample taken out or replaced, a voice taken over, a preview - isn't cut from the level it is at: that level goes to nothing over a
    // moment, in its own way out. The sound that takes its place is never touched
    struct Ease { float l = 0, r = 0; int left = 0, len = 1, ch = 0, ins = -1; }; static constexpr int kEases = 64; Ease eases[kEases]; int easeN = 0;
    void ease (float l, float r, int ch, int ins, double ms = 2.0);
    bool feedHolds (int ch) const { return feed != nullptr && feed->lines > 0 && feed->track == ch; }
    void feedOff();
    // (PW.21, s7) the preview is over and its instrument's effects still ring: they ring out where they were heard, then the bus goes back. A note of that instrument takes it at once
    struct Ring { int8_t track = -1, was = 0; bool direct = false; int quiet = 0; } ring[kMaxInstruments];
    void ringBack (int ins, int numSamples);
    BlockGlide breakGl[kMaxInstruments]; bool breakSet[kMaxInstruments] {};
public:
    int  layersSounding() const { int n = 0; for (auto w : layerBusy) n += std::popcount (w); return n; }   // (tests, diagnostics)
    int  layersCut = 0, layersPeak = 0;   // (a layer stopped for want of a voice; the most at once)
    void setSong (const Song* s) { song = s; feedOff(); dropTails(); forgetLines(); outSnap = true; autoBaseN = 0; }   // (DSP-Lab round 15: a tail must never read the next song's data; item 29: OUT taken as it is)
    const Song* getSong() const { return song; }

    void playSong (int seqPos = 0, int line = 0);
    void playBlock (int block, int line = 0);
    // LIVE MODE: this block next - when the line playing reaches a multiple of quantLines (or the block's end;
    // 0 = at the next line), it starts from its top and loops. queuedBlock: -1 = none waiting
    void queueBlock (int block, int quantLines) { queued = block; queueQuant = quantLines; }
    int  queuedBlock() const { return queued; }
    LiveFx& liveFx() { return live; }
    // While playing a block: move to block `b` at the same line and tick (no restart). False if not in block play.
    bool switchBlock (int b);
    // (v0.79) GO TO A BLOCK while playing, in time: block play (or the song) plays to the end of the block playing,
    // then `b` takes over from its top and loops - nothing restarts. The block already playing: the song stays on it
    // (block play from here, from the same line); in block play, a block waiting is called off. False if stopped
    bool cueBlock (int b);
    int  playingBlock() const { return block; }
    // (Production Workflow items 16 + 50, D11) SONG play goes to song position `pos`: NOW - at the next line, from the position's
    // top - or when the block playing ENDS (its last line, a Dxx / Bxx that ends it early, or the end of a marked line loop). Song
    // play goes on from there; a marked song loop isn't moved. -1 calls a waiting jump off. False (nothing waits) unless the song
    // is playing. The request - position, NOW or not, and the block that position played when asked - is one atomic word, so the
    // audio thread never sees half of a replacement; it takes it with a compare-exchange (a replacement in between wins and is
    // taken at its own moment). If the arrangement changed under it (the position gone, or playing another block), it's called off.
    // Called under the processor's lock like queueBlock / cueBlock; the reads below need no lock (the editor paints from them)
    bool cueSongPos (int pos, bool now);
    struct CuedJump { int pos = -1; bool now = false; int block = -1; };
    CuedJump cuedSong() const   { return unpackJump (cuedJump.load (std::memory_order_acquire)); }
    int  cuedSongPos() const    { return cuedSong().pos; }
    bool cuedSongNow() const    { return cuedSong().now; }
    // where playback is heard (the block, and the line with the part of it done) - for the AUTOMATION panel
    std::atomic<int> uiEnvBlock { -1 };
    std::atomic<int> uiTblSource[kVoices], uiTblRow[kVoices];   // (NEW-032; set in the constructor)
    std::atomic<float> uiEnvPos { -1.0f };
    void stop();
    Mode getMode() const { return mode; }

    // Loop lines from..to (inclusive) of one block while playing; block < 0 = off.
    // Bxx/Dxx inside the loop are ignored so it keeps going round.
    void setLineLoop (int blockIndex, int from, int to);
    int  loopBlock() const { return lpBlock; }
    // Loop song positions from..to while playing the song; from < 0 = off. When the
    // play position is outside the range, it goes there at the end of the current block.
    void setSongLoop (int from, int to) { songLoopFrom = from; songLoopTo = std::max (from, to); }
    int  songLoopStart() const { return songLoopFrom; }
    int  songLoopEnd() const { return songLoopTo; }
    int  loopFrom() const { return lpFrom; }
    int  loopTo() const { return lpTo; }
    bool isPlaying() const { return mode != Mode::Stopped; }
    // where playback is right now, to the fraction of a line (call under the lock / on the audio thread):
    // the row that's sounding (it can be before the line the UI shows, which moves on a tick early)
    struct PlayPos { bool playing = false; int seqPos = 0, block = 0; double line = 0; int speed = 6;
                     int pass = 0; };   // pass: +1 each time playback goes back (the song's end, a looping block, loop lines)
    PlayPos playPos() const;
    // (v0.93) a note recorded live and QUANTISEd onto a line playback hasn't reached yet: it was heard as it was played,
    // so that cell doesn't trigger again when playback gets there this time round (once; any thread)
    // (tests) what a track's voice is playing
    int  voiceNote (int ch) const   { return ch >= 0 && ch < kVoices ? voices[ch].note : 0; }
    bool voiceActive (int ch) const { return ch >= 0 && ch < kVoices && voices[ch].active; }
    void skipOnce (int track, int block, int line)
    {
        if (track >= 0 && track < kMaxTracks) skipCell[track].store (block * 1024 + line + 1, std::memory_order_relaxed);
    }
    std::array<std::atomic<int>, kMaxTracks> skipCell {};

    // Live note preview (keyboard / MIDI). Uses its own voices. start/end
    // (in samples) limit playback to a region; loopRegion loops it.
    void jamNoteOn (int note, int instrIndex, int velocity127 = 127, int start = -1, int end = -1, bool loopRegion = false);
    // Play the instrument from sample `pos` with its own loop (ping-pong too): loop auditioning.
    void jamNoteFrom (int note, int instrIndex, int pos);
    // (PW.13, Drum Lab latency; under the processor's lock) a DRUM LAB is about to be heard from its page or the keys. Its sound goes through the track you are on, which waits
    // for the slowest effect in the song so that everything the song plays lines up. While the song plays the pattern this is what keeps it in time (DIRECT AUDITION too: it
    // would be early). With nothing to line up with - the song stopped, or a single drum tried out - it goes straight out instead when that wait would be felt (5 ms), at the
    // track's level, without the track's effects; the master's stay. `follows`: it plays along with the song
    void routeLab (int instrIndex, bool follows);
    bool labIsStraight (int instrIndex) const { return instrIndex >= 0 && instrIndex < kMaxInstruments && labStraight[instrIndex]; }
    // how much later than the sample clock it is heard (what the page's step marker waits for)
    int  labLatency (int instrIndex) const { return labIsStraight (instrIndex) ? mixerEngine.returnStemOffset() : mixerEngine.totalLatency(); }
    void jamNoteOff (int note);
    void jamAllOff();
    // HOLD KEYS (v0.73): a note played stays on after its key comes up; the same note again lets it go. (On a
    // laptop, the trackpad stops while a key's held - this keeps the hands free.) Turning it off lets all go.
    void setHoldKeys (bool on) { if (holdKeys && ! on) jamAllOff(); holdKeys = on; latched.fill (false); }
    bool isHoldKeys() const { return holdKeys; }
    // a phrase heard from its editor (the song playing or not), from `note` (C-3 = as written)
    void previewPhrase (int instrIndex, int phraseIndex, int note = 37);
    // (v0.99) TABLE: play an instrument's note with its table from its page (on the phrase preview voice), and stop it
    void previewTable (int instrIndex, int note = 37);
    // (Test Build 4) the TABLE BANK's audition: instrument instrIndex's note with bank slot `slot` (0-254)'s table
    void previewBankTable (int slot, int instrIndex, int note = 37);
    void stopTablePreview();
    int previewTableSource() const   { return tableInstrument (kMaxTracks + kJamVoices - 1); }   // (whose table the preview plays)
    // (NEW-032) the same for the message thread: published at the end of each render block as relaxed atomics (the TABLE
    // page's playing-row light reads only these). The plain accessors above are for the audio thread and the tests.
    int uiTableRow (int voice) const    { return voice >= 0 && voice < kVoices ? uiTblRow[voice].load (std::memory_order_relaxed) : -1; }
    int uiTableSource (int voice) const { return voice >= 0 && voice < kVoices ? uiTblSource[voice].load (std::memory_order_relaxed) : -1; }
    int uiPreviewTableRow() const       { return uiTableRow (kMaxTracks + kJamVoices - 1); }
    int uiPreviewTableSource() const    { return uiTableSource (kMaxTracks + kJamVoices - 1); }
    // (tests) a track's table: the row it's on (-1 none), its source (0-62 an instrument, kTableSourceBank + n a bank slot),
    // and the semitones / level its rows have set
    int tableRow (int track) const   { return track >= 0 && track < kVoices && voices[track].tblInstr >= 0 ? voices[track].tblRow : -1; }
    int tableInstrument (int track) const { return track >= 0 && track < kVoices ? voices[track].tblInstr : -1; }
    int tableSemis (int track) const { return track >= 0 && track < kVoices ? voices[track].tblSemis : 0; }
    int tableVol (int track) const   { return track >= 0 && track < kVoices ? voices[track].tblVol : 64; }
    int previewTableRow() const      { return tableRow (kMaxTracks + kJamVoices - 1); }
    void stopPhrasePreview();
    int  previewPhraseLine() const { return phrase[kMaxTracks].instr >= 0 ? phrase[kMaxTracks].line - 1 : -1; }   // the line it last played (-1 = none)
    int  previewPhraseIndex() const { return phrase[kMaxTracks].instr >= 0 ? phrase[kMaxTracks].index : -1; }

    // Render stereo audio. Caller must make sure the song is not modified meanwhile.
    void render (float* left, float* right, int numSamples);

    // External tempo control (plugin host sync)
    void setTempoOverride (double bpm) { tempoOverride = bpm; }
    // an outside tempo in beats a minute (4 lines a beat): MIDI CLOCK; 0 = the song's own again
    void setBeatTempo (double beatBpm) { tempoOverride = beatBpm > 0 ? beatBpm * std::max (1, speed) / 6.0 : 0.0; }
    double beatTempo() const { return (tempoOverride > 0 ? tempoOverride : (double) tempo) * 6.0 / std::max (1, speed); }
    void setLed (bool on) { ledOn = on; uiLed = on; }

    PaulaOptions options;
    std::atomic<bool> mute[kMaxTracks] {};

    // the mixer (EQ, inserts, sends) used when the song's mixer isn't flat
    MixerEngine& mixer() { return mixerEngine; }
    // the EQ's spectrum display at instrument level: that instrument's sound (after its UTILITY and
    // its own inserts), on its own (source = instrument index, -1 = none wanted)
    AudioTap insTap;
    // the song's plug-in instruments
    SynthRack& synths() { return rack; }
    // which track's mixer strip a plug-in instrument plays into right now
    int synthOutputTrack (int instrument) const;
    // (Production Workflow item 9) TRACK ORDER: what the player and its mixer hold for each track - its voice and band-limited channel,
    // its knob lanes, its sample line, the instruments that last played on it - moved with its track (perm[t] = where track t goes).
    // Under the audio lock, while stopped (the caller's rule); swaps only
    void permuteTracks (const std::array<int, kMaxTracks>& perm);
    // (v1.01) the track the cursor is on (the editor keeps it up to date): a plug-in or built-in instrument on AUTO
    // plays the notes you play on the keys out of this track's strip, and starts out there; -1 = none
    std::atomic<int> jamTrack { -1 };
    // (Production Workflow, PW CP2 review s3: live audition) a sample instrument's keys (computer keyboard / MIDI) go through the selected
    // track's strip - its effects, level, sends and delay compensation - as a plug-in instrument's do; DIRECT AUDITION (an app setting)
    // keeps them out of the mixer's tracks, as before. Each key voice has one path. The sample browser's preview is separate (unchanged)
    std::atomic<bool> directAudition { false };
    int keysTrackNow() const;                                 // the track the keys play through now (-1: direct)
    double rateFactor (const Instrument&) const;   // how fast a sample plays at C-3 (its rate, cents, BEAT SYNC)
    // an instrument switched on/off: by its ON button, or by an automation knob while playing
    bool instrumentIsOn (int instrument) const;
    bool instrumentSends (int instrument) const;   // (its notes go out: on, and - item 41 - not an external instrument soloed out)
    void setInstrumentOn (int instrument, int state);   // (audio lock) 0 = off, 1 = on, -1 = back to its ON button
    void resetSwitches();   // automated on/off of effects and instruments back to their buttons
    int  instrumentOnOverride (int instrument) const { return instrument >= 0 && instrument < kMaxInstruments ? instOnOv[instrument] : -1; }
    // (Production Workflow item 41) SOLO by instrument: bit i = instrument i + 1 soloed (the message thread sets it). While any bit is set,
    // every other instrument is silent wherever it plays - on any track, from the keys - after its own EQ and effects (OUT's place,
    // ramped over one block: no click), so a soloed instrument keeps its tracks' strips, groups, sends and returns. An external
    // instrument (MIDI / CV OUT) soloed out plays no notes and its sounding ones get their note-offs. A working aid: not in the song
    std::atomic<uint64_t> instSolo { 0 };
    bool soloedOut (int instrument) const
    {
        const uint64_t m = instSolo.load (std::memory_order_relaxed);
        return m != 0 && (instrument < 0 || instrument >= kMaxInstruments || ((m >> instrument) & 1) == 0);
    }
    // (item 34) a Player inside an instrument (DRUM LAB): it has no clock of its own - runTick is the song's tick, at the sample render() starts with - and no output
    // stage: what it plays goes into the song's own channel. steps: its lines' rolls and delays. All off in the song's own Player, which never sets them
    bool inner = false; const struct StepSource* steps = nullptr;
    // ... and what the song's modulation and automation add to each lane's own knobs: null in every other Player (nothing read, nothing changed)
    struct LaneMove { bool any = false, volFull = false; float vol = 1.0f, pan = 0.0f, start = 0.0f, end = 0.0f, loopStart = 0.0f, loopLen = 0.0f; double pitch = 1.0; uint32_t shapeOn = 0; float shape[kModInstShapes] {}; };
    const LaneMove* laneMoves = nullptr; static constexpr int kLaneMoves = 16;
    const LaneMove* laneMove (int ins) const { return laneMoves != nullptr && ins >= 0 && ins < kLaneMoves && laneMoves[ins].any ? laneMoves + ins : nullptr; }
    bool laneFull[kLaneMoves] {};       // (VOLUME set to nothing and moved: vol is the level itself, over a full VOL - volFull)
    float laneLoop[kLaneMoves][2] {};   // (LOOP START / LENGTH moved: as they were when the drum was struck)
    double lanePitch (int ins) const { const auto* m = laneMove (ins); return m != nullptr ? m->pitch : 1.0; }
    void runTick (int newSpeed, int newTempo, double tempoOverrideNow, double remain) { speed = std::max (1, newSpeed); tempo = newTempo; tempoOverride = tempoOverrideNow; innerTick = true; innerRemain = remain; }
    void startInner (int newBlock, int fromLine = 0);                          // that block from its top, at the next tick; what sounds rings on
    // (PW.13) FOLLOW SONG GROOVE, for the Player that plays a kit: which feel (0: straight), how much, and the song's line this row belongs to
    bool kitLateLegacy = false;                               // (NEW-105: as the song it is in)
    int kitAntiClick = 0;                                // (PB-008: the same)
    bool lateLevels() const { return inner ? ! kitLateLegacy : ! song->lateLevelLegacy; }
    int  stepGroove = 0, stepGrooveAmount = 0, stepGrooveLine = 0;
    void haltInner() { setMode (Mode::Stopped); }             // no more lines; what sounds rings on
    bool innerAtLine() const { return tick == 0 && firstTickOfRow; }
    int  innerLine() const { return line; }
    void strikeTrack (int ch, const Cell& c) { if (song != nullptr && ch >= 0 && ch < kMaxTracks) { const auto m = mode; if (rowLen <= 0) rowLen = samplesPerTick() * speed; processCell (ch, c); if (mode != m) setMode (m); } }
    bool forceMixPath = false;    // tests (and stem renders): use the mixer path even when flat
    CvBus cv;                     // CV out: the app points this at the interface's outputs for each render (all null: no CV)

    // the value an automation knob was last set to by the pattern (-1 = not yet); kind 0 = track knob, 1 = instrument knob
    float laneValue (int kind, int a, int b) const
    {
        if (kind == 0) return a >= 0 && a < kMaxTracks && b >= 0 && b < kTrackKnobs ? trackLanes[a][b].cur : -1.0f;
        return a >= 0 && a < kMaxInstruments && b >= 0 && b < kInstrumentKnobs ? instLanes[a][b].cur : -1.0f;
    }

    // stem renders: called after each block with every track (0..15, after its fader), the two returns (16, 17), the eight groups
    // (18..25, after their faders - Production Workflow PW08, only while the groups run) and the master (26)
    struct StemTap
    {
        virtual ~StemTap() = default;
        virtual void add (int stem, const float* left, const float* right, int numSamples) = 0;
    };
    StemTap* stemTap = nullptr;
    // (PR-AUD-019 / -022) told at the start of every render chunk where the song is - for hosted plug-ins' play head
    struct TransportListener
    {
        virtual ~TransportListener() = default;
        virtual void chunkTransport (double ppq, double bpm, bool playing, double sampleRate) = 0;
    };
    TransportListener* transportListener = nullptr;
    // (PR-AUD-025) renders only: the stems delayed so every one lines up with the master (made the first time a render
    // taps stems - never on the audio thread, which has no stem tap)
    struct StemAlign { DelayLine line[kMaxTracks + kReturns + kGroups]; std::vector<float> l, r; };
    std::unique_ptr<StemAlign> stemAlign;
    bool stemsBeforeMixer = false;   // bounces: the tracks before their mixer strips (no master)
    bool skipInstrumentFx = false;   // bounces: the instruments' own inserts left out
    // bounces: the range has ended - plug-in notes and looped samples are let go (one-shots ring on)
    void releaseForTail();
    static constexpr int kStems = kMaxTracks + kReturns + kGroups + 1;
    static constexpr int kGroupStem0 = kMaxTracks + kReturns;   // (PW08) group g's stem: kGroupStem0 + g

    // samples the whole output is late by (plug-in delays, MIDI-out lead)
    int latencySamples() const { return mixerEngine.totalLatency(); }
    int instrumentsLate() const { return uiInstLate.load (std::memory_order_relaxed); }   // (D16: the slowest instrument's own delay - keys played DIRECT wait for it)
    // (PR-AUD-008) effects / synths / tracks later than delay compensation can follow (it clamps them): how many, the worst
    int latencyOverLimit() const      { return mixerEngine.latencyOverLimit(); }
    int latencyOverLimitWorst() const { return mixerEngine.latencyOverLimitWorst(); }

    // Read by the UI
    std::atomic<int>   uiSeqPos { 0 }, uiBlock { 0 }, uiLine { 0 }, uiTempo { 125 }, uiSpeed { 6 };
    std::atomic<bool>  uiLed { false };
    std::atomic<int>   songWraps { 0 };   // counts each time the song loops back (or stops on F00)
    // (Mac feedback MF-003) the playback mode (Mode as an int), published wherever it changes - the window lights SONG / BLOCK
    // from this, whatever started or changed the playback (a click, a key, MIDI, the song's own end)
    std::atomic<int>   uiMode { 0 };
    std::atomic<float> uiLevel[kMaxTracks] {};
    // live feedback: each track's sound (a ring the UI's scopes read) and a count of its notes (the flashes)
    static constexpr int kScopeLen = 2048;
    float uiScope[kMaxTracks][kScopeLen] {};
    std::atomic<uint32_t> uiScopeWrite { 0 };              // where the next sample goes (all tracks)
    std::atomic<int> uiNotes[kMaxTracks] {};
    std::atomic<bool> uiKeySounding { false };   // (PW.12) a note played by hand is sounding (after the last block)
    std::atomic<float> uiOutL { 0.0f }, uiOutR { 0.0f };   // output peaks of the last block
    std::atomic<int> uiInstLate { 0 };                     // (D16) instrumentsLate()
    std::atomic<int>   uiJamPos[kJamVoices] {};             // jam voice positions (-1 = silent), for playheads
    std::atomic<int>   uiJamInstr[kJamVoices] {};
    std::atomic<int>   uiTrackInstr[kMaxTracks] {};         // the instrument each track last played (-1 none)

    // (Production Workflow item 55, VDC - PW CP2 review s2) the position as it is HEARD, kept apart from the scheduling position
    // (uiSeqPos / uiBlock / uiLine above, which lead by the delay compensation and by one tick). Each row's first sample is stamped on
    // a sample clock (samples rendered since this Player was made; int64: 3 million years at 192 kHz) into a history of kPosRing rows
    // - 40 s at the fastest row rate (255 BPM, speed 1: 102 rows a second), far more than the largest compensated latency (the
    // mixer's alignment, 65,535 samples a track) plus a device's. STOP is stamped too. Written by the audio thread, or under the
    // processor's lock (stop); read on any thread without a lock (a sequence number per entry: a torn read is rejected)
    static constexpr int kPosRing = 4096;
    struct ShownPos { bool valid = false, playing = false; int seqPos = 0, block = 0, line = 0; int64_t clock = 0; };
    ShownPos shownAt (int64_t audibleClock) const;           // the row that was playing at that clock (audibleClock: on this clock)
    int64_t sampleClock() const { return clockPublished.load (std::memory_order_acquire); }   // the end of what has been rendered
    uint64_t positionStamps() const { return posCount.load (std::memory_order_acquire); }      // (tests) rows stamped so far

    // (Production Workflow items 22 + 54, PW CP2 review s9) what each instrument is doing, on the same sample clock: a bit per instrument
    // (bit i = instrument i + 1). TRIGGERED: a note of it started in that stretch (a muted track's or a volume-0 note too - it was
    // played). SOUNDING: its sound came out above kActivityFloor on a track that is heard (or the keys) - measured on what it rendered,
    // never counted from note-ons, so a note at volume 0, a muted track, a finished one-shot and a release tail tell them apart.
    // One entry per rendered chunk; read without a lock as the positions are
    static constexpr int   kActRing = 4096;
    static constexpr float kActivityFloor = 0.0003f;          // (-70 dBFS)
    struct Activity { bool valid = false; uint64_t sounding = 0, triggered = 0; };
    // sounding: in the chunk heard at audibleClock; triggered: any note start heard within flashSamples before it (and at it)
    Activity activityAt (int64_t audibleClock, int64_t flashSamples) const;
    // (mixer stages 10 / 11; item 39; CP10 review s2-3) ONE set of meters for every view - the pattern's track meters, the mixer's strips,
    // the GROUPS page - each channel measured at one point: a track after its strip (EQ, inserts, fader; with the mixer flat: its sum, the
    // same thing), a group after its fader, a return after its fader, the output after everything; and a track's input (before its strip)
    // kept apart, so an overload inside a channel isn't hidden or mistaken for one at its output. Each rendered chunk's peaks, stamped on the
    // sample clock with how long each point is before the output (its delay compensation still to come): meterSpan gives the loudest of
    // each heard between two OUTPUT clocks (what's coming out of the speakers then), so a meter moves with the sound, not ahead of it
    static constexpr int kMeterRing = 4096;
    struct Meters
    {
        bool valid = false; float track[kMaxTracks] {}, trackIn[kMaxTracks] {}, group[kGroups] {}, ret[kReturns] {}, outL = 0.0f, outR = 0.0f;
        // (item 39, CP15 review s10) the diagnostic metering points, heard when their sound is: a track before its fader; a group's and a
        // return's input (before EQ and inserts) and before its fader - while meterPointsWanted (else 0)
        float trackPre[kMaxTracks] {}, groupIn[kGroups] {}, groupPre[kGroups] {}, retIn[kReturns] {}, retPre[kReturns] {};
    };
    std::atomic<bool> meterPointsWanted { false };   // (item 39: the MIXER's metering point isn't POST FADER)
    Meters meterSpan (int64_t fromOutClock, int64_t toOutClock) const;
    Meters meterSpanReference (int64_t fromOutClock, int64_t toOutClock) const;   // (tests only: every entry kept, no early end)
    bool meterPlantAfterLimiter = false;   // (planted control only: the master measured after the limiter, as before the PW.8 review)
    bool meterPlantOldScan = false;   // (planted control only - PRV_ONLY=meterhistory: the scan before CP11 review B, ending at a newer chunk's delay)
    uint64_t meterStamps() const { return meterCount.load (std::memory_order_acquire); }   // (tests)
    bool actPlantCounter = false;   // (planted control only - Tests/EngineTest.cpp PRV_PLANT_ACTIVITY=counter: SOUNDING from note-ons)
    uint64_t actPlantHeld = 0;      // (the planted control's count: an instrument "sounds" from its first note-on)

private:
    struct PosStamp { std::atomic<uint64_t> seq { 0 }; std::atomic<int64_t> clock { 0 }; std::atomic<int32_t> seqPos { 0 }, block { 0 }, line { 0 }, playing { 0 }; };
    PosStamp posRing[kPosRing];
    std::atomic<uint64_t> posCount { 0 };
    std::atomic<int64_t> clockPublished { 0 };
    int  songLine = 0;                                       // (PW.13) the line of the row being played
    int64_t clockTotal = 0, chunkClock = 0;                  // (the audio thread's: rendered so far; this chunk's first sample)
    void stampPosition (int64_t clock, int seq, int blk, int ln, bool playing);
    struct ActStamp { std::atomic<uint64_t> seq { 0 }; std::atomic<int64_t> clock { 0 }; std::atomic<uint64_t> sounding { 0 }, triggered { 0 }; };
    ActStamp actRing[kActRing];
    std::atomic<uint64_t> actCount { 0 };
    uint64_t chunkSounding = 0, chunkTriggered = 0;          // (this chunk's, gathered as it renders; note-ons between chunks wait here)
    void markTriggered (int instr) { if (instr >= 0 && instr < kMaxInstruments) chunkTriggered |= (uint64_t) 1 << instr; }
    void markSounding (int instr, float l, float r) { if (instr >= 0 && instr < kMaxInstruments && (std::abs (l) > kActivityFloor || std::abs (r) > kActivityFloor)) chunkSounding |= (uint64_t) 1 << instr; }
    void stampActivity (int64_t clock);
    struct MeterStamp
    {
        std::atomic<uint64_t> seq { 0 }; std::atomic<int64_t> clock { 0 }; std::atomic<int32_t> len { 0 };
        std::atomic<int32_t> offTrack { 0 }, offIn { 0 }, offRet { 0 }, offGroup[kGroups] {};
        std::atomic<int32_t> offGroupIn[kGroups] {}, offRetIn[kReturns] {};   // (item 39)
        std::atomic<int64_t> reach { 0 };   // (CP11 review B) the latest any value of this chunk or an older one is heard: the scan's end
        std::atomic<float> track[kMaxTracks] {}, trackIn[kMaxTracks] {}, group[kGroups] {}, ret[kReturns] {}, outL { 0 }, outR { 0 };
        std::atomic<float> trackPre[kMaxTracks] {}, groupIn[kGroups] {}, groupPre[kGroups] {}, retIn[kReturns] {}, retPre[kReturns] {};   // (item 39)
    };
    std::unique_ptr<MeterStamp[]> meterRing { new MeterStamp[kMeterRing] };   // (on the heap: ~1 MB; made with the Player, never on the audio thread)
    std::atomic<uint64_t> meterCount { 0 };
    int64_t  meterReach = INT64_MIN / 4;                  // (the audio thread's running latest, for MeterStamp::reach)
    std::atomic<int64_t> meterCut { INT64_MIN / 4 };      // (the mixer last reset here: nothing measured before it is heard after it)
    uint32_t mixerResetsSeen = 0;
    float chunkTrackPk[kMaxTracks] {}, chunkTrackInPk[kMaxTracks] {};   // (the audio thread's: this chunk's, from renderChunk)
    bool  chunkMixed = false;
    void stampMeters (int64_t clock, const float* L, const float* R, int n);
    struct Voice
    {
        int  instr = -1;            // instrument index
        int  keyRoute = -1;         // (a key voice, live audition) the track it plays through, fixed at its note-on (-1: direct)
        bool active = false;
        double pos = 0;             // position in samples
        int  note = 0;
        int  finetune = 0;
        double period = 0;          // current base period
        double outPeriod = 0;       // period after arp/vibrato
        double targetPeriod = 0;    // tone portamento target
        int  volume = 64;
        int  outVolume = 64;
        int  pan = -1;              // -1 = Amiga default, 0..255 override
        // effect state
        uint8_t cmd = 0, param = 0, cmd2 = 0, param2 = 0;
        uint8_t portaSpeed = 0, vibSpeed = 0, vibDepth = 0, tremSpeed = 0, tremDepth = 0;
        uint8_t vibPos = 0, tremPos = 0, vibWave = 0, tremWave = 0, offsetMem = 0;
        int  loopRow = 0, loopCount = 0;
        int  delayTick = -1;        // note delay
        Cell delayedCell;
        float level = 0;
        int  jamNote = -1;
        // instrument shaping
        struct EnvState { int stage = 0; float level = 0, relStep = 0; };   // stage 0 idle,1 A,2 D,3 S,4 R
        EnvState ampEnv, fltEnv;
        struct Svf { float ic1L = 0, ic2L = 0, ic1R = 0, ic2R = 0, a1 = 1, a2 = 0, a3 = 0, k = 2; int count = 0; } svf;
        // playback region and direction
        double regionStart = -1, regionEnd = -1;   // slice / selection limits (samples), -1 = none
        bool   regionLoop = false;
        bool   reverse = false;
        bool   pingBack = false;                   // going backwards in a ping-pong loop
        double pitchMul = 1.0;                     // micro-tune
        // extended commands
        double glideStep = 0; int glideTicks = 0;
        int    gateTicks = -1;                     // Nxx countdown
        int    rollEvery = 0, rollVolStep = 0;     // Rxy
        int    fltType = -1; float fltCutoff = 20000.0f, fltRes = -1.0f;   // H/L/W/Q overrides
        float  drive = 0.0f; int crushBits = 0;    // Oxx / Zxx
        Cell   microCell; long long microDelay = -1; bool earlyDone = false;  // Mxx
        Cell   microNext; long long microNextDelay = -1, microAt = 0; double microNextLate = 0;   // (NEW-102) a second one waiting in the same line
        // a plug-in instrument's note on this track
        int    synthNote = -1, synthInstr = -1, synthVel = 100, lastBend = 8192;
        int    synthLineVol = 0;   // (v0.86) the note's line had a Cxx (1) or not (0) - ACID's accent
        int    synthChord[kMaxChordNotes] { -1, -1, -1, -1, -1, -1, -1, -1 };   // CHORD: the notes of slot xy
        bool   synthRootOn = true;                 // (a chord without +0 doesn't sound the played note)
        bool   chordLine = false;                  // 0xy on this line made a chord (no arpeggio)
        // switched off while sounding: fades out
        int    fadeOut = 0, fadeLen = 1;
        int    fadeShape = 0;       // (PB-008 study) 0: linear, as it always was. 1: raised cosine. Only a release tail has 1.
        bool   released = false;    // (PW.15, NOTE RELEASE: a tail that lives out its own release under the note that took its track)
        float  shaped = 1.0f;       // (PW.15) its VOL ENVELOPE's level now (1 with it off): what is left of its band-limited step has it too
        bool   fadeCmd = false;     // (PF-007) E3x / EFx is ending it, or has: nothing starts it again but a note
        double lateBy = 0;          // (PF-007) how far into its step the step's note starts, in samples (E30 lasts the rest of the step)
        int    prevInstr = -1;      // (PB-008 study) the instrument that was sounding before this row changed it
        // (PB-008 studies, checkpoint 6) whether the note has rendered a sample yet (a note replaced before it was ever
        // heard leaves no tail); the natural-termination guard's decision (-1 not yet, 0 no, 1 yes), length and gain
        bool   sounded = false;
        int8_t endGuard = -1;
        int    endGuardLen = 0;
        float  endGuardGain = 1.0f;
        // (v0.99) TABLE: the instrument whose table runs with this note (-1 none), the row, ticks to the next,
        // what its rows have set (semitones from the note, level 0-64) and each row's loops left (-1 not started)
        int    tblInstr = -1, tblRow = 0, tblWait = 0;
        bool   tblFresh = false;
        bool   tblReleased = false;   // (NEW-034) the note was ended on purpose: its table may not start it again
        int    tblSemis = 0, tblVol = 64, tblBaseVel = 100;
        double tblPitch = 1.0;
        // (Test Build 6, D1) with the song's NEW TABLE COMMANDS on: the table's own per-tick lane - a row's 0 / 3 / 4 / 5 / 6 /
        // 7 / A / G run on every tick it lasts, beside (and added to) the pattern's; its pitch on top of tblSemis, its tremolo
        // on top of tblVol; ED holds a row back. All zero when it's off, so a song from before plays as it did.
        uint8_t tblLaneCmd[2] {}, tblLaneParam[2] {};
        int     tblTicks = 0;                        // ticks since the table started (the arpeggio's step)
        double  tblGlideSemis = 0.0, tblModSemis = 0.0, tblGlideStep = 0.0;
        int     tblGlideTarget = 0, tblGlideSpeed = 0x10, tblTrem = 0;
        uint8_t tblVibPos = 0, tblTremPos = 0, tblVibSpeed = 0, tblVibDepth = 0, tblTremSpeed = 0, tblTremDepth = 0;
        int     tblDelayTicks = 0, tblDelayRow = -1;
        int    tblHops[kTableRows] { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
        int    synthShift = 0;   // a synth's note played this many semitones from the note (a TABLE's NOTE past its BEND)
        uint32_t layerHit = 0;   // (PW.20) the hit whose drum layers go with it (0: none)
        int    layerNext = -1;   // (PW.20) the next hit of the break this voice will reach by itself (-1: none - a slice ends before it)
        double layerWas = 0;     // (where it was a sample ago: a loop going round)
        bool   layerBack = false;   // (PW.21: layerNext counts the hits below it: it plays backwards)
    };

    // (PW.20, DrumLayers.h) LIVE DRUM LAYERS: a hit of a break with layers starts its kicks or snares in voices of their own, at the same sample, and they go where the break goes: its side and
    // pan, the instrument's VOL, effects and OUT, the same track. Only an instrument with a layer comes here: every other song runs the code it always did. A fixed number, nothing allocated
    struct LayerVoice
    {
        Voice v; const Instrument* smp = nullptr; int owner = 0, ins = -1, slot = 0; uint32_t hit = 0; int wait = 0, letIn = -1, late = 0; float gain = 0.0f, level = 0.0f, follow = 1.0f, outL = 0.0f, outR = 0.0f;   // (wait: samples until it starts; letIn: until it lets go)
        bool letting = false, begun = false; double inc = 1.0; int look = 0;
    };
    static constexpr int kLayerVoices = 96;
    LayerVoice layerVoices[kLayerVoices]; BlepChannel layerBlep[kLayerVoices];
    std::array<uint64_t, (kLayerVoices + 63) / 64> layerBusy {};
    static constexpr double kLayerStopMs = 5.0;
    bool layersSound = false, layersWait = false; int lateFor (const BreakLayers*) const; uint32_t layerSerial = 0; int layerLate[kMaxInstruments] {};   // (layerLate: samples the rest of an instrument waits for a layer that comes before its hit)
    XLine breakAlign[kMaxInstruments]; float layL[kMaxInstruments][MixerEngine::kMaxBlock] {}, layR[kMaxInstruments][MixerEngine::kMaxBlock] {};
    const Instrument* layerIn = nullptr;      // (while a layer renders: its sample)
    template <typename F> void eachLayer (F&& f) { for (size_t w = 0; w < layerBusy.size(); ++w) for (uint64_t m = layerBusy[w]; m != 0; m &= m - 1) f (layerVoices[w * 64 + (size_t) std::countr_zero (m)]); }
    void reachLayers (Voice& v);              // v plays on through the break: the next hit it comes to
    void startHit (Voice& v, int kind);
    void cutLayers (Voice& v);                // (ECx)
    void startLayers (Voice& v);              // v has just (re)started a note: its layers, if it has any
    void letGo (LayerVoice&, double ms = -1.0);   // (ms: at most; its own RELEASE otherwise)
    void dropLayer (LayerVoice&, bool eased = false);
    void releaseLayers (int from, int to, int ins, double ms, const Voice* keep = nullptr);
    bool renderLayer (LayerVoice&, float& l, float& r);   // false: it has ended
    double layerRelease (const LayerVoice&) const;
    void prepareLayers();                     // (each chunk)

    // PHRASE: a track playing an instrument's phrase (a block's track, from its note)
    struct PhraseRun { int instr = -1, root = 37, line = 0; double until = 0; int index = 0; };   // (index: which of its phrases)
    static constexpr int kPreviewRun = kMaxTracks;   // (phrase[kPreviewRun]: a phrase played from its editor, on the last jam voice)
    PhraseRun phrase[kMaxTracks + 1];
    Voice& phraseVoice (int run) { return run < kMaxTracks ? voices[run] : voices[kMaxTracks + kJamVoices - 1]; }
    bool phraseTriggering = false;              // (a phrase's own notes don't start phrases)
    void stepPhrases();
    void stepPhrase (int track);
public:
    int trackNote (int track) const { return track >= 0 && track < kMaxTracks ? voices[track].note : 0; }   // (tests) the note a track last started
    int phraseInstrument (int track) const { return track >= 0 && track < kMaxTracks ? phrase[track].instr : -1; }   // (UI) whose phrase a track is playing
    int phraseIndex (int track) const { return track >= 0 && track < kMaxTracks && phrase[track].instr >= 0 ? phrase[track].index : -1; }   // (tests, UI)
    int phraseLine (int track) const { return track >= 0 && track < kMaxTracks && phrase[track].instr >= 0 ? phrase[track].line : -1; }   // (tests, UI)
private:

    // automation: a value moving (or gliding) towards its target, one per knob
    struct Lane { float cur = -1.0f, target = 0.0f, step = 0.0f; int ticks = 0; };
    Lane trackLanes[kMaxTracks][kTrackKnobs];
    Lane instLanes[kMaxInstruments][kInstrumentKnobs];
    int  pendingGlide[kMaxTracks] {};          // Yxx: ticks for the next knob change on the track
    volatile int queued = -1, queueQuant = 16;   // LIVE MODE: the block launched next
    // (items 16 + 50) the song jump waiting: bit 63 waiting, bit 62 NOW, bits 32-47 the position, bits 0-31 the block it played
    std::atomic<uint64_t> cuedJump { 0 };
    static_assert (std::atomic<uint64_t>::is_always_lock_free, "the song jump word must be lock-free (audio thread)");
    static constexpr uint64_t kJumpWaits = (uint64_t) 1 << 63, kJumpNow = (uint64_t) 1 << 62;
    static uint64_t packJump (int pos, bool now, int block) { return kJumpWaits | (now ? kJumpNow : 0) | ((uint64_t) (uint16_t) pos << 32) | (uint32_t) block; }
    static CuedJump unpackJump (uint64_t w) { if ((w & kJumpWaits) == 0) return {}; return { (int) ((w >> 32) & 0xFFFF), (w & kJumpNow) != 0, (int) (uint32_t) w }; }
    void clearJump() { cuedJump.store (0, std::memory_order_release); }
    LiveFx live;                               // LIVE MODE: the held effects on the whole mix
    int  verbLines[kMaxTracks] {};             // REVERB THROW: as throwLines
    int  throwLines[kMaxTracks] {};            // DUB THROW: -1 open until the next note, > 0 lines still open, 0 closed
    bool feedbackRidden = false;
    void dubLine (int ch, const Cell&);         // (each line, each track: a throw closing)
    // CHOPPAGE on a track: Uxy holds FX pad x for y lines (0: to the next U), 9xx its setting, Sxx a slice
    int  chopPad[kMaxTracks] { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
    int  chopPadLines[kMaxTracks] {}, chopPadInstr[kMaxTracks] {};
    void chopLine (int ch);                     // (each line: a held pad's lines counting down)
    void chopRelease (int ch);
    bool chopCommand (Voice&, int ch, uint8_t cmd, uint8_t param, const Cell&);
    int  rowGlide = 0; bool knobSetThisRow = false;
    void setLane (Lane&, float value, int glide, int kind, int a, int b);
    void applyLane (int kind, int a, int b, float v);   // kind 0 = track knob (a = track, b = knob), 1 = instrument knob
    // graphical AUTOMATION: the heard block's envelopes, where it's got to (true: some are moving)
    bool applyEnvelopes();
    void releaseEnvelope (int target, int param);
    static constexpr int kMaxEnvTargets = 64;
    struct EnvTarget { int target, param; };
    EnvTarget envSet[kMaxEnvTargets]; int envSetCount = 0;
    int  instOnOv[kMaxInstruments];   // automated on/off of a plug-in instrument: -1 = its ON button
    void advanceAutomation();

    // plug-in instruments
    SynthRack rack;
    int  chunkPos = 0;                          // sample offset of events inside the current chunk
    CvSourceRunner cvRunner;                    // the song's CV SOURCES
    bool cvTrig[kMaxTracks] {}, cvRel[kMaxTracks] {}, cvWasPlaying = false;
    float cvKnobA[kMaxTracks] {}, cvKnobB[kMaxTracks] {};
    int  synthTrack[kMaxInstruments] {};        // the track that played the instrument's latest note (AUTO output; its inserts' output)
    // (live audition, PW CP3 review s3) an instrument with one shared processor - a built-in synth, a plug-in, an instrument with its
    // own inserts: its whole output goes one way. synthDirect: out of the tracks (its latest note was a key with DIRECT AUDITION, or
    // the selected track muted); synthBySong: its latest track came from the song's notes (while the song plays, a key doesn't move
    // it - that would move the song's notes too; a second processor for the keys is not made)
    bool synthDirect[kMaxInstruments] {}, synthBySong[kMaxInstruments] {};
    void routeKeysOf (int instr);
    struct JamSynth { int note = -1, instr = -1, midi = -1; };
    JamSynth jamSynth[16];
    float synthL[MixerEngine::kMaxBlock] {}, synthR[MixerEngine::kMaxBlock] {};
    const Cell* chordSource = nullptr;          // (a delayed note: the cell its 0xy came from)
    // latency: samples on a track wait for its plug-in instrument
    XLine sampleAlign[kMaxTracks];   // (CP11 review A: latency changes while playing are defined transitions - DelayLine.h, XLine)
    int  sampleDelay[kMaxTracks] {};
    // (v1.01) each plug-in instrument / instrument with its own inserts: how late its sound comes (the plug-in's latency
    // plus its inserts'), and how much more it waits so it lines up with the slowest thing on its track
    XLine instAlign[kMaxInstruments];
    int  instLate[kMaxInstruments] {}, instPad[kMaxInstruments] {};
    // (CP11 review A) an instrument's line not run in the last chunk (its chain or synth idle) starts afresh when it runs again - it never
    // plays what it held from before
    uint64_t chunkNo = 0, instAlignAt[kMaxInstruments] {};
    void alignInstrument (int ins, float* L, float* R, int n)
    {
        if (instAlignAt[ins] + 1 != chunkNo) instAlign[ins].forget();
        instAlignAt[ins] = chunkNo;
        instAlign[ins].process (L, R, n, labStraight[ins] ? 0 : labHeld[ins] ? std::min (instAlign[ins].maxDelay(), instPad[ins] + std::max (0, mixerEngine.totalLatency() - mixerEngine.returnStemOffset() - uiInstLate.load (std::memory_order_relaxed))) : instPad[ins]);
    }
    void alignInstruments (int numTracks);
    // (PW.13, Drum Lab latency) heard straight out, not waiting for the slowest effect of a song that isn't playing
    // (labHeld: the track you are on is muted, so it goes past the tracks - and waits here as long as they do, in time with the song)
    bool labStraight[kMaxInstruments] {}, labHeld[kMaxInstruments] {}; float labLevel = 1;
    // MIDI clock
    double ppq = 0;                              // song position in beats
    long long nextClock = 0;
    bool clockStartPending = false;
    bool clockOwner[kMaxInstruments] {};
    void updateSynths (int numSamples);
    void tickSynths();
    void sendClock (int kind, int offset);
    double positionInBeats (int seqPos, int line) const;
    bool isSynthVoice (const Voice& v) const;
    void synthTrigger (Voice& v, const Cell& cell, int ch);
    void synthRelease (Voice& v);
    void monoTakeOver (int instr, const Voice* keep);   // (Production Workflow item 28) MONO: the instrument's other notes end
    // (item 29) OUT in a voice's gain: only for an instrument without a bus of its own (with one it is applied on the bus, after its effects)
    // (item 29 / 41) a voice's OUT (and SOLO) gain when its instrument has no bus of its own: ramped across the block from the last block's
    // value, by the sample being made (chunkPos) - exactly the old 1 when nothing changes
    float voiceOut (int instr) const
    {
        if (instr < 0 || instr >= kMaxInstruments || instChain[instr]) return 1.0f;
        // (PW.4 C03) OUT glides over kGainGlideMs whatever the block's length; SOLO ramps across the block, as item 41 has it
        const float o = outGl[instr].at (chunkPos);
        const float w = outSoloWas[instr], n = outSoloNow[instr];
        return w == n ? o * n : o * (w + (n - w) * (float) (chunkPos + 1) * outRampInv);
    }
    void stopInstrumentNotes (int instrument);   // (its sounding notes end: samples fade over 5 ms, synths and external gear get note-offs)
    void synthRetrigger (Voice& v, int velocityChange);
    void synthBend (Voice& v);
    void synthAllOff();

    void resetVoices();
    void doTick();
    void processRow();
    void processCell (int ch, const Cell& cell);
    // ownTable: the note plays its own instrument's TABLE whether the table is switched on or not (the TABLE page's
    // preview) - in place of switching the song's table on and back around the call (PR-AUD-001: the player never writes the song)
    // forceSource: (the TABLE BANK's audition) a table source to play the note with, whatever the cell says
    void triggerNote (Voice& v, const Cell& cell, int ch, bool ownTable = false, int forceSource = -1);
    void triggerNoteInner (Voice& v, const Cell& cell, int ch);
    // (v0.99) TABLE
    int  tableSource (const Voice& v, const Cell& cell) const;   // whose table a note plays with (-1 none)
    void startTable (Voice& v, int ch, int instr);
    void stepTable (Voice& v, int ch);
    void applyTableRow (Voice& v, int ch);
    void tableRowContent (Voice& v, int ch, int row);          // (Test Build 6) a row's NOTE, VOL and commands (not its hops)
    void tableLaneStep (Voice& v);                              // (Test Build 6, D1) the lane's tick
    void tableLaneClear (Voice& v);
    void setTableSemis (Voice& v, int semis);
    void tableRetrigger (Voice& v, double pos);
    double tblFreeRemain = 0;   // (stopped: the tables of notes played from the keys still step, at the song's tick)
    void applyRowCommand (Voice& v, uint8_t cmd, uint8_t param, const Cell& cell);
    void tickCommand (Voice& v, uint8_t cmd, uint8_t param, double& vib, int& trem, int& arp);
    void tickEffects (int ch);
    void scheduleEarlyNotes();
    bool innerTick = false; double innerRemain = 0.0;
    struct StepHit { Cell cell; long long left = -1; double lateBy = 0; } stepHits[kMaxTracks][16]; bool stepBusy = false;
    void stepRow (int ch, const Cell& c, const struct StepTiming&);
    void queueMicro (Voice&, const Cell&, long long delay, double lateBy);
    void setInstrument (Voice& v, int instrNumber);
    double lineSamples() const;
    uint32_t rng = 0x9E3779B9u;
    uint32_t nextRandom() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
    void advanceLine();
    void renderChunk (float* left, float* right, int numSamples);
    float masterPkL = 0.0f, masterPkR = 0.0f;   // (E02) this chunk's peak as the master leaves its fader
    void outputStage (float& L, float& R, bool led);
    void releaseJam (int note);
    MixerEngine mixerEngine;
    float trkL[kMaxTracks][MixerEngine::kMaxBlock] {}, trkR[kMaxTracks][MixerEngine::kMaxBlock] {};
    float jamL[MixerEngine::kMaxBlock] {}, jamR[MixerEngine::kMaxBlock] {};
    // instruments with their own inserts: their audio is gathered here, through the inserts, then to a track
    float instL[kMaxInstruments][MixerEngine::kMaxBlock] {}, instR[kMaxInstruments][MixerEngine::kMaxBlock] {};
    bool  instChain[kMaxInstruments] {};
    // (Production Workflow item 29) each instrument's OUT this block, and last block's (a change ramps across the block on its own bus;
    // without one it is part of its voices' gain, as VOL is). 1 while its effects are left out of a render (a raw bounce)
    // (PW.4 C03) OUT now glides over kGainGlideMs (GainGlide.h) - smooth and the same at any buffer size (it ramped across one block);
    // SOLO (0 / 1) still ramps across the block (item 41). At rest a voice's gain is exactly OUT x SOLO, as before
    BlockGlide outGl[kMaxInstruments];
    float outSoloNow[kMaxInstruments], outSoloWas[kMaxInstruments];
    float outSoloAt (int ins, int i) const { const float w = outSoloWas[ins], n = outSoloNow[ins]; return outGl[ins].at (i) * (w == n ? n : w + (n - w) * (float) (i + 1) * outRampInv); }
    bool  outSoloMoves (int ins) const { return outGl[ins].moving() || outSoloWas[ins] != outSoloNow[ins]; }
    // (Modulation V4, M-11) an instrument's VOL / OUT / PAN as modulation moves them (the last block's values, ramped across this one)
    // (PW.6 corrections, R01) an instrument's PARAMS knobs moved by modulation: last block's offsets and this one's, and the settings at the
    // 16-sample step being played (worked out only for an instrument something moves; every other one reads its own settings, as before)
    struct ShapeMod
    {
        uint32_t on = 0;                                     // the knobs moved now, or coming back this block
        float was[kModInstShapes] {}, now[kModInstShapes] {};
        int step = -1;                                       // the step the settings below are for
        Envelope vol, flt;
        float cutMul = 1.0f, res = 0.0f, amt = 0.0f, key = 0.0f, drive = 0.0f, mix = 1.0f, chr = 0.5f;
        float at (int param, float frac) const { const int k = param - kModInstStripGains; return was[k] + (now[k] - was[k]) * frac; }
        bool moves (int param) const { return (on >> (param - kModInstStripGains) & 1u) != 0; }
    };
    ShapeMod shapeMod[kMaxInstruments];
    int shapeLen = 1;                                        // (the block being played: the ramps' length)
    void beginShapeMod (int ins, bool live, int n);          // a block starts
    const ShapeMod* shapeNow (int ins, int i);               // its settings at sample i of the block; null: nothing moves it
    float modVolNow[kMaxInstruments], modVolWas[kMaxInstruments], modOutNow[kMaxInstruments], modOutWas[kMaxInstruments];
    float modPanNow[kMaxInstruments] {}, modPanWas[kMaxInstruments] {};
    bool  modStrip[kMaxInstruments] {};
    float modTrackPanNow[kMaxTracks] {}, modTrackPanWas[kMaxTracks] {};   // (MOD-V4) a track's PAN moved by modulation (last block's, ramped)
    // (MOD-V4) the instruments' own parameters modulation moved last block - put back to their own settings when no longer moved
    static constexpr int kModHeldMax = 512;
    struct ModHeld { int ins, param; float v; float base = -1.0f; };   // (base: the route's picked value - a hosted plug-in instrument's)
    ModHeld modHeld[kModHeldMax] {}, modNow[kModHeldMax] {};
    int modHeldN = 0;
    void applyInstrumentModulation();
    // (MOD-V4) automation on an instrument's own parameter (a lane, a knob): its value is the base modulation adds to; while modulation moves
    // the parameter, automation only moves that base. Let go of (an envelope ending): the parameter's own setting again
    ModHeld autoBase[kModHeldMax] {};
    int autoBaseN = 0;
    void setInstAuto (int ins, int param, float v, int at);
    void releaseInstAuto (int ins, int param);
    bool instModHeld (int ins, int param) const { for (int h = 0; h < modHeldN; ++h) if (modHeld[h].ins == ins && modHeld[h].param == param) return true; return false; }
    const ModHeld* findAutoBase (int ins, int param) const { for (int k = 0; k < autoBaseN; ++k) if (autoBase[k].ins == ins && autoBase[k].param == param) return &autoBase[k]; return nullptr; }
    bool  outSnap = true;   // (a song set or replaced: its OUT from the first sample, no ramp from the last song's)
    float outRampInv = 1.0f;     // (1 / the block's length: OUT and SOLO ramps)
    // (PW.4 owner testing: volume zipper noise) each instrument's VOL (0 .. 64 as a float) glides to a new value over kGainGlideMs
    // (GainGlide.h) instead of stepping; at rest exactly the old value. Snapped with outSnap (a new song)
    BlockGlide volGl[kMaxInstruments];
    int glideLen = 720;
    // a voice's instrument VOL (0 .. 64) at the sample being made: the glide when in is the song's instrument, else in's own as before
    float voiceVol (int instr, const Instrument& in) const
    {
        if (song == nullptr || instr < 0 || instr >= kMaxInstruments || &in != &song->instruments[(size_t) instr]) return (float) std::clamp (in.volume, 0, 64);
        return volGl[instr].at (chunkPos);
    }
    uint64_t soloSeen = 0;       // (audio thread: the SOLO mask the last block used - an external instrument soloed out stops its notes)
    StereoUtility util[kMaxInstruments];   // each instrument's UTILITY (width, mono below)
    ChannelEqProcessor instEq[kMaxInstruments];   // each instrument's own EQ
    bool  instEqModWas[kMaxInstruments] {};        // (MOD-V4) its EQ's points moved by modulation last block (it glides back once let go)
    ChannelEq instEqScratch;                       //   ... the moved copy, this block
    // a plug-in instrument's filter and envelopes on its output: per sample, its gate (bit 0) and a new
    // note (bit 1) as the song played it, then shaped after the plug-in renders
    struct SynthShape { Voice::EnvState amp, flt; Voice::Svf svf; int note = 37; uint32_t seen = 0; };
    SynthShape synthShape[kMaxInstruments];
    // (v0.96) the Mega Synth filters (an instrument's MODEL other than PAULA SVF): one a voice, one a plug-in instrument
    std::unique_ptr<MegaFilter[]> megaVoice, megaShape, megaTail;   // (megaTail: PW.15 - the tails', then the quick ones': a release goes on through its own filter)
    int megaCount = 0;   // (each filter's settings are looked at again every 16 samples)
    uint32_t synthOnSerial[kMaxInstruments] {};
    uint8_t shapeEvt[kMaxInstruments][MixerEngine::kMaxBlock] {};
    void shapeSynth (int ins, float* L, float* R, int n);
    float tapL[MixerEngine::kMaxBlock] {}, tapR[MixerEngine::kMaxBlock] {};
    // (MF-007) the spectrum displays' taps stay live this many samples more after the output was last heard (above -96 dBFS): a
    // release, delay or reverb tail after the last note is analysed as it dies away, then the taps stop (the displays fall to their
    // floor). Display only - nothing it does reaches the sound
    int tapTail = 0;
    bool  ledBuf[MixerEngine::kMaxBlock] {};
    double samplesPerTick() const;
    void renderVoice (Voice& v, double inc, float& outL, float& outR, int ch);
    // Paula's staircase as band-limited steps, one channel per voice
    BlepTable blepTable;
    BlepChannel blepCh[kVoices];
    double blepClock = 0;            // output samples since the start (the steps' time line)
    bool blepWasOn = false;
public:
    static constexpr double kPaulaDacRate = kPaulaClock / 64.0;   // 55,420 Hz: the grid below volume 64
    const BlepTable& blep() const { return blepTable; }
private:
    double vibratoDelta (uint8_t pos, uint8_t depth, uint8_t wave, int shift) const;
    void updateFilters();
    void startShaping (Voice& v);
    void releaseVoice (Voice& v);
    void shapeVoice (Voice& v, float& l, float& r);
    // returns true and sets `pos` (-1..1) when the voice has a fixed pan
    bool fixedPan (int ch, float& pos) const;
    bool fixedPanOf (const Voice& v, int ch, float& pos) const;

    const Song* song = nullptr;
    double sampleRate = 44100.0;
    Mode mode = Mode::Stopped;
    void setMode (Mode m) { mode = m; uiMode.store ((int) m, std::memory_order_relaxed); }   // (MF-003: every change, published)

    Voice voices[kVoices];

    // ---- (PB-008, Beta 3.1) RELEASE-TAIL STUDY. NOT a product feature: nothing sets it but the study tool and its tests.
    // With tailStudyMs == 0 (the default, and what the app runs) none of this code changes a single sample.
    // When a sample voice is about to be replaced by a new note on its track - or cut by a note-off with the instrument's
    // envelope off - its state is copied to a preallocated tail voice that carries on reading the old sample while it
    // fades to nothing; the new note starts at once, at its own level, on the track's own voice. No allocation, no lock.
    // Two tails a voice: a third interruption inside the fade time takes over the older one.
    // (Checkpoint 6) DSP-Lab's round 13 active-tail candidate is integrated here, still study-only: busy masks, 1 ms
    // take-over fades, key-voice take-over. Release lengths kept for comparison (checkpoint 5 review): 0.5, 2 and 3 ms
    // raised cosine; 2 ms the primary experimental candidate, 3 ms the alternative. No production default is chosen.
public:
    static constexpr double kReleaseCandidateMs = 2.0, kReleaseAlternativeMs = 3.0, kReleaseShortMs = 0.5;
#ifndef PRV_TAILS_PER_VOICE
#define PRV_TAILS_PER_VOICE 2
#endif
    static constexpr int kTailsPerVoice = PRV_TAILS_PER_VOICE;
    // (DSP-Lab candidate, round 13) the busy tails - sounding, or their band-limited step still settling - are kept
    // in a bit mask, so the render visits only those: with none busy the study costs one test per sample. A tail
    // taken over is no longer cut dead: it moves to one of kQuickTails slots and fades out over 1 ms from where it
    // is (raised cosine); only if every quick slot is busy too is the one nearest its end cut (tailsCut). kQuickTails
    // >= kVoices, so every voice can hand over at the same sample. Fixed storage: no allocation, no lock.
    // (DSP-Lab round 15: round 14's 32 slots on checkpoint 6) 32 = 2 x 16 tracks, the most take-overs the sequencer alone
    // can make within 1 ms, so only key-note floods can still force a cut (tailsCut). Abrupt termination is NOT
    // eliminated universally.
    static constexpr int kTailPool = kVoices * kTailsPerVoice, kQuickTails = 32;
    // every quick slot busy; written so that 32 slots never shift a 32-bit value by 32 (undefined behaviour)
    static constexpr uint32_t kQuickFull = kQuickTails >= 32 ? ~0u : ((1u << kQuickTails) - 1u);
    static_assert (kTailPool <= 64 && kQuickTails >= kVoices && kQuickTails <= 32, "the busy masks are 64 and 32 bits");
    void setTailStudy (double ms, bool raisedCosine, bool onNoteOff = true) { tailStudyMs = ms; tailStudyCos = raisedCosine; tailStudyOff = onNoteOff; }
    // (checkpoint 6, study options) skipUnsounded: a note replaced before it rendered a single sample leaves no tail (it
    // was never heard, so it cannot click; without this a burst of keys at one sample stacks every replaced attack).
    // stopAtOnset: the release ends before a sharp onset that the outgoing sample's own data shows coming inside it (the
    // "flam" at break slice points), never shorter than 0.5 ms
    void setTailStudyOptions (bool skipUnsounded, bool stopAtOnset) { tailStudySkipUnsounded = skipUnsounded; tailStudyOnset = stopAtOnset; }
    // (PW.14, PB-008) ANTI-CLICK as reviewed on 30 Dec 2026: CLEAN alone, whatever is asked - a replaced note 1 ms (or 2, the song's choice), a note-off 5 ms, STOP 5 ms, a sample
    // that runs out 2 ms, with skipUnsounded and stopAtOnset. In the app only a song's own setting turns it on (Song::antiClick, below); the tools call this
    static constexpr double kAntiClickReplaceMs = 1.0, kAntiClickMaxRate = 96000.0;
    void setAntiClickProposal (bool on, double replaceMs = kAntiClickReplaceMs)
    {
        setTailStudy (on ? replaceMs : 0.0, true, true); setTailStudyOptions (on, on); setEndGuardStudy (on ? 2.0 : 0.0, false); setStopReleaseStudy (on ? 5.0 : 0.0, false);
        tailStudyCleanOnly = on; tailStudyOffMs = on ? 5.0 : -1.0;
    }
    // the song asks for it, and this rate can have it: above 96 kHz it is left out (not validated there), and the song's setting stays as it is
    int  antiClickWanted() const { return sampleRate > kAntiClickMaxRate + 0.5 ? 0 : inner ? kitAntiClick : song != nullptr ? song->antiClickMost() : 0; }   // (ms under a new note, the most any instrument has; 0: off for all)
    bool antiClickSong() const { return sampleRate <= kAntiClickMaxRate + 0.5 && ! inner && song != nullptr && song->antiClick != 0; }   // (the song's own: the sample browser, which has no instrument, goes by it)
    bool antiClickInUse() const { return antiClickOn != 0 && options.model == PaulaOptions::Model::Clean; }   // (audio thread, or under the lock)
    // (PW.14, NEW-065 study) for the tools; in the app Song::gritShut: a track that can't be heard anywhere (its fader or its group shut, no sends) isn't on its Paula channel, so its partner's 8CH GRIT has none of it.
    // Every song in which both are heard, or neither, plays the same bits
    void setGritClosedStudy (bool on) { gritClosedStudy = on; }
    int  tailsShortened = 0;     // (study) releases ended early at an onset
    // (checkpoint 6) NATURAL-TERMINATION GUARD STUDY: a one-shot that stops while its data is away from zero fades over
    // its last ms of OUTPUT time (DSP-Lab round 13's 'edge' rule). 0 = off: the default, and what the app runs.
    // Heritage models (every model but CLEAN) only with heritageToo.
    void setEndGuardStudy (double ms, bool heritageToo = false) { endGuardMs = ms; endGuardHeritage = heritageToo; }
    // (DSP-Lab round 15, reconciling round 14's end_guard_candidate with checkpoint 6) regionEnds: slice / selection region
    // ends are guarded only with this switch - off, the default, so a seamless in-order slice joint is never dipped.
    // shortRule 0: checkpoint 6's cap (at most a quarter of the note); 1: no guard on a note shorter than 4 G (round 14's
    // proposal, for experimental evaluation: it leaves very short samples unprotected)
    void setEndGuardStudyOptions (bool regionEnds, int shortRule) { endGuardRegions = regionEnds; endGuardShortRule = shortRule; }
    // (DSP-Lab round 15, PB-008 STOP study) on stop() - and on a restart that replaces sounding voices - each sounding
    // sample voice of the sequencer ends over ms (raised cosine, in a tail) instead of being cut dead, and a tail still
    // running (a long creative fade) finishes within ms from the gain it has. The transport stops at once; a note that has
    // not sounded yet (a delayed note) never starts. 0 = off: today's hard cut, the default and what the app runs.
    // Heritage models (every model but CLEAN) only with heritageToo.
    void setStopReleaseStudy (double ms, bool heritageToo = false) { stopReleaseMs = ms; stopReleaseHeritage = heritageToo; }
    int  stopReleases = 0;       // (study) voices that STOP or a restart ended over the release instead of cutting
    // (checkpoint 9, NEW-029 study) the safety limiter on a song load. NOT a product feature: nothing sets it but the study
    // tool and its tests. Off (the default, and what the app runs) a load keeps the limiter's gain reduction, as it always
    // has; on, the processor's load / exchange starts the new song with the limiter at rest (gain 1, no hold).
    void setLimiterResetStudy (bool on) { limiterResetStudy = on; }
    void songReplaced() { outSnap = true; if (limiterResetStudy) { limGain = 1.0f; limHold = 0; } }   // (the processor, under its lock; item 29: a new song's OUT taken as it is, not ramped to)
    float limiterGain() const { return limGain; }   // (study tools: the gain reduction now)
    // (DSP-Lab round 15) the study counters, published once a block for the message thread (Diagnostics): relaxed atomics,
    // no lock. Peaks are the most quick slots / tails busy at once since the last resetTailStats().
    struct TailStats { int stolen = 0, cut = 0, shortened = 0, guards = 0, stops = 0, quickPeak = 0, tailPeak = 0; };
    TailStats tailStats() const
    {
        TailStats t; t.stolen = pubStolen.load (std::memory_order_relaxed); t.cut = pubCut.load (std::memory_order_relaxed);
        t.shortened = pubShortened.load (std::memory_order_relaxed); t.guards = pubGuards.load (std::memory_order_relaxed);
        t.stops = pubStops.load (std::memory_order_relaxed); t.quickPeak = pubQuickPeak.load (std::memory_order_relaxed);
        t.tailPeak = pubTailPeak.load (std::memory_order_relaxed); return t;
    }
    void resetTailStats() { resetStatsPending.store (true, std::memory_order_relaxed); }   // (applied on the audio thread)
    int  endGuardsArmed = 0;     // (study) notes whose end met the edge rule
    int  tailsActive() const { int n = 0; for (const auto& t : tails) n += t.active ? 1 : 0; for (const auto& t : quick) n += t.active ? 1 : 0; return n; }
    int  voicesSounding() const { int n = 0; for (const auto& v : voices) n += v.active ? 1 : 0; return n; }   // (study tools, on the render thread)
    int  tailsStolen = 0;        // (study) a tail taken over before it had finished (candidate: faded over 1 ms)
    int  tailsCut = 0;           // (candidate) a take-over fade itself taken over before its end: cut
    // (PW.15, 30 Dec 2026) NOTE RELEASE, a song's own setting (Song::noteRelease): on a track, a new note no longer cuts the one before it dead. POLY: that one goes into its own amp
    // release and overlaps, as from the keys. MONO: it gives way over 5 ms, as MONO does across the tracks. An instrument without a VOL ENVELOPE in POLY: cut, as trackers do (ANTI-CLICK is
    // for that, and stays apart). Every machine: the envelope is the instrument's own. The voices are the release tails' (below): a fixed number, nothing allocated
    static constexpr int kReleasesPerTrack = 6;
    bool noteReleaseOn() const { return (! inner || bare) && song != nullptr && song->noteRelease; }
    int  releasesTakenOver = 0;  // (a track's oldest release faded early: more than kReleasesPerTrack at once, or no voice left)
private:
    bool releaseUnder (Voice& v, int ch); void startRelease (Voice& v); int releaseSlot (int ch); void toQuick (int slot, double ms); void endTails (bool written, int from = 0, bool offOnly = false);
    int8_t tailCh[kTailPool] {};
    double tailStudyMs = 0.0; bool tailStudyCos = false, tailStudyOff = true;
    bool tailStudyCleanOnly = false; double tailStudyOffMs = -1.0; bool gritClosedStudy = false; int antiClickOn = 0; uint32_t gritShutNow = 0; bool gritRoutes = true;
    // (one instrument's ANTI-CLICK) what instrument i's sound has when it is cut, in ms: its own choice or the song's. The study tools' settings (antiClickOn 0) go for all
    double cutMs (int i) const { return antiClickOn == 0 || inner || song == nullptr ? tailStudyMs : (double) song->antiClickOf (i); }
    bool cutOn (int i) const { return antiClickOn == 0 || inner || song == nullptr || song->antiClickOf (i) > 0; }   // (false: it stops dead, as in a song with ANTI-CLICK off, whatever the others have)
    bool tailsOn() const { return tailStudyMs > 0.0 && (! tailStudyCleanOnly || options.model == PaulaOptions::Model::Clean); }
    bool shutInMixer (int t) const;   // (the NEW-065 study: nothing of track t gets out)
    bool tailStudySkipUnsounded = false, tailStudyOnset = false;
    double endGuardMs = 0.0; bool endGuardHeritage = false;
    bool endGuardRegions = false; int endGuardShortRule = 0;
    double stopReleaseMs = 0.0; bool stopReleaseHeritage = false;
    int quickPeak = 0, tailPeak = 0;
    std::atomic<int> pubStolen { 0 }, pubCut { 0 }, pubShortened { 0 }, pubGuards { 0 }, pubStops { 0 }, pubQuickPeak { 0 }, pubTailPeak { 0 };
    std::atomic<bool> resetStatsPending { false };
    // (DSP-Lab R16 part 2, request 1) the audio thread publishes through these: they must never fall back to a lock
    static_assert (std::atomic<int>::is_always_lock_free && std::atomic<bool>::is_always_lock_free,
                   "the published study counters must be lock-free atomics (no lock on the audio thread)");
    void publishTailStats();
    bool stopReleaseApplies() const { return stopReleaseMs > 0.0 && (options.model == PaulaOptions::Model::Clean || stopReleaseHeritage); }
    void releaseSounding (int count, bool written = false);     // (STOP study) the first count track voices end over stopReleaseMs
    void forgetLines();
    void dropTails();                     // every tail and take-over fade gone (a new song: they would read its data)
    float endGuardGain (Voice& v, const Instrument& in, double p0, double inc, double begin, double end, bool looped);
    int onsetLimitedFade (const Voice& v, int fadeLen) const;   // (stopAtOnset) the release length, in output samples
    Voice tails[kTailPool];
    BlepChannel tailBlep[kTailPool];
    uint64_t tailBusy = 0;
    Voice quick[kQuickTails];
    BlepChannel quickBlep[kQuickTails];
    int quickCh[kQuickTails] = {}, quickLeft[kQuickTails] = {}, quickLen[kQuickTails] = {};
    uint32_t quickBusy = 0;
    int tailNext[kVoices] = {};
    BlepChannel* blepBank = nullptr;      // (while a tail renders: its own band-limited-step channel)
    void repeatTail (Voice& v);   // (NEW-117) E9x and R: what the repeat cuts fades under it, with ANTI-CLICK on
    void startTail (Voice& v, int ch, double ms = -1.0, bool written = false);   // v is about to be replaced or cut: its sound carries on in a tail (ms >= 0: the STOP study's release)
    // (PF-007) FADE OUT, written on a step: E3x over x ticks (E30: the rest of the step), EFx over a time. How long, in samples (-1: no fade on it)
    double fadeSamples (const Cell& c, double lateBy) const;
    void fadeSounding (Voice& v, int ch, double samples, int newInstr);   // what sounds on the track ends over it, where no note takes its place
    static bool faded (const Voice& v) { return v.fadeCmd && v.fadeOut == 0; }   // (over: a retrigger doesn't bring it back)
    double rowLen = 0;                    // the step being played, in samples: its own speed, tempo and line delay counted
    static float fadeGain (const Voice& v)
    {
        const float x = (float) v.fadeOut / (float) v.fadeLen;                     // (the linear fade, exactly as before)
        return v.fadeShape == 0 ? x : 0.5f - 0.5f * std::cos (3.14159265f * x);
    }
    // (STOP study) a fade with more than n samples left ends within n: it keeps its position x = fadeOut / fadeLen, so its
    // gain carries on from where it is (no step), and covers the rest in n samples
    static void shortenFade (Voice& t, int n)
    {
        if (t.fadeOut <= n) return;
        const double x = (double) t.fadeOut / (double) t.fadeLen;
        t.fadeLen = std::max (n, (int) std::lround (n / x)); t.fadeOut = n;
    }
    int jamNext = 0;

    int seqPos = 0, block = 0, line = 0, tick = 0;
    int rowSeq = 0, rowBlock = 0, rowLine = 0, rowTicks = 0;   // the row being heard, ticks done in it
    int pass = 0; long lastRowOrder = -1;                       // (PlayPos::pass)
    // CONDITIONS (?xy): how many times each block has started playing since play started
    std::vector<int> blockPass = std::vector<int> (kMaxBlocks, 0);
    int condBlock = -1, condLine = -1, condSeq = -1;
public:
    std::atomic<bool> fill { false };                            // FILL held: ?01 steps play, ?02 steps don't
    int blockPassOf (int b) const { return b >= 0 && b < kMaxBlocks ? blockPass[(size_t) b] : 0; }
private:
    int speed = 6, tempo = 125;
    double tickRemain = 0;
    double tempoOverride = 0;
    bool ledOn = false;

    int  lpBlock = -1, lpFrom = 0, lpTo = 0;   // line loop
    int  songLoopFrom = -1, songLoopTo = -1;   // section loop
    int  nextSongPos (int prev, int wanted);   // applies the section loop
    bool inLineLoop() const { return lpBlock >= 0 && block == lpBlock && line >= lpFrom && line <= lpTo; }
    int  breakLine = -1;   // pending Dxx
    int  jumpPos   = -1;   // pending Bxx
    int  loopJumpLine = -1; // pending E6x
    int  rowDelay = 0, rowDelayCount = 0;
    bool firstTickOfRow = true;

    // output filters
    FirstOrder lpL, lpR;     // the model's fixed output filter (measured response where there is one)
    OnePole hpL, hpR;
    float limGain = 1.0f, limRelease = 0.0002f;   // the safety limiter
    bool limiterResetStudy = false;               // (NEW-029 study: off)
    bool holdKeys = false;
    std::array<bool, 256> latched {};
    int limHold = 0, limHoldLen = 2400;           // (it holds its gain 50 ms before letting go: a low note's cycle isn't bent)
    Biquad  ledL, ledR;
    Biquad  akL[4], akR[4];   // Akai output filter (cascaded 2-pole sections)
    int     akStages = 0;
    PaulaOptions::Model lastModel = PaulaOptions::Model::A500;
};

} // namespace prv
