// Client handling of the server. Original file name from Jupiter. Reconstructed source, not original Monolith source.
// OURS: the declarations that servermgr_lt1.h already has are not repeated.
#ifndef __S_CLIENT_H__
#define __S_CLIENT_H__

#include "ServerMgr.h"

DRESULT     sm_AttachClient(CServerMgr *pServerMgr, Client *pParent, Client *pChild);
DRESULT     sm_DetachClient(CServerMgr *pServerMgr, Client *pClient);
DRESULT     sm_DetachClientChildren(CServerMgr *pServerMgr, Client *pClient);
void        sm_FreeClient(CServerMgr *pServerMgr, Client *pClient);
Client*     sm_FindClientByVirtualID(CServerMgr *pServerMgr, D_WORD virtualID);
BOOL        sm_SetClientState(CServerMgr *pServerMgr, Client *pClient, int state);  // 0x1c3ba (AVP2-Reconstructed)
void        sm_UpdateClientState(CServerMgr *pServerMgr, Client *pClient);  // 0x1c655
void        sm_UpdateClientInWorld(CServerMgr *pServerMgr, Client *pClient);  // 0x1ccea
void        sm_SetSendSkyDef(CServerMgr *pServerMgr);  // 0x1d422 (AVP2-Reconstructed)
void        sm_TellClientAboutSky(CServerMgr *pServerMgr, Client *pClient);
DRESULT     sm_RemoveObjectFromSky(CServerMgr *pServerMgr, DObject *pObject);  // 0x1d4d1 (AVP2-Reconstructed)
void        sm_SendCompressionTables(CServerMgr *pServerMgr, Client *pClient);  // OURS: name
FileIDInfo* sm_GetClientFileIDInfo(Client *pClient, D_WORD wFileID);            // 0x1d534 (Shogo)

#endif  // __S_CLIENT_H__
