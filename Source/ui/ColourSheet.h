// Twisted Tracker - (PW.9 s5) DISPLAY & APPEARANCE > Colour Scheme...: Original POLAR and the schemes of your own, over the window. A click shows one on
// the whole app at once; APPLY keeps it, CANCEL (or ESC) puts back what was there. Only colours change.
#pragma once

#include "../project/StorageLocations.h"
#include "Board.h"
#include "ChoiceBox.h"
#include "SchemeFile.h"

namespace prv::ui
{
class ColourSheet : public juce::Component
{
public:
    ColourSheet() : board (*this) { setWantsKeyboardFocus (true); setAlwaysOnTop (true); getProperties().set ("prvModern", true); }
    std::function<void (const scheme::Scheme&)> onShow;          // wear it (the editor's applyScheme)
    std::function<void (const juce::String&)> onStatus;

    void open (juce::Component& parent)
    {
        if (! isVisible()) { before = juce::Component::getCurrentlyFocusedComponent(); was = scheme::current(); }
        if (getParentComponent() != &parent) parent.addChildComponent (this);
        setBounds (parent.getLocalBounds()); setVisible (true); toFront (false); first = 0; said = {}; bad = false; reload(); grabKeyboardFocus();
    }
    void apply() { schemefile::choose (scheme::current().name); say (scheme::current().original() ? "ORIGINAL POLAR" : "COLOUR SCHEME: " + scheme::current().name.toUpperCase()); shut(); }
    void cancel()
    {
        // (the one that was there may have been renamed or deleted in here: then what the app opens with)
        auto back = was; if (! back.original() && ! names.contains (back.name)) { juce::String e; back = schemefile::atStart (e); }
        wear (back); shut();
    }
    bool importFile (const juce::File& f)
    {
        scheme::Scheme s; juce::String e; const auto n = f.getFileName().toUpperCase();
        if (! f.existsAsFile()) e = "IT ISN'T THERE"; else if (f.getSize() > 100000) e = "IT IS TOO BIG TO BE A PALETTE";
        if (e.isEmpty() && schemefile::read (f.loadFileAsString(), s, e)) { s.name = schemefile::freeName (s.name); if (schemefile::save (s, e)) { wear (s); note (s.name.toUpperCase() + " IMPORTED", false); reload(); return true; } }
        note ("NOT IMPORTED: " + n + " - " + e + ". THE COLOURS ARE AS THEY WERE", true); return false;
    }
    juce::File whereSchemesGo() { juce::String said; const auto f = storage::startAt (storage::Place::Schemes, juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), said); if (said.isNotEmpty()) note (said, true); return f; }
    bool exportFile (const juce::File& f) { const bool ok = f.replaceWithText (schemefile::write (scheme::current())); note (ok ? "EXPORTED TO " + f.getFileName().toUpperCase() : "COULDN'T WRITE " + f.getFullPathName().toUpperCase(), ! ok); return ok; }
    bool saveAs (const juce::String& name)
    {
        auto s = scheme::current(); s.name = schemefile::freeName (name); juce::String e;
        if (! schemefile::save (s, e)) { note ("NOT SAVED: " + e, true); return false; }
        wear (s); note ("SAVED AS " + s.name.toUpperCase(), false); reload(); return true;
    }
    bool rename (const juce::String& to)
    {
        const auto from = scheme::current().name; juce::String e; if (from.isEmpty()) return false;
        if (! schemefile::rename (from, to, e)) { note ("NOT RENAMED: " + e, true); return false; }
        const auto n = to.removeCharacters ("\r\n\t").trim().substring (0, 60).trim(); if (was.name == from) was.name = n;
        auto s = scheme::current(); s.name = n; wear (s); note (from.toUpperCase() + " IS NOW " + n.toUpperCase(), false); reload(); return true;
    }
    void remove() { const auto n = scheme::current().name; if (n.isEmpty()) return; const bool ok = schemefile::remove (n); if (ok) { wear (scheme::originalPolar()); if (was.name == n) was = scheme::originalPolar(); } note (ok ? n.toUpperCase() + " DELETED - ORIGINAL POLAR" : "COULDN'T DELETE " + n.toUpperCase(), ! ok); reload(); }
    void pick (const juce::String& name)
    {
        scheme::Scheme s = scheme::originalPolar(); juce::String e; if (name.isNotEmpty() && ! schemefile::load (name, s, e)) { note (name.toUpperCase() + ": " + e, true); reload(); return; }
        wear (s); said = {}; bad = false; build();
    }
    const Board& shown() const { return board; }
    const juce::StringArray& list() const { return names; }

    void resized() override { if (isVisible()) build(); }
    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey) { cancel(); return true; }
        if (k == juce::KeyPress::returnKey) { apply(); return true; }
        if (k.getKeyCode() == juce::KeyPress::upKey || k.getKeyCode() == juce::KeyPress::downKey)
        {
            const int n = names.size() + 1, at = juce::jlimit (0, n - 1, names.indexOf (scheme::current().name) + 1 + (k.getKeyCode() == juce::KeyPress::upKey ? -1 : 1));
            if (at < first) first = at; if (at >= first + rows) first = at - rows + 1; pick (at == 0 ? juce::String() : names[at - 1]); return true;
        }
        return true;   // (no key gets out to the song while it is up)
    }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { const int f = juce::jlimit (0, std::max (0, names.size() + 1 - rows), first + (w.deltaY > 0 ? -1 : 1)); if (f != first) { first = f; build(); } }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (pc (0x99070d16)); board.paint (g);
        const auto& T = modern::live(); auto S = [this] (float v) { return board.S (v); };
        g.setColour (boardcol::cyan); g.setFont (T.label (24)); g.drawText ("COLOUR SCHEME", titleArea, juce::Justification::centredLeft, true);
        // what it does to each kind of thing, in a line of swatches
        const int k[] = { scheme::Background, scheme::Panel, scheme::Button, scheme::Text, scheme::Accent, scheme::Selection, scheme::Record, scheme::MeterHigh, scheme::Activity, scheme::ModAccent, scheme::Source1 + 1, scheme::Track1, scheme::Track1 + 1, scheme::Track1 + 3, scheme::Track1 + 5 };
        auto r = swatches; const float w = r.getWidth() / (float) std::size (k);
        for (int i : k) { auto c = r.removeFromLeft (w).reduced (S (2), 0); g.setColour (scheme::as (i, scheme::info (i).original)); g.fillRoundedRectangle (c, S (3)); g.setColour (pc (0xff445364)); g.drawRoundedRectangle (c.reduced (0.5f), S (3), 1.0f); }
    }

private:
    void say (const juce::String& s) { if (onStatus) onStatus (s); }
    void note (const juce::String& s, bool wrong) { said = s; bad = wrong; say (s); build(); }
    void wear (const scheme::Scheme& s) { if (onShow) onShow (s); }
    void reload() { names = schemefile::saved(); build(); }
    void shut() { setVisible (false); board.clear(); if (auto* b = before.getComponent(); b != nullptr && b->isShowing()) b->grabKeyboardFocus(); before = nullptr; }
    void ask (const juce::String& title, const juce::String& text, std::function<void (const juce::String&)> done)
    {
        auto* w = new juce::AlertWindow (title, "A name for this colour scheme", juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("name", text); w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        juce::Component::SafePointer<ColourSheet> safe (this);
        w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w, done] (int r) { if (r == 1 && safe != nullptr) done (w->getTextEditorContents ("name")); }), true);
    }
    void build()
    {
        board.clear(); auto S = [this] (float v) { return board.S (v); };
        const auto& now = scheme::current(); const float rowH = S (40);
        box = juce::Rectangle<float> (std::min (S (760), (float) getWidth() - S (24)), std::min (S (620), (float) getHeight() - S (24))).withCentre (getLocalBounds().toFloat().getCentre());
        board.plate (box);
        auto r = box.reduced (S (18), 0); titleArea = r.removeFromTop (S (54));
        auto foot = r.removeFromBottom (S (58)).withSizeKeepingCentre (r.getWidth(), S (38));
        board.key ("APPLY", foot.removeFromRight (S (120)), [this] { apply(); }, Board::Look::Main); foot.removeFromRight (S (8));
        board.key ("CANCEL", foot.removeFromRight (S (120)), [this] { cancel(); });
        board.key ("RESTORE ORIGINAL POLAR", foot.removeFromLeft (S (250)), [this] { first = 0; pick ({}); }, Board::Look::Normal, ! now.original());
        const auto up = scheme::lifted();
        const juce::String line = said.isNotEmpty() ? said : up.isEmpty() ? juce::String ("A CLICK SHOWS IT ON THE WHOLE APP. APPLY KEEPS IT.") : "MADE CLEARER SO IT CAN BE READ: " + up.joinIntoString (", ") + ". THE SCHEME ITSELF IS AS IT WAS.";
        board.text (line, r.removeFromBottom (S (52)), 18, bad ? boardcol::red : boardcol::soft, 2);
        swatches = r.removeFromBottom (S (34)); r.removeFromBottom (S (12));
        auto side = r.removeFromRight (S (210)); r.removeFromRight (S (14));
        auto act = [&] (const juce::String& t, std::function<void()> fn, bool on = true) { board.key (t, side.removeFromTop (S (38)), std::move (fn), Board::Look::Normal, on); side.removeFromTop (S (8)); };
        act ("IMPORT...", [this] { chooser = std::make_unique<juce::FileChooser> ("Import a colour scheme", juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Downloads"), "*.json");
                                   juce::Component::SafePointer<ColourSheet> safe (this); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe] (const juce::FileChooser& c) { if (safe != nullptr && c.getResult() != juce::File()) safe->importFile (c.getResult()); }); });
        act ("EXPORT...", [this] { chooser = std::make_unique<juce::FileChooser> ("Export this colour scheme", whereSchemesGo().getChildFile (juce::File::createLegalFileName ((scheme::current().original() ? juce::String ("POLAR original") : scheme::current().name) + "_POLAR.json")), "*.json");
                                   juce::Component::SafePointer<ColourSheet> safe (this); chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [safe] (const juce::FileChooser& c) { if (safe != nullptr && c.getResult() != juce::File()) safe->exportFile (c.getResult()); }); });
        act ("SAVE AS...", [this] { ask ("Save as", schemefile::freeName (scheme::current().name.isEmpty() ? juce::String ("MY POLAR") : scheme::current().name), [this] (const juce::String& n) { saveAs (n); }); });
        act ("RENAME...", [this] { ask ("Rename", scheme::current().name, [this] (const juce::String& n) { rename (n); }); }, ! now.original());
        act ("DELETE...", [this] { juce::Component::SafePointer<ColourSheet> safe (this); showMenu ("DELETE THE COLOUR SCHEME " + scheme::current().name.toUpperCase() + "?", { { "DELETE IT", [safe] { if (safe != nullptr) safe->remove(); } }, { "CANCEL (KEEP IT)", [] {} } }); }, ! now.original());
        rows = std::max (1, (int) (r.getHeight() / rowH)); first = juce::jlimit (0, std::max (0, names.size() + 1 - rows), first);
        for (int i = first; i < std::min (names.size() + 1, first + rows); ++i)
        {
            const juce::String n = i == 0 ? juce::String() : names[i - 1];
            board.key (n.isEmpty() ? "ORIGINAL POLAR" : n.toUpperCase(), r.removeFromTop (rowH).withTrimmedBottom (S (6)), [this, n] { pick (n); }, n == now.name ? Board::Look::On : Board::Look::Normal);
        }
        repaint();
    }
    Board board;
    juce::StringArray names; juce::String said; bool bad = false;
    scheme::Scheme was; int first = 0, rows = 1;
    juce::Rectangle<float> box, titleArea, swatches;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Component::SafePointer<juce::Component> before;
};
} // namespace prv::ui
