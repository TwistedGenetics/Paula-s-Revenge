// Twisted Tracker - (PW-WP3; items 6, 7, 47) the STORAGE page: LOCATIONS (where new files go), PROJECT FOLDER and ARCHIVE (what COLLECT ALL &
// SAVE puts in, and what is missing). The approved prototype's pages. Folders and drives are looked at on a worker: a drive that takes its
// time never holds the window or the sound.
#pragma once

#include "Board.h"
#include "../project/ProjectArchive.h"
#include "../project/StorageLocations.h"

namespace prv::ui
{
struct StorageHost   // what the page asks of the window (EditorProject.cpp)
{
    virtual ~StorageHost() = default;
    virtual const Project& project() const = 0;                       // (not valid: an ordinary song)
    virtual juce::String projectName() const = 0;
    virtual juce::Array<std::pair<juce::String, juce::File>> cloudFolders() const = 0;   // found on this computer
    virtual void makeProjectIn (const juce::File& parent) = 0;
    virtual void projectOptions (bool keepSaves, bool offerPreview) = 0;
    virtual void showNotes() = 0;
    virtual void askCollect() = 0;                                    // the dialogue
    virtual void collect() = 0;                                       // straight away, with the choices below
    virtual void chooseInstaller() = 0;
    virtual void findAsset (const AssetNeed&) = 0;                    // FIND IT...
    virtual void pickFolder (const juce::String& title, const juce::File& start, std::function<void (juce::File)>) = 0;
    virtual void lookAtNeeds (std::function<void()> done) = 0;         // assets, plug-ins, sizes: worked out again on the worker
    ArchiveChoices choices;
    std::map<juce::String, juce::File> chosenAssets;
    std::vector<AssetReport> assets;
    std::vector<PluginNeed> plugins;
    juce::int64 songBytes = 0, originalsBytes = 0, imagesBytes = 0, mixBytes = 0, stemsBytes = 0;
    bool looked = false, keepSaves = true, offerPreview = false;
    Installer installer;
    juce::String archiveName;
    int missingAssets() const { int n = 0; for (const auto& a : assets) n += a.local == juce::File() && chosenAssets.count (a.need.id) == 0; return n; }
    juce::int64 estimate() const;
};

class StoragePage : public juce::Component
{
public:
    enum class Tab { Locations, Project, Archive, Check };
    explicit StoragePage (StorageHost&);
    void open (Tab);
    Tab tab() const { return now; }
    void refresh();                               // built again from what is known
    void lookAgain();                             // folders and drives, on the worker
    std::function<void()> onClose;
    std::function<void (const juce::String&)> onStatus;
    std::function<void (storage::Place)> onPlaceChanged;
    const Board& shown() const { return board; }  // (tests)
    void change (storage::Place, const juce::File&);   // CHANGE..., with the folder picked (tests too)
    int placeIndex() const { return (int) projectPlace; }
    void paint (juce::Graphics&) override;
    void resized() override { refresh(); }
    bool keyPressed (const juce::KeyPress&) override;
    bool looking() const { return busy.load(); }
private:
    StorageHost& host;
    Board board;
    Tab now = Tab::Locations;
    std::map<storage::Place, storage::Status> states;
    std::atomic<bool> busy { false };
    int projectPlace = 0;                         // 0 this computer, then the cloud folders found, -1 another folder
    juce::File otherFolder;
    juce::String title;
    juce::Rectangle<float> titleArea;
    juce::Rectangle<float> header();
    void locations (juce::Rectangle<float>);
    void projectTab (juce::Rectangle<float>);
    void archive (juce::Rectangle<float>);
    void check (juce::Rectangle<float>);
    void say (const juce::String& s) { if (onStatus) onStatus (s); }
};
} // namespace prv::ui
