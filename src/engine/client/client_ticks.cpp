// The client tick counters and their output to the console. File name from Jupiter client_ticks.cpp; Client.exe has the code and
// the strings between client_filemgr.cpp and clientde_impl.cpp.
// Reconstructed source, not original Monolith source.
#include "bdefs.h"
#include "client_ticks.h"
#include "client_console.h"
#include "full_intersect_line.h"

// The client tick counters (Jupiter client_ticks.cpp names; OURS: g_Ticks_Lighting).
DDWORD	g_Ticks_NetUpdate = 0;
DDWORD	g_Ticks_Render_WorldModels = 0;
DDWORD	g_Ticks_Render_Models = 0;
DDWORD	g_Ticks_Total = 0;
DDWORD	g_Ticks_Sound = 0;
DDWORD	g_Ticks_Lighting = 0;
DDWORD	g_Ticks_ServerUpdate = 0;
DDWORD	g_Ticks_Render_ParticleSystems = 0;
DDWORD	g_Ticks_Render_Sprites = 0;
DDWORD	g_Ticks_Render = 0;
DDWORD	g_Ticks_ClientShell = 0;
DDWORD	g_Ticks_Render_Objects = 0;

extern int		g_ShowTickCounts;		// Client.exe 0x902c0 (J) name (console variable)
extern DDWORD	g_MoveObjectTicks;		// MoveObject.cpp (A)
extern DDWORD	g_nMoveObjectCalls;		// MoveObject.cpp (A)
DDWORD		cnt_NumTicksPerSecond();			// Client.exe 0x17cb0 (J) name (counter.cpp: QueryPerformanceFrequency)

void ctik_ResetCounters()
{
	g_Ticks_Total = 0;
	g_Ticks_ServerUpdate = 0UL;
	g_Ticks_ClientShell = 0;
	g_Ticks_NetUpdate = 0;
	g_Ticks_Render = 0;
	g_Ticks_Render_Objects = 0UL;
	g_Ticks_Render_ParticleSystems = 0UL;
	g_Ticks_Render_Sprites = 0UL;
	g_Ticks_Render_WorldModels = 0UL;
	g_Ticks_Render_Models = 0UL;
	g_Ticks_Lighting = 0;
	g_Ticks_Sound = 0;
}

#define TICK_PERCENT(ticks)		((ticks) * 100 / g_Ticks_Total)		// OURS: macro name

void ctik_ShowTickStatus()
{
	if(g_ShowTickCounts <= 0)
		return;

	con_WhitePrintf("--------- Tick Counts (percent / ticks) (%lu ticks per second) ----------", cnt_NumTicksPerSecond());
	con_WhitePrintf("- Render: (%d%% / %lu)  Net: (%d%% / %lu)",
		TICK_PERCENT(g_Ticks_Render), g_Ticks_Render, TICK_PERCENT(g_Ticks_NetUpdate), g_Ticks_NetUpdate);
	con_WhitePrintf("- Client Shell: (%d%% / %lu)  Server: (%d%% / %lu)",
		TICK_PERCENT(g_Ticks_ClientShell), g_Ticks_ClientShell, TICK_PERCENT(g_Ticks_ServerUpdate), g_Ticks_ServerUpdate);
	con_WhitePrintf("- Sound: %d%%, %lu ticks  Object Render: (%d%% / %lu)",
		TICK_PERCENT(g_Ticks_Sound), g_Ticks_Sound, TICK_PERCENT(g_Ticks_Render_Objects), g_Ticks_Render_Objects);

	if(g_ShowTickCounts > 2)
	{
		con_WhitePrintf("- Model Render: (%d%% / %lu)  Sprite Render: (%d%% / %lu)",
			TICK_PERCENT(g_Ticks_Render_Models), g_Ticks_Render_Models, TICK_PERCENT(g_Ticks_Render_Sprites), g_Ticks_Render_Sprites);
		con_WhitePrintf("- Particle Render: (%d%% / %lu)  WorldModel Render: (%d%% / %lu)",
			TICK_PERCENT(g_Ticks_Render_ParticleSystems), g_Ticks_Render_ParticleSystems,
			TICK_PERCENT(g_Ticks_Render_WorldModels), g_Ticks_Render_WorldModels);
	}

	if(g_ShowTickCounts > 3)
	{
		con_WhitePrintf("- Lighting: (%d%% / %lu)", TICK_PERCENT(g_Ticks_Lighting), g_Ticks_Lighting);
	}

	if(g_ShowTickCounts > 4)
	{
		con_WhitePrintf("- MoveObject: (%d%% / %lu) (%d calls)",
			TICK_PERCENT(g_MoveObjectTicks), g_MoveObjectTicks, g_nMoveObjectCalls);
		con_WhitePrintf("- Intersect: ticks=%d, calls=%d, avg. length=%.2f",
			g_IntersectTicks, g_nIntersectCalls, g_IntersectLength / (float)g_nIntersectCalls);
	}

	con_WhitePrintf("");
}
