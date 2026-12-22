// OURS: reconstructed declarations.
#ifndef ENGINE_CLIENT_FILEMGR_H
#define ENGINE_CLIENT_FILEMGR_H

// Engine declarations for client_filemgr.cpp.

class DStream;
struct ClientFileMgr_t;
struct FileIdentifier_t;
typedef struct FileRef_t FileRef;

FileIdentifier_t *cf_GetFileIdentifier(ClientFileMgr_t *pMgr, FileRef_t *pDesc, unsigned char typeCode);  // 0x4690 (S)
const char *cf_GetFilename(ClientFileMgr_t *pMgr, FileRef_t *pFileRef);  // 0x45e0 (S; return const-ness as the definition, undetermined for B2)
DStream *cf_OpenFile(ClientFileMgr_t *pMgr, FileRef_t *pDesc);  // 0x48b0 (S)
DStream *cf_OpenFileIdentifier(ClientFileMgr_t *pMgr, FileIdentifier_t *pFile);

#endif
