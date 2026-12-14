// Paula's Revenge - (Windows candidate, NEW-043) where Windows has the keyboard focus and the foreground, for ui2_test's state
// lines: which window GetFocus() names for this thread (none, the app's window, a child of it - an embedded plug-in editor's
// own window - or another window of this process) and whose window is in the foreground. No JUCE here: windows.h stays apart
// (as Source/win/DefaultOutput.cpp). Only built on Windows.
#ifndef NOMINMAX
 #define NOMINMAX
#endif
#include <windows.h>
#include <string>

static std::string describeWindow (HWND w, HWND app)
{
    if (w == nullptr) return "none";
    char cls[128] = {};
    GetClassNameA (w, cls, (int) sizeof (cls) - 1);
    std::string s;
    if (w == app) s = "the app's window";
    else if (app != nullptr && IsChild (app, w)) s = "a child of the app's window";
    else
    {
        DWORD pid = 0;
        GetWindowThreadProcessId (w, &pid);
        const HWND top = GetAncestor (w, GA_ROOT);
        s = pid == GetCurrentProcessId() ? (top != w ? "a child of another window of this process" : "another window of this process")
                                         : "a window of another process";
    }
    return s + " (class " + cls + ")";
}

std::string prvNativeFocusState (void* appWindow)
{
    const HWND app = (HWND) appWindow;
    return "Windows focus: " + describeWindow (GetFocus(), app) + "; foreground: " + describeWindow (GetForegroundWindow(), app)
           + "; active: " + describeWindow (GetActiveWindow(), app);
}
