// Blood II reconstruction -- LT1 Direct3D renderer: clip a TLVertex polygon against the view-frustum planes selected by
// a flag mask (d3d.ren 2.1 0x9290; called by 0xc840 with the global clip flags g_ClipFlags 0x10052554).
// OURS: written from the binary. The order of the planes and the flag bits (1 near, 4 left, 8 top, 0x10 right, 0x20
// bottom, 2 far) and the shape (a scratch output cursor, the polygon copied into locals, one clipper call per plane
// with the address of a distinct unused local) are those of the Talon dispatcher (AVP2-Reconstructed FUN_100264ad,
// SIBLING_SOURCE_GUIDED: LT2.2 adds a D3D-clipping early-out that LT1 does not have). The clippers are d3d_clip.cpp
// (seeded renderer_jupiter); the unit this function belongs to is not identified, it is compiled on its own (it has no
// register entry: its only caller is in another unit). Names are ours.
#include "r_common.h"
#include <math.h>

class TLVertex;

#define D3D_CLIPPOLYGON_OUT_OF_LINE
#include "d3d_clipper.h"

// A world polygon (only what is used here; the layout of soft_device.cpp / docs/seed_pass/renderer.md A07).
struct SPolyVertex					// 0x18 bytes
{
	uint32		m_Unknown00[6];
};

struct WorldPoly
{
	uint32		m_Unknown00[16];
	WORD		m_nVertices;		// +0x40
	WORD		m_nExtraVertices;	// +0x42 (the FixTJunc vertex set follows the normal one)
	SPolyVertex	m_Vertices[1];		// +0x44
};

extern int		g_CV_FixTJunc;		// 0x10052c58 "FixTJunc"
extern TLVertex	*g_pClipVerts;		// 0x10052558 (ours: the scratch vertices the clippers write)

// The vertex list of a world polygon: the extra (T-junction fixed) set when FixTJunc is on.
void d3d_GetPolyVertices(WorldPoly *pPoly, SPolyVertex **ppVertices, int *pnVertices)
{
	if(g_CV_FixTJunc)
	{
		*ppVertices = &pPoly->m_Vertices[pPoly->m_nVertices];
		*pnVertices = pPoly->m_nExtraVertices;
	}
	else
	{
		*ppVertices = pPoly->m_Vertices;
		*pnVertices = pPoly->m_nVertices;
	}
}

// OURS: this unit's view of the 0x20-byte TLVertex (3d_ops.h layout) and the light types (OURS labels).
class TLVertex { public: DVector m_Vec; float rhw; uint32 color, specular; float tu, tv; };
struct GouraudLightLink { GouraudLightLink *m_pNext; void *m_pLight; };
struct GouraudPlane { DVector m_Normal; float m_Distance; };
struct GouraudSurfaceView
{
    uint8 m_Unknown00[0x48];
    SharedTexture *m_pTexture;
    GouraudPlane *m_pPlane;
};
struct GouraudLight
{
    uint8 m_Unknown00[0x30];
    uint8 m_Red, m_Green, m_Blue;
    uint8 m_Unknown33[5];
    DVector m_Position;
    uint8 m_Unknown44[0xe4];
    float m_Radius;
};

extern int		g_nLightTests;		// 0x100529fc "Num Light Tests"

// Binary-guided body for B2 RVA 0x9000, formerly in d3d_world_gouraud.cpp. OURS placement: 0x9000 lies between
// this unit's 0x8f20 and 0x9290 and has a plain stack-argument entry, so it is not in the -Qip unit of its caller
// (0x22ae0). The supplied third argument is not read; the loop count comes from WorldPoly +0x40.
// Native forms each light's contribution as c - (255 - c) in floating point (fsubr 255.0 / fsubp at
// 0x9099..0x90b7), the LT1 light-colour convention of the strict d3d_CalcLightAdd: colours below 128 darken.
// Source form as d3d_ApplyWorldPolyLights (d3d_lightmap_pages.cpp, native code identical but for the vertex
// stride): AVP2 sibling statement order, explicit vertex pointer and unsigned countdown, ternary abs,
// if/else-if clamps stored after all three.
void d3d_ApplyGouraudPolyLights(WorldPoly *pPoly, TLVertex *pVertices, int unusedCount)
{
    GouraudLightLink *pLink = *(GouraudLightLink **)((uint8 *)pPoly + 0x18);
    GouraudPlane *pPlane;
    (void)unusedCount;
    for(; pLink; pLink=pLink->m_pNext)
    {
        GouraudLight *pLight=(GouraudLight *)pLink->m_pLight;
        DVector lightPos, delta;
        float red, green, blue;
        float planeDistance, invRadius, radiusSquared;
        TLVertex *pVertex;
        uint32 nVertices;

        lightPos.x=pLight->m_Position.x;
        lightPos.y=pLight->m_Position.y;
        lightPos.z=pLight->m_Position.z;
        red=(float)pLight->m_Red - (255.0f - (float)pLight->m_Red);
        green=(float)pLight->m_Green - (255.0f - (float)pLight->m_Green);
        blue=(float)pLight->m_Blue - (255.0f - (float)pLight->m_Blue);
        ++g_nLightTests;
        pPlane=(*(GouraudSurfaceView **)((uint8 *)pPoly + 0x10))->m_pPlane;
        planeDistance=lightPos.x*pPlane->m_Normal.x + lightPos.y*pPlane->m_Normal.y +
            lightPos.z*pPlane->m_Normal.z - pPlane->m_Distance;
        planeDistance=planeDistance<0.0f ? -planeDistance : planeDistance;
        if(planeDistance>=pLight->m_Radius)
            continue;
        invRadius=1.0f/pLight->m_Radius;
        radiusSquared=pLight->m_Radius*pLight->m_Radius;
        pVertex=pVertices;
        for(nVertices=pPoly->m_nVertices; nVertices>0; --nVertices)
        {
            delta.x=pVertex->m_Vec.x-lightPos.x;
            delta.y=pVertex->m_Vec.y-lightPos.y;
            delta.z=pVertex->m_Vec.z-lightPos.z;
            float distanceSquared=delta.x*delta.x+delta.y*delta.y+delta.z*delta.z;
            if(distanceSquared<radiusSquared)
            {
                float attenuation=1.0f-(float)sqrt(distanceSquared)*invRadius;
                uint8 *color=(uint8 *)&pVertex->color;
                int red8=color[2]+(int)(attenuation*red);
                int green8=color[1]+(int)(attenuation*green);
                int blue8=color[0]+(int)(attenuation*blue);
                if(red8>255)
                    red8=255;
                else if(red8<0)
                    red8=0;
                if(green8>255)
                    green8=255;
                else if(green8<0)
                    green8=0;
                if(blue8>255)
                    blue8=255;
                else if(blue8<0)
                    blue8=0;
                color[2]=(uint8)red8;
                color[1]=(uint8)green8;
                color[0]=(uint8)blue8;
            }
            ++pVertex;
        }
    }
}

// d3d_ClipPolygon: the shared d3d_clipper.h body, emitted here out of line (D3D_CLIPPOLYGON_OUT_OF_LINE above).
