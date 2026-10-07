// OURS: reconstructed text and layout views; native-name evidence and uncertainty follow.
// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original TU: C:\proj\DE\NewNet\tcpdriver.cpp.
// Body text is own; later Jupiter session flow is supporting ancestry (provenance.json).
// Verification: pinned VC5 SP3 WinSock2 import declaration; full dual-module scratch build.
// Own-text binary-guided partial reconstruction. SendTo's signature is supported by Shogo Linux
// symbols; the call arguments, address length, and full-length success test follow retail 2.1
// Server.dll and Client.exe disassembly at Server 0x29cba / Client 0x64b60.
#include <winsock2.h>
#include "netmgr.h"
#include "../../../libs/misc/renderer/Dynarray.h"

// OURS: low-confidence name for the private query-list address lookup at
// Client.exe 0x65630. Shogo has no exported symbol at this body; it is called
// by GetQueryResults. Layout follows the retail 0xA4-byte query stride and +0x88
// sockaddr field. This is a binary-guided hypothesis, not source recovery.
class TCPQuery
{
public:
    TCPQuery();
    ~TCPQuery() { if (m_pName) delete m_pName; }
    unsigned char m_opaque_00_7f[0x80];
    DDWORD m_opaque_80;
    float m_opaque_84;
    sockaddr_in address;
    char *m_pName;
    float m_unk9c;
    float m_unkA0;
};


// OURS binary-guided helper; Client retail code zeroes the sockaddr, sets AF_INET,
// htons(port), and optionally inet_addr(g_CV_BindIP). Jupiter UDP is later evidence
// for the same setup semantics, while the target addresses and operations are measured.
extern char *g_CV_BindIP;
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

TCPQuery::TCPQuery()
{
    m_pName = 0;
    m_unk9c = 0.0f;
    m_opaque_80 = 0;
    memset(this, 0, 0x80);
    m_unkA0 = 0.0f;
    m_opaque_84 = 0.0f;
}

class TCPDriver : public CBaseDriver
{
public:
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
    unsigned char m_opaque_74_8f[0x1c];
    char *m_pSessionName;          // +0x90 observed
};

BOOL TCPDriver::SendTo(int socket, void *pData, DDWORD dataLen, sockaddr_in *pAddress)
{
    int nSent = sendto(socket, (const char *)pData, dataLen, 0,
                       (const sockaddr *)pAddress, sizeof(sockaddr_in));
    return nSent == (int)dataLen;
}



struct TCPQueryListView { TCPQuery *records; DDWORD count; };
int tcp_FindQueryByAddress(const sockaddr_in *address, TCPQueryListView *queries)
{
    for (DDWORD i = 0; i < queries->count; ++i)
    {
        if (memcmp(address, &queries->records[i].address, sizeof(sockaddr_in)) == 0)
            return (int)i;
    }
    return -1;
}

// OURS body; Shogo Linux and Mac symbols agree on method name/signature.
// The +0x90 pointer and bounded-copy behavior are measured in retail Client.exe.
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

// OURS body; Shogo Linux and Mac symbols agree on method name/signature.
// Current-name reuse and allocation behavior are a source-guided hypothesis.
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

// OURS body; Shogo Linux/Mac agree on the method/signature. Query timeout and
// call order follow the retail 3.5-second interval and virtual call sequence.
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





// OURS: follows retail field accesses and sibling GetQueryResults data flow.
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
                pSession->m_Ping = (DDWORD)(pQuery->m_unkA0 * 1000.0f);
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


// OURS: StartQuery body inferred from retail Server.dll/Client.exe disassembly.
// Jupiter udpdriver.cpp and its helper names are later-generation supporting evidence only.
extern SOCKET udp_BindToPort(TCPDriver *pDriver, sockaddr_in *pAddress, sockaddr_in *pFinalAddress);
extern int udp_BuildSockaddrFromString(const char *text, sockaddr_in *address);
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
                    query.m_opaque_80 = 0xff;
                }
                else if (!udp_BuildSockaddrFromString(parse.m_Args[0], &query.address))
                    continue;
                query.m_opaque_84 = time_GetTime();
                m_queries.Append(query);
            }
        }
        trueValue = 1;
        setsockopt(m_querySocket, SOL_SOCKET, SO_BROADCAST, (const char *)&trueValue, sizeof(trueValue));
        m_lastQuerySendTime = time_GetTime() - 2.0f;
        UpdateQuery();
    }
    return 0;
}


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


// OURS helper name follows the already-declared Jupiter-compatible call site;
// the binary/sibling identity is Shogo tcp_BuildSockaddrFromString.
extern void DebugOut(char *pMsg, ...);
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


// OURS signature is grounded by matching Shogo Linux/Mac symbols.  pDriver is
// unused in both retail implementations; the operation is a zero-timeout poll.
extern int32 g_CV_IPDebug;
int tcp_RecvFromSocket(TCPDriver *, int theSocket, void *pData, int dataLen,
                       sockaddr_in *pSender)
{
    fd_set readSet;
    timeval timeout;
    int fromSize;
    int status;

    readSet.fd_count = 1;
    readSet.fd_array[0] = (SOCKET)theSocket;
    timeout.tv_sec = 0;
    timeout.tv_usec = 0;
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


// OURS name/signature preserve the existing StartQuery declaration and symbol
// bindings.  The body follows Client/Server socket calls and the AVP2 helper.
extern void dsi_PrintToConsole(char *pMsg, ...);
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
