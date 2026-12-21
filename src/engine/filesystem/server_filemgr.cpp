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
#include "de_file.h"
#include "de_memory.h"

// LT1 spellings of the seed's Talon types (ours).
#define LTRESULT        DRESULT
#define LTBOOL          BOOL
#define LTTRUE          TRUE
#define LTFALSE         FALSE
#define LTNULL          NULL
#define LTLink          DLink
#define ILTStream       DStream
#define LTFindInfo      DFindInfo
#define ResTree         ServerFileTree
#define HHashIterator   __hhashiterator
#define HHashElement    __hhashelement
#define uint32          DDWORD
#define MAX_FILETREES_TO_SEARCH 30

struct FTServ_t;
struct FileEntry_t;
int fts_AddFile(struct FTServ_t *hServ, char *pFilename, DDWORD fileSize, DDWORD fileID, short flags);
struct FileEntry_t* ic_GetFileList(void **pTrees, int nTrees, char *pDirName);
void sf_ClearUsedFiles(ServerFileMgr *pMgr);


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
	LTLink *pCur, *pNext;
	ResTree *pTree;

	sf_ClearUsedFiles(pMgr);

	if (pMgr->m_hFileTable)
	{
		hs_DestroyHashTable(pMgr->m_hFileTable);
		pMgr->m_hFileTable = LTNULL;
	}

	pCur = pMgr->m_ResTrees.m_pNext;
	while (pCur != &pMgr->m_ResTrees)
	{
		pNext = pCur->m_pNext;
		pTree = (ResTree*)pCur->m_pData;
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
	ResTree *pTree;

	nTreesLoaded = 0;
	for (i=0; i < nTrees; i++)
	{
		treeStatus = df_OpenTree(pTrees[i], &hTree);
		if (treeStatus != 0)
			continue;

		pTree = (ResTree*)dalloc(sizeof(ResTree));
		pTree->m_Link.m_pData = pTree;
		pTree->m_hFileTree = hTree;
		dl_Insert(&pMgr->m_ResTrees, &pTree->m_Link);

		if (pTreeTypes)
			pTreeTypes[nTreesLoaded] = df_GetTreeType(hTree);

		++nTreesLoaded;
	}

	*pnTreesLoaded = nTreesLoaded;
}

ILTStream* sf_OpenFile(ServerFileMgr *pMgr, char *pFilename)
{
	return sf_OpenFile2(pMgr, pFilename, 0, 0);
}

ILTStream* sf_OpenFile2(ServerFileMgr *pMgr, char *pFilename, int bAddUsedFile, short flags)
{
	HHashElement *hElement;
	UsedFile *pUsedFile;
	LTLink *pCur;
	HDEFILETREE hTree;
	ILTStream *pRet;

	hElement = hs_FindElement(pMgr->m_hFileTable, pFilename, strlen(pFilename)+1);
	if (hElement)
	{
		pUsedFile = (UsedFile*)hs_GetElementUserData(hElement);
		if (pUsedFile)
			return df_Open(pUsedFile->m_pTree->m_hFileTree, pFilename, 0);
	}

	for (pCur=pMgr->m_ResTrees.m_pNext; pCur != &pMgr->m_ResTrees; pCur=pCur->m_pNext)
	{
		hTree = ((ResTree*)pCur->m_pData)->m_hFileTree;
		pRet = df_Open(hTree, pFilename, 0);
		if (pRet)
		{
			if (bAddUsedFile)
				sf_AddUsedFile(pMgr, pFilename, flags, LTNULL);

			return pRet;
		}
	}

	return LTNULL;
}

// LT1: closes a stream opened through the file manager (name ours).
void sf_CloseFile(ServerFileMgr *pMgr, ILTStream *pStream)
{
	pStream->Release();
}

LTRESULT sf_CopyFile(ServerFileMgr *pMgr, char *pSrc, char *pDest)
{
	LTLink *pCur;
	HDEFILETREE hTree;
	ILTStream *pStream;
	int status;

	for (pCur=pMgr->m_ResTrees.m_pNext; pCur != &pMgr->m_ResTrees; pCur=pCur->m_pNext)
	{
		hTree = ((ResTree*)pCur->m_pData)->m_hFileTree;
		pStream = df_Open(hTree, pSrc, 0);
		if (!pStream)
			continue;

		status = df_Save(pStream, pDest);
		pStream->Release();
		return status ? LT_OK : LT_ERROR;
	}

	return DE_NOTFOUND;
}

LTBOOL sf_DoesFileExist(ServerFileMgr *pMgr, char *pFilename, ResTree **ppTree, uint32 *pFileSize)
{
	LTLink *pCur;
	ResTree *pTree;
	LTFindInfo info;

	for (pCur=pMgr->m_ResTrees.m_pNext; pCur != &pMgr->m_ResTrees; pCur=pCur->m_pNext)
	{
		pTree = (ResTree*)pCur->m_pData;
		if (!df_GetFileInfo(pTree->m_hFileTree, pFilename, &info))
			continue;

		if (ppTree)
			*ppTree = pTree;

		if (pFileSize)
			*pFileSize = info.m_Size;

		return LTTRUE;
	}

	return LTFALSE;
}

struct FileEntry_t* sf_GetFileList(ServerFileMgr *pMgr, char *pDirName)
{
	HDEFILETREE trees[MAX_FILETREES_TO_SEARCH];
	int nTrees;
	LTLink *pCur;

	if (!pMgr)
		return LTNULL;

	nTrees = 0;
	for (pCur=pMgr->m_ResTrees.m_pNext; pCur != &pMgr->m_ResTrees; pCur=pCur->m_pNext)
	{
		trees[nTrees] = ((ResTree*)pCur->m_pData)->m_hFileTree;
		nTrees++;
		if (nTrees >= MAX_FILETREES_TO_SEARCH)
			break;
	}

	return ic_GetFileList(trees, nTrees, pDirName);
}

int sf_AddUsedFile(ServerFileMgr *pMgr, char *pFilename, short flags, UsedFile **ppFile)
{
	UsedFile *pFile;
	HHashElement *hElement;
	uint32 strLen, fileSize;
	ResTree *pTree;
	LTLink *pCur, *pListHead;
	Client *pClient;

	if (ppFile)
		*ppFile = LTNULL;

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
	HHashIterator *hIterator;
	HHashElement *hElement;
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
		return (char*)hs_GetElementKey(pFile->m_hElement, LTNULL);
	else
		return g_EmptyString;
}
