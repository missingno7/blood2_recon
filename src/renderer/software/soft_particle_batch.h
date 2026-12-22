// 2.1 soft.ren 19a80..1a400. OURS names and provisional raster loop.
// Linux r_DrawParticleBatch, also see the matching projection in d3d_particle_driver.cpp.
#include "soft_raster.h"
#include "soft_stipple.h"
#include "lt1_particle.h"
#include "r_quaternion_body.h"
#include "lt1_object_transform.h"
#include "3d_ops.h"
#include <math.h>

int d3d_SetTexture(SharedTexture *, int, int);
extern CSWStipple g_stipple;
extern DVector g_GlobalLightScaleOver255;
float ours_ParticleSceneRed, ours_ParticleSceneGreen, ours_ParticleSceneBlue;
uint8 g_ParticleRed, g_ParticleGreen, g_ParticleBlue;

inline void r_DrawParticleRow(WORD *line, unsigned long *depth, int left, int right,
                              int y, WORD color, uint32 z, int stipple)
{
    if(stipple) g_stipple.m_row = g_stipple.m_pattern[y & 7];
    line += left;
    depth += left;
    int count = right-left;
    while(count-- > 0)
    {
        if((!stipple || (g_stipple.m_row & (1 << (left & 7)))) && z < *depth)
        {
            *depth = z;
            *line = color;
        }
        ++left;
        ++line;
        ++depth;
    }
}

inline void r_DrawParticle(TLVertex *v, float size, WORD color, int stipple)
{
    uint32 z = (uint32)(v->m_Vec.z * 65535.0f * 65535.0f);
    int left = (int)(v->m_Vec.x - size);
    if(left < g_ViewParams.m_nScreenMinX) left=g_ViewParams.m_nScreenMinX;
    int top = (int)ceil(v->m_Vec.y - size);
    if(top < g_ViewParams.m_nScreenMinY+1) top=g_ViewParams.m_nScreenMinY+1;
    int right = (int)(v->m_Vec.x + size);
    if(right > g_ViewParams.m_nScreenMaxX) right=g_ViewParams.m_nScreenMaxX;
    int bottom = (int)(v->m_Vec.y + size);
    if(bottom > g_ViewParams.m_nScreenMaxY) bottom=g_ViewParams.m_nScreenMaxY;
    int w=right-left, h=bottom-top;
    if(w<h) h=w;
    else if(h<w) w=h;
    if(w<=0) return;

    unsigned long *depth = g_pZbuffer + top*g_dwScreenWidth + left;
    WORD *line = (WORD *)g_pScreenBytes + top*g_ScreenPitchWords + left;
    int x1=(w>>1)-1, x2=w>>1, y=top;
    int upper=h>>1, lower=h-upper;
    while(upper--)
    {
        r_DrawParticleRow(line,depth,x1,x2,y,color,z,stipple);
        depth+=g_dwScreenWidth;
        line+=g_ScreenPitchWords;
        ++y; --x1; ++x2;
    }
    while(lower--)
    {
        ++x1; --x2;
        r_DrawParticleRow(line,depth,x1,x2,y,color,z,stipple);
        depth+=g_dwScreenWidth;
        line+=g_ScreenPitchWords;
        ++y;
    }
}

static PSParticle_t *r_DrawParticleBatch(ParticleSystem_t *object,
    PSParticle_t *pParticle, int nCount, DMatrix *pMat, uint32 nMode, float fRadius)
{
    DVector vColor;
    TLVertex vert;
    vColor.x = (float)g_ParticleRed * ours_ParticleSceneRed;
    vColor.y = (float)g_ParticleGreen * ours_ParticleSceneGreen;
    vColor.z = (float)g_ParticleBlue * ours_ParticleSceneBlue;
    int alpha = object->colorRGBA[3];
    float scale = fRadius * g_ViewParams.m_fFovXScale *
        (float)(g_ViewParams.m_Rect[2] - g_ViewParams.m_Rect[0]);
    if(g_pCurTexture)
        alpha = (uint8)(alpha * (g_pCurTexture->m_pTexture->m_AlphaRef * (1.0f/15.0f)));
    int stipple = alpha < 255;
    if(stipple) g_stipple.m_pattern = CSWStipple::m_pStippleMap[(alpha*100)/256];

    for(int i=0; i<nCount; i++, pParticle=pParticle->next)
    {
        vert.rhw = MatVMul_H(&vert.m_Vec, pMat, &pParticle->position);
        if(vert.m_Vec.z > g_ViewParams.m_NearZ && vert.m_Vec.z < g_ViewParams.m_FarZ &&
            -vert.m_Vec.z < vert.m_Vec.x && vert.m_Vec.x < vert.m_Vec.z &&
            vert.m_Vec.y < vert.m_Vec.z && vert.m_Vec.y > -vert.m_Vec.z)
        {
            vert.rhw = MatVMul_InPlace_H(&g_ViewParams.m_DeviceTimesProjection, &vert.m_Vec);
            float size = vert.rhw * scale;
            WORD r=(WORD)(vColor.x * pParticle->color.x);
            WORD g=(WORD)(vColor.y * pParticle->color.y);
            WORD b=(WORD)(vColor.z * pParticle->color.z);
            WORD color;
            if(g_bScreen555)
                color=((r<<7)&0x7c00) | ((g<<2)&0x3e0) | (b>>3);
            else
                color=((r<<8)&0xf800) | ((g<<3)&0x7e0) | (b>>3);
            if(stipple)
                r_DrawParticle(&vert,size,color,1);
            else
                r_DrawParticle(&vert,size,color,0);
            ++g_nParticlesDrawn;
        }
    }
    return pParticle;
}

