// ServerMgr.cpp -- the server manager (C:\proj\DE\MiniServ\ServerMgr.cpp), staging reconstruction.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project, seed pass "managers"; NOT original source.
// Original file: C:\proj\DE\MiniServ\ServerMgr.cpp (Shogo 2.2 debug server.dll source path; Blood II
//   2.1 attribution by link order). Functions appear in their Blood II 2.1 order; functions of the TU
//   that are not reconstructed yet are listed as comments at their place (RVA, size, identification).
// Seeds (all later generations, names/structure are hypotheses unless noted):
//   AVP2-Reconstructed src/server/servermgr.cpp (LT2.2 lithtech.exe, byte-matched under VC6) --
//     primary: same explicit-CServerMgr* signatures, same member order, same function order;
//   Jupiter runtime/server/src/servermgr.cpp (CREATED November 8 1996) -- the server-app functions
//     (GetNumClients, GetPlayerName, GetPlayerInfo, BootPlayer, InternalGetPlayerName) that AVP2 lacks;
//   Sudden Attack/Johnson servermgr.cpp -- identical to Jupiter for these functions (corroboration).
// Back-evolution to LT1 (each step forced by the Blood II 2.1 code; see docs/seed_pass/managers.md):
//   DLink/DList instead of LTLink/LTList, DRESULT, no LT_MEM_TRACK_ALLOC; ObjInfo without send times;
//   no SetupGlobals() in Jupiter places where 2.1 has none and an extra one where it has one;
//   sm_FinishUpdateFrame / sm_UpdateClientsInWorld without the LT2 change-list / packet-count resets;
//   RemoveSounds without the m_wChangeFlags test; CSoundData touched flag is bit 0 of m_dwFlags;
//   AddResources also loads the server binaries (AVP2/Jupiter split it into LoadBinaries).
// Ours: comments, local names, CSoundTrack::Term's name.

#define __SERVERMGR_LOCAL_DRIVER_API__ // Native Listen/GetLocalDriver definitions in this TU.
#define __SERVERMGR_IMPL__          // OURS: servermgr_lt1.h's declarations of this TU's own methods (see there)
#include "servermgr_lt1.h"

// Globals defined by this unit (Shogo Linux server.dll: static initializer keyed to g_pServerMgr follows
// CServerMgr::SetupPacket; Blood II Server.dll .bss 0x4f5c0/0x4f5c4 after g_DLinkBank). g_ObjectMemory
// (0x4f588) placement in this unit is OURS (Linux neighbours g_DLinkBank; owner not proven).
CServerMgr *g_pServerMgr;
CClassMgr *g_pClassMgr;
DDWORD g_ObjectMemory;


// ----------------------------------------------------------------------- //
// Globals.
// ----------------------------------------------------------------------- //

// The server's DLink bank. Jupiter: '#ifdef DE_SERVER_COMPILE ObjectBank<LTLink> g_DLinkBank; #endif'
// here, and 'ObjectBank<LTLink> g_DLinkBank(64, 1024);' in clientmgr.cpp. Blood II 2.1 shows exactly
// that split: Server.dll defines it in this TU (default ctor sb_Init(&m_Bank, 12, 32), dtor
// sb_Term2(&m_Bank, 1): 0x25d3a..0x25d70), while Client.exe has no definition here and initialises
// its bank with sb_Init2(&m_Bank, 12, 64, 1024) in the ClientMgr.cpp TU (0xdf60..0xdfaf).
// => Server.dll is built with DE_SERVER_COMPILE (Jupiter's macro name; the LT1 name is a hypothesis).
#ifdef DE_SERVER_COMPILE
ObjectBank<DLink> g_DLinkBank;
#endif


// ----------------------------------------------------------------------- //
// IDs.
// ----------------------------------------------------------------------- //

// Native Client55120/105 and Server25cdc/94; shared server event bank lifecycle.
// AVP2 serverevent.cpp algorithm back-evolved to native LT1 list/bank fields.
// Exact original definition/header placement unknown; ServerMgr consumed view is used.
void CServerEvent::DecrementRefCount()
{
    DLink *pCur, *pNext;
    ClientStructNode *pNode;

    --m_RefCount;
    if(m_RefCount == 0)
    {
        pCur = m_ClientStructNodeList.m_Head.m_pNext;
        while(pCur != &m_ClientStructNodeList.m_Head)
        {
            pNext = pCur->m_pNext;
            pNode = (ClientStructNode *)pCur->m_pData;
            sb_Free(&g_pServerMgr->m_ClientStructNodeBank, pNode);
            pCur = pNext;
        }

        dl_InitList(&m_ClientStructNodeList);
        sb_Free(&g_pServerMgr->m_ServerEventBank, this);
    }
}

// Allocates a new ID for the object.
DRESULT sm_AllocateID(CServerMgr *pServerMgr, DLink **ppIDLink, WORD objectID)
{
    DLink *pListHead, *pCur;
	ObjInfo *pInfo;
    DRESULT dResult;
    BOOL bFoundOne;

    if(objectID == INVALID_OBJECTID)
	{
		// Look for an unblocked ID.
        bFoundOne = FALSE;

		pListHead = &pServerMgr->m_FreeIDs;
			for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=(*pCur).m_pNext)
		{
			*ppIDLink = pCur;

            if(!(GetLinkID(*ppIDLink) & IDFLAG_BLOCKEDID))
            {
                bFoundOne = TRUE;
                break;
            }
		}

		// If if didn't find one, create a new object
        if(!bFoundOne)
        {
            if((dResult = sm_CreateNewID(pServerMgr, ppIDLink)) != DE_OK)
			return dResult;
        }
	}
	else
	{
		// If objects up to this ID haven't been created yet, generate them.
        while(objectID >= pServerMgr->m_nAllocatedIDs)
		{
            if((dResult = sm_CreateNewID(pServerMgr, ppIDLink)) != DE_OK)
				return dResult;
		}

		*ppIDLink = sm_FindInFreeList(pServerMgr, objectID);
        if(!*ppIDLink)
		{
            RETURN_ERROR(1, sm_AllocateID, DE_ERROR);
		}
	}

	// Unblock the ID.
	SetLinkID(*ppIDLink, GetLinkID(*ppIDLink) & ~IDFLAG_BLOCKEDID);

	// Take it out of the free list and put it in the allocated list.
	dl_Remove(*ppIDLink);
	dl_Insert(&pServerMgr->m_IDs, *ppIDLink);

	// Resize the update infos if necessary.
    if(pServerMgr->m_nAllocatedIDs > pServerMgr->m_nObjInfos)
		pServerMgr->ResizeUpdateInfos(pServerMgr->m_nAllocatedIDs);

	// Clear its object info flags.
	pListHead = &pServerMgr->m_Clients.m_Head;
			for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=(*pCur).m_pNext)
	{
		pInfo = &((Client*)pCur->m_pData)->m_ObjInfos[GetLinkID(*ppIDLink)];
		pInfo->m_ChangeFlags = 0;
		pInfo->m_nSoundFlags = 0;
	}

    return DE_OK;
}


void sm_FreeID(CServerMgr *pServerMgr, DLink *pIDLink)
{
	// Remove from its current list.
	dl_Remove(pIDLink);

	// Put it in the free list.
	dl_Insert(&pServerMgr->m_FreeIDs, pIDLink);
}


// ----------------------------------------------------------------------- //
// Init/term.
// ----------------------------------------------------------------------- //

// Compression tables loaded at startup (Server.dll 0x49ef8; names ours).
char *g_CompressionTableNames[NUM_COMPRESSION_TABLES] =
{
    "Net_G.tbl",
    "Net_UG.tbl"
};


// Engine strand: CServerMgr::Init / Term (Server.dll 0x25ee3 / 0x2631a). Statement order from the
// Blood II code and the Shogo 2.2 debug build's Init (0x5aab0); the AVP2 seed's Init/Term for names.
BOOL CServerMgr::Init()
{
    DDWORD i;
    Huffman *pHuffman;

	SetupGlobals();

    if(om_Init(&m_ObjectMgr, FALSE) != DE_OK)
        return FALSE;

    m_pMessageHelper = new SLMessageHelper(this);
    if(!m_pMessageHelper)
        return FALSE;

	m_NetMgr.Init("SERVER_PLAYER");
    m_NetMgr.m_pHandler = this;

    m_pMoveAbstract = new SMoveAbstract(this);

	dl_TieOff(&m_RemovedObjectHead);
    m_pServerAppHandler = NULL;
    m_pCurProps = NULL;
	m_ErrorString[0] = 0;
	m_ObjectMap.SetCacheSize(100);
    m_pWorldObject = NULL;
    m_CacheList = NULL;
	m_CacheListSize = m_CacheListAllocedSize = 0;

	memset(m_SkyObjects, 0xFF, sizeof(m_SkyObjects));

    m_nObjInfos = 200;
	m_nAllocatedIDs = 0;

    m_pGameInfo = NULL;
	m_GameInfoLen = 0;

	m_State = SERV_NOSTATE;
	m_ServerFlags = 0;
	m_InternalFlags = 0;

    m_MemoryIO.SetCacheSize(5000);
    m_pWorld = NULL;

	g_ObjectMemory = 0;

    m_Unk_324 = m_Unk_328 = 0;
    m_pDemoFile = 0;
    m_pDemoBuffer = m_pDemoPos = m_pDemoEnd = 0;

	// Init lists and structure banks and stuff.
	sb_Init2(&m_ObjectListBank, 8, 16, 4);
	sb_Init2(&m_ObjectLinkBank, 8, 128, 64);
	sb_Init2(&m_InterLinkBank, sizeof(InterLink), 32, 32);
    sb_Init2(&m_ServerEventBank, 0x158, 48, 32);
	sb_Init2(&m_ClientStructNodeBank, 0x18, 32, 16);
	sb_Init2(&m_SoundDataBank, sizeof(CSoundData), 16, 16);
	sb_Init2(&m_SoundTrackBank, sizeof(CSoundTrack), 16, 16);
	sb_Init2(&m_Bank3C0, 0xc0, 16, 16);
	sb_Init2(&m_FileIDInfoBank, 0xa, 32, 32);

	m_SObjBank.SetCacheSize(64);

	dl_TieOff(&m_FreeIDs);
	dl_TieOff(&m_IDs);
	dl_InitList(&m_Objects);
	dl_InitList(&m_Clients);
	dl_InitList(&m_ClientReferences);
	dl_InitList(&m_SoundDataList);
	dl_InitList(&m_SoundTrackList);

    m_pUnk43C = 0;

    VEC_SET(m_SkyDef.m_Min, -10.0f, -10.0f, -10.0f);
    VEC_SET(m_SkyDef.m_Max, 10.0f, 10.0f, 10.0f);
    VEC_INIT(m_SkyDef.m_ViewMin);
    VEC_INIT(m_SkyDef.m_ViewMax);

    m_bTrackChanges = FALSE;
    m_pWorldFile = NULL;
    m_pTracePacketFile = NULL;

	m_FrameTime = 0.0f;
	m_LastServerFPS = 0.0f;
	m_TargetTimeBase = 0.0f;
	m_TargetTime = 0.0f;
	m_nTargetTimeSteps = 0;
	m_LastTargetTimeBase = 0.0f;
	m_GameTime = 0.0f;
	m_FrameCode = 0;
	m_TrueFrameTime = 0.0f;
	m_LastTime = 0.0f;
	m_TimeOffset = 0.0f;

    m_hNameTable = hs_CreateHashTable(500, HASH_RAW);
	m_hModelTable = hs_CreateHashTable(100, HASH_STRING_NOCASE);

	sm_InitConsoleCommands(this, &m_ConsoleState);

    m_pServerInterface = CreateLTServerDE(this);

	sf_Init(&m_FileMgr, this);

	m_ClassMgr.Init(this);
	m_StringHolder.SetAllocSize(300);

    // Load the packet compression tables.
    for(i=0; i < NUM_COMPRESSION_TABLES; i++)
    {
        m_pCompressStreams[i] = NULL;
        m_pCompressors[i] = NULL;

        m_pCompressStreams[i] = streamsim_MemStreamFromFile(g_CompressionTableNames[i]);
        if(m_pCompressStreams[i])
        {
            m_pCompressors[i] = new Huffman;
            if(m_pCompressors[i])
            {
                if(!m_pCompressors[i]->Load(m_pCompressStreams[i]))
                {
                    pHuffman = m_pCompressors[i];
                    delete pHuffman;
                    m_pCompressors[i] = NULL;
                }
            }
        }
        else
        {
            dsi_PrintToConsole("Unable to find %s, packets won't be compressed.", g_CompressionTableNames[i]);
        }
    }

    m_pCollisionInfo = NULL;
	InitServerNetHandlers();

    return TRUE;
}


void CServerMgr::Term()
{
    DLink *pListHead, *pCur, *pNext;
    int i;
    Huffman *pHuffman;

	SetupGlobals();

	// Shutdown the world if it's running.
    DoEndWorld(FALSE);
    sm_Fn1F935(this);

	// Free game info.
	dfree(m_pGameInfo);
    m_pGameInfo = NULL;
	m_GameInfoLen = 0;

	// Remove all the clients.
	pListHead = &m_Clients.m_Head;
	pCur = pListHead->m_pNext;
    while(pCur != pListHead)
	{
		pNext = pCur->m_pNext;
		sm_RemoveClient(this, (Client*)pCur->m_pData);
		pCur = pNext;
	}
	dl_InitList(&m_Clients);

	m_NetMgr.Term();

	// All the objects better be cleared out.
    sm_RemoveAllObjectsFromWorld(this, TRUE);

    // Delete the sound data and instances.
	sm_RemoveAllSounds(this);

	// Free all the IDs.
    for(pCur=m_FreeIDs.m_pNext; pCur != &m_FreeIDs; pCur=pNext)
	{
		pNext = pCur->m_pNext;
        g_DLinkBank.Free(pCur);
	}
	dl_TieOff(&m_FreeIDs);

	m_nAllocatedIDs = 0;
	m_ObjectMap.Term();

	// Destroy the world.
    if(m_pWorld)
    {
        w_DestroyWorld(m_pWorld);
        m_pWorld = NULL;
    }

    DeleteModels(this);
	hs_DestroyHashTable(m_hModelTable);
    m_hModelTable = NULL;

	m_ClassMgr.Term();
    df_Term();
	sm_TermConsoleCommands(&m_ConsoleState);

	// Whine about all the strings they didn't free.
    str_ShowAllStringsAllocated(_ServerStringWhine, NULL);

	// Get rid of the file trees.
	sf_Term(&m_FileMgr);

	// Get rid of the struct banks.
	sb_Term(&m_ObjectListBank);
	sb_Term(&m_ObjectLinkBank);
	sb_Term(&m_InterLinkBank);
	sb_Term(&m_ServerEventBank);
	sb_Term(&m_ClientStructNodeBank);
	sb_Term(&m_SoundDataBank);
	sb_Term(&m_SoundTrackBank);
	sb_Term(&m_Bank3C0);
	sb_Term(&m_FileIDInfoBank);

	m_SObjBank.Term();

	hs_DestroyHashTable(m_hNameTable);
    m_hNameTable = NULL;

	// Free the sprite list.
    if(m_CacheList)
	{
		dfree(m_CacheList);
        m_CacheList = NULL;
	}
	m_CacheListSize = m_CacheListAllocedSize = 0;

	// Shut down the object manager.
	om_Term(&m_ObjectMgr);

    if(m_pMoveAbstract)
	{
        delete m_pMoveAbstract;
        m_pMoveAbstract = NULL;
	}

    if(m_pServerInterface)
	{
		delete m_pServerInterface;
        m_pServerInterface = NULL;
	}

    for(i=0; i < NUM_COMPRESSION_TABLES; i++)
    {
        if(m_pCompressStreams[i])
        {
            m_pCompressStreams[i]->Release();
            m_pCompressStreams[i] = NULL;
        }

        if(m_pCompressors[i])
        {
            pHuffman = m_pCompressors[i];
            delete pHuffman;
            m_pCompressors[i] = NULL;
        }
    }

    if(m_pTracePacketFile)
	{
		m_pTracePacketFile->Release();
        m_pTracePacketFile = NULL;
	}

    if(m_pMessageHelper)
	{
        delete m_pMessageHelper;
        m_pMessageHelper = NULL;
	}

    m_pServerAppHandler = NULL;
    g_pServerMgr = NULL;
    g_pClassMgr = NULL;
	}


// Removes all objects (including inactive ones) from the world.
void sm_RemoveAllObjectsFromWorld(CServerMgr *pServerMgr, BOOL bRemoveStaticObjects)
{
    DLink *pCur;
    DObject *pObj;

	pServerMgr->m_InternalFlags |= SIFLAG_REMOVINGALLOBJECTS;

	// Get rid of the ones that were already going away.
	sm_RemoveObjectsThatNeedToGetRemoved(pServerMgr);

    pCur = pServerMgr->m_Objects.m_Head.m_pNext;
    while(pCur != &pServerMgr->m_Objects.m_Head)
	{
        pObj = (DObject*)pCur->m_pData;

        if(bRemoveStaticObjects)
		{
			sm_RemoveObjectFromWorld(pServerMgr, pObj->sd->m_pObject);
		}
        else if(!(pObj->sd->m_pClass->m_ClassFlags & CF_STATIC))
		{
			sm_RemoveObjectFromWorld(pServerMgr, pObj->sd->m_pObject);
		}

        pCur = pServerMgr->m_Objects.m_Head.m_pNext;
	}

	pServerMgr->m_InternalFlags &= ~SIFLAG_REMOVINGALLOBJECTS;
}


void _ServerStringWhine(char *pString, void *pUser)
{
    ::dsi_PrintToConsole("Unfreed (server) string: %s", pString);
}


#ifdef DE_CLIENT_COMPILE
// Local Client-host listen/driver surface; only Client linked copies established.
// Client.exe 0x55b50, 71 bytes.
BOOL CServerMgr::Listen(char *pDriverInfo, char *pListenInfo)
{
    SetupGlobals();

    if(!m_NetMgr.AddDriver(pDriverInfo))
    {
        sm_SetupError(this, DE_ERRORINITTINGNETDRIVER, pDriverInfo);
        return FALSE;
    }

    dsi_PrintToConsole("Listening on driver: %s", pDriverInfo);
    return TRUE;
}

// Client.exe 0x55ba0, 321 bytes (Shogo Mac TransferNetDriver__10CServerMgrFP11CBaseDriver follows Listen): a local
// game moves the client's driver into the server's net manager (ClientShell.cpp). AVP2 servermgr.cpp; the Mac
// CNetMgr::SetMainDriver is an inline member there, written here as its assignment.
BOOL CServerMgr::TransferNetDriver(CBaseDriver *pDriver)
{
    uint32 index;

    index = pDriver->m_pNetMgr->m_Drivers.FindElement(pDriver);
    if(index != BAD_INDEX)
        pDriver->m_pNetMgr->m_Drivers.Remove(index);

    m_NetMgr.m_Drivers.Append(pDriver);
    m_NetMgr.m_pMainDriver = pDriver;
    pDriver->m_pNetMgr = &m_NetMgr;
    return TRUE;
}

#endif

BOOL CServerMgr::AddResources(char **pResources, DDWORD nResources)
{
	TreeType treeTypes[50];
	int nTreesLoaded;
    int dResult;

	SetupGlobals();

    if(nResources == 0)
	{
		sm_SetupError(this, LT_NOGAMERESOURCES);
        return FALSE;
	}

    sf_AddResources(&m_FileMgr, pResources, nResources, treeTypes, &nTreesLoaded);

    // Must at least have loaded one tree.
    if(nTreesLoaded == 0)
	{
        sm_SetupError(this, DE_CANTLOADGAMERESOURCES, pResources[0]);
        return FALSE;
	}

    // Load all the server binaries.
    dResult = LoadServerBinaries(&m_ClassMgr);
    return dResult == DE_OK;
}


void CServerMgr::SetGameInfo(void *pData, DDWORD dataLen)
{
	dfree(m_pGameInfo);

	m_pGameInfo = dalloc(dataLen);
    if(m_pGameInfo)
	{
		memcpy(m_pGameInfo, pData, dataLen);
		m_GameInfoLen = dataLen;
	}
}


int CServerMgr::GetNumClients()
{
    return this->m_Clients.m_nElements;
}


BOOL CServerMgr::GetPlayerName(int index, char *pName, int nMaxLen)
{
    DLink *pCur;
    Client *pStruct;
    int i;

    SetupGlobals();

    pName[0] = 0;
    if(index < (int)m_Clients.m_nElements)
    {
        pCur = m_Clients.m_Head.m_pNext;
        for(i=0; i < index; i++)
            pCur = pCur->m_pNext;

        pStruct = (Client*)pCur->m_pData;

        this->InternalGetPlayerName(pStruct, pName, nMaxLen);
        return TRUE;
    }

    return FALSE;
}


BOOL CServerMgr::GetPlayerInfo(int index, ClientInfo *pCi)
{
    DLink *pCur;
    Client *pStruct;
    int i;

    if(!pCi)
        return FALSE;

    SetupGlobals();

    if(index < (int)m_Clients.m_nElements)
    {
        pCur = m_Clients.m_Head.m_pNext;
        for(i=0; i < index; i++)
            pCur = pCur->m_pNext;

        pStruct = (Client*)pCur->m_pData;

        this->InternalGetPlayerName(pStruct, pCi->m_sName, MAX_CLIENTINFO_NAME);
        (*pCi).m_ClientID = (*pStruct).m_ClientID;

        pCi->m_Ping = -1.0f;
        if(pStruct->m_ConnectionID)
        {
            pCi->m_Ping = pStruct->m_ConnectionID->m_Ping;
        }

        return TRUE;
    }

    return FALSE;
}


BOOL CServerMgr::BootPlayer(DDWORD dwClientID)
{
    DLink *pCur;
    Client *pClient;

    for(pCur=m_Clients.m_Head.m_pNext; pCur != &m_Clients.m_Head; pCur=(*pCur).m_pNext)
	{
		pClient = (Client*)pCur->m_pData;

        if((*pClient).m_ClientID == dwClientID)
        {
            m_NetMgr.Disconnect((*pClient).m_ConnectionID, DISCONNECTREASON_KICKED);
            return TRUE;
        }
    }

    return FALSE;
}


// ----------------------------------------------------------------------- //
// Updating.
// ----------------------------------------------------------------------- //

// Clears the list of modified objects.
void sm_ClearChangedObjectList(CServerMgr *pServerMgr)
{
    DObject *pObj;

    for(pObj=pServerMgr->m_pChangeListHead; pObj; pObj=pObj->sd->m_pChangeNext)
	{
		pObj->sd->m_ChangeFlags = 0;
	}

    pServerMgr->m_pChangeListHead = NULL;
}


// Clears the list of modified soundtracks.
void sm_ClearChangedSoundTrackList(CServerMgr *pServerMgr)
{
	CSoundTrack *pSoundTrack;

    for(pSoundTrack=pServerMgr->m_ChangedSoundTrackHead; pSoundTrack; pSoundTrack=pSoundTrack->m_pChangedNext)
	{
		pSoundTrack->m_wChangeFlags = 0;
	}

    pServerMgr->m_ChangedSoundTrackHead = NULL;
}


#define IFLAG_INACTIVE_MASK 0x38        // as in S_Object.cpp
extern int  g_CV_ShowClassTicks;            // Server.dll 0x4eed4 (A name; console variable)
void        FullObjectUpdate(CServerMgr *pServerMgr, DObject *pObj);    // S_Object.cpp 0x1eed5


// Updates the active objects (and counts the per-class ticks when ShowClassTicks is on).
void CServerMgr::PreUpdateObjects()
{
	Counter cnt;
	DLink *pCur, *pListHead;
	DObject *pObj;
	CClassData *pClassData;
	int i;
	DDWORD nTotalObjects, nTotalUpdated, nTotalTicks;

	// Reset the per-frame class counts.
	if(g_CV_ShowClassTicks)
	{
		for(i=0; i < m_ClassMgr.m_nClassDatas; i++)
		{
			m_ClassMgr.m_ClassDatas[i].m_nTicks = 0;
		m_ClassMgr.m_ClassDatas[i].m_nUpdated = 0;
		m_ClassMgr.m_ClassDatas[i].m_nTotal = 0;
		}
	}

	// Update the objects (the inactive ones are at the end of the list).
	pListHead = &m_Objects.m_Head;
	pCur = pListHead->m_pNext;
	while(pCur != pListHead)
	{
		pObj = (DObject*)pCur->m_pData;
		pCur = pCur->m_pNext;

		if(pObj->m_InternalFlags & IFLAG_INACTIVE_MASK)
			break;

		if(!(pObj->m_InternalFlags & IFLAG_INWORLD))
			continue;

		// Count down to auto-deactivation.
		if(g_bAutoDeactivate && m_pWorld->m_pWorldBsp->m_LeafListDataSize > 0 && pObj->sd->m_fDeactivateTimer > 0.0f)
		{
			pObj->sd->m_fDeactivateTimer -= m_FrameTime;
			if(pObj->sd->m_fDeactivateTimer <= 0.0f)
			{
				sm_SetObjectStateFlags(this, pObj, (pObj->m_InternalFlags & IFLAG_INACTIVE_TICK_MASK) | IFLAG_AUTODEACTIVATED);
				continue;
			}
		}

		if(g_CV_ShowClassTicks)
		{
		pClassData = (CClassData*)pObj->sd->m_pClass->m_pInternal[m_ClassMgr.m_ClassIndex];
			cnt_StartCounter(&cnt);
			FullObjectUpdate(this, pObj);
			pClassData->m_nTicks += cnt_EndCounter(&cnt);
		pClassData->m_nUpdated++;
	}
		else
		{
			FullObjectUpdate(this, pObj);
		}
	}

	if(g_CV_ShowClassTicks)
	{
		nTotalObjects = 0;
			for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=(*pCur).m_pNext)
		{
			pObj = (DObject*)pCur->m_pData;
			pClassData = (CClassData*)pObj->sd->m_pClass->m_pInternal[m_ClassMgr.m_ClassIndex];
			pClassData->m_nTotal++;
			nTotalObjects++;
		}

		nTotalUpdated = 0;
		nTotalTicks = 0;
		dsi_PrintToConsole("-------- Class Ticks --------");
		for(i=0; i < m_ClassMgr.m_nClassDatas; i++)
		{
			if(m_ClassMgr.m_ClassDatas[i].m_nTicks)
		{
			pClassData = &m_ClassMgr.m_ClassDatas[i];
				dsi_PrintToConsole("Class '%s' (%d updated / %d total): %d ticks", pClassData->m_pClass->m_ClassName,
					pClassData->m_nUpdated, pClassData->m_nTotal, pClassData->m_nTicks);
				nTotalTicks += pClassData->m_nTicks;
				nTotalUpdated += pClassData->m_nUpdated;
				}
			}

		dsi_PrintToConsole("-------- Total Ticks: %d, Total Updated: %d, Total Objects: %d --------",
			nTotalTicks, nTotalUpdated, nTotalObjects);
			}
		}


void sm_FinishUpdateFrame(CServerMgr *pServerMgr)
{
    DLink **ppNext;

	sm_UpdateClientStates(pServerMgr);

	// Merge the change lists into the client lists.
	sm_MergeClientChangeLists(pServerMgr);

	// Remove the objects that were waiting to go away.
    // Codegen form (ours): only a pointer to m_pNext held across the loop reproduces 2.1's register
    // assignment (edi = &head.m_pNext, ebx = &head); five plainer spellings differ (seed_mgr_try.py).
    ppNext = &pServerMgr->m_RemovedObjectHead.m_pNext;
    while(*ppNext != &pServerMgr->m_RemovedObjectHead)
		sm_RemoveObjectsThatNeedToGetRemoved(pServerMgr);

	sm_UpdateClientsInWorld(pServerMgr);
}


// Updates the client states (puts clients in the world if they
// were waiting to enter and can enter).
void sm_UpdateClientStates(CServerMgr *pServerMgr)
{
    DLink *pCur, *pListHead;

	pListHead = &pServerMgr->m_Clients.m_Head;
			for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=(*pCur).m_pNext)
	{
		sm_UpdateClientState(pServerMgr, (Client*)pCur->m_pData);
	}
}


// Updates the client states for clients that are in the world.
void sm_UpdateClientsInWorld(CServerMgr *pServerMgr)
{
    DLink *pCur, *pListHead;

	pListHead = &pServerMgr->m_Clients.m_Head;
			for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=(*pCur).m_pNext)
	{
		sm_UpdateClientInWorld(pServerMgr, (Client*)pCur->m_pData);
	}
}


void sm_MergeClientChangeLists(CServerMgr *pServerMgr)
{
    DLink *pCur, *pListHead;
	Client *pClient;
    DObject *pObj;
	CSoundTrack *pSoundTrack;

	pListHead = &pServerMgr->m_Clients.m_Head;
			for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=(*pCur).m_pNext)
	{
		pClient = (Client*)pCur->m_pData;

        if(pClient->m_State == CLIENT_INWORLD)
		{
            for(pObj=pServerMgr->m_pChangeListHead; pObj; pObj=pObj->sd->m_pChangeNext)
			{
				pClient->m_ObjInfos[pObj->m_ObjectID].m_ChangeFlags |= pObj->sd->m_ChangeFlags;
			}

            for(pSoundTrack=pServerMgr->m_ChangedSoundTrackHead; pSoundTrack; pSoundTrack=pSoundTrack->m_pChangedNext)
			{
                pClient->m_ObjInfos[(WORD)GetLinkID(pSoundTrack->m_pIDLink)].m_ChangeFlags |= pSoundTrack->m_wChangeFlags;
			}
		}
	}

	sm_ClearChangedObjectList(pServerMgr);
	sm_ClearChangedSoundTrackList(pServerMgr);
}


void CServerMgr::UpdateSounds(float fDeltaTime)
{
    DLink *pCur, *pNext;
	CSoundTrack *pSoundTrack;

	pCur = m_SoundTrackList.m_Head.m_pNext;
    while(pCur != &m_SoundTrackList.m_Head)
	{
		pSoundTrack = (CSoundTrack*)pCur->m_pData;
        if(!pSoundTrack)
			break;

		pNext = pCur->m_pNext;

        if(!pSoundTrack->GetRemove() || pSoundTrack->m_nClientRefs)
			pSoundTrack->Update(fDeltaTime);

		pCur = pNext;
	}
}


void CServerMgr::RemoveSounds()
{
    DLink *pCur, *pNext;
	CSoundTrack *pSoundTrack;
    DObject *pObj;

	pCur = m_SoundTrackList.m_Head.m_pNext;
    while(pCur != &m_SoundTrackList.m_Head)
	{
		pSoundTrack = (CSoundTrack*)pCur->m_pData;
        if(!pSoundTrack)
			break;

		pNext = pCur->m_pNext;

        if(pSoundTrack->GetRemove() && pSoundTrack->m_nClientRefs == 0)
		{
			// Break the link to its object.
            if(pSoundTrack->m_dwFlags & PLAYSOUND_ATTACHED)
			{
                if(pSoundTrack->GetObject())
				{
                    pObj = pSoundTrack->GetObject();
                    if(pObj)
                        DisconnectLinks(this, pObj, pSoundTrack);
				}
			}

			dl_RemoveAt(&m_SoundTrackList, &pSoundTrack->m_Link);
            pSoundTrack->Term();
			sb_Free(&m_SoundTrackBank, pSoundTrack);
		}

		pCur = pNext;
	}
}


// CSoundTrack::Term: inline in SoundTrack.h (layouts/servermgr_lt1.h); Server.dll /O1 keeps an
// out-of-line COMDAT at 0x26c19, Client.exe /O2 inlines it.


#define SIFLAG_PLAYINGDEMO      (1<<2)  // m_InternalFlags (as in s_record.cpp; ours: names)
#define SIFLAG_TIMEDEMO         (1<<3)
#define UPDATEFLAG_NONACTIVE    1       // (A) name
#define SFLAG_PAUSED            1       // m_ServerFlags (A) name
#define MIN_FRAMETIME           0.01f   // (A) values from Server.dll 0x42ba8 / 0x42bac
#define MAX_FRAMETIME		0.2f

extern int      g_CV_ShowCompressionRatio;  // Server.dll 0x4ee24 (OURS: name)
extern int      g_CV_ShowGameTime;          // Server.dll 0x4eed0 (A name)
extern int      g_CV_ShowSphereFindTicks;   // Server.dll 0x4eed8 (A name)
extern float    g_CV_TimeScale;             // Server.dll 0x47ce4 (A name)
extern DDWORD   g_Ticks_MoveObject;         // MoveObject.cpp 0x4f050
extern DDWORD   g_nMoveObjectCalls;         // MoveObject.cpp 0x4f054
extern DDWORD   g_IntersectTicks;           // Server.dll 0x4f594 (A names)
extern DDWORD   g_nIntersectCalls;          // Server.dll 0x4f598
extern float    g_IntersectLineLen;         // Server.dll 0x4f59c
extern DDWORD   g_SphereFindTicks;          // serverde_impl.cpp 0x4f58c
extern DDWORD   g_SphereFindCount;          // serverde_impl.cpp 0x4f590
DRESULT     ProcessIncomingPackets(CServerMgr *pServerMgr);         // S_Net.cpp 0x1e854
DRESULT     sm_UpdateDemoPlayback(CServerMgr *pServerMgr, DDWORD *pFrameTime);  // s_record.cpp 0x1fdd2
DRESULT     sm_DemoRecordFrame(CServerMgr *pServerMgr, DDWORD frameTime);      // s_record.cpp 0x1fb52


BOOL CServerMgr::Update(long flags, float curTime)
{
	float fFrameTime;
	int nSteps, i;
	DDWORD nFrames;
	DRESULT dResult;

	if(g_CV_ShowCompressionRatio)
	{
		if(m_pCompressors[0])
			dsi_PrintToConsole("Guaranteed ratio: %.3f", (float)m_pCompressors[0]->m_TotalOut / m_pCompressors[0]->m_TotalIn);

		if(m_pCompressors[1])
			dsi_PrintToConsole("Unguaranteed ratio: %.3f", (float)m_pCompressors[1]->m_TotalOut / m_pCompressors[1]->m_TotalIn);
	}

	curTime += m_TimeOffset;
	m_TrueFrameTime = curTime - m_LastTime;
	m_LastTime = curTime;

	SetupGlobals();
	m_NetMgr.Update("Server: ", curTime, TRUE);

	// Clear the profiling counters.
	g_Ticks_MoveObject = 0;
	g_nMoveObjectCalls = 0;
	g_IntersectTicks = g_nIntersectCalls = 0;
	g_IntersectLineLen = 0.0f;
	g_SphereFindTicks = 0;
	g_SphereFindCount = 0;

	dResult = ProcessIncomingPackets(this);
	if(dResult != DE_OK)
		return FALSE;

	if(m_State == SERV_RUNNINGWORLD)
	{
		if((flags & UPDATEFLAG_NONACTIVE) || (m_ServerFlags & SFLAG_PAUSED))
		{
			m_LastTime = curTime;
			sm_UpdateClientStates(this);
		}
		else
		{
			// Restart the target time if the update rate changed.
			if(g_ServerFPS != m_LastServerFPS)
			{
				m_LastTargetTimeBase = m_GameTime;
				m_TargetTimeBase = m_TargetTime;
				m_nTargetTimeSteps = 0;
				m_FrameCode = 0;
			}

			m_LastServerFPS = g_ServerFPS;
			fFrameTime = 1.0f / g_ServerFPS;
			m_FrameTime = fFrameTime * g_CV_TimeScale;
			m_TargetTime = (float)m_nTargetTimeSteps * fFrameTime + m_TargetTimeBase;

			nSteps = (int)((curTime - m_TargetTime) / fFrameTime);
			if(nSteps < 0)
				nSteps = 0;

			nFrames = 1;
			m_FrameTime = m_TrueFrameTime;
			m_FrameTime = (m_FrameTime < MIN_FRAMETIME) ? MIN_FRAMETIME : ((m_FrameTime > MAX_FRAMETIME) ? MAX_FRAMETIME : m_FrameTime);
			m_GameTime += m_FrameTime;

			if((m_InternalFlags & SIFLAG_PLAYINGDEMO) && (m_InternalFlags & SIFLAG_TIMEDEMO))
			{
				sm_UpdateDemoPlayback(this, &nFrames);
				if(!(m_InternalFlags & SIFLAG_PLAYINGDEMO))
				{
					m_ClassMgr.m_pServerShell->OnPlaybackFinish(m_ClassMgr.m_pServerShell);
					return TRUE;
				}
			}

			sm_DemoRecordFrame(this, nFrames);

			for(i=0; i < (int)nFrames; i++)
				{
					UpdateSounds(m_FrameTime);

				if((m_InternalFlags & SIFLAG_PLAYINGDEMO) && !(m_InternalFlags & SIFLAG_TIMEDEMO))
					{
					while(m_Unk_21C == 0)
						{
						sm_UpdateDemoPlayback(this, &m_Unk_21C);
						if(!(m_InternalFlags & SIFLAG_PLAYINGDEMO))
							{
							m_ClassMgr.m_pServerShell->OnPlaybackFinish(m_ClassMgr.m_pServerShell);
							return TRUE;
							}
						}
					m_Unk_21C--;
					}

				if(m_ClassMgr.m_pServerShell)
					m_ClassMgr.m_pServerShell->Update(m_ClassMgr.m_pServerShell, m_FrameTime);

				PreUpdateObjects();

				m_FrameCode++;
					m_TrueFrameTime = 0.0f;
			}

			m_nTargetTimeSteps += nSteps;
			m_TargetTime = (float)m_nTargetTimeSteps * fFrameTime + m_TargetTimeBase;
		}

		sm_FinishUpdateFrame(this);
		RemoveSounds();
	}

	if(g_CV_ShowGameTime)
	{
		dsi_PrintToConsole("Game time: %.2f", m_GameTime);
	}

	if(g_CV_ShowSphereFindTicks)
	{
		dsi_PrintToConsole("ServerDE::FindObjectsTouchingSphere ticks: %d", g_SphereFindTicks);
		dsi_PrintToConsole("ServerDE::FindObjectsTouchingSphere count: %d", g_SphereFindCount);
	}

	return TRUE;
	}


void CServerMgr::SetupGlobals()
{
	g_pServerMgr = this;
	g_pClassMgr = &m_ClassMgr;
}


int CServerMgr::GetErrorCode()
{
    return m_LastErrorCode;
}


void CServerMgr::GetErrorString(char *pStr, int maxLen)
{
	strncpy(pStr, m_ErrorString, maxLen);
}


// The world loader's request (de_mainworld.cpp interface; Shogo Linux name LoadWorldRequest_t; members OURS).
typedef struct LoadWorldRequest_t
{
    DStream             *m_pStream;     // +0x00
    void                *m_pUnk_04;     // +0x04 (= NULL here)
    void                (*m_ProgressFn)();  // +0x08 called while loading (OURS: name)
    DDWORD              m_Unk_0C;
    struct MainWorld_t  **m_ppWorld;    // +0x10
} LoadWorldRequest;
DRESULT     w_LoadWorld(LoadWorldRequest *pRequest);                 // de_mainworld.cpp 0x5bab (S)
void*       clienthack_GetEffects();        // Client.exe 0x116d0 (S name)
void        clienthack_Ping(int reason);    // Client.exe 0x117c0 (S name; Shogo Linux: clienthack_Ping(PingReason))


// The world loader's progress callback (OURS: name). Client.exe 0x566f0 keeps the client responsive;
// in Server.dll the body is empty and the linker folds it with the other empty functions (0x25cdb).
void sm_LoadWorldProgress()
{
#ifndef DE_SERVER_COMPILE
	clienthack_Ping(0);
#endif
}


DRESULT CServerMgr::LoadWorld(DStream *pStream, char *pWorldName)
{
	LoadWorldRequest request;
	DDWORD i;
	DRESULT dResult;

	if(m_pWorld)
	{
		w_DestroyWorld(m_pWorld);
		m_pWorld = NULL;
	}

	pStream->SeekTo(0);

	memset(&request, 0, sizeof(request));
	request.m_pStream = pStream;
	request.m_ppWorld = &m_pWorld;
#ifdef DE_SERVER_COMPILE
	request.m_pUnk_04 = NULL;
#else
	request.m_pUnk_04 = clienthack_GetEffects();    // the client build shares its world effects
#endif
	request.m_ProgressFn = sm_LoadWorldProgress;
	dResult = w_LoadWorld(&request);
	if(dResult != DE_OK)
	{
		sm_SetupError(this, DE_INVALIDWORLDFILE, pWorldName);
		RETURN_ERROR_PARAM(1, CServerMgr::LoadWorld, DE_INVALIDWORLDFILE, pWorldName);
	}

	// Register the world's textures.
	for(i=0; i < m_pWorld->m_pWorldBsp->m_nTextures; i++)
	{
		sf_AddUsedFile(&m_FileMgr, m_pWorld->m_pWorldBsp->m_TextureNames[i], 0, NULL);
	}

	m_bTrackChanges = TRUE;
	return DE_OK;
}


// ----------------------------------------------------------------------- //
//    ROUTINE:      Internal stuff.
// ----------------------------------------------------------------------- //
void CServerMgr::ResizeUpdateInfos(DWORD nAllocatedIDs)
{
    DLink *pListHead, *pCur;
	Client *pClient;
    ObjInfo *pNew;

	pListHead = &m_Clients.m_Head;
			for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=(*pCur).m_pNext)
	{
		pClient = (Client*)pCur->m_pData;

        pNew = (ObjInfo*)dalloc(sizeof(ObjInfo) * (nAllocatedIDs + UPDATEINFO_CACHESIZE));

        memcpy(pNew, pClient->m_ObjInfos, m_nObjInfos*sizeof(ObjInfo));
        memset(&pNew[m_nObjInfos], 0, UPDATEINFO_CACHESIZE*sizeof(ObjInfo)); // Clear all the new object infos.

		dfree(pClient->m_ObjInfos);
        (*pClient).m_ObjInfos = pNew;
	}

	m_nObjInfos = nAllocatedIDs + UPDATEINFO_CACHESIZE;
}


// ----------------------------------------------------------------------- //
// Creates and initializes a SObjData.
// ----------------------------------------------------------------------- //
DRESULT sm_CreateServerData(CServerMgr *pServerMgr, ObjectCreateStruct *pStruct, ClassDef *pClass,
                            DObject *pObject, LPBASECLASS pBaseClass, SObjData **ppData)
{
    SObjData *pRet;

    *ppData = NULL;

	pRet = pServerMgr->m_SObjBank.Allocate();
    if(!pRet)
	{
        RETURN_ERROR(1, sm_CreateServerData, DE_TRIEDTOREMOVECLIENTOBJECT);
    }

    // Init all the data.
    pRet->m_pObject = NULL;
    pRet->m_pSkin = NULL;
    pRet->m_pFile = NULL;
    pRet->m_pClass = pClass;
    pRet->m_pClient = NULL;
	pRet->m_NextUpdate = pStruct->m_NextUpdate;
	pRet->m_fDeactivationTime = pStruct->m_fDeactivationTime;
	pRet->m_fDeactivateTimer = pStruct->m_fDeactivationTime;
    pRet->m_SFXMsg = NULL;
    pRet->m_pIDLink = NULL;
    pRet->m_ChangeFlags = 0;
    pRet->m_NetFlags = 0;

    pObject->m_Unk_64 = 1.0f;
    pObject->m_Radius = 1.0f;

    // Add its name to the hash table.
    if(pStruct->m_Name[0] == 0)
    {
        // Don't waste memory for most of the objects..
        pRet->m_hName = NULL;
    }
    else
    {
        pRet->m_hName = NULL;
		pRet->m_hName = hs_AddElement(pServerMgr->m_hNameTable, pStruct->m_Name, strlen(pStruct->m_Name)+1);
		hs_SetElementUserData(pRet->m_hName, pObject);
	}

	dl_TieOff(&pRet->m_Links);

	dl_AddHead(&pServerMgr->m_Objects, &pRet->m_ListNode, pObject);

	*ppData = pRet;
    return DE_OK;
}


DRESULT sm_DestroyServerData(CServerMgr *pServerMgr, DObject *pObject)
{
    ClientRef *pClientRef;

    sm_FreeObjectScript(pServerMgr, pObject);

    // Get rid of its alpha list stuff.
    if(pObject->sd->m_hName)
	{
		hs_RemoveElement(pServerMgr->m_hNameTable, pObject->sd->m_hName);
	}

	// If it has a client ref, get rid of it.
    if(pObject->m_InternalFlags & IFLAG_HASCLIENTREF)
	{
		pClientRef = sm_FindClientRefFromObject(pServerMgr, pObject);
        if(pClientRef)
		{
			dl_RemoveAt(&pServerMgr->m_ClientReferences, &pClientRef->m_Link);
			dfree(pClientRef);
	}
}

    // Break all links.
    BreakInterLinks(pServerMgr, pObject, LINKTYPE_INTERLINK, TRUE);
    BreakInterLinks(pServerMgr, pObject, LINKTYPE_CONTAINER, FALSE);
    BreakInterLinks(pServerMgr, pObject, LINKTYPE_SOUND, FALSE);

	dl_RemoveAt(&pServerMgr->m_Objects, &pObject->sd->m_ListNode);
	pServerMgr->m_SObjBank.Free(pObject->sd);
    return DE_OK;
}
// Jupiter sm_FreeObjectScript (AVP2: sm_FreeObjectOfClass with an inline sm_DeleteObjectOfClass;
// LT1 calls an out-of-line deleter, 0x23c27).
void sm_FreeObjectScript(CServerMgr *pServerMgr, DObject *pObject)
{
    if(pObject->sd)
    {
        if(pObject->sd->m_pObject)
        {
            sm_DeleteObjectOfClass(pServerMgr, pObject->sd->m_pClass, pObject->sd->m_pObject);
            pObject->sd->m_pObject = NULL;
        }
    }
}
DRESULT sm_AddObjectToWorld(CServerMgr *pServerMgr, LPBASECLASS pBaseClass, ClassDef *pClass,
    ObjectCreateStruct *pStruct, WORD objectID, float initialUpdateReason, DObject **ppOut)
{
    ObjectMgr *pObjectMgr;
    DObject *pObject;
    DLink *pIDLink;
    DRESULT dResult;

    *ppOut = NULL;

    if(!pServerMgr->m_bTrackChanges)
    {
        RETURN_ERROR(1, sm_AddObjectToWorld, DE_NOTINWORLD);
	}

	// Create the object.
	pObjectMgr = &pServerMgr->m_ObjectMgr;
	dResult = om_CreateObject(pObjectMgr, pStruct, &pObject);
    if(dResult != DE_OK)
		return dResult;

	pBaseClass->m_hObject = (HOBJECT)pObject;

	dResult = sm_CreateServerData(pServerMgr, pStruct, pClass, pObject, pBaseClass, &pObject->sd);
    if(dResult != DE_OK)
	{
		om_DestroyObject(pObjectMgr, pObject);
		return dResult;
	}

	// Init extra data (like model, worldmodel, sprite, etc.)
	dResult = sm_InitExtraData(pServerMgr, pObject, pStruct);
    if(dResult != DE_OK)
	{
		sm_DestroyServerData(pServerMgr, pObject);
		om_DestroyObject(pObjectMgr, pObject);
		return dResult;
	}

	// Get an id...
	dResult = sm_AllocateID(pServerMgr, &pIDLink, objectID);
    if(dResult != DE_OK)
	{
		sm_DestroyServerData(pServerMgr, pObject);
		om_DestroyObject(pObjectMgr, pObject);
		return dResult;
	}

	pObject->m_InternalFlags = IFLAG_INWORLD | IFLAG_APPLYPHYSICS;

	// Assign the id...
	pObject->sd->m_pIDLink = pIDLink;
    pObject->m_ObjectID = (WORD)GetLinkID(pIDLink);
	pServerMgr->m_ObjectMap[pObject->m_ObjectID].m_nRecordType = RECORDTYPE_LTOBJECT;
	pServerMgr->m_ObjectMap[pObject->m_ObjectID].m_pRecordData = pObject;

	// This should be last so if an error returns, the caller needs to FreeObjectOfClass.
	pObject->sd->m_pObject = pBaseClass;

	// Transform it if it's a Worldmodel.
    if(pObject->HasWorldModel())
    {
        InitialWorldModelRotate((WorldModelInstance_t*)pObject);
	}

	// Add it to the bsp...
	sm_UpdateInBspStatus(pServerMgr, pObject);

	// Call its initial update!
    pClass->m_EngineMessageFn(pBaseClass, MID_INITIALUPDATE, pStruct, initialUpdateReason);

	// Set its initial change flags..
	SetObjectChangeFlags(pServerMgr, pObject, sm_GetNewObjectChangeFlags(pServerMgr, pObject));

    g_ObjectMemory += sizeof(DObject) + sizeof(SObjData);
    *ppOut = pObject;
    return DE_OK;
}


DRESULT sm_RemoveObjectFromWorld(CServerMgr *pServerMgr, LPBASECLASS pBaseClass)
{
    DObject *pObject, *pChild;
    Attachment *pAttachment;

    pObject = (DObject*)pBaseClass->m_hObject;
    if(!pObject)
    {
        RETURN_ERROR(1, sm_RemoveObjectFromWorld, DE_ERROR);
    }

    // Make sure it's not a client object.
    if(pObject->sd)
	{
		pObject->m_InternalFlags |= IFLAG_OBJECTGOINGAWAY;

		// Send a detach message to the child attachments.
        if(~pServerMgr->m_InternalFlags & SIFLAG_REMOVINGALLOBJECTS)
        {
            for(pAttachment=pObject->m_Attachments; pAttachment; pAttachment=pAttachment->m_pNext)
			{
				pChild = sm_FindObject(pServerMgr, pAttachment->m_nChildID);
                if(pChild)
                {
                    pChild->sd->m_pClass->m_EngineMessageFn(pChild->sd->m_pObject, MID_PARENTATTACHMENTREMOVED, NULL, 0.0f);
                }
            }
        }

        // Tell clients to get it out of the sky if it's in there.
        if(pObject->m_InternalFlags & IFLAG_INSKY)
		{
			sm_SetSendSkyDef(pServerMgr);
			sm_RemoveObjectFromSky(pServerMgr, pObject);
			pObject->m_InternalFlags &= ~IFLAG_INSKY;
		}

        if(pObject->sd->m_pClient)
        {
            RETURN_ERROR(1, sm_RemoveObjectFromWorld, DE_TRIEDTOREMOVECLIENTOBJECT);
        }

        if(pObject->sd->m_pIDLink)
		{
			sm_FreeID(pServerMgr, pObject->sd->m_pIDLink);

			pServerMgr->m_ObjectMap[pObject->m_ObjectID].m_nRecordType = 0;
            pServerMgr->m_ObjectMap[pObject->m_ObjectID].m_pRecordData = NULL;
		}

		// Detach it from whatever it's standing on.
		DetachObjectStanding(pObject);
		DetachObjectsStandingOn(pObject);
        ::obj_RemoveNodeObjFromBsp(pObject);

		sm_DestroyServerData(pServerMgr, pObject);
        pObject->sd = NULL;
	}

	sm_TermExtraData(pServerMgr, pObject);

    // Free the DObject.
    g_ObjectMemory -= sizeof(DObject) + sizeof(SObjData);
	return om_DestroyObject(&pServerMgr->m_ObjectMgr, pObject);
}
// ----------------------------------------------------------------------- //
// Caching.
// ----------------------------------------------------------------------- //

DRESULT sm_StartCachingFiles(CServerMgr *pServerMgr, BOOL bBuildCacheList)
{
    HHASHITERATOR hIterator;
    HHASHELEMENT hElement;
	Model *pModel;

	// Clear our 'wanted sprite' list.
	pServerMgr->m_CacheListSize = 0;

	// Clear all sounds and models as not needed.
	pServerMgr->UntouchAllSoundData();

	hIterator = hs_GetFirstElement(pServerMgr->m_hModelTable);
    while(hIterator)
	{
        hElement = ::hs_GetNextElement(&hIterator);
		pModel = (Model*)hs_GetElementUserData(hElement);
		pModel->m_Flags &= ~MODELFLAG_CACHED;
	}

	// Ask the shell what it wants to have loaded.
    if(bBuildCacheList)
		pServerMgr->m_InternalFlags |= SFLAG_BUILDINGCACHELIST;
	else
		pServerMgr->m_InternalFlags &= ~SFLAG_BUILDINGCACHELIST;

    return DE_OK;
}


DRESULT sm_EndCachingFiles(CServerMgr *pServerMgr)
{
    DLink *pCur, *pListHead;
	ModelInstance *pInstance;
    Model *pModel;
    HHASHITERATOR hIterator;
    HHASHELEMENT hElement;

    pServerMgr->m_ClassMgr.m_pServerShell->CacheFiles(pServerMgr->m_ClassMgr.m_pServerShell);
	pServerMgr->m_InternalFlags &= ~SFLAG_BUILDINGCACHELIST;

    // Mark the models the objects use.
	pListHead = &pServerMgr->m_ObjectMgr.m_ObjectLists[OT_MODEL].m_Head;
			for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=(*pCur).m_pNext)
		{
			pInstance = (ModelInstance*)pCur->m_pData;
        ASSERT(pInstance->m_Object.m_ObjectType == OT_MODEL);   // (S) original ASSERT text (Mac Shogo)

        // Original Shogo ELF reads the instance model directly; no model-pointer local here.
        if(pInstance->m_AnimTracker.m_pModel)
            pInstance->m_AnimTracker.m_pModel->m_Flags |= MODELFLAG_CACHED;
}

    // Client-side objects share the model cache in the client build (Client.exe 0x117e0; absent from
    // Server.dll). Name (S): clienthack_TouchClientModels (Mac Shogo symbol, called from here).
#ifndef DE_SERVER_COMPILE
    clienthack_TouchClientModels();
#endif

	hIterator = hs_GetFirstElement(pServerMgr->m_hModelTable);
    while(hIterator)
{
        hElement = ::hs_GetNextElement(&hIterator);
		pModel = (Model*)hs_GetElementUserData(hElement);

        if(!(pModel->m_Flags & MODELFLAG_CACHED))
        {
            if(g_DebugLevel >= 2)
                dsi_PrintToConsole("Debug: Server caching out model %s", pModel->m_pFilename);

            model_Destroy(pModel);
				hs_RemoveElement(pServerMgr->m_hModelTable, hElement);
			}
		}

	sm_RemoveAllUnusedSoundData(pServerMgr);
    return DE_OK;
}


DRESULT sm_CacheEasyStuff(CServerMgr *pServerMgr)
{
    DLink *pListHead, *pCur;
    DObject *pObject;

	// Cache models.
	pListHead = &pServerMgr->m_ObjectMgr.m_ObjectLists[OT_MODEL].m_Head;
			for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=(*pCur).m_pNext)
	{
        pObject = (DObject*)pCur->m_pData;

        if(pObject->sd->m_pFile)
				sm_CacheFile(pServerMgr, FT_MODEL, sf_GetUsedFilename(&pServerMgr->m_FileMgr, pObject->sd->m_pFile));

        if(pObject->sd->m_pSkin)
            sm_CacheFile(pServerMgr, FT_TEXTURE, sf_GetUsedFilename(&pServerMgr->m_FileMgr, pObject->sd->m_pSkin));
	}

	// Cache sprites.
	pListHead = &pServerMgr->m_ObjectMgr.m_ObjectLists[OT_SPRITE].m_Head;
			for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=(*pCur).m_pNext)
	{
        pObject = (DObject*)pCur->m_pData;

        if(pObject->sd->m_pFile)
			sm_CacheFile(pServerMgr, FT_SPRITE, sf_GetUsedFilename(&pServerMgr->m_FileMgr, pObject->sd->m_pFile));
	}

    return DE_OK;
}
DRESULT     LoadObjects(CServerMgr *pServerMgr, DStream *pStream, char *pWorldName, DBOOL bAllObjects);  // S_Object.cpp 0x1f35a
DRESULT     CreateTheWorldObject(CServerMgr *pServerMgr);                // S_Object.cpp 0x1ec6f
void        clienthack_PreLoadWorld(char *pWorldName);  // Client.exe 0x11670 (ClientShell.cpp; OURS: name
                                                        // -- it hands the name to ClientShellDE::PreLoadWorld)


DRESULT CServerMgr::DoStartWorld(char *pWorldName, DDWORD flags, float curTime)
{
	char fileName[256];
	char *pExt;
	BOOL bKeepGeometry, bSwitchingWorlds, bBuildCacheList;
	DRESULT dResult;
	DStream *pStream;

	// Seed the random number generators.
	srand(543);
	m_ClassMgr.m_pServerShell->SRand(m_ClassMgr.m_pServerShell);

	// Is it the same world (so we can keep the geometry)?
	bKeepGeometry = FALSE;
	if((flags & LOADWORLD_NORELOADGEOMETRY) && m_pWorldFile)
	{
		strncpy(fileName, sf_GetUsedFilename(&m_FileMgr, m_pWorldFile), 253);
		_strupr(fileName);

		pExt = strstr(fileName, ".DAT");
		if(pExt)
			*pExt = 0;

		if(stricmp(pWorldName, fileName) == 0)
			bKeepGeometry = TRUE;
}

	bSwitchingWorlds = (m_State == SERV_RUNNINGWORLD);
	m_ClassMgr.m_pServerShell->PreStartWorld(m_ClassMgr.m_pServerShell, bSwitchingWorlds);
	if(bSwitchingWorlds)
		DoEndWorld(bKeepGeometry);

	memset(m_SkyObjects, 0xFF, sizeof(m_SkyObjects));
	m_GameTime = 0.0f;
	m_pChangeListHead = NULL;
	m_ChangedSoundTrackHead = NULL;
	dl_TieOff(&m_RemovedObjectHead);

	// Open the world file.
	sprintf(fileName, "%s.dat", pWorldName);
	pStream = sf_OpenFile(&m_FileMgr, fileName);
	if(!pStream)
	{
		sm_SetupError(this, DE_MISSINGWORLDFILE, pWorldName);
		RETURN_ERROR_PARAM(1, CServerMgr::DoStartWorld, DE_MISSINGWORLDFILE, pWorldName);
	}

	if(!sf_AddUsedFile(&m_FileMgr, fileName, 1, &m_pWorldFile))
	{
		sm_SetupError(this, DE_MISSINGWORLDFILE, pWorldName);
		RETURN_ERROR_PARAM(1, CServerMgr::DoStartWorld, DE_MISSINGWORLDFILE, pWorldName);
	}

#ifndef DE_SERVER_COMPILE
	clienthack_PreLoadWorld(pWorldName);
#endif

	if(bKeepGeometry)
{
		m_bTrackChanges = TRUE;
	}
	else
	{
		dResult = LoadWorld(pStream, pWorldName);
		if(dResult != DE_OK)
		{
			pStream->Release();
			return dResult;
	}
}

	bBuildCacheList = TRUE;
	if((flags & LOADWORLD_NORELOADGEOMETRY) && bKeepGeometry)
		bBuildCacheList = FALSE;
	sm_StartCachingFiles(this, bBuildCacheList);
	LoadObjects(this, pStream, pWorldName, flags & LOADWORLD_LOADWORLDOBJECTS);

	m_pWorld->m_pWorldStream = pStream;
	m_pWorld->m_bLoaded = TRUE;

	dResult = CreateTheWorldObject(this);
	if(dResult != DE_OK)
{
		DoEndWorld(FALSE);
		return dResult;
}

	dsi_PrintToConsole("Loaded world: %s", pWorldName);

	// Reset the timing.
	m_TargetTimeBase = curTime;
	m_nTargetTimeSteps = 0;
	m_TargetTime = 0.0f;
	m_FrameCode = 0;
	m_LastTargetTimeBase = 0.0f;
	m_GameTime = 0.0f;
	m_TimeOffset = 0.0f;
	m_LastTime = curTime;
	m_FrameTime = 0.0f;

	if(flags & LOADWORLD_RUNWORLD)
		DoRunWorld();

	return DE_OK;
}
DRESULT CServerMgr::DoRunWorld()
{
    if(!m_pWorld)
        RETURN_ERROR(1, CServerMgr::DoRunWorld, DE_NOTINWORLD);

	sm_CacheEasyStuff(this);
	sm_EndCachingFiles(this);

	m_State = SERV_RUNNINGWORLD;
	m_LastServerFPS = g_ServerFPS;

    m_ClassMgr.m_pServerShell->PostStartWorld(m_ClassMgr.m_pServerShell);

	sm_FinishUpdateFrame(this);
    dsi_PrintToConsole("Running world");
    return DE_OK;
}


void CServerMgr::DoEndWorld(BOOL bKeepGeometryAround)
{
    DLink *pCur, *pHead;
	Client *pClient;
    CPacket *pPacket;
    int i, j;

    // Reset the clients' outgoing packets.
    for(pCur = m_Clients.m_Head.m_pNext; pCur != &m_Clients.m_Head; pCur = pCur->m_pNext)
	{
		pClient = (Client*)pCur->m_pData;
        for(i=0; i < 2; i++)
		{
            for(j=0; j < 2; j++)
			{
				pPacket = pClient->m_PacketBufs[i][j].m_pPacket;
                pPacket->m_ReadWritePos = 1;
                pPacket->m_DataLen = 1;
		}
	}
}

    // Get rid of any objects with client references laying around.
	sm_RemoveOldClientRefObjects(this);

    // Clear the client reference list.
	sm_ClearClientReferenceList(this);

	// All clients go into WAITINGTOENTERWORLD state.
	pHead = &m_Clients.m_Head;
    for(pCur = pHead->m_pNext; pCur != pHead; pCur = pCur->m_pNext)
{
		sm_SetClientState(this, (Client*)pCur->m_pData, CLIENT_WAITINGTOENTERWORLD);
	}

	// Disassociate clients from their objects.
	s_DisassociateClientsFromObjects(this);

    // Remove all objects from the world.
    sm_RemoveAllObjectsFromWorld(this, FALSE);

    // Delete the sound data and instances
	sm_RemoveAllUnusedSoundTracks(this);

    DeleteTheWorldObject(this);

    if(m_pWorld)
{
        if(m_pWorld->m_pWorldStream)
            m_pWorld->m_pWorldStream->Release();

        if(!bKeepGeometryAround)
	{
            w_DestroyWorld(m_pWorld);
            m_pWorld = NULL;
	}
}

    m_bTrackChanges = FALSE;
    m_State = SERV_NOSTATE;
    dsi_PrintToConsole("World ended");

    sm_StopDemoRecord(this);
    sm_StopDemoPlayback(this);
}
void s_DisassociateClientsFromObjects(CServerMgr *pServerMgr)
{
    DLink *pListHead, *pCur;
    Client *pClient;

	pListHead = &pServerMgr->m_Clients.m_Head;
			for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=(*pCur).m_pNext)
	{
		pClient = (Client*)pCur->m_pData;

        if(pClient->m_pObject)
        {
            pClient->m_pObject->sd->m_pClient = NULL;
            pClient->m_pObject = NULL;
	}
    }
}


void CServerMgr::HandleCommandChanges(Client *pClient, BYTE *pCommands, int nCommands)
{
    int i;
    int command;

    for(i=0; i < nCommands; i++)
    {
        command = pCommands[i];
        if(pClient->m_Commands[pClient->m_iCurCommands][command])
            m_ClassMgr.m_pServerShell->OnCommandOn(m_ClassMgr.m_pServerShell, (HCLIENT)pClient, command);
        else
            m_ClassMgr.m_pServerShell->OnCommandOff(m_ClassMgr.m_pServerShell, (HCLIENT)pClient, command);
    }
}


#ifdef DE_CLIENT_COMPILE
// Client.exe 0x57790, 121 bytes.
CBaseDriver* CServerMgr::GetLocalDriver()
{
    uint32 i;

    for(i = 0; i < m_NetMgr.m_Drivers.GetSize(); i++)
    {
        if(strcmp(m_NetMgr.m_Drivers[i]->m_Name, "local") == 0)
            return m_NetMgr.m_Drivers[i];
    }

    return 0;
}
#endif

void CServerMgr::InternalGetPlayerName(Client *pClient, char *pStr, int nMaxLen)
{
    strncpy(pStr, pClient->m_Name, nMaxLen);
}


CServerEvent* CreateServerEvent(CServerMgr *pServerMgr, int type);        // S_Net.cpp 0x1e291

// Adds a sound (ServerDE::PlaySound): server-kept sounds become CSoundTracks, the rest a play-sound event.
DBOOL CServerMgr::AddSound(PlaySoundInfo *pPlaySoundInfo)
{
	CServerEvent *pEvent;
	CSoundData *pSoundData;
	CSoundTrack *pSoundTrack;
	UsedFile *pFile;

	pSoundData = NULL;

	if(!pPlaySoundInfo)
		return FALSE;

	// Need a world to compress positions...
	if(!g_pServerMgr->m_pWorld)
		return FALSE;

	// Check if sound attached to object and someone forgot the handle to the object...
	if((pPlaySoundInfo->m_dwFlags & PLAYSOUND_ATTACHED) && !pPlaySoundInfo->m_hObject)
		return FALSE;

	// Get pointer to file...
	if(!sf_AddUsedFile(&m_FileMgr, pPlaySoundInfo->m_szSoundName, 0, &pFile))
	{
		if(g_DebugLevel >= 2)
			dsi_PrintToConsole("Missing sound file %s", pPlaySoundInfo->m_szSoundName);
		return FALSE;
	}

	// Limit the radii...
	if(pPlaySoundInfo->m_dwFlags & (PLAYSOUND_AMBIENT | PLAYSOUND_3D))
	{
		pPlaySoundInfo->m_fOuterRadius = DCLAMP(pPlaySoundInfo->m_fOuterRadius, 1.0f, 65000.0f);
		pPlaySoundInfo->m_fInnerRadius = DCLAMP(pPlaySoundInfo->m_fInnerRadius, 1.0f, 65000.0f);
	}

	// Check if server needs to keep a reference to the sound...
	if(pPlaySoundInfo->m_dwFlags & (PLAYSOUND_GETHANDLE | PLAYSOUND_LOOP | PLAYSOUND_TIME | PLAYSOUND_TIMESYNC | PLAYSOUND_ATTACHED))
	{
		// Removed an invalid combination...
		if(pPlaySoundInfo->m_dwFlags & PLAYSOUND_ATTACHED)
			pPlaySoundInfo->m_dwFlags &= ~PLAYSOUND_CLIENTLOCAL;

		// Check if server needs to track the time...
		if(pPlaySoundInfo->m_dwFlags & (PLAYSOUND_TIME | PLAYSOUND_TIMESYNC | PLAYSOUND_ATTACHED) &&
			!(pPlaySoundInfo->m_dwFlags & PLAYSOUND_LOOP))
		{
			// Check if file data already read...
			pSoundData = GetSoundData(pFile);
			if(!pSoundData)
				return FALSE;
		}

		// Create the instance of the sound on the server...
		pSoundTrack = (CSoundTrack*)sb_Allocate(&m_SoundTrackBank);
		if(!pSoundTrack)
			return FALSE;

		// Set handle for caller...
		if(pPlaySoundInfo->m_dwFlags & PLAYSOUND_GETHANDLE)
			pPlaySoundInfo->m_hSound = (HSOUNDDE)pSoundTrack;
		else
			pPlaySoundInfo->m_hSound = NULL;

		// Initialize the soundtrack...
		if(!pSoundTrack->Init(pPlaySoundInfo, m_GameTime, pFile, pSoundData))
		{
			// Undo all of it...
			pPlaySoundInfo->m_hSound = NULL;
			sb_Free(&m_SoundTrackBank, pSoundTrack);
			return FALSE;
		}

		// Put in sound list...
		dl_AddHead(&m_SoundTrackList, &pSoundTrack->m_Link, pSoundTrack);
	}
	// Handle sound that the server doesn't need to care about...
	else
	{
		// Setup a sound event.
		pEvent = CreateServerEvent(this, EVENT_PLAYSOUND);
		memcpy(&pEvent->m_PlaySoundInfo, pPlaySoundInfo, sizeof(PlaySoundInfo));
		pEvent->m_pUsedFile = pFile;
	}

	return TRUE;
}
CSoundData* CServerMgr::FindSoundData(UsedFile *pFile)
{
    DLink *pCur;
	CSoundData *pSoundData;

    for(pCur=m_SoundDataList.m_Head.m_pNext; pCur != &m_SoundDataList.m_Head; pCur=(*pCur).m_pNext)
	{
		pSoundData = (CSoundData*)pCur->m_pData;
        if(pSoundData->m_pFile == pFile)
			return pSoundData;
	}

    return NULL;
}


CSoundData* CServerMgr::GetSoundData(UsedFile *pFile)
{
	CSoundData *pSoundData;
    DStream *pStream;
	char *pFilename;
    DBOOL bResult;

	// Already loaded?
	pSoundData = FindSoundData(pFile);
    if(!pSoundData)
	{
		pFilename = sf_GetUsedFilename(&m_FileMgr, pFile);
        if(pFile)
		{
			pStream = sf_OpenFile(&m_FileMgr, pFilename);
            if(pStream)
			{
				pSoundData = (CSoundData*)sb_Allocate(&m_SoundDataBank);
				bResult = pSoundData->Init(pFile, pStream, pFile->m_FileSize);
				pStream->Release();

                if(!bResult)
				{
					sb_Free(&m_SoundDataBank, pSoundData);
                    return NULL;
				}

				dl_AddHead(&m_SoundDataList, &pSoundData->m_Link, pSoundData);
			}
		}
	}

	return pSoundData;
}


void        SendServerMessage(CServerMgr *pServerMgr, DBYTE msgID, CPacket *pPacket, DDWORD flags);    // S_Net.cpp 0x1e0a8 (void: strict definition)

// Prints a message on all the clients' consoles.
void BPrint(char *pMsg, ...)
{
	char msg[500];
	va_list marker;
	CPacketRef cPacket;

	if(g_pServerMgr)
	{
	va_start(marker, pMsg);
	vsprintf(msg, pMsg, marker);
	va_end(marker);

		cPacket = packet_Get();
		cPacket->WriteType((DBYTE)0);
		cPacket->WriteString(msg);
		SendServerMessage(g_pServerMgr, 13, cPacket, MESSAGE_GUARANTEED);
	}
}


DRESULT sm_CreateNewID(CServerMgr *pServerMgr, DLink **pID)
{
    DLink *pRet;
    DRecord dRecord;

    if(pServerMgr->m_nAllocatedIDs + 1 >= SM_MAX_ALLOCATED_IDS)
		RETURN_ERROR(1, sm_CreateNewID, LT_ERROR);

    *pID = NULL;
	pRet = g_DLinkBank.Allocate();

	pRet->m_pData = (void*)pServerMgr->m_nAllocatedIDs;
	++pServerMgr->m_nAllocatedIDs;

	dl_Insert(&pServerMgr->m_FreeIDs, pRet);

	// Make sure the object map has space.
	dRecord.m_nRecordType = 0;
    dRecord.m_pRecordData = NULL;
	pServerMgr->m_ObjectMap.Append(dRecord);

	*pID = pRet;
    return DE_OK;
}


DRESULT sm_SetupError(CServerMgr *pServerMgr, DRESULT theError, ...)
{
	va_list marker;
    DRESULT dResult;

	va_start(marker, theError);
	dResult = dsi_SetupMessage(pServerMgr->m_ErrorString, MAX_ERRORSTRING_LEN, theError, marker);
	va_end(marker);

	pServerMgr->m_LastErrorCode = theError;
	return dResult;
}


DRESULT sm_CheckObjectIntegrity(CServerMgr *pServerMgr)
{
    DLink *pListHead, *pCur;
    DObject *pObj;

	pListHead = &pServerMgr->m_Objects.m_Head;
			for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=(*pCur).m_pNext)
	{
        pObj = (DObject*)pCur->m_pData;

        if(pServerMgr->m_ObjectMap[pObj->m_ObjectID].m_nRecordType != RECORDTYPE_LTOBJECT ||
			!pServerMgr->m_ObjectMap[pObj->m_ObjectID].m_pRecordData)
		{
            RETURN_ERROR_PARAM(1, sm_CheckObjectIntegrity, DE_ERROR, pObj->sd->m_pClass->m_ClassName);
		}
	}

    return DE_OK;
}


void CServerMgr::UntouchAllSoundData()
{
    DLink *pCur, *pNext;
	CSoundData *pSoundData;

	pCur = m_SoundDataList.m_Head.m_pNext;
    while(pCur != &m_SoundDataList.m_Head)
	{
		pNext = pCur->m_pNext;
		pSoundData = (CSoundData*)pCur->m_pData;
        pSoundData->m_dwFlags &= ~SOUNDDATAFLAG_TOUCHED;
		pCur = pNext;
	}
}


void sm_RemoveAllSounds(CServerMgr *pServerMgr)
{
    DLink *pCur, *pNext;
	CSoundData *pSoundData;

	// Remove sound instances.
	sm_RemoveAllSoundInstances(pServerMgr);

	// Uninit sound stuff.
	pCur = pServerMgr->m_SoundDataList.m_Head.m_pNext;
    while(pCur != &pServerMgr->m_SoundDataList.m_Head)
	{
		pNext = pCur->m_pNext;
		pSoundData = (CSoundData*)pCur->m_pData;
		sb_Free(&pServerMgr->m_SoundDataBank, pSoundData);
		pCur = pNext;
	}
	dl_InitList(&pServerMgr->m_SoundDataList);
}


void sm_RemoveAllUnusedSoundData(CServerMgr *pServerMgr)
{
    DLink *pCur;
	CSoundData *pSoundData;

	// Remove untouched sounddata
	pCur = pServerMgr->m_SoundDataList.m_Head.m_pNext;
    while(pCur != &pServerMgr->m_SoundDataList.m_Head)
	{
		pSoundData = (CSoundData*)pCur->m_pData;
		pCur = pCur->m_pNext;
        if(pSoundData->m_dwFlags & SOUNDDATAFLAG_TOUCHED)
			continue;

		dl_RemoveAt(&pServerMgr->m_SoundDataList, &pSoundData->m_Link);
		pSoundData->Term();
		sb_Free(&pServerMgr->m_SoundDataBank, pSoundData);
	}
}


void sm_RemoveAllUnusedSoundTracks(CServerMgr *pServerMgr)
{
    DLink *pCurInstance;
	CSoundTrack *pSoundInstance;

	// Remove any sound instances that aren't being held onto by handles
	pCurInstance = pServerMgr->m_SoundTrackList.m_Head.m_pNext;
    while(pCurInstance != &pServerMgr->m_SoundTrackList.m_Head)
	{
		pSoundInstance = (CSoundTrack*)pCurInstance->m_pData;
		pCurInstance = pCurInstance->m_pNext;

		// Report instances that still have handles on them.
        if(pSoundInstance->m_dwFlags & PLAYSOUND_GETHANDLE)
		{
            if(g_DebugLevel >= 3)
			{
                if(pSoundInstance->m_pFile)
				{
                    dsi_PrintToConsole("Unfreed sound file (server) %s",
						sf_GetUsedFilename(&pServerMgr->m_FileMgr, pSoundInstance->m_pFile));
				}
			}
		}

		// Remove the instance...
		dl_RemoveAt(&pServerMgr->m_SoundTrackList, &pSoundInstance->m_Link);
        pSoundInstance->Term();
		sb_Free(&pServerMgr->m_SoundTrackBank, pSoundInstance);
	}
}


void sm_RemoveAllSoundInstances(CServerMgr *pServerMgr)
{
    DLink *pCur, *pNext;
	CSoundTrack *pSoundTrack;

	pCur = pServerMgr->m_SoundTrackList.m_Head.m_pNext;
    while(pCur != &pServerMgr->m_SoundTrackList.m_Head)
	{
		pNext = pCur->m_pNext;
		pSoundTrack = (CSoundTrack*)pCur->m_pData;

        pSoundTrack->Term();
		sb_Free(&pServerMgr->m_SoundTrackBank, pSoundTrack);

		pCur = pNext;
	}
	dl_InitList(&pServerMgr->m_SoundTrackList);
}


void sm_ClearAutoDeactivate(CServerMgr *pServerMgr)
{
    DLink *pCur;
    DObject *pObj;

    pCur = pServerMgr->m_Objects.m_Head.m_pNext;
    while(pCur != &pServerMgr->m_Objects.m_Head)
	{
        pObj = (DObject*)pCur->m_pData;
		pCur = pCur->m_pNext;

        if(pObj->sd)
		{
			pObj->sd->m_fDeactivateTimer = pObj->sd->m_fDeactivationTime;

            if(pObj->m_InternalFlags & IFLAG_AUTODEACTIVATED)
				sm_SetObjectStateFlags(pServerMgr, pObj, pObj->m_InternalFlags & IFLAG_INACTIVE_TICK_MASK);

            if(g_bAutoDeactivate && pObj->m_WTLink.m_pNext == &pObj->m_WTLink)
                obj_AddNodeObjToBsp(pServerMgr->m_pWorld->m_pWorldBsp, pObj, &pObj->m_Pos, pObj->m_Radius);
		}
	}
}


// ----------------------------------------------------------------------- //
// Visibility queries (visit_pvs.cpp's interface; declarations as in s_client.cpp, OURS).
// ----------------------------------------------------------------------- //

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
void        AddServerObjects(FastNode_t *pNode, DObject** &pObjects, int &nObjects);    // 0x2b8cf (S)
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
        m_PortalTest = &DummyPortalTest;
        m_pUserData = NULL;
    }

    FastNode_t      *m_pViewNode;   // +0x00
    DDWORD          m_Unk_04;       // +0x04 the world BSP (sm_IterateVisList)
    VisitObjectFn   m_ObjectCallback;   // +0x08
    VisitLeafFn     m_LeafCallback; // +0x0c
    AddObjectsFn    m_AddObjects;   // +0x10
    PortalTestFn    m_PortalTest;   // +0x14
    void            *m_pUserData;   // +0x18
    D_WORD          m_VisitCode;    // +0x1c
};
extern VisitPVSRequest *g_pCurVisitRequest;     // Server.dll 0x4f5f8 (visit_pvs.cpp; OURS: name)
void        VisitPVS(VisitPVSRequest *pRequest);                 // visit_pvs.cpp 0x2b91f (S)

// The world BSP (world.h; Shogo Linux Node_t; layout OURS from FindPointInTree; as in s_client.cpp).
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

// The BSP leaf's node containing the point (world.h inline; Client.exe expands it here).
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
        pRoot = *(pRoot->m_Sides + (dot >= -0.0001f));
	}
}
D_WORD      om_IncFrameCode(ObjectMgr *pMgr);                    // objectmgr.cpp 0x1aed3 (S)
DRESULT     sm_IterateVisList(CServerMgr *pServerMgr, VisitPVSRequest *pRequest);
void        sm_ActivateObject(DObject *pObj, void *pUser);


// Wakes up the objects that can see pObj (Shogo Linux name).
void sm_PingObjectsFromObject(CServerMgr *pServerMgr, DObject *pObj)
{
	VisitPVSRequest request;
	FastNode_t *pNode;

	if(g_bAutoDeactivate && pServerMgr->m_pWorld)
	{
		pNode = FindPointInTree(pServerMgr->m_pWorld->m_pWorldBsp->m_RootNode, &pObj->m_Pos);
		if(pNode)
		{
			request.m_pViewNode = pNode;
			request.m_ObjectCallback = sm_ActivateObject;
			request.m_AddObjects = AddServerObjects;
			sm_IterateVisList(pServerMgr, &request);
		}
	}
}


// LT1: the vis-query callback gets the DObject directly and contains the timer reset (AVP2 splits
// it into sm_ActivateObject + sm_ResetDeactivateTimer).
void sm_ActivateObject(DObject *pObj, void *pUser)
{
    if(pObj->sd->m_fDeactivationTime > 0.0f)
		pObj->sd->m_fDeactivateTimer = g_pServerMgr->m_FrameTime + pObj->sd->m_fDeactivationTime;
	else
		pObj->sd->m_fDeactivateTimer = pObj->sd->m_fDeactivationTime;

    if(pObj->m_InternalFlags & IFLAG_AUTODEACTIVATED)
		sm_SetObjectStateFlags(g_pServerMgr, pObj, pObj->m_InternalFlags & IFLAG_INACTIVE_TICK_MASK);
}


struct WorldPortal_t                // WorldBsp_t::m_Portals (0x24 bytes; OURS: name and layout)
{
    BYTE            m_Unk_00[6];
    D_WORD          m_Flags;        // +0x06 (A m_Flags)
    D_WORD          m_Index;        // +0x08 [STRICT sm_SetPortalFlags: sent to the clients] (name ours)
    BYTE            m_Unk_0A[0x24 - 0xa];
};
WorldPortal_t*  w_FindPortal(WorldBsp *pBsp, char *pName);               // de_mainworld.cpp 0x7dcd (S)
void        SendToClientsInWorld(CServerMgr *pServerMgr, DBYTE msgID, CPacket *pPacket);    // S_Net.cpp
DDWORD      sm_AddOrQueueClientMessage(CServerMgr *pServerMgr, Client *pClient, DBYTE packetID,
                                       CPacket *pPacket, DDWORD flags);  // S_Net.cpp 0x1e15d
DRESULT     se_GetModel(CServerMgr *pServerMgr, char *pFilename, Model **ppModel);  // server_extradata.cpp
extern int  g_CV_CacheFiles;                // Server.dll 0x47c20 (A) name

// The engine's cache list entries (CServerMgr::m_CacheList; as in s_client.cpp; OURS: name; members (A)).
typedef struct CachedFile_t
	{
    D_WORD          m_FileType;
    D_WORD          m_FileID;
} CachedFile;


DRESULT sm_SetPortalFlags(CServerMgr *pServerMgr, char *pPortalName, DDWORD flags)
{
	WorldPortal_t *pPortal;
	CPacketRef cPacket;

	if(!g_pServerMgr->m_pWorld)
		RETURN_ERROR(1, ServerDE::SetPortalFlags, DE_NOTINWORLD);

	pPortal = w_FindPortal(g_pServerMgr->m_pWorld->m_pWorldBsp, pPortalName);
	if(!pPortal)
		RETURN_ERROR(1, ServerDE::SetPortalFlags, DE_NOTFOUND);

	flags &= 1;
	if((D_WORD)flags != pPortal->m_Flags)
	{
		// Tell the clients.
		cPacket = packet_Get();
		cPacket->WriteType(pPortal->m_Index);
		cPacket->WriteType((DBYTE)flags);
		SendToClientsInWorld(g_pServerMgr, 19, cPacket);
}

	pPortal->m_Flags = (D_WORD)flags;
	return DE_OK;
}


DRESULT sm_IterateVisList(CServerMgr *pServerMgr, VisitPVSRequest *pRequest)
{
	if(!pServerMgr->m_pWorld)
		RETURN_ERROR(1, ServerDE::sm_IterateVisList, DE_ERROR);

	pRequest->m_VisitCode = om_IncFrameCode(&pServerMgr->m_ObjectMgr);
	pRequest->m_Unk_04 = (DDWORD)pServerMgr->m_pWorld->m_pWorldBsp;
	VisitPVS(pRequest);
	return DE_OK;
}


// What sm_SendToVisibleClients hands its callbacks (OURS: name; members (A)).
struct SendToVisibleInfo
{
	CServerMgr	*m_pServerMgr;		// 0x00
	CPacket		*m_pPacket;			// 0x04
	BOOL		m_bOnlyIfVisible;	// 0x08
	DBYTE		m_MsgID;			// 0x0c
	DDWORD		m_Flags;			// 0x10
};

void sm_AddObjectsWithClients(FastNode_t *pNode, DObject** &pObjects, int &nObjects);
void sm_SendClientInfo(DObject *pObj, void *pUser);


DRESULT sm_SendToVisibleClients(CServerMgr *pServerMgr, DBYTE msgID, CPacket *pPacket, BOOL bOnlyIfVisible,
	DVector *pPos, DDWORD flags)
{
	VisitPVSRequest request;
	SendToVisibleInfo info;
	Client *pClient;
	FastNode_t *pNode; // OURS name; separate FindPointInTree result in original Shogo ELF.

	if(pServerMgr->m_Clients.m_nElements)
	{
		// Don't bother with a vis query if the only client is local.
		if(pServerMgr->m_Clients.m_nElements == 1)
		{
			pClient = (Client*)pServerMgr->m_Clients.m_Head.m_pNext->m_pData;
			if(pClient->m_ClientFlags & CFLAG_LOCAL)
			{
				sm_AddOrQueueClientMessage(pServerMgr, pClient, msgID, pPacket, flags);
				return DE_OK;
			}
		}

		pNode = FindPointInTree(pServerMgr->m_pWorld->m_pWorldBsp->m_RootNode, pPos);

		info.m_pServerMgr = pServerMgr;
		info.m_pPacket = pPacket;
		info.m_bOnlyIfVisible = bOnlyIfVisible;
		info.m_MsgID = msgID;
		info.m_Flags = flags;

		request.m_AddObjects = sm_AddObjectsWithClients;
		request.m_ObjectCallback = sm_SendClientInfo;
		request.m_pUserData = &info;
		request.m_pViewNode = pNode;
		sm_IterateVisList(pServerMgr, &request);
	}

	return DE_OK;
}


void sm_AddObjectsWithClients(FastNode_t *pNode, DObject** &pObjects, int &nObjects)
{
	DLink *pCur;
	DObject *pObj;

	for(pCur=pNode->m_Objects.m_pNext; pCur != &pNode->m_Objects; pCur=(*pCur).m_pNext)
	{
		pObj = (DObject*)pCur->m_pData;
		if(!pObj->sd)
			return;

		if(pObj->sd->m_pClient && pObj->m_WTFrameCode != g_pCurVisitRequest->m_VisitCode)
{
			pObjects[nObjects] = pObj;
			nObjects++;
						}
					}
				}


void sm_SendClientInfo(DObject *pObj, void *pUser)
			{
	SendToVisibleInfo *pInfo;

	pInfo = (SendToVisibleInfo*)pUser;
	sm_AddOrQueueClientMessage(pInfo->m_pServerMgr, pObj->sd->m_pClient, pInfo->m_MsgID, pInfo->m_pPacket, pInfo->m_Flags);
}


DRESULT sm_CacheFile(CServerMgr *pServerMgr, DDWORD fileType, char *pFilename)
{
	UsedFile *pFile;
	Model *pModel;
	CSoundData *pSoundData;
	CachedFile *pNew;
	DDWORD i, newSize;

	if(!g_CV_CacheFiles)
		return DE_OK;

	if(!pFilename)
		RETURN_ERROR(1, ServerDE::CacheFile, LT_ERROR);

	if(!(pServerMgr->m_InternalFlags & SFLAG_BUILDINGCACHELIST))
		RETURN_ERROR(1, ServerDE::CacheFile, LT_ERROR);

	switch(fileType)
	{
		case FT_MODEL:
		{
			if(se_GetModel(pServerMgr, pFilename, &pModel) == DE_OK)
				{
					pModel->m_Flags |= MODELFLAG_CACHED;
#ifndef DE_SERVER_COMPILE
				clienthack_Ping(1);
#endif
			}
			else
			{
				RETURN_ERROR_PARAM(1, ServerDE::CacheFile, DE_NOTFOUND, pFilename);
			}
		}
		break;

		case FT_SPRITE:
		case FT_TEXTURE:
		{
			if(!sf_AddUsedFile(&pServerMgr->m_FileMgr, pFilename, 0, &pFile))
				RETURN_ERROR_PARAM(1, ServerDE::CacheFile, DE_NOTFOUND, pFilename);

			// Don't add duplicates..
			for(i=0; i < pServerMgr->m_CacheListSize; i++)
			{
				if(((CachedFile*)pServerMgr->m_CacheList)[i].m_FileID == pFile->m_FileID)
					return DE_OK;
			}

			// Expand the list if necessary
			if(pServerMgr->m_CacheListSize == pServerMgr->m_CacheListAllocedSize)
			{
		newSize = pServerMgr->m_CacheListAllocedSize + 20;
				pNew = (CachedFile*)dalloc(sizeof(CachedFile) * newSize);
				memcpy(pNew, pServerMgr->m_CacheList, sizeof(CachedFile) * pServerMgr->m_CacheListAllocedSize);
		dfree(pServerMgr->m_CacheList);
		pServerMgr->m_CacheList = pNew;
		pServerMgr->m_CacheListAllocedSize = newSize;
			}

			((CachedFile*)pServerMgr->m_CacheList)[pServerMgr->m_CacheListSize].m_FileID = (D_WORD)pFile->m_FileID;
			((CachedFile*)pServerMgr->m_CacheList)[pServerMgr->m_CacheListSize].m_FileType = (D_WORD)fileType;
	pServerMgr->m_CacheListSize++;
		}
		break;

		case FT_SOUND:
		{
			if(!sf_AddUsedFile(&pServerMgr->m_FileMgr, pFilename, 0, &pFile))
				RETURN_ERROR_PARAM(1, ServerDE::CacheFile, DE_NOTFOUND, pFilename);

				pSoundData = pServerMgr->GetSoundData(pFile);
			if(pSoundData)
				pSoundData->m_dwFlags |= 1;
		}
		break;
	}

	return DE_OK;
}


CPacket* CServerMgr::GetPacket()
{
	CPacketRef cPacket;

	cPacket = packet_Get();
	cPacket->m_Message.m_Unknown04 = (DDWORD)m_pMessageHelper;
	cPacket->AddRef();
	return cPacket;
}


void CServerMgr::SetupPacket(CPacket *pPacket)
{
	pPacket->m_Message.m_Unknown04 = (DDWORD)m_pMessageHelper;
}


DRESULT sm_CreateNewIDPlaceholderNeverDefined();   // (no-op declaration; keeps the list above readable)

