// Paula's Revenge - (PW.15, 30 Dec 2026) NOTE RELEASE: a new note on a track lets the one before it release (POLY) or give way smoothly (MONO), as the keys do; and its place in the song file
#define main studio_load_main
#include "StudioLoadStudy.cpp"
#undef main
#include <JuceHeader.h>
#include "../Source/SongFile.h"
#include "../Source/engine/Bounce.h"
#include "../Source/engine/DrumLab.h"
namespace
{
int bad = 0, count = 0; juce::StringArray wrong;
void check (const char* what) { ++count; if (! wrong.isEmpty()) ++bad; std::printf ("%s %s%s\n", wrong.isEmpty() ? "PASS" : "FAIL", what, wrong.isEmpty() ? "" : (" - WRONG: " + wrong.joinIntoString ("; ")).toRawUTF8()); std::fflush (stdout); wrong.clear(); }
using Buf = std::vector<float>;
std::unique_ptr<PluginSynth> synth (int, const Instrument& in, double r) { if (in.isBuiltin()) return createBuiltinSynth (in, r); return std::make_unique<HostedSynth>(); }
std::unique_ptr<Effect> effect (int, const FxSlot&, double) { return std::make_unique<HostedFx>(); }
std::unique_ptr<Player> player (const Song& s, PaulaOptions o, bool play = true)
{
    auto p = std::make_unique<Player>(); p->options = o; p->setSampleRate (48000); p->synths().factory = synth; p->mixer().pluginFactory = effect; p->synths().syncNow (s, 48000); p->synths().prepare (48000, MixerEngine::kMaxBlock); p->synths().readyForRender (s); p->setSong (&s); p->mixer().syncEffectsNow (s.mixer);
    if (play) { Buf a (MixerEngine::kMaxBlock), b = a; p->render (a.data(), b.data(), MixerEngine::kMaxBlock); p->playSong(); } return p;
}
Buf take (Player& p, int n, int block = 64, const std::function<void (Player&, int)>& at = {}) { Buf out, l ((size_t) block), r = l; for (int d = 0; d < n; d += block) { if (at) at (p, d); p.render (l.data(), r.data(), block); for (int i = 0; i < block; ++i) { out.push_back (l[(size_t) i]); out.push_back (r[(size_t) i]); } } return out; }
Buf run (const Song& s, PaulaOptions o, double secs = 0.8) { auto p = player (s, o); return take (*p, (int) (secs * 48000)); }
double top (const Buf& a, size_t from = 0, size_t to = 0) { double w = 0; for (size_t i = from; i < std::min (a.size(), to ? to : a.size()); ++i) w = std::max (w, (double) std::abs (a[i])); return w; }
double db (double x) { return 20 * std::log10 (std::max (x, 1e-9)); }
double bend (const Buf& a, size_t from, size_t to) { double w = 0; for (size_t i = from + 4; i < std::min (a.size(), to); i += 2) w = std::max (w, (double) std::abs (a[i] - 2 * a[i - 2] + a[i - 4])); return w; }
// the furthest a is from b + c
double off (const Buf& a, const Buf& b, const Buf* c = nullptr, size_t from = 0) { double w = 0; for (size_t i = from; i < std::min (a.size(), b.size()); ++i) w = std::max (w, (double) std::abs (a[i] - b[i] - (c != nullptr ? (*c)[i] : 0.0f))); return w; }
Instrument bass (double release, bool looped = true, double hz = 54.9, double amp = 0.3)
{
    Instrument in; in.volume = 64; in.amigaPan = false; const int len = (int) std::lround (16574.0 / hz * 20);
    for (int i = 0; i < len; ++i) in.data.push_back ((int16_t) std::lround (32000 * amp * std::sin (6.283185307 * i * 20 / len + 0.4)));
    if (looped) { in.loopStart = 0; in.loopLength = len; }
    in.volEnv.on = true; in.volEnv.attack = 0.002f; in.volEnv.decay = 0.1f; in.volEnv.sustain = 0.8f; in.volEnv.release = (float) release; return in;
}
std::unique_ptr<Song> simple (double release = 0.03) { auto s = std::make_unique<Song>(); s->numTracks = 4; s->tempo = 170; s->instruments[0] = bass (release); s->instruments[1] = bass (release, true, 82.4); return s; }
void put (Song& s, int line, int note, int ins, int track = 0, int cmd = 0, int param = 0) { s.blocks[0].at (line, track) = { (uint8_t) note, (uint8_t) ins, (uint8_t) cmd, (uint8_t) param }; }
PaulaOptions machine (PaulaOptions::Model m, bool stepped) { PaulaOptions o; o.model = m; o.zeroOrderHold = stepped; o.crunch8ch = false; return o; }
PaulaOptions clean() { return machine (PaulaOptions::Model::Clean, false); }
constexpr int kCmdSlice = cmdLetter ('S'), kCmdMicro = cmdLetter ('M'), kCmdRoll = cmdLetter ('R');
const double kLine = 48000 * 2.5 / 170 * 6;
}

int main()
{
    using M = PaulaOptions::Model;
    {
        // looped bass, notes straight after each other: the same note and others, on every machine, stepped and smooth: no click where they meet, nor where the release ends
        for (auto m : { M::Clean, M::A500, M::A1200, M::S950, M::S1000 }) for (bool stepped : { false, true })
        {
            double b[2] {}, own = 0;
            for (int on = 0; on < 2; ++on)
            {
                auto s = simple(); for (int l = 0; l < 32; l += 4) put (*s, l, l % 8 ? 37 : 40, l % 16 == 12 ? 2 : 1); s->noteRelease = on != 0; const auto x = run (*s, machine (m, stepped), 1.6);
                for (int k = 1; k < 8; ++k) { const auto at = (size_t) std::lround (kLine * 4 * k) * 2; b[on] = std::max (b[on], bend (x, at - 100, at + 2 * 2400)); if (! on) own = std::max (own, bend (x, at - 4800, at - 100)); }
            }
            std::printf ("     machine %d%s: the sharpest bend where notes meet %.1f dB, with NOTE RELEASE %.1f (a note's own %.1f)\n", (int) m, stepped ? ", stepped" : "", db (b[0]), db (b[1]), db (own));
            if (db (b[1]) > std::max (db (own) + 8, -45.0) || db (b[0]) < db (b[1]) + 9) wrong.add ("machine " + juce::String ((int) m) + (stepped ? " stepped" : "") + ": still a click");
        }
        check ("a looped bass, note after note, five machines, stepped and smooth: the click is there without it and gone with it");
    }
    {
        // what is heard is exactly the new note as it is alone, and the old one as an OFF on that line would release it: nothing late, no attack touched. By every way a note can start
        struct Way { const char* name; int cmd, param; std::function<void (Song&)> set; };
        const Way ways[] = { { "a plain note", 0, 0, {} }, { "an offset", 9, 4, {} }, { "a slice", kCmdSlice, 1, [] (Song& s) { for (int i = 0; i < 2; ++i) { s.instruments[(size_t) i].slices = { 0, 1500, 3000 }; } } }, { "a late note, EDx", 0xE, 0xD3, {} }, { "micro-timing, Mxx", kCmdMicro, 0x30, {} },
                             { "GROOVE", 0, 0, [] (Song& s) { s.grooveKind = 2; s.grooveAmount = 70; } }, { "a roll", kCmdRoll, 0x02, {} }, { "a vintage filter", 0, 0, [] (Song& s) { for (int i = 0; i < 2; ++i) { s.instruments[(size_t) i].filter = FilterType::LowPass; s.instruments[(size_t) i].cutoff = 900; } } },
                             { "a Mega Synth filter", 0, 0, [] (Song& s) { for (int i = 0; i < 2; ++i) { s.instruments[(size_t) i].filter = FilterType::LowPass; s.instruments[(size_t) i].filterModel = 2; s.instruments[(size_t) i].cutoff = 700; } } } };
        const int late = 5;   // (an odd line, which a groove moves)
        for (const auto& w : ways) for (int ins : { 1, 2 }) for (bool stepped : { false, true })
        {
            auto make = [&] (int what) { auto s = simple (0.06); s->noteRelease = true; if (w.set) w.set (*s); 
                if (what != 2) put (*s, 0, 37, 1); if (what != 1) put (*s, late, 44, ins, 0, w.cmd, w.param); else { put (*s, late, kNoteOff, 0, 0, w.cmd == 0xE || w.cmd == kCmdMicro ? w.cmd : 0, w.cmd == 0xE || w.cmd == kCmdMicro ? w.param : 0); } return run (*s, machine (M::Clean, stepped)); };
            const auto both = make (0), first = make (1), second = make (2); double d = off (both, first, &second);
            if (w.cmd == kCmdMicro)   // (an OFF takes no Mxx, so the two can't be added: up to the note the old one goes on as if nothing came, and once it has let go only the new one is there, on its time)
            {
                auto s = simple (0.06); s->noteRelease = true; put (*s, 0, 37, 1); const auto held = run (*s, machine (M::Clean, stepped)); const auto line = (size_t) std::lround (kLine * late) * 2, at = (size_t) std::lround (kLine * (late + 0x30 / 128.0)) * 2;
                d = off (both, second, nullptr, at + 2 * 3200); for (size_t i = line; i < at - 200; ++i) d = std::max (d, (double) std::abs (both[i] - held[i])); if (std::abs (both[at + 600] - second[at + 600]) < 0.001f && std::abs (both[at + 800] - second[at + 800]) < 0.001f) d = 1;
            }
            if (d > 2.0e-5 || top (first) < 0.05 || top (second) < 0.05) wrong.add (juce::String (w.name) + (ins == 2 ? ", another instrument" : "") + (stepped ? ", stepped" : "") + ": " + juce::String (d, 6));
        }
        check ("the new note exactly as it is alone, on its time, over the old one's own release - offsets, slices, EDx, Mxx, GROOVE, rolls, filters, another instrument");
    }
    {
        for (bool stepped : { false, true })
        {
            auto make = [&] (int what, bool mono) { auto s = simple (0.4); s->noteRelease = true; s->instruments[0].mono = mono; if (what != 2) put (*s, 0, 37, 1); if (what != 1) put (*s, 4, 40, 1); return run (*s, machine (M::Clean, stepped)); };
            const auto at = (size_t) std::lround (kLine * 4) * 2; const auto mono = make (0, true), poly = make (0, false), alone = make (2, true);
            if (off (mono, alone, nullptr, at + 2 * (240 + 80)) > 1e-5) wrong.add ("MONO: the old note is still there after 5 ms"); if (off (poly, alone, nullptr, at + 2 * 9600) < 0.02) wrong.add ("POLY: no overlap"); if (db (bend (mono, at - 100, at + 1000)) > db (bend (alone, at, at + 1000)) + 12) wrong.add ("MONO clicks: " + juce::String (db (bend (mono, at - 100, at + 1000)), 1));
        }
        // MONO takes what is still releasing on other tracks as well
        auto s = simple (1.0); s->noteRelease = true; s->instruments[0].mono = true; put (*s, 0, 37, 1); put (*s, 2, kNoteOff, 0); put (*s, 3, 37, 2); put (*s, 4, 40, 1, 1); auto p = player (*s, clean()); take (*p, (int) (kLine * 3.9)); const int was = p->tailsActive(); take (*p, (int) (kLine * 0.3)); if (was != 1 || p->tailsActive() != 0) wrong.add ("a release on another track isn't taken over");
        check ("MONO: the old note gone in 5 ms, no click, over the tracks too; POLY: it rings through its own release");
    }
    {
        // what a tracker does on purpose stays: OFF, ECx, C00, slides, retriggers; an instrument without an envelope; and with the setting off, everything
        auto same = [&] (const char* what, const std::function<void (Song&)>& set) { Buf x[2]; for (int on = 0; on < 2; ++on) { auto s = simple(); s->noteRelease = on != 0; set (*s); x[on] = run (*s, clean(), 1.2); } if (x[0] != x[1] || top (x[0]) < 0.05) wrong.add (what); };
        same ("an OFF", [] (Song& s) { put (s, 0, 37, 1); put (s, 4, kNoteOff, 0); put (s, 8, 40, 1); });
        same ("ECx", [] (Song& s) { put (s, 0, 37, 1, 0, 0xE, 0xC3); put (s, 4, 40, 1); });
        same ("a slide", [] (Song& s) { put (s, 0, 37, 1); put (s, 4, 44, 1, 0, 3, 0x20); });
        same ("E9x", [] (Song& s) { put (s, 0, 37, 1, 0, 0xE, 0x92); });
        same ("no envelope: cut", [] (Song& s) { s.instruments[0].volEnv.on = false; put (s, 0, 37, 1); put (s, 3, 40, 1); });
        { auto s = simple (0.5); s->noteRelease = true; put (*s, 0, 37, 1); put (*s, 2, 0, 0, 0, 0xE, 0xC0); put (*s, 4, 40, 1); auto t = simple (0.5); t->noteRelease = true; put (*t, 4, 40, 1); if (off (run (*s, clean()), run (*t, clean()), nullptr, (size_t) std::lround (kLine * 4) * 2 + 40) > 1e-5) wrong.add ("a note cut by ECx comes back under the next"); }
        // (a fade on the note's step, with ANTI-CLICK: it went into two tails, twice as loud for a moment)
        { double m[2]; for (int ac = 0; ac < 2; ++ac) { auto s = simple(); s->instruments[0].volEnv.on = false; s->antiClick = (uint8_t) (ac * 2); put (*s, 0, 37, 1); put (*s, 4, 37, 1, 0, 0xE, 0xF8); m[ac] = top (run (*s, clean()), (size_t) std::lround (kLine * 4) * 2, (size_t) std::lround (kLine * 4) * 2 + 192); } if (std::abs (m[0] - m[1]) > 1e-6) wrong.add ("a fade with ANTI-CLICK is doubled: " + juce::String (m[0], 4) + ", " + juce::String (m[1], 4)); }
        check ("OFF, ECx, slides, retriggers and an instrument without an envelope: as they were; a cut note stays cut");
    }
    {
        // the keys, as they are played: the same machine setting gives the end of a release without its click
        for (bool stepped : { false, true }) { double b[2]; for (int on = 0; on < 2; ++on) { auto s = simple(); s->noteRelease = on != 0; auto p = player (*s, machine (M::Clean, stepped), false); const auto x = take (*p, 48000, 64, [] (Player& q, int d) { if (d % 9600 == 0) { q.jamNoteOff (37); q.jamNoteOn (37, 0, 127, -1, -1, false); } }); b[on] = bend (x, 9600, x.size()); }
            std::printf ("     keys%s: %.1f dB, with it %.1f\n", stepped ? ", stepped" : "", db (b[0]), db (b[1])); if (db (b[1]) > -45) wrong.add ("a click from the keys"); if (stepped && b[1] > b[0] * 0.3) wrong.add ("a release's end still clicks"); }
        check ("from the keys: no click at the end of a release either");
    }
    {
        // a hard song for its places: 16 tracks, a note on every line, releases of 3 s; nothing allocated, nothing left behind
        auto s = simple (3.0); s->numTracks = 16; s->tempo = 255; s->speed = 2; s->noteRelease = true; for (auto& i : { 0, 1 }) s->instruments[(size_t) i].volume = 6; for (int l = 0; l < 64; ++l) for (int t = 0; t < 16; ++t) put (*s, l, 30 + (l + t) % 12, 1 + t % 2, t);
        auto p = player (*s, clean()); Buf l (256), r = l; int most = 0; allocs = 0; counting = true; for (int b = 0; b < 1500; ++b) { p->render (l.data(), r.data(), 256); most = std::max (most, p->tailsActive()); } counting = false; const long got = allocs; std::printf ("     most sounding at once under the notes %d, taken over early %d, cut dead %d, allocations %ld\n", most, p->releasesTakenOver, p->tailsCut, got);
        if (got != 0 || most > Player::kVoices * Player::kTailsPerVoice + 32 || most < 32 || p->tailsCut != 0) wrong.add ("allocated, too many, or cut"); p->stop(); if (p->tailsActive() != 0) wrong.add ("STOP leaves releases"); 
        auto q = simple (0.3); q->noteRelease = true; for (int k = 0; k < 16; ++k) put (*q, k, 37 + k % 5, 1); put (*q, 16, kNoteOff, 0); auto pq = player (*q, clean()); take (*pq, (int) (kLine * 16) + 48000 * 4 / 10); if (pq->tailsActive() != 0 || pq->voicesSounding() != 0) wrong.add ("a release never ends");
        pq->playSong(); take (*pq, (int) (kLine * 3.5)); if (pq->tailsActive() < 1) wrong.add ("nothing releasing"); pq->playSong(); if (pq->tailsActive() != 0) wrong.add ("a restart keeps old releases"); take (*pq, (int) (kLine * 2.5)); pq->setSong (s.get()); if (pq->tailsActive() != 0) wrong.add ("another song hears them");
        for (int ac = 0; ac < 2; ++ac) { q->antiClick = (uint8_t) ac; auto z = player (*q, clean()); take (*z, (int) (kLine * 5.5)); z->stop(); take (*z, 480); if (z->tailsActive() != 0) wrong.add ("STOP rings on" + juce::String (ac ? " with ANTI-CLICK" : "")); }
        check ("16 tracks with a note a line and 3 s releases: bounded, nothing allocated or cut dead; every release ends, and STOP, a restart and another song end them");
    }
    {
        // (NEW-110) a busy project whose effects are late - on a track, a group, a return, the master, an instrument, everywhere - then one with a single sample: it starts exactly when it does
        // from a fresh start, nothing of the last project is heard, and nothing says it is late (the play line, the meters and the Drum Lab's audition go by that)
        struct Late : Effect { std::vector<float> l = std::vector<float> (6000), r = l; size_t at = 0; void prepare (double) override {} void reset() override { std::fill (l.begin(), l.end(), 0.0f); std::fill (r.begin(), r.end(), 0.0f); } int latency() const override { return 6000; }
            void process (float* a, float* b, int n, const float*, double) override { for (int i = 0; i < n; ++i) { std::swap (a[i], l[at]); std::swap (b[i], r[at]); at = (at + 1) % l.size(); } } };
        auto one = [] (int kind) { auto s = std::make_unique<Song>(); s->numTracks = 4; s->tempo = 170; auto& in = s->instruments[0]; in.volume = 64; in.amigaPan = false; in.data.assign (30000, 15000); put (*s, 0, 37, 1); if (kind == 1) s->mixer.ch[0].volumeDb = -3; if (kind == 2) { s->mixer.trackDest[0] = 1; s->mixer.group[0].volumeDb = -1; } if (kind == 3) s->mixer.ch[1].inserts[0].type = FxType::Reverb; return s; };
        auto plug = [] (FxSlot& f) { f.type = FxType::Plugin; f.pluginKey = "late"; };
        auto busy = [&] (int w) { auto s = one (0); s->numTracks = 16; s->instruments[0].loopLength = 30000; for (int l = 0; l < 64; l += 2) for (int t = 0; t < 16; ++t) put (*s, l, 37, 1, t); if (w == 0 || w == 5) plug (s->mixer.ch[1].inserts[0]); if (w == 1 || w == 5) { plug (s->mixer.group[0].inserts[0]); s->mixer.trackDest[2] = 1; }
            if (w == 2 || w == 5) { plug (s->mixer.ret[0].inserts[0]); s->mixer.ch[0].send[0] = 0.5f; } if (w == 3 || w == 5) plug (s->mixer.master.inserts[0]); if (w == 4 || w == 5) plug (s->mixer.inst[0][0]); if (w == 6) { plug (s->mixer.ch[1].inserts[0]); s->mixer.ch[1].inserts[0].bypass = true; s->mixer.ch[2].volumeDb = -2; } return s; };
        auto change = [] (Player& p, Song& to) { auto c = p.mixer().plan (to.mixer, true); auto sc = p.synths().plan (to, 48000, true); std::vector<std::unique_ptr<Effect>> oe; std::vector<std::unique_ptr<PluginSynth>> os; p.stop(); p.jamAllOff(); p.setSong (&to); p.setLineLoop (-1, 0, 0); p.mixer().resetExcept (c); p.mixer().clearAutomation(); p.resetSwitches(); p.mixer().apply (c, oe, false); p.synths().apply (sc, os); p.songReplaced(); };   // (as the app's NEW and LOAD)
        auto onset = [] (const Buf& x) { for (size_t i = 0; i < x.size(); ++i) if (std::abs (x[i]) > 0.01f) return (int) (i / 2); return -1; };
        for (int kind = 0; kind < 4; ++kind) for (bool keys : { true, false })
        {
            int fresh = -1;
            for (int w = -1; w < 7; ++w)
            {
                auto p = std::make_unique<Player>(); p->options = clean(); p->setSampleRate (48000); p->mixer().pluginFactory = [] (int, const FxSlot&, double) -> std::unique_ptr<Effect> { return std::make_unique<Late>(); }; auto e = one (0), b = busy (std::max (0, w)), c = busy (5), s = one (kind); p->setSong (e.get()); p->jamTrack.store (0); take (*p, 4096);
                if (w >= 0) { change (*p, *b); p->playSong(); take (*p, 48000); if (p->latencySamples() < 6000) wrong.add ("the busy project isn't late"); if (w == 3) { change (*p, *c); p->playSong(); take (*p, 48000); } }   // (one change after another, too)
                change (*p, *s); const int said0 = p->latencySamples(); const auto quiet = take (*p, 9600); const int said = p->latencySamples(); if (keys) p->jamNoteOn (37, 0, 127, -1, -1, false); else p->playSong(); const int at = onset (take (*p, 24000)); if (w < 0) fresh = at;
                if (at < 0 || std::abs (at - fresh) > 1 || said0 != 0 || said != 0 || top (quiet) > 1e-5) wrong.add ("project " + juce::String (kind) + (keys ? ", a key" : ", played") + ", after " + juce::String (w) + ": starts at " + juce::String (at) + " (fresh: " + juce::String (fresh) + "), said to be late " + juce::String (said0) + " / " + juce::String (said) + ", left over " + juce::String (top (quiet), 4));
            }
        }
        // the same in one project: its last late effect taken off
        { auto p = std::make_unique<Player>(); p->options = clean(); p->setSampleRate (48000); p->mixer().pluginFactory = [] (int, const FxSlot&, double) -> std::unique_ptr<Effect> { return std::make_unique<Late>(); }; auto s = one (0); plug (s->mixer.master.inserts[0]); p->setSong (s.get()); p->mixer().syncEffectsNow (s->mixer); take (*p, 9600); const int with = p->latencySamples(); s->mixer.master.inserts[0] = FxSlot {}; p->mixer().syncEffectsNow (s->mixer); take (*p, 48000); if (with != 6000 || p->latencySamples() != 0) wrong.add ("taken off the master, the delay is still said: " + juce::String (p->latencySamples())); }
        check ("after a busy project with late effects - anywhere - one sample starts when it does from a fresh start; nothing of it is heard, and nothing is said to be late");
    }
    {
        const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("prv pw15", ""); dir.createDirectory(); const auto f = dir.getChildFile ("a.wav"); auto s = simple (0.08); s->noteRelease = true; for (int l = 0; l < 64; l += 2) put (*s, l, 37 + l % 7, 1 + l % 3 % 2);
        juce::String e; auto o = clean(); o.heardBlock = 256; o.heardRate = 48000; if (! renderSongToWav (*s, o, 48000, f, e, effect, synth)) wrong.add (e); auto p = player (*s, o); const auto live = take (*p, 48000 * 2, 256);
        juce::AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (m.createReaderFor (f)); if (r == nullptr) wrong.add ("no file"); else { juce::AudioBuffer<float> b (2, 96000); r->read (&b, 0, 96000, 0, true, true); double d = 0; for (int i = 0; i < 95000; ++i) d = std::max (d, (double) std::abs (b.getSample (0, i) - live[(size_t) i * 2])); if (d > 3e-7) wrong.add ("apart by " + juce::String (d, 7)); }
        dir.deleteRecursively(); check ("the WAV has what is heard");
    }
    {
        juce::String e; auto s = simple(); put (*s, 0, 37, 1); const auto plain = writeSong (*s); auto t = std::make_unique<Song>(); t->noteRelease = true; if (! readSong (plain.getData(), plain.getSize(), *t, e) || t->noteRelease || songLevel (*s) > 43) wrong.add ("a song saved before opens with it on");
        s->noteRelease = true; auto f = writeSong (*s); if (! readSong (f.getData(), f.getSize(), *t, e) || ! t->noteRelease || writeSong (*t) != f || songLevel (*t) != kSongLevelPw15 || songFileVersion (f.getData(), f.getSize()) != 43) wrong.add ("written and read: " + e);
        s->instruments[0].volEnv.on = false; s->instruments[1].volEnv.on = false; if (songLevel (*s) > 43) wrong.add ("asks for PW.15 with nothing to release"); f = writeSong (*s); if (! readSong (f.getData(), f.getSize(), *t, e) || ! t->noteRelease) wrong.add ("not kept: " + e); s->instruments[1].mono = true; if (songLevel (*s) != kSongLevelPw15) wrong.add ("MONO needs it");
        s = simple(); put (*s, 0, 37, 1); if (writeSong (*s) != plain) wrong.add ("off again, the file isn't as it was"); auto n = std::make_unique<Song>(); n->newSongChoices(); if (! n->noteRelease) wrong.add ("a new song"); n->reset(); if (n->noteRelease) wrong.add ("cleared");
        check ("the song file: on in new songs, off in every one saved before; RELS says which build it needs, where it is heard");
    }
    {
        // (NEW-014) files the delivered builds wrote themselves: read as the songs they are, and written again to the byte
        const auto dir = juce::File (__FILE__).getParentDirectory().getChildFile ("data/frozen"); if (! dir.isDirectory()) wrong.add ("no files at " + dir.getFullPathName());
        for (int level = 43; level <= 49; ++level)
        {
            const auto f = dir.getChildFile ("frozen_" + juce::String (level) + ".prv"); juce::MemoryBlock m; f.loadFileAsData (m); auto t = std::make_unique<Song>(); juce::String e; const auto n = juce::String (level) + ": ";
            if (! readSong (m.getData(), m.getSize(), *t, e)) { wrong.add (n + "not read: " + e); continue; }
            if (writeSong (*t) != m) wrong.add (n + "written again, not the same bytes"); if (songLevel (*t) != level) wrong.add (n + "asks for level " + juce::String (songLevel (*t))); if (t->name != "FROZEN" || t->tempo != 170 || t->instruments[0].data.size() != 700 || t->instruments[0].volEnv.release != 0.125f || t->mixer.trackDest[3] != 2 || t->blocks[0].at (4, 4).param != 0x30 || t->notes.empty()) wrong.add (n + "not the song it was");
            if (t->fades().first != (level >= 44 ? 1 : 0) || t->instruments[4].isDrumLab() != (level >= 45) || t->drumLabGroove != (level >= 47) || t->antiClick != (level >= 48 ? 2 : 0) || t->gritShut != (level >= 48) || t->noteRelease != (level >= 49)) wrong.add (n + "what it adds isn't there, or something it doesn't have is");
            if (level >= 45 && t->instruments[4].isDrumLab()) { const auto& k = *t->instruments[4].kit.get(); if (k.pattern[0].at (0, 6).hits != 3 || (level >= 46 && (k.pattern[1].bars != 1 || k.pattern[1].at (0, 4).over != 4)) || (level >= 47 && ! k.pattern[0].at (0, 10).shaped())) wrong.add (n + "its Drum Lab"); }
            if (top (run (*t, clean(), 0.5)) < 0.01) wrong.add (n + "silent");
        }
        check ("songs written by PW.8, PW.9, PW.11, PW.12, PW.13 and PW.14 themselves: read as they were, written again to the byte, and they play");
    }
    std::printf ("%d of %d passed\n", count - bad, count); return bad ? 1 : 0;
}
