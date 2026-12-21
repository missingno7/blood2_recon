// Blood II reconstruction -- LT1 Direct3D renderer: draw-state helpers of the draw unit (d3d.ren 2.1 0x16700-0x169d2
// and 0x190d0; LithTech SDK 24.2a 0x17cf0-0x17f8f, 0x18a00, 0x18b10): the texture unbind, the 2D texture-blend states,
// the translucent object blend states, the TLVertex scratch buffer size and the object-queue release.
// OURS: written from the binary. Unit: 2.1 calls cross between 0x16700-0x17dc3 and 0x19110-0x1a447 through -Qip
// register entries (0x19260 -> 0x17dc4, 0x19764 -> 0x169e4 region), so this is most likely the d3d_draw.cpp unit
// whose Clear / ConvertMatrix / SetD3DTransformStates are in the seeded d3d_draw.cpp; it is kept in its own file until
// the functions between (0x169e0, 0x16a40, 0x17dc4, 0x19110, 0x19260, RenderScene 0x19970 ...) are reconstructed. In
// 2.1 the texture unbind exists twice (0x16700, called from other units, and an identical copy 0x19210 called only
// inside the draw unit); the SDK build has one copy (0x18b10), bound here. Names: d3d_SetTranslucentObjectStates /
// d3d_UnsetTranslucentObjectStates are the Jupiter d3d_draw.cpp functions of the same body (Jupiter adds an additive
// mode and the texture stage set-up), d3d_DisableTexture the Talon/Jupiter name of the texture unbind (LT1 takes no
// stage: it uses the normal stage); d3d_SetTextureStates2D is the name d3d_init.cpp already uses; the rest are ours.
#include "r_slots.h"
#define ASSERT(exp)		// release build
#include "struct_bank.h"	// released StdLith header (Misc): sb_Free

// (ours: the device is re-read for every call, as in the binary; the d3d_init.cpp macros)
#define SETRS(state, value)				g_pD3DDevice->SetRenderState(state, value)
#define SETTSS(stage, state, value)		g_pD3DDevice->SetTextureStageState(stage, state, value)

class TLVertex
{
public:
	uint32		m_Data[8];			// 32 bytes (3d_ops.h)
};

extern int					g_NormalTextureStage;	// 0x1005307c (d3d_init.cpp)
struct RTexture;
extern RTexture				*g_pBoundTextures[2];	// 0x10053560 (ours: the texture bound to each stage; d3d_texture.cpp)
extern int					g_CV_UseDX6Commands;	// 0x1004e11c "UseDX6Commands"
extern TLVertex				*g_pTLVertexBuffer;		// 0x10053058 (ours)
extern int					g_nTLVertexBuffer;		// 0x10053050 (ours: its size in vertices)

void d3d_DisableTexture()
{
	if(g_pBoundTextures[g_NormalTextureStage])
	{
		g_pD3DDevice->SetTexture(0, 0);
		g_pBoundTextures[g_NormalTextureStage] = 0;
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
int d3d_SetTLVertexBufferSize(int nVertices)
{
	TLVertex *pNew;

	pNew = (TLVertex*)dalloc(nVertices * sizeof(TLVertex));
	if(!pNew)
		return 0;

	memcpy(pNew, g_pTLVertexBuffer, g_nTLVertexBuffer * sizeof(TLVertex));
	if(g_pTLVertexBuffer)
		dfree(g_pTLVertexBuffer);

	g_pTLVertexBuffer = pNew;
	g_nTLVertexBuffer = nVertices;
	return 1;
}

// One object queued for a later draw pass (the queue helper 0x169e0 allocates them from g_ObjectQueueBank; names ours).
struct QueuedObject
{
	void			*m_pObject;			// +0x00
	uint32			m_Unknown04[3];
	uint32			m_ClipFlags;		// +0x10
	QueuedObject	*m_pNext;			// +0x14
};

extern StructBank	g_ObjectQueueBank;	// 0x10053018

// d3d.ren 2.1 0x190d0: give a queue's entries back to the bank.
void d3d_FreeObjectQueue(QueuedObject *pEntry)
{
	QueuedObject *pNext;

	while(pEntry)
	{
		pNext = pEntry->m_pNext;
		sb_Free(&g_ObjectQueueBank, pEntry);
		pEntry = pNext;
	}
}
