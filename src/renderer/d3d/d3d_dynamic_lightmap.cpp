// Dynamic lightmap texels use smooth distance attenuation unless FastLight selects the hard-radius path. d3d.ren 2.1 0x361f0.
// The Shogo Mac build asserts r_LightData in lightmap_light_internal.h.
#include "r_slots.h"
#include "d3d_texture_types.h"
#include "r_dynamic_light.h"
#include "r_lighting.h"
#include "r_world_geometry.h"
#include <math.h>
#include <string.h>
#include "r_console_vars.h"

// OURS name: both native initializers and all channel lookups address one
// contiguous zero/identity/full 768-WORD window. The lookup base is WORD255.
WORD g_ClampTable[768];
int g_SaturateTable[64];

// FastLight console registration binds B2.1 +0x52b84 / SDK +0x48b74.
// This C++ global label is OURS; existing registration ownership remains external.

void r_InitClampTable()
{
#ifdef D3D_SDK242
    WORD i;
#else
    int i;
#endif

    for(i=0; i < 256; i++)
    {
        g_ClampTable[i] = 0;
        g_ClampTable[256+i] = (WORD)i;
        g_ClampTable[512+i] = 255;
    }
}

// OURS: helper at B2.1 +0x369d0; it fills the 64-entry 16.16 attenuation LUT.
void r_InitSaturateTable(float intensity)
{
#ifdef D3D_SDK242
    WORD i;
#else
    int i;
#endif

    for(i=0; i < 64; i++)
    {
        float ramp = intensity * ((float)(uint32)i * (1.0f / 63.0f));
        if(ramp > 1.0f)
            ramp = 1.0f;
        g_SaturateTable[i] = (int)(ramp * 65536.0f);
    }
}

// r_LightData writes a polygon's lightmap with the dynamic lights added to the static texels (16-bit 565). The squared
// distance to the light is stepped with first and second differences; FastLight writes the light's colour inside the
// radius instead. The name and signature are Shogo's (Shogo takes the texel size from the world, Blood II uses 20
// units). The channel delta is the high dword of saturation times the signed channel weight (asm: the image has it).
inline int d3d_LightmapFixedMul(int a, int b)
{
    int nResult;
    __asm
    {
        mov eax, a
        imul b
        mov nResult, edx
    }
    return nResult;
}

// OURS: whole per-axis helper hypothesis; names and original boundary unconfirmed.
inline void d3d_LightmapDiffs(const DVector &origin, const DVector &axis, float &step, float &delta)
{
    DVector v1, v2;
    float samples[3], differences[2];
    VEC_ADD(v1, origin, axis);
    VEC_ADD(v2, v1, axis);
    samples[0] = VEC_MAGSQR(origin);
    samples[1] = VEC_MAGSQR(v1);
    samples[2] = VEC_MAGSQR(v2);
    differences[0] = samples[1] - samples[0];
    differences[1] = samples[2] - samples[1];
    step = differences[0];
    delta = differences[1] - differences[0];
}

// The target uses 20 world units per lightmap texel and walks the squared light distance with first and second
// differences (rows: V axis, pixels: U axis).
int r_LightData(WorldPoly_t *pPoly, void *pData, long pitch,
                      uint32 width, uint32 height, void *pData2, long pitch2)
{
    LightLink *pLink;
    DynamicLight_t *pLight;
    WORD *pSrcLine, *pDestLine, *pSrc, *pDest;
    DVector vU, vV, vPos;
    float fMag;
    float fRowStep, fRowStepDelta, fColStep, fColStepDelta; // OURS: reference-output hypothesis.
    float fInitialColumnStep;
    float fRowDist, fCurDist, fRadiusSq, fInvRadiusSq;
    int lightColor[3], lightInvColor[3];
    WORD hardColor;
    int bLit, bFast, sat;
    int pixelColor[3]; // OURS: native consecutive RGB channel homes.
    uint32 x, y;

    bLit = 0;
    if(pPoly->m_pLightLinks)
    {
        fMag = 1.0f / (float)sqrt(VEC_MAGSQR(pPoly->m_pSurface->m_LightmapP));
        VEC_MULSCALAR(vU, pPoly->m_pSurface->m_LightmapP, fMag * LM_TEXEL_SIZE * fMag);
        fMag = 1.0f / (float)sqrt(VEC_MAGSQR(pPoly->m_pSurface->m_LightmapQ));
        VEC_MULSCALAR(vV, pPoly->m_pSurface->m_LightmapQ, fMag * LM_TEXEL_SIZE * fMag);

        for(pLink=pPoly->m_pLightLinks; pLink; pLink=pLink->m_pNext)
        {
            pLight = (DynamicLight_t *)pLink->m_pLight;
            fRadiusSq = pLight->m_LightRadius * pLight->m_LightRadius;
            fInvRadiusSq = 1.0f / fRadiusSq;

            hardColor = (WORD)(((((WORD)pLight->m_ColorR) << 8) & 0xf800) | ((((WORD)pLight->m_ColorG) << 3) & 0x07e0) |
                (((WORD)pLight->m_ColorB) >> 3));
            lightColor[0] = pLight->m_ColorR << 16;
            lightInvColor[0] = 0xff0000 - lightColor[0];
            lightColor[0] -= lightInvColor[0];
            lightColor[1] = pLight->m_ColorG << 16;
            lightInvColor[1] = 0xff0000 - lightColor[1];
            lightColor[1] -= lightInvColor[1];
            lightColor[2] = pLight->m_ColorB << 16;
            lightInvColor[2] = 0xff0000 - lightColor[2];
            lightColor[2] -= lightInvColor[2];

            VEC_COPY(vPos, pPoly->m_LightmapOrigin);
            VEC_SUB(vPos, vPos, pLight->m_Pos);
            bFast = g_CV_FastLight || (pLight->m_Flags & FLAG_SOLIDLIGHT);

            d3d_LightmapDiffs(vPos, vV, fRowStep, fRowStepDelta);
            d3d_LightmapDiffs(vPos, vU, fColStep, fColStepDelta);
            fInitialColumnStep = fColStep;
            fRowDist = VEC_MAGSQR(vPos);

            pSrcLine = (WORD*)pData;
            pDestLine = (WORD*)pData2;
            if(bFast)
            {
                for(y=height; y--;)
                {
                    fCurDist = fRowDist;
                    fColStep = fInitialColumnStep;
                    pSrc = pSrcLine;
                    pDest = pDestLine;
                    for(x=width; x--;)
                    {
                        if(fCurDist < fRadiusSq)
                        {
                            *pDest = hardColor;
                            bLit = 1;
                        }
                        else
                        {
                            *pDest = *pSrc;
                        }
                        fCurDist += fColStep;
                        fColStep += fColStepDelta;
                        ++pDest;
                        ++pSrc;
                    }
                    pSrcLine += pitch >> 1;
                    pDestLine += pitch2 >> 1;
                    fRowDist += fRowStep;
                    fRowStep += fRowStepDelta;
                }
            }
            else
            {
                for(y=height; y--;)
                {
                    fCurDist = fRowDist;
                    fColStep = fInitialColumnStep;
                    pSrc = pSrcLine;
                    pDest = pDestLine;
                    for(x=width; x--;)
                    {
                        if(fCurDist < fRadiusSq)
                        {
                            sat = g_SaturateTable[(uint32)((1.0f - fCurDist * fInvRadiusSq) * 63.0f)];
                            pixelColor[0] = (*pSrc & 0xf800) >> 8;
                            pixelColor[0] += d3d_LightmapFixedMul(sat, lightColor[0]);
                            pixelColor[1] = (*pSrc & 0x07e0) >> 3;
                            pixelColor[1] += d3d_LightmapFixedMul(sat, lightColor[1]);
                            pixelColor[2] = (*pSrc & 0x001f) << 3;
                            pixelColor[2] += d3d_LightmapFixedMul(sat, lightColor[2]);
                            *pDest = (WORD)(((g_ClampTable[255+pixelColor[0]] << 8) & 0xf800) |
                                ((g_ClampTable[255+pixelColor[1]] << 3) & 0x07e0) | (g_ClampTable[255+pixelColor[2]] >> 3));
                            bLit = 1;
                        }
                        else
                        {
                            *pDest = *pSrc;
                        }
                        fCurDist += fColStep;
                        fColStep += fColStepDelta;
                        ++pDest;
                        ++pSrc;
                    }
                    pSrcLine += pitch >> 1;
                    pDestLine += pitch2 >> 1;
                    fRowDist += fRowStep;
                    fRowStep += fRowStepDelta;
                }
            }

            // Subsequent lights accumulate from the just-written destination page.
            pData = pData2;
            pitch = pitch2;
        }

    }
    else
    {
        memcpy(pData2, pData, width * height * 2);
    }
    return bLit;
}
