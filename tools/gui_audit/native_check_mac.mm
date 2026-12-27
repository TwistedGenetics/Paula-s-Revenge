// (TB4 owner feedback, native validation) the Mac: the NSView hosting a plug-in's editor, and its DETACHed window, as the
// window server has them; a window captured as on the screen (screencapture -l, native views included)
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <execinfo.h>
#include <unistd.h>
#import <objc/objc-exception.h>
#import <Cocoa/Cocoa.h>
#include "native_check.h"

namespace prv_native
{
static juce::NSViewComponent* findNative (juce::Component& c)
{
    if (auto* n = dynamic_cast<juce::NSViewComponent*> (&c); n != nullptr && n->getView() != nullptr) return n;
    for (auto* ch : c.getChildren())
        if (auto* f = findNative (*ch)) return f;
    return nullptr;
}

static NSWindow* nsWindowOf (juce::Component& c)
{
    auto* peer = c.getTopLevelComponent()->getPeer();
    if (peer == nullptr) return nil;
    return [(NSView*) peer->getNativeHandle() window];
}

ViewState embeddedView (juce::Component& editor, juce::Component& appWindow)
{
    ViewState s;
    s.kind = "NSView";
    if (auto* n = findNative (editor))
    {
        NSView* v = (NSView*) n->getView();
        s.found = true;
        s.inAppWindow = [v window] != nil && [v window] == nsWindowOf (appWindow);
        s.shown = ! [v isHiddenOrHasHiddenAncestor] && n->isShowing();
        const auto f = [v frame];
        s.w = (int) f.size.width; s.h = (int) f.size.height;
    }
    return s;
}

WindowState pluginWindow (juce::Component& window, juce::Component& appWindow)
{
    WindowState s;
    NSWindow* w = nsWindowOf (window);
    NSWindow* a = nsWindowOf (appWindow);
    if (w == nil) return s;
    s.known = true;
    s.visible = [w isVisible] && ! [w isMiniaturized];
    s.onActiveSpace = [w isOnActiveSpace];
    s.unobscured = ([w occlusionState] & NSWindowOcclusionStateVisible) != 0;
    s.appUnobscured = a != nil && ([a occlusionState] & NSWindowOcclusionStateVisible) != 0;
    s.level = (int) [w level];
    s.appLevel = a != nil ? (int) [a level] : 0;
    // in front of the app's window: a higher level, or the same level and nearer the front
    s.inFrontOfApp = a != nil && (s.level > s.appLevel || (s.level == s.appLevel && [w orderedIndex] < [a orderedIndex]));
    return s;
}

bool captureWindow (juce::Component& window, const juce::File& png)
{
    NSWindow* w = nsWindowOf (window);
    if (w == nil) return false;
    png.deleteFile();
    juce::ChildProcess p;
    if (! p.start (juce::StringArray { "/usr/sbin/screencapture", "-x", "-o", "-l" + juce::String ((int) [w windowNumber]), png.getFullPathName() })) return false;
    p.waitForProcessToFinish (15000);
    return png.existsAsFile() && png.getSize() > 1000;
}

bool activateApp()
{
    [NSApp setActivationPolicy: NSApplicationActivationPolicyRegular];
    [NSApp activateIgnoringOtherApps: YES];
    return true;
}

bool appIsActive() { return [NSApp isActive]; }

bool switchToOtherApp()
{
    NSArray* finder = [NSRunningApplication runningApplicationsWithBundleIdentifier: @"com.apple.finder"];
    if ([finder count] == 0) return false;
    return [(NSRunningApplication*) [finder firstObject] activateWithOptions: NSApplicationActivateIgnoringOtherApps];
}

bool hasKeyFocus (juce::Component& window)
{
    NSWindow* w = nsWindowOf (window);
    return w != nil && [w isKeyWindow];
}
juce::String focusState (juce::Component&) { return {}; }   // (the Mac: hasKeyFocus is the key window itself)

bool setFullScreen (juce::Component& window, bool on)
{
    NSWindow* w = nsWindowOf (window);
    if (w == nil) return false;
    if ((([w styleMask] & NSWindowStyleMaskFullScreen) != 0) == on) return true;
    if (on) [w setCollectionBehavior: ([w collectionBehavior] & ~(NSWindowCollectionBehavior) NSWindowCollectionBehaviorFullScreenAuxiliary)
                                        | NSWindowCollectionBehaviorFullScreenPrimary];
    [w toggleFullScreen: nil];
    return true;
}

bool isFullScreen (juce::Component& window)
{
    NSWindow* w = nsWindowOf (window);
    return w != nil && ([w styleMask] & NSWindowStyleMaskFullScreen) != 0;
}

bool canMinimise() { return true; }
void minimise (juce::Component& window, bool byRequest)
{
    NSWindow* w = nsWindowOf (window);
    if (w == nil) return;
    if (byRequest) { [w performMiniaturize: nil]; return; }
    if (NSButton* b = [w standardWindowButton: NSWindowMiniaturizeButton]) [b performClick: nil];
}
AppState appWindow (juce::Component& window)
{
    AppState s;
    NSWindow* w = nsWindowOf (window);
    if (w == nil) { s.said = "no window"; return s; }
    s.shown = [w isVisible]; s.minimised = [w isMiniaturized]; s.onActiveSpace = [w isOnActiveSpace]; s.fullScreen = ([w styleMask] & NSWindowStyleMaskFullScreen) != 0;
    s.said = juce::String ("shown ") + juce::String ((int) s.shown) + ", minimised " + juce::String ((int) s.minimised) + ", space " + juce::String ((int) s.onActiveSpace) + ", full screen " + juce::String ((int) s.fullScreen) + ", key " + juce::String ((int) [w isKeyWindow]);
    return s;
}
static std::atomic<int> raised { 0 };
static objc_exception_preprocessor before = nullptr;
static id onRaise (id e)
{
    if ([e isKindOfClass: [NSException class]])
    {
        const int n = ++raised;
        if (n <= 20)
        {
            NSException* x = (NSException*) e;
            std::printf ("\n  EXCEPTION RAISED (%d): %s: %s\n", n, [[x name] UTF8String], [x reason] != nil ? [[x reason] UTF8String] : "no reason");
            void* frames[40]; const int got = backtrace (frames, 40);
            if (char** names = backtrace_symbols (frames, got)) { for (int i = 1; i < got; ++i) std::printf ("      %.170s\n", names[i]); std::free (names); }
            std::fflush (stdout);
        }
    }
    return before != nullptr ? before (e) : e;   // (the system's own: it records the call stack)
}
juce::String windowsAt (juce::Point<float> p)
{
    juce::String s; int n = 0;
    if (CFArrayRef list = CGWindowListCopyWindowInfo (kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements, kCGNullWindowID))
    {
        for (NSDictionary* w in (__bridge NSArray*) list)
        {
            CGRect r; if (! CGRectMakeWithDictionaryRepresentation ((__bridge CFDictionaryRef) w[(__bridge NSString*) kCGWindowBounds], &r) || ! CGRectContainsPoint (r, CGPointMake (p.x, p.y))) continue;
            NSString* o = w[(__bridge NSString*) kCGWindowOwnerName];
            s << " [the system: " << (o != nil ? juce::String::fromUTF8 ([o UTF8String]) : juce::String ("?")) << ", pid " << [w[(__bridge NSString*) kCGWindowOwnerPID] intValue] << ", layer " << [w[(__bridge NSString*) kCGWindowLayer] intValue]
              << ", " << (int) r.origin.x << " " << (int) r.origin.y << " " << (int) r.size.width << " " << (int) r.size.height << "]";
            if (++n == 6) break;
        }
        CFRelease (list);
    }
    return s + " (this program: pid " + juce::String ((int) getpid()) + ")";
}
bool onlyOthersOver (juce::Component& c, juce::Point<float> p)
{
    NSWindow* own = nsWindowOf (c); if (own == nil) return false;
    const long mine = (long) [own windowNumber]; int others = 0; bool ours = false, reached = false;
    if (CFArrayRef list = CGWindowListCopyWindowInfo (kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements, kCGNullWindowID))
    {
        for (NSDictionary* w in (__bridge NSArray*) list)   // (front first)
        {
            if ([w[(__bridge NSString*) kCGWindowNumber] longValue] == mine) { reached = true; break; }
            CGRect r; if (! CGRectMakeWithDictionaryRepresentation ((__bridge CFDictionaryRef) w[(__bridge NSString*) kCGWindowBounds], &r) || ! CGRectContainsPoint (r, CGPointMake (p.x, p.y))) continue;
            if ([w[(__bridge NSString*) kCGWindowOwnerPID] intValue] == (int) getpid()) ours = true; else ++others;
        }
        CFRelease (list);
    }
    return reached && others > 0 && ! ours;
}
void raiseAboveAll (juce::Component& c) { if (NSWindow* w = nsWindowOf (c)) { [w setLevel: NSScreenSaverWindowLevel]; [w orderFrontRegardless]; } }
void watchExceptions() { if (before == nullptr) before = objc_setExceptionPreprocessor (onRaise); }
int exceptionsRaised() { return raised.load(); }
std::string whatWasThrown (std::exception_ptr e)
{
    if (e == nullptr) return "nothing";
    @try
    {
        try { std::rethrow_exception (e); }
        catch (const std::exception& x) { return x.what(); }
    }
    @catch (NSException* x)
    {
        std::string s = std::string ([[x name] UTF8String]) + ": " + ([x reason] != nil ? [[x reason] UTF8String] : "no reason");
        int n = 0; for (NSString* f in [x callStackSymbols]) { if (++n > 14) break; s += std::string (" | ") + std::string ([f UTF8String]).substr (0, 150); }
        return s;
    }
    @catch (...) {}
    return "of an unknown type";
}
}
