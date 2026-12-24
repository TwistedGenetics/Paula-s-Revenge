// Paula's Revenge - (Test Build 4 owner feedback, NEW-038) a plug-in's window kept in front of the app's window (the Mac)
#import <Cocoa/Cocoa.h>
#import <objc/runtime.h>
#include "../PluginWindowFront.h"

// (PW.6, UI-01) the yellow button of a plug-in's window: what it does instead of minimising
@interface PrvPluginWindowPutAway : NSObject
{
@public
    std::function<void()> action;
}
- (void) putAway: (id) sender;
@end

@implementation PrvPluginWindowPutAway
- (void) putAway: (id) sender
{
    (void) sender;
    auto f = action;   // (a copy: the window may go meanwhile)
    if (f) f();
}
@end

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

void onPluginWindowMinimise (void* pluginWindow, std::function<void()> putAway)
{
    NSView* pv = (NSView*) pluginWindow;
    NSWindow* pw = pv != nil ? [pv window] : nil;
    NSButton* yellow = pw != nil ? [pw standardWindowButton: NSWindowMiniaturizeButton] : nil;
    if (yellow == nil) return;
    PrvPluginWindowPutAway* t = [[PrvPluginWindowPutAway alloc] init];
    t->action = std::move (putAway);
    [yellow setTarget: t];
    [yellow setAction: @selector (putAway:)];
    static char key;
    objc_setAssociatedObject (pw, &key, t, OBJC_ASSOCIATION_RETAIN_NONATOMIC);   // (it lives as long as the window: a button doesn't keep its target)
   #if ! __has_feature (objc_arc)
    [t release];
   #endif
}
}
