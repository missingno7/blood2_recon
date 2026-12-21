// OURS: reconstructed declarations.
#ifndef ENGINE_FILE_IDENTIFIER_H
#define ENGINE_FILE_IDENTIFIER_H

#include "dlink.h"

// Tag from Shogo Mac CSoundMgr::CreateBuffer. Member names follow client_filemgr.h
// in the AVP2 descendant. Native CSoundMgr::CreateBuffer reads +0x00 and +0x18,
// CSoundMgr::Term reads +0x1c, and _GetOrCopyClientFile reads the tree at +0x10.
struct FileIdentifier_t {
    void *m_pData;
    DLink m_Link;
    void *m_hFileTree;
    unsigned short m_FileID;
    unsigned short m_NameLen;
    unsigned char m_TypeCode;
    unsigned char m_Flags;
    char *m_Filename;
};

#endif
