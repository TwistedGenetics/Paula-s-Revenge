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
    if (pw == nil || aw == nil || pw == aw) return;
    // allowed over the app's window in full screen (and never a full-screen window itself: primary and auxiliary can't be
    // set together)
    NSWindowCollectionBehavior b = [pw collectionBehavior];
    b &= ~(NSWindowCollectionBehavior) NSWindowCollectionBehaviorFullScreenPrimary;
    b |= NSWindowCollectionBehaviorFullScreenAuxiliary;
    [pw setCollectionBehavior: b];
    // a child window of the app's: always in front of it, on its space (full screen included), minimised and hidden with
    // it; it can be moved on its own, and other apps' windows are not covered
    if ([pw parentWindow] != aw) [aw addChildWindow: pw ordered: NSWindowAbove];
}
}
