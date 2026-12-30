// Paula's Revenge - (PF-020) EXPORT MP3: the files LAME makes, read back and decoded; and what goes wrong
#include <JuceHeader.h>
#include "../Source/Mp3Export.h"
#include "../Source/project/FileSafe.h"
#define MINIMP3_FLOAT_OUTPUT   // (as Radio.cpp builds it)
#include "../third_party/minimp3/minimp3.h"
#include <cstdio>
#include <vector>
using namespace prv;
static int failed = 0, checks = 0;
static void check (bool ok, const juce::String& what) { ++checks; if (! ok) ++failed; std::printf ("%s %s\n", ok ? "PASS" : "FAIL", what.toRawUTF8()); }
static bool wav (const juce::File& f, int hz, int n)
{
    juce::AudioBuffer<float> b (2, n); for (int i = 0; i < n; ++i) { b.setSample (0, i, 0.5f * (float) std::sin (i * 2 * juce::MathConstants<double>::pi * 1000 / hz)); b.setSample (1, i, 0.25f * (float) std::sin (i * 2 * juce::MathConstants<double>::pi * 3000 / hz)); }
    f.deleteFile(); juce::WavAudioFormat w; auto s = std::make_unique<juce::FileOutputStream> (f); std::unique_ptr<juce::AudioFormatWriter> o (w.createWriterFor (s.get(), hz, 2, 24, {}, 0)); if (o == nullptr) return false; s.release(); return o->writeFromAudioSampleBuffer (b, 0, n);
}
static std::vector<float> sound (const juce::MemoryBlock& b, int ch)
{
    const auto* d = static_cast<const uint8_t*> (b.getData()); size_t n = b.getSize(), at = 0; if (memcmp (d, "ID3", 3) == 0) at = 10 + ((size_t) d[6] << 21 | (size_t) d[7] << 14 | (size_t) d[8] << 7 | d[9]);
    auto m = std::make_unique<mp3dec_t>(); mp3dec_init (m.get()); std::vector<float> o; mp3d_sample_t pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
    while (at < n) { mp3dec_frame_info_t f {}; const int s = mp3dec_decode_frame (m.get(), d + at, (int) std::min (n - at, (size_t) 16384), pcm, &f); if (f.frame_bytes <= 0) break; at += (size_t) f.frame_bytes; for (int i = 0; i < s; ++i) o.push_back ((float) pcm[i * f.channels + ch] / (sizeof (mp3d_sample_t) == 2 ? 32768.0f : 1.0f)); }
    return o;
}
static double tone (const std::vector<float>& x, double f, int hz) { double a = 0, b = 0; const size_t from = 8000, n = 40000; for (size_t i = from; i < from + n && i < x.size(); ++i) { const double w = i * 2 * juce::MathConstants<double>::pi * f / hz; a += x[i] * std::sin (w); b += x[i] * std::cos (w); } return 2 * std::sqrt (a * a + b * b) / (double) n; }
int main()
{
    mp3::programHook() = [] { return juce::File (PRV_LAME_PATH); };
    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("mp3 test \xc3\xa9", ""); dir.createDirectory(); const auto go = [] (double) { return true; };
    auto leftovers = [&] { return dir.findChildFiles (juce::File::findFiles, false, "*rendering*").size(); };
    const juce::String title = juce::CharPointer_UTF8 ("J\xc3\xbcngle \"massive\" \xe3\x83\x89\xe3\x83\xa9\xe3\x83\xa0 '; rm -rf"); juce::String e; const auto in = dir.getChildFile ("song in.wav");
    for (int hz : { 44100, 48000 }) for (const auto& q : mp3::qualities)
    {
        const int n = hz * 2 + 123; const auto to = dir.getChildFile ("out " + juce::String (hz) + " " + q.tag + ".mp3"); if (! wav (in, hz, n)) { check (false, "the test's own WAV"); continue; } double last = 0; bool back = false;
        const bool made = mp3::encode (in, to, q, { title, 170, "Twisted Tracker test, LAME 4.1" }, [&] (double p) { back = back || p < last; last = p; return true; }, e);
        juce::MemoryBlock b; to.loadFileAsData (b); const auto i = mp3::read (b); const auto L = sound (b, 0), R = sound (b, 1); const double l = tone (L, 1000, hz), r = tone (R, 3000, hz), cross = tone (L, 3000, hz);
        const double lvl = q.kbps == 192 ? 0.97 : q.kbps == 128 ? 0.95 : 1.0;   // (LAME's own room against clipping at the low bitrates: 0.3 and 0.4 dB)
        juce::MemoryOutputStream want; { const auto u = title.toUTF16(); for (auto* p = u.getAddress(); *p != 0; ++p) want.writeShort ((short) *p); } const bool named = b.getSize() > 400 && memmem (b.getData(), 400, want.getData(), want.getDataSize()) != nullptr && memmem (b.getData(), 400, "170", 3) != nullptr;
        const bool ok = made && i.ok && i.hz == hz && i.channels == 2 && (q.kbps == 0 || (i.minKbps == q.kbps && i.maxKbps == q.kbps)) && i.samples >= n && i.samples < n + 6000 && std::abs (l / lvl - 0.5) < 0.01 && std::abs (r / lvl - 0.25) < 0.01 && cross < 0.005 && named && last == 1.0 && ! back;
        check (ok, juce::String (q.tag) + " at " + juce::String (hz) + ": " + juce::String (i.minKbps) + "-" + juce::String (i.maxKbps) + " kbps, " + juce::String (i.frames) + " frames, left " + juce::String (l, 4) + ", right " + juce::String (r, 4) + (named ? "" : ", NO NAME") + (made ? "" : ", " + e));
    }
    check (mp3::qualities[0].kbps == 320 && mp3::rateFor (96000) == 48000 && mp3::rateFor (88200) == 44100 && mp3::rateFor (192000) == 48000 && mp3::rateFor (176400) == 44100 && mp3::rateFor (44100) == 44100 && mp3::rateFor (48000) == 48000 && mp3::rateFor (0) == 48000, "320 comes first; the rates an MP3 can have");
    // what goes wrong: said, the file that was there as it was, nothing left behind
    wav (in, 48000, 48000 * 30); const auto to = dir.getChildFile ("kept.mp3"); auto keeps = [&] (const char* what, const juce::File& from, const std::function<bool (double)>& step, const char* says) { to.replaceWithText ("the old one"); e.clear(); const bool made = mp3::encode (from, to, mp3::qualities[0], {}, step, e); check (! made && e.contains (says) && to.loadFileAsString() == "the old one" && leftovers() == 0, juce::String (what) + ": " + e); };
    { const auto t = juce::Time::getMillisecondCounter(); keeps ("STOP while it is made", in, [] (double p) { return p < 0.05; }, "STOPPED"); check (juce::Time::getMillisecondCounter() - t < 5000, "STOP is soon"); }
    keeps ("a WAV that isn't there", dir.getChildFile ("no.wav"), go, "WAV"); { const auto junk = dir.getChildFile ("junk.wav"); junk.replaceWithText (juce::String::repeatedString ("junk", 3000)); keeps ("a WAV that isn't one", junk, go, "WAV"); }
    mp3::programHook() = [&] { return dir.getChildFile ("not there"); }; keeps ("no encoder", in, go, "ISN'T IN THIS COPY"); mp3::programHook() = [&] { return in; }; keeps ("an encoder that can't start", in, go, "DIDN'T START");
    auto script = [&] (const char* text) { const auto s = dir.getChildFile ("fake"); s.replaceWithText (text, false, false, "\n"); s.setExecutePermission (true); mp3::programHook() = [s] { return s; }; };
    script ("#!/bin/sh\necho 'No room for it' >&2\nexit 3\n"); keeps ("an encoder that gives up", in, go, "NO ROOM FOR IT"); script ("#!/bin/sh\nfor a; do o=\"$a\"; done\necho nothing > \"$o\"\n"); keeps ("an encoder that writes rubbish", in, go, "WRONG"); script ("#!/bin/sh\nkill -9 $$\n"); keeps ("an encoder the system ends", in, go, "SIGNAL 9"); script ("#!/bin/sh\nexit 0\n"); keeps ("an encoder that writes nothing", in, go, "MP3");
    mp3::programHook() = [] { return juce::File (PRV_LAME_PATH); }; filesafe::faultHook() = [] (const juce::String& w, const juce::File&) { return w == "publish"; }; keeps ("a disk that refuses the last step", in, go, "IN PLACE"); filesafe::faultHook() = {};
    { const auto nowhere = dir.getChildFile ("gone").getChildFile ("x.mp3"); const bool made = mp3::encode (in, nowhere, mp3::qualities[0], {}, go, e); check (! made && e.contains ("COULDN'T WRITE"), "a folder that isn't there: " + e); }
    dir.deleteRecursively(); std::printf ("%d / %d PASSED\n", checks - failed, checks); return failed == 0 ? 0 : 1;
}
