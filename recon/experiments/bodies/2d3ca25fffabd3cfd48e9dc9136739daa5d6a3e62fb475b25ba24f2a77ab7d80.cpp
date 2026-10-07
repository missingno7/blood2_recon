// S_Net.cpp -- the server's network side: connection notifications, sending to clients, server events,
// incoming packet dispatch and the packet handlers. Complete for Blood II 2.1 Server.dll 0x1dbd5..0x1ec6f.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Seeded unit (recon/seeded/managers): AVP2-Reconstructed src/server/s_net.cpp with our back-evolution
//   edits. Original: C:\proj\DE\MiniServ\S_Net.cpp (Shogo 2.2 debug build path); Blood II 2.1 Server.dll
//   0x1dbd5..0x1ed46 (between s_concommand.cpp and S_Object.cpp).
// Names: SendServerMessage, SendToClient, sm_AddOrQueueClientMessage, SendToClientsInWorld,
//   ProcessIncomingPackets (Shogo Linux symbols); the rest from the seed.
// Back-evolved to 2.1 (Server.dll code): LT1 message IDs 35..41 (Talon 5..11); one-argument
//   CNetMgr::GetPacket; CPacketRef (SmartPointer<CPacket>) locals instead of explicit Release; no send
//   counters; HandleUnknownPacket only tells the server app; server events count the clients; the
//   update and message handlers first call S_Object.cpp's 0x1fabc. FillPacketFromInfo /
//   FillSoundTrackPacketFromInfo / FillInPlaysoundMessage: Shogo Linux statement structure (same call
//   sequence), LT1 bodies from the Server.dll code (no size counting, velocity, pitch, user data; colors
//   packed two channels per byte; attachments skipped while the packet is full; hidden node list).
// TU context: the impl_common.h include (declarations of the ic_ functions located in 2.1) is what makes
//   FillPacketFromInfo's commutative operand order and the rest of the TU match (a context of ~105-149
//   further symbols is required; the evidence-restricted header provides it -- recon/engine/LOG.md).
// Ours: the edits and comments.
#include <string.h>
#include "servermgr_lt1.h"
#include "impl_common.h"

// LT1 client-to-server packet IDs (Talon's plus 30).
#define CMSG_HELLO              35
#define CMSG_GOODBYE            36
#define CMSG_UPDATE             37
#define CMSG_SOUNDUPDATE        38
#define CMSG_CONNECTSTAGE       39
#define CMSG_COMMANDSTRING      40
#define CMSG_MESSAGE            41

#define SMSG_PACKETGROUP		14
#define MESSAGE_NAGGLEMASK      3

#define DISCONNECTREASON_VOLUNTARY_SERVERSIDE	5
#define OBJINFOSOUNDF_CLIENTDONE	(1<<0)
#define PUTTINGINTOWORLD_LOADEDWORLD	1
#define PUTTINGINTOWORLD_PRELOADED		3

// Object change flags (LT1 s_object.h; values [STRICT FillPacketFromInfo], names AVP2).
#define CF_NEWOBJECT		(1<<0)
#define CF_POSITION			(1<<1)
#define CF_ROTATION			(1<<2)
#define CF_FLAGS			(1<<3)
#define CF_SCALE			(1<<4)
#define CF_MODELINFO		(1<<5)
#define CF_RENDERINFO	(1<<6)
#define CF_OTHER            (1<<7)
#define CF_ATTACHMENTS		(1<<8)
#define CF_TELEPORT			(1<<9)
#define CF_SNAPROTATION		(1<<10)
#define CF_OTHERFLAGMASK    (CF_ATTACHMENTS|CF_TELEPORT|CF_SNAPROTATION)

#define CFLAG_SENDCOBJROTATION		(1<<3)

// The object color sent as 4 bits per channel (a two-byte bitfield local: the Shogo Linux code
// writes the nibbles into two stack bytes; names OURS).
struct PackedColor
{
	DBYTE	m_R : 4;
	DBYTE	m_G : 4;
	DBYTE	m_B : 4;
	DBYTE	m_A : 4;
};

DDWORD om_GetNumHiddenNodes(ModelInstance *pInstance);                                     // 0x1ad8e (S)
FileIDInfo* sm_GetClientFileIDInfo(Client *pClient, D_WORD wFileID);                         // s_client.cpp 0x1d534 (S)
void GetSoundFileIDInfoFlags(FileIDInfo *pFileIDInfo, FileIDInfo *pCurrent);

DRESULT sm_HandleCommand(ConsoleState *pState, char *pCommand);

ServerPacketHandlerFn g_ServerHandlers[256];


// ----------------------------------------------------------------------- //
// These 2 are notification messages from CNetMgr.
// ----------------------------------------------------------------------- //

BOOL CServerMgr::NewConnectionNotify(CBaseConn *id, BOOL bIsLocal)
{
	SetupGlobals();
	sm_OnNewConnection(this, id, bIsLocal);
	return TRUE;
}


void CServerMgr::DisconnectNotify(CBaseConn *id)
{
	SetupGlobals();
	sm_OnBrokenConnection(this, id);
}


void CServerMgr::HandleUnknownPacket(CPacket *pPacket, DBYTE senderAddr[4], D_WORD senderPort)
{
    if(m_pServerAppHandler)
	{
		m_pServerAppHandler->ProcessPacket((char*)pPacket->m_Data.GetArray(), pPacket->m_DataLen,
			senderAddr, senderPort);
	}
}


// ----------------------------------------------------------------------- //
// Looks at the flags in pInfo and fills the packet with update data.
// LT1 form (Server.dll 0x1dc35): no size counting, no velocity, no prediction cap; colors packed
// into two bytes; the hidden-node list of models; the attachment loop stops when the packet is full.
// ----------------------------------------------------------------------- //

BOOL FillPacketFromInfo(CServerMgr *pServerMgr, Client *pClient, DObject *pObj, ObjInfo *pInfo,
	CPacket *pPacket)
{
	DDWORD changeFlags;
	D_WORD netFlags;
	DBYTE nObjectType;
	DBYTE color[2];
	Attachment *pCur;
	CompWorldPos compPos;
	CompRot compRot;
	ModelInstance *pInst;
	ModelAnim *pAnim;
	DDWORD nPercent, i, nHiddenNodes;
	float fRadius;

	// Does the client's object want its rotations sent?
	changeFlags = pInfo->m_ChangeFlags;
	if(!(pClient->m_ClientFlags & CFLAG_SENDCOBJROTATION) && pClient->m_pObject == pObj)
		changeFlags &= ~(CF_ROTATION|CF_SNAPROTATION);

	// Clear certain flags if we'll be sending that stuff unguaranteed.
	netFlags = pObj->sd->m_NetFlags;
	if(netFlags & NETFLAG_POSUNGUARANTEED)
		changeFlags &= ~CF_POSITION;

	if(netFlags & NETFLAG_ROTUNGUARANTEED)
		changeFlags &= ~CF_ROTATION;

	if(pObj->m_ObjectType == OT_MODEL && (netFlags & NETFLAG_ANIMUNGUARANTEED))
		changeFlags &= ~CF_MODELINFO;

	// If it's a new object the client will teleport it automatically.
	if(changeFlags & CF_NEWOBJECT)
	{
		changeFlags &= ~CF_TELEPORT;
		changeFlags |= CF_POSITION;
	}

	// Only send color info for objects that will use it.
	if(changeFlags & CF_RENDERINFO)
	{
		if(pObj->m_ObjectType == OT_NORMAL || pObj->m_ObjectType == OT_WORLDMODEL ||
			pObj->m_ObjectType == OT_CONTAINER || pObj->m_ObjectType == OT_CAMERA)
		{
			changeFlags &= ~CF_RENDERINFO;
		}
	}

	if(!changeFlags)
		return FALSE;

	// Write the header.
	if(changeFlags & CF_OTHERFLAGMASK)
	{
		pPacket->WriteType((DBYTE)(changeFlags | CF_OTHER));
		pPacket->WriteType((DBYTE)(changeFlags >> 8));
	}
	else
	{
		pPacket->WriteType((DBYTE)changeFlags);
	}

	// Write the object ID.
		pPacket->WriteType(pObj->m_ObjectID);

	// Add some extra info if it's a new object.
	if(changeFlags & CF_NEWOBJECT)
	{
		nObjectType = pObj->m_ObjectType;

		if(pObj->sd->m_SFXMsg)
		{
			nObjectType |= 0x40;
			if(pObj->sd->m_SFXMsg->m_DataLen >= 256)
				nObjectType |= 0x80;
		}

			pPacket->WriteType(nObjectType);

		// Write its special effect info.
		if(pObj->sd->m_SFXMsg)
		{
			if(nObjectType & 0x80)
				pPacket->WriteType((D_WORD)pObj->sd->m_SFXMsg->m_DataLen);
			else
				pPacket->WriteType((DBYTE)pObj->sd->m_SFXMsg->m_DataLen);

			pPacket->WriteRaw(pObj->sd->m_SFXMsg->m_Data.GetArray(), pObj->sd->m_SFXMsg->m_DataLen);
			}

		// Write the WorldModel name or the filename.
	if(pObj->m_ObjectType == OT_WORLDMODEL)
			{
			pPacket->WriteString(((WorldModelInstance*)pObj)->m_pWorldData->m_pOriginalBsp->m_WorldName);
		}
		else if(pObj->m_ObjectType == OT_CONTAINER)
		{
			pPacket->WriteString(((ContainerInstance*)pObj)->m_pWorldData->m_pOriginalBsp->m_WorldName);
				pPacket->WriteType(((ContainerInstance*)pObj)->m_ContainerCode);
			}
		else if(pObj->m_ObjectType == OT_MODEL)
		{
			pPacket->WriteType((D_WORD)pObj->sd->m_pFile->m_FileID);
			pPacket->WriteType(pObj->sd->m_pSkin ? (D_WORD)pObj->sd->m_pSkin->m_FileID : (D_WORD)0xFFFF);
		}
		else if(pObj->m_ObjectType == OT_SPRITE)
		{
			pPacket->WriteType((D_WORD)pObj->sd->m_pFile->m_FileID);
			}
		}

	// Write the model info?
	if(changeFlags & CF_MODELINFO)
		{
	if(pObj->m_ObjectType == OT_MODEL)
	{
			pInst = (ModelInstance*)pObj;

			nObjectType = (DBYTE)(pInst->m_AnimTracker.m_pCurAnim - pInst->m_AnimTracker.m_pModel->m_Anims);
			if(pInst->m_AnimTracker.m_Flags & AT_LOOPING)
				nObjectType |= 0x80;

			nPercent = 0;
			pAnim = pInst->m_AnimTracker.m_pCurAnim;
			if(pAnim && pAnim->m_AnimLength)
				nPercent = (pInst->m_AnimTracker.m_CurTime * 255) / pAnim->m_AnimLength;

			pPacket->WriteType(nObjectType);
			pPacket->WriteType((DBYTE)nPercent);
		}
		else if(pObj->m_ObjectType == OT_SPRITE)
		{
			pPacket->WriteType((DDWORD)((SpriteInstance*)pObj)->m_ClipperPoly);
		}
	}

	// Write which things have changed.
	if(changeFlags & CF_FLAGS)
	{
		pPacket->WriteType((D_WORD)pObj->m_Flags);
		pPacket->WriteType((DDWORD)pObj->m_UserFlags);
		}

	if(changeFlags & CF_RENDERINFO)
	{
		color[0] = (pObj->m_ColorR >> 4) | ((pObj->m_ColorG >> 4) << 4);
		color[1] = (pObj->m_ColorB >> 4) | ((pObj->m_ColorA >> 4) << 4);
		pPacket->WriteType(color[0]);
		pPacket->WriteType(color[1]);

		if(pObj->m_ObjectType == OT_LIGHT)
	{
			fRadius = ((DynamicLight*)pObj)->m_LightRadius;
			if(fRadius < 0.0f)
				pPacket->WriteType((D_WORD)0);
				else
				pPacket->WriteType((D_WORD)fRadius);
		}
	}

	if(changeFlags & CF_SCALE)
		{
			pPacket->WriteType(pObj->m_Scale.x);
			pPacket->WriteType(pObj->m_Scale.y);

		if(pObj->m_ObjectType != OT_SPRITE)
				pPacket->WriteType(pObj->m_Scale.z);
		}

	if(changeFlags & (CF_POSITION|CF_TELEPORT))
		{
		if(pObj->m_Flags & FLAG_FULLPOSITIONRES)
			{
				pPacket->WriteType(pObj->m_Pos.x);
				pPacket->WriteType(pObj->m_Pos.y);
				pPacket->WriteType(pObj->m_Pos.z);
		}
		else
		{
			ic_EncodeCompressWorldPosition(&compPos, &pObj->m_Pos, pServerMgr->m_pWorld);
			ic_ReallyWriteCompressWorldPosition(pPacket, &compPos);
		}
	}

	if(changeFlags & (CF_ROTATION|CF_SNAPROTATION))
	{
		if(pObj->m_Flags & FLAG_FULLPOSITIONRES)
		{
			pPacket->WriteType(pObj->m_Rotation.m_Vec.x);
			pPacket->WriteType(pObj->m_Rotation.m_Vec.y);
			pPacket->WriteType(pObj->m_Rotation.m_Vec.z);
			pPacket->WriteType(pObj->m_Rotation.m_Spin);
		}
		else
		{
			ic_EncodeCompressRotation(&pObj->m_Rotation, &compRot);
			ic_ReallyWriteCompressRotation(pPacket, &compRot);
		}
	}

	if(changeFlags & CF_ATTACHMENTS)
	{
		// Write the attachments (those that fit).
		for(pCur=pObj->m_Attachments; pCur; pCur=pCur->m_pNext)
		{
			if(pPacket->NumBytesAvailableToWrite() < 30)
				continue;

				pPacket->WriteType(pCur->m_nChildID);
				pPacket->WriteType(pCur->m_iSocket);
			pPacket->WriteType(pCur->m_OffsetPos.x);
			pPacket->WriteType(pCur->m_OffsetPos.y);
			pPacket->WriteType(pCur->m_OffsetPos.z);
			ic_WriteCompressRotation(pPacket, &pCur->m_OffsetRot);
		}

		pPacket->WriteType((D_WORD)0xFFFF);

		// Write the hidden node list.
	if(pObj->m_ObjectType == OT_MODEL)
		{
			nHiddenNodes = om_GetNumHiddenNodes((ModelInstance*)pObj);
			pPacket->WriteType((DBYTE)nHiddenNodes);
			for(i=0; i < nHiddenNodes; i++)
			{
				pPacket->WriteType(((ModelInstance*)pObj)->m_HiddenNodes[i]);
			}
		}
	}

	return TRUE;
}


void SendServerMessage(CServerMgr *pServerMgr, DBYTE msgID, CPacket *pPacket, DDWORD packetFlags)
{
    DLink *pCur, *pListHead;
	Client *pClient;

	pPacket->m_Data[0] = msgID;

	pListHead = &pServerMgr->m_Clients.m_Head;
		for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
	{
		pClient = (Client*)pCur->m_pData;

        if(pClient->m_ConnectionID)
		{
			pServerMgr->m_NetMgr.SendPacket(pPacket, pClient->m_ConnectionID, packetFlags);
		}
	}
}


void SendToClient(CServerMgr *pServerMgr, Client *pClient, DBYTE msgID, CPacket *pPacket,
    BOOL bSendToAttachments, DDWORD packetFlags)
{
    DLink *pCur;
	Client *pAttachment;

	pPacket->m_Data[0] = msgID;

    if(pClient->m_ConnectionID)
	{
			pServerMgr->m_NetMgr.SendPacket(pPacket, pClient->m_ConnectionID, packetFlags);
	}

	// Send it to the clients attached to this one.
    if(bSendToAttachments)
	{
        for(pCur=pClient->m_Attachments.m_pNext; pCur != &pClient->m_Attachments; pCur=pCur->m_pNext)
		{
			pAttachment = (Client*)pCur->m_pData;

            if(pAttachment->m_ConnectionID)
			{
				pServerMgr->m_NetMgr.SendPacket(pPacket, pAttachment->m_ConnectionID, packetFlags);
			}
		}
	}
}


// Sends the packet to the client, grouping small naggled packets into the client's packet buffers.
DRESULT sm_AddOrQueueClientMessage(CServerMgr *pServerMgr, Client *pClient, DBYTE msgID, CPacket *pPacket, DDWORD packetFlags)
{
	DBOOL highIndex, lowIndex;
	ClientPacketBuf *pBuf, *pRow;

    if((pClient->m_ClientFlags & CFLAG_LOCAL) || !(packetFlags & MESSAGE_NAGGLEMASK) || pPacket->m_DataLen > 255)
	{
		SendToClient(g_pServerMgr, pClient, msgID, pPacket, TRUE, packetFlags);
        return DE_OK;
	}

	highIndex=((packetFlags >> 7) & 1) != 0;
	lowIndex=((packetFlags >> 1) & 1) != 0;
	pRow = pClient->m_PacketBufs[highIndex];
	pBuf = pRow + lowIndex;

	// Flush the group if this one won't fit.
    if(pPacket->m_DataLen + 1 > pBuf->m_pPacket->NumBytesAvailableToWrite())
	{
        SendToClient(g_pServerMgr, pClient, SMSG_PACKETGROUP, pBuf->m_pPacket, TRUE, pBuf->m_PacketFlags);
		pBuf->m_pPacket->ResetWrite();
	}

	// Still too big?  Send it by itself.
    if(pPacket->m_DataLen + 1 > pBuf->m_pPacket->NumBytesAvailableToWrite())
	{
		SendToClient(g_pServerMgr, pClient, SMSG_PACKETGROUP, pPacket, TRUE, packetFlags);
        return DE_OK;
	}

	pPacket->SetPacketID(msgID);
    pBuf->m_pPacket->WriteType((DBYTE)pPacket->m_DataLen);
	pBuf->m_pPacket->WriteRaw(pPacket->GetData(), pPacket->m_DataLen);
    return DE_OK;
}


void SendToClientsInWorld(CServerMgr *pServerMgr, DBYTE msgID, CPacket *pPacket)
{
    DLink *pCur, *pListHead;
	Client *pClient;

	pPacket->m_Data[0] = msgID;

	pListHead = &pServerMgr->m_Clients.m_Head;
		for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
	{
		pClient = (Client*)pCur->m_pData;

        if(pClient->m_ConnectionID && pClient->m_State == CLIENT_INWORLD)
		{
			pServerMgr->m_NetMgr.SendPacket(pPacket, pClient->m_ConnectionID, MESSAGE_GUARANTEED);
		}
	}
}


// Creates an event of the specified type and adds it to the client's structures.
CServerEvent* CreateServerEvent(CServerMgr *pServerMgr, int type)
{
	CServerEvent *pRet;
    DLink *pCur, *pListHead;
	Client *pClient;
	ClientStructNode *pNode;

	pRet = (CServerEvent*)sb_Allocate(&pServerMgr->m_ServerEventBank);
	memset(pRet, 0, sizeof(*pRet));
	dl_InitList(&pRet->m_ClientStructNodeList);

	// Add the events to the client structs.
	pListHead = &pServerMgr->m_Clients.m_Head;
		for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
	{
		pClient = (Client*)pCur->m_pData;
        if(pClient->m_State != CLIENT_INWORLD)
			continue;

		pNode = (ClientStructNode*)sb_Allocate(&pServerMgr->m_ClientStructNodeBank);
		dl_AddHead(&pRet->m_ClientStructNodeList, &pNode->m_Link, pNode);
		dl_AddHead(&pClient->m_Events, &pNode->m_mllNode, pRet);
	}

	pRet->m_EventType = type;
    pRet->m_RefCount = pServerMgr->m_Clients.m_nElements;
	return pRet;
}


// ----------------------------------------------------------------------- //
// Fills the packet with the sound track's update info (LT1: no pitch, user type or user data; the
// position is written at the end, the fade time does not exist yet).
// ----------------------------------------------------------------------- //

void FillSoundTrackPacketFromInfo(CServerMgr *pServerMgr, CSoundTrack *pSoundTrack, ObjInfo *pInfo,
	Client *pClient, CPacket *pPacket)
{
	FileIDInfo *pFileIDInfo, fileIDInfoCurrent;
	D_WORD wFlags;
	DDWORD nOuter, nInner, dwOffsetTime;

	if(!pPacket || !g_pServerMgr->m_pWorld)
		return;

	wFlags = (D_WORD)pSoundTrack->m_dwFlags;

	// If the sound is attached to this client's object, then we can assume certain things about the
	// position and orientation and not have to send a message for position changes...
	if(wFlags & (PLAYSOUND_ATTACHED | PLAYSOUND_CLIENTLOCAL))
	{
		if(pSoundTrack->GetObject() == pClient->m_pObject)
		{
			wFlags |= PLAYSOUND_CLIENTLOCAL;
			pInfo->m_ChangeFlags &= ~CF_POSITION;
		}
		else
		{
			wFlags &= ~PLAYSOUND_CLIENTLOCAL;
		}
	}

	pPacket->WriteType((DBYTE)0);
	pPacket->WriteType((DBYTE)1);

	// Send the change flags and the id for this sound.
	pPacket->WriteType((DBYTE)pInfo->m_ChangeFlags);
	pPacket->WriteType((D_WORD)GetLinkID(pSoundTrack->m_pIDLink));

	// Handle the new sound info...
	if(pInfo->m_ChangeFlags & CF_NEWOBJECT)
	{
		pSoundTrack->AddRef();
		pPacket->WriteType((D_WORD)pSoundTrack->m_pFile->m_FileID);

		nOuter = (DDWORD)DMIN(pSoundTrack->m_fOuterRadius, 65535.0f);
		nInner = DMIN((DBYTE)(pSoundTrack->m_fInnerRadius * 255.0f / nOuter), 255);

		// Some of the info for sounds using the same file don't change from instance to instance,
		// so the server remembers what it sent to the client for a file and only sends the changed info.
		pFileIDInfo = sm_GetClientFileIDInfo(pClient, (D_WORD)pSoundTrack->m_pFile->m_FileID);
		if(!pFileIDInfo)
		{
			// Should never get here.
			fileIDInfoCurrent.m_nChangeFlags = 7;
			pFileIDInfo = &fileIDInfoCurrent;
		}
		else
		{
			fileIDInfoCurrent.m_wSoundPlaySoundFlags = wFlags;
			fileIDInfoCurrent.m_nSoundPriority = pSoundTrack->m_nPriority;
			fileIDInfoCurrent.m_nSoundOuterRadius = (D_WORD)nOuter;
			fileIDInfoCurrent.m_nSoundInnerRadius = (DBYTE)nInner;
			GetSoundFileIDInfoFlags(pFileIDInfo, &fileIDInfoCurrent);
		}

		// Write the change flags for the file dependent info...
		pPacket->WriteType(pFileIDInfo->m_nChangeFlags);

	if(pFileIDInfo->m_nChangeFlags & FILEIDINFOF_SOUNDPLAYSOUNDFLAGS)
		{
			pFileIDInfo->m_nChangeFlags &= ~FILEIDINFOF_SOUNDPLAYSOUNDFLAGS;
			pPacket->WriteType(wFlags);
		}

	if(pFileIDInfo->m_nChangeFlags & FILEIDINFOF_SOUNDPRIORITY)
		{
			pFileIDInfo->m_nChangeFlags &= ~FILEIDINFOF_SOUNDPRIORITY;
			pPacket->WriteType(pSoundTrack->m_nPriority);
		}

		if(wFlags & (PLAYSOUND_AMBIENT | PLAYSOUND_3D))
		{
		if(pFileIDInfo->m_nChangeFlags & FILEIDINFOF_RADIUS)
			{
				pFileIDInfo->m_nChangeFlags &= ~FILEIDINFOF_RADIUS;
				pPacket->WriteType((D_WORD)nOuter);
				pPacket->WriteType((DBYTE)nInner);
			}
		}

		if(wFlags & PLAYSOUND_CTRL_VOL)
			pPacket->WriteType(pSoundTrack->m_nVolume);

		if(wFlags & PLAYSOUND_TIMESYNC)
		{
			dwOffsetTime = (DDWORD)((1000.0 * (pServerMgr->m_GameTime - pSoundTrack->GetStartTime())) + 0.5);
			if(dwOffsetTime < 255)
			{
				pPacket->WriteType((DBYTE)dwOffsetTime);
			}
			else
			{
				pPacket->WriteType((DBYTE)0xFF);
				pPacket->WriteType((DDWORD)dwOffsetTime);
			}
			}
		}

	// Position info.
	if(pInfo->m_ChangeFlags & CF_POSITION)
		ic_WriteCompressWorldPosition(pPacket, &pSoundTrack->m_vPosition, pServerMgr->m_pWorld);
}


// Set the change flags based on what's different...
void GetSoundFileIDInfoFlags(FileIDInfo *pFileIDInfo, FileIDInfo *pCurrent)
{
    if(pFileIDInfo->m_nChangeFlags & FILEIDINFOF_SOUNDPLAYSOUNDFLAGS || pFileIDInfo->m_wSoundPlaySoundFlags != pCurrent->m_wSoundPlaySoundFlags)
	{
		pFileIDInfo->m_nChangeFlags |= FILEIDINFOF_SOUNDPLAYSOUNDFLAGS;
		pFileIDInfo->m_wSoundPlaySoundFlags = pCurrent->m_wSoundPlaySoundFlags;
	}
    if(pFileIDInfo->m_nChangeFlags & FILEIDINFOF_SOUNDPRIORITY || pFileIDInfo->m_nSoundPriority != pCurrent->m_nSoundPriority)
	{
		pFileIDInfo->m_nChangeFlags |= FILEIDINFOF_SOUNDPRIORITY;
		pFileIDInfo->m_nSoundPriority = pCurrent->m_nSoundPriority;
	}
    if(pFileIDInfo->m_nChangeFlags & FILEIDINFOF_RADIUS || pFileIDInfo->m_nSoundOuterRadius != pCurrent->m_nSoundOuterRadius || pFileIDInfo->m_nSoundInnerRadius != pCurrent->m_nSoundInnerRadius)
	{
		pFileIDInfo->m_nChangeFlags |= FILEIDINFOF_RADIUS;
		pFileIDInfo->m_nSoundOuterRadius = pCurrent->m_nSoundOuterRadius;
		pFileIDInfo->m_nSoundInnerRadius = pCurrent->m_nSoundInnerRadius;
	}
}


// Writes a server event into the update packet.
void WriteEventToPacket(CServerMgr *pServerMgr, CServerEvent *pEvent, Client *pClient, CPacket *pPacket)
{
    if(pEvent->m_EventType == EVENT_PLAYSOUND)
		FillInPlaysoundMessage(pEvent, pClient, pPacket);
}


// Writes the PlaySound event: the file, the changed file info, and the sound's parameters
// (LT1: sounds out of range are skipped; no pitch, user type or user data).
void FillInPlaysoundMessage(CServerEvent *pEvent, Client *pClient, CPacket *pPacket)
{
	PlaySoundInfo *pPlaySoundInfo;
	FileIDInfo *pFileIDInfo, fileIDInfoCurrent;
	D_WORD wFlags;
	DDWORD nOuter, nInner;
	BOOL bLocalOverride;

	if(!pEvent || !pPacket || !pEvent->m_pUsedFile || !g_pServerMgr->m_pWorld)
		return;

	pPlaySoundInfo = &pEvent->m_PlaySoundInfo;
	wFlags = (D_WORD)pPlaySoundInfo->m_dwFlags;

	// Check if the sound is supposed to be played locally to a client object...
	bLocalOverride = FALSE;
	if(wFlags & PLAYSOUND_CLIENTLOCAL)
	{
		if((DObject*)pPlaySoundInfo->m_hObject == pClient->m_pObject)
		{
			bLocalOverride = TRUE;
		}
		else
		{
			wFlags &= ~PLAYSOUND_CLIENTLOCAL;
		}
	}

	// Check if sound is in range...
	if(wFlags & (PLAYSOUND_3D | PLAYSOUND_AMBIENT))
	{
		if(VEC_DISTSQR(pPlaySoundInfo->m_vPosition, pClient->m_pObject->m_Pos) >
			pPlaySoundInfo->m_fOuterRadius * pPlaySoundInfo->m_fOuterRadius * 4.0f)
			return;
	}

	// Signal the event subpacket.
	pPacket->WriteType((DBYTE)0);
	pPacket->WriteType((DBYTE)0);
	pPacket->WriteType((D_WORD)pEvent->m_pUsedFile->m_FileID);

	nOuter = (DDWORD)DMIN(pPlaySoundInfo->m_fOuterRadius, 65535.0f);
	nInner = DMIN((DDWORD)(pPlaySoundInfo->m_fInnerRadius * 255.0f / nOuter), 255);

	// Some of the info for sounds using the same file don't change from instance to instance, so
	// the server remembers what it sent to the client for a file and only sends the changed info...
	pFileIDInfo = sm_GetClientFileIDInfo(pClient, (D_WORD)pEvent->m_pUsedFile->m_FileID);
	if(!pFileIDInfo)
	{
		// Should never get here.
		fileIDInfoCurrent.m_nChangeFlags = 7;
		pFileIDInfo = &fileIDInfoCurrent;
	}
	else
	{
		// Compare the current values with the value we sent last time and create change flags...
		fileIDInfoCurrent.m_wSoundPlaySoundFlags = wFlags;
		fileIDInfoCurrent.m_nSoundPriority = pPlaySoundInfo->m_nPriority;
		fileIDInfoCurrent.m_nSoundOuterRadius = (D_WORD)nOuter;
		fileIDInfoCurrent.m_nSoundInnerRadius = (DBYTE)nInner;
		GetSoundFileIDInfoFlags(pFileIDInfo, &fileIDInfoCurrent);
	}

	// Write the change flags for the file dependent info...
	pPacket->WriteType(pFileIDInfo->m_nChangeFlags);

	if(pFileIDInfo->m_nChangeFlags & FILEIDINFOF_SOUNDPLAYSOUNDFLAGS)
	{
		pFileIDInfo->m_nChangeFlags &= ~FILEIDINFOF_SOUNDPLAYSOUNDFLAGS;
		pPacket->WriteType(wFlags);
	}

	if(pFileIDInfo->m_nChangeFlags & FILEIDINFOF_SOUNDPRIORITY)
	{
		pFileIDInfo->m_nChangeFlags &= ~FILEIDINFOF_SOUNDPRIORITY;
		pPacket->WriteType(pPlaySoundInfo->m_nPriority);
	}

	if(wFlags & (PLAYSOUND_AMBIENT | PLAYSOUND_3D))
	{
		if(pFileIDInfo->m_nChangeFlags & FILEIDINFOF_RADIUS)
		{
			pFileIDInfo->m_nChangeFlags &= ~FILEIDINFOF_RADIUS;
			pPacket->WriteType((D_WORD)nOuter);
			pPacket->WriteType((DBYTE)nInner);
		}
	}

	if(wFlags & PLAYSOUND_CTRL_VOL)
		pPacket->WriteType(pPlaySoundInfo->m_nVolume);

	if(!bLocalOverride && (wFlags & (PLAYSOUND_AMBIENT | PLAYSOUND_3D)))
		ic_WriteCompressWorldPosition(pPacket, &pPlaySoundInfo->m_vPosition, g_pServerMgr->m_pWorld);
}


// ----------------------------------------------------------------------- //
// Reads in all packets from the net.
// ----------------------------------------------------------------------- //

DRESULT ProcessIncomingPackets(CServerMgr *pServerMgr)
{
    CPacketRef pPacket;
	ServerPacketHandlerFn *pHandler;
	Client *pClient;
    DRESULT dResult;

    pPacket = packet_Get();

	pServerMgr->m_NetMgr.StartGettingPackets();

    while(pServerMgr->m_NetMgr.GetPacket(pPacket))
	{
		pHandler = &g_ServerHandlers[pPacket->m_Data[0] & 0x3f];
        if(*pHandler)
		{
            pClient = pPacket->m_pSender ? sm_FindClient(pServerMgr, (CBaseConn*)pPacket->m_pSender) : NULL;

			dResult = (*pHandler)(pServerMgr, pPacket, pClient);
            if(dResult != DE_OK)
			{
				pServerMgr->m_NetMgr.EndGettingPackets();
				return dResult;
			}
		}
		else
		{
			// Let the file transfer manager have the packet (including the ID...)
            pClient = sm_FindClient(pServerMgr, (CBaseConn*)pPacket->m_pSender);
            if(pClient)
			{
                fts_ProcessPacket(pClient->m_hFTServ, pPacket);
			}
		}
	}

	pServerMgr->m_NetMgr.EndGettingPackets();
    return DE_OK;
}


// ----------------------------------------------------------------------- //
// Just sets up some pointers to functions for packet receivers.
// ----------------------------------------------------------------------- //

static DRESULT OnClientDisconnectPacket(CServerMgr *pServerMgr, CPacket *pPacket, Client *pClient);
static DRESULT OnClientUpdatePacket(CServerMgr *pServerMgr, CPacket *pPacket, Client *pClient);
static DRESULT OnSoundUpdatePacket(CServerMgr *pServerMgr, CPacket *pPacket, Client *pClient);
static DRESULT OnCommandStringPacket(CServerMgr *pServerMgr, CPacket *pPacket, Client *pClient);
static DRESULT OnMessagePacket(CServerMgr *pServerMgr, CPacket *pPacket, Client *pClient);
static DRESULT OnConnectStagePacket(CServerMgr *pServerMgr, CPacket *pPacket, Client *pClient);
static DRESULT OnHelloPacket(CServerMgr *pServerMgr, CPacket *pPacket, Client *pClient);

void InitServerNetHandlers()
{
	memset(g_ServerHandlers, 0, sizeof(g_ServerHandlers));

	g_ServerHandlers[CMSG_GOODBYE] = OnClientDisconnectPacket;
	g_ServerHandlers[CMSG_UPDATE] = OnClientUpdatePacket;
	g_ServerHandlers[CMSG_SOUNDUPDATE] = OnSoundUpdatePacket;
	g_ServerHandlers[CMSG_COMMANDSTRING] = OnCommandStringPacket;
	g_ServerHandlers[CMSG_MESSAGE] = OnMessagePacket;
	g_ServerHandlers[CMSG_CONNECTSTAGE] = OnConnectStagePacket;
	g_ServerHandlers[CMSG_HELLO] = OnHelloPacket;
}


// ----------------------------------------------------------------------- //
//   Packet handlers
// ----------------------------------------------------------------------- //

static DRESULT OnSoundUpdatePacket(CServerMgr *pServerMgr, CPacket *pPacket, Client *pClient)
{
    D_WORD objectID;
    DRecord *pRecord;
	CSoundTrack *pSoundTrack;

    if(!pClient)
        return DE_OK;

    // Client has sent the sounds it has finished playing...
    while(pPacket->NumBytesToRead() != 0)
    {
        // Pull the sound track info out of the message...
        objectID = pPacket->ReadType((D_WORD)0);
		pRecord = sm_FindRecord(pServerMgr, objectID);
        if(!pRecord || pRecord->m_nRecordType != RECORDTYPE_SOUNDTRACK)
			continue;

		pSoundTrack = (CSoundTrack*)pRecord->m_pRecordData;
        if(!pSoundTrack)
            continue;

        // Skip it if the sound isn't done yet
        if(pClient->m_ObjInfos[objectID].m_nSoundFlags & OBJINFOSOUNDF_CLIENTDONE)
			continue;

		pSoundTrack->Release(&pClient->m_ObjInfos[objectID].m_nSoundFlags);
	}

    return DE_OK;
}


static DRESULT OnClientUpdatePacket(CServerMgr *pServerMgr, CPacket *pPacket, Client *pClient)
{
    DBYTE *pPrevCommands, *pCurCommands;
    float fRate;
    DDWORD i, nCommands;
    int nChanged;
    DBYTE changed[256];

    if(!pClient)
        return DE_OK;

    sm_DemoRecordPacket(pServerMgr, pClient, pPacket);

	// Swap the command buffers.
	pPrevCommands = pClient->m_Commands[pClient->m_iCurCommands];
	pCurCommands = pClient->m_Commands[!pClient->m_iCurCommands];
    memset(pCurCommands, 0, 255);
	pClient->m_iCurCommands = !pClient->m_iCurCommands;

    fRate = (float)pPacket->ReadType((DBYTE)0);
    if(fRate != pClient->m_Timer.GetUpdateRate())
    {
		pClient->m_Timer.SetUpdateRate(fRate);
	}

	// Read the commands that are on.
    nCommands = pPacket->ReadType((DBYTE)0);
    for(i=nCommands; i > 0; i--)
    {
        pCurCommands[pPacket->ReadType((DBYTE)0)] = 1;
    }

    // Tell the server about the ones that changed.
    nChanged = 0;
    for(i=0; i < 255; i++)
    {
        if(pCurCommands[i] != pPrevCommands[i])
            changed[nChanged++] = (DBYTE)i;
    }

    pServerMgr->HandleCommandChanges(pClient, changed, nChanged);

    if(pPacket->NumBytesToRead() > 0)
	{
		return OnSoundUpdatePacket(pServerMgr, pPacket, pClient);
	}

    return DE_OK;
}


static DRESULT OnClientDisconnectPacket(CServerMgr *pServerMgr, CPacket *pPacket, Client *pClient)
{
    if(pPacket->m_pSender)
    {
        // This will in turn call DisconnectNotify().
        pServerMgr->m_NetMgr.Disconnect((CBaseConn*)pPacket->m_pSender, DISCONNECTREASON_VOLUNTARY_SERVERSIDE);
    }

    return DE_OK;
}


static DRESULT OnCommandStringPacket(CServerMgr *pServerMgr, CPacket *pPacket, Client *pClient)
{
    if(pClient->m_ClientFlags & CFLAG_LOCAL)
	{
		return sm_HandleCommand(&pServerMgr->m_ConsoleState, pPacket->ReadString());
	}

    return DE_OK;
}


// The message ID is the packet's last byte (CPacket::PopType, Server.dll 0x1ec44).
static DRESULT OnMessagePacket(CServerMgr *pServerMgr, CPacket *pPacket, Client *pClient)
{
    DBYTE messageID;

    if(pClient)
    {
        sm_DemoRecordPacket(pServerMgr, pClient, pPacket);

        if(pServerMgr->m_ClassMgr.m_pServerShell)
        {
            pServerMgr->SetupPacket(pPacket);
            messageID = pPacket->PopType((DBYTE)0);

            pServerMgr->m_ClassMgr.m_pServerShell->OnMessage(pServerMgr->m_ClassMgr.m_pServerShell,
                (HCLIENT)pClient, messageID, (HMESSAGEREAD)&pPacket->m_Message);
        }
    }

    return DE_OK;
}


static DRESULT OnConnectStagePacket(CServerMgr *pServerMgr, CPacket *pPacket, Client *pClient)
{
    DBYTE type;

    type = pPacket->ReadType((DBYTE)0);
    if(type == 0)
	{
		pClient->m_PuttingIntoWorldStage = PUTTINGINTOWORLD_LOADEDWORLD;
	}
	else
	{
		pClient->m_PuttingIntoWorldStage = PUTTINGINTOWORLD_PRELOADED;
	}

    return DE_OK;
}


static DRESULT OnHelloPacket(CServerMgr *pServerMgr, CPacket *pPacket, Client *pClient)
{
    pClient->m_ClientDataLen = pPacket->ReadType((D_WORD)0);
    if(pClient->m_ClientDataLen)
	{
		pClient->m_pClientData = new char[pClient->m_ClientDataLen];
        pPacket->ReadRaw(pClient->m_pClientData, (D_WORD)pClient->m_ClientDataLen);
	}

	pClient->m_ClientFlags |= CFLAG_GOT_HELLO;
    return DE_OK;
}
