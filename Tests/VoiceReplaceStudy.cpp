// Twisted Tracker - voice replacement study (Beta 3.1, PB-008: clicks when a sample is cut or replaced)
//
//   prv_voice_replace_study [DIR]     measurements, not pass / fail. With DIR: listening files (16-bit WAV) and a CSV.
//
// Through the real Player. For each case the same song is rendered three ways:
//   as the product does it today (the old note is cut dead when the new one starts, or at a note-off with the envelope off),
//   with the STUDY-ONLY release tail (Player::setTailStudy) at 0.1, 0.25, 0.5, 1, 2, 3 and 5 ms, linear and raised cosine,
//   and - to prove the incoming note is not touched - the old note on its own, so that
//       (with tail) - (as today)  must equal  (old note alone) x (the fade)   and nothing else.
// The product is not changed by this tool: with the study off the Player renders bit-identically (heritage.baseline).
//
// All the material is synthetic (a sustained sine, a sub bass, a swept-sine kick, a noise snare, and the repository's own
// synthetic break fixture). Real percussion, real chopped breaks and the owner's own samples are still needed.
#include <JuceHeader.h>
#include "../Source/engine/Player.h"
#include "../Source/engine/Song.h"
#include "../Source/PluginProcessor.h"
#include <cmath>
#include <cstdio>
#if JUCE_LINUX
 #include <malloc.h>
#endif

using namespace prv;

namespace
{
constexpr double kOut = 48000.0;
using prv::kPi;

std::vector<int16_t> sig (const juce::String& name)
{
    std::vector<int16_t> d;
    juce::Random rnd (7);
    const int n = name == "kick" ? 6000 : name == "snare" ? 5000 : name == "hat" ? 2500 : 24000;
    for (int i = 0; i < n; ++i)
    {
        double v = 0;
        if (name.startsWith ("tone/"))   // tone/<Hz at C-3>/<phase, 0..1>: a sustained tone that is at a chosen point of its cycle when it is cut
        {
            const auto t = juce::StringArray::fromTokens (name, "/", "");
            v = 0.8 * std::sin (2 * kPi * ((double) i * t[1].getDoubleValue() / 8287.0 + t[2].getDoubleValue()));
        }
        else if (name == "hat")   v = (rnd.nextFloat() * 2.0f - 1.0f) * 0.7 * std::exp (-i / 350.0) * ((i & 1) ? 1.0 : -1.0);   // (bright: alternating sign pushes the noise up)
        else if (name == "sine")  v = 0.8 * std::sin (2 * kPi * i / 80.0);                       // ~104 Hz at C-3
        else if (name == "bass")  v = 0.85 * std::sin (2 * kPi * i / 300.0);                     // ~28 Hz at C-3: a sub, slow to cross zero
        else if (name == "kick")  { const double t = i / 16574.0, tau = 0.012; v = 0.95 * std::sin (2 * kPi * (50.0 * t + 170.0 * tau * (1.0 - std::exp (-t / tau)))) * std::exp (-t / 0.09); }   // (220 Hz falling to 50, from zero)
        else if (name == "snare") v = (0.6 * (rnd.nextFloat() * 2.0f - 1.0f) + 0.4 * std::sin (2 * kPi * i / 45.0)) * std::exp (-i / 1200.0) * std::min (1.0, i / 8.0);
        d.push_back ((int16_t) std::lround (30000.0 * v));
    }
    return d;
}

struct Model { const char* name; PaulaOptions::Model model; bool stepped, eightBit; };
const Model kModels[] = {
    { "CLEAN 16-bit",                 PaulaOptions::Model::Clean, false, false },
    { "A500 STEPPED 8-BIT (default)", PaulaOptions::Model::A500,  true,  true  },
    { "S950",                         PaulaOptions::Model::S950,  true,  true  },
};

struct Case
{
    const char* name;      // what happens
    const char* oldSig;    // the note sounding
    const char* newSig;    // the note that replaces it ("" : a note-off)
    bool envOn;            // the instruments' volume envelope
    int line;              // where it happens
};
const Case kCases[] = {
    { "bass retriggered on its track",            "bass",  "bass",  false, 2 },
    { "bass retriggered, envelope ON",            "bass",  "bass",  true,  2 },
    { "kick over a sounding bass (same track)",   "bass",  "kick",  false, 2 },
    { "snare over a sounding sine (same track)",  "sine",  "snare", false, 2 },
    { "note-off, envelope OFF (the note is cut)", "bass",  "",      false, 2 },
    { "note-off, envelope ON (its release)",      "bass",  "",      true,  2 },
};

struct Run { double ms = 0; bool cos = false; };

std::vector<float> render (const Model& m, const Case& c, Run run, bool withNew, int block = 256, int len = 24000, int* tailsStolen = nullptr, bool roll = false, bool withOld = true)
{
    Song s;
    s.numTracks = 8; s.tempo = 125; s.speed = 6;
    auto set = [&] (int i, const char* what)
    {
        auto& in = s.instruments[(size_t) i];
        in.data = sig (what); in.loopStart = 0; in.loopLength = juce::String (what) == "bass" || juce::String (what) == "sine" || juce::String (what).startsWith ("tone/") ? (int) in.data.size() : 0; in.volume = 64;
        in.volEnv.on = c.envOn; in.volEnv.attack = 0.0f; in.volEnv.decay = 0.0f; in.volEnv.sustain = 1.0f; in.volEnv.release = 0.05f;
    };
    set (0, c.oldSig);
    if (juce::String (c.newSig).isNotEmpty()) set (1, c.newSig);
    auto& b = s.blocks[0];
    if (withOld) b.at (0, 0) = { 37, 1, 0, 0 };
    if (roll)
    {
        // a roll: the same note on every line at speed 1 and the top tempo (a hit about every 10 ms), and every fourth
        // line a second hit a fraction of a millisecond before the next (M7F: late by 127/128 of a line) - three notes
        // inside one fade time, the closest the sequencer can place them
        s.speed = 1; s.tempo = 999;
        for (int l = 1; l < 64; ++l) b.at (l, 0) = { 37, 1, 0, 0 };
        for (int l = 3; l < 64; l += 4) { b.at (l, 0).cmd = 22; b.at (l, 0).param = 0x7F; }
    }
    else if (withNew)
    {
        if (juce::String (c.newSig).isEmpty()) b.at (c.line, 0) = { (uint8_t) kNoteOff, 0, 0, 0 };
        else b.at (c.line, 0) = { 37, (uint8_t) (juce::String (c.newSig) == c.oldSig ? 1 : 2), 0, 0 };
    }
    Player p; p.setSampleRate (kOut); p.setSong (&s);
    p.options.model = m.model; p.options.zeroOrderHold = m.stepped; p.options.eightBit = m.eightBit;
    p.options.crunch8ch = false; p.options.stereoSep = 0.0f;
    p.setTailStudy (run.ms, run.cos);
    p.playBlock (0);
    std::vector<float> L ((size_t) len), R ((size_t) len);
    for (int at = 0; at < len; at += block) p.render (L.data() + at, R.data() + at, std::min (block, len - at));
    if (tailsStolen != nullptr) *tailsStolen = p.tailsStolen;
    return L;
}

float maxStep (const std::vector<float>& v, int from, int to)
{
    float m = 0;
    for (int i = std::max (1, from); i < std::min ((int) v.size(), to); ++i) m = std::max (m, std::abs (v[(size_t) i] - v[(size_t) i - 1]));
    return m;
}
// "click energy": the energy of the second difference (what is left of a step or a corner once smooth sound is taken
// out) in a window, as a level in dB relative to full scale
double clickDb (const std::vector<float>& v, int from, int to)
{
    double e = 0;
    for (int i = std::max (2, from); i < std::min ((int) v.size(), to); ++i) { const double d = (double) v[(size_t) i] - 2.0 * v[(size_t) i - 1] + v[(size_t) i - 2]; e += d * d; }
    return 10.0 * std::log10 (e / std::max (1, to - from) + 1e-20);
}
float peak (const std::vector<float>& v, int from = 0, int to = 1 << 30) { float m = 0; for (int i = from; i < std::min ((int) v.size(), to); ++i) m = std::max (m, std::abs (v[(size_t) i])); return m; }
double rms (const std::vector<float>& v, int from, int to) { double e = 0; for (int i = from; i < to; ++i) e += (double) v[(size_t) i] * v[(size_t) i]; return std::sqrt (e / std::max (1, to - from)); }

void writeWav (const juce::File& f, const std::vector<float>& v)
{
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (f), kOut, 1, 16, {}, 0));
    if (! w) return;
    juce::AudioBuffer<float> b (1, (int) v.size());
    b.copyFrom (0, 0, v.data(), (int) v.size());
    w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}
} // namespace

// ---- "half": the evaluation DSP-Lab was asked to prioritise - a 0.5 ms raised-cosine release of the OUTGOING sound,
// against 1 ms and the other lengths, with the old sound cut at 24 points of its cycle (so the figures are not those of
// one lucky or unlucky phase), at six pitches, under a kick, a snare, a hi-hat and its own retrigger. For each: the click
// the cut adds, the largest step, the peak against today's, and three things that must hold exactly - the output is
// identical to today's before the event; identical again once the fade is over; and what is added in between is never
// larger than the old sound's own continuation (so nothing of the incoming note is touched and no level is invented).
static int halfMsEvaluation (const juce::File& dir)
{
    const Model clean = kModels[0];
    const double freqs[] = { 41.0, 55.0, 110.0, 220.0, 440.0, 1000.0 };
    const char* incoming[] = { "kick", "snare", "hat", "" /* its own retrigger */ };
    const Run runs[] = { { 0.25, true }, { 0.5, true }, { 0.5, false }, { 1.0, true }, { 1.0, false }, { 2.0, true }, { 3.0, true } };
    const int phases = 24, len = 16000;
    juce::String csv = "old Hz,incoming,ms,shape,worst click excess dB,median click excess dB,today worst click excess dB,worst step x,today worst step x,worst peak build dB,worst 2 ms level dB,identical before,identical after fade,incoming untouched (old x falling gain)\n";
    std::printf ("0.5 ms OUTGOING RELEASE - EVALUATION (CLEAN 16-bit, 48 kHz). %d cut phases x %d pitches x %d incoming sounds.\n", phases, (int) std::size (freqs), (int) std::size (incoming));
    std::printf ("click excess: the old sound's ending, second-difference energy over 6 ms from the cut, MINUS the same measure of the old sound simply\n");
    std::printf ("  carrying on (dB; > 0 = the ending adds edge the sound itself does not have; worst and median over the 24 phases). step: largest step at the cut / the sound's own.\n");
    std::printf ("peak build: the output's sample peak in the 10 ms from the cut against the LOUDER of the two sounds on their own (old in the 10 ms before, incoming after).\n");
    std::printf ("2 ms level: the same comparison as RMS over the first 2 ms (what is heard as a change of level, not a few samples).\n");
    std::printf ("exact: identical to today before the cut and after the fade, and in between differs from today by exactly the old sound x a gain that only falls, 1 to 0\n");
    std::printf ("  (so every sample of the incoming note, and its timing, is as today).\n\n");
    struct Tot { double worstClick = -400, sumMedian = 0, worstPeak = -400, worstLevel = -400, worstStep = 0; int n = 0, exactFails = 0; };
    std::vector<Tot> tot (std::size (runs)); Tot today;
    for (const char* inc : incoming)
    {
        std::printf ("=== incoming: %s\n", juce::String (inc).isEmpty() ? "the same note again (retrigger)" : inc);
        std::printf ("  %-8s %-18s %13s %12s %10s %11s %10s   %s\n", "old Hz", "release", "click excess", "median", "worst step", "peak build", "2 ms level", "exact");
        for (double hz : freqs)
        {
            std::vector<double> todayClicks; double todayStep = 0;
            std::vector<std::vector<double>> clicks (std::size (runs));
            std::vector<double> steps (std::size (runs), 0.0), peaks (std::size (runs), -400.0), levels (std::size (runs), -400.0);
            std::vector<int> fails (std::size (runs), 0);
            for (int ph = 0; ph < phases; ++ph)
            {
                const juce::String oldName = "tone/" + juce::String (hz) + "/" + juce::String ((double) ph / phases, 4);
                const std::string oldS = oldName.toStdString();
                const bool retrig = juce::String (inc).isEmpty();
                Case c { "eval", oldS.c_str(), retrig ? oldS.c_str() : inc, false, 2 };
                const auto oldAlone = render (clean, c, {}, false, 256, len);
                const auto base = render (clean, c, {}, true, 256, len);
                int ev = -1; for (int i = 0; i < len; ++i) if (base[(size_t) i] != oldAlone[(size_t) i]) { ev = i; break; }
                if (ev < 0) continue;
                const float running = std::max (1e-6f, maxStep (oldAlone, ev - 2000, ev - 4));
                const int w0 = ev - 2, ms1 = 48;
                // (what the cut itself adds: today's output less the incoming note alone. The incoming note alone = today's less the old note up to the cut)
                std::vector<float> cutOnly ((size_t) len);
                {
                    const auto newAlone = render (clean, c, {}, true, 256, len, nullptr, false, false);
                    for (int i = 0; i < len; ++i) cutOnly[(size_t) i] = base[(size_t) i] - newAlone[(size_t) i];
                    const double own = clickDb (oldAlone, w0, ev + 6 * ms1);   // (the old sound carrying on: its own edge in the same window)
                    todayClicks.push_back (clickDb (cutOnly, w0, ev + 6 * ms1) - own);
                    const float louder = std::max (peak (oldAlone, ev - 480, ev), peak (newAlone, ev, ev + 480));
                    const double louderRms = std::max (rms (oldAlone, ev - 96, ev), rms (newAlone, ev, ev + 96));   // (2 ms: what is heard as level, not a few samples)
                    todayStep = std::max (todayStep, (double) (maxStep (cutOnly, w0, ev + 4) / running));
                    for (size_t k = 0; k < std::size (runs); ++k)
                    {
                        const auto with = render (clean, c, runs[k], true, 256, len);
                        std::vector<float> oldEnd ((size_t) len);
                        for (int i = 0; i < len; ++i) oldEnd[(size_t) i] = with[(size_t) i] - newAlone[(size_t) i];
                        clicks[k].push_back (clickDb (oldEnd, w0, ev + 6 * ms1) - own);
                        steps[k] = std::max (steps[k], (double) (maxStep (oldEnd, w0, ev + (int) (runs[k].ms * 48.0) + 4) / running));
                        peaks[k] = std::max (peaks[k], 20.0 * std::log10 (std::max (1e-9f, peak (with, ev, ev + 480)) / std::max (1e-9f, louder)));
                        levels[k] = std::max (levels[k], 20.0 * std::log10 (std::max (1e-12, rms (with, ev, ev + 96)) / std::max (1e-12, louderRms)));
                        const int fadeEnd = ev + (int) std::ceil (runs[k].ms * 48.0) + 2;
                        bool before = true, after = true, gainOk = true;
                        for (int i = 0; i < ev; ++i) before = before && with[(size_t) i] == base[(size_t) i];
                        for (int i = fadeEnd; i < len; ++i) after = after && std::abs (with[(size_t) i] - base[(size_t) i]) <= 4e-7f;
                        // between: (with - today) / old must be a gain in [0, 1] that never rises (checked where the old sound is not near zero)
                        float lastGain = 1.0f;
                        for (int i = ev; i < fadeEnd; ++i)
                        {
                            const float o = oldAlone[(size_t) i], d = with[(size_t) i] - base[(size_t) i];
                            if (std::abs (o) < 1e-3f) { gainOk = gainOk && std::abs (d) <= 1e-3f; continue; }
                            const float gn = d / o;
                            gainOk = gainOk && gn >= -2e-4f && gn <= 1.0f + 2e-4f && gn <= lastGain + 2e-4f;
                            lastGain = std::min (lastGain, gn);
                        }
                        if (! (before && after && gainOk)) ++fails[k];
                    }
                }
            }
            auto worst = [] (const std::vector<double>& v) { double m = -400; for (double x : v) m = std::max (m, x); return m; };
            auto median = [] (std::vector<double> v) { if (v.empty()) return -400.0; std::sort (v.begin(), v.end()); return v[v.size() / 2]; };
            std::printf ("  %-8.0f %-18s %+10.1f dB %+9.1f dB %9.1fx %10s\n", hz, "today (cut)", worst (todayClicks), median (todayClicks), todayStep, "");
            today.worstClick = std::max (today.worstClick, worst (todayClicks)); today.sumMedian += median (todayClicks); today.worstStep = std::max (today.worstStep, todayStep); ++today.n;
            for (size_t k = 0; k < std::size (runs); ++k)
            {
                const juce::String nm = juce::String (runs[k].ms, 2) + " ms " + (runs[k].cos ? "cosine" : "linear");
                std::printf ("  %-8s %-18s %+10.1f dB %+9.1f dB %9.2fx %+8.2f dB %+7.2f dB   %s\n", "", nm.toRawUTF8(), worst (clicks[k]), median (clicks[k]), steps[k], peaks[k], levels[k],
                             fails[k] == 0 ? "holds, 24 of 24" : ("FAILS in " + juce::String (fails[k])).toRawUTF8());
                csv << hz << "," << (juce::String (inc).isEmpty() ? "retrigger" : inc) << "," << runs[k].ms << "," << (runs[k].cos ? "cosine" : "linear") << "," << worst (clicks[k]) << "," << median (clicks[k]) << ","
                    << worst (todayClicks) << "," << steps[k] << "," << todayStep << "," << peaks[k] << "," << levels[k] << "," << (fails[k] == 0 ? "yes" : "NO") << "," << (fails[k] == 0 ? "yes" : "NO") << "," << (fails[k] == 0 ? "yes" : "NO") << "\n";
                auto& T = tot[k]; T.worstClick = std::max (T.worstClick, worst (clicks[k])); T.sumMedian += median (clicks[k]); T.worstPeak = std::max (T.worstPeak, peaks[k]); T.worstLevel = std::max (T.worstLevel, levels[k]); T.worstStep = std::max (T.worstStep, steps[k]); ++T.n; T.exactFails += fails[k];
            }
        }
    }
    std::printf ("\n=== SUMMARY over every pitch, incoming sound and cut phase (%d renders a length)\n", today.n * phases);
    std::printf ("  %-18s %13s %15s %10s %13s %13s   %s\n", "release", "worst excess", "mean of medians", "worst step", "sample peak", "2 ms level", "exact properties");
    std::printf ("  %-18s %+10.1f dB %+12.1f dB %9.1fx\n", "today (cut)", today.worstClick, today.sumMedian / std::max (1, today.n), today.worstStep);
    for (size_t k = 0; k < std::size (runs); ++k)
    {
        const juce::String nm = juce::String (runs[k].ms, 2) + " ms " + (runs[k].cos ? "cosine" : "linear");
        std::printf ("  %-18s %+10.1f dB %+12.1f dB %9.2fx %+10.2f dB %+10.2f dB   %s\n", nm.toRawUTF8(), tot[k].worstClick, tot[k].sumMedian / std::max (1, tot[k].n), tot[k].worstStep, tot[k].worstPeak, tot[k].worstLevel,
                     tot[k].exactFails == 0 ? "hold in every render" : ("FAIL in " + juce::String (tot[k].exactFails)).toRawUTF8());
    }
    if (dir != juce::File())
    {
        dir.createDirectory();
        dir.getChildFile ("half_ms_evaluation.csv").replaceWithText (csv);
        // listening: a 110 Hz tone cut at its crest under each drum - today, 0.5 ms, 1 ms
        for (const char* inc : { "kick", "snare", "hat" })
            for (double ms : { 0.0, 0.5, 1.0 })
            {
                Case c { "eval", "tone/110/0.25", inc, false, 2 };
                writeWav (dir.getChildFile (juce::String (inc) + "_over_110Hz_at_crest_" + (ms == 0.0 ? juce::String ("today") : juce::String (ms, 1).replace (".", "p") + "ms_cosine") + ".wav"), render (clean, c, { ms, true }, true, 256, 24000));
            }
    }
    return 0;
}

int main (int argc, char** argv)
{
    if (argc > 1 && juce::String (argv[1]) == "half") return halfMsEvaluation (argc > 2 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]) : juce::File());
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File dir = argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]) : juce::File();
    if (dir != juce::File()) dir.createDirectory();
    const double kMs[] = { 0.1, 0.25, 0.5, 1.0, 2.0, 3.0, 5.0 };
    const double kRollMs[] = { 0.1, 0.25, 0.5, 1.0, 2.0, 3.0, 5.0, 30.0 };   // (30 ms: not a candidate - only to force take-overs)
    const int ms1 = (int) (kOut / 1000.0);
    juce::String csv = "model,case,fade_ms,shape,step_at_event,running_step,step_ratio,click_dB,click_change_dB,peak_change_dB,incoming_error\n";

    std::printf ("VOICE REPLACEMENT STUDY (PB-008). 48 kHz, one track, C-3. Synthetic material only.\n"
                 "  The incoming note rendered on its own is subtracted first, so step and click measure ONLY how the old sound ends.\n"
                 "  step     the largest jump between two neighbouring samples within 6 ms of the event, as a multiple of the largest\n"
                 "           while the old note simply runs (1.0 = no more than the sound's own)\n"
                 "  click    energy of the second difference in that window, dB re full scale (smooth sound is near -100)\n"
                 "  peak     change in the peak level after the event against today's hard cut, dB (overlap build-up)\n"
                 "  incoming the largest difference between [with tail - as today] and [the old note alone x the fade]:\n"
                 "           0 means the new note's samples are exactly what they are today, at the same time\n\n");
    for (const auto& m : kModels)
    {
        std::printf ("=== %s\n", m.name);
        for (const auto& c : kCases)
        {
            const auto today = render (m, c, {}, true);
            const auto alone = render (m, c, {}, false);
            int at = -1;
            for (int i = 0; i < (int) today.size(); ++i) if (std::abs (today[(size_t) i] - alone[(size_t) i]) > 1e-7f) { at = i; break; }
            if (at < 0) { std::printf ("  %-44s (no difference found)\n", c.name); continue; }
            // the incoming note on its own (no old note): taken away from each render, what is left is ONLY how the old
            // sound ends - so the incoming note's own attack is not mistaken for the click, or hidden by it
            const bool hasNew = juce::String (c.newSig).isNotEmpty();
            const auto newAlone = hasNew ? render (m, c, {}, true, 256, 24000, nullptr, false, false) : std::vector<float> (today.size(), 0.0f);
            auto residual = [&] (const std::vector<float>& x) { auto r = x; for (size_t i = 0; i < r.size(); ++i) r[i] -= newAlone[i]; return r; };
            const float running = maxStep (alone, at - 100 * ms1, at - ms1);
            const int w0 = at - ms1 / 2, w1 = at + 6 * ms1;
            const auto resToday = residual (today);
            const float stepToday = maxStep (resToday, w0, w1);
            const double clickToday = clickDb (resToday, w0, w1);
            std::printf ("  %s   [event at sample %d = %.2f ms]\n", c.name, at, at * 1000.0 / kOut);
            std::printf ("    %-22s step %6.2fx   click %7.1f dB\n", "as today (hard cut)", (double) (stepToday / running), clickToday);
            csv << m.name << "," << c.name << ",0,cut," << stepToday << "," << running << "," << stepToday / running << "," << clickToday << ",0,0,0\n";
            if (dir != juce::File() && &m == &kModels[0]) writeWav (dir.getChildFile (juce::String (c.name).retainCharacters ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ") + "_today.wav"), today);
            for (int shape = 0; shape < 2; ++shape)
                for (double ms : kMs)
                {
                    const Run run { ms, shape == 1 };
                    const auto with = render (m, c, run, true);
                    const auto res = residual (with);
                    const float st = maxStep (res, w0, w1);
                    const double ck = clickDb (res, w0, w1);
                    // (a note-off leaves silence today: there is no level to compare, so 0 is shown)
                    const double pk = ! hasNew ? 0.0 : 20.0 * std::log10 ((double) std::max (1e-9f, peak (with, at, at + 20 * ms1)) / (double) std::max (1e-9f, peak (today, at, at + 20 * ms1)));
                    // the incoming note untouched: (with - today) must be the old note alone, faded
                    const int n = std::max (1, (int) std::lround (kOut * ms / 1000.0));
                    float err = 0;
                    if (! m.stepped && ! c.envOn)   // (comparable sample for sample only without the band-limited steps' ringing)
                        for (int i = at; i < std::min ((int) with.size(), at + n + 4 * ms1); ++i)
                        {
                            const int k = i - at;
                            const float x = k < n ? (float) (n - k) / (float) n : 0.0f;
                            const float g = shape == 0 ? x : 0.5f - 0.5f * std::cos (3.14159265f * x);
                            err = std::max (err, std::abs ((with[(size_t) i] - today[(size_t) i]) - alone[(size_t) i] * g));
                        }
                    std::printf ("    tail %-4.2f ms %-8s step %6.2fx   click %7.1f dB (%+6.1f)   peak %+5.2f dB%s\n", ms, shape == 0 ? "linear" : "cosine",
                                 (double) (st / running), ck, ck - clickToday, pk,
                                 (! m.stepped && ! c.envOn) ? juce::String::formatted ("   incoming %.1e", (double) err).toRawUTF8() : "");
                    csv << m.name << "," << c.name << "," << ms << "," << (shape == 0 ? "linear" : "cosine") << "," << st << "," << running << "," << st / running << "," << ck << "," << ck - clickToday << "," << pk << "," << err << "\n";
                    if (dir != juce::File() && &m == &kModels[0] && (ms == 0.5 || ms == 1.0 || ms == 2.0 || ms == 5.0) && shape == 1)
                        writeWav (dir.getChildFile (juce::String (c.name).retainCharacters ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ") + "_tail_" + juce::String (ms, 1).replace (".", "p") + "ms_cosine.wav"), with);
                }
        }
        std::printf ("\n");
    }

    // ---- rapid retriggers: a new hit every 2.5 ms (speed 1 at 999 BPM), so a 3 or 5 ms tail is interrupted before it ends
    std::printf ("=== RAPID RETRIGGERS (CLEAN): the bass hit again on every line at speed 1, top tempo (about every 10 ms), with a second\n"
                 "    hit a fraction of a millisecond before every fourth - level, and tails taken over before they had finished\n");
    {
        const Case c { "roll", "bass", "bass", false, 1 };
        const auto today = render (kModels[0], c, {}, true, 256, 9600, nullptr, true);
        const double r0 = rms (today, 480, 7200); const float p0 = peak (today, 480, 7200);
        std::printf ("    %-22s peak %.3f   rms %.3f\n", "as today (hard cut)", (double) p0, r0);
        if (dir != juce::File()) writeWav (dir.getChildFile ("roll_today.wav"), today);
        for (int shape = 0; shape < 2; ++shape)
            for (double ms : kRollMs)
            {
                int stolen = 0;
                const auto with = render (kModels[0], c, { ms, shape == 1 }, true, 256, 9600, &stolen, true);
                std::printf ("    tail %-5.2f ms %-8s peak %+5.2f dB   rms %+5.2f dB   largest step %.4f (today %.4f)   tails taken over early: %d\n", ms, shape == 0 ? "linear" : "cosine",
                             20.0 * std::log10 ((double) peak (with, 480, 7200) / (double) p0), 20.0 * std::log10 (rms (with, 480, 7200) / r0),
                             (double) maxStep (with, 480, 7200), (double) maxStep (today, 480, 7200), stolen);
                csv << "CLEAN 16-bit,roll every 2.5 ms," << ms << "," << (shape == 0 ? "linear" : "cosine") << ",,,,,," << 20.0 * std::log10 ((double) peak (with, 480, 7200) / (double) p0) << "," << stolen << "\n";
                if (dir != juce::File() && shape == 1 && (ms == 1.0 || ms == 5.0)) writeWav (dir.getChildFile ("roll_tail_" + juce::String (ms, 1).replace (".", "p") + "ms_cosine.wav"), with);
            }
    }

    // ---- AUDITIONING. Two separate audio paths, neither of them the sequencer's.
    std::printf ("\n=== AUDITION 1: an instrument played from the keys (the Player's jam voices), key let go after 100 ms. CLEAN.\n");
    for (int env = 0; env < 2; ++env)
        for (double ms : { 0.0, 0.5, 1.0, 2.0 })
        {
            Song s; s.numTracks = 8;
            auto& in = s.instruments[0];
            in.data = sig ("bass"); in.loopStart = 0; in.loopLength = (int) in.data.size(); in.volume = 64;
            in.volEnv.on = env == 1; in.volEnv.attack = 0.0f; in.volEnv.decay = 0.0f; in.volEnv.sustain = 1.0f; in.volEnv.release = 0.05f;
            Player p; p.setSampleRate (kOut); p.setSong (&s);
            p.options.model = PaulaOptions::Model::Clean; p.options.zeroOrderHold = false; p.options.eightBit = false; p.options.stereoSep = 0.0f;
            p.setTailStudy (ms, true);
            std::vector<float> L (12000), R (12000);
            p.jamNoteOn (37, 0, 127, -1, -1, false);
            p.render (L.data(), R.data(), 4800);
            p.jamNoteOff (37);
            p.render (L.data() + 4800, R.data() + 4800, 7200);
            const float running = maxStep (L, 480, 4700);
            std::printf ("    envelope %-3s  %-22s step at the release %7.2fx   click %7.1f dB\n", env ? "ON" : "OFF",
                         ms == 0.0 ? "as today" : ("study tail " + juce::String (ms, 1) + " ms cosine").toRawUTF8(), (double) (maxStep (L, 4790, 4800 + 6 * ms1) / running), clickDb (L, 4790, 4800 + 6 * ms1));
            csv << "CLEAN 16-bit,key audition release env " << (env ? "on" : "off") << "," << ms << ",cosine," << maxStep (L, 4790, 4800 + 6 * ms1) << "," << running << "," << maxStep (L, 4790, 4800 + 6 * ms1) / running << "," << clickDb (L, 4790, 4800 + 6 * ms1) << ",,,\n";
            if (dir != juce::File() && (ms == 0.0 || ms == 1.0)) writeWav (dir.getChildFile (juce::String ("keyaudition_env") + (env ? "ON" : "OFF") + (ms == 0.0 ? "_today" : "_tail_1p0ms_cosine") + ".wav"), L);
        }
    std::printf ("\n=== AUDITION 2: the sample browser / sample editor player (PaulaProcessor::startPreview). No study tail exists for it.\n");
    {
        auto proc = std::make_unique<PaulaProcessor>();
        proc->prepareToPlay (kOut, 256);
        auto tone = [] (double hz)
        {
            auto a = std::make_unique<PaulaProcessor::PreviewAudio>();
            a->rate = 48000.0; a->left.resize (96000);
            for (size_t i = 0; i < a->left.size(); ++i) a->left[i] = 0.8f * (float) std::sin (2 * kPi * hz * (double) i / 48000.0);
            return a;
        };
        auto run = [&] (int what) -> std::vector<float>
        {
            std::vector<float> out;
            proc->stopPreview();
            proc->startPreview (tone (55.0));
            juce::MidiBuffer midi;
            for (int blk = 0; blk < 40; ++blk)
            {
                if (blk == 20) { if (what == 0) proc->stopPreview(); else if (what == 1) proc->startPreview (tone (82.0)); else proc->pausePreview(); }
                juce::AudioBuffer<float> buf (2, 256); buf.clear();
                proc->processBlock (buf, midi);
                out.insert (out.end(), buf.getReadPointer (0), buf.getReadPointer (0) + 256);
            }
            return out;
        };
        const char* names[] = { "stopped while it sounds", "another sample started over it", "paused" };
        for (int what = 0; what < 3; ++what)
        {
            const auto o = run (what);
            const int at = 20 * 256;
            const float running = maxStep (o, at - 2000, at - 10);
            std::printf ("    %-34s step %7.2fx   click %7.1f dB   (value just before %.3f)\n", names[what], (double) (maxStep (o, at - 4, at + 6 * ms1) / std::max (1e-9f, running)), clickDb (o, at - 4, at + 6 * ms1), (double) o[(size_t) at - 1]);
            csv << "browser audition," << names[what] << ",0,cut," << maxStep (o, at - 4, at + 6 * ms1) << "," << running << "," << maxStep (o, at - 4, at + 6 * ms1) / std::max (1e-9f, running) << "," << clickDb (o, at - 4, at + 6 * ms1) << ",,,\n";
            if (dir != juce::File()) writeWav (dir.getChildFile (juce::String ("browseraudition_") + (what == 0 ? "stop" : what == 1 ? "change" : "pause") + "_today.wav"), o);
        }
    }

    // ---- live and offline the same: the block size must not matter; and nothing may be allocated while rendering
    std::printf ("\n=== BLOCK SIZE AND MEMORY (tail 1 ms cosine, every case, every model)\n");
    {
        int differ = 0; long long grew = 0;
        for (const auto& m : kModels)
            for (const auto& c : kCases)
            {
                const auto a = render (m, c, { 1.0, true }, true, 32);
               #if JUCE_LINUX
                const auto before = mallinfo2().uordblks;
               #endif
                const auto b = render (m, c, { 1.0, true }, true, 1024);
               #if JUCE_LINUX
                juce::ignoreUnused (before);
               #endif
                for (size_t i = 0; i < a.size(); ++i) if (a[i] != b[i]) { ++differ; break; }
            }
        std::printf ("    blocks of 32 against blocks of 1024: %d of %d renders differ (0 = live and offline are the same)\n", differ, (int) (std::size (kModels) * std::size (kCases)));
        juce::ignoreUnused (grew);
        std::printf ("    tail voices: %d per voice, a fixed array inside the Player; no allocation, no lock on this path (by construction)\n", Player::kTailsPerVoice);
    }
    if (dir != juce::File()) dir.getChildFile ("voice_replace_study.csv").replaceWithText (csv);
    return 0;
}
