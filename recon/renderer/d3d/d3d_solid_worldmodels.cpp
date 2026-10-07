// BINARY_DECOMPILED: Blood II d3d.ren 2.1 d3d_DrawSolidWorldModels (0x35110).
// The B2.0 body at the same RVA is byte-identical. The SDK 24.2a call-linked
// ancestor is d3d.ren 0x2f2d0. Structure/member labels below are OURS views;
// uncertain surface-bit semantics stay numeric. This is an ordinary source
// reconstruction, not original Monolith source.
#include "r_slots.h"
#include "matrix_ops.h"
#include <stddef.h>
#define ASSERT(exp)
#include "struct_bank.h"

struct WorldSurface
{
	uint8	m_Unknown00[0x48];
	void	*m_pTexture;			// +0x48
	void	*m_pPlane;			// +0x4c
	uint32	m_Flags;				// +0x50
};

// The forward declaration in d3d_draw.cpp uses this tag for its PolyFn ABI.
struct WorldPoly
{
	uint8			m_Unknown00[0x10];
	WorldSurface	*m_pSurface;		// +0x10
};

struct WorldNode
{
	uint32		m_Flags;			// +0x00
	WorldPoly	*m_pPoly;			// +0x04
	DPlane		*m_pPlane;			// +0x08
	uint8		m_Unknown0c[0x20];
	WorldNode	*m_Sides[2];		// +0x2c, +0x30
};

struct WorldBspRootView
{
	uint8		m_Unknown00[0x44];
	WorldNode	*m_pRootNode;		// +0x44
};

struct WorldDataView
{
	WorldBspRootView	*m_pWorldBsp;		// +0x00
	WorldBspRootView	*m_pOriginalBsp;	// +0x04
	DLink				m_Link;			// +0x08
};

struct WorldModelView
{
	uint8			m_Object[0x128];
	WorldDataView	*m_pWorldData;		// +0x128
	DMatrix			m_Transform;		// +0x12c local-to-world
	DMatrix			m_BackTransform;	// +0x16c world-to-local
};

struct WorldModelObjectLink
{
	DLink			m_Link;
	WorldModelView	*m_pObject;			// +0x0c
};

// The complete measured prefix of ViewParams through its view position.
struct ViewParams
{
	uint8	m_Unknown00[0x11c];
	DMatrix	m_mView;					// +0x11c
	DMatrix	m_DeviceTimesProjection;	// +0x15c
	uint8	m_Unknown19c[0x40];
	DMatrix	m_FullTransform;			// +0x1dc
	uint8	m_Unknown21c[0x198];
	DVector	m_Pos;					// +0x3b4
};

typedef void (*WorldPolyFn)(WorldPoly *pPoly);

extern DLink		g_SolidWorldModelList;
extern StructBank	g_ObjectBank;
extern ViewParams	g_ViewParams;
extern uint32		g_ClipMask;
extern int			g_nWorldPoliesProcessed;
extern WorldPolyFn	g_GouraudFn;
extern WorldPolyFn	g_FlatFn;
extern WorldPolyFn	g_LightmapFn;
extern WorldPolyFn	g_PanningSkyFn;
void r_StartDrawWorld(int mode);
void r_EndDrawWorld(int mode);

typedef char WorldSurfaceTextureOffset[(offsetof(WorldSurface, m_pTexture) == 0x48) ? 1 : -1];
typedef char WorldSurfaceFlagsOffset[(offsetof(WorldSurface, m_Flags) == 0x50) ? 1 : -1];
typedef char WorldPolySurfaceOffset[(offsetof(WorldPoly, m_pSurface) == 0x10) ? 1 : -1];
typedef char WorldNodePolyOffset[(offsetof(WorldNode, m_pPoly) == 0x04) ? 1 : -1];
typedef char WorldNodePlaneOffset[(offsetof(WorldNode, m_pPlane) == 0x08) ? 1 : -1];
typedef char WorldNodeSidesOffset[(offsetof(WorldNode, m_Sides) == 0x2c) ? 1 : -1];
typedef char WorldNodeSize[(sizeof(WorldNode) == 0x34) ? 1 : -1];
typedef char WorldBspRootOffset[(offsetof(WorldBspRootView, m_pRootNode) == 0x44) ? 1 : -1];
typedef char WorldDataOriginalOffset[(offsetof(WorldDataView, m_pOriginalBsp) == 0x04) ? 1 : -1];
typedef char WorldModelDataOffset[(offsetof(WorldModelView, m_pWorldData) == 0x128) ? 1 : -1];
typedef char WorldModelTransformOffset[(offsetof(WorldModelView, m_Transform) == 0x12c) ? 1 : -1];
typedef char WorldModelBackTransformOffset[(offsetof(WorldModelView, m_BackTransform) == 0x16c) ? 1 : -1];
typedef char WorldModelLinkObjectOffset[(offsetof(WorldModelObjectLink, m_pObject) == 0x0c) ? 1 : -1];
typedef char ViewParamsViewOffset[(offsetof(ViewParams, m_mView) == 0x11c) ? 1 : -1];
typedef char ViewParamsDeviceTimesProjectionOffset[(offsetof(ViewParams, m_DeviceTimesProjection) == 0x15c) ? 1 : -1];
typedef char ViewParamsFullTransformOffset[(offsetof(ViewParams, m_FullTransform) == 0x1dc) ? 1 : -1];
typedef char ViewParamsPositionOffset[(offsetof(ViewParams, m_Pos) == 0x3b4) ? 1 : -1];

void d3d_DrawSolidWorldModels()
{
	DMatrix *pView = &g_ViewParams.m_mView;
	DMatrix *pDeviceTimesProjection = &g_ViewParams.m_DeviceTimesProjection;
	DMatrix *pFullTransform = &g_ViewParams.m_FullTransform;
	DVector *pViewPosition = &g_ViewParams.m_Pos;
	DLink *pHead = &g_SolidWorldModelList;
	DLink *pLink;
	WorldNode *nodeStack[1000];

	for(pLink=pHead->m_pNext; pLink!=pHead;)
	{
		DLink *pNext = pLink->m_pNext;
		WorldModelObjectLink *pEntry = (WorldModelObjectLink *)pLink->m_pData;
		WorldModelView *pWorldModel = pEntry->m_pObject;
		DMatrix savedView = *pView;
		DMatrix savedFullTransform = *pFullTransform;
		DMatrix worldModelView;
		DMatrix worldModelFullTransform;
		DVector cameraInModel;
		WorldNode **pStack = nodeStack;
		WorldNode *pNode;

		// Keep MatMul's source and destination non-aliased, as required by the
		// released implementation of the helper.
		MatMul(&worldModelView, &savedView, &pWorldModel->m_Transform);
		MatMul(&worldModelFullTransform, pDeviceTimesProjection, &worldModelView);
		*pView = worldModelView;
		*pFullTransform = worldModelFullTransform;

		r_StartDrawWorld(0);
		MatVMul(&cameraInModel, &pWorldModel->m_BackTransform, pViewPosition);
		g_ClipMask = 0x3f;
		pNode = pWorldModel->m_pWorldData->m_pOriginalBsp->m_pRootNode;

		for(;;)
		{
			if(pNode->m_Flags & 3)
			{
				if(pStack == nodeStack)
					break;

				pNode = *--pStack;
				continue;
			}

			if(pNode->m_pPoly)
			{
				DPlane *pPlane = pNode->m_pPlane;
				float distance = pPlane->m_Normal.x * cameraInModel.x +
					pPlane->m_Normal.y * cameraInModel.y +
					pPlane->m_Normal.z * cameraInModel.z - pPlane->m_Dist;

				if(distance > 0.0001f)
				{
					WorldPoly *pPoly = pNode->m_pPoly;
					WorldSurface *pSurface = pPoly->m_pSurface;
					++g_nWorldPoliesProcessed;

					// 0x04 is SURF_INVISIBLE in the engine object API.
					if(!(pSurface->m_Flags & 4))
					{
						if(!pSurface->m_pTexture)
							g_FlatFn(pPoly);
						else if(pSurface->m_Flags & 0x80)
							g_LightmapFn(pPoly);
						else if(pSurface->m_Flags & 0x8000)
							g_PanningSkyFn(pPoly);
						else
							g_GouraudFn(pPoly);
					}
				}
			}

			WorldNode *pBack = pNode->m_Sides[0];
			if(!(pBack->m_Flags & 3))
				*pStack++ = pBack;
			pNode = pNode->m_Sides[1];
		}

		r_EndDrawWorld(0);

		*pView = savedView;
		*pFullTransform = savedFullTransform;
		sb_Free(&g_ObjectBank, pEntry);
		pLink = pNext;
	}

	dl_TieOff(pHead);
}
