// Paula's Revenge - (Test Build 4 owner feedback, NEW-038) a plug-in's window kept in front of the app's window (the Mac)
#import <Cocoa/Cocoa.h>
#include "../PluginWindowFront.h"

namespace prv
{
void keepPluginWindowInFront (void* pluginWindow, void* appWindow)
{
    NSView* pv = (NSView*) pluginWindow;
    NSView* av = (NSView*) appWindow;
    NSWindow* pw = pv != nil ? [pv window] : nil;
    NSWindow* aw = av != nil ? [av window] : nil;
    if (pw == nil || pw == aw) return;
    // a floating window of this app: above its own windows (the main window included) while the app is in front, hidden
    // with the app when another one comes forward (no plug-in window over other apps)
    [pw setLevel: NSFloatingWindowLevel];
    [pw setHidesOnDeactivate: YES];
    // allowed over the app's window in full screen, and shown on the space in use (not left on another desktop). (Full
    // screen primary and auxiliary can't be set together: a plug-in window is never a full-screen window of its own)
    NSWindowCollectionBehavior b = [pw collectionBehavior];
    b &= ~(NSWindowCollectionBehavior) (NSWindowCollectionBehaviorFullScreenPrimary | NSWindowCollectionBehaviorCanJoinAllSpaces);
    b |= NSWindowCollectionBehaviorFullScreenAuxiliary | NSWindowCollectionBehaviorMoveToActiveSpace;
    [pw setCollectionBehavior: b];
}
}
