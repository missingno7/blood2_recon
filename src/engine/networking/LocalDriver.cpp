// Reconstructed source, not original Monolith source.
// Same-process network driver for a local client and server.
// Shogo 2.2 debug records C:\proj\DE\NewNet\LocalDriver.cpp and names its packet fields.
// Based on AVP2-Reconstructed src/kernel/net/localdriver.cpp and include/localdriver.h.
// The pragma keeps optimization off for this file, as in the original build.
#define __NETMGR_DRIVER_CALLS__     // OURS: netmgr_lt1.h declares CNetMgr::NewConnectionNotify / DisconnectNotify
#include "servermgr_lt1.h"

#include "debug_output.h"
#include "engine_vars.h"

#define DISCONNECTREASON_LOCALDRIVER	1


// Packet holders sit on a size-sorted free list and a doubly linked waiting list.
class CPacketHolder
{
public:
	CPacketHolder();
	~CPacketHolder();

	DDWORD				m_Flags;		// 0x00 bit 0: on the waiting list
	int					m_AllocedLen;	// 0x04
	int					m_Len;		// 0x08
	DBYTE				*m_Data;		// 0x0c
	CPacketHolder		*m_pPrev;		// 0x10 waiting list
	CPacketHolder		*m_pNext;		// 0x14
	CPacketHolder		*m_pNextFree;	// 0x18 holder list (sorted by m_AllocedLen)
};


// 0xa0 bytes. The Server.dll vtable at 0x424f8 adds four slots to CBaseDriver.
class CLocalDriver : public CBaseDriver
{
public:

						CLocalDriver();
	virtual				~CLocalDriver();

	virtual DRESULT		Init();
	virtual void		Term();

	virtual void		Update();

	virtual void		LocalConnect(CBaseDriver *pOther);

	virtual void		Disconnect(CBaseConn *id, int reason);

	virtual DRESULT		SendPacket(void *pData, DDWORD dataLen, DDWORD spaceAfter, CBaseConn *idSendTo);
	virtual BOOL		GetPacket(CPacket *pPacket);

// Functions called between local drivers.
// NOTE:  These MUST be virtual so it actually executes the code from
//        the correct module!!
public:

	virtual void		ConnectToMe(CLocalDriver *pDriver);
	virtual void		DisconnectFromMe();

	virtual void		DoConnection(CLocalDriver *pDriver);
	virtual void		RecvPacket(void *pData, DDWORD len);

public:

	BOOL				m_bPendingConnection;	// 0x50

	CLocalDriver		*m_pConnection;			// 0x54
	CBaseConn			*m_pBaseConn;			// 0x58

	CPacketHolder		m_PacketHead;				// 0x5c list head (m_pNextFree)
	CPacketHolder		m_Waiting;				// 0x78 list head (m_pPrev/m_pNext)

	DDWORD				m_nBytesAlloced;		// 0x94
	DDWORD				m_nWaiting;				// 0x98
	DDWORD				m_nPackets;				// 0x9c
};


#pragma optimize("", off)

// Keep these inline definitions local. Putting them in the shared header
// changes code compiled in other units.
inline CBaseDriver::CBaseDriver()
{
	m_RecvTimeout = 120.0f;
	m_DriverFlags = 0;
}

inline CBaseDriver::~CBaseDriver()
{
}


CBaseDriver* CreateLocalDriver()
{
	return new CLocalDriver;
}

CPacketHolder::CPacketHolder()
{
	m_pNextFree = NULL;
	m_Flags = 0;
	m_Data = NULL;
}

CPacketHolder::~CPacketHolder()
{
	if(m_Data)
	{
		delete m_Data;
		m_Data = NULL;
	}
}

CLocalDriver::CLocalDriver()
{
	m_Waiting.m_pPrev = m_Waiting.m_pNext = &m_Waiting;

	memset(&m_PacketHead, 0, sizeof(m_PacketHead));
	m_PacketHead.m_pNextFree = &m_PacketHead;
	m_PacketHead.m_Len = -1;
	m_PacketHead.m_AllocedLen = -1;
	m_PacketHead.m_Flags = 2;

	m_nPackets = 0;
	m_nWaiting = 0;
	m_nBytesAlloced = 0;

	m_pConnection = NULL;
	m_pBaseConn = NULL;

	m_RecvTimeout = 1000000.0f;
	m_bPendingConnection = FALSE;
}

CLocalDriver::~CLocalDriver()
{
	Term();
}

DRESULT CLocalDriver::Init()
{
	strcpy(m_Name, "local");
	return TRUE;
}

void CLocalDriver::Term()
{
	CPacketHolder *pCur;

	// Free all the packet holders.
	pCur = m_PacketHead.m_pNextFree;
	while(pCur != &m_PacketHead)
	{
		CPacketHolder *pDelete = pCur;
		pCur = pCur->m_pNextFree;

		ASSERT(pDelete != &m_PacketHead);
		m_nBytesAlloced -= pDelete->m_AllocedLen;
		delete pDelete;
	}

	ASSERT(m_nBytesAlloced == 0);
	m_PacketHead.m_pNextFree = &m_PacketHead;
	m_Waiting.m_pPrev = m_Waiting.m_pNext = &m_Waiting;
	m_nPackets = 0;
	m_nWaiting = 0;

	// Disconnect from the connection (if any).
	if(m_pConnection)
	{
		// Must have m_pConnection NULL before telling it to disconnect or it'll
		// get into infinite recursion.
		CLocalDriver *pConn = m_pConnection;
		m_pConnection = NULL;

		pConn->DisconnectFromMe();
	}

	if(m_pBaseConn)
	{
		delete m_pBaseConn;
		m_pBaseConn = NULL;
	}
}

void CLocalDriver::Update()
{
	if(m_bPendingConnection)
	{
		m_bPendingConnection = FALSE;

		if(!g_bForceRemote)
		{
			m_pBaseConn->m_ConnFlags = CONNFLAG_LOCAL;
		}

		if(m_pNetMgr->NewConnectionNotify(m_pBaseConn))
			return;

		delete m_pBaseConn;
		m_pBaseConn = NULL;
		m_pConnection = NULL;
	}
}

void CLocalDriver::LocalConnect(CBaseDriver *pBaseDriver)
{
	CLocalDriver *pConn;

	pConn = (CLocalDriver*)pBaseDriver;

	pConn->ConnectToMe(this);
	DoConnection(pConn);
}

void CLocalDriver::Disconnect(CBaseConn *id, int reason)
{
	DebugOut("CLocalDriver::Disconnect\n");
	m_pNetMgr->DisconnectNotify(id);
	Term();
}

DRESULT CLocalDriver::SendPacket(void *pData, DDWORD dataLen, DDWORD spaceAfter, CBaseConn *idSendTo)
{
	if(m_pConnection)
	{
		m_pConnection->RecvPacket(pData, dataLen);
		return TRUE;
	}

	return FALSE;
}

BOOL CLocalDriver::GetPacket(CPacket *pPacket)
{
	CPacketHolder *pHolder;
	DBYTE *pDest;

	pHolder = m_Waiting.m_pNext;
	if(!m_pBaseConn || pHolder == &m_Waiting || m_bPendingConnection)
		return FALSE;

	// Here's your packet...
	pDest = pPacket->m_Data.GetArray();
	memcpy(pDest, pHolder->m_Data, pHolder->m_Len);
	pPacket->m_Len = (WORD)pHolder->m_Len;

	// Here's who sent it...
	pPacket->m_pSender = m_pBaseConn;

	// Remove it from the waiting list.
	pHolder->m_pPrev->m_pNext = pHolder->m_pNext;
	pHolder->m_pNext->m_pPrev = pHolder->m_pPrev;
	pHolder->m_Flags &= ~1;

	// One less waiting packet...
	--m_nWaiting;
	return TRUE;
}

void CLocalDriver::ConnectToMe(CLocalDriver *pDriver)
{
	DoConnection(pDriver);
}

void CLocalDriver::DisconnectFromMe()
{
	if(m_pBaseConn)
		Disconnect(m_pBaseConn, DISCONNECTREASON_LOCALDRIVER);
}

void CLocalDriver::DoConnection(CLocalDriver *pDriver)
{
	if(!m_pConnection)
	{
		m_pBaseConn = new CBaseConn;
		m_pBaseConn->m_pDriver = this;

		m_pConnection = pDriver;

		// This makes it wait until it gets update to notify everyone that
		// we made a new connection.  This is because you don't want the
		// connection notification coming in at an inconvenient time.
		m_bPendingConnection = TRUE;
	}
}

void CLocalDriver::RecvPacket(void *pData, DDWORD len)
{
	CPacketHolder *pCur, *pHolder, *pTail;

	// Find the smallest free holder that fits.
	pCur = m_PacketHead.m_pNextFree;
	pHolder = NULL;
	while(pCur != &m_PacketHead)
	{
		if(!(pCur->m_Flags & 3) && pCur->m_AllocedLen >= (int)len)
		{
			pHolder = pCur;
			break;
		}

		pCur = pCur->m_pNextFree;
	}

	if(!pHolder)
	{
		pHolder = new CPacketHolder;
		memset(pHolder, 0, sizeof(CPacketHolder));
		pHolder->m_AllocedLen = len;
		pHolder->m_Data = new DBYTE[len];

		++m_nPackets;
		m_nBytesAlloced += len;

		// Insert it sorted by size.
		pCur = &m_PacketHead;
		while(1)
		{
			if((int)len <= pCur->m_pNextFree->m_AllocedLen || pCur->m_pNextFree == &m_PacketHead)
			{
				pHolder->m_pNextFree = pCur->m_pNextFree;
				pCur->m_pNextFree = pHolder;
				break;
			}

			pCur = pCur->m_pNextFree;
		}
	}

	ASSERT(pHolder->m_AllocedLen >= (int)len);
	ASSERT(pHolder->m_Data != NULL);
	memcpy(pHolder->m_Data, pData, len);
	pHolder->m_Len = len;

	// Put it at the end of the waiting list.
	pTail = m_Waiting.m_pPrev;
	pHolder->m_pNext = pTail->m_pNext;
	pHolder->m_pPrev = pTail;
	pTail->m_pNext = pHolder;
	pHolder->m_pNext->m_pPrev = pHolder;
	pHolder->m_Flags |= 1;

	++m_nWaiting;
}

#pragma optimize("", on)
