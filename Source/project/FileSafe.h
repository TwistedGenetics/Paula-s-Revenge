// Paula's Revenge - (PW-WP3) files written, compared and put in place safely: used by projects, archives, notes and backups.
// Nothing here runs on the audio thread. Every file written goes to a temporary name, is flushed and read back, and only then takes its
// place in one step; a file that wasn't expected to be there is never replaced.
#pragma once

#include <JuceHeader.h>
#include <functional>

namespace prv
{
using StopFn = std::function<bool()>;   // true: stop now

// SHA-256, a piece at a time
class Sha256
{
public:
    void add (const void* data, size_t n);
    juce::String hex();                 // (ends it) 64 lower-case digits
private:
    void block (const uint8_t*);
    uint32_t h[8] { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
    uint8_t buf[64] {};
    size_t have = 0;
    uint64_t total = 0;
};
juce::String sha256Of (const void* data, size_t n);
juce::String sha256Of (const juce::String& text);                          // (its UTF-8)
juce::String sha256Of (const juce::File&, const StopFn& stop = {});        // "" when it can't be read through, or stopped

// fn on a thread of its own, let go: for looking at a folder that may never answer. Nothing waits for it, so it must own all it touches.
// (not juce::Thread::launch: its thread object can delete itself while the caller is still inside startThread - found by TSan)
// false: the system had no thread to give, and fn was never run
bool letGo (std::function<void()> fn);

namespace filesafe
{
// what is where a file should be. Only `Absent` means there is no such file: a cloud file that isn't on this computer, a folder or
// drive that isn't there and a file that can't be read are never taken for a missing one
enum class Seen { File, Absent, OnlineOnly, FolderGone, Unreadable };
Seen look (const juce::File&);
juce::String seenText (Seen);

// (tests) a planted failure: what = "write", "publish", "exchange", "copy"; true = fail there. "no step": this file system has no
// rename that refuses a name already taken; "claim": called just before that name is claimed without it (the answer isn't used)
std::function<bool (const juce::String& what, const juce::File&)>& faultHook();

bool writeTemp (const juce::File& tmp, const void* data, size_t n, juce::String& why);      // written, flushed, read back
bool putNew (const juce::File& from, const juce::File& to);                                 // false if `to` is there already, or comes there meanwhile: never over anything (files or folders)
juce::File staging (const juce::File& to, const juce::String& what);                        // a hidden name beside `to` that no other job has: ".x.zip.1f0c...9a.part"
bool parseJson (const juce::String& text, juce::var& out);                                  // false: not JSON, or nested deeper than anything of ours (a parser could run out of stack)
bool wholeNumber (const juce::var&, juce::int64& out);                                      // a count of bytes from a file somebody else may have made: a whole number from 0 up
bool addTo (juce::int64& total, juce::int64 n);                                             // false instead of running over
bool replace (const juce::File& tmp, const juce::File& to);                                 // one step, over what is there
// one step: `to` gets tmp's file and tmp gets the one that was there, so what was replaced can be looked at. swapped = false where
// the file system has no such step (then nothing was done)
bool exchange (const juce::File& tmp, const juce::File& to, bool& swapped);
bool writeFile (const juce::File& to, const void* data, size_t n, juce::String& why);       // writeTemp + replace
bool writeText (const juce::File& to, const juce::String& text, juce::String& why);
// a copy under a name that isn't used yet: hashed as it is read, read back and compared
bool copyNew (const juce::File& from, const juce::File& to, juce::String& why, const StopFn& stop = {}, juce::String* sha = nullptr);
juce::File unusedName (const juce::File& wanted);                                           // "x.wav", "x 2.wav", ...
juce::String relativePath (const juce::File& f, const juce::File& folder);                  // with '/', "" when it isn't inside
juce::String unsafeName (const juce::String& path);                                         // why a path in a project or an archive is refused ("" when fine)
juce::String nameKey (const juce::String& path);                                            // two names a file system may take for one have the same key
}
} // namespace prv
