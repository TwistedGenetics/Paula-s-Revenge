// Paula's Revenge - private-beta user journeys, headless (Private Beta 1, section 6 and 7)
//
// The essential workflows as one journey per genre fixture, on the real audio processor (no window):
//   new project -> import samples (WAV files written here: synthetic, original material) -> patterns on several tracks ->
//   built-in synths (CRAFTY, HELIX, SUB, REESE, PAD, 808 / 909) -> CHOPPAGE with tracker commands -> mixer effects and
//   sends -> automation -> play -> SAVE (Save's own code path, prv::saveSongFile) -> "close" (the processor destroyed) ->
//   reopen (prv::loadSongFile into a new processor) -> resume playback -> RENDER to WAV (twice) -> AUTOSAVE and recover.
// Then the stress set: rates 44.1 / 48 / 88.2 / 96 kHz x blocks 64 / 128 / 256 / 512 / 1024, variable blocks, repeated
// transport and project loads.
//
//   prv_journey_test                 everything; exit 1 on any failure
//   prv_journey_test fixtures DIR    also writes the four genre projects (.prv) and their samples there
//
// What this cannot do (needs a person and hardware): choose an audio interface, open files from the dialogs, hear it.
// Those steps are in OWNER_TESTING_GUIDE.md.
#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginHost.h"
#include "../Source/SongFile.h"
#include "../Source/AutosaveFile.h"
#include "../Source/engine/BuiltinSynths.h"
#include "../Source/engine/Groove.h"
#include "ChoppageProcessor.h"
#include <cmath>
#include <cstdio>
#include <random>

using namespace prv;
static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; const bool ok_ = (cond); if (! ok_) ++failures; std::printf ("  %s ", ok_ ? "PASS" : "FAIL"); std::printf (__VA_ARGS__); std::printf ("\n"); std::fflush (stdout); } while (0)

// ---------------------------------------------------------------------------- original test material (synthetic)
static juce::File writeWav (const juce::File& f, const std::vector<float>& L, const std::vector<float>* R, double rate)
{
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> os (f.createOutputStream().release());
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), rate, R ? 2u : 1u, 16, {}, 0));
    if (w == nullptr) return {};
    os.release();
    juce::AudioBuffer<float> b (R ? 2 : 1, (int) L.size());
    b.copyFrom (0, 0, L.data(), (int) L.size());
    if (R) b.copyFrom (1, 0, R->data(), (int) R->size());
    w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    return f;
}
// a two-bar breakbeat at 170 BPM: synthetic kick (pitch-dropping sine), snare (noise + tone), hats (filtered noise);
// stereo when `stereo` (hats panned)
static void makeBreak (std::vector<float>& L, std::vector<float>& R, double rate, double bpm, bool stereo)
{
    const int n = (int) (rate * 60.0 / bpm * 8);   // 2 bars
    L.assign ((size_t) n, 0.0f); R.assign ((size_t) n, 0.0f);
    std::mt19937 rng (1);
    std::uniform_real_distribution<float> u (-1, 1);
    const double step = rate * 60.0 / bpm / 4;   // 16ths
    auto hit = [&] (int at, int kind, float vel)
    {
        for (int i = 0; i < (int) (rate * 0.25) && at + i < n; ++i)
        {
            const double t = i / rate;
            float v = 0;
            if (kind == 0) v = (float) (std::sin (2 * juce::MathConstants<double>::pi * (50 + 90 * std::exp (-t * 30)) * t) * std::exp (-t * 9));
            if (kind == 1) v = (float) ((0.6 * u (rng) + 0.4 * std::sin (2 * juce::MathConstants<double>::pi * 190 * t)) * std::exp (-t * 18));
            if (kind == 2) v = (float) (u (rng) * std::exp (-t * 60) * 0.5);
            v *= vel * 0.8f;
            L[(size_t) (at + i)] += kind == 2 && stereo ? v * 0.6f : v;
            R[(size_t) (at + i)] += kind == 2 && stereo ? v * 1.0f : v;
        }
    };
    const int pattern[32] = { 0,2,1,2, 2,0,1,2, 0,0,1,2, 2,0,1,2,   0,2,1,2, 2,0,1,1, 2,0,1,2, 2,1,1,2 };   // amen-like (original)
    for (int s = 0; s < 32; ++s) hit ((int) (s * step), pattern[s], s % 4 == 0 ? 1.0f : 0.8f);
    for (auto* c : { &L, &R }) for (auto& v : *c) v = std::tanh (v);
}
// a "vocal" chop: a short sung-like vowel (a saw through two formants), mono
static std::vector<float> makeVocal (double rate)
{
    const int n = (int) (rate * 0.4);
    std::vector<float> v ((size_t) n);
    double ph = 0, b1 = 0, b2 = 0, c1 = 0, c2 = 0;
    for (int i = 0; i < n; ++i)
    {
        ph += 220.0 / rate; ph -= std::floor (ph);
        const double x = 2 * ph - 1;
        // two resonators (700 Hz, 1200 Hz): "ah"
        auto res = [&] (double in, double f, double& y1, double& y2) { const double r = 0.995, w = 2 * juce::MathConstants<double>::pi * f / rate; const double y = in + 2 * r * std::cos (w) * y1 - r * r * y2; y2 = y1; y1 = y; return y; };
        const double y = res (x, 700, b1, b2) * 0.01 + res (x, 1200, c1, c2) * 0.006;
        const double env = std::min (1.0, i / (rate * 0.02)) * std::min (1.0, (n - i) / (rate * 0.05));
        v[(size_t) i] = (float) std::tanh (y * env);
    }
    return v;
}

// ---------------------------------------------------------------------------- the genre projects
struct Fixture { std::string name; Song song; };
static void note (Block& b, int line, int track, int note, int ins, uint8_t cmd = 0, uint8_t par = 0, uint8_t cmd2 = 0, uint8_t par2 = 0)
{
    b.at (line, track) = Cell { (uint8_t) note, (uint8_t) ins, cmd, par, cmd2, par2 };
}
static std::vector<uint8_t> choppageDemoState()
{
    ChoppageProcessor c;
    c.loadDemo (0);
    for (int i = 0; i < 2000 && c.isBusy(); ++i) juce::Thread::sleep (2);
    juce::MemoryBlock mb; c.getStateInformation (mb);
    return std::vector<uint8_t> ((const uint8_t*) mb.getData(), (const uint8_t*) mb.getData() + mb.getSize());
}
static bool importInto (Instrument& in, const juce::File& f, const char* name)
{
    juce::String err;
    const bool ok = importSample (f, in, err, true);
    in.name = name;
    if (! ok) std::printf ("  import %s: %s\n", f.getFileName().toRawUTF8(), err.toRawUTF8());
    return ok;
}

static Fixture jungle (const juce::File& dir)
{
    Fixture fx { "JUNGLE 170", {} };
    auto& s = fx.song;
    s.name = fx.name; s.tempo = 170; s.speed = 6; s.numTracks = 8;
    std::vector<float> L, R; makeBreak (L, R, 44100, 170, true);
    importInto (s.instruments[0], writeWav (dir.getChildFile ("break170.wav"), L, &R, 44100), "BREAK 170");
    makeBuiltin (s.instruments[1], "SYN:REESE");  s.instruments[1].name = "REESE";
    makeBuiltin (s.instruments[2], "SYN:SUB");    s.instruments[2].name = "SUB";
    makeBuiltin (s.instruments[3], "SYN:CRAFTY"); s.instruments[3].name = "CRAFTY";
    auto& ch = s.instruments[4]; ch.plugin = true; ch.pluginKey = kChoppageKey; ch.pluginName = "CHOPPAGE"; ch.pluginState = choppageDemoState();
    s.blocks.assign (2, Block {});
    for (int k = 0; k < 2; ++k)
    {
        auto& b = s.blocks[(size_t) k]; b.lines = 64;
        // the break on track 1 with sample offsets (9xx) and retriggers (E9x) - classic jungle chopping
        for (int l = 0; l < 64; l += 16) note (b, l, 0, 37, 1);
        note (b, 8, 0, 37, 1, 0x9, 0x40); note (b, 24, 0, 37, 1, 0x9, 0x20); note (b, 40, 0, 37, 1, 0xE, 0x93); note (b, 56, 0, 39, 1, 0x9, 0x60);
        // reese on 2, sub on 3 (one-bar riff); CRAFTY stab on 4
        const int riff[8] = { 25, 0, 25, 28, 0, 30, 28, 23 };
        for (int i = 0; i < 8; ++i) if (riff[i]) { note (b, i * 8, 1, riff[i] + 12, 2); note (b, i * 8, 2, riff[i], 3); note (b, i * 8 + 6, 1, kNoteOff, 0); }
        for (int l = 4; l < 64; l += 16) note (b, l, 3, 49 + (l / 16) % 3 * 3, 4);
        // CHOPPAGE on 5: the break key, then ROLL (Uxy) and a slice (Sxx)
        note (b, 0, 4, 37, 5);
        note (b, 32, 4, 0, 0, cmdLetter ('U'), 0x23, 0x9, 0x03);
        note (b, 48, 4, 0, 0, cmdLetter ('U'), 0x00, cmdLetter ('S'), 0x05);
    }
    s.sequence = { 0, 1, 0, 1 };
    // mixer: drive on the break, a tempo-synced delay and the reverb on sends, a filter automated on the reese
    initFxSlot (s.mixer.ch[0].inserts[0], FxType::Drive);
    initFxSlot (s.mixer.ch[0].inserts[1], FxType::Compressor);
    initFxSlot (s.mixer.ch[1].inserts[0], FxType::Filter);
    initFxSlot (s.mixer.ret[1].inserts[0], FxType::Delay);
    s.mixer.ch[1].send[0] = 0.3f; s.mixer.ch[3].send[1] = 0.4f; s.mixer.ch[0].send[0] = 0.1f;
    AutoLane lane; lane.target = trackSlot (1, 0); lane.param = 0; lane.shape = AutoShape::Lines; lane.name = "TRACK 2 FILTER";
    lane.points = { AutoPoint { 0, 0.2f, 0 }, AutoPoint { 63, 0.9f, 0 } };
    s.blocks[0].lanes.push_back (lane);
    return fx;
}

static Fixture garage (const juce::File& dir)
{
    Fixture fx { "SPEED GARAGE 134", {} };
    auto& s = fx.song;
    s.name = fx.name; s.tempo = 134; s.speed = 6; s.numTracks = 8;
    s.grooveKind = (uint8_t) GrooveKind::Swing16; s.grooveAmount = 62;   // swing / shuffle
    makeBuiltin (s.instruments[0], "SYN:909"); s.instruments[0].name = "909";
    importInto (s.instruments[1], writeWav (dir.getChildFile ("vocal.wav"), makeVocal (44100), nullptr, 44100), "VOCAL CHOP");
    makeBuiltin (s.instruments[2], "SYN:HELIX"); s.instruments[2].name = "HELIX BASS";
    makeBuiltin (s.instruments[3], "SYN:SUB");   s.instruments[3].name = "SUB";
    s.blocks.assign (1, Block {});
    auto& b = s.blocks[0]; b.lines = 64;
    for (int l = 0; l < 64; ++l)
    {
        if (l % 16 == 0 || l % 16 == 10) note (b, l, 0, 37, 1);           // kick (syncopated)
        if (l % 16 == 8) note (b, l, 0, 39, 1);                           // clap / snare
        if (l % 4 == 2) note (b, l, 1, 42, 1);                            // hats on the off-beat (909 keys)
    }
    // vocal chops, pitched (transposed notes and a pitch slide)
    note (b, 6, 2, 37, 2); note (b, 22, 2, 40, 2, 0x1, 0x04); note (b, 38, 2, 35, 2); note (b, 54, 2, 44, 2);
    // the classic speed-garage bass (HELIX) and a sub layer
    const int bass[8] = { 13, 13, 0, 16, 13, 0, 18, 16 };
    for (int i = 0; i < 8; ++i) if (bass[i]) { note (b, i * 8 + 2, 3, bass[i] + 24, 3); note (b, i * 8 + 2, 4, bass[i] + 12, 4); }
    s.sequence = { 0, 0 };
    initFxSlot (s.mixer.ch[2].inserts[0], FxType::Delay);   // delay on the vocal
    initFxSlot (s.mixer.ch[3].inserts[0], FxType::Filter);
    s.mixer.ch[2].send[0] = 0.4f;
    AutoLane lane; lane.target = trackSlot (3, 0); lane.param = 0; lane.name = "BASS FILTER";
    lane.points = { AutoPoint { 0, 0.3f, 0 }, AutoPoint { 32, 0.8f, 0 }, AutoPoint { 63, 0.4f, 0 } };
    b.lanes.push_back (lane);
    return fx;
}

static Fixture house (const juce::File&)
{
    Fixture fx { "DEEP HOUSE 122", {} };
    auto& s = fx.song;
    s.name = fx.name; s.tempo = 122; s.speed = 6; s.numTracks = 8;
    makeBuiltin (s.instruments[0], "SYN:808"); s.instruments[0].name = "808";
    makeBuiltin (s.instruments[1], "SYN:PAD"); s.instruments[1].name = "CHORDS";
    makeBuiltin (s.instruments[2], "SYN:SUB"); s.instruments[2].name = "BASS";
    makeBuiltin (s.instruments[3], "SYN:CRAFTY"); s.instruments[3].name = "LEAD";
    s.blocks.assign (2, Block {});
    for (int k = 0; k < 2; ++k)
    {
        auto& b = s.blocks[(size_t) k]; b.lines = 128;   // longer patterns
        for (int l = 0; l < 128; l += 4) note (b, l, 0, 37, 1);             // four on the floor
        for (int l = 2; l < 128; l += 4) note (b, l, 1, 42, 1);             // open hats
        // sustained chords (three tracks), a bassline, a lead line
        const int roots[4] = { 37, 34, 39, 32 };
        for (int c = 0; c < 4; ++c) { note (b, c * 32, 2, roots[c], 2); note (b, c * 32, 3, roots[c] + 3, 2); note (b, c * 32, 4, roots[c] + 7, 2); }
        for (int l = 0; l < 128; l += 8) note (b, l + 4, 5, roots[l / 32] - 12, 3);
        if (k == 1) for (int l = 0; l < 128; l += 6) note (b, l, 6, 49 + (l % 5), 4);
    }
    s.sequence = { 0, 0, 1, 1, 0, 1 };   // song arrangement
    initFxSlot (s.mixer.ret[0].inserts[0], FxType::Reverb);
    s.mixer.ch[2].send[0] = 0.5f; s.mixer.ch[3].send[0] = 0.5f; s.mixer.ch[4].send[0] = 0.5f;
    s.mixer.setUpDuck (0, 0b11100, 0.6f, 120.0f);   // sidechain: the kick ducks the chords
    initFxSlot (s.mixer.ch[6].inserts[0], FxType::Chorus);
    return fx;
}

static Fixture techHouse (const juce::File&)
{
    Fixture fx { "TECH HOUSE 126", {} };
    auto& s = fx.song;
    s.name = fx.name; s.tempo = 126; s.speed = 6; s.numTracks = 8;
    makeBuiltin (s.instruments[0], "SYN:909");   s.instruments[0].name = "909";
    makeBuiltin (s.instruments[1], "SYN:ACID");  s.instruments[1].name = "ROLLER";
    makeBuiltin (s.instruments[2], "SYN:SUB");   s.instruments[2].name = "SUB";
    makeBuiltin (s.instruments[3], "SYN:CRAFTY"); s.instruments[3].name = "STAB";
    s.blocks.assign (2, Block {});
    for (int k = 0; k < 2; ++k)
    {
        auto& b = s.blocks[(size_t) k]; b.lines = 64;
        for (int l = 0; l < 64; l += 4) note (b, l, 0, 37, 1);                     // kick
        for (int l = 2; l < 64; l += 4) note (b, l, 1, 42, 1);                     // offbeat hat
        for (int l = 4; l < 64; l += 8) note (b, l, 2, 39, 1);                     // clap
        for (int l = 0; l < 64; l += 2) note (b, l, 3, (l % 8 == 6) ? 25 : 13 + (l % 3), 2);   // rolling bass, 16ths
        for (int l = 0; l < 64; l += 16) note (b, l, 4, 13, 3);                    // sub
        if (k) for (int l = 3; l < 64; l += 6) note (b, l, 5, 49, 4);              // stabs, syncopated
    }
    s.sequence = { 0, 0, 1, 1 };
    initFxSlot (s.mixer.ch[3].inserts[0], FxType::Filter);
    initFxSlot (s.mixer.ch[3].inserts[1], FxType::Drive);
    initFxSlot (s.mixer.ret[1].inserts[0], FxType::Delay);
    s.mixer.ch[5].send[1] = 0.4f;
    s.mixer.setUpDuck (0, 0b11000, 0.5f, 90.0f);   // the kick ducks the bass
    return fx;
}

// ---------------------------------------------------------------------------- playing through the real processor
struct Played { std::vector<float> L; double rms = 0, peak = 0; bool finite = true; };
static Played play (PaulaProcessor& p, double seconds, int block, std::function<int (int)> blockSize = nullptr)
{
    Played out;
    juce::AudioBuffer<float> buf (2, 4096);
    juce::MidiBuffer midi;
    const int total = (int) (seconds * p.getSampleRate());
    int b = 0;
    for (int done = 0; done < total; ++b)
    {
        const int n = std::min (total - done, blockSize ? blockSize (b) : block);
        juce::AudioBuffer<float> view (buf.getArrayOfWritePointers(), 2, n);
        view.clear();
        p.processBlock (view, midi);
        for (int i = 0; i < n; ++i)
        {
            const float l = view.getSample (0, i), r = view.getSample (1, i);
            out.finite &= std::isfinite (l) && std::isfinite (r);
            out.peak = std::max ({ out.peak, (double) std::abs (l), (double) std::abs (r) });
            out.rms += (double) l * l;
            out.L.push_back (l);
        }
        done += n;
    }
    out.rms = std::sqrt (out.rms / std::max (1, total));
    return out;
}
static std::unique_ptr<PaulaProcessor> openProject (Song&& s, double rate, int block)
{
    auto p = std::make_unique<PaulaProcessor>();
    p->setRateAndBufferSizeDetails (rate, block);
    p->prepareToPlay (rate, block);
    p->replaceSong (std::move (s));
    juce::Thread::sleep (400);   // (CHOPPAGE loads its break and HELIX its tables on their own threads)
    p->withLock ([&] { p->player.playSong (0, 0); });
    return p;
}
static double db (double v) { return 20 * std::log10 (std::max (v, 1e-12)); }

static void journey (Fixture fx, const juce::File& dir)
{
    std::printf ("\n== %s: the user journey\n", fx.name.c_str());
    const auto file = dir.getChildFile (fx.name + ".prv");
    // play it as made
    Song original = fx.song;
    auto p = openProject (std::move (fx.song), 48000, 512);
    const auto a = play (*p, 8.0, 512);
    CHECK (a.finite && a.rms > 1e-3 && a.peak < 4.0, "plays: rms %.1f dBFS, peak %.1f dBFS, finite %d", db (a.rms), db (a.peak), (int) a.finite);
    // SAVE (the Save path: plug-in states captured, then prv::saveSongFile)
    p->capturePluginStates();
    juce::String err;
    const bool saved = saveSongFile (p->song, file, err);
    CHECK (saved && file.getSize() > 0, "saved %s (%lld bytes)%s", file.getFileName().toRawUTF8(), (long long) file.getSize(), saved ? "" : (" " + err).toRawUTF8());
    // CLOSE, REOPEN
    p.reset();
    Song loaded; juce::StringArray notes;
    const bool read = loadSongFile (file, loaded, err, notes);
    CHECK (read, "reopened%s", read ? "" : (": " + err).toRawUTF8());
    CHECK (writeSong (loaded).getSize() > 0 && loaded.instruments[0].name == original.instruments[0].name && loaded.blocks.size() == original.blocks.size()
           && loaded.sequence == original.sequence && loaded.tempo == original.tempo && loaded.mixer.ch[0].inserts[0].type == original.mixer.ch[0].inserts[0].type,
           "reopened project matches: %zu blocks, sequence of %zu, tempo %d, instrument 1 '%s'", loaded.blocks.size(), loaded.sequence.size(), loaded.tempo, loaded.instruments[0].name.c_str());
    // RESUME PLAYBACK: the same music as before the save
    Song again = loaded;
    auto q = openProject (std::move (loaded), 48000, 512);
    const auto b = play (*q, 8.0, 512);
    double maxDiff = 0; for (size_t i = 0; i < std::min (a.L.size(), b.L.size()); ++i) maxDiff = std::max (maxDiff, (double) std::abs (a.L[i] - b.L[i]));
    CHECK (b.finite && std::abs (db (b.rms) - db (a.rms)) < 0.1, "after reopening it plays the same: rms %.2f vs %.2f dBFS; largest sample difference %.3g%s",
           db (b.rms), db (a.rms), maxDiff, maxDiff == 0 ? " (bit-identical)" : "");
    // RENDER (the RENDER WAV path: renderSongToWav with the processor's plug-in factories), twice: the same file
    const auto wav1 = dir.getChildFile (fx.name + ".wav"), wav2 = dir.getChildFile (fx.name + " (again).wav");
    juce::String e1, e2;
    const bool r1 = renderSongToWav (again, q->player.options, 48000, wav1, e1, q->pluginFactory(), q->synthFactory());
    const bool r2 = renderSongToWav (again, q->player.options, 48000, wav2, e2, q->pluginFactory(), q->synthFactory());
    juce::MemoryBlock m1, m2; wav1.loadFileAsData (m1); wav2.loadFileAsData (m2);
    double secs = 0, rpeak = 0;
    if (auto reader = std::unique_ptr<juce::AudioFormatReader> (juce::WavAudioFormat().createReaderFor (new juce::MemoryInputStream (m1, false), true)))
    {
        secs = (double) reader->lengthInSamples / reader->sampleRate;
        juce::Range<float> rl[2]; reader->readMaxLevels (0, reader->lengthInSamples, rl, 2);
        rpeak = std::max ({ std::abs (rl[0].getStart()), std::abs (rl[0].getEnd()), std::abs (rl[1].getStart()), std::abs (rl[1].getEnd()) });
    }
    CHECK (r1 && r2 && secs > 2 && rpeak > 1e-3, "rendered %s: %.1f s, peak %.1f dBFS%s", wav1.getFileName().toRawUTF8(), secs, db (rpeak), (r1 && r2) ? "" : (" " + e1 + " " + e2).toRawUTF8());
    CHECK (m1 == m2, "rendering twice gives the same file (%zu bytes)%s", m1.getSize(), m1 == m2 ? "" : " - DIFFERENT");
    // AUTOSAVE and recovery: written during the session, found after a crash, loads as the song
    const auto asDir = dir.getChildFile ("autosave-" + juce::String (fx.name).retainCharacters ("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"));
    asDir.deleteRecursively();
    q->capturePluginStates();
    const bool as1 = writeAutosave (q->song, file.getFullPathName(), asDir, "SESSION-1", nullptr);
    const bool as2 = writeAutosave (q->song, file.getFullPathName(), asDir, "SESSION-1", nullptr);
    const auto cands = recoveryCandidates (asDir, "SESSION-1");
    Song rec; juce::String re; juce::StringArray rn;
    const bool recovered = ! cands.empty() && loadSongFile (cands.front().file, rec, re, rn);
    CHECK (as1 && as2 && recovered && writeSong (rec).getSize() == writeSong (q->song).getSize(), "autosave written twice; %zu recovery copies offered; the newest loads as the song", cands.size());
}

// ---------------------------------------------------------------------------- stress
static void stress (const juce::File& dir)
{
    std::printf ("\n== stress: rates, block sizes, variable blocks, repeated transport and loads (JUNGLE 170)\n");
    const auto song = jungle (dir).song;
    for (double rate : { 44100.0, 48000.0, 88200.0, 96000.0 })
    {
        std::string row; bool ok = true;
        for (int bs : { 64, 128, 256, 512, 1024 })
        {
            auto p = openProject (Song (song), rate, bs);
            const auto r = play (*p, 3.0, bs);
            ok &= r.finite && r.rms > 1e-3 && r.peak < 4.0;
            char t[64]; std::snprintf (t, sizeof t, " %d:%.1f", bs, db (r.rms)); row += t;
        }
        CHECK (ok, "%.1f kHz, blocks 64..1024 play (rms dBFS by block size:%s)", rate / 1000, row.c_str());
    }
    {
        auto p = openProject (Song (song), 48000, 2048);
        std::mt19937 rng (9);
        const auto r = play (*p, 6.0, 0, [&] (int) { return 1 + (int) (rng() % 2048); });
        CHECK (r.finite && r.rms > 1e-3, "a different block size every block (1..2048): rms %.1f dBFS, finite", db (r.rms));
        // repeated transport: stop / play / jump 200 times while it renders
        juce::AudioBuffer<float> buf (2, 256); juce::MidiBuffer m; bool finite = true;
        for (int k = 0; k < 200; ++k)
        {
            p->withLock ([&] { if (k % 3 == 0) p->player.stop(); else p->player.playSong ((k * 7) % (int) p->song.sequence.size(), (k * 13) % 64); });
            for (int i = 0; i < 4; ++i) { buf.clear(); p->processBlock (buf, m); for (int c = 0; c < 2; ++c) for (int j = 0; j < 256; ++j) finite &= std::isfinite (buf.getSample (c, j)); }
        }
        p->withLock ([&] { p->player.stop(); });
        const auto tail = play (*p, 3.0, 256);
        CHECK (finite && tail.L.size() > 0 && db (std::sqrt (std::inner_product (tail.L.end() - 48000, tail.L.end(), tail.L.end() - 48000, 0.0) / 48000)) < -60,
               "200 stop / play / jump operations: finite; silent within 3 s of the last stop (no stuck notes)");
    }
    {
        // repeated project loads into one processor while it plays (each load as File > Open does: replaceSong)
        auto p = openProject (Song (song), 48000, 512);
        bool finite = true;
        for (int k = 0; k < 20; ++k)
        {
            Song s = k % 2 ? garage (dir).song : jungle (dir).song;
            p->replaceSong (std::move (s));
            p->withLock ([&] { p->player.playSong (0, 0); });
            finite &= play (*p, 0.5, 512).finite;
        }
        CHECK (finite, "20 project loads while playing: finite throughout");
    }
    {
        // sample-rate changes on one running processor (the audio settings changed while a project plays)
        auto p = openProject (Song (song), 44100, 256);
        bool ok = true; std::string row;
        for (double rate : { 96000.0, 48000.0, 88200.0, 44100.0, 96000.0 })
        {
            p->releaseResources(); p->setRateAndBufferSizeDetails (rate, 256); p->prepareToPlay (rate, 256);
            const auto r = play (*p, 2.0, 256);
            ok &= r.finite && r.rms > 1e-3 && r.peak < 4.0;
            char t[48]; std::snprintf (t, sizeof t, " %.1fk:%.1f", rate / 1000, db (r.rms)); row += t;
        }
        CHECK (ok, "the rate changed 5 times on one playing processor (44.1 -> 96 -> 48 -> 88.2 -> 44.1 -> 96): plays each time (%s)", row.c_str());
    }
    {
        // large samples: two 10-minute stereo 48 kHz samples (2 x 110 MB as the engine holds them), played and saved
        Song s = jungle (dir).song;
        for (int k : { 5, 6 })
        {
            auto& in = s.instruments[(size_t) k]; in = Instrument(); in.name = k == 5 ? "LONG A" : "LONG B";
            const size_t n = 48000u * 600u; in.data.resize (n); in.dataR.resize (n);
            for (size_t i = 0; i < n; ++i) { const int16_t v = (int16_t) (8000.0 * std::sin ((double) i * 0.0577 * (k - 4))); in.data[i] = v; in.dataR[i] = (int16_t) -v; }
            in.rate = 48000; in.natRate = 48000;
            note (s.blocks[0], 0, 6, 37, k + 1);
        }
        auto p = openProject (std::move (s), 48000, 512);
        const auto r = play (*p, 4.0, 512);
        CHECK (r.finite && r.rms > 1e-3, "two 10-minute stereo samples in the project play (rms %.1f dBFS)", db (r.rms));
        p->capturePluginStates();
        const auto f = dir.getChildFile ("LARGE SAMPLES.prv"); juce::String err;
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        const bool saved = saveSongFile (p->song, f, err);
        const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
        Song back; juce::StringArray notes;
        const bool loaded = saved && loadSongFile (f, back, err, notes);
        CHECK (saved && loaded && back.instruments[5].data == p->song.instruments[5].data && back.instruments[6].dataR == p->song.instruments[6].dataR,
               "and save (%.1f MB file, %.0f ms) and reload sample-exact", f.getSize() / 1048576.0, ms);
        f.deleteFile();
    }
}

// ---------------------------------------------------------------------------- project integrity (beta section 8)
// missing plug-ins, an instrument with no sample, damaged / foreign / newer files. (Samples, ROM tones, CHOPPAGE's
// break and every built-in synth's settings are inside the .prv itself, so a project can't lose them by moving
// computer: the only references outside it are VST3 / AU plug-ins and MIDI / CV gear.)
static void integrity (const juce::File& dir)
{
    std::printf ("\n== project integrity\n");
    // 1. plug-ins that aren't installed: the project opens and plays, and their settings survive a save untouched
    {
        Song s = house (dir).song;
        std::vector<uint8_t> instState (300), fxState (777);
        for (size_t i = 0; i < instState.size(); ++i) instState[i] = (uint8_t) (i * 7 + 1);
        for (size_t i = 0; i < fxState.size(); ++i) fxState[i] = (uint8_t) (i * 13 + 5);
        auto& in = s.instruments[6];
        in = Instrument(); in.name = "GONE SYNTH"; in.plugin = true;
        in.pluginKey = "VST3|/Library/Audio/Plug-Ins/VST3/Not Installed.vst3|BETA1234"; in.pluginName = "NOT INSTALLED"; in.pluginState = instState;
        note (s.blocks[0], 0, 7, 37, 7); note (s.blocks[0], 16, 7, 44, 7);
        auto& fx = s.mixer.ch[1].inserts[2];
        fx = FxSlot(); fx.type = FxType::Plugin; fx.pluginKey = "AU|aufx|Gone|Beta"; fx.pluginName = "GONE FX"; fx.pluginState = fxState;
        auto p = openProject (std::move (s), 48000, 256);
        const auto out = play (*p, 4.0, 256);
        CHECK (out.finite && out.rms > 1e-4, "missing VST3 instrument + missing AU insert: the project still plays (rms %.1f dBFS), finite", db (out.rms));
        CHECK (p->pluginHost.lastError ("VST3|/Library/Audio/Plug-Ins/VST3/Not Installed.vst3|BETA1234").isNotEmpty(),
               "the missing plug-in is reported: \"%s\"", p->pluginHost.lastError ("VST3|/Library/Audio/Plug-Ins/VST3/Not Installed.vst3|BETA1234").toRawUTF8());
        p->capturePluginStates();
        const auto f = dir.getChildFile ("MISSING PLUGINS.prv");
        juce::String err;
        CHECK (saveSongFile (p->song, f, err), "a project with missing plug-ins saves (%s)", err.toRawUTF8());
        Song back; juce::StringArray notes;
        const bool ok = loadSongFile (f, back, err, notes);
        CHECK (ok && back.instruments[6].pluginKey == p->song.instruments[6].pluginKey && back.instruments[6].pluginState == instState
                  && back.mixer.ch[1].inserts[2].type == FxType::Plugin && back.mixer.ch[1].inserts[2].pluginState == fxState,
               "after the save their keys and settings are byte-for-byte as they were (300 + 777 bytes): ready for the computer that has them");
    }
    // 2. an instrument with no sample (deleted, or never loaded) that the patterns still play
    {
        Song s = garage (dir).song;
        s.instruments[1].data.clear(); s.instruments[1].dataR.clear(); s.instruments[1].loopStart = 0; s.instruments[1].loopLength = 0;
        auto p = openProject (std::move (s), 44100, 512);
        const auto out = play (*p, 4.0, 512);
        CHECK (out.finite && out.rms > 1e-4, "the vocal's sample removed: the rest of the project plays (rms %.1f dBFS), finite", db (out.rms));
    }
    // 3. files that aren't usable songs: refused with a reason, quickly, nothing half-loaded
    {
        const auto good = juce::File (__FILE__).getParentDirectory().getChildFile ("data/beta_fixtures/JUNGLE 170.prv");
        juce::MemoryBlock whole; good.loadFileAsData (whole);
        std::vector<std::pair<std::string, juce::MemoryBlock>> bad;
        bad.push_back ({ "an empty file", {} });
        bad.push_back ({ "3 bytes", juce::MemoryBlock ("PRV", 3) });
        { juce::MemoryBlock m (4096); juce::Random r (7); for (size_t i = 0; i < m.getSize(); ++i) m[i] = (char) r.nextInt (256); bad.push_back ({ "4 KB of noise", m }); }
        { juce::MemoryBlock m; dir.getChildFile ("break170.wav").loadFileAsData (m); bad.push_back ({ "a WAV renamed .prv", m }); }
        for (double frac : { 0.1, 0.5, 0.9, 0.999 })
            bad.push_back ({ "the jungle project cut off at " + std::to_string ((int) (frac * 1000) / 10.0).substr (0, 4) + " %", juce::MemoryBlock (whole.getData(), (size_t) ((double) whole.getSize() * frac)) });
        // (a song from a newer version: the same project with a version number past this one's)
        {
            juce::MemoryOutputStream raw; { juce::GZIPDecompressorInputStream gz (new juce::MemoryInputStream (whole, false), true); raw.writeFromInputStream (gz, -1); }
            juce::MemoryBlock plain = raw.getMemoryBlock();
            if (plain.getSize() > 8) { plain[4] = 0; plain[5] = 0; plain[6] = 0; plain[7] = 99; }
            juce::MemoryOutputStream z; { juce::GZIPCompressorOutputStream gz (z); gz.write (plain.getData(), plain.getSize()); }
            bad.push_back ({ "a song saved by a newer version (format 99)", z.getMemoryBlock() });
        }
        for (auto& [what, data] : bad)
        {
            const auto f = dir.getChildFile ("BAD.prv"); f.replaceWithData (data.getData(), data.getSize());
            Song s; juce::String err; juce::StringArray notes;
            const auto t0 = juce::Time::getMillisecondCounterHiRes();
            const bool ok = loadSongFile (f, s, err, notes);
            const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
            // refused with a reason - or, for a file cut short, opened flagged incomplete with a note (NEW-020); never silently
            const bool flagged = ok && s.incompleteFile && notes.joinIntoString (" ").contains ("ENDS EARLY");
            const std::string verdict = ! ok ? "refused" : flagged ? "opened flagged INCOMPLETE, as an unsaved song" : "OPENED SILENTLY";
            CHECK (((! ok && err.isNotEmpty()) || flagged) && ms < 2000, "%s: %s in %.0f ms - \"%s\"", what.c_str(), verdict.c_str(), ms,
                   (ok ? notes.joinIntoString (" ") : err).substring (0, 90).toRawUTF8());
        }
    }
}

// ---------------------------------------------------------------------------- a real project from an earlier version
// PRV_OWNER_PROJECT=file.prv: a project the owner made with an earlier release (not kept in the repository: it may
// hold samples that aren't ours to publish). It opens, plays, saves and reopens as the same song.
static void ownerProject (const juce::File& dir)
{
    const char* path = std::getenv ("PRV_OWNER_PROJECT");
    if (path == nullptr) return;
    const juce::File f (path);
    std::printf ("\n== an owner project from an earlier version: %s\n", f.getFileName().toRawUTF8());
    juce::MemoryBlock raw; f.loadFileAsData (raw);
    juce::MemoryOutputStream plain; { juce::GZIPDecompressorInputStream gz (new juce::MemoryInputStream (raw, false), true); plain.writeFromInputStream (gz, -1); }
    const int version = plain.getDataSize() >= 8 ? (int) juce::ByteOrder::bigEndianInt ((const char*) plain.getData() + 4) : -1;
    Song s; juce::String err; juce::StringArray notes;
    const bool ok = loadSongFile (f, s, err, notes);
    CHECK (ok, "format v%d (this version writes v37): opens (%s)", version, ok ? notes.joinIntoString ("; ").toRawUTF8() : err.toRawUTF8());
    if (! ok) return;
    int used = 0; for (auto& in : s.instruments) used += ! in.data.empty() || in.isPlugin();
    auto p = openProject (Song (s), 48000, 256);
    const auto r = play (*p, 10.0, 256);
    CHECK (r.finite && r.rms > 1e-4, "plays 10 s (%d instruments in use, %d blocks): rms %.1f dBFS, peak %.1f dBFS, finite", used, (int) s.blocks.size(), db (r.rms), db (r.peak));
    p->capturePluginStates();
    const auto again = dir.getChildFile ("OWNER RESAVED.prv");
    CHECK (saveSongFile (p->song, again, err), "saves in the current format");
    Song back; juce::StringArray n2;
    const bool ok2 = loadSongFile (again, back, err, n2);
    CHECK (ok2 && writeSong (back).getSize() > 0 && writeSong (back) == writeSong (p->song), "reopens as the same song (written again: byte-identical)");
    auto p2 = openProject (std::move (back), 48000, 256);
    const auto r2 = play (*p2, 10.0, 256);
    double diff = 0; for (size_t i = 0; i < std::min (r.L.size(), r2.L.size()); ++i) diff = std::max (diff, (double) std::abs (r.L[i] - r2.L[i]));
    CHECK (r2.finite && diff <= 0.0, "the resaved project plays the same 10 s as the original file (largest difference %.3g)", diff);
    again.deleteFile();
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File out = argc > 2 && std::string (argv[1]) == "fixtures" ? juce::File (argv[2])
                                                                           : juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv-journey");
    out.createDirectory();
    std::printf ("Paula's Revenge - private-beta user journeys (Tests/JourneyTest.cpp), working in %s\n", out.getFullPathName().toRawUTF8());
    journey (jungle (out), out);
    journey (garage (out), out);
    journey (house (out), out);
    journey (techHouse (out), out);
    integrity (out);
    ownerProject (out);
    if (! std::getenv ("PRV_JOURNEY_QUICK")) stress (out);
    std::printf ("\n%d / %d checks passed%s\n", checks - failures, checks, failures ? " - FAILURES" : "");
    return failures ? 1 : 0;
}
