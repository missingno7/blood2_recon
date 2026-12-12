// s_client.cpp -- the server's client handling: connection setup and removal, attachments, client
// states, putting clients into the world, the per-frame client update (object changes, events, sound
// tracks, object removes) and the sky. Blood II 2.1 Server.dll 0x1b46b..0x1d5e2 (the whole TU).
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Seeded unit (recon/seeded/managers): AVP2-Reconstructed src/server/s_client.cpp is the structural seed
//   (function set and order, statement structure); most bodies are back-evolved / decompiled to the LT1
//   form from the Blood II code. Original: C:\proj\DE\MiniServ\s_client.cpp (Shogo 2.2 debug server.dll
//   ASSERT path); link position between PacketCompress.cpp and s_concommand.cpp.
// Names: Shogo Linux server.dll symbols (sm_TellClientAboutFogLights, sm_FTOpenFn/CloseFn/CantOpenFileFn,
//   sm_CanClientEnterWorld, sm_ProcessNagledPackets, WriteEndUpdateInfo, VisibleObjectCallback,
//   AddVisibleObjects, ShouldSendToClients, FindPointInTree, UpdateMeasure, IsClientInTrouble, LTTimer,
//   PacketMeasure, VisitPVSRequest + DummyIterateObject/Leaf/PortalTest, pc_CompressPacket, fts_*) and
//   their parameter types; Blood II strings (console messages, "packet.trc", "Net_G.tbl"/"Net_UG.tbl")
//   and console variable names (MeasurePackets, SCompressPackets, STracePackets, DelimitPackets,
//   SendBandwidth, ConnTroubleCount, ForceRemote); the rest from the seed or OURS (marked).
// LT1 vs Talon (seed): no light animations, no global light, no cache-list helper (the two cache-list
//   sections are spelled out), no CF_SOUNDINFO; the fog lights and the packet compression tables are
//   sent to new clients; virtual (demo) clients enter the world at once; the update packets may be
//   Huffman-compressed and measured (PacketCompress.cpp); the update has no bandwidth throttle (LTTimer
//   only); ShouldSendToClients skips objects the current PVS visit already added.
// Ours: the edits, layouts marked OURS, the message ID names marked OURS and all comments.
#include <string.h>
// OURS: expose the LT1 packet accessors used below. The exact set of typed call sites is inferred.
#define __PACKET_ACCESSORS__
#define __LMESSAGE_PACKET_ACCESSORS__
#define __S_CLIENT_CPP__            // OURS: TU-context guard (servermgr_lt1.h)
#include "servermgr_lt1.h"
#include "impl_common.h"
#include "counter.h"
#include "PacketCompress.h"

// LT1 server-to-client packet IDs (values [STRICT]; names (A) unless marked).
#define SMSG_NETPROTOCOLVERSION	4
#define SMSG_UNLOADWORLD		5
#define SMSG_LOADWORLD			6
#define SMSG_CLIENTOBJECTID		7
#define SMSG_UPDATE                 8
#define SMSG_COMPRESSEDUPDATE       9       // OURS
#define SMSG_UNGUARANTEEDUPDATE	10
#define SMSG_COMPRESSEDUNGUARANTEEDUPDATE 11    // OURS
#define SMSG_YOURID				12
#define SMSG_PACKETGROUP		14
#define SMSG_CONSOLEVAR				16
#define SMSG_SKYDEF					17
#define SMSG_PORTALFLAGS		19
#define SMSG_FOGLIGHT               20      // OURS
#define SMSG_PRELOADLIST		21
#define SMSG_COMPRESSIONTABLE       22      // OURS

#define LT_NET_PROTOCOL_VERSION     5       // [STRICT sm_OnNewConnection] (A name)

// Preload list types (SMSG_PRELOADLIST) and the file types of the cache list (A).
#define PRELOADTYPE_START		0
#define PRELOADTYPE_END			1
#define PRELOADTYPE_MODEL		2
#define PRELOADTYPE_TEXTURE		3
#define PRELOADTYPE_SPRITE		4
#define PRELOADTYPE_SOUND		5
#define FT_SPRITE				1
#define FT_TEXTURE				2

// Compression table transfer steps (SMSG_COMPRESSIONTABLE; OURS).
#define COMPRESSIONTABLE_START      0
#define COMPRESSIONTABLE_DATA       1
#define COMPRESSIONTABLE_END        2
#define COMPRESSIONTABLE_CHUNKSIZE  0x300

// Client states, putting-into-world stages, flags (values [STRICT]; names (J) unless marked).
#define CLIENT_CONNECTED			0
#define CLIENT_PUTTINGINWORLD		2
#define PUTTINGINTOWORLD_LOADINGWORLD	0
#define PUTTINGINTOWORLD_LOADEDWORLD	1
#define PUTTINGINTOWORLD_PRELOADING		2
#define PUTTINGINTOWORLD_PRELOADED		3
#define CFLAG_WANTALLFILES			(1<<0)
#define CFLAG_SENDCOBJROTATION		(1<<3)
#define CFLAG_FORCENEXTUPDATE       (1<<4)  // OURS (cleared by each update; S_Net sets it)
#define CFLAG_SENDSKYDEF		(1<<5)
#define SIFLAG_LOCAL                (1<<1)  // CServerMgr::m_InternalFlags (A)

// Object change flags (s_object.h; as S_Net.cpp).
#define CF_NEWOBJECT		(1<<0)
#define CF_POSITION			(1<<1)
#define CF_ATTACHMENTS		(1<<8)
#define CF_SENTINFO                 (1<<12)
#define OBJINFOSOUNDF_CLIENTDONE	(1<<0)

// Unguaranteed update flags (they share the word with the object ID) (A).
#define UUF_ANIMINFO	0x1000
#define UUF_ROT			0x2000
#define UUF_POS			0x4000
#define UUF_YROTATION	0x8000

#define UPDATESUB_OBJECTREMOVES     3       // (A)
#define ID_TIMESTAMP                0xFFFF  // (A)

// CPacket::m_ErrorFlags bits set on the finished update packets (OURS: names; the packet code treats
// the word as general packet flags).
#define PACKETFLAG_UPDATE           (1<<3)
#define PACKETFLAG_UNGUARANTEED     (1<<4)

// File transfer server (ftserv.cpp; Shogo Linux FTServ_t / FTInitStruct_t / fts_*; members (A)).
struct FTServ_t;
typedef DStream* (*FTOpenFn)(struct FTServ_t *hServ, char *pFilename);
typedef void (*FTCloseFn)(struct FTServ_t *hServ, DStream *pStream);
typedef int (*FTCantOpenFileFn)(struct FTServ_t *hServ, char *pFilename);
typedef struct FTInitStruct_t
{
    FTOpenFn        m_OpenFn;
    FTCloseFn       m_CloseFn;
    FTCantOpenFileFn m_CantOpenFileFn;
    CNetMgr         *m_pNetMgr;
    CBaseConn       *m_ConnID;
} FTInitStruct;
#define FTSFLAG_LOCAL               (1<<2)  // [STRICT sm_OnNewConnection] (A)
#define FFLAG_SENDWAIT              (1<<1)  // [STRICT sm_OnNewConnection] (A)

struct FTServ_t*    fts_Init(FTInitStruct *pStruct, DDWORD flags);                  // 0xaee4
void        fts_Term(struct FTServ_t *hServ);                                       // 0xaf9a
void*       fts_GetUserData1(struct FTServ_t *hServ);                               // 0xafe7
void        fts_SetUserData1(struct FTServ_t *hServ, void *pUser);                  // 0xaff6
DDWORD      fts_GetNumNeededFiles(struct FTServ_t *hServ);                          // 0xb006
DDWORD      fts_GetNumTotalFiles(struct FTServ_t *hServ);                           // 0xb015
int         fts_AddFile(struct FTServ_t *hServ, char *pFilename, DDWORD fileSize, DDWORD fileID, short flags);  // 0xb024
void        fts_FlushAddedFiles(struct FTServ_t *hServ);                            // 0xb138
void        fts_Update(struct FTServ_t *hServ, float timeDelta);                    // 0xb38e

// The PVS visit (visit_pvs.cpp; Shogo Linux VisitPVSRequest / sm_IterateVisList; member names OURS,
// 0x20 bytes: the inline constructor fills +0x00..+0x18, VisitPVS uses +0x1c).
struct FastNode_t
{
    DLink       m_Objects;          // +0x00 the objects in this node (OURS: name)
};
struct Leaf_t;
struct UserPortal_t;
typedef void (*VisitObjectFn)(DObject *pObject, void *pUser);
typedef void (*VisitLeafFn)(struct Leaf_t *pLeaf, void *pUser);
typedef void (*AddObjectsFn)(FastNode_t *pNode, DObject** &pObjects, int &nObjects);
typedef BOOL (*PortalTestFn)(struct UserPortal_t *pPortal);
void        DummyIterateObject(DObject *pObject, void *pUser);    // folded empty body (0x25cdb)
void        DummyIterateLeaf(struct Leaf_t *pLeaf, void *pUser);  // folded empty body (0x25cdb)
void        AddClientObjects(FastNode_t *pNode, DObject** &pObjects, int &nObjects);    // 0x2b881
BOOL        DummyPortalTest(struct UserPortal_t *pPortal);        // return TRUE (0x28de5, folded)

struct VisitPVSRequest
{
    VisitPVSRequest()
    {
        m_pViewNode = NULL;
        m_Unk_04 = 0;
        m_ObjectCallback = DummyIterateObject;
        m_LeafCallback = DummyIterateLeaf;
        m_AddObjects = AddClientObjects;
        m_PortalTest = DummyPortalTest;
        m_pUserData = NULL;
    }

    FastNode_t      *m_pViewNode;   // +0x00
    DDWORD          m_Unk_04;       // +0x04
    VisitObjectFn   m_ObjectCallback;   // +0x08
    VisitLeafFn     m_LeafCallback; // +0x0c
    AddObjectsFn    m_AddObjects;   // +0x10
    PortalTestFn    m_PortalTest;   // +0x14
    void            *m_pUserData;   // +0x18
    D_WORD          m_VisitCode;    // +0x1c (DObject::m_WTFrameCode of the objects added)
};
DRESULT     sm_IterateVisList(CServerMgr *pServerMgr, VisitPVSRequest *pRequest);  // 0x284c9 (ServerMgr.cpp; DRESULT [STRICT])
extern VisitPVSRequest *g_pCurVisitRequest;     // Server.dll 0x4f5f8 (visit_pvs.cpp; OURS: name)

// The world BSP (world.h; Shogo Linux Node_t; layout OURS from FindPointInTree).
struct Node_t
{
    DDWORD          m_Flags;        // +0x00 NF_IN | NF_OUT: a leaf
    DDWORD          m_Unk_04;
    DPlane          *m_pPlane;      // +0x08
    DDWORD          m_Unk_0C;
    FastNode_t      *m_pFastNode;   // +0x10
    BYTE            m_Unk_14[0x2c - 0x14];
    Node_t          *m_Sides[2];    // +0x2c back, front
};
#define NF_IN       1
#define NF_OUT      2

struct WorldPortal_t                // WorldBsp_t::m_Portals (0x24 bytes; OURS: name and layout)
{
    BYTE            m_Unk_00[6];
    D_WORD          m_Flags;        // +0x06 (A m_Flags)
    BYTE            m_Unk_08[0x24 - 8];
};

// The engine's cache list entries (CServerMgr::m_CacheList; OURS: name; members (A)).
typedef struct CachedFile_t
{
    D_WORD          m_FileType;
    D_WORD          m_FileID;
} CachedFile;

// What sm_UpdateClientInWorld passes around (Shogo Linux UpdateInfo, an unnamed struct there; members (A)
// up to m_nPacketsSent, then the measures (OURS)).
typedef struct
{
    CServerMgr      *m_pServerMgr;      // +0x00
    Client          *m_pClient;         // +0x04
    CPacketRef      m_cPacket;          // +0x08 guaranteed update packet
    CPacketRef      m_cUnguaranteed;    // +0x0c
    CPacketRef      m_cGroups[2];       // +0x10 the same two packets indexed by guaranteed-ness
    DDWORD          m_nPacketsSent;     // +0x18
    PacketMeasure   *m_pMeasures[2];    // +0x1c guaranteed, unguaranteed
} UpdateInfo;

// Other TUs.
void        SendToClient(CServerMgr *pServerMgr, Client *pClient, DBYTE msgID, CPacket *pPacket,
                BOOL bSendToAttachments, DDWORD packetFlags);                   // S_Net.cpp 0x1e0f2
BOOL        FillPacketFromInfo(CServerMgr *pServerMgr, Client *pClient, DObject *pObj, ObjInfo *pInfo,
                CPacket *pPacket);                                              // S_Net.cpp 0x1dc35
void FillSoundTrackPacketFromInfo(CServerMgr *pServerMgr, CSoundTrack *pSoundTrack, ObjInfo *pInfo,
                Client *pClient, CPacket *pPacket);                             // S_Net.cpp 0x1e362
void        WriteEventToPacket(CServerMgr *pServerMgr, CServerEvent *pEvent, Client *pClient,
                CPacket *pPacket);                                              // S_Net.cpp 0x1e613
DRESULT     sm_DemoRecordClientEnter(CServerMgr *pServerMgr, Client *pClient);  // s_record.cpp 0x1fa58
DRESULT     sm_DemoRecordClientExit(CServerMgr *pServerMgr, Client *pClient);   // s_record.cpp 0x1fa8a
#ifndef DE_SERVER_COMPILE
void        clienthack_InheritModel(Model *pModel);     // Client.exe 0x116e0 (name: Mac Shogo symbol)
void        clienthack_UnloadWorld();                   // Client.exe 0x116a0 (name: Mac Shogo symbol)
#endif

// Console variables (console variable table at Server.dll 0x47d24..; C names OURS from the variable names).
extern int  g_CV_ForceRemote;           // 0x4ee6c "ForceRemote"
extern int  g_CV_STracePackets;         // 0x4ee1c "STracePackets"
extern int  g_CV_DelimitPackets;        // 0x47c24 "DelimitPackets"
extern int  g_CV_SCompressPackets;      // 0x47c2c "SCompressPackets"
extern int  g_CV_MeasurePackets;        // 0x4ee20 "MeasurePackets"
extern int  g_CV_ConnTroubleCount;      // 0x47c38 "ConnTroubleCount"
extern int  g_CV_SendBandwidth;         // 0x4ee30 "SendBandwidth"

// The list of objects sent this update (one of the client's m_SentLists) (A).
SentList_t  *g_pCurSentList;

BOOL        sm_CanClientEnterWorld(CServerMgr *pServerMgr, Client *pClient);
DRESULT     sm_ConnectClientToWorld(CServerMgr *pServerMgr, Client *pClient);
#ifdef DE_CLIENT_COMPILE
extern struct MainWorld_t *g_pServerWorld;    // ClientShell.cpp (AVP2 s_client.h declares it for the server code)
#endif
void        sm_GetClientOutOfWorld(CServerMgr *pServerMgr, Client *pClient);
void        sm_UpdateClientFileTransfer(CServerMgr *pServerMgr, Client *pClient);
DRESULT     sm_TellClientToPreloadStuff(CServerMgr *pServerMgr, Client *pClient);
void        sm_TellClientAboutFogLights(CServerMgr *pServerMgr, Client *pClient);
void        sm_TellClientAboutSky(CServerMgr *pServerMgr, Client *pClient);
void        sm_SendCompressionTables(CServerMgr *pServerMgr, Client *pClient);  // OURS: name
DRESULT     sm_DetachClient(CServerMgr *pServerMgr, Client *pClient);
DRESULT     sm_DetachClientChildren(CServerMgr *pServerMgr, Client *pClient);
void        sm_FreeClient(CServerMgr *pServerMgr, Client *pClient);
DStream*    sm_FTOpenFn(struct FTServ_t *hServ, char *pFilename);
void        sm_FTCloseFn(struct FTServ_t *hServ, DStream *pStream);
int         sm_FTCantOpenFileFn(struct FTServ_t *hServ, char *pFilename);


// ----------------------------------------------------------------------- //
// Gets the client the rest of the way into the world once it has loaded the world (and preloaded
// its files).
// ----------------------------------------------------------------------- //

DRESULT sm_UpdatePuttingInWorld(CServerMgr *pServerMgr, Client *pClient)
{
	CPacketRef cPacket;
    DDWORD iPortal;
	WorldBsp *pBsp;
	LPBASECLASS pObject;
    DLink *pCur, *pListHead;
	ClientRef *pRef;
    DObject *pObj;
	CSoundTrack *pSoundTrack;
	ObjInfo *pInfo;

    if(pClient->m_PuttingIntoWorldStage == PUTTINGINTOWORLD_LOADEDWORLD ||
		(pClient->m_ClientFlags & CFLAG_LOCAL))
	{
        cPacket = packet_Get();

		// Tell them the state of the portals.
        if(pServerMgr->m_pWorld)
		{
            pBsp = pServerMgr->m_pWorld->m_pWorldBsp;
            for(iPortal=0; iPortal < pBsp->m_nPortals; iPortal++)
			{
                if(pBsp->m_Portals[iPortal].m_Flags)
				{
					cPacket->ResetWrite();
                    cPacket->WriteWord((D_WORD)iPortal);
                    cPacket->WriteByte((DBYTE)pBsp->m_Portals[iPortal].m_Flags);
					SendToClient(pServerMgr, pClient, SMSG_PORTALFLAGS, cPacket, FALSE, MESSAGE_GUARANTEED);
				}
			}
		}

        // Tell them all the stuff they need to preload, the fog lights and the sky.
		sm_TellClientToPreloadStuff(pServerMgr, pClient);
        sm_TellClientAboutFogLights(pServerMgr, pClient);
		sm_TellClientAboutSky(pServerMgr, pClient);

		pClient->m_PuttingIntoWorldStage = PUTTINGINTOWORLD_PRELOADING;
	}

    if(pClient->m_PuttingIntoWorldStage == PUTTINGINTOWORLD_PRELOADED ||
		(pClient->m_ClientFlags & CFLAG_LOCAL))
	{
        cPacket = packet_Get();

		// Call OnClientEnterWorld and setup the client's object.
        pObject = pServerMgr->m_ClassMgr.m_pServerShell->OnClientEnterWorld(pServerMgr->m_ClassMgr.m_pServerShell,
            (HCLIENT)pClient, pClient->m_pClientData, pClient->m_ClientDataLen);

        if(!pObject)
		{
            dsi_PrintToConsole("Error: ServerShell::OnClientEnterWorld returned NULL!");
            return DE_ERROR;
		}

        pClient->m_pObject = (DObject*)pObject->m_hObject;
		pClient->m_pObject->sd->m_pClient = pClient;

		// If they used a ClientRef's object, remove the ClientRef.
		pListHead = &pServerMgr->m_ClientReferences.m_Head;
	for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
		{
			pRef = (ClientRef*)pCur->m_pData;

            if(pRef->m_ObjectID == pClient->m_pObject->m_ObjectID)
			{
				pClient->m_pObject->m_InternalFlags &= ~IFLAG_HASCLIENTREF;
				dl_RemoveAt(&pServerMgr->m_ClientReferences, &pRef->m_Link);
				dfree(pRef);
				break;
			}
		}

        // Tell the client which object it is, unless it's attached to another client.
        if(!pClient->m_pAttachmentParent)
		{
			cPacket->ResetWrite();
			cPacket->WriteWord(pClient->m_pObject->m_ObjectID);
			SendToClient(pServerMgr, pClient, SMSG_CLIENTOBJECTID, cPacket, TRUE, MESSAGE_GUARANTEED);
		}

		// Reset their sent lists.
		pClient->m_SentLists[0].m_nObjectIDs = pClient->m_SentLists[1].m_nObjectIDs = 0;

        // Mark all the objects as new.
		pListHead = &pServerMgr->m_Objects.m_Head;
	for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
		{
            pObj = (DObject*)pCur->m_pData;
            pInfo = &pClient->m_ObjInfos[pObj->m_ObjectID];
            pInfo->m_ChangeFlags = (D_WORD)sm_GetNewObjectChangeFlags(pServerMgr, pObj);
		}

        // Mark all the sound tracks as new.
        for(pCur=pServerMgr->m_SoundTrackList.m_Head.m_pNext; pCur != &pServerMgr->m_SoundTrackList.m_Head;
			pCur=pCur->m_pNext)
		{
			pSoundTrack = (CSoundTrack*)pCur->m_pData;
			pInfo = &pClient->m_ObjInfos[GetLinkID(pSoundTrack->m_pIDLink)];
			pInfo->m_ChangeFlags = CF_NEWOBJECT | CF_POSITION;
			pInfo->m_nSoundFlags = 0;
		}

		pClient->m_State = CLIENT_INWORLD;
	}

    return DE_OK;
}


// Tells the client about the fog lights (OT_LIGHT objects with FLAG_FOGLIGHT).
void sm_TellClientAboutFogLights(CServerMgr *pServerMgr, Client *pClient)
{
    CPacketRef cPacket;
    DLink *pCur, *pListHead;
    DynamicLight *pLight;

    cPacket = packet_Get();

    pListHead = &pServerMgr->m_ObjectMgr.m_ObjectLists[OT_LIGHT].m_Head;
	for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
	{
        pLight = (DynamicLight*)pCur->m_pData;

        if(pLight->m_Object.m_Flags & FLAG_FOGLIGHT)
        {
            cPacket->ResetWrite();
            cPacket->WriteFloat(pLight->m_Object.m_Pos.x);
            cPacket->WriteFloat(pLight->m_Object.m_Pos.y);
            cPacket->WriteFloat(pLight->m_Object.m_Pos.z);
            cPacket->WriteFloat(pLight->m_LightRadius);
            SendToClient(pServerMgr, pClient, SMSG_FOGLIGHT, cPacket, FALSE, MESSAGE_GUARANTEED);
        }
    }
}


// Goes thru the current level and tells the client about everything it should preload.
DRESULT sm_TellClientToPreloadStuff(CServerMgr *pServerMgr, Client *pClient)
{
    HHASHITERATOR hIterator;
    DDWORD i;
    DLink *pCur;
    CSoundData *pSoundData;
    CachedFile *pCachedFile;
    Model *pModel;
    CPacketRef cPacket;

    if(!pServerMgr->m_pWorld)
        return DE_OK;

    cPacket = packet_Get();

    // Tell the client the preload is starting.
    cPacket->WriteByte((DBYTE)PRELOADTYPE_START);
	SendToClient(pServerMgr, pClient, SMSG_PRELOADLIST, cPacket, FALSE, MESSAGE_GUARANTEED);
	cPacket->ResetWrite();

    // The models.
    cPacket->WriteByte((DBYTE)PRELOADTYPE_MODEL);
	hIterator = hs_GetFirstElement(pServerMgr->m_hModelTable);
    while(hIterator)
	{
        pModel = (Model*)hs_GetElementUserData(hs_GetNextElement(&hIterator));
        cPacket->WriteWord((D_WORD)pModel->m_FileID);

		// Send it when it gets full.
        if(cPacket->NumBytesAvailableToWrite() < 50)
		{
			SendToClient(pServerMgr, pClient, SMSG_PRELOADLIST, cPacket, FALSE, MESSAGE_GUARANTEED);
			cPacket->ResetWrite();
            cPacket->WriteByte((DBYTE)PRELOADTYPE_MODEL);
		}
	}

	SendToClient(pServerMgr, pClient, SMSG_PRELOADLIST, cPacket, FALSE, MESSAGE_GUARANTEED);
	cPacket->ResetWrite();

    // The sprites in the cache list.
    cPacket->WriteByte((DBYTE)PRELOADTYPE_SPRITE);
    for(i=0; i < pServerMgr->m_CacheListSize; i++)
    {
        pCachedFile = &((CachedFile*)pServerMgr->m_CacheList)[i];
        if(pCachedFile->m_FileType == FT_SPRITE)
        {
            cPacket->WriteWord(pCachedFile->m_FileID);

            if(cPacket->NumBytesAvailableToWrite() < 50)
			{
				SendToClient(pServerMgr, pClient, SMSG_PRELOADLIST, cPacket, FALSE, MESSAGE_GUARANTEED);
				cPacket->ResetWrite();
                cPacket->WriteByte((DBYTE)PRELOADTYPE_SPRITE);
            }
        }
}

	SendToClient(pServerMgr, pClient, SMSG_PRELOADLIST, cPacket, FALSE, MESSAGE_GUARANTEED);
	cPacket->ResetWrite();

    // The textures in the cache list.
    cPacket->WriteByte((DBYTE)PRELOADTYPE_TEXTURE);
    for(i=0; i < pServerMgr->m_CacheListSize; i++)
    {
        pCachedFile = &((CachedFile*)pServerMgr->m_CacheList)[i];
        if(pCachedFile->m_FileType == FT_TEXTURE)
        {
            cPacket->WriteWord(pCachedFile->m_FileID);

            if(cPacket->NumBytesAvailableToWrite() < 50)
		{
			SendToClient(pServerMgr, pClient, SMSG_PRELOADLIST, cPacket, FALSE, MESSAGE_GUARANTEED);
			cPacket->ResetWrite();
                cPacket->WriteByte((DBYTE)PRELOADTYPE_TEXTURE);
            }
		}
	}

	SendToClient(pServerMgr, pClient, SMSG_PRELOADLIST, cPacket, FALSE, MESSAGE_GUARANTEED);
	cPacket->ResetWrite();

    // The sounds that were touched.
    cPacket->WriteByte((DBYTE)PRELOADTYPE_SOUND);

	pCur = pServerMgr->m_SoundDataList.m_Head.m_pNext;
    while(pCur != &pServerMgr->m_SoundDataList.m_Head)
	{
		pSoundData = (CSoundData*)pCur->m_pData;
        pCur = pCur->m_pNext;

        if(!pSoundData)
            continue;

        if((pSoundData->m_dwFlags & SOUNDDATAFLAG_TOUCHED) && pSoundData->m_pFile)
            cPacket->WriteWord((D_WORD)pSoundData->m_pFile->m_FileID);

        if(cPacket->NumBytesAvailableToWrite() < 50)
			{
				SendToClient(pServerMgr, pClient, SMSG_PRELOADLIST, cPacket, FALSE, MESSAGE_GUARANTEED);
				cPacket->ResetWrite();
            cPacket->WriteByte((DBYTE)PRELOADTYPE_SOUND);
		}
	}

	SendToClient(pServerMgr, pClient, SMSG_PRELOADLIST, cPacket, FALSE, MESSAGE_GUARANTEED);
	cPacket->ResetWrite();

	// Mark the end and send away.
    cPacket->WriteByte((DBYTE)PRELOADTYPE_END);
	SendToClient(pServerMgr, pClient, SMSG_PRELOADLIST, cPacket, FALSE, MESSAGE_GUARANTEED);

    return DE_OK;
}


// ----------------------------------------------------------------------- //
// Interface functions.
// ----------------------------------------------------------------------- //

// A new connection came in: creates the client, tells it the protocol version and its ID, and starts
// its file transfer.
Client* sm_OnNewConnection(CServerMgr *pServerMgr, CBaseConn *id, BOOL bIsLocal)
{
    CPacketRef cPacket;
	Client *pClient;
	ClientPacketBuf *pBuf;
    FTInitStruct initStruct;
    HHASHITERATOR hIterator;
	UsedFile *pUsedFile;
    Model *pModel;
    DLink *pCur, *pListHead;
    D_WORD testID;
    DDWORD i, j, flags;
    BOOL bUnique;

    cPacket = packet_Get();

	// Clear the local flag if remote is forced.
    if(g_CV_ForceRemote)
		bIsLocal = FALSE;

	// Add the client to the internal structures.
	pClient = new Client;
    memset(pClient, 0, sizeof(Client));

    if(bIsLocal)
	{
		pClient->m_ClientFlags |= CFLAG_LOCAL;
		pServerMgr->m_InternalFlags |= SIFLAG_LOCAL;
	}

	pClient->m_Timer.SetUpdateRate(10.0f);
	pClient->m_ClientFlags |= CFLAG_SENDCOBJROTATION;
	pClient->m_State = CLIENT_WAITINGTOENTERWORLD;
	pClient->m_Name = (char*)dalloc(1);
	pClient->m_Name[0] = 0;
	pClient->m_AttachmentLink.m_pData = pClient;

    dl_TieOff(&pClient->m_Attachments);
	dl_InitList(&pClient->m_Events);

    for(i=0; i < 2; i++)
	{
        for(j=0; j < 2; j++)
		{
			pBuf = &pClient->m_PacketBufs[i][j];
            pBuf->m_pPacket = packet_Get();
            pBuf->m_PacketFlags = (i == 1) ? MESSAGE_GUARANTEED : 0;
            pBuf->m_fNagleTime = (j == 0) ? 5.0f : 15.0f;
		}
	}

	// Setup their file transfer.
	flags = 0;
    if(bIsLocal)
        flags = FTSFLAG_LOCAL;

	initStruct.m_OpenFn = sm_FTOpenFn;
	initStruct.m_CloseFn = sm_FTCloseFn;
	initStruct.m_CantOpenFileFn = sm_FTCantOpenFileFn;
	initStruct.m_pNetMgr = &pServerMgr->m_NetMgr;
	initStruct.m_ConnID = id;
	pClient->m_hFTServ = fts_Init(&initStruct, flags);
	fts_SetUserData1(pClient->m_hFTServ, pServerMgr);

	dl_AddHead(&pServerMgr->m_Clients, &pClient->m_Link, pClient);

	pClient->m_ObjInfos = (ObjInfo*)dalloc(sizeof(ObjInfo) * pServerMgr->m_nObjInfos);
	memset(pClient->m_ObjInfos, 0, sizeof(ObjInfo) * pServerMgr->m_nObjInfos);

	pClient->m_ConnectionID = id;
    pClient->m_pObject = NULL;
    pClient->m_VirtualID = (D_WORD)-1;
    pClient->m_Unk_24 = 35.0f;

	// Find a free ID.
	pClient->m_ClientID = 0;
    for(testID=0; testID < 30000; testID++)
	{
        bUnique = TRUE;

		pListHead = &pServerMgr->m_Clients.m_Head;
	for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
		{
            if(((Client*)pCur->m_pData)->m_ClientID == testID)
			{
                bUnique = FALSE;
				break;
			}
		}

        if(bUnique)
			break;
	}

	pClient->m_ClientID = testID;

    // Initialize the file ID info list.
	pClient->m_hFileIDTable = hs_CreateHashTable(500, HASH_2BYTENUMBER);

    dsi_PrintToConsole("New client, id %d, for a total of %d.", pClient->m_ClientID, pServerMgr->m_Clients.m_nElements);

	// Tell the server shell they're in.
    pServerMgr->m_ClassMgr.m_pServerShell->OnAddClient(pServerMgr->m_ClassMgr.m_pServerShell, (HCLIENT)pClient);

	// MUST BE FIRST.  Send them the protocol version.
	cPacket->ResetWrite();
    cPacket->WriteDWord((DDWORD)LT_NET_PROTOCOL_VERSION);
	SendToClient(pServerMgr, pClient, SMSG_NETPROTOCOLVERSION, cPacket, FALSE, MESSAGE_GUARANTEED);

	// Send them their ID.
	cPacket->ResetWrite();
	cPacket->WriteWord(pClient->m_ClientID);
    cPacket->WriteByte((DBYTE)bIsLocal);
	SendToClient(pServerMgr, pClient, SMSG_YOURID, cPacket, FALSE, MESSAGE_GUARANTEED);

	// Tell the file transfer about the files.
	hIterator = hs_GetFirstElement(pServerMgr->m_FileMgr.m_hFileTable);
    while(hIterator)
	{
        pUsedFile = (UsedFile*)hs_GetElementUserData(hs_GetNextElement(&hIterator));

		fts_AddFile(pClient->m_hFTServ, pUsedFile->GetFilename(), pUsedFile->m_FileSize, pUsedFile->m_FileID,
            (short)(pUsedFile->m_Flags | FFLAG_SENDWAIT));
	}
	fts_FlushAddedFiles(pClient->m_hFTServ);

    // Send them the packet compression tables.
    sm_SendCompressionTables(pServerMgr, pClient);

    // A local client shares the server's models (the client build hands them over).
    if(pClient->m_ClientFlags & CFLAG_LOCAL)
	{
		hIterator = hs_GetFirstElement(pServerMgr->m_hModelTable);
        while(hIterator)
		{
            pModel = (Model*)hs_GetElementUserData(hs_GetNextElement(&hIterator));
#ifndef DE_SERVER_COMPILE
            clienthack_InheritModel(pModel);
#endif
		}
	}

	// Now set them up to try to get into the world, after their file transfer has completed.
	sm_SetClientState(pServerMgr, pClient, CLIENT_WAITINGTOENTERWORLD);
    sm_DemoRecordClientEnter(pServerMgr, pClient);

	return pClient;
}


DStream* sm_FTOpenFn(struct FTServ_t *hServ, char *pFilename)
{
	CServerMgr *pServerMgr = (CServerMgr*)fts_GetUserData1(hServ);
	return sf_OpenFile(&pServerMgr->m_FileMgr, pFilename);
}


void sm_FTCloseFn(struct FTServ_t *hServ, DStream *pStream)
{
	CServerMgr *pServerMgr = (CServerMgr*)fts_GetUserData1(hServ);
    sf_CloseFile(&pServerMgr->m_FileMgr, pStream);
}


int sm_FTCantOpenFileFn(struct FTServ_t *hServ, char *pFilename)
{
    return 1;
}


// Sends the Huffman tables of the packet compression to the client in chunks (OURS: name).
void sm_SendCompressionTables(CServerMgr *pServerMgr, Client *pClient)
{
    CPacketRef cPacket;
    DDWORD i, iChunk, nChunks, fileLen, pos, sendSize;
    DStream *pStream;
    char buf[COMPRESSIONTABLE_CHUNKSIZE];

    cPacket = packet_Get();

    for(i=0; i < NUM_COMPRESSION_TABLES; i++)
    {
        if(pServerMgr->m_pCompressors[i] && pServerMgr->m_pCompressStreams[i])
        {
            pStream = pServerMgr->m_pCompressStreams[i];

            cPacket->ResetWrite();
            cPacket->WriteByte((DBYTE)COMPRESSIONTABLE_START);
            cPacket->WriteByte((DBYTE)i);
            SendToClient(pServerMgr, pClient, SMSG_COMPRESSIONTABLE, cPacket, FALSE, MESSAGE_GUARANTEED);

            fileLen = pStream->GetLen();
            pos = 0;
            nChunks = fileLen / COMPRESSIONTABLE_CHUNKSIZE + 1;
            pStream->SeekTo(0);

            for(iChunk=0; iChunk < nChunks; iChunk++)
            {
                sendSize = fileLen - pos;
                if(sendSize > COMPRESSIONTABLE_CHUNKSIZE)
                    sendSize = COMPRESSIONTABLE_CHUNKSIZE;

                pStream->Read(buf, sendSize);

                cPacket->ResetWrite();
                cPacket->WriteByte((DBYTE)COMPRESSIONTABLE_DATA);
                cPacket->WriteByte((DBYTE)i);
                cPacket->WriteRaw(buf, (D_WORD)sendSize);
                SendToClient(pServerMgr, pClient, SMSG_COMPRESSIONTABLE, cPacket, FALSE, MESSAGE_GUARANTEED);

                pos += sendSize;
            }

            cPacket->ResetWrite();
            cPacket->WriteByte((DBYTE)COMPRESSIONTABLE_END);
            cPacket->WriteByte((DBYTE)i);
            SendToClient(pServerMgr, pClient, SMSG_COMPRESSIONTABLE, cPacket, FALSE, MESSAGE_GUARANTEED);
        }
    }
}


void sm_OnBrokenConnection(CServerMgr *pServerMgr, CBaseConn *id)
{
    Client *pClient;

    pClient = sm_FindClient(pServerMgr, id);
    if(pClient)
	{
		sm_RemoveClient(pServerMgr, pClient);
	}
}


DRESULT sm_AttachClient(CServerMgr *pServerMgr, Client *pParent, Client *pChild)
{
    CPacketRef cPacket;

    if(pParent == pChild)
	{
        RETURN_ERROR(1, sm_AttachClient, DE_INVALIDPARAMS);
	}

    cPacket = packet_Get();

	sm_DetachClient(pServerMgr, pChild);

	pChild->m_pAttachmentParent = pParent;
	dl_Insert(&pParent->m_Attachments, &pChild->m_AttachmentLink);

	// Tell the client to use the new object ID.
    if(pParent->m_pObject)
	{
        cPacket->ResetWrite();
        cPacket->WriteType(pParent->m_pObject->m_ObjectID);
        SendToClient(pServerMgr, pChild, SMSG_CLIENTOBJECTID, cPacket, TRUE, MESSAGE_GUARANTEED);
	}

    return DE_OK;
}


// As in the binary: cPacket never gets a packet here (the writes go through a null packet).
DRESULT sm_DetachClient(CServerMgr *pServerMgr, Client *pClient)
{
	CPacketRef cPacket;

    if(pClient->m_pAttachmentParent)
	{
		dl_Remove(&pClient->m_AttachmentLink);
        pClient->m_pAttachmentParent = NULL;

		// Tell the client to use its normal object.
        if(pClient->m_pObject)
		{
			cPacket->ResetWrite();
			cPacket->WriteType(pClient->m_pObject->m_ObjectID);
			SendToClient(pServerMgr, pClient, SMSG_CLIENTOBJECTID, cPacket, TRUE, MESSAGE_GUARANTEED);
		}
	}

    return DE_OK;
}


DRESULT sm_DetachClientChildren(CServerMgr *pServerMgr, Client *pClient)
{
    DLink *pCur, *pNext;

	pCur = pClient->m_Attachments.m_pNext;
    while(pCur != &pClient->m_Attachments)
	{
		pNext = pCur->m_pNext;
		sm_DetachClient(pServerMgr, (Client*)pCur->m_pData);
		pCur = pNext;
	}

    return DE_OK;
}


void sm_RemoveClient(CServerMgr *pServerMgr, Client *pClient)
{
    DLink *pCur;
	CSoundTrack *pSoundTrack;
	ObjInfo *pInfo;

    dsi_PrintToConsole("Removing client, id %d, leaving %d.", pClient->m_ClientID, pServerMgr->m_Clients.m_nElements-1);

	// Undo all attachments.
	sm_DetachClient(pServerMgr, pClient);
	sm_DetachClientChildren(pServerMgr, pClient);

	// Remove the client reference in any sound tracks...
    for(pCur=pServerMgr->m_SoundTrackList.m_Head.m_pNext; pCur != &pServerMgr->m_SoundTrackList.m_Head;
		pCur=pCur->m_pNext)
	{
		pSoundTrack = (CSoundTrack*)pCur->m_pData;

		pInfo = &pClient->m_ObjInfos[GetLinkID(pSoundTrack->m_pIDLink)];
        if(!(pInfo->m_nSoundFlags & OBJINFOSOUNDF_CLIENTDONE))
		{
			pSoundTrack->Release(&pInfo->m_nSoundFlags);
		}
	}

    sm_DemoRecordClientExit(pServerMgr, pClient);

	// If they had a local connection, clear the server's local flag.
    if(pClient->m_ClientFlags & CFLAG_LOCAL)
	{
		pServerMgr->m_InternalFlags &= ~SIFLAG_LOCAL;
	}

	// Get them out of the world..
	sm_SetClientState(pServerMgr, pClient, CLIENT_CONNECTED);

	// Notify the shell.
    pServerMgr->m_ClassMgr.m_pServerShell->OnRemoveClient(pServerMgr->m_ClassMgr.m_pServerShell, (HCLIENT)pClient);

	// Remove the client.
	dl_RemoveAt(&pServerMgr->m_Clients, &pClient->m_Link);
	sm_FreeClient(pServerMgr, pClient);
}


// Frees up everything.
void sm_FreeClient(CServerMgr *pServerMgr, Client *pClient)
{
    DLink *pCur, *pNext;
    HHASHITERATOR hIterator;
    HHASHELEMENT hElement;

	fts_Term(pClient->m_hFTServ);

	pCur = pClient->m_Events.m_Head.m_pNext;
    while(pCur != &pClient->m_Events.m_Head)
	{
		pNext = pCur->m_pNext;
        ((CServerEvent*)pCur->m_pData)->DecrementRefCount();
		pCur = pNext;
	}

	dfree(pClient->m_ObjInfos);
	dfree(pClient->m_SentLists[0].m_ObjectIDs);
	dfree(pClient->m_SentLists[1].m_ObjectIDs);
	dfree(pClient->m_Name);

    // Free the file ID info structures...
	hIterator = hs_GetFirstElement(pClient->m_hFileIDTable);
    while(hIterator)
	{
        hElement = hs_GetNextElement(&hIterator);
        if(hElement)
		{
            sb_Free(&g_pServerMgr->m_FileIDInfoBank, hs_GetElementUserData(hElement));
		}
	}
	hs_DestroyHashTable(pClient->m_hFileIDTable);

	delete pClient;
}


BOOL sm_SetClientState(CServerMgr *pServerMgr, Client *pClient, int state)
{
    if(pClient->m_State == (DDWORD)state)
		return TRUE;

    if(state == CLIENT_INWORLD)
	{
        if(sm_CanClientEnterWorld(pServerMgr, pClient))
		{
			sm_ConnectClientToWorld(pServerMgr, pClient);
			return TRUE;
		}
		else
		{
			return FALSE;
		}
	}
	else
	{
		// If they're in the world, remove them from the world.
        if(pClient->m_State == CLIENT_INWORLD)
		{
			sm_GetClientOutOfWorld(pServerMgr, pClient);
		}
	}

	pClient->m_State = state;
	return TRUE;
}


BOOL sm_CanClientEnterWorld(CServerMgr *pServerMgr, Client *pClient)
{
    if(pServerMgr->m_State != SERV_RUNNINGWORLD)
		return FALSE;

    // Clients played back from a demo go right in.
    if(pClient->m_VirtualID != (D_WORD)-1)
        return TRUE;

    if(!(pClient->m_ClientFlags & CFLAG_GOT_HELLO))
		return FALSE;

    if(pClient->m_ClientFlags & CFLAG_LOCAL)
	{
		return TRUE;
	}
	else
	{
        if(pClient->m_ClientFlags & CFLAG_WANTALLFILES)
		{
			return (fts_GetNumNeededFiles(pClient->m_hFTServ) == 0) &&
				(fts_GetNumTotalFiles(pClient->m_hFTServ) == 0);
		}
		else
		{
			return fts_GetNumNeededFiles(pClient->m_hFTServ) == 0;
		}
	}
}


// Tells the client to load the world (and its console state), and gets it into the world if it's local.
DRESULT sm_ConnectClientToWorld(CServerMgr *pServerMgr, Client *pClient)
{
	CPacketRef cPacket;
    HHASHITERATOR hIterator;
    HHASHELEMENT hElement;
    DECommandVar *pCurVar;

    cPacket = packet_Get();

    if(pServerMgr->m_State == SERV_RUNNINGWORLD)
	{
		// Tell them to get rid of what they have.
		cPacket->ResetWrite();
		SendToClient(pServerMgr, pClient, SMSG_UNLOADWORLD, cPacket, FALSE, MESSAGE_GUARANTEED);

#ifdef DE_CLIENT_COMPILE
		// A local client inherits the server's world (AVP2 s_client.cpp; Client.exe 0x4718b stores it, Server.dll's
		// copy of this function has no such store).
		if(pClient->m_ClientFlags & CFLAG_LOCAL)
			g_pServerWorld = pServerMgr->m_pWorld;
#endif

		// Send the client the console state...
		hIterator = hs_GetFirstElement(pServerMgr->m_ConsoleState.m_VarHash);
        while(hIterator)
		{
            hElement = hs_GetNextElement(&hIterator);
            if(!hElement)
				continue;

            pCurVar = (DECommandVar*)hs_GetElementUserData(hElement);

			cPacket->ResetWrite();
			cPacket->WriteString(pCurVar->pVarName);
			cPacket->WriteString(pCurVar->pStringVal);
			SendToClient(pServerMgr, pClient, SMSG_CONSOLEVAR, cPacket, FALSE, MESSAGE_GUARANTEED);
		}

		cPacket->ResetWrite();
		cPacket->WriteFloat(pServerMgr->m_GameTime);
        cPacket->WriteWord((D_WORD)pServerMgr->m_pWorldFile->m_FileID);
		SendToClient(pServerMgr, pClient, SMSG_LOADWORLD, cPacket, FALSE, MESSAGE_GUARANTEED);

		// Alrighty.. wait till we get the acknowledgement back.
		// OURS: original Shogo transition and both surviving descendants set state before stage.
		pClient->m_State = CLIENT_PUTTINGINWORLD;
		pClient->m_PuttingIntoWorldStage = PUTTINGINTOWORLD_LOADINGWORLD;

		// Get them in right away if they're local.
        if(pClient->m_ClientFlags & CFLAG_LOCAL)
		{
			sm_UpdatePuttingInWorld(pServerMgr, pClient);
		}
	}

    return DE_OK;
}


void sm_GetClientOutOfWorld(CServerMgr *pServerMgr, Client *pClient)
{
    CPacketRef cPacket;

    cPacket = packet_Get();

    pServerMgr->m_ClassMgr.m_pServerShell->OnClientExitWorld(pServerMgr->m_ClassMgr.m_pServerShell, (HCLIENT)pClient);

    if(pClient->m_pObject)
	{
        pClient->m_pObject->sd->m_pClient = NULL;
	}

    pClient->m_pObject = NULL;

	// Send them an UNLOADWORLD packet.
		cPacket->ResetWrite();
		SendToClient(pServerMgr, pClient, SMSG_UNLOADWORLD, cPacket, FALSE, MESSAGE_GUARANTEED);

#ifndef DE_SERVER_COMPILE
    // If they're local, the local client removes its objects.
    if(pClient->m_ClientFlags & CFLAG_LOCAL)
		clienthack_UnloadWorld();
#endif
}


void sm_UpdateClientState(CServerMgr *pServerMgr, Client *pClient)
{
	// Try to put them in the world.
    if(pClient->m_State == CLIENT_WAITINGTOENTERWORLD)
	{
		sm_SetClientState(pServerMgr, pClient, CLIENT_INWORLD);
	}
    else if(pClient->m_State == CLIENT_PUTTINGINWORLD)
	{
		sm_UpdatePuttingInWorld(pServerMgr, pClient);
	}

	// Update any files they're transferring.
	sm_UpdateClientFileTransfer(pServerMgr, pClient);
}


void sm_UpdateClientFileTransfer(CServerMgr *pServerMgr, Client *pClient)
{
	fts_Update(pClient->m_hFTServ, pServerMgr->m_TrueFrameTime);
}


// Prints all the packet data into the packet.trc file.
void sm_TracePacket(CServerMgr *pServerMgr, CPacket *pPacket)
{
    DDWORD i;

    if(!g_CV_STracePackets)
		return;

    if(!pServerMgr->m_pTracePacketFile)
	{
		pServerMgr->m_pTracePacketFile = streamsim_Open("packet.trc", "wb");
        if(!pServerMgr->m_pTracePacketFile)
			return;
	}

    for(i=0; i < pPacket->m_DataLen; i++)
	{
        *pServerMgr->m_pTracePacketFile << pPacket->m_Data[i];
	}

    if(g_CV_DelimitPackets)
	{
		*pServerMgr->m_pTracePacketFile << '*' << 'E' << 'N' << 'D' << '*';
	}
}


// Feeds the packet to the measure (building Huffman statistics while MeasurePackets is on) and saves
// the table when MeasurePackets gets switched off.
inline void UpdateMeasure(PacketMeasure *pMeasure, CPacket *pPacket)
{
    if(g_CV_MeasurePackets && !pMeasure->IsMeasuring())
        pMeasure->StartMeasuring();

    if(pMeasure->IsMeasuring())
	{
        pMeasure->UpdatePacket(pPacket);

        if(!g_CV_MeasurePackets)
        {
            dsi_PrintToConsole("Saving compression tables in %s", pMeasure->m_pFilename);
            pMeasure->Save();
            pMeasure->EndMeasuring();
	}
    }
}


// Sends the packet and starts a new one if it doesn't have room for nRoomNeeded more bytes (always if
// nRoomNeeded is -1). Returns TRUE if it sent the packet. Guaranteed updates may go out compressed.
BOOL sm_FlushUpdate(UpdateInfo *pInfo, CPacket *pPacket, DBYTE packetID, int nRoomNeeded)
{
    DBYTE compressedID;
    BOOL bCompressed;
    DDWORD iMeasure;

    int room = nRoomNeeded;
    if(room != -1 && pPacket->NumBytesAvailableToWrite() >= room)
        return FALSE;

    bCompressed = FALSE;
    if(packetID == SMSG_UPDATE)
    {
        iMeasure = 0;
        compressedID = SMSG_COMPRESSEDUPDATE;
        if(pInfo->m_pServerMgr->m_pCompressors[0] && !(pInfo->m_pClient->m_ClientFlags & CFLAG_LOCAL) && g_CV_SCompressPackets)
        {
            if(pc_CompressPacket(pInfo->m_pServerMgr->m_pCompressors[0], pPacket))
                bCompressed = TRUE;
        }
    }
    else
    {
        iMeasure = 1;
        compressedID = SMSG_COMPRESSEDUNGUARANTEEDUPDATE;
    }

    UpdateMeasure(pInfo->m_pMeasures[iMeasure], pPacket);
		sm_TracePacket(pInfo->m_pServerMgr, pPacket);

    SendToClient(pInfo->m_pServerMgr, pInfo->m_pClient, bCompressed ? compressedID : packetID, pPacket, FALSE,
        MESSAGE_GUARANTEED);

    pPacket->ResetWrite();
    pPacket->WriteByte((DBYTE)0);
    pInfo->m_nPacketsSent++;
    return TRUE;
}


// Should the clients be told about this object (now)?
inline BOOL ShouldSendToClients(DObject *pObj)
{
    // Invisible objects aren't sent, and a normal object only if it has a special effect message.
    if(!(pObj->m_Flags & FLAG_FORCECLIENTUPDATE))
    {
        if(!(pObj->m_Flags & FLAG_VISIBLE) || (pObj->m_ObjectType == OT_NORMAL && !pObj->sd->m_SFXMsg))
            return FALSE;
    }

    if(!(pObj->m_InternalFlags & IFLAG_INWORLD))
        return FALSE;

    // Not if this visit already added it.
    return pObj->m_WTFrameCode != g_pCurVisitRequest->m_VisitCode;
}


// OURS: Shogo Mac WriteUnguaranteedInfo calls ToModel. Body and location inferred.
inline ModelInstance *ToModel(DObject *pObj) { return (ModelInstance*)pObj; }

// Writes the position, rotation and animation of an object that sends them unguaranteed.
inline void WriteUnguaranteedInfo(UpdateInfo *pInfo, DObject *pObj, ObjInfo *pObjInfo)
	{
    D_WORD netFlags, flags;
    DBYTE animInfo;
    AnimTracker *pTracker;

	netFlags = pObj->sd->m_NetFlags;
    if(!(netFlags & (NETFLAG_ANIMUNGUARANTEED | NETFLAG_POSUNGUARANTEED | NETFLAG_ROTUNGUARANTEED)))
        return;

    flags = 0;
    if(netFlags & NETFLAG_POSUNGUARANTEED)
        flags |= UUF_POS;

    if(netFlags & NETFLAG_ROTUNGUARANTEED)
    {
        if(pObj->m_Flags & FLAG_YROTATION)
            flags |= UUF_YROTATION;
        else
            flags |= UUF_ROT;
    }

    if(netFlags & NETFLAG_ANIMUNGUARANTEED)
        flags |= UUF_ANIMINFO;

    sm_FlushUpdate(pInfo, pInfo->m_cUnguaranteed, SMSG_UNGUARANTEEDUPDATE, 17);

    pInfo->m_cUnguaranteed->WriteWord((D_WORD)(pObj->m_ObjectID | flags));

    if(flags & UUF_POS)
        ic_WriteCompressWorldPosition(pInfo->m_cUnguaranteed, &pObj->m_Pos, pInfo->m_pServerMgr->m_pWorld);

    if(flags & UUF_YROTATION)
        ic_WriteYRotation(pInfo->m_cUnguaranteed, &pObj->m_Rotation);
    else if(flags & UUF_ROT)
        ic_WriteCompressRotation(pInfo->m_cUnguaranteed, &pObj->m_Rotation);

    if(flags & UUF_ANIMINFO)
    {
        pTracker = &ToModel(pObj)->m_AnimTracker;

        animInfo = (DBYTE)(pTracker->m_pCurAnim - pTracker->m_pModel->m_Anims);
        if(pTracker->m_Flags & AT_LOOPING)
            animInfo |= 0x80;

        pInfo->m_cUnguaranteed->WriteByte(animInfo);
    }
}


// Sends the object's change info (once per update).
inline void sm_AddObjectChangeInfo(UpdateInfo *pInfo, DObject *pObj, ObjInfo *pObjInfo)
{
    D_WORD *pNewIDs;
    D_WORD size;
    Attachment *pAttachment;

    // Check if we already sent this.
    if(pObjInfo->m_ChangeFlags & CF_SENTINFO)
        return;

    // Add it to the sent list.
    if(g_pCurSentList->m_nObjectIDs >= g_pCurSentList->m_AllocatedSize)
    {
        pNewIDs = (D_WORD*)dalloc(sizeof(D_WORD) * (g_pCurSentList->m_AllocatedSize + 200));
        memcpy(pNewIDs, g_pCurSentList->m_ObjectIDs, sizeof(D_WORD) * g_pCurSentList->m_nObjectIDs);
		dfree(g_pCurSentList->m_ObjectIDs);
		g_pCurSentList->m_ObjectIDs = pNewIDs;
		g_pCurSentList->m_AllocatedSize += 200;
	}

    g_pCurSentList->m_ObjectIDs[g_pCurSentList->m_nObjectIDs] = pObj->m_ObjectID;
	g_pCurSentList->m_nObjectIDs++;

    // Make sure the update packet has room for it.
    size = 100;
    if((pObjInfo->m_ChangeFlags & CF_NEWOBJECT) && pObj->sd->m_SFXMsg)
        size = (D_WORD)(pObj->sd->m_SFXMsg->m_DataLen + 100);

    if(pObjInfo->m_ChangeFlags & CF_ATTACHMENTS)
    {
        for(pAttachment=pObj->m_Attachments; pAttachment; pAttachment=pAttachment->m_pNext)
            size += 25;
    }

	sm_FlushUpdate(pInfo, pInfo->m_cPacket, SMSG_UPDATE, size);
    FillPacketFromInfo(pInfo->m_pServerMgr, pInfo->m_pClient, pObj, pObjInfo, pInfo->m_cPacket);
    WriteUnguaranteedInfo(pInfo, pObj, pObjInfo);

		// Clear 'em.
		pObjInfo->m_ChangeFlags = CF_SENTINFO;
}


// The PVS visit's object callback: sends the object and the objects attached to it.
void VisibleObjectCallback(DObject *pObj, void *pUser)
{
    UpdateInfo *pInfo;
    Attachment *pAttachment;
    DObject *pAttachedObj;

    pInfo = (UpdateInfo*)pUser;

    sm_AddObjectChangeInfo(pInfo, pObj, &pInfo->m_pClient->m_ObjInfos[pObj->m_ObjectID]);

    for(pAttachment=pObj->m_Attachments; pAttachment; pAttachment=pAttachment->m_pNext)
	{
		pAttachedObj = sm_FindObject(pInfo->m_pServerMgr, pAttachment->m_nChildID);
        if(pAttachedObj && ShouldSendToClients(pAttachedObj))
        {
		sm_AddObjectChangeInfo(pInfo, pAttachedObj, &pInfo->m_pClient->m_ObjInfos[pAttachedObj->m_ObjectID]);
        }
	}
}


// Mark the end of the update info.
void WriteEndUpdateInfo(CServerMgr *pServerMgr, Client *pClient, CPacket *pPacket)
{
    pPacket->WriteWord((D_WORD)ID_TIMESTAMP);
		pPacket->WriteFloat(pServerMgr->m_GameTime);
}


// Moves the naggled packets the client has waiting into the update packets.
void sm_ProcessNagledPackets(CServerMgr *pServerMgr, UpdateInfo *pInfo, Client *pClient)
{
    DDWORD i, j;
	CPacket *pDest;
	ClientPacketBuf *pBuf;

    for(i=0; i < 2; i++)
	{
		pDest = pInfo->m_cGroups[i];
        for(j=0; j < 2; j++)
		{
			pBuf = &pClient->m_PacketBufs[i][j];
            if(pBuf->m_pPacket->NumBytesWritten() > 0)
			{
                if(pBuf->m_pPacket->NumBytesWritten() < pDest->NumBytesToWrite())
				{
                    pDest->WriteRaw(&pBuf->m_pPacket->GetData()[1], (D_WORD)(pBuf->m_pPacket->NumBytesWritten()));
				}
				else
				{
                    SendToClient(pServerMgr, pClient, SMSG_PACKETGROUP, pBuf->m_pPacket, TRUE, pBuf->m_PacketFlags);
				}

				pBuf->m_pPacket->ResetWrite();
			}
		}

        pDest->WriteByte((DBYTE)0);
	}
}


// Tells the client to remove the objects it was sent last frame but isn't being sent now (and resets
// what it needs to be told if they come back).
void WriteObjectRemoves(UpdateInfo *pInfo, SentList_t *pPrevList)
{
    DDWORD counter, nRemoves;
    DRecord *pRecord;
    D_WORD *pCurID;
	CSoundTrack *pSoundTrack;

	nRemoves = 0;
	counter = pPrevList->m_nObjectIDs;
	pCurID = pPrevList->m_ObjectIDs;
    while(counter--)
	{
        if(!(pInfo->m_pClient->m_ObjInfos[*pCurID].m_ChangeFlags & CF_SENTINFO))
		{
			// Start a new update packet if this one is full.
            if(sm_FlushUpdate(pInfo, pInfo->m_cPacket, SMSG_UPDATE, 16))
				nRemoves = 0;

			// Write the object removes header if necessary.
            if(nRemoves == 0)
			{
                pInfo->m_cPacket->WriteByte((DBYTE)0);
                pInfo->m_cPacket->WriteByte((DBYTE)UPDATESUB_OBJECTREMOVES);
			}

			pInfo->m_cPacket->WriteWord(*pCurID);
			++nRemoves;

			// Find this record...
			pRecord = sm_FindRecord(pInfo->m_pServerMgr, *pCurID);
			if(pRecord && pRecord->m_pRecordData)
			{
                if(pRecord->m_nRecordType == RECORDTYPE_LTOBJECT)
				{
					pInfo->m_pClient->m_ObjInfos[*pCurID].m_ChangeFlags =
                        (D_WORD)sm_GetNewObjectChangeFlags(pInfo->m_pServerMgr, (DObject*)pRecord->m_pRecordData);
				}
				else
				{
					pSoundTrack = (CSoundTrack*)pRecord->m_pRecordData;

					// If the client hasn't already told us the sound is done, then remove the reference...
                    if(!(pInfo->m_pClient->m_ObjInfos[*pCurID].m_nSoundFlags & OBJINFOSOUNDF_CLIENTDONE))
					{
						pSoundTrack->Release(&pInfo->m_pClient->m_ObjInfos[*pCurID].m_nSoundFlags);
					}

					pInfo->m_pClient->m_ObjInfos[*pCurID].m_ChangeFlags = CF_NEWOBJECT | CF_POSITION;
				}
			}
		}

		++pCurID;
	}
}


// The BSP leaf's node containing the point (world.h inline).
inline FastNode_t* FindPointInTree(Node_t *pRoot, DVector *pPoint)
{
    FastNode_t *pRet;
    float dot;

    pRet = NULL;
    while(1)
	{
        if(pRoot->m_Flags & (NF_IN | NF_OUT))
            return pRet;

        if(pRoot->m_pFastNode)
            pRet = pRoot->m_pFastNode;

        dot = DIST_TO_PLANE(*pPoint, *pRoot->m_pPlane);
        pRoot = pRoot->m_Sides[dot >= -0.0001f];
	}
}


// Is the client's connection backed up?
inline BOOL IsClientInTrouble(Client *pClient)
{
    CBaseConn *pConn;

    pConn = pClient->m_ConnectionID;
    if(pConn)
	{
        if(pConn->m_SentQueue.GetSize() > (DDWORD)g_CV_ConnTroubleCount ||
            pConn->m_SendQueue.GetSize() > (DDWORD)g_CV_ConnTroubleCount ||
            (g_CV_SendBandwidth && pConn->m_SendBPS.GetRate() > g_CV_SendBandwidth) ||
            pConn->IsInTrouble())
		{
            return TRUE;
		}
	}

    return FALSE;
}


static void AddVisibleObjects(FastNode_t *pNode, DObject** &pObjects, int &nObjects);
static void sm_SendSoundTracks(UpdateInfo *pInfo, CPacket *pPacket);

// Sends the client everything it needs to see this frame.
void sm_UpdateClientInWorld(CServerMgr *pServerMgr, Client *pClient)
{
	UpdateInfo updateInfo;
    Counter cnt;
    VisitPVSRequest request;
    static PacketMeasure s_GMeasure("Net_G.tbl");
    static PacketMeasure s_UGMeasure("Net_UG.tbl");
	ForceUpdate forceUpdate;
	HOBJECT aObjects[MAX_FORCEUPDATE_OBJECTS];
    FastNode_t *pViewNode;
    SentList_t *pPrevList, *pCurList;
    DObject *pClientObj, *pObj;
    DLink *pCur, *pNext;
	CServerEvent *pEvent;
	ObjInfo *pObjInfo;
    DDWORD i;

	// If the client's queue is backed up, wait until it's ok.
    if(IsClientInTrouble(pClient))
		return;

	// If they're not in the world, they don't need to be updated...
    if(pClient->m_State != CLIENT_INWORLD)
		return;

    if(!(pClient->m_ClientFlags & (CFLAG_LOCAL | CFLAG_FORCENEXTUPDATE)))
	{
        if(!pClient->m_Timer.Update())
			return;
	}

	pClient->m_ClientFlags &= ~CFLAG_FORCENEXTUPDATE;

	// Init the update info.
	updateInfo.m_pServerMgr = pServerMgr;
	updateInfo.m_pClient = pClient;
    updateInfo.m_cGroups[1] = updateInfo.m_cPacket = packet_Get();
    updateInfo.m_cGroups[0] = updateInfo.m_cUnguaranteed = packet_Get();
	updateInfo.m_nPacketsSent = 0;
    updateInfo.m_pMeasures[0] = &s_GMeasure;
    updateInfo.m_pMeasures[1] = &s_UGMeasure;

    if(!pServerMgr->m_pWorld)
        return;

	// Move the naggled packets the client has waiting into the update packets.
    sm_ProcessNagledPackets(pServerMgr, &updateInfo, pClient);

    pViewNode = FindPointInTree(pServerMgr->m_pWorld->m_pWorldBsp->m_RootNode, &pClient->m_ViewPos);

    cnt_StartCounter(&cnt);

	pPrevList = &pClient->m_SentLists[pClient->m_iPrevSentList];
	pCurList = &pClient->m_SentLists[!pClient->m_iPrevSentList];
	g_pCurSentList = pCurList;

	// Clear the CF_SENTINFO flag on all the objects we sent info on earlier.
    for(i=0; i < pPrevList->m_nObjectIDs; i++)
	{
		pClient->m_ObjInfos[pPrevList->m_ObjectIDs[i]].m_ChangeFlags &= ~CF_SENTINFO;
	}

	// Build the new SentInfo list.
	pCurList->m_nObjectIDs = 0;

    // Send everything they can see.
    if(pViewNode)
    {
        request.m_pViewNode = pViewNode;
        request.m_AddObjects = AddVisibleObjects;
        request.m_ObjectCallback = VisibleObjectCallback;
	request.m_pUserData = &updateInfo;
        sm_IterateVisList(pServerMgr, &request);
    }

	// The client's object, the sky objects and the objects the shell wants are always updated.
	forceUpdate.m_Objects = aObjects;
	forceUpdate.m_nObjects = 0;

    if(pClient->m_pAttachmentParent)
        pClientObj = pClient->m_pAttachmentParent->m_pObject;
	else
        pClientObj = pClient->m_pObject;

    if(pClientObj)
	{
        forceUpdate.m_Objects[forceUpdate.m_nObjects] = (HOBJECT)pClientObj;
		forceUpdate.m_nObjects++;
	}

	for(i=0; i < MAX_SKYOBJECTS; i++)
	{
        if(pServerMgr->m_SkyObjects[i] != INVALID_OBJECTID)
		{
            pObj = sm_FindObject(pServerMgr, pServerMgr->m_SkyObjects[i]);
            if(pObj)
			{
                forceUpdate.m_Objects[forceUpdate.m_nObjects] = (HOBJECT)pObj;
				forceUpdate.m_nObjects++;
			}
		}
	}

    if(pClientObj)
    {
        pClientObj->sd->m_pClass->m_EngineMessageFn(pClientObj->sd->m_pObject, MID_GETFORCEUPDATEOBJECTS,
            &forceUpdate, 0.0f);
    }

    for(i=0; i < forceUpdate.m_nObjects; i++)
	{
        pObj = (DObject*)forceUpdate.m_Objects[i];
        if(!pObj)
			continue;

        pObjInfo = &pClient->m_ObjInfos[pObj->m_ObjectID];
        if(!(pObjInfo->m_ChangeFlags & CF_SENTINFO))
            sm_AddObjectChangeInfo(&updateInfo, pObj, pObjInfo);
	}

	// Add all the event subpackets.
	pCur = pClient->m_Events.m_Head.m_pNext;
    while(pCur != &pClient->m_Events.m_Head)
	{
		pNext = pCur->m_pNext;
		pEvent = (CServerEvent*)pCur->m_pData;

		sm_FlushUpdate(&updateInfo, updateInfo.m_cPacket, SMSG_UPDATE, 35);
		WriteEventToPacket(pServerMgr, pEvent, pClient, updateInfo.m_cPacket);

		dl_RemoveAt(&pClient->m_Events, pCur);
		pEvent->DecrementRefCount();

		pCur = pNext;
	}

	// Send sound tracking data.
	sm_SendSoundTracks(&updateInfo, updateInfo.m_cPacket);

	// Write the list of objects to remove (objects we didn't send info on).
    sm_FlushUpdate(&updateInfo, updateInfo.m_cPacket, SMSG_UPDATE, 16);
	WriteObjectRemoves(&updateInfo, pPrevList);

	// Mark the end of the update info.
    WriteEndUpdateInfo(pServerMgr, pClient, updateInfo.m_cUnguaranteed);

    updateInfo.m_cPacket->m_ErrorFlags |= PACKETFLAG_UPDATE;
    updateInfo.m_cUnguaranteed->m_ErrorFlags |= PACKETFLAG_UNGUARANTEED;

	// Send them..
    if(updateInfo.m_cPacket->NumBytesWritten() > 1)
		sm_FlushUpdate(&updateInfo, updateInfo.m_cPacket, SMSG_UPDATE, -1);

	sm_FlushUpdate(&updateInfo, updateInfo.m_cUnguaranteed, SMSG_UNGUARANTEEDUPDATE, -1);

	pClient->m_iPrevSentList = !pClient->m_iPrevSentList;

	// Send the sky definition if need be.
    if(pClient->m_ClientFlags & CFLAG_SENDSKYDEF)
	{
		pClient->m_ClientFlags &= ~CFLAG_SENDSKYDEF;
		sm_TellClientAboutSky(pServerMgr, pClient);
	}
}


// The PVS visit's node callback: collects the node's objects the client should be sent.
static void AddVisibleObjects(FastNode_t *pNode, DObject** &pObjects, int &nObjects)
	{
    DLink *pCur;
    DObject *pObj;

    for(pCur=pNode->m_Objects.m_pNext; pCur != &pNode->m_Objects; pCur=pCur->m_pNext)
    {
        pObj = (DObject*)pCur->m_pData;

        // The client objects come after the server objects.
        if(!pObj->sd)
            return;

        if(ShouldSendToClients(pObj))
        {
            pObjects[nObjects] = pObj;
            nObjects++;
        }
	}
}


static void sm_SendSoundTracks(UpdateInfo *pInfo, CPacket *pPacket)
{
    DLink *pCur;
	CSoundTrack *pSoundTrack;
	ObjInfo *pObjInfo;
	float fMaxDistSqr;
    D_WORD *pNewIDs;

    for(pCur=pInfo->m_pServerMgr->m_SoundTrackList.m_Head.m_pNext; pCur != &pInfo->m_pServerMgr->m_SoundTrackList.m_Head;
		pCur=pCur->m_pNext)
	{
		pSoundTrack = (CSoundTrack*)pCur->m_pData;

			// Check if the sound was removed.
        if(pSoundTrack->GetRemove())
				continue;

			// Check if the sound is done...
        if(pSoundTrack->m_pSoundData && pSoundTrack->GetTimeLeft() <= 0.0f)
				continue;

			// Check if the sound is within 2x its outer radius from the client or the viewer pos...
        if(pSoundTrack->m_dwFlags & (PLAYSOUND_3D | PLAYSOUND_AMBIENT))
			{
            fMaxDistSqr = pSoundTrack->m_fOuterRadius * pSoundTrack->m_fOuterRadius * 4.0f;
            if(VEC_DISTSQR(pSoundTrack->m_vPosition, pInfo->m_pClient->m_pObject->m_Pos) >= fMaxDistSqr &&
                VEC_DISTSQR(pSoundTrack->m_vPosition, pInfo->m_pClient->m_ViewPos) >= fMaxDistSqr)
				{
					continue;
			}
		}

		sm_FlushUpdate(pInfo, pPacket, SMSG_UPDATE, 45);

		pObjInfo = &pInfo->m_pClient->m_ObjInfos[GetLinkID(pSoundTrack->m_pIDLink)];

        if(g_pCurSentList->m_nObjectIDs >= g_pCurSentList->m_AllocatedSize)
		{
            pNewIDs = (D_WORD*)dalloc(sizeof(D_WORD) * (g_pCurSentList->m_AllocatedSize + 200));
            memcpy(pNewIDs, g_pCurSentList->m_ObjectIDs, sizeof(D_WORD) * g_pCurSentList->m_nObjectIDs);
			dfree(g_pCurSentList->m_ObjectIDs);
			g_pCurSentList->m_ObjectIDs = pNewIDs;
			g_pCurSentList->m_AllocatedSize += 200;
		}

        g_pCurSentList->m_ObjectIDs[g_pCurSentList->m_nObjectIDs] = (D_WORD)GetLinkID(pSoundTrack->m_pIDLink);
		g_pCurSentList->m_nObjectIDs++;

		// If the client already told us the sound is done, then don't send it again...
        if(pObjInfo->m_ChangeFlags && !(pObjInfo->m_nSoundFlags & OBJINFOSOUNDF_CLIENTDONE))
		{
			FillSoundTrackPacketFromInfo(pInfo->m_pServerMgr, pSoundTrack, pObjInfo, pInfo->m_pClient, pPacket);
		}

		// Clear 'em.
		pObjInfo->m_ChangeFlags = CF_SENTINFO;
	}
}


Client* sm_FindClient(CServerMgr *pServerMgr, CBaseConn *connID)
{
    DLink *pCur;
    // OURS: Keep the list sentinel explicit across the client scan.
    DLink *pHead;
	Client *pClient;

    pHead = &pServerMgr->m_Clients.m_Head;
    for(pCur=pHead->m_pNext; pCur != pHead; pCur=pCur->m_pNext)
	{
		pClient = (Client*)pCur->m_pData;
        if(pClient->m_ConnectionID == connID)
			return pClient;
	}

    return NULL;
}


// The client created for a recorded client ID by demo playback (OURS: name).
Client* sm_FindClientByVirtualID(CServerMgr *pServerMgr, D_WORD id)
{
    DLink *pCur;
    // OURS: Keep the list sentinel explicit across the client scan.
    DLink *pHead;
    Client *pClient;

    pHead = &pServerMgr->m_Clients.m_Head;
    for(pCur=pHead->m_pNext; pCur != pHead; pCur=pCur->m_pNext)
	{
		pClient = (Client*)pCur->m_pData;
        if(pClient->m_VirtualID == id)
            return pClient;
    }

    return NULL;
}


void sm_SetSendSkyDef(CServerMgr *pServerMgr)
{
    DLink *pCur;

    for(pCur=pServerMgr->m_Clients.m_Head.m_pNext; pCur != &pServerMgr->m_Clients.m_Head; pCur=pCur->m_pNext)
	{
		((Client*)pCur->m_pData)->m_ClientFlags |= CFLAG_SENDSKYDEF;
	}
}


void sm_TellClientAboutSky(CServerMgr *pServerMgr, Client *pClient)
{
    CPacketRef cPacket;
    DDWORD i;

    cPacket = packet_Get();

    cPacket->WriteRaw(&pServerMgr->m_SkyDef, sizeof(pServerMgr->m_SkyDef));
    cPacket->WriteWord((D_WORD)MAX_SKYOBJECTS);
	for(i=0; i < MAX_SKYOBJECTS; i++)
	{
        cPacket->WriteWord(pServerMgr->m_SkyObjects[i]);
	}

    SendToClient(pServerMgr, pClient, SMSG_SKYDEF, cPacket, FALSE, MESSAGE_GUARANTEED);
}


DRESULT sm_RemoveObjectFromSky(CServerMgr *pServerMgr, DObject *pObject)
{
    DDWORD i;

    if(~pObject->m_InternalFlags & IFLAG_INSKY)
        return DE_OK;

		pObject->m_InternalFlags &= ~IFLAG_INSKY;
		sm_SetSendSkyDef(pServerMgr);

	for(i=0; i < MAX_SKYOBJECTS; i++)
	{
        if(g_pServerMgr->m_SkyObjects[i] == pObject->m_ObjectID)
			{
				pServerMgr->m_SkyObjects[i] = INVALID_OBJECTID;
				sm_SetSendSkyDef(g_pServerMgr);
            return DE_OK;
        }
    }

    return DE_OK;
}


FileIDInfo* sm_GetClientFileIDInfo(Client *pClient, D_WORD wFileID)
{
    HHASHELEMENT hElement;
	FileIDInfo *pFileIDInfo;

	hElement = hs_FindElement(pClient->m_hFileIDTable, &wFileID, 2);
    if(hElement)
	{
		pFileIDInfo = (FileIDInfo*)hs_GetElementUserData(hElement);
        if(pFileIDInfo)
			return pFileIDInfo;
	}

    pFileIDInfo = (FileIDInfo*)sb_Allocate_z(&g_pServerMgr->m_FileIDInfoBank);
    if(!pFileIDInfo)
        return NULL;

	pFileIDInfo->m_nChangeFlags = FILEIDINFOF_SOUNDPLAYSOUNDFLAGS | FILEIDINFOF_SOUNDPRIORITY | FILEIDINFOF_RADIUS;

	hElement = hs_AddElement(pClient->m_hFileIDTable, &wFileID, 2);
    if(!hElement)
	{
		dfree(pFileIDInfo);
        return NULL;
	}

	hs_SetElementUserData(hElement, pFileIDInfo);
	return pFileIDInfo;
}
