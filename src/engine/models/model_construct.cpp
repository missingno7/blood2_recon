// Evidence: read-only B2.1 model bodies, Shogo symbols and measured offsets.
// Section-scan ancestry: AVP2-Reconstructed src/model/model_load.cpp (pinned in provenance.json).
// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// BINARY_GUIDED from Blood II 2.1: Server.dll 0x145a5,
// Client.exe 0x37190.
// Original TU: model*.cpp; exact filename uncertain. Storage helpers have no source seed.
// Shogo Linux sibling symbol calls the Server function Model::Model() (medium confidence).
// OURS: function, struct, field names and field types below are descriptive guesses where noted;
// only byte offsets, stored values, allocation size and calls are directly observed.
// OURS: proposed model_construct.cpp / model_ops.cpp boundary at model_MakeTransforms.
// Server InternalLoad and Construct share constants 0x4257c and 0x42580.
// Client GenerateGeometry compares against zero at RVA 0x7faec. Both transform
// bodies compare against a distinct zero at 0x7fb0c. Header scope, file names and
// includes remain uncertain. Reconstructed names and comments are OURS.
#include <string.h>
#include "bdefs.h"
#include "de_memory.h"
#include "dstream.h"
#include "server_de.h"
#include "impl_common.h"
#include <stdlib.h>
#include <string.h>
#include "bdefs.h"
#include "model_ops.h"

struct Model_t;
struct ModelAnim_t;

#include "model_views_lt1.h"

static void model_GenerateGeometry(Model *pModel, unsigned long animationIndex,
                            unsigned long frameIndex)
{
    ModelLoadAnimationView *animation =
        (ModelLoadAnimationView *)((ModelGeometryTablesViewOURS *)pModel)->m_pAnimations + animationIndex;
    OursGeometryKeyBounds2c *key =
        (OursGeometryKeyBounds2c *)animation->m_pKeyFrames + frameIndex;
    model_MakeTransforms(pModel, animation, animation,
                         frameIndex, frameIndex, 0.0f, (DMatrix *)((ModelGeometryTablesViewOURS *)pModel)->m_pMatrices);

    float *coords = (float *)((ModelGeometryTablesViewOURS *)pModel)->ours_triangleWorkac;
    OursModelFace10 *face = (OursModelFace10 *)((ModelGeometryTablesViewOURS *)pModel)->ours_triangleIndicesa4;
    OursModelFace10 *endFace = face + ((ModelGeometryTablesViewOURS *)pModel)->m_TriangleCount;
    DVector points[3];
    unsigned long corner;
    // OURS: debug 0x2f12d keeps points/cross/edge temporaries as function-scope DVector locals and
    // computes cross.z through VEC_CROSS; positiveArea is cross.z > 0 (native Server/Client area order).
    DVector cross, edge1, edge2;
    for (; face < endFace; ++face) {
        for (corner = 0; corner < 3; ++corner) {
            OursModelVertex28 *vertex =
                (OursModelVertex28 *)((ModelGeometryTablesViewOURS *)pModel)->ours_vertexRecords98 + face->m_VertexIndices[corner];
            // Native Server calls the released MatVMul at RVA0x7caf. Client
            // expands the same API. The matrix selector is byte +0x17.
            MatVMul(&points[corner],
                (DMatrix *)((ModelGeometryTablesViewOURS *)pModel)->m_pMatrices + vertex->ours_payload14[3],
                (DVector *)vertex->ours_positionOrVector00);
        }
        VEC_SUB(edge1, points[2], points[0]);
        VEC_SUB(edge2, points[1], points[0]);
        VEC_CROSS(cross, edge1, edge2);
        int positiveArea = cross.z > 0.0f;
        for (corner = 0; corner < 3; ++corner) {
            float u = (points[corner].x - key->m_MinBounds.x) /
                      (key->m_MaxBounds.x - key->m_MinBounds.x);
            float v = (points[corner].y - key->m_MinBounds.y) /
                      (key->m_MaxBounds.y - key->m_MinBounds.y);
            u *= 0.5f;
            if (!positiveArea) u += 0.5f;
            // Native FTOL result is consumed as one unsigned byte (movzx al),
            // then converted back to float; it is not a manually masked DWORD.
            coords[0] = (float)(BYTE)(u * 255.0f);
            coords[1] = (float)(BYTE)(v * 255.0f);
            coords += 2;
        }
    }
}

// OURS name for the void helper at Client.exe 0x36960 / Server.dll 0x13ed2.
static void model_LoadGeometry(Model *pModel, DStream *pStream)
{
    OursModelGeometryView *pView = (OursModelGeometryView *)pModel;
    unsigned long i, j, bytes;
    OursModelFace10 *pFace;
    OursModelVertex28 *pVertex;
    float *coords;

    pStream->Read(&pView->ours_offsetCountb0, 4);
    bytes = pView->ours_offsetCountb0 * 2 + 2;
    pView->ours_frameOffsetsc4 = (WORD *)dalloc(bytes);
    pView->m_AllocatedBytes += bytes;
    pStream->Read(pView->ours_frameOffsetsc4, bytes);

    pStream->Read(&pView->m_TriangleCount, 4);
    pView->m_pFaces = (OursModelFace10 *)dalloc(pView->m_TriangleCount * 10);
    pView->m_AllocatedBytes += pView->m_TriangleCount * 10;
    pView->m_pFaceUVs = (float *)dalloc(pView->m_TriangleCount * 24);
    pFace = pView->m_pFaces;
    coords = pView->m_pFaceUVs;
    for (i = 0; i < pView->m_TriangleCount; ++i) {
        // Advance the face and UV cursors in stream order.
        for (j = 0; j < 3; ++j) {
            pStream->Read(&coords[0], 4);
            pStream->Read(&coords[1], 4);
            coords[0] = DCLAMP(coords[0], 0.0001f, 0.9999f);
            coords[1] = DCLAMP(coords[1], 0.0001f, 0.9999f);
            coords += 2;
        }
        pStream->Read(&pFace->m_VertexIndices[0], 2);
        pStream->Read(&pFace->m_VertexIndices[1], 2);
        pStream->Read(&pFace->m_VertexIndices[2], 2);
        pStream->Read(&pFace->ours_unknown06[0], 1);
        pStream->Read(&pFace->ours_unknown06[1], 1);
        pStream->Read(&pFace->ours_unknown06[2], 1);
        ++pFace;
    }

    pStream->Read(&pView->m_VertexCount, 4);
    pStream->Read(&pView->ours_relatedCount9c, 4);
    pView->m_pVertices = (OursModelVertex28 *)dalloc(pView->m_VertexCount * 0x1c);
    pView->m_AllocatedBytes += pView->m_VertexCount * 0x1c;
    pVertex = pView->m_pVertices;
    for (i = 0; i < pView->m_VertexCount; ++i) {
        pStream->Read(pVertex->ours_positionOrVector00, 12);
        pStream->Read(&pVertex->ours_payload14[0], 1);
        pStream->Read(&pVertex->ours_payload14[1], 1);
        pStream->Read(&pVertex->ours_payload14[2], 1);
        pStream->Read(&pVertex->ours_payload14[3], 1);
        pStream->Read(&pVertex->ours_payload18, 2);
        pStream->Read(&pVertex->ours_payload1a, 2);
        ++pVertex;
    }

    unsigned long triangleCount = pView->m_TriangleCount;
    pFace = pView->m_pFaces;
    for (i = 0; i < triangleCount; ++i) {
        pFace->ours_nodeSelector09 =
            pView->m_pVertices[pFace->m_VertexIndices[0]].ours_payload14[3];
        ++pFace;
    }
}

// OURS name for the void recursive record helper at Client.exe 0x36c30 /
// Server.dll 0x1415e. It makes no allocation/error checks; the outer Model
// wrapper observes DStream errors only after the complete InternalLoad path.
static void model_LoadNode(Model *pModel, OursModelNode38 *pNode, DStream *pStream)
{
    char name[0x1f4];
    unsigned long childBytes;
    OursModelNodeOwnerView *pOwner = (OursModelNodeOwnerView *)pModel;
    unsigned long i;

    pStream->Read(&pNode->ours_data04[0], 0x0c);
    pStream->Read(&pNode->ours_data10[0], 0x0c);
    pStream->ReadString(name, sizeof(name));
    pNode->m_pName = model_AddToStringList(pModel, name);
    pStream->Read(&pNode->m_NodeIndex, 2);
    pStream->Read(&pNode->m_Flags, 1);
    pStream->Read(&pNode->ours_wordCount24, 4);
    pNode->ours_wordArray20 = (WORD *)dalloc(pNode->ours_wordCount24 * 2);
    pStream->Read(pNode->ours_wordArray20, pNode->ours_wordCount24 * 2);
    pStream->Read(&pNode->m_ChildCount, 4);

    childBytes = pNode->m_ChildCount * 0x38;
    pNode->m_pChildren = (OursModelNode38 *)dalloc(childBytes);
    pOwner->m_AllocatedBytes += childBytes;
    memset(pNode->m_pChildren, 0, childBytes);
    for (i = 0; i < pNode->m_ChildCount; ++i)
        model_LoadNode(pModel, &pNode->m_pChildren[i], pStream);
}

static void model_LoadAnimNode_36f60(Model *pModel,
                                     ModelLoadAnimationView *pAnimation,
                                     AnimNodeAnimationView *pNode,
                                     AnimNodeAnimationView *pParent,
                                     ModelNodeAnimationView *pModelNode,
                                     DStream *pStream)
{
    unsigned long i, size;
    ModelLoadView *modelView = (ModelLoadView *)pModel;

    pNode->m_pAnimation = pAnimation;
    pNode->m_pModelNode = pModelNode;
    pNode->m_pParent = pParent;

    // Native order (both images): key records first, then the vertex block (3 bytes per vertex
    // per key), then the two vectors. DStream results are ignored.
    pNode->ours_keyData28 = dalloc(pAnimation->m_KeyCount * 0x1c);
    for (i = 0; i < pAnimation->m_KeyCount; ++i)
        pStream->Read((char *)pNode->ours_keyData28 + i * 0x1c, 0x1c);

    size = pNode->m_pModelNode->ours_word24 * pNode->m_pAnimation->m_KeyCount * 3;
    pNode->ours_vertexData08 = dalloc(size);
    pStream->Read(pNode->ours_vertexData08, size);
    pStream->Read(pNode->ours_vector10, 12);
    pStream->Read(pNode->ours_vector1c, 12);

    modelView->m_AnimationMemory += 0x34;
    modelView->m_AnimationMemory += pAnimation->m_KeyCount * 0x1c + size;

    if (pModelNode->m_ChildCount) {
        pNode->m_pChildren = (AnimNodeAnimationView *)dalloc(pModelNode->m_ChildCount * 0x34);
        memset(pNode->m_pChildren, 0, pModelNode->m_ChildCount * 0x34);
        for (i = 0; i < pModelNode->m_ChildCount; ++i) {
            model_LoadAnimNode_36f60(pModel, pAnimation,
                (AnimNodeAnimationView *)((char *)pNode->m_pChildren + i * 0x34),
                pNode,
                (ModelNodeAnimationView *)((char *)pModelNode->m_pChildren + i * 0x38),
                pStream);
        }
    }
}

// Client.exe 0x36d60, called as (Model*, ModelAnim*, DStream*).
// No return/failure branch exists here; the outer loader checks ErrorStatus.
static void model_LoadAnimation(Model *pModel, void *pRecord, DStream *pStream)
{
    char name[0x1f5];
    unsigned long i, keyBytes;
    ModelLoadView *modelView = (ModelLoadView *)pModel;
    ModelLoadAnimationView *animation = (ModelLoadAnimationView *)pRecord;
    ModelAnimKeyFrameView *keys;

    pStream->ReadString(name, sizeof(name));
    animation->m_pName = model_AddToStringList(pModel, name);
    pStream->Read(&animation->ours_unknown04, 4);
    pStream->Read(&animation->m_MinBounds, 12);
    pStream->Read(&animation->m_MaxBounds, 12);

    // Shogo22beta /Od loader independently exposes this branch-owned VEC_MAG
    // source form: comparison, then separate magnitude and store on each path.
    if (VEC_MAGSQR(animation->m_MinBounds) > VEC_MAGSQR(animation->m_MaxBounds))
        animation->m_Radius = VEC_MAG(animation->m_MinBounds);
    else
        animation->m_Radius = VEC_MAG(animation->m_MaxBounds);

    pStream->Read(&animation->m_KeyCount, 4);
    keyBytes = animation->m_KeyCount * 0x2c;
    animation->m_pKeyFrames = (ModelAnimKeyFrameView *)dalloc(keyBytes);
    modelView->m_AnimationMemory += keyBytes;
    for (i = 0; i < animation->m_KeyCount; ++i) {
        // OURS: key address read through the pRecord parameter (not the local animation);
        // measured operand order for Server.dll 0x1424d and Client.exe 0x36d60.
        keys = &((ModelLoadAnimationView *)pRecord)->m_pKeyFrames[i];
        pStream->Read(&keys->m_Time, 4);
        pStream->Read(&keys->m_MinBounds, 12);
        pStream->Read(&keys->m_MaxBounds, 12);
        pStream->ReadString(name, sizeof(name));
        keys->m_pString = model_AddToStringList(pModel, name);
        keys->ours_type20 = 0;
        // Native code leaves +21..+2b as returned by dalloc.
    }

    if (animation->m_KeyCount) {
        // Native B2 selects the farther signed extent of the first key per
        // component. Shogo names its three-vector API model_GetDimsFromBounding.
        keys = animation->m_pKeyFrames;
        animation->m_Dimensions.x = DMAX(-keys->m_MinBounds.x, keys->m_MaxBounds.x);
        animation->m_Dimensions.y = DMAX(-keys->m_MinBounds.y, keys->m_MaxBounds.y);
        animation->m_Dimensions.z = DMAX(-keys->m_MinBounds.z, keys->m_MaxBounds.z);
    }

    // The native root call uses Model+0x48 and the embedded AnimNode at +0x40;
    // null parent is stored at AnimNode+0x2c. The first helper parameter is
    // the owning Model and is also passed unchanged by this source rendition.
    model_LoadAnimNode_36f60(pModel, animation,
        (AnimNodeAnimationView *)((ModelLoadAnimationView *)pRecord)->ours_root40, 0,
        (ModelNodeAnimationView *)((ModelLoadView *)pModel)->m_RootNode, pStream);
}

// OURS: Shogo model_SeekToSection identity is medium confidence. The scan
// shape is back-evolved from AVP2 FindSection and the released DStream API.
static int model_SeekToSection(DStream *stream, char *sectionName)
{
    char name[256];
    unsigned long nextSection;
    stream->SeekTo(0);
    for (;;) {
        stream->ReadString(name, sizeof(name));
        *stream >> nextSection;
        if (strcmp(sectionName, name) == 0)
            return 1;
        if (nextSection == 0xffffffffUL)
            break;
        stream->SeekTo(nextSection);
    }
    return 0;
}

// OURS: postprocesses the model's 0x1c-byte vertex records for Client.exe
// 0x36070. It copies three 8-byte source pairs per 10-byte triangle row into
// vertex offsets +0x0c/+0x10, then resolves the remaining records through the
// two 16-bit indices at each record's +0x18/+0x1a. Field meanings stay local.
void model_FinishGeometry(Model *pModel)
{
    OursModelGeometryView *pView = (OursModelGeometryView *)pModel;
    unsigned long i, j;
    float *coords = pView->m_pFaceUVs;

    // BINARY_GUIDED: each store indexes the owner again. Native Server+Client
    // both reload the vertex base and face index between the two stores.
    for (i = 0; i < pView->m_TriangleCount; ++i) {
        // OURS: face index base read through the pModel parameter; measured for Server.dll
        // 0x13800 and Client.exe 0x36070.
        WORD *indices = ((OursModelGeometryView *)pModel)->m_pFaces[i].m_VertexIndices;
        for (j = 0; j < 3; ++j) {
            pView->m_pVertices[*indices].ours_u0c = coords[0];
            pView->m_pVertices[*indices].ours_v10 = coords[1];
            // OURS: coordinate advance is emitted before the index advance in native Client.exe 0x36070.
            coords += 2;
            ++indices;
        }
    }

    for (i = pView->ours_relatedCount9c; i < pView->m_VertexCount; ++i) {
        pView->m_pVertices[i].ours_u0c =
            pView->m_pVertices[pView->m_pVertices[i].ours_payload18].ours_u0c;
        pView->m_pVertices[i].ours_v10 =
            pView->m_pVertices[pView->m_pVertices[i].ours_payload18].ours_v10;
    }
}

// OURS: forward declarations of this TU's own extern functions called before their definition.
void model_BuildAllNodeArray(Model *pModel);
void model_BuildFlaggedNodeArray(ModelFlaggedNodeOwnerView *owner);
void model_BuildNodePointerArray(ModelNodeArrayCountView *pCountOwner, ModelNodeArrayOwnerView *pOwner);
void model_BuildAnimNodeTable(ModelAnimNodeOwnerView *model, ModelAnimNodeTableView *animation);
void model_ResizeAnimArrayStorage(ModelAnimArrayStorageView *p);

// Shogo-supported native name/signature. Header magic/sections come from the
// Blood II v6 stream; AVP2 v9-v12 provides ancestry only, not format substitution.
static int model_InternalLoad(Model *pModel, DStream *pStream)
{
    char header[100], command[500];
    unsigned long i;
    unsigned short triangleIndex;
    // Server.dll 0x13906; Client.exe 0x361e0. Keep field accesses through the model parameter.
    if (!model_SeekToSection(pStream, "Header")) return 0;
    pStream->ReadString(header, sizeof(header));
    if (strcmp(header, "MonolithExport Model File v6")) return 0;
    pStream->ReadString(command, sizeof(command));
    ((ModelLoadView *)pModel)->m_pCommandString = model_AddToStringList(pModel, command);
    model_ParseCommandString(pModel);
    if (!model_SeekToSection(pStream, "Geometry")) return 0;
    pStream->Read(&((ModelLoadView *)pModel)->m_MinBounds, 12);
    pStream->Read(&((ModelLoadView *)pModel)->m_MaxBounds, 12);
    model_LoadGeometry(pModel, pStream);
    if (!model_SeekToSection(pStream, "Nodes")) return 0;
    model_LoadNode(pModel, (OursModelNode38 *)((ModelLoadView *)pModel)->m_RootNode, pStream);
    model_BuildAllNodeArray(pModel);
    model_BuildFlaggedNodeArray((ModelFlaggedNodeOwnerView *)pModel);
    model_ResizeAnimArrayStorage((ModelAnimArrayStorageView *)pModel);
    if (!model_SeekToSection(pStream, "Animation")) return 0;
    *pStream >> ((ModelLoadView *)pModel)->m_AnimationCount;
    // Native owner reads occur again after each allocator or loader call.
    // These calls can change the record pointer/count; no cached-size contract
    // has been established for the original API.
    ((ModelLoadView *)pModel)->m_pAnimations = (ModelLoadAnimationView *)dalloc(
        ((ModelLoadView *)pModel)->m_AnimationCount * sizeof(ModelLoadAnimationView));
    memset(((ModelLoadView *)pModel)->m_pAnimations, 0,
        ((ModelLoadView *)pModel)->m_AnimationCount * sizeof(ModelLoadAnimationView));
    ((ModelLoadView *)pModel)->m_AnimationMemory +=
        ((ModelLoadView *)pModel)->m_AnimationCount * sizeof(ModelLoadAnimationView);
    for (i=0; i < ((ModelLoadView *)pModel)->m_AnimationCount; ++i) {
        model_LoadAnimation(pModel, &((ModelLoadView *)pModel)->m_pAnimations[i], pStream);
        model_BuildNodePointerArray((ModelNodeArrayCountView *)pModel,
            (ModelNodeArrayOwnerView *)&((ModelLoadView *)pModel)->m_pAnimations[i]);
        model_BuildAnimNodeTable((ModelAnimNodeOwnerView *)pModel,
            (ModelAnimNodeTableView *)&((ModelLoadView *)pModel)->m_pAnimations[i]);
    }
    ((ModelLoadView *)pModel)->ours_workac = dalloc(((ModelLoadView *)pModel)->m_TriangleCount * 24);
    ((ModelLoadView *)pModel)->m_GeometryMemory += ((ModelLoadView *)pModel)->m_TriangleCount * 24;
    model_GenerateGeometry(pModel, 0, 0);
    // The original native loader stores x, y, then z. Use the released
    // LT1 vector initialization API rather than a reconstructed assignment chain.
    VEC_SET(((ModelLoadView *)pModel)->m_MinBounds, 200.0f, 200.0f, 200.0f);
    VEC_NEGATE(((ModelLoadView *)pModel)->m_MaxBounds, ((ModelLoadView *)pModel)->m_MinBounds);
    for (i=0; i < ((ModelLoadView *)pModel)->m_AnimationCount; ++i) {
        // Original /Od loader accesses the owner array afresh for each bound
        // component. The genuine released macros express that source API.
        VEC_MIN(((ModelLoadView *)pModel)->m_MinBounds, ((ModelLoadView *)pModel)->m_MinBounds, ((ModelLoadView *)pModel)->m_pAnimations[i].m_MinBounds);
        VEC_MAX(((ModelLoadView *)pModel)->m_MaxBounds, ((ModelLoadView *)pModel)->m_MaxBounds, ((ModelLoadView *)pModel)->m_pAnimations[i].m_MaxBounds);
    }
    if (VEC_MAGSQR(((ModelLoadView *)pModel)->m_MinBounds) > VEC_MAGSQR(((ModelLoadView *)pModel)->m_MaxBounds))
        ((ModelLoadView *)pModel)->m_Radius = VEC_MAG(((ModelLoadView *)pModel)->m_MinBounds);
    else
        ((ModelLoadView *)pModel)->m_Radius = VEC_MAG(((ModelLoadView *)pModel)->m_MaxBounds);
    if (model_SeekToSection(pStream, "AnimDims")) {
        for (i=0; i < ((ModelLoadView *)pModel)->m_AnimationCount; ++i)
            pStream->Read(&((ModelLoadView *)pModel)->m_pAnimations[i].m_Dimensions, 12);
    }
    if (model_SeekToSection(pStream, "TriStrips")) {
        *pStream >> ((ModelLoadView *)pModel)->ours_stripIndexCounte8;
        ((ModelLoadView *)pModel)->ours_stripse4 = (unsigned short *)dalloc(((ModelLoadView *)pModel)->ours_stripIndexCounte8 * 2);
        pStream->Read(((ModelLoadView *)pModel)->ours_stripse4, ((ModelLoadView *)pModel)->ours_stripIndexCounte8 * 2);
        *pStream >> ((ModelLoadView *)pModel)->ours_stripCounte0;
        ((ModelLoadView *)pModel)->ours_stripLengthsdc = (unsigned long *)dalloc(((ModelLoadView *)pModel)->ours_stripCounte0 * 4);
        pStream->Read(((ModelLoadView *)pModel)->ours_stripLengthsdc, ((ModelLoadView *)pModel)->ours_stripCounte0 * 4);
        *pStream >> ((ModelLoadView *)pModel)->ours_stripTriangleCountf0;
        ((ModelLoadView *)pModel)->ours_stripTrianglesec = (void **)dalloc(((ModelLoadView *)pModel)->ours_stripTriangleCountf0 * 4);
        for (i=0; i < ((ModelLoadView *)pModel)->ours_stripTriangleCountf0; ++i) {
            *pStream >> triangleIndex;
            ((ModelLoadView *)pModel)->ours_stripTrianglesec[i] = ((ModelLoadView *)pModel)->ours_trianglesa4 + triangleIndex * 5;
        }
        for (i=0; i < ((ModelLoadView *)pModel)->ours_baseVertexCount9c; ++i) {
            pStream->Read(((ModelLoadView *)pModel)->m_pVertices + i*28 + 12, 4);
            pStream->Read(((ModelLoadView *)pModel)->m_pVertices + i*28 + 16, 4);
        }
    }
    model_FinishGeometry(pModel);
    return 1;
}

// OURS public-wrapper name; native Shogo name still uncertain. Failure cleanup
// intentionally keeps the original counter subtraction even before success.
Model *model_Load(DStream *pStream)
{
    Model *pModel = (Model *)model_Construct();
    if (!model_InternalLoad(pModel, pStream)) { model_Destroy(pModel); return 0; }
    if (pStream->ErrorStatus() != 0) { model_Destroy(pModel); return 0; }
    ModelLoadView *p = (ModelLoadView *)pModel;
    g_ModelGeometryMemory += p->m_GeometryMemory;
    g_ModelAnimationMemory += p->m_AnimationMemory;
    return pModel;
}

#include "nexus.h"

// OURS: storage view used to express observed offsets, not a recovered class declaration.
struct ModelInit {
    char pad0[8]; // OURS: leading bytes, meaning unknown.
    ModelInit *self; // OURS: pointer field at +0x08, type/meaning inferred from self value.
    char *filename; // OURS: pointer field at +0x0c; receives g_EmptyString.
    unsigned long allocation; // OURS: dalloc size accounting word at +0x10, observed += 0xfc.
    unsigned long zero14; // OURS: zeroed field at +0x14, purpose unknown.
    float bounds[6]; // OURS: six float fields at +0x18..+0x2c; bounds meaning inferred.
    char pad30[4]; // OURS: padding/unknown bytes.
    Nexus m_Nexus; // +0x34: released basetypes_de.h Nexus (leech head + user data "set in nexus_Init").
    char pad40[0x74]; // OURS: unmodeled bytes.
    float radius; // OURS: float at +0xb4; semantic name uncertain.
    float count; // OURS: observed 7.0f at +0xb8; field meaning uncertain.
    unsigned long tag; // OURS: observed 0x48435000 at +0xbc; stored type uncertain.
    float padding0; // OURS: observed zero float at +0xc0; semantic name uncertain.
    char padc4[0x0c]; // OURS: unmodeled bytes.
    char *secondFilename; // OURS: pointer field at +0xd0; receives g_EmptyString.
    char padD4[4]; // OURS: unmodeled bytes.
    float radius2; // OURS: observed 500.0f at +0xd8; semantic name uncertain.
    char padDC[0x20]; // OURS: remaining zeroed bytes through object size 0xfc.
};

void *model_Construct()
{
    ModelInit *p = (ModelInit *)dalloc(0xfc);
    memset(p, 0, 0xfc);
    p->allocation += 0xfc;
    p->filename = g_EmptyString;
    p->secondFilename = g_EmptyString;
    p->self = p;
    p->bounds[0] = 200.0f; p->bounds[1] = 200.0f; p->bounds[2] = 200.0f;
    p->bounds[3] = -200.0f; p->bounds[4] = -200.0f; p->bounds[5] = -200.0f;
    p->radius = 200.0f;
    p->count = 7.0f;
    p->tag = 0x48435000;
    p->padding0 = 0.0f;
    p->radius2 = 500.0f;
    nexus_Init(&p->m_Nexus, p);
    return p;
}

// Client.exe 0x37220. This preserves native cleanup order and
// accounting, including counter subtraction when the wrapper is cleaning a
// partially loaded model after an earlier failure.
void model_Destroy(Model *pModel)
{
    unsigned long i;
    ModelLoadView *p = (ModelLoadView *)pModel;
    ModelStringNodeCleanupView *stringNode, *nextStringNode;

    nexus_Term(&p->m_Nexus);
    for (i = 0; i < p->m_AnimationCount; ++i)
        // OURS: animation base read through the pModel parameter; measured operand order for
        // Server.dll 0x1462f and Client.exe 0x37220.
        model_TermAnimationRecord((ModelAnim_t *)&((ModelLoadView *)pModel)->m_pAnimations[i]);
    model_ReleaseNestedStorage((ModelCleanupView *)((ModelLoadView *)pModel)->m_RootNode);

    stringNode = (ModelStringNodeCleanupView *)p->ours_stringsd4;
    while (stringNode) {
        nextStringNode = stringNode->ours_next00;
        dfree(stringNode);
        stringNode = nextStringNode;
    }

    if (p->m_pAnimations) dfree(p->m_pAnimations);
    if (p->ours_uvsa8) dfree(p->ours_uvsa8);
    if (p->ours_workac) dfree(p->ours_workac);
    if (p->m_pVertices) dfree(p->m_pVertices);
    if (p->m_FlatNodeList) dfree(p->m_FlatNodeList);
    if (p->ours_flaggedNodes88) dfree(p->ours_flaggedNodes88);
    if (p->ours_trianglesa4) dfree(p->ours_trianglesa4);
    if (p->m_pMatrices) dfree(p->m_pMatrices);
    if (p->ours_lodsc4) dfree(p->ours_lodsc4);
    if (p->ours_stripse4) dfree(p->ours_stripse4);
    if (p->ours_stripLengthsdc) dfree(p->ours_stripLengthsdc);
    if (p->ours_stripTrianglesec) dfree(p->ours_stripTrianglesec);

    // Client globals 0x490e60/0x490e64 are decremented before freeing Model.
    // On failed loads they may not have been incremented yet; this native
    // underflow behavior is retained as observed.
    g_ModelGeometryMemory -= p->m_GeometryMemory;
    g_ModelAnimationMemory -= p->m_AnimationMemory;
    dfree(pModel);
}

// OURS: recursive cleanup helper; the observed fields are named by offset only.
struct ModelCleanupView {
    char pad00[0x20];
    void *ours_pointer20;
    unsigned long ours_word24;
    char pad28[8];
    ModelCleanupView *m_pChildren;
    unsigned long m_ChildCount;
};

void model_ReleaseNestedStorage(ModelCleanupView *p)
{
    unsigned long i;
    if (p->ours_pointer20) {
        dfree(p->ours_pointer20);
        p->ours_pointer20 = 0;
    }
    p->ours_word24 = 0;
    if (p->m_pChildren) {
        for (i = 0; i < p->m_ChildCount; ++i) {
            model_ReleaseNestedStorage(&p->m_pChildren[i]);
        }
        dfree(p->m_pChildren);
    }
}

void model_ReleaseNodeTreeStorage(ModelNodeStorageView *p)
{
    unsigned long i;
    if (p->ours_storage28) {
        dfree(p->ours_storage28);
        p->ours_storage28 = 0;
    }
    if (p->ours_storage08) {
        dfree(p->ours_storage08);
        p->ours_storage08 = 0;
    }
    if (p->m_pChildren) {
        i = 0;
        if (i < ((ModelNodeStorageOwnerView *)p->ours_owner00)->m_ChildCount) {
            do {
                model_ReleaseNodeTreeStorage(&p->m_pChildren[i]);
                ++i;
            } while (i < ((ModelNodeStorageOwnerView *)p->ours_owner00)->m_ChildCount);
        }
        dfree(p->m_pChildren);
        p->m_pChildren = 0;
    }
}

// OURS counter names; native defining TU uncertain, loader owns updates in both images.
unsigned long g_ModelGeometryMemory=0, g_ModelAnimationMemory=0;

static unsigned long model_CountFlaggedNodes(ModelFlaggedNodeView *node, unsigned long flagsOnly)
{
    unsigned long count;
    unsigned long i;
    count = 1;
    if (flagsOnly && !(node->m_Flags & 4))
        count = 0;
    i = 0;
    if (i < node->m_ChildCount) {
        do {
            count += model_CountFlaggedNodes(
                (ModelFlaggedNodeView *)((char *)node->m_pChildren + i * 0x38), flagsOnly);
            ++i;
        } while (i < node->m_ChildCount);
    }
    return count;
}

// OURS: all-node pointer-table fill for the 0x38-byte ModelNode view reached
// from Model+0x48. This is distinct from the 0x34-byte helper views.
static void model_FillAllNodes(ModelFlaggedNodeOwnerView *owner,
                        ModelFlaggedNodeView *node, unsigned long *index)
{
    unsigned long i;
    ((OursModelNode38 *)node)->m_NodeIndex = (unsigned short)*index;
    ((ModelFlaggedNodeView **)owner->m_FlatNodeList)[*index] = node;
    ++*index;

    i = 0;
    if (i < node->m_ChildCount) {
        do {
            ModelFlaggedNodeView *child = (ModelFlaggedNodeView *)
                ((unsigned char *)node->m_pChildren + i * 0x38);
            model_FillAllNodes(owner, child, index);
            ++i;
        } while (i < node->m_ChildCount);
    }
}

static void model_FillFlaggedNodeArray(ModelFlaggedNodeOwnerView *owner, ModelFlaggedNodeView *node, unsigned long *index)
{
    unsigned long i;
    if (node->m_Flags & 4) {
        ((void **)owner->m_pFlaggedNodes)[*index] = node;
        ++*index;
    }
    i = 0;
    if (i < node->m_ChildCount) {
        do {
            model_FillFlaggedNodeArray(owner,
                (ModelFlaggedNodeView *)((char *)node->m_pChildren + i * 0x38), index);
            ++i;
        } while (i < node->m_ChildCount);
    }
}

// OURS: recursive node-pointer fill; native helper name remains unknown.
// Server.dll 0x14a3e; Client.exe 0x37700.
static void model_FillNodePointerArray(ModelNodeArrayOwnerView *owner, ModelNodeStorageView *node, unsigned long *index)
{
    unsigned long i = 0;
    owner->m_pNodes[*index] = node;
    ++*index;
    if (((ModelNodeStorageOwnerView *)node->ours_owner00)->m_ChildCount <= 0) return;
    do {
        model_FillNodePointerArray(owner, (ModelNodeStorageView *)((char *)node->m_pChildren + i * 0x34), index);
        ++i;
    } while (i < ((ModelNodeStorageOwnerView *)node->ours_owner00)->m_ChildCount);
}

static void model_FillAnimNodeTable(void *animation, ModelAnimNodeView *node, unsigned long *index)
{
    unsigned long i;
    if (((ModelAnimModelNodeFlagsView *)node->ours_model_node00)->m_Flags & 4) {
        ((ModelAnimNodeTableView *)animation)->ours_table14[*index] = node;
        ++*index;
    }
    i = 0;
    if (i < ((ModelAnimModelNodeFlagsView *)node->ours_model_node00)->m_ChildCount) {
        do {
            model_FillAnimNodeTable(animation,
                (ModelAnimNodeView *)((char *)node->m_pChildren + i * 0x34), index);
            ++i;
        } while (i < ((ModelAnimModelNodeFlagsView *)node->ours_model_node00)->m_ChildCount);
    }
}

// OURS: creates the 0x38-byte ModelNode pointer table at Model+0x80.
// 0x37510 counts all nodes when its flagsOnly argument is zero; 0x37560 fills
// this table and stores each traversal index at node+0x2c.
void model_BuildAllNodeArray(Model *pModel)
{
    ModelFlaggedNodeOwnerView *owner = (ModelFlaggedNodeOwnerView *)pModel;
    unsigned long size;
    unsigned long index;

    if (owner->m_FlatNodeList) {
        dfree(owner->m_FlatNodeList);
        owner->m_FlatNodeList = 0;
    }
    owner->m_AllNodeCount =
        model_CountFlaggedNodes(&owner->m_RootNode, 0);
    size = owner->m_AllNodeCount * 4;
    owner->m_FlatNodeList = dalloc(size);
    owner->ours_allocation10 += size;
    index = 0;
    model_FillAllNodes(owner, &owner->m_RootNode, &index);
    ((ModelLoadView *)pModel)->ours_nodeGroups90 =
        owner->m_AllNodeCount >> 2;
    if (owner->m_AllNodeCount & 3)
        ++((ModelLoadView *)pModel)->ours_nodeGroups90;
}

void model_BuildFlaggedNodeArray(ModelFlaggedNodeOwnerView *owner)
{
    unsigned long size;
    unsigned long index;
    if (owner->m_pFlaggedNodes) {
        dfree(owner->m_pFlaggedNodes);
        owner->m_pFlaggedNodes = 0;
    }
    owner->m_FlaggedNodeCount = model_CountFlaggedNodes(&owner->m_RootNode, 1);
    size = owner->m_AllNodeCount << 2;
    owner->m_pFlaggedNodes = dalloc(size);
    owner->ours_allocation10 += size;
    index = 0;
    model_FillFlaggedNodeArray(owner, &owner->m_RootNode, &index);
}

void model_BuildNodePointerArray(ModelNodeArrayCountView *pCountOwner, ModelNodeArrayOwnerView *pOwner)
{
    unsigned long size;
    unsigned long index;
    if (pOwner->m_pNodes) {
        dfree(pOwner->m_pNodes);
        pOwner->m_pNodes = 0;
    }
    size = pCountOwner->ours_node_count84 << 2;
    pOwner->m_pNodes = (ModelNodeStorageView **)dalloc(size);
    pCountOwner->ours_allocation14 += size;
    index = 0;
    model_FillNodePointerArray(pOwner, &pOwner->ours_root_node40, &index);
}

void model_BuildAnimNodeTable(ModelAnimNodeOwnerView *model, ModelAnimNodeTableView *animation)
{
    unsigned long size;
    unsigned long index;
    if (animation->ours_table14) {
        dfree(animation->ours_table14);
        animation->ours_table14 = 0;
    }
    size = model->ours_model_node_count8c << 2;
    animation->ours_table14 = (ModelAnimNodeView **)dalloc(size);
    model->ours_allocation14 += size;
    index = 0;
    model_FillAnimNodeTable(animation, (ModelAnimNodeView *)((ModelLoadAnimationView *)animation)->ours_root40, &index);
}

void model_ResizeAnimArrayStorage(ModelAnimArrayStorageView *p)
{
    unsigned long size;
    if (p->ours_arrayc8) {
        dfree(p->ours_arrayc8);
        p->ours_arrayc8 = 0;
    }
    p->ours_countcc = p->ours_count84;
    size = p->ours_count84 << 6;
    p->ours_arrayc8 = dalloc(size);
    p->ours_allocation14 += size;
}

