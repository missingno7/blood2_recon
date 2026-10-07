// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file: renderer world/BSP drawing unit; original filename unknown.
// Seed: none. This source is binary-guided reconstruction, with no copied source text.
// Names: r_TagVisibleLeaves is supported by the Shogo GLX symbol/call graph; r_VLTagPolies is
// supported by GLX r_TagVisibleLeaves -> r_VLTagPolies(int). Other type, member, global and private callback/root names below
// are OURS provisional labels unless a line cites an existing verified declaration; offsets/layout evidence does not authenticate names.
// Verification by unchanged scripts/build_renderer.py: wrapper is EXACT_MATCH at d3d.ren 2.1 0x40720 and SDK 24.2a 0x36320. The static
// r_VLTagPolies helper remains UNPROVEN at 0x40340 / SDK 0x35f20; its body is incomplete binary-guided reconstruction.
// Phase 9: leaf collector is strict on both D3D images; visible collector is strict on all four images.
// Callback labels and the output-bound representation remain OURS; software leaf collector is unproven.
#include "r_common.h"

struct WorldBsp;
extern void *g_pWorldBounds; // OURS: global at d3d.ren RVA 0x52928.
extern WorldBsp *g_pWorldBsp;
struct MainWorld
{
    uint32 m_Unknown00; // OURS: field meaning unresolved.
    WorldBsp *m_pWorldBsp; // OURS name; MainWorld +0x04 pointer offset follows engine wave 4.
};
extern MainWorld *g_pMainWorld; // OURS: global pointer at RVA 0x52a60.
extern int g_CV_DrawWorld; // OURS: console variable at d3d.ren RVA 0x52b90.
extern WORD g_CurFrameCode;

struct TagDLink
{
    TagDLink *m_pPrev; // OURS: DLink-compatible field at +0.
    TagDLink *m_pNext; // OURS: DLink-compatible field at +4.
    void *m_pData; // OURS: DLink-compatible field at +8.
};

struct Leaf // OURS: partial leaf layout; offsets follow engine wave 4.
{
    uint8 prefix00[0x14];
    TagDLink m_ObjectList;
    uint8 prefix20[0x10];
};

struct WorldBsp // OURS field labels; partial layout uses engine wave 4 offsets.
{
    uint8 prefix00[0x30];
    Leaf *m_pLeaves;
    uint32 m_nLeaves;
    uint32 m_Unknown38[2];
    uint32 m_nLeafListData; // Engine wave 4 verified offset +0x40.
    void *m_pDrawRoot; // OURS: node/root passed to the BSP draw helper at +0x44.
};

struct LTObject // OURS field labels; renderer runtime offsets are binary-observed.
{
    uint8 prefix00[0x28];
    uint32 m_Flags;
    uint8 prefix2c[0x08];
    void *m_pAttachments; // OURS: attachment chain head at +0x34.
    uint8 prefix38[0x34];
    WORD m_FrameCode;
    signed char m_Type;
    uint8 prefix6f[0xb5];
    uint32 m_ObjectListStop; // OURS +0x124; nonzero ends the callback list walk.
};

struct TagAttachment // OURS: inferred chain node with next at +0x24.
{
    uint8 prefix00[0x24];
    TagAttachment *m_pNext;
};

struct ObjectHandler // existing renderer table layout; names from released GLX/Jupiter evidence.
{
    void (*m_ModuleInit)();
    void (*m_ModuleTerm)();
    int m_bModuleInitted;
    void (*m_PreFrameFn)();
    void (*m_ProcessObjectFn)(LTObject *);
};
extern ObjectHandler g_ObjectHandlers[10];

struct TagDrawContext // OURS: stack context layout from target stores at +0x00..+0x1c.
{
    void *m_pWorldBounds; // +0x00
    void *m_pWorldData; // +0x04
    void *m_pCallbacks[5]; // +0x08 .. +0x1b
    WORD m_FrameCode; // +0x1c
};
// These call-target labels remain provisional; each address is binary-observed, names are OURS.
extern void d3d_SetSoftSky(); // callbacks initialized at +0x08 and +0x0c.
extern void r_CollectVisibleObjects(TagDLink *pObjectList, LTObject ***ppObjects, uint32 *pCount); // OURS: callback target 0x407e0.
static int r_AlwaysTrue() { return 1; } // OURS: observed unconditional visibility callback.
extern void r_RenderWorldBlocks(TagDrawContext *pContext); // OURS: target 0x40860.
extern void r_ProcessObjectAttachments(LTObject *pObject); // OURS: callback target 0x3f370.
extern void r_TagLeafObjects(void *pLeafList, LTObject **ppObjects, uint32 *pCount); // OURS: callback target 0x3f490.
extern void r_CollectLeafObjects(TagDLink *pObjectList, LTObject ***ppObjects, uint32 *pCount); // OURS: callback target 0x3f3f0.
extern int r_IsPortalVisible(void *pPortal); // 0x13310; manifest-bound common_draw function.
extern void r_DrawBspPrepass(void *pRoot); // OURS: target 0x3f824.
extern void r_DrawWorldRoot(void *pRoot); // OURS: alternate target 0x3fdd4.
extern void r_TermSkyClipperPolies(); // target 0x2e280; name mapping provisional.

struct Surface;
struct WorldPoly // OURS field labels; binary observes center/radius, Surface +0x10, mask +0x3c.
{
    DVector m_Center;
    float m_Radius;
    Surface *m_pSurface;
    uint8 prefix14[0x26];
    WORD m_FrameCode;
    uint32 m_SkyClipMask; // OURS: observed clip mask at WorldPoly +0x3c.
    uint8 prefix40[0x10];
};
struct Surface // OURS field labels; offsets inferred from target dispatch accesses.
{
    uint8 prefix00[0x48];
    void *m_pLightmapData;
    struct Plane *m_pPlane;
    uint32 m_Flags;
};
struct Plane // OURS field labels; normal/distance offsets follow observed 16-byte reads.
{
    DVector m_Normal;
    float m_Distance;
};
extern WorldPoly **g_ppSkyClipperPolies; // OURS: pointer table at RVA 0x54fd4.
extern uint32 g_nSkyClipperPolies; // OURS: count at RVA 0x54fd0.
extern uint32 g_SkyClipPlaneMask; // OURS: mask at RVA 0x52554.
extern uint32 g_nWorldPoliesProcessed;
extern uint32 g_UnknownWorldCounter529f4; // observed zeroed at 0x529f4; meaning unresolved.
extern float g_ViewOriginX; // OURS: scalar at RVA 0x52910.
extern float g_ViewOriginY; // OURS: scalar at RVA 0x52914.
extern float g_ViewOriginZ; // OURS: scalar at RVA 0x52918.
// Binary float pool constants: 0x593fc = 0.01f; 0x593f8 = 0.0f.
extern float g_SkyClipPlanes[6][4]; // OURS: array at RVA 0x5282c.
extern LPDIRECT3DDEVICE3 g_pD3DDevice;
extern int g_UnknownWorldDrawSwitch4e104; // OURS: global at RVA 0x4e104.
extern int g_UnknownWorldDrawSwitch52c40; // OURS: global at RVA 0x52c40.
typedef void (*PolyFn)(WorldPoly *);
extern PolyFn g_FlatFn;
extern PolyFn g_GouraudFn;
extern PolyFn g_LightmapFn;
extern PolyFn g_PanningSkyFn;

static void r_VLTagPolies(int drawWorld)
{
    g_UnknownWorldCounter529f4 = 0;
    g_nSkyClipperPolies = 0;

    TagDrawContext context;
    context.m_pWorldBounds = 0;
    context.m_pWorldData = 0;
    context.m_pCallbacks[0] = (void *)d3d_SetSoftSky;
    context.m_pCallbacks[1] = (void *)d3d_SetSoftSky;
    context.m_pCallbacks[2] = (void *)r_CollectVisibleObjects;
    context.m_pCallbacks[3] = (void *)r_AlwaysTrue;
    context.m_pCallbacks[4] = 0;

    if (!drawWorld)
    {
        context.m_pWorldBounds = g_pWorldBounds;
        context.m_pWorldData = g_pMainWorld->m_pWorldBsp;
        context.m_pCallbacks[0] = (void *)r_ProcessObjectAttachments;
        context.m_pCallbacks[1] = (void *)r_TagLeafObjects;
        context.m_pCallbacks[2] = (void *)r_CollectLeafObjects;
        context.m_pCallbacks[3] = (void *)r_IsPortalVisible;
        context.m_pCallbacks[4] = 0;
        context.m_FrameCode = g_CurFrameCode;
        r_RenderWorldBlocks(&context);
    }
    else
    {
        r_DrawBspPrepass(g_pWorldBsp->m_pDrawRoot);
        for (uint32 leafIndex = 0; leafIndex < g_pWorldBsp->m_nLeaves; ++leafIndex)
        {
            Leaf *pLeaf = (Leaf *)((char *)g_pWorldBsp->m_pLeaves + leafIndex * 0x30);
            TagDLink *pSentinel = &pLeaf->m_ObjectList;
            for (TagDLink *pLink = pSentinel->m_pNext; pLink != pSentinel; pLink = pLink->m_pNext)
            {
                LTObject *pObject = *(LTObject **)((char *)pLink->m_pData + 0x18);
                if (pObject->m_Type != 7 || !(pObject->m_Flags & 1) || pObject->m_FrameCode == g_CurFrameCode)
                    continue;

                pObject->m_FrameCode = g_CurFrameCode;
                g_ObjectHandlers[pObject->m_Type].m_ProcessObjectFn(pObject);

                TagAttachment *pAttachment = (TagAttachment *)pObject->m_pAttachments;
                while (pAttachment)
                {
                    LTObject *pAttached = (LTObject *)g_pStruct->GetAttachmentObject(pObject, pAttachment);
                    if (pAttached && (pAttached->m_Flags & 1) && pAttached->m_FrameCode != g_CurFrameCode)
                    {
                        g_ObjectHandlers[pAttached->m_Type].m_ProcessObjectFn(pAttached);
                        pAttached->m_FrameCode = g_CurFrameCode;
                    }
                    pAttachment = pAttachment->m_pNext;
                }
            }
        }
    }

    r_TermSkyClipperPolies();
    if (!g_UnknownWorldDrawSwitch4e104)
        return;
    if (g_UnknownWorldDrawSwitch52c40)
    {
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZENABLE, FALSE);
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, FALSE);
        r_DrawWorldRoot(g_pWorldBsp->m_pDrawRoot);
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZENABLE, TRUE);
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
        return;
    }

    WorldPoly **ppPoly = g_ppSkyClipperPolies;
    while (g_nSkyClipperPolies--)
    {
        WorldPoly *pPoly = *ppPoly++;
        DVector *pCenter = &pPoly->m_Center;
        Surface *pSurface = pPoly->m_pSurface;
        Plane *pViewPlane = pSurface->m_pPlane;
        float distance = g_ViewOriginX * pViewPlane->m_Normal.x;
        distance += g_ViewOriginY * pViewPlane->m_Normal.y;
        distance += g_ViewOriginZ * pViewPlane->m_Normal.z;
        distance -= pViewPlane->m_Distance;
        if (distance <= 0.01f)
            continue;

        uint32 clipMask = pPoly->m_SkyClipMask;
        g_SkyClipPlaneMask = clipMask;

        int rejected = 0;
        for (uint32 plane = 0; plane < 6; ++plane)
        {
            uint32 planeMask = 1 << plane;
            if (!(g_SkyClipPlaneMask & planeMask))
                continue;
            float dot = g_SkyClipPlanes[plane][0] * pCenter->x;
            dot += g_SkyClipPlanes[plane][1] * pCenter->y;
            dot += g_SkyClipPlanes[plane][2] * pCenter->z;
            dot -= g_SkyClipPlanes[plane][3];
            if (dot < 0.0f - pPoly->m_Radius)
            {
                rejected = 1;
                break;
            }
            if (dot > pPoly->m_Radius)
                g_SkyClipPlaneMask &= ~planeMask;
        }

        if (rejected)
            continue;
        ++g_nWorldPoliesProcessed;
        if (!(pSurface->m_Flags & 4))
        {
            if (!pSurface->m_pLightmapData)
                g_FlatFn(pPoly);
            else if (pSurface->m_Flags & 0x80)
                g_LightmapFn(pPoly);
            else if (pSurface->m_Flags & 0x8000)
                g_PanningSkyFn(pPoly);
            else
                g_GouraudFn(pPoly);
        }
    }
}

void r_TagVisibleLeaves()
{
    if (g_pWorldBounds && g_pWorldBsp->m_nLeafListData > 0 && !g_CV_DrawWorld)
    {
        r_VLTagPolies(0);
        return;
    }
    r_VLTagPolies(1);
}

// OURS: distinct object frame counter; not the world/leaf counter.
extern WORD g_TagObjectFrameCode;
// OURS provisional label: all filter offsets and link orientation are observed.
void r_CollectLeafObjects(TagDLink *pObjectList, LTObject ***ppObjects, uint32 *pCount)
{
    TagDLink *pLink;
    LTObject *pObject;
    for(pLink=pObjectList->m_pPrev; pLink!=pObjectList; pLink=pLink->m_pPrev)
    {
        pObject=(LTObject *)pLink->m_pData;
        if(pObject->m_ObjectListStop) return;
        if((pObject->m_Flags & 1) && pObject->m_FrameCode != g_TagObjectFrameCode &&
           g_ObjectHandlers[pObject->m_Type].m_ProcessObjectFn &&
           pObject->m_Type != 7 && !(pObject->m_Flags & 0x1000))
        {
            (*ppObjects)[(*pCount)++] = pObject;
        }
    }
}

extern LTObject **g_ObjectOutputLimit; // OURS pointer bound at B2 D3D +0x54fe0.
extern TagDrawContext *g_pTagDrawContext; // OURS context pointer at +0x54fe4.
void r_CollectVisibleObjects(TagDLink *pObjectList, LTObject ***ppObjects, uint32 *pCount)
{
    TagDLink *pLink;
    LTObject *pObject;
    for(pLink=pObjectList->m_pPrev; pLink!=pObjectList; pLink=pLink->m_pPrev)
    {
        pObject=(LTObject *)pLink->m_pData;
        if(pObject->m_ObjectListStop) return;
        if(
#ifndef D3D_SDK242
           *ppObjects < g_ObjectOutputLimit &&
#endif
           pObject->m_FrameCode != g_pTagDrawContext->m_FrameCode)
        {
            uint32 index = *pCount;
            *pCount = index + 1;
            (*ppObjects)[index] = pObject;
        }
    }
}
