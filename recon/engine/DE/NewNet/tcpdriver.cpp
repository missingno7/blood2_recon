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

class TCPDriver : public CBaseDriver
{
public:
    BOOL SendTo(int socket, void *pData, DDWORD dataLen, sockaddr_in *pAddress);
};

BOOL TCPDriver::SendTo(int socket, void *pData, DDWORD dataLen, sockaddr_in *pAddress)
{
    int nSent = sendto(socket, (const char *)pData, dataLen, 0,
                       (const sockaddr *)pAddress, sizeof(sockaddr_in));
    return nSent == (int)dataLen;
}


