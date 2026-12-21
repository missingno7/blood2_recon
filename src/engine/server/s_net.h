// OURS: reconstructed declarations.
#ifndef OURS_S_NET_H
#define OURS_S_NET_H

// Engine declarations for S_Net.cpp.

#include "bdefs.h"

class CPacket;
class CServerMgr;
struct Client_t;

void SendServerMessage(CServerMgr *pServerMgr, DBYTE msgID, CPacket *pPacket, DDWORD packetFlags);  // S_Net.cpp 0x1e0a8 (void: strict definition)
DRESULT sm_AddOrQueueClientMessage(CServerMgr *pServerMgr, Client_t *pClient, DBYTE msgID, CPacket *pPacket, DDWORD packetFlags);  // S_Net.cpp 0x1e15d

#endif
