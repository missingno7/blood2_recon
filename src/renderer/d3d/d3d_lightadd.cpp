// Blend states around the queued Gouraud polygons (d3d.ren 2.1 0x240e0 / 0x24130, called by r_EndDrawWorld). In the
// back-side pass the blend is left as it is. The "InvertHack" variable swaps the stage 0 colour op for drivers that need it.
#include "r_slots.h"

// (ours: the device is re-read for every call, as in the binary; the d3d_init.cpp macros)
#include "d3d_render_states.h"
#include "d3d_world_draw_mode.h"

extern int		g_CV_InvertHack;		// 0x10052bf8 "InvertHack"

void r_SetGouraudStates(WorldDrawMode mode)
{
	if(mode == WORLDDRAW_NORMAL)
	{
		SETRS(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
		SETRS(D3DRENDERSTATE_DESTBLEND, D3DBLEND_ONE);
	}

	if(g_CV_InvertHack)
		SETTSS(0, D3DTSS_COLOROP, D3DTOP_MODULATEALPHA_ADDCOLOR);
}

void r_UnsetGouraudStates()
{
	if(g_CV_InvertHack)
		SETTSS(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
}
