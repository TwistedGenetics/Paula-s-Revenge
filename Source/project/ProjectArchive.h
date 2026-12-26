// Paula's Revenge - (PW-WP3 item 7, R03 - R05) COLLECT ALL & SAVE: a project as one ZIP with a list of every file and its SHA-256, checked by
// opening it again before it is called done. Everything in it - the song, the instruments, the mixdown, the stems - is made from ONE copy of
// the song, taken when it starts. Nothing here runs on the audio thread or the message thread; the song and its files are only read.
#pragma once

#include "Installer.h"
#include "ProjectFolder.h"

namespace prv
{
struct ArchiveChoices   // (WP3-D1)
{
    bool installer = true, mixdown = true, instruments = true, images = true;
    bool stems = false, originals = false, presets = false;
};
struct PluginNeed
{
    juce::String name, maker, format, id, version, usedBy;     // version: the one installed when the archive was made ("" = not installed)
    bool installed = false;
    juce::StringArray controls;                                // its parameters the song automates or modulates
};

struct ArchiveJob
{
    std::shared_ptr<const Song> song;            // the copy it is all made from
    juce::String name;                           // the project's (and the folder's in the ZIP)
    juce::File target;                           // the ZIP: a name that isn't used yet
    juce::File part;                             // where it is written first (archivePart (target)); this job's alone
    Project project;                             // the song's project, if it has one
    std::vector<PluginNeed> plugins;
    ArchiveChoices with;
    Installer installer;
    std::vector<std::pair<juce::String, juce::String>> presets;
    std::map<juce::String, juce::File> chosen;   // files the user picked for assets that couldn't be found
    // renders the song (one WAV, or its stems into a folder beside it); leftOut: what it couldn't play. Empty: no renders here
    std::function<bool (const juce::File& wav, bool stems, juce::String& why, juce::StringArray& leftOut, const std::function<bool (double)>& progress)> render;
    std::function<bool (int step, double part)> progress;   // false: stop. The steps: 0 the song, 1 collecting, 2 rendering, 3 writing, 4 checking
};
struct ArchiveResult
{
    bool ok = false, stopped = false;
    juce::String why;
    juce::File file;
    juce::int64 bytes = 0;
    int files = 0;
    // four different things, never run together:
    bool intact = false;                         // every file read back and matched, and the song in it opened as the same song
    juce::StringArray missing;                   // what the song needs that isn't in it
    juce::StringArray pluginsNeeded, pluginsNotHere;   // others' plug-ins: all of them; those not installed when it was made
    juce::String audio;                          // "" none asked; else what became of the mixdown / stems
    bool audioWhole = true;
    juce::String installer;
    juce::StringArray notes;                     // what was left out otherwise (an original sample that has gone ...)
    bool complete() const { return ok && intact && missing.isEmpty(); }   // every one of Paula's own things is in it
};
juce::int64 archiveEstimate (const ArchiveJob&, const std::vector<AssetReport>&, juce::int64 songBytes);
ArchiveResult makeArchive (const ArchiveJob&);
juce::File archivePart (const juce::File& target);                 // a new name at every call
bool archiveIsBeingMade (const juce::File& part);                 // by any copy of the app that is running
juce::String archiveFolderCheck (const juce::File& folder);        // unfinished archives (".<name>.zip.part") left by a crash: their names, "" none

// ---- the other way
struct ArchiveInfo
{
    juce::String name, song, version, commit, platform, created;
    juce::StringArray missing;
    std::vector<PluginNeed> plugins;
    juce::int64 bytes = 0;                       // unpacked
    int files = 0;
    bool hasInstaller = false, installerVerified = false;
};
bool readArchive (const juce::File& zip, ArchiveInfo&, juce::String& why);
// into a new folder in `parent` (never over anything): unpacked beside it, every file checked against the list, then put in place whole
struct OpenedArchive
{
    bool ok = false; juce::String why; juce::File folder, song; ArchiveInfo info;
    juce::StringArray missing;                   // what the song needs that isn't in the folder (looked for there, not only what the list says)
    bool complete() const { return ok && missing.isEmpty(); }
};
OpenedArchive openArchive (const juce::File& zip, const juce::File& parent, const std::function<bool (double)>& progress = {});
} // namespace prv
