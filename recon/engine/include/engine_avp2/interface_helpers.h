// RECONSTRUCTED PRIVATE VIEW -- OURS; NOT original Monolith declarations.
// Layouts used by the three unproven warp drawing bodies remain hypotheses.
// Candidate-private interface view for the Blood II 2.1 cis helpers.
// Sibling evidence: AVP2-Reconstructed interface_helpers.h and Jupiter ltbasetypes.h.
// These ordinary declarations capture only fields and calls used by interface_helpers.cpp;
// native Blood II type spellings and the original TU boundary remain hypotheses.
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

// COUNT-CONTEXT RESIDUE (OURS): the AVP2 pixel-format declarations below (Pixel16/Pixel32, PFormat,
// g_ScreenFormat, g_nScreenPixelBytes) are no longer used -- Blood II's warp drawers are 16-bit only
// (interface_helpers.cpp) and need none of them at link time. Removing the declarations changes VC5's
// register allocation of the strict clip helpers of this TU; the original header's declarations in their
// place are unknown, so they stay as placeholders until that context is recovered.
class Pixel16 {
public:
    typedef uint16 type;
    void operator=(uint8 *p) { m_pPixel = (uint16 *)p; }
    void operator=(uint16 *p) { m_pPixel = p; }
    void operator=(Pixel16 &p) { *m_pPixel = *p.m_pPixel; }
    void operator=(uint16 v) { *m_pPixel = v; }
    void operator=(union GenericColor v);
    void operator++() { ++m_pPixel; }
    LTBOOL operator==(union GenericColor &v);
    LTBOOL operator!=(union GenericColor &v);
    uint16 operator[](uint32 i) { return m_pPixel[i]; }
    static uint16 GetGenericColor(union GenericColor &v);
    uint16 *m_pPixel;
};

class Pixel32 {
public:
    typedef uint32 type;
    void operator=(uint8 *p) { m_pPixel = (uint32 *)p; }
    void operator=(uint32 *p) { m_pPixel = p; }
    void operator=(Pixel32 &p) { *m_pPixel = *p.m_pPixel; }
    void operator=(uint32 v) { *m_pPixel = v; }
    void operator=(union GenericColor v);
    void operator++() { ++m_pPixel; }
    LTBOOL operator==(union GenericColor &v);
    LTBOOL operator!=(union GenericColor &v);
    uint32 operator[](uint32 i) { return m_pPixel[i]; }
    static uint32 GetGenericColor(union GenericColor &v);
    uint32 *m_pPixel;
};

union GenericColor { uint32 dwVal; uint16 wVal; uint8 bVal; };

enum BPPIdent { BPP_8P, BPP_8, BPP_16, BPP_32 };
class PFormat {
public:
    virtual void Init(BPPIdent, uint32, uint32, uint32, uint32);
    BPPIdent m_eType;
};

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
    float m_Alpha;
};

// The LT1 host RenderStruct (Client cis_DrawWarp 0x30770 calls LockScreen +0xc4 / LockSurface +0xb4; the former
// private view here had the LT2 offsets, LockSurface at +0xdc).
#include "render_host_lt1.h"
typedef RenderStruct_t RenderStruct;

extern CisSurface g_ScreenSurface;
extern RenderStruct *g_pCisRenderStruct;
extern GenericColor g_TransparentColor;
extern GenericColor g_SolidColor;
extern PFormat g_ScreenFormat;
extern uint32 g_nScreenPixelBytes;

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
