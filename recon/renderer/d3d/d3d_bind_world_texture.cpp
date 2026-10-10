// Blood II reconstruction -- d3d.ren 2.1 world texture bind d3d_BindWorldTexture, B2 0xae40 (165 bytes).
// Its own file here (OURS packaging, not a proven native boundary): native 0xae40 has a plain stack entry and its
// callers use plain calls (particles 0xaf42, polygrid 0x2a48f, sprites 0x2e870, world models 0x35020); compiled next
// to the dispatch unit's world passes it got a -Qip register entry, and natively those passes (d3d_world_dispatch.cpp,
// d3d_world_cached.cpp, d3d_panning_sky.cpp) expand the same bind inline instead of calling it. It sits after
// d3d_SetupTransformation (0xad10, ICL -O2 without -Qip, transform.cpp) and before the particle driver 0xaef0; which
// unit it shares is unresolved. The make-current step is the out-of-line r_SetCurrentTexture (0x8f60), called only
// from here. The SDK 24.2a d3d_BindWorldTexture stays in d3d_world_dispatch.cpp. Partial views, local and helper names
// are OURS; offsets are measured.
#include "r_common.h"
#define ASSERT(exp)
#include "dlink.h"

struct RTexture
{
    float m_UScale, m_VScale;
    LPDIRECT3DTEXTURE2 m_pD3DTexture;
    IDirectDrawSurface4 *m_pSurface;
    uint32 m_MemoryBytes;
    WORD m_FrameCode;
    void *m_pData;
    DLink m_Link;
    WORD m_Width, m_Height;
    SharedTexture *m_pSharedTexture;
    uint8 m_bFullbrite, m_Stage;            // +0x30, +0x31
    WORD m_b8Bit;
    uint32 m_Flags;
    RTexture *m_pNext;                      // +0x38: the per-stage copies of one shared texture
};
struct SharedTexture { uint32 m_Unknown00; void *m_pEngineData; RTexture *m_pRenderData; };

extern RTexture *g_pBoundTextures[2];
extern RTexture *d3d_LoadTexture(SharedTexture *, uint32, uint32);
extern void r_SetCurrentTexture(RTexture *pTexture);

// The stage lookup of the inline world binds (d3d_world_cached.cpp, d3d_panning_sky.cpp), here on the list head.
inline RTexture *r_FindStageTexture(RTexture *pList, int stage)
{
    RTexture *pCur;
    for(pCur=pList;pCur;pCur=pCur->m_pNext)
        if(pCur->m_Stage==(uint8)stage)
            return pCur;
    return 0;
}

// Find the texture's copy for the stage (load it on a miss, linking a second-stage copy after the first) and make it
// current unless it already is.
int d3d_BindWorldTexture(SharedTexture *pShared, int stage)
{
    RTexture *pTexture, *pHead=pShared->m_pRenderData;
    if(pHead && (pTexture=r_FindStageTexture(pHead,stage)))
    {
        if(g_pBoundTextures[stage]==pTexture)
            return 1;
    }
    else
    {
        pTexture=pShared->m_pRenderData;
        if(pTexture)
        {
            RTexture *pNew=d3d_LoadTexture(pShared,stage,1);
            if(!pNew)
                return 0;
            pNew->m_pNext=pTexture->m_pNext;
            pTexture->m_pNext=pNew;
            pTexture=pNew;
        }
        else
        {
            pTexture=d3d_LoadTexture(pShared,stage,0);
            if(!pTexture)
                return 0;
        }
    }
    r_SetCurrentTexture(pTexture);
    return 1;
}
