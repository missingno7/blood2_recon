// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file: client_filemgr.cpp (Shogo Mac TU name; exact source path inferred from atlas region).
// Seed: AVP2-Reconstructed used as structural evidence only; declarations and bodies below are ours.
// Names: Shogo Mac symbols; types/layouts follow strict Blood II engine headers and measured field offsets.
// Verified: private Client.exe VC5 scratch build with strict engverify; final per-function status in the report.
#ifndef OURS_CLIENT_FILEMGR_LT1_H
#define OURS_CLIENT_FILEMGR_LT1_H
#include <windows.h>
#include "dlink.h"
#include "de_file.h"
#include "de_memory.h"
#include "dstream.h"
#include "basedefs_de.h"
#include "impl_common.h"
#include "StringHolder.h"
struct ClientFileTree_t { DLink m_Link; HDEFILETREE m_hFileTree; };
struct FileRef_t { int m_FileType; char *m_pFilename; unsigned short m_FileID; };
struct FileIdentifier_t {
    void *m_pData;
    DLink m_Link;
    HDEFILETREE m_hFileTree;
    unsigned short m_FileID;
    unsigned short m_NameLen;
    unsigned char m_TypeCode;
    unsigned char m_Flags;
    unsigned short m_Unused_1a;
    char *m_Filename;
};
struct ServerFile_t {
    DLink m_Link;
    HDEFILETREE m_hFileTree;
    unsigned short m_FileID;
    unsigned short m_Unused_12;
    FileIdentifier_t *m_pIdentifier;
    char *m_RealFilename;
    char *m_ClientFilename;
    unsigned short m_NameLen;
    unsigned short m_Unused_22;
    char *m_Filename;
};
struct StructBank_t {
    unsigned long m_StructSize;       // +0x00, native sb_Init
    unsigned long m_AlignedStructSize;// +0x04
    unsigned long m_CacheSize;        // +0x08
    unsigned long m_nPages;           // +0x0c
    unsigned long m_nTotalObjects;    // +0x10
    void *m_PageHead;                 // +0x14
    void *m_pFreeList;                // +0x18
    unsigned char m_Unused_1c[4];
    void Free(void *p) {
        *(void **)p = m_pFreeList;
        m_pFreeList = p;
    }
};
// OURS: offsets inferred from sibling field layout and the Blood II caller accesses.
class CClientMgr;
struct ClientFileMgr_t {
    DLink m_FileTrees;
    CStringHolder m_Strings;
    StructBank_t m_FileIdentifierBank;
    StructBank_t m_ServerFileBank;
    HDEFILETREE m_hCacheTree;
    DLink m_ServerFiles[100];
    DLink m_FileIdentifiers[200];
    void *m_hFTClient;
    CClientMgr *m_pClientMgr; // +0xe74; native cf_Init allocates0xe78 bytes
};
#endif



typedef char CFMSizeE78[(sizeof(ClientFileMgr_t)==0xe78)?1:-1];
