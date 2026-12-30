// Paula's Revenge - (PF-020, owner 30 Dec 2026) EXPORT MP3: a WAV of the song made into an MP3 by LAME 4.1, a program of its own inside the app
// (Contents/Helpers/lame; third_party/lame has its licence and whole source). Never linked in: started with a list of arguments, watched, stopped by CANCEL.
#pragma once
#include <functional>
#include <juce_core/juce_core.h>

namespace prv::mp3
{
struct Quality { int kbps; const char* name; const char* tag; };   // (kbps 0: VBR V0)
constexpr Quality qualities[] = { { 320, "320 KBPS (THE BEST; THE USUAL CHOICE)", "320 KBPS" }, { 256, "256 KBPS", "256 KBPS" }, { 192, "192 KBPS", "192 KBPS" }, { 128, "128 KBPS (THE SMALLEST)", "128 KBPS" },
                                  { 0, "VBR, HIGH QUALITY (V0: AS MANY BITS AS EACH MOMENT NEEDS, ABOUT 245 KBPS)", "VBR V0" } };
constexpr int kQualities = 5;
juce::File program();                       // LAME in this app; a file that doesn't exist: not in it
std::function<juce::File()>& programHook();   // (tests)
double rateFor (double deviceRate);         // MP3 stops at 48 kHz: 96 -> 48, 88.2 -> 44.1; 44.1 and 48 as they are
struct Tags { juce::String title; int bpm = 0; juce::String madeWith; };
// wav -> to: encoded beside nothing of the user's (the system's temporary folder), its frames read back (rate, stereo, bitrate, length), then put over `to` in one rename.
// false: why it wasn't made ("STOPPED" when progress said no); a file that was there stays as it was
bool encode (const juce::File& wav, const juce::File& to, const Quality&, const Tags&, const std::function<bool (double)>& progress, juce::String& error);
// what a finished file holds, from its own frames (tests, and encode's check)
struct Info { bool ok = false; int hz = 0, channels = 0, minKbps = 0, maxKbps = 0, frames = 0; juce::int64 samples = 0; };
Info read (const juce::MemoryBlock&);
}
