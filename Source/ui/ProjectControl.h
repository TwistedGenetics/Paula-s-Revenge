// Twisted Tracker - (PW-WP3) the open song's project: what it is, its Song Notes.md, what it needs, and the window's STORAGE page and dialogues.
// Everything that reads or writes a file goes to a worker; the message thread takes the copy of the song and shows what came of it.
#pragma once

#include "../PluginProcessor.h"
#include "RenderJob.h"
#include "Sheet.h"
#include "StoragePage.h"

class PaulaEditor;
struct Ui2Test;

namespace prv::ui
{
class ProjectControl : public StorageHost
{
    friend struct ::Ui2Test;
public:
    ProjectControl (PaulaEditor&, PaulaProcessor&);
    ~ProjectControl() override;

    // ---- a song being opened: read with it, on any thread
    struct Opened
    {
        Project project;
        Project::Read read = Project::Read::None;
        std::vector<AssetReport> assets;
        OpenedNotes notes;
        juce::String savedNotes;                               // the notes in the song's own file
        juce::String driveId;                                  // the external drive it is on
        juce::StringArray said;
    };
    // `recovered`: what is being opened is an autosave of `song`, so the notes in the file on the disk are looked at too
    static std::shared_ptr<Opened> readWith (const juce::File& song, const Song&, bool recovered = false);
    void goingIn (const std::shared_ptr<Opened>&);             // (message thread) before the song goes in: its assets are looked up from now on
    juce::StringArray isIn (const std::shared_ptr<Opened>&);   // ... and after: the outside notes shown, what to say
    void closed();                                             // no project (a new song, a module)

    // ---- SAVE
    std::shared_ptr<SaveExtras> extrasFor (const juce::File& target);
    juce::String saved (const juce::File&, const std::shared_ptr<SaveExtras>&);   // what to say about it
    juce::String notThere (const juce::File& song) const;      // "" or what isn't there: a drive's or a folder's name
    void askNotThere (const juce::File& song);

    void tick();                                               // the window's timer
    void startUp();                                            // the app only: an archive a crash left unfinished; the presets' copies
    static void useInstrumentPlace();                          // INSTRUMENTS as set, if it is there
    bool isProject() const { return proj.valid(); }
    void askFile (const juce::String& title, const juce::File& start, const juce::String& pattern, std::function<void (juce::File)> done) { chooseFile (title, start, pattern, std::move (done)); }
    Project& current() { return proj; }
    notes::State notesState() const { return state; }
    void showLink();                                           // the NOTES page's strip
    void placeChanged (storage::Place);

    // ---- StorageHost
    const Project& project() const override { return proj; }
    juce::String projectName() const override;
    juce::Array<std::pair<juce::String, juce::File>> cloudFolders() const override;
    void makeProjectIn (const juce::File& parent) override;
    void projectOptions (bool keepSaves, bool offerPreview) override;
    void showNotes() override;
    void askCollect() override;
    void collect() override;
    void chooseInstaller() override;
    void findAsset (const AssetNeed&) override;
    void pickFolder (const juce::String& title, const juce::File& start, std::function<void (juce::File)>) override;
    void lookAtNeeds (std::function<void()> done) override;

    void openArchiveAsk();                                     // the menu's OPEN PROJECT ARCHIVE...
    void openArchiveFile (const juce::File&);
    void useInstaller (const juce::File&, bool evenUnverified);
    void pickedAsset (const AssetNeed&, const juce::File&);    // (FIND IT...'s file: compared, then asked about)
    bool collecting() const { return job != nullptr; }
    int collectStep() const;                                   // 0 .. 4, -1 none
    // (PF-020) EXPORT MP3: the song as it is now, once through from the master bus (MONITOR isn't in it), made into an MP3 while the work goes on
    void makeMp3 (const juce::File& to, int quality, bool anyway = false);
    // (PW.14 review, NEW-106) an export that wouldn't be the whole song: what is missing, one by one; SHOW ME (the first instrument with something missing), EXPORT ANYWAY, or nothing
    void askIncomplete (const juce::String& what, const std::vector<juce::String>& without, const std::vector<int>& whose, std::function<void()> anyway);
    bool makingMp3() const { return mp3Job != nullptr; }
    void showMp3Again() { mp3Hidden = false; showMp3(); }
    void stopMp3();
    void stopCollect();
    void previewAsk();
    void makePreview (bool anyway);

    StoragePage page;
    Sheet sheet;
    std::function<void (juce::File&)> testPicker;              // (tests: answers every file window)
    ArchiveResult lastResult;                                  // (tests)
    static double watchEvery;                                  // ms between looks at Song Notes.md (tests: shorter)

private:
    PaulaEditor& ed;
    PaulaProcessor& proc;
    Project proj;
    juce::String base;                                         // the notes the song and the file last had in common, as far as known
    bool baseKnown = true;
    notes::File file;
    notes::State state = notes::State::InStep;
    juce::File conflictFile;                                   // another copy a cloud service made
    juce::String conflictText;
    juce::StringArray conflictsSeen;                           // (hashes of those answered)
    uint64_t lookedAt = 0;
    juce::String driveId;
    AssetMap map;
    juce::ThreadPool pool { 1 };
    std::atomic<bool> watching { false };
    double lastWatch = 0, lastPresets = 0;
    juce::String presetsSeen;
    int openNumber = 0;                                        // (a worker's answer for a song that has gone is dropped)
    std::unique_ptr<juce::FileChooser> chooser;
    struct CollectJob;
    std::unique_ptr<CollectJob> job;
    struct PreviewJob;
    std::unique_ptr<PreviewJob> preview;
    struct Mp3Job;
    std::unique_ptr<Mp3Job> mp3Job;
    bool mp3Hidden = false;
    double mp3Shown = -1;
    void showMp3();
    void tickMp3();
    std::shared_ptr<std::atomic<bool>> opening;                // (an archive being unpacked: true = stop)
    std::shared_ptr<std::atomic<double>> openingPart;
    bool jobHidden = false;
    double shownPart = -1;
    juce::WeakReference<ProjectControl>::Master masterReference;
    friend class juce::WeakReference<ProjectControl>;

    void say (const juce::String&);
    void later (std::function<void()> work, std::function<void()> then);   // work on the pool, then on the message thread
    void setNotes (const juce::String&, const juce::String& why);
    void reload (const AssetNeed&);
    Sheet::Content collectContent();
    void archiveOpened (const OpenedArchive&, bool loaded);
    void look();                                               // decides again from `file`
    void takeOutside();
    void compareNotes (const juce::String& other, bool isConflictCopy);
    void settle (const juce::String& result, const juce::String& other, bool isConflictCopy);
    void watch();
    void finishCollect();
    void showProgress();
    std::vector<PluginNeed> pluginNeeds() const;
    void chooseFile (const juce::String& title, const juce::File& start, const juce::String& pattern, std::function<void (juce::File)>);
    void useMap (const std::vector<AssetReport>&);
    juce::File projectsFolder() const;
};
} // namespace prv::ui
