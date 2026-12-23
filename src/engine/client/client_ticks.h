// Client tick counters, shown by the ShowTickCounts console variable. File name from Jupiter.
// Reconstructed source, not original Monolith source.
#ifndef __CLIENT_TICKS_H__
#define __CLIENT_TICKS_H__

#include "bdefs.h"

// Count for the whole update loop.
extern DDWORD	g_Ticks_Total;						// Client.exe 0x48f6d4

// Rendering
extern DDWORD	g_Ticks_Render;						// Client.exe 0x48f6ec
extern DDWORD	g_Ticks_Render_Objects;				// Client.exe 0x48f6f4
extern DDWORD	g_Ticks_Render_Models;				// Client.exe 0x48f6d0
extern DDWORD	g_Ticks_Render_WorldModels;			// Client.exe 0x48f6cc
extern DDWORD	g_Ticks_Render_Sprites;				// Client.exe 0x48f6e8
extern DDWORD	g_Ticks_Render_ParticleSystems;		// Client.exe 0x48f6e4
extern DDWORD	g_Ticks_Lighting;					// Client.exe 0x48f6dc (OURS: name; printed as "Lighting", cm_Render times the poly grids with it)

// Game
extern DDWORD	g_Ticks_ClientShell;				// Client.exe 0x48f6f0

// Engine
extern DDWORD	g_Ticks_ServerUpdate;				// Client.exe 0x48f6e0
extern DDWORD	g_Ticks_NetUpdate;					// Client.exe 0x48f6c8
extern DDWORD	g_Ticks_Sound;						// Client.exe 0x48f6d8

void	ctik_ResetCounters();						// 0x4a00 (S)
void	ctik_ShowTickStatus();						// 0x4a40 (S)

#endif  // __CLIENT_TICKS_H__
