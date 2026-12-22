// 2.1 soft.ren 19a80..1a400. OURS local names. The Mac batch at 11e48
// shares the two halves of the diamond but blends instead of stippling.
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

static PSParticle_t *r_DrawParticleBatch(ParticleSystem_t *object,
    PSParticle_t *pParticle, int nCount, DMatrix *pMat, uint32 nMode, float fRadius)
{
    DVector vColor;
    TLVertex vert;
    vColor.x = (float)g_ParticleRed * ours_ParticleSceneRed;
    vColor.y = (float)g_ParticleGreen * ours_ParticleSceneGreen;
    vColor.z = (float)g_ParticleBlue * ours_ParticleSceneBlue;
    uint8 alpha = object->colorRGBA[3];
    float scale = fRadius * g_ViewParams.m_fFovXScale *
        (float)(g_ViewParams.m_Rect[2] - g_ViewParams.m_Rect[0]);
    if(g_pCurTexture)
        alpha = (uint8)(object->colorRGBA[3] * (g_pCurTexture->m_pTexture->m_AlphaRef / 15.0f));
    int stipple = 0;
    if(alpha < 255)
    {
        stipple = 1;
        g_stipple.SetAlpha(alpha);
    }

    for(int i = 0; i<nCount; i++, pParticle = pParticle->next)
    {
        MatVMul_H(&vert.m_Vec, pMat, &pParticle->position);
        if(vert.m_Vec.z > g_ViewParams.m_NearZ && vert.m_Vec.z < g_ViewParams.m_FarZ &&
            -vert.m_Vec.z < vert.m_Vec.x && vert.m_Vec.x < vert.m_Vec.z &&
            vert.m_Vec.y < vert.m_Vec.z && vert.m_Vec.y > -vert.m_Vec.z)
        {
            vert.rhw = MatVMul_InPlace_H(&g_ViewParams.m_DeviceTimesProjection, &vert.m_Vec);
            float size = scale * vert.rhw;
            WORD r = (WORD)(pParticle->color.x * vColor.x);
            WORD g = (WORD)(pParticle->color.y * vColor.y);
            WORD b = (WORD)(pParticle->color.z * vColor.z);
            WORD color;
            if(!g_bScreen555)
                color = ((r<<8)&0xf800) | ((g<<3)&0x7e0) | (b>>3);
            else
                color = ((r<<7)&0x7c00) | ((g<<2)&0x3e0) | (b>>3);
            uint32 z = (uint32)(vert.m_Vec.z * 65535.0f * 65535.0f);
            int left = (int)(vert.m_Vec.x - size);
            if(left < g_ViewParams.m_nScreenMinX) left = g_ViewParams.m_nScreenMinX;
            int top = (int)ceil(vert.m_Vec.y - size);
            if(top < g_ViewParams.m_nScreenMinY+1) top = g_ViewParams.m_nScreenMinY+1;
            int right = (int)(vert.m_Vec.x + size);
            if(right > g_ViewParams.m_nScreenMaxX) right = g_ViewParams.m_nScreenMaxX;
            int bottom = (int)(vert.m_Vec.y + size);
            if(bottom > g_ViewParams.m_nScreenMaxY) bottom = g_ViewParams.m_nScreenMaxY;
            int w = right-left, h = bottom-top;
            if(w<h) h = w;
            else if(h<w) w = h;

            if(w>0)
            {
                int upper = h>>1, lower = h-upper;
                WORD *line = (WORD *)g_pScreenBytes + (left + top*g_ScreenPitchWords);
                unsigned long *depth = g_pZbuffer + (left + top*g_ZBPitchDWords);
                int x2 = w>>1, x1 = x2-1;
                if(stipple)
                {
                    // 1a180, 1a249, 1a384: the stipple column keeps advancing
                    // across scanlines and through both halves of the particle.
                    int x = left, y = top;
                    while(upper--)
                    {
                        g_stipple.SetScanLine(y);
                        WORD *pixel = line + x1;
                        unsigned long *pZ = depth + x1;
                        int count = x2 - x1;
                        while(count-- > 0)
                        {
                            if(g_stipple.IsPointOn(x) && z < *pZ)
                            {
                                *pZ = z;
                                *pixel = color;
                            }
                            ++pZ;
                            ++pixel;
                            ++x;
                        }
                        line += g_ScreenPitchWords;
                        depth += g_ZBPitchDWords;
                        ++y;
                        --x1; ++x2;
                    }
                    while(lower--)
                    {
                        g_stipple.SetScanLine(y);
                        ++x1; --x2;
                        WORD *pixel = line + x1;
                        unsigned long *pZ = depth + x1;
                        int count = x2 - x1;
                        while(count-- > 0)
                        {
                            if(g_stipple.IsPointOn(x) && z < *pZ)
                            {
                                *pZ = z;
                                *pixel = color;
                            }
                            ++pZ;
                            ++pixel;
                            ++x;
                        }
                        line += g_ScreenPitchWords;
                        depth += g_ZBPitchDWords;
                        ++y;
                    }
                }
                else
                {
                    while(upper--)
                    {
                        WORD *pixel = line + x1;
                        unsigned long *pZ = depth + x1;
                        int count = x2 - x1;
                        while(count-- > 0)
                        {
                            if(z < *pZ)
                            {
                                *pZ = z;
                                *pixel = color;
                            }
                            ++pZ;
                            ++pixel;
                        }
                        line += g_ScreenPitchWords;
                        depth += g_ZBPitchDWords;
                        --x1; ++x2;
                    }
                    while(lower--)
                    {
                        ++x1; --x2;
                        WORD *pixel = line + x1;
                        unsigned long *pZ = depth + x1;
                        int count = x2 - x1;
                        while(count-- > 0)
                        {
                            if(z < *pZ)
                            {
                                *pZ = z;
                                *pixel = color;
                            }
                            ++pZ;
                            ++pixel;
                        }
                        line += g_ScreenPitchWords;
                        depth += g_ZBPitchDWords;
                    }
                }
            }
            ++g_nParticlesDrawn;
        }
    }
    return pParticle;
}

