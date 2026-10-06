// Blood II reconstruction -- renderer-side stand-in for the engine's base include (OURS). The renderers compile
// engine source files that start with #include "bdefs.h" (e.g. the engine's counter.cpp, recon/seeded/engine_avp2);
// for them the LT1 base types come from the released AppHeaders (basetypes_de.h) and the Win32 headers.
#ifndef __RENDERER_BDEFS_H__
#define __RENDERER_BDEFS_H__
#include <windows.h>
#include "basetypes_de.h"
#endif
