// BINARY_GUIDED ordinary recovery source for Blood II d3d.ren 2.1.
// All non-released names and comments below are OURS. Function boundaries and
// byte offsets are measured in B2.0/B2.1; ordinary logical APIs are written-unproven, not native ABI claims.

#include <math.h>
#include <stddef.h>
#include "r_slots.h"
#include "3d_ops.h"
#include "matrix_ops.h"

struct MainWorld;
struct OursModelData;
struct OursModelAnim;
struct OursAnimTracker;
struct OursModelVertex
{
    float position[3];                 // +0x00
    float baseU, baseV;                 // +0x0c
    signed char normalX, normalY, normalZ; // +0x14
    uint8 vertexType;                   // +0x17
    WORD remapA, remapB;                 // +0x18, +0x1a; role unresolved
};
typedef char OursAssert_ModelVertexSize[(sizeof(OursModelVertex) == 0x1c) ? 1 : -1];

extern MainWorld *g_pMainWorld;
// CVar names/links/defaults measured in both tables; C++ owners are OURS.
int g_CV_EnvMapEnable, g_CV_EnvMapAll; // both defaults and initial BSS are zero.
extern int g_CV_CoolFog;                // B2 +0x52bec, verified by console-variable table.

extern OursModelData *ours_ModelCurrentData; // B2 +0x5241c.
extern OursAnimTracker *ours_ModelCurrentTracker; // B2 +0x52414.
extern uint32 ours_ModelFrame;               // B2 +0x52410.
extern void *ours_ModelBuffer94B;            // B2 +0x52374, dword lookup/remap table.
extern void *ours_ModelNormalScratch[3];      // B2 +0x52378, measured three-slot buffer array.
extern void *ours_ModelPoseBufferA;           // B2 +0x52384, 64-byte per-type matrix records.
extern void *ours_ModelBuffer94A;              // B2 +0x52394, output stream.
extern DVector ours_ModelInverseLightColor;   // B2 +0x52354.
extern DVector ours_ModelFrameLightColor;     // B2 +0x52360.
extern uint8 ours_ModelFrameAlpha;            // B2 +0x5236c.
extern float g_EnvUScale, g_EnvVScale;        // B2 +0x52530/+0x5252c.
extern float g_EnvUAdd, g_EnvVAdd;            // B2 +0x52538/+0x52534.

typedef void (*OursModelBeginCallback)(void);
typedef void (__fastcall *OursModelVertexCallback)(OursModelVertex *, TLVertex *);
typedef void (__fastcall *OursModelTransformCallback)(DVector *, TLVertex *, DMatrix *);

// BINARY_GUIDED B2 +0x12e60 (818 bytes). MainWorld +0x08 is FogTable:
// dims +0x08..+0x10, XY stride +0x14, minimum +0x18. Native assumes the table
// is present and valid; it writes only output[3]. Coordinates are ordered with
// Z contiguous, Y stride = dimX, X stride = dimX*dimY.
void ours_SampleModelFogAlpha(const float *position, uint8 *output)
{
    const uint8 *world;
    const uint8 *fog;
    const uint8 *data;
    int dimX;
    int xyStride;
    float dx, dy, dz;
    double gx, gy, gz;
    int ix, iy, iz;
    float fx, fy, fz;
    int base;
    float x00, x01, x10, x11, x20, x21, x30, x31;
    float y0, y1, y2, y3;
    float result;

    if (!g_CV_CoolFog)
    {
        output[3] = 0xff;
        return;
    }

    world = (const uint8 *)g_pMainWorld;
    fog = world + 0x08;
    data = *(const uint8 * const *)(fog + 0x00);
    dimX = *(const int *)(fog + 0x08);
    xyStride = *(const int *)(fog + 0x14);
    // Native stores each position-minus-minimum intermediate as float, then
    // multiplies by the single-precision 1/400 constant in the x87 register.
    dx = position[0] - *(const float *)(fog + 0x18);
    dy = position[1] - *(const float *)(fog + 0x1c);
    dz = position[2] - *(const float *)(fog + 0x20);
    gx = (double)dx * (double)0.0025f;
    gy = (double)dy * (double)0.0025f;
    gz = (double)dz * (double)0.0025f;

    // The binary truncates each coordinate for the integer table coordinate,
    // while its fraction helper is floor-based (including negative positions).
    ix = (int)gx;
    iy = (int)gy;
    iz = (int)gz;
    fx = (float)(gx - floor(gx));
    fy = (float)(gy - floor(gy));
    fz = (float)(gz - floor(gz));
    base = ix * xyStride + iy * dimX + iz;

    // Eight neighboring bytes; no edge clamp or table-null test is present in
    // the measured routine. Interpolation is Z, then Y, then X.
    x00 = (float)data[base];
    x01 = (float)data[base + 1];
    x10 = (float)data[base + dimX];
    x11 = (float)data[base + dimX + 1];
    x20 = (float)data[base + xyStride];
    x21 = (float)data[base + xyStride + 1];
    x30 = (float)data[base + xyStride + dimX];
    x31 = (float)data[base + xyStride + dimX + 1];
    y0 = x00 + (x01 - x00) * fz;
    y1 = x10 + (x11 - x10) * fz;
    y2 = x20 + (x21 - x20) * fz;
    y3 = x30 + (x31 - x30) * fz;
    y0 = y0 + (y1 - y0) * fy;
    y2 = y2 + (y3 - y2) * fy;
    result = y0 + (y2 - y0) * fx;

    // Native uses truncating FISTP here and stores the low byte, without clamp.
    output[3] = (uint8)(int)result;
}

// BINARY_GUIDED B2 +0x10de0 (139 bytes). Registers are logical input/source in
// ECX and output in EDX; only output UVs +0x18/+0x1c are written. The 64-byte
// table rows are measured; their original field names are unknown.
void __fastcall ours_ModelHookTarget_10de0(OursModelVertex *source, TLVertex *output)
{
    const float *row = (const float *)((const uint8 *)ours_ModelPoseBufferA +
                                       (uint32)source->vertexType * 0x40);
    float nx = (float)source->normalX;
    float ny = (float)source->normalY;
    float nz = (float)source->normalZ;
    output->tu = (nx * row[0] + ny * row[1] + nz * row[2]) * g_EnvUScale + g_EnvUAdd;
    output->tv = (nx * row[4] + ny * row[5] + nz * row[6]) * g_EnvVScale + g_EnvVAdd;
}

// BINARY_GUIDED B2 +0x3f200 (364 bytes). The animation frame records and their
// packed point buffers are represented by measured offsets, not guessed source
// types. Each record supplies a three-byte-per-node frame stride and a word map
// selecting the model vertex whose position is updated.
void ours_BlendFrameVertices_03f200(OursModelData *model, OursModelAnim *animA,
                                    OursModelAnim *animB, uint32 frameA,
                                    uint32 frameB, float blend)
{
#ifdef D3D_SDK242
    const unsigned mapOffset=0x28, countOffset=0x2c;
#else
    const unsigned mapOffset=0x20, countOffset=0x24;
#endif
    uint8 *modelBytes = (uint8 *)model;
    uint8 *a = (uint8 *)animA;
    uint8 *b = (uint8 *)animB;
    uint32 nodeCount = *(uint32 *)(modelBytes + 0x8c);
    OursModelVertex *vertices = *(OursModelVertex **)(modelBytes + 0x98);
    int q14;

    if (nodeCount == 0)
        return;

    // Native FISTP writes a signed 64-bit integer after setting x87 truncation;
    // the inner IMUL consumes its low DWORD as a signed integer.
    q14 = (int)(__int64)(blend * 16384.0f);
    for (uint32 node = 0; node < nodeCount; ++node)
    {
        uint8 *frameInfoA = *(uint8 **)(*(uint8 **)(a + 0x14) + node * 4);
        uint8 *frameInfoB = *(uint8 **)(*(uint8 **)(b + 0x14) + node * 4);
        uint8 *frameDataA = *(uint8 **)frameInfoA;
        uint8 *frameDataB = *(uint8 **)frameInfoB;
        uint32 pointCountA = *(uint32 *)(frameDataA + countOffset);
        uint32 pointCountB = *(uint32 *)(frameDataB + countOffset);
        uint8 *packedA = *(uint8 **)(frameInfoA + 8) + frameA * pointCountA * 3;
        uint8 *packedB = *(uint8 **)(frameInfoB + 8) + frameB * pointCountB * 3;
        WORD *vertexMapA = *(WORD **)(frameDataA + mapOffset);
        float inverseQ14 = 1.0f / 16384.0f;

        // The native inner count and vertex map come from animation A's node
        // record; paired B data is indexed in its own per-node frame stride.
        for (uint32 point = 0; point < pointCountA; ++point)
        {
            int packed[3];
            for (int axis = 0; axis < 3; ++axis)
            {
                int aValue = packedA[axis];
                int bValue = packedB[axis];
                packed[axis] = (aValue << 14) + (bValue - aValue) * q14;
            }
            OursModelVertex *dst = vertices + vertexMapA[point];
            dst->position[0] = (float)packed[0] * inverseQ14;
            dst->position[1] = (float)packed[1] * inverseQ14;
            dst->position[2] = (float)packed[2] * inverseQ14;
            packedA += 3;
            packedB += 3;
        }
    }
}

static uint32 ours_PaletteColor(float b, float g, float r, uint8 a)
{
    uint32 bi = (uint32)RoundFloatToInt(b);
    uint32 gi = (uint32)RoundFloatToInt(g);
    uint32 ri = (uint32)RoundFloatToInt(r);
    return (bi & 0xff) | ((gi & 0xff) << 8) | ((ri & 0xff) << 16) |
           ((uint32)a << 24);
}

static void ours_TransformModelRecord(OursModelVertex *source, TLVertex *output,
                                      OursModelTransformCallback transform,
                                      OursModelVertexCallback vertexCallback,
                                      uint32 *palette)
{
    uint8 *modelBytes = (uint8 *)ours_ModelCurrentData;
    DMatrix *matrix = (DMatrix *)(*(uint8 **)(modelBytes + 0xc8) +
                                 (uint32)source->vertexType * 0x40);
    int *normal = (int *)ours_ModelNormalScratch[0] + (uint32)source->vertexType * 3;
    int light = source->normalX * normal[0] +
                  source->normalY * normal[1] +
                  source->normalZ * normal[2];
    int paletteIndex = (light + 0x20000) >> 14;

    transform((DVector *)source->position, output, matrix);
    output->color = palette[paletteIndex];
    output->tu = source->baseU;
    output->tv = source->baseV;
    vertexCallback(source, output);
}

// BINARY_GUIDED B2 +0x10e7c (915 bytes). The model's final two per-vertex
// words feed a measured remap table; their semantic names remain unknown.
// Callback order follows native EAX, EDX, ECX: begin, transform, per-vertex UV.
void ours_ModelHookDispatch(void *beginValue, void *transformValue, void *uvValue)
{
    uint8 *tracker = (uint8 *)ours_ModelCurrentTracker;
    OursModelData *currentData = ours_ModelCurrentData;
    OursModelBeginCallback begin = (OursModelBeginCallback)beginValue;
    OursModelTransformCallback transform = (OursModelTransformCallback)transformValue;
    OursModelVertexCallback vertexCallback = (OursModelVertexCallback)uvValue;
    uint8 *model;
    OursModelVertex *vertices;
    uint32 vertexCount;
    WORD *frameStarts;
    uint32 start;
    uint32 extensionCount;
    uint32 *remap;
    TLVertex *out;
    uint32 palette[16];
    uint32 i, n;
    float b, g, r, db, dg, dr;

    // Native updates the packed pose stream before palette preparation.
    ours_BlendFrameVertices_03f200(currentData,
        *(OursModelAnim **)(tracker + 0x20), *(OursModelAnim **)(tracker + 0x30),
        *(uint32 *)(tracker + 0x2c), *(uint32 *)(tracker + 0x3c),
        *(float *)(tracker + 0x40));

    model = (uint8 *)currentData;
    vertices = *(OursModelVertex **)(model + 0x98);
    vertexCount = *(uint32 *)(model + 0x9c);
    frameStarts = *(WORD **)(model + 0xc4);
    start = frameStarts[ours_ModelFrame];
    extensionCount = ours_ModelFrame;
    remap = (uint32 *)ours_ModelBuffer94B;
    out = (TLVertex *)ours_ModelBuffer94A;
    b = (float)ours_ModelFrameLightColor.z;
    g = (float)ours_ModelFrameLightColor.y;
    r = (float)ours_ModelFrameLightColor.x;
    db = (float)ours_ModelInverseLightColor.z * 0.0625f;
    dg = (float)ours_ModelInverseLightColor.y * 0.0625f;
    dr = (float)ours_ModelInverseLightColor.x * 0.0625f;

    for (i = 0; i < 16; ++i)
    {
        palette[i] = ours_PaletteColor(b, g, r, ours_ModelFrameAlpha);
        b += db;
        g += dg;
        r += dr;
    }

    begin();

    for (i = start; i < vertexCount; ++i)
    {
        OursModelVertex *source = vertices + i;
        remap[i] = (uint32)out;
        ours_TransformModelRecord(source, out, transform, vertexCallback, palette);
        ++out;
    }

    // Native reserves an appended per-frame tail, then walks it backwards.
    // Entries overwritten by a previous remap are skipped by the equality test.
    TLVertex *tail = out;
    for (i = 0; i < extensionCount; ++i)
        remap[vertexCount + i] = (uint32)(tail + i);
    for (n = extensionCount; n != 0; --n)
    {
        uint32 i = n - 1;
        OursModelVertex *source = vertices + vertexCount + i;
        TLVertex *dest = (TLVertex *)remap[vertexCount + i];
        if (dest == tail + i)
            ours_TransformModelRecord(source, dest, transform, vertexCallback, palette);
        remap[source->remapA] = (uint32)dest;
        remap[source->remapB] = (uint32)dest;
    }
}
