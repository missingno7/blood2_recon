// Loads, initializes, and frees models. The Shogo Mac build names model_load.cpp in model_GetSkinCoordinates.
// The section scan follows AVP2-Reconstructed src/model/model_load.cpp. Names follow Shogo symbols.
// Reconstructed source, not original Monolith source.
#include <string.h>
#include "bdefs.h"
#include "StdLith.h"
#include "dstream.h"

#include "model_lt1.h"
#include "matrix_ops.h"
#include <math.h>
#include "nexus.h"

// OURS: model list builders and loader declarations.
void model_BuildFlatNodeList(Model *pModel);
void model_BuildDNodeList(Model *owner);
void model_BuildAnimNodeList(Model *pModel, ModelAnim *pAnim);
void model_BuildAnimDNodeList(Model *model, ModelAnim *animation);
void model_BuildTransformList(Model *pModel);
Model *model_Create();
void model_Destroy(Model *pModel);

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
static int model_SeekToSection(DStream *pStream, char *sectionName);

// Gives every vertex the skin coordinates of a triangle corner that uses it. The vertices added for LOD
// (from m_nBaseVerts on) copy the coordinates of the vertex they replace. Client.exe 0x36070.
void model_SetDefaultTCoords(Model *pModel)
{
    unsigned long i, j;
    float *coords = pModel->m_pTriUVs;

    for (i = 0; i < pModel->m_nTris; ++i) {
        ModelTri *triangle = &pModel->m_pTris[i];
        for (j = 0; j < 3; ++j) {
            pModel->m_pVerts[triangle->m_Indices[j]].m_U = coords[0];
            pModel->m_pVerts[triangle->m_Indices[j]].m_V = coords[1];
            coords += 2;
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
    STREAM_READ(pModel->m_MinBounds);
    STREAM_READ(pModel->m_MaxBounds);
    model_LoadGeometry(pModel, pStream);
    if (!model_SeekToSection(pStream, "Nodes")) return 0;
    model_LoadNode(pModel, &pModel->m_RootNode, pStream);
    model_BuildFlatNodeList(pModel);
    model_BuildDNodeList(pModel);
    model_BuildTransformList(pModel);
    if (!model_SeekToSection(pStream, "Animation")) return 0;
    STREAM_READ(pModel->m_nAnims);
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
    pModel->m_pSkinCoords = (float *)dalloc(pModel->m_nTris * sizeof(float) * 2 * 3);
    pModel->m_GeometryMemory += pModel->m_nTris * sizeof(float) * 2 * 3;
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
            STREAM_READ(pModel->m_Anims[i].m_vDims);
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
            STREAM_READ(pModel->m_pVerts[i].m_U);
            STREAM_READ(pModel->m_pVerts[i].m_V);
        }
    }
    model_SetDefaultTCoords(pModel);
    return 1;
}

static void model_GetSkinCoordinates(Model *pModel, unsigned long iAnim,
                                     unsigned long iKeyFrame)
{
    // Local order from Shogo debug 0x2f12d.
    DVector edge1, edge2;
    ModelAnim *pAnim;
    ModelTri *pEndTri;
    ModelVert_t *vertex;
    DMatrix *pMatrix;
    float *coords;
    unsigned long corner;
    DVector cross;
    DVector points[3];
    AnimKeyFrame *key;
    int positiveArea;
    float u, v;
    ModelTri *pCurTri;

    ASSERT(iAnim < pModel->m_nAnims);
    pAnim = pModel->m_Anims + iAnim;
    ASSERT(iKeyFrame < pAnim->m_nKeyFrames);
    key = pAnim->m_KeyFrames + iKeyFrame;
    model_CreateTransforms(pModel, pAnim, pAnim,
                           iKeyFrame, iKeyFrame, 0.0f, pModel->m_pTransforms);

    coords = pModel->m_pSkinCoords;
    pCurTri = pModel->m_pTris;
    pEndTri = pCurTri + pModel->m_nTris;
    for (; pCurTri < pEndTri; ++pCurTri) {
        for (corner = 0; corner < 3; ++corner) {
            vertex =
                pModel->m_pVerts + pCurTri->m_Indices[corner];
            // The vertex follows the transform of its node.
            pMatrix = &pModel->m_pTransforms[vertex->m_iNode];
            MatVMul(&points[corner], pMatrix, &vertex->m_Pos);
        }
        VEC_SUB(edge1, points[2], points[0]);
        VEC_SUB(edge2, points[1], points[0]);
        VEC_CROSS(cross, edge1, edge2);
        positiveArea = cross.z > 0.0f;
        for (corner = 0; corner < 3; ++corner) {
            u = (points[corner].x - key->m_MinBounds.x) /
                      (key->m_MaxBounds.x - key->m_MinBounds.x);
            v = (points[corner].y - key->m_MinBounds.y) /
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

    STREAM_READ(pModel->m_nLODs);
    bytes = pModel->m_nLODs * 2 + 2;
    pModel->m_pLODVertStarts = (WORD *)dalloc(bytes);
    pModel->m_GeometryMemory += bytes;
    pStream->Read(pModel->m_pLODVertStarts, bytes);

    STREAM_READ(pModel->m_nTris);
    pModel->m_pTris = (ModelTri *)dalloc(pModel->m_nTris * sizeof(ModelTri));
    pModel->m_GeometryMemory += pModel->m_nTris * sizeof(ModelTri);
    bytes = pModel->m_nTris * sizeof(float) * 2 * 3;
    pModel->m_pTriUVs = (float *)dalloc(bytes);
    pFace = pModel->m_pTris;
    coords = pModel->m_pTriUVs;
    for (i = 0; i < pModel->m_nTris; ++i) {
        for (j = 0; j < 3; ++j) {
            STREAM_READ(coords[0]);
            STREAM_READ(coords[1]);
            coords[0] = DCLAMP(coords[0], 0.0001f, 0.9999f);
            coords[1] = DCLAMP(coords[1], 0.0001f, 0.9999f);
            coords += 2;
        }
        STREAM_READ(pFace->m_Indices[0]);
        STREAM_READ(pFace->m_Indices[1]);
        STREAM_READ(pFace->m_Indices[2]);
        STREAM_READ(pFace->m_Unknown06[0]);
        STREAM_READ(pFace->m_Unknown06[1]);
        STREAM_READ(pFace->m_Unknown06[2]);
        ++pFace;
    }

    STREAM_READ(pModel->m_nVerts);
    STREAM_READ(pModel->m_nBaseVerts);
    pModel->m_pVerts = (ModelVert_t *)dalloc(pModel->m_nVerts * sizeof(*pVertex));
    pModel->m_GeometryMemory += pModel->m_nVerts * sizeof(*pVertex);
    pVertex = pModel->m_pVerts;
    for (i = 0; i < pModel->m_nVerts; ++i) {
        STREAM_READ(pVertex->m_Pos);
        STREAM_READ(pVertex->m_Normal[0]);
        STREAM_READ(pVertex->m_Normal[1]);
        STREAM_READ(pVertex->m_Normal[2]);
        STREAM_READ(pVertex->m_iNode);
        STREAM_READ(pVertex->m_iReplaced0);
        STREAM_READ(pVertex->m_iReplaced1);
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

    STREAM_READ(pNode->m_MinBounds);
    STREAM_READ(pNode->m_MaxBounds);
    pStream->ReadString(name, sizeof(name));
    pNode->m_pName = model_AddToStringList(pModel, name);
    STREAM_READ(pNode->m_NodeIndex);
    STREAM_READ(pNode->m_Flags);
    STREAM_READ(pNode->m_nDeformVerts);
    pNode->m_pDeformVerts = (WORD *)dalloc(pNode->m_nDeformVerts * 2);
    pStream->Read(pNode->m_pDeformVerts, pNode->m_nDeformVerts * 2);
    STREAM_READ(pNode->m_nChildren);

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
    STREAM_READ(pAnim->m_AnimLength);
    STREAM_READ(pAnim->m_MinBounds);
    STREAM_READ(pAnim->m_MaxBounds);

    // The radius is the longer of the two bound vectors.
    if (VEC_MAGSQR(pAnim->m_MinBounds) > VEC_MAGSQR(pAnim->m_MaxBounds))
        pAnim->m_Radius = VEC_MAG(pAnim->m_MinBounds);
    else
        pAnim->m_Radius = VEC_MAG(pAnim->m_MaxBounds);

    STREAM_READ(pAnim->m_nKeyFrames);
    keyBytes = pAnim->m_nKeyFrames * sizeof(AnimKeyFrame);
    pAnim->m_KeyFrames = (AnimKeyFrame *)dalloc(keyBytes);
    pModel->m_AnimationMemory += keyBytes;
    for (i = 0; i < pAnim->m_nKeyFrames; ++i) {
        keys = &pAnim->m_KeyFrames[i];
        STREAM_READ(keys->m_Time);
        STREAM_READ(keys->m_MinBounds);
        STREAM_READ(keys->m_MaxBounds);
        pStream->ReadString(name, sizeof(name));
        keys->m_pString = model_AddToStringList(pModel, name);
        keys->m_KeyType = 0;       // position key; the callback fields are left unset
    }

    if (pAnim->m_nKeyFrames) {
        // The dims are the farther extent of the first key frame on each axis.
        pAnim->m_vDims.x = DMAX(-pAnim->m_KeyFrames[0].m_MinBounds.x, pAnim->m_KeyFrames[0].m_MaxBounds.x);
        pAnim->m_vDims.y = DMAX(-pAnim->m_KeyFrames[0].m_MinBounds.y, pAnim->m_KeyFrames[0].m_MaxBounds.y);
        pAnim->m_vDims.z = DMAX(-pAnim->m_KeyFrames[0].m_MinBounds.z, pAnim->m_KeyFrames[0].m_MaxBounds.z);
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
        STREAM_READ(pNode->m_pKeyFrames[i]);

    size = (pNode->m_pAnim->m_nKeyFrames * 3) * pNode->m_pNode->m_nDeformVerts;
    pNode->m_pDeformVerts = (BYTE *)dalloc(size);
    pStream->Read(pNode->m_pDeformVerts, size);
    STREAM_READ(pNode->m_Scale);
    STREAM_READ(pNode->m_Translation);

    pModel->m_AnimationMemory += sizeof(AnimNode);
    pModel->m_AnimationMemory += pAnimation->m_nKeyFrames * sizeof(NodeKeyFrame_t);
    pModel->m_AnimationMemory += size;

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
static int model_SeekToSection(DStream *pStream, char *sectionName)
{
    char name[256];
    unsigned long nextSection;
    pStream->SeekTo(0);
    while (1) {
        pStream->ReadString(name, sizeof(name));
        STREAM_READ(nextSection);
        if (strcmp(sectionName, name) == 0)
            return 1;
        if (nextSection == 0xffffffffUL)
            return 0;
        pStream->SeekTo(nextSection);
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
    VEC_NEGATE(p->m_MaxBounds, p->m_MinBounds);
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
