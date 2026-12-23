// Demo recording and playback of the server. File name OURS, after s_record.cpp. Reconstructed source, not original Monolith source.
#ifndef __S_RECORD_H__
#define __S_RECORD_H__

#include "servermgr_lt1.h"

DRESULT     sm_DemoRecordClientEnter(CServerMgr *pServerMgr, Client *pClient);
DRESULT     sm_DemoRecordClientExit(CServerMgr *pServerMgr, Client *pClient);
DRESULT     sm_DemoRecordFrame(CServerMgr *pServerMgr, DDWORD frameTime);
DRESULT     sm_PlayDemo(CServerMgr *pServerMgr, char *pFilename, BOOL bTimeDemo);
DRESULT     sm_UpdateDemoPlayback(CServerMgr *pServerMgr, DDWORD *pFrameTime);

#endif  // __S_RECORD_H__
