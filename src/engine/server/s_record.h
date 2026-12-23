// Demo recording and playback of the server. File name OURS, after s_record.cpp. Reconstructed source, not original Monolith source.
#ifndef __S_RECORD_H__
#define __S_RECORD_H__

#include "ServerMgr.h"

DRESULT     sm_DemoRecordClientEnter(CServerMgr *pServerMgr, Client *pClient);
DRESULT     sm_DemoRecordClientExit(CServerMgr *pServerMgr, Client *pClient);
DRESULT     sm_DemoRecordFrame(CServerMgr *pServerMgr, DDWORD frameTime);       // 0x1fb52
DRESULT     sm_DemoRecordPacket(CServerMgr *pServerMgr, Client *pClient, CPacket *pPacket);  // 0x1fabc (ours: name)
DRESULT     sm_StopDemoRecord(CServerMgr *pServerMgr);                            // 0x1fa24 (ours: name)

DRESULT     sm_PlayDemo(CServerMgr *pServerMgr, char *pFilename, BOOL bTimeDemo);
DRESULT     sm_StopDemoPlayback(CServerMgr *pServerMgr);                          // 0x1fce7 (ours: name)
DRESULT     sm_UpdateDemoPlayback(CServerMgr *pServerMgr, DDWORD *pFrameTime);  // 0x1fdd2

#endif  // __S_RECORD_H__
