// netmgr_lt1.h -- CNetMgr / CBaseDriver / CBaseConn layout (LithTech 1.0 "NewNet",
// C:\proj\DE\NewNet\NetMgr.cpp; Blood II 2.1 Server.dll 0x1872a..0x1a0d0, also in Client.exe).
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original
// Monolith source. Tags as in servermgr_lt1.h; (W) = the reconstructed Server.dll
// recon/engine/DE/NewNet/netmgr.h (CBaseDriver vtable order from the Shogo Linux __vt symbols).
// CNetMgr occupies 0xd4 bytes at CServerMgr +0x220; m_Clients starts at +0x2f4.
// The last member, m_pMainDriver, is at +0xd0.

#ifndef __NETMGR_LT1_H__
#define __NETMGR_LT1_H__

#include "counter.h"             // Counter::CountMS

class CBaseConn;
class CNetMgr;
class CNetHandler;
class NetSession;
struct BaseService;

class CBaseDriver                   // (W) virtual interface, declaration (= vtable) order
{
public:
                        CBaseDriver();      // inline, defined in LocalDriver.cpp (A body) (CLocalDriver::CLocalDriver)
    virtual             ~CBaseDriver();                                   // +0x00 (RemoveDriver; inline: ~CLocalDriver)
    virtual DRESULT     Init()=0;                                         // +0x04 (AddDriver); pure: B2.1 vtable slot = _purecall
    virtual void        Term()=0;
    virtual void        Update()=0;
    virtual void        LocalConnect(CBaseDriver *pDriver);           // void (default 0x8ec1 `ret 4`)
    virtual DRESULT     GetServiceList(NetService* &pListHead);           // +0x14
    virtual DRESULT     SelectService(BaseService *pService);             // +0x18
    virtual DRESULT     GetSessionList(NetSession* &pListHead, char *pInfo);
    virtual DRESULT     StartQuery(char *pInfo);
    virtual DRESULT     UpdateQuery();
    virtual DRESULT     GetQueryResults(NetSession* &pListHead);
    virtual DRESULT     EndQuery();
    virtual DRESULT     HostSession(NetHost *pHostInfo);
    virtual DRESULT     JoinSession(NetSession *pSession);
    virtual DRESULT     SetSessionName(const char *pName);                // +0x38
    virtual DRESULT     GetSessionName(char *pName, DDWORD maxLen);       // +0x3c
    virtual BOOL        IsLobbyLaunched();                                // BOOL [clientde_impl ci_IsLobbyLaunched: neg eax]
    virtual DRESULT     GetLobbyLaunchInfo(void **ppInfo);
    virtual DRESULT     HostLobbyLaunchSession(NetHost *pHostInfo);
    virtual DRESULT     JoinLobbyLaunchSession();
    virtual DRESULT     GetLocalIpAddress(char *sAddress, DDWORD dwBufferSize, unsigned short &hostPort);  // +0x50 [returns DRESULT, not DBOOL as in (W)]
    virtual DRESULT     ConnectTCP(char *pAddress);
    virtual DRESULT     SendTcpIp(const void *pData, DDWORD len, const char *sAddr, DDWORD port);
    virtual void        Disconnect(CBaseConn *pConn, int reason)=0;       // +0x5c (CNetMgr::Disconnect; void: CLocalDriver::Disconnect)
    virtual DRESULT     SendPacket(void *pData, DDWORD len, DDWORD flags, CBaseConn *pConn)=0;  // (engine strand: W order)
    virtual BOOL        GetPacket(CPacket *pPacket)=0;                    // BOOL (CLocalDriver::GetPacket `push 1; pop eax`)

    char                m_Name[0x40];   // +0x04 (CLocalDriver::Init strcpy "local") (A)
    DDWORD              m_DriverFlags;  // +0x44 (engine strand MyServerInterface::SendTo) NETDRIVER_ (ours)
    CNetMgr             *m_pNetMgr;     // +0x48 (AddDriver) (A,J)
    float               m_RecvTimeout;    // +0x4c Seconds without a packet before Update drops the connection (name inferred from that use).
};

struct BaseService                  // (A) name; HNETSERVICE points at it
{
#ifdef __NETMGR_POLYMORPHIC_SERVICE__
    virtual ~BaseService() {}
#else
    DDWORD              m_Unk_00;      // vtable slot (Shogo Linux __vt_11BaseService)
#endif
    CBaseDriver         *m_pDriver;     // +0x04 (SelectService) (A)
};

// RateTracker (LT1: Add() only accumulates; 0xc bytes, total first) (A,J) name.
class RateTracker
{
public:
                        RateTracker();  // ratetracker.cpp (Server.dll 0x1b411) (CBaseConn::CBaseConn)
    float               GetRate()       {return m_Total / m_Seconds;}  // (A) (IsClientInTrouble)
    void                Add(float val)  {m_Total += val;}
#ifdef __NETMGR_DRIVER_CALLS__
    void                Update(float timeDelta);    // ratetracker.cpp (Server.dll 0x1b426) (A)
#endif
    float               m_Total;        // +0x00 (IncRecvCounter, IncSendCounter) (A)
    float               m_Seconds;      // +0x04 (IsClientInTrouble) (A)
    float               m_CycleTime;    // +0x08 (A)
};

class CBaseConn
{
public:
                        CBaseConn();    // Server.dll 0x1858d (NetMgr.cpp; out of line (LocalDriver.cpp calls))
                        ~CBaseConn();   // Server.dll 0x185e2
    BOOL                IsInTrouble();  // 0x18691 (S)

    RateTracker         m_SendBPS;      // +0x00 (IncSendCounter) (A)
    RateTracker         m_SendPPS;      // +0x0c (IncSendCounter) (A)
    RateTracker         m_RecvBPS;      // +0x18 (IncRecvCounter) (A)
    RateTracker         m_RecvPPS;      // +0x24 (IncRecvCounter) (A)
    CBaseDriver         *m_pDriver;     // +0x30 (CNetMgr::Disconnect) (A)
    CGLinkedList<struct CQueuedPacket*> m_SendQueue;   // +0x34 guaranteed packets waiting for an ack
    CGLinkedList<struct CQueuedPacket*> m_Incoming;   // +0x3c received ahead of their turn
#ifdef __NETMGR_DRIVER_CALLS__
    CGLinkedList<struct LatentPacket*> m_Latent;    // +0x44 (~CBaseConn: GDeleteAndRemoveElementsOB) (A)
#else
    // The list holds LatentPacket (the branch above). The same 8 bytes: instantiating the
    // LatentPacket list here changes CheckUnguaranteedInternal and other code.
    CGLinkedList<struct CQueuedPacket*> m_Latent;    // +0x44
#endif
    CGLinkedList<struct CQueuedPacket*> m_ReadyQueue;   // +0x4c subpackets of a group, not yet handed out
    DDWORD              m_Unk_54;       // +0x54 (CBaseConn::CBaseConn = 0) (A m_Unknown64)
    DDWORD              m_Unk_58;       // +0x58 (CBaseConn::CBaseConn = 0) (A m_Unknown68)
    DDWORD              m_Unk_5C;       // +0x5c (CNetMgr::NewConnectionNotify = 0) (A m_Unknown6C)
    DDWORD              m_ConnFlags;    // +0x60 (NetDebugOut2) CONNFLAG_ (A,J)
    DDWORD              m_OutgoingFrame;    // +0x64 next guaranteed frame to send
    DDWORD              m_nResent;      // +0x68 (~CBaseConn "resent") (A)
    DDWORD              m_IncomingCount;     // +0x6c next guaranteed frame expected
    DDWORD              m_HighestFrame; // +0x70 next outgoing frame reported by the peer
    float               m_RecvWait;     // +0x74 (CNetMgr::NewConnectionNotify) (A)
    float               m_SendWait;     // +0x78 (CNetMgr::NewConnectionNotify) (A)
    DDWORD              m_nPacketsReceived; // +0x7c (CNetMgr::HandleReceivedPacket) (A)
    DDWORD              m_Unk_080;
    float               m_AckTimer;     // +0x84 (CNetMgr::NewConnectionNotify) (A)
    float               m_AckWait;      // +0x88 (CBaseConn::IsInTrouble) (A)
    float               m_Ping;         // +0x8c (CServerMgr::GetPlayerInfo) (ours; Jupiter GetPing())
    Counter             m_PingCounter;  // +0x90 (CBaseConn::CBaseConn: Counter(0); BuildAckPacket) (A)
    float               m_PingTimer;    // +0x98 (CNetMgr::NewConnectionNotify) (A)
    D_WORD              m_PingID;       // +0x9c (BuildAckPacket) (A)
    D_WORD              m_Unk_09E;      // sizeof 0xa0 (CLocalDriver::DoConnection new)
};

#define CONNFLAG_LOCAL          (1<<0)          // (NetDebugOut2) (A,J)
#define CONNFLAG_CRC            (1<<1)          // (CNetMgr::GetPacket: 6-byte header) (A)
#define CONNFLAG_FORCEDISCONNECT (1<<2)         // (CNetMgr::Update) (A)
#define DISCONNECTREASON_FORCED 2               // (CNetMgr::Update) (A)
#define DISCONNECTREASON_DEAD   3               // (CNetMgr::Update) (A)

// A packet buffer of the send, incoming, ready or free queue.
struct CQueuedPacket : public CGLLNode
{
    BYTE                *m_pData;       // +0x08
    int                 m_AllocedSize;       // +0x0c size of m_pData
    DDWORD              m_PacketSize;   // +0x10 bytes of packet data held
    DDWORD              m_ResendRequests;   // +0x14 times the other side asked for it
    DDWORD              m_FrameCode;    // +0x18 guaranteed frame number
    DDWORD              m_bResend;       // +0x1c send with the next group packet; sizeof 0x20
};
#ifdef __NETMGR_DRIVER_CALLS__
// (S) name: a packet held back by the latency simulation; 0x68 bytes [CNetMgr::CNetMgr sb_Init(bank,
// 0x68, 0x20)]; the CPacket at +0xc (ObjectBank<LatentPacket>::Allocate / ~LatentPacket).
struct LatentPacket : public CGLLNode       // (A) (CBaseConn::m_Latent list node at +0)
{
    float               m_SendTimeCounter;  // +0x08 (LagOrSend = 0.0f) (A)
    CPacket             m_Packet;       // +0x0c
};
#else
// The layout of the branch above with the CPacket as bytes: the CPacket member changes
// exact non-driver routines through ObjectBank and the enclosing manager declarations.
struct LatentPacket : public CGLLNode
{
    float               m_SendTimeCounter;  // +0x08
    BYTE                m_Packet[0x68 - 0xc];   // +0x0c CPacket
};
#endif

#define NETMGR_GETTINGPACKETS   1               // (StartGettingPackets) (A,J)

// The netmgr's own packet ID and the subtypes in its second byte (names: AVP2 reconstruction).
#define NETMGR_PACKETID         1
#define NMPACKET_ACK            0       // ack, resend requests and maybe a ping request
#define NMPACKET_DISCONNECT     1
#define NMPACKET_PINGREPLY      2
#define NMPACKET_GROUP          3       // several packets in one
#define MAX_NAKS                8       // frames requested again per ack
#define NETDRIVER_TCPIP         (1<<0)          // CBaseDriver::m_DriverFlags (engine strand; name ours)

class CNetMgr
{
public:
                CNetMgr();                                          // 0x186d2 (S) (CServerMgr ctor calls it)
                ~CNetMgr();                                         // 0x1872a
    BOOL        Init(char *pPlayerName);                            // 0x18769  (S)
    void        Term();                                             // 0x187c1  (S)
    DRESULT     InitDrivers();                                      // 0x187ea  (S)
    void        TermDrivers();                                      // 0x1880e  (S)
    DRESULT     GetServiceList(NetService* &pListHead);             // 0x18831  (S)
    DRESULT     FreeServiceList(NetService *pListHead);             // 0x1885d  (S)
    DRESULT     SelectService(HNETSERVICE hService);                // 0x1887f  (S)
    DRESULT     GetSessionName(char *pName, DDWORD bufLen);         // 0x188d8  (S)
    DRESULT     SetSessionName(const char *pName);                  // 0x188fd  (S)
    DRESULT     GetLocalIpAddress(char *pAddress, DDWORD bufLen, unsigned short &hostPort);  // 0x18918  (S)
    CBaseDriver* AddDriver(char *pInfo);                            // 0x18db8  (S)
#ifdef __SERVERMGR_IMPL__ // OURS: local-driver API view used by CServerMgr::TransferNetDriver.
    void        SetMainDriver(CBaseDriver *pDriver) { m_pMainDriver = pDriver; }
#endif
    void        RemoveDriver(CBaseDriver *pDriver);                 // 0x18e50  (S)
    void        Disconnect(CBaseConn *id, int reason);              // 0x18ea6  (S)
#ifdef __NETMGR_DRIVER_CALLS__  // OURS: TU-context guard -- declared only for the driver TUs that call them
// Keep these declarations local to preserve historical compiler context.
    BOOL        NewConnectionNotify(CBaseConn *id);                 // 0x1921e (S) (CLocalDriver::Update test eax)
    void        DisconnectNotify(CBaseConn *id);                    // 0x192de (S)
#endif
#if defined(__NETMGR_DRIVER_CALLS__) || defined(__SERVERMGR_IMPL__) || defined(__CLIENTSHELL_METHODS__)
                                // OURS: TU-context guard (as above; ServerMgr.cpp's CServerMgr::Update and
                                // ClientShell.cpp call it)
    void        Update(char *pPrefix, float curTime, BOOL bAllowTimeout);   // 0x18941 (S) (CServerMgr::Update)
#endif
#ifdef __NETMGR_DRIVER_CALLS__
    void        BuildAckPacket(CBaseConn *pConn, CPacket *pPacket); // 0x18c8a (S)
    void        ResendConnQueues(CBaseConn *pConn);                 // 0x190b0 (S) (TCPDriver)
    BOOL        LagOrSend(CPacket *pPacket, CBaseConn *idSendTo, DBYTE oldPacketID);   // 0x190f5 (S,A)
    BOOL        ReallySendPacket(CPacket *pPacket, CBaseConn *idSendTo);   // 0x1933f (S,A)
    BOOL        HandleReceivedPacket(CPacket *pPacket, CBaseConn *pSender, BOOL bMaybeDrop);  // 0x196c6 (S,A)
    BOOL        CheckUnguaranteedInternal(CBaseConn *id, CPacket *pPacket);   // 0x1995a (S)
    CQueuedPacket* GetFreeQueuedPacket(DDWORD size);                // 0x19eaa (S)
    void        CreateGroupPacket(CPacketRef &pPacket);             // 0x19f74 (S)
    void        AddToGroup(CPacket *pGroup, CPacket *pPacket);      // 0x19fb0 (S)
    void        AddToGroup2(CPacket *pGroup, void *pData, int dataLen);    // 0x19fc8 (S)
#endif
#if defined(__TCP_DRIVER_DECLS__) && !defined(__NETMGR_DRIVER_CALLS__)
    // Genuine shared CNetMgr API used by TCPDriver; expose this method without
    // selecting unrelated NetMgr implementation-only types and declarations.
    void        ResendConnQueues(CBaseConn *pConn); // Native shared API; Server RVA 0x190b0.
    BOOL        NewConnectionNotify(CBaseConn *id);
    void        DisconnectNotify(CBaseConn *id);
#endif
#if defined(__CLIENTDE_IMPL_CPP__) || (defined(__NETMGR_SESSION_API__) && defined(DE_CLIENT_COMPILE))
    DRESULT     GetSessionList(NetSession* &pListHead, char *pInfo);   // Client.exe 0x3ee20 (S) [clientde_impl ci_GetSessionList]
    DRESULT     FreeSessionList(NetSession *pListHead);             // Client.exe 0x3ee50 (S) [clientde_impl ci_FreeSessionList]
#endif
    void        StartGettingPackets();                              // 0x18f2f  (S)
    BOOL        SendPacket(CPacket *pPacket, CBaseConn *idSendTo, DDWORD flags);   // 0x18ed1 (S) (engine strand)
    BOOL        GetPacket(CPacket *pPacket);                        // 0x18f37 (S) (engine strand)
    void        EndGettingPackets();                                // 0x18f33  (S)
    void        IncRecvCounter(CBaseConn *id, DDWORD packetLen);    // 0x191a6  (S)
    void        IncSendCounter(CBaseConn *id, DDWORD packetLen);    // 0x191d5  (S)
    void        OnRecvGuaranteedPacket(CBaseConn *id);              // 0x19202  (S)
    BOOL        CheckGuaranteedInternal(CBaseConn *id, CPacket *pPacket);  // 0x19d74  (S)
    void        AddQueueToFreeList(CGLinkedList<CQueuedPacket*> &list, DDWORD frame);   // 0x19d79  (S)
    void        SortPacketIntoList(CGLinkedList<CQueuedPacket*> &list, CQueuedPacket *pPacket);  // 0x19dbf (S)
    void        AddPacketToFreeList(CQueuedPacket *pPacket);        // 0x19e17 (S)
    CQueuedPacket* FindFrameInList(CGLinkedList<CQueuedPacket*> &list, DDWORD frame);  // 0x19e7c (S)
    void        DeletePacketList(CGLinkedList<CQueuedPacket*> &list);  // 0x19f1d (S)
    void        SetAppGuid(DGUID *pAppGuid);                        // 0x19fe8  (S)
#if defined(__CLIENTDE_IMPL_CPP__) || defined(__CLIENTSHELL_METHODS__) || (defined(__NETMGR_SESSION_API__) && defined(DE_CLIENT_COMPILE))
    CBaseDriver* GetDriver(char *pDriverName);                      // Client.exe 0x415d0 (S) [clientde_impl ci_IsLobbyLaunched]
#endif
#ifdef __CLIENTSHELL_METHODS__  // OURS: TU-context guard (ClientShell.cpp, ClientMgr.cpp)
    DGUID*      GetAppGuid()        {return &m_guidApp;}            // (S) inline
#endif
    void        NetDebugOut(int debugLevel, char *pMsg, ...);       // 0x1a017  (S)
    void        NetDebugOut2(CBaseConn *pConn, int debugLevel, char *pMsg, ...);  // 0x1a06b (S)

    DDWORD          m_Flags;            // +0x00 (StartGettingPackets) NETMGR_ (A,J)
    ObjectBank<LatentPacket> m_LatentPacketBank;    // +0x04 (Init: SetCacheSize(256); ~CNetMgr) (A) (0x20 with NullCS)
    CMoArray<CBaseConn*> m_Connections; // +0x24 (~CNetMgr) (A,J)
    CMoArray<CBaseDriver*> m_Drivers;   // +0x30 (A,J,W)
    char            m_PlayerName[100];  // +0x3c (Init) (A)
    CNetHandler     *m_pHandler;        // +0xa0 (Term; CServerMgr::Init stores 'this') (J)
    CGLinkedList<CQueuedPacket*> m_FreeQueuedPackets;   // +0xa4 (~CNetMgr, Term) (ours; CQueuedPacket (S))
    char            *m_pCurPrefix;      // +0xac (Init, NetDebugOut) (A)
    float           m_FrameTime;        // +0xb0 (CNetMgr::CNetMgr = 0.0f) (A)
    DDWORD          m_nGPacketBytes;    // +0xb4 Allocated queued-packet buffer bytes, including pooled buffers.
    DDWORD          m_nDroppedPackets;  // +0xb8 (Init) (A)
    float           m_fLastTime;        // +0xbc (Init) (A)
    DGUID           m_guidApp;          // +0xc0 (SetAppGuid) (A) (W: m_AppGuid)
    CBaseDriver     *m_pMainDriver;     // +0xd0 (A,J,W)
};
LT1_CHECKSIZE(CNetMgr, 0xd4)

// Other TUs.
CBaseDriver*    CreateLocalDriver();          // LocalDriver.cpp 0x13048 (A) name
CBaseDriver*    CreateInternetDriver();         // tcpdriver.cpp 0x2b548 (Shogo Linux; AVP2 udp_CreateDriver)
CBaseDriver*    dp2_CreateDriver();         // DPlayDriver2.cpp 0x8e5c (ours)
float           time_GetTime();             // 0x2b85e (S) name
extern int      g_TransportDebug;           // Server.dll 0x4ee90 (A,J) name
extern Counter  g_NMTimeCounter;            // Server.dll 0x4f0a0 (J) name

extern int      g_bLocalDebug;              // Server.dll 0x4ee88 (A,J) name

#endif  // __NETMGR_LT1_H__
