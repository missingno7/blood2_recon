// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file: client_filemgr.cpp; TU range and public names follow Shogo Mac symbol evidence.
// Seeds: AVP2-Reconstructed/Jupiter used as structural evidence; source licence is unclear, so any
// integrated seed-backed material must remain in copy-range seed.json/edits.json form.
// Names and class/member layouts follow Shogo Mac symbols, Blood II callsites, and Client.exe disassembly.
// OURS: the LT1 bodies are our reconstructions; offsets and control flow are recorded in the wave-5 report.
// Verified: private Client.exe strict build; only exact entries listed in the ten-function manifest count.
#include <windows.h>
#include <string.h>
#include "client_filemgr_lt1.h"

static const int MAX_FILETREES_TO_SEARCH = 40;
static const int NUM_CFM_SERVER_FILES = 100;
static const int FILE_SERVERFILE = 2;
extern char g_EmptyString[];
extern void ftc_Term(void *);

static ServerFile_t *cf_FindServerFile(ClientFileMgr_t *pMgr, unsigned short fileID)
{
    int hashed;
    DLink *pHead;
    DLink *pCur;
    ServerFile_t *pFile;

    hashed = (unsigned short)fileID;
    hashed = (unsigned short)(hashed % NUM_CFM_SERVER_FILES);
    pHead = &pMgr->m_ServerFiles[hashed];
    pCur = pHead->m_pNext;
    while (pCur != pHead) {
        pFile = (ServerFile_t *)pCur->m_pData;
		if (pFile->m_FileID == fileID)
			return pFile;
        pCur = pCur->m_pNext;
    }
    return 0;
}

void cf_OnDisconnect(ClientFileMgr_t *pMgr)
{
    unsigned long i;
    DLink *pCur;
    DLink *pNext;
    ServerFile_t *pFile;

    if (!pMgr)
        return;
	if (pMgr->m_hCacheTree) {
		df_CloseTree(pMgr->m_hCacheTree);
        pMgr->m_hCacheTree = 0;
    }
	for (i = 0; i < NUM_CFM_SERVER_FILES; i++) {
		pCur = pMgr->m_ServerFiles[i].m_pNext;
		while (pCur != &pMgr->m_ServerFiles[i]) {
			pNext = pCur->m_pNext;
            pFile = (ServerFile_t *)pCur->m_pData;
            if (pFile->m_pIdentifier)
				pMgr->m_FileIdentifierBank.Free(pFile->m_pIdentifier);
			dl_Remove(pCur);
			pMgr->m_ServerFileBank.Free(pFile);
            pCur = pNext;
        }
    }
	if (pMgr->m_hFTClient) {
		ftc_Term(pMgr->m_hFTClient);
        pMgr->m_hFTClient = 0;
    }
}


void cf_FormatFilename(const char *pFilename, char *pOut, int outLen)
{
	strncpy(pOut, pFilename, outLen);
    pOut[outLen - 1] = 0;
	_strupr(pOut);
    while (*pOut != 0) {
        if (*pOut == '/')
			*pOut = '\\';
		++pOut;
	}
}

ClientFileTree_t *cf_FindInFileTrees(ClientFileMgr_t *pMgr, char *pFilename)
{
    DFindInfo info;
    DLink *pCur;
    ClientFileTree_t *pTree;
    for (pCur = pMgr->m_FileTrees.m_pNext; pCur != &pMgr->m_FileTrees; pCur = pCur->m_pNext) {
        pTree = (ClientFileTree_t *)pCur->m_pData;
        if (df_GetFileInfo(pTree->m_hFileTree, pFilename, &info))
			return pTree;
		}
	return 0;
}

void cf_AddResourceTrees(ClientFileMgr_t *pMgr, char **pTreeNames, int nTrees,
	TreeType *pTypes, int *pnTreesLoaded)
{
    ClientFileTree_t *pTree;
    HDEFILETREE hTree;
    int i;
    int nTreesLoaded;

	if (!pMgr)
		return;

	nTreesLoaded = 0;
    for (i = 0; i < nTrees; i++) {
        df_OpenTree(pTreeNames[i], &hTree);
		if (hTree) {
            pTree = (ClientFileTree_t *)dalloc(sizeof(ClientFileTree_t));
			pTree->m_hFileTree = hTree;
			pTree->m_Link.m_pData = pTree;
			dl_Insert(&pMgr->m_FileTrees, &pTree->m_Link);
            if (pTypes)
				pTypes[nTreesLoaded] = df_GetTreeType(hTree);
			++nTreesLoaded;
		}
	}
	if (pnTreesLoaded)
		*pnTreesLoaded = nTreesLoaded;
}

const char *cf_GetFilename(ClientFileMgr_t *pMgr, FileRef_t *pFileRef)
{
    ServerFile_t *pServerFile;
	if (!pMgr)
		return g_EmptyString;
    if (pFileRef->m_FileType == FILE_SERVERFILE) {
		pServerFile = cf_FindServerFile(pMgr, pFileRef->m_FileID);
		if (pServerFile)
			return pServerFile->m_ClientFilename;
		else
			return g_EmptyString;
	}
		return pFileRef->m_pFilename;
	}

FileEntry *cf_GetFileList(ClientFileMgr_t *pMgr, char *pDirName)
{
    HDEFILETREE trees[MAX_FILETREES_TO_SEARCH];
	int nTrees;
    DLink *pCur;

	if (!pMgr)
        return 0;

	nTrees = 0;
    for (pCur = pMgr->m_FileTrees.m_pNext; pCur != &pMgr->m_FileTrees; pCur = pCur->m_pNext) {
        trees[nTrees++] = ((ClientFileTree_t *)pCur->m_pData)->m_hFileTree;
		if (nTrees >= MAX_FILETREES_TO_SEARCH)
			break;
	}
    return ic_GetFileList((void **)trees, nTrees, pDirName);
}

DStream *cf_OpenFileIdent(ClientFileMgr_t *pMgr, FileIdentifier_t *pFile)
{
	if (!pMgr)
        return 0;
	return df_Open(pFile->m_hFileTree, pFile->m_Filename, 0);
}

DStream *cf_OpenFile(ClientFileMgr_t *pMgr, FileRef_t *pDesc)
{
    ServerFile_t *pFile;
    ClientFileTree_t *pTree;
    DLink *pCur;
    DStream *pStream;

	if (!pMgr)
        return 0;
	if (pDesc->m_FileType == FILE_SERVERFILE) {
		pFile = cf_FindServerFile(pMgr, pDesc->m_FileID);
        if (pFile)
			return df_Open(pFile->m_hFileTree, pFile->m_ClientFilename, 0);
        else
            return 0;
		}
    for (pCur = pMgr->m_FileTrees.m_pNext; pCur != &pMgr->m_FileTrees; pCur = pCur->m_pNext) {
        pTree = (ClientFileTree_t *)pCur->m_pData;
			pStream = df_Open(pTree->m_hFileTree, pDesc->m_pFilename, 0);
        if (pStream)
				return pStream;
			}
    if (pDesc->m_FileType == 0) {
			pStream = df_Open(pMgr->m_hCacheTree, pDesc->m_pFilename, 0);
        if (pStream)
				return pStream;
			}
    return 0;
		}
unsigned long cf_CopyFile(ClientFileMgr_t *pMgr, char *pSrc, char *pDest)
{
    DLink *pCur;
    ClientFileTree_t *pTree;
    DStream *pStream;
	int status;

	if (!pMgr)
		return LT_ERROR;
    for (pCur = pMgr->m_FileTrees.m_pNext; pCur != &pMgr->m_FileTrees; pCur = pCur->m_pNext) {
        pTree = (ClientFileTree_t *)pCur->m_pData;
		pStream = df_Open(pTree->m_hFileTree, pSrc, 0);
		if (pStream) {
			status = df_Save(pStream, pDest);
			pStream->Release();
			return status ? LT_OK : LT_ERROR;
		}
	}
    return DE_NOTFOUND;
}

