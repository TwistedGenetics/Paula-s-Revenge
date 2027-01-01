// Paula's Revenge - (PW.14, ChatGPT's review of 30 Dec 2026) an export against what is heard (NEW-108), a song's ANTI-CLICK (PB-008) and its 8CH GRIT with shut tracks (NEW-065), and their place in the song file
#define main studio_load_main
#include "StudioLoadStudy.cpp"
#undef main
#include <JuceHeader.h>
#include "../Source/SongFile.h"
#include "../Source/engine/Bounce.h"
#include "../Source/engine/DrumLab.h"
#include "../Source/engine/Commands.h"
namespace
{
int bad = 0, count = 0; juce::StringArray wrong;
void check (const char* what) { ++count; if (! wrong.isEmpty()) ++bad; std::printf ("%s %s%s\n", wrong.isEmpty() ? "PASS" : "FAIL", what, wrong.isEmpty() ? "" : (" - WRONG: " + wrong.joinIntoString ("; ")).toRawUTF8()); std::fflush (stdout); wrong.clear(); }
using Buf = std::vector<float>;
struct LateFx : HostedFx { std::vector<float> l = std::vector<float> (3000), r = l; size_t at = 0; int latency() const override { return 3000; } void process (float* a, float* b, int n, const float* p2, double t) override { HostedFx::process (a, b, n, p2, t); for (int i = 0; i < n; ++i) { std::swap (a[i], l[at]); std::swap (b[i], r[at]); at = (at + 1) % l.size(); } } };
bool lateFx = false;
std::unique_ptr<PluginSynth> synth (int, const Instrument& in, double r) { if (in.isBuiltin()) return createBuiltinSynth (in, r); return std::make_unique<HostedSynth>(); }
std::unique_ptr<Effect> effect (int slot, const FxSlot&, double) { if (lateFx && slot == trackSlot (3, 0)) return std::make_unique<LateFx>(); return std::make_unique<HostedFx>(); }
std::unique_ptr<Player> player (const Song& s, PaulaOptions o, double rate, bool play = true)
{
    auto p = std::make_unique<Player>(); p->options = o; p->setSampleRate (rate); p->synths().factory = synth; p->mixer().pluginFactory = effect; p->synths().syncNow (s, rate); p->synths().prepare (rate, MixerEngine::kMaxBlock); p->synths().readyForRender (s); p->setSong (&s); p->mixer().syncEffectsNow (s.mixer);
    if (play) { Buf a (MixerEngine::kMaxBlock), b = a; p->render (a.data(), b.data(), MixerEngine::kMaxBlock); p->playSong(); } return p;
}
Buf take (Player& p, int n, int block, const std::function<void (Player&, int)>& at = {}) { Buf out, l ((size_t) block), r = l; for (int d = 0; d < n; d += block) { if (at) at (p, d); p.render (l.data(), r.data(), block); for (int i = 0; i < block; ++i) { out.push_back (l[(size_t) i]); out.push_back (r[(size_t) i]); } } return out; }
Buf wav (const juce::File& f, int n) { juce::AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (m.createReaderFor (f)); Buf out; if (r == nullptr) return out; juce::AudioBuffer<float> b (2, n); r->read (&b, 0, n, 0, true, true); for (int i = 0; i < n; ++i) { out.push_back (b.getSample (0, i)); out.push_back (b.getSample (1, i)); } return out; }
double apart (const Buf& a, const Buf& b, size_t from = 0, size_t to = 0) { double w = 0; for (size_t i = from; i < std::min ({ a.size(), b.size(), to ? to : a.size() }); ++i) w = std::max (w, (double) std::abs (a[i] - b[i])); return w; }
double top (const Buf& a, size_t from = 0, size_t to = 0) { double w = 0; for (size_t i = from; i < std::min (a.size(), to ? to : a.size()); ++i) w = std::max (w, (double) std::abs (a[i])); return w; }
double bend (const Buf& a, size_t from, size_t to) { double w = 0; for (size_t i = from + 4; i < std::min (a.size(), to); i += 2) w = std::max (w, (double) std::abs (a[i] - 2 * a[i - 2] + a[i - 4])); return w; }
double db (double x) { return 20 * std::log10 (std::max (x, 1e-9)); }
Instrument tone (double hz, double amp, int len, double decay, double phase = 0) { Instrument in; in.volume = 64; in.amigaPan = false; for (int i = 0; i < len; ++i) in.data.push_back ((int16_t) std::lround (32000 * amp * std::sin (6.283185307 * hz * i / 16574.0 + phase) * (decay > 0 ? std::exp (-i / 16574.0 * decay) : 1.0) * std::min (1.0, (len - 1 - i) / (decay > 0 ? 300.0 : 1.0)))); return in; }
std::unique_ptr<Song> simple() { auto s = std::make_unique<Song>(); s->numTracks = 8; s->tempo = 170; s->instruments[0] = tone (54.9, 0.9, 40000, 0); s->instruments[1] = tone (150, 0.95, 5000, 14); s->instruments[2] = tone (900, 0.9, 1500, 60); s->instruments[3] = tone (220, 0.8, 40000, 0, 0.7); return s; }
void put (Song& s, int line, int note, int ins, int track = 0) { s.blocks[0].at (line, track) = { (uint8_t) note, (uint8_t) ins, 0, 0 }; }
PaulaOptions clean() { PaulaOptions o; o.model = PaulaOptions::Model::Clean; o.crunch8ch = false; return o; }
}

int main()
{
    // ---------------------------------------------------------------- 1. NEW-108
    {
        PaulaOptions o = clean(); auto r = [&] (int b, double hr, double rate) { o.heardBlock = b; o.heardRate = hr; return o.renderBlock (rate); };
        if (r (0, 0, 48000) != 1024 || r (0, 48000, 96000) != 1024) wrong.add ("no sound card: not 1024"); if (r (256, 48000, 48000) != 256 || r (256, 48000, 96000) != 512 || r (256, 48000, 44100) != 235 || r (512, 96000, 48000) != 256 || r (480, 48000, 48000) != 480) wrong.add ("another rate: not as long in time"); if (r (1, 48000, 44100) != 16 || r (100000, 48000, 48000) != 8192) wrong.add ("the limits");
        check ("an export's buffer: the sound card's, as long in time at another rate; 1024 when none has run");
    }
    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("prv pw14", ""); dir.createDirectory();
    for (const double rate : { 48000.0, 44100.0 })
        for (const bool late : { false, true })
        {
            if (rate != 48000.0 && late) continue; lateFx = late; auto s = studioSong (true); for (int g = 0; g < 3; ++g) s->mixer.group[g].dest = g + 2; const int n = (int) (rate * 3);
            for (int block : { 64, 256, 480, 512, 1024, 2048 })
            {
                if ((late || rate != 48000.0) && block != 256) continue; PaulaOptions o = clean(); o.heardBlock = block; o.heardRate = rate; juce::String e; const auto f = dir.getChildFile ("a.wav"), g = dir.getChildFile ("old.wav");
                if (! renderSongToWav (*s, o, rate, f, e, effect, synth)) { wrong.add (e); break; }
                auto p = player (*s, o, rate); const int skip = p->latencySamples(); auto live = take (*p, n + skip, block); live.erase (live.begin(), live.begin() + 2 * skip); const auto x = wav (f, n); const double d = apart (x, live, 0, (size_t) n * 2);
                PaulaOptions was = o; was.heardBlock = 0; renderSongToWav (*s, was, rate, g, e, effect, synth); const double d0 = apart (wav (g, n), live, 0, (size_t) n * 2);
                std::printf ("     %.0f Hz, buffers of %4d%s: the export is at most %.7f from what is heard (as exports were before: %.4f), its loudest %.2f, delay compensation %d\n", rate, block, late ? ", a plug-in 3000 samples late" : "", d, d0, top (x), skip);
                if (d > 3.0e-7 || top (x) < 0.1) wrong.add ("buffers of " + juce::String (block) + ": " + juce::String (d, 7)); if (late && skip < 3000) wrong.add ("the late plug-in isn't compensated");
            }
        }
    lateFx = false; check ("the WAV is what is heard, to its last bit of 24: automation, 28 modulation banks, synths, plug-ins, nested groups, returns, compensation; six buffer sizes, two rates");
    {
        // stems and a bounce in the same buffers: the master's stem is the WAV; a bounce with everything on is the same at 256 as the range's own files
        auto s = studioSong (true); PaulaOptions o = clean(); o.heardBlock = 256; o.heardRate = 48000; juce::String e; const auto f = dir.getChildFile ("b.wav"); renderSongToWav (*s, o, 48000, f, e, effect, synth); const auto whole = wav (f, 48000 * 2);
        renderSongToWav (*s, o, 48000, f, e, effect, synth, true); const auto master = wav (stemFolderFor (f).getChildFile (stemFileName (Player::kStems - 1, s.get())), 48000 * 2); if (whole.empty() || apart (whole, master) > 3e-7) wrong.add ("the master's stem isn't the WAV: " + juce::String (apart (whole, master), 7));
        auto bounce = [&] (int heard) { auto q = o; q.heardBlock = heard; BounceRange r; r.block = 0; r.line0 = 0; r.line1 = 15; r.track0 = 0; r.track1 = 3; r.withFx = r.instrumentFx = true; BounceResult b; std::string why; if (! bounceRange (*s, q, 48000, r, b, synth, why, effect)) wrong.add (juce::String (why)); return b.left; };
        const auto a = bounce (256), b = bounce (256), c = bounce (0), d = bounce (1024); if (a != b || c != d || a == c) wrong.add ("a bounce doesn't take the buffer");
        const auto rf = dir.getChildFile ("range"); rf.createDirectory(); RangeExport x; x.tracks = 0xf; x.folder = rf; x.bits = 32; BounceRange r; r.block = 0; r.line0 = 0; r.line1 = 15; r.track0 = 0; r.track1 = 3; auto part = rangeSong (*s, r); if (! renderSongToWav (*part, o, 48000, dir.getChildFile ("r.wav"), e, effect, synth, true, nullptr, nullptr, &x)) wrong.add (e);
        const auto g1 = wav (rf.getChildFile (stemFileName (Player::kGroupStem0, part.get())), 40000); if (top (g1) < 0.01) wrong.add ("the range's group file");
        check ("stems, a range and a bounce are made in the same buffers");
    }
    // ---------------------------------------------------------------- 2. PB-008
    const double line = 48000 * 2.5 / 170 * 6;
    auto run = [] (Song& s, PaulaOptions o, double rate, double secs, int block, const std::function<void (Player&, int)>& at = {}) { auto p = player (s, o, rate); return take (*p, (int) (secs * rate), block, at); };
    {
        auto s = simple(); for (int l = 0; l < 64; l += 4) put (*s, l, 37, 1); for (int l = 2; l < 64; l += 8) { put (*s, l, 37, 4, 1); put (*s, l + 3, kNoteOff, 0, 1); } auto stop = [] (Player& p, int d) { if (d == 64 * 1500) p.stop(); };
        const auto off = run (*s, clean(), 48000, 2.5, 64, stop); s->antiClick = 1; const auto on = run (*s, clean(), 48000, 2.5, 64, stop); s->antiClick = false; auto p = player (*s, clean(), 48000); p->setAntiClickProposal (true); const auto tool = take (*p, 120000, 64, stop);
        if (off == on || on != tool) wrong.add ("the song's setting isn't the reviewed proposal"); double b0 = 0, b1 = 0; for (int k = 1; k < 6; ++k) { const auto at = (size_t) std::lround (line * 4 * k) * 2; b0 = std::max (b0, bend (off, at - 200, at + 400)); b1 = std::max (b1, bend (on, at - 200, at + 400)); }
        const size_t end = 2 * 64 * 1500;
        double own = 0; for (int k = 1; k < 6; ++k) { const auto at = (size_t) std::lround (line * 4 * k) * 2; own = std::max (own, bend (off, at - 2400, at - 8)); }   // (the sound's own texture just before: what is left when the click is gone)
        std::printf ("     a sub cut by its next note: its sharpest bend %.1f dB, with ANTI-CLICK %.1f (the sound itself just before %.1f); STOP %.1f, with it %.1f\n", db (b0), db (b1), db (own), db (bend (off, end - 200, end + 200)), db (bend (on, end - 200, end + 200)));
        if (db (b1) > db (own) + 1 || db (b0) < db (own) + 8 || db (bend (on, end - 200, end + 200)) > db (bend (off, end - 200, end + 200)) - 15) wrong.add ("the click is still there"); if (top (on, end + 2 * 300, end + 2 * 3000) > 1e-6) wrong.add ("STOP doesn't end in 5 ms");
        { s->antiClick = 2; const auto two = run (*s, clean(), 48000, 2.5, 64, stop); auto q = player (*s, clean(), 48000); auto z = std::make_unique<Song> (*s); z->antiClick = 0; auto y = player (*z, clean(), 48000); y->setAntiClickProposal (true, 2.0); if (two == on || two != take (*y, 120000, 64, stop)) wrong.add ("2 ms isn't the proposal at 2 ms"); s->antiClick = 0; }
        for (int b : { 32, 256, 480, 1024 }) { s->antiClick = 1; const auto x = run (*s, clean(), 48000, 1.0, b); if (apart (x, on, 0, 2 * 48000 - 2048) > 1e-6) wrong.add ("buffers of " + juce::String (b)); } check ("ANTI-CLICK is the song's: off, every bit as before; on, the reviewed proposal, at any buffer size");
    }
    {
        // the new note is untouched; the old one goes in 1 ms - at every rate it is offered at; above 96 kHz it is left out and the song keeps its setting
        for (double rate : { 22050.0, 32000.0, 44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0 })
        {
            auto s = simple(); put (*s, 0, 37, 1); put (*s, 4, 37, 2); const auto off = run (*s, clean(), rate, 0.6, 64); s->antiClick = 1; const auto on = run (*s, clean(), rate, 0.6, 64); const auto at = (size_t) std::lround (line / 48000 * rate * 4) * 2;
            size_t from = 0, to = 0; for (size_t i = 0; i < on.size(); ++i) if (std::abs (on[i] - off[i]) > 1e-4f) { if (from == 0) from = i; to = i; } const double ms = (double) (to > at ? to - at : 0) / 2 / rate * 1000;
            if (rate > 96000.5) { if (on != off || s->antiClick != 1) wrong.add (juce::String (rate, 0) + ": it isn't left out, or the song's setting changed"); continue; }
            if (from + 8 < at || to == 0 || ms > 1.0 + 20000.0 / rate) wrong.add (juce::String (rate, 0) + " Hz: it changes the sound from " + juce::String (((double) from - (double) at) / 2) + " samples to " + juce::String (ms, 2) + " ms after the note"); if (db (bend (on, at - 40, at + 400)) > db (bend (off, at - 40, at + 400)) + 0.5) wrong.add (juce::String (rate, 0) + " Hz: sharper than before");
        }
        check ("22.05 to 96 kHz: only the old sound's 1 ms after the new note; 176.4 and 192 kHz: left out, the song's setting kept");
    }
    {
        auto s = simple(); for (int l = 0; l < 64; l += 4) put (*s, l, 37, l % 8 ? 3 : 2, l % 8 ? 1 : 0); for (int l = 2; l < 64; l += 4) put (*s, l, 37, 3, 2); const auto off = run (*s, clean(), 48000, 3, 64); s->antiClick = 1; if (off != run (*s, clean(), 48000, 3, 64)) wrong.add ("drums nothing cuts aren't the same bits");
        for (int l = 0; l < 64; ++l) { put (*s, l, 37 + l % 5, 1 + l % 4, 3); if (l % 5 == 3) put (*s, l, kNoteOff, 0, 3); } int machines = 0;
        for (auto m : { PaulaOptions::Model::A500, PaulaOptions::Model::A1200, PaulaOptions::Model::A4000, PaulaOptions::Model::S950, PaulaOptions::Model::S1000 }) { PaulaOptions o; o.model = m; s->antiClick = false; const auto a = run (*s, o, 48000, 2, 64); s->antiClick = 1; ++machines; if (a != run (*s, o, 48000, 2, 64)) wrong.add ("machine " + juce::String ((int) m) + " isn't the same bits"); }
        check ("transients nothing cuts, and the five Amiga and Akai machines: the same bits with it on");
    }
    {
        // the worst case for its places: a note on all 16 tracks at every line of SPD 1, 255 BPM, and keys tried as fast; and loud: full-scale drums cutting a full-scale sub
        auto s = simple(); s->numTracks = 16; s->tempo = 255; s->speed = 1; s->antiClick = 1; for (int l = 0; l < 64; ++l) for (int t = 0; t < 16; ++t) put (*s, l, 37 + (l + t) % 7, t % 2 ? 1 : 4, t); auto p = player (*s, clean(), 48000); int k = 0;
        const auto x = take (*p, 48000 * 4, 64, [&] (Player& q, int) { if (k > 2) q.jamNoteOff (30 + (k - 2) % 24); q.jamNoteOn (30 + k % 24, 3); ++k; }); const auto st = p->tailStats(); std::printf ("     flood: at most %d fades and %d quick ones at once, %d taken over (1 ms), %d cut dead\n", st.tailPeak, st.quickPeak, st.stolen, st.cut);
        if (st.cut != 0) wrong.add ("a fade was cut dead"); for (float v : x) if (! std::isfinite (v) || std::abs (v) > 1.0f) { wrong.add ("not a number, or over full scale"); break; }
        { auto u = simple(); u->antiClick = true; auto pu = player (*u, clean(), 48000, false); int m = 0; take (*pu, 48000, 8, [&] (Player& z, int) { z.jamNoteOn (30 + m++ % 24, 3); }); const auto su = pu->tailStats(); std::printf ("     a key every 8 samples: at most %d fades and %d quick ones at once, %d taken over (1 ms), %d cut dead\n", su.tailPeak, su.quickPeak, su.stolen, su.cut); if (su.cut != 0 || su.tailPeak < 2) wrong.add ("keys: a fade was cut dead, or none ran"); }
        auto q = simple(); for (int l = 0; l < 64; l += 8) { put (*q, l, 37, 1); put (*q, l + 3, 37, 2); put (*q, l + 4, 40, 1); put (*q, l + 7, 37, 2); put (*q, l + 3, 37, 1, 1); put (*q, l + 7, 37, 1, 1); } double g[2] { 1, 1 }, t2[2] {};
        for (int on = 0; on < 2; ++on) { q->antiClick = (uint8_t) on; auto pl = player (*q, clean(), 48000); t2[on] = top (take (*pl, 48000 * 4, 64, [&] (Player& z, int) { g[on] = std::min (g[on], (double) z.limiterGain()); })); }
        std::printf ("     loud: peak %.2f dB before, %.2f with it; the safety limiter's most %.2f dB before, %.2f with it\n", db (t2[0]), db (t2[1]), db (g[0]), db (g[1])); if (t2[1] > 1.0) wrong.add ("over full scale"); if (db (g[0]) - db (g[1]) > 3.0) wrong.add ("the limiter works more than 3 dB harder");
        check ("no fade is ever cut dead at 16 notes a tick and keys besides; never over full scale");
    }
    // ---------------------------------------------------------------- 2b. NEW-117: the repeats inside a line (E9x, the R roll)
    {
        const uint8_t R = (uint8_t) cmdLetter ('R'); const double tick = 48000 * 2.5 / 170;
        struct Case { const char* name; int instr, note; uint8_t cmd, param, cmd2, param2; int every; int lines; };
        const Case cases[] = { { "E93", 1, 37, 0xE, 0x93, 0, 0, 3, 2 }, { "E91", 2, 37, 0xE, 0x91, 0, 0, 1, 2 }, { "R, every 2 ticks", 1, 37, R, 0x20, 0, 0, 2, 2 }, { "R, getting quieter", 1, 37, R, 0x23, 0, 0, 2, 2 }, { "E92 and R on one line", 1, 37, 0xE, 0x92, R, 0x20, 2, 2 } };
        for (const auto& c : cases) for (int ms : { 1, 2 })
        {
            auto s = simple(); for (int l = 0; l < 32; l += c.lines) s->blocks[0].at (l, 0) = { (uint8_t) c.note, (uint8_t) c.instr, c.cmd, c.param, c.cmd2, c.param2 };
            const auto off = run (*s, clean(), 48000, 2, 64); s->antiClick = (uint8_t) ms; const auto on = run (*s, clean(), 48000, 2, 64);
            // the repeats come first in the line, and nothing else does: off is the new sound alone, so on - off is what is left of the old one. It starts at a tick, lasts the setting's length and the output filter's ring, and is nowhere else
            double in = 0, out = 0, sharp = 0, was = 0; for (size_t i = 0; i < std::min (on.size(), off.size()) / 2; ++i)
            {
                const double t = std::fmod ((double) i + 1.0, tick), d = std::abs ((double) on[2 * i] - off[2 * i]); (t < 48.0 * ms + 60 ? in : out) = std::max (t < 48.0 * ms + 60 ? in : out, d);
            }
            for (int l = 0; l < 6; l += c.lines) for (int k = c.every; k < 6; k += c.every) { const auto at = (size_t) std::lround (tick * (l * 6 + k)) * 2; sharp = std::max (sharp, bend (on, at - 100, at + 300)); was = std::max (was, bend (off, at - 100, at + 300)); }
            std::printf ("     %-24s %d ms: sharpest bend %.1f dB, was %.1f; what it adds %.3f at the repeats, %.6f anywhere else\n", c.name, ms, db (sharp), db (was), in, out);
            if (in < 0.05 || out > 1e-6) wrong.add (juce::String (c.name) + ": not the old sound alone, or not at its place"); if (c.instr == 1 && db (sharp) > db (was) - 8) wrong.add (juce::String (c.name) + ": it still clicks");
            for (auto m : { PaulaOptions::Model::A500, PaulaOptions::Model::A1200, PaulaOptions::Model::S950, PaulaOptions::Model::S1000 }) { PaulaOptions o; o.model = m; s->antiClick = 0; const auto x = run (*s, o, 48000, 0.6, 64); s->antiClick = (uint8_t) ms; if (x != run (*s, o, 48000, 0.6, 64)) wrong.add ("a heritage machine changed"); }
        }
        // both repeats at one tick leave one old sound, not two: the old sound under the pair is the R roll's alone
        { Buf added[2]; for (int two = 0; two < 2; ++two) { auto a = simple(); for (int l = 0; l < 32; l += 2) a->blocks[0].at (l, 0) = { 37, 1, (uint8_t) (two ? 0xE : 0), (uint8_t) (two ? 0x92 : 0), R, 0x20 }; const auto x = run (*a, clean(), 48000, 2, 64); a->antiClick = 1; added[two] = run (*a, clean(), 48000, 2, 64); for (size_t i = 0; i < x.size(); ++i) added[two][i] -= x[i]; }
          if (const double d = apart (added[0], added[1]); d > 1e-6 || top (added[0]) < 0.1) wrong.add ("two old sounds at one tick: " + juce::String (d, 6)); }
        // a fade under way: it ends when it did, and nothing comes back
        { auto s = simple(); s->blocks[0].at (0, 0) = { 37, 1, 0, 0 }; s->blocks[0].at (2, 0) = { 0, 0, 0xE, 0x33, 0xE, 0x92 }; const auto off = run (*s, clean(), 48000, 1, 64); s->antiClick = 1; const auto on = run (*s, clean(), 48000, 1, 64); const auto end = (size_t) std::lround (tick * 15 + 100) * 2;
          if (top (off, end) > 1e-6 || top (on, end) > 1e-6) wrong.add ("a fade doesn't end where it did"); }
        // 16 tracks, every tick: nothing cut dead, nothing allocated
        { auto s = simple(); s->numTracks = 16; s->antiClick = 2; for (int l = 0; l < 64; ++l) for (int t = 0; t < 16; ++t) s->blocks[0].at (l, t) = { (uint8_t) (37 + t % 5), (uint8_t) (1 + t % 4), 0xE, 0x91 }; s->tempo = 255; auto p = player (*s, clean(), 48000); Buf l (256), r = l; allocs = 0; counting = true; for (int i = 0; i < 600; ++i) p->render (l.data(), r.data(), 256); counting = false;
          const auto st = p->tailStats(); if (allocs != 0 || st.cut != 0) wrong.add ("allocations " + juce::String ((int) allocs.load()) + ", fades cut dead " + juce::String ((int) st.cut)); }
        check ("NEW-117: with ANTI-CLICK on, what E9x and R cut fades under the repeat; the repeat, its place and level as they were; once at a tick; not on the heritage machines");
    }
    {
        // nothing allocated on the audio thread, its switching on and off included
        auto s = simple(); for (int l = 0; l < 64; ++l) for (int t = 0; t < 8; ++t) put (*s, l, 37 + (l * t) % 9, 1 + (l + t) % 4, t); auto p = player (*s, clean(), 48000); Buf l (256), r = l; allocs = 0; counting = true; for (int d = 0; d < 1500; ++d) { s->antiClick = d % 200 > 60 ? 1 + d / 200 % 2 : 0; if (d == 900) p->stop(); if (d == 1000) p->playSong(); p->render (l.data(), r.data(), 256); } counting = false; if (allocs != 0) wrong.add (juce::String ((int) allocs.load()) + " allocations"); check ("nothing allocated while it plays, starts, stops and is switched");
        auto a = std::make_unique<Song>(); a->numTracks = 8; a->tempo = 170; makeDrumLab (a->instruments[20]); auto& kit = *a->instruments[20].kit.get(); kit.setLane (0, tone (54.9, 0.9, 40000, 0), "SUB"); for (int st = 0; st < 32; st += 4) kit.pattern[0].at (0, st).vel = 100; kit.compileAll(); put (*a, 0, 37, 21); const auto off = run (*a, clean(), 48000, 2, 64); a->antiClick = true; const auto on = run (*a, clean(), 48000, 2, 64); double b0 = 0, b1 = 0; for (int q = 1; q < 5; ++q) { const auto at = (size_t) std::lround (line * 4 * q) * 2; b0 = std::max (b0, bend (off, at - 600, at + 1400)); b1 = std::max (b1, bend (on, at - 600, at + 1400)); }
        std::printf ("     a Drum Lab's sub cut by itself: %.1f dB, with it %.1f\n", db (b0), db (b1)); if (off == on || b1 >= b0) wrong.add ("the Drum Lab doesn't follow the song"); check ("a Drum Lab follows its song");
    }
    // ---------------------------------------------------------------- 3. NEW-065
    {
        struct Case { const char* name; bool heard; std::function<void (Song&)> set; };
        auto lane = [] (Song& s, int target, int param, float a, float b, bool jump) { AutoLane l; l.target = target; l.param = param; l.points = { { 0.0f, a, 0.0f }, { 16.0f, jump ? a : (a + b) / 2, 0.0f }, { 16.01f, b, 0.0f }, { 64.0f, b, 0.0f } }; s.blocks[0].lanes.push_back (l); };
        const Case cases[] = {
            { "both heard", true, [] (Song& s) { s.mixer.ch[3].volumeDb = -1; } }, { "its group MUTEd", false, [] (Song& s) { s.mixer.trackDest[0] = 1; s.mixer.group[0].mute = true; } },
            { "its fader shut", false, [] (Song& s) { s.mixer.ch[0].volumeDb = -60; } }, { "its group's fader shut", false, [] (Song& s) { s.mixer.trackDest[0] = 1; s.mixer.group[0].volumeDb = -60; } },
            { "a group two further out MUTEd", false, [] (Song& s) { s.mixer.trackDest[0] = 1; s.mixer.group[0].dest = 2; s.mixer.group[1].dest = 3; s.mixer.group[2].mute = true; } },
            { "... with a send open on the way", true, [] (Song& s) { s.mixer.trackDest[0] = 1; s.mixer.group[0].dest = 2; s.mixer.group[1].dest = 3; s.mixer.group[2].mute = true; s.mixer.group[1].send[0] = 0.4f; } },
            { "its fader shut, a pre-fader send open", true, [] (Song& s) { s.mixer.ch[0].volumeDb = -60; s.mixer.ch[0].send[0] = 0.5f; s.mixer.ch[0].sendPre[0] = true; } }, { "its fader shut, a send after it open", false, [] (Song& s) { s.mixer.ch[0].volumeDb = -60; s.mixer.ch[0].send[0] = 0.5f; } },
            { "its group's fader shut, the group's pre-fader send open", true, [] (Song& s) { s.mixer.trackDest[0] = 1; s.mixer.group[0].volumeDb = -60; s.mixer.group[0].send[1] = 0.5f; s.mixer.group[0].sendPre[1] = true; } },
            { "its group MUTEd, the group's pre-fader send open", false, [] (Song& s) { s.mixer.trackDest[0] = 1; s.mixer.group[0].mute = true; s.mixer.group[0].send[1] = 0.5f; s.mixer.group[0].sendPre[1] = true; } },
            { "its fader set shut, automation opens it", true, [&] (Song& s) { s.mixer.ch[0].volumeDb = -60; lane (s, kModStripBase, 0, 0.8f, 0.8f, true); } }, { "its fader set open, automation shuts it", false, [&] (Song& s) { lane (s, kModStripBase, 0, 0.0f, 0.0f, true); } },
            { "its fader shut, automation opens its pre-fader send", true, [&] (Song& s) { s.mixer.ch[0].volumeDb = -60; s.mixer.ch[0].sendPre[0] = true; lane (s, kModStripBase, 1, 0.6f, 0.6f, true); } }, { "its group set shut, automation opens the group", true, [&] (Song& s) { s.mixer.trackDest[0] = 1; s.mixer.group[0].volumeDb = -60; lane (s, kModGroupStripBase, 0, 0.8f, 0.8f, true); } },
            { "its fader open, an LFO moving it", true, [] (Song& s) { auto& m = s.mixer.mods.mod[0]; m.source = ModSource::Lfo; initModulator (m, ModSource::Lfo); m.route[0].target = kModStripBase; m.route[0].param = 0; m.route[0].amount = 1.0f; } },
            { "its instrument's own insert, the track heard", true, [] (Song& s) { initFxSlot (s.mixer.inst[3][0], FxType::Filter); s.mixer.ch[3].volumeDb = -1; } }, { "its instrument's own insert, its group MUTEd", false, [] (Song& s) { initFxSlot (s.mixer.inst[3][0], FxType::Filter); s.mixer.trackDest[0] = 1; s.mixer.group[0].mute = true; } },
        };
        PaulaOptions o; o.model = PaulaOptions::Model::A500; const size_t from = 2 * 4800;
        for (const auto& c : cases)
        {
            auto make = [&] (bool partner, bool on) { auto s = simple(); for (int l = 0; l < 64; l += 4) put (*s, l, 37 + l % 5, 4, 0); if (partner) for (int l = 0; l < 64; l += 8) put (*s, l, 37, 2, 4); c.set (*s); s->gritShut = on; return s; };
            auto a = make (false, false), b = make (false, true), pa = make (true, false), pb = make (true, true); const auto x = run (*a, o, 48000, 2, 256), y = run (*b, o, 48000, 2, 256), px = run (*pa, o, 48000, 2, 256), py = run (*pb, o, 48000, 2, 256);
            std::printf ("     %-58s alone %7.1f dB, corrected %7.1f; beside its partner the two differ by at most %7.1f\n", c.name, db (top (x, from)), db (top (y, from)), db (apart (px, py, from)));
            if (c.heard) { if (apart (x, y, from) != 0 || apart (px, py, from) != 0 || top (x, from) < 0.001) wrong.add (juce::String (c.name) + ": what is heard isn't the same bits"); } else if (top (y, from) > 1e-6 || top (x, from) < 1e-4 || top (py, from) < 0.05) wrong.add (juce::String (c.name) + ": still heard through its partner");
        }
        check ("8CH GRIT: a track heard anywhere, the same bits; one that is shut all the way, nothing of it in its partner. Nested groups, sends before and after faders, inserts, automation, modulation");
        // opened and shut while it plays: as before wherever it is open, nothing where it is shut (once the machine's output filter has let go of the moment before)
        for (bool opens : { true, false })
        {
            auto make = [&] (bool on) { auto s = simple(); for (int l = 0; l < 64; l += 2) put (*s, l, 37 + l % 5, 4, 0); s->mixer.ch[0].volumeDb = opens ? -60.0f : 0.0f; lane (*s, kModStripBase, 0, opens ? 0.0f : 0.8f, opens ? 0.8f : 0.0f, true); s->gritShut = on; return s; }; auto a = make (false), b = make (true); const auto x = run (*a, o, 48000, 2.5, 256), y = run (*b, o, 48000, 2.5, 256);
            const auto turn = (size_t) (line * 16) * 2, slack = (size_t) (2 * line * 6); const double openPart = opens ? apart (x, y, turn + slack) : apart (x, y, 0, turn - slack), shutPart = opens ? top (y, from, turn - slack) : top (y, turn + slack), openTop = opens ? top (x, turn + slack) : top (x, from, turn - slack);
            if (openPart > 1e-6 || shutPart > 1e-6 || openTop < 0.05) wrong.add (juce::String (opens ? "opening" : "shutting") + ": open part differs by " + juce::String (openPart, 7) + ", shut part " + juce::String (shutPart, 7));
        }
        { auto s = simple(); for (int l = 0; l < 64; l += 4) put (*s, l, 37, 4, 0); s->mixer.ch[3].volumeDb = -1; auto p = player (*s, o, 48000); p->mute[0] = true; const auto x = take (*p, 48000, 256); s->gritShut = true; auto q = player (*s, o, 48000); q->mute[0] = true; if (x != take (*q, 48000, 256)) wrong.add ("a MUTEd track isn't as it was"); }
        check ("automation opening and shutting it while it plays; a track's own MUTE as always");
    }
    // ---------------------------------------------------------------- 3b. one instrument's own ANTI-CLICK: it goes by the sound that is cut
    {
        // a bass (1), a drum (2) and a second bass (4), each cut by every other, by itself, by OFF, by its repeats and by STOP
        auto make = [&] { auto s = simple(); const int seq[] = { 1, 2, 1, 4, 2, 2, 4, 1 }; for (int l = 0; l < 32; l += 2) put (*s, l, 37 + l % 5, seq[(l / 2) % 8]); put (*s, 13, kNoteOff, 0); put (*s, 21, kNoteOff, 0); s->blocks[0].at (8, 0).cmd = 0xE; s->blocks[0].at (8, 0).param = 0x92; s->blocks[0].at (12, 0).cmd = 0xE; s->blocks[0].at (12, 0).param = 0x92; return s; };
        auto play = [&] (Song& s, int b = 64) { return run (s, clean(), 48000, 2, b); };
        for (int songMs = 0; songMs < 3; ++songMs) for (int own = 1; own < 4; ++own)
        {
            // every instrument with the same choice is the song with that choice, to the bit, whatever the song itself says
            auto a = make(), b = make(); a->antiClick = (uint8_t) songMs; for (auto& in : a->instruments) in.antiClick = (uint8_t) own; b->antiClick = (uint8_t) (own - 1);
            if (play (*a) != play (*b)) wrong.add ("song " + juce::String (songMs) + ", all with choice " + juce::String (own) + ": not as a song set so");
        }
        // one alone: the song without it, plus only what that instrument's cuts add; the two parts make the whole
        auto with = [&] (int songMs, std::vector<std::pair<int, int>> own) { auto s = make(); s->antiClick = (uint8_t) songMs; for (const auto& [i, v] : own) s->instruments[(size_t) i].antiClick = (uint8_t) v; return play (*s); };
        const auto off = with (0, {}), all = with (2, {}), bass = with (0, { { 0, 3 }, { 3, 3 } }), drum = with (0, { { 1, 3 } }), noDrum = with (2, { { 1, 1 } });
        if (off == bass || off == drum || all == bass || all == noDrum) wrong.add ("a choice does nothing"); if (bass != noDrum) wrong.add ("a bass at 2 ms in a song that is off isn't a song at 2 ms with the drum off");
        double d = 0; for (size_t i = 0; i < off.size(); ++i) d = std::max (d, std::abs ((double) all[i] - off[i] - (bass[i] - off[i]) - (drum[i] - off[i]))); if (d > 1e-6) wrong.add ("the parts aren't the whole: " + juce::String (d, 7));
        // the drum's own cuts are to the bit what they are in a song without it: where only the drum is cut, nothing differs
        { const double tick = 48000 * 2.5 / 170; const auto at = (size_t) std::lround (tick * 6 * 10) * 2;   // (line 10: the drum, cut by itself)
          if (apart (off, bass, at - 200, at + 800) > 0) wrong.add ("the drum's cut changed"); if (apart (off, drum, at - 200, at + 800) < 1e-3) wrong.add ("the check can't see a drum's cut change"); }
        // other buffers, heritage machines, a written fade, STOP, nothing allocated
        { auto s = make(); s->instruments[0].antiClick = 3; const auto x = play (*s); for (int b : { 32, 480, 1024 }) if (apart (play (*s, b), x, 0, 2 * 48000 - 2048) > 1e-6) wrong.add ("buffers of " + juce::String (b));
          for (auto m : { PaulaOptions::Model::A500, PaulaOptions::Model::A1200, PaulaOptions::Model::S950, PaulaOptions::Model::S1000 }) { PaulaOptions o; o.model = m; auto t = make(); if (run (*t, o, 48000, 1, 64) != run (*s, o, 48000, 1, 64)) wrong.add ("a heritage machine changed"); } }
        { auto fades = [&] (int own, int songMs, bool other) { auto s = simple(); s->antiClick = (uint8_t) songMs; s->instruments[1].antiClick = (uint8_t) own; if (other) s->instruments[2].antiClick = 3; put (*s, 0, 37, 2); s->blocks[0].at (1, 0) = { 37, 2, 0xE, 0xF6 }; auto p = player (*s, clean(), 48000); return take (*p, 24000, 64, [] (Player& q, int at) { if (at == 5760) q.stop(); }); };
          if (fades (0, 0, false) != fades (1, 2, true) || fades (0, 0, false) != fades (0, 0, true)) wrong.add ("an OFF instrument's written fade or STOP isn't as in a song without ANTI-CLICK"); if (fades (0, 0, false) == fades (3, 0, false)) wrong.add ("STOP: the check sees nothing"); }
        { auto s = make(); s->instruments[0].antiClick = 2; auto p = player (*s, clean(), 48000); Buf l (256), r = l; allocs = 0; counting = true; for (int k = 0; k < 800; ++k) { s->instruments[1].antiClick = (uint8_t) (k / 50 % 4); if (k == 500) p->stop(); if (k == 560) p->playSong(); p->render (l.data(), r.data(), 256); } counting = false; if (allocs != 0) wrong.add (juce::String ((int) allocs.load()) + " allocations"); }
        check ("one instrument's own ANTI-CLICK: all set the same is the song set so, to the bit; one alone changes only its own cuts; an OFF one stops dead in every way; heritage machines untouched; nothing allocated");
        auto lab = [&] (int songMs, int own) { auto a = std::make_unique<Song>(); a->numTracks = 8; a->tempo = 170; a->antiClick = (uint8_t) songMs; makeDrumLab (a->instruments[20]); a->instruments[20].antiClick = (uint8_t) own; auto& kit = *a->instruments[20].kit.get(); auto sub = tone (54.9, 0.9, 40000, 0); sub.antiClick = 3; kit.setLane (0, sub, "SUB"); for (int st = 0; st < 32; st += 4) kit.pattern[0].at (0, st).vel = 100; kit.compileAll(); put (*a, 0, 37, 21); return run (*a, clean(), 48000, 2, 64); };
        if (lab (0, 0) != lab (2, 1) || lab (2, 0) != lab (0, 3) || lab (0, 0) == lab (2, 0)) wrong.add ("the Drum Lab"); check ("a Drum Lab's own ANTI-CLICK goes before its song's; a lane keeps none");
    }
    // ---------------------------------------------------------------- 4. the file
    {
        auto s = simple(); put (*s, 0, 37, 1); const auto plain = writeSong (*s); if (songLevel (*s) > 43) wrong.add ("a song with neither asks for a newer build");
        s->mixer.group[0].mute = true;   // (a track can be shut: it matters)
        const auto plainShut = writeSong (*s); for (int w = 1; w < 6; ++w) { s->antiClick = (uint8_t) (w / 2); s->gritShut = (w & 1) != 0; const auto f = writeSong (*s); auto t = std::make_unique<Song>(); juce::String e; if (! readSong (f.getData(), f.getSize(), *t, e) || t->antiClick != s->antiClick || t->gritShut != s->gritShut || songLevel (*t) != kSongLevelPw14 || songFileVersion (f.getData(), f.getSize()) != 43 || writeSong (*t) != f) wrong.add ("written and read, choice " + juce::String (w) + ": " + e); }
        s->antiClick = 0; s->gritShut = false; if (writeSong (*s) != plainShut) wrong.add ("switched off again, the file isn't as it was"); auto t = std::make_unique<Song>(); juce::String e; t->antiClick = true; if (! readSong (plain.getData(), plain.getSize(), *t, e) || t->antiClick || t->gritShut) wrong.add ("a song saved before opens with one on");
        // a new song: corrected GRIT kept in its file, which PW.13 still opens until a track can be shut; ANTI-CLICK off until approved; a song from before never changed by opening it
        { auto n = std::make_unique<Song>(); n->newSongChoices(); put (*n, 0, 37, 1); if (! n->gritShut || n->antiClick != kAntiClickInNewSongs || songLevel (*n) > 43) wrong.add ("a new song's choices, or the build it asks for"); const auto f = writeSong (*n); auto u = std::make_unique<Song>(); if (! readSong (f.getData(), f.getSize(), *u, e) || ! u->gritShut || writeSong (*u) != f) wrong.add ("a new song's GRIT isn't kept: " + e);
          auto needs = [&] (const char* what, const std::function<void (Song&)>& set) { auto v = std::make_unique<Song> (*n); set (*v); if (songLevel (*v) != kSongLevelPw14) wrong.add (juce::String (what) + " can shut a track, and the file doesn't say what it needs"); };
          needs ("a fader", [] (Song& v) { v.mixer.ch[2].volumeDb = -60; }); needs ("a group", [] (Song& v) { v.mixer.group[1].volumeDb = -60; }); needs ("a lane", [] (Song& v) { AutoLane l; l.target = kModGroupStripBase; l.param = 0; l.points = { { 0, 0, 0 } }; v.blocks[0].lanes.push_back (l); }); needs ("a track's AUTO", [] (Song& v) { v.mixer.trackAuto[1][0].target = kModStripBase + 1; v.mixer.trackAuto[1][0].param = 0; });
          // (ChatGPT's finding) every place a modulator lives, at a track's fader and a group's; then what must not ask for it: the same routes at a pan or a send
          auto aim = [] (Modulator& m, int target, int param) { m.route[1].target = target; m.route[1].param = param; m.route[1].amount = -1.0f; };
          struct Home { const char* name; std::function<Modulator& (Song&)> at; }; const Home homes[] = {
              { "the old modulators", [] (Song& v) -> Modulator& { auto& m = v.mixer.mods.mod[2]; initModulator (m, ModSource::Lfo); return m; } },
              { "the mixer's bank", [] (Song& v) -> Modulator& { v.mixer.bank.p = std::make_unique<ModBank> (makeModBank()); return v.mixer.bank.p->src[1]; } },
              { "a track's bank", [] (Song& v) -> Modulator& { v.mixer.chanBank[3].p = std::make_unique<ModBank> (makeModBank()); return v.mixer.chanBank[3].p->src[kBankEnv0]; } },
              { "a group's bank", [] (Song& v) -> Modulator& { v.mixer.chanBank[kChanBankGroup + 1].p = std::make_unique<ModBank> (makeModBank()); return v.mixer.chanBank[kChanBankGroup + 1].p->src[kBankDraw0]; } },
              { "an instrument's bank", [] (Song& v) -> Modulator& { v.instruments[2].bank.p = std::make_unique<ModBank> (makeModBank()); return v.instruments[2].bank.p->src[0]; } } };
          for (const auto& h : homes) for (int target : { kModStripBase + 3, kModGroupStripBase + 1 })
          {
              needs (h.name, [&] (Song& v) { aim (h.at (v), target, 0); }); auto v = std::make_unique<Song> (*n); aim (h.at (*v), target, 0); const auto file = writeSong (*v); auto back = std::make_unique<Song>(); if (! readSong (file.getData(), file.getSize(), *back, e) || ! back->gritShut || songLevel (*back) != kSongLevelPw14) wrong.add (juce::String (h.name) + ": read back, it doesn't ask for this version " + e);
              v->gritShut = false; if (songLevel (*v) >= kSongLevelPw14) wrong.add (juce::String (h.name) + ": a song without the correction asks for this version"); auto w = std::make_unique<Song> (*n); aim (h.at (*w), target, 1); if (songLevel (*w) >= kSongLevelPw14) wrong.add (juce::String (h.name) + ": a send's route asks for it");
          } }
        check ("the song file: PLAY only when one is on (PW.14's level, 48); every other song's file as it was, and opens with both off");
    }
    {
        auto s = simple(); put (*s, 0, 37, 1); s->noteRelease = true; s->antiClick = 1; const auto plain = writeSong (*s); auto has = [] (const juce::MemoryBlock& f) { juce::MemoryInputStream in (f, false); juce::GZIPDecompressorInputStream gz (in); juce::MemoryBlock raw; gz.readIntoMemoryBlock (raw); const std::string_view v (static_cast<const char*> (raw.getData()), raw.getSize()); return v.find ("IACK") != std::string_view::npos; };
        if (has (plain) || songLevel (*s) >= kSongLevelPw19) wrong.add ("a song without one asks for a newer build"); s->instruments[0].antiClick = 3; s->instruments[1].antiClick = 1; s->instruments[62].antiClick = 2; const auto f = writeSong (*s); auto t = std::make_unique<Song>(); juce::String e;
        if (! has (f) || songLevel (*s) != kSongLevelPw19 || songFileVersion (f.getData(), f.getSize()) != 43 || ! readSong (f.getData(), f.getSize(), *t, e) || t->instruments[0].antiClick != 3 || t->instruments[1].antiClick != 1 || t->instruments[2].antiClick != 0 || t->instruments[62].antiClick != 2 || t->antiClick != 1 || writeSong (*t) != f) wrong.add ("written and read: " + e);
        InstrumentFile i; const auto one = writeInstrument (*s, 1); if (! readInstrument (one.getData(), one.getSize(), i, e) || i.instrument.antiClick != 1) wrong.add ("a saved instrument doesn't keep it: " + e);
        for (auto& in : s->instruments) in.antiClick = 0; if (writeSong (*s) != plain) wrong.add ("back to the song's, the file isn't as it was"); if (! readSong (plain.getData(), plain.getSize(), *t, e) || t->usesInstrumentAntiClick()) wrong.add ("a song without one opens with one");
        check ("the song file: IACK only when an instrument has its own (level 50); read back; saved instruments keep it; every other song's file as it was");
    }
    dir.deleteRecursively(); std::printf ("%d of %d passed\n", count - bad, count); return bad ? 1 : 0;
}
