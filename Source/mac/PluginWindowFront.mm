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
static void trace (const char* t) { if (auto& f = pluginWindowTrace()) f (t); }

void keepPluginWindowInFront (void* pluginWindow, void* appWindow)
{
    NSView* pv = (NSView*) pluginWindow;
    NSView* av = (NSView*) appWindow;
    NSWindow* pw = pv != nil ? [pv window] : nil;
    NSWindow* aw = av != nil ? [av window] : nil;
    if (pw == nil || aw == nil || pw == aw) return;
    trace ("attach");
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

// the plug-in's window never minimises itself, however it is asked (the yellow button, Cmd+M, a double-click on its title): macOS minimises a
// child window by minimising its parent, which is the app. JUCE's window class (every JUCE window's; it has no such methods of its own) is given
// the two requests: a window with a "put away" does that, any other - the app's own - does what AppKit always did.
// (NEW-088) never by changing the class of the window itself: it is on the screen by then, and AppKit may already be observing it (KVO), which
// changes its class too and relies on finding it as it left it
static char putAwayKey;
static void minimiseOrPutAway (id self, SEL cmd, id sender)
{
    if (PrvPluginWindowPutAway* t = objc_getAssociatedObject (self, &putAwayKey)) { [t putAway: sender]; return; }
    // what would have answered had we not been here: the first answer above the class that was given ours (never a subclass's own, which may have
    // called us; never simply NSWindow's, as a class in between may have its own)
    bool passed = false;
    for (Class c = object_getClass (self); c != Nil; c = class_getSuperclass (c))
    {
        const IMP f = class_getMethodImplementation (c, cmd);
        if (f == (IMP) minimiseOrPutAway) { passed = true; continue; }
        if (passed) { ((void (*) (id, SEL, id)) f) (self, cmd, sender); return; }
    }
}

void onPluginWindowMinimise (void* pluginWindow, std::function<void()> putAway)
{
    NSView* pv = (NSView*) pluginWindow;
    NSWindow* pw = pv != nil ? [pv window] : nil;
    if (pw == nil) return;
    trace ("minimise action");
    PrvPluginWindowPutAway* t = [[PrvPluginWindowPutAway alloc] init];
    t->action = std::move (putAway);
    objc_setAssociatedObject (pw, &putAwayKey, t, OBJC_ASSOCIATION_RETAIN_NONATOMIC);   // (it lives as long as the window: a button doesn't keep its target)
    if (NSButton* yellow = [pw standardWindowButton: NSWindowMiniaturizeButton])
    {
        [yellow setTarget: t];
        [yellow setAction: @selector (putAway:)];
    }
    // (`class`, not object_getClass: the window's own class even while it is observed. Never NSWindow itself: only a class made for the app)
    if (Class own = [pw class]; own != [NSWindow class] && own != [NSPanel class])
    {
        // (only ever added: a class that has its own is left as it is. The second window finds ours there already)
        for (SEL s : { @selector (miniaturize:), @selector (performMiniaturize:) })
            if (! class_addMethod (own, s, (IMP) minimiseOrPutAway, "v@:@") && class_getMethodImplementation (own, s) != (IMP) minimiseOrPutAway)
                trace ("minimise not taken");
    }
   #if ! __has_feature (objc_arc)
    [t release];
   #endif
}

void letPluginWindowGo (void* pluginWindow, void* appWindow)
{
    NSView* pv = (NSView*) pluginWindow;
    NSView* av = (NSView*) appWindow;
    NSWindow* pw = pv != nil ? [pv window] : nil;
    NSWindow* aw = av != nil ? [av window] : nil;
    if (pw == nil) return;
    trace ("let go");
    if (aw != nil && aw != pw && [aw isVisible] && ! [aw isMiniaturized] && ([pw isKeyWindow] || [NSApp keyWindow] == nil)) [aw makeKeyWindow];
    if (NSWindow* parent = [pw parentWindow]) [parent removeChildWindow: pw];
}

static id escapeMonitor = nil;
static bool escapeInside = false, escapeOff = false;
void watchEscape (std::function<bool()> take)
{
    trace (take ? "watch" : "unwatch");
    if (escapeInside && ! take) { escapeOff = true; return; }   // (called from the monitor itself: it goes when it has answered)
    if (escapeMonitor != nil) { [NSEvent removeMonitor: escapeMonitor]; escapeMonitor = nil; }
    if (! take) return;
    escapeMonitor = [NSEvent addLocalMonitorForEventsMatchingMask: NSEventMaskKeyDown handler: ^NSEvent* (NSEvent* e)
    {
        const auto mods = [e modifierFlags] & (NSEventModifierFlagCommand | NSEventModifierFlagOption | NSEventModifierFlagControl | NSEventModifierFlagShift);
        if ([e keyCode] == 53 && mods == 0) 
        {
            auto f = take;
            escapeInside = true; const bool used = f(); escapeInside = false;
            if (escapeOff) { escapeOff = false; dispatch_async (dispatch_get_main_queue(), ^{ if (escapeMonitor != nil) { [NSEvent removeMonitor: escapeMonitor]; escapeMonitor = nil; } }); }
            if (used) return nil;
        }   // (53: Esc. Every other key goes where it was going)
        return e;
    }];
}
}
