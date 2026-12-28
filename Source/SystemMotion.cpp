// Paula's Revenge - (PW.10, item 25) see SystemMotion.h (the Mac's is Source/mac/SystemMotion.mm)
#include "SystemMotion.h"
#if ! defined (__APPLE__)
 #if defined (_WIN32)
  #ifndef NOMINMAX
   #define NOMINMAX
  #endif
  #include <windows.h>
 #endif
namespace prv
{
bool systemReducesMotion()
{
   #if defined (_WIN32)
    BOOL on = TRUE; return SystemParametersInfoW (SPI_GETCLIENTAREAANIMATION, 0, &on, 0) && ! on;
   #else
    return false;
   #endif
}
bool windowIsCovered (void*) { return false; }
}
#endif
