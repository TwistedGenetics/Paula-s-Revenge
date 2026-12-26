// Twisted Tracker - NOTES (Beta 3.1): two notepads over the page.
//   SONG NOTES       (PF-021) notes about this song. Kept in the song: saved with it, back when it is opened. One undo step a visit.
//   BUGS & REQUESTS  (PF-022; Production Workflow item 45, PW12) bugs, requests and suggestions for the developers. Kept on this computer,
//                    in one file, whatever song is open - it has nothing to do with the song. + BUG / + FEATURE / + GUI start a numbered
//                    entry (under a session line when the build, computer, skin or song changed); ADD IMAGE, a dropped file, a pasted
//                    screenshot (Cmd / Ctrl+V) or CAPTURE (this window) attach an image to the entry the cursor is in - the images are
//                    files beside the notebook (FeedbackStore), shown at the right with VIEW / REMOVE. COPY ALL puts the text on the
//                    clipboard; EXPORT TEXT writes a copy to the Desktop; EXPORT FEEDBACK ZIP the text, its metadata and the images,
//                    read back before it says it's done. Nothing is sent anywhere.
#pragma once

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "Widgets.h"
#include "FeedbackStore.h"
#include "Board.h"

struct Ui2Test;

namespace prv::ui
{
class NotesPanel : public juce::Component, public juce::FileDragAndDropTarget, private juce::KeyListener, private juce::Timer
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
    static constexpr int kMaxSongNotes = 20000;          // (bytes of UTF-8: what the song file holds - PW-WP3; it was counted in letters, and a
                                                         // longer text with accents or symbols lost its end when it was saved)
    // (PW-WP3 item 47) a project's Song Notes.md: how the notes here and the file stand (the window works it out; "" text: an ordinary song)
    struct Link { juce::String text, detail; bool warn = false; juce::String key1, key2; std::function<void()> fn1, fn2; bool main1 = false; bool operator== (const Link& o) const { return text == o.text && detail == o.detail && warn == o.warn && key1 == o.key1 && key2 == o.key2; } };
    void setLink (const Link&);
    const Link& shownLink() const { return link; }
    // both copies side by side, the lines only one of them has marked; join / here / outside: what the keys do
    struct Compare { juce::String here, outside, base, note; std::function<void()> join, useHere, useOutside; bool canJoin = true; };
    void setCompare (std::shared_ptr<Compare>);
    bool comparing() const { return compare != nullptr; }
    void songNotesReplaced();                             // the song's notes were changed by the window: shown again
    juce::TextEditor& textBox() { return box; }            // (tests)
    const Board& linkBoard() const { return board; }      // (tests)
    void addFeedbackEntry (const juce::String& kind);   // "BUG", "FEATURE", "GUI": a numbered entry at the end, the cursor at its title
    juce::File exportFeedback (juce::File folder = {});  // the text: a copy on the Desktop (or `folder`); the file written
    juce::File exportZip (juce::File folder = {});       // EXPORT FEEDBACK ZIP (Desktop, or `folder`); the ZIP, read back - or none, said why
    void keep();                                          // what is typed goes where it belongs now
    // (item 45) images for the entry the cursor is in (none yet: a new BUG for it). true: attached; false: said why
    bool attachImageFile (const juce::File&);
    bool attachImageData (const juce::MemoryBlock&, const juce::String& what);
    bool pasteImage();                                    // an image on the clipboard (Cmd / Ctrl+V when there is no text there)
    bool capture();                                       // this window, behind the notebook
    bool removeImage (const juce::String& stored);        // out of its entry; its file into Feedback Images/Removed
    void viewImage (const juce::String& stored);          // full size over the notebook (a click or Esc closes it)
    bool viewingImage() const;
    const feedback::Entry* currentEntry();                // the entry the cursor is in (else the last one)
    juce::StringArray currentImages();                    // its images (tests)
    juce::String feedbackTabText() const { return feedbackTab.getButtonText(); }

    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int, int) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { dragOver = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dragOver = false; repaint(); }
    void mouseDown (const juce::MouseEvent&) override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    Board board { *this };
    Link link;
    std::shared_ptr<Compare> compare;
    juce::TextEditor cmpBox[2];
    PaulaProcessor& proc;
    bool feedback = false, loading = false, undoTaken = false, warned = false;
    juce::TextEditor box;
    juce::Rectangle<float> titleArea;   // (PW.7, POLAR)
    PixButton songTab { "SONG NOTES", true }, feedbackTab { "BUGS & REQUESTS", true }, closeBtn { "CLOSE" };
    PixButton bugBtn { "+ BUG" }, featureBtn { "+ FEATURE" }, guiBtn { "+ GUI" }, copyBtn { "COPY ALL" }, exportBtn { "EXPORT TEXT" };
    PixButton imageBtn { "ADD IMAGE" }, captureBtn { "CAPTURE" }, zipBtn { "EXPORT FEEDBACK ZIP" };
    juce::Rectangle<int> hintArea, stripArea;
    struct Row { juce::String stored; juce::Rectangle<int> thumb, view, remove; };
    std::vector<Row> rows;
    std::vector<feedback::Entry> entries;   // (parsed when the text or the cursor's line changes)
    juce::String parsedText;
    int caretLine = -1;
    bool dragOver = false;
    std::unique_ptr<juce::FileChooser> chooser;
    class Viewer;
    std::unique_ptr<Viewer> viewer;
    void reparse();
    const feedback::Entry* ensureEntry();
    bool insertImageLine (const feedback::Entry&, const juce::String& stored);
    feedback::Session sessionNow() const;
    void layoutStrip();
    void timerCallback() override;
    bool keyPressed (const juce::KeyPress&, juce::Component*) override;   // (the text box's Cmd / Ctrl+V with an image on the clipboard)
    void show (bool fb);
    void status (const juce::String& m) { if (onStatus) onStatus (m); }
    juce::String hint() const;
};
} // namespace prv::ui
