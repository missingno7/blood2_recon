// OURS: reconstructed declarations.
#ifndef ENGINE_SERVER_WORLD_H
#define ENGINE_SERVER_WORLD_H

// Engine declarations for ServerMgr.cpp.

#include "basedefs_de.h"

class CServerMgr;
struct VisitPVSRequest;

void BPrint(char *pMsg, ...);
DRESULT sm_SetPortalFlags(CServerMgr *pServerMgr, char *pPortalName, DDWORD flags);

#endif
