// S_Object.cpp -- server objects: the world object, BSP status, new-object change flags, per-frame object
// update and physics, world-file object loading, removal lists, object-ID lookups, special-effect
// messages, active/inactive state, client references.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Seeded unit (recon/seeded/managers): AVP2-Reconstructed src/server/s_object.cpp with our
//   back-evolution edits. Original: C:\proj\DE\MiniServ\S_Object.cpp (Shogo 2.2 debug build path);
//   Blood II 2.1 Server.dll 0x1ec6f..0x1f994 (after S_Net.cpp; the demo record/playback functions that
//   follow, 0x1f995.., are another translation unit).
// Names: CreateTheWorldObject, DeleteTheWorldObject, FullObjectUpdate, UpdateObject, GetPhysicsVector,
//   UpdateServerObjectStuff, ServerStringKeyCallback, LoadObjects, DeleteModels (Shogo Linux symbols with
//   parameter types; Blood II function order); the rest from the seed. sm_Fn1F935: ours.
// Back-evolved to 2.1 (Server.dll code): explicit CServerMgr*; C-style ClassDef engine messages
//   (sd->m_pClass->m_EngineMessageFn(sd->m_pObject, ...)); containers by object type; one animation
//   tracker per model; no remove-on-model-unload; property list on g_pServerMgr->m_pCurProps.
// Inline functions (Client.exe /O2 inlines UpdateServerObjectStuff and UpdateObject into FullObjectUpdate
//   at 0x4c3c0; Server.dll /O1 keeps them as COMDATs after their first user, which is also why they and
//   GetPhysicsVector appear after FullObjectUpdate in the image): UpdateServerObjectStuff, UpdateObject,
//   CanOptimizeObject (s_object.h in AVP2), SetObjectChangeFlags (servermgr_lt1.h).
// Ours: the edits and comments.
#include <string.h>
#include "servermgr_lt1.h"
#include "s_Object.h"
#include "classbind.h"
#include "de_memory.h"

#define IFLAG_INACTIVE_MASK 0x38        // name: Shogo 2.2 debug ASSERT text; value [STRICT sm_SetObjectStateFlags]
#define IFLAG_FROMCLIENTREF (1<<7)      // (A)

#define CF_NEWOBJECT		(1<<0)
#define CF_POSITION			(1<<1)
#define CF_FLAGS		(1<<3)
#define CF_SCALE		(1<<4)
#define CF_MODELINFO	(1<<5)
#define CF_RENDERINFO	(1<<6)
#define CF_ATTACHMENTS	(1<<8)
#define CF_TELEPORT			(1<<9)
#define CF_SNAPROTATION		(1<<10)

#define MO_DETACHSTANDING   (1<<0)      // (A) names; value 5 [STRICT UpdateObject]
#define MO_MOVESTANDINGONS	(1<<2)

#define INVALID_OBJECTID		0xFFFF
#define PT_STRING_LOAD      0

// Object-creation property: the list on CServerMgr::m_pCurProps, built by LoadObjects and read by the
// GetProp* functions of serverde_impl (AVP2 layout; dalloc(propLen + 0x5b) [STRICT]).
struct PropEntry
{
	DDWORD		m_Type;			// 0x00 PT_
	char		m_Name[0x50];	// 0x04
	PropEntry	*m_pNext;		// 0x54
	DBYTE		m_Data[1];		// 0x58 value (propLen bytes)
};

void    FullMoveObject(CServerMgr *pServerMgr, DObject *pObj, DVector *pPos, DDWORD flags);   // SMoveAbstract.cpp 0x28e08 (S)
BOOL    CalcMotion(MotionInfo *pInfo);                                                      // motion.cpp 0x15373 (S)
void    trk_Update(AnimTracker *pTracker, DDWORD msDelta);                                  // animtracker 0x1055 (S)

BOOL    GetPhysicsVector(CServerMgr *pServerMgr, DObject *pObj, float dt, DVector *pVec);
void    UpdateServerObjectStuff(CServerMgr *pServerMgr, DObject *pObj);
void    ServerStringKeyCallback(AnimTracker *pTracker, AnimKeyFrame *pFrame);
void    AddObjectToRemoveList(CServerMgr *pServerMgr, DObject *pObj);
void    UpdateObject(CServerMgr *pServerMgr, DObject *pObj);


// Creates the object that represents the world geometry (the world class, ID INVALID_OBJECTID).
DRESULT CreateTheWorldObject(CServerMgr *pServerMgr)
{
	ObjectCreateStruct theStruct;
	LPBASECLASS pObject;
	ClassDef *pClass;
	DRESULT dResult;

	INIT_OBJECTCREATESTRUCT(theStruct);
	theStruct.m_ObjectType = OT_NORMAL;
	theStruct.m_Flags = 0;
	VEC_INIT(theStruct.m_Pos);
	ROT_INIT(theStruct.m_Rotation);

	pClass = pServerMgr->m_ClassMgr.m_pWorldClass;
			pObject = sm_AllocateObjectOfClass(pServerMgr, pClass);
	dResult = sm_AddObjectToWorld(pServerMgr, pObject, pClass, &theStruct, INVALID_OBJECTID, 0.0f,
		&pServerMgr->m_pWorldObject);

	pServerMgr->m_pWorld->m_pWorldBsp->m_pWorldObject = pServerMgr->m_pWorldObject;
	return dResult;
}


void DeleteTheWorldObject(CServerMgr *pServerMgr)
	{
	pServerMgr->m_pWorldObject = NULL;
}


DRESULT sm_UpdateInBspStatus(CServerMgr *pServerMgr, DObject *pObject)
		{
	if(pServerMgr->m_pWorld && !CanOptimizeObject(pObject))
	{
		if(pObject->m_pBspLinks == NULL)
		{
			obj_AddNodeObjToBsp(pServerMgr->m_pWorld->m_pWorldBsp, pObject, &pObject->m_Pos, pObject->m_Radius);
		}
	}
	else
	{
		obj_RemoveNodeObjFromBsp(pObject);
	}

	return DE_OK;
}


DDWORD sm_GetNewObjectChangeFlags(CServerMgr *pServerMgr, DObject *pObject)
{
	DDWORD changeFlags;

	changeFlags = CF_NEWOBJECT | CF_TELEPORT;

	if(pObject->m_Rotation.m_Vec.x != 0.0f || pObject->m_Rotation.m_Vec.y != 0.0f ||
		pObject->m_Rotation.m_Vec.z != 0.0f || pObject->m_Rotation.m_Spin != 1.0f)
	{
		changeFlags |= CF_SNAPROTATION;
	}

	if(pObject->m_Flags & CLIENT_FLAGMASK || pObject->m_UserFlags != 0)
	{
		changeFlags |= CF_FLAGS;
	}

	if(pObject->m_Scale.x != 1.0f || pObject->m_Scale.y != 1.0f || pObject->m_Scale.z != 1.0f)
	{
		changeFlags |= CF_SCALE;
	}

	// Sprites default to 255:255:255:255, everything else to 0:0:0:255.
		if(pObject->m_ObjectType == OT_SPRITE)
	{
		if(pObject->m_ColorR != 255 || pObject->m_ColorG != 255 || pObject->m_ColorB != 255 || pObject->m_ColorA != 255)
			changeFlags |= CF_RENDERINFO;
	}
	else
	{
		if(pObject->m_ColorR != 0 || pObject->m_ColorG != 0 || pObject->m_ColorB != 0 || pObject->m_ColorA != 255)
			changeFlags |= CF_RENDERINFO;
	}

					if(pObject->m_ObjectType == OT_MODEL)
	{
		changeFlags |= CF_MODELINFO;
	}

	if(pObject->m_Attachments ||
		(pObject->m_ObjectType == OT_MODEL && ((ModelInstance*)pObject)->m_HiddenNodes))
	{
		changeFlags |= CF_ATTACHMENTS;
	}

	return changeFlags;
}


// Frees all the models.
void DeleteModels(CServerMgr *pServerMgr)
{
	HHASHITERATOR hIterator;
	HHASHELEMENT hElement;

	hIterator = hs_GetFirstElement(pServerMgr->m_hModelTable);
	while(hIterator)
	{
		hElement = hs_GetNextElement(&hIterator);
		model_Destroy((Model*)hs_GetElementUserData(hElement));
			hs_RemoveElement(pServerMgr->m_hModelTable, hElement);
		}
	}


// Updates the model's animation.
inline void UpdateServerObjectStuff(CServerMgr *pServerMgr, DObject *pObj)
	{
	DDWORD nFrameTimeMS;
	AnimTracker *pTracker;

	nFrameTimeMS = (DDWORD)(pServerMgr->m_FrameTime * 1000.0f);
	if(pObj->m_ObjectType == OT_MODEL)
	{
		pTracker = &((ModelInstance*)pObj)->m_AnimTracker;
				pTracker->m_StringKeyCallback = ServerStringKeyCallback;
				trk_Update(pTracker, nFrameTimeMS);
	}
}


// Moves the object by its physics.
inline void UpdateObject(CServerMgr *pServerMgr, DObject *pObj)
{
	DVector P0, dr, P1;

	VEC_COPY(P0, pObj->m_Pos);
	if(GetPhysicsVector(pServerMgr, pObj, pServerMgr->m_FrameTime, &dr))
	{
		VEC_SET(pObj->m_Acceleration, 0.0f, 0.0f, 0.0f);

	// Call MoveObject() for it automatically if tried to move at all.
		if(VEC_MAGSQR(dr) > 0.001f)
	{
			VEC_ADD(P1, pObj->m_Pos, dr);
		FullMoveObject(pServerMgr, pObj, &P1, MO_DETACHSTANDING | MO_MOVESTANDINGONS);

		// Remove it if it's outside.
			if((pObj->m_Flags & FLAG_REMOVEIFOUTSIDE) && pServerMgr->m_pWorld &&
				(pObj->m_Pos.x < pServerMgr->m_pWorld->m_pWorldBsp->m_PosMin.x ||
				pObj->m_Pos.y < pServerMgr->m_pWorld->m_pWorldBsp->m_PosMin.y ||
				pObj->m_Pos.z < pServerMgr->m_pWorld->m_pWorldBsp->m_PosMin.z ||
				pObj->m_Pos.x > pServerMgr->m_pWorld->m_pWorldBsp->m_PosMax.x ||
				pObj->m_Pos.y > pServerMgr->m_pWorld->m_pWorldBsp->m_PosMax.y ||
				pObj->m_Pos.z > pServerMgr->m_pWorld->m_pWorldBsp->m_PosMax.z))
		{
			AddObjectToRemoveList(pServerMgr, pObj);
			return;
		}

		// If it's still in the world, set its change flags..
			if(pObj->m_InternalFlags & IFLAG_INWORLD)
		{
				if(VEC_DISTSQR(pObj->m_Pos, P0) > 0.001f)
				SetObjectChangeFlags(pServerMgr, pObj, CF_POSITION);
			}
		}
	}
}


// Updates the object (called once per frame): its models, the update countdown and its physics.
void FullObjectUpdate(CServerMgr *pServerMgr, DObject *pObj)
{
	UpdateServerObjectStuff(pServerMgr, pObj);

	// Update the object (if the m_NextUpdate countdown has gone past zero).
	if(pObj->sd->m_NextUpdate > 0.0f)
	{
		pObj->sd->m_NextUpdate -= pServerMgr->m_FrameTime;

		if(pObj->sd->m_NextUpdate <= 0.0f)
		{
			// Call the update.
			pObj->sd->m_pClass->m_EngineMessageFn(pObj->sd->m_pObject, MID_UPDATE, NULL, 0.0f);

			// Don't do anything else if it was removed.
			if(!(pObj->m_InternalFlags & IFLAG_INWORLD))
				return;
		}
	}

	UpdateObject(pServerMgr, pObj);
}


// Runs the object's physics for dt seconds (containers it is in modify it first); returns the offset.
BOOL GetPhysicsVector(CServerMgr *pServerMgr, DObject *pObj, float dt, DVector *pVec)
{
	ContainerPhysics cPhysics;
	MotionInfo *pInfo;
	DLink *pCur, *pListHead;
	InterLink *pLink;
	BOOL bMoved;
	int nActualContainers;

	// If physics is disabled, drop out early.
	if(!(pObj->m_InternalFlags & IFLAG_APPLYPHYSICS))
		return FALSE;

	pInfo = &pServerMgr->m_MotionInfo;
	pInfo->m_dt = dt;
	pInfo->m_pObj = pObj;

	// If the object isn't a container but is in contact with containers, let them affect its physics.
	if(pObj->m_ObjectType != OT_CONTAINER && pObj->sd->m_Links.m_pNext != &pObj->sd->m_Links)
	{
		nActualContainers = 0;
		VEC_COPY(cPhysics.m_Acceleration, pObj->m_Acceleration);
		VEC_COPY(cPhysics.m_Velocity, pObj->m_Velocity);
		cPhysics.m_Flags = pObj->m_Flags;
		cPhysics.m_hObject = (HOBJECT)pObj;

		pListHead = &pObj->sd->m_Links;
		for(pCur=pListHead->m_pNext; pCur != pListHead; )
		{
			pLink = (InterLink*)pCur->m_pData;
			pCur = pCur->m_pNext;

			if(pLink->m_Type == LINKTYPE_CONTAINER && pLink->m_pOwner->m_ObjectType == OT_CONTAINER)
			{
				pLink->m_pOwner->sd->m_pClass->m_EngineMessageFn(pLink->m_pOwner->sd->m_pObject,
					MID_AFFECTPHYSICS, &cPhysics, 0.0f);
				nActualContainers++;
			}
		}

		pInfo->m_pVelocity = &cPhysics.m_Velocity;
		pInfo->m_pAcceleration = &cPhysics.m_Acceleration;
		pInfo->m_Flags = cPhysics.m_Flags;
		bMoved = CalcMotion(pInfo);
		*pVec = pInfo->m_Offset;

		// Don't let this flag clear when in a container.
		if(nActualContainers)
			pObj->m_InternalFlags |= IFLAG_APPLYPHYSICS;
	}
	else
	{
		pInfo->m_pVelocity = &pObj->m_Velocity;
		pInfo->m_pAcceleration = &pObj->m_Acceleration;
		pInfo->m_Flags = pObj->m_Flags;
		bMoved = CalcMotion(pInfo);
		*pVec = pInfo->m_Offset;
	}

	return bMoved;
}


// Model string key callback.
void ServerStringKeyCallback(AnimTracker *pTracker, AnimKeyFrame *pFrame)
{
	DObject *pObj;
	ArgList argList;
	ConParse parse;

	// Make sure we have a server object for it.
	pObj = (DObject*)pTracker->m_pUserData;
	if(pObj && (pObj->m_Flags & FLAG_MODELKEYS))
			{
				parse.Init(pFrame->m_pString);
			argList.argv = parse.m_Args;
		while(parse.Parse())
		{
			if(parse.m_nArgs > 0)
				{
					argList.argc = parse.m_nArgs;
				pObj->sd->m_pClass->m_EngineMessageFn(pObj->sd->m_pObject, MID_MODELSTRINGKEY, &argList, 0.0f);
			}
		}
	}
}


// Creates the world's objects from the world file.
DRESULT LoadObjects(CServerMgr *pServerMgr, DStream *pStream, char *pWorldName, DBOOL bAllObjects)
{
	DDWORD i, k, nObjects, nProperties, nObjectDataOffset, dwDummy;
	D_WORD propLen, objDataLen;
	DBYTE propCode;
	char typeName[256], propName[256], propString[600];
	ClassDef *pClass;
	LPBASECLASS pObject;
	DObject *pObj;
	ObjectCreateStruct createStruct;
	PropEntry *pProp, *pNext;
	DDWORD objStartPos, dwPropFlags;

	pStream->SeekTo(0);
	*pStream >> dwDummy;
	*pStream >> nObjectDataOffset;

	// Load the objects.
	pStream->SeekTo(nObjectDataOffset);

	// For each object....
	*pStream >> nObjects;
	for(i=0; i < nObjects; i++)
	{
		*pStream >> objDataLen;
		pStream->GetPos(&objStartPos);

		pStream->ReadString(typeName, sizeof(typeName));
		if(pStream->ErrorStatus() != DE_OK)
		{
			sm_SetupError(pServerMgr, DE_INVALIDWORLDFILE, pWorldName);
			RETURN_ERROR(1, LoadObjects, DE_INVALIDWORLDFILE);
		}

		// Get the class.
		pClass = cb_FindClass(pServerMgr->m_ClassMgr.m_ClassModule, typeName);
		if(pClass)
		{
			// If it's not supposed to be created at runtime, ignore it.
			if(pClass->m_ClassFlags & CF_NORUNTIME)
			{
				pClass = NULL;
			}
			// If only loading LOADALWAYS objects, then skip the ones without the flag set...
			else if(!bAllObjects && !cb_IsClassFlagSet(pServerMgr->m_ClassMgr.m_ClassModule, pClass, CF_ALWAYSLOAD))
			{
				pClass = NULL;
			}
		}
		else
		{
			dsi_PrintToConsole("Server is missing class %s", typeName);
		}

		// Create and construct an instance of it.
		if(pClass)
			pObject = sm_AllocateObjectOfClass(pServerMgr, pClass);

		INIT_OBJECTCREATESTRUCT(createStruct);
		createStruct.m_Flags = 0;
		createStruct.m_ObjectType = OT_NORMAL;
		createStruct.m_Filename[0] = 0;
		createStruct.m_SkinName[0] = 0;
		VEC_SET(createStruct.m_Pos, 0.0f, 0.0f, 0.0f);

		// Read in all the properties.
		*pStream >> nProperties;
		for(k=0; k < nProperties; k++)
		{
			// Name.
			pStream->ReadString(propName, sizeof(propName));

			*pStream >> propCode;
			*pStream >> dwPropFlags;
			*pStream >> propLen;

			pProp = (PropEntry*)dalloc(propLen + sizeof(PropEntry) - sizeof(pProp->m_Data));
			pProp->m_Type = propCode;
			strncpy(pProp->m_Name, propName, sizeof(pProp->m_Name) - 1);

			if(propCode == PT_STRING_LOAD)
			{
				pStream->ReadString(propString, sizeof(propString));
				strncpy((char*)pProp->m_Data, propString, propLen - 1);
			}
			else
			{
				pStream->Read(pProp->m_Data, propLen);
			}

			pProp->m_pNext = (PropEntry*)g_pServerMgr->m_pCurProps;
			g_pServerMgr->m_pCurProps = pProp;
		}

		if(pClass)
		{
			pClass->m_EngineMessageFn(pObject, MID_PRECREATE, &createStruct, PRECREATE_WORLDFILE);
			sm_AddObjectToWorld(pServerMgr, pObject, pClass, &createStruct, INVALID_OBJECTID,
				PRECREATE_WORLDFILE, &pObj);
		}

		// Free the property list.
		pProp = (PropEntry*)g_pServerMgr->m_pCurProps;
		while(pProp)
		{
			pNext = pProp->m_pNext;
			dfree(pProp);
			pProp = pNext;
		}

		g_pServerMgr->m_pCurProps = NULL;
	}

	if(pStream->ErrorStatus() != DE_OK)
	{
		sm_SetupError(pServerMgr, DE_INVALIDWORLDFILE, pWorldName);
		RETURN_ERROR(1, LoadObjects, DE_INVALIDWORLDFILE);
	}

	return DE_OK;
}


void AddObjectToRemoveList(CServerMgr *pServerMgr, DObject *pObj)
{
	DLink *pLink;

	if((~pServerMgr->m_InternalFlags & SIFLAG_REMOVINGALLOBJECTS) &&
		(~pObj->m_InternalFlags & IFLAG_OBJECTGOINGAWAY))
	{
		pLink = (DLink*)sb_Allocate(&g_DLinkBank.m_Bank);
		pLink->m_pData = pObj;
		dl_Insert(&pServerMgr->m_RemovedObjectHead, pLink);

		pObj->m_InternalFlags |= IFLAG_OBJECTGOINGAWAY;
		obj_RemoveNodeObjFromBsp(pObj);
		pObj->m_InternalFlags &= ~IFLAG_INWORLD;
	}
}


void sm_RemoveObjectsThatNeedToGetRemoved(CServerMgr *pServerMgr)
{
	DLink *pCur, *pNext;
	DObject *pObj;

	pCur = pServerMgr->m_RemovedObjectHead.m_pNext;
	while(pCur != &pServerMgr->m_RemovedObjectHead)
	{
		pObj = (DObject*)pCur->m_pData;
		sm_RemoveObjectFromWorld(pServerMgr, pObj->sd->m_pObject);

		pNext = pCur->m_pNext;
		dl_Remove(pCur);
		sb_Free(&g_DLinkBank.m_Bank, pCur);
		pCur = pNext;
	}
}


DObject* sm_FindObject(CServerMgr *pServerMgr, WORD objectID)
{
    if(objectID < pServerMgr->m_ObjectMap.GetSize())
	{
        if(pServerMgr->m_ObjectMap[objectID].m_nRecordType == RECORDTYPE_LTOBJECT)
            return (DObject*)pServerMgr->m_ObjectMap[objectID].m_pRecordData;
	}

    return NULL;
}


DRecord* sm_FindRecord(CServerMgr *pServerMgr, WORD objectID)
{
    if(objectID < pServerMgr->m_ObjectMap.GetSize())
	{
		return &pServerMgr->m_ObjectMap[objectID];
}

    return NULL;
}


DLink* sm_FindInFreeList(CServerMgr *pServerMgr, WORD objectID)
{
    DLink *pListHead, *pCur;

    // Look for one with this ID in the free list.
	pListHead = &pServerMgr->m_FreeIDs;
		for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
	{
        if((GetLinkID(pCur) & ~IDFLAG_MASK) == objectID)
		{
			return pCur;
	}
}

    return NULL;
}


// Copies a special effect message (minus its packet ID) into the object.
void sm_SetObjectSpecialEffectMessage(CServerMgr *pServerMgr, DObject *pObj, CPacket *pPacket)
{
	if(!pObj->sd->m_SFXMsg)
		pObj->sd->m_SFXMsg = packet_Get();

	pObj->sd->m_SFXMsg->Init(pPacket->m_DataLen, MAX_PACKET_LEN);
	memcpy(pObj->sd->m_SFXMsg->m_Data.GetArray(), pPacket->m_Data.GetArray() + 1, pPacket->m_DataLen - 1);
	pObj->sd->m_SFXMsg->m_DataLen = pPacket->m_DataLen - 1;

	sm_UpdateInBspStatus(pServerMgr, pObj);
}


void sm_SetObjectStateFlags(CServerMgr *pServerMgr, DObject *pObj, DDWORD flags)
{
	if(flags == (pObj->m_InternalFlags & IFLAG_INACTIVE_MASK))
		return;

	pObj->m_InternalFlags = (pObj->m_InternalFlags & ~IFLAG_INACTIVE_MASK) | flags;

	// Inactive objects live at the end of the list.
	dl_RemoveAt(&g_pServerMgr->m_Objects, &pObj->sd->m_ListNode);
	if(flags)
		dl_AddTail(&g_pServerMgr->m_Objects, &pObj->sd->m_ListNode, pObj);
	else
		dl_AddHead(&g_pServerMgr->m_Objects, &pObj->sd->m_ListNode, pObj);
}


void sm_ClearClientReferenceList(CServerMgr *pServerMgr)
{
	DLink *pCur, *pNext, *pListHead;

	pListHead = &pServerMgr->m_ClientReferences.m_Head;
	pCur = pListHead->m_pNext;
	while(pCur != pListHead)
	{
		pNext = pCur->m_pNext;
		dfree(pCur->m_pData);
		pCur = pNext;
	}

	dl_InitList(&pServerMgr->m_ClientReferences);
}


ClientRef* sm_FindClientRefFromObject(CServerMgr *pServerMgr, DObject *pObj)
{
	DLink *pCur, *pListHead;
	ClientRef *pRef;

	pListHead = &pServerMgr->m_ClientReferences.m_Head;
		for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
	{
		pRef = (ClientRef*)pCur->m_pData;
		if(pRef->m_ObjectID == pObj->m_ObjectID)
			return pRef;
	}

	return NULL;
}


// Releases the object at CServerMgr+0x43c (OURS: name; slot 1 of its interface).
void sm_Fn1F935(CServerMgr *pServerMgr)
{
	if(pServerMgr->m_pUnk43C)
	{
		pServerMgr->m_pUnk43C->Release();
		pServerMgr->m_pUnk43C = NULL;
	}
}


void sm_RemoveOldClientRefObjects(CServerMgr *pServerMgr)
{
	DLink *pCur, *pNext, *pListHead;
	DObject *pObj;

	pListHead = &pServerMgr->m_Objects.m_Head;
	pCur = pListHead->m_pNext;
	while(pCur != pListHead)
	{
		pNext = pCur->m_pNext;
		pObj = (DObject*)pCur->m_pData;

		if(pObj->m_InternalFlags & IFLAG_FROMCLIENTREF)
			sm_RemoveObjectFromWorld(pServerMgr, pObj->sd->m_pObject);

		pCur = pNext;
	}
}
