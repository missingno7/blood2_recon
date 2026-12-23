// Loads, initializes, and frees models. The Shogo Mac build names model_load.cpp in model_GetSkinCoordinates.
// The section scan follows AVP2-Reconstructed src/model/model_load.cpp. Names follow Shogo symbols.
// Reconstructed source, not original Monolith source.
#include <string.h>
#include "bdefs.h"
#include "de_memory.h"
#include "dstream.h"
#include "model_ops.h"

#include "model_lt1.h"
#include "matrix_ops.h"
#include <math.h>
#include "nexus.h"

#define MNODE_DEFORM 4 // OURS name. The node has deforming vertices and its own transform.

DMatrix *model_CreateTransforms(Model *pModel, ModelAnim *pAnimA, ModelAnim *pAnimB,
                              unsigned long frameA, unsigned long frameB,
                              float fraction, DMatrix *pOutputMatrices);
Model *model_Create();
void model_Destroy(Model *pModel);
void model_DestroyNode(ModelNode *pNode);
void model_TermAnimationRecord(ModelAnim *pAnim);

// OURS: declarations for calls made before the definitions below.
void model_BuildFlatNodeList(Model *pModel);
void model_BuildDNodeList(Model *owner);
void model_BuildAnimNodeList(Model *pModel, ModelAnim *pAnim);
void model_BuildAnimDNodeList(Model *model, ModelAnim *animation);
void model_BuildTransformList(Model *p);

// Memory totals of all loaded models.
unsigned long g_ModelGeometryMemory=0, g_ModelAnimationMemory=0;

static int model_InternalLoad(Model *pModel, DStream *pStream);
static void model_GetSkinCoordinates(Model *pModel, unsigned long animationIndex,
                                     unsigned long iKeyFrame);
static void model_LoadGeometry(Model *pModel, DStream *pStream);
static void model_LoadNode(Model *pModel, ModelNode *pNode, DStream *pStream);
static void model_LoadAnim(Model *pModel, ModelAnim *pAnim, DStream *pStream);
static void model_LoadAnimNode(Model *pModel,
                               ModelAnim *pAnimation,
                               AnimNode *pNode,
                               AnimNode *pParent,
                               ModelNode *pModelNode,
                               DStream *pStream);
static int model_SeekToSection(DStream *stream, char *sectionName);
static unsigned long model_CalcNumNodes(ModelNode *node, unsigned long flagsOnly);
static void model_FillNodeList(Model *owner,
                        ModelNode *node, unsigned long *index);
static void model_FillDNodeList(Model *owner, ModelNode *node, unsigned long *index);
static void model_FillAnimNodeList(ModelAnim *owner, AnimNode *node, unsigned long *index);
static void model_FillAnimDNodeList(ModelAnim *animation, AnimNode *node, unsigned long *index);

// Gives every vertex the skin coordinates of a triangle corner that uses it. The vertices added for LOD
// (from m_nBaseVerts on) copy the coordinates of the vertex they replace. Client.exe 0x36070.
void model_SetDefaultTCoords(Model *pModel)
{
    unsigned long i, j;
    float *coords = pModel->m_pTriUVs;

    for (i = 0; i < pModel->m_nTris; ++i) {
        WORD *indices = pModel->m_pTris[i].m_Indices;
        for (j = 0; j < 3; ++j) {
            pModel->m_pVerts[*indices].m_U = coords[0];
            pModel->m_pVerts[*indices].m_V = coords[1];
            coords += 2;
            ++indices;
        }
    }

    for (i = pModel->m_nBaseVerts; i < pModel->m_nVerts; ++i) {
        pModel->m_pVerts[i].m_U =
            pModel->m_pVerts[pModel->m_pVerts[i].m_iReplaced0].m_U;
        pModel->m_pVerts[i].m_V =
            pModel->m_pVerts[pModel->m_pVerts[i].m_iReplaced0].m_V;
    }
}

// Returns 0 on a bad file or a stream error.
Model *model_Load(DStream *pStream)
{
    Model *pModel = model_Create();
    if (!model_InternalLoad(pModel, pStream)) { model_Destroy(pModel); return 0; }
    if (pStream->ErrorStatus() != 0) { model_Destroy(pModel); return 0; }
    g_ModelGeometryMemory += pModel->m_GeometryMemory;
    g_ModelAnimationMemory += pModel->m_AnimationMemory;
    return pModel;
}

// Loads the MonolithExport Model File v6 format. Server.dll 0x13906, Client.exe 0x361e0.
static int model_InternalLoad(Model *pModel, DStream *pStream)
{
    char header[100], command[500];
    unsigned long i;
    unsigned short triangleIndex;
    if (!model_SeekToSection(pStream, "Header")) return 0;
    pStream->ReadString(header, sizeof(header));
    if (strcmp(header, "MonolithExport Model File v6")) return 0;
    pStream->ReadString(command, sizeof(command));
    pModel->m_CommandString = model_AddToStringList(pModel, command);
    model_ParseCommandString(pModel);
    if (!model_SeekToSection(pStream, "Geometry")) return 0;
    pStream->Read(&pModel->m_MinBounds, 12);
    pStream->Read(&pModel->m_MaxBounds, 12);
    model_LoadGeometry(pModel, pStream);
    if (!model_SeekToSection(pStream, "Nodes")) return 0;
    model_LoadNode(pModel, &pModel->m_RootNode, pStream);
    model_BuildFlatNodeList(pModel);
    model_BuildDNodeList(pModel);
    model_BuildTransformList(pModel);
    if (!model_SeekToSection(pStream, "Animation")) return 0;
    *pStream >> pModel->m_nAnims;
    pModel->m_Anims = (ModelAnim *)dalloc(
        pModel->m_nAnims * sizeof(ModelAnim));
    memset(pModel->m_Anims, 0,
        pModel->m_nAnims * sizeof(ModelAnim));
    pModel->m_AnimationMemory +=
        pModel->m_nAnims * sizeof(ModelAnim);
    for (i = 0; i < pModel->m_nAnims; ++i) {
        model_LoadAnim(pModel, &pModel->m_Anims[i], pStream);
        model_BuildAnimNodeList(pModel,
            &pModel->m_Anims[i]);
        model_BuildAnimDNodeList(pModel,
            &pModel->m_Anims[i]);
    }
    pModel->m_pSkinCoords = (float *)dalloc(pModel->m_nTris * 24);
    pModel->m_GeometryMemory += pModel->m_nTris * 24;
    model_GetSkinCoordinates(pModel, 0, 0);
    // The model bounds are the union of the animation bounds.
    VEC_SET(pModel->m_MinBounds, 200.0f, 200.0f, 200.0f);
    VEC_NEGATE(pModel->m_MaxBounds, pModel->m_MinBounds);
    for (i = 0; i < pModel->m_nAnims; ++i) {
        VEC_MIN(pModel->m_MinBounds, pModel->m_MinBounds, pModel->m_Anims[i].m_MinBounds);
        VEC_MAX(pModel->m_MaxBounds, pModel->m_MaxBounds, pModel->m_Anims[i].m_MaxBounds);
    }
    if (VEC_MAGSQR(pModel->m_MinBounds) > VEC_MAGSQR(pModel->m_MaxBounds))
        pModel->m_Radius = VEC_MAG(pModel->m_MinBounds);
    else
        pModel->m_Radius = VEC_MAG(pModel->m_MaxBounds);
    if (model_SeekToSection(pStream, "AnimDims")) {
        for (i = 0; i < pModel->m_nAnims; ++i)
            pStream->Read(&pModel->m_Anims[i].m_vDims, 12);
    }
    if (model_SeekToSection(pStream, "TriStrips")) {
        *pStream >> pModel->m_nStripIndices;
        pModel->m_pStripIndices = (unsigned short *)dalloc(pModel->m_nStripIndices * 2);
        pStream->Read(pModel->m_pStripIndices, pModel->m_nStripIndices * 2);
        *pStream >> pModel->m_nStrips;
        pModel->m_pStripLengths = (unsigned long *)dalloc(pModel->m_nStrips * 4);
        pStream->Read(pModel->m_pStripLengths, pModel->m_nStrips * 4);
        *pStream >> pModel->m_nStripTris;
        pModel->m_pStripTris = (ModelTri **)dalloc(pModel->m_nStripTris * 4);
        for (i = 0; i < pModel->m_nStripTris; ++i) {
            *pStream >> triangleIndex;
            pModel->m_pStripTris[i] = pModel->m_pTris + triangleIndex;
        }
        for (i = 0; i < pModel->m_nBaseVerts; ++i) {
            pStream->Read(&pModel->m_pVerts[i].m_U, 4);
            pStream->Read(&pModel->m_pVerts[i].m_V, 4);
        }
    }
    model_SetDefaultTCoords(pModel);
    return 1;
}

static void model_GetSkinCoordinates(Model *pModel, unsigned long animationIndex,
                                     unsigned long iKeyFrame)
{
    ModelAnim *pAnim = pModel->m_Anims + animationIndex;
    AnimKeyFrame *key = pAnim->m_KeyFrames + iKeyFrame;
    model_CreateTransforms(pModel, pAnim, pAnim,
                         iKeyFrame, iKeyFrame, 0.0f, pModel->m_pTransforms);

    float *coords = pModel->m_pSkinCoords;
    ModelTri *pCurTri = pModel->m_pTris;
    ModelTri *pEndTri = pCurTri + pModel->m_nTris;
    DVector points[3];
    unsigned long corner;
    DVector cross, edge1, edge2;
    for (; pCurTri < pEndTri; ++pCurTri) {
        for (corner = 0; corner < 3; ++corner) {
            ModelVert_t *vertex =
                pModel->m_pVerts + pCurTri->m_Indices[corner];
            // The vertex follows the transform of its node.
            DMatrix *pMatrix = &pModel->m_pTransforms[vertex->m_iNode];
            MatVMul(&points[corner], pMatrix, &vertex->m_Pos);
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
    unsigned long i, j, bytes;
    ModelTri *pFace;
    ModelVert_t *pVertex;
    float *coords;

    *pStream >> pModel->m_nLODs;
    bytes = pModel->m_nLODs * 2 + 2;
    pModel->m_pLODVertStarts = (WORD *)dalloc(bytes);
    pModel->m_GeometryMemory += bytes;
    pStream->Read(pModel->m_pLODVertStarts, bytes);

    *pStream >> pModel->m_nTris;
    pModel->m_pTris = (ModelTri *)dalloc(pModel->m_nTris * sizeof(ModelTri));
    pModel->m_GeometryMemory += pModel->m_nTris * sizeof(ModelTri);
    pModel->m_pTriUVs = (float *)dalloc(pModel->m_nTris * 24);
    pFace = pModel->m_pTris;
    coords = pModel->m_pTriUVs;
    for (i = 0; i < pModel->m_nTris; ++i) {
        for (j = 0; j < 3; ++j) {
            *pStream >> coords[0];
            *pStream >> coords[1];
            coords[0] = DCLAMP(coords[0], 0.0001f, 0.9999f);
            coords[1] = DCLAMP(coords[1], 0.0001f, 0.9999f);
            coords += 2;
        }
        *pStream >> pFace->m_Indices[0];
        *pStream >> pFace->m_Indices[1];
        *pStream >> pFace->m_Indices[2];
        *pStream >> pFace->m_Unknown06[0];
        *pStream >> pFace->m_Unknown06[1];
        *pStream >> pFace->m_Unknown06[2];
        ++pFace;
    }

    *pStream >> pModel->m_nVerts;
    *pStream >> pModel->m_nBaseVerts;
    pModel->m_pVerts = (ModelVert_t *)dalloc(pModel->m_nVerts * sizeof(*pVertex));
    pModel->m_GeometryMemory += pModel->m_nVerts * sizeof(*pVertex);
    pVertex = pModel->m_pVerts;
    for (i = 0; i < pModel->m_nVerts; ++i) {
        pStream->Read(&pVertex->m_Pos, 12);
        *pStream >> pVertex->m_Normal[0];
        *pStream >> pVertex->m_Normal[1];
        *pStream >> pVertex->m_Normal[2];
        *pStream >> pVertex->m_iNode;
        *pStream >> pVertex->m_iReplaced0;
        *pStream >> pVertex->m_iReplaced1;
        ++pVertex;
    }

    unsigned long triangleCount = pModel->m_nTris;
    pFace = pModel->m_pTris;
    for (i = 0; i < triangleCount; ++i) {
        pFace->m_iNode =
            pModel->m_pVerts[pFace->m_Indices[0]].m_iNode;
        ++pFace;
    }
}

// Reads a node and its children. Client.exe 0x36c30 / Server.dll 0x1415e.
// No error checks: model_Load looks at the stream status after the whole load.
static void model_LoadNode(Model *pModel, ModelNode *pNode, DStream *pStream)
{
    char name[0x1f4];
    unsigned long childBytes;
    unsigned long i;

    *pStream >> pNode->m_MinBounds;
    *pStream >> pNode->m_MaxBounds;
    pStream->ReadString(name, sizeof(name));
    pNode->m_pName = model_AddToStringList(pModel, name);
    *pStream >> pNode->m_NodeIndex;
    *pStream >> pNode->m_Flags;
    *pStream >> pNode->m_nDeformVerts;
    pNode->m_pDeformVerts = (WORD *)dalloc(pNode->m_nDeformVerts * 2);
    pStream->Read(pNode->m_pDeformVerts, pNode->m_nDeformVerts * 2);
    *pStream >> pNode->m_nChildren;

    childBytes = pNode->m_nChildren * sizeof(*pNode->m_pChildren);
    pNode->m_pChildren = (ModelNode *)dalloc(childBytes);
    pModel->m_GeometryMemory += childBytes;
    memset(pNode->m_pChildren, 0, childBytes);
    for (i = 0; i < pNode->m_nChildren; ++i)
        model_LoadNode(pModel, &pNode->m_pChildren[i], pStream);
}

// Reads one animation: name, length, bounds, key frames and node tree. Client.exe 0x36d60.
static void model_LoadAnim(Model *pModel, ModelAnim *pAnim, DStream *pStream)
{
    char name[0x1f5];
    unsigned long i, keyBytes;
    AnimKeyFrame *keys;

    pStream->ReadString(name, sizeof(name));
    pAnim->m_pName = model_AddToStringList(pModel, name);
    pStream->Read(&pAnim->m_AnimLength, 4);
    pStream->Read(&pAnim->m_MinBounds, 12);
    pStream->Read(&pAnim->m_MaxBounds, 12);

    // The radius is the longer of the two bound vectors.
    if (VEC_MAGSQR(pAnim->m_MinBounds) > VEC_MAGSQR(pAnim->m_MaxBounds))
        pAnim->m_Radius = VEC_MAG(pAnim->m_MinBounds);
    else
        pAnim->m_Radius = VEC_MAG(pAnim->m_MaxBounds);

    pStream->Read(&pAnim->m_nKeyFrames, 4);
    keyBytes = pAnim->m_nKeyFrames * sizeof(AnimKeyFrame);
    pAnim->m_KeyFrames = (AnimKeyFrame *)dalloc(keyBytes);
    pModel->m_AnimationMemory += keyBytes;
    for (i = 0; i < pAnim->m_nKeyFrames; ++i) {
        keys = &pAnim->m_KeyFrames[i];
        pStream->Read(&keys->m_Time, 4);
        pStream->Read(&keys->m_MinBounds, 12);
        pStream->Read(&keys->m_MaxBounds, 12);
        pStream->ReadString(name, sizeof(name));
        keys->m_pString = model_AddToStringList(pModel, name);
        keys->m_KeyType = 0;       // position key; the callback fields are left unset
    }

    if (pAnim->m_nKeyFrames) {
        // The dims are the farther extent of the first key frame on each axis.
        keys = pAnim->m_KeyFrames;
        pAnim->m_vDims.x = DMAX(-keys->m_MinBounds.x, keys->m_MaxBounds.x);
        pAnim->m_vDims.y = DMAX(-keys->m_MinBounds.y, keys->m_MaxBounds.y);
        pAnim->m_vDims.z = DMAX(-keys->m_MinBounds.z, keys->m_MaxBounds.z);
    }

    model_LoadAnimNode(pModel, pAnim,
        &pAnim->m_RootNode, 0,
        &pModel->m_RootNode, pStream);
}

static void model_LoadAnimNode(Model *pModel,
                               ModelAnim *pAnimation,
                               AnimNode *pNode,
                               AnimNode *pParent,
                               ModelNode *pModelNode,
                               DStream *pStream)
{
    unsigned long i, size;

    pNode->m_pAnim = pAnimation;
    pNode->m_pNode = pModelNode;
    pNode->m_pParent = pParent;

    // Key frames, then 3 bytes per deforming vertex per key frame, then scale and translation.
    pNode->m_pKeyFrames = (NodeKeyFrame_t *)dalloc(pAnimation->m_nKeyFrames * sizeof(NodeKeyFrame_t));
    for (i = 0; i < pAnimation->m_nKeyFrames; ++i)
        pStream->Read(&pNode->m_pKeyFrames[i], sizeof(NodeKeyFrame_t));

    size = pNode->m_pNode->m_nDeformVerts * pNode->m_pAnim->m_nKeyFrames * 3;
    pNode->m_pDeformVerts = (BYTE *)dalloc(size);
    pStream->Read(pNode->m_pDeformVerts, size);
    pStream->Read(&pNode->m_Scale, 12);
    pStream->Read(&pNode->m_Translation, 12);

    pModel->m_AnimationMemory += sizeof(AnimNode);
    pModel->m_AnimationMemory += pAnimation->m_nKeyFrames * sizeof(NodeKeyFrame_t) + size;

    if (pModelNode->m_nChildren) {
        pNode->m_pChildren = (AnimNode *)dalloc(pModelNode->m_nChildren * sizeof(AnimNode));
        memset(pNode->m_pChildren, 0, pModelNode->m_nChildren * sizeof(AnimNode));
        for (i = 0; i < pModelNode->m_nChildren; ++i) {
            model_LoadAnimNode(pModel, pAnimation,
                &pNode->m_pChildren[i],
                pNode,
                &pModelNode->m_pChildren[i],
                pStream);
        }
    }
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

Model *model_Create()
{
    Model *p = (Model *)dalloc(sizeof(Model));
    memset(p, 0, sizeof(Model));
    p->m_GeometryMemory += sizeof(Model);
    p->m_pFilename = "";
    p->m_CommandString = "";
    p->m_Link.m_pData = p;
    VEC_SET(p->m_MinBounds, 200.0f, 200.0f, 200.0f);
    VEC_SET(p->m_MaxBounds, -200.0f, -200.0f, -200.0f);
    p->m_LODStartDistance = 200.0f;
    p->m_LODIncrement = 7.0f;
    p->m_LODMaxDistance = 200000.0f;
    p->m_MipmapDistanceAdd = 0.0f;
    p->m_DrawIndexedDistance = 500.0f;
    nexus_Init(&p->m_Nexus, p);
    return p;
}

// Client.exe 0x37220.
void model_Destroy(Model *pModel)
{
    unsigned long i;
    ModelString *stringNode, *nextStringNode;

    nexus_Term(&pModel->m_Nexus);
    for (i = 0; i < pModel->m_nAnims; ++i)
        model_TermAnimationRecord(&pModel->m_Anims[i]);
    model_DestroyNode(&pModel->m_RootNode);

    stringNode = pModel->m_StringList;
    while (stringNode) {
        nextStringNode = stringNode->m_pNext;
        dfree(stringNode);
        stringNode = nextStringNode;
    }

    if (pModel->m_Anims) dfree(pModel->m_Anims);
    if (pModel->m_pTriUVs) dfree(pModel->m_pTriUVs);
    if (pModel->m_pSkinCoords) dfree(pModel->m_pSkinCoords);
    if (pModel->m_pVerts) dfree(pModel->m_pVerts);
    if (pModel->m_FlatNodeList) dfree(pModel->m_FlatNodeList);
    if (pModel->m_DNodeList) dfree(pModel->m_DNodeList);
    if (pModel->m_pTris) dfree(pModel->m_pTris);
    if (pModel->m_pTransforms) dfree(pModel->m_pTransforms);
    if (pModel->m_pLODVertStarts) dfree(pModel->m_pLODVertStarts);
    if (pModel->m_pStripIndices) dfree(pModel->m_pStripIndices);
    if (pModel->m_pStripLengths) dfree(pModel->m_pStripLengths);
    if (pModel->m_pStripTris) dfree(pModel->m_pStripTris);

    // Note: after a failed load these totals were never added, so they drop too low.
    g_ModelGeometryMemory -= pModel->m_GeometryMemory;
    g_ModelAnimationMemory -= pModel->m_AnimationMemory;
    dfree(pModel);
}

void model_DestroyNode(ModelNode *p)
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

void model_DestroyAnimNode(AnimNode *p)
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
        for (i = 0; i < p->m_pNode->m_nChildren; ++i) {
            model_DestroyAnimNode(&p->m_pChildren[i]);
        }
        dfree(p->m_pChildren);
        p->m_pChildren = 0;
    }
}

// Builds the flat node list; m_nNodeDWords is the size in DWORDs of one byte per node.
void model_BuildFlatNodeList(Model *pModel)
{
    unsigned long size;
    unsigned long index;

    if (pModel->m_FlatNodeList) {
        dfree(pModel->m_FlatNodeList);
        pModel->m_FlatNodeList = 0;
    }
    pModel->m_nNodes =
        model_CalcNumNodes(&pModel->m_RootNode, 0);
    size = pModel->m_nNodes * 4;
    pModel->m_FlatNodeList = (ModelNode **)dalloc(size);
    pModel->m_GeometryMemory += size;
    index = 0;
    model_FillNodeList(pModel, &pModel->m_RootNode, &index);
    pModel->m_nNodeDWords =
        pModel->m_nNodes >> 2;
    if (pModel->m_nNodes & 3)
        ++pModel->m_nNodeDWords;
}

static unsigned long model_CalcNumNodes(ModelNode *node, unsigned long flagsOnly)
{
    unsigned long count;
    unsigned long i;
    count = 1;
    if (flagsOnly && !(node->m_Flags & MNODE_DEFORM))
        count = 0;
    for (i = 0; i < node->m_nChildren; ++i) {
            count += model_CalcNumNodes(
                &node->m_pChildren[i], flagsOnly);
    }
    return count;
}

// Fills the flat node list and numbers the nodes in traversal order.
static void model_FillNodeList(Model *owner,
                        ModelNode *node, unsigned long *index)
{
    unsigned long i;
    node->m_NodeIndex = (unsigned short)*index;
    owner->m_FlatNodeList[*index] = node;
    ++*index;

    for (i = 0; i < node->m_nChildren; ++i) {
        ModelNode *child = &node->m_pChildren[i];
        model_FillNodeList(owner, child, index);
    }
}

void model_BuildDNodeList(Model *owner)
{
    unsigned long size;
    unsigned long index;
    if (owner->m_DNodeList) {
        dfree(owner->m_DNodeList);
        owner->m_DNodeList = 0;
    }
    owner->m_nDNodes = model_CalcNumNodes(&owner->m_RootNode, 1);
    size = owner->m_nNodes << 2;
    owner->m_DNodeList = (ModelNode **)dalloc(size);
    owner->m_GeometryMemory += size;
    index = 0;
    model_FillDNodeList(owner, &owner->m_RootNode, &index);
}

static void model_FillDNodeList(Model *owner, ModelNode *node, unsigned long *index)
{
    unsigned long i;
    if (node->m_Flags & MNODE_DEFORM) {
        owner->m_DNodeList[*index] = node;
        ++*index;
    }
    for (i = 0; i < node->m_nChildren; ++i) {
        model_FillDNodeList(owner,
            &node->m_pChildren[i], index);
    }
}

void model_BuildAnimNodeList(Model *pModel, ModelAnim *pAnim)
{
    unsigned long size;
    unsigned long index;
    if (pAnim->m_pNodes) {
        dfree(pAnim->m_pNodes);
        pAnim->m_pNodes = 0;
    }
    size = pModel->m_nNodes << 2;
    pAnim->m_pNodes = (AnimNode **)dalloc(size);
    pModel->m_AnimationMemory += size;
    index = 0;
    model_FillAnimNodeList(pAnim, &pAnim->m_RootNode, &index);
}

// Fills an animation's flat node list, in the order of the model's. Server.dll 0x14a3e; Client.exe 0x37700.
static void model_FillAnimNodeList(ModelAnim *owner, AnimNode *node, unsigned long *index)
{
    unsigned long i;
    owner->m_pNodes[*index] = node;
    ++*index;
    for (i = 0; i < node->m_pNode->m_nChildren; ++i) {
        model_FillAnimNodeList(owner, &node->m_pChildren[i], index);
    }
}

void model_BuildAnimDNodeList(Model *model, ModelAnim *animation)
{
    unsigned long size;
    unsigned long index;
    if (animation->m_pDNodes) {
        dfree(animation->m_pDNodes);
        animation->m_pDNodes = 0;
    }
    size = model->m_nDNodes << 2;
    animation->m_pDNodes = (AnimNode **)dalloc(size);
    model->m_AnimationMemory += size;
    index = 0;
    model_FillAnimDNodeList(animation, &animation->m_RootNode, &index);
}

static void model_FillAnimDNodeList(ModelAnim *animation, AnimNode *node, unsigned long *index)
{
    unsigned long i;
    if (node->m_pNode->m_Flags & MNODE_DEFORM) {
        animation->m_pDNodes[*index] = node;
        ++*index;
    }
    for (i = 0; i < node->m_pNode->m_nChildren; ++i) {
        model_FillAnimDNodeList(animation,
            &node->m_pChildren[i], index);
    }
}

void model_BuildTransformList(Model *p)
{
    unsigned long size;
    if (p->m_pTransforms) {
        dfree(p->m_pTransforms);
        p->m_pTransforms = 0;
    }
    p->m_nTransforms = p->m_nNodes;
    size = p->m_nNodes << 6;
    p->m_pTransforms = (DMatrix *)dalloc(size);
    p->m_AnimationMemory += size;
}
