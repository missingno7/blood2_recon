// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original files in Shogo Mac: tagnodes.cpp and soft_tagnodes.cpp.
// r_ProcessLeaf, r_VLTagPolies and r_TagVisibleLeaves identify both versions.
// Algorithm seed: none. Traversal and visibility bodies are binary-guided own reconstruction.
// The queue Insert specialization adapts released StdLith source; ancestry is recorded at its definition.
// Names: r_TagVisibleLeaves is supported by the Shogo GLX symbol/call graph; r_VLTagPolies is
// supported by GLX r_TagVisibleLeaves -> r_VLTagPolies(int). The other function, type and global names also come from Shogo's
// renderers (call graph, sizes and users agree) unless marked OURS; member names follow the engine sources.
// r_TagVisibleLeaves, d3d.ren 2.1 0x40720
#include "visit_pvs.h"
#include "r_object_types.h"
#include "r_world_geometry.h"
#define ASSERT(exp) // Original release assertions are absent.
#include "libraries/stdlith/renderer/Dynarray.h" // Renderer CMoArray: measured queue layout +0/+4/+8/+10.

extern Leaf_t *g_pViewerLeaf; // global at d3d.ren RVA 0x52928.
extern WorldBsp_t *g_pWorldBsp;
extern MainWorld *g_pMainWorld; // global pointer at RVA 0x52a60.
extern int g_CV_DrawAll; // console variable at d3d.ren RVA 0x52b90.
extern WORD g_CurFrameCode;
extern WORD g_CurObjectFrameCode; // Distinct object frame counter, D3D 0x52a58.

// Renderer view of the attachment record in servermgr_lt1.h.
struct Attachment_t
{
    DVector m_OffsetPos;
    DRotation m_OffsetRot;
    WORD m_nParentID, m_nChildID;
    uint32 m_iSocket;
    Attachment_t *m_pNext;
};

// UserPortal_t pointer type follows original Shogo Linux/Mac renderer symbols.
// The callback names are those Shogo's r_VLTagPolies passes; each address is binary-observed.
// Unit-local helpers are static: native 0x3f370 (attachments callback) starts with the -Qip stack-to-register entry
// and is never called directly (its callers inline it), the static-function convention of this compiler.
extern void VisitPVS(VisitPVSRequest *pContext); // common/visit_pvs.cpp, 0x40860.
static void r_ProcessObject(DObject *pObject, void *pUser); // callback target 0x3f370.
static void r_ProcessLeaf(Leaf_t *pLeaf, void *pUser); // callback target 0x3f490.
extern void r_AddRenderObjects(FastNode_t *pNode, DObject **&ppObjects, int &nObjects); // callback target 0x3f3f0.
extern int r_IsPortalVisible(UserPortal_t *pPortal); // 0x13310; manifest-bound common_draw function.
void r_DrawBSP(Node_t *pRoot); // target 0x3f824.
void ShowPVS(Node_t *pRoot); // alternate target 0x3fdd4.
extern void r_DrawSky(); // target 0x2e280; name mapping provisional.

extern CMoArray<WorldPoly_t *> g_VisiblePolies; // pointer table at RVA 0x54fd4.
extern uint32 g_nVisiblePolies; // count at RVA 0x54fd0.
extern uint32 g_ClipMask; // Existing draw global at RVA 0x52554.
extern int g_nWorldPoliesProcessed;
extern int g_nVisibleLeaves; // Existing renderer statistic; Shogo g_nVisibleLeaves and D3D print callback.
// Binary float pool constants: 0x593fc = 0.01f; 0x593f8 = 0.0f.
#ifdef RENDERER_SOFT
#endif
extern LPDIRECT3DDEVICE3 g_pD3DDevice;
extern int g_CV_DrawWorld; // global at RVA 0x4e104.
extern int g_CV_ShowPVS; // global at RVA 0x52c40.
typedef void (*PolyFn)(WorldPoly_t *);
extern PolyFn g_FlatFn;
extern PolyFn g_GouraudFn;
extern PolyFn g_LightmapFn;
extern PolyFn g_PanningSkyFn;

// OURS: TU-local specialization records the binary-observed renderer Insert revision.
// Ancestry: released StdLith CMoArray. The oracle omits the index early-out and
// stores the inserted element in a shared tail after increasing the count.
// This leaves the shared header's other instantiations and layout intact.
template <>
inline BOOL CMoArray<WorldPoly_t *, DefaultCache>::Insert(DWORD index, WorldPoly_t *const &toInsert)
{
    WorldPoly_t **pNewArray;
    DWORD   newSize, i;

    // StdLith: ASSERT( index <= m_nElements ); (empty in this build)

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

extern VisitPVSRequest *g_pVisitPVSRequest; // Shared VisitPVS context; software collector uses its frame code.
// OURS: distinct object frame counter; not the world/leaf counter.
extern WORD g_CurObjectFrameCode;
// The fast tree also contains server objects. Stop at the first one in this link order.
void r_AddRenderObjects(FastNode_t *pNode, DObject **&ppObjects, int &nObjects)
{
    DLink *pLink;
    DObject *pObject;
    for(pLink=pNode->m_Objects.m_pPrev; pLink!=&pNode->m_Objects; pLink=pLink->m_pPrev)
    {
        pObject=(DObject *)pLink->m_pData;
        if(pObject->sd) return;
        if((pObject->m_Flags & FLAG_VISIBLE) &&
#ifdef RENDERER_SOFT
           !(pObject->m_Flags & FLAG_HARDWAREONLY) &&
           pObject->m_WTFrameCode != g_pVisitPVSRequest->m_FrameCode &&
#else
           pObject->m_WTFrameCode != g_CurObjectFrameCode &&
#endif
           g_ObjectHandlers[pObject->m_ObjectType].m_ProcessObjectFn &&
#ifndef RENDERER_SOFT
           pObject->m_ObjectType != OT_POLYGRID &&
#endif
           !(pObject->m_Flags & FLAG_SKYOBJECT))
        {
            ppObjects[nObjects++] = pObject;
        }
    }
}

extern DObject **g_pMaxStackPos; // at B2 D3D +0x54fe0.
// g_pVisitPVSRequest is declared above the software-aware leaf collector.
void AddClientObjects(FastNode_t *pNode, DObject **&ppObjects, int &nObjects)
{
    DLink *pLink;
    DObject *pObject;
    for(pLink=pNode->m_Objects.m_pPrev; pLink!=&pNode->m_Objects; pLink=pLink->m_pPrev)
    {
        pObject=(DObject *)pLink->m_pData;
        if(pObject->sd) return;
        if(
#ifndef D3D_SDK242
           ppObjects < g_pMaxStackPos &&
#endif
           pObject->m_WTFrameCode != g_pVisitPVSRequest->m_FrameCode)
        {
            ppObjects[nObjects++] = pObject;
        }
    }
}

// g_CurFrameCode is the existing world/leaf counter at D3D 0x52a5c.
extern int g_CV_DrawFlat; // Existing CVar provider: DrawFlat at D3D0x52b60 bypasses sky diversion.
extern void r_QueueSkyClipperPoly(WorldPoly_t *pPoly); // D3D 0x2cd60.
extern int g_NormalTextureStage; // Existing d3d_texture.cpp declaration.
struct RTexture_t;
extern RTexture_t *g_CurTex[2]; // Existing d3d_texture.cpp declaration.
extern void r_ReallyDrawFlatPoly(WorldPoly_t *pPoly); // Existing d3d_draw.cpp target: D3D 0x17dc0.
extern void r_ReallyDrawGouraudPoly(WorldPoly_t *pPoly); // D3D 0x22ae0.

static void r_ProcessObject(DObject *pObject, void *pUser)
{
    // The opaque second callback argument is passed by the visibility walker, but not read here.
#ifdef RENDERER_SOFT
    if (!(pObject->m_Flags & FLAG_VISIBLE) || (pObject->m_Flags & FLAG_HARDWAREONLY) ||
        !g_ObjectHandlers[pObject->m_ObjectType].m_ProcessObjectFn)
        return;
#endif
    g_ObjectHandlers[pObject->m_ObjectType].m_ProcessObjectFn(pObject);
    for (Attachment_t *pAttachment = pObject->m_Attachments;
         pAttachment; pAttachment = pAttachment->m_pNext)
    {
        DObject *pAttached = (DObject *)g_pStruct->GetAttachmentObject(pObject, pAttachment);
        if (pAttached && (pAttached->m_Flags & FLAG_VISIBLE) && pAttached->m_WTFrameCode != g_CurObjectFrameCode)
        {
            g_ObjectHandlers[pAttached->m_ObjectType].m_ProcessObjectFn(pAttached);
            pAttached->m_WTFrameCode = g_CurObjectFrameCode;
        }
    }
}

// Frustum normals face inward: retain intersecting planes, reject only an outside sphere.
// Use the world-space plane block rather than the sky-tagging plane block.
// BINARY_DECOMPILED: shared sphere-clip source form, with the plane-array argument
// supported by r_GetSphereClipMask in the reconstructed setupmodel/particle units.
// VEC_DOT is released AppHeaders source.
static inline int r_GetSphereClipMask(DVector *pPos, float radius, DPlane *pPlanes, uint32 *pFlags)
{
    int i;
    float dot;
    DPlane *pPlane;
    *pFlags = 0x3f;
    pPlane = pPlanes;
    for(i=0; i < 6; i++)
    {
        dot = VEC_DOT(pPlane->m_Normal, *pPos) - pPlane->m_Dist;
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
static void r_ProcessLeaf(Leaf_t *pLeaf, void *pUser)
{
    pLeaf->m_FrameCode = g_CurFrameCode;
    uint32 clipMask;
    if (!r_GetSphereClipMask(&pLeaf->m_Center, pLeaf->m_Radius, g_ViewParams.m_ReallyCloseClipPlanes, &clipMask))
        return;
    ++g_nVisibleLeaves;
    WorldPoly_t **ppPoly = pLeaf->m_Polies;
    WORD nPolies = pLeaf->m_nPolies;
    while (nPolies--)
    {
        WorldPoly_t *pPoly = *ppPoly;
        if (pPoly->m_FrameCode == g_CurFrameCode)
            pPoly->m_SkyClipMask |= clipMask;
        else
        {
            if ((pPoly->m_pSurface->m_Flags & SURF_SKY) && !g_CV_DrawFlat)
                r_QueueSkyClipperPoly(pPoly);
            pPoly->m_FrameCode = g_CurFrameCode;
            pPoly->m_SkyClipMask = clipMask;
        }
        ++ppPoly;
    }
}
#else
// Shogo's glx.ren calls r_AddLeafPolyGrids(Leaf_t *) here.
// The attachment callback's second argument is not read by its strict body.
static inline void r_AddLeafPolyGrids(Leaf_t *pLeaf)
{
    DLink *pHead = &pLeaf->m_LeafLinks;
    for (DLink *pLink = pHead->m_pNext; pLink != pHead; pLink = pLink->m_pNext)
    {
        DObject *pObject = ((LeafLink *)pLink->m_pData)->m_pObject;
        if (pObject->m_ObjectType == OT_POLYGRID && (pObject->m_Flags & FLAG_VISIBLE) &&
            pObject->m_WTFrameCode != g_CurObjectFrameCode)
        {
            pObject->m_WTFrameCode = g_CurObjectFrameCode;
            r_ProcessObject(pObject, 0);
        }
    }
}

static void r_ProcessLeaf(Leaf_t *pLeaf, void *pUser)
{
    pLeaf->m_FrameCode = g_CurFrameCode;
    uint32 clipMask;
    if (!r_GetSphereClipMask(&pLeaf->m_Center, pLeaf->m_Radius, g_ViewParams.m_ReallyCloseClipPlanes, &clipMask))
        return;
    ++g_nVisibleLeaves;

    r_AddLeafPolyGrids(pLeaf);
    WorldPoly_t **ppPoly = pLeaf->m_Polies;
    WORD nPolies = pLeaf->m_nPolies;
    while (nPolies--)
    {
        WorldPoly_t *pPoly = *ppPoly;
        if (pPoly->m_FrameCode == g_CurFrameCode)
            pPoly->m_SkyClipMask |= clipMask;
        else
        {
            if ((pPoly->m_pSurface->m_Flags & SURF_SKY) && !g_CV_DrawFlat)
                r_QueueSkyClipperPoly(pPoly);
            else
            {
                if (g_nVisiblePolies >= g_VisiblePolies.GetSize())
                    g_VisiblePolies.Append(pPoly);
                else
                    g_VisiblePolies[g_nVisiblePolies] = pPoly;
                ++g_nVisiblePolies;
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
static DPlane g_BSPClipPlanes[6]; // renderer working copy at retail0x5c5d0 / SDK0x585c0.


#endif

#ifndef RENDERER_SOFT
// Shogo glx.ren calls these three helpers from r_DrawBSP and ShowPVS.
static inline void r_CheckAndProcessObject(DObject *pObject)
{
    if ((pObject->m_Flags & FLAG_VISIBLE) &&
        pObject->m_WTFrameCode != g_CurObjectFrameCode &&
        g_ObjectHandlers[pObject->m_ObjectType].m_ProcessObjectFn &&
        pObject->m_ObjectType != OT_POLYGRID && !(pObject->m_Flags & FLAG_SKYOBJECT))
    {
        pObject->m_WTFrameCode = g_CurObjectFrameCode;
        r_ProcessObject(pObject, 0);
    }
}

// Nonzero when no view corner is behind the plane.
static inline int r_RejectBackside(DPlane *pPlane)
{
    if (VEC_DOT(g_ViewParams.m_ViewPoints[0], pPlane->m_Normal) - pPlane->m_Dist <= 0.0f) return 0;
    if (VEC_DOT(g_ViewParams.m_ViewPoints[1], pPlane->m_Normal) - pPlane->m_Dist <= 0.0f) return 0;
    if (VEC_DOT(g_ViewParams.m_ViewPoints[2], pPlane->m_Normal) - pPlane->m_Dist <= 0.0f) return 0;
    if (VEC_DOT(g_ViewParams.m_ViewPoints[3], pPlane->m_Normal) - pPlane->m_Dist <= 0.0f) return 0;
    if (VEC_DOT(g_ViewParams.m_ViewPoints[4], pPlane->m_Normal) - pPlane->m_Dist <= 0.0f) return 0;
    return 1;
}

// Nonzero when no view corner is in front of the plane.
static inline int r_RejectFrontside(DPlane *pPlane)
{
    if (VEC_DOT(g_ViewParams.m_ViewPoints[0], pPlane->m_Normal) - pPlane->m_Dist >= 0.0f) return 0;
    if (VEC_DOT(g_ViewParams.m_ViewPoints[1], pPlane->m_Normal) - pPlane->m_Dist >= 0.0f) return 0;
    if (VEC_DOT(g_ViewParams.m_ViewPoints[2], pPlane->m_Normal) - pPlane->m_Dist >= 0.0f) return 0;
    if (VEC_DOT(g_ViewParams.m_ViewPoints[3], pPlane->m_Normal) - pPlane->m_Dist >= 0.0f) return 0;
    if (VEC_DOT(g_ViewParams.m_ViewPoints[4], pPlane->m_Normal) - pPlane->m_Dist >= 0.0f) return 0;
    return 1;
}

// The four static locals (D3D 0x54fc0..0x54fcc) are named in Shogo's glx.ren.
void r_DrawBSP(Node_t *pNode)
{
    static DLink *pListHead, *pCur;
    static DObject *pObject;
    static WorldPoly_t *pPoly;

    if (pNode->m_pFastNode)
    {
        pListHead = &pNode->m_pFastNode->m_Objects;
        for (pCur = pListHead->m_pPrev;
             pCur != pListHead;
             pCur = pCur->m_pPrev)
        {
            pObject = (DObject *)pCur->m_pData;
            if (pObject->sd)
                break;
            r_CheckAndProcessObject(pObject);
        }
    }
    if ((pNode->m_Sides[0]->m_Flags & NF_SPLITS) && !r_RejectBackside(pNode->m_pPlane))
        r_DrawBSP(pNode->m_Sides[0]);
    if (VEC_DOT(g_ViewParams.m_Pos, pNode->m_pPlane->m_Normal) - pNode->m_pPlane->m_Dist > 0.001f && pNode->m_pPoly)
    {
        pPoly = pNode->m_pPoly;
        if (r_GetSphereClipMask(&pPoly->m_Center, pPoly->m_Radius, g_ViewParams.m_ReallyCloseClipPlanes, &pPoly->m_SkyClipMask))
        {
            pPoly->m_FrameCode = g_CurFrameCode;
            if ((pPoly->m_pSurface->m_Flags & SURF_SKY) && !g_CV_DrawFlat)
                r_QueueSkyClipperPoly(pPoly);
            else
            {
                if (g_nVisiblePolies >= g_VisiblePolies.GetSize())
                    g_VisiblePolies.Append(pPoly);
                else
                    g_VisiblePolies[g_nVisiblePolies] = pPoly;
                ++g_nVisiblePolies;
            }
        }
    }
    if ((pNode->m_Sides[1]->m_Flags & NF_SPLITS) && !r_RejectFrontside(pNode->m_pPlane))
        r_DrawBSP(pNode->m_Sides[1]);
}

// OURS: ordered world traversal follows the same independent early side branches.
void ShowPVS(Node_t *pNode)
{
    if (pNode->m_Flags & (NF_IN | NF_OUT))
        return;
    DPlane *pPlane = pNode->m_pPlane;
    float distance = VEC_DOT(g_ViewParams.m_Pos, pPlane->m_Normal) - pPlane->m_Dist;
    if (distance > 0.001f)
    {
        if (!r_RejectFrontside(pNode->m_pPlane))
            ShowPVS(pNode->m_Sides[1]);
        WorldPoly_t *pPoly = pNode->m_pPoly;
        if (pPoly && pPoly->m_FrameCode == g_CurFrameCode && !(pPoly->m_pSurface->m_Flags & (SURF_SKY | SURF_INVISIBLE)))
        {
            if (pPoly->m_pSurface->m_pTexture)
                r_ReallyDrawGouraudPoly(pPoly);
            else
            {
                if (g_CurTex[g_NormalTextureStage])
                {
                    // Binary-observed: test selected stage, but clear device stage 0.
                    g_pD3DDevice->SetTexture(0, 0);
                    g_CurTex[g_NormalTextureStage] = 0;
                }
                r_ReallyDrawFlatPoly(pPoly);
            }
        }
        if (!r_RejectBackside(pNode->m_pPlane))
            ShowPVS(pNode->m_Sides[0]);
    }
    else
    {
        if (!r_RejectBackside(pNode->m_pPlane))
            ShowPVS(pNode->m_Sides[0]);
        if (!r_RejectFrontside(pNode->m_pPlane))
            ShowPVS(pNode->m_Sides[1]);

    }
}



#endif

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
    VisitPVSRequest context;
    g_nVisibleLeaves = 0;
    memcpy(g_BSPClipPlanes, g_ViewParams.m_ClipPlanes, sizeof(g_BSPClipPlanes));
    if (g_pViewerLeaf && !drawWorld)
    {
        // Native viewer-leaf distance is replaced by 65000.0f when zero; literal directly measured.
        float distance = 65000.0f;
        // OURS: stage the leaf value after the fallback so both are live at the test.
        float leafDistance = g_pViewerLeaf->m_MaxVisDist;
        if (leafDistance)
            distance = leafDistance;
        DVector point;
        VEC_MULSCALAR(point, g_ViewParams.m_Forward, distance);
        VEC_ADD(point, point, g_ViewParams.m_Pos);
        g_BSPClipPlanes[1].m_Dist = VEC_DOT(point, g_BSPClipPlanes[1].m_Normal);
        context.m_pViewLeaf = g_pViewerLeaf;
    }
    else
        context.m_pViewLeaf = 0;
    context.m_pWorldBsp = g_pMainWorld->m_pWorldBsp;
    context.m_FrameCode = g_CurObjectFrameCode;
    context.m_ObjectCB = r_ProcessObject;
    context.m_LeafCB = r_ProcessLeaf;
    context.m_AddObjects = r_AddRenderObjects;
    context.m_PortalTest = r_IsPortalVisible;
    VisitPVS(&context);
}

// BINARY_DECOMPILED: software BSP sphere clipping and ordered traversal.
// r_DrawBSP(Node_t*,unsigned long) is supported by the Shogo software symbol/call graph.
// Private helper names are OURS. Shogo names the two statics i and dot, inside r_DrawBSP; retail 0x5c630/+4, SDK 0x58620/+4.
static int s_SoftClipPlaneIndex;
static float s_SoftClipDistance;
extern void r_RouteWorldPoly(WorldPoly_t *); // retail0x15a80 / SDK0x15fc0; Shogo r_RouteWorldPoly family.
static inline int r_SoftClipNode(Node_t *pNode, uint32 *pMask)
{
    for (s_SoftClipPlaneIndex = 0; s_SoftClipPlaneIndex < 6; ++s_SoftClipPlaneIndex)
    {
        uint32 bit = 1 << s_SoftClipPlaneIndex;
        if (*pMask & bit)
        {
            DPlane *pPlane = &g_BSPClipPlanes[s_SoftClipPlaneIndex];
            s_SoftClipDistance = VEC_DOT(pNode->m_Center, pPlane->m_Normal) - pPlane->m_Dist;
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
void r_DrawBSP(Node_t *pNode, uint32 inheritedMask);
static inline void r_ExpandSoftDrawBSP(Node_t *pNode, uint32 inheritedMask)
{
    uint32 clipMask = inheritedMask;
    for (s_SoftClipPlaneIndex = 0; s_SoftClipPlaneIndex < 6; ++s_SoftClipPlaneIndex)
    {
        uint32 bit = 1 << s_SoftClipPlaneIndex;
        if (clipMask & bit)
        {
            DPlane *pPlane = &g_BSPClipPlanes[s_SoftClipPlaneIndex];
            s_SoftClipDistance = VEC_DOT(pNode->m_Center, pPlane->m_Normal) - pPlane->m_Dist;
            if (s_SoftClipDistance > pNode->m_Radius)
                clipMask &= ~bit;
            else if (s_SoftClipDistance < -pNode->m_Radius)
                return;
        }
    }
    DPlane *pPlane = pNode->m_pPlane;
    float distance = VEC_DOT(g_ViewParams.m_Pos, pPlane->m_Normal) - pPlane->m_Dist;
    int side = distance > 0.001f;
    if (pNode->m_Sides[side]->m_Flags & NF_SPLITS)
        r_DrawBSP(pNode->m_Sides[side], clipMask);
    if (side == 1 && pNode->m_pPoly && pNode->m_pPoly->m_FrameCode == g_CurFrameCode)
        r_RouteWorldPoly(pNode->m_pPoly);
    if (pNode->m_Sides[!side]->m_Flags & NF_SPLITS)
        r_DrawBSP(pNode->m_Sides[!side], clipMask);
}
void r_DrawBSP(Node_t *pNode, uint32 inheritedMask)
{
    uint32 clipMask = inheritedMask;
    if (!r_SoftClipNode(pNode, &clipMask))
        return;
    DPlane *pPlane = pNode->m_pPlane;
    float distance = VEC_DOT(g_ViewParams.m_Pos, pPlane->m_Normal) - pPlane->m_Dist;
    int side = distance > 0.001f;
    if (pNode->m_Sides[side]->m_Flags & NF_SPLITS)
        r_DrawBSP(pNode->m_Sides[side], clipMask);
    if (side == 1 && pNode->m_pPoly && pNode->m_pPoly->m_FrameCode == g_CurFrameCode)
        r_RouteWorldPoly(pNode->m_pPoly);
    if (pNode->m_Sides[!side]->m_Flags & NF_SPLITS)
        r_DrawBSP(pNode->m_Sides[!side], clipMask);
}

#else
static void r_VLTagPolies(int drawWorld)
{
    VisitPVSRequest context;
    g_nVisibleLeaves = 0;
    g_nVisiblePolies = 0;

    if (drawWorld)
    {
        r_DrawBSP(g_pWorldBsp->m_RootNode);
        for (uint32 leafIndex = 0; leafIndex < g_pWorldBsp->m_nLeafs; ++leafIndex)
        {
            Leaf_t *pLeaf = &g_pWorldBsp->m_Leafs[leafIndex];
            for (DLink *pLink = pLeaf->m_LeafLinks.m_pNext;
                 pLink != &pLeaf->m_LeafLinks; pLink = pLink->m_pNext)
            {
                DObject *pObject = ((LeafLink *)pLink->m_pData)->m_pObject;
                if (pObject->m_ObjectType == OT_POLYGRID && (pObject->m_Flags & FLAG_VISIBLE) &&
                    pObject->m_WTFrameCode != g_CurObjectFrameCode)
                {
                    pObject->m_WTFrameCode = g_CurObjectFrameCode;
                    r_ProcessObject(pObject, g_CurObjectFrameCode);
                }
            }
        }

    }
    else
    {
        context.m_pViewLeaf = g_pViewerLeaf;
        context.m_pWorldBsp = g_pMainWorld->m_pWorldBsp;
        context.m_FrameCode = g_CurObjectFrameCode;
        context.m_ObjectCB = r_ProcessObject;
        context.m_LeafCB = r_ProcessLeaf;
        context.m_AddObjects = r_AddRenderObjects;
        context.m_PortalTest = r_IsPortalVisible;
        VisitPVS(&context);
    }
    r_DrawSky();
    if (!g_CV_DrawWorld)
        return;
    if (g_CV_ShowPVS)
    {
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZENABLE, FALSE);
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, FALSE);
        ShowPVS(g_pWorldBsp->m_RootNode);
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZENABLE, TRUE);
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
        return;
    }

    WorldPoly_t **ppPoly = g_VisiblePolies.GetArray();
    while (g_nVisiblePolies--)
    {
        WorldPoly_t *pPoly = *ppPoly;
        {
            DPlane *pViewPlane = pPoly->m_pSurface->m_pPlane;
            float distance = g_ViewParams.m_Pos.x * pViewPlane->m_Normal.x;
            distance += g_ViewParams.m_Pos.y * pViewPlane->m_Normal.y;
            distance += g_ViewParams.m_Pos.z * pViewPlane->m_Normal.z;
            distance -= pViewPlane->m_Dist;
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
    if (g_pViewerLeaf && g_pWorldBsp->m_LeafListDataSize > 0 && !g_CV_DrawAll)
        r_VLTagPolies(0);
    else
    {
        r_VLTagPolies(1);
        for (uint32 leafIndex = 0; leafIndex < g_pWorldBsp->m_nLeafs; ++leafIndex)
        {
            Leaf_t *pLeaf = &g_pWorldBsp->m_Leafs[leafIndex];
            r_ProcessLeaf(pLeaf, 0);
        }
    }
    r_ExpandSoftDrawBSP(g_pWorldBsp->m_RootNode, 0x3f);
    r_DrawSky();
}

#else
void r_TagVisibleLeaves()
{
    if (g_pViewerLeaf && g_pWorldBsp->m_LeafListDataSize > 0 && !g_CV_DrawAll)
    {
        r_VLTagPolies(0);
        return;
    }
    r_VLTagPolies(1);
}
#endif
