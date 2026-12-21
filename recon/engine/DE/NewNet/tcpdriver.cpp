// OURS: reconstructed text and layout views; native-name evidence and uncertainty follow.
// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original TU: C:\proj\DE\NewNet\tcpdriver.cpp.
// Body text is own; later Jupiter session flow is supporting ancestry (provenance.json).
// Verification: pinned VC5 SP3 WinSock2 import declaration; full dual-module scratch build.
// Own-text binary-guided partial reconstruction. SendTo's signature is supported by Shogo Linux
// symbols; the call arguments, address length, and full-length success test follow retail 2.1
// Server.dll and Client.exe disassembly at Server 0x29cba / Client 0x64b60.
#define __TCP_DRIVER_DECLS__ // OURS context for ResendConnQueues and CPacket::ResetRead.
#include <winsock2.h>
#include <mmsystem.h>
#define __PACKET_ACCESSORS__       // OURS: packet.h TU-context guard (Shogo debug: ReadByte/WriteByte wrappers)
#include "netmgr.h"
#include "../../../libs/misc/renderer/Dynarray.h"

// OURS: low-confidence name for the private query-list address lookup at
// Client.exe 0x65630. Shogo has no exported symbol at this body; it is called
// by GetQueryResults. Layout follows the retail 0xA4-byte query stride and +0x88
// sockaddr field. This is a binary-guided hypothesis, not source recovery.
class TCPQuery
{
public:
    TCPQuery()
    {
        m_pName = 0;
        m_unk9c = 0.0f;
        m_iTime = 0;
        memset(m_SendTimes, 0, sizeof(m_SendTimes));
        m_Ping = 0.0f;
        m_LastResponseTime = 0.0f;
    }
    // Shogo Mac 0x3f2cc copies 0xa4 bytes. OURS argument name and inferred void return.
    void operator=(const TCPQuery &other) { memcpy(this, &other, sizeof(*this)); }
    ~TCPQuery() { if (m_pName) delete m_pName; }
    float m_SendTimes[32];
    DDWORD m_iTime;
    float m_LastResponseTime;
    sockaddr_in address;
    char *m_pName;
    float m_unk9c;
    float m_Ping;
};


// OURS binary-guided helper; Client retail code zeroes the sockaddr, sets AF_INET,
// htons(port), and optionally inet_addr(g_CV_BindIP). Jupiter UDP is later evidence
// for the same setup semantics, while the target addresses and operations are measured.
extern char *g_CV_BindIP;





// OURS: retail TCP connection ABI; names agree with Shogo except field names (descendant hypotheses).
class TCPConn : public CBaseConn
{
public:
    TCPConn() { m_socket = 0; }
    ~TCPConn() { if (m_socket) closesocket(m_socket); }
    sockaddr_in address; // A0
    CMLLNode link;       // B0
    SOCKET m_socket;    // BC
    BOOL connected;     // C0
};
// OURS: TU-local polymorphic view of the genuine BaseService (Jupiter runtime / AVP2 netmgr.h:
// virtual ~BaseService() {}, m_pDriver). Native has ONE such vtable (Server 0x10042420) used by the
// TCP service member and by the DirectPlay service destructor phase, so tcpdriver.cpp and
// DPlayDriver2.cpp declare the same class. The shared netmgr_lt1.h view stays non-polymorphic:
// changing it shifts the count context of every consumer (search 20261031T184014815066Z).
class OursBaseService
{
public:
    virtual ~OursBaseService() {}
    CBaseDriver *m_pDriver;
};
#define DEFAULT_PORT 27888
#define TCPSUB_DISCONNECT 0
#define TCPSUB_QUERY 1
#define TCPSUB_QUERYRESPONSE 2
#define TCPSUB_CONNECTREQUEST 3
#define TCPSUB_CONNECTACCEPTED 5
#define TCPSUB_CONNECTREJECTED 6
#define TCPSUB_NOTSAMEGUID 7
extern char *g_CV_IP;
extern int32 g_CV_IPDebug;
extern void DebugOut(char *, ...);
extern void dsi_PrintToConsole(char *, ...);
inline CBaseDriver::CBaseDriver() { m_Bandwidth=120.0f; m_DriverFlags=0; }
inline CBaseDriver::~CBaseDriver() {}

// OURS: Client TCPDriver construction and destruction install the CBaseDriver
// and OursBaseService tables at RVAs 0x7f8d0 and 0x7f93c. Their deleting
// destructors share the DPlayDriver2 addresses 0x1ecb0 and 0x1f730.
// TCPNetSession teardown installs the NetSession table at 0x7f8c8, whose
// first slot also points to the TCPNetSession deleting destructor at 0x1ecd0.
class TCPDriver : public CBaseDriver
{
public:
    TCPDriver();
    virtual ~TCPDriver();
    DRESULT Init();
    void Term();
    DRESULT GetServiceList(NetService *&);
    // Jupiter runtime udpdriver.h has this override inline. Both native tables (Server 0x42c78, Client 0x802a8)
    // hold the folded `return 0` body in slot 6; without it CBaseDriver's LT_ERROR default stops the server.
    DRESULT SelectService(BaseService *pService) { return LT_OK; }
    DRESULT UpdateQuery();
    void Update();
    void Disconnect(CBaseConn *, int);
    DRESULT HostSession(NetHost *);
    DRESULT JoinSession(NetSession *);
    DRESULT JoinSession(sockaddr_in *);
    DRESULT ConnectTCP(char *);
    DRESULT SendTcpIp(const void *, DDWORD, const char *, DDWORD);
    DRESULT SendPacket(void *, DDWORD, DDWORD, CBaseConn *);
    BOOL GetPacket(CPacket *);
    DRESULT GetLocalIpAddress(char *, DDWORD, unsigned short &);
    void Term2(int);
    void SendDisconnectMessage(TCPConn *);
    TCPConn *FindConnByAddr(sockaddr_in *);
    void ReadInternalPacket(CPacket *, sockaddr_in *);
    BOOL SendTo(int socket, void *pData, DDWORD dataLen, sockaddr_in *pAddress);
    DRESULT GetSessionName(char *pName, DDWORD maxLen);
    DRESULT SetSessionName(const char *pName);
    DRESULT GetSessionList(NetSession *&pListHead, char *pInfo);
    DRESULT GetQueryResults(NetSession *&pListHead);
    DRESULT StartQuery(char *pInfo);
    DRESULT EndQuery();

    CMoArray<TCPQuery> m_queries; // OURS layout hypothesis, array observed at +0x50
    SOCKET m_querySocket;          // +0x5c by target accesses
    float m_lastQuerySendTime; // target writes at +0x60
    sockaddr_in m_queryAddress; // target uses +0x64
    BOOL m_hosting; // 74
    sockaddr_in m_hostAddress; // 78
    SOCKET m_socket; // 88
    DDWORD m_maxConnections; // 8C
    char *m_pSessionName;          // +0x90 observed
    CMultiLinkList<TCPConn*> m_Connections; // 94
    BOOL m_wsaStarted; // 9C
    OursBaseService m_Service; // A0
};







// OURS body; Shogo Linux and Mac symbols agree on method name/signature.
// The +0x90 pointer and bounded-copy behavior are measured in retail Client.exe.


// OURS body; Shogo Linux and Mac symbols agree on method name/signature.
// Current-name reuse and allocation behavior are a source-guided hypothesis.


// OURS body; Shogo Linux/Mac agree on the method/signature. Query timeout and
// call order follow the retail 3.5-second interval and virtual call sequence.


// OURS: Shogo-symbol-guided session record, informed by the later Jupiter CUDPSession
// ancestry and constrained by retail field offsets/allocator size. Native class identity uncertain.
class TCPNetSession : public NetSession
{
public:
    TCPNetSession(TCPDriver *pDriver) : NetSession(), m_pTCPDriver(pDriver) {}
    TCPDriver *m_pTCPDriver;
    sockaddr_in m_TcpAddress;
};

// OURS body; Shogo symbols identify TCPDriver::EndQuery in both images.






// OURS: follows retail field accesses and sibling GetQueryResults data flow.



// OURS: StartQuery body inferred from retail Server.dll/Client.exe disassembly.
// Jupiter udpdriver.cpp and its helper names are later-generation supporting evidence only.
extern SOCKET udp_BindToPort(TCPDriver *pDriver, sockaddr_in *pAddress, sockaddr_in *pFinalAddress);
extern int udp_BuildSockaddrFromString(const char *text, sockaddr_in *address);



// OURS helper reconstruction.  Shogo Linux/Mac identify the target entry as
// tcp_GetLastError; the strings and WSA-code ordering below are recovered from
// the Client.exe/Server.dll table and corroborated by the AVP2 UDP-driver seed.
struct TCPErrorText
{
    int m_ErrorCode;
    char *m_ErrorString;
};

static TCPErrorText s_TCPErrorTexts[] =
{
    { WSAEINTR, "WSAEINTR" },
    { WSAEBADF, "WSAEBADF" },
    { WSAEACCES, "WSAEACCES" },
    { WSAEFAULT, "WSAEFAULT" },
    { WSAEINVAL, "WSAEINVAL" },
    { WSAEMFILE, "WSAEMFILE" },
    { WSAEWOULDBLOCK, "WSAEWOULDBLOCK" },
    { WSAEINPROGRESS, "WSAEINPROGRESS" },
    { WSAEALREADY, "WSAEALREADY" },
    { WSAENOTSOCK, "WSAENOTSOCK" },
    { WSAEDESTADDRREQ, "WSAEDESTADDRREQ" },
    { WSAEMSGSIZE, "WSAEMSGSIZE" },
    { WSAEPROTOTYPE, "WSAEPROTOTYPE" },
    { WSAENOPROTOOPT, "WSAENOPROTOOPT" },
    { WSAEPROTONOSUPPORT, "WSAEPROTONOSUPPORT" },
    { WSAESOCKTNOSUPPORT, "WSAESOCKTNOSUPPORT" },
    { WSAEOPNOTSUPP, "WSAEOPNOTSUPP" },
    { WSAEPFNOSUPPORT, "WSAEPFNOSUPPORT" },
    { WSAEAFNOSUPPORT, "WSAEAFNOSUPPORT" },
    { WSAEADDRINUSE, "WSAEADDRINUSE" },
    { WSAEADDRNOTAVAIL, "WSAEADDRNOTAVAIL" },
    { WSAENETDOWN, "WSAENETDOWN" },
    { WSAENETUNREACH, "WSAENETUNREACH" },
    { WSAENETRESET, "WSAENETRESET" },
    { WSAECONNABORTED, "WSAECONNABORTED" },
    { WSAECONNRESET, "WSAECONNRESET" },
    { WSAENOBUFS, "WSAENOBUFS" },
    { WSAEISCONN, "WSAEISCONN" },
    { WSAENOTCONN, "WSAENOTCONN" },
    { WSAESHUTDOWN, "WSAESHUTDOWN" },
    { WSAETOOMANYREFS, "WSAETOOMANYREFS" },
    { WSAETIMEDOUT, "WSAETIMEDOUT" },
    { WSAECONNREFUSED, "WSAECONNREFUSED" },
    { WSAELOOP, "WSAELOOP" },
    { WSAENAMETOOLONG, "WSAENAMETOOLONG" },
    { WSAEHOSTDOWN, "WSAEHOSTDOWN" },
    { WSAEHOSTUNREACH, "WSAEHOSTUNREACH" },
    { WSAENOTEMPTY, "WSAENOTEMPTY" },
    { WSAEPROCLIM, "WSAEPROCLIM" },
    { WSAEUSERS, "WSAEUSERS" },
    { WSAEDQUOT, "WSAEDQUOT" },
    { WSAESTALE, "WSAESTALE" },
    { WSAEREMOTE, "WSAEREMOTE" },
    { WSAEDISCON, "WSAEDISCON" },
    { WSASYSNOTREADY, "WSASYSNOTREADY" },
    { WSAVERNOTSUPPORTED, "WSAVERNOTSUPPORTED" },
    { WSANOTINITIALISED, "WSANOTINITIALISED" }
};




// OURS helper name follows the already-declared Jupiter-compatible call site;
// the binary/sibling identity is Shogo tcp_BuildSockaddrFromString.
extern void DebugOut(char *pMsg, ...);



// OURS signature is grounded by matching Shogo Linux/Mac symbols.  pDriver is
// unused in both retail implementations; the operation is a zero-timeout poll.
extern int32 g_CV_IPDebug;



// OURS name/signature preserve the existing StartQuery declaration and symbol
// bindings.  The body follows Client/Server socket calls and the AVP2 helper.
extern void dsi_PrintToConsole(char *pMsg, ...);


// OURS: completes the driver's original LT1 ownership region. Native addresses,
// ancestry and residual diagnostics accompany the immutable region receipts.



// OURS: AVP2 descendant algorithm back-evolved against retail LT1.


// OURS: AVP2 descendant algorithm back-evolved against retail LT1.


// OURS: AVP2 descendant algorithm back-evolved against retail LT1.


// OURS: AVP2 descendant algorithm back-evolved against retail LT1.


// OURS: AVP2 descendant algorithm back-evolved against retail LT1.


// OURS: AVP2 descendant algorithm back-evolved against retail LT1.


// OURS: AVP2 descendant algorithm back-evolved against retail LT1.


// OURS: AVP2 descendant algorithm back-evolved against retail LT1.


// OURS: AVP2 descendant algorithm back-evolved against retail LT1.


// OURS: AVP2 descendant algorithm back-evolved against retail LT1.


// OURS: AVP2 descendant algorithm back-evolved against retail LT1.


// OURS: AVP2 descendant algorithm back-evolved against retail LT1.


// OURS: AVP2 descendant algorithm back-evolved against retail LT1.


// Bounded Client.exe 2.1 packet-path reconstruction fragment.
// Scratch only: based on the AVP2 UDP driver ancestry and constrained by both
// Blood II 2.1 Client.exe and Server.dll disassembly. Names marked below are
// reconstruction names where no Shogo symbol is available.
// Required class ABI members are listed in ABI_NOTES.md; this is not a canonical TU.

// AVP2 include/udpdriver.h names; values are confirmed by Blood II 2.1 packet
// comparisons/writes at Client 0x65bf0 and Server 0x2a8bd.
#define NUM_QUERY_TIMES 32

extern float g_CV_IPQueryTimeout;
extern int32 g_CV_IPDebug;
extern void dsi_PrintToConsole(char *pMsg, ...);

// OURS name: Client 0x66130 / Server 0x2ac34 scans the driver's connection
// list and compares the complete 16-byte sockaddr_in. This differs from the
// separate FindConnByAddr member used for disconnects (IP address + port only).


// Existing Shogo symbol: ?FindConnByAddr@TCPDriver@@...; body follows Client
// 0x64bd0 and Server 0x29d1c. Retained here only as a dependency fragment if
// the integrator has not yet supplied this manifest-listed member.
// Requires TCPQuery fields: float m_SendTimes[32] at +0; DDWORD m_iTime at
// +0x80; float m_LastResponseTime at +0x84; sockaddr_in address at +0x88;
// char *m_pName at +0x98; float m_Ping at +0xa0 (0x9c is opaque).




// Private ordinary-source fragment for the two Client TCPDriver wrappers.
// Names use the existing reconstruction's TCPDriver/helper declarations.




// OURS factory: Shogo CreateInternetDriver; existing NetMgr caller retains tcp_CreateDriver spelling.


// OURS ordering hypothesis: retail and descendant ordinary-source function family order.
int udp_BuildSockaddrFromString(const char *pCmdData, sockaddr_in *pSockInfo);
int tcp_RecvFromSocket(TCPDriver *, int theSocket, void *pData, int dataLen,
                       sockaddr_in *pSender);
int tcp_SetupLocalSockaddr(sockaddr_in *pAddress, unsigned short port);
SOCKET udp_BindToPort(TCPDriver *, sockaddr_in *pAddress,
                      sockaddr_in *pFinalAddress);
char *tcp_GetLastError();
static int FindAddrInList(sockaddr_in *pAddr, CMoArray<TCPQuery> &list);
TCPConn *tcp_FindConnByAddress(TCPDriver *pDriver, sockaddr_in *pAddress);
CBaseDriver* tcp_CreateDriver();
int udp_BuildSockaddrFromString(const char *pCmdData, sockaddr_in *pSockInfo)
{
    hostent *pHostName;
    unsigned char *pAddrList;
    unsigned long longAddr, curPart, i;
    unsigned short port;
    char ip[256];
    const char *pTest;

    pTest = strchr(pCmdData, ':');
    if (pTest)
    {
        memcpy(ip, pCmdData, pTest - pCmdData);
        ip[pTest - pCmdData] = 0;
        port = (unsigned short)atoi(pTest + 1);
    }
    else
    {
        port = 0x6cf0;
        strncpy(ip, pCmdData, 0xff);
        ip[0xff] = 0;
    }

    if (ip[0] >= '0' && ip[0] <= '9')
    {
        longAddr = ntohl(inet_addr(ip));
    }
    else
    {
        pHostName = gethostbyname(ip);
        if (!pHostName)
        {
            DebugOut("gethostbyname() returned NULL in tcp_BuildSockaddrFromString\n");
            return 0;
        }

        pAddrList = (unsigned char *)pHostName->h_addr_list[0];
        longAddr = 0;
        for (i = 0; i < 4; ++i)
        {
            curPart = pAddrList[i];
            curPart <<= (3 - i) * 8;
            longAddr |= curPart;
        }
    }

    memset(pSockInfo, 0, sizeof(*pSockInfo));
    pSockInfo->sin_family = AF_INET;
    pSockInfo->sin_addr.s_addr = htonl(longAddr);
    pSockInfo->sin_port = htons(port);
    return 1;
}

int tcp_RecvFromSocket(TCPDriver *, int theSocket, void *pData, int dataLen,
                       sockaddr_in *pSender)
{
    fd_set readSet;
    timeval timeout;
    int fromSize;
    int status;

    readSet.fd_count = 1;
    readSet.fd_array[0] = (SOCKET)theSocket;
    timeout.tv_usec = 0;
    timeout.tv_sec = 0;
    status = select(0, &readSet, 0, 0, &timeout);
    if (!status || status == SOCKET_ERROR)
        return -1;

    fromSize = sizeof(sockaddr_in);
    status = recvfrom(theSocket, (char *)pData, dataLen, 0,
                      (sockaddr *)pSender, &fromSize);
    if (status != 0 && status != SOCKET_ERROR)
        return status;

    if (g_CV_IPDebug > 1)
        dsi_PrintToConsole("recvfrom returned error %d", status);
    return -1;
}

TCPDriver::TCPDriver()
{
    m_hosting=FALSE; m_wsaStarted=FALSE; m_socket=0;
    m_pSessionName=0; m_maxConnections=0; m_querySocket=0;
    strncpy(m_Name, "internet", 0x3f); m_Name[0x3f]=0; m_DriverFlags=1;
}

TCPDriver::~TCPDriver() { Term(); }

DRESULT TCPDriver::Init()
{
	int status;
	WSADATA wsaData;

	status = WSAStartup(MAKEWORD(1,1), &wsaData);
	if(status == 0)
	{
		m_wsaStarted = TRUE;

		if(g_CV_IPDebug)
		{
			dsi_PrintToConsole("TCP/IP initialized");
			dsi_PrintToConsole("Description: %s", wsaData.szDescription);
			dsi_PrintToConsole("Status: %s", wsaData.szSystemStatus);
		}

		return TRUE;
	}
	else
	{
		DebugOut("WSAStartup() returned %d\n", status);
		return FALSE;
	}
}

void TCPDriver::Term2(int bCleanup)
{
	MDeleteAndRemoveElements(m_Connections);

	if(m_socket)
	{
		closesocket(m_socket);
		m_socket = 0;
	}

	
	EndQuery();

	if(m_pSessionName)
	{
		delete m_pSessionName;
		m_pSessionName = 0;
	}

	if(bCleanup && m_wsaStarted)
	{
		WSACleanup();
		m_wsaStarted = FALSE;
	}
}

void TCPDriver::Term()
{
	MPOS pos;

	
	for(pos=m_Connections; pos; )
	{
		SendDisconnectMessage(m_Connections.GetNext(pos));
	}

	Term2(TRUE);
}

BOOL TCPDriver::SendTo(int socket, void *pData, DDWORD dataLen, sockaddr_in *pAddress)
{
    int nSent = sendto(socket, (const char *)pData, dataLen, 0,
                       (const sockaddr *)pAddress, sizeof(sockaddr_in));
    return nSent == (int)dataLen;
}

void TCPDriver::SendDisconnectMessage(TCPConn *pConn)
{
	DBYTE data[4];
	int i;

	data[0] = 0;
	data[1] = TCPSUB_DISCONNECT;
	for(i=0; i < 4; i++)
	{
		SendTo(m_socket, data, 3, &pConn->address);
	}
}

TCPConn* TCPDriver::FindConnByAddr(sockaddr_in *pAddr)
{
	MPOS pos;
	TCPConn *pConn;

	for(pos=m_Connections; pos; )
	{
		pConn = m_Connections.GetNext(pos);

		if(pConn->address.sin_port == pAddr->sin_port &&
			pConn->address.sin_addr.s_addr == pAddr->sin_addr.s_addr)
		{
			return pConn;
		}
	}
	return 0;
}

DRESULT TCPDriver::GetServiceList(NetService* &pListHead)
{
	NetService *pRet;

	pRet = new NetService;
	if(!pRet)
		return LT_ERROR;

	m_Service.m_pDriver = this;
	pRet->m_handle = (HNETSERVICE)&m_Service;
	pRet->m_dwFlags = NETSERVICE_TCPIP;
	memset(&pRet->m_guidService, 0, sizeof(pRet->m_guidService));
	strncpy(pRet->m_sName, "Internet TCP/IP", 0x7f); pRet->m_sName[0x7f]=0;

	pRet->m_pNext = pListHead;
	pListHead = pRet;
	return LT_OK;
}

DRESULT TCPDriver::StartQuery(char *pInfo)
{
    TCPQuery query;
    ConParse parse;
    int trueValue;
    unsigned short port;
    char *pTest;

    EndQuery();
    if (!tcp_SetupLocalSockaddr(&m_queryAddress, 0) ||
        !(m_querySocket = udp_BindToPort(this, &m_queryAddress, &m_queryAddress)))
        RETURN_ERROR_PARAM(2, TCPDriver::StartQuery, LT_ERROR, "Can't bind to port");
    {
        parse.Init(pInfo);
        while (parse.Parse())
        {
            if (parse.m_nArgs > 0)
            {
                memset(&query, 0, sizeof(query));
                if (parse.m_Args[0][0] == '*')
                {
                    pTest = strchr(parse.m_Args[0], ':');
                    if (pTest)
                        port = (unsigned short)atoi(pTest + 1);
                    else
                        port = 0x6cf0;
                    query.address.sin_family = AF_INET;
                    query.address.sin_port = htons(port);
                    query.address.sin_addr.s_addr = 0xffffffff;
                    query.m_iTime = 0xff;
                    query.m_LastResponseTime = time_GetTime();
                    m_queries.Append(query);
                }
                else if (udp_BuildSockaddrFromString(parse.m_Args[0], &query.address))
                {
                    query.m_LastResponseTime = time_GetTime();
                    m_queries.Append(query);
                }
            }
        }
        trueValue = 1;
        setsockopt(m_querySocket, SOL_SOCKET, SO_BROADCAST, (const char *)&trueValue, sizeof(trueValue));
        m_lastQuerySendTime = time_GetTime() - 2.0f;
        UpdateQuery();
    }
    return 0;
}

int tcp_SetupLocalSockaddr(sockaddr_in *pAddress, unsigned short port)
{
    memset(pAddress, 0, sizeof(*pAddress));
    pAddress->sin_family = AF_INET;
    pAddress->sin_port = htons(port);
    if (g_CV_BindIP)
        pAddress->sin_addr.s_addr = inet_addr(g_CV_BindIP);
    else
        pAddress->sin_addr.s_addr = 0;
    return 1;
}

SOCKET udp_BindToPort(TCPDriver *, sockaddr_in *pAddress,
                      sockaddr_in *pFinalAddress)
{
    SOCKET socketHandle;
    int status;
    int nameBufSize;
    unsigned long nonblocking;

    socketHandle = socket(AF_INET, SOCK_DGRAM, 0);
    if (socketHandle == INVALID_SOCKET)
    {
        DebugOut("socket() returned SOCKET_ERROR.  Last error: %s\n",
                 tcp_GetLastError());
        return 0;
    }

    nonblocking = 1;
    status = ioctlsocket(socketHandle, FIONBIO, &nonblocking);
    if (status != 0)
    {
        dsi_PrintToConsole("ioctlsocket FIONBIO (nonblocking) returned %d", status);
        closesocket(socketHandle);
        return 0;
    }

    status = bind(socketHandle, (sockaddr *)pAddress, sizeof(*pAddress));
    if (status == 0)
    {
        if (pFinalAddress)
        {
            nameBufSize = sizeof(*pFinalAddress);
            getsockname(socketHandle, (sockaddr *)pFinalAddress, &nameBufSize);
        }
        return socketHandle;
    }

    DebugOut("bind() returned %d.  Last error: %s.\n", status,
             tcp_GetLastError());
    closesocket(socketHandle);
    return 0;
}

char *tcp_GetLastError()
{
    int lastError = WSAGetLastError();
    unsigned int i;
    for (i = 0; i < sizeof(s_TCPErrorTexts) / sizeof(s_TCPErrorTexts[0]); ++i)
    {
        if (s_TCPErrorTexts[i].m_ErrorCode == lastError)
            return s_TCPErrorTexts[i].m_ErrorString;
    }
    return "<unknown>";
}

DRESULT TCPDriver::UpdateQuery()
{
    SmartPointer<CPacket> cQueryPacket;
    SmartPointer<CPacket> cPacket;
    TCPQuery tempQuery;
    TCPQuery *pQuery;
    sockaddr_in addr;
    DBYTE queryIndex;
    DDWORD subID;
    char *pInfo;
    DDWORD i;
    int nBytes;
    int index;

    queryIndex = 0;
    if (!m_querySocket)
        RETURN_ERROR(1, UpdateQuery, LT_NOTINITIALIZED);

    if (time_GetTime() - m_lastQuerySendTime >= 1.0f)
    {
        cQueryPacket = packet_Get();
        cQueryPacket->SetPacketID(0);

        for (i = 0; i < m_queries; ++i)
        {
            pQuery = &m_queries[i];
            cQueryPacket->ResetWrite();
            cQueryPacket->WriteByte(TCPSUB_QUERY);
            cQueryPacket->WriteRaw(&m_pNetMgr->m_guidApp,
                                   sizeof(m_pNetMgr->m_guidApp));

            if (pQuery->m_iTime == 0xff)
            {
                queryIndex = 0xff;
            }
            else
            {
                queryIndex = (DBYTE)(pQuery->m_iTime & (NUM_QUERY_TIMES - 1));
                ++pQuery->m_iTime;
                pQuery->m_SendTimes[queryIndex] = time_GetTime();
            }

            cQueryPacket->WriteByte(queryIndex);
            SendTo(m_querySocket, cQueryPacket->GetData(),
                   cQueryPacket->m_DataLen, &m_queries[i].address);
        }
        m_lastQuerySendTime = time_GetTime();
    }

    cPacket = packet_Get();
    while ((nBytes = tcp_RecvFromSocket(this, (int)m_querySocket,
                                        cPacket->GetData(),
                                        cPacket->m_Data.GetSize(), &addr)) != -1)
    {
        cPacket->m_DataLen = (D_WORD)nBytes;
        cPacket->ResetRead();
        subID = cPacket->ReadByte();
        if ((cPacket->m_ErrorFlags & PACKETERR_READOVERFLOW) ||
            subID != TCPSUB_QUERYRESPONSE)
            continue;

        pInfo = cPacket->ReadString();
        queryIndex = cPacket->ReadByte();
        if (cPacket->m_ErrorFlags & PACKETERR_READOVERFLOW)
            continue;

        index = FindAddrInList(&addr, m_queries);
        if (index == -1)
        {
            memset(&tempQuery, 0, sizeof(tempQuery));
            tempQuery.address = addr;
            if (m_queries.Append(tempQuery))
                index = m_queries.LastI();
        }

        if (index == -1)
            continue;

        pQuery = &m_queries[index];
        pQuery->m_LastResponseTime = time_GetTime();
        if (pQuery->m_pName)
            delete pQuery->m_pName;

        pQuery->m_pName = new char[strlen(pInfo) + 1];
        if (pQuery->m_pName)
            strcpy(pQuery->m_pName, pInfo);

        if (queryIndex < NUM_QUERY_TIMES && queryIndex != 0xff)
        {
            if (pQuery->m_SendTimes[queryIndex] == 0.0f)
                pQuery->m_Ping = 0.0f;
            else
                pQuery->m_Ping = time_GetTime() - pQuery->m_SendTimes[queryIndex];
        }
    }

    for (i = 0; i < m_queries; ++i)
    {
        pQuery = &m_queries[i];
        if (time_GetTime() - pQuery->m_LastResponseTime > g_CV_IPQueryTimeout)
        {
            if (pQuery->m_pName)
            {
                delete pQuery->m_pName;
                pQuery->m_pName = 0;
            }
        }
    }
    return LT_OK;
}

// Name and signature: Shogo Linux local FindAddrInList(sockaddr_in*, CMoArray<TCPQuery,DefaultCache>&).
static int FindAddrInList(sockaddr_in *pAddr, CMoArray<TCPQuery> &list)
{
    for (DDWORD i = 0; i < list.GetSize(); ++i)
    {
        if (memcmp(pAddr, &list[i].address, sizeof(sockaddr_in)) == 0)
            return (int)i;
    }
    return -1;
}

DRESULT TCPDriver::GetQueryResults(NetSession *&pListHead)
{
    pListHead = 0;
    for (DDWORD i = 0; i < m_queries.GetSize(); ++i)
    {
        TCPQuery *pQuery = &m_queries[i];
        if (pQuery->m_pName)
        {
            TCPNetSession *pSession = new TCPNetSession(this);
            if (pSession)
            {
                pSession->m_TcpAddress = pQuery->address;
                strncpy(pSession->m_sName, pQuery->m_pName, 0xfff);
                pSession->m_sName[0xfff] = 0;
                pSession->m_Ping = (DDWORD)(pQuery->m_Ping * 1000.0f);
                memset(&pSession->m_guidInst, 0, sizeof(pSession->m_guidInst));
                pSession->m_guidInst.a = (DDWORD)pQuery;
                memset(&pSession->m_guidApp, 0, sizeof(pSession->m_guidApp));
                sprintf(pSession->m_HostIP, "%d.%d.%d.%d",
                    pQuery->address.sin_addr.S_un.S_un_b.s_b1,
                    pQuery->address.sin_addr.S_un.S_un_b.s_b2,
                    pQuery->address.sin_addr.S_un.S_un_b.s_b3,
                    pQuery->address.sin_addr.S_un.S_un_b.s_b4);
                pSession->m_HostPort = ntohs(pSession->m_TcpAddress.sin_port);
                pSession->m_pNext = pListHead;
                pListHead = pSession;
            }
        }
    }
    return 0;
}

DRESULT TCPDriver::EndQuery()
{
    if (m_querySocket)
    {
        closesocket(m_querySocket);
        m_querySocket = 0;
    }
    m_queries.Term();
    return 0;
}

DRESULT TCPDriver::GetSessionList(NetSession *&pListHead, char *pInfo)
{
    DRESULT result;
    float startTime;
    pListHead = 0;
    if ((result = StartQuery(pInfo)) != 0)
        return result;
    startTime = time_GetTime();
    while ((time_GetTime() - startTime) < 3.5f)
    {
        if ((result = UpdateQuery()) != 0)
            return result;
    }
    GetQueryResults(pListHead);
    EndQuery();
    return 0;
}

DRESULT TCPDriver::GetSessionName(char *pName, DDWORD maxLen)
{
    pName[0] = 0;
    if (m_pSessionName)
    {
        strncpy(pName, m_pSessionName, maxLen);
        pName[maxLen - 1] = 0;
    }
    return 0;
}

DRESULT TCPDriver::SetSessionName(const char *pName)
{
    if (m_pSessionName && strlen(m_pSessionName) >= strlen(pName))
    {
        strcpy(m_pSessionName, pName);
        return 0;
    }
    delete [] m_pSessionName;
    m_pSessionName = new char[strlen(pName) + 1];
    if (m_pSessionName)
    {
        strcpy(m_pSessionName, pName);
        return 0;
    }
    return 1;
}

// Empty in LT1 (Shogo Linux TCPDriver::Update, defined after SetSessionName); B2.1 folds it with
// CDPlayDriver2::Update (TCPDriver vtable slot 3).
void TCPDriver::Update()
{
}

void TCPDriver::Disconnect(CBaseConn *id, int reason)
{
	TCPConn *pConn = (TCPConn*)id;

	if(!pConn)
		return;

	if(g_CV_IPDebug)
	{
		dsi_PrintToConsole("TCPDriver::Disconnect (%d) on %d.%d.%d.%d:%d", reason,
			pConn->address.sin_addr.S_un.S_un_b.s_b1,
			pConn->address.sin_addr.S_un.S_un_b.s_b2,
			pConn->address.sin_addr.S_un.S_un_b.s_b3,
			pConn->address.sin_addr.S_un.S_un_b.s_b4,
			ntohs(pConn->address.sin_port));
	}

	m_pNetMgr->DisconnectNotify(pConn);
	SendDisconnectMessage(pConn);

	m_Connections.RemoveAt(&pConn->link);
	delete pConn;
}

DRESULT TCPDriver::HostSession(NetHost *pHost)
{
	D_WORD port;
	sockaddr_in addr;
	char portStr[64];

	Term2(FALSE);

	port = (D_WORD)pHost->m_Port;
	if(!port)
		port = DEFAULT_PORT;

	if(!tcp_SetupLocalSockaddr(&m_hostAddress, port))
		return LT_ERROR;

	m_socket = udp_BindToPort(this, &m_hostAddress, &addr);
	if(!m_socket)
	{
		sprintf(portStr, "%d", port);
		RETURN_ERROR_PARAM(2, TCPDriver::HostSession, LT_CANTBINDTOPORT, portStr);
	}

	if(g_CV_IPDebug)
	{
		dsi_PrintToConsole("Hosting on %d.%d.%d.%d:%d",
			addr.sin_addr.S_un.S_un_b.s_b1,
			addr.sin_addr.S_un.S_un_b.s_b2,
			addr.sin_addr.S_un.S_un_b.s_b3,
			addr.sin_addr.S_un.S_un_b.s_b4,
			ntohs(addr.sin_port));
	}

	m_hosting = TRUE;
	m_maxConnections = pHost->m_dwMaxPlayers;
	SetSessionName(pHost->m_sName);
	return LT_OK;
}

DRESULT TCPDriver::JoinSession(NetSession *pSession)
{
	return JoinSession(&((TCPNetSession*)pSession)->m_TcpAddress);
}

void TCPDriver::ReadInternalPacket(CPacket *pPacket, sockaddr_in *pSender)
{
    // Statement form follows the Shogo 2.2 debug server body (debug 0x64649):
    // the hosting branches fall through to the disconnect test, and the connect
    // request decides through bAccepted / bWrongGUID before one reject reply.
    DBYTE subPacketID;
    DBYTE queryIndex;
    DGUID guid;
    TCPConn *pConn;
    SmartPointer<CPacket> cReply;
    BOOL bWrongGUID, bAccepted;
    int i;

    pPacket->m_ReadWritePos = 1;
    subPacketID = pPacket->ReadByte();
    if (pPacket->m_ErrorFlags & PACKETERR_READOVERFLOW)
        return;

    if (m_hosting)
    {
        if (tcp_FindConnByAddress(this, pSender))
            return;

        if (subPacketID == TCPSUB_QUERY)
        {
            // Client and Server read the GUID here without a subsequent overflow
            // test; preserve that target behavior, then compare the full GUID.
            pPacket->ReadRaw(&guid, sizeof(guid));
            if (memcmp(&guid, &m_pNetMgr->m_guidApp, sizeof(guid)) != 0)
                return;

            if (g_CV_IPDebug)
            {
                dsi_PrintToConsole("IP: Received query from %d.%d.%d.%d:%d, sending response",
                    pSender->sin_addr.S_un.S_un_b.s_b1,
                    pSender->sin_addr.S_un.S_un_b.s_b2,
                    pSender->sin_addr.S_un.S_un_b.s_b3,
                    pSender->sin_addr.S_un.S_un_b.s_b4,
                    ntohs(pSender->sin_port));
            }

            queryIndex = pPacket->ReadByte();
            cReply = packet_Get();
            cReply->SetPacketID(0);
            cReply->WriteByte(TCPSUB_QUERYRESPONSE);
            cReply->WriteString(m_pSessionName ? m_pSessionName : g_EmptyString);
            cReply->WriteByte(queryIndex);
            SendTo(m_socket, cReply->m_Data.GetArray(), cReply->m_DataLen, pSender);
        }
        else if (subPacketID == TCPSUB_CONNECTREQUEST)
        {
            if (g_CV_IPDebug)
            {
                dsi_PrintToConsole("IP: Received conn request from %d.%d.%d.%d:%d, sending response",
                    pSender->sin_addr.S_un.S_un_b.s_b1,
                    pSender->sin_addr.S_un.S_un_b.s_b2,
                    pSender->sin_addr.S_un.S_un_b.s_b3,
                    pSender->sin_addr.S_un.S_un_b.s_b4,
                    ntohs(pSender->sin_port));
            }

            pPacket->ReadByte();
            pPacket->ReadRaw(&guid, sizeof(guid));
            if (pPacket->m_ErrorFlags & PACKETERR_READOVERFLOW)
                return;

            bWrongGUID = FALSE;
            if (memcmp(&m_pNetMgr->m_guidApp, &guid, sizeof(guid)) != 0)
            {
                bAccepted = FALSE;
                bWrongGUID = TRUE;
            }
            else if (m_Connections.GetSize() >= m_maxConnections)
            {
                bAccepted = FALSE;
            }
            else
            {
                pConn = new TCPConn;
                pConn->address = *pSender;
                pConn->m_pDriver = this;
                pConn->connected = FALSE;

                if (m_pNetMgr->NewConnectionNotify(pConn))
                {
                    cReply = packet_Get();
                    cReply->SetPacketID(0);
                    cReply->WriteByte(TCPSUB_CONNECTACCEPTED);
                    for (i = 0; i < 5; i++)
                        SendTo(m_socket, cReply->m_Data.GetArray(), cReply->m_DataLen, pSender);

                    pConn->connected = TRUE;
                    m_pNetMgr->ResendConnQueues(pConn);
                    bAccepted = TRUE;
                    m_Connections.AddHead(pConn, &pConn->link);
                }
                else
                {
                    bAccepted = FALSE;
                    delete pConn;
                }
            }

            if (!bAccepted)
            {
                cReply = packet_Get();
                cReply->SetPacketID(0);
                if (bWrongGUID)
                    cReply->WriteByte(TCPSUB_NOTSAMEGUID);
                else
                    cReply->WriteByte(TCPSUB_CONNECTREJECTED);
                SendTo(m_socket, cReply->m_Data.GetArray(), cReply->m_DataLen, pSender);
            }
        }
    }

    if (subPacketID == TCPSUB_DISCONNECT)
    {
        pConn = FindConnByAddr(pSender);
        if (pConn)
        {
            if (g_CV_IPDebug)
            {
                dsi_PrintToConsole("Got TCPSUB_DISCONNECT from %d.%d.%d.%d:%d",
                    pSender->sin_addr.S_un.S_un_b.s_b1,
                    pSender->sin_addr.S_un.S_un_b.s_b2,
                    pSender->sin_addr.S_un.S_un_b.s_b3,
                    pSender->sin_addr.S_un.S_un_b.s_b4,
                    ntohs(pSender->sin_port));
            }

            m_pNetMgr->DisconnectNotify(pConn);
            m_Connections.RemoveAt(&pConn->link);
            delete pConn;
        }
    }
}
TCPConn *tcp_FindConnByAddress(TCPDriver *pDriver, sockaddr_in *pAddress)
{
    MPOS pos;
    TCPConn *pConn;

    for (pos = pDriver->m_Connections.GetHeadPosition(); pos; )
    {
        pConn = pDriver->m_Connections.GetNext(pos);
        if (memcmp(&pConn->address, pAddress, sizeof(sockaddr_in)) == 0)
            return pConn;
    }
    return 0;
}

BOOL TCPDriver::GetPacket(CPacket *pPacket)
{
	sockaddr_in addr;
	int nBytes;
	TCPConn *pConn;

	if(!m_socket)
		return FALSE;

	while(TRUE)
	{
		nBytes = tcp_RecvFromSocket(this, m_socket, pPacket->m_Data.GetArray(), pPacket->m_Data.GetSize(), &addr);
		if(nBytes == -1 || nBytes == 0)
			break;

		pPacket->m_DataLen = (D_WORD)nBytes;
		if(pPacket->m_Data[0] == 0)
		{
			ReadInternalPacket(pPacket, &addr);
		}
		else
		{
			pConn = FindConnByAddr(&addr);
			if(pConn)
			{
				pPacket->m_pSender = pConn;
				return TRUE;
			}

			if(m_pNetMgr->m_pHandler)
			{
				DBYTE senderAddr[4];

				senderAddr[0] = addr.sin_addr.S_un.S_un_b.s_b1;
				senderAddr[1] = addr.sin_addr.S_un.S_un_b.s_b2;
				senderAddr[2] = addr.sin_addr.S_un.S_un_b.s_b3;
				senderAddr[3] = addr.sin_addr.S_un.S_un_b.s_b4;
				D_WORD port = ntohs(addr.sin_port);
				m_pNetMgr->m_pHandler->HandleUnknownPacket(pPacket, senderAddr, port);
			}
		}
	}

	return FALSE;
}

DRESULT TCPDriver::SendPacket(void *pData, DDWORD dataLen, DDWORD spaceAfter, CBaseConn *idSendTo)
{
	TCPConn *pConn = (TCPConn*)idSendTo;

	if(!pConn || !m_socket || !pConn->connected)
		return FALSE;

	return SendTo(m_socket, pData, dataLen, &pConn->address);
}

// Local names and the curPart form follow the original Jupiter CUDPDriver::GetLocalIpAddress
// (runtime/kernel/net/src/sys/win/udpdriver.cpp); they decide the native base/index order of the
// address-byte load (Server 0x2ae91, Client 0x662b0 loop).
DRESULT TCPDriver::GetLocalIpAddress(char* sBuffer, DDWORD dwBufferSize, D_WORD &hostPort)
{
	hostent *pHostName;
	char name[256];
	int status;
	unsigned char *pAddrList;
	u_long longAddr, curPart;
	int i, nAddr;
	sockaddr_in addr;

	if(m_hosting)
		hostPort = ntohs(m_hostAddress.sin_port);
	else
		hostPort = 0xFFFF;

	if(g_CV_IP && g_CV_IP[0])
	{
		strncpy(sBuffer, g_CV_IP, dwBufferSize);
		sBuffer[dwBufferSize-1] = 0;
		return TRUE;
	}

	status = gethostname(name, sizeof(name));
	if(status != 0)
	{
		DebugOut("gethostname() returned %d\n", status);
		return FALSE;
	}

	pHostName = gethostbyname(name);
	if(!pHostName)
	{
		DebugOut("gethostbyname() returned NULL in tcp_BuildSockaddrFromString\n");
		return FALSE;
	}

	for(nAddr=0; nAddr < 10000; nAddr++)
	{
		if(!pHostName->h_addr_list[nAddr])
			break;
	}

	if(nAddr == 0)
	{
		dsi_PrintToConsole("No IP devices found!");
		return FALSE;
	}

	if(g_CV_IPDebug)
	{
		dsi_PrintToConsole("---- %d IP device%s ----", nAddr, nAddr > 1 ? "s" : g_EmptyString);
		for(i=0; i < nAddr; i++)
		{
			pAddrList = (unsigned char*)pHostName->h_addr_list[i];
			dsi_PrintToConsole("%d.%d.%d.%d", pAddrList[0], pAddrList[1], pAddrList[2], pAddrList[3]);
		}
	}

	pAddrList = (unsigned char*)pHostName->h_addr_list[0];
	longAddr = 0;
	for(i=0; i < 4; i++)
	{
		curPart = pAddrList[i];
		curPart <<= (3-i) * 8;
		longAddr |= curPart;
	}

	addr.sin_addr.s_addr = htonl(longAddr);
	addr.sin_port = m_hostAddress.sin_port;

	sprintf(sBuffer, "%d.%d.%d.%d",
		addr.sin_addr.S_un.S_un_b.s_b1,
		addr.sin_addr.S_un.S_un_b.s_b2,
		addr.sin_addr.S_un.S_un_b.s_b3,
		addr.sin_addr.S_un.S_un_b.s_b4);

	if(g_CV_IPDebug)
	{
		dsi_PrintToConsole("SetupLocalSockaddr: %d.%d.%d.%d:%d",
			addr.sin_addr.S_un.S_un_b.s_b1,
			addr.sin_addr.S_un.S_un_b.s_b2,
			addr.sin_addr.S_un.S_un_b.s_b3,
			addr.sin_addr.S_un.S_un_b.s_b4,
			ntohs(addr.sin_port));
	}

	return TRUE;
}

DRESULT TCPDriver::JoinSession(sockaddr_in *pAddr)
{
	sockaddr_in addr, localAddr, fromAddr, sockName;
	char addrStr[128];
	SOCKET theSocket;
	SmartPointer<CPacket> cRequest, cReply;
	TCPConn *pConn;
	DWORD startTime, lastSendTime, curTime;
	int nBytes, nameLen, status;
	DBYTE subID;

	addr = *pAddr;

	Term2(FALSE);

	if(!tcp_SetupLocalSockaddr(&localAddr, 0))
		return LT_ERROR;

	sprintf(addrStr, "%d.%d.%d.%d:%d",
		pAddr->sin_addr.S_un.S_un_b.s_b1,
		pAddr->sin_addr.S_un.S_un_b.s_b2,
		pAddr->sin_addr.S_un.S_un_b.s_b3,
		pAddr->sin_addr.S_un.S_un_b.s_b4,
		ntohs(pAddr->sin_port));

	theSocket = udp_BindToPort(this, &localAddr, &localAddr);
	if(!theSocket)
	{
		RETURN_ERROR_PARAM(2, TCPDriver::JoinSession, LT_CANTBINDTOPORT, addrStr);
	}

	if(g_CV_IPDebug)
		dsi_PrintToConsole("Joining on port %d", ntohs(localAddr.sin_port));

	cRequest = packet_Get();
	cRequest->m_Data[0] = 0;
	cRequest->WriteByte(TCPSUB_CONNECTREQUEST);
	cRequest->WriteByte(0);
	cRequest->WriteRaw(&m_pNetMgr->m_guidApp, sizeof(DGUID));

	cReply = packet_Get();

	startTime = timeGetTime();
	lastSendTime = startTime - 300;
	do
	{
		curTime = timeGetTime();

		
		if(curTime - lastSendTime >= 300)
		{
			if(g_CV_IPDebug)
			{
				dsi_PrintToConsole("IP: Sending conn request to %d.%d.%d.%d:%d:%d",
					addr.sin_addr.S_un.S_un_b.s_b1,
					addr.sin_addr.S_un.S_un_b.s_b2,
					addr.sin_addr.S_un.S_un_b.s_b3,
					addr.sin_addr.S_un.S_un_b.s_b4,
					ntohs(addr.sin_port));
			}

			SendTo(theSocket, cRequest->m_Data.GetArray(), cRequest->m_DataLen, &addr);
			lastSendTime = curTime;
		}

		nBytes = tcp_RecvFromSocket(this, theSocket, cReply->m_Data.GetArray(), cReply->m_Data.GetSize(), &fromAddr);
		if(nBytes == -1 || nBytes == 0)
			continue;

		if(g_CV_IPDebug)
			dsi_PrintToConsole("IP: Got PacketID %d (len %d) while connecting", cReply->m_Data[0], nBytes);

		cReply->m_DataLen = (D_WORD)nBytes;
		cReply->m_ReadWritePos = 1;
		if(cReply->m_Data[0] != 0)
			continue;

		subID = cReply->ReadByte();
		if(cReply->m_ErrorFlags & PACKETERR_READOVERFLOW)
			continue;

		if(subID == TCPSUB_CONNECTACCEPTED)
		{
			if(g_CV_IPDebug)
			{
				dsi_PrintToConsole("IP: Connection to %d.%d.%d.%d:%d accepted",
					addr.sin_addr.S_un.S_un_b.s_b1,
					addr.sin_addr.S_un.S_un_b.s_b2,
					addr.sin_addr.S_un.S_un_b.s_b3,
					addr.sin_addr.S_un.S_un_b.s_b4,
					ntohs(addr.sin_port));

				dsi_PrintToConsole("recvfrom addr: %d.%d.%d.%d:%d",
					fromAddr.sin_addr.S_un.S_un_b.s_b1,
					fromAddr.sin_addr.S_un.S_un_b.s_b2,
					fromAddr.sin_addr.S_un.S_un_b.s_b3,
					fromAddr.sin_addr.S_un.S_un_b.s_b4,
					ntohs(fromAddr.sin_port));
			}

			if(cReply->m_ErrorFlags & PACKETERR_READOVERFLOW)
				continue;

			pConn = new TCPConn;
			if(!pConn)
				continue;

			pConn->address = fromAddr;
			pConn->connected = TRUE;
			pConn->m_pDriver = this;
			if(!m_pNetMgr->NewConnectionNotify(pConn))
			{
				delete pConn;
				continue;
			}

			m_Connections.AddHead(pConn, &pConn->link);
			m_socket = theSocket;

			if(g_CV_IPDebug)
			{
				nameLen = sizeof(sockName);
				status = getsockname(theSocket, (sockaddr*)&sockName, &nameLen);
				if(status == 0)
				{
					dsi_PrintToConsole("getsockname() returned %d.%d.%d.%d:%d",
						sockName.sin_addr.S_un.S_un_b.s_b1,
						sockName.sin_addr.S_un.S_un_b.s_b2,
						sockName.sin_addr.S_un.S_un_b.s_b3,
						sockName.sin_addr.S_un.S_un_b.s_b4,
						ntohs(sockName.sin_port));
				}
				else
				{
					dsi_PrintToConsole("getsockname() returned error %d", status);
				}
			}

			return LT_OK;
		}
		else if(subID == TCPSUB_CONNECTREJECTED)
		{
			if(g_CV_IPDebug)
			{
				dsi_PrintToConsole("IP: Connection to %d.%d.%d.%d:%d rejected",
					addr.sin_addr.S_un.S_un_b.s_b1,
					addr.sin_addr.S_un.S_un_b.s_b2,
					addr.sin_addr.S_un.S_un_b.s_b3,
					addr.sin_addr.S_un.S_un_b.s_b4,
					ntohs(addr.sin_port));
			}

			closesocket(theSocket);
			GENERATE_ERROR(2, TCPDriver::JoinSession, LT_REJECTED, addrStr);
			return LT_REJECTED;
		}
		else if(subID == TCPSUB_NOTSAMEGUID)
		{
			if(g_CV_IPDebug)
			{
				dsi_PrintToConsole("IP: %d.%d.%d.%d:%d not using same app DGUID",
					addr.sin_addr.S_un.S_un_b.s_b1,
					addr.sin_addr.S_un.S_un_b.s_b2,
					addr.sin_addr.S_un.S_un_b.s_b3,
					addr.sin_addr.S_un.S_un_b.s_b4,
					ntohs(addr.sin_port));
			}

			closesocket(theSocket);
			GENERATE_ERROR(2, TCPDriver::JoinSession, LT_NOTSAMEGUID, addrStr);
			return LT_NOTSAMEGUID;
		}
	}
	while(curTime - startTime < 10000);

	GENERATE_ERROR(2, TCPDriver::JoinSession, LT_TIMEOUT, addrStr);
	return LT_TIMEOUT;
}

DRESULT TCPDriver::ConnectTCP(char *sAddress)
{
    sockaddr_in address;

    if (!udp_BuildSockaddrFromString(sAddress, &address))
        RETURN_ERROR(1, ConnectTCP, LT_CANTBINDTOPORT);

    return JoinSession(&address);
}

DRESULT TCPDriver::SendTcpIp(const void *pData, DDWORD dataLen,
                             const char *sAddress, DDWORD port)
{
    sockaddr_in address;

    if (!m_socket)
        return LT_NOTINITIALIZED;

    if (!udp_BuildSockaddrFromString(sAddress, &address))
        return LT_ERROR;

    address.sin_port = htons((u_short)port);
    SendTo((int)m_socket, (void *)pData, dataLen, &address);
    return LT_OK;
}

CBaseDriver* tcp_CreateDriver() { return new TCPDriver; }
