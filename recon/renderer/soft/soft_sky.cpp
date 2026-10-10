// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original TU: software sky and sky-portal drawing unit; precise Windows filename is unestablished.
// Seed: none. OURS: binary-guided working reconstruction using Shogo Linux names/layout evidence and Blood II instructions.
// Every incomplete layout below is explicitly an OURS hypothesis. No source was copied from the seed renderers.
// Verification: scripts/build_renderer.py private full-module probes; InitSkyClipperPolies is strict on both soft images.
// r_DrawSky: B2 soft.ren 0x72c0 is IDENTICAL_UNIQUE to B2 d3d.ren 0x2e280 (strict in recon/renderer/d3d/d3d_sky.cpp);
// the body below is that accepted D3D body with the same partial layouts (Shogo Linux soft.ren symbol r_DrawSky__Fv).
#include "r_slots.h"

// OURS partial layouts (same offsets as recon/renderer/d3d/d3d_sky.cpp / common_draw.cpp).
struct ViewBoxDef
{
    DVector m_COP;
    float m_WindowSize[2];
    float m_NearZ, m_FarZ;
};
struct ViewParams
{
    ViewBoxDef m_ViewBox;                    // +0x000
    int m_Rect[4];                            // +0x01c
    uint8 m_Unknown02c[0x394];               // +0x02c .. +0x3bf
    DVector m_SkyViewPos;                    // +0x3c0
};
typedef char OursSoftSkyAssert_SkyPos[(sizeof(ViewParams)==0x3cc)?1:-1];

struct LMSceneDesc;
extern LMSceneDesc *g_pSceneDesc;
struct SkySceneDescView
{
    uint8 m_Unknown00[0xa4];
    int m_nSkyObjects;                        // +0xa4
    uint8 m_Unknowna8[0x18];
    float m_FarZ;                             // +0xc0
    uint8 m_Unknownc4[0x0c];
    DRotation m_Rotation;                     // +0xd0
};
extern int g_CV_DrawSky;                      // B2 soft RVA 0x37144; OURS label.
extern float g_CV_SkyScale;                   // B2 soft RVA 0x37100; OURS label.
extern ViewParams g_ViewParams;
ViewParams g_SkyViewParams;                   // B2 soft RVA 0x3bc10; OURS label.
float g_SkyMinX, g_SkyMinY, g_SkyMaxX, g_SkyMaxY; // OURS names; B2 soft 0x3bc00..0x3bc0c.

extern int r_CalcSkyExtents();               // Shogo Linux r_CalcSkyExtents__Fv; B2 soft 0x5ed0.
extern int r_InitFrustrum2(ViewParams *, ViewBoxDef *, float, float, float, float,
                           DVector *, DRotation *, DVector *);
extern void ours_DrawSkyObjects();           // Object-pass body recovered separately (d3d_sky_objects.cpp).

// OURS: the Windows function's two pointer fields form the circular sentinel reset by InitSkyClipperPolies.
struct SkyClipperSentinel { SkyClipperSentinel *m_pNext; SkyClipperSentinel *m_pPrev; };
static SkyClipperSentinel g_SkyClipperSentinel;
void r_InitSkyClipperPolies()
{
    g_SkyClipperSentinel.m_pNext = &g_SkyClipperSentinel;
    g_SkyClipperSentinel.m_pPrev = &g_SkyClipperSentinel;
}

static float r_LerpSkyWindow(float start, float end, float amount)
{
    return start + (end - start) * amount;
}

void r_DrawSky()
{
    float rcpWidth, rcpHeight;
    float left, top;
    float xMin, yMin, xMax, yMax;
    ViewBoxDef skyBox;

    if (!g_CV_DrawSky)
        return;
    if (((SkySceneDescView *)g_pSceneDesc)->m_nSkyObjects <= 0)
        return;
    if (!r_CalcSkyExtents())
        return;

    left = (float)g_ViewParams.m_Rect[0];
    top = (float)g_ViewParams.m_Rect[1];
    rcpWidth = 1.0f / (float)(g_ViewParams.m_Rect[2] - g_ViewParams.m_Rect[0]);
    rcpHeight = 1.0f / (float)(g_ViewParams.m_Rect[3] - g_ViewParams.m_Rect[1]);
    xMin = r_LerpSkyWindow(g_ViewParams.m_ViewBox.m_COP.x - g_ViewParams.m_ViewBox.m_WindowSize[0],
                           g_ViewParams.m_ViewBox.m_COP.x + g_ViewParams.m_ViewBox.m_WindowSize[0],
                           (g_SkyMinX - left) * rcpWidth);
    yMin = -r_LerpSkyWindow(g_ViewParams.m_ViewBox.m_COP.y - g_ViewParams.m_ViewBox.m_WindowSize[1],
                            g_ViewParams.m_ViewBox.m_COP.y + g_ViewParams.m_ViewBox.m_WindowSize[1],
                            (g_SkyMinY - top) * rcpHeight);
    xMax = r_LerpSkyWindow(g_ViewParams.m_ViewBox.m_COP.x - g_ViewParams.m_ViewBox.m_WindowSize[0],
                           g_ViewParams.m_ViewBox.m_COP.x + g_ViewParams.m_ViewBox.m_WindowSize[0],
                           (g_SkyMaxX - left) * rcpWidth);
    yMax = -r_LerpSkyWindow(g_ViewParams.m_ViewBox.m_COP.y - g_ViewParams.m_ViewBox.m_WindowSize[1],
                            g_ViewParams.m_ViewBox.m_COP.y + g_ViewParams.m_ViewBox.m_WindowSize[1],
                            (g_SkyMaxY - top) * rcpHeight);
    skyBox.m_COP.z = 1.0f;
    skyBox.m_COP.y = yMin + (yMax - yMin) * 0.5f;
    skyBox.m_COP.x = xMin + (xMax - xMin) * 0.5f;
    skyBox.m_WindowSize[1] = -(yMax - yMin) * 0.5f;
    skyBox.m_WindowSize[0] = (xMax - xMin) * 0.5f;
    skyBox.m_NearZ = 0.01f;
    skyBox.m_FarZ = ((SkySceneDescView *)g_pSceneDesc)->m_FarZ;

    DVector scale(g_CV_SkyScale, g_CV_SkyScale, g_CV_SkyScale);
    r_InitFrustrum2(&g_SkyViewParams, &skyBox,
                    g_SkyMinX, g_SkyMinY, g_SkyMaxX, g_SkyMaxY,
                    &g_ViewParams.m_SkyViewPos, &((SkySceneDescView *)g_pSceneDesc)->m_Rotation, &scale);
    ours_DrawSkyObjects();
}
