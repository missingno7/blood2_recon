// server_filemgr.cpp -- the server's file manager: resource trees and the used-file table (sf_*).
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Seeded unit (recon/seeded/managers): AVP2-Reconstructed src/server/server_filemgr.cpp with our
//   back-evolution edits. Original file name: server_filemgr.cpp is the seed's (Blood II 2.1 Server.dll
//   0x20486..0x2089a, before server_interface.cpp in link order). Names: sf_* and the struct names
//   ServerFileMgr_t / ServerFileTree_t / UsedFile_t from the Shogo Linux symbols.
// Back-evolved to 2.1 (Server.dll code): no sf_OpenFile3; sf_CloseFile (name ours) releases a stream;
//   UsedFile file names come straight from the hash key.
// Ours: the edits, sf_CloseFile's name, comments.
#include <windows.h>
#include <string.h>
#include "servermgr_lt1.h"
#include "server_filemgr.h"
#include "de_file.h"
#include "de_memory.h"
#include "ftserv.h"

#define MAX_FILETREES_TO_SEARCH 30

struct FTServ_t;
struct FileEntry_t;
#include "impl_common.h"


void sf_Init(ServerFileMgr *pMgr, CServerMgr *pServerMgr)
{
	memset(pMgr, 0, sizeof(ServerFileMgr));

	pMgr->m_hFileTable = hs_CreateHashTable(500, HASH_FILENAME);
	dl_TieOff(&pMgr->m_ResTrees);
	pMgr->m_pServerMgr = pServerMgr;
	pMgr->m_UsedFileBank.Init(64, 512);
}

void sf_Term(ServerFileMgr *pMgr)
{
	DLink *pCur, *pNext;
	ServerFileTree *pTree;

	sf_ClearUsedFiles(pMgr);

	if (pMgr->m_hFileTable)
	{
		hs_DestroyHashTable(pMgr->m_hFileTable);
		pMgr->m_hFileTable = NULL;
	}

	pCur = pMgr->m_ResTrees.m_pNext;
	while (pCur != &pMgr->m_ResTrees)
	{
		pNext = pCur->m_pNext;
		pTree = (ServerFileTree*)pCur->m_pData;
		df_CloseTree(pTree->m_hFileTree);
		dfree(pTree);
		pCur = pNext;
	}
	dl_TieOff(&pMgr->m_ResTrees);
}

void sf_AddResources(ServerFileMgr *pMgr, char **pTrees, int nTrees,
	TreeType *pTreeTypes, int *pnTreesLoaded)
{
	int i, treeStatus;
	HDEFILETREE hTree;
	int nTreesLoaded;
	ServerFileTree *pTree;

	nTreesLoaded = 0;
	for (i=0; i < nTrees; i++)
	{
		treeStatus = df_OpenTree(pTrees[i], &hTree);
		if (treeStatus != 0)
			continue;

		pTree = (ServerFileTree*)dalloc(sizeof(ServerFileTree));
		pTree->m_Link.m_pData = pTree;
		pTree->m_hFileTree = hTree;
		dl_Insert(&pMgr->m_ResTrees, &pTree->m_Link);

		if (pTreeTypes)
			pTreeTypes[nTreesLoaded] = df_GetTreeType(hTree);

		++nTreesLoaded;
	}

	*pnTreesLoaded = nTreesLoaded;
}

DStream* sf_OpenFile(ServerFileMgr *pMgr, char *pFilename)
{
	return sf_OpenFile2(pMgr, pFilename, 0, 0);
}

DStream* sf_OpenFile2(ServerFileMgr *pMgr, char *pFilename, int bAddUsedFile, short flags)
{
	__HHASHELEMENT *hElement;
	UsedFile *pUsedFile;
	DLink *pCur;
	HDEFILETREE hTree;
	DStream *pRet;

	hElement = hs_FindElement(pMgr->m_hFileTable, pFilename, strlen(pFilename)+1);
	if (hElement)
	{
		pUsedFile = (UsedFile*)hs_GetElementUserData(hElement);
		if (pUsedFile)
			return df_Open(pUsedFile->m_pTree->m_hFileTree, pFilename, DFOPEN_READ);
	}

	for (pCur=pMgr->m_ResTrees.m_pNext; pCur != &pMgr->m_ResTrees; pCur=pCur->m_pNext)
	{
		hTree = ((ServerFileTree*)pCur->m_pData)->m_hFileTree;
		pRet = df_Open(hTree, pFilename, DFOPEN_READ);
		if (pRet)
		{
			if (bAddUsedFile)
				sf_AddUsedFile(pMgr, pFilename, flags, NULL);

			return pRet;
		}
	}

	return NULL;
}

// LT1: closes a stream opened through the file manager (name ours).
void sf_CloseFile(ServerFileMgr *pMgr, DStream *pStream)
{
	pStream->Release();
}

DRESULT sf_CopyFile(ServerFileMgr *pMgr, char *pSrc, char *pDest)
{
	DLink *pCur;
	HDEFILETREE hTree;
	DStream *pStream;
	int status;

	for (pCur=pMgr->m_ResTrees.m_pNext; pCur != &pMgr->m_ResTrees; pCur=pCur->m_pNext)
	{
		hTree = ((ServerFileTree*)pCur->m_pData)->m_hFileTree;
		pStream = df_Open(hTree, pSrc, DFOPEN_READ);
		if (!pStream)
			continue;

		status = df_Save(pStream, pDest);
		pStream->Release();
		return status ? LT_OK : LT_ERROR;
	}

	return DE_NOTFOUND;
}

BOOL sf_DoesFileExist(ServerFileMgr *pMgr, char *pFilename, ServerFileTree **ppTree, DDWORD *pFileSize)
{
	DLink *pCur;
	ServerFileTree *pTree;
	DFindInfo info;

	for (pCur=pMgr->m_ResTrees.m_pNext; pCur != &pMgr->m_ResTrees; pCur=pCur->m_pNext)
	{
		pTree = (ServerFileTree*)pCur->m_pData;
		if (!df_GetFileInfo(pTree->m_hFileTree, pFilename, &info))
			continue;

		if (ppTree)
			*ppTree = pTree;

		if (pFileSize)
			*pFileSize = info.m_Size;

		return TRUE;
	}

	return FALSE;
}

struct FileEntry_t* sf_GetFileList(ServerFileMgr *pMgr, char *pDirName)
{
	HDEFILETREE trees[MAX_FILETREES_TO_SEARCH];
	int nTrees;
	DLink *pCur;

	if (!pMgr)
		return NULL;

	nTrees = 0;
	for (pCur=pMgr->m_ResTrees.m_pNext; pCur != &pMgr->m_ResTrees; pCur=pCur->m_pNext)
	{
		trees[nTrees] = ((ServerFileTree*)pCur->m_pData)->m_hFileTree;
		nTrees++;
		if (nTrees >= MAX_FILETREES_TO_SEARCH)
			break;
	}

	return ic_GetFileList(trees, nTrees, pDirName);
}

int sf_AddUsedFile(ServerFileMgr *pMgr, char *pFilename, short flags, UsedFile **ppFile)
{
	UsedFile *pFile;
	__HHASHELEMENT *hElement;
	DDWORD strLen, fileSize;
	ServerFileTree *pTree;
	DLink *pCur, *pListHead;
	Client *pClient;

	if (ppFile)
		*ppFile = NULL;

	strLen = strlen(pFilename);
	hElement = hs_FindElement(pMgr->m_hFileTable, pFilename, strLen+1);
	if (hElement)
	{
		pFile = (UsedFile*)hs_GetElementUserData(hElement);
		if (ppFile)
			*ppFile = pFile;
		return 1;
	}
	else
	{
		if (!sf_DoesFileExist(pMgr, pFilename, &pTree, &fileSize))
			return 0;

		pFile = pMgr->m_UsedFileBank.Allocate();
		hElement = hs_AddElement(pMgr->m_hFileTable, pFilename, strlen(pFilename)+1);
		pFile->m_Flags = flags;
		pFile->m_pTree = pTree;
		pFile->m_FileSize = fileSize;
		pFile->m_FileID = pMgr->m_CurrentFileID++;
		hs_SetElementUserData(hElement, pFile);
		pFile->m_hElement = hElement;

		if (ppFile)
			*ppFile = pFile;

		// Tell the clients about it.
		pListHead = &pMgr->m_pServerMgr->m_Clients.m_Head;
		for (pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
		{
			pClient = (Client*)pCur->m_pData;
			fts_AddFile(pClient->m_hFTServ, pFile->GetFilename(),
				pFile->m_FileSize, pFile->m_FileID, pFile->m_Flags);
		}

		return 2;
	}
}

void sf_ClearUsedFiles(ServerFileMgr *pMgr)
{
	__HHASHITERATOR *hIterator;
	__HHASHELEMENT *hElement;
	UsedFile *pFile;

	hIterator = hs_GetFirstElement(pMgr->m_hFileTable);
	while (hIterator)
	{
		hElement = hs_GetNextElement(&hIterator);
		pFile = (UsedFile*)hs_GetElementUserData(hElement);
		pMgr->m_UsedFileBank.Free(pFile);
		hs_RemoveElement(pMgr->m_hFileTable, hElement);
	}

	pMgr->m_CurrentFileID = 0;
}

char* sf_GetUsedFilename(ServerFileMgr *pMgr, UsedFile *pFile)
{
	if (pFile)
		return (char*)hs_GetElementKey(pFile->m_hElement, NULL);
	else
		return g_EmptyString;
}
