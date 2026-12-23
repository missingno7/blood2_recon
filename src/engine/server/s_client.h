// Client handling of the server. Original file name from Jupiter. Reconstructed source, not original Monolith source.
// OURS: the declarations that servermgr_lt1.h already has are not repeated.
#ifndef __S_CLIENT_H__
#define __S_CLIENT_H__

#include "servermgr_lt1.h"

DRESULT     sm_AttachClient(CServerMgr *pServerMgr, Client *pParent, Client *pChild);
DRESULT     sm_DetachClient(CServerMgr *pServerMgr, Client *pClient);
DRESULT     sm_DetachClientChildren(CServerMgr *pServerMgr, Client *pClient);
void        sm_FreeClient(CServerMgr *pServerMgr, Client *pClient);
Client*     sm_FindClientByVirtualID(CServerMgr *pServerMgr, D_WORD virtualID);
void        sm_TellClientAboutSky(CServerMgr *pServerMgr, Client *pClient);
void        sm_SendCompressionTables(CServerMgr *pServerMgr, Client *pClient);  // OURS: name
FileIDInfo* sm_GetClientFileIDInfo(Client *pClient, D_WORD wFileID);

#endif  // __S_CLIENT_H__
