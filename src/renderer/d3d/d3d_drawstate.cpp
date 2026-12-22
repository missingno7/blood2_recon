// Draw-state helpers (d3d.ren 2.1 0x16700..0x169d2 and 0x190d0; SDK 24.2a 0x17cf0..0x17f8f, 0x18a00, 0x18b10): texture
// unbind, 2D texture blend states, translucent object states, the TLVertex queue growth and the poly-list release.
// Most likely part of the d3d_draw.cpp unit, kept apart. 2.1 has a second copy of the unbind at 0x19210, local to the
// draw unit. State-function names follow Jupiter and our d3d_init.cpp; the others are ours.
#include "r_slots.h"
#include "r_tl_vertex.h"
#include "d3d_vertex_buffer.h"
#include "r_object_queues.h"
#include "d3d_polygon_queue.h"
#include "d3d_texture.h"
#define ASSERT(exp)		// release build
#include "struct_bank.h"	// released StdLith header (Misc): sb_Free

// (ours: the device is re-read for every call, as in the binary; the d3d_init.cpp macros)
#include "d3d_render_states.h"


struct RTexture_t;
extern int					g_CV_UseDX6Commands;	// 0x1004e11c "UseDX6Commands"

void d3d_DisableTexture()
{
	if(g_CurTex[g_NormalTextureStage])
	{
		g_pD3DDevice->SetTexture(0, 0);
		g_CurTex[g_NormalTextureStage] = 0;
	}
}

void d3d_SetTextureStates2D()
{
	if(g_CV_UseDX6Commands)
	{
		SETTSS(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
		SETTSS(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		SETTSS(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
		SETTSS(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
		SETTSS(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
		SETTSS(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
	}
	else
	{
		SETRS(D3DRENDERSTATE_TEXTUREMAPBLEND, D3DTBLEND_MODULATEALPHA);
	}
}

void d3d_SetTranslucentObjectStates()
{
	SETRS(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
	SETRS(D3DRENDERSTATE_ZWRITEENABLE, FALSE);
	SETRS(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
	SETRS(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
}

void d3d_UnsetTranslucentObjectStates(int bChangeZ)
{
	SETRS(D3DRENDERSTATE_ALPHABLENDENABLE, FALSE);
	if(bChangeZ)
		SETRS(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
}

// Grow the TLVertex scratch buffer to nVertices (the old contents are kept).
int r_SizeVertexQ(int nVertices)
{
	TLVertex *pNew;

	pNew = (TLVertex*)dalloc(nVertices * sizeof(TLVertex));
	if(!pNew)
		return 0;

	memcpy(pNew, g_VertexQ, g_VertexQSize * sizeof(TLVertex));
	if(g_VertexQ)
		dfree(g_VertexQ);

	g_VertexQ = pNew;
	g_VertexQSize = nVertices;
	return 1;
}



// d3d.ren 2.1 0x190d0: give a queue's entries back to the bank.
void r_FreePolyList(PolyQ_t *pEntry)
{
	PolyQ_t *pNext;

	while(pEntry)
	{
		pNext = pEntry->m_pNext;
		sb_Free(&g_PolyQBank, pEntry);
		pEntry = pNext;
	}
}
