// Paula's Revenge - sample browser that auditions files as you move through them
#pragma once

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "Widgets.h"
#include "Panels.h"
#include "InlineEdit.h"

namespace prv::ui
{
class SampleBrowser : public juce::Component
{
    friend struct ::Ui2Test;   // (tools/gui_audit/ui2_test.cpp: the UI-2 acceptance tests)
public:
    explicit SampleBrowser (PaulaProcessor&);
    ~SampleBrowser() override;

    std::function<void()> onLoaded;   // a sample went into the current instrument
    int drumLane = -1;                // (item 34) >= 0: the sample goes into this lane of the DRUM LAB
    std::function<bool (int lane, const Instrument&, const juce::File&)> onDrumLane;
    int padLayer = -1;                // (v0.85) >= 0: the sample goes into this PAD layer (its SAMPLE wave), not over the instrument
    int breakLayer = -1, breakIns = -1;   // (PW.20) >= 0: the sample goes into this LIVE DRUM LAYER of BREAK LAB's instrument breakIns
    std::function<bool (int slot, int instrument, const Instrument&, const juce::File&)> onBreakLayer;
    std::function<void()> onClose;
    std::function<void (const juce::String&)> onStatus;

    void opened();                    // called each time the browser is shown
    void tick();
    void setDirectory (const juce::File&);
    void selectRow (int row, bool audition);
    bool loadSelected();

    void paint (juce::Graphics&) override;
    void resized() override;
    void layoutPolar();
    void paintPolar (juce::Graphics&);
    void setFilter (const juce::String&);   // SEARCH SAMPLES: the folder's names that hold these words
    juce::Component& searchField() { return search; }   // (tests)
    bool keyPressed (const juce::KeyPress&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    bool keyStateChanged (bool) override;
    void visibilityChanged() override;
    void playFrom (int sample);               // also used by tests
    void playNote (int note);                 // tracker note number, C-3 = original pitch
    int  loadedLength() const { return auditionLength; }
    const juce::File& currentDirectory() const { return dir; }

    // (PW.12, brief s7) favourite folders: as many as wanted, each with a name of its own, in the order they were put in. Remembered on this computer, for every
    // song and for the DRUM LAB's lanes. Only where the folder is: removing one never touches the folder. The four FAV keys' folders were taken over once
    struct Favourite { juce::String name; juce::File folder; bool operator== (const Favourite& o) const { return name == o.name && folder == o.folder; } };
    static std::vector<Favourite> favourites();
    static void setFavourites (const std::vector<Favourite>&);
    bool addFavourite (const juce::File&);                 // (false: it is there already)
    void renameFavourite (int i, const juce::String& name);
    void moveFavourite (int from, int to);
    void removeFavourite (int i);
    void goToFavourite (int i);
    void showFavourites (bool);
    bool favouritesShown() const { return favsOpen; }
    PixList& favouriteList() { return favList; }           // (tests)

private:
    PaulaProcessor& proc;
    juce::File dir;
    struct Entry { juce::File file; bool isDir; juce::String label; };
    std::vector<Entry> entries;
    juce::TextEditor search;
    juce::String filter;
    juce::Rectangle<float> filesBox;
    static juce::String sizeText (const juce::File&);
    int selected = 0;

    PixList list;
    PixButton upBtn { juce::String::charToString ((juce::juce_wchar) 3) + " UP" }, homeBtn { "HOME" }, musicBtn { "MUSIC" }, desktopBtn { "DESKTOP" },
              downloadsBtn { "DOWNLOADS" }, docsBtn { "DOCUMENTS" }, volumesBtn { "DRIVES" }, finderBtn { "FINDER..." };
    PixButton favsBtn { "FAVOURITES", true }, favAdd { "+ THIS FOLDER" };
    PixList favList;
    std::vector<Favourite> favs;
    bool favsOpen = true;
    juce::Rectangle<float> favsBox;
    std::unique_ptr<juce::TextEditor> favName;
    void updateFavourites();
    void favouriteMenu (int i);
    void startRename (int i);
    PixButton playBtn { "PLAY" }, stopBtn { "STOP" }, autoBtn { "AUTO PLAY", true },
              loadBtn { "LOAD INTO 01" }, cancelBtn { "CLOSE" };
    PixSlider volSlider { "VOL" };

    juce::Rectangle<float> pathArea, infoArea, waveArea;
    juce::String info;
    std::vector<std::pair<float, float>> peaks;   // min/max per column of the auditioned file
    int auditionLength = 0;
    bool auditioning = false;
    juce::File auditionFile;
    std::unique_ptr<juce::FileChooser> chooser;

    void audition (const juce::File&, bool playNow);
    void stopAudition();
    int  noteForKey (const juce::KeyPress&) const;
    std::map<int, int> heldKeys;
    double auditionRate = 44100.0;
    void updateLoadLabel();
    static bool isAudioFile (const juce::File&);
};
} // namespace prv::ui
