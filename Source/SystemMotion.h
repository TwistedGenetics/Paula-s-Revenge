// Paula's Revenge - (PW.10, item 25) what the system says about moving pictures, for the animated logo
#pragma once
namespace prv
{
bool systemReducesMotion();                    // the Mac: Accessibility > Display > Reduce Motion. Windows: animations switched off. Elsewhere: false
bool windowIsCovered (void* nativeWindow);     // (ComponentPeer::getNativeHandle) the Mac: nothing of it can be seen (other windows, another space, the display asleep). Elsewhere: false
}
