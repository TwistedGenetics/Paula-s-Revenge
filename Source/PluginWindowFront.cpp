// Paula's Revenge - (Test Build 4 owner feedback, NEW-038) a plug-in's window kept in front of the app's window
// (Windows and Linux here; the Mac's is Source/mac/PluginWindowFront.mm)
#include <JuceHeader.h>
#include "PluginWindowFront.h"
#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
#endif

namespace prv { std::function<void (const char*)>& pluginWindowTrace() { static std::function<void (const char*)> f; return f; } }
#if ! JUCE_MAC
namespace prv
{
static void trace (const char* t) { if (auto& f = pluginWindowTrace()) f (t); }
void keepPluginWindowInFront (void* pluginWindow, void* appWindow)
{
    trace ("attach");
   #if JUCE_WINDOWS
    // an owned window: always above its owner, minimised and restored with it, no taskbar button of its own
    if (pluginWindow != nullptr && appWindow != nullptr && pluginWindow != appWindow)
        SetWindowLongPtrW ((HWND) pluginWindow, GWLP_HWNDPARENT, (LONG_PTR) appWindow);
   #else
    juce::ignoreUnused (pluginWindow, appWindow);
   #endif
}
void onPluginWindowMinimise (void*, std::function<void()>) { trace ("minimise action"); }
void letPluginWindowGo (void*, void*) { trace ("let go"); }
void watchEscape (std::function<bool()> take) { trace (take ? "watch" : "unwatch"); }
}
#endif
