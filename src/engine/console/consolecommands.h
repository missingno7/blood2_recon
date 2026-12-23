// Reconstructed source, not original Monolith source.
// OURS client command declarations. Original header name unknown.
// A and J mark names from AVP2 and Jupiter.
#ifndef ENGINE_CONSOLECOMMANDS_H
#define ENGINE_CONSOLECOMMANDS_H


#include "bdefs.h"

struct ConsoleState_t;

extern ConsoleState_t g_ClientConsoleState;  // Client.exe 0x48fff8 (J,A) name

void c_CommandHandler(char *pCommand);  // 0x17c90 (A) name

extern void con_BlastServer(int argc, char *argv[]);  // consolecommands.cpp; empty in release (0x4480)

void		c_InitConsoleCommands();	// Client.exe 0x17c00
void		c_TermConsoleCommands();	// Client.exe 0x17c80

#endif
