// LocalDriver.cpp -- the local (same process) network driver: the client's and the server's
// CLocalDriver talk to each other directly, without a transport.
// Blood II 2.1 Server.dll 0x13048..0x1375f (the whole TU), Client.exe 0x35570..0x35dcb.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: C:\proj\DE\NewNet\LocalDriver.cpp (Shogo 2.2 debug server.dll path).
// Seeded unit (recon/seeded/engine_avp2): AVP2-Reconstructed src/kernel/net/localdriver.cpp +
//   include/localdriver.h (LT2.2 Talon, byte-matched by that project; the same file is built without
//   optimization there too) back-evolved to LT1; Jupiter's localdriver.cpp is a later rewrite.
// Names: Shogo Linux server.dll symbols (CPacketHolder, CLocalDriver methods and their parameter types,
//   CreateLocalDriver -- kept under the AVP2 name ld_CreateDriver that NetMgr.cpp's AddDriver binds);
//   member names (A).
// Code generation [STRICT, both modules]: every function of the file is compiled without optimization
//   (frame pointer, `this` spilled, no register allocation) while inline expansion stays on (the
//   CBaseDriver constructor / destructor are expanded) and the template COMDAT CMoArray::GetArray is
//   optimized (Server.dll 0x1375f `mov eax,[ecx]; ret`). That is what `#pragma optimize("", off)` around
//   the functions gives under the module flags (/O1 Server.dll: `push 1; pop eax`, `and [m],0`, `leave`;
//   /O2 Client.exe: `mov`, `mov esp,ebp`). The pragma itself is OURS (hypothesis; the original may have
//   used a per-file project setting with the same effect).
// LT1 vs the seed: CPacketHolder (seed CLocalPacketHolder); RecvPacket(void*, DDWORD); no
//   GetPacketOverhead slot; g_CV_ForceRemote (s_client.cpp's console
//   variable) instead of g_bForceRemote.
#define __NETMGR_DRIVER_CALLS__     // OURS: netmgr_lt1.h declares CNetMgr::NewConnectionNotify / DisconnectNotify
#include "servermgr_lt1.h"

void DebugOut(char *pMsg, ...);                 // serverde_impl.cpp (Server.dll 0x890b)
extern int  g_CV_ForceRemote;                   // 0x4ee6c "ForceRemote"

#define DISCONNECTREASON_LOCALDRIVER	1


// Packet buffer (0x1c bytes [STRICT new 0x1c]). Holders are kept on a size-sorted free list and
// a doubly-linked waiting list.
class CPacketHolder
{
public:
	CPacketHolder();
	~CPacketHolder();

	DDWORD				m_Flags;		// 0x00 bit 0: on the waiting list
	int					m_AllocSize;	// 0x04
	int					m_DataLen;		// 0x08
	DBYTE				*m_pData;		// 0x0c
	CPacketHolder		*m_pPrev;		// 0x10 waiting list
	CPacketHolder		*m_pNext;		// 0x14
	CPacketHolder		*m_pNextFree;	// 0x18 holder list (sorted by m_AllocSize)
};


// 0xa0 bytes [STRICT new 0xa0]; vtable Server.dll 0x424f8 (CBaseDriver's 26 slots + 4).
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
	virtual void		RecvPacket(void *pData, int dataLen);

public:

	BOOL				m_bPendingConnection;	// 0x50

	CLocalDriver		*m_pConnection;			// 0x54
	CBaseConn			*m_pBaseConn;			// 0x58

	CPacketHolder		m_Holders;				// 0x5c list head (m_pNextFree)
	CPacketHolder		m_Waiting;				// 0x78 list head (m_pPrev/m_pNext)

	DDWORD				m_nAllocatedBytes;		// 0x94
	DDWORD				m_nWaiting;				// 0x98
	DDWORD				m_nPackets;				// 0x9c
};


// OURS (hypothesis, see the header): the functions of this file are compiled without optimization.
#pragma optimize("", off)

// CBaseDriver's inline constructor / destructor (netmgr_lt1.h declares them; defined where they are
// expanded so that the shared header's declaration context stays as the other TUs need it).
inline CBaseDriver::CBaseDriver()
{
	m_Bandwidth = 120.0f;
	m_DriverFlags = 0;
}

inline CBaseDriver::~CBaseDriver()
{
}


CBaseDriver* ld_CreateDriver()
{
	return new CLocalDriver;
}

CPacketHolder::CPacketHolder()
{
	m_pNextFree = NULL;
	m_Flags = 0;
	m_pData = NULL;
}

CPacketHolder::~CPacketHolder()
{
	if(m_pData)
	{
		delete m_pData;
		m_pData = NULL;
	}
}

CLocalDriver::CLocalDriver()
{
	m_Waiting.m_pPrev = m_Waiting.m_pNext = &m_Waiting;

	memset(&m_Holders, 0, sizeof(m_Holders));
	m_Holders.m_pNextFree = &m_Holders;
	m_Holders.m_DataLen = -1;
	m_Holders.m_AllocSize = -1;
	m_Holders.m_Flags = 2;

	m_nPackets = 0;
	m_nWaiting = 0;
	m_nAllocatedBytes = 0;

	m_pConnection = NULL;
	m_pBaseConn = NULL;

	m_Bandwidth = 1000000.0f;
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
	pCur = m_Holders.m_pNextFree;
	while(pCur != &m_Holders)
	{
		CPacketHolder *pHolder = pCur;
		pCur = pCur->m_pNextFree;

		m_nAllocatedBytes -= pHolder->m_AllocSize;
		delete pHolder;
	}

	m_Holders.m_pNextFree = &m_Holders;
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

		if(!g_CV_ForceRemote)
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
	memcpy(pDest, pHolder->m_pData, pHolder->m_DataLen);
	pPacket->m_DataLen = (WORD)pHolder->m_DataLen;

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

void CLocalDriver::RecvPacket(void *pData, int dataLen)
{
	CPacketHolder *pCur, *pHolder, *pTail;

	// Find the smallest free holder that fits.
	pCur = m_Holders.m_pNextFree;
	pHolder = NULL;
	while(pCur != &m_Holders)
	{
		if(!(pCur->m_Flags & 3) && pCur->m_AllocSize >= dataLen)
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
		pHolder->m_AllocSize = dataLen;
		pHolder->m_pData = new DBYTE[dataLen];

		++m_nPackets;
		m_nAllocatedBytes += dataLen;

		// Insert it sorted by size.
		pCur = &m_Holders;
		while(1)
		{
			if(dataLen <= pCur->m_pNextFree->m_AllocSize || pCur->m_pNextFree == &m_Holders)
			{
				pHolder->m_pNextFree = pCur->m_pNextFree;
				pCur->m_pNextFree = pHolder;
				break;
			}

			pCur = pCur->m_pNextFree;
		}
	}

	memcpy(pHolder->m_pData, pData, dataLen);
	pHolder->m_DataLen = dataLen;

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
