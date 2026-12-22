// LT1 model loading, setup and destruction (Client.exe and Server.dll). Reconstructed source, not original
// Monolith; names from Shogo symbols where they exist. Section-scan ancestry: AVP2-Reconstructed
// src/model/model_load.cpp. The "View" structures each declare only the fields their functions touch;
// all views of one record use the same field names.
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

static void model_GetSkinCoordinates(Model *pModel, unsigned long animationIndex,
                            unsigned long frameIndex)
{
    ModelLoadAnimationView *animation =
        (ModelLoadAnimationView *)((ModelGeometryTablesView *)pModel)->m_Anims + animationIndex;
    ModelKeyBoundsView *key =
        (ModelKeyBoundsView *)animation->m_KeyFrames + frameIndex;
    model_CreateTransforms(pModel, animation, animation,
                         frameIndex, frameIndex, 0.0f, (DMatrix *)((ModelGeometryTablesView *)pModel)->m_pTransforms);

    float *coords = (float *)((ModelGeometryTablesView *)pModel)->m_pSkinCoords;
    ModelTri *face = (ModelTri *)((ModelGeometryTablesView *)pModel)->m_pTris;
    ModelTri *endFace = face + ((ModelGeometryTablesView *)pModel)->m_nTris;
    DVector points[3];
    unsigned long corner;
    DVector cross, edge1, edge2;
    for (; face < endFace; ++face) {
        for (corner = 0; corner < 3; ++corner) {
            ModelVert_t *vertex =
                (ModelVert_t *)((ModelGeometryTablesView *)pModel)->m_pVerts + face->m_Indices[corner];
            // The vertex follows the transform of its node.
            MatVMul(&points[corner],
                (DMatrix *)((ModelGeometryTablesView *)pModel)->m_pTransforms + vertex->m_iNode,
                (DVector *)vertex->m_Pos);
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
            // Planar projection into the key bounds: front faces use the left half of the skin,
            // back faces the right half. The coordinates are truncated to whole bytes.
            coords[0] = (float)(BYTE)(u * 255.0f);
            coords[1] = (float)(BYTE)(v * 255.0f);
            coords += 2;
        }
    }
}

// Reads the LOD table, triangles and vertices. Client.exe 0x36960 / Server.dll 0x13ed2.
static void model_LoadGeometry(Model *pModel, DStream *pStream)
{
    ModelGeometryView *pView = (ModelGeometryView *)pModel;
    unsigned long i, j, bytes;
    ModelTri *pFace;
    ModelVert_t *pVertex;
    float *coords;

    pStream->Read(&pView->m_nLODs, 4);
    bytes = pView->m_nLODs * 2 + 2;
    pView->m_pLODVertStarts = (WORD *)dalloc(bytes);
    pView->m_GeometryMemory += bytes;
    pStream->Read(pView->m_pLODVertStarts, bytes);

    pStream->Read(&pView->m_nTris, 4);
    pView->m_pTris = (ModelTri *)dalloc(pView->m_nTris * 10);
    pView->m_GeometryMemory += pView->m_nTris * 10;
    pView->m_pTriUVs = (float *)dalloc(pView->m_nTris * 24);
    pFace = pView->m_pTris;
    coords = pView->m_pTriUVs;
    for (i = 0; i < pView->m_nTris; ++i) {
        for (j = 0; j < 3; ++j) {
            pStream->Read(&coords[0], 4);
            pStream->Read(&coords[1], 4);
            coords[0] = DCLAMP(coords[0], 0.0001f, 0.9999f);
            coords[1] = DCLAMP(coords[1], 0.0001f, 0.9999f);
            coords += 2;
        }
        pStream->Read(&pFace->m_Indices[0], 2);
        pStream->Read(&pFace->m_Indices[1], 2);
        pStream->Read(&pFace->m_Indices[2], 2);
        pStream->Read(&pFace->m_Unknown06[0], 1);
        pStream->Read(&pFace->m_Unknown06[1], 1);
        pStream->Read(&pFace->m_Unknown06[2], 1);
        ++pFace;
    }

    pStream->Read(&pView->m_nVerts, 4);
    pStream->Read(&pView->m_nBaseVerts, 4);
    pView->m_pVerts = (ModelVert_t *)dalloc(pView->m_nVerts * 0x1c);
    pView->m_GeometryMemory += pView->m_nVerts * 0x1c;
    pVertex = pView->m_pVerts;
    for (i = 0; i < pView->m_nVerts; ++i) {
        pStream->Read(pVertex->m_Pos, 12);
        pStream->Read(&pVertex->m_Normal[0], 1);
        pStream->Read(&pVertex->m_Normal[1], 1);
        pStream->Read(&pVertex->m_Normal[2], 1);
        pStream->Read(&pVertex->m_iNode, 1);
        pStream->Read(&pVertex->m_iReplaced0, 2);
        pStream->Read(&pVertex->m_iReplaced1, 2);
        ++pVertex;
    }

    unsigned long triangleCount = pView->m_nTris;
    pFace = pView->m_pTris;
    for (i = 0; i < triangleCount; ++i) {
        pFace->m_iNode =
            pView->m_pVerts[pFace->m_Indices[0]].m_iNode;
        ++pFace;
    }
}

// Reads a node and its children. Client.exe 0x36c30 / Server.dll 0x1415e.
// No error checks: model_Load looks at the stream status after the whole load.
static void model_LoadNode(Model *pModel, ModelNode *pNode, DStream *pStream)
{
    char name[0x1f4];
    unsigned long childBytes;
    ModelNodeOwnerView *pOwner = (ModelNodeOwnerView *)pModel;
    unsigned long i;

    pStream->Read(&pNode->m_MinBounds, 0x0c);
    pStream->Read(&pNode->m_MaxBounds, 0x0c);
    pStream->ReadString(name, sizeof(name));
    pNode->m_pName = model_AddToStringList(pModel, name);
    pStream->Read(&pNode->m_NodeIndex, 2);
    pStream->Read(&pNode->m_Flags, 1);
    pStream->Read(&pNode->m_nDeformVerts, 4);
    pNode->m_pDeformVerts = (WORD *)dalloc(pNode->m_nDeformVerts * 2);
    pStream->Read(pNode->m_pDeformVerts, pNode->m_nDeformVerts * 2);
    pStream->Read(&pNode->m_nChildren, 4);

    childBytes = pNode->m_nChildren * 0x38;
    pNode->m_pChildren = (ModelNode *)dalloc(childBytes);
    pOwner->m_GeometryMemory += childBytes;
    memset(pNode->m_pChildren, 0, childBytes);
    for (i = 0; i < pNode->m_nChildren; ++i)
        model_LoadNode(pModel, &pNode->m_pChildren[i], pStream);
}

static void model_LoadAnimNode(Model *pModel,
                                     ModelLoadAnimationView *pAnimation,
                                     AnimNodeAnimationView *pNode,
                                     AnimNodeAnimationView *pParent,
                                     ModelNodeAnimationView *pModelNode,
                                     DStream *pStream)
{
    unsigned long i, size;
    ModelLoadView *modelView = (ModelLoadView *)pModel;

    pNode->m_pAnim = pAnimation;
    pNode->m_pNode = pModelNode;
    pNode->m_pParent = pParent;

    // Key frames, then 3 bytes per deforming vertex per key frame, then scale and translation.
    pNode->m_pKeyFrames = dalloc(pAnimation->m_nKeyFrames * 0x1c);
    for (i = 0; i < pAnimation->m_nKeyFrames; ++i)
        pStream->Read((char *)pNode->m_pKeyFrames + i * 0x1c, 0x1c);

    size = pNode->m_pNode->m_nDeformVerts * pNode->m_pAnim->m_nKeyFrames * 3;
    pNode->m_pDeformVerts = dalloc(size);
    pStream->Read(pNode->m_pDeformVerts, size);
    pStream->Read(pNode->m_Scale, 12);
    pStream->Read(pNode->m_Translation, 12);

    modelView->m_AnimationMemory += sizeof(AnimNodeAnimationView);
    modelView->m_AnimationMemory += pAnimation->m_nKeyFrames * 0x1c + size;

    if (pModelNode->m_nChildren) {
        pNode->m_pChildren = (AnimNodeAnimationView *)dalloc(pModelNode->m_nChildren * sizeof(AnimNodeAnimationView));
        memset(pNode->m_pChildren, 0, pModelNode->m_nChildren * sizeof(AnimNodeAnimationView));
        for (i = 0; i < pModelNode->m_nChildren; ++i) {
            model_LoadAnimNode(pModel, pAnimation,
                (AnimNodeAnimationView *)((char *)pNode->m_pChildren + i * sizeof(AnimNodeAnimationView)),
                pNode,
                (ModelNodeAnimationView *)((char *)pModelNode->m_pChildren + i * 0x38),
                pStream);
        }
    }
}

// Reads one animation: name, length, bounds, key frames and node tree. Client.exe 0x36d60.
static void model_LoadAnim(Model *pModel, void *pRecord, DStream *pStream)
{
    char name[0x1f5];
    unsigned long i, keyBytes;
    ModelLoadView *modelView = (ModelLoadView *)pModel;
    ModelLoadAnimationView *animation = (ModelLoadAnimationView *)pRecord;
    ModelAnimKeyFrameView *keys;

    pStream->ReadString(name, sizeof(name));
    animation->m_pName = model_AddToStringList(pModel, name);
    pStream->Read(&animation->m_AnimLength, 4);
    pStream->Read(&animation->m_MinBounds, 12);
    pStream->Read(&animation->m_MaxBounds, 12);

    // The radius is the longer of the two bound vectors.
    if (VEC_MAGSQR(animation->m_MinBounds) > VEC_MAGSQR(animation->m_MaxBounds))
        animation->m_Radius = VEC_MAG(animation->m_MinBounds);
    else
        animation->m_Radius = VEC_MAG(animation->m_MaxBounds);

    pStream->Read(&animation->m_nKeyFrames, 4);
    keyBytes = animation->m_nKeyFrames * sizeof(ModelAnimKeyFrameView);
    animation->m_KeyFrames = (ModelAnimKeyFrameView *)dalloc(keyBytes);
    modelView->m_AnimationMemory += keyBytes;
    for (i = 0; i < animation->m_nKeyFrames; ++i) {
        // Read through pRecord, not animation: the code depends on it.
        keys = &((ModelLoadAnimationView *)pRecord)->m_KeyFrames[i];
        pStream->Read(&keys->m_Time, 4);
        pStream->Read(&keys->m_MinBounds, 12);
        pStream->Read(&keys->m_MaxBounds, 12);
        pStream->ReadString(name, sizeof(name));
        keys->m_pString = model_AddToStringList(pModel, name);
        keys->m_KeyType = 0;       // position key; the callback fields are left unset
    }

    if (animation->m_nKeyFrames) {
        // The dims are the farther extent of the first key frame on each axis.
        keys = animation->m_KeyFrames;
        animation->m_vDims.x = DMAX(-keys->m_MinBounds.x, keys->m_MaxBounds.x);
        animation->m_vDims.y = DMAX(-keys->m_MinBounds.y, keys->m_MaxBounds.y);
        animation->m_vDims.z = DMAX(-keys->m_MinBounds.z, keys->m_MaxBounds.z);
    }

    model_LoadAnimNode(pModel, animation,
        (AnimNodeAnimationView *)((ModelLoadAnimationView *)pRecord)->m_RootNode, 0,
        (ModelNodeAnimationView *)((ModelLoadView *)pModel)->m_RootNode, pStream);
}

// Seeks to a named section of the file; each section header holds the offset of the next.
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

// Gives every vertex the skin coordinates of a triangle corner that uses it. The vertices added for LOD
// (from m_nBaseVerts on) copy the coordinates of the vertex they replace. Client.exe 0x36070.
void model_SetDefaultTCoords(Model *pModel)
{
    ModelGeometryView *pView = (ModelGeometryView *)pModel;
    unsigned long i, j;
    float *coords = pView->m_pTriUVs;

    for (i = 0; i < pView->m_nTris; ++i) {
        // Read through pModel, not pView: the code depends on it.
        WORD *indices = ((ModelGeometryView *)pModel)->m_pTris[i].m_Indices;
        for (j = 0; j < 3; ++j) {
            pView->m_pVerts[*indices].m_U = coords[0];
            pView->m_pVerts[*indices].m_V = coords[1];
            coords += 2;
            ++indices;
        }
    }

    for (i = pView->m_nBaseVerts; i < pView->m_nVerts; ++i) {
        pView->m_pVerts[i].m_U =
            pView->m_pVerts[pView->m_pVerts[i].m_iReplaced0].m_U;
        pView->m_pVerts[i].m_V =
            pView->m_pVerts[pView->m_pVerts[i].m_iReplaced0].m_V;
    }
}

// OURS: forward declarations of this TU's own extern functions called before their definition.
void model_BuildFlatNodeList(Model *pModel);
void model_BuildDNodeList(ModelFlaggedNodeOwnerView *owner);
void model_BuildAnimNodeList(ModelNodeArrayCountView *pCountOwner, ModelNodeArrayOwnerView *pOwner);
void model_BuildAnimDNodeList(ModelAnimNodeOwnerView *model, ModelAnimNodeTableView *animation);
void model_BuildTransformList(ModelAnimArrayStorageView *p);

// Loads a "MonolithExport Model File v6" file. AVP2 reads later versions (v9-v12) of the format.
static int model_InternalLoad(Model *pModel, DStream *pStream)
{
    char header[100], command[500];
    unsigned long i;
    unsigned short triangleIndex;
    // Server.dll 0x13906; Client.exe 0x361e0. Fields must be reached through pModel.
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
    model_LoadNode(pModel, (ModelNode *)((ModelLoadView *)pModel)->m_RootNode, pStream);
    model_BuildFlatNodeList(pModel);
    model_BuildDNodeList((ModelFlaggedNodeOwnerView *)pModel);
    model_BuildTransformList((ModelAnimArrayStorageView *)pModel);
    if (!model_SeekToSection(pStream, "Animation")) return 0;
    *pStream >> ((ModelLoadView *)pModel)->m_nAnims;
    ((ModelLoadView *)pModel)->m_Anims = (ModelLoadAnimationView *)dalloc(
        ((ModelLoadView *)pModel)->m_nAnims * sizeof(ModelLoadAnimationView));
    memset(((ModelLoadView *)pModel)->m_Anims, 0,
        ((ModelLoadView *)pModel)->m_nAnims * sizeof(ModelLoadAnimationView));
    ((ModelLoadView *)pModel)->m_AnimationMemory +=
        ((ModelLoadView *)pModel)->m_nAnims * sizeof(ModelLoadAnimationView);
    for (i=0; i < ((ModelLoadView *)pModel)->m_nAnims; ++i) {
        model_LoadAnim(pModel, &((ModelLoadView *)pModel)->m_Anims[i], pStream);
        model_BuildAnimNodeList((ModelNodeArrayCountView *)pModel,
            (ModelNodeArrayOwnerView *)&((ModelLoadView *)pModel)->m_Anims[i]);
        model_BuildAnimDNodeList((ModelAnimNodeOwnerView *)pModel,
            (ModelAnimNodeTableView *)&((ModelLoadView *)pModel)->m_Anims[i]);
    }
    ((ModelLoadView *)pModel)->m_pSkinCoords = dalloc(((ModelLoadView *)pModel)->m_nTris * 24);
    ((ModelLoadView *)pModel)->m_GeometryMemory += ((ModelLoadView *)pModel)->m_nTris * 24;
    model_GetSkinCoordinates(pModel, 0, 0);
    // The model bounds are the union of the animation bounds.
    VEC_SET(((ModelLoadView *)pModel)->m_MinBounds, 200.0f, 200.0f, 200.0f);
    VEC_NEGATE(((ModelLoadView *)pModel)->m_MaxBounds, ((ModelLoadView *)pModel)->m_MinBounds);
    for (i=0; i < ((ModelLoadView *)pModel)->m_nAnims; ++i) {
        VEC_MIN(((ModelLoadView *)pModel)->m_MinBounds, ((ModelLoadView *)pModel)->m_MinBounds, ((ModelLoadView *)pModel)->m_Anims[i].m_MinBounds);
        VEC_MAX(((ModelLoadView *)pModel)->m_MaxBounds, ((ModelLoadView *)pModel)->m_MaxBounds, ((ModelLoadView *)pModel)->m_Anims[i].m_MaxBounds);
    }
    if (VEC_MAGSQR(((ModelLoadView *)pModel)->m_MinBounds) > VEC_MAGSQR(((ModelLoadView *)pModel)->m_MaxBounds))
        ((ModelLoadView *)pModel)->m_Radius = VEC_MAG(((ModelLoadView *)pModel)->m_MinBounds);
    else
        ((ModelLoadView *)pModel)->m_Radius = VEC_MAG(((ModelLoadView *)pModel)->m_MaxBounds);
    if (model_SeekToSection(pStream, "AnimDims")) {
        for (i=0; i < ((ModelLoadView *)pModel)->m_nAnims; ++i)
            pStream->Read(&((ModelLoadView *)pModel)->m_Anims[i].m_vDims, 12);
    }
    if (model_SeekToSection(pStream, "TriStrips")) {
        *pStream >> ((ModelLoadView *)pModel)->m_nStripIndices;
        ((ModelLoadView *)pModel)->m_pStripIndices = (unsigned short *)dalloc(((ModelLoadView *)pModel)->m_nStripIndices * 2);
        pStream->Read(((ModelLoadView *)pModel)->m_pStripIndices, ((ModelLoadView *)pModel)->m_nStripIndices * 2);
        *pStream >> ((ModelLoadView *)pModel)->m_nStrips;
        ((ModelLoadView *)pModel)->m_pStripLengths = (unsigned long *)dalloc(((ModelLoadView *)pModel)->m_nStrips * 4);
        pStream->Read(((ModelLoadView *)pModel)->m_pStripLengths, ((ModelLoadView *)pModel)->m_nStrips * 4);
        *pStream >> ((ModelLoadView *)pModel)->m_nStripTris;
        ((ModelLoadView *)pModel)->m_pStripTris = (void **)dalloc(((ModelLoadView *)pModel)->m_nStripTris * 4);
        for (i=0; i < ((ModelLoadView *)pModel)->m_nStripTris; ++i) {
            *pStream >> triangleIndex;
            ((ModelLoadView *)pModel)->m_pStripTris[i] = ((ModelLoadView *)pModel)->m_pTris + triangleIndex * 5;
        }
        for (i=0; i < ((ModelLoadView *)pModel)->m_nBaseVerts; ++i) {
            pStream->Read(&((ModelVert_t *)((ModelLoadView *)pModel)->m_pVerts)[i].m_U, 4);
            pStream->Read(&((ModelVert_t *)((ModelLoadView *)pModel)->m_pVerts)[i].m_V, 4);
        }
    }
    model_SetDefaultTCoords(pModel);
    return 1;
}

// Returns 0 on a bad file or a stream error.
Model *model_Load(DStream *pStream)
{
    Model *pModel = (Model *)model_Create();
    if (!model_InternalLoad(pModel, pStream)) { model_Destroy(pModel); return 0; }
    if (pStream->ErrorStatus() != 0) { model_Destroy(pModel); return 0; }
    ModelLoadView *p = (ModelLoadView *)pModel;
    g_ModelGeometryMemory += p->m_GeometryMemory;
    g_ModelAnimationMemory += p->m_AnimationMemory;
    return pModel;
}

#include "nexus.h"

// OURS: storage view used to express observed offsets, not a recovered class declaration.
// A Model, as model_Create sets its defaults.
struct ModelInit {
    char pad0[8];
    ModelInit *m_pLinkData;
    char *m_pFilename;
    unsigned long m_GeometryMemory;
    unsigned long m_AnimationMemory;
    float bounds[6];
    char pad30[4];
    Nexus m_Nexus; // +0x34: released basetypes_de.h Nexus (leech head + user data "set in nexus_Init").
    char pad40[0x74];
    float m_LODStartDistance;
    float m_LODIncrement;
    unsigned long m_LODMaxDistance;   // really a float: 200000.0f
    float m_MipmapDistanceAdd;
    char padc4[0x0c];
    char *m_pCommandString;
    char padD4[4];
    float m_DrawIndexedDistance;
    char padDC[0x20];
};

void *model_Create()
{
    ModelInit *p = (ModelInit *)dalloc(0xfc);
    memset(p, 0, 0xfc);
    p->m_GeometryMemory += 0xfc;
    p->m_pFilename = g_EmptyString;
    p->m_pCommandString = g_EmptyString;
    p->m_pLinkData = p;
    p->bounds[0] = 200.0f; p->bounds[1] = 200.0f; p->bounds[2] = 200.0f;
    p->bounds[3] = -200.0f; p->bounds[4] = -200.0f; p->bounds[5] = -200.0f;
    p->m_LODStartDistance = 200.0f;
    p->m_LODIncrement = 7.0f;
    p->m_LODMaxDistance = 0x48435000;
    p->m_MipmapDistanceAdd = 0.0f;
    p->m_DrawIndexedDistance = 500.0f;
    nexus_Init(&p->m_Nexus, p);
    return p;
}

// Client.exe 0x37220.
void model_Destroy(Model *pModel)
{
    unsigned long i;
    ModelLoadView *p = (ModelLoadView *)pModel;
    ModelStringNodeCleanupView *stringNode, *nextStringNode;

    nexus_Term(&p->m_Nexus);
    for (i = 0; i < p->m_nAnims; ++i)
        // Read through pModel, not p: the code depends on it.
        model_TermAnimationRecord((ModelAnim_t *)&((ModelLoadView *)pModel)->m_Anims[i]);
    model_DestroyNode((ModelCleanupView *)((ModelLoadView *)pModel)->m_RootNode);

    stringNode = (ModelStringNodeCleanupView *)p->m_StringList;
    while (stringNode) {
        nextStringNode = stringNode->m_pNext;
        dfree(stringNode);
        stringNode = nextStringNode;
    }

    if (p->m_Anims) dfree(p->m_Anims);
    if (p->m_pTriUVs) dfree(p->m_pTriUVs);
    if (p->m_pSkinCoords) dfree(p->m_pSkinCoords);
    if (p->m_pVerts) dfree(p->m_pVerts);
    if (p->m_FlatNodeList) dfree(p->m_FlatNodeList);
    if (p->m_DNodeList) dfree(p->m_DNodeList);
    if (p->m_pTris) dfree(p->m_pTris);
    if (p->m_pTransforms) dfree(p->m_pTransforms);
    if (p->m_pLODVertStarts) dfree(p->m_pLODVertStarts);
    if (p->m_pStripIndices) dfree(p->m_pStripIndices);
    if (p->m_pStripLengths) dfree(p->m_pStripLengths);
    if (p->m_pStripTris) dfree(p->m_pStripTris);

    // Note: after a failed load these totals were never added, so they drop too low.
    g_ModelGeometryMemory -= p->m_GeometryMemory;
    g_ModelAnimationMemory -= p->m_AnimationMemory;
    dfree(pModel);
}

// A ModelNode as model_DestroyNode sees it.
struct ModelCleanupView {
    char pad00[0x20];
    void *m_pDeformVerts;
    unsigned long m_nDeformVerts;
    char pad28[8];
    ModelCleanupView *m_pChildren;
    unsigned long m_nChildren;
};

void model_DestroyNode(ModelCleanupView *p)
{
    unsigned long i;
    if (p->m_pDeformVerts) {
        dfree(p->m_pDeformVerts);
        p->m_pDeformVerts = 0;
    }
    p->m_nDeformVerts = 0;
    if (p->m_pChildren) {
        for (i = 0; i < p->m_nChildren; ++i) {
            model_DestroyNode(&p->m_pChildren[i]);
        }
        dfree(p->m_pChildren);
    }
}

void model_DestroyAnimNode(ModelNodeStorageView *p)
{
    unsigned long i;
    if (p->m_pKeyFrames) {
        dfree(p->m_pKeyFrames);
        p->m_pKeyFrames = 0;
    }
    if (p->m_pDeformVerts) {
        dfree(p->m_pDeformVerts);
        p->m_pDeformVerts = 0;
    }
    if (p->m_pChildren) {
        i = 0;
        if (i < ((ModelNodeStorageOwnerView *)p->m_pNode)->m_nChildren) {
            do {
                model_DestroyAnimNode(&p->m_pChildren[i]);
                ++i;
            } while (i < ((ModelNodeStorageOwnerView *)p->m_pNode)->m_nChildren);
        }
        dfree(p->m_pChildren);
        p->m_pChildren = 0;
    }
}

// Memory totals of all loaded models.
unsigned long g_ModelGeometryMemory=0, g_ModelAnimationMemory=0;

static unsigned long model_CalcNumNodes(ModelFlaggedNodeView *node, unsigned long flagsOnly)
{
    unsigned long count;
    unsigned long i;
    count = 1;
    if (flagsOnly && !(node->m_Flags & MNODE_DEFORM))
        count = 0;
    i = 0;
    if (i < node->m_nChildren) {
        do {
            count += model_CalcNumNodes(
                (ModelFlaggedNodeView *)((char *)node->m_pChildren + i * 0x38), flagsOnly);
            ++i;
        } while (i < node->m_nChildren);
    }
    return count;
}

// Fills the flat node list and numbers the nodes in traversal order.
static void model_FillNodeList(ModelFlaggedNodeOwnerView *owner,
                        ModelFlaggedNodeView *node, unsigned long *index)
{
    unsigned long i;
    ((ModelNode *)node)->m_NodeIndex = (unsigned short)*index;
    ((ModelFlaggedNodeView **)owner->m_FlatNodeList)[*index] = node;
    ++*index;

    i = 0;
    if (i < node->m_nChildren) {
        do {
            ModelFlaggedNodeView *child = (ModelFlaggedNodeView *)
                ((unsigned char *)node->m_pChildren + i * 0x38);
            model_FillNodeList(owner, child, index);
            ++i;
        } while (i < node->m_nChildren);
    }
}

static void model_FillDNodeList(ModelFlaggedNodeOwnerView *owner, ModelFlaggedNodeView *node, unsigned long *index)
{
    unsigned long i;
    if (node->m_Flags & MNODE_DEFORM) {
        ((void **)owner->m_DNodeList)[*index] = node;
        ++*index;
    }
    i = 0;
    if (i < node->m_nChildren) {
        do {
            model_FillDNodeList(owner,
                (ModelFlaggedNodeView *)((char *)node->m_pChildren + i * 0x38), index);
            ++i;
        } while (i < node->m_nChildren);
    }
}

// Fills an animation's flat node list, in the order of the model's. Server.dll 0x14a3e; Client.exe 0x37700.
static void model_FillAnimNodeList(ModelNodeArrayOwnerView *owner, ModelNodeStorageView *node, unsigned long *index)
{
    unsigned long i = 0;
    owner->m_pNodes[*index] = node;
    ++*index;
    if (((ModelNodeStorageOwnerView *)node->m_pNode)->m_nChildren <= 0) return;
    do {
        model_FillAnimNodeList(owner, (ModelNodeStorageView *)((char *)node->m_pChildren + i * sizeof(AnimNodeAnimationView)), index);
        ++i;
    } while (i < ((ModelNodeStorageOwnerView *)node->m_pNode)->m_nChildren);
}

static void model_FillAnimDNodeList(void *animation, ModelAnimNodeView *node, unsigned long *index)
{
    unsigned long i;
    if (((ModelAnimModelNodeFlagsView *)node->m_pNode)->m_Flags & MNODE_DEFORM) {
        ((ModelAnimNodeTableView *)animation)->m_pDNodes[*index] = node;
        ++*index;
    }
    i = 0;
    if (i < ((ModelAnimModelNodeFlagsView *)node->m_pNode)->m_nChildren) {
        do {
            model_FillAnimDNodeList(animation,
                (ModelAnimNodeView *)((char *)node->m_pChildren + i * sizeof(AnimNodeAnimationView)), index);
            ++i;
        } while (i < ((ModelAnimModelNodeFlagsView *)node->m_pNode)->m_nChildren);
    }
}

// Builds the flat node list; m_nNodeDWords is the size in DWORDs of one byte per node.
void model_BuildFlatNodeList(Model *pModel)
{
    ModelFlaggedNodeOwnerView *owner = (ModelFlaggedNodeOwnerView *)pModel;
    unsigned long size;
    unsigned long index;

    if (owner->m_FlatNodeList) {
        dfree(owner->m_FlatNodeList);
        owner->m_FlatNodeList = 0;
    }
    owner->m_nNodes =
        model_CalcNumNodes(&owner->m_RootNode, 0);
    size = owner->m_nNodes * 4;
    owner->m_FlatNodeList = dalloc(size);
    owner->m_GeometryMemory += size;
    index = 0;
    model_FillNodeList(owner, &owner->m_RootNode, &index);
    ((ModelLoadView *)pModel)->m_nNodeDWords =
        owner->m_nNodes >> 2;
    if (owner->m_nNodes & 3)
        ++((ModelLoadView *)pModel)->m_nNodeDWords;
}

void model_BuildDNodeList(ModelFlaggedNodeOwnerView *owner)
{
    unsigned long size;
    unsigned long index;
    if (owner->m_DNodeList) {
        dfree(owner->m_DNodeList);
        owner->m_DNodeList = 0;
    }
    owner->m_nDNodes = model_CalcNumNodes(&owner->m_RootNode, 1);
    size = owner->m_nNodes << 2;
    owner->m_DNodeList = dalloc(size);
    owner->m_GeometryMemory += size;
    index = 0;
    model_FillDNodeList(owner, &owner->m_RootNode, &index);
}

void model_BuildAnimNodeList(ModelNodeArrayCountView *pCountOwner, ModelNodeArrayOwnerView *pOwner)
{
    unsigned long size;
    unsigned long index;
    if (pOwner->m_pNodes) {
        dfree(pOwner->m_pNodes);
        pOwner->m_pNodes = 0;
    }
    size = pCountOwner->m_nNodes << 2;
    pOwner->m_pNodes = (ModelNodeStorageView **)dalloc(size);
    pCountOwner->m_AnimationMemory += size;
    index = 0;
    model_FillAnimNodeList(pOwner, &pOwner->m_RootNode, &index);
}

void model_BuildAnimDNodeList(ModelAnimNodeOwnerView *model, ModelAnimNodeTableView *animation)
{
    unsigned long size;
    unsigned long index;
    if (animation->m_pDNodes) {
        dfree(animation->m_pDNodes);
        animation->m_pDNodes = 0;
    }
    size = model->m_nDNodes << 2;
    animation->m_pDNodes = (ModelAnimNodeView **)dalloc(size);
    model->m_AnimationMemory += size;
    index = 0;
    model_FillAnimDNodeList(animation, (ModelAnimNodeView *)((ModelLoadAnimationView *)animation)->m_RootNode, &index);
}

void model_BuildTransformList(ModelAnimArrayStorageView *p)
{
    unsigned long size;
    if (p->m_pTransforms) {
        dfree(p->m_pTransforms);
        p->m_pTransforms = 0;
    }
    p->m_nTransforms = p->m_nNodes;
    size = p->m_nNodes << 6;
    p->m_pTransforms = dalloc(size);
    p->m_AnimationMemory += size;
}

