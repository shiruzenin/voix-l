// Fichier séparé : <windows.h> ne doit pas se mélanger avec les en-têtes JUCE.
#include "RaccourciGlobal.h"

#ifdef _WIN32
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>

bool voixl::raccourciGlobalDisponible() { return true; }
bool voixl::toucheEnfoncee (int codeWindows) { return (GetAsyncKeyState (codeWindows) & 0x8000) != 0; }
#else
bool voixl::raccourciGlobalDisponible() { return false; }
bool voixl::toucheEnfoncee (int) { return false; }
#endif
