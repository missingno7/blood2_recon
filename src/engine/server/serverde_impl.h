// ServerDE creation and callbacks. Jupiter supplies the header name.
// Declarations follow the functions with external linkage in LT1.
// LT1 passes CServerMgr explicitly and installs the callbacks in ServerDE.
// Reconstructed source, not original Monolith source.
#ifndef __SERVERDE_IMPL_H__
#define __SERVERDE_IMPL_H__

#include "ServerMgr.h"

ServerDE*   CreateLTServerDE(CServerMgr *pServerMgr);   // Server.dll 0x215a7 (Shogo)
void        si_SetupServerDE(ServerDE *pServerDE);
DBOOL       si_GetPointShade(DVector *pPoint, DVector *pColor);

ObjectList* si_CreateObjectList();
ObjectLink* si_AddObjectToList(ObjectList *pList, HOBJECT hObj);
void        si_RemoveObjectFromList(ObjectList *pList, HOBJECT hObj);
void        si_RelinquishList(ObjectList *pList);

DRESULT     si_GetModelFrameBox(HOBJECT hObj, DVector *pMin, DVector *pMax);
DRESULT     si_SaveObjects(char *pszSaveFileName, ObjectList *pList, DDWORD dwParam, DDWORD flags);
DRESULT     si_RestoreObjects(char *pszRestoreFileName, DDWORD dwParam, DDWORD flags);
DRESULT     si_LoadWorld(char *pszWorldFileName, DDWORD flags);
DRESULT     si_RunWorld();

DRESULT     si_UpdateSessionName(const char *sName);
DRESULT     si_GetSessionName(char *sName, DDWORD dwBufferSize);
DRESULT     si_GetTcpIpAddress(char *sAddress, DDWORD dwBufferSize, D_WORD &hostPort);
DRESULT     si_SendToServerApp(char *pMsg);

#endif  // __SERVERDE_IMPL_H__
