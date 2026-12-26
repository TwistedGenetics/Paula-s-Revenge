// Paula's Revenge - (Test Build 4 owner feedback, NEW-038) a plug-in's window kept in front of the app's window
#pragma once
#include <functional>

namespace prv
{
// pluginWindow / appWindow: the two windows' native handles (ComponentPeer::getNativeHandle). Called before the plug-in's
// window is first shown. The Mac: a child window of the app's window - always in front of it, on its space (full screen
// included), minimised with it, movable on its own. Windows: owned by the app's window (above it, minimised with it).
// Elsewhere: nothing (the window is brought to the front).
void keepPluginWindowInFront (void* pluginWindow, void* appWindow);
// (PW.6, UI-01: minimising one left a black screen) the Mac: its yellow button calls `putAway` instead of minimising it into the Dock. The
// window is a child of the app's window (and shares its space in full screen), which macOS doesn't minimise on its own. Elsewhere: nothing
void onPluginWindowMinimise (void* pluginWindow, std::function<void()> putAway);
// (PW.7, the owner's test A8: put away with the app in full screen, the whole app went to the Dock) called just before that window is hidden.
// The Mac: hiding a child window that is still attached and has the keyboard can take its parent, or the full-screen space, with it - so the
// app's window is given the keyboard first, then the plug-in's window is let go of it (keepPluginWindowInFront attaches it again). Elsewhere: nothing
void letPluginWindowGo (void* pluginWindow, void* appWindow);
// (PW.7, D3) every key pressed anywhere in the app is shown to `take` first while it is set; true: used up. Only this reaches Esc typed in a
// plug-in's own (native) editor, which keeps its keys to itself. An editor that runs in another process isn't seen. {}: off. Elsewhere: nothing
void watchEscape (std::function<bool()> take);
// (tests) every call of the four above, in order: "attach", "minimise action", "let go", "watch", "unwatch"
std::function<void (const char*)>& pluginWindowTrace();
}
