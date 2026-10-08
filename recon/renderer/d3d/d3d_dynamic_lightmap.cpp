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
    uint8 m_Color[3];                  // +0x30 R,G,B
    uint8 m_Unknown33[5];
    DVector m_Position;                // +0x38
    uint8 m_Unknown44[0xe4];
    float m_Radius;                    // +0x128
};

struct LMPoly; // Opaque interface type shared with d3d_texture.cpp.
struct LightmapBuildPoly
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

static uint32 d3d_ClampLightmapByte(int value)
{
    // Native indexes WORD255+value directly, with no added channel bias.
    // Measured Q16 and RGB565 channel ranges keep the index within0..762.
    return g_LightmapClampBank[255+value];
}

static int d3d_LightmapChannelDelta(int intensity, uint8 lightColor)
{
    int signedColor = ((int)lightColor * 2) - 255;
    __int64 product = (__int64)intensity * (signedColor * 65536);
    return (int)(product >> 32);
}

static WORD d3d_ApplyLightmapColor(WORD source, int intensity, const uint8 *rgb)
{
    int red = (source & 0xf800) >> 8;
    int green = (source & 0x07e0) >> 3;
    int blue = (source & 0x001f) << 3;

    red = (int)d3d_ClampLightmapByte(red + d3d_LightmapChannelDelta(intensity, rgb[0]));
    green = (int)d3d_ClampLightmapByte(green + d3d_LightmapChannelDelta(intensity, rgb[1]));
    blue = (int)d3d_ClampLightmapByte(blue + d3d_LightmapChannelDelta(intensity, rgb[2]));

    return (WORD)(((red << 8) & 0xf800) | ((green << 3) & 0x07e0) | (blue >> 3));
}

static void d3d_CopyLightmapRows(const uint8 *source, long sourcePitch, uint8 *dest,
                                long destPitch, uint32 width, uint32 height)
{
    uint32 y;
    uint32 rowBytes = width * 2;

    for(y=0; y < height; y++)
        memcpy(dest + y * destPitch, source + y * sourcePitch, rowBytes);
}

// The target uses 20 world units per lightmap texel and advances squared distance
// with first and second differences, preserving its row/pixel arithmetic order.
int d3d_BuildLightmap(LMPoly *pPoly, void *pData, long pitch,
                      uint32 width, uint32 height, void *pData2, long pitch2)
{
    LightmapBuildPoly *pBuildPoly = (LightmapBuildPoly*)pPoly;
    LightmapBuildLink *pLink = pBuildPoly->m_pDynamicLights;
    uint8 *source = (uint8*)pData;
    uint8 *dest = (uint8*)pData2;
    long sourcePitch = pitch;
    int anyLightApplied = 0;
    float uLength, vLength;
    float ux, uy, uz, vx, vy, vz;

    if(!pLink)
    {
        d3d_CopyLightmapRows(source, pitch, dest, pitch2, width, height);
        return 0;
    }

    uLength = (float)sqrt(pBuildPoly->m_pSurface->m_UAxis.x * pBuildPoly->m_pSurface->m_UAxis.x +
                          pBuildPoly->m_pSurface->m_UAxis.y * pBuildPoly->m_pSurface->m_UAxis.y +
                          pBuildPoly->m_pSurface->m_UAxis.z * pBuildPoly->m_pSurface->m_UAxis.z);
    vLength = (float)sqrt(pBuildPoly->m_pSurface->m_VAxis.x * pBuildPoly->m_pSurface->m_VAxis.x +
                          pBuildPoly->m_pSurface->m_VAxis.y * pBuildPoly->m_pSurface->m_VAxis.y +
                          pBuildPoly->m_pSurface->m_VAxis.z * pBuildPoly->m_pSurface->m_VAxis.z);
    ux = pBuildPoly->m_pSurface->m_UAxis.x * (20.0f / uLength);
    uy = pBuildPoly->m_pSurface->m_UAxis.y * (20.0f / uLength);
    uz = pBuildPoly->m_pSurface->m_UAxis.z * (20.0f / uLength);
    vx = pBuildPoly->m_pSurface->m_VAxis.x * (20.0f / vLength);
    vy = pBuildPoly->m_pSurface->m_VAxis.y * (20.0f / vLength);
    vz = pBuildPoly->m_pSurface->m_VAxis.z * (20.0f / vLength);

    for(; pLink; pLink=pLink->m_pNext)
    {
        LightmapBuildLight *pLight = pLink->m_pLight;
        float radius = pLight->m_Radius;
        double radiusSquared = (double)radius * (double)radius;
        double inverseRadiusSquared = 1.0 / radiusSquared;
        WORD hardColor = (WORD)(((pLight->m_Color[0] << 8) & 0xf800) |
                                    ((pLight->m_Color[1] << 3) & 0x07e0) |
                                    (pLight->m_Color[2] >> 3));
        int hardMode = g_CV_FastLight || (pLight->m_Flags & 0x10);
        float dx = pBuildPoly->m_LightmapOrigin.x - pLight->m_Position.x;
        float dy = pBuildPoly->m_LightmapOrigin.y - pLight->m_Position.y;
        float dz = pBuildPoly->m_LightmapOrigin.z - pLight->m_Position.z;
        double rowDistanceSquared = (double)dx * dx + (double)dy * dy + (double)dz * dz;
        float vSquared = vx * vx + vy * vy + vz * vz;
        float rowDistanceStep = 2.0f * (dx * vx + dy * vy + dz * vz) + vSquared;
        float rowDistanceStepDelta = 2.0f * vSquared;
        float uSquared = ux * ux + uy * uy + uz * uz;
        float horizontalDistanceStep = 2.0f * (dx * ux + dy * uy + dz * uz) + uSquared;
        float horizontalDistanceStepDelta = 2.0f * uSquared;
        uint32 y;

        for(y=0; y < height; y++)
        {
            uint32 x;
            double distanceSquared = rowDistanceSquared;
            float distanceStep = horizontalDistanceStep;
            const WORD *srcRow = (const WORD*)(source + y * sourcePitch);
            WORD *dstRow = (WORD*)(dest + y * pitch2);
            for(x=0; x < width; x++)
            {
                WORD input = srcRow[x];

                if(distanceSquared < radiusSquared)
                {
                    if(hardMode)
                        dstRow[x] = hardColor;
                    else
                    {
                        float attenuation = (float)((1.0 - distanceSquared * inverseRadiusSquared) * 63.0);
                        uint32 curveIndex = (uint32)attenuation;
                        dstRow[x] = d3d_ApplyLightmapColor(input, g_LightmapIntensityCurve[curveIndex], pLight->m_Color);
                    }
                    anyLightApplied = 1;
                }
                else
                    dstRow[x] = input;
                if(hardMode)
                    anyLightApplied = 1;
                distanceSquared += distanceStep;
                distanceStep += horizontalDistanceStepDelta;
            }
            rowDistanceSquared += rowDistanceStep;
            rowDistanceStep += rowDistanceStepDelta;
        }

        // Subsequent links accumulate from the just-written destination page.
        source = dest;
        sourcePitch = pitch2;
    }

    return anyLightApplied;
}
