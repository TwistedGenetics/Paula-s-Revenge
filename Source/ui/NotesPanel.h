// Twisted Tracker - NOTES (Beta 3.1): two notepads over the page.
//   SONG NOTES   (PF-021) notes about this song. Kept in the song: saved with it, back when it is opened. One undo step a visit.
//   FEEDBACK     (PF-022) bugs, requests and suggestions for the developers. Kept on this computer, in one file, whatever
//                song is open - it has nothing to do with the song. COPY ALL puts it on the clipboard; EXPORT writes a
//                copy to the Desktop to send over.
#pragma once

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "Widgets.h"

struct Ui2Test;

namespace prv::ui
{
class NotesPanel : public juce::Component
{
    friend struct ::Ui2Test;
public:
    explicit NotesPanel (PaulaProcessor&);
    ~NotesPanel() override;
    void open (bool feedback);
    void close();
    bool isOpen() const { return isVisible(); }
    bool showingFeedback() const { return feedback; }
    std::function<void (const juce::String&)> onStatus;
    std::function<void()> onClose;      // (the keyboard goes back to the page)
    std::function<void()> onSongChanged;

    // the feedback notes' file: one for the whole app, in the app's data folder (tests point it elsewhere)
    static juce::File feedbackFile();
    static juce::File& feedbackFileOverride() { static juce::File f; return f; }
    static constexpr int kMaxSongNotes = 20000;
    void addFeedbackEntry (const juce::String& kind);   // "BUG", "FEATURE", "GUI": a dated heading at the end, the cursor after it
    juce::File exportFeedback (juce::File folder = {});  // a copy on the Desktop (or `folder`); the file written
    void keep();                                          // what is typed goes where it belongs now

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    PaulaProcessor& proc;
    bool feedback = false, loading = false, undoTaken = false, warned = false;
    juce::TextEditor box;
    PixButton songTab { "SONG NOTES", true }, feedbackTab { "FEEDBACK - ALL SONGS", true }, closeBtn { "CLOSE" };
    PixButton bugBtn { "+ BUG" }, featureBtn { "+ FEATURE" }, guiBtn { "+ GUI" }, copyBtn { "COPY ALL" }, exportBtn { "EXPORT TO DESKTOP" };
    juce::Rectangle<int> hintArea;
    void show (bool fb);
    void status (const juce::String& m) { if (onStatus) onStatus (m); }
    juce::String hint() const;
};
} // namespace prv::ui
