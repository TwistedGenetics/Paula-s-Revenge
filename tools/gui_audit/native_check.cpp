// (TB4 owner feedback, native validation) Windows and Linux: the editor's native child (the Mac's is native_check_mac.mm)
#include "native_check.h"
#include <cstdlib>

#if JUCE_WINDOWS
std::string prvNativeFocusState (void* appWindow);   // native_focus_win.cpp (windows.h apart)
#endif

#if ! JUCE_MAC
namespace prv_native
{
static juce::Component* findNative (juce::Component& c, juce::String& kind)
{
   #if JUCE_WINDOWS
    if (dynamic_cast<juce::HWNDComponent*> (&c) != nullptr) { kind = "HWND"; return &c; }
   #elif JUCE_LINUX || JUCE_BSD
    if (auto* x = dynamic_cast<juce::XEmbedComponent*> (&c); x != nullptr && x->getHostWindowID() != 0) { kind = "X11"; return &c; }
   #endif
    for (auto* ch : c.getChildren())
        if (auto* f = findNative (*ch, kind)) return f;
    return nullptr;
}

ViewState embeddedView (juce::Component& editor, juce::Component& appWindow)
{
    ViewState s;
    if (auto* n = findNative (editor, s.kind))
    {
        s.found = true;
        s.inAppWindow = n->getTopLevelComponent() == appWindow.getTopLevelComponent() && n->getPeer() != nullptr;
        s.shown = n->isShowing();
        s.w = n->getWidth(); s.h = n->getHeight();
    }
    return s;
}

WindowState pluginWindow (juce::Component& window, juce::Component& appWindow)
{
    WindowState s;
    s.visible = window.isShowing();
    juce::ignoreUnused (appWindow);
    return s;
}

bool activateApp() { return true; }
bool appIsActive() { return true; }
bool switchToOtherApp() { return false; }
bool hasKeyFocus (juce::Component& window)
{
    auto* peer = window.getTopLevelComponent()->getPeer();
    return peer != nullptr && peer->isFocused();
}
juce::String focusState (juce::Component& appWindow)
{
   #if JUCE_WINDOWS
    auto* peer = appWindow.getTopLevelComponent()->getPeer();
    return juce::String (prvNativeFocusState (peer != nullptr ? peer->getNativeHandle() : nullptr));
   #else
    juce::ignoreUnused (appWindow);
    return {};
   #endif
}
bool setFullScreen (juce::Component&, bool) { return false; }
bool isFullScreen (juce::Component&) { return false; }
bool canMinimise() { return false; }
void minimise (juce::Component&, bool) {}
AppState appWindow (juce::Component&) { return {}; }

bool captureWindow (juce::Component& window, const juce::File& png)
{
    // (local evidence only: UI2_CAPTURE_CMD="import -window %ID% %FILE%" on Linux with ImageMagick - the X11 window as on
    // the screen, embedded plug-in windows included. Never set by the workflow)
    const char* cmd = std::getenv ("UI2_CAPTURE_CMD");
    auto* peer = window.getTopLevelComponent()->getPeer();
    if (cmd == nullptr || peer == nullptr) return false;
    png.deleteFile();
    const auto line = juce::String (cmd).replace ("%ID%", juce::String ((juce::int64) (juce::pointer_sized_int) peer->getNativeHandle()))
                                        .replace ("%FILE%", png.getFullPathName().quoted());
    return std::system (line.toRawUTF8()) == 0 && png.existsAsFile() && png.getSize() > 1000;
}
std::string whatWasThrown (std::exception_ptr e)
{
    if (e == nullptr) return "nothing";
    try { std::rethrow_exception (e); }
    catch (const std::exception& x) { return x.what(); }
    catch (...) { return "of an unknown type"; }
}
juce::String windowsAt (juce::Point<float>) { return {}; }
bool onlyOthersOver (juce::Component&, juce::Point<float>) { return false; }
void raiseAboveAll (juce::Component&) {}
void watchExceptions() {}
int exceptionsRaised() { return 0; }
}
#endif
