// (TB4 owner feedback, native validation) what a hosted plug-in's editor really is on the screen: its native view (an NSView,
// an HWND, an X11 window) embedded in the app's window, and a DETACHed editor's window. Test tools only.
#pragma once
#include <JuceHeader.h>
#include <exception>
#include <string>

namespace prv_native
{
struct ViewState
{
    bool found = false;       // a native view hosts the editor (else the editor is drawn by JUCE alone)
    bool inAppWindow = false; // that view is in the app's own window
    bool shown = false;       // not hidden (by itself or a parent)
    int w = 0, h = 0;         // its size on the screen (points)
    juce::String kind;        // NSView / HWND / X11
};
ViewState embeddedView (juce::Component& editor, juce::Component& appWindow);

struct WindowState
{
    bool known = false;            // the platform reports it (the Mac; elsewhere only JUCE's own view)
    bool visible = false;          // shown, not minimised
    bool onActiveSpace = false;    // (the Mac) on the desktop space in use
    bool unobscured = false;       // (the Mac) at least partly visible on the screen
    bool appUnobscured = false;    // (the Mac) the app's window too (both false: the screen itself isn't being shown - a locked
                                   //  or headless session - so occlusion can't be judged)
    bool inFrontOfApp = false;     // above the app's window
    int level = 0, appLevel = 0;   // (the Mac) window levels
};
WindowState pluginWindow (juce::Component& window, juce::Component& appWindow);

// the window as on the screen, native views included (the Mac: screencapture of that window; elsewhere: false)
bool captureWindow (juce::Component& window, const juce::File& png);

// (Checkpoint 13 review: plug-in windows with app switching, full screen and focus)
bool activateApp();                              // this process the active app (the Mac: a regular app, brought forward)
bool appIsActive();                              // (elsewhere: true)
bool switchToOtherApp();                         // another app brought forward (the Mac: Finder); false if it can't be done here
bool hasKeyFocus (juce::Component& window);      // the window has the keyboard (the Mac: its NSWindow is the key window)
juce::String focusState (juce::Component& appWindow);   // (NEW-043) the system's own view of the focus, for a failure's state line
                                                        // (Windows: GetFocus / foreground / active window; elsewhere empty)
bool setFullScreen (juce::Component& window, bool on);   // the Mac's own full screen for that window (false: not done here)
bool isFullScreen (juce::Component& window);
// (PW.7, A8) the Mac's own minimising: a press of the window's yellow button, or the system's request (Cmd+M). Elsewhere: false / nothing
juce::String windowsAt (juce::Point<float> screen);   // (NEW-093) the Mac: every program's windows at a point of the screen, front first, with owner, layer and place. Elsewhere: empty
bool onlyOthersOver (juce::Component& window, juce::Point<float> screen);   // ... true: something is over the window there, and none of it is this program's. Elsewhere: false
void raiseAboveAll (juce::Component& window);   // ... that window above every program's, till it closes. Elsewhere: nothing
bool canMinimise();
void minimise (juce::Component& window, bool byRequest);
struct AppState { bool shown = false, minimised = false, onActiveSpace = false, fullScreen = false; juce::String said; };
AppState appWindow (juce::Component& window);
// (NEW-088) an exception in words; the Mac's own (NSException) by its name, reason and where it was raised
std::string whatWasThrown (std::exception_ptr);
// the Mac: from here on every NSException is said when it is raised (name, reason, where), also one that AppKit or a message loop then swallows
void watchExceptions();
int exceptionsRaised();   // how many so far; elsewhere 0
}
