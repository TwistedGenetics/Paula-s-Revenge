// Paula's Revenge - (Test Build 4 owner feedback, NEW-038) a plug-in's window kept in front of the app's window
#pragma once

namespace prv
{
// pluginWindow / appWindow: the two windows' native handles (ComponentPeer::getNativeHandle). Called before the plug-in's
// window is first shown. The Mac: a floating window of this app - above its windows while the app is in front, hidden with
// it when another app comes forward, allowed over the app's window in full screen and shown on the space in use. Windows:
// owned by the app's window (above it, minimised with it). Elsewhere: nothing (the window is brought to the front).
void keepPluginWindowInFront (void* pluginWindow, void* appWindow);
}
