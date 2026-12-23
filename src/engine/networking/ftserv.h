// Defines the file transfer server routines.  Basically, you create
// a file transfer server for each client you want to send files to.
//
// Reconstructed source, not original Monolith source.
// Adapted from Jupiter ftserv.h; the original header name is inferred.
// Shogo Linux names FTServ_t, FTInitStruct_t and the routines.

#ifndef __FTSERV_H__
#define __FTSERV_H__

#include "basetypes_de.h"

class CNetMgr;
class CBaseConn;
class CPacket;
class DStream;


// ----------------------------------------------------------------------- //
// Defines.
// ----------------------------------------------------------------------- //

// File flags.
#define FFLAG_NEEDED            (1<<0)  // The client must have this file.
#define FFLAG_SENDWAIT          (1<<1)  // Just an optimization for when a client gets on,
                                        // doesn't send a separate packet for each file.
#define FFLAG_CLIENTWANTS       (1<<1)  // The client requested this file to be sent.
                                        // (intentionally the same as FFLAG_SENDWAIT)
#define FFLAG_TRANSFERRING      (1<<2)  // This file is currently being transferred.


// Todo numbers.
#define TODO_RETURN             0       // Just return and forget about the error.
#define TODO_REMOVEFILE         1       // Forget about the error file.


#define FTSFLAG_ONLYSENDNEEDED      (1<<0)  // Only send files marked as needed.
#define FTSFLAG_DONTSENDANYTHING    (1<<1)  // Don't try to send any files right now.
#define FTSFLAG_LOCAL               (1<<2)  // This is local (so use the clienthack_ stuff).


// ----------------------------------------------------------------------- //
// Structures.
// ----------------------------------------------------------------------- //

struct FTServ_t;


// Initialization structure for the file transfer server.
typedef struct FTInitStruct_t
{
    // Open and close functions.
    DStream* (*m_OpenFn)(FTServ_t *hServ, char *pFilename);
    void (*m_CloseFn)(FTServ_t *hServ, DStream *pStream);

    // Called when a file can't be opened.  Return a TODO number (defined above).
    int (*m_CantOpenFileFn)(FTServ_t *hServ, char *pFilename);

    CNetMgr         *m_pNetMgr;
    CBaseConn       *m_ConnID; // Who we're talking to.
} FTInitStruct;


// ----------------------------------------------------------------------- //
// Routines.
// ----------------------------------------------------------------------- //

// Create and delete the file transfer server.
FTServ_t* fts_Init(FTInitStruct *pStruct, DDWORD flags);
void fts_Term(FTServ_t *hServ);

// User data..
void* fts_GetUserData1(FTServ_t *hServ);
void fts_SetUserData1(FTServ_t *hServ, void *pData);

// Change the way the server is operating.
void fts_SetServerFlags(FTServ_t *hServ, DDWORD flags);
DDWORD fts_GetServerFlags(FTServ_t *hServ);

// Ask how many of each type of file are waiting to be verified.
DDWORD fts_GetNumNeededFiles(FTServ_t *hServ);
DDWORD fts_GetNumTotalFiles(FTServ_t *hServ);

// Add a file that the client needs to verify.  Every file you have must have
// a unique ID for it.  **NOTE** it assumes pFilename is allocated so it just
// stores the pointer instead of using up more memory.
int fts_AddFile(FTServ_t *hServ, char *pFilename, DDWORD fileSize, DDWORD fileID, unsigned short flags);

// Send out all the info for files with FFLAG_SENDWAIT.
void fts_FlushAddedFiles(FTServ_t *hServ);

// Clear the file list.  Does NOT stop the current file transfer, so
// if the file pointers are becoming invalid, then you must clear the files
// and stop the transfer.
void fts_ClearFiles(FTServ_t *hServ);

// Stops the current file transfer if one is happening.
void fts_StopTransfer(FTServ_t *hServ);

// Call this when a packet comes in from the client.
BOOL fts_ProcessPacket(FTServ_t *hServ, CPacket *pPacket);

// Call as often as possible.
void fts_Update(FTServ_t *hServ, float timeDelta);


#endif  // __FTSERV_H__
