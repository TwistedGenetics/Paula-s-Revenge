// Paula's Revenge - (Test Build 4 owner feedback, NEW-038) a plug-in's window kept in front of the app's window (the Mac)
#import <Cocoa/Cocoa.h>
#import <objc/runtime.h>
#include "../PluginWindowFront.h"
#include <cstring>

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
// child window by minimising its parent, which is the app. A class of its own, made from the window's as it is, with only these two changed
static char putAwayKey;
static void putAwayInstead (id self, SEL, id sender)
{
    PrvPluginWindowPutAway* t = objc_getAssociatedObject (self, &putAwayKey);
    if (t != nil) [t putAway: sender];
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
    Class was = object_getClass (pw);
    const char* base = class_getName (was);
    if (strncmp (base, "PrvPutAway_", 11) != 0)
    {
        NSString* name = [NSString stringWithFormat: @"PrvPutAway_%s", base];
        Class own = objc_getClass ([name UTF8String]);
        if (own == Nil && (own = objc_allocateClassPair (was, [name UTF8String], 0)) != Nil)
        {
            class_addMethod (own, @selector (miniaturize:), (IMP) putAwayInstead, "v@:@");
            class_addMethod (own, @selector (performMiniaturize:), (IMP) putAwayInstead, "v@:@");
            objc_registerClassPair (own);
        }
        if (own != Nil) object_setClass (pw, own);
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
