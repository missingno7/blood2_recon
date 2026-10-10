// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file: renderer world/BSP drawing unit; original filename unknown.
// Algorithm seed: none. Traversal and visibility bodies are binary-guided own reconstruction.
// The queue Insert specialization adapts released StdLith source; ancestry is recorded at its definition.
// Names: r_TagVisibleLeaves is supported by the Shogo GLX symbol/call graph; r_VLTagPolies is
// supported by GLX r_TagVisibleLeaves -> r_VLTagPolies(int). Other type, member, global and private callback/root names below
// are OURS provisional labels unless a line cites an existing verified declaration; offsets/layout evidence does not authenticate names.
// Verification by unchanged scripts/build_renderer.py: wrapper is EXACT_MATCH at d3d.ren 2.1 0x40720 and SDK 24.2a 0x36320. The static
// r_VLTagPolies helper remains UNPROVEN at 0x40340 / SDK 0x35f20; its body is binary-guided reconstruction.
// Phase 9: leaf collector is strict on both D3D images; visible collector is strict on all four images.
// Callback labels and the output-bound representation remain OURS; software leaf collector is unproven.
#include "r_common.h"
#define ASSERT(exp) // Original release assertions are absent.
#include "../../libs/misc/renderer/Dynarray.h" // Renderer CMoArray: measured queue layout +0/+4/+8/+10.

struct WorldBsp;
struct WorldPoly;
struct Node;
struct FastNode;
struct LeafList;
struct WorldPortal;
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
extern WORD g_TagObjectFrameCode; // Distinct object frame counter, D3D 0x52a58.

struct TagDLink
{
    TagDLink *m_pPrev; // OURS: DLink-compatible field at +0.
    TagDLink *m_pNext; // OURS: DLink-compatible field at +4.
    void *m_pData; // OURS: DLink-compatible field at +8.
};

struct Leaf // OURS: partial leaf layout; offsets follow engine wave 4.
{
    DVector m_Center;
    float m_Radius;
    LeafList *m_pLeafLists;
    TagDLink m_ObjectList;
    WorldPoly **m_ppPolies;
    WORD m_nPolies;
    WORD m_FrameCode; // Renderer observation +0x26.
    uint32 m_Unknown28;
    WORD m_nLeafLists, m_Unknown2e;
};

struct WorldBsp // OURS field labels; partial layout uses engine wave 4 offsets.
{
    uint8 prefix00[0x18];
    FastNode *m_pFastNodes;
    uint32 m_nFastNodes;
    uint8 prefix20[0x10];
    Leaf *m_pLeaves;
    uint32 m_nLeaves;
    uint32 m_Unknown38[2];
    uint32 m_nLeafListData; // Engine wave 4 verified offset +0x40.
    Node *m_pDrawRoot; // OURS: node/root passed to the BSP draw helper at +0x44.
    FastNode *m_pFastRoot; // +0x48, recovered engine layout.
    uint8 prefix4c[0x10];
    WorldPortal *m_pPortals; // +0x5c, recovered engine layout.
};

struct LTObject // OURS field labels; renderer runtime offsets are binary-observed.
{
    uint8 prefix00[0x28];
    uint32 m_Flags;
    uint8 prefix2c[0x08];
    void *m_pAttachments; // OURS: attachment chain head at +0x34.
    DVector m_Pos; // Renderer observes +0x38..+0x40 in split-plane sphere tests.
    uint8 prefix44[0x1c];
    float m_Radius; // Renderer +0x60.
    uint8 prefix64[8];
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
// Unit-local helpers are static: native 0x3f370 (attachments callback) starts with the -Qip stack-to-register entry
// and is never called directly (its callers inline it), the static-function convention of this compiler.
extern void d3d_SetSoftSky(); // callbacks initialized at +0x08 and +0x0c.
extern void r_CollectVisibleObjects(TagDLink *pObjectList, LTObject ***ppObjects, uint32 *pCount); // OURS: callback target 0x407e0.
static int r_AlwaysTrue() { return 1; } // OURS: observed unconditional visibility callback.
extern void r_RenderWorldBlocks(TagDrawContext *pContext); // OURS: target 0x40860.
static void r_ProcessObjectAttachments(LTObject *pObject, uint32 callbackData); // OURS: callback target 0x3f370.
static void r_TagLeafObjects(Leaf *pLeaf, uint32 callbackData); // OURS: callback target 0x3f490.
extern void r_CollectLeafObjects(TagDLink *pObjectList, LTObject ***ppObjects, uint32 *pCount); // OURS: callback target 0x3f3f0.
extern int r_IsPortalVisible(void *pPortal); // 0x13310; manifest-bound common_draw function.
void r_DrawBspPrepass(Node *pRoot); // OURS: target 0x3f824.
void r_DrawWorldRoot(Node *pRoot); // OURS: alternate target 0x3fdd4.
extern void r_DrawSky(); // target 0x2e280; name mapping provisional.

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
    SharedTexture *m_pTexture; // Corrected semantic role: Surface +0x48 is its texture, not lightmap data.
    struct Plane *m_pPlane;
    uint32 m_Flags;
};
struct Plane // OURS field labels; normal/distance offsets follow observed 16-byte reads.
{
    DVector m_Normal;
    float m_Distance;
};
extern CMoArray<WorldPoly *> g_QueuedWorldPolies; // OURS: pointer table at RVA 0x54fd4.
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

// OURS: TU-local specialization records the binary-observed renderer Insert revision.
// Ancestry: released StdLith CMoArray. The oracle omits the index early-out and
// stores the inserted element in a shared tail after increasing the count.
// This leaves the shared header's other instantiations and layout intact.
template <>
inline BOOL CMoArray<WorldPoly *, DefaultCache>::Insert(DWORD index, WorldPoly *const &toInsert)
{
    WorldPoly **pNewArray;
    DWORD   newSize, i;

    ASSERT( index <= m_nElements );

    // Create a new array (possibly).
    newSize = m_nElements + 1;

    //if( newSize >= (m_nElements+m_CacheSize) || m_nElements == 0 )
    if( m_Cache.GetCacheSize() == 0 )
    {
        pNewArray = _AllocateTArray( newSize + m_Cache.GetWantedCache() );
        if( !pNewArray )
            return FALSE;

        // Copy the old array into the new one, start inserting at index.
        for( i=0; i < index; i++ )
            pNewArray[i] = m_pArray[i];

        for( i=index; i < m_nElements; i++ )
            pNewArray[i+1] = m_pArray[i];


        // Free the old array and set our pointer to the new one
        if( m_pArray )
            _DeleteAndDestroyArray();

        m_Cache.SetCacheSize(m_Cache.GetWantedCache());
        m_pArray = pNewArray;
    }
    else
    {
        for( i=m_nElements; i > index; i-- )
            m_pArray[i] = m_pArray[i-1];

        m_Cache.SetCacheSize(m_Cache.GetCacheSize() - 1);

    }

    ++m_nElements;
    m_pArray[index] = toInsert;

    return TRUE;
}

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
        context.m_FrameCode = g_TagObjectFrameCode;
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
                if (pObject->m_Type != 7 || !(pObject->m_Flags & 1) || pObject->m_FrameCode == g_TagObjectFrameCode)
                    continue;

                pObject->m_FrameCode = g_TagObjectFrameCode;
                g_ObjectHandlers[pObject->m_Type].m_ProcessObjectFn(pObject);

                TagAttachment *pAttachment = (TagAttachment *)pObject->m_pAttachments;
                while (pAttachment)
                {
                    LTObject *pAttached = (LTObject *)g_pStruct->GetAttachmentObject(pObject, pAttachment);
                    if (pAttached && (pAttached->m_Flags & 1) && pAttached->m_FrameCode != g_TagObjectFrameCode)
                    {
                        g_ObjectHandlers[pAttached->m_Type].m_ProcessObjectFn(pAttached);
                        pAttached->m_FrameCode = g_TagObjectFrameCode;
                    }
                    pAttachment = pAttachment->m_pNext;
                }
            }
        }
    }

    r_DrawSky();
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

    WorldPoly **ppPoly = g_QueuedWorldPolies.GetArray();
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
            if (!pSurface->m_pTexture)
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

// SOURCE RECOVERY 2026-10-07. Everything below is BINARY_DECOMPILED, names OURS.
// D3D 2.1: attachments 0x3f370..0x3f3ef; leaf tag 0x3f490..0x3f813;
// BSP prepass 0x3f820..0x3fdcf; ordered draw 0x3fdd0..0x40333.
// Layouts agree with engine de_world_lt1.h; copied field names are not original symbols.
// OURS: prepass and ordered traversal are EXACT_MATCH on retail and SDK D3D after the all-eight gate.
// Leaf tagging and the remaining visibility driver/fast walker are still UNPROVEN.
// Software siblings compile for peer protection; no unlocated software algorithm is claimed.
struct Node
{
    uint32 m_Flags;
    WorldPoly *m_pPoly;
    Plane *m_pPlane;
    WORD m_PlaneType, m_Unknown0e;
    Leaf *m_pLeaf;
    WorldBsp *m_pWorldBsp;
    DVector m_Center;
    float m_Radius;
    TagDLink *m_pFastObjects; // Node +0x28: FastNode starts with a DLink sentinel.
    Node *m_Sides[2];
};
extern float g_WorldClipPlanes[6][4]; // OURS: view frustum at D3D 0x5288c.
extern DVector g_WorldViewPoints[5]; // OURS: frustum corners at D3D 0x52790.
// g_CurFrameCode is the existing world/leaf counter at D3D 0x52a5c.
extern int g_CV_DrawFlat; // Existing CVar provider: DrawFlat at D3D0x52b60 bypasses sky diversion.
extern void r_AddSkyPoly(WorldPoly *pPoly); // OURS: D3D 0x2cd60.
extern int g_NormalTextureStage; // Existing d3d_texture.cpp declaration.
struct RTexture;
extern RTexture *g_pBoundTextures[2]; // Existing d3d_texture.cpp declaration.
extern void r_ReallyDrawFlatPoly(WorldPoly *pPoly); // Existing d3d_draw.cpp target: D3D 0x17dc0.
extern void r_DrawTexturedWorldPoly(WorldPoly *pPoly); // OURS: D3D 0x22ae0.

static void r_ProcessObjectAttachments(LTObject *pObject, uint32 callbackData)
{
    // The opaque second callback argument is passed by the visibility walker, but not read here.
    g_ObjectHandlers[pObject->m_Type].m_ProcessObjectFn(pObject);
    for (TagAttachment *pAttachment = (TagAttachment *)pObject->m_pAttachments;
         pAttachment; pAttachment = pAttachment->m_pNext)
    {
        LTObject *pAttached = (LTObject *)g_pStruct->GetAttachmentObject(pObject, pAttachment);
        if (pAttached && (pAttached->m_Flags & 1) && pAttached->m_FrameCode != g_TagObjectFrameCode)
        {
            g_ObjectHandlers[pAttached->m_Type].m_ProcessObjectFn(pAttached);
            pAttached->m_FrameCode = g_TagObjectFrameCode;
        }
    }
}

// Frustum normals face inward: retain intersecting planes, reject only an outside sphere.
// A separate world-space plane array is used here; g_SkyClipPlanes belongs to a different view.
static int r_WorldSphereClip(DVector *pCenter, float radius, uint32 *pMask)
{
    float *pPlane = g_WorldClipPlanes[0];
    *pMask = 0x3f;
    for (int i = 0; i < 6; pPlane += 4, ++i)
    {
        float distance = pPlane[0] * pCenter->x;
        distance += pPlane[1] * pCenter->y;
        distance += pPlane[2] * pCenter->z;
        distance -= pPlane[3];
        if (distance < 0.0f - radius)
            return 0;
        if (distance > radius)
            *pMask &= ~(1 << i);
    }
    return 1;
}

static void r_QueueWorldPoly(WorldPoly *pPoly)
{
    if ((pPoly->m_pSurface->m_Flags & 0x10) && !g_CV_DrawFlat)
    {
        r_AddSkyPoly(pPoly);
        return;
    }
    // Queue high-water storage survives frames: overwrite used slots before growing it.
    if (g_nSkyClipperPolies < g_QueuedWorldPolies.GetSize())
        g_QueuedWorldPolies[g_nSkyClipperPolies] = pPoly;
    else
        g_QueuedWorldPolies.Append(pPoly);
    // Observed original behaviour: even failed Append advances the used count.
    ++g_nSkyClipperPolies;
}

static void r_TagLeafObjects(Leaf *pLeaf, uint32 callbackData)
{
    pLeaf->m_FrameCode = g_CurFrameCode;
    uint32 clipMask = 0x3f;
    if (!r_WorldSphereClip(&pLeaf->m_Center, pLeaf->m_Radius, &clipMask))
        return;
    ++g_UnknownWorldCounter529f4;

    TagDLink *pHead = &pLeaf->m_ObjectList;
    for (TagDLink *pLink = pHead->m_pNext; pLink != pHead; pLink = pLink->m_pNext)
    {
        // Leaf object links store an object-tree record; object pointer is at record +0x18.
        LTObject *pObject = *(LTObject **)((char *)pLink->m_pData + 0x18);
        if (pObject->m_Type == 7 && (pObject->m_Flags & 1) &&
            pObject->m_FrameCode != g_TagObjectFrameCode)
        {
            pObject->m_FrameCode = g_TagObjectFrameCode;
            r_ProcessObjectAttachments(pObject, callbackData);
        }
    }
    WorldPoly **ppPoly = pLeaf->m_ppPolies;
    WORD nPolies = pLeaf->m_nPolies;
    while (nPolies--)
    {
        WorldPoly *pPoly = *ppPoly++;
        if (pPoly->m_FrameCode != g_CurFrameCode)
        {
            r_QueueWorldPoly(pPoly);
            pPoly->m_FrameCode = g_CurFrameCode;
            pPoly->m_SkyClipMask = clipMask;
        }
        else
            pPoly->m_SkyClipMask |= clipMask;
    }
}

static float r_WorldPlaneDistance(Plane *pPlane, DVector *pPoint)
{
    float distance = pPoint->x * pPlane->m_Normal.x;
    distance += pPoint->y * pPlane->m_Normal.y;
    distance += pPoint->z * pPlane->m_Normal.z;
    return distance - pPlane->m_Distance;
}

// Whether any of the five frustum points lies on a requested side of this split plane.
static int r_WorldViewIntersectsSide(Plane *pPlane, int side)
{
    for (int i = 0; i < 5; ++i)
    {
        float distance = r_WorldPlaneDistance(pPlane, &g_WorldViewPoints[i]);
        if (side ? distance >= 0.0f : distance <= 0.0f)
            return 1;
    }
    return 0;
}

// OURS: these iteration values persist across recursive calls (D3D 0x54fc0..0x54fcc).
static TagDLink *s_pPrepassHead, *s_pPrepassLink;
static LTObject *s_pPrepassObject;
static WorldPoly *s_pPrepassPoly;

void r_DrawBspPrepass(Node *pNode)
{
    if (pNode->m_pFastObjects)
    {
        s_pPrepassHead = pNode->m_pFastObjects;
        for (s_pPrepassLink = s_pPrepassHead->m_pPrev;
             s_pPrepassLink != s_pPrepassHead;
             s_pPrepassLink = s_pPrepassLink->m_pPrev)
        {
            s_pPrepassObject = (LTObject *)s_pPrepassLink->m_pData;
            if (s_pPrepassObject->m_ObjectListStop)
                break;
            LTObject *pObject = s_pPrepassObject;
            if ((pObject->m_Flags & 1) &&
                pObject->m_FrameCode != g_TagObjectFrameCode &&
                g_ObjectHandlers[pObject->m_Type].m_ProcessObjectFn &&
                pObject->m_Type != 7 && !(pObject->m_Flags & 0x1000))
            {
                pObject->m_FrameCode = g_TagObjectFrameCode;
                g_ObjectHandlers[pObject->m_Type].m_ProcessObjectFn(pObject);
                for (TagAttachment *pAttachment = (TagAttachment *)pObject->m_pAttachments;
                     pAttachment; pAttachment = pAttachment->m_pNext)
                {
                    LTObject *pAttached = (LTObject *)g_pStruct->GetAttachmentObject(pObject, pAttachment);
                    if (pAttached && (pAttached->m_Flags & 1) && pAttached->m_FrameCode != g_TagObjectFrameCode)
                    {
                        g_ObjectHandlers[pAttached->m_Type].m_ProcessObjectFn(pAttached);
                        pAttached->m_FrameCode = g_TagObjectFrameCode;
                    }
                }
            }
        }
    }
    {
        Node *pSide = pNode->m_Sides[0];
        if (pSide->m_Flags & 8)
        {
            Plane *pPlane = pNode->m_pPlane;
            if (g_WorldViewPoints[0].x * pPlane->m_Normal.x + g_WorldViewPoints[0].y * pPlane->m_Normal.y + g_WorldViewPoints[0].z * pPlane->m_Normal.z - pPlane->m_Distance <= 0.0f) goto drawSide0;
            if (g_WorldViewPoints[1].x * pPlane->m_Normal.x + g_WorldViewPoints[1].y * pPlane->m_Normal.y + g_WorldViewPoints[1].z * pPlane->m_Normal.z - pPlane->m_Distance <= 0.0f) goto drawSide0;
            if (g_WorldViewPoints[2].x * pPlane->m_Normal.x + g_WorldViewPoints[2].y * pPlane->m_Normal.y + g_WorldViewPoints[2].z * pPlane->m_Normal.z - pPlane->m_Distance <= 0.0f) goto drawSide0;
            if (g_WorldViewPoints[3].x * pPlane->m_Normal.x + g_WorldViewPoints[3].y * pPlane->m_Normal.y + g_WorldViewPoints[3].z * pPlane->m_Normal.z - pPlane->m_Distance <= 0.0f) goto drawSide0;
            if (g_WorldViewPoints[4].x * pPlane->m_Normal.x + g_WorldViewPoints[4].y * pPlane->m_Normal.y + g_WorldViewPoints[4].z * pPlane->m_Normal.z - pPlane->m_Distance > 0.0f) goto skipSide0;
        drawSide0:
            r_DrawBspPrepass(pSide);
        skipSide0:;
        }
    }
    if ((g_ViewOriginX * pNode->m_pPlane->m_Normal.x + g_ViewOriginY * pNode->m_pPlane->m_Normal.y + g_ViewOriginZ * pNode->m_pPlane->m_Normal.z - pNode->m_pPlane->m_Distance) > 0.001f && pNode->m_pPoly)
    {
        s_pPrepassPoly = pNode->m_pPoly;
        if (r_WorldSphereClip(&s_pPrepassPoly->m_Center, s_pPrepassPoly->m_Radius, &s_pPrepassPoly->m_SkyClipMask))
        {
            s_pPrepassPoly->m_FrameCode = g_CurFrameCode;
            if ((s_pPrepassPoly->m_pSurface->m_Flags & 0x10) && !g_CV_DrawFlat)
                r_AddSkyPoly(s_pPrepassPoly);
            else
            {
                if (g_nSkyClipperPolies >= g_QueuedWorldPolies.GetSize())
                    g_QueuedWorldPolies.Append(s_pPrepassPoly);
                else
                    g_QueuedWorldPolies[g_nSkyClipperPolies] = s_pPrepassPoly;
                ++g_nSkyClipperPolies;
            }
        }
    }
    {
        Node *pSide = pNode->m_Sides[1];
        if (pSide->m_Flags & 8)
        {
            Plane *pPlane = pNode->m_pPlane;
            if (g_WorldViewPoints[0].x * pPlane->m_Normal.x + g_WorldViewPoints[0].y * pPlane->m_Normal.y + g_WorldViewPoints[0].z * pPlane->m_Normal.z - pPlane->m_Distance >= 0.0f) goto drawSide1;
            if (g_WorldViewPoints[1].x * pPlane->m_Normal.x + g_WorldViewPoints[1].y * pPlane->m_Normal.y + g_WorldViewPoints[1].z * pPlane->m_Normal.z - pPlane->m_Distance >= 0.0f) goto drawSide1;
            if (g_WorldViewPoints[2].x * pPlane->m_Normal.x + g_WorldViewPoints[2].y * pPlane->m_Normal.y + g_WorldViewPoints[2].z * pPlane->m_Normal.z - pPlane->m_Distance >= 0.0f) goto drawSide1;
            if (g_WorldViewPoints[3].x * pPlane->m_Normal.x + g_WorldViewPoints[3].y * pPlane->m_Normal.y + g_WorldViewPoints[3].z * pPlane->m_Normal.z - pPlane->m_Distance >= 0.0f) goto drawSide1;
            if (g_WorldViewPoints[4].x * pPlane->m_Normal.x + g_WorldViewPoints[4].y * pPlane->m_Normal.y + g_WorldViewPoints[4].z * pPlane->m_Normal.z - pPlane->m_Distance < 0.0f) goto skipSide1;
        drawSide1:
            r_DrawBspPrepass(pSide);
        skipSide1:;
        }
    }
}

// OURS: ordered world traversal follows the same independent early side branches.
void r_DrawWorldRoot(Node *pNode)
{
    if (pNode->m_Flags & 3)
        return;
    Plane *pPlane = pNode->m_pPlane;
    float distance = g_ViewOriginX * pPlane->m_Normal.x + g_ViewOriginY * pPlane->m_Normal.y + g_ViewOriginZ * pPlane->m_Normal.z - pPlane->m_Distance;
    if (distance > 0.001f)
    {
        {
            Plane *pSidePlane = pNode->m_pPlane;
            if (g_WorldViewPoints[0].x * pSidePlane->m_Normal.x + g_WorldViewPoints[0].y * pSidePlane->m_Normal.y + g_WorldViewPoints[0].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance >= 0.0f) goto drawPositiveRight;
            if (g_WorldViewPoints[1].x * pSidePlane->m_Normal.x + g_WorldViewPoints[1].y * pSidePlane->m_Normal.y + g_WorldViewPoints[1].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance >= 0.0f) goto drawPositiveRight;
            if (g_WorldViewPoints[2].x * pSidePlane->m_Normal.x + g_WorldViewPoints[2].y * pSidePlane->m_Normal.y + g_WorldViewPoints[2].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance >= 0.0f) goto drawPositiveRight;
            if (g_WorldViewPoints[3].x * pSidePlane->m_Normal.x + g_WorldViewPoints[3].y * pSidePlane->m_Normal.y + g_WorldViewPoints[3].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance >= 0.0f) goto drawPositiveRight;
            if (g_WorldViewPoints[4].x * pSidePlane->m_Normal.x + g_WorldViewPoints[4].y * pSidePlane->m_Normal.y + g_WorldViewPoints[4].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance < 0.0f) goto skipPositiveRight;
        drawPositiveRight:
            r_DrawWorldRoot(pNode->m_Sides[1]);
        skipPositiveRight:;
        }
        WorldPoly *pPoly = pNode->m_pPoly;
        if (pPoly && pPoly->m_FrameCode == g_CurFrameCode && !(pPoly->m_pSurface->m_Flags & 0x14))
        {
            if (pPoly->m_pSurface->m_pTexture)
                r_DrawTexturedWorldPoly(pPoly);
            else
            {
                if (g_pBoundTextures[g_NormalTextureStage])
                {
                    // Binary-observed: test selected stage, but clear device stage 0.
                    g_pD3DDevice->SetTexture(0, 0);
                    g_pBoundTextures[g_NormalTextureStage] = 0;
                }
                r_ReallyDrawFlatPoly(pPoly);
            }
        }
        {
            Plane *pSidePlane = pNode->m_pPlane;
            if (g_WorldViewPoints[0].x * pSidePlane->m_Normal.x + g_WorldViewPoints[0].y * pSidePlane->m_Normal.y + g_WorldViewPoints[0].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance <= 0.0f) goto drawPositiveLeft;
            if (g_WorldViewPoints[1].x * pSidePlane->m_Normal.x + g_WorldViewPoints[1].y * pSidePlane->m_Normal.y + g_WorldViewPoints[1].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance <= 0.0f) goto drawPositiveLeft;
            if (g_WorldViewPoints[2].x * pSidePlane->m_Normal.x + g_WorldViewPoints[2].y * pSidePlane->m_Normal.y + g_WorldViewPoints[2].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance <= 0.0f) goto drawPositiveLeft;
            if (g_WorldViewPoints[3].x * pSidePlane->m_Normal.x + g_WorldViewPoints[3].y * pSidePlane->m_Normal.y + g_WorldViewPoints[3].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance <= 0.0f) goto drawPositiveLeft;
            if (g_WorldViewPoints[4].x * pSidePlane->m_Normal.x + g_WorldViewPoints[4].y * pSidePlane->m_Normal.y + g_WorldViewPoints[4].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance > 0.0f) goto skipPositiveLeft;
        drawPositiveLeft:
            r_DrawWorldRoot(pNode->m_Sides[0]);
        skipPositiveLeft:;
        }
    }
    else
    {
        {
            Plane *pSidePlane = pNode->m_pPlane;
            if (g_WorldViewPoints[0].x * pSidePlane->m_Normal.x + g_WorldViewPoints[0].y * pSidePlane->m_Normal.y + g_WorldViewPoints[0].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance <= 0.0f) goto drawNegativeLeft;
            if (g_WorldViewPoints[1].x * pSidePlane->m_Normal.x + g_WorldViewPoints[1].y * pSidePlane->m_Normal.y + g_WorldViewPoints[1].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance <= 0.0f) goto drawNegativeLeft;
            if (g_WorldViewPoints[2].x * pSidePlane->m_Normal.x + g_WorldViewPoints[2].y * pSidePlane->m_Normal.y + g_WorldViewPoints[2].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance <= 0.0f) goto drawNegativeLeft;
            if (g_WorldViewPoints[3].x * pSidePlane->m_Normal.x + g_WorldViewPoints[3].y * pSidePlane->m_Normal.y + g_WorldViewPoints[3].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance <= 0.0f) goto drawNegativeLeft;
            if (g_WorldViewPoints[4].x * pSidePlane->m_Normal.x + g_WorldViewPoints[4].y * pSidePlane->m_Normal.y + g_WorldViewPoints[4].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance > 0.0f) goto skipNegativeLeft;
        drawNegativeLeft:
            r_DrawWorldRoot(pNode->m_Sides[0]);
        skipNegativeLeft:;
        }
        {
            Plane *pSidePlane = pNode->m_pPlane;
            if (g_WorldViewPoints[0].x * pSidePlane->m_Normal.x + g_WorldViewPoints[0].y * pSidePlane->m_Normal.y + g_WorldViewPoints[0].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance >= 0.0f) goto drawNegativeRight;
            if (g_WorldViewPoints[1].x * pSidePlane->m_Normal.x + g_WorldViewPoints[1].y * pSidePlane->m_Normal.y + g_WorldViewPoints[1].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance >= 0.0f) goto drawNegativeRight;
            if (g_WorldViewPoints[2].x * pSidePlane->m_Normal.x + g_WorldViewPoints[2].y * pSidePlane->m_Normal.y + g_WorldViewPoints[2].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance >= 0.0f) goto drawNegativeRight;
            if (g_WorldViewPoints[3].x * pSidePlane->m_Normal.x + g_WorldViewPoints[3].y * pSidePlane->m_Normal.y + g_WorldViewPoints[3].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance >= 0.0f) goto drawNegativeRight;
            if (g_WorldViewPoints[4].x * pSidePlane->m_Normal.x + g_WorldViewPoints[4].y * pSidePlane->m_Normal.y + g_WorldViewPoints[4].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance < 0.0f) goto skipNegativeRight;
        drawNegativeRight:
            r_DrawWorldRoot(pNode->m_Sides[1]);
        skipNegativeRight:;
        }

    }
}


// The fast BSP visibility walker: D3D 0x40860 / recursive continuation 0x40d20.
// OURS names. LeafList's size WORD is not read by this algorithm; do not infer its limit.
struct LeafList
{
    WORD m_PortalID, m_ListSize;
    uint8 *m_pList;
};
struct WorldPortal
{
    char *m_pName;
    WORD m_Unknown04, m_Flags;
    WORD m_Index, m_Unknown0a;
    DVector m_Center, m_Dims;
};
struct FastNode
{
    TagDLink m_Objects;
    Node *m_pNode;
    FastNode *m_Sides[2];
};
// Layout checks validate assumptions without contributing executable code.
#include <stddef.h>
typedef char TagCheckLeafSize[sizeof(Leaf) == 0x30 ? 1 : -1];
typedef char TagCheckNodeSize[sizeof(Node) == 0x34 ? 1 : -1];
typedef char TagCheckFastNodeSize[sizeof(FastNode) == 0x18 ? 1 : -1];
typedef char TagCheckPortalSize[sizeof(WorldPortal) == 0x24 ? 1 : -1];
typedef char TagCheckLeafPolies[offsetof(Leaf, m_ppPolies) == 0x20 ? 1 : -1];
typedef char TagCheckObjectRadius[offsetof(LTObject, m_Radius) == 0x60 ? 1 : -1];
typedef char TagCheckContextFrame[offsetof(TagDrawContext, m_FrameCode) == 0x1c ? 1 : -1];
extern uint32 g_VisibilityBitIndex; // D3D +0x54fe8.
extern uint8 *g_VisibilityBits; // D3D +0x54fec.
extern LTObject **g_VisibilityObjectCursor; // D3D +0x555b8; callbacks may update globals.
extern LTObject **g_VisibilityChildObjects; // D3D +0x555b4.
extern uint32 g_VisibilityChildObjectCount; // D3D +0x555bc.
typedef void (*TagProcessObjectFn)(LTObject *, uint32);
typedef void (*TagProcessLeafFn)(Leaf *, uint32);
typedef void (*TagCollectObjectsFn)(TagDLink *, LTObject ***, uint32 *);
typedef int (*TagPortalVisibleFn)(WorldPortal *);

static int r_ReadVisibilityBit()
{
    uint32 index = g_VisibilityBitIndex++;
    return (g_VisibilityBits[index >> 3] & (1 << (index & 7))) != 0;
}

static void r_DispatchVisibilityObjects(LTObject **ppObjects, uint32 count)
{
    g_VisibilityObjectCursor = ppObjects;
    while (count--)
    {
        LTObject *pObject = *g_VisibilityObjectCursor;
        if (pObject->m_FrameCode != g_pTagDrawContext->m_FrameCode)
        {
            pObject->m_FrameCode = g_pTagDrawContext->m_FrameCode;
            ((TagProcessObjectFn)g_pTagDrawContext->m_pCallbacks[0])(
                pObject, (uint32)g_pTagDrawContext->m_pCallbacks[4]);
        }
        ++g_VisibilityObjectCursor;
    }
}

// For child 0, reserve separate space when child 1 can reuse the original list.
// The strict '<' capacity check is observed, including rejection of exact fits.
static uint32 r_SelectVisibilityObjects(LTObject **ppObjects, uint32 count,
                                       LTObject **ppOutput, Plane *pPlane, int side)
{
    uint32 selected = 0;
    if (ppOutput + count >= g_ObjectOutputLimit)
        return 0;
    for (uint32 i = 0; i < count; ++i)
    {
        LTObject *pObject = ppObjects[i];
        if (pObject->m_FrameCode == g_pTagDrawContext->m_FrameCode)
            continue;
        float distance = r_WorldPlaneDistance(pPlane, &pObject->m_Pos);
        if (side ? distance > 0.0f - pObject->m_Radius : distance < pObject->m_Radius)
            ppOutput[selected++] = pObject;
    }
    return selected;
}

static void r_WalkVisibleFastNode(FastNode *pFastNode, LTObject **ppObjects, uint32 count)
{
    for (;;)
    {
        ((TagCollectObjectsFn)g_pTagDrawContext->m_pCallbacks[2])(
            &pFastNode->m_Objects, &ppObjects, &count);
        Leaf *pLeaf = pFastNode->m_pNode->m_pLeaf;
        if (pLeaf && r_ReadVisibilityBit())
        {
            ((TagProcessLeafFn)g_pTagDrawContext->m_pCallbacks[1])(
                pLeaf, (uint32)g_pTagDrawContext->m_pCallbacks[4]);
            r_DispatchVisibilityObjects(ppObjects, count);
            count = 0;
        }
        int leftEligible = pFastNode->m_Sides[0]->m_pNode->m_Flags & 8;
        int rightEligible = pFastNode->m_Sides[1]->m_pNode->m_Flags & 8;
        if (leftEligible && r_ReadVisibilityBit())
        {
            LTObject **ppLeft = rightEligible ? ppObjects + count : ppObjects;
            g_VisibilityChildObjectCount = r_SelectVisibilityObjects(
                ppObjects, count, ppLeft, pFastNode->m_pNode->m_pPlane, 0);
            g_VisibilityChildObjects = ppLeft;
            if (!rightEligible)
            {
                count = g_VisibilityChildObjectCount;
                ppObjects = g_VisibilityChildObjects;
                pFastNode = pFastNode->m_Sides[0];
                continue; // Original tail path: no recursive stack growth for a single side.
            }
            r_WalkVisibleFastNode(pFastNode->m_Sides[0],
                                 g_VisibilityChildObjects, g_VisibilityChildObjectCount);
        }
        if (rightEligible && r_ReadVisibilityBit())
        {
            count = r_SelectVisibilityObjects(ppObjects, count, ppObjects,
                                             pFastNode->m_pNode->m_pPlane, 1);
            pFastNode = pFastNode->m_Sides[1];
            continue;
        }
        return;
    }
}

void r_RenderWorldBlocks(TagDrawContext *pContext)
{
    // Observed fixed pointer arena: 0x4e20 bytes = 5000 pointers on the historical ABI.
    LTObject *objectScratch[5000];
    g_pTagDrawContext = pContext;
    g_ObjectOutputLimit = objectScratch + 5000;
    Leaf *pStartLeaf = (Leaf *)pContext->m_pWorldBounds;
    WorldBsp *pBsp = (WorldBsp *)pContext->m_pWorldData;
    if (!pStartLeaf || pStartLeaf->m_nLeafLists == 0)
    {
        // Without a starting visibility list the renderer collects every fast node's objects.
        // This branch does not call the leaf callback and does not frame-stamp the objects.
        for (uint32 i = 0; i < pBsp->m_nFastNodes; ++i)
        {
            LTObject **ppObjects = objectScratch;
            uint32 count = 0;
            ((TagCollectObjectsFn)pContext->m_pCallbacks[2])(
                &pBsp->m_pFastNodes[i].m_Objects, &ppObjects, &count);
            for (uint32 j = 0; j < count; ++j)
                ((TagProcessObjectFn)pContext->m_pCallbacks[0])(
                    ppObjects[j], (uint32)pContext->m_pCallbacks[4]);
        }
        return;
    }
    for (uint32 i = 0; i < pStartLeaf->m_nLeafLists; ++i)
    {
        LeafList *pList = &pStartLeaf->m_pLeafLists[i];
        if (i != 0)
        {
            WorldPortal *pPortal = &pBsp->m_pPortals[pList->m_PortalID];
            if (!(pPortal->m_Flags & 1) ||
                !((TagPortalVisibleFn)pContext->m_pCallbacks[3])(pPortal))
                continue;
        }
        g_VisibilityBitIndex = 0;
        g_VisibilityBits = pList->m_pList;
        r_WalkVisibleFastNode(pBsp->m_pFastRoot, objectScratch, 0);
    }
    // Globals retain the last cursor/context/arena bounds, as in the original function.
}
