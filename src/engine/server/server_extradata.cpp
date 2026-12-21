// server_extradata.cpp -- per-object-type extra data of server objects: models (loaded through the
// server's model table), sprites, world models and containers; backup/restore for object conversion.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Seeded unit (recon/seeded/managers): AVP2-Reconstructed src/server/server_extradata.cpp with our
//   back-evolution edits. Original: server_extradata.cpp (seed name); Blood II 2.1 Server.dll
//   0x1feec..0x20485 (after the demo TU, before server_filemgr.cpp).
// Names: se_LoadModel, se_InitModel, se_InitSprite, se_InitWorldModel, BackupExtraData, RestoreExtraData
//   (their RETURN_ERROR names in 2.1); se_InitContainer, sm_InitExtraData, sm_TermExtraData (Shogo Linux
//   symbols); se_GetModel (AVP2 name of the find-or-load function; OURS for LT1).
// Back-evolved to 2.1 (Server.dll code): models load synchronously (model_Load on the opened stream, no
//   loader thread, no child models, no leeches) and are named with model_AddToStringList; one animation
//   tracker; the world model is found with w_FindWorldModel; LT1 MoveState::SetupBP; no Term functions.
//   The Client.exe build (no DE_SERVER_COMPILE) hands each loaded model to clienthack_InheritModel.
//   Statement forms (separate hElement, a Release in each branch, &pServerMgr->m_FileMgr without a local
//   in se_InitModel) are what reproduce the Server.dll/Client.exe code.
// Ours: the edits and comments.
#include <string.h>
#include "servermgr_lt1.h"
#include "server_extradata.h"
#include "moveobject.h"

#define DEBUG_PRINT(level, args) \
{ \
	if(g_DebugLevel >= level) \
	{ \
		dsi_PrintToConsole args; \
	} \
	}

Model*	model_Load(DStream *pStream);											// model.cpp 0x138bf (S)
char*	model_AddToStringList(Model *pModel, char *pString);					// model.cpp 0x1516e (S)
void	trk_Init(AnimTracker *pTracker, Model *pModel, DDWORD iAnim);			// animtracker 0x1000 (S)
WorldData*	w_FindWorldModel(DLink *pListHead, char *pName);					// world 0x7b28 (S)
DStream*	sf_OpenFile(ServerFileMgr *pMgr, char *pFilename);					// server_filemgr.cpp 0x2059d
#ifndef DE_SERVER_COMPILE
void	clienthack_InheritModel(Model *pModel);									// Client.exe 0x116e0 (name: Mac Shogo symbol)
#endif


// Loads a model file and adds it to the server's model table.
DRESULT se_LoadModel(CServerMgr *pServerMgr, char *pFilename, Model **ppModel)
{
	UsedFile *pUsedFile;
	ServerFileMgr *pFileMgr;
	DStream *pStream;
	Model *pModel;
	HHASHELEMENT hElement;

	*ppModel = NULL;
	pFileMgr = &pServerMgr->m_FileMgr;

	if(!sf_AddUsedFile(pFileMgr, pFilename, 0, &pUsedFile))
	{
		RETURN_ERROR_PARAM(1, se_LoadModel, DE_MISSINGFILE, pFilename);
	}

	DEBUG_PRINT(2, ("(Server) loading model: %s", pFilename));

	pStream = sf_OpenFile(pFileMgr, pFilename);
	if(!pStream)
{
		DEBUG_PRINT(1, ("Couldn't open model file %s", pFilename));
		RETURN_ERROR_PARAM(1, se_LoadModel, DE_MISSINGFILE, pFilename);
	}

	pModel = model_Load(pStream);
	if(!pModel)
	{
		pStream->Release();
		RETURN_ERROR_PARAM(1, se_LoadModel, DE_INVALIDMODELFILE, pFilename);
	}

	pStream->Release();

	hElement = hs_AddElement(pServerMgr->m_hModelTable, pFilename, strlen(pFilename));
	hs_SetElementUserData(hElement, pModel);
	pModel->m_pFilename = model_AddToStringList(pModel, pFilename);
		pModel->m_FileID = pUsedFile->m_FileID;
#ifndef DE_SERVER_COMPILE
	// Client.exe build: the client shares the model the local server loaded.
	clienthack_InheritModel(pModel);
#endif
	*ppModel = pModel;
	return DE_OK;
}


// Finds a model in the server's model table, or loads it.
DRESULT se_GetModel(CServerMgr *pServerMgr, char *pFilename, Model **ppModel)
{
	HHASHELEMENT hElement;

	hElement = hs_FindElement(pServerMgr->m_hModelTable, pFilename, strlen(pFilename));
	if(hElement)
	{
		*ppModel = (Model*)hs_GetElementUserData(hElement);
		return DE_OK;
	}

	return se_LoadModel(pServerMgr, pFilename, ppModel);
	}


// Sets up a model object: its file, skin and animation tracker.
DRESULT se_InitModel(CServerMgr *pServerMgr, DObject *pObject, ObjectCreateStruct *pStruct)
{
	ModelInstance *pInstance;
	char *pFilename, *pSkinName;
	Model *pModel;
	DRESULT dResult;

	pInstance = (ModelInstance*)pObject;
	pFilename = pStruct->m_Filename;
	pSkinName = pStruct->m_SkinName;

	if(!sf_AddUsedFile(&pServerMgr->m_FileMgr, pFilename, 0, &pObject->sd->m_pFile))
	{
		DEBUG_PRINT(1, ("Couldn't find model file %s.  Trying models/default.abc", pFilename));

		if(!sf_AddUsedFile(&pServerMgr->m_FileMgr, "models\\default.abc", 0, &pObject->sd->m_pFile))
		{
			RETURN_ERROR_PARAM(1, se_InitModel, DE_MISSINGFILE, pFilename);
		}

		pFilename = "models\\default.abc";
	}

	if(pSkinName[0] != 0)
	{
		if(!sf_AddUsedFile(&pServerMgr->m_FileMgr, pSkinName, 0, &pObject->sd->m_pSkin))
		{
			dsi_PrintToConsole("Couldn't find model skin %s.", pSkinName);
			sf_AddUsedFile(&pServerMgr->m_FileMgr, "skins\\default.dtx", 0, &pObject->sd->m_pSkin);
		}
	}

	dResult = se_GetModel(pServerMgr, pFilename, &pModel);
	if(dResult != DE_OK)
		return dResult;

	trk_Init(&pInstance->m_AnimTracker, pModel, 0);
	pInstance->m_AnimTracker.m_Flags |= AT_DOCALLBACKS;
	pInstance->m_AnimTracker.m_pUserData = pInstance;
	return DE_OK;
}


DRESULT se_InitSprite(CServerMgr *pServerMgr, DObject *pObject, ObjectCreateStruct *pStruct)
	{
	SpriteInstance *pInstance;
	char *pFilename;
	ServerFileMgr *pFileMgr;

	pInstance = (SpriteInstance*)pObject;
	pFilename = pStruct->m_Filename;
	pInstance->m_ClipperPoly = INVALID_HPOLY;
	pFileMgr = &pServerMgr->m_FileMgr;

	if(!sf_AddUsedFile(pFileMgr, pFilename, 0, &pObject->sd->m_pFile))
		{
		DEBUG_PRINT(1, ("Couldn't find sprite file %s, using sprites/default.spr.", pFilename));

		pFilename = "sprites\\default.spr";
		if(!sf_AddUsedFile(pFileMgr, pFilename, 0, &pObject->sd->m_pFile))
	{
			RETURN_ERROR_PARAM(1, se_InitSprite, DE_MISSINGFILE, pFilename);
			}
		}

	return DE_OK;
}


DRESULT se_InitWorldModel(CServerMgr *pServerMgr, DObject *pObject, ObjectCreateStruct *pStruct)
{
	WorldModelInstance *pInstance;
	WorldData *pWorldData;
	WorldBsp *pModelBsp;
	DVector newDims;
	MoveState moveState;

	pInstance = (WorldModelInstance*)pObject;
	pWorldData = w_FindWorldModel(&pServerMgr->m_pWorld->m_WorldModels, pStruct->m_Filename);
	if(pWorldData)
	{
		pModelBsp = pWorldData->m_pOriginalBsp;
		pInstance->m_pWorldData = pWorldData;
		pWorldData->m_pOriginalBsp->m_pWorldObject = pObject;

		// Move the OBJECT to the center of the world model geometry.
		VEC_COPY(pObject->m_Pos, pModelBsp->m_WorldTranslation);

		// Set its dims for it.
		VEC_SUB(newDims, pModelBsp->m_MaxBox, pModelBsp->m_MinBox);
		VEC_MULSCALAR(newDims, newDims, 0.5f);
		moveState.SetupBP(pServerMgr->m_pWorld->m_pWorldBsp, pServerMgr->m_pMoveAbstract, pObject);
		ChangeObjectDimensions(&moveState, newDims, FALSE, TRUE);
		return DE_OK;
	}
	else
	{
		RETURN_ERROR(1, se_InitWorldModel, DE_MISSINGWORLDMODEL);
		}
	}


DRESULT se_InitContainer(CServerMgr *pServerMgr, DObject *pObject, ObjectCreateStruct *pStruct)
{
	return se_InitWorldModel(pServerMgr, pObject, pStruct);
}


struct ExtraDataStruct
{
	DRESULT (*Init)(CServerMgr *pServerMgr, DObject *pObject, ObjectCreateStruct *pStruct);
	DRESULT (*Term)(CServerMgr *pServerMgr, DObject *pObject);
};

ExtraDataStruct g_ExtraDataStructs[NUM_OBJECTTYPES] =
{
	NULL, NULL,							// OT_NORMAL
	se_InitModel, NULL,					// OT_MODEL
	se_InitWorldModel, NULL,			// OT_WORLDMODEL
	se_InitSprite, NULL,				// OT_SPRITE
	NULL, NULL,							// OT_LIGHT
	NULL, NULL,							// OT_CAMERA
	NULL, NULL,							// OT_PARTICLESYSTEM
	NULL, NULL,							// OT_POLYGRID
	NULL, NULL,							// OT_LINESYSTEM
	se_InitContainer, NULL				// OT_CONTAINER
};


DRESULT sm_InitExtraData(CServerMgr *pServerMgr, DObject *pObject, ObjectCreateStruct *pStruct)
{
	if(g_ExtraDataStructs[pObject->m_ObjectType].Init)
		return g_ExtraDataStructs[pObject->m_ObjectType].Init(pServerMgr, pObject, pStruct);

	return DE_OK;
}


DRESULT sm_TermExtraData(CServerMgr *pServerMgr, DObject *pObject)
{
	if(g_ExtraDataStructs[pObject->m_ObjectType].Term)
		return g_ExtraDataStructs[pObject->m_ObjectType].Term(pServerMgr, pObject);

	return DE_OK;
}


DRESULT BackupExtraData(DObject *pObject, ExtraDataBackup *pBackup)
	{
	if(!pObject || !pObject->sd)
	{
		RETURN_ERROR(1, BackupExtraData, DE_INVALIDPARAMS);
	}

	pBackup->m_pFile = pObject->sd->m_pFile;
	pBackup->m_pSkin = pObject->sd->m_pSkin;

	if(pObject->m_ObjectType == OT_MODEL)
		pBackup->m_AnimTracker = ((ModelInstance*)pObject)->m_AnimTracker;

	return DE_OK;
	}


DRESULT RestoreExtraData(DObject *pObject, ExtraDataBackup *pBackup)
{
	if(!pObject || !pObject->sd)
	{
		RETURN_ERROR(1, RestoreExtraData, DE_INVALIDPARAMS);
	}

	pObject->sd->m_pFile = pBackup->m_pFile;
	pObject->sd->m_pSkin = pBackup->m_pSkin;

	if(pObject->m_ObjectType == OT_MODEL)
		((ModelInstance*)pObject)->m_AnimTracker = pBackup->m_AnimTracker;

	return DE_OK;
	}
