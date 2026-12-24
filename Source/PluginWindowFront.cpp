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

#if ! JUCE_MAC
namespace prv
{
void keepPluginWindowInFront (void* pluginWindow, void* appWindow)
{
   #if JUCE_WINDOWS
    // an owned window: always above its owner, minimised and restored with it, no taskbar button of its own
    if (pluginWindow != nullptr && appWindow != nullptr && pluginWindow != appWindow)
        SetWindowLongPtrW ((HWND) pluginWindow, GWLP_HWNDPARENT, (LONG_PTR) appWindow);
   #else
    juce::ignoreUnused (pluginWindow, appWindow);
   #endif
}
void onPluginWindowMinimise (void*, std::function<void()>) {}
}
#endif
