// (NEW-088) the Mac only: the app's own window code (Source/mac/PluginWindowFront.mm, or an older copy of it) on plain AppKit windows of a class made
// at run time, as JUCE makes its own - without JUCE or the app, so it builds in seconds. Every window is opened, asked to minimise, put away, brought back
// and closed, hundreds of times, with and without observers (KVO), which AppKit also uses. A fault here is a fault of that file alone.
//   clang++ -std=c++20 -DWINDOW_FILE='"...PluginWindowFront.mm"' -framework Cocoa tools/gui_audit/window_probe.mm -o window_probe; ./window_probe <windows>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <execinfo.h>
#include <functional>
#include WINDOW_FILE
#import <objc/objc-exception.h>

namespace prv { std::function<void (const char*)>& pluginWindowTrace() { static std::function<void (const char*)> f; return f; } }

static int bad = 0, raised = 0;
static const char* doing = "start";
static objc_exception_preprocessor before = nullptr;
static void stack() { void* f[40]; const int n = backtrace (f, 40); if (char** s = backtrace_symbols (f, n)) { for (int i = 1; i < n; ++i) std::printf ("      %.170s\n", s[i]); std::free (s); } std::fflush (stdout); }
static id onRaise (id e)
{
    if (++raised <= 5) { std::printf ("EXCEPTION RAISED while: %s\n  %s: %s\n", doing, [[e description] UTF8String], class_getName (object_getClass (e))); stack(); }
    return before != nullptr ? before (e) : e;
}
static void check (bool ok, const char* what) { if (! ok) { ++bad; std::printf ("FAIL %s (while: %s)\n", what, doing); std::fflush (stdout); } }
static void spin (double s)
{
    NSDate* end = [NSDate dateWithTimeIntervalSinceNow: s];
    do { @autoreleasepool { if (NSEvent* e = [NSApp nextEventMatchingMask: NSEventMaskAny untilDate: [NSDate dateWithTimeIntervalSinceNow: 0.002] inMode: NSDefaultRunLoopMode dequeue: YES]) [NSApp sendEvent: e]; } }
    while ([end timeIntervalSinceNow] > 0);
}

@interface PrvProbeObserver : NSObject
@end
@implementation PrvProbeObserver
- (void) observeValueForKeyPath: (NSString*) k ofObject: (id) o change: (NSDictionary*) c context: (void*) x { (void) k; (void) o; (void) c; (void) x; }
@end

static BOOL yes (id, SEL) { return YES; }
static NSWindow* make (Class cls, NSRect r)
{
    NSWindow* w = [[cls alloc] initWithContentRect: r styleMask: NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable
                                           backing: NSBackingStoreBuffered defer: YES];
    [w setReleasedWhenClosed: YES]; [w retain];   // (as JUCE's peer does)
    return w;
}

int main (int argc, char** argv)
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    const int windows = argc > 1 ? std::atoi (argv[1]) : 200;
    @autoreleasepool
    {
        [NSApplication sharedApplication]; [NSApp setActivationPolicy: NSApplicationActivationPolicyRegular]; [NSApp finishLaunching]; [NSApp activateIgnoringOtherApps: YES];
        before = objc_setExceptionPreprocessor (onRaise);
        Class cls = objc_allocateClassPair ([NSWindow class], "PrvProbeWindow_1a2b3c", 0);
        class_addMethod (cls, @selector (canBecomeKeyWindow), (IMP) yes, "c@:"); objc_registerClassPair (cls);
        NSWindow* app = make (cls, NSMakeRect (60, 60, 900, 600)); [app makeKeyAndOrderFront: nil]; spin (0.5);
        PrvProbeObserver* eye = [[PrvProbeObserver alloc] init];
        for (int i = 0; i < windows; ++i)
        @autoreleasepool
        {
            const int kind = i % 4;   // 0: not observed; 1: observed before our code sees it; 2: after; 3: both
            const bool large = (i % 3) == 0;
            doing = "making the window";
            NSWindow* w = make (cls, large ? NSMakeRect (40, 40, 1300, 900) : NSMakeRect (120, 120, 480, 220)); NSView* v = [w contentView];
            if (kind & 1) { doing = "observing it first"; [w addObserver: eye forKeyPath: @"title" options: 0 context: nullptr]; }
            __block int asked = 0; int* count = &asked;
            const char* was = object_getClassName (w);
            doing = "keepPluginWindowInFront"; prv::keepPluginWindowInFront (v, [app contentView]);
            doing = "showing it"; [w makeKeyAndOrderFront: nil];
            doing = "onPluginWindowMinimise"; prv::onPluginWindowMinimise (v, [count] { ++*count; });
            if (i < 4) std::printf ("window %d (%s): class %s -> %s\n", i, large ? "large" : "small", was, object_getClassName (w));
            if (kind & 2) { doing = "observing it afterwards"; [w addObserver: eye forKeyPath: @"frame" options: 0 context: nullptr]; [w addObserver: eye forKeyPath: @"visible" options: 0 context: nullptr]; }
            spin (0.01);
            doing = "a new title"; [w setTitle: [NSString stringWithFormat: @"Plug-in %d", i]];
            doing = "miniaturize:"; [w miniaturize: nil]; check (asked == 1, "miniaturize: is put away instead");
            doing = "performMiniaturize:"; [w performMiniaturize: nil]; check (asked == 2, "performMiniaturize: is put away instead");
            check (! [w isMiniaturized] && ! [app isMiniaturized], "neither window went to the Dock");
            doing = "letPluginWindowGo"; prv::letPluginWindowGo (v, [app contentView]); [w orderOut: nil]; spin (0.005);
            check ([app isVisible] && [w parentWindow] == nil, "put away: the app's window stays, and lets go of it");
            doing = "bringing it back"; prv::keepPluginWindowInFront (v, [app contentView]); [w makeKeyAndOrderFront: nil]; spin (0.005);
            if (kind & 1) { doing = "removing the first observer"; [w removeObserver: eye forKeyPath: @"title"]; }
            if (kind & 2) { doing = "removing the later observers"; [w removeObserver: eye forKeyPath: @"frame"]; [w removeObserver: eye forKeyPath: @"visible"]; }
            doing = "closing it"; [w setContentView: nil]; [w close]; [w release];
            doing = "after closing"; spin (0.005);
        }
        // the app's own window still minimises as it always did, by both ways
        for (int way = 0; way < 2; ++way)
        {
            doing = way == 0 ? "the app's window: miniaturize:" : "the app's window: performMiniaturize:";
            if (way == 0) [app miniaturize: nil]; else [app performMiniaturize: nil];
            for (int t = 0; t < 40 && ! [app isMiniaturized]; ++t) spin (0.1);
            check ([app isMiniaturized], "the app's own window goes to the Dock when asked");
            [app deminiaturize: nil]; for (int t = 0; t < 40 && [app isMiniaturized]; ++t) spin (0.1);
            check (! [app isMiniaturized], "and comes back");
        }
        doing = "the end";
    }
    std::printf ("window_probe: %d windows, %d exceptions raised, %d failed: %s\n", windows, raised, bad, bad == 0 && raised == 0 ? "PASSED" : "NOT PASSED");
    return bad == 0 && raised == 0 ? 0 : 1;
}
