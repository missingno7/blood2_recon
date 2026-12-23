// Reconstructed source, not original Monolith source.
// OURS server file manager declarations. Original header name unknown.
#ifndef ENGINE_SERVER_FILEMGR_H
#define ENGINE_SERVER_FILEMGR_H


class DStream;
struct FileEntry_t;
struct ServerFileMgr_t;

struct FileEntry_t* sf_GetFileList(ServerFileMgr_t *pMgr, char *pDirName);

#endif
