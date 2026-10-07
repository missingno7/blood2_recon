// BINARY_DECOMPILED, written-unproven proposal for B2.1 d3d.ren RVA 0x026d0
// (6,594 mapped bytes; 6,507 reachable instruction bytes). The B2.0 slice is
// byte-identical. All function/type/field labels below are OURS unless marked
// as measured offsets. This is the triangle-list fallback route used by the
// model mesh dispatcher; it is ordinary algorithm source, not a byte claim.
#include <stddef.h>
#include <string.h>
#include "r_slots.h"
#include "matrix_ops.h"
#include "renderer_jupiter/3d_ops.h"

struct OursModelData;
struct LTObject;

struct OursFallbackFace
{
    WORD vertex[3];
    uint8 unknown06[3];
    uint8 visibilityIndex09;
};

typedef char OursAssert_FallbackFaceSize[(sizeof(OursFallbackFace) == 10) ? 1 : -1];
typedef char OursAssert_FallbackTLVertexSize[(sizeof(TLVertex) == 32) ? 1 : -1];

// TU-local partial view. The 0x15c offset is the measured device-times-
// projection matrix in the shared ViewParams object.
struct ViewParams
{
    uint8 unknown000[0x15c];
    DMatrix m_DeviceTimesProjection;
};
typedef char OursAssert_FallbackViewMatrix[
    (offsetof(ViewParams, m_DeviceTimesProjection) == 0x15c) ? 1 : -1];

typedef void (*OursMeshUVCallback)(TLVertex *dest, TLVertex *sourceVertex,
                                   float *faceUVPair);
typedef void (*OursMeshCompletionCallback)(TLVertex *dest,
                                           TLVertex *sourceVertex);

extern OursModelData *ours_ModelCurrentData;       // existing model-core global
extern LTObject *ours_ModelCurrentObject;          // existing model-core global
extern uint32 ours_ModelFrame;                     // B2 +0x52410
extern uint32 ours_ModelOpaquePath;                // B2 +0x523fc
extern void *ours_ModelBuffer94B;                  // B2 +0x52374, pointer table
extern uint8 *ours_ModelNodeVisibility;            // B2 +0x523a4
extern uint32 g_ClipMask;                           // B2 +0x52554
extern float g_NearZ, g_FarZ;                       // B2 +0x525e4/+0x525ec
extern ViewParams g_ViewParams;                    // B2 +0x5255c
extern TLVertex *g_pClipVerts;                     // B2 +0x52558
extern LPDIRECT3DDEVICE3 g_pD3DDevice;             // B2 +0x53238
extern int g_CV_FogEnable;                         // B2 +0x52bd8
extern int g_nModelTrisDrawn;                      // B2 +0x52a04

// These are the existing shared clipper bodies; their exact source predicates,
// intersections, diffuse/UV interpolation and output-cursor movement live in
// d3d_clip.cpp/polyclip.h.
extern int ClipNear(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipLeft(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipTop(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipRight(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipBottom(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipFar(TLVertex *, TLVertex *&, int &, TLVertex *&);

static int ours_FallbackInside(uint32 plane, const DVector &v)
{
    // Preserve the established comparison orientation, including unordered
    // floating-point behavior, from the shared camera-space clipper.
    switch (plane)
    {
    case 1:  return !((v.z) < g_NearZ);
    case 4:  return !(-(v.z) >= (v.x));
    case 8:  return !((v.y) >= (v.z));
    case 16: return !((v.x) >= (v.z));
    case 32: return !(-(v.z) >= (v.y));
    default: return !((v.z) > g_FarZ); // plane 2
    }
}

// Returns zero for an original triangle wholly outside an active plane;
// At the first crossing, stop and retain that plane and all later active planes.
static int ours_ClassifyFallbackTriangle(TLVertex *vertices, uint32 *clipPlanes)
{
    static const uint32 planes[6] = { 1, 4, 8, 16, 32, 2 };
    static const uint32 remainingPlanes[6] = { 0x3f, 0x3e, 0x3a, 0x32, 0x22, 2 };
    uint32 activePlanes = g_ClipMask;
    unsigned int planeIndex;
    *clipPlanes = 0;
    for (planeIndex = 0; planeIndex < 6; ++planeIndex)
    {
        uint32 plane = planes[planeIndex];
        unsigned int insideCount = 0;
        unsigned int vertexIndex;
        if (!(activePlanes & plane))
            continue;
        for (vertexIndex = 0; vertexIndex < 3; ++vertexIndex)
            insideCount += (unsigned int)ours_FallbackInside(
                plane, vertices[vertexIndex].m_Vec);
        if (insideCount == 0)
        {
            *clipPlanes = 0;
            return 0;
        }
        if (insideCount != 3)
        {
            *clipPlanes = activePlanes & remainingPlanes[planeIndex];
            return 1;
        }
    }
    return 1;
}

static int ours_ClipFallbackTriangle(TLVertex *&vertices, int &count,
                                     TLVertex *&out, uint32 planes)
{
    if ((planes & 1) && !ClipNear(vertices, vertices, count, out))
        return 0;
    if ((planes & 4) && !ClipLeft(vertices, vertices, count, out))
        return 0;
    if ((planes & 8) && !ClipTop(vertices, vertices, count, out))
        return 0;
    if ((planes & 16) && !ClipRight(vertices, vertices, count, out))
        return 0;
    if ((planes & 32) && !ClipBottom(vertices, vertices, count, out))
        return 0;
    if ((planes & 2) && !ClipFar(vertices, vertices, count, out))
        return 0;
    return 1;
}

// The target tests camera-space x/z,y/z winding against the zero constant at
// data RVA 0x57018. Only positive values proceed; the reversed expression
// keeps NaN on the reject path as the native FPU compare does.
static int ours_FallbackFrontFacing(const TLVertex *vertices)
{
    float inverseZ0 = 1.0f / vertices[0].m_Vec.z;
    float inverseZ1 = 1.0f / vertices[1].m_Vec.z;
    float inverseZ2 = 1.0f / vertices[2].m_Vec.z;
    float x0 = vertices[0].m_Vec.x * inverseZ0;
    float y0 = vertices[0].m_Vec.y * inverseZ0;
    float x1 = vertices[1].m_Vec.x * inverseZ1;
    float y1 = vertices[1].m_Vec.y * inverseZ1;
    float x2 = vertices[2].m_Vec.x * inverseZ2;
    float y2 = vertices[2].m_Vec.y * inverseZ2;
    // Native2c62..2c7f and37bc..37d2 produce D1Y*D2X - D1X*D2Y.
    // Camera-space Y has the opposite screen orientation.
    float area = (y1 - y0) * (x2 - x0) - (x1 - x0) * (y2 - y0);
    return area > 0.0f;
}

static void ours_ProjectFallbackVertex(TLVertex *dest, TLVertex *source)
{
    DMatrix *matrix = &g_ViewParams.m_DeviceTimesProjection;
    float x = source->m_Vec.x;
    float y = source->m_Vec.y;
    float z = source->m_Vec.z;
    float rhw = 1.0f / (matrix->m[3][0] * x + matrix->m[3][1] * y
                       + matrix->m[3][2] * z + matrix->m[3][3]);
    dest->m_Vec.x = (matrix->m[0][0] * x + matrix->m[0][1] * y
                   + matrix->m[0][2] * z + matrix->m[0][3]) * rhw;
    dest->m_Vec.y = (matrix->m[1][0] * x + matrix->m[1][1] * y
                   + matrix->m[1][2] * z + matrix->m[1][3]) * rhw;
    dest->m_Vec.z = (matrix->m[2][0] * x + matrix->m[2][1] * y
                   + matrix->m[2][2] * z + matrix->m[2][3]) * rhw;
    dest->rhw = rhw;
    dest->color = source->color;
}

static unsigned int ours_FallbackColorShift(uint8 color)
{
    if (color >= 0xfd) return 0;
    if (color >= 0x7e) return 1;
    if (color >= 0x3e) return 2;
    if (color >= 0x1e) return 3;
    return 7;
}

static void ours_ShiftFallbackDiffuse(TLVertex *vertices, uint32 count)
{
    uint8 *objectColor = (uint8 *)ours_ModelCurrentObject + 0x30;
    unsigned int shiftRed = ours_FallbackColorShift(objectColor[0]);
    unsigned int shiftGreen = ours_FallbackColorShift(objectColor[1]);
    unsigned int shiftBlue = ours_FallbackColorShift(objectColor[2]);
    uint32 i;
    for (i = 0; i < count; ++i)
    {
        // Measured channel mapping: object +0x30/31/32 scales TL diffuse R/G/B
        // at vertex +0x12/+0x11/+0x10; diffuse alpha is unchanged.
        vertices[i].rgb.r = (uint8)(vertices[i].rgb.r >> shiftRed);
        vertices[i].rgb.g = (uint8)(vertices[i].rgb.g >> shiftGreen);
        vertices[i].rgb.b = (uint8)(vertices[i].rgb.b >> shiftBlue);
    }
}

static void ours_DrawFallbackPrimitive(TLVertex *vertices, uint32 count)
{
    g_pD3DDevice->DrawPrimitive((D3DPRIMITIVETYPE)4, (DWORD)0x1c4,
                                vertices, count, (DWORD)0x1c);
}

static void ours_DrawFallbackPasses(TLVertex *vertices, uint32 count,
                                    uint32 modeHint)
{
    if (!count)
        return;

    g_nModelTrisDrawn += (int)(count / 3);
    ours_DrawFallbackPrimitive(vertices, count);

    if (modeHint)
    {
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x15, 1);
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1b, 1);
        if (g_CV_FogEnable)
            g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1c, 0);
        ours_DrawFallbackPrimitive(vertices, count);
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x15, 4);
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1b, 0);
        if (g_CV_FogEnable)
            g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1c, 1);
    }
    else if (ours_ModelOpaquePath)
    {
        ours_ShiftFallbackDiffuse(vertices, count);
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1b, 1);
        ours_DrawFallbackPrimitive(vertices, count);
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1b, 0);
    }
}

static void ours_CopyFallbackCameraVertex(TLVertex *dest, TLVertex *source,
                                          OursMeshUVCallback cameraUV,
                                          OursMeshCompletionCallback complete,
                                          float *uvPair)
{
    dest->m_Vec = source->m_Vec;
    dest->color = source->color;
    cameraUV(dest, source, uvPair);
    complete(dest, source);
}

static void ours_MakeFallbackProjectedVertex(TLVertex *dest, TLVertex *source,
                                             OursMeshUVCallback projectedUV,
                                             OursMeshCompletionCallback complete,
                                             float *uvPair)
{
    ours_ProjectFallbackVertex(dest, source);
    projectedUV(dest, source, uvPair);
    complete(dest, source);
}

static void ours_CopyFallbackVertexFields(TLVertex *dest, const TLVertex *source)
{
    // Preserve all copied vertex bytes, including the field whose initialization
    // is not visible on this native path; memcpy avoids assigning an
    // indeterminate C++ member value by name.
    memcpy(dest, source, sizeof(TLVertex));
}

// Logical ordinary-source adapter API. Native callback register usage is not
// exposed as a calling-convention claim. Formal 1 handles the projected path,
// formal 2 the camera-space clipping path. Either UV callback may copy a pair
// or source-vertex UVs as selected by the parent variant. Formal 3 is completion;
// formal 4 is observed unread.
void ours_ModelFallback_026d0(uint32 modeHint,
                              OursMeshUVCallback projectedUV,
                              OursMeshUVCallback cameraUV,
                              OursMeshCompletionCallback complete,
                              void *unusedScratch)
{
    TLVertex batch[1500];                 // native live TL list is 0xbb80 bytes
    uint8 *modelBytes = (uint8 *)ours_ModelCurrentData;
    uint32 frame = ours_ModelFrame;
    uint32 remaining = *(uint32 *)(modelBytes + 0xa0) - frame * 2;
    OursFallbackFace *face = *(OursFallbackFace **)(modelBytes + 0xa4) + frame * 2;
    float *uv = (float *)(*(void **)(modelBytes + 0xa8)) + frame * 12;
    TLVertex **vertexMap = (TLVertex **)ours_ModelBuffer94B;
    uint32 streamCount = 0;

    (void)unusedScratch;

    while (remaining)
    {
        if ((signed char)ours_ModelNodeVisibility[face->visibilityIndex09])
        {
            TLVertex source[3];
            TLVertex *clippedVertices;
            TLVertex *clipOutput;
            uint32 clipPlanes;
            int vertexCount;
            int fullyClassified;
            unsigned int i;

            for (i = 0; i < 3; ++i)
            {
                TLVertex *input = vertexMap[face->vertex[i]];
                source[i].m_Vec = input->m_Vec;
                source[i].color = input->color;
                // The source leaves specular/rhw fields untouched here; their
                // semantics in this fallback's FVF remain unresolved.
            }

            fullyClassified = ours_ClassifyFallbackTriangle(source, &clipPlanes);
            if (fullyClassified && !clipPlanes && ours_FallbackFrontFacing(source))
            {
                for (i = 0; i < 3; ++i)
                    ours_MakeFallbackProjectedVertex(&batch[streamCount++],
                        vertexMap[face->vertex[i]], projectedUV, complete,
                        uv + i * 2);

                if (streamCount == 1500)
                {
                    ours_DrawFallbackPasses(batch, streamCount, modeHint);
                    streamCount = 0;
                }
            }
            else if (fullyClassified && clipPlanes)
            {
                // Rebuild three camera-space TL vertices, applying the second
                // callback before clipper interpolation just as at 0x345e.
                TLVertex *cameraTriangle = &batch[streamCount];
                clippedVertices = cameraTriangle;
                clipOutput = g_pClipVerts;
                vertexCount = 3;
                for (i = 0; i < 3; ++i)
                {
                    TLVertex *input = vertexMap[face->vertex[i]];
                    ours_CopyFallbackCameraVertex(&cameraTriangle[i], input,
                        cameraUV, complete, uv + i * 2);
                }

                if (ours_ClipFallbackTriangle(clippedVertices, vertexCount,
                                              clipOutput, clipPlanes)
                    && ours_FallbackFrontFacing(clippedVertices))
                {
                    uint32 fanCount = 0;
                    for (i = 0; i < (unsigned int)vertexCount; ++i)
                        ours_ProjectFallbackVertex(&clippedVertices[i],
                                                   &clippedVertices[i]);
                    for (i = 1; i + 1 < (unsigned int)vertexCount; ++i)
                    {
                        fanCount += 3;
                    }
                    if (streamCount + fanCount >= 1500)
                    {
                        ours_DrawFallbackPasses(batch, streamCount, modeHint);
                        streamCount = 0;
                    }
                    fanCount = 0;
                    for (i = 1; i + 1 < (unsigned int)vertexCount; ++i)
                    {
                        ours_CopyFallbackVertexFields(&batch[streamCount + fanCount++],
                                                      &clippedVertices[0]);
                        ours_CopyFallbackVertexFields(&batch[streamCount + fanCount++],
                                                      &clippedVertices[i]);
                        ours_CopyFallbackVertexFields(&batch[streamCount + fanCount++],
                                                      &clippedVertices[i + 1]);
                    }
                    streamCount += fanCount;
                }
            }
        }

        ++face;
        uv += 6;
        --remaining;
    }

    if (streamCount)
        ours_DrawFallbackPasses(batch, streamCount, modeHint);
}
