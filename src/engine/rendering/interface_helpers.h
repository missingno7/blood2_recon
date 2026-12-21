// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (include/interface_helpers.h). See docs/licensing.md.
// RECONSTRUCTED LT1 client surface and clipping interface. OURS header layout.
// The declaration order follows Talon interface_helpers.h. Signatures follow
// interface_helpers.cpp and clientde_impl_sys.cpp. LT1 locks return 16-bit pixels.
// The LT1 surface bank in cis_Init allocates 0x28 bytes per surface. The last
// field is user data at +0x24. The LT2 alpha member is absent.
#ifndef __INTERFACE_HELPERS_H__
#define __INTERFACE_HELPERS_H__

#include "bdefs.h"
#include "GoodLinkList.h"

typedef DRESULT LTRESULT;
typedef int LTBOOL;
#define LTNULL 0
#define LTTRUE 1
#define LTFALSE 0

class LTRect {
public:
    int left, top, right, bottom;
};
struct LTWarpPt {
    float source_x, source_y, dest_x, dest_y;
};

#define MAX_WARP_POINTS 10
#define WARP_FIXED int32
#define WARP_FIXED_SHIFT 16
#define FLOAT_TO_WARP_FIXED(x) (WARP_FIXED)(x * (float)(1 << WARP_FIXED_SHIFT))

struct WarpCoords {
    short m_DestX;
    WARP_FIXED m_SourceX, m_SourceY;
};

union GenericColor { uint32 dwVal; uint16 wVal; uint8 bVal; };

typedef void *HLTBUFFER;
class CisSurface : public CGLLNode {
public:
    uint8 *m_pBackupBuffer;
    HLTBUFFER m_hBuffer;
    uint32 m_Width, m_Height;
    long m_Pitch;
    uint32 m_Flags;
    uint32 m_OptimizedTransparentColor;
    void *m_pUserData;
};

// The LT1 host RenderStruct (Client cis_DrawWarp 0x30770 calls LockScreen +0xc4 / LockSurface +0xb4; the former
// private view here had the LT2 offsets, LockSurface at +0xdc).
#include "render_host_lt1.h"
typedef RenderStruct_t RenderStruct;

extern CisSurface g_ScreenSurface;
extern RenderStruct *g_pCisRenderStruct;
extern GenericColor g_TransparentColor;
extern GenericColor g_SolidColor;

CisSurface *cis_InternalCreateSurface(DDWORD width, DDWORD height);
DRESULT cis_DeleteSurface(HSURFACE hSurface);

LTBOOL cis_RectIntersection(LTRect *pDest, LTRect *pRect1, LTRect *pRect2);
LTBOOL cis_ClipRectsScaled(
	int srcWidth, int srcHeight, int sLeft, int sTop, int sRight, int sBottom,
	int destWidth, int destHeight, int dLeft, int dTop, int dRight, int dBottom,
	LTRect *pSrcRect, LTRect *pDestRect);
LTBOOL cis_ClipRectsNonScaled(
	int srcWidth, int srcHeight, int sLeft, int sTop, int sRight, int sBottom,
	int destWidth, int destHeight, int dLeft, int dTop, LTRect *pSrcRect, LTRect *pDestRect);
void cis_GetWarpCoordinates(WarpCoords *pLeftCoords, WarpCoords *pRightCoords,
	LTWarpPt *pCoords, int nCoords, uint32 &outputMinY, uint32 &outputMaxY);
LTBOOL cis_Clip2dPoly(LTWarpPt* &pVerts, int &nVerts, float rectLeft, float rectTop,
	float rectRight, float rectBottom);
LTRESULT cis_DrawWarp(CisSurface *pDest, CisSurface *pSrc,
	WarpCoords *pLeftCoords, WarpCoords *pRightCoords, uint32 minY, uint32 maxY);
LTRESULT cis_DrawWarpTransparent(CisSurface *pDest, CisSurface *pSrc,
	WarpCoords *pLeftCoords, WarpCoords *pRightCoords, uint32 minY, uint32 maxY);
LTRESULT cis_DrawWarpSolidColor(CisSurface *pDest, CisSurface *pSrc,
	WarpCoords *pLeftCoords, WarpCoords *pRightCoords, uint32 minY, uint32 maxY);

inline LTBOOL cis_IsScreenSurface(CisSurface *pSurface)
{
    return pSurface == &g_ScreenSurface;
}
// Pitch in pixels (WORDs), as the native lock of the warp drawers (screen: byte pitch >> 1).
inline uint16 *cis_LockSurface(CisSurface *pSurface, uint32 &pitch)
{
    void *pData;
    long bytePitch;
    if (!g_pCisRenderStruct) return LTNULL;
    if (cis_IsScreenSurface(pSurface)) {
        if (g_pCisRenderStruct->LockScreen(0, 0, g_ScreenSurface.m_Width,
                g_ScreenSurface.m_Height, &pData, &bytePitch)) {
            pitch = (uint32)bytePitch >> 1;
            return (uint16*)pData;
        }
        return LTNULL;
    }
    pitch = pSurface->m_Pitch;
    return (uint16*)g_pCisRenderStruct->LockSurface(pSurface->m_hBuffer);
}
inline void cis_UnlockSurface(CisSurface *pSurface)
{
    if (cis_IsScreenSurface(pSurface)) g_pCisRenderStruct->UnlockScreen();
    else g_pCisRenderStruct->UnlockSurface(pSurface->m_hBuffer);
}
#define LTMAX(a,b) ((a) > (b) ? (a) : (b))
#define LTMIN(a,b) ((a) < (b) ? (a) : (b))

#endif
