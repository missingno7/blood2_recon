// Evidence: read-only B2.1 model bodies, Shogo symbols and measured offsets.
// Section-scan ancestry: AVP2-Reconstructed src/model/model_load.cpp (pinned in provenance.json).
// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// BINARY_GUIDED from read-only Blood II 2.1 binaries; Server.dll RVA 0x145a5 strict,
// Client.exe RVA 0x37190 is also strict; both images verified by engverify in wave 6.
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
extern char g_EmptyString[];
#include <stdlib.h>
#include <string.h>
#include "bdefs.h"

struct Model_t;
typedef struct Model_t Model;
struct ModelAnim_t;

#include "model_views_lt1.h"

static void model_GenerateGeometry(Model *pModel, unsigned long animationIndex,
                            unsigned long frameIndex)
{
    ModelLoadAnimationView *animation =
        (ModelLoadAnimationView *)((ModelGeometryTablesViewOURS *)pModel)->ours_animationsf4 + animationIndex;
    OursGeometryKeyBounds2c *key =
        (OursGeometryKeyBounds2c *)animation->ours_keyFrames34 + frameIndex;
    model_MakeTransforms(pModel, animation, animation,
                         frameIndex, frameIndex, 0.0f, (DMatrix *)((ModelGeometryTablesViewOURS *)pModel)->ours_matricesc8);

    float *coords = (float *)((ModelGeometryTablesViewOURS *)pModel)->ours_triangleWorkac;
    OursModelFace10 *face = (OursModelFace10 *)((ModelGeometryTablesViewOURS *)pModel)->ours_triangleIndicesa4;
    OursModelFace10 *endFace = face + ((ModelGeometryTablesViewOURS *)pModel)->ours_triangleCounta0;
    DVector points[3];
    unsigned long corner;
    // OURS: debug 0x2f12d keeps points/cross/edge temporaries as function-scope DVector locals and
    // computes cross.z through VEC_CROSS; positiveArea is cross.z > 0 (native Server/Client area order).
    DVector cross, edge1, edge2;
    for (; face < endFace; ++face) {
        for (corner = 0; corner < 3; ++corner) {
            OursModelVertex28 *vertex =
                (OursModelVertex28 *)((ModelGeometryTablesViewOURS *)pModel)->ours_vertexRecords98 + face->ours_vertexIndex[corner];
            // Native Server calls the released MatVMul at RVA0x7caf. Client
            // expands the same API. The matrix selector is byte +0x17.
            MatVMul(&points[corner],
                (DMatrix *)((ModelGeometryTablesViewOURS *)pModel)->ours_matricesc8 + vertex->ours_payload14[3],
                (DVector *)vertex->ours_positionOrVector00);
        }
        VEC_SUB(edge1, points[2], points[0]);
        VEC_SUB(edge2, points[1], points[0]);
        VEC_CROSS(cross, edge1, edge2);
        int positiveArea = cross.z > 0.0f;
        for (corner = 0; corner < 3; ++corner) {
            float u = (points[corner].x - key->ours_min04.x) /
                      (key->ours_max10.x - key->ours_min04.x);
            float v = (points[corner].y - key->ours_min04.y) /
                      (key->ours_max10.y - key->ours_min04.y);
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
    pView->ours_allocatedBytes10 += bytes;
    pStream->Read(pView->ours_frameOffsetsc4, bytes);

    pStream->Read(&pView->ours_triangleCounta0, 4);
    pView->ours_facesa4 = (OursModelFace10 *)dalloc(pView->ours_triangleCounta0 * 10);
    pView->ours_allocatedBytes10 += pView->ours_triangleCounta0 * 10;
    pView->ours_faceUVsa8 = (float *)dalloc(pView->ours_triangleCounta0 * 24);
    pFace = pView->ours_facesa4;
    coords = pView->ours_faceUVsa8;
    for (i = 0; i < pView->ours_triangleCounta0; ++i) {
        // Native stream geometry owns advancing face/UV cursors. Recreating
        // array indices each read was an invented rendition of this loop.
        for (j = 0; j < 3; ++j) {
            pStream->Read(&coords[0], 4);
            pStream->Read(&coords[1], 4);
            coords[0] = DCLAMP(coords[0], 0.0001f, 0.9999f);
            coords[1] = DCLAMP(coords[1], 0.0001f, 0.9999f);
            coords += 2;
        }
        pStream->Read(&pFace->ours_vertexIndex[0], 2);
        pStream->Read(&pFace->ours_vertexIndex[1], 2);
        pStream->Read(&pFace->ours_vertexIndex[2], 2);
        pStream->Read(&pFace->ours_unknown06[0], 1);
        pStream->Read(&pFace->ours_unknown06[1], 1);
        pStream->Read(&pFace->ours_unknown06[2], 1);
        ++pFace;
    }

    pStream->Read(&pView->ours_vertexCount94, 4);
    pStream->Read(&pView->ours_relatedCount9c, 4);
    pView->ours_vertices98 = (OursModelVertex28 *)dalloc(pView->ours_vertexCount94 * 0x1c);
    pView->ours_allocatedBytes10 += pView->ours_vertexCount94 * 0x1c;
    pVertex = pView->ours_vertices98;
    for (i = 0; i < pView->ours_vertexCount94; ++i) {
        pStream->Read(pVertex->ours_positionOrVector00, 12);
        pStream->Read(&pVertex->ours_payload14[0], 1);
        pStream->Read(&pVertex->ours_payload14[1], 1);
        pStream->Read(&pVertex->ours_payload14[2], 1);
        pStream->Read(&pVertex->ours_payload14[3], 1);
        pStream->Read(&pVertex->ours_payload18, 2);
        pStream->Read(&pVertex->ours_payload1a, 2);
        ++pVertex;
    }

    unsigned long triangleCount = pView->ours_triangleCounta0;
    pFace = pView->ours_facesa4;
    for (i = 0; i < triangleCount; ++i) {
        pFace->ours_nodeSelector09 =
            pView->ours_vertices98[pFace->ours_vertexIndex[0]].ours_payload14[3];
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
    pNode->ours_name00 = model_AddToStringList(pModel, name);
    pStream->Read(&pNode->ours_word2c, 2);
    pStream->Read(&pNode->ours_flags2e, 1);
    pStream->Read(&pNode->ours_wordCount24, 4);
    pNode->ours_wordArray20 = (WORD *)dalloc(pNode->ours_wordCount24 * 2);
    pStream->Read(pNode->ours_wordArray20, pNode->ours_wordCount24 * 2);
    pStream->Read(&pNode->ours_childCount34, 4);

    childBytes = pNode->ours_childCount34 * 0x38;
    pNode->ours_children30 = (OursModelNode38 *)dalloc(childBytes);
    pOwner->ours_allocatedBytes10 += childBytes;
    memset(pNode->ours_children30, 0, childBytes);
    for (i = 0; i < pNode->ours_childCount34; ++i)
        model_LoadNode(pModel, &pNode->ours_children30[i], pStream);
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

    pNode->ours_animation04 = pAnimation;
    pNode->ours_modelNode00 = pModelNode;
    pNode->ours_parent2c = pParent;

    // Native order (both images): key records first, then the vertex block (3 bytes per vertex
    // per key), then the two vectors. DStream results are ignored.
    pNode->ours_keyData28 = dalloc(pAnimation->ours_keyCount38 * 0x1c);
    for (i = 0; i < pAnimation->ours_keyCount38; ++i)
        pStream->Read((char *)pNode->ours_keyData28 + i * 0x1c, 0x1c);

    size = pNode->ours_modelNode00->ours_word24 * pNode->ours_animation04->ours_keyCount38 * 3;
    pNode->ours_vertexData08 = dalloc(size);
    pStream->Read(pNode->ours_vertexData08, size);
    pStream->Read(pNode->ours_vector10, 12);
    pStream->Read(pNode->ours_vector1c, 12);

    modelView->ours_animationMemory14 += 0x34;
    modelView->ours_animationMemory14 += pAnimation->ours_keyCount38 * 0x1c + size;

    if (pModelNode->ours_childCount34) {
        pNode->ours_children30 = (AnimNodeAnimationView *)dalloc(pModelNode->ours_childCount34 * 0x34);
        memset(pNode->ours_children30, 0, pModelNode->ours_childCount34 * 0x34);
        for (i = 0; i < pModelNode->ours_childCount34; ++i) {
            model_LoadAnimNode_36f60(pModel, pAnimation,
                (AnimNodeAnimationView *)((char *)pNode->ours_children30 + i * 0x34),
                pNode,
                (ModelNodeAnimationView *)((char *)pModelNode->ours_children30 + i * 0x38),
                pStream);
        }
    }
}

// Client.exe 0x36d60 (498 bytes), called as (Model*, ModelAnim*, DStream*).
// No return/failure branch exists here; the outer loader checks ErrorStatus.
static void model_LoadAnimation(Model *pModel, void *pRecord, DStream *pStream)
{
    char name[0x1f5];
    unsigned long i, keyBytes;
    ModelLoadView *modelView = (ModelLoadView *)pModel;
    ModelLoadAnimationView *animation = (ModelLoadAnimationView *)pRecord;
    ModelAnimKeyFrameView *keys;

    pStream->ReadString(name, sizeof(name));
    animation->ours_name00 = model_AddToStringList(pModel, name);
    pStream->Read(&animation->ours_unknown04, 4);
    pStream->Read(&animation->ours_min18, 12);
    pStream->Read(&animation->ours_max24, 12);

    // Shogo22beta /Od loader independently exposes this branch-owned VEC_MAG
    // source form: comparison, then separate magnitude and store on each path.
    if (VEC_MAGSQR(animation->ours_min18) > VEC_MAGSQR(animation->ours_max24))
        animation->ours_radius30 = VEC_MAG(animation->ours_min18);
    else
        animation->ours_radius30 = VEC_MAG(animation->ours_max24);

    pStream->Read(&animation->ours_keyCount38, 4);
    keyBytes = animation->ours_keyCount38 * 0x2c;
    animation->ours_keyFrames34 = (ModelAnimKeyFrameView *)dalloc(keyBytes);
    modelView->ours_animationMemory14 += keyBytes;
    for (i = 0; i < animation->ours_keyCount38; ++i) {
        // OURS: key address read through the pRecord parameter (not the local animation);
        // measured operand order for Server.dll 0x1424d and Client.exe 0x36d60.
        keys = &((ModelLoadAnimationView *)pRecord)->ours_keyFrames34[i];
        pStream->Read(&keys->ours_time00, 4);
        pStream->Read(&keys->ours_min04, 12);
        pStream->Read(&keys->ours_max10, 12);
        pStream->ReadString(name, sizeof(name));
        keys->ours_string1c = model_AddToStringList(pModel, name);
        keys->ours_type20 = 0;
        // Native code leaves +21..+2b as returned by dalloc.
    }

    if (animation->ours_keyCount38) {
        // Native B2 selects the farther signed extent of the first key per
        // component. Shogo names its three-vector API model_GetDimsFromBounding.
        keys = animation->ours_keyFrames34;
        animation->ours_dimensions08.x = DMAX(-keys->ours_min04.x, keys->ours_max10.x);
        animation->ours_dimensions08.y = DMAX(-keys->ours_min04.y, keys->ours_max10.y);
        animation->ours_dimensions08.z = DMAX(-keys->ours_min04.z, keys->ours_max10.z);
    }

    // The native root call uses Model+0x48 and the embedded AnimNode at +0x40;
    // null parent is stored at AnimNode+0x2c. The first helper parameter is
    // the owning Model and is also passed unchanged by this source rendition.
    model_LoadAnimNode_36f60(pModel, animation,
        (AnimNodeAnimationView *)((char *)animation + 0x40), 0,
        (ModelNodeAnimationView *)((char *)pModel + 0x48), pStream);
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
    float *coords = pView->ours_faceUVsa8;

    // BINARY_GUIDED: each store indexes the owner again. Native Server+Client
    // both reload the vertex base and face index between the two stores.
    for (i = 0; i < pView->ours_triangleCounta0; ++i) {
        // OURS: face index base read through the pModel parameter; measured for Server.dll
        // 0x13800 and Client.exe 0x36070.
        WORD *indices = ((OursModelGeometryView *)pModel)->ours_facesa4[i].ours_vertexIndex;
        for (j = 0; j < 3; ++j) {
            pView->ours_vertices98[*indices].ours_u0c = coords[0];
            pView->ours_vertices98[*indices].ours_v10 = coords[1];
            // OURS: coordinate advance is emitted before the index advance in native Client.exe 0x36070.
            coords += 2;
            ++indices;
        }
    }

    for (i = pView->ours_relatedCount9c; i < pView->ours_vertexCount94; ++i) {
        pView->ours_vertices98[i].ours_u0c =
            pView->ours_vertices98[pView->ours_vertices98[i].ours_payload18].ours_u0c;
        pView->ours_vertices98[i].ours_v10 =
            pView->ours_vertices98[pView->ours_vertices98[i].ours_payload18].ours_v10;
    }
}

// OURS: forward declarations of this TU's own extern functions called before their definition.
void model_BuildAllNodeArray(Model *pModel);
void model_BuildFlaggedNodeArray(ModelFlaggedNodeOwnerView *owner);
void model_BuildNodePointerArray(ModelNodeArrayCountView *pCountOwner, ModelNodeArrayOwnerView *pOwner);
void model_BuildAnimNodeTable(ModelAnimNodeOwnerView *model, ModelAnimNodeTableView *animation);
void model_ResizeAnimArrayStorage(ModelAnimArrayStorageView *p);
void model_ParseCommandString(Model *pModel);

// Shogo-supported native name/signature. Header magic/sections come from the
// Blood II v6 stream; AVP2 v9-v12 provides ancestry only, not format substitution.
static int model_InternalLoad(Model *pModel, DStream *pStream)
{
    char header[100], command[500];
    unsigned long i;
    unsigned short triangleIndex;
    // DEBUG ORACLE: Shogo 2.2 beta debug body (0x2e8a4, frame 0x280) has no pointer
    // alias slot; every field is addressed through the pModel parameter. Measured:
    // Server.dll 0x13906 and Client.exe 0x361e0 become EXACT only when the alias is
    // removed from the whole body (the three loop-call sites alone stay inert).
    // OURS label for the cast spelling; no seed text.
    if (!model_SeekToSection(pStream, "Header")) return 0;
    pStream->ReadString(header, sizeof(header));
    if (strcmp(header, "MonolithExport Model File v6")) return 0;
    pStream->ReadString(command, sizeof(command));
    ((ModelLoadView *)pModel)->ours_commandsd0 = model_AddToStringList(pModel, command);
    model_ParseCommandString(pModel);
    if (!model_SeekToSection(pStream, "Geometry")) return 0;
    pStream->Read(&((ModelLoadView *)pModel)->ours_min18, 12);
    pStream->Read(&((ModelLoadView *)pModel)->ours_max24, 12);
    model_LoadGeometry(pModel, pStream);
    if (!model_SeekToSection(pStream, "Nodes")) return 0;
    model_LoadNode(pModel, (OursModelNode38 *)((ModelLoadView *)pModel)->ours_root48, pStream);
    model_BuildAllNodeArray(pModel);
    model_BuildFlaggedNodeArray((ModelFlaggedNodeOwnerView *)pModel);
    model_ResizeAnimArrayStorage((ModelAnimArrayStorageView *)pModel);
    if (!model_SeekToSection(pStream, "Animation")) return 0;
    *pStream >> ((ModelLoadView *)pModel)->ours_animationCountf8;
    // Native owner reads occur again after each allocator or loader call.
    // These calls can change the record pointer/count; no cached-size contract
    // has been established for the original API.
    ((ModelLoadView *)pModel)->ours_animationsf4 = (ModelLoadAnimationView *)dalloc(
        ((ModelLoadView *)pModel)->ours_animationCountf8 * sizeof(ModelLoadAnimationView));
    memset(((ModelLoadView *)pModel)->ours_animationsf4, 0,
        ((ModelLoadView *)pModel)->ours_animationCountf8 * sizeof(ModelLoadAnimationView));
    ((ModelLoadView *)pModel)->ours_animationMemory14 +=
        ((ModelLoadView *)pModel)->ours_animationCountf8 * sizeof(ModelLoadAnimationView);
    for (i=0; i < ((ModelLoadView *)pModel)->ours_animationCountf8; ++i) {
        model_LoadAnimation(pModel, &((ModelLoadView *)pModel)->ours_animationsf4[i], pStream);
        model_BuildNodePointerArray((ModelNodeArrayCountView *)pModel,
            (ModelNodeArrayOwnerView *)&((ModelLoadView *)pModel)->ours_animationsf4[i]);
        model_BuildAnimNodeTable((ModelAnimNodeOwnerView *)pModel,
            (ModelAnimNodeTableView *)&((ModelLoadView *)pModel)->ours_animationsf4[i]);
    }
    ((ModelLoadView *)pModel)->ours_workac = dalloc(((ModelLoadView *)pModel)->ours_triangleCounta0 * 24);
    ((ModelLoadView *)pModel)->ours_geometryMemory10 += ((ModelLoadView *)pModel)->ours_triangleCounta0 * 24;
    model_GenerateGeometry(pModel, 0, 0);
    // The original native loader stores x, y, then z. Use the released
    // LT1 vector initialization API rather than a reconstructed assignment chain.
    VEC_SET(((ModelLoadView *)pModel)->ours_min18, 200.0f, 200.0f, 200.0f);
    VEC_NEGATE(((ModelLoadView *)pModel)->ours_max24, ((ModelLoadView *)pModel)->ours_min18);
    for (i=0; i < ((ModelLoadView *)pModel)->ours_animationCountf8; ++i) {
        // Original /Od loader accesses the owner array afresh for each bound
        // component. The genuine released macros express that source API.
        VEC_MIN(((ModelLoadView *)pModel)->ours_min18, ((ModelLoadView *)pModel)->ours_min18, ((ModelLoadView *)pModel)->ours_animationsf4[i].ours_min18);
        VEC_MAX(((ModelLoadView *)pModel)->ours_max24, ((ModelLoadView *)pModel)->ours_max24, ((ModelLoadView *)pModel)->ours_animationsf4[i].ours_max24);
    }
    if (VEC_MAGSQR(((ModelLoadView *)pModel)->ours_min18) > VEC_MAGSQR(((ModelLoadView *)pModel)->ours_max24))
        ((ModelLoadView *)pModel)->ours_radius30 = VEC_MAG(((ModelLoadView *)pModel)->ours_min18);
    else
        ((ModelLoadView *)pModel)->ours_radius30 = VEC_MAG(((ModelLoadView *)pModel)->ours_max24);
    if (model_SeekToSection(pStream, "AnimDims")) {
        for (i=0; i < ((ModelLoadView *)pModel)->ours_animationCountf8; ++i)
            pStream->Read(&((ModelLoadView *)pModel)->ours_animationsf4[i].ours_dimensions08, 12);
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
            pStream->Read(((ModelLoadView *)pModel)->ours_vertices98 + i*28 + 12, 4);
            pStream->Read(((ModelLoadView *)pModel)->ours_vertices98 + i*28 + 16, 4);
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
    g_ModelGeometryMemory += p->ours_geometryMemory10;
    g_ModelAnimationMemory += p->ours_animationMemory14;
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

// Client.exe 0x37220 (382 bytes). This preserves native cleanup order and
// accounting, including counter subtraction when the wrapper is cleaning a
// partially loaded model after an earlier failure.
void model_Destroy(Model *pModel)
{
    unsigned long i;
    ModelLoadView *p = (ModelLoadView *)pModel;
    ModelStringNodeCleanupView *stringNode, *nextStringNode;

    nexus_Term(&p->ours_nexus34);
    for (i = 0; i < p->ours_animationCountf8; ++i)
        // OURS: animation base read through the pModel parameter; measured operand order for
        // Server.dll 0x1462f and Client.exe 0x37220.
        model_TermAnimationRecord((ModelAnim_t *)&((ModelLoadView *)pModel)->ours_animationsf4[i]);
    model_ReleaseNestedStorage((ModelCleanupView *)((char *)pModel + 0x48));

    stringNode = (ModelStringNodeCleanupView *)p->ours_stringsd4;
    while (stringNode) {
        nextStringNode = stringNode->ours_next00;
        dfree(stringNode);
        stringNode = nextStringNode;
    }

    if (p->ours_animationsf4) dfree(p->ours_animationsf4);
    if (p->ours_uvsa8) dfree(p->ours_uvsa8);
    if (p->ours_workac) dfree(p->ours_workac);
    if (p->ours_vertices98) dfree(p->ours_vertices98);
    if (p->ours_nodes80) dfree(p->ours_nodes80);
    if (p->ours_flaggedNodes88) dfree(p->ours_flaggedNodes88);
    if (p->ours_trianglesa4) dfree(p->ours_trianglesa4);
    if (p->ours_matricesc8) dfree(p->ours_matricesc8);
    if (p->ours_lodsc4) dfree(p->ours_lodsc4);
    if (p->ours_stripse4) dfree(p->ours_stripse4);
    if (p->ours_stripLengthsdc) dfree(p->ours_stripLengthsdc);
    if (p->ours_stripTrianglesec) dfree(p->ours_stripTrianglesec);

    // Client globals 0x490e60/0x490e64 are decremented before freeing Model.
    // On failed loads they may not have been incremented yet; this native
    // underflow behavior is retained as observed.
    g_ModelGeometryMemory -= p->ours_geometryMemory10;
    g_ModelAnimationMemory -= p->ours_animationMemory14;
    dfree(pModel);
}

// OURS: recursive cleanup helper; the observed fields are named by offset only.
struct ModelCleanupView {
    char pad00[0x20];
    void *ours_pointer20;
    unsigned long ours_word24;
    char pad28[8];
    ModelCleanupView *ours_children30;
    unsigned long ours_child_count34;
};

void model_ReleaseNestedStorage(ModelCleanupView *p)
{
    unsigned long i;
    if (p->ours_pointer20) {
        dfree(p->ours_pointer20);
        p->ours_pointer20 = 0;
    }
    p->ours_word24 = 0;
    if (p->ours_children30) {
        for (i = 0; i < p->ours_child_count34; ++i) {
            model_ReleaseNestedStorage(&p->ours_children30[i]);
        }
        dfree(p->ours_children30);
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
    if (p->ours_children30) {
        i = 0;
        if (i < ((ModelNodeStorageOwnerView *)p->ours_owner00)->ours_child_count34) {
            do {
                model_ReleaseNodeTreeStorage(&p->ours_children30[i]);
                ++i;
            } while (i < ((ModelNodeStorageOwnerView *)p->ours_owner00)->ours_child_count34);
        }
        dfree(p->ours_children30);
        p->ours_children30 = 0;
    }
}

// OURS counter names; native defining TU uncertain, loader owns updates in both images.
unsigned long g_ModelGeometryMemory=0, g_ModelAnimationMemory=0;

static unsigned long model_CountFlaggedNodes(ModelFlaggedNodeView *node, unsigned long flagsOnly)
{
    unsigned long count;
    unsigned long i;
    count = 1;
    if (flagsOnly && !(node->ours_flags2e & 4))
        count = 0;
    i = 0;
    if (i < node->ours_child_count34) {
        do {
            count += model_CountFlaggedNodes(
                (ModelFlaggedNodeView *)((char *)node->ours_children30 + i * 0x38), flagsOnly);
            ++i;
        } while (i < node->ours_child_count34);
    }
    return count;
}

// OURS: all-node pointer-table fill for the 0x38-byte ModelNode view reached
// from Model+0x48. This is distinct from the strict 0x34-byte helper views.
static void model_FillAllNodes(ModelFlaggedNodeOwnerView *owner,
                        ModelFlaggedNodeView *node, unsigned long *index)
{
    unsigned long i;
    *(unsigned short *)((unsigned char *)node + 0x2c) = (unsigned short)*index;
    ((ModelFlaggedNodeView **)owner->ours_all_nodes80)[*index] = node;
    ++*index;

    i = 0;
    if (i < node->ours_child_count34) {
        do {
            ModelFlaggedNodeView *child = (ModelFlaggedNodeView *)
                ((unsigned char *)node->ours_children30 + i * 0x38);
            model_FillAllNodes(owner, child, index);
            ++i;
        } while (i < node->ours_child_count34);
    }
}

static void model_FillFlaggedNodeArray(ModelFlaggedNodeOwnerView *owner, ModelFlaggedNodeView *node, unsigned long *index)
{
    unsigned long i;
    if (node->ours_flags2e & 4) {
        ((void **)owner->ours_flagged_nodes88)[*index] = node;
        ++*index;
    }
    i = 0;
    if (i < node->ours_child_count34) {
        do {
            model_FillFlaggedNodeArray(owner,
                (ModelFlaggedNodeView *)((char *)node->ours_children30 + i * 0x38), index);
            ++i;
        } while (i < node->ours_child_count34);
    }
}

// OURS: recursive node-pointer fill; native helper name remains unknown.
// Verified: Server.dll 0x14a3e /73 B and Client.exe 0x37700 /96 B, whole-module strict.
static void model_FillNodePointerArray(ModelNodeArrayOwnerView *owner, ModelNodeStorageView *node, unsigned long *index)
{
    unsigned long i = 0;
    owner->ours_node_array3c[*index] = node;
    ++*index;
    if (((ModelNodeStorageOwnerView *)node->ours_owner00)->ours_child_count34 <= 0) return;
    do {
        model_FillNodePointerArray(owner, (ModelNodeStorageView *)((char *)node->ours_children30 + i * 0x34), index);
        ++i;
    } while (i < ((ModelNodeStorageOwnerView *)node->ours_owner00)->ours_child_count34);
}

static void model_FillAnimNodeTable(void *animation, ModelAnimNodeView *node, unsigned long *index)
{
    unsigned long i;
    if (((ModelAnimModelNodeFlagsView *)node->ours_model_node00)->ours_flags2e & 4) {
        ((ModelAnimNodeTableView *)animation)->ours_table14[*index] = node;
        ++*index;
    }
    i = 0;
    if (i < ((ModelAnimModelNodeFlagsView *)node->ours_model_node00)->ours_child_count34) {
        do {
            model_FillAnimNodeTable(animation,
                (ModelAnimNodeView *)((char *)node->ours_children30 + i * 0x34), index);
            ++i;
        } while (i < ((ModelAnimModelNodeFlagsView *)node->ours_model_node00)->ours_child_count34);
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

    if (owner->ours_all_nodes80) {
        dfree(owner->ours_all_nodes80);
        owner->ours_all_nodes80 = 0;
    }
    owner->ours_all_node_count84 =
        model_CountFlaggedNodes(&owner->ours_root48, 0);
    size = owner->ours_all_node_count84 * 4;
    owner->ours_all_nodes80 = dalloc(size);
    owner->ours_allocation10 += size;
    index = 0;
    model_FillAllNodes(owner, &owner->ours_root48, &index);
    *(unsigned long *)((unsigned char *)pModel + 0x90) =
        owner->ours_all_node_count84 >> 2;
    if (owner->ours_all_node_count84 & 3)
        ++*(unsigned long *)((unsigned char *)pModel + 0x90);
}

void model_BuildFlaggedNodeArray(ModelFlaggedNodeOwnerView *owner)
{
    unsigned long size;
    unsigned long index;
    if (owner->ours_flagged_nodes88) {
        dfree(owner->ours_flagged_nodes88);
        owner->ours_flagged_nodes88 = 0;
    }
    owner->ours_flagged_count8c = model_CountFlaggedNodes(&owner->ours_root48, 1);
    size = owner->ours_all_node_count84 << 2;
    owner->ours_flagged_nodes88 = dalloc(size);
    owner->ours_allocation10 += size;
    index = 0;
    model_FillFlaggedNodeArray(owner, &owner->ours_root48, &index);
}

void model_BuildNodePointerArray(ModelNodeArrayCountView *pCountOwner, ModelNodeArrayOwnerView *pOwner)
{
    unsigned long size;
    unsigned long index;
    if (pOwner->ours_node_array3c) {
        dfree(pOwner->ours_node_array3c);
        pOwner->ours_node_array3c = 0;
    }
    size = pCountOwner->ours_node_count84 << 2;
    pOwner->ours_node_array3c = (ModelNodeStorageView **)dalloc(size);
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
    model_FillAnimNodeTable(animation, (ModelAnimNodeView *)((char *)animation + 0x40), &index);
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

