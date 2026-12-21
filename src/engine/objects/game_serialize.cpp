// game_serialize.cpp -- save/load of the server's objects (save games): sm_SaveObjects / sm_RestoreObjects
// and their per-object helpers. Blood II 2.1 Server.dll 0xcc07..0xe260 (the whole TU: after
// FullIntersectLine.cpp, before geomroutines.cpp's static initializer at 0xe261) and its Client.exe copy
// 0x25710..0x2721f (the client links the server for local games).
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Seeded unit (recon/seeded/engine_avp2): AVP2-Reconstructed src/server/game_serialize.cpp (LT2.2 Talon,
//   community byte-matching reconstruction) with our back-evolution edits.
// Original file name: game_serialize.cpp (AVP2 / Jupiter name; the link position between
//   FullIntersectLine.cpp and geomroutines.cpp / Huffman.cpp agrees with it alphabetically).
// Names: Shogo Linux server.dll symbols (sm_SaveObjects, sm_SaveObjectData, sm_SaveAttachments,
//   sm_SaveInterlinks, sm_RestoreObjects, sm_CreateNextObject, sm_RestoreNextObject, sm_RestoreAttachments,
//   sm_RestoreInterlinks with their parameter types; GetWordCRC(char*, unsigned short); trk_SetCurTime;
//   om_ClearSerializeIDs; ToModel / ToWorldModel; the CPacket accessors); RETURN_ERROR strings of the image
//   (sm_RestoreObjects, RestoreObjects, sm_CreateNextObject, sm_RestoreNextObject, RestoreAttachments,
//   RestoreInterlinks); the rest from the seed.
// Statement order: the Shogo Linux bodies (unoptimized GCC: one call per stream operator / inline accessor)
//   agree with the Blood II 2.1 code; Client.exe (/O2) shows the inline accessors (packet.h) and the
//   element-wise VEC_COPY / ROT_COPY (Server.dll /O1 would copy whole structs with movsd).
// LT1 vs the seed (Server.dll code): DStream instead of ILTStream; explicit CServerMgr*; one world BSP
//   (portal states of m_pWorld->m_pWorldBsp, not of every world model); no m_Flags2 / skins array /
//   deactivation times; the object saves itself into a CPacket from CServerMgr::GetPacket() (its LMessage),
//   stored as length + data + GetWordCRC word (no CLTMessage_Stream with a CRC after each item), and a
//   restore must consume the whole message; models also store their animation tracker (animation index,
//   time, flags -- the restore writes the time instead of reading it, kept as in the original); the
//   client reference keeps its flags; no restore-progress globals; the save file version is still 1113.
// Ours: the edits and comments.
#define __GAME_SERIALIZE__     // OURS: TU-context guard, enables the CPacket accessors in packet.h
#include <stdio.h>
#include <string.h>
#include "servermgr_lt1.h"
#include "s_Object.h"
#include "classbind.h"
#include "moveobject.h"
#include "de_memory.h"


// A world portal (WorldBsp::m_Portals, 0x24 bytes; as s_client.cpp / serverde_impl.cpp view it).
struct WorldPortal_t
{
    DDWORD      m_Unk_00;
    D_WORD      m_Unk_04;
    D_WORD      m_Flags;            // +0x06 [STRICT sm_SaveObjects]
    BYTE        m_Unk_08[0x24 - 8];
};

// CPacket::m_ErrorFlags bit 0: the packet is a save-game message (object references by serialize ID;
// slmessagehelper.cpp) [STRICT]. Name ours.
#define PACKETFLAG_SAVING       1

// The size the object messages may grow to (ours: name; 0x2000 [STRICT]).
#define SERIALIZE_PACKET_LEN    0x2000

#define INVALID_SERIALIZEID	0xFFFF

#define IFLAG_INACTIVE_MASK     0x38    // name: Shogo 2.2 debug ASSERT text (S_Object.cpp)
#define MO_SETCHANGEFLAG        (1<<1)  // (A)

void		om_ClearSerializeIDs(ObjectMgr *pMgr);									// objectmgr.cpp 0x1af2d (S)
D_WORD		GetWordCRC(char *pData, D_WORD len);									// 0x18518 (S)
DBOOL		trk_SetCurAnim(AnimTracker *pTracker, DDWORD iAnim, DBOOL bAllowTransition);	// 0x10e1 (S)
void		trk_SetCurTime(AnimTracker *pTracker, DDWORD time, DBOOL bAllowTransition);	// 0x1099 (S)
void		FullMoveObject(CServerMgr *pServerMgr, DObject *pObj, DVector *pNewPos, DDWORD flags);	// SMoveAbstract.cpp
DRESULT		om_CreateAttachment(ObjectMgr *pMgr, DObject *pParent, D_WORD childID, int iSocket,
				DVector *pOffset, DRotation *pRotOffset, Attachment **ppAttachment);	// objectmgr.cpp 0x1addb (S)
float		time_GetTime();


// Object casts (Shogo Linux ToModel / ToWorldModel; inline -- the LT1 header that has them is not
// reconstructed, serverde_impl.cpp has its own ToModel).
inline ModelInstance* ToModel(DObject *pObj)				{return (ModelInstance*)pObj;}
inline WorldModelInstance* ToWorldModel(DObject *pObj)	{return (WorldModelInstance*)pObj;}


// The save file version.
DDWORD g_dwSaveFileVersion = 1113;


void sm_SaveObjectData(CServerMgr *pServerMgr, DObject *pObj, DStream *pStream, DDWORD dwParam);
void sm_SaveAttachments(CServerMgr *pServerMgr, DObject *pObject, DStream *pStream);
void sm_SaveInterlinks(CServerMgr *pServerMgr, DObject *pObject, DStream *pStream);


void sm_SaveObjects(CServerMgr *pServerMgr, DStream *pStream, ObjectList *pList, DDWORD dwParam,
	DDWORD flags)
{
	DDWORD terminator;
	DObject *pObj;
	ObjectLink *pLink;
	HHASHITERATOR hIterator;
	HHASHELEMENT hElement;
	DBYTE bAnyMore;
	DECommandVar *pCurVar;
	char strTemp[201];
	DObject **pObjects;
	int nObjects;
	int i;
	WorldBsp *pBsp;
	DDWORD nPortals, iPortal;

	// Make the actual list of ones we're going to save.
	pObjects = new DObject*[pList->m_nInList];
	if (!pObjects)
		return;

	nObjects = 0;
	for (pLink=pList->m_pFirstLink; pLink; pLink=pLink->m_pNext)
	{
		pObj = (DObject*)pLink->m_hObject;

		// Skip the always load objects.
		if (cb_IsClassFlagSet(pServerMgr->m_ClassMgr.m_ClassModule, pObj->sd->m_pClass, CF_ALWAYSLOAD))
			continue;

		pObjects[nObjects++] = pObj;
	}

	// Setup the serialize IDs.
	om_ClearSerializeIDs(&pServerMgr->m_ObjectMgr);
	for (i=0; i < nObjects; i++)
	{
		pObjects[i]->m_SerializeID = (D_WORD)i;
	}

	STREAM_WRITE(g_dwSaveFileVersion);
	STREAM_WRITE(nObjects);

	STREAM_WRITE(pServerMgr->m_nTargetTimeSteps);
	STREAM_WRITE(pServerMgr->m_TargetTimeBase);
	STREAM_WRITE(pServerMgr->m_TargetTime);
	STREAM_WRITE(pServerMgr->m_FrameCode);
	STREAM_WRITE(pServerMgr->m_LastTargetTimeBase);
	STREAM_WRITE(pServerMgr->m_GameTime);
	STREAM_WRITE(pServerMgr->m_TimeOffset);

	// Save the portal states.
	if ((flags & SAVEOBJECTS_SAVEPORTALS) && pServerMgr->m_pWorld)
	{
		pBsp = pServerMgr->m_pWorld->m_pWorldBsp;

			nPortals = pBsp->m_nPortals;
			STREAM_WRITE(nPortals);

			for (iPortal=0; iPortal < nPortals; iPortal++)
			{
				STREAM_WRITE(pBsp->m_Portals[iPortal].m_Flags);
			}
		}
	else
	{
		nPortals = (DDWORD)-1;
		STREAM_WRITE(nPortals);
	}

	// Write out the game console state..
	if (flags & SAVEOBJECTS_SAVEGAMECONSOLE)
	{
		bAnyMore = 1;

		hIterator = hs_GetFirstElement(pServerMgr->m_ConsoleState.m_VarHash);
		while (hIterator)
		{
			hElement = hs_GetNextElement(&hIterator);
			pCurVar = (DECommandVar*)hs_GetElementUserData(hElement);

			STREAM_WRITE(bAnyMore);

			// It does the strncpy stuff here so the file doesn't become unreadable later
			// if the string was too long for the read buffer.
			strncpy(strTemp, pCurVar->pVarName, sizeof(strTemp)-1);
			pStream->WriteString(strTemp);

			strncpy(strTemp, pCurVar->pStringVal, sizeof(strTemp)-1);
			pStream->WriteString(strTemp);
		}
	}

	bAnyMore = 0;
	STREAM_WRITE(bAnyMore);

	for (i=0; i < nObjects; i++)
	{
		sm_SaveObjectData(pServerMgr, pObjects[i], pStream, dwParam);
	}

	// Write the terminator.
	terminator = (DDWORD)-1;
	STREAM_WRITE(terminator);

	// Save attachments and interlinks.
	for (i=0; i < nObjects; i++)
	{
		sm_SaveAttachments(pServerMgr, pObjects[i], pStream);
		sm_SaveInterlinks(pServerMgr, pObjects[i], pStream);
	}

	bAnyMore = 0;
	STREAM_WRITE(bAnyMore);
	delete [] pObjects;
}


void sm_SaveObjectData(CServerMgr *pServerMgr, DObject *pObj, DStream *pStream, DDWORD dwParam)
{
	DDWORD curPos, nextPos, objDataPos;
	CPacket *pPacket;
	char *pStr;
	D_WORD i;
	D_WORD skyIndex;
	DDWORD animIndex;
	D_WORD crc;
	ModelInstance *pModel;

	// Make space for the 'next object' indicator.
	curPos = 0;

	// The object saves itself into a packet.
	pPacket = pServerMgr->GetPacket();
	pPacket->Init(SERIALIZE_PACKET_LEN, MAX_PACKET_LEN);
	pPacket->SetFlags(pPacket->GetFlags() | PACKETFLAG_SAVING);
	pPacket->SetExtraHeaderBytes(0);

	nextPos = pStream->GetPos();
	STREAM_WRITE(curPos);

	objDataPos = pStream->GetPos();
	STREAM_WRITE(curPos);

	// Save the object state.
	pStream->WriteString(pObj->sd->m_pClass->m_ClassName);

	// Save stuff for the ObjectCreateStruct.
	STREAM_WRITE(pObj->m_ObjectType);
	STREAM_WRITE(pObj->m_Flags);
	STREAM_WRITE(pObj->m_Pos);
	STREAM_WRITE(pObj->m_Scale);
	STREAM_WRITE(pObj->m_Rotation);
	STREAM_WRITE(pObj->m_UserFlags);

	if (pObj->sd->m_hName)
		pStr = (char*)hs_GetElementKey(pObj->sd->m_hName, NULL);
	else
		pStr = g_EmptyString;

	pStream->WriteString(pStr);

	if (pObj->m_ObjectType == OT_WORLDMODEL)
	{
		pStream->WriteString(ToWorldModel(pObj)->m_pWorldData->m_pOriginalBsp->m_WorldName);
	}
	else
	{
		pStr = sf_GetUsedFilename(&pServerMgr->m_FileMgr, pObj->sd->m_pFile);
		pStream->WriteString(pStr);
	}

	pStr = sf_GetUsedFilename(&pServerMgr->m_FileMgr, pObj->sd->m_pSkin);
			pStream->WriteString(pStr);

	if (pObj->m_ObjectType == OT_LIGHT)
	{
		STREAM_WRITE(((DynamicLight*)pObj)->m_LightRadius);
	}

	if (pObj->m_ObjectType == OT_CONTAINER)
	{
		STREAM_WRITE(((ContainerInstance*)pObj)->m_ContainerCode);
	}

	STREAM_WRITE(pObj->sd->m_NextUpdate);

	// Save other stuff.
	STREAM_WRITE(pObj->m_BPriority);

	// Write the special effect message.
	DBYTE bSpecialEffectMessage = !!pObj->sd->m_SFXMsg;
	STREAM_WRITE(bSpecialEffectMessage);
	if (bSpecialEffectMessage)
	{
		STREAM_WRITE(pObj->sd->m_SFXMsg->m_DataLen);
		pStream->Write(pObj->sd->m_SFXMsg->GetData(), pObj->sd->m_SFXMsg->m_DataLen);
	}

	STREAM_WRITE(pObj->m_ColorR);
	STREAM_WRITE(pObj->m_ColorG);
	STREAM_WRITE(pObj->m_ColorB);
	STREAM_WRITE(pObj->m_ColorA);
	STREAM_WRITE(pObj->m_Velocity);
	STREAM_WRITE(pObj->m_Acceleration);
	STREAM_WRITE(pObj->m_FrictionCoefficient);
	STREAM_WRITE(pObj->m_Mass);
	STREAM_WRITE(pObj->m_ForceIgnoreLimitSqr);
	STREAM_WRITE(pObj->m_Dims);
	STREAM_WRITE(pObj->m_InternalFlags);

	if (pObj->m_InternalFlags & IFLAG_INSKY)
	{
		skyIndex = 0;
		for (i=0; i < MAX_SKYOBJECTS; i++)
		{
			if (pServerMgr->m_SkyObjects[i] == pObj->m_ObjectID)
			{
				skyIndex = i;
			}
		}

		STREAM_WRITE(skyIndex);
	}

	// Models save their animation state.
	if (pObj->m_ObjectType == OT_MODEL)
	{
		pModel = ToModel(pObj);

		animIndex = pModel->m_AnimTracker.m_pCurAnim - pModel->m_AnimTracker.m_pModel->m_Anims;
		STREAM_WRITE(animIndex);
		STREAM_WRITE(pModel->m_AnimTracker.m_CurTime);
		STREAM_WRITE(pModel->m_AnimTracker.m_Flags);
	}

	// Save client data.
	DBYTE bHasClient = !!pObj->sd->m_pClient;
	STREAM_WRITE(bHasClient);

	if (bHasClient)
	{
		STREAM_WRITE(pObj->sd->m_pClient->m_ClientFlags);
		pStream->WriteString(pObj->sd->m_pClient->m_Name);
	}

	// Set the 'object data position' indicator.
	curPos = pStream->GetPos();
	pStream->SeekTo(objDataPos);
	STREAM_WRITE(curPos);
	pStream->SeekTo(curPos);

	// Let the object save its data and store it with its CRC.
	pObj->sd->m_pClass->m_EngineMessageFn(pObj->sd->m_pObject, MID_SAVEOBJECT, pPacket->GetLMessage(), (float)dwParam);

	STREAM_WRITE(pPacket->m_DataLen);
	pStream->Write(pPacket->GetData(), pPacket->m_DataLen);

	crc = GetWordCRC((char*)pPacket->GetData(), pPacket->m_DataLen);
	STREAM_WRITE(crc);

	// Store the 'next object position' indicator.
	curPos = pStream->GetPos();
	pStream->SeekTo(nextPos);
	STREAM_WRITE(curPos);
	pStream->SeekTo(curPos);

	pPacket->Release();
}


void sm_SaveAttachments(CServerMgr *pServerMgr, DObject *pObject, DStream *pStream)
{
	Attachment *pCur;
	DObject *pChild;
	D_WORD count;

	// Get the number of (valid) attachments.
	count = 0;
	for (pCur=pObject->m_Attachments; pCur; pCur=pCur->m_pNext)
	{
		pChild = sm_FindObject(pServerMgr, pCur->m_nChildID);
		if (pChild && pChild->m_SerializeID != INVALID_SERIALIZEID)
		{
			++count;
		}
	}

	// Save each one out.
	STREAM_WRITE(count);
	for (pCur=pObject->m_Attachments; pCur; pCur=pCur->m_pNext)
	{
		pChild = sm_FindObject(pServerMgr, pCur->m_nChildID);
		if (pChild && pChild->m_SerializeID != INVALID_SERIALIZEID)
		{
			STREAM_WRITE(pCur->m_OffsetPos);
			STREAM_WRITE(pCur->m_OffsetRot);
			STREAM_WRITE(pChild->m_SerializeID);
			STREAM_WRITE(pCur->m_iSocket);
		}
	}
}


void sm_SaveInterlinks(CServerMgr *pServerMgr, DObject *pObject, DStream *pStream)
{
	D_WORD count;
	DLink *pCur;
	InterLink *pLink;
	DObject *pOther;
	DBYTE tempType;

	count = 0;
	for (pCur=pObject->sd->m_Links.m_pNext; pCur != &pObject->sd->m_Links; pCur=pCur->m_pNext)
	{
		pLink = (InterLink*)pCur->m_pData;

		if (pLink->m_pOwner == pObject &&
			(pLink->m_Type == LINKTYPE_INTERLINK || pLink->m_Type == LINKTYPE_CONTAINER))
		{
			pOther = (DObject*)pLink->m_pOther;
			if (pOther->m_SerializeID != INVALID_SERIALIZEID)
			{
				++count;
			}
		}
	}

	STREAM_WRITE(count);
	for (pCur=pObject->sd->m_Links.m_pNext; pCur != &pObject->sd->m_Links; pCur=pCur->m_pNext)
	{
		pLink = (InterLink*)pCur->m_pData;

		if (pLink->m_pOwner == pObject &&
			(pLink->m_Type == LINKTYPE_INTERLINK || pLink->m_Type == LINKTYPE_CONTAINER))
		{
			pOther = (DObject*)pLink->m_pOther;
			if (pOther->m_SerializeID != INVALID_SERIALIZEID)
			{
				tempType = (DBYTE)pLink->m_Type;
				STREAM_WRITE(tempType);
				STREAM_WRITE(pOther->m_SerializeID);
			}
		}
	}
}


DRESULT sm_CreateNextObject(CServerMgr *pServerMgr, DStream *pStream, DObject **ppObj,
	DDWORD dwParam);
DRESULT sm_RestoreNextObject(CServerMgr *pServerMgr, DStream *pStream, DObject *pObj,
	DDWORD dwParam);
DRESULT sm_RestoreAttachments(CServerMgr *pServerMgr, DObject *pObject, DStream *pStream,
	DObject **pObjects, int objectCount);
DRESULT sm_RestoreInterlinks(CServerMgr *pServerMgr, DObject *pObject, DStream *pStream,
	DObject **pObjects, int objectCount);


DRESULT sm_RestoreObjects(CServerMgr *pServerMgr, DStream *pStream, DDWORD dwParam, DDWORD flags)
{
	DDWORD version, startPos;
	DDWORD dummy_nTargetTimeSteps;
	float dummy_TargetTimeBase;
	float dummy_TargetTime;
	DDWORD dummy_FrameCode;
	float dummy_LastTargetTimeBase;
	float dummy_GameTime;
	float dummy_TimeOffset;
	DRESULT dResult;
	DObject **pObjects;
	int i, objectCount;
	DDWORD nPortals, iPortal;
	WorldBsp *pBsp;
	DBYTE bMore;
	char tempStr[201], tempStr2[201], cmd[500];

	STREAM_READ(version);
	STREAM_READ(objectCount);

	// Restore timers.
	if (flags & RESTOREOBJECTS_RESTORETIME)
	{
		STREAM_READ(pServerMgr->m_nTargetTimeSteps);
		STREAM_READ(pServerMgr->m_TargetTimeBase);
		STREAM_READ(pServerMgr->m_TargetTime);
		STREAM_READ(pServerMgr->m_FrameCode);
		STREAM_READ(pServerMgr->m_LastTargetTimeBase);
		STREAM_READ(pServerMgr->m_GameTime);
		STREAM_READ(pServerMgr->m_TimeOffset);
	}
	else
	{
		STREAM_READ(dummy_nTargetTimeSteps);
		STREAM_READ(dummy_TargetTimeBase);
		STREAM_READ(dummy_TargetTime);
		STREAM_READ(dummy_FrameCode);
		STREAM_READ(dummy_LastTargetTimeBase);
		STREAM_READ(dummy_GameTime);
		STREAM_READ(dummy_TimeOffset);
	}

	// Restore the portal states.
	STREAM_READ(nPortals);
	if (nPortals != (DDWORD)-1)
	{
		if (!pServerMgr->m_pWorld || nPortals != pServerMgr->m_pWorld->m_pWorldBsp->m_nPortals)
		{
			RETURN_ERROR(1, sm_RestoreObjects, LT_NOTINITIALIZED);
		}

		pBsp = pServerMgr->m_pWorld->m_pWorldBsp;
			for (iPortal=0; iPortal < nPortals; iPortal++)
			{
				STREAM_READ(pBsp->m_Portals[iPortal].m_Flags);
		}
	}

	pServerMgr->m_TimeOffset = pServerMgr->m_TargetTime - (time_GetTime() + pServerMgr->m_TimeOffset);

	if (version != g_dwSaveFileVersion)
	{
		RETURN_ERROR(1, sm_RestoreObjects, DE_INVALIDVERSION);
	}

	sm_CheckObjectIntegrity(pServerMgr);

	// Read in the console state variables.
	while (1)
	{
		STREAM_READ(bMore);
		if (!bMore)
			break;

		pStream->ReadString(tempStr, sizeof(tempStr));
		pStream->ReadString(tempStr2, sizeof(tempStr2));
		if (pStream->ErrorStatus() != DE_OK)
		{
			RETURN_ERROR(1, RestoreObjects, LT_INVALIDFILE);
		}

		sprintf(cmd, "%s %s", tempStr, tempStr2);
		cc_HandleCommand2(&pServerMgr->m_ConsoleState, cmd, CC_NOCOMMANDS);
	}

	startPos = pStream->GetPos();

	pObjects = (DObject**)dalloc_z(sizeof(DObject*) * objectCount);

	// Create the objects and restore their engine variable state.
	pStream->SeekTo(startPos);
	i = 0;
	while ((dResult = sm_CreateNextObject(pServerMgr, pStream, &pObjects[i++], dwParam)) == DE_OK);

	if (dResult == DE_FINISHED)
	{
		// Set their serialize IDs.
		om_ClearSerializeIDs(&pServerMgr->m_ObjectMgr);
		for (i=0; i < objectCount; i++)
		{
			pObjects[i]->m_SerializeID = (D_WORD)i;
		}

		sm_CheckObjectIntegrity(pServerMgr);

		// Then tell each object to restore itself.
		pStream->SeekTo(startPos);
		i = 0;
		while ((dResult = sm_RestoreNextObject(pServerMgr, pStream, pObjects[i++], dwParam)) == DE_OK);

		// If all was well, restore attachments.
		if (dResult == DE_FINISHED)
		{
			for (i=0; i < objectCount; i++)
			{
				dResult = sm_RestoreAttachments(pServerMgr, pObjects[i], pStream, pObjects, objectCount);
				if (dResult != DE_OK)
					break;

				dResult = sm_RestoreInterlinks(pServerMgr, pObjects[i], pStream, pObjects, objectCount);
				if (dResult != DE_OK)
					break;
			}
		}
	}

	dfree(pObjects);

	if (dResult != DE_OK && dResult != DE_FINISHED)
		return dResult;

	sm_CheckObjectIntegrity(pServerMgr);
	return DE_OK;
}



// ------------------------------------------------------------------------ //
// Creates the next object from a file.
// ------------------------------------------------------------------------ //

DRESULT sm_CreateNextObject(CServerMgr *pServerMgr, DStream *pStream, DObject **ppObj,
	DDWORD dwParam)
{
	DDWORD nextObjectPos, objDataPos;
	ObjectCreateStruct createStruct;
	DObject tempObj;
	SObjData tempData;
	char className[201];
	ClassDef *pClass;
	LPBASECLASS pBaseClass;
	DObject *pObj;
	DRESULT dResult;
	float tempRadius;
	DBYTE bSpecialEffectMessage, bHasClient;
	D_WORD messageLen;
	D_WORD skyIndex;
	DDWORD tempInternalFlags, clientFlags;
	char clientName[301];
	ClientRef *pClientRef;
	MoveState moveState;
	ModelInstance *pModel;
	AnimTracker *pTracker;
	DDWORD animIndex, curTime;

	STREAM_READ(nextObjectPos);
	if (nextObjectPos == (DDWORD)-1)
		return DE_FINISHED;

	STREAM_READ(objDataPos);

	// Setup an ObjectCreateStruct and create the object.  It reads each member into the
	// DObject first to make sure it reads in the right data type.
	INIT_OBJECTCREATESTRUCT(createStruct);
	pStream->ReadString(className, sizeof(className));

	pClass = cb_FindClass(pServerMgr->m_ClassMgr.m_ClassModule, className);
	if (!pClass)
	{
		sm_SetupError(pServerMgr, DE_CANTRESTOREOBJECT, className);
		RETURN_ERROR_PARAM(1, sm_CreateNextObject, DE_CANTRESTOREOBJECT, className);
	}

	STREAM_READ(tempObj.m_ObjectType);
	STREAM_READ(tempObj.m_Flags);
	STREAM_READ(tempObj.m_Pos);
	STREAM_READ(tempObj.m_Scale);
	STREAM_READ(tempObj.m_Rotation);
	STREAM_READ(tempObj.m_UserFlags);

	createStruct.m_ObjectType = tempObj.m_ObjectType;
	createStruct.m_Flags = tempObj.m_Flags;
	VEC_COPY(createStruct.m_Pos, tempObj.m_Pos);
	VEC_COPY(createStruct.m_Scale, tempObj.m_Scale);
	ROT_COPY(createStruct.m_Rotation, tempObj.m_Rotation);

	pStream->ReadString(createStruct.m_Name, MAX_CS_FILENAME_LEN);
	pStream->ReadString(createStruct.m_Filename, MAX_CS_FILENAME_LEN);
		pStream->ReadString(createStruct.m_SkinName, MAX_CS_FILENAME_LEN);

	if (tempObj.m_ObjectType == OT_LIGHT)
	{
		STREAM_READ(tempRadius);
	}

	if (tempObj.m_ObjectType == OT_CONTAINER)
	{
		STREAM_READ(createStruct.m_ContainerCode);
	}

	STREAM_READ(tempData.m_NextUpdate);
	createStruct.m_NextUpdate = tempData.m_NextUpdate;

	// Create the object.
	pBaseClass = sm_AllocateObjectOfClass(pServerMgr, pClass);

	pClass->m_EngineMessageFn(pBaseClass, MID_PRECREATE, &createStruct, PRECREATE_SAVEGAME);

	dResult = sm_AddObjectToWorld(g_pServerMgr, pBaseClass, pClass, &createStruct, INVALID_OBJECTID,
		PRECREATE_SAVEGAME, &pObj);
	if (dResult != DE_OK)
		return dResult;

	// Copy data over.
	pObj->m_UserFlags = tempObj.m_UserFlags;
	if (pObj->m_ObjectType == OT_LIGHT)
	{
		((DynamicLight*)pObj)->m_LightRadius = tempRadius;
	}

	// Now read the rest of the data in.
	STREAM_READ(pObj->m_BPriority);

	// Read the special effect message.
	STREAM_READ(bSpecialEffectMessage);
	if (bSpecialEffectMessage)
	{
		STREAM_READ(messageLen);

		pObj->sd->m_SFXMsg = packet_Get();
		pObj->sd->m_SFXMsg->Init(messageLen, MAX_PACKET_LEN);
		pObj->sd->m_SFXMsg->m_DataLen = messageLen;

		pStream->Read(pObj->sd->m_SFXMsg->GetData(), pObj->sd->m_SFXMsg->m_DataLen);
	}

	STREAM_READ(pObj->m_ColorR);
	STREAM_READ(pObj->m_ColorG);
	STREAM_READ(pObj->m_ColorB);
	STREAM_READ(pObj->m_ColorA);
	STREAM_READ(pObj->m_Velocity);
	STREAM_READ(pObj->m_Acceleration);
	STREAM_READ(pObj->m_FrictionCoefficient);
	STREAM_READ(pObj->m_Mass);
	STREAM_READ(pObj->m_ForceIgnoreLimitSqr);
	STREAM_READ(pObj->m_Dims);

	STREAM_READ(tempInternalFlags);

	if (tempInternalFlags & IFLAG_INSKY)
	{
		STREAM_READ(skyIndex);
		if (skyIndex >= MAX_SKYOBJECTS)
		{
			sm_SetupError(pServerMgr, DE_CANTRESTOREOBJECT, className);
			RETURN_ERROR_PARAM(1, sm_CreateNextObject, DE_CANTRESTOREOBJECT, className);
		}
	}

	// Restore the model's animation (the original writes the time instead of reading it).
	if (pObj->m_ObjectType == OT_MODEL)
	{
		pModel = ToModel(pObj);

		STREAM_READ(animIndex);
		STREAM_WRITE(curTime);		// sic (Server.dll / Client.exe call DStream::Write here)

		pTracker = &pModel->m_AnimTracker;
		trk_SetCurAnim(pTracker, animIndex, FALSE);
		trk_SetCurTime(pTracker, curTime, FALSE);

		STREAM_READ(pModel->m_AnimTracker.m_Flags);
	}

	moveState.SetupBP(pServerMgr->m_pWorld->m_pWorldBsp, pServerMgr->m_pMoveAbstract, pObj);
	ChangeObjectDimensions(&moveState, pObj->m_Dims, FALSE, FALSE);

	// This makes sure it gets in the correct active/inactive list.
	sm_SetObjectStateFlags(pServerMgr, pObj, tempInternalFlags & IFLAG_INACTIVE_MASK);
	pObj->m_InternalFlags = tempInternalFlags;

	// AddObjectToWorld ignores m_Pos for world models so really move it.
	FullMoveObject(pServerMgr, pObj, &createStruct.m_Pos, MO_SETCHANGEFLAG | MO_TELEPORT);

	// Put it back in the sky..
	if (tempInternalFlags & IFLAG_INSKY)
	{
		pServerMgr->m_SkyObjects[skyIndex] = pObj->m_ObjectID;
		sm_SetSendSkyDef(g_pServerMgr);
	}

	// Read in client info.
	STREAM_READ(bHasClient);
	if (bHasClient)
	{
		STREAM_READ(clientFlags);
		pStream->ReadString(clientName, sizeof(clientName));

		pClientRef = (ClientRef*)dalloc(sizeof(ClientRef) + strlen(clientName));
		pClientRef->m_ClientFlags = clientFlags;
		strcpy(pClientRef->m_ClientName, clientName);
		pClientRef->m_ObjectID = pObj->m_ObjectID;
		pObj->m_InternalFlags |= IFLAG_HASCLIENTREF;

		dl_AddHead(&pServerMgr->m_ClientReferences, &pClientRef->m_Link, pClientRef);
	}

	*ppObj = pObj;
	pStream->SeekTo(nextObjectPos);
	return DE_OK;
}


DRESULT sm_RestoreNextObject(CServerMgr *pServerMgr, DStream *pStream, DObject *pObj,
	DDWORD dwParam)
{
	DDWORD nextObjectPos, objDataPos;
	CPacketRef pPacket;
	char className[256];
	D_WORD crc;

	STREAM_READ(nextObjectPos);
	if (nextObjectPos == (DDWORD)-1)
		return DE_FINISHED;

	pPacket = pServerMgr->GetPacket();
	pPacket->Release();
	pPacket->Init(SERIALIZE_PACKET_LEN, MAX_PACKET_LEN);
	pPacket->SetFlags(pPacket->GetFlags() | PACKETFLAG_SAVING);
	pPacket->SetExtraHeaderBytes(0);

	STREAM_READ(objDataPos);
	pStream->ReadString(className, sizeof(className));
	pStream->SeekTo(objDataPos);

	// Read the object's message and check it.
	STREAM_READ(pPacket->m_DataLen);
	pStream->Read(pPacket->GetData(), pPacket->m_DataLen);

	STREAM_READ(crc);
	if (crc != GetWordCRC((char*)pPacket->GetData(), pPacket->m_DataLen))
	{
		RETURN_ERROR(1, sm_RestoreNextObject, LT_INVALIDFILE);
	}

	pObj->sd->m_pClass->m_EngineMessageFn(pObj->sd->m_pObject, MID_LOADOBJECT, pPacket->GetLMessage(), (float)dwParam);

	// The object must read all of it.
	if (pPacket->NumBytesToRead() != 0)
	{
		RETURN_ERROR(1, sm_RestoreNextObject, LT_INVALIDFILE);
	}

	sm_CheckObjectIntegrity(pServerMgr);
	pStream->SeekTo(nextObjectPos);
	return DE_OK;
}


DRESULT sm_RestoreAttachments(CServerMgr *pServerMgr, DObject *pObject, DStream *pStream,
	DObject **pObjects, int objectCount)
{
	D_WORD i, count, serializeID;
	DDWORD nodeIndex;
	DVector offset;
	DRotation rotationOffset;

	STREAM_READ(count);
	for (i=0; i < count; i++)
	{
		STREAM_READ(offset);
		STREAM_READ(rotationOffset);
		STREAM_READ(serializeID);
		STREAM_READ(nodeIndex);

		if (serializeID >= objectCount)
		{
			RETURN_ERROR(1, RestoreAttachments, LT_ERROR);
		}

		om_CreateAttachment(&pServerMgr->m_ObjectMgr, pObject, pObjects[serializeID]->m_ObjectID, nodeIndex,
			&offset, &rotationOffset, NULL);
	}

	return DE_OK;
}


DRESULT sm_RestoreInterlinks(CServerMgr *pServerMgr, DObject *pObject, DStream *pStream,
	DObject **pObjects, int objectCount)
{
	D_WORD i, count;
	DBYTE tempType;
	D_WORD id;

	STREAM_READ(count);
	for (i=0; i < count; i++)
	{
		STREAM_READ(tempType);
		STREAM_READ(id);

		if (id >= objectCount)
		{
			RETURN_ERROR(1, RestoreInterlinks, LT_ERROR);
		}

		CreateInterLink(pServerMgr, pObject, pObjects[id], tempType);
	}

	return DE_OK;
}
