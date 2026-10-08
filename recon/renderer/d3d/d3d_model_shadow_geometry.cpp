// BINARY_DECOMPILED, written-unproven proposal for B2.1 d3d.ren RVA 0x06d10.
// Native extent [0x06d10,0x0851f): 6,159 mapped bytes, 6,105 reachable
// instruction bytes. B2.0 is byte-identical over this span (SHA-256 recorded
// in evidence.md). Every descriptive name below is OURS unless called out as
// a measured renderer symbol. This is the model-shadow geometry helper called
// only from 0x28444; the state/fade caller is a separate source seam.
#include <stddef.h>
#include <string.h>
#include "r_slots.h"
#include "matrix_ops.h"
#include "renderer_jupiter/3d_ops.h"

struct OursModelData;
struct OursShadowFace
{
    WORD vertex[3];
    uint8 unknown06[3];
    uint8 visibilityIndex09;
};
typedef char OursAssert_ShadowFace10[(sizeof(OursShadowFace) == 10) ? 1 : -1];
typedef char OursAssert_ShadowTLVertex32[(sizeof(TLVertex) == 32) ? 1 : -1];

// Canonical model-core globals (same symbols/addresses, no new providers).
extern OursModelData *ours_ModelCurrentData;       // B2 +0x1005241c
extern uint32 ours_ModelFrame;                     // B2 +0x10052410
extern void *ours_ModelBuffer94B;                  // B2 +0x10052374, TLVertex* table
extern uint8 *ours_ModelNodeVisibility;            // B2 +0x100523a4
extern uint32 g_ClipMask;                           // B2 +0x10052554
extern float g_NearZ, g_FarZ;                      // B2 +0x100525e4/+0x100525ec
extern TLVertex *g_pClipVerts;                      // B2 +0x10052558
extern int g_nClipTests;                            // B2 +0x100529f8
extern int g_nModelTrisDrawn;                       // B2 +0x10052a04
extern LPDIRECT3DDEVICE3 g_pD3DDevice;             // B2 +0x10053238
extern float ours_ShadowZRange4e108;                // OURS seam: CVar value at B2 +0x1004e108

// Use the canonical tag and measured model ViewParams layout from model_core.
struct OursClipPlane { float normal[3]; float distance; };
struct ViewParams
{
    uint8 unknown000[0x9c];
    DMatrix m_mInvView;
    DMatrix m_mProjection;
    DMatrix m_mView;
    DMatrix m_DeviceTimesProjection;
    uint8 unknown19c[0x40];
    DMatrix m_FullTransform;
    uint8 unknown21c[0xb4];
    OursClipPlane m_ClipPlanes[6];
    OursClipPlane m_ReallyCloseClipPlanes[6];
    uint8 unknown390[0x24];
    DVector m_Pos;
};
extern ViewParams g_ViewParams;
typedef char OursAssert_ShadowViewSize[(sizeof(ViewParams) == 0x3c0) ? 1 : -1];
typedef char OursAssert_ShadowProjectionOffset[(offsetof(ViewParams, m_DeviceTimesProjection) == 0x15c) ? 1 : -1];

// Existing measured helper seam 0x8610 is the clip classifier implemented
// below. The 0x8520 projection helper is ordinary source in
// d3d_model_shadow_no_clip_8990.cpp. Clip functions preserve
// the native plane order and interpolate diffuse/UV fields through polyclip.h.
extern void ours_ModelShadowProject_08520(DVector *source, TLVertex *dest, float bias);
extern void ours_ModelShadowProjectWide_OURS(DVector *source, TLVertex *dest, double bias);
extern int ClipNear(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipLeft(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipTop(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipRight(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipBottom(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipFar(TLVertex *, TLVertex *&, int &, TLVertex *&);

static int ours_ShadowInside(uint32 plane, const DVector &p)
{
    switch (plane)
    {
    case 1:  return !((p.z) < g_NearZ);
    case 4:  return !(-(p.z) >= (p.x));
    case 8:  return !((p.y) >= (p.z));
    case 16: return !((p.x) >= (p.z));
    case 32: return !(-(p.z) >= (p.y));
    default: return !((p.z) > g_FarZ); // bit 2
    }
}

// OURS adapter for measured 0x8610 return codes: 0 all inside, 1 rejected,
// 2 mixed; the output mask starts at the first mixed active plane.
static int ours_ClassifyShadowTriangle(uint32 active, uint32 *clipPlanes,
                                       TLVertex *v0, TLVertex *v1,
                                       TLVertex *v2)
{
    static const uint32 plane[6] = { 1, 4, 8, 16, 32, 2 };
    static const uint32 remain[6] = { 0x3f, 0x3e, 0x3a, 0x32, 0x22, 2 };
    TLVertex *v[3];
    unsigned int k;
    v[0] = v0; v[1] = v1; v[2] = v2;
    *clipPlanes = 0;
    for (k = 0; k != 6; ++k)
    {
        unsigned int j, inside = 0;
        if (!(active & plane[k])) continue;
        for (j = 0; j != 3; ++j)
            inside += (unsigned int)ours_ShadowInside(plane[k], v[j]->m_Vec);
        if (!inside) return 1;
        if (inside != 3)
        {
            *clipPlanes = active & remain[k];
            return 2;
        }
    }
    return 0;
}

static int ours_ClipShadowPolygon(uint32 mask, TLVertex *&vertices,
                                 int &count, TLVertex *&out)
{
    TLVertex unused;
    if ((mask & 1)  && !ClipNear(&unused, vertices, count, out)) return 0;
    if ((mask & 4)  && !ClipLeft(&unused, vertices, count, out)) return 0;
    if ((mask & 8)  && !ClipTop(&unused, vertices, count, out)) return 0;
    if ((mask & 16) && !ClipRight(&unused, vertices, count, out)) return 0;
    if ((mask & 32) && !ClipBottom(&unused, vertices, count, out)) return 0;
    if ((mask & 2)  && !ClipFar(&unused, vertices, count, out)) return 0;
    return 1;
}

// OURS restatement of the 0x8049/0x83aa projected-camera winding compare.
// The target compares against data RVA 0x57058, measured as +0.0f.
static int ours_ShadowFrontFacing(const TLVertex *first,
                                  const TLVertex *second,
                                  const TLVertex *third)
{
    float iz0 = 1.0f / first->m_Vec.z;
    float iz1 = 1.0f / second->m_Vec.z;
    float iz2 = 1.0f / third->m_Vec.z;
    float x0 = first->m_Vec.x * iz0, y0 = first->m_Vec.y * iz0;
    float x1 = second->m_Vec.x * iz1, y1 = second->m_Vec.y * iz1;
    float x2 = third->m_Vec.x * iz2, y2 = third->m_Vec.y * iz2;
    float area = (y1 - y0) * (x2 - x0) - (x1 - x0) * (y2 - y0);
    return area > 0.0f;
}

static void ours_ProjectShadowVertex(DVector *source, TLVertex *dest,
                                     float bias, uint32 alphaDiffuse)
{
    ours_ModelShadowProject_08520(source, dest, bias);
    dest->color = alphaDiffuse; // caller supplies the alpha-only DWORD packed at 0x28444
}

static void ours_ProjectShadowVertexWide_OURS(DVector *source, TLVertex *dest,
                                              double bias, uint32 alphaDiffuse)
{
    ours_ModelShadowProjectWide_OURS(source, dest, bias);
    dest->color = alphaDiffuse;
}

static void ours_SubmitShadowBatch(TLVertex *vertices, uint32 count)
{
    if (!count) return;
    g_nModelTrisDrawn += (int)(count / 3);
    g_pD3DDevice->DrawPrimitive((D3DPRIMITIVETYPE)4, (DWORD)0x1c4,
                                vertices, count, (DWORD)0x1c);
}

// BINARY_DECOMPILED, written-unproven ordinary source for 0x06d10.
// Formal zero is a scalar DWORD from 0x28444 (the packed shadow alpha); the
// original semantic name is not established. Model +0xa0/+0xa4 and face +9
// are measured offsets, with field meanings limited to current binary use.
void ours_ModelShadowGeometry_06d10(uint32 alphaDiffuse)
{
    uint8 *model = (uint8 *)ours_ModelCurrentData;
    uint32 frame = ours_ModelFrame;
    uint32 faceCount = *(uint32 *)(model + 0xa0) - frame * 2;
    OursShadowFace *face = (OursShadowFace *)(*(void **)(model + 0xa4)) + frame * 2;
    TLVertex **vertexMap = (TLVertex **)ours_ModelBuffer94B;
    TLVertex batch[1500];                    // native 0x5dc-record output window
    uint32 used = 0;
    double shadowRange = (double)ours_ShadowZRange4e108;
    uint32 denominator = (faceCount * 3) >> 2;
    double bias = 0.0 - shadowRange;         // native constant at RVA 0x57054 is 0.0f
    double biasStep = shadowRange / (double)denominator;

    while (faceCount)
    {
        if ((signed char)ours_ModelNodeVisibility[face->visibilityIndex09])
        {
            TLVertex *v[3];
            uint32 clipPlanes = 0;
            int classification;
            v[0] = vertexMap[face->vertex[0]];
            v[1] = vertexMap[face->vertex[1]];
            v[2] = vertexMap[face->vertex[2]];
            classification = ours_ClassifyShadowTriangle(
                g_ClipMask, &clipPlanes, v[0], v[1], v[2]);

            if (classification == 0)
            {
                // Native 0x8310..0x83aa orders the tested vertices 2,1,0.
                if (ours_ShadowFrontFacing(v[2], v[1], v[0]))
                {
                    unsigned int i;
                    for (i = 3; i != 0; --i)
                    {
                        TLVertex *dest = &batch[used++];
                        ours_ProjectShadowVertex(&v[i - 1]->m_Vec, dest,
                                                 (float)bias, alphaDiffuse);
                    }
                    bias += biasStep; // native841f, accepted direct path
                    if (used == 1500)
                    {
                        ours_SubmitShadowBatch(batch, used);
                        used = 0;
                    }
                }
            }
            else if (classification == 2)
            {
                // Native initial polygon uses the current batch window, writes
                // only XYZ in 2,1,0 order, then clips into the shared arena.
                TLVertex *poly = batch+used;
                TLVertex *out = g_pClipVerts;
                int count = 3;
                poly[0].m_Vec = v[2]->m_Vec;
                poly[1].m_Vec = v[1]->m_Vec;
                poly[2].m_Vec = v[0]->m_Vec;
                if(ours_ClipShadowPolygon(clipPlanes,poly,count,out) &&
                   ours_ShadowFrontFacing(&poly[0],&poly[1],&poly[2]))
                {
                    int i;
                    // Native 8075..819d projects the polygon in place before
                    // expanding it. Fan copies preserve all 32 record bytes.
                    for(i=0;i<count;++i)
                        ours_ProjectShadowVertexWide_OURS(&poly[i].m_Vec,&poly[i],
                                                         bias,alphaDiffuse);
                    bias += biasStep; // accepted mixed path, native81a9
                    uint32 fanVertices = (uint32)(count-2)*3;
                    if(used+fanVertices>=1500)
                    {
                        ours_SubmitShadowBatch(batch,used);
                        used=0;
                    }
                    for(i=1;i+1<count;++i)
                    {
                        memcpy(batch+used++,&poly[0],sizeof(TLVertex));
                        memcpy(batch+used++,&poly[i],sizeof(TLVertex));
                        memcpy(batch+used++,&poly[i+1],sizeof(TLVertex));
                    }
                }
            }
        }
        ++face;
        --faceCount;
    }
    ours_SubmitShadowBatch(batch, used);
}
