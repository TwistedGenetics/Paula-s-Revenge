// Paula's Revenge - (Modulation V4, MOD-V4 B; rebuilt in PW.6 to the approved design, docs/design/unified-modulation-pw6) the modulation dock:
// a bank's LFO 1-8, DRAW 1-4 and ENV 1-8 along the bottom of a focused page - an instrument's (EDIT, PARAMS and its four inserts share one
// bank) or a mixer channel's (its strip's controls and its inserts). The same component everywhere: the sources' tabs in two rows (a tab is
// dragged onto a control to map it), the source's graph (drawn from the engine; DRAW's edited in place), its settings, and the controls it
// moves, each with its own amount. Everything is edited through BankEdit (one undo step per gesture). The source picked here is the one a
// ring drags.
#pragma once

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "Widgets.h"
#include "ModGraph.h"
#include "ModDrop.h"
#include "DockField.h"

namespace prv::ui
{
class BankDock : public juce::Component
{
public:
    explicit BankDock (PaulaProcessor&);
    ~BankDock() override;

    void setBank (int bank);                 // 0 .. 62 an instrument's, kMixerBank PW.5's mixer bank, kChanBank0 + n a mixer channel's (-1: none - the dock says why)
    int  bank() const { return shownBank; }
    void selectSource (int source);          // 0 .. 19 (LFO 1-8, DRAW 1-4, ENV 1-8)
    int  source() const { return sel; }
    void refresh();                          // follows the song (the bank, its routes)
    void tick();                             // live values: the graph's output (repaints only on a change)
    int  preferredHeight() const;            // its header and body at the window's scale

    // what starts the source again (PW.6: TRIGGER, then FROM for a track's or an instrument's notes)
    juce::String triggerText() const;        // "FREE", "TRACK 2", "INSTRUMENT 05", "TRACK ANY" ...
    void setTrigger (ModTrig);
    void setTriggerTrack (int track);        // 0 .. 15, -1 any track (TRACK)
    void setTriggerInstrument (int instr);   // 0 .. 62, -1 the bank's own (INSTRUMENT)
    // a tab let go over a control: mapped, or said why not (as the mouse does it; tests)
    bool dropSource (int source, const ModTargetRef&);

    // (tests) what it shows
    juce::StringArray tabNames() const;
    bool tabMarked (int source) const;       // the source has routes
    juce::Rectangle<int> tabBounds (int source) const;
    juce::StringArray fieldNames() const;
    DockField* field (const juce::String&) const;
    juce::StringArray routeNames() const;
    PixSlider* routeAmount (int row) const;  // a route's amount slider (rows in route order)
    ModGraph& graph() { return *graphView; }
    juce::String statusText() const { return lastStatus; }

    std::function<void (const juce::String&)> onStatus;
    std::function<void (int source)> onSourcePicked;
    std::function<void()> onMatrix;                          // MATRIX: the project's modulation
    std::function<void (int bank, int source, int route)> onOpenRoute;   // a destination's OPEN: the page it is on

    void paint (juce::Graphics&) override;
    void resized() override;

    PixButton previewBtn { "PREVIEW", true };   // (MOD-V4 D, M-10: stopped, the bank's sources run for the markers only - BankPreview)
    PixButton matrixBtn { "MATRIX" };
    PixButton closeBtn { "CLOSE" };             // the mixer's: back to the whole mixer
    PixButton focusBtn { "FOCUS" };             // (PW.7, the approved dock) a larger graph and settings / BALANCED again
    PixButton foldBtn { "-" };                  // folded to its heading, or open again
    enum class Size { Folded, Balanced, Focus };
    static Size& wanted();                      // how the user keeps it (this computer's preference, never the song's)
    Size size() const;                          // as it is shown now (the mixer's is never folded: its - closes MODULATION)
    std::function<void (Size)> onSize;          // asked for: the editor lays itself out again
    std::function<void()> onClose;
    bool closable = true;                     // (the mixer with its dock open: CLOSE; an insert's page: fixed)
    void pickShape (int shape);              // (LFO) SHAPE: SINE .. S&H (0 .. 5)

    // (PW.8 B) the picked slope's own bend, at the foot of the destinations while a DRAW is shown
    bool slopeShown() const { return size() != Size::Folded && graphView->drawEditor(); }
    PixButton bendLess { "-" }, bendMore { "+" }, bendDown { "BEND DOWN" }, bendLinear { "LINEAR" }, bendUp { "BEND UP" };
    struct BendBar;
    std::unique_ptr<BendBar> bendBar;
    juce::Component& slopeBar() const;            // (tests: its bar, and the bend it shows)
    float slopeBarShows() const;
    void setSlopeBend (float bend, bool merge);   // as the keys and the bar do

private:
    PaulaProcessor& proc;
    int shownBank = -1, sel = 0;
    struct Tab;
    std::unique_ptr<Tab> tabs[kBankSources];
    std::unique_ptr<ModDropMark> mark;
    std::unique_ptr<ModGraph> graphView;
    std::vector<std::unique_ptr<DockField>> fields;
    struct RouteRow;
    std::vector<std::unique_ptr<RouteRow>> rows;
    juce::Viewport routeView;
    juce::Component routeList;
    juce::Rectangle<float> sourcesArea, headArea, lfoWord, drawWord, envWord, fieldsArea, routesArea, routesHead, hintArea;
    juce::String lastStatus;
    juce::Rectangle<float> slopeArea, slopeHead, slopeName, slopeTip;
    void syncSlope();
    juce::int64 editingKey = -1;             // whose DrawEdit the graph has
    juce::String shapeKey;                   // what the fields and rows were built for
    void say (const juce::String&);
    juce::String buildKey() const;
    void rebuild();
    void syncValues();
    const Modulator& current() const;        // as shown (a source never used: as a new one)
    void editSource (const juce::String& label, bool merge, std::function<void (Modulator&)>);
    void layoutFields();
    int fieldCols (float width) const;
    DockField& addField (const juce::String& name, DockField::Kind);
    void dragSource (int source, juce::Point<float> inTop, bool done);
    void mouseDown (const juce::MouseEvent&) override { gripped = false; }
    void mouseDrag (const juce::MouseEvent&) override;      // its top edge: up a size, down a size
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void askSize (Size);
    bool gripped = false;
    friend struct Tab;
};
} // namespace prv::ui
