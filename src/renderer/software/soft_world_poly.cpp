// Soft 2.1, 227b0..23e9a. Mac and Linux Shogo names. Field names
// are from the existing partial views. The Mac r_FullSetupPoly2 is
// the same transform, clip and project pass as D3D's r_CalcFillInfo.
#include "soft_raster.h"
#include "r_world_geometry.h"
#include "r_dynamic_light.h"
#include "r_lighting.h"
#include "r_console_vars.h"
#include "ours_lt1_view_params.h"
#include "../d3d/d3d_clip_state.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#include "r_clip_transform.h"
#include "lt1_project_vertex.h"
#include "../d3d/r_full_setup.h"
#include "soft_spans.h"
#include <math.h>

extern float g_CV_MipmapDist;
extern int g_CV_ShowSplits;
int d3d_SetTexture(SharedTexture *, int, int);

int r_SelectMipmap(TLVertex *verts, int count)
{
    float nearest = verts->rhw;
    while(count--)
    {
        if(verts->rhw > nearest)
            nearest = verts->rhw;
        ++verts;
    }
    return 1.0f / nearest > g_CV_MipmapDist;
}

// These are the three double constants at 64310..64327.
inline uint8 r_ScaleRGB(uint8 r, uint8 g, uint8 b)
{
    return (uint8)(r * 0.2968 + g * 0.585 + b * 0.109);
}

void r_SoftLightVerts(WorldPoly_t *poly, TLVertex *verts, int count)
{
    DVector pos, delta;
    for(LightLink *link=poly->m_pLightLinks; link; link=link->m_pNext)
    {
        DynamicLight *light = (DynamicLight *)link->m_pLight;
        VEC_COPY(pos,light->m_Pos);
        uint8 c = r_ScaleRGB(light->m_ColorR,light->m_ColorG,light->m_ColorB);
        float intensity = (float)c - (255.0f - (float)c);
        ++g_nLightTests;
        LightmapPlane *plane = poly->m_pSurface->m_pPlane;
        float dist = VEC_DOT(plane->m_Normal,pos) - plane->m_Distance;
        dist = dist < 0.0f ? -dist : dist;
        if(dist < light->m_Radius)
        {
            float radiusSq = light->m_Radius * light->m_Radius;
            float inv = 1.0f / light->m_Radius;
            TLVertex *v=verts;
            for(uint32 i=poly->m_nVertices; i>0; --i, ++v)
            {
                VEC_SUB(delta,v->m_Vec,pos);
                float d = VEC_MAGSQR(delta);
                if(d < radiusSq)
                {
                    int red = v->rgb.r + (int)(intensity * (1.0f - (float)sqrt(d)*inv));
                    if(red>255) red=255;
                    else if(red<0) red=0;
                    v->rgb.r=red;
                }
            }
        }
    }
}

inline WORD r_PointerColor(void *p)
{
    return (WORD)((uint32)p & 0xffff);
}

void r_DrawWorldPoly2(WorldPoly_t *poly, ViewParams *params, int mode, int reverse, ScanFunc draw)
{
    static TLVertex buffer[30];
    TLVertex *out = buffer;
    SPolyVertex *src;
    int step;
    if(reverse)
    {
        step = -1;
        src = poly->m_Vertices + poly->m_nVertices - 1;
    }
    else
    {
        step = 1;
        src = poly->m_Vertices;
    }
    for(uint32 i=poly->m_nVertices; i>0; --i)
    {
        out->m_Vec = *src->m_pPoint;
        out->rgb.r = src->m_Color[2];
        out->rgb.g = src->m_Color[1];
        out->rgb.b = src->m_Color[0];
        out->tu = src->m_U;
        out->tv = src->m_V;
        src += step;
        ++out;
    }

    TLVertex *verts = buffer;
    int count = poly->m_nVertices;
    r_SoftLightVerts(poly,verts,count);
    if(r_FullSetupPoly2(&verts,&count,params,0))
    {
        int mip = r_SelectMipmap(verts,count);
        WORD color;
        if(g_CV_ShowSplits) color=r_PointerColor(poly);
        else color=r_PointerColor(poly->m_pSurface);
        d3d_SetTexture(poly->m_pSurface->m_pTexture,0,mip);
        if(g_CV_DrawFlat || !g_pCurTexture)
            r_RasterizePoly(verts,count,color,255,mode,r_DrawFRW);
        else
            r_RasterizePoly(verts,count,color,255,mode,draw);
    }
}

void r_DrawWorldPoly(WorldPoly_t *poly, int mode, int reverse)
{
    r_DrawWorldPoly2(poly,&g_ViewParams,mode,reverse,r_DrawTRW);
}
