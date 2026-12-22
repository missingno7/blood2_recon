// NetMgr.cpp -- the network manager (slice), C:\proj\DE\NewNet\NetMgr.cpp.
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original source.
// Original file: C:\proj\DE\NewNet\NetMgr.cpp (Shogo 2.2 debug server.dll path); Blood II 2.1
//   Server.dll 0x1872a..0x1a0d0 (Client.exe has the same TU, /O2).
// Seeds: AVP2-Reconstructed src/kernel/net/netmgr.cpp (LT2.2; primary: same function set and order
//   for the driver/service/session part), Jupiter runtime/kernel/net/src/netmgr.cpp (a later rewrite;
//   only these simple functions survive), Shogo Linux/Mac symbols (LT1 names, types and order).
// Back-evolution: no fragment groups (LT1 keeps CQueuedPacket lists: DeletePacketList in Term); the
//   "dplay2" driver; CNetMgr::Disconnect without RemoveConnFragments and with the LT1 message;
//   IncSendCounter without the global send rate; NetDebugOut with vsprintf; RateTracker::Add only adds.
// Ours: comments, the three driver factory names.

// OURS: header order inferred. bdefs.h declares g_DebugLevel. Client-only bodies follow
// recon/experiments/opus-structural-1/netmgr_session_candidate.cpp (LT1 and Jupiter evidence).
// Session local names and conditional placement are reconstruction choices.
#include <stdlib.h>
#define __LT1_PACKET_MEMBERS__     // LT1 CPacket inline member set (Shogo Linux symbols); the Shogo 2.2 debug NetMgr calls its typed wrappers
#define __NETMGR_SESSION_API__    // OURS: existing Client session and driver declarations.
#define __NETMGR_DRIVER_CALLS__     // OURS: netmgr_lt1.h's network-implementation declarations (see there)
#include "bdefs.h"
#include "de_memory.h"
#include "netmgr.h"

extern float g_CV_AckTimeout; // Native mutable console descriptor, default1.5 in both images.
extern int  g_CV_ShowThruput;               // Server.dll 0x4ee84 (A) name
void DebugOut(char *pMsg, ...);             // serverde_impl.cpp (Server.dll 0x890b)
extern int  g_CV_ConnTroubleCount2;         // Server.dll 0x47c3c (A) name (initialized 70)
extern float g_CV_LatencySim;               // Server.dll 0x4ee60 (A) name
extern int  g_CV_AllowTimeout;              // Server.dll 0x47c44 (A) name (initialized 1)
extern int  g_CV_ShowConnStats;             // Server.dll 0x4ee54 (A) name
extern float g_CV_DropRate;                // Server.dll 0x4ee64 (A) name
extern int  g_CV_SendBandwidth;             // Server.dll 0x4ee30 "SendBandwidth"

// How long a connection waits before piggybacking an ack on an outgoing packet.
float ACKSEND_PIGGYBACK_TIMEOUT = 0.125f;          // Server.dll 0x48c3c (Shogo Linux name)

// How long a connection waits before sending an ack on its own.
float ACKSEND_TIMEOUT = 1.0f / 3.0f;          // Server.dll 0x48c40 (Shogo Linux name)

float ACKSEND_FORCETIME = 2.0f;           // Server.dll 0x48c44 (Shogo Linux name) (HandleReceivedPacket: forces an ack)

// Packet ID of the network manager's own packets, and their subtypes. SUB_ACK is in an error text of the
// original; the other names are OURS.
#define NETMGR_PACKET_ID        1
#define SUB_ACK                 0
#define SUB_FORCEDISCONNECT     1
#define SUB_PINGREPLY           2
#define SUB_PACKETGROUP         3
#define MAX_ACK_NAKS            8

#define PACKETERR_FRAGMENTED    (1<<3)      // CPacket::m_ErrorFlags (A) names; values (ReallySendPacket)
#define PACKETERR_GROUPED       (1<<4)

// Just used for the timestamp in debug output (this is a global so when debugging
// local games, the time frame is the same between client and server).
Counter g_NMTimeCounter(CSTART_MILLI);



// ------------------------------------------------------------------------ //
// Helpers
// ------------------------------------------------------------------------ //

WORD GetWordCRC(char *pData, WORD dataLen)	// char*: Shogo Linux GetWordCRC__FPcUs
{
	WORD crc, nWords, nBytes;

	crc = 0;
	nWords = dataLen >> 1;
	nBytes = dataLen - (nWords << 1);

	while(nWords--)
	{
		crc += *((WORD*)pData);
		pData += 2;
	}

	while(nBytes--)
	{
		crc += *pData;
		pData++;
	}

	return crc;
}


// Is this one of our group packets?
BOOL IsGroupPacket(CPacket *pPacket)
{
	if(pPacket->GetPacketID() == NETMGR_PACKET_ID && pPacket->m_Data[1] == SUB_PACKETGROUP)
		return TRUE;

	return FALSE;
}


// ------------------------------------------------------------------------ //
// CBaseConn
// ------------------------------------------------------------------------ //

CBaseConn::CBaseConn()
{
	m_Unk_58 = 0;
	m_Unk_54 = 0;
	m_ConnFlags = 0;
}


CBaseConn::~CBaseConn()
{
	m_pDriver->m_pNetMgr->DeletePacketList(m_RecvQueue);
	m_pDriver->m_pNetMgr->DeletePacketList(m_SendQueue);
	m_pDriver->m_pNetMgr->DeletePacketList(m_ReadyQueue);

	// Remove all queued packets.
	GDeleteAndRemoveElementsOB(m_Latent, m_pDriver->m_pNetMgr->m_LatentPacketBank);

	if(g_TransportDebug > 0)
	{
		dsi_PrintToConsole("Conn %p closing - total sent: %d, resent: %d, ratio: %.2f",
			this, m_OutgoingFrame, m_nResent, (float)m_nResent / (float)m_OutgoingFrame);
	}
}


BOOL CBaseConn::IsInTrouble()
{
	if(!(m_ConnFlags & CONNFLAG_LOCAL) && m_AckWait > g_CV_AckTimeout)
	{
		if(g_CV_ShowThruput > 0)
			dsi_PrintToConsole("Ack timeout (%.3f)", m_AckWait);

		return TRUE;
	}

	return FALSE;
}


// ------------------------------------------------------------------------ //
// CNetMgr
// ------------------------------------------------------------------------ //

CNetMgr::CNetMgr()
{
	m_pMainDriver = NULL;
	m_FrameTime = 0.0f;
	memset(&m_guidApp, 0, sizeof(m_guidApp));
	m_Flags = 0;
}


CNetMgr::~CNetMgr()
{
	Term();
}


BOOL CNetMgr::Init(char *pPlayerName)
{
	m_nGPacketBytes = 0;
	m_PlayerName[0] = 0;

	m_LatentPacketBank.SetCacheSize(256);
	m_nDroppedPackets = 0;
	m_pCurPrefix = g_EmptyString;

	strncpy(m_PlayerName, pPlayerName, sizeof(m_PlayerName));
	m_fLastTime = time_GetTime();

    SetAppGuid(NULL);
    m_pMainDriver = NULL;

	return TRUE;
}


void CNetMgr::Term()
{
	TermDrivers();

	m_PlayerName[0] = 0;
    m_pHandler = NULL;
	m_nGPacketBytes = 0;

    DeletePacketList(m_FreeQueuedPackets);
}


DRESULT CNetMgr::InitDrivers()
{
	TermDrivers();
	AddDriver("dplay2");
	AddDriver("internet");
    return DE_OK;
}


void CNetMgr::TermDrivers()
{
    DDWORD prevSize;

	while(m_Drivers.GetSize() > 0)
	{
		prevSize = m_Drivers.GetSize();
		RemoveDriver(m_Drivers[0]);
		if(prevSize == m_Drivers.GetSize())
			break;
	}
}


DRESULT CNetMgr::GetServiceList(NetService* &pListHead)
{
    DDWORD i;

    pListHead = NULL;
	for(i=0; i < m_Drivers; i++)
	{
		m_Drivers[i]->GetServiceList(pListHead);
	}

    return DE_OK;
}


DRESULT CNetMgr::FreeServiceList(NetService *pListHead)
{
	NetService *pCur, *pNext;

	for(pCur=pListHead; pCur; pCur=pNext)
	{
		pNext = pCur->m_pNext;
		delete pCur;
	}
    return DE_OK;
}


DRESULT CNetMgr::SelectService(HNETSERVICE hService)
{
	BaseService *pService;

	pService = (BaseService*)hService;
	if(m_Drivers.FindElement(pService->m_pDriver) == BAD_INDEX)
	{
		return LT_NOTINITIALIZED;
	}
	else
	{
        if(pService->m_pDriver->SelectService(pService) == DE_OK)
		{
			m_pMainDriver = pService->m_pDriver;
            return DE_OK;
		}
		else
		{
            return DE_ERROR;
		}
	}
}


// Client 0x3ee20 / 0x3ee50. Mac order follows SelectService.
#ifdef DE_CLIENT_COMPILE
DRESULT CNetMgr::GetSessionList(NetSession* &pListHead, char *pInfo)
{
	if(!m_pMainDriver)
		return LT_NOTINITIALIZED;

	return m_pMainDriver->GetSessionList(pListHead, pInfo);
}


DRESULT CNetMgr::FreeSessionList(NetSession *pListHead)
{
	NetSession *pCur, *pNext;

	for(pCur=pListHead; pCur; pCur=pNext)
	{
		pNext = pCur->m_pNext;
		delete pCur;
	}
	return DE_OK;
}
#endif


DRESULT CNetMgr::GetSessionName(char *pName, DDWORD bufLen)
{
	if(!m_pMainDriver)
	{
		pName[0] = 0;
		return LT_NOTINITIALIZED;
	}
	return m_pMainDriver->GetSessionName(pName, bufLen);
}


DRESULT CNetMgr::SetSessionName(const char *pName)
{
	if(!m_pMainDriver)
	{
		return LT_NOTINITIALIZED;
	}
	return m_pMainDriver->SetSessionName(pName);
}


DRESULT CNetMgr::GetLocalIpAddress(char *pAddress, DDWORD bufLen, unsigned short &hostPort)
{
	if(!m_pMainDriver)
	{
		pAddress[0] = 0;
		return LT_NOTINITIALIZED;
	}
	return m_pMainDriver->GetLocalIpAddress(pAddress, bufLen, hostPort);
}


// Server.dll 0x18941 (Update), 0x18c8a (BuildAckPacket).


void CNetMgr::Update(char *pPrefix, float curTime, BOOL bAllowTimeout)
{
	DDWORD i;
	float timeDelta;
	CBaseConn *pConn;
	GPOS pos;
	LatentPacket *pLatent;
	CPacketRef cPacket;

	m_pCurPrefix = pPrefix;

	timeDelta = curTime - m_fLastTime;
	if(timeDelta < 0.001f)
		timeDelta = 0.001f;
	else if(timeDelta > 0.3f)
		timeDelta = 0.3f;

	m_fLastTime = curTime;
	m_FrameTime = timeDelta;

	cPacket = packet_Get();

	for(i=0; i < m_Connections; i++)
	{
		pConn = m_Connections[i];

		if(pConn->m_ConnFlags & CONNFLAG_FORCEDISCONNECT)
		{
			cPacket->ResetWrite();
			cPacket->SetPacketID(NETMGR_PACKET_ID);
			cPacket->WriteByte(SUB_FORCEDISCONNECT);
			LagOrSend(cPacket, pConn, 0);
			LagOrSend(cPacket, pConn, 0);
			LagOrSend(cPacket, pConn, 0);
			Disconnect(pConn, DISCONNECTREASON_FORCED);
			i = (DDWORD)-1;
			continue;
		}

		// Countdown the latent packets and ship them off.
		for(pos=pConn->m_Latent.GetHeadPosition(); pos; )
		{
			pLatent = pConn->m_Latent.GetNext(pos);

			pLatent->m_SendTimeCounter += timeDelta;
			if(pLatent->m_SendTimeCounter >= g_CV_LatencySim)
			{
				ReallySendPacket(&pLatent->m_Packet, pConn);

				pConn->m_Latent.RemoveAt(pLatent);
				m_LatentPacketBank.Free(pLatent);
			}
		}

		// Update timers and do guaranteed delivery stuff...
		pConn->m_SendPPS.Update(timeDelta);
		pConn->m_SendBPS.Update(timeDelta);
		pConn->m_RecvPPS.Update(timeDelta);
		pConn->m_RecvBPS.Update(timeDelta);

		pConn->m_AckWait += timeDelta;
		pConn->m_AckTimer += timeDelta;
		pConn->m_PingTimer -= timeDelta;
		pConn->m_RecvWait += timeDelta;

		if(!(pConn->m_ConnFlags & CONNFLAG_LOCAL) && pConn->m_AckTimer > ACKSEND_TIMEOUT)
		{
			NetDebugOut2(pConn, 2, "Sending ack on packet %d.", pConn->m_IncomingFrame);

			cPacket = packet_Get();
			BuildAckPacket(pConn, cPacket);
			LagOrSend(cPacket, pConn, 0);
		}

		if(bAllowTimeout && g_CV_AllowTimeout)
		{
			if(pConn->m_RecvWait > pConn->m_pDriver->m_Bandwidth)
			{
				--i;

				if(g_DebugLevel > 0)
					dsi_PrintToConsole("Connection dead (timed out).");

				pConn->m_pDriver->Disconnect(pConn, DISCONNECTREASON_DEAD);
			}
		}
		else
		{
			pConn->m_RecvWait = 0.0f;
		}
	}

	// Output stats on stuff.
	if(g_CV_ShowConnStats)
	{
		for(i=0; i < m_Connections; i++)
		{
			pConn = m_Connections[i];

			NetDebugOut2(pConn, 0, "Conn %d Info - Ping: %.2f", i, pConn->m_Ping);

			NetDebugOut2(pConn, 0, "Conn %d Recv - Wait: %.1f, Q Size: %d, PPS: %.1f, BPS: %.1f",
				i, pConn->m_RecvWait, pConn->m_RecvQueue.GetSize(), pConn->m_RecvPPS.GetRate(), pConn->m_RecvBPS.GetRate());

			NetDebugOut2(pConn, 0, "Conn %d Send - Wait: %.1f, Q Size: %d, PPS: %.1f, BPS: %.1f",
				i, pConn->m_SendWait, pConn->m_SendQueue.GetSize(), pConn->m_SendPPS.GetRate(), pConn->m_SendBPS.GetRate());
		}
	}

	// Update the drivers.
	for(i=0; i < m_Drivers; i++)
		m_Drivers[i]->Update();
}


void CNetMgr::BuildAckPacket(CBaseConn *pConn, CPacket *pPacket)
{
	DDWORD nNaks, frame, i;
	GPOS pos;
	CQueuedPacket *pQueued, *pNext;

	pPacket->ResetWrite();
	pPacket->SetPacketID(NETMGR_PACKET_ID | MESSAGE_NOTHROTTLE);
	pPacket->WriteByte(SUB_ACK);

	// Ask for a ping every few seconds.
	if(pConn->m_PingTimer < 0.0f)
	{
		++pConn->m_PingID;
		pConn->m_PingCounter.StartMS();
		pConn->m_PingTimer = ((float)rand() / RAND_MAX) * 3.0f;

		pPacket->WriteByte(1);
		pPacket->WriteWord(pConn->m_PingID);
	}
	else
	{
		pPacket->WriteByte(0);
	}

	// The last frame we got in order and the next one we'll send.
	pPacket->WriteDWord(pConn->m_IncomingFrame ? pConn->m_IncomingFrame - 1 : (DDWORD)-1);
	pPacket->WriteDWord(pConn->m_OutgoingFrame);

	// NAK the frames missing between the ones we have.
	nNaks = 0;
	frame = pConn->m_IncomingFrame;
	pos = pConn->m_RecvQueue.GetHeadPosition();
	while(pos)
	{
		pQueued = pConn->m_RecvQueue.GetNext(pos);

		if(pos)
		{
			pNext = pConn->m_RecvQueue.GetAt(pos);
			for(i=pQueued->m_FrameCode+1; i < pNext->m_FrameCode; i++)
			{
				frame = i;
				pPacket->WriteDWord(i);
				if(++nNaks >= MAX_ACK_NAKS)
			break;
		}
	}

		if(nNaks >= MAX_ACK_NAKS)
			break;
	}

	if(nNaks < MAX_ACK_NAKS)
	{
		for(i=frame; i < pConn->m_HighestFrame; i++)
		{
			pPacket->WriteDWord(i);
			if(++nNaks >= MAX_ACK_NAKS)
			break;
		}
	}

	pConn->m_AckTimer = 0.0f;
}


CBaseDriver* CNetMgr::AddDriver(char *pInfo)
{
    CBaseDriver *pDriver = NULL;

	if(strcmp(pInfo, "local") == 0)
	{
		pDriver = ld_CreateDriver();
	}
	else if(strcmp(pInfo, "internet") == 0)
	{
        pDriver = CreateInternetDriver();
    }
    else if(strcmp(pInfo, "dplay2") == 0)
    {
        pDriver = dp2_CreateDriver();
	}

	if(pDriver)
	{
		pDriver->m_pNetMgr = this;

		if(!pDriver->Init())
		{
			delete pDriver;
            return NULL;
		}

		m_Drivers.Append(pDriver);
	}

	return pDriver;
}


void CNetMgr::RemoveDriver(CBaseDriver *pDriver)
{
    DDWORD index = m_Drivers.FindElement(pDriver);

	if(pDriver == m_pMainDriver)
        m_pMainDriver = NULL;

	delete pDriver;
	m_Drivers.Remove(index);
}


void CNetMgr::Disconnect(CBaseConn *id, int reason)
{
	if(!id)
	{
		return;
	}

    NetDebugOut2(id, 1, "CNetMgr::Disconnect called.");
	id->m_pDriver->Disconnect(id, reason);
}


// Server.dll 0x18ed1.


BOOL CNetMgr::SendPacket(CPacket *pPacket, CBaseConn *idSendTo, DDWORD packetFlags)
{
	DBYTE oldID;

	if(!idSendTo)
		return FALSE;

	packetFlags &= (MESSAGE_GUARANTEED | MESSAGE_NOTHROTTLE);

	// Drop unguaranteed packets if the connection is backed up.
	if(!((DBYTE)packetFlags & MESSAGE_GUARANTEED) && !(idSendTo->m_ConnFlags & CONNFLAG_LOCAL))
	{
		if(idSendTo->m_RecvQueue.GetSize() > (DDWORD)g_CV_ConnTroubleCount2 ||
			idSendTo->m_SendQueue.GetSize() > (DDWORD)g_CV_ConnTroubleCount2)
		{
			return TRUE;
		}
	}

	idSendTo->m_SendWait = 0.0f;

	oldID = pPacket->GetFullPacketID();
	pPacket->SetPacketID(pPacket->GetPacketID() | (DBYTE)packetFlags);
	return LagOrSend(pPacket, idSendTo, oldID);
}


void CNetMgr::StartGettingPackets()
{
	m_Flags |= NETMGR_GETTINGPACKETS;
}


void CNetMgr::EndGettingPackets()
{
	m_Flags &= ~NETMGR_GETTINGPACKETS;
}


BOOL CNetMgr::GetPacket(CPacket *pPacket)
{
	DDWORD i, trailerLen;
	CBaseDriver *pDriver;
	CBaseConn *pConn;
	CQueuedPacket *pQueued;
	GPOS pos;
	BOOL bRet;

	// Check the drivers.
	for(i=0; i < m_Drivers; i++)
	{
		pDriver = m_Drivers[i];

		if(pDriver->GetPacket(pPacket))
		{
			IncRecvCounter((CBaseConn*)pPacket->GetPacketSender(), pPacket->m_DataLen);

			pPacket->ResetRead();
			if(HandleReceivedPacket(pPacket, (CBaseConn*)pPacket->GetPacketSender(), TRUE))
				return TRUE;

			// Get the next packet from the same driver.
			i--;
		}
	}

	// Hand out the packets waiting on the connections.
	for(i=0; i < m_Connections; i++)
	{
		pConn = m_Connections[i];

		for(pos=pConn->m_ReadyQueue; pos; )
		{
			pQueued = pConn->m_ReadyQueue.GetNext(pos);

			memcpy(pPacket->GetData(), pQueued->m_pData, pQueued->m_DataLen);
			pPacket->m_DataLen = (D_WORD)pQueued->m_DataLen;
			pPacket->ResetRead();
			pPacket->m_pSender = pConn;

			bRet = HandleReceivedPacket(pPacket, pConn, FALSE);
			pConn->m_ReadyQueue.RemoveAt(pQueued);
			AddPacketToFreeList(pQueued);

			if(bRet)
				return TRUE;
		}

		if(!(pConn->m_ConnFlags & CONNFLAG_LOCAL))
		{
			pQueued = FindFrameInList(pConn->m_RecvQueue, pConn->m_IncomingFrame);
			if(pQueued)
			{
			pPacket->m_pSender = pConn;

				trailerLen = 4;
				if(pConn->m_ConnFlags & CONNFLAG_CRC)
					trailerLen = 6;

				pPacket->m_DataLen = (D_WORD)(pQueued->m_DataLen - trailerLen);
				memcpy(pPacket->GetData(), pQueued->m_pData, pPacket->m_DataLen);

				pConn->m_RecvQueue.RemoveAt(pQueued);
				AddPacketToFreeList(pQueued);
				OnRecvGuaranteedPacket(pConn);

				pPacket->ResetRead();
				if(!CheckGuaranteedInternal(pConn, pPacket))
					return TRUE;
			}
		}
	}

	return FALSE;
}


void CNetMgr::ResendConnQueues(CBaseConn *pConn)
{
	GPOS pos;
	CQueuedPacket *pPacket;

	if(!pConn)
		return;

	for(pos=pConn->m_SendQueue; pos; )
	{
		pPacket = pConn->m_SendQueue.GetNext(pos);
		pConn->m_pDriver->SendPacket(pPacket->m_pData, pPacket->m_DataLen, pPacket->m_AllocSize - pPacket->m_DataLen, pConn);
	}
}


BOOL CNetMgr::LagOrSend(CPacket *pPacket, CBaseConn *idSendTo, DBYTE oldPacketID)
{
	LatentPacket *pLatent;
	BOOL bRet;

	if(g_CV_LatencySim > 0.001f)
	{
		// Add it as a latent packet on this connection
		pLatent = m_LatentPacketBank.Allocate();
		pLatent->m_Packet.Init(pPacket->m_DataLen + 50, MAX_PACKET_LEN);
		memcpy(pLatent->m_Packet.m_Data.GetArray(), pPacket->GetData(), pPacket->m_DataLen);
		pLatent->m_Packet.m_DataLen = pPacket->m_DataLen;
		pLatent->m_Packet.m_ReadWritePos = pPacket->m_ReadWritePos;
		idSendTo->m_Latent.AddTail(pLatent);
		pLatent->m_SendTimeCounter = 0.0f;

		pPacket->SetPacketID(oldPacketID);
		return TRUE;
	}

	bRet = ReallySendPacket(pPacket, idSendTo);
	if(bRet)
	{
		IncSendCounter(idSendTo, pPacket->m_DataLen);
	}

	pPacket->SetPacketID(oldPacketID);
	return bRet;
}


void CNetMgr::IncRecvCounter(CBaseConn *id, DDWORD packetLen)
{
	if(!id)
		return;

	id->m_RecvPPS.Add(1.0f);
	id->m_RecvBPS.Add((float)packetLen);
}


void CNetMgr::IncSendCounter(CBaseConn *id, DDWORD packetLen)
{
	if(!id)
		return;

	id->m_SendPPS.Add(1.0f);
	id->m_SendBPS.Add((float)packetLen);
}


void CNetMgr::OnRecvGuaranteedPacket(CBaseConn *id)
{
    if(!id)
        return;

    AddQueueToFreeList(id->m_RecvQueue, id->m_IncomingFrame);
    id->m_IncomingFrame++;
}


// 0x1921e (192) NewConnectionNotify, 0x192de (97) DisconnectNotify, 0x1933f (903) ReallySendPacket,
//   0x196c6 (660) HandleReceivedPacket, 0x1995a (1050) CheckUnguaranteedInternal.


BOOL CNetMgr::NewConnectionNotify(CBaseConn *id)
{
	DebugOut("NewConnectionNotify\n");

	if(m_pHandler)
	{
		// Init the connection.
		id->m_HighestFrame = 0;
		id->m_IncomingFrame = 0;
		id->m_OutgoingFrame = 0;
		id->m_SendWait = 0.0f;
		id->m_RecvWait = 0.0f;
		id->m_Unk_5C = 0;
		id->m_PingTimer = 0.0f;
		id->m_Ping = 0.0f;
		id->m_AckWait = 0.0f;
		id->m_AckTimer = 0.0f;
		id->m_nResent = 0;

		m_Connections.Append(id);

		if(m_pHandler->NewConnectionNotify(id, id->m_ConnFlags & CONNFLAG_LOCAL))
		{
			return TRUE;
		}
		else
		{
			m_Connections.Remove(m_Connections.LastI());
		}
	}

	return FALSE;
}


void CNetMgr::DisconnectNotify(CBaseConn *id)
{
	DWORD index = m_Connections.FindElement(id);

	DebugOut("DisconnectNotify\n");

	// Remove the connection.
	if(index != BAD_INDEX)
	{
		if(m_pHandler)
			m_pHandler->DisconnectNotify(id);

		m_Connections.Remove(index);
	}
}


// Restore the caller's packet when ReallySendPacket returns (a guaranteed packet gets its
// frame number appended).
class PacketLenRestore
{
public:
			PacketLenRestore()
	{
				m_Pos = m_DataLen = 0;
				m_pPacket = NULL;
		}

	// OURS: Mac PacketLenRestore::Init at 0x45834 copies +0x34/+0x38 and returns 1.
	// The BOOL result is inferred from the Mac implementation.
	BOOL Init(CPacket *pPacket)
	{
		m_pPacket = pPacket;
		m_DataLen = pPacket->m_DataLen;
		m_Pos = pPacket->m_ReadWritePos;
		return TRUE;
	}

			~PacketLenRestore()
		{
				if(m_pPacket)
				{
					m_pPacket->m_DataLen = (D_WORD)m_DataLen;
					m_pPacket->m_ReadWritePos = (D_WORD)m_Pos;
				}
		}

	CPacket	*m_pPacket;
	DDWORD	m_DataLen, m_Pos;
};


BOOL CNetMgr::ReallySendPacket(CPacket *pPacket, CBaseConn *idSendTo)
{
	CPacketRef cGroup, cAck;
	CQueuedPacket *pQueued, *pCur;
	GPOS pos;
	float rate, limit, dropChance;
	PacketLenRestore restore;

	// Guaranteed packets get their frame number at the end.
	if(pPacket->m_Data[0] & MESSAGE_GUARANTEED)
	{
		restore.Init(pPacket);
		pPacket->WriteDWord(idSendTo->m_OutgoingFrame);
	}

	if(pPacket->m_ErrorFlags & (PACKETERR_READOVERFLOW|PACKETERR_WRITEOVERFLOW))
	{
		if(pPacket->m_ErrorFlags & PACKETERR_READOVERFLOW)
			dsi_PrintToConsole("*** Packet read overflow, disconnecting ***");
		else
			dsi_PrintToConsole("*** Packet write overflow, disconnecting ***");

		idSendTo->m_ConnFlags |= CONNFLAG_FORCEDISCONNECT;
		pPacket->m_ErrorFlags &= ~(PACKETERR_READOVERFLOW|PACKETERR_WRITEOVERFLOW);
		return FALSE;
	}

	pQueued = NULL;
	if(pPacket->m_Data[0] & MESSAGE_GUARANTEED)
	{
		// Keep it until it's acked.
		if(!(idSendTo->m_ConnFlags & CONNFLAG_LOCAL))
		{
			pQueued = GetFreeQueuedPacket(pPacket->m_DataLen);
			memcpy(pQueued->m_pData, pPacket->GetData(), pPacket->m_DataLen);
			pQueued->m_DataLen = pPacket->m_DataLen;
			pQueued->m_FrameCode = idSendTo->m_OutgoingFrame;
			idSendTo->m_SendQueue.AddTail(pQueued);
		}

		++idSendTo->m_OutgoingFrame;
	}

	if((pPacket->m_ErrorFlags & PACKETERR_FRAGMENTED) && pQueued)
	{
		pQueued->m_bResend = TRUE;
		return TRUE;
	}

	NetDebugOut2(idSendTo, 5, "Sent packet %d to connection %p (packet ID %d (%d), length %d).",
		idSendTo->m_OutgoingFrame, idSendTo, pPacket->GetPacketID(), pPacket->m_Data[0], pPacket->m_DataLen);

	// Throttle to the send bandwidth: drop unguaranteed packets, and guaranteed ones by chance.
	if(g_CV_SendBandwidth)
	{
		rate = idSendTo->m_SendBPS.GetRate();
		limit = (float)g_CV_SendBandwidth;
		if(!(pPacket->m_Data[0] & MESSAGE_NOTHROTTLE) && rate > limit)
		{
			static float maxPercent = 0.7f;

			dropChance = (rate - limit) / limit;
			if(dropChance < 0.0f)
				dropChance = 0.0f;
			else if(dropChance > maxPercent)
				dropChance = maxPercent;

			if(((float)rand() / RAND_MAX) < dropChance || !(pPacket->m_Data[0] & MESSAGE_GUARANTEED))
				return FALSE;
		}
	}

	// Send along any guaranteed packets waiting to go out.
	if(pPacket->m_ErrorFlags & PACKETERR_GROUPED)
	{
		for(pos=idSendTo->m_SendQueue; pos; )
		{
			pCur = idSendTo->m_SendQueue.GetNext(pos);
			if(!pCur->m_bResend)
				continue;

			if((int)(pCur->m_DataLen + 4) < pPacket->NumBytesToWrite())
			{
				if(!IsGroupPacket(pPacket))
				{
					CreateGroupPacket(cGroup);
					AddToGroup(cGroup, pPacket);
					pPacket = cGroup;
				}

				AddToGroup2(pPacket, pCur->m_pData, pCur->m_DataLen);
			}
			else
			{
				idSendTo->m_pDriver->SendPacket(pCur->m_pData, pCur->m_DataLen, pCur->m_AllocSize - pCur->m_DataLen, idSendTo);
				pCur->m_bResend = FALSE;
			}
		}
	}

	// Piggyback an ack if it is time.
	if(idSendTo->m_AckTimer > ACKSEND_PIGGYBACK_TIMEOUT && !(m_Flags & NETMGR_GETTINGPACKETS) &&
		!(idSendTo->m_ConnFlags & CONNFLAG_LOCAL) && pPacket->NumBytesToWrite() >= 44)
	{
		NetDebugOut2(idSendTo, 2, "Piggybacking ack on packet %d.", idSendTo->m_IncomingFrame);

		cAck = packet_Get();
		BuildAckPacket(idSendTo, cAck);

			if(IsGroupPacket(pPacket))
			{
			AddToGroup(pPacket, cAck);
			}
			else
			{
			CreateGroupPacket(cGroup);
			AddToGroup(cGroup, pPacket);
			AddToGroup(cGroup, cAck);
				pPacket = cGroup;
			}
		}

	return idSendTo->m_pDriver->SendPacket(pPacket->GetData(), pPacket->m_DataLen,
			pPacket->m_Data.GetSize() - pPacket->m_DataLen, idSendTo);
}


BOOL CNetMgr::HandleReceivedPacket(CPacket *pPacket, CBaseConn *pSender, BOOL bMaybeDrop)
{
	CPacketRef cPacket;			// unused; the Shogo 2.2 debug body constructs and releases it (name ours)
	float randVal;				// (name ours)
	CQueuedPacket *pQueued;
	D_WORD calcCRC;
	DDWORD frame;
	D_WORD packetCRC;
	D_WORD trailer;

	if(g_CV_DropRate > 0.0001f && bMaybeDrop)
	{
		if(pSender->m_ConnFlags & CONNFLAG_LOCAL)
		{
			dsi_PrintToConsole("Warning: using DropRate on local connection");
			dsi_PrintToConsole("         MUST use ForceRemote in addition");
		}

		// Ok, maybe drop the packet.
		randVal = ((float)rand() / RAND_MAX) * 100.0f;
		if(randVal < g_CV_DropRate)
		{
			++m_nDroppedPackets;

			frame = (DDWORD)-1;
			if(pPacket->m_Data[0] & MESSAGE_GUARANTEED)
				frame = *((DDWORD*)&pPacket->m_Data[pPacket->m_DataLen - 4]);

			NetDebugOut2(pSender, 1, "Dropping packet %lu", frame);
			return FALSE;
		}
	}

	pSender->m_RecvWait = 0.0f;

	if(pSender->m_ConnFlags & CONNFLAG_LOCAL)
	{
		++pSender->m_nPacketsReceived;
		NetDebugOut2(pSender, 4, "Got packet %d from connection %p (packet ID %d, length %d).",
			pSender->m_nPacketsReceived, pSender, pPacket->GetPacketID(), pPacket->m_DataLen);

		if(CheckGuaranteedInternal(pSender, pPacket) || CheckUnguaranteedInternal(pSender, pPacket))
			return FALSE;

		if(pPacket->m_Data[0] & MESSAGE_GUARANTEED)
			pPacket->m_DataLen -= 4;

		return TRUE;
	}

	if(pSender->m_ConnFlags & CONNFLAG_CRC)
	{
		if(pPacket->m_DataLen < 2)
			return FALSE;

		packetCRC = *((D_WORD*)&pPacket->m_Data[pPacket->m_DataLen - 2]);
		calcCRC = GetWordCRC((char*)pPacket->GetData(), pPacket->m_DataLen - 2);
		if(packetCRC != calcCRC)
		{
			NetDebugOut2(pSender, 1, "Bad CRC packet .. first byte %d.", (char)pPacket->m_Data[0]);
			return FALSE;
		}
	}

	if(CheckUnguaranteedInternal(pSender, pPacket))
		return FALSE;

	if(pPacket->m_Data[0] & MESSAGE_GUARANTEED)
	{
		trailer = 4;
		if(pSender->m_ConnFlags & CONNFLAG_CRC)
			trailer += 2;
		if(pPacket->m_DataLen < trailer)
			return FALSE;

		frame = *((DDWORD*)&pPacket->m_Data[pPacket->m_DataLen - trailer]);
		if(frame == pSender->m_IncomingFrame)
		{
			OnRecvGuaranteedPacket(pSender);
		}
		else if(frame < pSender->m_IncomingFrame)
		{
			return FALSE;
		}
		else if(frame > pSender->m_IncomingFrame)
		{
			if(!FindFrameInList(pSender->m_RecvQueue, frame))
			{
				// Hold onto it until we get the frames before it.
				pQueued = GetFreeQueuedPacket(pPacket->m_DataLen);
				pQueued->m_DataLen = pPacket->m_DataLen;
				memcpy(pQueued->m_pData, pPacket->GetData(), pPacket->m_DataLen);
				pQueued->m_FrameCode = frame;
				SortPacketIntoList(pSender->m_RecvQueue, pQueued);
			}

			pSender->m_AckTimer += ACKSEND_FORCETIME;
			return FALSE;
		}

		NetDebugOut2(pSender, 4, "Got packet %d from %p (packet ID %d (%d), length %d).",
			pSender->m_IncomingFrame, pSender, pPacket->GetPacketID(), pPacket->m_Data[0], pPacket->m_DataLen);

		if(CheckGuaranteedInternal(pSender, pPacket))
			return FALSE;

		trailer = 4;
		if(pSender->m_ConnFlags & CONNFLAG_CRC)
			trailer += 2;

		if(pPacket->m_DataLen < trailer)
			return FALSE;

		pPacket->m_DataLen -= trailer;
		++pSender->m_nPacketsReceived;
	}
	else
	{
		NetDebugOut2(pSender, 4, "Got packet from %p (packet ID %d, length %d).",
			pSender, pPacket->GetPacketID(), pPacket->m_DataLen);

		trailer = 0;
		if(pSender->m_ConnFlags & CONNFLAG_CRC)
			trailer += 2;

		if(pPacket->m_DataLen < trailer)
			return FALSE;

		pPacket->m_DataLen -= trailer;
		++pSender->m_nPacketsReceived;
	}

	return TRUE;
}


// The NetMgr's own packets (packet ID 1): acks with resend requests, forced disconnects, ping replies
// and packet groups. Returns TRUE if the packet was one of them.
BOOL CNetMgr::CheckUnguaranteedInternal(CBaseConn *id, CPacket *pPacket)
{
	// OURS: Shogo 2.2 debug 0x3ce67..0x3ce7a constructs three packet references,
	// released in reverse order at 0x3d3d7..0x3d3ea and on the early return.
	// cPacket is the third lifetime (-0x68), with no explicit access in the debug body.
	// Local names and the incoming packet reference spelling are inferred.
	CPacketRef cPong, cResend, cPacket;
	CPacket &packet = *pPacket;
	DBYTE subType;
	D_WORD pingID, groupLen;
	DDWORD ackFrame, nRequested, i, frame;
	DDWORD requested[16];
	CQueuedPacket *pQueued;

	if(packet.GetPacketID() != NETMGR_PACKET_ID)
		return FALSE;

	subType = packet.ReadByte();
	if(subType == SUB_ACK)
	{
		// Ack.
		id->m_AckWait = 0.0f;

		// Ping request?
		if(packet.ReadByte())
		{
			pingID = packet.ReadWord();

			cPong = packet_Get();
			cPong->ResetWrite();
			cPong->SetPacketID(NETMGR_PACKET_ID);
			cPong->WriteByte(SUB_PINGREPLY);
			cPong->WriteWord(pingID);
			SendPacket(cPong, id, 0);
		}

		ackFrame = packet.ReadDWord();
		id->m_HighestFrame = packet.ReadDWord();

		// The frames the other side is missing.
		nRequested = 0;
		while(packet.NumBytesToRead() >= sizeof(DDWORD))
		{
			requested[nRequested++] = packet.ReadDWord();
			if(nRequested >= MAX_ACK_NAKS)
				break;
		}

		if(ackFrame != (DDWORD)-1)
		{
			AddQueueToFreeList(id->m_SendQueue, ackFrame);
			NetDebugOut2(id, 2, "Got an ack on frame %d", ackFrame);
		}

		cResend = packet_Get();
		cResend->SetPacketID(NETMGR_PACKET_ID);
		cResend->WriteByte(SUB_PACKETGROUP);

		for(i=0; i < nRequested; i++)
		{
			frame = requested[i];

			pQueued = FindFrameInList(id->m_SendQueue, frame);
			if(pQueued)
			{
				// Only every other request is answered.
				if(!(pQueued->m_ResendRequests & 1))
				{
					NetDebugOut2(id, 2, "Resending frame %d (%s)", frame, (i >= nRequested) ? "extra" : "requested");
					++id->m_nResent;

					if(cResend->NumBytesToWrite() <= (int)(pQueued->m_DataLen + 2))
					{
						id->m_pDriver->SendPacket(cResend->GetData(), cResend->m_DataLen, cResend->NumBytesToWrite(), id);
						cResend->ResetWrite();
						cResend->WriteByte(SUB_PACKETGROUP);
					}

					if(cResend->NumBytesToWrite() >= (int)(pQueued->m_DataLen + 2))
					{
						cResend->WriteWord((D_WORD)pQueued->m_DataLen);
						cResend->WriteRaw(pQueued->m_pData, (D_WORD)pQueued->m_DataLen);
					}
					else
					{
						id->m_pDriver->SendPacket(pQueued->m_pData, pQueued->m_DataLen, pQueued->m_AllocSize - pQueued->m_DataLen, id);
					}
				}

				++pQueued->m_ResendRequests;
			}
			else
			{
				NetDebugOut(2, "Error in SUB_ACK: missing requested packet %d", frame);
			}
		}

		if(cResend->NumBytesWritten() > 0)
			id->m_pDriver->SendPacket(cResend->GetData(), cResend->m_DataLen, cResend->NumBytesToWrite(), id);
	}
	else if(subType == SUB_FORCEDISCONNECT)
	{
		NetDebugOut2(id, 1, "Forced disconnect!");
		id->m_pDriver->Disconnect(id, 4);
	}
	else if(subType == SUB_PINGREPLY)
	{
		// Ping reply.
		static float mult = 0.75f;

		if(packet.ReadWord() == id->m_PingID)
		{
			id->m_Ping = id->m_PingCounter.EndMS() / 1000.0f;
			id->m_Ping -= m_FrameTime * mult;
			if(id->m_Ping < 0.0f)
				id->m_Ping = 0.0f;
		}
	}
	else if(subType == SUB_PACKETGROUP)
	{
		// Packet group: unpack the subpackets into the ready queue.
		while(packet.NumBytesToRead() >= sizeof(D_WORD))
		{
			groupLen = packet.ReadWord();
			if((int)groupLen <= packet.NumBytesToRead())
			{
				pQueued = GetFreeQueuedPacket(groupLen);
				packet.ReadRaw(pQueued->m_pData, groupLen);
				pQueued->m_DataLen = groupLen;
				id->m_ReadyQueue.AddTail(pQueued);
			}
			else
			{
				NetDebugOut(0, "Invalid PACKETGROUP subpacket length");
			}
		}
	}
	else
	{
		NetDebugOut2(id, 2, "Got an invalid internal packet!");
	}

	return TRUE;
}


BOOL CNetMgr::CheckGuaranteedInternal(CBaseConn *id, CPacket *pPacket)
{
	return FALSE;
}


void CNetMgr::AddQueueToFreeList(CGLinkedList<CQueuedPacket*> &list, DDWORD frame)
{
	GPOS pos;
    CQueuedPacket *pPacket;

    pos = list.GetHeadPosition();
    while(pos)
	{
        pPacket = list.GetNext(pos);
        if(pPacket->m_FrameCode > frame)
			return;

        list.RemoveAt(pPacket);
        AddPacketToFreeList(pPacket);
	}
}


void CNetMgr::SortPacketIntoList(CGLinkedList<CQueuedPacket*> &list, CQueuedPacket *pPacket)
{
	GPOS pos;
    CQueuedPacket *pCur;

    pos = list.GetHeadPosition();
    while(pos)
	{
        pCur = list.GetNext(pos);
        if(pPacket->m_FrameCode < pCur->m_FrameCode)
		{
            list.InsertBefore(pCur, pPacket);
            return;
	}
}

    list.AddTail(pPacket);
}


void CNetMgr::AddPacketToFreeList(CQueuedPacket *pPacket)
{
	GPOS pos;
    CQueuedPacket *pCur, *pPrev;

    pPacket->m_DataLen = 0;

    pPrev = NULL;
    pos = m_FreeQueuedPackets.GetHeadPosition();
    while(pos)
	{
        pCur = m_FreeQueuedPackets.GetNext(pos);
        if(pPacket->m_AllocSize <= pCur->m_AllocSize)
			break;

        pPrev = pCur;
	}

    if(pPrev)
        m_FreeQueuedPackets.InsertAfter(pPrev, pPacket);
	else
        m_FreeQueuedPackets.AddTail(pPacket);
}


CQueuedPacket* CNetMgr::FindFrameInList(CGLinkedList<CQueuedPacket*> &list, DDWORD frame)
		{
	GPOS pos;
    CQueuedPacket *pCur;

    pos = list.GetHeadPosition();
    while(pos)
	{
        pCur = list.GetNext(pos);
        if(pCur->m_FrameCode == frame)
            return pCur;
        else if(pCur->m_FrameCode > frame)
            return NULL;
	}

    return NULL;
}


// Server.dll 0x19eaa.


CQueuedPacket* CNetMgr::GetFreeQueuedPacket(DDWORD size)
{
	GPOS pos;
	CQueuedPacket *pPacket;

	size += sizeof(WORD);	// OURS (comment): room for the packet CRC word (GetWordCRC)

	for(pos=m_FreeQueuedPackets; pos; )
	{
		pPacket = m_FreeQueuedPackets.GetNext(pos);
		if(pPacket->m_AllocSize >= (int)size)
		{
			m_FreeQueuedPackets.RemoveAt(pPacket);
			pPacket->m_ResendRequests = 0;
			pPacket->m_bResend = 0;
			return pPacket;
		}
	}

	pPacket = new CQueuedPacket;
	memset(pPacket, 0, sizeof(CQueuedPacket));
	pPacket->m_pData = new BYTE[size];
	pPacket->m_AllocSize = size;
	m_nGPacketBytes += size;
	return pPacket;
}


void CNetMgr::DeletePacketList(CGLinkedList<CQueuedPacket*> &list)
{
	GPOS pos;
    CQueuedPacket *pPacket;

    pos = list.GetHeadPosition();
    while(pos)
	{
        pPacket = list.GetNext(pos);
        if(pPacket->m_pData)
		{
            delete pPacket->m_pData;
            m_nGPacketBytes -= pPacket->m_AllocSize;
	}

        delete pPacket;
    }

    list.RemoveAll();
}


// 0x19f74 (60) CreateGroupPacket, 0x19fb0 (24) AddToGroup, 0x19fc8 (32) AddToGroup2.


void CNetMgr::CreateGroupPacket(CPacketRef &pPacket)
{
	pPacket = packet_Get();
	pPacket->SetPacketID(NETMGR_PACKET_ID);
	pPacket->WriteByte(SUB_PACKETGROUP);
}


void CNetMgr::AddToGroup(CPacket *pGroup, CPacket *pPacket)
{
	AddToGroup2(pGroup, pPacket->GetData(), pPacket->m_DataLen);
}


void CNetMgr::AddToGroup2(CPacket *pGroup, void *pData, int dataLen)
{
	// OURS: cPacket name inferred. The Shogo 2.2 debug copy (0x3d79c) constructs and
	// releases this packet reference around the group writes, as in HandleReceivedPacket.
	CPacketRef cPacket;

	ASSERT(IsGroupPacket(pGroup));

	pGroup->WriteWord((D_WORD)dataLen);
	pGroup->WriteRaw(pData, (D_WORD)dataLen);
}


void CNetMgr::SetAppGuid(DGUID *pAppGuid)
{
	if(pAppGuid)
	{
		memcpy(&m_guidApp, pAppGuid, sizeof(m_guidApp));
	}
	else
	{
		memset(&m_guidApp, 0, sizeof(m_guidApp));
	}
}


// Client 0x415d0. Jupiter GetDriver form.
#ifdef DE_CLIENT_COMPILE
CBaseDriver* CNetMgr::GetDriver(char* sDriver)
{
	for (DDWORD i = 0; i < m_Drivers.GetSize(); i++)
	{
		CBaseDriver* pDriver = m_Drivers[i];
		if (pDriver)
		{
			if (stricmp(pDriver->m_Name, sDriver) == 0)
			{
				return pDriver;
			}
		}
	}

	return NULL;
}
#endif


void CNetMgr::NetDebugOut(int debugLevel, char *pMsg, ...)
{
	char msg[500];
	va_list marker;

	if(debugLevel > g_TransportDebug)
		return;

	va_start(marker, pMsg);
    vsprintf(msg, pMsg, marker);
	va_end(marker);

    dsi_PrintToConsole("(%d) %s%s", g_NMTimeCounter.CountMS(), m_pCurPrefix, msg);
}


void CNetMgr::NetDebugOut2(CBaseConn *pConn, int debugLevel, char *pMsg, ...)
{
	char msg[500];
	va_list marker;

	if(debugLevel > g_TransportDebug)
		return;

	if(!g_bLocalDebug && ((pConn->m_ConnFlags & CONNFLAG_LOCAL) != 0))
		return;

	va_start(marker, pMsg);
    vsprintf(msg, pMsg, marker);
	va_end(marker);

    dsi_PrintToConsole("(%d) %s%s", g_NMTimeCounter.CountMS(), m_pCurPrefix, msg);
}
