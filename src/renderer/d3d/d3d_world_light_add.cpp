// Reconstructed B2.1 d3d.ren body [0x241d0,0x24692), padded extent through 0x2469f.
// OURS file/ABI/type labels are retained; genuine sibling identity is r_ProcessLight(DObject *).
// BINARY_DECOMPILED, with Shogo Linux/Mac statement and helper ancestry. The body
// assigns a dynamic light to BSP polygons whose plane and vertex bounds meet
// the native sphere tests, then records per-frame LightLink/LitPoly ownership.
#include "r_slots.h"
#include "lt1_segment_query.h"
#include "counter.h"
#include <stddef.h>
#define ASSERT(exp)
#include "struct_bank.h"

struct LTObject
{
    uint8 m_Unknown00[0x28];
    uint32 m_Flags;                 // +0x28
    uint32 m_Unknown2c;
    uint8 m_Color[4];               // +0x30
    void *m_pAttachments;            // +0x34
    DVector m_Pos;                   // +0x38
};
struct DynamicLight : public LTObject
{
    uint8 m_Unknown44[0xe4];
    float m_Radius;                  // +0x128
};
struct LightAddPolyVertex
{
    DVector *m_pPosition;            // +0
    float m_U, m_V, m_LMU, m_LMV;
    uint8 m_Color[4];
};
struct WorldPoly
{
    uint8 m_Unknown00[0x10];
    void *m_pSurface;                // +0x10
    uint8 m_Unknown14[4];
    struct LightLink *m_pLightLinks; // +0x18
    uint8 m_Unknown1c[0x24];
    WORD m_nVertices;                // +0x40
    WORD m_nExtraVertices;           // +0x42
    LightAddPolyVertex m_Vertices[1];// +0x44
};
struct LightLink
{
    LightLink *m_pNext;
    void *m_pLight;
};
struct LitWorldPoly
{
    uint32 m_Unknown00[6];
    LightLink *m_pLightLinks;        // +0x18
};
struct LitPoly
{
    LitWorldPoly *m_pPoly;
    LitPoly *m_pNext;
};
struct WorldBsp
{
    uint8 m_Unknown00[0x44];
    Node *m_pDrawRoot;               // +0x44
};
struct LMSceneDesc;

typedef char DynamicLightObjectSize[(sizeof(LTObject)==0x44)?1:-1];
typedef char DynamicLightSize[(sizeof(DynamicLight)==0x12c)?1:-1];
typedef char LightAddVertexSize[(sizeof(LightAddPolyVertex)==0x18)?1:-1];
typedef char LightAddVertexOffset[(offsetof(WorldPoly,m_Vertices)==0x44)?1:-1];
typedef char LightAddNodeSize[(sizeof(Node)==0x34)?1:-1];
typedef char LightAddLinkSize[(sizeof(LightLink)==8)?1:-1];
typedef char LightAddLitPolySize[(sizeof(LitPoly)==8)?1:-1];

extern int g_CV_DynamicLightWorld; // Common convar provider owns native linked storage.
extern uint32 g_nNumObjectDynamicLights;
extern DynamicLight *g_ObjectDynamicLights[];
extern WorldBsp *g_pWorldBsp;        // +0x52a64; renderer ABI view, root at WorldBsp +0x44.
extern LMSceneDesc *g_pSceneDesc;    // +0x52a68; counter pointer at +0x18.
extern StructBank g_LitPolyBank, g_LightLinkBank;
extern LitPoly *g_LitPolyHead;
extern int g_nLightRejections;

// Shogo glx.ren/Mac genuine helper name and signature; LT1 sphere-versus-poly bounds test.
// The two float vectors, cached countdown, separate VEC_SET component stores and six early returns follow
// those sibling bodies. Exact B2 text remains unknown; no source-specific placement is imposed.
static int r_DoesLightTouchPoly(DynamicLight *pLight, WorldPoly *pPoly, float planeDistance)
{
    DVector vMin, vMax;
    VEC_SET(vMin, 100000.0f, 100000.0f, 100000.0f);
    VEC_SET(vMax, -100000.0f, -100000.0f, -100000.0f);
    uint32 nVertices = pPoly->m_nVertices;
    LightAddPolyVertex *pVertex = pPoly->m_Vertices;
    while(nVertices--)
    {
        if(pVertex->m_pPosition->x < vMin.x) vMin.x = pVertex->m_pPosition->x;
        if(pVertex->m_pPosition->y < vMin.y) vMin.y = pVertex->m_pPosition->y;
        if(pVertex->m_pPosition->z < vMin.z) vMin.z = pVertex->m_pPosition->z;
        if(pVertex->m_pPosition->x > vMax.x) vMax.x = pVertex->m_pPosition->x;
        if(pVertex->m_pPosition->y > vMax.y) vMax.y = pVertex->m_pPosition->y;
        if(pVertex->m_pPosition->z > vMax.z) vMax.z = pVertex->m_pPosition->z;
        ++pVertex;
    }
    if(pLight->m_Pos.x - vMax.x > pLight->m_Radius) return 0;
    if(pLight->m_Pos.y - vMax.y > pLight->m_Radius) return 0;
    if(pLight->m_Pos.z - vMax.z > pLight->m_Radius) return 0;
    if(vMin.x - pLight->m_Pos.x > pLight->m_Radius) return 0;
    if(vMin.y - pLight->m_Pos.y > pLight->m_Radius) return 0;
    if(vMin.z - pLight->m_Pos.z > pLight->m_Radius) return 0;
    if((pLight->m_Flags & 0x40) && planeDistance < 0.01f) return 0;
    return 1;
}

// Genuine sibling identity: r_ProcessLight(DObject *); existing OURS B2 ABI/locator retained.
// Shogo Linux's pending range [ebp-0xfa0,ebp) is 1000 node pointers, independent of bounds storage.
void ours_AddDynamicLightToWorldBsp(LTObject *pObject)
{
    CountAdder profile(*(uint32 **)((uint8 *)g_pSceneDesc + 0x18));
    DynamicLight *pLight = (DynamicLight *)pObject;
    Node *pending[1000];
    Node **pPending;
    Node *pNode;

    if(!g_CV_DynamicLightWorld || (pLight->m_Flags & 0x80))
        return;

    if(!(pLight->m_Flags & 0x20) && g_nNumObjectDynamicLights < 0x28)
        g_ObjectDynamicLights[g_nNumObjectDynamicLights++] = pLight;

    pPending = pending;
    pNode = g_pWorldBsp->m_pDrawRoot;
    for(;;)
    {
        while(pNode->m_Flags & 3)
        {
            if(pPending == pending)
                return;
            pNode = *--pPending;
        }

        DPlane *pPlane = pNode->m_pPlane;
        float planeDistance = pPlane->m_Normal.x * pLight->m_Pos.x;
        planeDistance += pPlane->m_Normal.y * pLight->m_Pos.y;
        planeDistance += pPlane->m_Normal.z * pLight->m_Pos.z;
        planeDistance -= pPlane->m_Dist;

        if(planeDistance < -pLight->m_Radius)
        {
            pNode = pNode->m_Sides[0];
            continue;
        }
        if(planeDistance > pLight->m_Radius)
        {
            pNode = pNode->m_Sides[1];
            continue;
        }

        WorldPoly *pPoly = pNode->m_pPoly;
        if(!r_DoesLightTouchPoly(pLight, pPoly, planeDistance))
        {
            ++g_nLightRejections;
        }
        else
        {
            if(!pPoly->m_pLightLinks)
            {
                LitPoly *pLit;
                if((pLit = (LitPoly *)sb_Allocate(&g_LitPolyBank)) != 0)
                {
                    pLit->m_pPoly = (LitWorldPoly *)pPoly;
                    pLit->m_pNext = g_LitPolyHead;
                    g_LitPolyHead = pLit;
                }
            }

            LightLink *pLink;
            if((pLink = (LightLink *)sb_Allocate(&g_LightLinkBank)) != 0)
            {
                pLink->m_pLight = pLight;
                pLink->m_pNext = pPoly->m_pLightLinks;
                pPoly->m_pLightLinks = pLink;
            }
        }

        *pPending++ = pNode->m_Sides[1];
        pNode = pNode->m_Sides[0];
    }
}
