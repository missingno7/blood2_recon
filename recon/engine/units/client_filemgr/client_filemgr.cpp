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
extern void ftc_Term(struct FTClient_t *);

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
		ftc_Term((FTClient_t *)pMgr->m_hFTClient);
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


// Recovered nativeClientFileMgr source closure; ordinary C++, not original source.
// Native target: Client.exe 2.1. These are ordinary C++ reconstructions, not original source.
// Parent integration must normalize the existing client_filemgr_lt1.h field names/types noted below.
// Do not replace the existing strict bodies with this fragment.

static const int NUM_HASHED_IDENTIFIERS = 200;

struct FTClient_t;
class CClientMgr;
class CBaseConn;
class CNetMgr;
class CPacket;

// The target's file-transfer init payload is 0x1c bytes; callback pointers occupy +0x00..+0x10,
// CNetMgr* is +0x14, CBaseConn* is +0x18. The target's ftc_Init name evidence spells the type
// FTCInitStruct_t. Callback field names beyond m_NewFile are sibling-source names.
typedef int (*CFMNewFileCallback)(FTClient_t *, char *, unsigned long, unsigned long);
typedef int (*CFMFileDoneCallback)(FTClient_t *);
typedef void (*CFMVoidCallback)(void);
struct FTCInitStruct_t
{
    CFMNewFileCallback m_NewFile;    // +0x00
    CFMFileDoneCallback m_Fn04;      // +0x04
    CFMVoidCallback m_Fn08;          // +0x08
    CFMVoidCallback m_Fn0C;          // +0x0c
    CFMVoidCallback m_Fn10;          // +0x10
    CNetMgr *m_pNetMgr;                 // +0x14
    CBaseConn *m_ConnID;                  // +0x18
};

extern FTClient_t *ftc_Init(FTCInitStruct_t *pInit);
extern void ftc_Term(FTClient_t *hClient);
extern void *ftc_GetUserData1(FTClient_t *hClient);
extern void ftc_SetUserData1(FTClient_t *hClient, void *pUserData);
extern void ftc_ProcessPacket(FTClient_t *hClient, CPacket *pPacket);
extern void con_WhitePrintf(char *pMsg, ...);

// Native struct-bank functions use the standard 0x1c-byte StructBank body at the start of
// each current 0x20-byte StructBank_t slot. The current private header's tag is reused for ABI naming.
extern void sb_Init(StructBank_t *pBank, unsigned long structSize, unsigned long cacheSize);
extern int sb_Init2(StructBank_t *pBank, unsigned long structSize, unsigned long cacheSize,
                    unsigned long nPreallocations);
extern void sb_Term2(StructBank_t *pBank, int bCheckObjects);
extern int sb_AllocateNewStructPage(StructBank_t *pBank, unsigned long nAllocations);

static void *cf_AllocateBankItem(StructBank_t *pBank)
{
    void *pItem;
    unsigned long cacheSize;

    pItem = pBank->m_pFreeList;
    if(!pItem)
    {
        // Native sb_Init stores its cache count at bank +8. The current private header labels
        // that slot m_StructSize; parent should normalize this name against the native layout.
        cacheSize = pBank->m_CacheSize;
        sb_AllocateNewStructPage(pBank, cacheSize);
        pItem = pBank->m_pFreeList;
        if(!pItem)
            return 0;
    }

    pBank->m_pFreeList = *(void **)pItem;
    return pItem;
}


// Native Client.exe 0x4060, 217 bytes: cf_Init(CClientMgr*).
ClientFileMgr_t *cf_Init(CClientMgr *pClientMgr)
{
    ClientFileMgr_t *pMgr;
    unsigned long i;

    pMgr = new ClientFileMgr_t;

    // These are the two ObjectBank/StructBank constructors emitted before the body.
    if(pMgr)
    {
        sb_Init(&pMgr->m_FileIdentifierBank, sizeof(FileIdentifier_t), 32);
        sb_Init(&pMgr->m_ServerFileBank, sizeof(ServerFile_t), 32);
    }

    pMgr->m_hCacheTree = 0;
    pMgr->m_hFTClient = 0;
    pMgr->m_Strings.SetAllocSize(0x1000);

    // Native Init(64/128, 1024): sb_Term2(bCheckObjects=1), then sb_Init2.
    sb_Term2(&pMgr->m_FileIdentifierBank, 1);
    sb_Init2(&pMgr->m_FileIdentifierBank, sizeof(FileIdentifier_t), 64, 0x400);
    sb_Term2(&pMgr->m_ServerFileBank, 1);
    sb_Init2(&pMgr->m_ServerFileBank, sizeof(ServerFile_t), 128, 0x400);

    for(i = 0; i < NUM_CFM_SERVER_FILES; i++)
        dl_TieOff(&pMgr->m_ServerFiles[i]);

    dl_TieOff(&pMgr->m_FileTrees);
    pMgr->m_pClientMgr = pClientMgr;

    for(i = 0; i < NUM_HASHED_IDENTIFIERS; i++)
        dl_TieOff(&pMgr->m_FileIdentifiers[i]);

    return pMgr;
}


// Native Client.exe 0x4140, 160 bytes: cf_Term(ClientFileMgr_t*).
void cf_Term(ClientFileMgr_t *pMgr)
{
    unsigned long i;
    DLink *pCur;
    DLink *pNext;

    if(!pMgr)
        return;

    cf_OnDisconnect(pMgr);

    pCur = pMgr->m_FileTrees.m_pNext;
    while(pCur != &pMgr->m_FileTrees)
    {
        pNext = pCur->m_pNext;
        df_CloseTree(((ClientFileTree_t *)pCur->m_pData)->m_hFileTree);
        dfree(pCur->m_pData);
        pCur = pNext;
    }

    for(i = 0; i < NUM_HASHED_IDENTIFIERS; i++)
    {
        pCur = pMgr->m_FileIdentifiers[i].m_pNext;
        while(pCur != &pMgr->m_FileIdentifiers[i])
        {
            pNext = pCur->m_pNext;
            pMgr->m_FileIdentifierBank.Free(pCur->m_pData);
            pCur = pNext;
        }
    }

    // The current private StructBank_t has no destructor; native ObjectBank teardown calls these.
    sb_Term2(&pMgr->m_ServerFileBank, 1);
    sb_Term2(&pMgr->m_FileIdentifierBank, 1);
    delete pMgr;
}


// Native Client.exe 0x41e0, 29 bytes: cf_ProcessPacket(ClientFileMgr_t*, CPacket*).
void cf_ProcessPacket(ClientFileMgr_t *pMgr, CPacket *pPacket)
{
    if(pMgr)
        ftc_ProcessPacket((FTClient_t *)pMgr->m_hFTClient, pPacket);
}


// Native callback stubs at Client.exe 0x4470/3 and 0x4480/1. They are supporting slots, not part
// of the six-function 1,319-byte subtotal.
static int cf_OnFileDone(FTClient_t *hClient)
{
    return 0;
}

static void cf_OnFn08()
{
}

static void cf_OnFn0C()
{
}

static void cf_OnFn10()
{
}


static int cf_OnNewFile(FTClient_t *hClient, char *pFilename,
                        unsigned long size, unsigned long fileID);

// Native Client.exe 0x4200, 143 bytes: cf_OnConnect(ClientFileMgr_t*, CBaseConn*).
void cf_OnConnect(ClientFileMgr_t *pMgr, CBaseConn *pConn)
{
    unsigned long i;
    FTCInitStruct_t initStruct;

    if(!pMgr)
        return;

    for(i = 0; i < NUM_CFM_SERVER_FILES; i++)
        dl_TieOff(&pMgr->m_ServerFiles[i]);

    df_OpenTree("c:\\de_cache", &pMgr->m_hCacheTree);

    initStruct.m_NewFile = cf_OnNewFile;
    initStruct.m_Fn04 = cf_OnFileDone;
    initStruct.m_Fn08 = cf_OnFn08;
    initStruct.m_Fn0C = cf_OnFn0C;
    initStruct.m_Fn10 = cf_OnFn10;
    // Native ClientMgr.m_NetMgr address is m_pClientMgr + 0x50. Keep this measured view
    // until parent ABI integration supplies a non-conflicting named ClientMgr view.
    initStruct.m_pNetMgr = (CNetMgr *)((unsigned char *)pMgr->m_pClientMgr + 0x50);
    initStruct.m_ConnID = pConn;

    pMgr->m_hFTClient = ftc_Init(&initStruct);
    ftc_SetUserData1((FTClient_t *)pMgr->m_hFTClient, pMgr);
}


// Native Client.exe 0x4290, 277 bytes: cf_OnNewFile(FTClient_t*, char*, unsigned long, unsigned long).
static int cf_OnNewFile(FTClient_t *hClient, char *pFilename,
                        unsigned long size, unsigned long fileID)
{
    ClientFileMgr_t *pMgr;
    ServerFile_t *pFile;
    ClientFileTree_t *pTree;
    char formattedFilename[512];

    pMgr = (ClientFileMgr_t *)ftc_GetUserData1(hClient);
    pTree = cf_FindInFileTrees(pMgr, pFilename);
    if(!pTree)
    {
        con_WhitePrintf("Unable to find server file: %s", pFilename);
        return 0;
    }

    cf_FormatFilename(pFilename, formattedFilename, sizeof(formattedFilename));

    pFile = cf_FindServerFile(pMgr, (unsigned short)fileID);
    if(pFile)
        return 0;

    pFile = (ServerFile_t *)cf_AllocateBankItem(&pMgr->m_ServerFileBank);
    memset(pFile, 0, sizeof(ServerFile_t));
    pFile->m_Filename = pMgr->m_Strings.AddString(formattedFilename);
    pFile->m_ClientFilename = pFile->m_Filename;
    pFile->m_RealFilename = pFile->m_Filename;
    pFile->m_FileID = (unsigned short)fileID;
    pFile->m_hFileTree = pTree->m_hFileTree;
    pFile->m_NameLen = (unsigned short)strlen(formattedFilename);
    pFile->m_Link.m_pData = pFile;

    dl_Insert(&pMgr->m_ServerFiles[fileID % NUM_CFM_SERVER_FILES], &pFile->m_Link);
    return 0;
}


// Native Client.exe 0x4690, 493 bytes: cf_GetFileIdentifier(ClientFileMgr_t*, FileRef_t*, unsigned char).
FileIdentifier_t *cf_GetFileIdentifier(ClientFileMgr_t *pMgr, FileRef_t *pDesc,
                                       unsigned char typeCode)
{
    ServerFile_t *pFile;
    unsigned short strLen;
    unsigned long hash, i;
    const char *pFilename;
    char *pFilenamePos;
    DLink *pCur;
    DLink *pListHead;
    FileIdentifier_t *pIdentifier;
    FileIdentifier_t *pTest;
    char upperFilename[256];
    ClientFileTree_t *pTree;

    if(!pMgr)
        return 0;

    if(pDesc->m_FileType == FILE_SERVERFILE)
    {
        pFile = cf_FindServerFile(pMgr, (unsigned short)pDesc->m_FileID);
        if(!pFile)
            return 0;

        if(pFile->m_hFileTree == pMgr->m_hCacheTree)
        {
            if(pFile->m_pIdentifier && pFile->m_pIdentifier->m_TypeCode == typeCode)
                return pFile->m_pIdentifier;
            // Native cache miss/type mismatch jumps to an unassigned filename
            // local at4710. This latent historical path is retained; the later
            // AVP2 assignment and null-name guard are absent from Blood II.
        }
        else
        {
            pFilename = pFile->m_ClientFilename;
        }
    }
    else
    {
        pFilename = pDesc->m_pFilename;
    }

    cf_FormatFilename(pFilename, upperFilename, sizeof(upperFilename));

    strLen = 0;
    hash = 0;
    pFilenamePos = upperFilename;
    for(i = 0; i < 0x7d00; i++)
    {
        if(*pFilenamePos == 0)
            break;

        hash += (unsigned long)(*pFilenamePos) * i;
        ++pFilenamePos;
        ++strLen;
    }

    hash %= NUM_HASHED_IDENTIFIERS;
    pListHead = &pMgr->m_FileIdentifiers[hash];
    for(pCur = pListHead->m_pNext; pCur != pListHead; pCur = pCur->m_pNext)
    {
        pTest = (FileIdentifier_t *)pCur->m_pData;
        if(pTest->m_NameLen == strLen && strcmp(pTest->m_Filename, upperFilename) == 0)
        {
            // Client.exe compares the type byte exactly; it has no unknown-type wildcard branch.
            if(pTest->m_TypeCode == typeCode)
                return pTest;
        }
    }

    pTree = cf_FindInFileTrees(pMgr, upperFilename);
    if(!pTree)
        return 0;

    pIdentifier = (FileIdentifier_t *)cf_AllocateBankItem(&pMgr->m_FileIdentifierBank);
    memset(pIdentifier, 0, sizeof(FileIdentifier_t));
    pIdentifier->m_hFileTree = pTree->m_hFileTree;
    pIdentifier->m_FileID = (unsigned short)-1;
    pIdentifier->m_NameLen = strLen;
    pIdentifier->m_Link.m_pData = pIdentifier;
    pIdentifier->m_TypeCode = typeCode;
    pIdentifier->m_Filename = pMgr->m_Strings.AddString(upperFilename);

    dl_Insert(&pMgr->m_FileIdentifiers[hash], &pIdentifier->m_Link);
    return pIdentifier;
}
