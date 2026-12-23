// OURS: server world entry points. Original file name unknown.
#ifndef ENGINE_SERVER_WORLD_H
#define ENGINE_SERVER_WORLD_H


#include "basedefs_de.h"

class CServerMgr;
struct VisitPVSRequest;

void BPrint(char *pMsg, ...);
DRESULT sm_SetPortalFlags(CServerMgr *pServerMgr, char *pPortalName, DDWORD flags);

#endif
