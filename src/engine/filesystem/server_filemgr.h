// OURS: reconstructed declarations.
#ifndef OURS_SERVER_FILEMGR_H
#define OURS_SERVER_FILEMGR_H

// Engine declarations for server_filemgr.cpp.

class DStream;
struct FileEntry_t;
struct ServerFileMgr_t;

struct FileEntry_t* sf_GetFileList(ServerFileMgr_t *pMgr, char *pDirName);

#endif
