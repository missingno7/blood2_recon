// BINARY_DECOMPILED, written-unproven proposal for B2.1 d3d.ren RVA 0x05250
// (mapped 6,834 bytes; 6,817 reachable instruction bytes). Static B2.0/B2.1
// target slices are byte-identical. The native body was analyzed read-only.
// OURS names below are descriptive. Face byte +9 and the frame-data fields
// remain numeric/structural labels; no material semantics are asserted.
#include <stddef.h>
#include "r_slots.h"
#include "renderer_jupiter/3d_ops.h"

struct OursMeshModelFace
{
    WORD vertex[3];                  // +0/+2/+4
    uint8 unknown06[3];
    uint8 selector09;                // native visibility-table index; meaning unknown
};

typedef char OursAssert_MeshFaceSize[(sizeof(OursMeshModelFace) == 10) ? 1 : -1];

typedef char OursAssert_TLVertexSize[(sizeof(TLVertex) == 32) ? 1 : -1];

// ModelData fields consumed by 0x5250. Other members are deliberately opaque.
struct OursMeshModelData
{
    uint8 unknown00[0x98];
    void *vertices98;                // +0x98, model-vertex base used by geometry builders
    uint32 field9c;                  // +0x9c, draw-range computation input
    uint32 faceCountA0;              // +0xa0
    OursMeshModelFace *facesA4;      // +0xa4
    void *frameDataA8;               // +0xa8, inline UV payload indexed by 0x30*frame
    uint8 unknownAC[0x18];
    WORD *wordTableC4;               // +0xc4, per-frame WORD offsets
    void *nodeMatricesC8;            // +0xc8
};

typedef char OursAssert_MeshVertices98[(offsetof(OursMeshModelData, vertices98) == 0x98) ? 1 : -1];
typedef char OursAssert_MeshField9c[(offsetof(OursMeshModelData, field9c) == 0x9c) ? 1 : -1];
typedef char OursAssert_MeshFaceCountA0[(offsetof(OursMeshModelData, faceCountA0) == 0xa0) ? 1 : -1];
typedef char OursAssert_MeshFacesA4[(offsetof(OursMeshModelData, facesA4) == 0xa4) ? 1 : -1];
typedef char OursAssert_MeshFrameDataA8[(offsetof(OursMeshModelData, frameDataA8) == 0xa8) ? 1 : -1];
typedef char OursAssert_MeshWordTableC4[(offsetof(OursMeshModelData, wordTableC4) == 0xc4) ? 1 : -1];
typedef char OursAssert_MeshNodeMatricesC8[(offsetof(OursMeshModelData, nodeMatricesC8) == 0xc8) ? 1 : -1];

// A8 is a flat payload: three inline float pairs per face at +0,+8,+0x10,
// followed by the next face at +0x18.
struct OursMeshModelObjectColorView
{
    uint8 unknown00[0x30];
    uint8 colorChannel0;             // object +0x30; correspondence to diffuse red
    uint8 colorChannel1;             // object +0x31; diffuse green
    uint8 colorChannel2;             // object +0x32; diffuse blue
};

struct OursModelData;
struct LTObject;
extern OursModelData *ours_ModelCurrentData;            // B2 +0x1005241c, model-core TU
extern uint32 ours_ModelFrame;                         // B2 +0x10052410
extern uint32 ours_ModelMode;                          // B2 +0x10052400
extern uint32 ours_ModelClipScale;                     // B2 +0x1004e0c8
extern uint32 ours_ModelOpaquePath;                    // B2 +0x100523fc
extern uint8 *ours_ModelNodeVisibility;                 // B2 +0x100523a4; signed byte values
extern void *ours_ModelBuffer94A;                       // B2 +0x10052394, model-core TU type
extern void *ours_ModelBuffer94B;                       // B2 +0x10052374, model-core TU type
uint32 ours_ModelIndexCapacity;                        // B2 +0x10052398
WORD *ours_ModelIndexBuffer;                            // B2 +0x1005239c
extern uint32 g_ClipMask;                              // B2 +0x10052554
extern int g_nModelTrisDrawn;                          // B2 +0x10052a04, common_draw.cpp
extern int g_CV_FogEnable;                             // B2 +0x10052bd8, shared console variable
extern LTObject *ours_ModelCurrentObject;               // B2 +0x10052418, model-core TU type

// Existing TLVertex callback bodies in d3d_clip.cpp; target helpers 0x51d0,
// 0x51f0 and 0x5200 have the measured pair-copy, vertex-copy and empty roles.
extern void __fastcall d3d_CopyNoExtra(TLVertex *pDest, TLVertex *pSource);

// 0x1000/0x26d0 remain distinct external geometry/clipping seams. In 0x26d0,
// formal 1 supplies the fully-inside projected UV callback and formal 2 the
// crossing UV callback; formal 3 is completion. Their logical UV callback
// arguments are (dest TL, source TL, face UV pair), and completion takes
// (dest TL, source TL). The adapters below preserve all logical inputs in both
// direct streamed and fallback routes.
// Do not infer a native calling convention from these ordinary-source seams.
typedef void (*OursMeshUVCallback)(TLVertex *pDest, TLVertex *pSource, float *pUVPair);
typedef void (*OursMeshCompletionCallback)(TLVertex *pDest, TLVertex *pSource);
extern void ours_ModelFallback_01000(uint32 modeHint, OursMeshUVCallback projectedUV,
                                     OursMeshUVCallback cameraUV,
                                     OursMeshCompletionCallback completion,
                                     void *drawScratch);
extern void ours_ModelFallback_026d0(uint32 modeHint, OursMeshUVCallback projectedUV,
                                     OursMeshUVCallback cameraUV,
                                     OursMeshCompletionCallback completion,
                                     void *drawScratch);

static void ours_MeshCopyUVPair(TLVertex *pDest, TLVertex *pSource, float *pUVPair)
{
    (void)pSource;
    pDest->OURS_CopyUVFromPair(pUVPair);
}

static void ours_MeshCopyUVVertex(TLVertex *pDest, TLVertex *pSource, float *pUVPair)
{
    (void)pUVPair;
    pDest->OURS_CopyUVFromVertex(pSource, 0);
}

static void ours_MeshCompletion(TLVertex *pDest, TLVertex *pSource)
{
    d3d_CopyNoExtra(pDest, pSource);
}

static void ours_MeshColorShift(TLVertex *pVertices, uint32 count,
                                OursMeshModelObjectColorView *pObject)
{
    uint32 shift0, shift1, shift2;
    uint32 i;
    uint8 c0, c1, c2;

    c0 = pObject->colorChannel0;
    c1 = pObject->colorChannel1;
    c2 = pObject->colorChannel2;
    if (c0 >= 0xfd) shift0 = 0;
    else if (c0 >= 0x7e) shift0 = 1;
    else if (c0 >= 0x3e) shift0 = 2;
    else if (c0 >= 0x1e) shift0 = 3;
    else shift0 = 7;
    if (c1 >= 0xfd) shift1 = 0;
    else if (c1 >= 0x7e) shift1 = 1;
    else if (c1 >= 0x3e) shift1 = 2;
    else if (c1 >= 0x1e) shift1 = 3;
    else shift1 = 7;
    if (c2 >= 0xfd) shift2 = 0;
    else if (c2 >= 0x7e) shift2 = 1;
    else if (c2 >= 0x3e) shift2 = 2;
    else if (c2 >= 0x1e) shift2 = 3;
    else shift2 = 7;

    for (i = 0; i < count; ++i)
    {
        // Native 0x5214 result for object +0x30 shifts diffuse +0x12,
        // +0x31 shifts +0x11, and +0x32 shifts +0x10. Alpha is untouched.
        pVertices[i].rgb.r = (uint8)(pVertices[i].rgb.r >> shift0);
        pVertices[i].rgb.g = (uint8)(pVertices[i].rgb.g >> shift1);
        pVertices[i].rgb.b = (uint8)(pVertices[i].rgb.b >> shift2);
    }
}

static void ours_MeshDrawPrimitive(TLVertex *pVertices, uint32 count)
{
    g_pD3DDevice->DrawPrimitive((D3DPRIMITIVETYPE)4, (DWORD)0x1c4,
                                pVertices, count, (DWORD)0x1c);
}

static void ours_MeshDrawIndexed(TLVertex *pVertices, uint32 vertexCount,
                                 WORD *pIndices, uint32 indexCount)
{
    g_pD3DDevice->DrawIndexedPrimitive((D3DPRIMITIVETYPE)4, (DWORD)0x1c4,
                                       pVertices, vertexCount, pIndices,
                                       indexCount, (DWORD)0x1c);
}

static void ours_MeshSecondPassStates(uint32 enabled)
{
    if (enabled)
    {
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x15, 1);
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1b, 1);
        if (g_CV_FogEnable)
            g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1c, 0);
    }
    else
    {
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x15, 4);
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1b, 0);
        if (g_CV_FogEnable)
            g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1c, 1);
    }
}

static void ours_MeshDrawStreamBatch(TLVertex *pVertices, uint32 count,
                                     uint32 modeHint,
                                     OursMeshModelObjectColorView *pObject)
{
    if (!count)
        return;

    g_nModelTrisDrawn += (int)(count / 3);
    ours_MeshDrawPrimitive(pVertices, count);

    if (modeHint)
    {
        ours_MeshSecondPassStates(1);
        ours_MeshDrawPrimitive(pVertices, count);
        ours_MeshSecondPassStates(0);
    }
    else if (ours_ModelOpaquePath)
    {
        ours_MeshColorShift(pVertices, count, pObject);
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1b, 1);
        ours_MeshDrawPrimitive(pVertices, count);
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1b, 0);
    }
}

static void ours_MeshDrawIndexedPasses(uint32 vertexCount,
                                       uint32 indexCount,
                                       uint32 modeHint,
                                       OursMeshModelObjectColorView *pObject)
{
    if (!indexCount)
        return;

    g_nModelTrisDrawn += (int)(indexCount / 3);
    ours_MeshDrawIndexed((TLVertex *)ours_ModelBuffer94A, vertexCount,
                         ours_ModelIndexBuffer, indexCount);

    if (modeHint)
    {
        ours_MeshSecondPassStates(1);
        ours_MeshDrawIndexed((TLVertex *)ours_ModelBuffer94A, vertexCount,
                             ours_ModelIndexBuffer, indexCount);
        ours_MeshSecondPassStates(0);
    }
    else if (ours_ModelOpaquePath)
    {
        ours_MeshColorShift((TLVertex *)ours_ModelBuffer94A, vertexCount, pObject);
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1b, 1);
        ours_MeshDrawIndexed((TLVertex *)ours_ModelBuffer94A, vertexCount,
                             ours_ModelIndexBuffer, indexCount);
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1b, 0);
    }
}

static void ours_MeshAppendVertex(TLVertex *pOut, TLVertex *pSource,
                                  float *pUVPair, uint32 useSourceUV)
{
    pOut->m_Vec = pSource->m_Vec;
    pOut->rhw = pSource->rhw;
    pOut->color = pSource->color;
    if (useSourceUV)
        ours_MeshCopyUVVertex(pOut, pSource, pUVPair);
    else
        ours_MeshCopyUVPair(pOut, pSource, pUVPair);
    ours_MeshCompletion(pOut, pSource);
}

static void ours_MeshSubmitStreamedFaces(OursMeshModelData *pModel,
                                         uint32 modeHint, uint32 variant,
                                         OursMeshModelObjectColorView *pObject)
{
    // The native stack reserves 96 KB; the live triangle-list window is 1500
    // records (0xbb80 bytes). This fixed ordinary array is that 48 KB window.
    TLVertex localVertices[1500];
    // The target indexes the inline frame payload by 0x30 bytes per frame;
    // every face then consumes three consecutive float pairs (0x18 bytes).
    float *faceUV = (float *)pModel->frameDataA8 + ours_ModelFrame * 12;
    OursMeshModelFace *face = pModel->facesA4 + ours_ModelFrame * 2;
    uint32 remaining = pModel->faceCountA0 - ours_ModelFrame * 2;
    uint32 outCount = 0;

    while (remaining)
    {
        if ((signed char)ours_ModelNodeVisibility[face->selector09])
        {
            TLVertex **vertexMap = (TLVertex **)ours_ModelBuffer94B;
            TLVertex *v0 = vertexMap[face->vertex[0]];
            TLVertex *v1 = vertexMap[face->vertex[1]];
            TLVertex *v2 = vertexMap[face->vertex[2]];
            float dx10 = v1->m_Vec.x - v0->m_Vec.x;
            float dy10 = v1->m_Vec.y - v0->m_Vec.y;
            float dx20 = v2->m_Vec.x - v0->m_Vec.x;
            float dy20 = v2->m_Vec.y - v0->m_Vec.y;
            float signedArea = dx10 * dy20 - dy10 * dx20;

            // Native draws only when this projected signed area exceeds the
            // measured 0.7f threshold. The indexed route omits this test.
            if (signedArea > 0.7f)
            {
                ours_MeshAppendVertex(&localVertices[outCount++], v0,
                                      faceUV, variant != 0);
                ours_MeshAppendVertex(&localVertices[outCount++], v1,
                                      faceUV + 2, variant != 0);
                ours_MeshAppendVertex(&localVertices[outCount++], v2,
                                      faceUV + 4, variant != 0);

                if (outCount == 1500)
                {
                    ours_MeshDrawStreamBatch(localVertices, outCount,
                                             modeHint, pObject);
                    outCount = 0;
                }
            }
        }

        // Advance by the native 0x18-byte face payload even when culled.
        faceUV += 6;
        ++face;
        --remaining;
    }

    if (outCount)
        ours_MeshDrawStreamBatch(localVertices, outCount, modeHint, pObject);
}

static void ours_MeshBuildVisibleIndices(OursMeshModelData *pModel,
                                         uint32 *pIndexCount)
{
    OursMeshModelFace *face = pModel->facesA4 + ours_ModelFrame * 2;
    uint32 remaining = pModel->faceCountA0 - ours_ModelFrame * 2;
    uint32 count = 0;

    while (remaining)
    {
        if ((signed char)ours_ModelNodeVisibility[face->selector09])
        {
            uint32 corner;
            for (corner = 0; corner < 3; ++corner)
            {
                TLVertex *vertex = ((TLVertex **)ours_ModelBuffer94B)[face->vertex[corner]];
                ptrdiff_t byteOffset = (uint8 *)vertex - (uint8 *)ours_ModelBuffer94A;
                ours_ModelIndexBuffer[count++] = (WORD)(byteOffset >> 5);
            }
        }
        ++face;
        --remaining;
    }
    *pIndexCount = count;
}

static uint32 ours_MeshIndexedVertexCount(OursMeshModelData *pModel)
{
    // Native supplies frame + (vertexCount - per-frame WORD offset) as the
    // DrawIndexedPrimitive vertex-count argument.
    return ours_ModelFrame + pModel->field9c -
           pModel->wordTableC4[ours_ModelFrame];
}

// B2 d3d.ren 0x5250. Formal argument 0 is a scalar hint; formal argument 1
// chooses the UV fallback variant; formal argument 2 is not read by this body.
void ours_ModelMeshSubmit_05250(uint32 modeHint, uint32 variant,
                                uint32 unusedThird)
{
    OursMeshModelData *model = (OursMeshModelData *)ours_ModelCurrentData;
    OursMeshModelObjectColorView *object =
        (OursMeshModelObjectColorView *)ours_ModelCurrentObject;
    OursMeshUVCallback uvCallback;
    (void)unusedThird;

    // The two native early routes stay ordinary external helpers. Formal 1 is
    // the UV variant; the final pointer is ignored by both callees, so the
    // ordinary-source seam passes null rather than inventing a scratch layout.
    uvCallback = variant ? ours_MeshCopyUVVertex : ours_MeshCopyUVPair;
    if (ours_ModelClipScale & 0x40)
    {
        ours_ModelFallback_01000(modeHint, uvCallback, uvCallback,
                                 ours_MeshCompletion, 0);
        return;
    }
    if (g_ClipMask & 0x3f)
    {
        ours_ModelFallback_026d0(modeHint, uvCallback, uvCallback,
                                 ours_MeshCompletion, 0);
        return;
    }

    if (ours_ModelMode)
    {
        uint32 indexCount;
        uint32 vertexCount;
        uint32 neededIndexCapacity = 3 * model->faceCountA0;
        uint32 neededBytes;

        if (neededIndexCapacity > ours_ModelIndexCapacity)
        {
            dfree(ours_ModelIndexBuffer);
            neededBytes = neededIndexCapacity * 2 + 0x7d0;
            ours_ModelIndexBuffer = (WORD *)dalloc(neededBytes);
            if (!ours_ModelIndexBuffer)
            {
                ours_ModelIndexCapacity = 0;
                // Native 0x5736 falls directly into 0x5740; the variant
                // branch analogously falls from 0x63f6 into 0x6400.
                ours_MeshSubmitStreamedFaces(model, modeHint, variant, object);
                return;
            }
            ours_ModelIndexCapacity = neededIndexCapacity + 1000;
        }

        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x16, 3);
        ours_MeshBuildVisibleIndices(model, &indexCount);
        if (indexCount)
        {
            vertexCount = ours_MeshIndexedVertexCount(model);
            ours_MeshDrawIndexedPasses(vertexCount, indexCount,
                                       modeHint, object);
        }
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x16, 1);
    }
    else
    {
        ours_MeshSubmitStreamedFaces(model, modeHint, variant, object);
    }
}
