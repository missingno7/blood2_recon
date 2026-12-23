// Server demo recording and playback. Original file name unknown.
// OURS: file, record types, and helper names. The PlayDemo command names sm_PlayDemo.
// Reconstructed source, not original Monolith source.
// Demo files start with a DWORD world-name length (at most 250) and the name.
// Records carry a byte type, a word length, and a payload (at most eight bytes on read).
// Client IDs and frame values in the file are words.
// The shipped build never opens m_pDemoFile for recording.
#include <stdio.h>
#include <string.h>
#include "servermgr_lt1.h"
#include "de_memory.h"
#include "server_de.h"

#define DEMOREC_CLIENTENTER     0
#define DEMOREC_CLIENTEXIT      1
#define DEMOREC_FRAME           2
#define DEMOREC_PACKET          3
#define DEMOREC_END             4

#define SIFLAG_PLAYINGDEMO      (1<<2)  // CServerMgr::m_InternalFlags (ours: names)
#define SIFLAG_TIMEDEMO         (1<<3)
#define CFLAG_VIRTUAL           (1<<6)  // (A) a client created by demo playback

#define DEMO_MAXWORLDNAMELEN    250
#define DEMO_MAXRECORDLEN       8U

extern ServerPacketHandlerFn g_ServerHandlers[256];             // S_Net.cpp
Client* sm_FindClientByVirtualID(CServerMgr *pServerMgr, D_WORD id);   // OURS: name. Server.dll 0x1d3f3.
DRESULT sm_ReadDemoRecord(CServerMgr *pServerMgr, void *pData, DBYTE *pType, D_WORD *pLen);


// Reads len bytes. Returns DE_ERROR if the demo ends first.
DRESULT sm_ReadDemoData(CServerMgr *pServerMgr, void *pData, int len)
{
	if((int)(pServerMgr->m_pDemoEnd - pServerMgr->m_pDemoPos) < len)
		return DE_ERROR;

	memcpy(pData, pServerMgr->m_pDemoPos, len);
	pServerMgr->m_pDemoPos += len;
	return DE_OK;
}


DRESULT sm_WriteDemoRecord(CServerMgr *pServerMgr, DBYTE type, void *pData, D_WORD len)
{
	if(!pServerMgr->m_pDemoFile)
		return DE_OK;

	fwrite(&type, sizeof(type), 1, pServerMgr->m_pDemoFile);
	fwrite(&len, sizeof(len), 1, pServerMgr->m_pDemoFile);
	fwrite(pData, len, 1, pServerMgr->m_pDemoFile);

	return DE_OK;
}


DRESULT sm_StopDemoRecord(CServerMgr *pServerMgr)
{
	if(!pServerMgr->m_pDemoFile)
		return DE_OK;

	sm_WriteDemoRecord(pServerMgr, DEMOREC_END, NULL, 0);
	fclose(pServerMgr->m_pDemoFile);
	pServerMgr->m_pDemoFile = NULL;

	return DE_OK;
}


DRESULT sm_DemoRecordClientEnter(CServerMgr *pServerMgr, Client *pClient)
{
	D_WORD id[1];

	if(!pServerMgr->m_pDemoFile)
		return DE_OK;

	id[0] = pClient->m_ClientID;
	sm_WriteDemoRecord(pServerMgr, DEMOREC_CLIENTENTER, id, sizeof(id));

	return DE_OK;
}


DRESULT sm_DemoRecordClientExit(CServerMgr *pServerMgr, Client *pClient)
{
	D_WORD id[1];

	if(!pServerMgr->m_pDemoFile)
		return DE_OK;

	id[0] = pClient->m_ClientID;
	sm_WriteDemoRecord(pServerMgr, DEMOREC_CLIENTEXIT, id, sizeof(id));

	return DE_OK;
}


// OURS: names. Shogo debug shares this layout between recording and playback.
struct DemoRecord
{
	D_WORD		m_Data;
	CPacketRef	m_pPacket;
};


// Original packet recording writes m_Len minus 0x3f8 bytes of the record wrapper.
DRESULT sm_DemoRecordPacket(CServerMgr *pServerMgr, Client *pClient, CPacket *pPacket)
{
	DemoRecord rec;

	if(!pServerMgr->m_pDemoFile)
		return DE_OK;

	rec.m_pPacket = packet_Get();
	rec.m_Data = pClient->m_ClientID;
	rec.m_pPacket->m_Len = pPacket->m_Len;
	memcpy(rec.m_pPacket->m_Data.GetArray(), pPacket->m_Data.GetArray(), pPacket->m_Len);
	sm_WriteDemoRecord(pServerMgr, DEMOREC_PACKET, &rec, (D_WORD)(pPacket->m_Len - 0x3f8));
	return DE_OK;
}


DRESULT sm_DemoRecordFrame(CServerMgr *pServerMgr, DDWORD frameTime)
{
	D_WORD data[1];

	if(!pServerMgr->m_pDemoFile)
		return DE_OK;

	data[0] = frameTime;
	sm_WriteDemoRecord(pServerMgr, DEMOREC_FRAME, data, sizeof(data));

	return DE_OK;
}


// Loads a demo file and starts its world (console commands PlayDemo / timedemo).
DRESULT sm_PlayDemo(CServerMgr *pServerMgr, char *pFilename, BOOL bTimeDemo)
{
	FILE *fp;
	DDWORD fileLen;
	int nameLen;
	char worldName[256];

	pServerMgr->DoEndWorld(FALSE);

	fp = fopen(pFilename, "rb");
	if(!fp)
	{
		dsi_PrintToConsole("Couldn't load demo file: %s.", pFilename);
		return DE_ERROR;
	}

	fseek(fp, 0, SEEK_END);
	fileLen = ftell(fp);
	fseek(fp, 0, SEEK_SET);

	pServerMgr->m_pDemoBuffer = (DBYTE*)dalloc(fileLen);
	if(pServerMgr->m_pDemoBuffer)
	{
		pServerMgr->m_pDemoEnd = pServerMgr->m_pDemoBuffer + fileLen;
		pServerMgr->m_pDemoPos = pServerMgr->m_pDemoBuffer;
		fread(pServerMgr->m_pDemoBuffer, fileLen, 1, fp);
	}

	fclose(fp);

	if(sm_ReadDemoData(pServerMgr, &nameLen, sizeof(nameLen)) != DE_OK || nameLen > DEMO_MAXWORLDNAMELEN ||
		sm_ReadDemoData(pServerMgr, worldName, nameLen) != DE_OK)
	{
		dsi_PrintToConsole("%s is an invalid demo file.", pFilename);
		return DE_ERROR;
	}

	worldName[nameLen] = 0;

	pServerMgr->m_DemoStartTime = time_GetTime();
	pServerMgr->m_InternalFlags |= SIFLAG_PLAYINGDEMO;
	pServerMgr->m_DemoFramesRemaining = 0;
	if(bTimeDemo)
		pServerMgr->m_InternalFlags |= SIFLAG_TIMEDEMO;

	return pServerMgr->DoStartWorld(worldName, LOADWORLD_LOADWORLDOBJECTS | LOADWORLD_RUNWORLD, time_GetTime());
}


void sm_FreeDemoBuffer(CServerMgr *pServerMgr)
{
	pServerMgr->m_InternalFlags &= ~SIFLAG_PLAYINGDEMO;
	if(pServerMgr->m_pDemoBuffer)
	{
		dfree(pServerMgr->m_pDemoBuffer);
		pServerMgr->m_pDemoEnd = NULL;
		pServerMgr->m_pDemoPos = NULL;
		pServerMgr->m_pDemoBuffer = NULL;
	}
}


DRESULT sm_StopDemoPlayback(CServerMgr *pServerMgr)
{
	DLink *pCur, *pNext;
	Client *pClient;

	if(pServerMgr->m_pDemoBuffer)
	{
		dsi_PrintToConsole("Played back in %.2f seconds.", time_GetTime() - pServerMgr->m_DemoStartTime);
	}

	// Remove the clients the demo created.
	pCur = pServerMgr->m_Clients.m_Head.m_pNext;
	while(pCur != &pServerMgr->m_Clients.m_Head)
	{
		pNext = pCur->m_pNext;
		pClient = (Client*)pCur->m_pData;

		if(pClient->m_ClientFlags & CFLAG_VIRTUAL)
			sm_RemoveClient(pServerMgr, pClient);
		pCur = pNext;
	}

	sm_FreeDemoBuffer(pServerMgr);
	return DE_OK;
}


// OURS: name. Shogo has a call here too.
static inline DDWORD DemoBytesRemaining(CServerMgr *pServerMgr)
{
	return pServerMgr->m_pDemoEnd - pServerMgr->m_pDemoPos;
}

// Reads the next record (frees the demo and returns 1 if it is broken).
DRESULT sm_ReadDemoRecord(CServerMgr *pServerMgr, void *pData, DBYTE *pType, D_WORD *pLen)
{
	DBYTE type;
	D_WORD len;

	if(sm_ReadDemoData(pServerMgr, &type, sizeof(type)) != DE_OK ||
		sm_ReadDemoData(pServerMgr, &len, sizeof(len)) != DE_OK)
	{
		sm_FreeDemoBuffer(pServerMgr);
		return DE_ERROR;
	}

	if(len > DEMO_MAXRECORDLEN || type > DEMOREC_END || DemoBytesRemaining(pServerMgr) < len)
	{
		sm_FreeDemoBuffer(pServerMgr);
		return DE_ERROR;
	}

	if(sm_ReadDemoData(pServerMgr, pData, len) != DE_OK)
	{
		sm_FreeDemoBuffer(pServerMgr);
		return DE_ERROR;
	}

	*pType = type;
	*pLen = len;
	return DE_OK;
}


// Plays the demo's records up to the next frame record (whose word goes to *pFrameTime); 2 at its end.
DRESULT sm_UpdateDemoPlayback(CServerMgr *pServerMgr, DDWORD *pFrameTime)
{
	DemoRecord rec;
	D_WORD len;
	DBYTE type;
	DRESULT dResult;
	Client *pClient;

	*pFrameTime = 0;
	if(!pServerMgr->m_pDemoBuffer)
		return DE_OK;

	while((dResult = sm_ReadDemoRecord(pServerMgr, &rec, &type, &len)) == DE_OK)
	{
		switch(type)
		{
			case DEMOREC_CLIENTENTER:
			{
				pClient = sm_OnNewConnection(pServerMgr, NULL, FALSE);
				pClient->m_VirtualID = (D_WORD)rec.m_Data;
				pClient->m_ClientFlags |= CFLAG_VIRTUAL;
			}
			break;

			case DEMOREC_CLIENTEXIT:
			{
				pClient = sm_FindClientByVirtualID(pServerMgr, (D_WORD)rec.m_Data);
				sm_RemoveClient(pServerMgr, pClient);
			}
			break;

			case DEMOREC_FRAME:
			{
				*pFrameTime = (D_WORD)rec.m_Data;
				return DE_OK;
			}

			case DEMOREC_PACKET:
			{
				pClient = sm_FindClientByVirtualID(pServerMgr, (D_WORD)rec.m_Data);
				if(pClient)
				{
					rec.m_pPacket->m_pSender = NULL;
					rec.m_pPacket->m_ReadWritePos = 1;
					if(g_ServerHandlers[rec.m_pPacket->GetPacketID()])
						g_ServerHandlers[rec.m_pPacket->GetPacketID()](pServerMgr, rec.m_pPacket, pClient);
				}
			}
			break;

			case DEMOREC_END:
			{
				sm_StopDemoPlayback(pServerMgr);
				return DE_FINISHED;
			}
		}
	}

	return dResult;
}
