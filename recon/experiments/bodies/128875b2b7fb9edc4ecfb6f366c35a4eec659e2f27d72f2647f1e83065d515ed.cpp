// de_mainworld.cpp -- world loading: the main world, its BSPs and world models, the light and fog
// tables, the fast (object) tree, world model transforms.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: C:\proj\DE\Common\World\de_mainworld.cpp (Shogo 2.2 debug server.dll paths). Link
//   position: Server.dll de_file.cpp < de_mainworld.cpp (0x5b6f..0x7e0b) < de_memory.cpp (dm_Init
//   0x7e0c); Client.exe 0x19560..0x1c513.
// Seed: AVP2-Reconstructed src/world/de_mainworld.cpp (LT2.2 Talon decompilation; a later generation
//   of this file) -- statement shapes of the BSP reader (STREAM_READ, the poly size alignment, the
//   error block), w_TermSurfaceEffects, w_TransformWorldModel. Back-evolved to the LT1 C-style world
//   (MainWorld_t / WorldBsp_t structs, dalloc'd arrays, the LT1 file layout).
// Statement order: the Shogo 2.2 debug server.dll (unoptimized) where it has the function (w_LoadWorld,
//   w_LoadWorldBsp, w_InitFogTable, ...); Blood II 2.1 Server.dll (/O1) and Client.exe (/O2) code.
// Names: Shogo Linux server.dll symbols (w_* functions with their parameter types, NODE_IN/OUT,
//   FASTNODE_IN/OUT, _g_FastNode_In/Out, g_WorldGeometryMemory, g_CV_LightTableRes); local names and
//   comments are OURS. Static functions: everything defined before w_LoadWorld (VC5 emits them after
//   their first user, which is the order in both images).
// Client-only parts (hypothesis, OURS): the lightmap reader (w_ReadClientData, w_GetInfoString,
//   w_ReadLightmapData, w_FreeWorldLightmapData, w_FreeLightmapData) is compiled only with
//   DE_CLIENT_COMPILE. Server.dll 2.1 has none of them; the Shogo Linux server.dll (a later build)
//   does. Their absence from the server compile is also what both images' code generation needs.
// TU context (OURS, labelled): VC5's commutative operand order / CSE canonical order and some
//   register choices depend on the number of symbols declared before a function (recon/engine/LOG.md).
//   The static prototype block, the compile-time layout checks (LT1_CHECKOFFSET, typedefs only, no
//   code) and the position of w_ReadClientData (right before its only user) are the context that
//   makes both images' code; the real header set of the original TU is unknown.
// Verified (scripts/build_engine.py): Server.dll 26 of 28 EXACT (w_LightLightTable, MatVMul COMDAT open);
//   Client.exe 28 of 30 EXACT (w_LightLightTable, w_TransformWorldModel open).

#include "bdefs.h"
#include <string.h>
#include "de_memory.h"
#include "counter.h"
#include "de_world_lt1.h"

// Layout check (OURS; TU context, see the header comment).
LT1_CHECKOFFSET(MainWorld, m_pWorldBsp, 0x4)

// Internal functions.
static Node*    w_NodeForIndex(WorldBsp *pBsp, int index);
static void     w_CalcBoundingSpheres(WorldBsp *pBsp);
static void     w_BuildSurfacePolyLists(WorldBsp *pBsp);
static void     w_DestroyWorldBsp(WorldBsp *pBsp);
static SurfaceEffectReg* w_FindEffect(SurfaceEffectReg *pList, char *pName);
static DRESULT  w_LoadWorldBsp(LoadWorldRequest *pRequest, MainWorld *pWorld, BOOL bProgress,
	WorldBsp **ppBsp, DDWORD *pLoadTicks, DDWORD *pPrecalcTicks, BOOL bUsePlaneTypes);
static void     w_InitFogTable(FogTable *pTable, WorldBsp *pBsp);
static void     w_CreateLightTable(LightTable *pTable, WorldBsp *pBsp, DVector *pAmbient);
static void     w_LightLightTable(DVector *pPos, DVector *pColor, float radius, LightTable *pTable);
static void     w_InitLightTableFromLightObjects(DStream *pStream, WorldBsp *pBsp, LightTable *pTable);
static FastNode* w_RecurseAndSetupFastNodes(Node *pNode, FastNode **ppCurNode, FastNode *pDefault);
static DDWORD   w_CountFastNodes(Node *pNode);
static void     w_SetupFastNodes(WorldBsp *pBsp);
static void     w_DefaultPingFn(void *pUser);

// Other TUs.
BOOL    cp_Parse(char *pCommand, char **pNewCommandPos, char *argBuffer, char **argPointers, int *nArgs);  // conparse.cpp
int     du_UpperStrcmp(const char *pStr1, const char *pStr2);      // dutil (TRUE when equal)
BOOL    ParseAmbientLight(char *pInfoString, DVector *pAmbient);    // parse_world_info.cpp
extern float g_CV_LightTableRes;            // console variable LightTableRes

// Object property types (released serverobj_de.h PT_ values).
#define PT_VECTOR	1
#define PT_COLOR	2
#define PT_REAL		3
#define PT_BOOL		5

#define SURF_LIGHTMAP	(1<<7)	// OURS: name (d_ren LT1 renderer notes: LightMap = 0x80)

DRESULT     w_LoadWorld(LoadWorldRequest *pRequest);
void        w_DestroyWorld(MainWorld *pWorld);
void        w_TermSurfaceEffects(MainWorld *pWorld);
WorldData*  w_FindWorldModel(DLink *pListHead, char *pName);
void        w_TransformWorldModel(WorldModelInstance *pInst, DMatrix *pMat);
void        w_GenerateTextureCoordinates(WorldPoly *pPoly);
WorldPortal* w_FindPortal(WorldBsp *pBsp, char *pName);
#ifdef DE_CLIENT_COMPILE
DRESULT     w_GetInfoString(DStream *pStream, char *pInfoString, DDWORD maxLen, DDWORD *pActualLen);
DRESULT     w_ReadLightmapData(MainWorld *pWorld, DStream *pStream);
void        w_FreeWorldLightmapData(WorldBsp *pBsp);
void        w_FreeLightmapData(MainWorld *pWorld);
#endif

DDWORD g_WorldGeometryMemory = 0;

// The fast tree's leaf markers.
static FastNode _g_FastNode_In = {{0, 0, 0}, NODE_IN, {0, 0}};
static FastNode _g_FastNode_Out = {{0, 0, 0}, NODE_OUT, {0, 0}};
FastNode *FASTNODE_IN = &_g_FastNode_In;
FastNode *FASTNODE_OUT = &_g_FastNode_Out;


// -------------------------------------------------------------- //
// Internal helpers.
// -------------------------------------------------------------- //



static Node* w_NodeForIndex(WorldBsp *pBsp, int index)
{
	if (index == -1)
		return NODE_IN;
	else if (index == -2)
		return NODE_OUT;
	else if (index >= (int)pBsp->m_nNodes)
		return NULL;
	else
		return &pBsp->m_Nodes[index];
}


static void w_CalcBoundingSpheres(WorldBsp *pBsp)
{
	DDWORD i, j;
	int nPoints;
	Leaf *pLeaf;
	WorldPoly *pPoly, **ppPoly, **ppEnd;
	float dist;

	for (i=0; i < pBsp->m_nLeafs; i++)
	{
		pLeaf = &pBsp->m_Leafs[i];

		VEC_INIT(pLeaf->m_Center);
		nPoints = 0;
		ppPoly = pLeaf->m_Polies;
		ppEnd = ppPoly + pLeaf->m_nPolies;
		while (ppPoly != ppEnd)
	{
			pPoly = *ppPoly;
			if (pPoly)
			{
		for (j=0; j < pPoly->m_nVertices; j++)
		{
					VEC_ADD(pLeaf->m_Center, pLeaf->m_Center, *pPoly->m_Vertices[j].m_pPoint);
					nPoints++;
	}
	}

			ppPoly++;
}

		VEC_DIVSCALAR(pLeaf->m_Center, pLeaf->m_Center, (float)nPoints);

		pLeaf->m_Radius = 0.0f;
		ppPoly = pLeaf->m_Polies;
		ppEnd = ppPoly + pLeaf->m_nPolies;
		while (ppPoly != ppEnd)
{
			pPoly = *ppPoly;
			if (pPoly)
	{
		for (j=0; j < pPoly->m_nVertices; j++)
		{
					dist = VEC_DIST(pLeaf->m_Center, *pPoly->m_Vertices[j].m_pPoint);
				if (dist > pLeaf->m_Radius)
					pLeaf->m_Radius = dist;
			}
	}

			ppPoly++;
}

		pLeaf->m_Radius += 5.0f;
	}

	for (i=0; i < pBsp->m_nPolies; i++)
	{
		pPoly = pBsp->m_Polies[i];

		VEC_INIT(pPoly->m_Center);
		for (j=0; j < pPoly->m_nVertices; j++)
		{
			VEC_ADD(pPoly->m_Center, pPoly->m_Center, *pPoly->m_Vertices[j].m_pPoint);
}

		VEC_DIVSCALAR(pPoly->m_Center, pPoly->m_Center, (float)pPoly->m_nVertices);

		pPoly->m_Radius = 0.0f;
		for (j=0; j < pPoly->m_nVertices; j++)
{
			dist = VEC_DIST(pPoly->m_Center, *pPoly->m_Vertices[j].m_pPoint);
			if (dist > pPoly->m_Radius)
				pPoly->m_Radius = dist;
	}

		pPoly->m_Radius += 0.2f;
	}
}


static void w_BuildSurfacePolyLists(WorldBsp *pBsp)
{
	DDWORD i;
	WorldPoly *pPoly;

	for (i=0; i < pBsp->m_nSurfaces; i++)
		pBsp->m_Surfaces[i].m_iFirstPoly = 0xFFFF;

	for (i=0; i < pBsp->m_nPolies; i++)
	{
		pPoly = pBsp->m_Polies[i];
		if (pPoly->m_pSurface)
		{
			pPoly->m_iNextPoly = pPoly->m_pSurface->m_iFirstPoly;
			pPoly->m_pSurface->m_iFirstPoly = (D_WORD)i;
		}
	}
}


static void w_DestroyWorldBsp(WorldBsp *pBsp)
{
	DDWORD i;

	if (!pBsp)
		return;

	for (i=0; i < (DDWORD)pBsp->m_PBlockTable.m_nBlocks; i++)
		dfree(pBsp->m_PBlockTable.m_Blocks[i].m_pData);
	dfree(pBsp->m_PBlockTable.m_Blocks);

	for (i=0; i < pBsp->m_nPortals; i++)
	{
		if (pBsp->m_Portals[i].m_pName)
			dfree(pBsp->m_Portals[i].m_pName);
	}

	if (pBsp->m_Portals)
		dfree(pBsp->m_Portals);

	if (pBsp->m_LeafLists)
		dfree(pBsp->m_LeafLists);

	if (pBsp->m_PolyData)
		dfree(pBsp->m_PolyData);

	if (pBsp->m_LeafListData)
		dfree(pBsp->m_LeafListData);

	if (pBsp->m_Leafs)
		dfree(pBsp->m_Leafs);

	if (pBsp->m_LeafPolies)
		dfree(pBsp->m_LeafPolies);

	if (pBsp->m_Polies)
		dfree(pBsp->m_Polies);

	if (pBsp->m_Points)
		dfree(pBsp->m_Points);

	if (pBsp->m_Nodes)
		dfree(pBsp->m_Nodes);

	if (pBsp->m_FastNodes)
		dfree(pBsp->m_FastNodes);

	if (pBsp->m_Planes)
		dfree(pBsp->m_Planes);

	if (pBsp->m_Surfaces)
		dfree(pBsp->m_Surfaces);

	if (pBsp->m_TextureNames)
		dfree(pBsp->m_TextureNames);

	if (pBsp->m_TextureNameData)
		dfree(pBsp->m_TextureNameData);

	if (pBsp->m_pLightmapData)
		dfree(pBsp->m_pLightmapData);

	g_WorldGeometryMemory -= pBsp->m_MemoryUse;
	dfree(pBsp);
}


static SurfaceEffectReg* w_FindEffect(SurfaceEffectReg *pList, char *pName)
{
	SurfaceEffectReg *pCur;

	for (pCur=pList; pCur; pCur=pCur->m_pNext)
	{
		if (du_UpperStrcmp(pCur->m_Name, pName))
			return pCur;
	}

	return NULL;
}


static DRESULT w_LoadWorldBsp(LoadWorldRequest *pRequest, MainWorld *pWorld, BOOL bProgress,
	WorldBsp **ppBsp, DDWORD *pLoadTicks, DDWORD *pPrecalcTicks, BOOL bUsePlaneTypes)
{
	DStream *pStream;
	WorldBsp *pBsp;
	WorldPoly *pPoly;
	Surface *pSurface;
	Leaf *pLeaf;
	LeafList *pCurList;
	Node *pNode;
	WorldPortal *pPortal;
	PBlockTable *pTable;
	SurfaceEffectReg *pEffect;
	SurfaceEffectInst *pInst;
	void *pEffectData;
	char *pCommandPos;
	Counter loadCounter, precalcCounter;
	DDWORD dummy, dummy2, nPoints, nPlanes, nSurfaces, nPolies, nLeafs, leafListDataSize;
	DDWORD textureDataLen, curNamePos, polyDataSize, startPos, totalVerts, iCurLeafPoly, iCurListData;
	DDWORD polyIndex, surfaceIndex, planeIndex, polyDummy, nodePolyIndex, portalDummy;
	D_WORD i, k, tempWord, nLeafPolies, polyWord, pointIndex, leafIndex;
	DBYTE nBaseVerts, nExtraVerts, colorR, colorG, colorB, bHasEffect;
	int j, sideIndex, nArgs;
	char effectName[100], effectParam[256], portalName[100];
	char argBuffer[PARSE_MAXTOKENS*PARSE_MAXTOKENSIZE];
	char *argPointers[PARSE_MAXARGS];

	pStream = pRequest->m_pFile;
	*ppBsp = NULL;

	cnt_StartCounter(&loadCounter);

	pBsp = (WorldBsp*)dalloc_z(sizeof(WorldBsp));

	// Header.
	STREAM_READ(dummy);
	STREAM_READ(dummy);
	STREAM_READ(dummy);
	STREAM_READ(dummy);
	STREAM_READ(dummy);
	STREAM_READ(dummy);
	STREAM_READ(dummy);
	STREAM_READ(dummy);

	STREAM_READ(pBsp->m_WorldInfoFlags);
	pStream->ReadString(pBsp->m_WorldName, sizeof(pBsp->m_WorldName));
	STREAM_READ(pBsp->m_ClientDataPos);

	STREAM_READ(nPoints);
	STREAM_READ(nPlanes);
	STREAM_READ(nSurfaces);
	STREAM_READ(pBsp->m_nPortals);
	STREAM_READ(nPolies);
	STREAM_READ(nLeafs);
	STREAM_READ(dummy2);
	STREAM_READ(leafListDataSize);
	STREAM_READ(pBsp->m_nLeafLists);
	STREAM_READ(pBsp->m_nNodes);
	STREAM_READ(pBsp->m_nLeafPolies);

	STREAM_READ(pBsp->m_MinBox);
	STREAM_READ(pBsp->m_MaxBox);
	STREAM_READ(pBsp->m_WorldTranslation);

	VEC_SET(pBsp->m_PosMin, pBsp->m_MinBox.x - 100.0f, pBsp->m_MinBox.y - 100.0f, pBsp->m_MinBox.z - 100.0f);
	VEC_SET(pBsp->m_PosMax, pBsp->m_MaxBox.x + 100.0f, pBsp->m_MaxBox.y + 100.0f, pBsp->m_MaxBox.z + 100.0f);

	if (bProgress)
		pRequest->m_PingFn(pRequest->m_pPingUser);

	// Texture names.
	STREAM_READ(textureDataLen);
	STREAM_READ(pBsp->m_nTextures);
	pBsp->m_TextureNameData = (char*)dalloc_z(textureDataLen);
	pBsp->m_TextureNames = (char**)dalloc_z(pBsp->m_nTextures * sizeof(char*));

	curNamePos = 0;
	for (i=0; i < pBsp->m_nTextures; i++)
	{
		pBsp->m_TextureNames[i] = &pBsp->m_TextureNameData[curNamePos];
		while (1)
		{
			pStream->Read(&pBsp->m_TextureNameData[curNamePos], 1);
			curNamePos++;

			if (!pBsp->m_TextureNameData[curNamePos-1])
				break;
		}
	}

	if (bProgress)
		pRequest->m_PingFn(pRequest->m_pPingUser);

	// Size the poly data.
	polyDataSize = 0;
	pStream->GetPos(&startPos);
	for (i=0; i < nPolies; i++)
	{
		STREAM_READ(nBaseVerts);
		STREAM_READ(nExtraVerts);
		polyDataSize += WORLDPOLY_SIZE(nBaseVerts + nExtraVerts);
		if (polyDataSize & 3)
			polyDataSize += 4 - (polyDataSize & 3);
	}
	pStream->SeekTo(startPos);

	// Allocate everything.
	pBsp->m_PolyData = (DBYTE*)dalloc_z(polyDataSize);
	pBsp->m_Points = (WorldPoint*)dalloc_z(nPoints * sizeof(WorldPoint));
	pBsp->m_Nodes = (Node*)dalloc_z(pBsp->m_nNodes * sizeof(Node));
	pBsp->m_Polies = (WorldPoly**)dalloc_z(nPolies * sizeof(WorldPoly*));
	pBsp->m_Leafs = (Leaf*)dalloc_z(nLeafs * sizeof(Leaf));
	pBsp->m_Planes = (DPlane*)dalloc_z(nPlanes * sizeof(DPlane));
	pBsp->m_Surfaces = (Surface*)dalloc_z(nSurfaces * sizeof(Surface));
	pBsp->m_LeafListData = (DBYTE*)dalloc_z(leafListDataSize);
	pBsp->m_LeafPolies = (WorldPoly**)dalloc_z(pBsp->m_nLeafPolies * sizeof(WorldPoly*));
	pBsp->m_LeafLists = (LeafList*)dalloc_z(pBsp->m_nLeafLists * sizeof(LeafList));
	pBsp->m_Portals = (WorldPortal*)dalloc_z(pBsp->m_nPortals * sizeof(WorldPortal));

	pBsp->m_MemoryUse = polyDataSize + nPoints*sizeof(WorldPoint) + pBsp->m_nNodes*sizeof(Node) +
		nPolies*sizeof(WorldPoly*) + nLeafs*sizeof(Leaf) + nPlanes*sizeof(DPlane) + leafListDataSize +
		nSurfaces*sizeof(Surface) + textureDataLen + pBsp->m_nLeafPolies*sizeof(WorldPoly*) +
		pBsp->m_nTextures*sizeof(char*) + pBsp->m_nLeafLists*sizeof(LeafList) + sizeof(WorldBsp);

	pBsp->m_nPoints = (D_WORD)nPoints;
	pBsp->m_nPolies = (D_WORD)nPolies;
	pBsp->m_nLeafs = (D_WORD)nLeafs;
	pBsp->m_nPlanes = nPlanes;
	pBsp->m_nSurfaces = nSurfaces;
	pBsp->m_LeafListDataSize = leafListDataSize;

	if (bProgress)
		pRequest->m_PingFn(pRequest->m_pPingUser);

	// Set up the polies.
	totalVerts = 0;
	curNamePos = 0;
	for (i=0; i < nPolies; i++)
	{
		STREAM_READ(nBaseVerts);
		STREAM_READ(nExtraVerts);

		pPoly = (WorldPoly*)&pBsp->m_PolyData[curNamePos];
		pBsp->m_Polies[i] = pPoly;
		pPoly->m_nVertices = nBaseVerts;
		pPoly->m_nExtraVertices = nExtraVerts;

		totalVerts += nBaseVerts;
		curNamePos += WORLDPOLY_SIZE(nBaseVerts + nExtraVerts);
		if (curNamePos & 3)
			curNamePos += 4 - (curNamePos & 3);
	}

	// Leaves.
	iCurLeafPoly = 0;
	iCurListData = 0;
	pCurList = pBsp->m_LeafLists;
	for (i=0; i < nLeafs; i++)
	{
		pLeaf = &pBsp->m_Leafs[i];
		dl_TieOff(&pLeaf->m_Link);
		pLeaf->m_LeafLists = pCurList;

		STREAM_READ(tempWord);
		if (tempWord == 0xFFFF)
		{
			// This leaf uses the lists from another leaf.
			STREAM_READ(tempWord);
			pLeaf->m_nLeafLists = pBsp->m_Leafs[tempWord].m_nLeafLists;
			pLeaf->m_LeafLists = pBsp->m_Leafs[tempWord].m_LeafLists;
		}
		else
		{
			pLeaf->m_nLeafLists = tempWord;
			for (k=0; k < pLeaf->m_nLeafLists; k++)
			{
				STREAM_READ(tempWord);
				pCurList->m_PortalID = tempWord;
				STREAM_READ(tempWord);
				pCurList->m_ListSize = tempWord;
				pCurList->m_pList = &pBsp->m_LeafListData[iCurListData];
				pStream->Read(pCurList->m_pList, pCurList->m_ListSize);
				iCurListData += pCurList->m_ListSize;
				pCurList++;
			}
		}

		STREAM_READ(nLeafPolies);
		pLeaf->m_nPolies = nLeafPolies;
		pLeaf->m_Polies = &pBsp->m_LeafPolies[iCurLeafPoly];
		for (k=0; k < nLeafPolies; k++)
		{
			STREAM_READ(polyIndex);
			if (polyIndex >= pBsp->m_nNodes)
			{
				w_DestroyWorldBsp(pBsp);
				return 2;
			}

			pLeaf->m_Polies[k] = (WorldPoly*)polyIndex;
		}

		STREAM_READ(pLeaf->m_Unknown28);
		iCurLeafPoly += nLeafPolies;
	}

	if (bProgress)
		pRequest->m_PingFn(pRequest->m_pPingUser);

	// Planes.
	for (i=0; i < nPlanes; i++)
	{
		STREAM_READ(pBsp->m_Planes[i].m_Normal);
		STREAM_READ(pBsp->m_Planes[i].m_Dist);
	}

	if (bProgress)
		pRequest->m_PingFn(pRequest->m_pPingUser);

	// Surfaces.
	for (i=0; i < nSurfaces; i++)
	{
		pSurface = &pBsp->m_Surfaces[i];

		STREAM_READ(pSurface->O);
		STREAM_READ(pSurface->P);
		STREAM_READ(pSurface->Q);
		STREAM_READ(pSurface->m_LMVecs[0]);
		STREAM_READ(pSurface->m_LMVecs[1]);
		STREAM_READ(pSurface->m_LMVecs[2]);
		STREAM_READ(pSurface->m_iTexture);

		STREAM_READ(planeIndex);
		if (planeIndex >= pBsp->m_nPlanes)
		{
			w_DestroyWorldBsp(pBsp);
			return 2;
		}
		pSurface->m_pPlane = &pBsp->m_Planes[planeIndex];

		STREAM_READ(pSurface->m_Flags);
		STREAM_READ(pSurface->m_bNoFastNodes);
		STREAM_READ(colorR);
		STREAM_READ(colorG);
		STREAM_READ(colorB);
		STREAM_READ(bHasEffect);

		if (bHasEffect == 1)
		{
			pStream->ReadString(effectName, sizeof(effectName)-1);
			pStream->ReadString(effectParam, sizeof(effectParam)-1);

			pEffect = w_FindEffect(pRequest->m_pSurfaceEffects, effectName);
			if (pEffect)
			{
				pCommandPos = effectParam;
				cp_Parse(effectParam, &pCommandPos, argBuffer, argPointers, &nArgs);

				pEffectData = pEffect->InitEffect((SurfaceData*)pSurface, nArgs, argPointers);
				if (pEffectData)
				{
					pInst = (SurfaceEffectInst*)dalloc_z(sizeof(SurfaceEffectInst));
					pInst->m_pEffect = pEffect;
					pInst->m_pSurface = pSurface;
					pInst->m_pBsp = pBsp;
					pInst->m_pNext = pWorld->m_pSurfaceEffects;
					pWorld->m_pSurfaceEffects = pInst;
					pInst->m_pData = pEffectData;
				}
			}
		}

		STREAM_READ(pSurface->m_TextureFlags);
	}

	if (bProgress)
		pRequest->m_PingFn(pRequest->m_pPingUser);

	// Polies.
	for (i=0; i < nPolies; i++)
	{
		pPoly = pBsp->m_Polies[i];

		STREAM_READ(polyWord);
		STREAM_READ(polyWord);
		STREAM_READ(polyDummy);
		STREAM_READ(polyDummy);

		STREAM_READ(surfaceIndex);
		if (surfaceIndex >= pBsp->m_nSurfaces)
		{
			w_DestroyWorldBsp(pBsp);
			return 2;
		}
		pPoly->m_pSurface = &pBsp->m_Surfaces[surfaceIndex];

		for (k=0; k < pPoly->m_nVertices + pPoly->m_nExtraVertices; k++)
		{
			STREAM_READ(pointIndex);
			if (pointIndex >= pBsp->m_nPoints)
			{
				w_DestroyWorldBsp(pBsp);
				return 2;
		}

			pPoly->m_Vertices[k].m_pPoint = &pBsp->m_Points[pointIndex].m_Vec;
			STREAM_READ(pPoly->m_Vertices[k].m_Color[2]);
			STREAM_READ(pPoly->m_Vertices[k].m_Color[1]);
			STREAM_READ(pPoly->m_Vertices[k].m_Color[0]);
			pPoly->m_Vertices[k].m_Color[3] = 0xFF;
		}
	}

	if (bProgress)
		pRequest->m_PingFn(pRequest->m_pPingUser);

	// Nodes.
	for (i=0; i < pBsp->m_nNodes; i++)
	{
		pNode = &pBsp->m_Nodes[i];
		pNode->m_pWorldBsp = pBsp;
		pNode->m_Flags = 8;

		STREAM_READ(planeIndex);
		pNode->m_pPlane = &pBsp->m_Planes[planeIndex];

		pNode->m_PlaneType = 6;
		if (bUsePlaneTypes)
		{
			if (pNode->m_pPlane->m_Normal.x > 0.99999f)
				pNode->m_PlaneType = 0;
			else if (pNode->m_pPlane->m_Normal.x < -0.99999f)
				pNode->m_PlaneType = 1;
			else if (pNode->m_pPlane->m_Normal.y > 0.99999f)
				pNode->m_PlaneType = 2;
			else if (pNode->m_pPlane->m_Normal.y < -0.99999f)
				pNode->m_PlaneType = 3;
			else if (pNode->m_pPlane->m_Normal.z > 0.99999f)
				pNode->m_PlaneType = 4;
			else if (pNode->m_pPlane->m_Normal.z < -0.99999f)
				pNode->m_PlaneType = 5;
		}

		STREAM_READ(nodePolyIndex);
		pNode->m_pPoly = pBsp->m_Polies[nodePolyIndex];

		STREAM_READ(leafIndex);
		pNode->m_pLeaf = (leafIndex == 0xFFFF) ? NULL : &pBsp->m_Leafs[leafIndex];

		for (j=0; j < 2; j++)
		{
			STREAM_READ(sideIndex);
			pNode->m_Sides[j] = w_NodeForIndex(pBsp, sideIndex);
			if (!pNode->m_Sides[j])
			{
				w_DestroyWorldBsp(pBsp);
				return 2;
		}
	}

		STREAM_READ(pNode->m_Center);
		STREAM_READ(pNode->m_Radius);
	}

	if (bProgress)
		pRequest->m_PingFn(pRequest->m_pPingUser);

	// Point the leaves at their polies.
	for (i=0; i < pBsp->m_nLeafs; i++)
	{
		pLeaf = &pBsp->m_Leafs[i];
		for (j=0; j < pLeaf->m_nPolies; j++)
		{
			polyIndex = (DDWORD)pLeaf->m_Polies[j];
			pLeaf->m_Polies[j] = pBsp->m_Nodes[polyIndex].m_pPoly;
			if (!pLeaf->m_Polies[j])
			{
				w_DestroyWorldBsp(pBsp);
				return 2;
			}
		}
	}

	// Portals.
	for (i=0; i < pBsp->m_nPortals; i++)
	{
		pPortal = &pBsp->m_Portals[i];
		pPortal->m_Index = i;

		pStream->ReadString(portalName, sizeof(portalName)-1);
		pPortal->m_pName = (char*)dalloc(strlen(portalName) + 1);
		strcpy(pPortal->m_pName, portalName);

		STREAM_READ(portalDummy);
		STREAM_READ(pPortal->m_Unknown04);
		STREAM_READ(pPortal->m_Center);
		STREAM_READ(pPortal->m_Dims);
	}

	// Points.
	for (i=0; i < nPoints; i++)
	{
		STREAM_READ(pBsp->m_Points[i].m_Vec.x);
		STREAM_READ(pBsp->m_Points[i].m_Vec.y);
		STREAM_READ(pBsp->m_Points[i].m_Vec.z);
	}

	if (bProgress)
		pRequest->m_PingFn(pRequest->m_pPingUser);

	// Physics blocks.
	pTable = &pBsp->m_PBlockTable;
	STREAM_READ(pTable->m_Size);
	pTable->m_XSizeTimesYSize = pTable->m_Size[0] * pTable->m_Size[1];
	pTable->m_nBlocks = pTable->m_XSizeTimesYSize * pTable->m_Size[2];
	pTable->m_Blocks = (PBlock*)dalloc_z(pTable->m_nBlocks * sizeof(PBlock));
	STREAM_READ(pTable->m_Min);
	STREAM_READ(pTable->m_BlockSize);
	for (i=0; i < pTable->m_nBlocks; i++)
	{
		STREAM_READ(pTable->m_Blocks[i].m_Size);
		STREAM_READ(pTable->m_Blocks[i].m_Unknown06);
		pTable->m_Blocks[i].m_pData = (DBYTE*)dalloc(pTable->m_Blocks[i].m_Size * 6);
		pStream->Read(pTable->m_Blocks[i].m_pData, pTable->m_Blocks[i].m_Size * 6);
	}

	if (bProgress)
		pRequest->m_PingFn(pRequest->m_pPingUser);

	STREAM_READ(sideIndex);
	pBsp->m_RootNode = w_NodeForIndex(pBsp, sideIndex);
	if (!pBsp->m_RootNode)
	{
		w_DestroyWorldBsp(pBsp);
		return 2;
	}

	*pLoadTicks += cnt_EndCounter(&loadCounter);

	cnt_StartCounter(&precalcCounter);

	w_CalcBoundingSpheres(pBsp);

	for (i=0; i < nPolies; i++)
		w_GenerateTextureCoordinates(pBsp->m_Polies[i]);

	w_BuildSurfacePolyLists(pBsp);

	*pPrecalcTicks += cnt_EndCounter(&precalcCounter);

	if (pStream->ErrorStatus() != DE_OK)
	{
		w_DestroyWorldBsp(pBsp);
		return 2;
	}

	if (bProgress)
		pRequest->m_PingFn(pRequest->m_pPingUser);

	g_WorldGeometryMemory += pBsp->m_MemoryUse;
	*ppBsp = pBsp;
	return DE_OK;
}


static void w_InitFogTable(FogTable *pTable, WorldBsp *pBsp)
{
	DVector min, max, adder;

	VEC_SET(adder, 300.0f, 300.0f, 300.0f);
	VEC_SUB(min, pBsp->m_MinBox, adder);
	VEC_ADD(max, pBsp->m_MaxBox, adder);

	pTable->m_Dims[0] = (int)((max.x - min.x) / 400.0f) + 1;
	pTable->m_Dims[1] = (int)((max.y - min.y) / 400.0f) + 1;
	pTable->m_Dims[2] = (int)((max.z - min.z) / 400.0f) + 1;
	pTable->m_XSizeTimesYSize = pTable->m_Dims[0] * pTable->m_Dims[1];
	VEC_COPY(pTable->m_Min, min);
	pTable->m_DataSize = pTable->m_Dims[0] * pTable->m_Dims[1] * pTable->m_Dims[2];

	pTable->m_pData = (DBYTE*)dalloc(pTable->m_DataSize);
	memset(pTable->m_pData, 0xFF, pTable->m_DataSize);

	pBsp->m_MemoryUse += pTable->m_DataSize;
	g_WorldGeometryMemory += pTable->m_DataSize;
}


static void w_CreateLightTable(LightTable *pTable, WorldBsp *pBsp, DVector *pAmbient)
{
	DVector min, max, adder;
	DRGBColor color;
	DDWORD i;

	color.r = (DBYTE)pAmbient->x;
	color.g = (DBYTE)pAmbient->y;
	color.b = (DBYTE)pAmbient->z;

	VEC_SET(pTable->m_BlockSize, g_CV_LightTableRes, g_CV_LightTableRes, g_CV_LightTableRes);
	pTable->m_InvBlockSize.x = 1.0f / pTable->m_BlockSize.x;
	pTable->m_InvBlockSize.y = 1.0f / pTable->m_BlockSize.y;
	pTable->m_InvBlockSize.z = 1.0f / pTable->m_BlockSize.z;

	VEC_SET(adder, 300.0f, 300.0f, 300.0f);
	VEC_SUB(min, pBsp->m_MinBox, adder);
	VEC_ADD(max, pBsp->m_MaxBox, adder);

	pTable->m_Dims[0] = (int)((max.x - min.x) * pTable->m_InvBlockSize.x) + 1;
	pTable->m_Dims[1] = (int)((max.y - min.y) * pTable->m_InvBlockSize.y) + 1;
	pTable->m_Dims[2] = (int)((max.z - min.z) * pTable->m_InvBlockSize.z) + 1;

	if (!pTable->m_Dims[0])
		pTable->m_Dims[0] = 1;
	if (!pTable->m_Dims[1])
		pTable->m_Dims[1] = 1;
	if (!pTable->m_Dims[2])
		pTable->m_Dims[2] = 1;

	pTable->m_DimsMinus1[0] = pTable->m_Dims[0] - 1;
	pTable->m_DimsMinus1[1] = pTable->m_Dims[1] - 1;
	pTable->m_DimsMinus1[2] = pTable->m_Dims[2] - 1;
	pTable->m_XSizeTimesYSize = pTable->m_Dims[0] * pTable->m_Dims[1];
	VEC_COPY(pTable->m_LookupStart, min);

	pTable->m_nData = pTable->m_Dims[0] * pTable->m_Dims[1] * pTable->m_Dims[2];
	pTable->m_pData = (DRGBColor*)dalloc(pTable->m_nData * sizeof(DRGBColor));
		for (i=0; i < pTable->m_nData; i++)
			pTable->m_pData[i] = color;

	pBsp->m_MemoryUse += pTable->m_nData * sizeof(DRGBColor);
		g_WorldGeometryMemory += pTable->m_nData;
	}


static void w_LightLightTable(DVector *pPos, DVector *pColor, float radius, LightTable *pTable)
	{
	int ranges[3][2];
	int x, y, z, i;
	DVector pt;
	float radiusSqr, distSqr, scale;
	DVector newColor;
	DRGBColor *pData, color;

	ranges[0][0] = (int)((pPos->x - radius - pTable->m_LookupStart.x) * pTable->m_InvBlockSize.x);
	ranges[0][1] = (int)((pPos->x + radius - pTable->m_LookupStart.x) * pTable->m_InvBlockSize.x);
	ranges[1][0] = (int)((pPos->y - radius - pTable->m_LookupStart.y) * pTable->m_InvBlockSize.y);
	ranges[1][1] = (int)((pPos->y + radius - pTable->m_LookupStart.y) * pTable->m_InvBlockSize.y);
	ranges[2][0] = (int)((pPos->z - radius - pTable->m_LookupStart.z) * pTable->m_InvBlockSize.z);
	ranges[2][1] = (int)((pPos->z + radius - pTable->m_LookupStart.z) * pTable->m_InvBlockSize.z);

	for (i=0; i < 3; i++)
		{
		ranges[i][0] = DCLAMP(ranges[i][0], 0, pTable->m_DimsMinus1[i]);
		ranges[i][1] = DCLAMP(ranges[i][1], 0, pTable->m_DimsMinus1[i]);
		if (ranges[i][0] > ranges[i][1])
			ranges[i][0] = ranges[i][1];
	}

	radiusSqr = radius * radius;
	for (x=ranges[0][0]; x <= ranges[0][1]; x++)
	{
		pt.x = (float)x * pTable->m_BlockSize.x + pTable->m_LookupStart.x;

		for (y=ranges[1][0]; y <= ranges[1][1]; y++)
		{
			pt.y = (float)y * pTable->m_BlockSize.y + pTable->m_LookupStart.y;

			for (z=ranges[2][0]; z <= ranges[2][1]; z++)
			{
				pt.z = (float)z * pTable->m_BlockSize.z + pTable->m_LookupStart.z;

				distSqr = VEC_DISTSQR(pt, *pPos);
				if (distSqr < radiusSqr)
				{
					scale = 1.0f - (float)sqrt(distSqr) / radius;

					pData = &pTable->m_pData[x + y*pTable->m_Dims[0] + z*pTable->m_XSizeTimesYSize];
					color = *pData;

					VEC_SET(newColor, color.r, color.g, color.b);
					VEC_ADDSCALED(newColor, newColor, *pColor, scale);

					newColor.x = DCLAMP(newColor.x, 0.0f, 255.0f);
					newColor.y = DCLAMP(newColor.y, 0.0f, 255.0f);
					newColor.z = DCLAMP(newColor.z, 0.0f, 255.0f);

					color.r = (DBYTE)newColor.x;
					color.g = (DBYTE)newColor.y;
					color.b = (DBYTE)newColor.z;
					*pData = color;
				}
			}
		}
	}
}


static void w_InitLightTableFromLightObjects(DStream *pStream, WorldBsp *pBsp, LightTable *pTable)
{
	DDWORD i, j, version, objectDataPos, nObjects, nProps, objectPos, propFlags;
	D_WORD objectDataLen, propDataLen;
	DBYTE propType;
	char name[256];
	char propData[100];
	DVector pos, color;
	float radius;
	BOOL bLightObjects;

	pStream->SeekTo(0);
	STREAM_READ(version);
	STREAM_READ(objectDataPos);
	pStream->SeekTo(objectDataPos);

	STREAM_READ(nObjects);
	for (i=0; i < nObjects; i++)
	{
		STREAM_READ(objectDataLen);
		pStream->GetPos(&objectPos);
		pStream->ReadString(name, sizeof(name));

		if (strcmp(name, "Light") == 0 || strcmp(name, "DirLight") == 0 || strcmp(name, "ObjectLight") == 0)
		{
			VEC_INIT(color);
			radius = 0.0f;
			bLightObjects = TRUE;

			STREAM_READ(nProps);
			for (j=0; j < nProps; j++)
			{
				pStream->ReadString(name, sizeof(name));
				STREAM_READ(propType);
				STREAM_READ(propFlags);
				STREAM_READ(propDataLen);

				if (propDataLen > sizeof(propData))
					pStream->SeekTo(objectPos + objectDataLen);
				else
					pStream->Read(propData, propDataLen);

			if (propType == PT_REAL && strcmp(name, "LightRadius") == 0)
			{
				radius = *((float*)propData);
			}
			else if (propType == PT_COLOR && (strcmp(name, "LightColor") == 0 || strcmp(name, "InnerColor") == 0))
			{
					VEC_COPY(color, *((DVector*)propData));
			}
			else if (propType == PT_VECTOR && strcmp(name, "Pos") == 0)
			{
					VEC_COPY(pos, *((DVector*)propData));
			}
			else if (propType == PT_BOOL && strcmp(name, "LightObjects") == 0)
			{
					bLightObjects = *((DBOOL*)propData);
			}
		}

			if (bLightObjects)
				w_LightLightTable(&pos, &color, radius, pTable);
		}
		else
		{
					pStream->SeekTo(objectPos + objectDataLen);
		}
	}
}


inline FastNode* w_FixNode(FastNode *pNode)
{
	if (pNode != FASTNODE_IN && pNode != FASTNODE_OUT)
	{
		if (pNode->m_Sides[0] == FASTNODE_IN)
			pNode->m_Sides[0] = FASTNODE_OUT;

		if (pNode->m_Sides[1] == FASTNODE_OUT)
			pNode->m_Sides[1] = FASTNODE_IN;
		}

	return pNode;
}


static FastNode* w_RecurseAndSetupFastNodes(Node *pNode, FastNode **ppCurNode, FastNode *pDefault)
{
	FastNode *pRet;

	if (pNode == NODE_IN)
		return FASTNODE_IN;
	else if (pNode == NODE_OUT)
		return FASTNODE_OUT;

	if (pNode->m_pPoly->m_pSurface->m_bNoFastNodes > 0)
		return pDefault;

	if (!pNode->m_pLeaf && pNode->m_Sides[1] != NODE_IN && pNode->m_Sides[0] == NODE_OUT)
		return w_FixNode(w_RecurseAndSetupFastNodes(pNode->m_Sides[1], ppCurNode, pDefault));

	pRet = *ppCurNode;
	(*ppCurNode)++;

	dl_TieOff(&pRet->m_Objects);
	pRet->m_pNode = pNode;
	pNode->m_pFastNode = pRet;

	pRet->m_Sides[0] = w_RecurseAndSetupFastNodes(pNode->m_Sides[0], ppCurNode, FASTNODE_OUT);
	pRet->m_Sides[1] = w_RecurseAndSetupFastNodes(pNode->m_Sides[1], ppCurNode, FASTNODE_IN);
	return w_FixNode(pRet);
}


static DDWORD w_CountFastNodes(Node *pNode)
{
	DDWORD nNodes;

	if (pNode == NODE_IN || pNode == NODE_OUT)
		return 0;

	if (pNode->m_pPoly->m_pSurface->m_bNoFastNodes > 0)
		return 0;

	if (!pNode->m_pLeaf && pNode->m_Sides[1] != NODE_IN && pNode->m_Sides[0] == NODE_OUT)
		return w_CountFastNodes(pNode->m_Sides[1]);

	nNodes = w_CountFastNodes(pNode->m_Sides[0]) + 1;
	nNodes += w_CountFastNodes(pNode->m_Sides[1]);
	return nNodes;
}


static void w_SetupFastNodes(WorldBsp *pBsp)
{
	FastNode *pCurNode;

	pBsp->m_nFastNodes = w_CountFastNodes(pBsp->m_RootNode);
	pBsp->m_FastNodes = (FastNode*)dalloc(pBsp->m_nFastNodes * sizeof(FastNode));

	pCurNode = pBsp->m_FastNodes;
	pBsp->m_FastRoot = w_FixNode(w_RecurseAndSetupFastNodes(pBsp->m_RootNode, &pCurNode, FASTNODE_OUT));
}


static void w_DefaultPingFn(void *pUser)
{
}


// -------------------------------------------------------------- //
// Interface functions.
// -------------------------------------------------------------- //

DRESULT w_LoadWorld(LoadWorldRequest *pRequest)
{
	DStream *pStream;
	MainWorld *pWorld;
	WorldData *pWorldData;
	DRESULT dResult;
	DDWORD version, objectDataPos, bspDataPos, infoLen, nextPos, curPos, nWorldModels, i;
	DDWORD loadTicks, precalcTicks;
	DVector ambient, adder;
	Counter counter;

	pStream = pRequest->m_pFile;
	*pRequest->m_ppWorld = NULL;

	if (!pRequest->m_PingFn)
		pRequest->m_PingFn = w_DefaultPingFn;

	STREAM_READ(version);
	if (version != 0x38)
		return 1;

	precalcTicks = loadTicks = 0;

	pWorld = (MainWorld*)dalloc_z(sizeof(MainWorld));
	memset(pWorld, 0, sizeof(MainWorld));
	dl_InitList(&pWorld->m_WorldModelList);

	// Header and the world info string.
	STREAM_READ(objectDataPos);
	STREAM_READ(bspDataPos);
	STREAM_READ(infoLen);
	pWorld->m_pInfoString = (char*)dalloc(infoLen + 1);
	pStream->Read(pWorld->m_pInfoString, infoLen);
	pWorld->m_pInfoString[infoLen] = 0;

	pStream->SeekTo(bspDataPos);

	// The main world.
	STREAM_READ(nextPos);
	dResult = w_LoadWorldBsp(pRequest, pWorld, TRUE, &pWorld->m_pWorldBsp, &loadTicks, &precalcTicks, TRUE);
	if (dResult != DE_OK)
	{
		w_DestroyWorld(pWorld);
		return dResult;
	}

	pWorld->m_pWorldBsp->m_Index = 0xFFFF;
		pStream->SeekTo(nextPos);

	// The world models.
	STREAM_READ(nWorldModels);
	pWorld->m_WorldModels = (WorldData**)dalloc(nWorldModels * sizeof(WorldData*));
	pWorld->m_nWorldModels = nWorldModels;
	for (i=0; i < nWorldModels; i++)
	{
		pWorldData = (WorldData*)dalloc_z(sizeof(WorldData));
		dl_AddHead(&pWorld->m_WorldModelList, &pWorldData->m_Link, pWorldData);

		STREAM_READ(nextPos);
		pStream->GetPos(&curPos);

		dResult = w_LoadWorldBsp(pRequest, pWorld, FALSE, &pWorldData->m_pWorldBsp, &loadTicks, &precalcTicks, FALSE);
		if (dResult != DE_OK)
		{
			w_DestroyWorld(pWorld);
			return dResult;
		}

		pStream->SeekTo(curPos);
		dResult = w_LoadWorldBsp(pRequest, pWorld, FALSE, &pWorldData->m_pOriginalBsp, &loadTicks, &precalcTicks, FALSE);
		if (dResult != DE_OK)
		{
			w_DestroyWorld(pWorld);
			return dResult;
		}

		pWorld->m_WorldModels[i] = pWorldData;
		pWorldData->m_pOriginalBsp->m_Index = (D_WORD)i;
		pWorldData->m_pWorldBsp->m_Index = (D_WORD)i;

		pRequest->m_PingFn(pRequest->m_pPingUser);
		pStream->SeekTo(nextPos);
	}

	// The world box.
	STREAM_READ(pWorld->m_ExtentsMin);
	STREAM_READ(pWorld->m_ExtentsMax);

	VEC_SET(adder, 200.0f, 200.0f, 200.0f);
	VEC_SUB(pWorld->m_ExtentsMin, pWorld->m_ExtentsMin, adder);
	VEC_ADD(pWorld->m_ExtentsMax, pWorld->m_ExtentsMax, adder);

	pWorld->m_ExtentsDiffInv.x = 1.0f / (pWorld->m_ExtentsMax.x - pWorld->m_ExtentsMin.x);
	pWorld->m_ExtentsDiffInv.y = 1.0f / (pWorld->m_ExtentsMax.y - pWorld->m_ExtentsMin.y);
	pWorld->m_ExtentsDiffInv.z = 1.0f / (pWorld->m_ExtentsMax.z - pWorld->m_ExtentsMin.z);

	// Precalculate.
	ParseAmbientLight(pWorld->m_pInfoString, &ambient);

	cnt_StartCounter(&counter);
	w_SetupFastNodes(pWorld->m_pWorldBsp);
	w_CreateLightTable(&pWorld->m_LightTable, pWorld->m_pWorldBsp, &ambient);
	w_InitLightTableFromLightObjects(pStream, pWorld->m_pWorldBsp, &pWorld->m_LightTable);
	w_InitFogTable(&pWorld->m_FogTable, pWorld->m_pWorldBsp);
	precalcTicks += cnt_EndCounter(&counter);

	if (g_DebugLevel > 1)
	{
		dsi_PrintToConsole("World load: %d ticks, precalculate: %d ticks", loadTicks, precalcTicks);
	}

	pRequest->m_PingFn(pRequest->m_pPingUser);

	if (pStream->ErrorStatus() != DE_OK)
	{
		w_DestroyWorld(pWorld);
		return 2;
	}

	*pRequest->m_ppWorld = pWorld;
	return DE_OK;
}


void w_DestroyWorld(MainWorld *pWorld)
{
	DLink *pCur, *pNext, *pHead;
	WorldData *pWorldData;

	if (!pWorld)
		return;

	dfree(pWorld->m_pInfoString);
	w_TermSurfaceEffects(pWorld);

	if (pWorld->m_WorldModels)
		dfree(pWorld->m_WorldModels);

	if (pWorld->m_pWorldBsp)
		w_DestroyWorldBsp(pWorld->m_pWorldBsp);

	if (pWorld->m_FogTable.m_pData)
		dfree(pWorld->m_FogTable.m_pData);

	if (pWorld->m_LightTable.m_pData)
		dfree(pWorld->m_LightTable.m_pData);

	pHead = &pWorld->m_WorldModelList.m_Head;
	pCur = pHead->m_pNext;
	while (pCur != pHead)
	{
		pNext = pCur->m_pNext;
		pWorldData = (WorldData*)pCur->m_pData;
		w_DestroyWorldBsp(pWorldData->m_pWorldBsp);
		w_DestroyWorldBsp(pWorldData->m_pOriginalBsp);
		dfree(pWorldData);
		pCur = pNext;
	}

	dfree(pWorld);
		}


#ifdef DE_CLIENT_COMPILE
DRESULT w_GetInfoString(DStream *pStream, char *pInfoString, DDWORD maxLen, DDWORD *pActualLen)
{
	DDWORD version, objectDataPos, bspDataPos, len;

	STREAM_READ(version);
	if (version != 0x38)
		return DE_INVALIDWORLDFILE;

	STREAM_READ(objectDataPos);
	STREAM_READ(bspDataPos);
	STREAM_READ(len);

	if (maxLen == 0)
	{
		pInfoString[0] = 0;
	}
	else
	{
		if ((len+1) > maxLen)
			len = maxLen - 1;

		pStream->Read(pInfoString, len);
		pInfoString[len] = 0;
		}

	if (pActualLen)
		*pActualLen = len;

	return DE_OK;
}


// Reads a BSP's lightmaps (the client's part of the world file).
static void w_ReadClientData(DStream *pStream, WorldBsp *pBsp)
{
	DDWORD i, lightmapDataSize, size;
	WorldPoly *pPoly;
	DBYTE *pCurData;
	DBYTE height, width;

	pStream->SeekTo(pBsp->m_ClientDataPos);
	STREAM_READ(pBsp->m_Unknown114);

	for (i=0; i < pBsp->m_nPolies; i++)
	{
		STREAM_READ(pBsp->m_Polies[i]->m_LMVec);
	}

	STREAM_READ(lightmapDataSize);
	pBsp->m_pLightmapData = (DBYTE*)dalloc_z(lightmapDataSize);
	pBsp->m_MemoryUse += lightmapDataSize;

	pBsp->m_bLightmapped = FALSE;
	pCurData = pBsp->m_pLightmapData;
	for (i=0; i < pBsp->m_nPolies; i++)
	{
		pPoly = pBsp->m_Polies[i];
		if (pPoly->m_pSurface->m_Flags & SURF_LIGHTMAP)
		{
			STREAM_READ(width);
			STREAM_READ(height);
			pBsp->m_bLightmapped |= (width > 0) | (height > 0);

			pPoly->m_pLightmap = pCurData;
			*pCurData++ = width;
			*pCurData++ = height;

			size = (DDWORD)width * height * 2;
			pStream->Read(pCurData, size);
			pCurData += size;
		}
	}
}


DRESULT w_ReadLightmapData(MainWorld *pWorld, DStream *pStream)
{
	DDWORD i;

	w_ReadClientData(pStream, pWorld->m_pWorldBsp);
	for (i=0; i < pWorld->m_nWorldModels; i++)
	{
		w_ReadClientData(pStream, pWorld->m_WorldModels[i]->m_pOriginalBsp);
	}

	if (pStream->ErrorStatus() != DE_OK)
	{
		w_FreeLightmapData(pWorld);
		return DE_ERROR;
	}

	return DE_OK;
}


void w_FreeWorldLightmapData(WorldBsp *pBsp)
{
	DDWORD i;

	dfree(pBsp->m_pLightmapData);
	pBsp->m_pLightmapData = NULL;

	for (i=0; i < pBsp->m_nPolies; i++)
	{
		pBsp->m_Polies[i]->m_pLightmap = NULL;
	}
}


void w_FreeLightmapData(MainWorld *pWorld)
{
	DDWORD i;

	w_FreeWorldLightmapData(pWorld->m_pWorldBsp);
	for (i=0; i < pWorld->m_nWorldModels; i++)
	{
		w_FreeWorldLightmapData(pWorld->m_WorldModels[i]->m_pWorldBsp);
		}
	}

// Layout checks of the client data (OURS; TU context).
LT1_CHECKOFFSET(WorldBsp, m_ClientDataPos, 0x4)
LT1_CHECKOFFSET(WorldBsp, m_bLightmapped, 0x118)
LT1_CHECKOFFSET(WorldBsp, m_pLightmapData, 0x128)
LT1_CHECKOFFSET(WorldPoly, m_LMVec, 0x20)
LT1_CHECKOFFSET(WorldPoly, m_pLightmap, 0x34)
#endif


void w_TermSurfaceEffects(MainWorld *pWorld)
{
	SurfaceEffectInst *pCur, *pNext;

	pCur = pWorld->m_pSurfaceEffects;
	while (pCur)
	{
		pNext = pCur->m_pNext;
		pCur->m_pEffect->TermEffect(pCur->m_pData);
		dfree(pCur);
		pCur = pNext;
	}

	pWorld->m_pSurfaceEffects = NULL;
}


WorldData* w_FindWorldModel(DLink *pListHead, char *pName)
{
	DLink *pCur;
	WorldData *pWorldData;

	for (pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
	{
		pWorldData = (WorldData*)pCur->m_pData;
		if (strcmp(pWorldData->m_pWorldBsp->m_WorldName, pName) == 0)
			return pWorldData;
	}

	return NULL;
}


// Layout checks of the BSP (OURS; TU context for w_TransformWorldModel / w_GenerateTextureCoordinates).
LT1_CHECKOFFSET(WorldBsp, m_Planes, 0x8)
LT1_CHECKOFFSET(WorldBsp, m_nPlanes, 0xc)
LT1_CHECKOFFSET(WorldBsp, m_Nodes, 0x10)
LT1_CHECKOFFSET(WorldBsp, m_nNodes, 0x14)
LT1_CHECKOFFSET(WorldBsp, m_FastNodes, 0x18)
LT1_CHECKOFFSET(WorldBsp, m_nFastNodes, 0x1c)
LT1_CHECKOFFSET(WorldBsp, m_Surfaces, 0x20)
LT1_CHECKOFFSET(WorldBsp, m_nSurfaces, 0x24)
LT1_CHECKOFFSET(WorldBsp, m_LeafLists, 0x28)
LT1_CHECKOFFSET(WorldBsp, m_nLeafLists, 0x2c)
LT1_CHECKOFFSET(WorldBsp, m_Leafs, 0x30)
LT1_CHECKOFFSET(WorldBsp, m_nLeafs, 0x34)
LT1_CHECKOFFSET(WorldBsp, m_LeafPolies, 0x38)
LT1_CHECKOFFSET(WorldBsp, m_nLeafPolies, 0x3c)
// OURS: TU-local math helper hypothesis; exact Blood II overload/source identity is unknown.
static void w_MatVMulTargetOrder(DVector *pDest, const DMatrix *pMat, const DVector *pSrc)
{
	pDest->x = pMat->m[0][0] * pSrc->x + pMat->m[0][2] * pSrc->z + pMat->m[0][1] * pSrc->y + pMat->m[0][3];
	pDest->y = pMat->m[1][0] * pSrc->x + pMat->m[1][2] * pSrc->z + pMat->m[1][1] * pSrc->y + pMat->m[1][3];
	pDest->z = pMat->m[2][0] * pSrc->x + pMat->m[2][2] * pSrc->z + pMat->m[2][1] * pSrc->y + pMat->m[2][3];
}

void w_TransformWorldModel(WorldModelInstance *pInst, DMatrix *pMat)
{
	DDWORD i;
	DVector planePt;
	WorldBsp *pSrc, *pDest;

	pSrc = pInst->m_pWorldData->m_pOriginalBsp;
	pDest = pInst->m_pWorldData->m_pWorldBsp;
	if (!pSrc || !pDest)
		return;

	// Transform the node centers.
	for (i=0; i < pDest->m_nNodes; i++)
	{
		w_MatVMulTargetOrder(&pDest->m_Nodes[i].m_Center, (const DMatrix *)pMat, (const DVector *)&pSrc->m_Nodes[i].m_Center);
}

	// Transform the points.
	for (i=0; i < pDest->m_nPoints; i++)
{
		w_MatVMulTargetOrder(&pDest->m_Points[i].m_Vec, (const DMatrix *)pMat, (const DVector *)&pSrc->m_Points[i].m_Vec);
	}

	// Transform the planes!
	for (i=0; i < pDest->m_nPlanes; i++)
	{
		VEC_MULSCALAR(planePt, pSrc->m_Planes[i].m_Normal, pSrc->m_Planes[i].m_Dist);
		MatVMul_InPlace(pMat, &planePt);

		MatVMul_3x3(&pDest->m_Planes[i].m_Normal, pMat, &pSrc->m_Planes[i].m_Normal);
		pDest->m_Planes[i].m_Dist = VEC_DOT(pDest->m_Planes[i].m_Normal, planePt);
}

	// Transform the polies...
	for (i=0; i < pDest->m_nPolies; i++)
{
		w_MatVMulTargetOrder(&pDest->m_Polies[i]->m_Center, (const DMatrix *)pMat, (const DVector *)&pSrc->m_Polies[i]->m_Center);
	}
}


void w_GenerateTextureCoordinates(WorldPoly *pPoly)
{
	SPolyVertex *pVert, *pEnd;
	DVector vTemp;

	pVert = pPoly->m_Vertices;
	pEnd = pVert + pPoly->m_nVertices + pPoly->m_nExtraVertices;
	while (pVert != pEnd)
	{
		VEC_SUB(vTemp, *pVert->m_pPoint, pPoly->m_pSurface->O);
		pVert->m_U = VEC_DOT(vTemp, pPoly->m_pSurface->P);
		pVert->m_V = VEC_DOT(vTemp, pPoly->m_pSurface->Q);
		pVert++;
	}
}


WorldPortal* w_FindPortal(WorldBsp *pBsp, char *pName)
{
	DDWORD i;

	for (i=0; i < pBsp->m_nPortals; i++)
{
		if (strcmp(pBsp->m_Portals[i].m_pName, pName) == 0)
			return &pBsp->m_Portals[i];
		}

		return NULL;
}
