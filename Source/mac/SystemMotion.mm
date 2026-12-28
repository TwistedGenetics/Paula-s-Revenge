// Paula's Revenge - (PW.10, item 25) see SystemMotion.h. Message thread only
#import <Cocoa/Cocoa.h>
#include "../SystemMotion.h"
namespace prv
{
bool systemReducesMotion() { return [[NSWorkspace sharedWorkspace] accessibilityDisplayShouldReduceMotion]; }
bool windowIsCovered (void* nativeWindow)
{
    NSWindow* w = nativeWindow != nullptr ? [(NSView*) nativeWindow window] : nil;
    return w != nil && ([w occlusionState] & NSWindowOcclusionStateVisible) == 0;
}
}
