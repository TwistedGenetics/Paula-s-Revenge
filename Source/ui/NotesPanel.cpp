#include "NotesPanel.h"
#include "modern/PolarPaint.h"
#include "../project/NotesSync.h"
#include "../project/StorageLocations.h"
#include "PixelFont.h"
#include "modern/ModernTheme.h"
#include "../Diagnostics.h"
#include "../ClipboardImage.h"

namespace prv::ui
{
// (item 45) an image full size over the notebook: a click anywhere or Esc closes it
class NotesPanel::Viewer : public juce::Component
{
public:
    juce::Image img;
    juce::String caption;
    std::function<void()> onClose;
    Viewer() { setWantsKeyboardFocus (true); }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colours::black.withAlpha (0.92f));
        auto r = getLocalBounds().toFloat().reduced (16.0f);
        auto cap = r.removeFromBottom (34.0f);
        if (img.isValid())
        {
            const float k = std::min ({ 1.0f, r.getWidth() / (float) img.getWidth(), r.getHeight() / (float) img.getHeight() });
            const auto box = juce::Rectangle<float> ((float) img.getWidth() * k, (float) img.getHeight() * k).withCentre (r.getCentre());
            g.drawImage (img, box, juce::RectanglePlacement::stretchToFit);
        }
        g.setColour (pc (0xffffffff));
        g.setFont (juce::Font (juce::FontOptions (20.0f, juce::Font::bold)));
        g.drawFittedText (caption, cap.toNearestInt(), juce::Justification::centred, 1);
    }
    void mouseDown (const juce::MouseEvent&) override { if (onClose) onClose(); }
    bool keyPressed (const juce::KeyPress& k) override { if (k.getKeyCode() == juce::KeyPress::escapeKey) { if (onClose) onClose(); return true; } return true; }
};

NotesPanel::NotesPanel (PaulaProcessor& p) : proc (p)
{
    setWantsKeyboardFocus (true);
    for (auto& b : cmpBox) { b.setMultiLine (true, true); b.setReadOnly (true); b.setScrollbarsShown (true); b.setCaretVisible (false); addChildComponent (b); }
    box.setMultiLine (true, true);
    box.setReturnKeyStartsNewLine (true);
    box.setScrollbarsShown (true);
    box.setTabKeyUsedAsCharacter (false);
    box.setPopupMenuEnabled (true);
    box.onTextChange = [this] { if (! loading) keep(); };
    box.onEscapeKey = [this] { close(); };
    addAndMakeVisible (box);
    box.addKeyListener (this);
    for (auto* b : { &songTab, &feedbackTab, &closeBtn, &bugBtn, &featureBtn, &guiBtn, &copyBtn, &exportBtn, &imageBtn, &captureBtn, &zipBtn })
    {
        b->setWantsKeyboardFocus (false); b->setMouseClickGrabsKeyboardFocus (false);
        addAndMakeVisible (b);
    }
    songTab.setClickingTogglesState (false); feedbackTab.setClickingTogglesState (false);
    songTab.onClick = [this] { show (false); };
    feedbackTab.onClick = [this] { show (true); };
    closeBtn.onClick = [this] { close(); };
    bugBtn.onClick = [this] { addFeedbackEntry ("BUG"); };
    featureBtn.onClick = [this] { addFeedbackEntry ("FEATURE"); };
    guiBtn.onClick = [this] { addFeedbackEntry ("GUI"); };
    copyBtn.onClick = [this]
    {
        keep();
        juce::SystemClipboard::copyTextToClipboard (box.getText());
        status (box.getText().trim().isEmpty() ? juce::String ("NOTHING TO COPY YET") : juce::String (feedback ? "FEEDBACK" : "SONG NOTES") + " COPIED: PASTE IT INTO A MESSAGE");
    };
    exportBtn.onClick = [this] { exportFeedback(); };
    zipBtn.onClick = [this] { exportZip(); };
    captureBtn.onClick = [this] { capture(); };
    imageBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Attach an image (PNG or JPEG)", juce::File::getSpecialLocation (juce::File::userDesktopDirectory), "*.png;*.jpg;*.jpeg;*.webp");
        juce::Component::SafePointer<NotesPanel> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems,
                              [safe] (const juce::FileChooser& fc) { if (safe) for (const auto& f : fc.getResults()) safe->attachImageFile (f); });
    };
    imageBtn.setTooltip ("ATTACH A PNG OR JPEG TO THE ENTRY THE CURSOR IS IN - OR DROP ONE ON THE NOTEBOOK, OR PASTE A SCREENSHOT (CMD / CTRL+V)");
    captureBtn.setTooltip ("A PICTURE OF THIS WINDOW (BEHIND THE NOTEBOOK), ATTACHED TO THE ENTRY THE CURSOR IS IN");
    zipBtn.setTooltip ("ONE ZIP ON THE DESKTOP: FEEDBACK.TXT, REPORT_METADATA.JSON AND THE IMAGES, NAMED BY THEIR ENTRIES. NOTHING IS SENT ANYWHERE");
    setVisible (false);
}

NotesPanel::~NotesPanel() { stopTimer(); box.removeKeyListener (this); if (isVisible()) keep(); }

juce::File NotesPanel::feedbackFile()
{
    if (feedbackFileOverride() != juce::File()) return feedbackFileOverride();
    // (beside the settings and the logs - the Paula's Revenge folder kept its name: PF-010)
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Paula's Revenge").getChildFile ("Feedback Notes.txt");
}

void NotesPanel::open (bool fb)
{
    setVisible (true);
    toFront (false);
    undoTaken = false;
    show (fb);
}

void NotesPanel::close()
{
    if (! isVisible()) return;
    if (viewingImage()) viewer->setVisible (false);
    keep();
    stopTimer();
    feedback::clearThumbnails();   // (the images' memory goes with the page)
    setVisible (false);
    if (onClose) onClose();
}

void NotesPanel::show (bool fb)
{
    if (isVisible() && box.getText().isNotEmpty()) keep();   // (what was typed on the other tab first)
    feedback = fb;
    songTab.setToggleState (! fb, juce::dontSendNotification);
    feedbackTab.setToggleState (fb, juce::dontSendNotification);
    for (auto* b : { &bugBtn, &featureBtn, &guiBtn, &exportBtn, &imageBtn, &captureBtn, &zipBtn }) b->setVisible (fb);
    if (fb) startTimerHz (5); else stopTimer();   // (the images follow the cursor's entry)
    loading = true;
    box.setText (fb ? feedbackFile().loadFileAsString().removeCharacters ("\r") : juce::String::fromUTF8 (proc.song.notes.c_str()).removeCharacters ("\r"), false);   // JUCE 8.0.18 no longer takes the CRs out itself
    // (PW-WP3) as many letters as the song's bytes hold - never one that would be cut when it is saved
    struct Limit : juce::TextEditor::InputFilter
    {
        juce::String filterNewText (juce::TextEditor& ed, const juce::String& in) override
        {
            const auto room = kMaxSongNotes - (int) (ed.getText().getNumBytesAsUTF8() - ed.getHighlightedText().getNumBytesAsUTF8());
            return prv::notes::cut (in, std::max (0, room));
        }
    };
    box.setInputFilter (fb ? nullptr : new Limit(), true);
    if (fb) compare = nullptr;
    loading = false;
    resized();
    box.grabKeyboardFocus();
    box.moveCaretToEnd();
    repaint();
    caretLine = -1; reparse();
    status (fb ? "BUGS & REQUESTS: + BUG / + FEATURE / + GUI FOR A NUMBERED ENTRY, IMAGES BY ADD IMAGE, DROPPING, PASTING OR CAPTURE - KEPT ON THIS COMPUTER FOR EVERY SONG"
               : "SONG NOTES: KEPT IN THIS SONG AND SAVED WITH IT");
}

void NotesPanel::keep()
{
    if (loading) return;
    if (feedback)
    {
        const auto f = feedbackFile();
        f.getParentDirectory().createDirectory();
        // (written with CR LF line ends, so the file opens properly in Notepad too)
        if (f.loadFileAsString().removeCharacters ("\r") != box.getText() && ! f.replaceWithText (box.getText())) status ("COULDN'T WRITE THE FEEDBACK NOTES TO " + f.getFullPathName());
        return;
    }
    const std::string now = prv::notes::cut (box.getText()).toStdString();
    if (now == proc.song.notes) return;
    const bool first = proc.song.notes.empty();
    if (! undoTaken) { proc.history.settings ("SONG NOTES"); undoTaken = true; }   // (one undo step for the visit)
    proc.withLock ([&] { proc.song.notes = now; });
    if (onSongChanged) onSongChanged();
    if (first && ! warned)
    {
        warned = true;
        status ("THIS SONG NOW HAS NOTES: SAVED LIKE THIS IT WON'T OPEN IN BETA 1, 2 OR 3 (A SONG WITHOUT NOTES STILL DOES)");
    }
}

feedback::Session NotesPanel::sessionNow() const
{
    feedback::Session s;
    s.when = juce::Time::getCurrentTime().formatted ("%d %b %Y %H:%M");
    s.build = juce::String ("Twisted Tracker ") + JucePlugin_VersionString + (prv::buildLabel().isEmpty() ? juce::String() : "-" + prv::buildLabel());
    s.platform = juce::SystemStats::getOperatingSystemName();
    s.skin = Theme::skinName (Theme::skin.id);
    s.song = juce::String (proc.song.name);
    return s;
}

void NotesPanel::addFeedbackEntry (const juce::String& kind)
{
    if (! feedback) show (true);
    const auto text = box.getText();
    const int n = feedback::nextNumber (text);
    const auto add = feedback::newEntryText (text, kind, n, sessionNow());
    box.moveCaretToEnd();
    box.insertTextAtCaret (add);
    // the cursor at the title, after the heading's dash
    const juce::String head = kind + " " + juce::String (n).paddedLeft ('0', 3);
    const int at = box.getText().lastIndexOf (head);
    if (at >= 0) box.setCaretPosition (box.getText().indexOf (at, "\n"));
    box.grabKeyboardFocus();
    keep();
    reparse();
    status (head + ": TYPE ITS TITLE, THEN FILL IN ITS LINES - IMAGES GO WITH THE ENTRY THE CURSOR IS IN");
}

void NotesPanel::reparse()
{
    const auto t = box.getText();
    const int line = box.getText().substring (0, box.getCaretPosition()).retainCharacters ("\n").length();
    if (t == parsedText && line == caretLine) return;
    parsedText = t; caretLine = line;
    entries = feedback::parse (t);
    layoutStrip();
    repaint();
}

void NotesPanel::timerCallback() { if (feedback && isVisible()) reparse(); }

const feedback::Entry* NotesPanel::currentEntry()
{
    reparse();
    if (const auto* e = feedback::entryAtLine (entries, caretLine)) return e;
    return entries.empty() ? nullptr : &entries.back();
}

juce::StringArray NotesPanel::currentImages() { const auto* e = currentEntry(); return e != nullptr ? e->images : juce::StringArray(); }

const feedback::Entry* NotesPanel::ensureEntry()
{
    if (const auto* e = currentEntry()) return e;
    addFeedbackEntry ("BUG");   // (an image with no entry yet: a new BUG for it - change its heading if it's a FEATURE or GUI)
    return currentEntry();
}

bool NotesPanel::insertImageLine (const feedback::Entry& e, const juce::String& stored)
{
    auto lines = juce::StringArray::fromLines (box.getText());
    int at = std::min (e.lastLine, lines.size() - 1);
    while (at > e.firstLine && lines[at].trim().isEmpty()) --at;   // (after its last written line)
    lines.insert (at + 1, "IMAGE: " + stored);
    const auto text = lines.joinIntoString ("\n");
    box.setText (text, false);
    int pos = 0; for (int i = 0; i <= at + 1 && i < lines.size(); ++i) pos += lines[i].length() + 1;
    box.setCaretPosition (std::max (0, pos - 1));
    keep();
    reparse();
    return true;
}

bool NotesPanel::attachImageData (const juce::MemoryBlock& data, const juce::String& what)
{
    if (! feedback) show (true);
    const auto* e = ensureEntry();
    if (e == nullptr) return false;
    const auto entry = *e;
    const auto a = feedback::addImageData (feedbackFile(), data, {}, entry);
    if (! a.ok) { status ("NOT ATTACHED: " + a.why + (what.isNotEmpty() ? " (" + what.toUpperCase() + ")" : juce::String())); return false; }
    insertImageLine (entry, a.stored);
    status (entry.id().replace ("_", " ") + ": " + a.stored + " ATTACHED (" + juce::String (a.width) + " x " + juce::String (a.height) + ")");
    return true;
}

bool NotesPanel::attachImageFile (const juce::File& f)
{
    if (! feedback) show (true);
    const auto* e = ensureEntry();
    if (e == nullptr) return false;
    const auto entry = *e;
    const auto a = feedback::addImageFile (feedbackFile(), f, entry);
    if (! a.ok) { status ("NOT ATTACHED: " + a.why + " (" + f.getFileName().toUpperCase() + ")"); return false; }
    insertImageLine (entry, a.stored);
    status (entry.id().replace ("_", " ") + ": " + f.getFileName().toUpperCase() + " ATTACHED AS " + a.stored + " (" + juce::String (a.width) + " x " + juce::String (a.height) + ")");
    return true;
}

bool NotesPanel::pasteImage()
{
    const auto bytes = prv::clipboardImagePng();
    const juce::MemoryBlock png (bytes.data(), bytes.size());
    if (png.isEmpty())
    {
        status (prv::clipboardImageSupported() ? juce::String ("NO IMAGE ON THE CLIPBOARD") : juce::String ("PASTING AN IMAGE ISN'T POSSIBLE ON THIS COMPUTER: USE ADD IMAGE OR DROP THE FILE"));
        return false;
    }
    return attachImageData (png, "pasted");
}

bool NotesPanel::capture()
{
    auto* top = getParentComponent();
    if (top == nullptr) { status ("NOTHING TO CAPTURE"); return false; }
    // the window as it is behind the notebook (the notebook out of the picture for the moment it is taken)
    setVisible (false);
    const auto img = top->createComponentSnapshot (top->getLocalBounds(), true, 1.0f);
    setVisible (true);
    juce::MemoryBlock png;
    { juce::MemoryOutputStream mo (png, false); juce::PNGImageFormat().writeImageToStream (img, mo); }
    const bool ok = attachImageData (png, "capture");
    box.grabKeyboardFocus();
    return ok;
}

bool NotesPanel::removeImage (const juce::String& storedRef)
{
    const juce::String stored = storedRef;   // (a copy: the caller's may be a row the reparse below rebuilds)
    const juce::String owner = [this] { const auto* e = currentEntry(); return e != nullptr ? e->id().replace ("_", " ") : juce::String ("ITS ENTRY"); }();
    auto lines = juce::StringArray::fromLines (box.getText());
    int found = -1;
    for (int i = 0; i < lines.size() && found < 0; ++i)
        if (lines[i].trim().startsWith ("IMAGE:") && lines[i].fromFirstOccurrenceOf (":", false, false).trim().upToFirstOccurrenceOf (" ", false, false) == stored) found = i;
    if (found < 0) { status ("NO SUCH IMAGE IN THE NOTEBOOK"); return false; }
    lines.remove (found);
    box.setText (lines.joinIntoString ("\n"), false);
    keep();
    const bool moved = feedback::retireImage (feedbackFile(), stored);
    reparse();
    status (stored + " REMOVED FROM " + owner + (moved ? " (ITS FILE KEPT IN FEEDBACK IMAGES/REMOVED)" : " - ITS FILE COULDN'T BE MOVED"));
    return true;
}

bool NotesPanel::viewingImage() const { return viewer != nullptr && viewer->isVisible(); }

void NotesPanel::viewImage (const juce::String& stored)
{
    const auto f = feedback::imagesFolder (feedbackFile()).getChildFile (stored);
    juce::Image img;
    if (f.existsAsFile() && f.getSize() <= feedback::kMaxBytes) img = feedback::thumbnail (feedbackFile(), stored, 4096);   // (the screen's size at most)
    if (! img.isValid()) { status ("CAN'T SHOW " + stored + ": THE FILE IS MISSING OR DAMAGED"); return; }
    if (viewer == nullptr)
    {
        viewer = std::make_unique<Viewer>();
        viewer->onClose = [this] { viewer->setVisible (false); viewer->img = {}; box.grabKeyboardFocus(); };
        addChildComponent (*viewer);
    }
    viewer->img = img;
    viewer->caption = stored + "  -  CLICK OR ESC TO CLOSE";
    viewer->setBounds (getLocalBounds());
    viewer->setVisible (true);
    viewer->toFront (true);
    viewer->grabKeyboardFocus();
}

bool NotesPanel::isInterestedInFileDrag (const juce::StringArray& files)
{
    if (! feedback) return false;
    for (const auto& f : files) if (juce::File (f).hasFileExtension ("png;jpg;jpeg;webp")) return true;
    return false;
}

void NotesPanel::filesDropped (const juce::StringArray& files, int, int)
{
    dragOver = false;
    for (const auto& f : files) attachImageFile (juce::File (f));
    repaint();
}

bool NotesPanel::keyPressed (const juce::KeyPress& k, juce::Component*)
{
    // Cmd / Ctrl+V with an image on the clipboard and no text there: the image, attached (text pastes as before)
    if (feedback && k.getModifiers().isCommandDown() && (k.getKeyCode() == 'V' || k.getKeyCode() == 'v')
        && juce::SystemClipboard::getTextFromClipboard().isEmpty() && prv::clipboardImageSupported())
        return pasteImage();
    return false;
}

void NotesPanel::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.getPosition();
    for (const auto& r : rows)
    {
        const juce::String s = r.stored;   // (the rows are rebuilt by what follows)
        if (r.remove.contains (p)) { removeImage (s); return; }
        if (r.view.contains (p) || r.thumb.contains (p)) { viewImage (s); return; }
    }
}

void NotesPanel::layoutStrip()
{
    rows.clear();
    if (! feedback || stripArea.isEmpty()) return;
    const auto* e = feedback::entryAtLine (entries, caretLine);
    if (e == nullptr && ! entries.empty()) e = &entries.back();
    if (e == nullptr) return;
    const int rowH = std::max (64, stripArea.getWidth() / 3);
    auto r = stripArea.withTrimmedTop (44);
    for (const auto& s : e->images)
    {
        if (r.getHeight() < rowH) break;
        auto row = r.removeFromTop (rowH).reduced (4);
        Row rw; rw.stored = s;
        rw.thumb = row.removeFromLeft (rowH - 8);
        row.removeFromLeft (8);
        auto keys = row.removeFromBottom (32);
        rw.view = keys.removeFromLeft (keys.getWidth() / 2).reduced (2);
        rw.remove = keys.reduced (2);
        rows.push_back (rw);
        r.removeFromTop (4);
    }
}

juce::File NotesPanel::exportFeedback (juce::File folder)
{
    if (! feedback) show (true);
    keep();
    if (box.getText().trim().isEmpty()) { status ("NOTHING TO EXPORT YET"); return {}; }
    if (folder == juce::File()) folder = prv::storage::ready (prv::storage::Place::Feedback);   // (item 6: the Desktop unless the user chose a place)
    if (! folder.isDirectory()) { status ("NOT SAVED: THE FEEDBACK REPORTS' FOLDER ISN'T THERE (" + folder.getFullPathName().toUpperCase() + ") - SEE FILE LOCATIONS IN THE MENU"); return {}; }
    const auto f = folder.getNonexistentChildFile ("Twisted Tracker feedback " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d"), ".txt", false);
    if (! f.replaceWithText (box.getText())) { status ("COULDN'T WRITE " + f.getFullPathName()); return {}; }
    status ("FEEDBACK EXPORTED: " + f.getFileName().toUpperCase() + " IN " + folder.getFullPathName().toUpperCase() + " - SEND IT OVER (YOUR NOTES STAY HERE TOO)");
    return f;
}

juce::File NotesPanel::exportZip (juce::File folder)
{
    if (! feedback) show (true);
    keep();
    if (folder == juce::File()) folder = prv::storage::ready (prv::storage::Place::Feedback);   // (item 6: the Desktop unless the user chose a place)
    if (! folder.isDirectory()) { status ("NOT SAVED: THE FEEDBACK REPORTS' FOLDER ISN'T THERE (" + folder.getFullPathName().toUpperCase() + ") - SEE FILE LOCATIONS IN THE MENU"); return {}; }
    juce::String why;
    const auto z = feedback::exportZip (box.getText(), feedbackFile(), folder, sessionNow(), why);
    if (z == juce::File()) { status ("NO ZIP: " + why); return {}; }
    int images = 0; for (const auto& e : feedback::parse (box.getText())) images += e.images.size();
    status ("EXPORTED AND CHECKED: " + z.getFileName().toUpperCase() + " IN " + folder.getFullPathName().toUpperCase() + " (" + juce::String (images) + " IMAGES) - NOTHING WAS SENT: IT'S YOURS TO PASS ON");
    return z;
}

// two lines, so neither is cut off (Beta 3.1 checkpoint 3: one long line was clipped at every window size)
juce::String NotesPanel::hint() const
{
    return feedback ? "FOR EVERY SONG - IMAGES BESIDE IT:\n" + feedbackFile().getFullPathName().toUpperCase()
                    : juce::String ("SAVED IN THE SONG. ESC CLOSES.\nWITH NOTES, IT WON'T OPEN IN BETA 1 TO 3.");
}

void NotesPanel::setLink (const Link& l)
{
    const bool same = l == link;
    link = l;   // (its keys do what they do now, even when it says the same)
    if (same || ! isVisible() || feedback) return;
    const auto caret = box.getCaretPosition();
    resized(); repaint();
    box.setCaretPosition (caret);
}
void NotesPanel::setCompare (std::shared_ptr<Compare> c)
{
    if (c != nullptr) keep();
    compare = std::move (c);
    if (isVisible() && ! feedback) { resized(); repaint(); if (compare == nullptr) box.grabKeyboardFocus(); }
}
void NotesPanel::songNotesReplaced()
{
    if (! isVisible() || feedback) return;
    loading = true;
    box.setText (juce::String::fromUTF8 (proc.song.notes.c_str()).removeCharacters ("\r"), false);
    loading = false;
    box.moveCaretToEnd();
    repaint();
}

bool NotesPanel::keyPressed (const juce::KeyPress& k)
{
    if (compare != nullptr && k.getKeyCode() == juce::KeyPress::escapeKey) { setCompare (nullptr); return true; }
    if (k.getKeyCode() == juce::KeyPress::escapeKey) { if (viewingImage()) { viewer->onClose(); return true; } close(); return true; }
    // (PB-010, Test Build 4) the rest stays here (Tab from the text, Delete, the arrows, note keys): it used to reach the pattern
    // behind the panel or the side section last clicked. The window's shortcuts (Cmd / Ctrl, the function keys) still go on
    const auto m = k.getModifiers();
    const int code = k.getKeyCode();
    if (m.isCommandDown() || m.isCtrlDown() || (code >= juce::KeyPress::F1Key && code <= juce::KeyPress::F12Key)) return false;
    return true;
}

void NotesPanel::resized()
{
    const bool mod = modern::appliesTo (*this);
    const float px = Theme::px;
    const float u = mod ? modern::live().s (1) : px;
    const bool pol = mod && modern::live().polar();   // (PW.7: SONG NOTES as approved - a heading, keys as wide as their words, the text)
    closeBtn.setButtonText (pol && ! feedback ? "BACK TO PATTERN" : "CLOSE");
    auto r = getLocalBounds().toFloat().reduced (pol ? u * 8 : mod ? u * 12 : px * 3);
    auto top = r.removeFromTop (pol ? u * 32 : mod ? u * 40 : px * 13);
    const float gap = mod ? u * 8 : px * 2;
    auto key = [&] (PixButton& b, float chars) { const float w = pol ? (float) modern::polar::keyW (modern::live(), b.getButtonText()) : mod ? u * (chars * 11 + 28) : PixelFont::textWidth (b.getButtonText(), px) + px * 6; b.setBounds (top.removeFromLeft (w).toNearestInt()); top.removeFromLeft (gap); };
    closeBtn.setBounds (top.removeFromRight (pol ? (float) modern::polar::keyW (modern::live(), closeBtn.getButtonText()) : mod ? u * 96 : PixelFont::textWidth ("CLOSE", px) + px * 6).toNearestInt());
    top.removeFromRight (gap);
    if (pol)
    {
        for (auto* b : { &feedbackTab, &songTab }) { b->setBounds (top.removeFromRight ((float) modern::polar::keyW (modern::live(), b->getButtonText())).toNearestInt()); top.removeFromRight (u * 4); }
        if (! feedback) { copyBtn.setBounds (top.removeFromRight ((float) modern::polar::keyW (modern::live(), copyBtn.getButtonText())).toNearestInt()); }
        titleArea = top;
    }
    else { titleArea = {}; key (songTab, 10); key (feedbackTab, 20); }
    r.removeFromTop (gap);
    if (feedback)
    {
        top = r.removeFromTop (mod ? u * 36 : px * 13);
        key (bugBtn, 5); key (featureBtn, 9); key (guiBtn, 5); key (imageBtn, 9); key (captureBtn, 7);
        r.removeFromTop (gap);
        copyBtn.setVisible (true);
        // (item 45) along the bottom: COPY ALL, EXPORT TEXT and EXPORT FEEDBACK ZIP; above them the notebook's place; the entry's images at the right
        top = r.removeFromBottom (mod ? u * 40 : px * 14);
        key (copyBtn, 8); key (exportBtn, 11);
        zipBtn.setBounds (top.toNearestInt());
        r.removeFromBottom (gap);
        hintArea = r.removeFromBottom (mod ? u * 48 : px * 20).toNearestInt();
        stripArea = r.removeFromRight (std::max (220.0f, r.getWidth() * 0.26f)).toNearestInt();
        r.removeFromRight (gap);
    }
    else
    {
        if (! pol) { top = r.removeFromTop (mod ? u * 36 : px * 13); key (copyBtn, 8); r.removeFromTop (gap); }
    }
    board.clear();
    copyBtn.setVisible (compare == nullptr);
    box.setVisible (compare == nullptr);
    for (auto& b : cmpBox) b.setVisible (false);
    if (! feedback)
    {
        stripArea = {};
        const float k = board.S (1);
        if (compare != nullptr)
        {
            hintArea = {};
            auto s = r.removeFromTop (k * 58); r.removeFromTop (gap);
            board.plate (s, {}, {}, true);
            s = s.reduced (k * 12, k * 4);
            board.text ("THE NOTES WERE CHANGED IN BOTH PLACES.", s.removeFromTop (s.getHeight() * 0.5f), 19, boardcol::amber);
            board.text ("Nothing is lost whichever you pick: the other copy goes into Versions.", s, 17);
            auto keys = r.removeFromBottom (k * 42); r.removeFromBottom (gap);
            auto put = [&] (const juce::String& t, std::function<void()> fn, bool main, bool right, bool on = true) { const float w = board.keyWidth (t, k * 40); board.key (t, right ? keys.removeFromRight (w) : keys.removeFromLeft (w), std::move (fn), main ? Board::Look::Main : Board::Look::Normal, on); if (right) keys.removeFromRight (gap); else keys.removeFromLeft (gap); };
            put ("JOIN THEM", compare->join, true, false, compare->canJoin); put ("USE THIS ONE", compare->useHere, false, false); put ("USE THE OUTSIDE ONE", compare->useOutside, false, true);
            board.text (compare->note, keys, 17, boardcol::soft, 2);
            const float w = (r.getWidth() - gap) * 0.5f;
            const auto base = juce::StringArray::fromLines (prv::notes::norm (compare->base));
            for (int i = 0; i < 2; ++i)
            {
                auto half = i == 0 ? r.removeFromLeft (w) : r.removeFromRight (w);
                board.plate (half, i == 0 ? "HERE, IN THE APP" : "SONG NOTES.MD", i == 0 ? juce::String() : juce::String ("changed outside"));
                half.removeFromTop (k * Board::kTitleH);
                auto& b = cmpBox[i];
                b.setVisible (true); b.setBounds (half.reduced (k * 6).toNearestInt());
                b.setColour (juce::TextEditor::backgroundColourId, pc (0xff0f141a)); b.setColour (juce::TextEditor::outlineColourId, pc (0xff37434f)); b.setColour (juce::TextEditor::focusedOutlineColourId, pc (0xff37434f));
                b.setFont (modern::live().mono (18.0f));
                b.clear();
                for (const auto& l : juce::StringArray::fromLines (i == 0 ? compare->here : compare->outside)) { b.setColour (juce::TextEditor::textColourId, base.contains (l) ? boardcol::text : pc (0xff8ff0bf)); b.insertTextAtCaret ((base.contains (l) || l.isEmpty() ? juce::String ("  ") : juce::String ("+ ")) + l + "\n"); }
                b.setCaretPosition (0);
            }
        }
        else
        {
            hintArea = r.removeFromBottom (mod ? u * 48 : px * 20).toNearestInt();
            if (link.text.isNotEmpty())
            {
                auto s = r.removeFromTop (k * 64); r.removeFromTop (gap);
                board.plate (s, {}, {}, link.warn);
                s = s.reduced (k * 12, k * 6);
                auto put = [&] (const juce::String& t, std::function<void()> fn, bool main) { if (t.isEmpty()) return; const float w = board.keyWidth (t, k * 38); board.key (t, s.removeFromRight (w).withSizeKeepingCentre (w, k * 38), std::move (fn), main ? Board::Look::Main : Board::Look::Normal); s.removeFromRight (gap); };
                put (link.key2, link.fn2, false); put (link.key1, link.fn1, link.main1);
                board.text (link.text, s.removeFromTop (s.getHeight() * 0.52f), 19, link.warn ? boardcol::amber : boardcol::green);
                board.text (link.detail, s, 17, boardcol::text, 1);
            }
        }
    }
    box.setBounds (r.toNearestInt());
    layoutStrip();
    if (viewer != nullptr) viewer->setBounds (getLocalBounds());
    // large, plain text in the skin's own colours
    const auto& sk = Theme::skin;
    box.setFont (mod ? modern::live().mono (18.0f) : juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), std::max (15.0f, px * 9.0f), juce::Font::plain)));
    box.setColour (juce::TextEditor::backgroundColourId, sk.bg);
    box.setColour (juce::TextEditor::textColourId, sk.text);
    box.setColour (juce::TextEditor::highlightColourId, sk.hot.withAlpha (0.4f));
    box.setColour (juce::TextEditor::highlightedTextColourId, sk.text);
    box.setColour (juce::TextEditor::outlineColourId, sk.rule);
    box.setColour (juce::TextEditor::focusedOutlineColourId, sk.hot);
    box.setColour (juce::CaretComponent::caretColourId, sk.text);
    box.applyFontToAllText (box.getFont());
    box.applyColourToAllText (sk.text);
}

void NotesPanel::paint (juce::Graphics& g)
{
    const auto& sk = Theme::skin;
    if (! titleArea.isEmpty())
    {
        namespace P = modern::polar; const auto& T = modern::live(); g.fillAll (T.window); P::panel (g, getLocalBounds().toFloat(), T);
        P::pageTitle (g, titleArea, T, feedback ? "BUGS & REQUESTS" : "SONG NOTES");
    }
    else
    {
        g.fillAll (sk.bg);
        g.setColour (sk.rule);
        g.drawRect (getLocalBounds().toFloat(), std::max (1.0f, Theme::px * 0.5f));
    }
    if (! feedback) board.paint (g);
    if (compare != nullptr) return;
    const auto lines = juce::StringArray::fromLines (hint());
    const bool mod = modern::appliesTo (*this);
    const auto font = modern::live().labelLight (14);
    auto area = hintArea.toFloat();
    const float rowH = area.getHeight() / (float) std::max (1, lines.size());
    for (int i = 0; i < lines.size(); ++i)
    {
        // a line that still doesn't fit (a long folder name) loses its beginning, not its end: the file's name stays
        juce::String t = lines[i];
        auto width = [&] (const juce::String& x) { return mod ? juce::GlyphArrangement::getStringWidth (font, x) : PixelFont::textWidth (x, Theme::px); };
        bool cut = false;
        while (t.length() > 8 && width (cut ? "..." + t : t) > area.getWidth()) { t = t.substring (1); cut = true; }
        if (cut) t = "..." + t;
        const auto row = area.removeFromTop (rowH);
        if (mod) modern::paint::text (g, t, row, font, modern::live().muted, juce::Justification::centredLeft);
        else PixelFont::draw (g, t, row.getX(), row.getY() + Theme::px * 2, Theme::px, sk.dim);
    }
    if (! feedback || stripArea.isEmpty()) return;
    // (item 45) the images of the entry the cursor is in: a thumbnail, its name, VIEW and REMOVE - large, plain text
    const auto sa = stripArea.toFloat();
    g.setColour (sk.text.withAlpha (0.06f));
    g.fillRoundedRectangle (sa, 6.0f);
    g.setColour (dragOver ? sk.hot : sk.rule);
    g.drawRoundedRectangle (sa.reduced (0.5f), 6.0f, dragOver ? 3.0f : 1.0f);
    const auto* e = feedback::entryAtLine (entries, caretLine);
    if (e == nullptr && ! entries.empty()) e = &entries.back();
    const bool pol = PixelFont::polar;
    const juce::Font big = pol ? modern::live().label (modern::polar::css (15)) : juce::Font (juce::FontOptions (19.0f, juce::Font::bold)), small = pol ? modern::live().label (modern::polar::css (13)) : juce::Font (juce::FontOptions (17.0f, juce::Font::bold));
    g.setColour (sk.text);
    g.setFont (big);
    g.drawFittedText (e != nullptr ? e->id().replace ("_", " ") + " - IMAGES" : juce::String ("IMAGES"), stripArea.withHeight (40).reduced (10, 4), juce::Justification::centredLeft, 1);
    if (e == nullptr || e->images.isEmpty())
    {
        g.setFont (small);
        g.setColour (sk.text.withAlpha (0.8f));
        g.drawFittedText (dragOver ? juce::String ("DROP IT HERE") : e == nullptr ? juce::String ("NO ENTRY YET: + BUG, + FEATURE OR + GUI - OR ADD AN IMAGE TO START A BUG")
                                                                                 : juce::String ("NO IMAGES: ADD IMAGE, DROP A FILE HERE, PASTE A SCREENSHOT OR CAPTURE"),
                          stripArea.withTrimmedTop (44).reduced (12), juce::Justification::centredTop, 4);
        return;
    }
    for (const auto& r : rows)
    {
        const auto thumb = feedback::thumbnail (feedbackFile(), r.stored, std::max (r.thumb.getWidth(), r.thumb.getHeight()));
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (r.thumb.toFloat(), 4.0f);
        if (thumb.isValid()) g.drawImageWithin (thumb, r.thumb.getX(), r.thumb.getY(), r.thumb.getWidth(), r.thumb.getHeight(), juce::RectanglePlacement::centred);
        else { g.setColour (sk.text); g.setFont (small); g.drawFittedText ("MISSING", r.thumb, juce::Justification::centred, 1); }
        g.setColour (sk.text);
        g.setFont (small);
        g.drawFittedText (r.stored, juce::Rectangle<int> (r.thumb.getRight() + 8, r.thumb.getY(), stripArea.getRight() - r.thumb.getRight() - 14, r.thumb.getHeight() - 36), juce::Justification::topLeft, 2);
        for (const auto& [keyArea, word] : { std::pair<juce::Rectangle<int>, const char*> { r.view, "VIEW" }, { r.remove, "REMOVE" } })
        {
            g.setColour (sk.hot.withAlpha (0.25f));
            g.fillRoundedRectangle (keyArea.toFloat(), 4.0f);
            g.setColour (sk.text);
            g.setFont (small);
            g.drawFittedText (word, keyArea, juce::Justification::centred, 1);
        }
    }
}
} // namespace prv::ui
