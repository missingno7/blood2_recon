// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file: renderer world/BSP drawing unit; original filename unknown.
// Algorithm seed: none. Traversal and visibility bodies are binary-guided own reconstruction.
// The queue Insert specialization adapts released StdLith source; ancestry is recorded at its definition.
// Names: r_TagVisibleLeaves is supported by the Shogo GLX symbol/call graph; r_VLTagPolies is
// supported by GLX r_TagVisibleLeaves -> r_VLTagPolies(int). Other type, member, global and private callback/root names below
// are OURS provisional labels unless a line cites an existing verified declaration; offsets/layout evidence does not authenticate names.
// Verification by unchanged scripts/build_renderer.py: wrapper is EXACT_MATCH at d3d.ren 2.1 0x40720 and SDK 24.2a 0x36320. The static
// r_VLTagPolies driver is EXACT_MATCH at 0x40340 / SDK 0x35f20 after the all-eight gate.
// Phase 9: leaf collector is strict on both D3D images; visible collector is strict on all four images.
// Callback labels and the output-bound representation remain OURS; software leaf collector is unproven.
#include "r_common.h"
#define ASSERT(exp) // Original release assertions are absent.
#include "libraries/stdlith/renderer/Dynarray.h" // Renderer CMoArray: measured queue layout +0/+4/+8/+10.

struct WorldBsp;
struct WorldPoly;
struct Node;
struct FastNode;
struct LeafList;
struct UserPortal_t;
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
    // Name from surviving LT descendant de_world.h; original B2 spelling unproven.
    // Native software +0x28 supplies the maximum PVS distance; zero selects 65000.0f.
    float m_MaxVisDist;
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
    UserPortal_t *m_pPortals; // +0x5c, recovered engine layout.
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

struct TagDrawContext // OURS member names; VisitPVSRequest layout supported by Shogo.
{
    TagDrawContext();
    void *m_pWorldBounds;
    void *m_pWorldData;
    void (*m_ObjectCallback)(LTObject *, uint32);
    void (*m_LeafCallback)(Leaf *, uint32);
    void (*m_AddObjects)(TagDLink *, LTObject ***, uint32 *);
    int (*m_PortalTest)(UserPortal_t *);
    uint32 m_UserData;
    WORD m_FrameCode;
};
// UserPortal_t pointer type follows original Shogo Linux/Mac renderer symbols.
// These call-target labels remain provisional; each address is binary-observed, names are OURS.
// Unit-local helpers are static: native 0x3f370 (attachments callback) starts with the -Qip stack-to-register entry
// and is never called directly (its callers inline it), the static-function convention of this compiler.
extern void r_CollectVisibleObjects(TagDLink *pObjectList, LTObject ***ppObjects, uint32 *pCount); // OURS: callback target 0x407e0.
static int r_AlwaysTrue() { return 1; } // OURS: observed unconditional visibility callback.
extern void r_RenderWorldBlocks(TagDrawContext *pContext); // OURS label for shared VisitPVS, separate TU at 0x40860.
static void r_ProcessObjectAttachments(LTObject *pObject, uint32 callbackData); // OURS: callback target 0x3f370.
static void r_TagLeafObjects(Leaf *pLeaf, uint32 callbackData); // OURS: callback target 0x3f490.
extern void r_CollectLeafObjects(TagDLink *pObjectList, LTObject ***ppObjects, uint32 *pCount); // OURS: callback target 0x3f3f0.
extern int r_IsPortalVisible(UserPortal_t *pPortal); // 0x13310; manifest-bound common_draw function.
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
extern uint32 g_ClipMask; // Existing draw global at RVA 0x52554.
extern int g_nWorldPoliesProcessed;
extern int g_nVisibleLeaves; // Existing renderer statistic; Shogo g_nVisibleLeaves and D3D print callback.
// Binary float pool constants: 0x593fc = 0.01f; 0x593f8 = 0.0f.
#ifdef RENDERER_SOFT
extern float g_SkyClipPlanes[6][4]; // OURS: array at RVA 0x5282c.
#endif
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

extern TagDrawContext *g_pTagDrawContext; // Shared VisitPVS context; software collector uses its frame code.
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
        if((pObject->m_Flags & 1) &&
#ifdef RENDERER_SOFT
           !(pObject->m_Flags & 0x400) &&
           pObject->m_FrameCode != g_pTagDrawContext->m_FrameCode &&
#else
           pObject->m_FrameCode != g_TagObjectFrameCode &&
#endif
           g_ObjectHandlers[pObject->m_Type].m_ProcessObjectFn &&
#ifndef RENDERER_SOFT
           pObject->m_Type != 7 &&
#endif
           !(pObject->m_Flags & 0x1000))
        {
            (*ppObjects)[(*pCount)++] = pObject;
        }
    }
}

extern LTObject **g_ObjectOutputLimit; // OURS pointer bound at B2 D3D +0x54fe0.
// g_pTagDrawContext is declared above the software-aware leaf collector.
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
// Leaf tagging is EXACT_MATCH on both D3D images after the unchanged all-eight publication gate.
// Shared VisitPVS traversal proof is recorded in visit_pvs.cpp.
// Software attachment/collector/leaf callback variants follow native request-proven entries.
// The software visibility driver remains UNPROVEN. Software BSP and complete world-tag/draw
// wrappers are EXACT_MATCH on both software images after the unchanged all-eight publication gate.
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
// g_CurFrameCode is the existing world/leaf counter at D3D 0x52a5c.
extern int g_CV_DrawFlat; // Existing CVar provider: DrawFlat at D3D0x52b60 bypasses sky diversion.
extern void r_AddSkyPoly(WorldPoly *pPoly); // OURS: D3D 0x2cd60.
extern int g_NormalTextureStage; // Existing d3d_texture.cpp declaration.
struct RTexture;
extern RTexture *g_pBoundTextures[2]; // Existing d3d_texture.cpp declaration.
extern void r_ReallyDrawFlatPoly(WorldPoly *pPoly); // Existing d3d_draw.cpp target: D3D 0x17dc0.
extern void r_DrawTexturedGouraudWorldPoly(WorldPoly *pPoly); // OURS: D3D 0x22ae0.

static void r_ProcessObjectAttachments(LTObject *pObject, uint32 callbackData)
{
    // The opaque second callback argument is passed by the visibility walker, but not read here.
#ifdef RENDERER_SOFT
    if (!(pObject->m_Flags & 1) || (pObject->m_Flags & 0x400) ||
        !g_ObjectHandlers[pObject->m_Type].m_ProcessObjectFn)
        return;
#endif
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
// Use the world-space plane block rather than the sky-tagging plane block.
// BINARY_DECOMPILED: shared sphere-clip source form, with the plane-array argument
// supported by d3d_GetSphereClipFlags in the reconstructed setupmodel/particle units.
// Field/private helper names remain OURS; VEC_DOT is released AppHeaders source.
static inline int r_WorldSphereClip(DVector *pPos, float radius, Plane *pPlanes, uint32 *pFlags)
{
    int i;
    float dot;
    Plane *pPlane;
    *pFlags = 0x3f;
    pPlane = pPlanes;
    for(i=0; i < 6; i++)
    {
        dot = VEC_DOT(pPlane->m_Normal, *pPos) - pPlane->m_Distance;
        if(dot < -radius)
            return 0;
        else if(dot > radius)
            *pFlags &= ~(1 << i);
        ++pPlane;
    }
    return 1;
}

#ifdef RENDERER_SOFT
// BINARY_DECOMPILED: software leaf callback; native request pointers prove retail0x24840 / SDK0x21090.
// Software has no leaf object-grid walk or polygon queue here; it tags masks and registers sky polygons.
static void r_TagLeafObjects(Leaf *pLeaf, uint32 callbackData)
{
    pLeaf->m_FrameCode = g_CurFrameCode;
    uint32 clipMask;
    if (!r_WorldSphereClip(&pLeaf->m_Center, pLeaf->m_Radius, (Plane *)g_ViewParams.m_ReallyCloseClipPlanes, &clipMask))
        return;
    ++g_nVisibleLeaves;
    WorldPoly **ppPoly = pLeaf->m_ppPolies;
    WORD nPolies = pLeaf->m_nPolies;
    while (nPolies--)
    {
        WorldPoly *pPoly = *ppPoly;
        if (pPoly->m_FrameCode == g_CurFrameCode)
            pPoly->m_SkyClipMask |= clipMask;
        else
        {
            if ((pPoly->m_pSurface->m_Flags & 0x10) && !g_CV_DrawFlat)
                r_AddSkyPoly(pPoly);
            pPoly->m_FrameCode = g_CurFrameCode;
            pPoly->m_SkyClipMask = clipMask;
        }
        ++ppPoly;
    }
}
#else
// OURS source form of the Shogo-supported r_AddLeafPolyGrids(Leaf*) helper.
// The attachment callback's second argument is not read by its strict body.
static inline void r_AddLeafPolyGrids(Leaf *pLeaf)
{
    TagDLink *pHead = &pLeaf->m_ObjectList;
    for (TagDLink *pLink = pHead->m_pNext; pLink != pHead; pLink = pLink->m_pNext)
    {
        // Leaf object links store an object-tree record; object pointer is at record +0x18.
        LTObject *pObject = *(LTObject **)((char *)pLink->m_pData + 0x18);
        if (pObject->m_Type == 7 && (pObject->m_Flags & 1) &&
            pObject->m_FrameCode != g_TagObjectFrameCode)
        {
            pObject->m_FrameCode = g_TagObjectFrameCode;
            r_ProcessObjectAttachments(pObject, 0);
        }
    }
}

static void r_TagLeafObjects(Leaf *pLeaf, uint32 callbackData)
{
    pLeaf->m_FrameCode = g_CurFrameCode;
    uint32 clipMask;
    if (!r_WorldSphereClip(&pLeaf->m_Center, pLeaf->m_Radius, (Plane *)g_ViewParams.m_ReallyCloseClipPlanes, &clipMask))
        return;
    ++g_nVisibleLeaves;

    r_AddLeafPolyGrids(pLeaf);
    WorldPoly **ppPoly = pLeaf->m_ppPolies;
    WORD nPolies = pLeaf->m_nPolies;
    while (nPolies--)
    {
        WorldPoly *pPoly = *ppPoly;
        if (pPoly->m_FrameCode == g_CurFrameCode)
            pPoly->m_SkyClipMask |= clipMask;
        else
        {
            if ((pPoly->m_pSurface->m_Flags & 0x10) && !g_CV_DrawFlat)
                r_AddSkyPoly(pPoly);
            else
            {
                if (g_nSkyClipperPolies >= g_QueuedWorldPolies.GetSize())
                    g_QueuedWorldPolies.Append(pPoly);
                else
                    g_QueuedWorldPolies[g_nSkyClipperPolies] = pPoly;
                ++g_nSkyClipperPolies;
            }
            pPoly->m_FrameCode = g_CurFrameCode;
            pPoly->m_SkyClipMask = clipMask;
        }
        ++ppPoly;
    }
}
#endif

#ifdef RENDERER_SOFT
#include "ours_lt1_view_params.h"
static Plane s_SoftClipPlanes[6]; // OURS: renderer working copy at retail0x5c5d0 / SDK0x585c0.


#endif

#ifndef RENDERER_SOFT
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
        float distance = r_WorldPlaneDistance(pPlane, &g_ViewParams.m_ViewPoints[i]);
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
            if (g_ViewParams.m_ViewPoints[0].x * pPlane->m_Normal.x + g_ViewParams.m_ViewPoints[0].y * pPlane->m_Normal.y + g_ViewParams.m_ViewPoints[0].z * pPlane->m_Normal.z - pPlane->m_Distance <= 0.0f) goto drawSide0;
            if (g_ViewParams.m_ViewPoints[1].x * pPlane->m_Normal.x + g_ViewParams.m_ViewPoints[1].y * pPlane->m_Normal.y + g_ViewParams.m_ViewPoints[1].z * pPlane->m_Normal.z - pPlane->m_Distance <= 0.0f) goto drawSide0;
            if (g_ViewParams.m_ViewPoints[2].x * pPlane->m_Normal.x + g_ViewParams.m_ViewPoints[2].y * pPlane->m_Normal.y + g_ViewParams.m_ViewPoints[2].z * pPlane->m_Normal.z - pPlane->m_Distance <= 0.0f) goto drawSide0;
            if (g_ViewParams.m_ViewPoints[3].x * pPlane->m_Normal.x + g_ViewParams.m_ViewPoints[3].y * pPlane->m_Normal.y + g_ViewParams.m_ViewPoints[3].z * pPlane->m_Normal.z - pPlane->m_Distance <= 0.0f) goto drawSide0;
            if (g_ViewParams.m_ViewPoints[4].x * pPlane->m_Normal.x + g_ViewParams.m_ViewPoints[4].y * pPlane->m_Normal.y + g_ViewParams.m_ViewPoints[4].z * pPlane->m_Normal.z - pPlane->m_Distance > 0.0f) goto skipSide0;
        drawSide0:
            r_DrawBspPrepass(pSide);
        skipSide0:;
        }
    }
    if ((g_ViewParams.m_Pos.x * pNode->m_pPlane->m_Normal.x + g_ViewParams.m_Pos.y * pNode->m_pPlane->m_Normal.y + g_ViewParams.m_Pos.z * pNode->m_pPlane->m_Normal.z - pNode->m_pPlane->m_Distance) > 0.001f && pNode->m_pPoly)
    {
        s_pPrepassPoly = pNode->m_pPoly;
        if (r_WorldSphereClip(&s_pPrepassPoly->m_Center, s_pPrepassPoly->m_Radius, (Plane *)g_ViewParams.m_ReallyCloseClipPlanes, &s_pPrepassPoly->m_SkyClipMask))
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
            if (g_ViewParams.m_ViewPoints[0].x * pPlane->m_Normal.x + g_ViewParams.m_ViewPoints[0].y * pPlane->m_Normal.y + g_ViewParams.m_ViewPoints[0].z * pPlane->m_Normal.z - pPlane->m_Distance >= 0.0f) goto drawSide1;
            if (g_ViewParams.m_ViewPoints[1].x * pPlane->m_Normal.x + g_ViewParams.m_ViewPoints[1].y * pPlane->m_Normal.y + g_ViewParams.m_ViewPoints[1].z * pPlane->m_Normal.z - pPlane->m_Distance >= 0.0f) goto drawSide1;
            if (g_ViewParams.m_ViewPoints[2].x * pPlane->m_Normal.x + g_ViewParams.m_ViewPoints[2].y * pPlane->m_Normal.y + g_ViewParams.m_ViewPoints[2].z * pPlane->m_Normal.z - pPlane->m_Distance >= 0.0f) goto drawSide1;
            if (g_ViewParams.m_ViewPoints[3].x * pPlane->m_Normal.x + g_ViewParams.m_ViewPoints[3].y * pPlane->m_Normal.y + g_ViewParams.m_ViewPoints[3].z * pPlane->m_Normal.z - pPlane->m_Distance >= 0.0f) goto drawSide1;
            if (g_ViewParams.m_ViewPoints[4].x * pPlane->m_Normal.x + g_ViewParams.m_ViewPoints[4].y * pPlane->m_Normal.y + g_ViewParams.m_ViewPoints[4].z * pPlane->m_Normal.z - pPlane->m_Distance < 0.0f) goto skipSide1;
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
    float distance = g_ViewParams.m_Pos.x * pPlane->m_Normal.x + g_ViewParams.m_Pos.y * pPlane->m_Normal.y + g_ViewParams.m_Pos.z * pPlane->m_Normal.z - pPlane->m_Distance;
    if (distance > 0.001f)
    {
        {
            Plane *pSidePlane = pNode->m_pPlane;
            if (g_ViewParams.m_ViewPoints[0].x * pSidePlane->m_Normal.x + g_ViewParams.m_ViewPoints[0].y * pSidePlane->m_Normal.y + g_ViewParams.m_ViewPoints[0].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance >= 0.0f) goto drawPositiveRight;
            if (g_ViewParams.m_ViewPoints[1].x * pSidePlane->m_Normal.x + g_ViewParams.m_ViewPoints[1].y * pSidePlane->m_Normal.y + g_ViewParams.m_ViewPoints[1].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance >= 0.0f) goto drawPositiveRight;
            if (g_ViewParams.m_ViewPoints[2].x * pSidePlane->m_Normal.x + g_ViewParams.m_ViewPoints[2].y * pSidePlane->m_Normal.y + g_ViewParams.m_ViewPoints[2].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance >= 0.0f) goto drawPositiveRight;
            if (g_ViewParams.m_ViewPoints[3].x * pSidePlane->m_Normal.x + g_ViewParams.m_ViewPoints[3].y * pSidePlane->m_Normal.y + g_ViewParams.m_ViewPoints[3].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance >= 0.0f) goto drawPositiveRight;
            if (g_ViewParams.m_ViewPoints[4].x * pSidePlane->m_Normal.x + g_ViewParams.m_ViewPoints[4].y * pSidePlane->m_Normal.y + g_ViewParams.m_ViewPoints[4].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance < 0.0f) goto skipPositiveRight;
        drawPositiveRight:
            r_DrawWorldRoot(pNode->m_Sides[1]);
        skipPositiveRight:;
        }
        WorldPoly *pPoly = pNode->m_pPoly;
        if (pPoly && pPoly->m_FrameCode == g_CurFrameCode && !(pPoly->m_pSurface->m_Flags & 0x14))
        {
            if (pPoly->m_pSurface->m_pTexture)
                r_DrawTexturedGouraudWorldPoly(pPoly);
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
            if (g_ViewParams.m_ViewPoints[0].x * pSidePlane->m_Normal.x + g_ViewParams.m_ViewPoints[0].y * pSidePlane->m_Normal.y + g_ViewParams.m_ViewPoints[0].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance <= 0.0f) goto drawPositiveLeft;
            if (g_ViewParams.m_ViewPoints[1].x * pSidePlane->m_Normal.x + g_ViewParams.m_ViewPoints[1].y * pSidePlane->m_Normal.y + g_ViewParams.m_ViewPoints[1].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance <= 0.0f) goto drawPositiveLeft;
            if (g_ViewParams.m_ViewPoints[2].x * pSidePlane->m_Normal.x + g_ViewParams.m_ViewPoints[2].y * pSidePlane->m_Normal.y + g_ViewParams.m_ViewPoints[2].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance <= 0.0f) goto drawPositiveLeft;
            if (g_ViewParams.m_ViewPoints[3].x * pSidePlane->m_Normal.x + g_ViewParams.m_ViewPoints[3].y * pSidePlane->m_Normal.y + g_ViewParams.m_ViewPoints[3].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance <= 0.0f) goto drawPositiveLeft;
            if (g_ViewParams.m_ViewPoints[4].x * pSidePlane->m_Normal.x + g_ViewParams.m_ViewPoints[4].y * pSidePlane->m_Normal.y + g_ViewParams.m_ViewPoints[4].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance > 0.0f) goto skipPositiveLeft;
        drawPositiveLeft:
            r_DrawWorldRoot(pNode->m_Sides[0]);
        skipPositiveLeft:;
        }
    }
    else
    {
        {
            Plane *pSidePlane = pNode->m_pPlane;
            if (g_ViewParams.m_ViewPoints[0].x * pSidePlane->m_Normal.x + g_ViewParams.m_ViewPoints[0].y * pSidePlane->m_Normal.y + g_ViewParams.m_ViewPoints[0].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance <= 0.0f) goto drawNegativeLeft;
            if (g_ViewParams.m_ViewPoints[1].x * pSidePlane->m_Normal.x + g_ViewParams.m_ViewPoints[1].y * pSidePlane->m_Normal.y + g_ViewParams.m_ViewPoints[1].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance <= 0.0f) goto drawNegativeLeft;
            if (g_ViewParams.m_ViewPoints[2].x * pSidePlane->m_Normal.x + g_ViewParams.m_ViewPoints[2].y * pSidePlane->m_Normal.y + g_ViewParams.m_ViewPoints[2].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance <= 0.0f) goto drawNegativeLeft;
            if (g_ViewParams.m_ViewPoints[3].x * pSidePlane->m_Normal.x + g_ViewParams.m_ViewPoints[3].y * pSidePlane->m_Normal.y + g_ViewParams.m_ViewPoints[3].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance <= 0.0f) goto drawNegativeLeft;
            if (g_ViewParams.m_ViewPoints[4].x * pSidePlane->m_Normal.x + g_ViewParams.m_ViewPoints[4].y * pSidePlane->m_Normal.y + g_ViewParams.m_ViewPoints[4].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance > 0.0f) goto skipNegativeLeft;
        drawNegativeLeft:
            r_DrawWorldRoot(pNode->m_Sides[0]);
        skipNegativeLeft:;
        }
        {
            Plane *pSidePlane = pNode->m_pPlane;
            if (g_ViewParams.m_ViewPoints[0].x * pSidePlane->m_Normal.x + g_ViewParams.m_ViewPoints[0].y * pSidePlane->m_Normal.y + g_ViewParams.m_ViewPoints[0].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance >= 0.0f) goto drawNegativeRight;
            if (g_ViewParams.m_ViewPoints[1].x * pSidePlane->m_Normal.x + g_ViewParams.m_ViewPoints[1].y * pSidePlane->m_Normal.y + g_ViewParams.m_ViewPoints[1].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance >= 0.0f) goto drawNegativeRight;
            if (g_ViewParams.m_ViewPoints[2].x * pSidePlane->m_Normal.x + g_ViewParams.m_ViewPoints[2].y * pSidePlane->m_Normal.y + g_ViewParams.m_ViewPoints[2].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance >= 0.0f) goto drawNegativeRight;
            if (g_ViewParams.m_ViewPoints[3].x * pSidePlane->m_Normal.x + g_ViewParams.m_ViewPoints[3].y * pSidePlane->m_Normal.y + g_ViewParams.m_ViewPoints[3].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance >= 0.0f) goto drawNegativeRight;
            if (g_ViewParams.m_ViewPoints[4].x * pSidePlane->m_Normal.x + g_ViewParams.m_ViewPoints[4].y * pSidePlane->m_Normal.y + g_ViewParams.m_ViewPoints[4].z * pSidePlane->m_Normal.z - pSidePlane->m_Distance < 0.0f) goto skipNegativeRight;
        drawNegativeRight:
            r_DrawWorldRoot(pNode->m_Sides[1]);
        skipNegativeRight:;
        }

    }
}



#endif

extern void DummyIterateObject(LTObject *, uint32);
extern void DummyIterateLeaf(Leaf *, uint32);

inline TagDrawContext::TagDrawContext()
{
    m_pWorldBounds = 0;
    m_pWorldData = 0;
    m_ObjectCallback = DummyIterateObject;
    m_LeafCallback = DummyIterateLeaf;
    m_AddObjects = r_CollectVisibleObjects;
    m_PortalTest = (int (*)(UserPortal_t *))r_AlwaysTrue;
    m_UserData = 0;
}

#ifdef RENDERER_SOFT
// BINARY_DECOMPILED, software only. RenderDLLSetup assigns this slot (+0x68)
// to the same return-1 body as the default portal callback (retail 0x27c10,
// SDK 0x21f80). Its signature follows r_slots.h. OURS: grouping the two
// folded functions here, original source owner unknown.
int d3d_SetMasterPalette(SharedTexture *)
{
    return 1;
}

static void r_VLTagPolies(int drawWorld)
{
    TagDrawContext context;
    g_nVisibleLeaves = 0;
    memcpy(s_SoftClipPlanes, g_SkyClipPlanes, sizeof(s_SoftClipPlanes));
    if (g_pWorldBounds && !drawWorld)
    {
        Leaf *pBounds = (Leaf *)g_pWorldBounds;
        // Native viewer-leaf distance is replaced by 65000.0f when zero; literal directly measured.
        float distance = 65000.0f;
        // OURS: stage the leaf value after the fallback so both are live at the test.
        float leafDistance = pBounds->m_MaxVisDist;
        if (leafDistance)
            distance = leafDistance;
        DVector point;
        VEC_MULSCALAR(point, g_ViewParams.m_Forward, distance);
        VEC_ADD(point, point, g_ViewParams.m_Pos);
        s_SoftClipPlanes[1].m_Distance = VEC_DOT(point, s_SoftClipPlanes[1].m_Normal);
        context.m_pWorldBounds = g_pWorldBounds;
    }
    else
        context.m_pWorldBounds = 0;
    context.m_pWorldData = g_pMainWorld->m_pWorldBsp;
    context.m_FrameCode = g_TagObjectFrameCode;
    context.m_ObjectCallback = r_ProcessObjectAttachments;
    context.m_LeafCallback = r_TagLeafObjects;
    context.m_AddObjects = r_CollectLeafObjects;
    context.m_PortalTest = r_IsPortalVisible;
    r_RenderWorldBlocks(&context);
}

// BINARY_DECOMPILED: software BSP sphere clipping and ordered traversal.
// r_DrawBSP(Node*,unsigned long) is supported by the Shogo software symbol/call graph.
// Private names are OURS; globals are observed retail0x5c630/+4 / SDK0x58620/+4.
static int s_SoftClipPlaneIndex;
static float s_SoftClipDistance;
extern void r_SoftDrawWorldPoly(WorldPoly *); // OURS label: retail0x15a80 / SDK0x15fc0; Shogo r_RouteWorldPoly family.
static inline int r_SoftClipNode(Node *pNode, uint32 *pMask)
{
    for (s_SoftClipPlaneIndex = 0; s_SoftClipPlaneIndex < 6; ++s_SoftClipPlaneIndex)
    {
        uint32 bit = 1 << s_SoftClipPlaneIndex;
        if (*pMask & bit)
        {
            Plane *pPlane = &s_SoftClipPlanes[s_SoftClipPlaneIndex];
            s_SoftClipDistance = VEC_DOT(pNode->m_Center, pPlane->m_Normal) - pPlane->m_Distance;
            if (s_SoftClipDistance > pNode->m_Radius)
                *pMask &= ~bit;
            else if (s_SoftClipDistance < -pNode->m_Radius)
                return 0;
        }
    }
    return 1;
}
// OURS source form of the native scalar first-node expansion observed in r_TagVisibleLeaves.
// This path keeps clipping state in scalar values. Recursive children use the supported global
// r_DrawBSP interface below, whose inherited formal stays read-only and whose mutable local
// is passed to the clip helper. Original Windows helper names/source spelling remain unknown.
void r_DrawBSP(Node *pNode, uint32 inheritedMask);
static inline void r_ExpandSoftDrawBSP(Node *pNode, uint32 inheritedMask)
{
    uint32 clipMask = inheritedMask;
    for (s_SoftClipPlaneIndex = 0; s_SoftClipPlaneIndex < 6; ++s_SoftClipPlaneIndex)
    {
        uint32 bit = 1 << s_SoftClipPlaneIndex;
        if (clipMask & bit)
        {
            Plane *pPlane = &s_SoftClipPlanes[s_SoftClipPlaneIndex];
            s_SoftClipDistance = VEC_DOT(pNode->m_Center, pPlane->m_Normal) - pPlane->m_Distance;
            if (s_SoftClipDistance > pNode->m_Radius)
                clipMask &= ~bit;
            else if (s_SoftClipDistance < -pNode->m_Radius)
                return;
        }
    }
    Plane *pPlane = pNode->m_pPlane;
    float distance = VEC_DOT(g_ViewParams.m_Pos, pPlane->m_Normal) - pPlane->m_Distance;
    int side = distance > 0.001f;
    if (pNode->m_Sides[side]->m_Flags & 8)
        r_DrawBSP(pNode->m_Sides[side], clipMask);
    if (side == 1 && pNode->m_pPoly && pNode->m_pPoly->m_FrameCode == g_CurFrameCode)
        r_SoftDrawWorldPoly(pNode->m_pPoly);
    if (pNode->m_Sides[!side]->m_Flags & 8)
        r_DrawBSP(pNode->m_Sides[!side], clipMask);
}
void r_DrawBSP(Node *pNode, uint32 inheritedMask)
{
    uint32 clipMask = inheritedMask;
    if (!r_SoftClipNode(pNode, &clipMask))
        return;
    Plane *pPlane = pNode->m_pPlane;
    float distance = VEC_DOT(g_ViewParams.m_Pos, pPlane->m_Normal) - pPlane->m_Distance;
    int side = distance > 0.001f;
    if (pNode->m_Sides[side]->m_Flags & 8)
        r_DrawBSP(pNode->m_Sides[side], clipMask);
    if (side == 1 && pNode->m_pPoly && pNode->m_pPoly->m_FrameCode == g_CurFrameCode)
        r_SoftDrawWorldPoly(pNode->m_pPoly);
    if (pNode->m_Sides[!side]->m_Flags & 8)
        r_DrawBSP(pNode->m_Sides[!side], clipMask);
}

#else
static void r_VLTagPolies(int drawWorld)
{
    TagDrawContext context;
    g_nVisibleLeaves = 0;
    g_nSkyClipperPolies = 0;

    if (drawWorld)
    {
        r_DrawBspPrepass(g_pWorldBsp->m_pDrawRoot);
        for (uint32 leafIndex = 0; leafIndex < g_pWorldBsp->m_nLeaves; ++leafIndex)
        {
            Leaf *pLeaf = (Leaf *)((char *)g_pWorldBsp->m_pLeaves + leafIndex * 0x30);
            for (TagDLink *pLink = pLeaf->m_ObjectList.m_pNext;
                 pLink != &pLeaf->m_ObjectList; pLink = pLink->m_pNext)
            {
                LTObject *pObject = *(LTObject **)((char *)pLink->m_pData + 0x18);
                if (pObject->m_Type == 7 && (pObject->m_Flags & 1) &&
                    pObject->m_FrameCode != g_TagObjectFrameCode)
                {
                    pObject->m_FrameCode = g_TagObjectFrameCode;
                    r_ProcessObjectAttachments(pObject, g_TagObjectFrameCode);
                }
            }
        }

    }
    else
    {
        context.m_pWorldBounds = g_pWorldBounds;
        context.m_pWorldData = g_pMainWorld->m_pWorldBsp;
        context.m_FrameCode = g_TagObjectFrameCode;
        context.m_ObjectCallback = (void (*)(LTObject *, uint32))r_ProcessObjectAttachments;
        context.m_LeafCallback = (void (*)(Leaf *, uint32))r_TagLeafObjects;
        context.m_AddObjects = (void (*)(TagDLink *, LTObject ***, uint32 *))r_CollectLeafObjects;
        context.m_PortalTest = r_IsPortalVisible;
        r_RenderWorldBlocks(&context);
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
        WorldPoly *pPoly = *ppPoly;
        {
            Plane *pViewPlane = pPoly->m_pSurface->m_pPlane;
            float distance = g_ViewParams.m_Pos.x * pViewPlane->m_Normal.x;
            distance += g_ViewParams.m_Pos.y * pViewPlane->m_Normal.y;
            distance += g_ViewParams.m_Pos.z * pViewPlane->m_Normal.z;
            distance -= pViewPlane->m_Distance;
            if (distance <= 0.01f)
                goto nextQueuedPoly;
        }
        g_ClipMask = pPoly->m_SkyClipMask;
        if (g_ClipMask)
        {
            float *pPlane = (float *)&g_ViewParams.m_ClipPlanes[0];
            for (uint32 plane = 0; plane < 6; pPlane += 4, ++plane)
            {
                if (g_ClipMask & (1 << plane))
                {
                    float dot = pPlane[0] * pPoly->m_Center.x;
                    dot += pPlane[1] * pPoly->m_Center.y;
                    dot += pPlane[2] * pPoly->m_Center.z;
                    dot -= pPlane[3];
                    if (dot < 0.0f - pPoly->m_Radius)
                        goto nextQueuedPoly;
                    if (dot > pPoly->m_Radius)
                        g_ClipMask &= ~(1 << plane);
                }
            }
        }
        ++g_nWorldPoliesProcessed;
        {
            uint32 flags = pPoly->m_pSurface->m_Flags;
            if (!(flags & 4))
            {
                if (pPoly->m_pSurface->m_pTexture)
                {
                    if (flags & 0x80)
                        g_LightmapFn(pPoly);
                    else if (flags & 0x8000)
                        g_PanningSkyFn(pPoly);
                    else
                        g_GouraudFn(pPoly);
                }
                else
                    g_FlatFn(pPoly);
            }
        }
    nextQueuedPoly:
        ++ppPoly;
    }
}
#endif

#ifdef RENDERER_SOFT
// BINARY_DECOMPILED: complete software visibility/tag/draw caller.
void r_TagVisibleLeaves()
{
    if (g_pWorldBounds && g_pWorldBsp->m_nLeafListData > 0 && !g_CV_DrawWorld)
        r_VLTagPolies(0);
    else
    {
        r_VLTagPolies(1);
        for (uint32 leafIndex = 0; leafIndex < g_pWorldBsp->m_nLeaves; ++leafIndex)
        {
            Leaf *pLeaf = &g_pWorldBsp->m_pLeaves[leafIndex];
            r_TagLeafObjects(pLeaf, 0);
        }
    }
    r_ExpandSoftDrawBSP(g_pWorldBsp->m_pDrawRoot, 0x3f);
    r_DrawSky();
}

#else
void r_TagVisibleLeaves()
{
    if (g_pWorldBounds && g_pWorldBsp->m_nLeafListData > 0 && !g_CV_DrawWorld)
    {
        r_VLTagPolies(0);
        return;
    }
    r_VLTagPolies(1);
}
#endif
