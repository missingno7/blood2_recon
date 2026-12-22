// Blood II reconstruction -- LT1 Direct3D renderer: the particle-system queue unit (d3d.ren 2.1 0x29e70-0x2a23f):
// the per-frame index table set-up, the visibility test that queues a particle system, the draw pass over the queue,
// the static constructor / destructor of the index table and the bounding-sphere test against the view planes (its
// out-of-line copy 0x2a1c0 is called by the poly-grid and sprite units; here it is inlined).
// OURS: written from the binary (BINARY_DECOMPILED). The index table is a released StdLith CMoArray<WORD>
// (Misc/Dynarray.h: SetSize / GetSize inlines, new / delete [] of the WORD array); queue entries are 16-byte
// ObjectLinks from g_ObjectBank (released AppHeaders dlink.h, StdLith struct_bank.h inlines). The radius is the
// largest scale component through a two-argument max macro (the binary evaluates the inner max twice). Names ours.
#include "r_slots.h"
#include "r_object_types.h"
#include "r_object_queues.h"
#include "ours_lt1_view_params.h"
#define ASSERT(exp)		// release build
#include "struct_bank.h"	// released StdLith header (Misc): sb_Allocate, sb_Free
#include "Dynarray.h"		// released StdLith header (Misc): CMoArray

#define ALL_CLIP_FLAGS			0x3F
#define PARTICLE_INDEX_COUNT	0x300		// (ours) 128 quads, two triangles each
#define PARTICLE_QUADS			(PARTICLE_INDEX_COUNT / 6)
#define FLAG_QUEUED				0x20000000	// (ours) object flag set when the system is queued this frame

#define LTMAX(a, b)		((a) > (b) ? (a) : (b))

struct LTObject;


// The particle-system object fields used here (layout from the binary; names ours).
struct LTParticleSystem
{
	uint32		m_Unknown00[10];
	uint32		m_Flags;				// +0x28 FLAG_*
	uint32		m_Unknown2c[10];
	DVector		m_Scale;				// +0x54
	uint32		m_Unknown60[71];
	DVector		m_SystemCenter;			// +0x17c (world space)
	float		m_SystemRadius;			// +0x188
};

// The view state the draw code fills each frame (d3d.ren 0x1005255c; layout from the binary; names ours).

extern int			g_CV_DrawParticles;		// 0x1004e17c "DrawParticles"

#ifdef RENDERER_SOFT
#include "../software/soft_particle_batch.h"
#include "r_particle_draw.h"
#define d3d_ProcessParticleSystem r_ProcessParticles
#else
CMoArray<WORD>		g_ParticleIndices;		// 0x100536e0 the triangle list indices of PARTICLE_QUADS quads
#endif
DLink g_ParticleSystemList;	// 0x100536ec


#ifndef RENDERER_SOFT
void d3d_ParticleSystemPreFrame()
{
	uint32 i;
	WORD *pIndex, iVert;

	dl_TieOff(&g_ParticleSystemList);

	if(g_ParticleIndices.GetSize() == 0)
	{
		g_ParticleIndices.SetSize(PARTICLE_INDEX_COUNT);
		if(g_ParticleIndices.GetSize() == PARTICLE_INDEX_COUNT)
		{
			iVert = 0;
			pIndex = g_ParticleIndices.GetArray();
			for(i=0; i < PARTICLE_QUADS; i++)
			{
				pIndex[0] = iVert++;
				pIndex[1] = iVert++;
				pIndex[2] = iVert++;
				pIndex[3] = iVert-3;
				pIndex[4] = iVert-1;
				pIndex[5] = iVert++;
				pIndex += 6;
			}
		}
	}
}

#endif

// The shared sphere clip test, expanded inline in d3d_ProcessParticleSystem (this unit emits no copy: the
// image's out-of-line copy at B2 0x2a1c0 and its constant belong to the polygrid unit, d3d_polygrid_queues.cpp).
inline int d3d_GetSphereClipFlags(DVector *pPos, float fRadius, DPlane *pPlanes, DDWORD *pFlags)
{
	int i;
	float dot;
	DPlane *pPlane;

	*pFlags = ALL_CLIP_FLAGS;
	pPlane = pPlanes;
	for(i=0; i < 6; i++)
	{
		dot = VEC_DOT(pPlane->m_Normal, *pPos) - pPlane->m_Dist;
		if(dot < -fRadius)
			return 0;
		else if(dot > fRadius)
			*pFlags &= ~(1 << i);
		++pPlane;
	}
	return 1;
}

void d3d_ProcessParticleSystem(LTObject *pObject)
{
	LTParticleSystem *pSystem;
	float radius;
	DDWORD clipFlags;
	ObjectLink *pLink;

	if(!g_CV_DrawParticles
#ifndef RENDERER_SOFT
	   || g_ParticleIndices.GetSize() != PARTICLE_INDEX_COUNT
#endif
	  )
		return;

	pSystem = (LTParticleSystem*)pObject;
	radius = LTMAX(pSystem->m_Scale.x, LTMAX(pSystem->m_Scale.y, pSystem->m_Scale.z)) * pSystem->m_SystemRadius;
	if(d3d_GetSphereClipFlags(&pSystem->m_SystemCenter, radius, g_ViewParams.m_ClipPlanes, &clipFlags))
	{
		pSystem->m_Flags |= FLAG_QUEUED;

		pLink = (ObjectLink*)sb_Allocate(&g_ObjectBank);
		pLink->m_pObject = pObject;
		pLink->m_Link.m_pData = pLink;
		dl_Insert(&g_ParticleSystemList, &pLink->m_Link);
	}
}

#ifdef RENDERER_SOFT
void r_DrawTranslucentParticles()
#else
void d3d_DrawParticleSystems()
#endif
{
	DLink *pCur, *pNext;
	ObjectLink *pLink;

	if(g_ParticleSystemList.m_pNext != &g_ParticleSystemList)
	{
		for(pCur=g_ParticleSystemList.m_pNext; pCur != &g_ParticleSystemList; pCur=pNext)
		{
			pLink = (ObjectLink*)pCur->m_pData;
			pNext = pCur->m_pNext;
#ifdef RENDERER_SOFT
            r_DrawParticleSystem((ParticleSystem_t *)pLink->m_pObject);
#else
            r_DrawParticleSystem(pLink->m_pObject);
#endif
			sb_Free(&g_ObjectBank, pLink);
		}
	}
}
