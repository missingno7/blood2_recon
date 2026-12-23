// Reconstructed source, not original Monolith source.
// Client file trees, transfers and identifier cache.
// Shogo Mac symbols support the original file name client_filemgr.cpp.
// Related designs are found in Jupiter and AVP2-Reconstructed.
#include <windows.h>
#include "bdefs.h"
#include "client_filemgr.h"
#include <string.h>
#include "client_filemgr_lt1.h"
#include "client_console.h"

static const int MAX_FILETREES_TO_SEARCH = 40;
static const int NUM_CFM_SERVER_FILES = 100;
#include "clientmgr_client_deps_lt1.h"
#include "clientmgr_lt1.h"


static const int NUM_HASHED_IDENTIFIERS = 200;


// FTCInitStruct_t is named in the ftc_Init symbol. Callback fields after
// m_NewFile use names from later source.
#include "ftclient.h"

extern void ftc_ProcessPacket(FTClient_t *hClient, CPacket *pPacket);

void cf_OnDisconnect(ClientFileMgr_t *);
ClientFileTree_t *cf_FindInFileTrees(ClientFileMgr_t *, char *);
static ServerFile_t *cf_FindServerFile(ClientFileMgr_t *, unsigned short);
static int cf_OnFileDone(FTClient_t *);
static void cf_OnFn08();
static void cf_OnFn0C();
static void cf_OnFn10();
static int cf_OnNewFile(FTClient_t *, char *, unsigned long, unsigned long);

void FormatFilename(const char *pFilename, char *pOut, int outLen)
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

// Client.exe 0x4060.
ClientFileMgr_t *cf_Init(CClientMgr *pClientMgr)
{
    ClientFileMgr_t *pMgr;
    unsigned long i;

    pMgr = new ClientFileMgr_t;

    pMgr->m_hCacheTree = 0;
    pMgr->m_hFTClient = 0;
    pMgr->m_Strings.SetAllocSize(0x1000);

    pMgr->m_FileIdentifierBank.Init(64, 1024);
    pMgr->m_ServerFileBank.Init(128, 1024);

    for(i = 0; i < NUM_CFM_SERVER_FILES; i++)
        dl_TieOff(&pMgr->m_ServerFiles[i]);

    // Tie off the list around the client manager assignment to keep the compiled order.
    pMgr->m_FileTrees.m_pPrev = &pMgr->m_FileTrees;
    pMgr->m_pClientMgr = pClientMgr;
    pMgr->m_FileTrees.m_pNext = &pMgr->m_FileTrees;

    for(i = 0; i < NUM_HASHED_IDENTIFIERS; i++)
        dl_TieOff(&pMgr->m_FileIdentifiers[i]);

    return pMgr;
}

// Client.exe 0x4140.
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
            pMgr->m_FileIdentifierBank.Free((FileIdentifier_t *)pCur->m_pData);
            pCur = pNext;
        }
    }

    delete pMgr;
}

// Client.exe 0x41e0.
void cf_ProcessPacket(ClientFileMgr_t *pMgr, CPacket *pPacket)
{
    if(pMgr)
        ftc_ProcessPacket(pMgr->m_hFTClient, pPacket);
}

// Client.exe 0x4200.
void cf_OnConnect(ClientFileMgr_t *pMgr, CBaseConn *pConn)
{
    unsigned long i;
    FTCInitStruct_t initStruct;

    if(!pMgr)
        return;

    for(i = 0; i < NUM_CFM_SERVER_FILES; i++)
        dl_TieOff(&pMgr->m_ServerFiles[i]);

    df_OpenTree("c:\\de_cache", &pMgr->m_hCacheTree);

    initStruct.m_pNetMgr = &pMgr->m_pClientMgr->m_NetMgr;
    initStruct.m_ConnID = pConn;
    initStruct.m_NewFile = cf_OnNewFile;
    initStruct.m_Fn04 = cf_OnFileDone;
    initStruct.m_Fn08 = cf_OnFn08;
    initStruct.m_Fn0C = cf_OnFn0C;
    initStruct.m_Fn10 = cf_OnFn10;

    pMgr->m_hFTClient = ftc_Init(&initStruct);
    ftc_SetUserData1(pMgr->m_hFTClient, pMgr);
}

// Client.exe 0x4290.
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

    FormatFilename(pFilename, formattedFilename, sizeof(formattedFilename));

    pFile = cf_FindServerFile(pMgr, (unsigned short)fileID);
    if(pFile)
        return 0;

    pFile = pMgr->m_ServerFileBank.Allocate();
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

// Callback stubs at Client.exe 0x4470 and 0x4480.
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
        return "";
    if (pFileRef->m_FileType == FILE_SERVERFILE) {
        pServerFile = cf_FindServerFile(pMgr, pFileRef->m_FileID);
        if (pServerFile)
            return pServerFile->m_ClientFilename;
        else
            return "";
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

// Client.exe 0x4690.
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
        pFile = cf_FindServerFile(pMgr, pDesc->m_FileID);
        if(!pFile)
            return 0;

        if(pFile->m_hFileTree == pMgr->m_hCacheTree)
        {
            if(pFile->m_pIdentifier && pFile->m_pIdentifier->m_TypeCode == typeCode)
                return pFile->m_pIdentifier;
            // A cache miss or type mismatch leaves pFilename uninitialized.
            // Blood II takes this path at Client.exe 0x4710.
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

    FormatFilename(pFilename, upperFilename, sizeof(upperFilename));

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
            if(pTest->m_TypeCode == typeCode)
                return pTest;
        }
    }

    pTree = cf_FindInFileTrees(pMgr, upperFilename);
    if(!pTree)
        return 0;

    pIdentifier = pMgr->m_FileIdentifierBank.Allocate();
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

DStream *cf_OpenFileIdentifier(ClientFileMgr_t *pMgr, FileIdentifier_t *pFile)
{
    if (!pMgr)
        return 0;
    return df_Open(pFile->m_hFileTree, pFile->m_Filename, DFOPEN_READ);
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
            return df_Open(pFile->m_hFileTree, pFile->m_ClientFilename, DFOPEN_READ);
        else
            return 0;
    }
    for (pCur = pMgr->m_FileTrees.m_pNext; pCur != &pMgr->m_FileTrees; pCur = pCur->m_pNext) {
        pTree = (ClientFileTree_t *)pCur->m_pData;
        pStream = df_Open(pTree->m_hFileTree, pDesc->m_pFilename, DFOPEN_READ);
        if (pStream)
            return pStream;
    }
    if (pDesc->m_FileType == FILE_ANYFILE) {
        pStream = df_Open(pMgr->m_hCacheTree, pDesc->m_pFilename, DFOPEN_READ);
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
        pStream = df_Open(pTree->m_hFileTree, pSrc, DFOPEN_READ);
        if (pStream) {
            status = df_Save(pStream, pDest);
            pStream->Release();
            return status ? LT_OK : LT_ERROR;
        }
    }
    return DE_NOTFOUND;
}
