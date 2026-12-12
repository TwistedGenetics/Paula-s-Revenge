// Paula's Revenge - (Test Build 4 owner feedback, NEW-038) a plug-in's window kept in front of the app's window
#pragma once

namespace prv
{
// pluginWindow / appWindow: the two windows' native handles (ComponentPeer::getNativeHandle). Called before the plug-in's
// window is first shown. The Mac: a child window of the app's window - always in front of it, on its space (full screen
// included), minimised with it, movable on its own. Windows: owned by the app's window (above it, minimised with it).
// Elsewhere: nothing (the window is brought to the front).
void keepPluginWindowInFront (void* pluginWindow, void* appWindow);
}
