// Reconstructed source, not original Monolith source.
// Shared file identifier layout. Original header name unknown.
#ifndef ENGINE_FILE_IDENTIFIER_H
#define ENGINE_FILE_IDENTIFIER_H

#include "dlink.h"

// Shogo Mac CSoundMgr::CreateBuffer names the type.
// Member names follow AVP2-Reconstructed client_filemgr.h.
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
