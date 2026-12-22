// OURS: reconstructed declarations.
#ifndef ENGINE_CONSOLECOMMANDS_H
#define ENGINE_CONSOLECOMMANDS_H

// Engine declarations for consolecommands.cpp.

#include "bdefs.h"

struct ConsoleState_t;

extern ConsoleState_t g_ClientConsoleState;  // Client.exe 0x48fff8 (J,A) name

void c_CommandHandler(char *pCommand);  // 0x17c90 (A) name

extern void con_BlastServer(int argc, char *argv[]);  // consolecommands.cpp; empty in release (0x4480)

#endif
