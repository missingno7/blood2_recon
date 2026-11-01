// OURS: SDK-only reconstructed vertex setup TU. The boundary is inferred from native plain stack calls
// at 0x10d30 and 0x1267c; the historical file boundary/name is not recovered.
// Native 0x10d60 directly projects vertices and does not invoke the later retail callbacks.
// Record views and the source algorithm are copied/adapted from d3d_model_core.cpp with their existing provenance.
#ifdef D3D_SDK242
#include "r_slots.h"
#include "3d_ops.h"
struct OursModelAnim;
struct OursAnimTracker;
struct OursModelData
{
    uint8 unknown00[0x90];
    uint32 count90;                      // +0x90; controls byte map allocation/init
    uint32 count94;                      // +0x94; controls 32-byte and 4-byte buffers
    uint8 unknown98[8];
    uint32 limitA0;                      // +0xa0; compared to selected frame * 2
    uint8 unknownA4[0x0c];
    uint32 limitB0;                      // +0xb0; clamps selected frame
    float fieldB4;                       // +0xb4
    float fieldB8;                       // +0xb8
    float fieldBC;                       // +0xbc
    uint8 unknownC0[8];
    void *arrayC8;                       // +0xc8; 0x40-byte records
    uint32 countCC;                      // +0xcc
    uint8 unknownD0[8];
    float fieldD8;                       // +0xd8; compared against frame phase
};
struct OursModelVertex
{
    float position[3];                 // +0x00
    float baseU, baseV;                 // +0x0c
    signed char normalX, normalY, normalZ; // +0x14
    uint8 vertexType;                   // +0x17
    WORD remapA, remapB;                 // +0x18, +0x1a; role unresolved
};
// OURS: measured integer normal record, copied from the model core.
struct OursModelNormal { int x,y,z; };

extern OursModelData *ours_ModelCurrentData;
extern OursAnimTracker *ours_ModelCurrentTracker;
extern int ours_ModelFrame;
extern void *ours_ModelBuffer94B;
extern void *ours_ModelNormalScratch[3];
extern void *ours_ModelBuffer94A;
extern DVector ours_ModelInverseLightColor;
extern DVector ours_ModelFrameLightColor;
extern uint8 ours_ModelFrameAlpha;
void ours_BlendFrameVertices_03f200(OursModelData *, OursModelAnim *, OursModelAnim *, uint32, uint32, float);
static void ours_TransformModelRecord(OursModelVertex *source, TLVertex *output, TLVertex *transformOutput,
                                      uint32 *palette)
{
    DMatrix *matrix = &((DMatrix *)ours_ModelCurrentData->arrayC8)[source->vertexType];
    transformOutput->rhw=MatVMul_H(&transformOutput->m_Vec, matrix, (DVector *)source->position);
    OursModelNormal *normal = (OursModelNormal *)ours_ModelNormalScratch[0] + (uint32)source->vertexType;
    int light = source->normalX * normal->x +
                  source->normalY * normal->y +
                  source->normalZ * normal->z;
    output->color = palette[(light + 0x20000) >> 14];
    float u = source->baseU, v = source->baseV;
    output->tu = u;
    output->tv = v;
}

// SIBLING_GUIDED: Shogo Mac r_SetupVertexLists (0x8124) confirms separate reverse-loop
// transform and colour cursors. Binary-guided offsets and names otherwise remain OURS.
// OURS: native pointer walks and per-channel palette writes at B2 0x10e70.
// The 32-entry local palette extent is inferred from native frame offsets; only 16 entries are filled.
void ours_ModelHookDispatch(void *beginValue, void *transformValue, void *uvValue)
{
    uint8 *tracker = (uint8 *)ours_ModelCurrentTracker;
    ours_BlendFrameVertices_03f200(ours_ModelCurrentData,
        *(OursModelAnim **)(tracker + 0x20), *(OursModelAnim **)(tracker + 0x30),
        *(uint32 *)(tracker + 0x2c), *(uint32 *)(tracker + 0x3c),
        *(float *)(tracker + 0x40));

    uint8 *model = (uint8 *)ours_ModelCurrentData;
    OursModelVertex *vertices = *(OursModelVertex **)(model + 0x98);
    uint32 start = (*(WORD **)(model + 0xc4))[ours_ModelFrame];
    uint32 vertexCount = *(uint32 *)(model + 0x9c);
    uint32 i;
    OursModelVertex *end = vertices + vertexCount;
    OursModelVertex *first = vertices + start;
    uint32 *remap = (uint32 *)ours_ModelBuffer94B;
    uint32 *pEnd = remap + vertexCount;
    DVector delta, color;
    VEC_COPY(color, ours_ModelFrameLightColor);
    VEC_MULSCALAR(delta, ours_ModelInverseLightColor, 0.0625f);
    uint32 palette[32];
    TLRGB *pColor = (TLRGB *)palette;
    for(i=16; i; --i)
    {
        pColor->r = (uint8)RoundFloatToInt(color.x);
        pColor->g = (uint8)RoundFloatToInt(color.y);
        pColor->b = (uint8)RoundFloatToInt(color.z);
        pColor->a = ours_ModelFrameAlpha;
        VEC_ADD(color, color, delta);
        ++pColor;
    }
    OursModelVertex *source;
    uint32 *pRemap = (uint32 *)ours_ModelBuffer94B + start;
    TLVertex *out = (TLVertex *)ours_ModelBuffer94A;
    for(source = first; source < end; ++source)
    {
        *pRemap++ = (uint32)out;
        ours_TransformModelRecord(source, out, out, palette);
        ++out;
    }
    uint32 count = *(uint32 *)((uint8 *)ours_ModelCurrentData + 0x9c);
    out = (TLVertex *)ours_ModelBuffer94A + (count - start);
    uint32 *mapEnd = pEnd + ours_ModelFrame;
    for(pRemap = pEnd; pRemap < mapEnd; ++pRemap)
        *pRemap = (uint32)out++;

    // BINARY_GUIDED: form the transform cursor before the colour cursor; frame is the index base operand.
    TLVertex *transformOutput = (TLVertex *)ours_ModelBuffer94A + (ours_ModelFrame + *(uint32 *)((uint8 *)ours_ModelCurrentData + 0x9c) - 1 - start);
    out = transformOutput;
    source = end + ours_ModelFrame - 1;
    pRemap = pEnd + ours_ModelFrame - 1;
    for(; source >= end; --source)
    {
        if(*pRemap == (uint32)out)
            ours_TransformModelRecord(source, out, transformOutput, palette);
        remap[source->remapA] = *pRemap;
        remap[source->remapB] = *pRemap;
        --out;
        --transformOutput;
        --pRemap;
    }
}


#endif
