// BINARY_DECOMPILED proposal for the B2.1 d3d.ren body at [0x241d0,0x24692)
// (1,218 mapped bytes). This name and the struct member labels are OURS; the
// function is not an asserted historical source-file or symbol name. The body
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

int g_CV_DynamicLightWorld = 1;    // OURS label: B2 CVar table entry "DynamicLight", link +0x4e164.
extern uint32 g_nNumObjectDynamicLights;
extern DynamicLight *g_ObjectDynamicLights[];
extern WorldBsp *g_pWorldBsp;        // +0x52a64; renderer ABI view, root at WorldBsp +0x44.
extern LMSceneDesc *g_pSceneDesc;    // +0x52a68; counter pointer at +0x18.
extern StructBank g_LitPolyBank, g_LightLinkBank;
extern LitPoly *g_LitPolyHead;
extern int g_nLightRejections;

// OURS entry label. The frame counter and the traversal's no-overflow-check
// stack shape are both visible in the native body. Native allocates 0x100c
// bytes; its pending-node range [ESP+0x14, ESP+0x1004) is 1,020 DWORDs.
void ours_AddDynamicLightToWorldBsp(LTObject *pObject)
{
    CountAdder profile(*(uint32 **)((uint8 *)g_pSceneDesc + 0x18));
    DynamicLight *pLight = (DynamicLight *)pObject;
    Node *pending[1020];
    Node **pPending = pending;
    Node *pNode;

    if(!g_CV_DynamicLightWorld)
        return;
    if(pLight->m_Flags & 0x80)
        return;

    if(!(pLight->m_Flags & 0x20) && g_nNumObjectDynamicLights < 0x28)
        g_ObjectDynamicLights[g_nNumObjectDynamicLights++] = pLight;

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

        // The native code initializes each bound to +/-100000 and scans the
        // base vertex count at +0x40 (it does not include extra/T-junctions).
        WorldPoly *pPoly = pNode->m_pPoly;
        LightAddPolyVertex *pVertex = (LightAddPolyVertex *)((uint8 *)pPoly + 0x44);
        float minX=100000.0f, minY=100000.0f, minZ=100000.0f;
        float maxX=-100000.0f, maxY=-100000.0f, maxZ=-100000.0f;
        WORD i;
        for(i=0; i<pPoly->m_nVertices; ++i, ++pVertex)
        {
            DVector *p = pVertex->m_pPosition;
            if(p->x < minX) minX=p->x;
            if(p->y < minY) minY=p->y;
            if(p->z < minZ) minZ=p->z;
            if(p->x > maxX) maxX=p->x;
            if(p->y > maxY) maxY=p->y;
            if(p->z > maxZ) maxZ=p->z;
        }

        int rejected =
            pLight->m_Pos.x-maxX > pLight->m_Radius ||
            pLight->m_Pos.y-maxY > pLight->m_Radius ||
            pLight->m_Pos.z-maxZ > pLight->m_Radius ||
            minX-pLight->m_Pos.x > pLight->m_Radius ||
            minY-pLight->m_Pos.y > pLight->m_Radius ||
            minZ-pLight->m_Pos.z > pLight->m_Radius;
        if(!rejected && (pLight->m_Flags & 0x40) && planeDistance < 0.01f)
            rejected = 1;

        if(rejected)
        {
            ++g_nLightRejections;
        }
        else
        {
            LightLink *pHead = pPoly->m_pLightLinks;
            if(!pHead)
            {
                LitPoly *pLit = (LitPoly *)sb_Allocate(&g_LitPolyBank);
                if(pLit)
                {
                    pLit->m_pPoly = (LitWorldPoly *)pPoly;
                    pLit->m_pNext = g_LitPolyHead;
                    g_LitPolyHead = pLit;
                }
            }

            LightLink *pLink = (LightLink *)sb_Allocate(&g_LightLinkBank);
            if(pLink)
            {
                pLink->m_pLight = pLight;
                pLink->m_pNext = pHead;
                pPoly->m_pLightLinks = pLink;
            }
        }

        *pPending++ = pNode->m_Sides[1];
        pNode = pNode->m_Sides[0];
    }
}
