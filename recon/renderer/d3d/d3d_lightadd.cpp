// Blood II reconstruction -- LT1 Direct3D renderer: the blend states of the light-add polygon pass (d3d.ren 2.1
// 0x240e0 / 0x24130; called around the queued light-add polygons by the draw unit, 0x19764). The rest of the unit
// (0x241d0 ...) is not reconstructed. OURS: written from the binary; names ours. "InvertHack" swaps the colour op of
// stage 0 for drivers that need it.
#include "r_slots.h"

// (ours: the device is re-read for every call, as in the binary; the d3d_init.cpp macros)
#define SETRS(state, value)				g_pD3DDevice->SetRenderState(state, value)
#define SETTSS(stage, state, value)		g_pD3DDevice->SetTextureStageState(stage, state, value)

extern int		g_CV_InvertHack;		// 0x10052bf8 "InvertHack"

void d3d_SetLightAddStates(int bKeepBlend)
{
	if(!bKeepBlend)
	{
		SETRS(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
		SETRS(D3DRENDERSTATE_DESTBLEND, D3DBLEND_ONE);
	}

	if(g_CV_InvertHack)
		SETTSS(0, D3DTSS_COLOROP, D3DTOP_MODULATEALPHA_ADDCOLOR);
}

void d3d_UnsetLightAddStates()
{
	if(g_CV_InvertHack)
		SETTSS(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
}
