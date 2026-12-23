// Sends the client update with the active commands and the queued sound updates.
// Original file name from AVP2-Reconstructed (cnet.cpp), written like C_Util.cpp and S_Net.cpp. In Client.exe the function stands
// between BindMgr.cpp and C_Util.cpp, together with its own CPacket template code and strings.
// Based on AVP2-Reconstructed src/client/cnet.cpp.
// Reconstructed source, not original Monolith source.

#define __LT1_PACKET_MEMBERS__ // OURS: typed CPacket writes as in S_Net.
#define __NETMGR_DRIVER_CALLS__ // This TU calls the existing RateTracker::Update API.
#define __CLIENTMGR_IMPL__
#include "bdefs.h"
#include "servermgr_lt1.h"
#include "objectmgr.h"
#include "soundmgr.h"
#include "cutil_clientmgr_lt1.h"
#include "consolecommands.h"
#include <string.h>

// Client.exe 0x1600. It writes each command to the packet before saving
// the command bytes for the next update.
#define MAX_UPDATE_COMMANDS      64

extern int g_CV_UpdateRate;       // Client.exe reads the low byte at VA 0x48776c. The name follows later source.
extern int g_CV_ConnTroubleCount3; // target VA 0x487778; static initial value 50
extern int g_CV_SendBandwidth;    // target VA 0x490258; 0 disables the rate test

// The name comes from Shogo Mac (Client.exe 0x1735-0x1777).
inline BOOL IsConnectionFucked(CBaseConn *pConn)
{
    if(!pConn)
        return FALSE;
    if(pConn->m_Incoming.GetSize() > g_CV_ConnTroubleCount3 ||
       pConn->m_SendQueue.GetSize() > g_CV_ConnTroubleCount3)
        return TRUE;
    if(g_CV_SendBandwidth && pConn->m_SendBPS.GetRate() > (float)g_CV_SendBandwidth)
        return TRUE;
    if(pConn->IsInTrouble())
        return TRUE;
    return FALSE;
}

void CClientMgr::SendUpdateUnGuaranteed(CNetMgr *pNetMgr, CBaseConn *idSendTo,
                                        int *pCommands, int nCommands)
{
    SmartPointer<CPacket> cPacket;
    DBYTE updateRate;
    BOOL bRateChanged;
    BOOL bSend;
    DDWORD nToSave;
    int i;
    DBYTE commandBytes[256];

    m_TimeSinceUpdate += m_FrameTime;
    cPacket = packet_Get();

    updateRate = (DBYTE)g_CV_UpdateRate;
    updateRate = DCLAMP(updateRate, 2, 60);

    cPacket->WriteByte(updateRate);
    bRateChanged = updateRate != m_LastUpdateRate;
    m_LastUpdateRate = updateRate;

    cPacket->WriteByte((DBYTE)nCommands);
    for(i = 0; i < nCommands; ++i)
    {
        cPacket->WriteByte((DBYTE)pCommands[i]);
        commandBytes[i] = (DBYTE)pCommands[i];
    }

    nToSave = nCommands < MAX_UPDATE_COMMANDS ? nCommands : MAX_UPDATE_COMMANDS;

    bSend = FALSE;
    if(bRateChanged || nCommands > MAX_UPDATE_COMMANDS ||
       m_nLastCommands != nToSave ||
       m_SoundMgr.m_SoundUpdatePacket.NumBytesWritten() > 0 ||
       memcmp(m_LastCommands, pCommands, nToSave) != 0)
        bSend = TRUE;
    else if(m_TimeSinceUpdate > 0.2f && !IsConnectionFucked(idSendTo))
        bSend = TRUE;

    if(bSend)
    {
        cPacket->SetPacketID(CMSG_UPDATE);

        if(!cPacket->Append(m_SoundMgr.m_SoundUpdatePacket))
        {
            m_SoundMgr.m_SoundUpdatePacket.SetPacketID(CMSG_SOUNDUPDATE);
            pNetMgr->SendPacket(&m_SoundMgr.m_SoundUpdatePacket, idSendTo, 0);
        }

        pNetMgr->SendPacket(cPacket, idSendTo, 0);

        // The send test compares the same byte prefix of the command array on the next update.
        memcpy(m_LastCommands, pCommands, nToSave);
        m_nLastCommands = nToSave;
        m_TimeSinceUpdate = 0.0f;
    }
}
