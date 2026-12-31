// Paula's Revenge - (PW.18, the owner's brief of 31 Dec 2026, 19:26) the edges of a sample itself: a short fade at its START, and the length of the one where it runs out (its END). Measurements and listening files, not a test;
// nothing in the app is changed. The sounds, the player and the WAV writer are the length study's.
//   prv_anticlick_edges DIR      writes DIR/*.f32 with DIR/edges.txt for tools/dsplab/anticlick_edges.py, and DIR/wav for ears
#define main lengths_main
#include "AntiClickLengthStudy.cpp"
#undef main
namespace
{
struct Set { double tail = 0; bool repeats = true; double start = 0; int shape = 1; bool startEdge = false; double end = 0; bool straight = false, always = false, regions = false; };
Run play2 (Song& s, double rate, int samples, const Set& q, int block = 256, int* armed = nullptr)
{
    auto p = std::make_unique<Player>(); p->options.model = PaulaOptions::Model::Clean; p->options.crunch8ch = false; p->setSampleRate (rate); p->synths().factory = [] (int, const Instrument& in, double sr) { return createBuiltinSynth (in, sr); };
    p->setSong (&s); p->synths().syncNow (s, rate); p->mixer().syncEffectsNow (s.mixer); if (q.tail > 0) p->setAntiClickProposal (true, q.tail);
    p->setStopReleaseStudy (0, false); p->setTailStudyRepeats (q.repeats); p->setStartStudy (q.start, q.shape, q.startEdge); p->setEndGuardStudy (q.end, false); p->setEndGuardShapeStudy (q.straight, q.always); p->setEndGuardStudyOptions (q.regions, 0);
    p->playSong (0); Run r; r.l.resize ((size_t) samples); r.r = r.l; double all = 0;
    for (int d = 0; d < samples;) { const int n = std::min (block, samples - d); const auto t = std::chrono::steady_clock::now(); p->render (r.l.data() + d, r.r.data() + d, n); all += std::chrono::duration<double, std::micro> (std::chrono::steady_clock::now() - t).count(); d += n; }
    if (armed) *armed = p->endGuardsArmed; r.ns = all / samples * 1000; return r;
}
Instrument cutTo (Instrument in, int n) { if ((int) in.data.size() > n) { in.data.resize ((size_t) n); if (in.isStereo()) in.dataR.resize ((size_t) n); } return in; }
}
int main (int argc, char** argv)
{
    if (argc < 2) return 2; dir = argv[1]; std::FILE* ix = std::fopen ((dir + "/edges.txt").c_str(), "w"); if (! ix) return 2; constexpr double R = 44100; const int line = (int) std::lround (lineOf (R));
    // A. starts: one note on line 1, nothing before it
    {
        struct St { const char* name; const char* sound; int skip, step; bool stereo; int cmd, param; };   // (skip + place * step data samples left out in front: 16 places)
        const St starts[] = {
            { "kick, as made (starts at zero)", "kick", 0, 0, false, 0, 0 }, { "kick, trimmed tight", "kick, trimmed tight", 0, 3, false, 0, 0 }, { "snare, trimmed tight", "snare, trimmed tight", 0, 2, false, 0, 0 },
            { "hi-hat, trimmed tight", "hat", 12, 2, false, 0, 0 }, { "perc, trimmed tight", "perc", 12, 2, false, 0, 0 }, { "break slice, cut on the hit", "break", 2917, 1, false, 0, 0 }, { "break slice, cut inside a ring", "break", 200, 170, false, 0, 0 },
            { "bass, cut anywhere", "sub 55 Hz", 3000, 19, false, 0, 0 }, { "bass, cut at a zero crossing", "sub 55 Hz", 3014, 0, false, 0, 0 }, { "driven bass, cut anywhere", "driven bass", 3000, 16, false, 0, 0 }, { "pad, cut anywhere", "pad", 3000, 13, false, 0, 0 },
            { "stereo bass, cut anywhere", "sub 55 Hz", 3000, 19, true, 0, 0 }, { "bass from further in (9xx)", "sub 55 Hz", 0, 19, false, 0x9, 12 }, { "break from further in (9xx)", "break", 0, 60, false, 0x9, 5 } };
        std::fprintf (ix, "startfades|OFF|0.1 straight|0.1 cosine|0.1 fast|0.2 straight|0.2 cosine|0.2 fast|0.5 straight|0.5 cosine|0.5 fast\n"); Out o ("starts"); const int pre = 441, win = 3087;
        for (const auto& c : starts)
        {
            for (int k = 0; k < 16; ++k) { auto s = blank(); s->instruments[0] = made (c.sound, c.skip + k * c.step, c.stereo); put (*s, 1, 37, 1, 0, c.cmd, c.param); for (int f = 0; f < 10; ++f) { Set q; if (f) { q.start = std::vector<double> { 0.1, 0.2, 0.5 } [(size_t) ((f - 1) / 3)]; q.shape = (f - 1) % 3; } const auto x = play2 (*s, R, line + win, q); o.add (x.l, (size_t) (line - pre), (size_t) win); } }
            std::fprintf (ix, "start %s\n", c.name);
        }
    }
    // A2. two slices played one after the other as they were in the break or the bass: a joint nobody should hear. The second starts where the first is cut
    {
        Out o ("joints"); int n = 0; for (const char* w : { "break", "sub 55 Hz", "pad" }) for (int k = 0; k < 8; ++k)
        {
            auto whole = made (w, k * 41), first = whole; const double step = kData / R; const int cutAt = (int) std::lround (line * step); auto s = blank(); s->instruments[0] = first; s->instruments[1] = whole; auto& d = s->instruments[1].data; d.erase (d.begin(), d.begin() + cutAt); put (*s, 0, 37, 1); put (*s, 1, 37, 2);
            auto t = blank(); t->instruments[0] = whole; put (*t, 0, 37, 1); const int pre = 441, win = 1764; o.add (play2 (*t, R, line + win, {}).l, (size_t) (line - pre), (size_t) win);
            for (int f = 0; f < 5; ++f) { Set q; q.tail = f ? 1 : 0; if (f == 2) q.start = 0.2; if (f == 3) q.start = 0.5; if (f == 4) { q.tail = 0; q.start = 0.2; } o.add (play2 (*s, R, line + win, q).l, (size_t) (line - pre), (size_t) win); }
            if (k == 0) std::fprintf (ix, "joint %d %s\n", n++, w);
        }
    }
    // B. a start fade together with the fade under it: a bass over a ringing bass
    {
        Out o ("both"); for (int k = 0; k < 16; ++k) { auto s = blank(); s->instruments[0] = made ("sub 55 Hz", 19 * k); s->instruments[1] = made ("bass starting away from zero"); s->instruments[2] = made ("sub 55 Hz"); for (int b = 1; b < 3; ++b) { s->blocks[0].at (0, 0) = {}; put (*s, 0, 37, 1); put (*s, 1, 37, b + 1); for (int f = 0; f < 8; ++f) { Set q; q.tail = f == 0 ? 0 : f < 4 ? 1 : f < 7 ? 2 : 5; q.start = std::vector<double> { 0, 0, 0.2, 0.5, 0, 0.2, 0.5, 0 } [(size_t) f]; o.add (play2 (*s, R, line + 1764, q).l, (size_t) (line - 441), 2205); } } }
    }
    // C. ends: a note that runs out by itself
    {
        struct En { const char* name; const char* sound; int len, step; bool region; };
        const En ends[] = { { "kick, whole (ends at silence)", "kick", 5200, 0, false }, { "snare, whole", "snare", 4200, 0, false }, { "hi-hat, whole", "hat", 2600, 0, false }, { "kick, cut short", "kick", 1300, 17, false }, { "snare, cut short", "snare", 1100, 17, false }, { "hi-hat, cut short", "hat", 500, 17, false },
            { "bass, cut anywhere", "sub 55 Hz", 5000, 19, false }, { "bass, cut at a zero crossing", "sub 55 Hz", 5123, 0, false }, { "driven bass, cut anywhere", "driven bass", 5000, 16, false }, { "pad, cut anywhere", "pad", 5000, 13, false }, { "break, cut anywhere", "break", 5000, 97, false }, { "a 4 ms blip", "perc", 66, 1, false },
            { "break slice (Sxx) with nothing after it", "break", 0, 1, true }, { "bass slice (Sxx) with nothing after it", "sub 55 Hz", 0, 1, true } };
        std::fprintf (ix, "endfades|OFF|0.2 straight|0.2 cosine|0.5 straight|0.5 cosine|1 straight|1 cosine|2 straight|2 cosine|2 cos, every end\n"); Out o ("ends"); const int pre = 1764, win = 2646;
        for (const auto& c : ends)
        {
            int armed = 0, runs = 0; for (int k = 0; k < 16; ++k)
            {
                auto s = blank(); auto& in = s->instruments[0]; int len = c.len + k * c.step; in = made (c.sound); if (c.region) { in.slices = { 0, 4000 + k * 97, 9000 }; put (*s, 0, 37, 1, 0, cmdLetter ('S'), 0); len = 4000 + k * 97; } else { in = cutTo (in, len); put (*s, 0, 37, 1); }
                const int end = (int) std::lround (len * R / (kPaulaClock / periodFor (37, 0) * (in.rate / kAmigaC3Rate))); for (int f = 0; f < 10; ++f) { Set q; if (f) { q.end = f == 9 ? 2 : std::vector<double> { 0.2, 0.5, 1, 2 } [(size_t) ((f - 1) / 2)]; q.straight = f < 9 && f % 2 == 1; q.always = f == 9; q.regions = c.region; } int a = 0; const auto x = play2 (*s, R, end + win, q, 256, &a); if (f == 8) { armed += a; ++runs; } Buf y ((size_t) (pre + win)); for (int i = 0; i < pre + win; ++i) { const int j = end - pre + i; y[(size_t) i] = j >= 0 ? x.l[(size_t) j] : 0; } o.add (y, 0, y.size()); }
            }
            std::fprintf (ix, "end %d %s\n", armed, c.name);
        }
        // loops: nothing at all
        int bad = 0; for (bool ping : { false, true }) for (double e : { 0.2, 0.5, 1.0, 2.0 }) { auto s = blank(); s->instruments[0] = made ("sub 55 Hz"); s->instruments[0].loopStart = 3000; s->instruments[0].loopLength = 2093; s->instruments[0].pingPong = ping; put (*s, 0, 37, 1); Set q; q.end = e; const auto a = play2 (*s, R, 132300, {}), b = play2 (*s, R, 132300, q); if (a.l != b.l) ++bad; } std::printf ("loops, both kinds, four lengths of END: %d of 8 differ from OFF\n", bad);
    }
    // D. E9x and R: OFF, 1 ms as it is, 1 and 2 ms with the correction; the level of a roll, and through a filter
    {
        const uint8_t roll = cmdLetter ('R'); Out o ("repeats"); struct Rp { const char* name; const char* sound; uint8_t cmd, param; bool filter; int every; };
        const Rp reps[] = { { "bass, E93", "sub 55 Hz", 0xE, 0x93, false, 3 }, { "bass, R roll every 2", "sub 55 Hz", roll, 0x20, false, 2 }, { "bass, R roll getting quieter", "sub 55 Hz", roll, 0x23, false, 2 }, { "driven bass, E93", "driven bass", 0xE, 0x93, false, 3 }, { "driven bass, E93, low-pass filter", "driven bass", 0xE, 0x93, true, 3 }, { "kick, E93", "kick", 0xE, 0x93, false, 3 }, { "snare, E92", "snare", 0xE, 0x92, false, 2 }, { "break, E93", "break", 0xE, 0x93, false, 3 } };
        for (const auto& c : reps) { auto s = blank(); s->instruments[0] = made (c.sound); if (c.filter) { s->instruments[0].filter = FilterType::LowPass; s->instruments[0].cutoff = 900; s->instruments[0].resonance = 0.6f; } for (int l = 0; l < 64; l += 2) put (*s, l, 37, 1, 0, c.cmd, c.param); for (int f = 0; f < 4; ++f) { Set q; q.tail = f == 0 ? 0 : f == 3 ? 2 : 1; q.repeats = f > 1; const auto x = play2 (*s, R, 88200, q); o.add (x.l, 0, 88200); } std::fprintf (ix, "repeat %d %s\n", c.every, c.name); }
    }
    // D2. what the app has already for a start: a VOL ENVELOPE whose ATTACK is short (never under 0.5 ms, straight); START 0.5 beside it
    {
        Out o ("attack"); for (const char* w : { "sub 55 Hz", "kick, trimmed tight", "break" }) for (int k = 0; k < 16; ++k) for (int f = 0; f < 5; ++f)
        {
            auto s = blank(); auto& in = s->instruments[0]; in = made (w, w[0] == 's' ? 3000 + 19 * k : w[0] == 'k' ? 3 * k : 2917 + k); if (f >= 1 && f <= 3) in.volEnv = { true, f == 1 ? 0.0f : f == 2 ? 0.001f : 0.002f, 0.1f, 1.0f, 0.05f }; put (*s, 1, 37, 1); Set q; if (f == 4) { q.start = 0.5; q.shape = 0; } o.add (play2 (*s, R, line + 2646, q).l, (size_t) (line - 441), 3087);
        }
    }
    // D3. a sample's own slices (Sxx) in order, each lasting its line to the sample: OFF, 1 ms, and with the ends of slices faded as well
    {
        Out o ("order"); const double step = kData / R; for (const char* w : { "break", "sub 55 Hz", "pad" })
        {
            auto s = blank(); auto& in = s->instruments[0]; in = made (w); auto t = blank(); t->instruments[0] = in; put (*t, 0, 37, 1); in.slices.clear(); for (int l = 0; l < 8; ++l) { in.slices.push_back ((int) std::lround (l * lineOf (R) * step)); put (*s, l, 37, 1, 0, cmdLetter ('S'), l); }
            const size_t n = (size_t) (lineOf (R) * 7.5); o.add (play2 (*t, R, (int) n, {}).l, 0, n); for (int f = 0; f < 4; ++f) { Set q; q.tail = f == 1 || f == 3 ? 1 : 0; q.end = f >= 2 ? 2 : 0; q.regions = true; o.add (play2 (*s, R, (int) n, q).l, 0, n); }
        }
    }
    // E. cost: 16 tracks, a new note on each at every line
    for (int f = 0; f < 5; ++f) { auto s = blank (16); s->speed = 1; for (int i = 0; i < 4; ++i) s->instruments[(size_t) i] = made (kOld[1 + i]); for (int l = 0; l < 64; ++l) for (int t = 0; t < 16; ++t) put (*s, l, 37 + (l + t) % 12, 1 + (l + t) % 4, t); Set q; q.tail = f ? 1 : 0; q.end = f ? 2 : 0; if (f == 2) q.start = 0.2; if (f == 3) q.start = 0.5; if (f == 4) q.tail = 2; double ns = 1e9; for (int k = 0; k < 5; ++k) ns = std::min (ns, play2 (*s, R, 176400, q).ns); std::printf ("cost %-32s %.2f %% of a core\n", f == 0 ? "OFF" : f == 1 ? "1 ms" : f == 2 ? "1 ms and START 0.2" : f == 3 ? "1 ms and START 0.5" : "2 ms", ns * R / 1e7); }
    // F. for ears: five folders, every version of one folder the same notes, sounds and level
    auto ear = [&] (const std::string& name, int seconds, const std::function<void (Song&)>& fill, const std::vector<std::pair<const char*, Set>>& sets) { for (const auto& [n, q] : sets) { auto s = blank(); fill (*s); const auto x = play2 (*s, R, (int) (R * seconds), q); double t = 0; for (size_t i = 0; i < x.l.size(); ++i) t = std::max ({ t, (double) std::abs (x.l[i]), (double) std::abs (x.r[i]) }); wav (name + " - " + n, x, R); std::printf ("ear %-52s peak %.2f dB in the file\n", (name + " - " + n).c_str(), 20 * std::log10 (t * 0.7)); } };
    auto st = [] (double ms, int shape, double tail = 1) { Set q; q.tail = tail; q.end = tail > 0 ? 2 : 0; q.start = ms; q.shape = shape; return q; };
    const std::vector<std::pair<const char*, Set>> startSets = { { "a OFF", st (0, 1) }, { "b 0.1 ms", st (0.1, 1) }, { "c 0.2 ms", st (0.2, 1) }, { "d 0.5 ms", st (0.5, 1) }, { "e 0.5 ms fast rise", st (0.5, 2) } };
    ear ("1A Start fade, drums trimmed tight", 6, [] (Song& s) { s.numTracks = 4; s.instruments[0] = made ("kick, trimmed tight"); s.instruments[1] = made ("snare, trimmed tight"); s.instruments[2] = made ("hat", 12); s.instruments[3] = made ("break", 2917); s.instruments[4] = made ("break", 5845); for (int l = 0; l < 64; ++l) { const int b = l % 16; if (b == 0 || b == 10) put (s, l, 37, 1); if (b == 4 || b == 12) put (s, l, 37, 2, 1); if (l % 2 == 0) put (s, l, 37, 3, 2, 0xC, b % 4 ? 30 : 48); if (l >= 32 && (b == 3 || b == 7 || b == 9 || b == 14)) put (s, l, 37, 4 + (b & 1), 3); } }, startSets);
    auto awayFromZero = [] (float attack) { return [attack] (Song& s) { s.instruments[0] = made ("bass starting away from zero"); s.instruments[1] = made ("driven bass", 3060); s.instruments[2] = made ("pad", 3020); for (int l = 0; l < 64; l += 8) { put (s, l, 37 + l / 8 % 3 * 2, 1 + l / 24 % 3); put (s, l + 5, kNoteOff, 0); } if (attack > 0) for (int i = 0; i < 3; ++i) s.instruments[(size_t) i].volEnv = { true, attack, 0.1f, 1.0f, 0.005f }; }; };
    ear ("1B Start fade, basses that start away from zero", 6, awayFromZero (0), startSets); ear ("1B Start fade, basses that start away from zero", 6, awayFromZero (0.001f), { { "f no start fade, VOL ENVELOPE with ATK 1 ms", st (0, 1) } });
    ear ("2 Bass retriggered", 6, [] (Song& s) { s.instruments[0] = made ("sub 55 Hz"); s.instruments[1] = made ("sub 41 Hz"); s.instruments[2] = made ("driven bass"); const int n[] = { 37, 37, 40, 35, 37, 42, 40, 32 }; for (int l = 0; l < 64; l += 3) put (s, l, n[l / 3 % 8], l < 22 ? 1 : l < 43 ? 2 : 3); }, { { "a OFF", st (0, 1, 0) }, { "b 1 ms", st (0, 1, 1) }, { "c 2 ms", st (0, 1, 2) } });
    { auto e = [] (double ms) { Set q; q.end = ms; return q; }; ear ("3 Samples cut short, running out", 6, [] (Song& s) { s.numTracks = 2; s.instruments[0] = cutTo (made ("sub 55 Hz"), 2950); s.instruments[1] = cutTo (made ("kick"), 1360); s.instruments[2] = cutTo (made ("pad"), 3050); s.instruments[3] = cutTo (made ("hat"), 420); for (int l = 0; l < 64; l += 4) { put (s, l, 37 + l / 4 % 3, 1 + l / 24 % 3); if (l >= 16) put (s, l + 2, 37, 4, 1); } }, { { "a OFF", e (0) }, { "b 0.2 ms", e (0.2) }, { "c 0.5 ms", e (0.5) }, { "d 1 ms", e (1) }, { "e 2 ms", e (2) } }); }
    { Set was = st (0, 1, 1); was.repeats = false; ear ("4 E9x and R rolls", 6, [] (Song& s) { s.instruments[0] = made ("sub 55 Hz"); s.instruments[1] = made ("snare"); s.instruments[2] = made ("driven bass"); s.instruments[3] = made ("break"); for (int l = 0; l < 64; l += 2) { const int i = l / 16 % 4; const bool r = l / 4 % 2; put (s, l, 37, 1 + i, 0, r ? cmdLetter ('R') : 0xE, r ? (l % 8 == 6 ? 0x23 : 0x20) : 0x93); } }, { { "a ANTI-CLICK OFF", st (0, 1, 0) }, { "b 1 ms, as in PW.15", was }, { "c 1 ms, corrected", st (0, 1, 1) }, { "d 2 ms, corrected", st (0, 1, 2) } }); }
    { Set was = st (0, 1, 1); was.repeats = false; auto mix = [] (bool release) { return [release] (Song& s) { s.numTracks = 4; const char* w[] = { "kick, trimmed tight", "snare, trimmed tight", "hat", "perc", "break", "sub 55 Hz", "driven bass", "reese bass", "sub 41 Hz" }; for (int i = 0; i < 9; ++i) s.instruments[(size_t) i] = made (w[i]); if (release) { s.noteRelease = true; for (int i = 5; i < 9; ++i) s.instruments[(size_t) i].volEnv = { true, 0.002f, 0.1f, 1.0f, 0.03f }; }
            for (int l = 0; l < 64; ++l) { const int b = l % 16; if (b == 0 || b == 10) put (s, l, 37, 1); else if (b == 4 || b == 12) put (s, l, 37, 2); else if (b == 2 || b == 6 || b == 11) put (s, l, 37 + b % 4, l < 32 ? 6 : 8, 3); else if (b == 14) put (s, l, 32, l < 32 ? 6 : 8, 3, 0xE, 0x93); if (b == 15) put (s, l, 40, 2, 0, 0xE, 0x92); if (l % 2 == 0) put (s, l, 37, 3, 1); if (l >= 32 && (b == 1 || b == 5 || b == 8 || b == 13)) put (s, l, 37, 5, 2, 0x9, b * 3); } for (int t = 0; t < 4; ++t) s.mixer.ch[t].volumeDb = -5; }; };
      ear ("5 Drums and bass together", 9, mix (false), { { "a OFF", st (0, 1, 0) }, { "b 1 ms", st (0, 1, 1) }, { "c 2 ms", st (0, 1, 2) }, { "d 1 ms, start 0.2 ms on everything", st (0.2, 1, 1) } }); ear ("5 Drums and bass together", 9, mix (true), { { "e 1 ms, NOTE RELEASE on the basses", st (0, 1, 1) } }); }
    std::fclose (ix); return 0;
}
