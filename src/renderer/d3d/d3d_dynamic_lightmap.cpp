// Recovered ordinary source (written-unproven) for d3d.ren 2.1 0x361f0..0x36964 and
// 0x36970..0x369c1. BINARY_DECOMPILED control flow and fields; the smooth
// distance/color algorithm is reconstructed from the instructions. No original
// filename is asserted. The texel anchor and FastLight console name are measured;
// the private field labels and C++ global label are OURS.
#include "r_slots.h"
#include <math.h>
#include <string.h>

struct LightmapBuildSurface
{
    uint8 m_Unknown00[0x24];
    DVector m_UAxis;                    // +0x24
    DVector m_VAxis;                    // +0x30
};

struct LightmapBuildLight;
struct LightmapBuildLink
{
    LightmapBuildLink *m_pNext;         // +0x00
    LightmapBuildLight *m_pLight;       // +0x04
};

struct LightmapBuildLight
{
    uint8 m_Unknown00[0x28];
    uint32 m_Flags;                     // +0x28, bit 0x10 selects hard in-radius color.
    uint8 m_Unknown2c[4];
    // OURS: inferred RGB bit fields; native SDK masks and renderer style support this view.
    uint32 m_ColorR:8, m_ColorG:8, m_ColorB:8, m_ColorA:8; // +0x30 R,G,B; fourth byte unobserved
    uint8 m_Unknown34[4];
    DVector m_Position;                // +0x38
    uint8 m_Unknown44[0xe4];
    float m_Radius;                    // +0x128
};

// OURS: measured LMPoly field view; removes the separate private cast alias.
struct LMPoly
{
    uint8 m_Unknown00[0x10];
    LightmapBuildSurface *m_pSurface;   // +0x10
    uint32 m_Unknown14;
    LightmapBuildLink *m_pDynamicLights; // +0x18
    uint32 m_Unknown1c;
    DVector m_LightmapOrigin;           // +0x20
};

// OURS name: both native initializers and all channel lookups address one
// contiguous zero/identity/full 768-WORD window. The lookup base is WORD255.
WORD g_LightmapClampBank[768];
int g_LightmapIntensityCurve[64];

// FastLight console registration binds B2.1 +0x52b84 / SDK +0x48b74.
// This C++ global label is OURS; existing registration ownership remains external.
extern int g_CV_FastLight;

void d3d_InitLightmapStuff()
{
#ifdef D3D_SDK242
    WORD i;
#else
    int i;
#endif

    for(i=0; i < 256; i++)
    {
        g_LightmapClampBank[i] = 0;
        g_LightmapClampBank[256+i] = (WORD)i;
        g_LightmapClampBank[512+i] = 255;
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
        g_LightmapIntensityCurve[i] = (int)(ramp * 65536.0f);
    }
}

// SIBLING_GUIDED: Shogo Linux glx.ren r_LightData(WorldPoly_t*, WORD*, long, long, long, WORD*, long) is this
// routine (same algorithm; Shogo takes the texel size from the world, B2 uses 20 units). The lit channel delta is the
// 16.16 saturation times the light's signed channel weight, keeping the high dword of the 64-bit product.
// OURS: helper and parameter names; original asm evidence: sonnet-asmev, 2026-11-01.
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
int d3d_BuildLightmap(LMPoly *pPoly, void *pData, long pitch,
                      uint32 width, uint32 height, void *pData2, long pitch2)
{
    LightmapBuildLink *pLink;
    LightmapBuildLight *pLight;
    WORD *pSrcLine, *pDestLine, *pSrc, *pDest;
    DVector vU, vV, vPos;
    float fMag;
    float fRowStep, fRowStepDelta, fColStep, fColStepDelta; // OURS: reference-output hypothesis.
    float fInitialColumnStep;
    float fRowDist, fCurDist, fRadiusSq, fInvRadiusSq;
    int lightColor[3], lightMin[3];
    WORD hardColor;
    int bLit, bFast, sat;
    int pixelColor[3]; // OURS: native consecutive RGB channel homes.
    uint32 x, y;

    bLit = 0;
    if(pPoly->m_pDynamicLights)
    {
        fMag = 1.0f / (float)sqrt(VEC_MAGSQR(pPoly->m_pSurface->m_UAxis));
        VEC_MULSCALAR(vU, pPoly->m_pSurface->m_UAxis, fMag * 20.0f * fMag);
        fMag = 1.0f / (float)sqrt(VEC_MAGSQR(pPoly->m_pSurface->m_VAxis));
        VEC_MULSCALAR(vV, pPoly->m_pSurface->m_VAxis, fMag * 20.0f * fMag);

        for(pLink=pPoly->m_pDynamicLights; pLink; pLink=pLink->m_pNext)
        {
            pLight = pLink->m_pLight;
            fRadiusSq = pLight->m_Radius * pLight->m_Radius;
            fInvRadiusSq = 1.0f / fRadiusSq;

            hardColor = (WORD)(((((WORD)(uint8)pLight->m_ColorR) << 8) & 0xf800) | ((((WORD)(uint8)pLight->m_ColorG) << 3) & 0x07e0) |
                (((WORD)(uint8)pLight->m_ColorB) >> 3));
            lightColor[0] = pLight->m_ColorR << 16;
            lightMin[0] = 0xff0000 - lightColor[0];
            lightColor[0] -= lightMin[0];
            lightColor[1] = pLight->m_ColorG << 16;
            lightMin[1] = 0xff0000 - lightColor[1];
            lightColor[1] -= lightMin[1];
            lightColor[2] = pLight->m_ColorB << 16;
            lightMin[2] = 0xff0000 - lightColor[2];
            lightColor[2] -= lightMin[2];

            VEC_COPY(vPos, pPoly->m_LightmapOrigin);
            VEC_SUB(vPos, vPos, pLight->m_Position);
            bFast = g_CV_FastLight || (pLight->m_Flags & 0x10);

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
                            sat = g_LightmapIntensityCurve[(uint32)((1.0f - fCurDist * fInvRadiusSq) * 63.0f)];
                            pixelColor[0] = (*pSrc & 0xf800) >> 8;
                            pixelColor[0] += d3d_LightmapFixedMul(sat, lightColor[0]);
                            pixelColor[1] = (*pSrc & 0x07e0) >> 3;
                            pixelColor[1] += d3d_LightmapFixedMul(sat, lightColor[1]);
                            pixelColor[2] = (*pSrc & 0x001f) << 3;
                            pixelColor[2] += d3d_LightmapFixedMul(sat, lightColor[2]);
                            *pDest = (WORD)(((g_LightmapClampBank[255+pixelColor[0]] << 8) & 0xf800) |
                                ((g_LightmapClampBank[255+pixelColor[1]] << 3) & 0x07e0) | (g_LightmapClampBank[255+pixelColor[2]] >> 3));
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
