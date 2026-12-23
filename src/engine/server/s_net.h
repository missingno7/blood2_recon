// Server network declarations. File name from Jupiter. Addresses refer to Server.dll.
// Reconstructed source, not original Monolith source.
#ifndef ENGINE_S_NET_H
#define ENGINE_S_NET_H

#include "ServerMgr.h"

extern ServerPacketHandlerFn g_ServerHandlers[256];

BOOL        FillPacketFromInfo(CServerMgr *pServerMgr, Client *pClient, DObject *pObj, ObjInfo_t *pInfo,
                CPacket *pPacket);                                              // 0x1dc35
void        SendServerMessage(CServerMgr *pServerMgr, DBYTE msgID, CPacket *pPacket, DDWORD packetFlags);  // 0x1e0a8
void        SendToClient(CServerMgr *pServerMgr, Client *pClient, DBYTE msgID, CPacket *pPacket,
                BOOL bSendToAttachments, DDWORD packetFlags);                   // 0x1e0f2
DRESULT     sm_AddOrQueueClientMessage(CServerMgr *pServerMgr, Client *pClient, DBYTE msgID,
                CPacket *pPacket, DDWORD packetFlags);                          // 0x1e15d
void        SendToClientsInWorld(CServerMgr *pServerMgr, DBYTE msgID, CPacket *pPacket);  // 0x1e23c

CServerEvent* CreateServerEvent(CServerMgr *pServerMgr, int type);                // 0x1e291
void        FillSoundTrackPacketFromInfo(CServerMgr *pServerMgr, CSoundTrack *pSoundTrack,
                ObjInfo_t *pInfo, Client *pClient, CPacket *pPacket);             // 0x1e362
void        GetSoundFileIDInfoFlags(FileIDInfo *pFileIDInfo, FileIDInfo *pCurrent);  // 0x1e5a2
void        WriteEventToPacket(CServerMgr *pServerMgr, CServerEvent *pEvent, Client *pClient, CPacket *pPacket);  // 0x1e613
void        FillInPlaysoundMessage(CServerEvent *pEvent, Client *pClient, CPacket *pPacket);  // 0x1e62e (AVP2-Reconstructed)

DRESULT     ProcessIncomingPackets(CServerMgr *pServerMgr);                      // 0x1e854
void        InitServerNetHandlers();                                            // 0x1e932 (AVP2-Reconstructed name)

#endif  // ENGINE_S_NET_H
