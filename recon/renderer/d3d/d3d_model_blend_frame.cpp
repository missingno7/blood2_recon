// Blood II reconstruction -- d3d.ren model frame-vertex blend: B2 0x3f200 (364 bytes), SDK 24.2a 0x34d30
// (ICL -O1 -Qip). Its own native unit: the model draw unit (d3d_model_core.cpp) calls it with a plain stack call from
// ours_ModelHookDispatch (B2 0x10e70) and it has no -Qip register entry; it moved out of d3d_model_core.cpp when that
// file became the whole 0x10630..0x12c01 unit. The file name and all labels are ours.
#include "r_slots.h"

struct OursModelData;
struct OursModelAnim;
struct OursModelVertex
{
    float position[3];                 // +0x00
    float baseU, baseV;                 // +0x0c
    signed char normalX, normalY, normalZ; // +0x14
    uint8 vertexType;                   // +0x17
    WORD remapA, remapB;                 // +0x18, +0x1a; role unresolved
};
// OURS view of the model record's vertex array (+0x98): the typed member access gives native's base+index store
// addressing; the byte-offset cast form did not.
struct OursModelVertexTable { uint8 m_Unknown00[0x98]; OursModelVertex *m_pVertices; };
typedef char OursAssert_ModelVertexSize[(sizeof(OursModelVertex) == 0x1c) ? 1 : -1];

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
    uint32 node, nPoints;
    int q14;
    int packed[3];
    uint8 *frameInfoA, *frameInfoB, *packedA, *packedB;
    WORD *vertexMap;
    OursModelVertex *dst;

    for (node = 0; node < *(uint32 *)(modelBytes + 0x8c); node++)
    {
        q14 = (int)(blend * 16384.0f);
        frameInfoA = *(uint8 **)(*(uint8 **)((uint8 *)animA + 0x14) + node * 4);
        frameInfoB = *(uint8 **)(*(uint8 **)((uint8 *)animB + 0x14) + node * 4);
        packedA = *(uint8 **)(frameInfoA + 8) + frameA * *(uint32 *)(*(uint8 **)frameInfoA + countOffset) * 3;
        nPoints = *(uint32 *)(*(uint8 **)frameInfoA + countOffset);
        vertexMap = *(WORD **)(*(uint8 **)frameInfoA + mapOffset);
        packedB = *(uint8 **)(frameInfoB + 8) + frameB * *(uint32 *)(*(uint8 **)frameInfoB + countOffset) * 3;
        while (nPoints--)
        {
            packed[0] = (packedA[0] << 14) + (packedB[0] - packedA[0]) * q14;
            packed[2] = (packedA[2] << 14) + (packedB[2] - packedA[2]) * q14;
            packed[1] = (packedA[1] << 14) + (packedB[1] - packedA[1]) * q14;
            dst = &((OursModelVertexTable *)model)->m_pVertices[*vertexMap];
            dst->position[0] = (float)packed[0] * (1.0f / 16384.0f);
            dst->position[1] = (float)packed[1] * (1.0f / 16384.0f);
            dst->position[2] = (float)packed[2] * (1.0f / 16384.0f);
            packedA += 3;
            packedB += 3;
            vertexMap++;
        }
    }
}
