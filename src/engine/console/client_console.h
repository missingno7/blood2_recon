// Reconstructed source, not original Monolith source.
// OURS client console declarations. Original header name unknown.
// S marks Shogo names.
#ifndef ENGINE_CLIENT_CONSOLE_H
#define ENGINE_CLIENT_CONSOLE_H


#include "basetypes_de.h"

void con_PrintString(DDWORD color, int filterLevel, char *pMsg);  // Client.exe 0x16bb0
void con_WhitePrintf(char *format, ...);  // 0x16d00 (S)

void con_CycleCommandsBack();
void con_CycleCommandsForward();
BOOL		con_InitBare();  // 0x16210 (S)
void		con_Draw();  // 0x167d0 (S)
void		con_DrawSmall(int nLines);  // 0x16b90 (S)
void		con_OnKeyPress(char key);  // 0x16d40 (S)

#endif
