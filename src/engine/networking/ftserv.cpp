// OURS: expose existing LT1 typed packet members; call forms evidenced by Shogo Mac fts_WriteFileDesc / fts_ProcessPacket.
#define __PACKET_ACCESSORS__
#define __LMESSAGE_PACKET_ACCESSORS__
// ftserv.cpp -- LT1 server-side file transfer (Blood II Server.dll 0xaee4.., Client.exe 0x23730..).
//
// RECONSTRUCTED SOURCE -- back-evolved from the original Jupiter runtime/shared/src/ftserv.cpp to LT1:
// unit order, function set and LT1 signatures from the Shogo Linux server.dll symbols (fts_FindFileToSend,
// fts_FindFileByID, fts_RemoveFile, fts_MaybeSendDataBlock, fts_Init .. fts_Update, fts_FileDescLen,
// fts_WriteFileDesc(FTServ_t*, FTFile_t*, CPacket*), fts_SendFileDesc(FTServ_t*, FTFile_t*, CPacket*));
// LT1 packets are SmartPointer<CPacket> from packet_Get() with the packet ID in m_Data[0].
// fts_SetServerFlags / fts_GetServerFlags (Shogo Linux, Jupiter) have no body in either Blood II image:
// unreferenced, not linked. FTServ_t / FTFile_t layouts and the local CPacketRef names are OURS.
#include <string.h>
#include "servermgr_lt1.h"
#include "Packet.h"
#include "StringHolder.h"
#include "object_bank.h"

#define NUM_UNVERIFIED_BLOCKS   6

#define STC_FILEDESC            50
#define STC_CANCELFILETRANSFER  52
#define STC_FILEBLOCK           53
#define CTS_FILESTATUS          54
#define CTS_DATARECEIVED        56

#define FTSTATE_NONE            0
#define FTSTATE_TRANSFERRING    1

#define FFLAG_NEEDED            1
#define FFLAG_SENDWAIT          2
#define FFLAG_CLIENTWANTS       2
#define FFLAG_TRANSFERRING      4

#define FTSFLAG_ONLYSENDNEEDED      1
#define FTSFLAG_DONTSENDANYTHING    2
#define FTSFLAG_LOCAL               4

#define TODO_RETURN             0
#define TODO_REMOVEFILE         1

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

struct FTFile_t
{
	DLink	m_Link;
	DDWORD	m_FileID;
	DDWORD	m_FileSize;
	char	*m_Filename;
	D_WORD	m_Flags;
};

struct FTServ_t
{
	CStringHolder		m_Strings;
	ObjectBank<FTFile_t>	m_FTFileBank;
	DLink		m_Files;
	int			m_nNeededFiles;
	int			m_nTotalFiles;
	int			m_State;
	DDWORD		m_ServerFlags;
	float		m_BytesPerSecond;
	float		m_TimeDelta;
	FTInitStruct	m_InitStruct;
	void		*m_UserData1;
	DStream		*m_pCurFileStream;
	FTFile_t	*m_pCurFile;
	DDWORD		m_nUnverifiedBlocks;
	DDWORD		m_nBytesLeft;
};


void fts_ClearFiles(FTServ_t *pServ);
void fts_StopTransfer(FTServ_t *pServ);
void clienthack_NewFile(D_WORD fileID, DDWORD fileSize, char *pFilename);

#ifndef DE_CLIENT_COMPILE
// Server.dll: the local-client file hook is empty (fts_AddFile's call target is the folded empty function 0x25cdb);
// the client's is ftclient.cpp. Shogo Linux keeps the server's file hook (clienthack_FileDesc) in this unit.
void clienthack_NewFile(D_WORD fileID, DDWORD fileSize, char *pFilename) {}
#endif


// ----------------------------------------------------------------------- //
// Helpers.
// ----------------------------------------------------------------------- //

static FTFile_t* fts_FindFileToSend(FTServ_t *pServ)
{
	DLink *pCur;
	FTFile_t *pFile;

	for(pCur=pServ->m_Files.m_pNext; pCur != &pServ->m_Files; pCur=pCur->m_pNext)
	{
		pFile = (FTFile_t*)pCur->m_pData;

		if(pFile->m_Flags & FFLAG_CLIENTWANTS)
		{
			return pFile;
		}
	}

	return NULL;
}


static FTFile_t* fts_FindFileByID(FTServ_t *pServ, D_WORD fileID)
{
	DLink *pCur;
	FTFile_t *pFile;

	for(pCur=pServ->m_Files.m_pNext; pCur != &pServ->m_Files; pCur=pCur->m_pNext)
	{
		pFile = (FTFile_t*)pCur->m_pData;
		if(pFile->m_FileID == fileID)
			return pFile;
	}

	return NULL;
}


// Remove the given file (and decrement the appropriate counts).
static void fts_RemoveFile(FTServ_t *pServ, FTFile_t *pFile)
{
	--pServ->m_nTotalFiles;
	if(pFile->m_Flags & FFLAG_NEEDED)
		--pServ->m_nNeededFiles;

	dl_Remove(&pFile->m_Link);
	pServ->m_FTFileBank.Free(pFile);
}


static void fts_MaybeSendDataBlock(FTServ_t *pServ)
{
	CPacketRef packet;
	DDWORD sendSize;
	float bytesPerSecond;
	DBYTE tempData[MAX_PACKET_LEN];
	BOOL bDone;

	// From a slightly later debug build (Shogo 2.2).
	ASSERT(pServ->m_State == FTSTATE_TRANSFERRING);
	ASSERT(pServ->m_pCurFileStream);

	sendSize = MAX_PACKET_LEN - 40;

	// Wait for an ack packet before sending more.
	if(pServ->m_nUnverifiedBlocks != NUM_UNVERIFIED_BLOCKS)
	{
		packet = packet_Get();

		// Are we ready to send off another data block?
		bytesPerSecond = (float)sendSize / pServ->m_TimeDelta;
		if(bytesPerSecond <= pServ->m_BytesPerSecond)
		{
			bDone = FALSE;

			// Ok, send out a packet!
			packet->SetPacketID(STC_FILEBLOCK);

			if(sendSize >= pServ->m_nBytesLeft)
			{
				bDone = TRUE;
				sendSize = pServ->m_nBytesLeft;
			}

			// Send the block.
			pServ->m_pCurFileStream->Read(tempData, sendSize);
			packet->WriteRaw(tempData, (D_WORD)sendSize);
			pServ->m_InitStruct.m_pNetMgr->SendPacket(packet, pServ->m_InitStruct.m_ConnID, MESSAGE_GUARANTEED);

			// If this file transfer is done, then cleanup.
			if(bDone)
			{
				fts_RemoveFile(pServ, pServ->m_pCurFile);
				pServ->m_pCurFile = NULL;

				pServ->m_InitStruct.m_CloseFn(pServ, pServ->m_pCurFileStream);
				pServ->m_pCurFileStream = NULL;
			}

			++pServ->m_nUnverifiedBlocks;
			pServ->m_TimeDelta = 0;
		}
	}
}


inline int fts_FileDescLen(FTFile_t *pFile)
{
	return sizeof(D_WORD) + sizeof(DDWORD) + strlen(pFile->m_Filename);
}


inline void fts_WriteFileDesc(FTServ_t *pServ, FTFile_t *pFile, CPacket *pPacket)
{
	pPacket->SetPacketID(STC_FILEDESC);
	pPacket->WriteWord((D_WORD)pFile->m_FileID);
	pPacket->WriteDWord(pFile->m_FileSize);
	pPacket->WriteString(pFile->m_Filename);
}


inline void fts_SendFileDesc(FTServ_t *pServ, FTFile_t *pFile, CPacket *pPacket)
{
	fts_WriteFileDesc(pServ, pFile, pPacket);
	pServ->m_InitStruct.m_pNetMgr->SendPacket(pPacket, pServ->m_InitStruct.m_ConnID, MESSAGE_GUARANTEED);
}


// ----------------------------------------------------------------------- //
// Interface functions.
// ----------------------------------------------------------------------- //

FTServ_t* fts_Init(FTInitStruct *pStruct, DDWORD flags)
{
	FTServ_t *pRet;

	pRet = new FTServ_t;

	pRet->m_nNeededFiles = 0;
	pRet->m_nTotalFiles = 0;
	pRet->m_State = 0;
	pRet->m_ServerFlags = flags;
	pRet->m_TimeDelta = 0.0f;
	pRet->m_UserData1 = NULL;
	pRet->m_pCurFileStream = NULL;
	pRet->m_pCurFile = NULL;
	pRet->m_nUnverifiedBlocks = 0;
	pRet->m_nBytesLeft = 0;

	pRet->m_Strings.SetAllocSize(4096);
	pRet->m_FTFileBank.Init(128, 128);

	memcpy(&pRet->m_InitStruct, pStruct, sizeof(FTInitStruct));
	dl_TieOff(&pRet->m_Files);
	pRet->m_State = FTSTATE_NONE;
	pRet->m_BytesPerSecond = 100000.0f; // Basically, send as fast as possible.

	// Still present in 1998 (native store); Jupiter comments it out "(PLH 10/25/99)".
	pRet->m_ServerFlags = 0;

	return pRet;
}


void fts_Term(FTServ_t *pServ)
{
	fts_ClearFiles(pServ);
	fts_StopTransfer(pServ);
	delete pServ;
}


void* fts_GetUserData1(FTServ_t *pServ)
{
	if(pServ)
		return pServ->m_UserData1;
	else
		return NULL;
}


void fts_SetUserData1(FTServ_t *pServ, void *pUser)
{
	if(pServ)
		pServ->m_UserData1 = pUser;
}


void fts_SetServerFlags(FTServ_t *pServ, DDWORD flags)
{
	if(pServ)
	{
		pServ->m_ServerFlags = flags;
	}
}


DDWORD fts_GetServerFlags(FTServ_t *pServ)
{
	if(pServ)
		return pServ->m_ServerFlags;
	else
		return 0;
}


DDWORD fts_GetNumNeededFiles(FTServ_t *pServ)
{
	if(pServ)
		return pServ->m_nNeededFiles;
	else
		return 0;
}


DDWORD fts_GetNumTotalFiles(FTServ_t *pServ)
{
	if(pServ)
		return pServ->m_nTotalFiles;
	else
		return 0;
}


int fts_AddFile(FTServ_t *pServ, char *pFilename, DDWORD fileSize, DDWORD fileID, unsigned short flags)
{
	FTFile_t *pFile;
	CPacketRef packet;

	if(!pServ)
		return 0;

	pFile = pServ->m_FTFileBank.Allocate();
	pFile->m_Link.m_pData = pFile;
	pFile->m_Flags = flags;
	pFile->m_FileID = fileID;
	pFile->m_FileSize = fileSize;
	pFile->m_Filename = pFilename;

	if(pFile->m_Flags & FFLAG_NEEDED)
	{
		// Needed files go first in the list.
		dl_Insert(&pServ->m_Files, &pFile->m_Link);
		++pServ->m_nNeededFiles;
	}
	else
	{
		dl_Insert(pServ->m_Files.m_pPrev, &pFile->m_Link);
	}

	// Tell the client about this file.
	if(!(flags & FFLAG_SENDWAIT))
	{
		packet = packet_Get();
		fts_SendFileDesc(pServ, pFile, packet);
	}

	if(pServ->m_ServerFlags & FTSFLAG_LOCAL)
		clienthack_NewFile((D_WORD)fileID, fileSize, pFilename);

	++pServ->m_nTotalFiles;

	return 1;
}


void fts_FlushAddedFiles(FTServ_t *pServ)
{
	CPacketRef packet;
	DLink *pCur;
	FTFile_t *pFile;

	if(!pServ)
		return;

	packet = packet_Get();

	for(pCur=pServ->m_Files.m_pNext; pCur != &pServ->m_Files; pCur=pCur->m_pNext)
	{
		pFile = (FTFile_t*)pCur->m_pData;
		if(pFile->m_Flags & FFLAG_SENDWAIT)
		{
			// Send what we have if this one doesn't fit.
			if(fts_FileDescLen(pFile) >= packet->NumBytesAvailableToWrite())
			{
				pServ->m_InitStruct.m_pNetMgr->SendPacket(packet, pServ->m_InitStruct.m_ConnID, MESSAGE_GUARANTEED);
				packet->ResetWrite();
			}

			fts_WriteFileDesc(pServ, pFile, packet);
			pFile->m_Flags &= ~FFLAG_SENDWAIT;
		}
	}

	// Flush it out..
	if(packet->NumBytesWritten() > 0)
	{
		pServ->m_InitStruct.m_pNetMgr->SendPacket(packet, pServ->m_InitStruct.m_ConnID, MESSAGE_GUARANTEED);
	}
}


void fts_ClearFiles(FTServ_t *pServ)
{
	DLink *pCur, *pNext;
	FTFile_t *pFile;

	pCur = pServ->m_Files.m_pNext;
	while(pCur != &pServ->m_Files)
	{
		pNext = pCur->m_pNext;

		// Free it if we're not transferring it.
		pFile = (FTFile_t*)pCur->m_pData;
		if(!(pFile->m_Flags & FFLAG_TRANSFERRING))
		{
			fts_RemoveFile(pServ, pFile);
		}

		pCur = pNext;
	}
}


void fts_StopTransfer(FTServ_t *pServ)
{
	CPacketRef packet;

	if(pServ && pServ->m_State == FTSTATE_TRANSFERRING)
	{
		packet = packet_Get();
		packet->SetPacketID(STC_CANCELFILETRANSFER);
		pServ->m_InitStruct.m_pNetMgr->SendPacket(packet, pServ->m_InitStruct.m_ConnID, MESSAGE_GUARANTEED);
		pServ->m_InitStruct.m_CloseFn(pServ, pServ->m_pCurFileStream);
		pServ->m_pCurFile->m_Flags &= ~FFLAG_TRANSFERRING;
		pServ->m_pCurFile = NULL;
		pServ->m_pCurFileStream = NULL;
		pServ->m_State = FTSTATE_NONE;
	}
}


// Returns 1/0 natively (Jupiter: bool, unknown id -> false).
BOOL fts_ProcessPacket(FTServ_t *pServ, CPacket *pPacket)
{
	DBYTE packetID;
	D_WORD fileID;
	FTFile_t *pFile;

	packetID = pPacket->m_Data[0] & 0x3f;
	if(packetID == CTS_FILESTATUS)
	{
		while(pPacket->NumBytesToRead() > 0)
		{
			fileID = pPacket->ReadWord();

			pFile = fts_FindFileByID(pServ, fileID & 0x7fff);
			if(pFile)
			{
				if(fileID & 0x8000)
					fts_RemoveFile(pServ, pFile);
				else
					pFile->m_Flags |= FFLAG_CLIENTWANTS;
			}
		}
	}
	else if(packetID == CTS_DATARECEIVED)
	{
		if(pServ->m_State == FTSTATE_TRANSFERRING)
			pServ->m_nUnverifiedBlocks = 0;
	}
	else
	{
		return FALSE;
	}

	return TRUE;
}


void fts_Update(FTServ_t *pServ, float timeDelta)
{
	FTFile_t *pFile;
	DStream *pStream;
	int todo;


	if(!pServ)
		return;

	// What's our state?
	if(pServ->m_State == FTSTATE_NONE)
	{
		// Do we have any files that need to be sent?
		pFile = fts_FindFileToSend(pServ);
		if(pFile)
		{
			pServ->m_TimeDelta = 0.0f;

			// If they don't want us to send files at all right now, don't,
			if(pServ->m_ServerFlags & FTSFLAG_DONTSENDANYTHING)
				return;

			// If it only wants us to send needed files, then don't do anything if the
			// file isn't needed.
			if(pServ->m_ServerFlags & FTSFLAG_ONLYSENDNEEDED)
			{
				if(!(pFile->m_Flags & FFLAG_NEEDED))
				{
					return;
				}
			}

			pStream = pServ->m_InitStruct.m_OpenFn(pServ, pFile->m_Filename);
			if(pStream)
			{
				// Start the transfer.
				pFile->m_Flags |= FFLAG_TRANSFERRING;
				pServ->m_pCurFile = pFile;
				pServ->m_pCurFileStream = pStream;
				pServ->m_State = FTSTATE_TRANSFERRING;
				pServ->m_nUnverifiedBlocks = 0;
				pServ->m_nBytesLeft = pFile->m_FileSize;
			}
			else
			{
				todo = pServ->m_InitStruct.m_CantOpenFileFn(pServ, pFile->m_Filename);
				if(todo == TODO_REMOVEFILE)
				{
					dl_Remove(&pFile->m_Link);
					pServ->m_FTFileBank.Free(pFile);
				}
				else if(todo == TODO_RETURN)
				{
					return;
				}
			}
		}
	}
	else if(pServ->m_State == FTSTATE_TRANSFERRING)
	{
		pServ->m_TimeDelta += timeDelta;

		fts_MaybeSendDataBlock(pServ);
	}
}
