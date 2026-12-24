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
}
