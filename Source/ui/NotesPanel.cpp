#include "NotesPanel.h"
#include "PixelFont.h"
#include "modern/ModernTheme.h"
#include "../Diagnostics.h"

namespace prv::ui
{
NotesPanel::NotesPanel (PaulaProcessor& p) : proc (p)
{
    setWantsKeyboardFocus (true);
    box.setMultiLine (true, true);
    box.setReturnKeyStartsNewLine (true);
    box.setScrollbarsShown (true);
    box.setTabKeyUsedAsCharacter (false);
    box.setPopupMenuEnabled (true);
    box.onTextChange = [this] { if (! loading) keep(); };
    box.onEscapeKey = [this] { close(); };
    addAndMakeVisible (box);
    for (auto* b : { &songTab, &feedbackTab, &closeBtn, &bugBtn, &featureBtn, &guiBtn, &copyBtn, &exportBtn })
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
    setVisible (false);
}

NotesPanel::~NotesPanel() { if (isVisible()) keep(); }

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
    keep();
    setVisible (false);
    if (onClose) onClose();
}

void NotesPanel::show (bool fb)
{
    if (isVisible() && box.getText().isNotEmpty()) keep();   // (what was typed on the other tab first)
    feedback = fb;
    songTab.setToggleState (! fb, juce::dontSendNotification);
    feedbackTab.setToggleState (fb, juce::dontSendNotification);
    for (auto* b : { &bugBtn, &featureBtn, &guiBtn, &exportBtn }) b->setVisible (fb);
    loading = true;
    box.setText (fb ? feedbackFile().loadFileAsString() : juce::String::fromUTF8 (proc.song.notes.c_str()), false);
    box.setInputRestrictions (fb ? 0 : kMaxSongNotes);
    loading = false;
    resized();
    box.grabKeyboardFocus();
    box.moveCaretToEnd();
    repaint();
    status (fb ? "FEEDBACK NOTES: FOR BUGS, REQUESTS AND SUGGESTIONS. KEPT ON THIS COMPUTER FOR EVERY SONG - COPY ALL OR EXPORT TO SEND THEM"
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
    const std::string now = box.getText().substring (0, kMaxSongNotes).toStdString();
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

void NotesPanel::addFeedbackEntry (const juce::String& kind)
{
    if (! feedback) show (true);
    const auto now = juce::Time::getCurrentTime();
    juce::String head;
    const auto text = box.getText();
    if (text.isNotEmpty()) head << (text.endsWithChar ('\n') ? "\n" : "\n\n");
    head << "[" << kind << "]  " << now.formatted ("%d %b %Y %H:%M") << "  -  Twisted Tracker " << JucePlugin_VersionString
         << (prv::buildLabel().isEmpty() ? juce::String() : "-" + prv::buildLabel())
         << "  -  skin " << Theme::skinName (Theme::skin.id) << "  -  song \"" << juce::String (proc.song.name) << "\"\n";
    box.moveCaretToEnd();
    box.insertTextAtCaret (head);
    box.grabKeyboardFocus();
    keep();
    status ("A NEW " + kind + " NOTE: TYPE WHAT HAPPENED, WHAT YOU EXPECTED, AND HOW TO MAKE IT HAPPEN AGAIN");
}

juce::File NotesPanel::exportFeedback (juce::File folder)
{
    if (! feedback) show (true);
    keep();
    if (box.getText().trim().isEmpty()) { status ("NOTHING TO EXPORT YET"); return {}; }
    if (folder == juce::File()) folder = juce::File::getSpecialLocation (juce::File::userDesktopDirectory);
    const auto f = folder.getNonexistentChildFile ("Twisted Tracker feedback " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d"), ".txt", false);
    if (! f.replaceWithText (box.getText())) { status ("COULDN'T WRITE " + f.getFullPathName()); return {}; }
    status ("FEEDBACK EXPORTED: " + f.getFileName().toUpperCase() + " IN " + folder.getFullPathName().toUpperCase() + " - SEND IT OVER (YOUR NOTES STAY HERE TOO)");
    return f;
}

// two lines, so neither is cut off (Beta 3.1 checkpoint 3: one long line was clipped at every window size)
juce::String NotesPanel::hint() const
{
    return feedback ? "ONE FILE FOR EVERY SONG, ON THIS COMPUTER:\n" + feedbackFile().getFullPathName().toUpperCase()
                    : juce::String ("SAVED IN THE SONG. ESC CLOSES.\nWITH NOTES, IT WON'T OPEN IN BETA 1 TO 3.");
}

bool NotesPanel::keyPressed (const juce::KeyPress& k)
{
    if (k.getKeyCode() == juce::KeyPress::escapeKey) { close(); return true; }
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
    auto r = getLocalBounds().toFloat().reduced (mod ? u * 12 : px * 3);
    auto top = r.removeFromTop (mod ? u * 40 : px * 13);
    const float gap = mod ? u * 8 : px * 2;
    auto key = [&] (PixButton& b, float chars) { const float w = mod ? u * (chars * 11 + 28) : PixelFont::textWidth (b.getButtonText(), px) + px * 6; b.setBounds (top.removeFromLeft (w).toNearestInt()); top.removeFromLeft (gap); };
    closeBtn.setBounds (top.removeFromRight (mod ? u * 96 : PixelFont::textWidth ("CLOSE", px) + px * 6).toNearestInt());
    top.removeFromRight (gap);
    key (songTab, 10); key (feedbackTab, 20);
    r.removeFromTop (gap);
    if (feedback)
    {
        top = r.removeFromTop (mod ? u * 36 : px * 13);
        key (bugBtn, 5); key (featureBtn, 9); key (guiBtn, 5); key (copyBtn, 8); key (exportBtn, 17);
        r.removeFromTop (gap);
        copyBtn.setVisible (true);
    }
    else
    {
        top = r.removeFromTop (mod ? u * 36 : px * 13);
        key (copyBtn, 8);
        r.removeFromTop (gap);
    }
    hintArea = r.removeFromBottom (mod ? u * 48 : px * 20).toNearestInt();
    box.setBounds (r.toNearestInt());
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
    g.fillAll (sk.bg);
    g.setColour (sk.rule);
    g.drawRect (getLocalBounds().toFloat(), std::max (1.0f, Theme::px * 0.5f));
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
}
} // namespace prv::ui
