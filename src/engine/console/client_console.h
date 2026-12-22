// OURS: reconstructed declarations.
#ifndef ENGINE_CLIENT_CONSOLE_H
#define ENGINE_CLIENT_CONSOLE_H

// Engine declarations for console.cpp.

#include "basetypes_de.h"

void con_PrintString(DDWORD color, int filterLevel, char *pMsg);  // Client.exe 0x16bb0
void con_WhitePrintf(char *format, ...);  // 0x16d00 (S)

#endif
