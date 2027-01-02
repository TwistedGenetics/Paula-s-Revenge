// Paula's Revenge - native song format, sample import and WAV rendering
#pragma once
#include <set>
#include <vector>
#include <string>

#include <JuceHeader.h>
#include "engine/Song.h"
#include "engine/Player.h"

namespace prv
{
// Native song file (.prv): our own compact binary format, gzip-compressed
juce::MemoryBlock writeSong (const Song& song);
// The version a song file holds (0: not a song file). 38 = Beta 3 with track names: Beta 1 / 2 won't open it.
int songFileVersion (const juce::File& file);
// (PW.9, review E01) what a song needs of the app that opens it: its file's version, or - v43 is written since the Production Workflow, and its required
// chunks grew - a step above it for what only a later build reads. A new required chunk that the last build delivered refuses gets the next step here
constexpr int kSongLevelPw21 = 52;                 // SYST: a song with a built-in synth whose ENV START or OSC PHASE is set: after PW.20
constexpr int kSongLevelPw20 = 51;                 // BLYR: a song with live drum layers: after PW.19
constexpr int kSongLevelPw19 = 50;                 // IACK: a song with an instrument whose ANTI-CLICK is its own: after 1.01.0 RC1
constexpr int kSongLevelPw15 = 49;                 // RELS: a song whose notes release under the next one (NOTE RELEASE): PW.15 on
constexpr int kSongLevelPw14 = 48;                 // PLAY: a song with ANTI-CLICK or 8CH GRIT's shut tracks on: PW.14 on
constexpr int kSongLevelPw13 = 47;                 // DLB3: a DRUM LAB roll of more than 6 hits, over 3 or 5 to 16 steps, or that fades; DLGR: FOLLOW SONG GROOVE: PW.13 on
constexpr int kSongLevelPw12 = 46;                 // DLB2: a DRUM LAB with a one-bar pattern, a roll over several steps or a lane's role: PW.12 on
constexpr int kSongLevelPw11 = 45;                 // NTIM: PW.11 on (the same)
constexpr int kSongLevelDrumLab = kSongLevelPw11;            // DLAB (item 34): the first build with TWISTED DRUM LAB on
constexpr int kSongLevelPw9 = 44;                  // FADE, RTHR: PW.9 on (not a file version: never written)
int songLevel (const Song&);                       // (a song that needs none of the gated data: 43 or less, 43 said)
int songFileLevel (const juce::File& file);        // 0: not a song; a v43 one that can't be read: 43 (so it is kept before it is replaced)
int songFileVersion (const void* data, size_t size);
bool readSong (const void* data, size_t size, Song& out, juce::String& error);
// (PR-SW-001) the same with a limit on how far the file may unpack (readSong: 5 GiB; tests use small limits)
bool readSongLimited (const void* data, size_t size, Song& out, juce::String& error, uint64_t maxUnpacked);

// (v43, Production Workflow; hardened after the CP7 review) the tagged chunks at the end of a v43 song: REQUIRED ones first, each with a
// CRC-32. readSongChunks names every outcome (see SongFile.cpp); `known` is the tags this build reads
struct SongChunk { std::string tag; bool required = false; juce::MemoryBlock data; };
struct ChunkReadResult
{
    enum Status { Ok, Truncated, Refused, Newer } status = Ok;
    std::vector<SongChunk> chunks;   // the known chunks read whole (each tag once)
    juce::String error, note;        // why it was refused; optional data left out
};
constexpr int    kMaxSongChunks = 64;
constexpr int64_t kMaxSongChunkBytes = (int64_t) 64 << 20;
uint32_t songChunkCrc (const void* data, size_t size);
void writeSongChunks (juce::OutputStream&, const std::vector<SongChunk>&);
ChunkReadResult readSongChunks (juce::InputStream&, const std::set<std::string>& known);

// ---- instrument files (.prvi, v0.74): one instrument with everything that goes with it - its sample or synth
// (a VST / AU's state too), EQ, its inserts, its MACRO knobs, phrases, slices, chords - written as a song
// that has only that instrument (in slot 01), so it reads with all the song format's care.
struct InstrumentFile
{
    Instrument instrument;
    FxSlot fx[kInstInserts];   // (4 since mixer stage 6)
    InstMacro macros[kInstMacros];
};
juce::MemoryBlock writeInstrument (const Song& song, int index);
bool readInstrument (const void* data, size_t size, InstrumentFile& out, juce::String& error);
bool saveInstrumentFile (const Song& song, int index, const juce::File& file, juce::String& error);
bool loadInstrumentFile (const juce::File& file, InstrumentFile& out, juce::String& error);
// (NEW-030) into a slot, in two steps: prepareInstrument before the audio lock (its own references follow it to `index`),
// then placeInstrument inside it, which swaps - `in` comes back holding the old instrument and slots, for the caller to free
// after the lock
void prepareInstrument (InstrumentFile& in, int index);
void placeInstrument (Song& song, int index, InstrumentFile& in);
// MY INSTRUMENTS: Documents/Paula's Revenge/Instruments (made when first used); tests can point it elsewhere
juce::File instrumentFolder();
void setInstrumentFolder (const juce::File&);
constexpr const char* kInstrumentExt = ".prvi";

// Load a song from disk: .prv, .mod, MED (MMD0/MMD1). Warnings go into `notes`.
bool loadSongFile (const juce::File& file, Song& out, juce::String& error, juce::StringArray& notes);

// Load a WAV/AIFF/FLAC/MP3/8SVX sample. The audio is resampled so that
// note C-3 plays it back at its original pitch (16574 Hz, Amiga convention).
// keepRate (the default): don't resample; the instrument plays the file at its
// own rate on C-3. false converts it to the Amiga rate (16574 Hz on C-3).
bool importSample (const juce::File& file, Instrument& out, juce::String& error, bool keepRate = true);
constexpr double kSampleRateAtC3 = 16574.27;

// Decode an audio file at its own sample rate (for previews). `right` is left
// empty for mono files. `meta` gets the name, volume and any 8SVX loop.
bool decodeAudioFile (const juce::File& file, std::vector<float>& left, std::vector<float>& right,
                      double& rate, Instrument& meta, juce::String& error);

// Render the whole song once through to 24-bit stereo WAV, then its tail (until it has been
// quiet for a second, at most 20 s). `pluginFactory` makes plug-in slots' effects (none =
// plug-in slots pass audio through). stems = one file per used track, SEND A, SEND B and
// the master, in a folder next to `file` ("<name> STEMS"); all the same length. MIDI-out
// instruments can't be rendered: their names go in `leftOut`. CV (CV OUT instruments and the
// CV SOURCES) goes into one 32-bit float WAV per output used, "<name> CV OUT 3.wav"..., beside the
// file (or in the stems folder), the same length: their files go in `cvFiles`.
// (CP17 review s9; item 8, D9) RENDER WAV's THE HIGHLIGHTED RANGE: the stems of a range song (prv::rangeSong) - only the selected
// tracks' files, the groups they go into, the returns and the master - into `folder` (made new by the caller: nothing is overwritten), at
// `bits` (16, 24 or 32 = float), with progress (false cancels: nothing is written) and a guide ("00 LANES GUIDE.txt": guideHeader, then
// which files add up to the mix and which are already inside a group's)
struct RangeExport
{
    uint32_t tracks = 0; int bits = 24; juce::File folder; juce::String guideHeader; double expectedSamples = 0; std::function<bool (double)> progress;
    juce::StringArray incomplete;   // (CP18 review s7) plug-ins knowingly left out (EXPORT ANYWAY): a warning at the top of the guide
    // (CP18 review s9) what the render found, for the completion report: the mix files' sum against MASTER, sample by sample
    mutable bool exact = false;     // they add up to MASTER within 1e-4 everywhere
    mutable float mixDiff = 0.0f;   // the largest difference (full scale 1.0)
    mutable juce::String masterActs;   // what acts on the sum (the master's EQ / inserts / fader, the output model, the limiter) - "" when nothing
    mutable juce::StringArray silentLanes;   // (CP18 review s7) tracks with notes in the range whose file came out silent (muted, or a plug-in that didn't play)
};
bool writeBounceWavs (const std::vector<std::pair<juce::File, const struct BounceResult*>>&, double rate, juce::String& error);   // (item 34) 24 bit; all of them, or none and what was there as it was
juce::File newLaneFolder (const juce::File& base);   // "<name> LANES", or "<name> LANES 2", 3, ... - one that doesn't exist yet
bool renderSongToWav (const Song& song, const PaulaOptions& options, double sampleRate,
                      const juce::File& file, juce::String& error,
                      std::function<std::unique_ptr<Effect> (int, const FxSlot&, double)> pluginFactory = nullptr,
                      std::function<std::unique_ptr<PluginSynth> (int, const Instrument&, double)> synthFactory = nullptr,
                      bool stems = false, juce::StringArray* leftOut = nullptr, juce::StringArray* cvFiles = nullptr, const RangeExport* range = nullptr,
                      const std::function<bool (double)>* progress = nullptr);   // (PW-WP3) a whole song's progress, 0..1; false stops it: nothing is written
// (NEW-025) how every WAV the app writes (RENDER WAV, stems, CV files, an instrument's sample) reaches the disk: into a hidden
// ".<name>.rendering.wav" beside it, every write checked, read back (channels, rate, length) and only then put over the file in
// one rename. A failure leaves any existing file as it was, removes the temporary and returns false with the reason.
#define PRV_HAS_WAV_FAULT_HOOK 1
enum class WavStep { None = 0, Open, Write, Verify, Replace };
// (tests only) return true to make that step fail as if the disk had refused; empty in the app
std::function<bool (WavStep)>& wavFaultHook();
juce::File wavTempFor (const juce::File& file);
// the interface outputs (3-16) a song's CV uses
std::vector<int> usedCvOutputs (const Song&);
// an instrument's sample as a 16-bit WAV (stereo kept) at the rate C-3 plays it at
bool writeInstrumentWav (const Instrument&, const juce::File&, juce::String& error);
juce::File stemFolderFor (const juce::File& file);
// "01 TRACK 1.wav", "17 SEND A.wav", "19 MASTER.wav", "20 GROUP 1.wav" (PW08); with the song, a track or group routed into a group says so:
// "01 TRACK 1 - IN GROUP 2.wav" (its sound is in that group's file too - CP13 review s6)
juce::String stemFileName (int stem, const Song* song = nullptr);
// (PW08) the text of "00 STEMS GUIDE.txt", written beside stems that include a group's: which files add up to the mix, which are inside a group
juce::String stemsGuide (const Song&, const std::vector<int>& stems);
std::vector<bool> usedTracks (const Song&);     // tracks with notes (or a plug-in instrument's output)

// ---- (item 34) TWISTED DRUM LAB: its kit (a song's DLAB chunk, a .prvkit file) and one pattern (.prvpat)
struct DrumKit; struct DrumPattern;
void setDrumInstrumentTwin();                      // (planDrumExport: an instrument compared whole, as the song file writes it)
void writeKit (juce::OutputStream&, const DrumKit&, int layout);
bool readKit (juce::InputStream&, DrumKit&, juce::String& why, int layout);
bool saveKitFile (const DrumKit&, const juce::File&, juce::String& error);
bool loadKitFile (const juce::File&, DrumKit&, juce::String& error);
bool savePatternFile (const DrumPattern&, const juce::File&, juce::String& error);
bool loadPatternFile (const juce::File&, DrumPattern&, juce::String& error);
} // namespace prv
