// Paula's Revenge - (PW-WP3 item 47, R01) a project's Song Notes.md: the notes as a file that can be edited anywhere (a phone, a cloud
// folder), kept in step with the notes in the song. The song's own copy, as last saved, is what both sides started from; what to do is
// decided by contents, never by dates. A cloud folder is only a folder: nothing here locks it, and songs are never merged - only notes.
#pragma once

#include "FileSafe.h"

namespace prv::notes
{
constexpr int kMaxBytes = 20000;                         // what a song holds (v39): bytes of UTF-8, not letters
constexpr juce::int64 kMaxFile = 1 << 20;                // a larger file isn't read at all
constexpr const char* kFileName = "Song Notes.md";

juce::String norm (const juce::String&);                 // line ends and a byte-order mark made alike; blank lines at the end left out
juce::String hashOf (const juce::String&);               // of the text so normalised
inline bool fits (const juce::String& t) { return t.getNumBytesAsUTF8() <= (size_t) kMaxBytes; }
juce::String cut (const juce::String&, int bytes = kMaxBytes);   // at most so many bytes, never inside a letter

struct File
{
    filesafe::Seen seen = filesafe::Seen::Absent;
    juce::String text, hash;                             // (seen == File: what it holds)
    bool tooLong = false;                                // whole, but more than a song can hold
    bool readable() const { return seen == filesafe::Seen::File && ! tooLong; }
    juce::String why;                                    // why it can't be used
};
File read (const juce::File&);                           // (reads it: not on the message thread for a cloud folder)

enum class State
{
    InStep,      // the same here and there
    WriteOurs,   // the file still holds what was last saved: the app's notes go into it
    Create,      // no notes file was ever made here: one is made (never over anything)
    TakeTheirs,  // only the file changed
    Ask,         // both changed
    Stale,       // the file is an earlier saved version (still syncing?): neither taken nor written over
    Emptied,     // the file was emptied outside: said, not taken by itself
    Gone,        // there was a file and it isn't there now (deleted, renamed, not synced yet): said, not made again by itself
    Wait         // it can't be read (not on this computer yet, no drive, damaged, too long): left alone
};
// base: the notes in the song as last saved. app: the notes now. older: hashes of notes saved earlier (on any computer)
State decide (const juce::String& base, const juce::String& app, const File&, const juce::StringArray& older, bool madeBefore);

struct Merged { juce::String text; int both = 0; bool coarse = false; };   // both: places both had changed (both versions kept); coarse: too long to compare line by line
Merged merge (const juce::String& base, const juce::String& mine, const juce::String& theirs);
juce::String common (const juce::String& a, const juce::String& b);   // the lines both have, in order: what to merge from when the last common version isn't known

// What is being saved, on this computer's own disk (never in the cloud folder), written before the song so that a stop between the song,
// the notes and Project.json can be put right: the file is then known to be an unfinished save, not someone's edit
struct Journal { juce::String project, before, now; bool valid() const { return project.isNotEmpty() && now.isNotEmpty(); } };
juce::File& journalFolder();                             // (tests point it elsewhere)
bool writeJournal (const Journal&);
Journal readJournal (const juce::String& project);
void clearJournal (const juce::String& project);

// The app's notes into the file. `expected`: the hash the file had when it was decided ("" = there was none). It is looked at again just
// before, and what was replaced is looked at once more after: an edit that came in between is put back and nothing is lost.
enum class Commit { Written, Changed, Failed };
Commit commit (const juce::File& file, const juce::String& text, const juce::String& expected, juce::String& why);
// a copy of notes that are about to be replaced, in the project's Versions folder
bool keepCopy (const juce::File& projectFolder, const juce::String& what, const juce::String& text);
// other copies beside it that a cloud service or a computer made ("Song Notes (conflicted copy ...).md", "Song Notes 2.md")
juce::Array<juce::File> conflictCopies (const juce::File& projectFolder);
} // namespace prv::notes
