// Object save and restore entry points. File name from Jupiter.
// LT1 passes the server manager to both routines. Shogo supplies the names.
// Reconstructed source, not original Monolith source.
#ifndef __GAME_SERIALIZE_H__
#define __GAME_SERIALIZE_H__

#include "ServerMgr.h"

void        sm_SaveObjects(CServerMgr *pServerMgr, DStream *pStream, ObjectList *pList,
                DDWORD dwParam, DDWORD flags);                                   // Server.dll 0xcc07
DRESULT     sm_RestoreObjects(CServerMgr *pServerMgr, DStream *pStream,
                DDWORD dwParam, DDWORD flags);                                   // Server.dll 0xd4b2

#endif  // __GAME_SERIALIZE_H__
