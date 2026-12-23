// Reconstructed source, not original Monolith source.
// OURS client file manager declarations. Original header name unknown.
// S marks Shogo names.
#ifndef ENGINE_CLIENT_FILEMGR_H
#define ENGINE_CLIENT_FILEMGR_H


class DStream;
struct ClientFileMgr_t;
struct FileIdentifier_t;
typedef struct FileRef_t FileRef;

FileIdentifier_t *cf_GetFileIdentifier(ClientFileMgr_t *pMgr, FileRef_t *pDesc, unsigned char typeCode);  // 0x4690 (S)
const char *cf_GetFilename(ClientFileMgr_t *pMgr, FileRef_t *pFileRef);  // Client.exe 0x45e0 (Shogo name). Original return constness unknown.
DStream *cf_OpenFile(ClientFileMgr_t *pMgr, FileRef_t *pDesc);  // 0x48b0 (S)
DStream *cf_OpenFileIdentifier(ClientFileMgr_t *pMgr, FileIdentifier_t *pFile);

#endif
