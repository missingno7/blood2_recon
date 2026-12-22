// r_LightVerts for TLVertex polygons: add the linked dynamic lights to the vertex colours. Shared as an inline
// function by the world units; the one kept copy is d3d.ren 2.1 0x9000, in the panning-sky unit. Its constants are
// repeated in units that call it without keeping it (sky .data1 0x10057de0, Gouraud 0x10058d40).
// D3D_WORLDPOLY_OUT_OF_LINE (d3d_clippoly.cpp) emits it as an ordinary function. The includer provides WorldPoly_t,
// TLVertex and DVector. Header name and macros are OURS.
#ifndef __D3D_GOURAUD_LIGHTS_H__
#define __D3D_GOURAUD_LIGHTS_H__

#include "r_lighting.h"
#include "r_dynamic_light.h"
#include "r_world_geometry.h"

#include <math.h>

#ifndef D3D_WORLDPOLY_FN
	#ifdef D3D_WORLDPOLY_OUT_OF_LINE
		#define D3D_WORLDPOLY_FN
	#else
		#define D3D_WORLDPOLY_FN inline
	#endif
#endif

// A light adds c - (255 - c) per channel, attenuated by distance, so colours below 128 darken. unusedCount is not read:
// the loop uses the polygon's m_nVertices. Same form as the LMVertex r_LightVerts (d3d_worldpoly_singlepass.cpp).
D3D_WORLDPOLY_FN void r_LightVerts(WorldPoly_t *pPoly, TLVertex *pVertices, int unusedCount)
{
    LightLink *pLink = pPoly->m_pLightLinks;
    DPlane *pPlane;
    (void)unusedCount;
    for(; pLink; pLink=pLink->m_pNext)
    {
        DynamicLight_t *pLight=(DynamicLight_t *)pLink->m_pLight;
        DVector lightPos, delta;
        float red, green, blue;
        float planeDistance, invRadius, radiusSquared;
        TLVertex *pVertex;
        uint32 nVertices;

        VEC_COPY(lightPos, pLight->m_Pos);
        red=(float)pLight->m_ColorR - (255.0f - (float)pLight->m_ColorR);
        green=(float)pLight->m_ColorG - (255.0f - (float)pLight->m_ColorG);
        blue=(float)pLight->m_ColorB - (255.0f - (float)pLight->m_ColorB);
        ++g_nLightTests;
        pPlane=pPoly->m_pSurface->m_pPlane;
        planeDistance=VEC_DOT(lightPos, pPlane->m_Normal) - pPlane->m_Dist;
        planeDistance=planeDistance<0.0f ? -planeDistance : planeDistance;
        if(planeDistance>=pLight->m_LightRadius)
            continue;
        // Squared radius assigned first: the translucent world-model tree (0x337a0), where this body is inlined into a
        // loop, keeps both values on the x87 stack and pushes them in that order (the out-of-line copy is unaffected).
        radiusSquared=pLight->m_LightRadius*pLight->m_LightRadius;
        invRadius=1.0f/pLight->m_LightRadius;
        pVertex=pVertices;
        for(nVertices=pPoly->m_nVertices; nVertices>0; --nVertices)
        {
            VEC_SUB(delta, pVertex->m_Vec, lightPos);
            float distanceSquared=VEC_MAGSQR(delta);
            if(distanceSquared<radiusSquared)
            {
                float attenuation=1.0f-(float)sqrt(distanceSquared)*invRadius;
                int red8=pVertex->rgb.r+(int)(attenuation*red);
                int green8=pVertex->rgb.g+(int)(attenuation*green);
                int blue8=pVertex->rgb.b+(int)(attenuation*blue);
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
                pVertex->rgb.r=(uint8)red8;
                pVertex->rgb.g=(uint8)green8;
                pVertex->rgb.b=(uint8)blue8;
            }
            ++pVertex;
        }
    }
}

#endif
