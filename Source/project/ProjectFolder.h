// Paula's Revenge - (PW-WP3 items 6, 46, 47) a PROJECT: an ordinary folder with a song, its Song Notes.md, Project.json, what the song needs
// and doesn't hold (Assets) and its last saves (Versions). It can be moved, renamed, synced or zipped as a whole: every path in it is
// relative. The song in it is an ordinary song; without Project.json it opens as one. No song-file format is changed.
#pragma once

#include "FileSafe.h"
#include "NotesSync.h"
#include "ProjectAssets.h"

namespace prv
{
struct Project
{
    static constexpr const char* kFileName = "Project.json";
    static constexpr int kFormat = 1;
    static constexpr int kKeepSaves = 5;          // (WP3-D2)
    static constexpr int kOldNotes = 60;          // hashes of earlier saved notes

    juce::File folder;
    juce::String id;                              // this project's own (a copy opened from an archive gets a new one)
    juce::String song;                            // the song's file name in the folder
    juce::String openedFrom;                      // the project ID of the archive it came out of
    bool keepSaves = true, offerPreview = false;
    bool notesFile = true;                        // false: the user chose to keep the notes in the song alone
    bool notesMade = false;                       // a Song Notes.md has been written here
    juce::StringArray oldNotes;                   // hashes, newest last
    juce::String notesInStep;                     // the hash the song and the file last had in common ("" = not known)
    std::vector<Asset> assets;
    juce::var extra;                              // anything a later version put there: kept

    bool valid() const { return folder != juce::File() && id.isNotEmpty(); }
    juce::File songFile() const { return folder.getChildFile (song); }
    juce::File notesFilePath() const { return folder.getChildFile (notes::kFileName); }

    enum class Read { Ok, None, NotHere, Damaged, Newer };
    static Read read (const juce::File& folder, Project&);
    static Read ofSong (const juce::File& songFile, Project&);   // the project a song is the song of (None: an ordinary song)
    // written with what another computer may have added since (earlier notes, assets) kept
    bool write (juce::String& why);
    void rememberNotes (const juce::String& hash);
    juce::String toJson() const;
    bool fromJson (const juce::String&);
};

// MAKE THIS SONG A PROJECT: a new folder "<name>" in `parent`, made beside it under a temporary name and put in place whole. `original`: the
// song's saved file, copied byte for byte when it is what is open (else the song is written). Neither it nor anything else is changed.
struct MakeProject
{
    std::shared_ptr<const Song> song;
    juce::File original;                           // (may be none)
    juce::File parent;
    juce::String name;
    bool keepSaves = true, offerPreview = false;
    std::map<juce::String, juce::File> chosen;     // files the user picked for assets that couldn't be found
};
struct MadeProject { bool ok = false; Project project; juce::String why; std::vector<AssetReport> assets; juce::StringArray notCollected; };
MadeProject makeProject (const MakeProject&, const StopFn& stop = {});

// ---- what goes with a SAVE of a project's song (on the save's own thread, after / before the song is written)
struct SaveExtras
{
    Project project;
    juce::String notesNow, notesBefore;            // the notes being saved, and those in the file being replaced
    notes::State notesState = notes::State::InStep;   // what was done with Song Notes.md - for the status line and the NOTES page
    juce::StringArray said;                        // short sentences for the status line
    juce::File backupFolder;                       // BACKUPS (none: off)
    std::map<juce::String, juce::File> chosen;     // files the user picked for assets that couldn't be found
};
void beforeSongSave (SaveExtras&);                 // the journal
void afterSongSave (SaveExtras&, const Song&, const juce::File& savedFile, const StopFn& stop = {});   // assets, notes, Project.json, Versions, BACKUPS

// a verified copy of a saved song in `dir`, and all but the newest `keep` of the copies made this way for this song taken out. Only files
// with exactly this kind of name are ever removed
bool keepSave (const juce::File& saved, const juce::File& dir, const juce::String& songName, int keep, juce::String& why);
juce::Array<juce::File> keptSaves (const juce::File& dir, const juce::String& songName);   // newest first

// a project just opened: Song Notes.md against the notes in the song. TakeTheirs: `notes` is what to show, the song's own kept in Versions
struct OpenedNotes { notes::State state = notes::State::InStep; notes::File file; juce::String text; bool finishedSave = false, baseKnown = true; };
OpenedNotes notesOnOpen (Project&, const juce::String& inSong);
} // namespace prv
