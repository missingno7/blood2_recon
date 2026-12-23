// Server network declarations. Original file name unknown. Reconstructed source, not original Monolith source.
#ifndef ENGINE_S_NET_H
#define ENGINE_S_NET_H


#include "bdefs.h"

class CPacket;
class CServerMgr;
struct Client_t;

void SendServerMessage(CServerMgr *pServerMgr, DBYTE msgID, CPacket *pPacket, DDWORD packetFlags);  // S_Net.cpp 0x1e0a8 (void return)
DRESULT sm_AddOrQueueClientMessage(CServerMgr *pServerMgr, Client_t *pClient, DBYTE msgID, CPacket *pPacket, DDWORD packetFlags);  // S_Net.cpp 0x1e15d

#endif
