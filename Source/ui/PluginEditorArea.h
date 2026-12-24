// Paula's Revenge - (Test Build 4 owner feedback: NEW-037, NEW-038, PG-025) the shared place for a hosted plug-in's own
// editor in a page, and its DETACHed window: the FX page's slots and the instrument plug-in page use the same one
#pragma once

#include <JuceHeader.h>
#include "../PluginHost.h"
#include <set>
#include <map>

namespace prv::ui
{
// One mechanism for effect and instrument plug-ins (the host keeps the rules: PluginHost::Presenter):
//  - the editor is made while this area is on the screen and its place (an FX slot, an instrument) holds a loaded plug-in,
//    and goes when either stops: the page left, another slot or instrument, the plug-in replaced or removed, a new song.
//    The plug-in is never made again, reset or changed by any of this: only its editor comes and goes
//  - it looks again whenever the host says plug-ins were made, replaced or removed (a load, a background load finishing,
//    DEFAULTS, UNDO, a song) and whenever it comes on or goes off the screen, through any parent: no polling, no delays
//  - DETACH: the editor in its own window, in front of the app's; the place remembers it while the page is left.
//    ATTACH, or closing that window: back in the page. A detached plug-in that is replaced gets its window again
//  - the editor keeps its own shape: its own size when it fits; made smaller, in proportion, by the plug-in itself when
//    it can be resized - a hosted view is never stretched, cropped or scaled from outside (the generic editor, drawn by
//    the app, is scaled)
//  - (Test Build 5 review: NEW-040 / NEW-041) one rule for effects and instruments, AU, AUv3 and VST3, whenever the editor
//    is to be in the page (loaded, the page entered, ATTACH, its own size arriving or changing late): in the page if it
//    fits; else the page's expanded view (EXPAND lights); still too big, its own window, visible, and the page says why.
//    ATTACH on one that can't come in keeps its window. Only a window the owner closed by hand is not opened again unasked
//    (the page says it is too big; DETACH opens it). Never: the plug-in made again, reset or changed
class PluginEditorArea : public juce::Component, public PluginHost::Presenter, private juce::ComponentListener
{
public:
    // (Modulation V4, MOD-V4 C, M-9; owner 23 Dec 2026 - CLAUDE.md's revised rule) a hosted plug-in's editor opens in its own floating window,
    // never in the page: a place shown with a loaded plug-in opens its window (once - closed by hand, it stays closed until OPEN), ATTACH /
    // EXPAND are gone, the window comes back where it was. Its plug-in is never made again, reset or changed by any of this. Off only for
    // the historical presentation tests (PW.4 and earlier builds: embed / DETACH / ATTACH / EXPAND), kept for traceability
    inline static bool floatingOnly = true;
    explicit PluginEditorArea (PluginHost&);
    ~PluginEditorArea() override;

    // the page says what is here
    std::function<int()> currentPlace;                                    // the place shown (-1: none)
    std::function<juce::AudioPluginInstance* (int place)> instanceAt;      // its loaded plug-in, or null
    std::function<juce::String (int place)> titleFor;                      // its window's title
    std::function<void()> onStateChanged;                                  // DETACH / ATTACH / closed / too big: the page's key and note
    std::function<bool()> canExpand;                                       // the page has an expanded view and isn't in it (or null)
    std::function<void (bool)> expandPage;                                 // ... into it / back (laid out at once)

    void refresh();                          // look again (another place, or the page laid out)
    bool isDetached (int place) const { return detached.count (place) > 0; }
    void setDetached (int place, bool);      // DETACH / ATTACH
    bool tooBig() const { return tooBigPlace >= 0 && currentPlace && tooBigPlace == currentPlace(); }   // (its editor doesn't fit the page)
    juce::AudioProcessorEditor* editor() const { return ed.get(); }        // the embedded editor (tests)
    juce::AudioPluginInstance* embeddedInstance() const { return edFx; }
    juce::Point<int> naturalSize() const { return natural; }
    bool hasWindow (int place) const;        // its window is open
    bool closedByHandAt (int place) const { return closedByHand.count (place) > 0; }   // (floating only; tests)
    void stop();                             // (the page going: the editor and the windows this area opened go; no more calls to the page)
    uint32_t editorsMade = 0;                // (tests: how many editors this area has made)
    uint32_t staleCallbacks = 0;             // (tests: posted moves dropped because things had changed meanwhile)
    uint32_t expandTries = 0;                // (tests: how often the page's expanded view was tried for an editor too big for it)

    // PluginHost::Presenter
    void releaseEditorFor (juce::AudioPluginInstance&) override;
    bool holdsEditorFor (juce::AudioPluginInstance& fx) const override { return ed != nullptr && edFx == &fx; }
    void windowClosed (juce::AudioPluginInstance&, int place) override;
    void windowLost (int place) override;
    void detachRequested (juce::AudioPluginInstance&) override;
    void instancesChanged (bool newSong) override;

    void resized() override;

private:
    PluginHost& host;
    std::unique_ptr<juce::AudioProcessorEditor> ed;
    juce::AudioPluginInstance* edFx = nullptr;
    int edPlace = -1;
    std::set<int> detached;                                   // places whose editor is in its window
    std::set<int> closedByHand;                               // (floating only) ... whose window the owner closed: not opened again unasked
    std::set<int> reopen;                                     // ... whose window went with its plug-in (open again for the new one)
    int tooBigPlace = -1;                                     // the place whose editor didn't fit (in its window instead)
    juce::AudioPluginInstance* tooBigFx = nullptr;            // ... and its plug-in
    juce::AudioPluginInstance* declinedTooBig = nullptr;      // too big, its window closed by hand: not opened again unasked
    juce::Point<int> tooBigNatural;                           // (its size: tried in the page again once the page is that big)
    bool tooBigResizable = false;
    juce::Point<int> natural;                                 // the editor's own size (its latest own choice)
    bool laying = false, refreshing = false, again = false, expanding = false;
    int fights = 0;                                           // (the plug-in answering our size with another, in a row)
    uint32_t generation = 0;                                  // (a posted move to the window checks it is still current)
    struct Watch;
    std::unique_ptr<Watch> watch;                             // on the screen or not, through any parent
    void releaseEditor();
    bool layoutEditor();                                      // false: too big for the page, and it can't be made smaller
    void openWindowFor (int place, juce::AudioPluginInstance&);
    void moveTooBigToWindow();
    void clearTooBig();
    bool tryExpanded();                                       // the page's expanded view, if the editor fits it there
    bool fitsInPage (juce::AudioPluginInstance&, int place);  // (ATTACH) its editor as it is now would fit (expanded if need be)
    enum class TooBig { grew, pageSmaller, fights };
    void postTooBig (TooBig);
    void changed() { if (onStateChanged) onStateChanged(); }
    void componentMovedOrResized (juce::Component&, bool wasMoved, bool wasResized) override;
    void componentBeingDeleted (juce::Component&) override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditorArea)
};
} // namespace prv::ui
