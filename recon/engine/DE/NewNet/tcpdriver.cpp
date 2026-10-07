// OURS: reconstructed text and layout views; native-name evidence and uncertainty follow.
// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original TU: C:\proj\DE\NewNet\tcpdriver.cpp.
// Seed: none used; no source text copied. All names and body text are ours.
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
    ~TCPQuery();
    unsigned char m_opaque_00_87[0x88];
    sockaddr_in address;
    char *m_pName;
    DDWORD m_unk9c;
    float m_unkA0;
};

TCPQuery::~TCPQuery()
{
    if (m_pName)
        delete m_pName;
}

class TCPDriver : public CBaseDriver
{
public:
    BOOL SendTo(int socket, void *pData, DDWORD dataLen, sockaddr_in *pAddress);
    DRESULT GetSessionName(char *pName, DDWORD maxLen);
    DRESULT SetSessionName(const char *pName);
    DRESULT GetSessionList(NetSession *&pListHead, char *pInfo);
    DRESULT EndQuery();

    CMoArray<TCPQuery> m_queries; // OURS layout hypothesis, array observed at +0x50
    SOCKET m_querySocket;          // +0x5c by target accesses
    unsigned char m_opaque_60_8f[0x30];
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
