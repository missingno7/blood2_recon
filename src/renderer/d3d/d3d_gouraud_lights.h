// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// OURS: header name, packaging macro, light-type labels and this commentary. d3d_ApplyGouraudPolyLights, the dynamic
// lights of a Gouraud-lit world polygon on its TLVertex colours, shared by the LT1 D3D world units as an external
// inline function (formerly a plain function of d3d_clippoly.cpp).
//
// Evidence (d3d.ren 2.1, ICL 3.0 -O1 -Qip):
//  - The image's one out-of-line copy, 0x9000, has a plain stack entry and lies among the panning-sky unit's kept
//    inline copies (dl_Insert 0x8f00, d3d_GetPolyVertices 0x8f20, r_SetCurrentTexture 0x8f60, d3d_ClipPolygon 0x9290)
//    ahead of that unit's bodies (0x9430, 0x95a0). An external non-inline function with an in-unit caller would have a
//    -Qip register entry and stub instead (traced on 0x37050).
//  - Its constant packet 1.0, 0.0, 255.0, 0.0, 1.0 (0x10057070..0x10057080) is repeated at the head of the units that
//    call it but do not keep it: the sky unit (.data1 0x10057de0, ahead of its clipper packets) and the Gouraud unit
//    (0x10058d40). Those are the discarded copies their call sites refused, compiled at the definition.
// Packaging (OURS): consumer units include this header as is; D3D_WORLDPOLY_OUT_OF_LINE (d3d_clippoly.cpp) emits it as
// an ordinary function. The includer provides WorldPoly (m_nVertices +0x40), the 0x20-byte TLVertex (m_Vec, color at
// +0x10) and DVector; the polygon's light links (+0x18) and surface (+0x10) are read by offset, as each unit has its
// own WorldPoly view.
#ifndef __D3D_GOURAUD_LIGHTS_H__
#define __D3D_GOURAUD_LIGHTS_H__

#include <math.h>

#ifndef D3D_WORLDPOLY_FN
	#ifdef D3D_WORLDPOLY_OUT_OF_LINE
		#define D3D_WORLDPOLY_FN
	#else
		#define D3D_WORLDPOLY_FN inline
	#endif
#endif

struct SharedTexture;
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

// B2 RVA 0x9000 (binary-guided). Native forms each light's contribution as c - (255 - c) in floating point (fsubr
// 255.0 / fsubp at 0x9099..0x90b7), the LT1 light-colour convention of the strict d3d_CalcLightAdd: colours below 128
// darken. The supplied third argument is not read; the loop count comes from WorldPoly +0x40. Source form as
// d3d_ApplyWorldPolyLights (d3d_worldpoly_singlepass.cpp, native code identical but for the vertex stride): AVP2
// sibling statement order, explicit vertex pointer and unsigned countdown, ternary abs, if/else-if clamps stored after
// all three.
D3D_WORLDPOLY_FN void d3d_ApplyGouraudPolyLights(WorldPoly *pPoly, TLVertex *pVertices, int unusedCount)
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
        // Squared radius assigned first: the translucent world-model tree (0x337a0), where this body is inlined into a
        // loop, keeps both values on the x87 stack and pushes them in that order (the out-of-line copy is unaffected).
        radiusSquared=pLight->m_Radius*pLight->m_Radius;
        invRadius=1.0f/pLight->m_Radius;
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

#endif
