// netmgr_lt1.h -- CNetMgr / CBaseDriver / CBaseConn layout draft (LithTech 1.0 "NewNet",
// C:\proj\DE\NewNet\NetMgr.cpp; Blood II 2.1 Server.dll 0x1872a..0x1a0d0, also in Client.exe).
//
// RECONSTRUCTED HEADER DRAFT -- Blood II reconstruction project, seed pass "managers"; NOT original
// Monolith source. Staging only. Tags as in servermgr_lt1.h; (W) = the Server.dll worker's
// recon/engine/DE/NewNet/netmgr.h (CBaseDriver vtable order from the Shogo Linux __vt symbols).
// CNetMgr is 0xd4 bytes: it is embedded in CServerMgr at +0x220 and CServerMgr::m_Clients follows at
// +0x2f4 [STRICT GetNumClients etc.] -- the worker's draft pads CNetMgr to 0xe4, which would overlap
// m_Clients; +0xd0 m_pMainDriver is its last member.

#ifndef __NETMGR_LT1_H__
#define __NETMGR_LT1_H__

#include "counter.h"             // worker's recon/engine/DE/win/counter.h (Counter::CountMS)

class CBaseConn;
class CNetMgr;
class CNetHandler;
class NetSession;
struct BaseService;

class CBaseDriver                   // (W) virtual interface, declaration (= vtable) order
{
public:
                        CBaseDriver();      // inline, defined in LocalDriver.cpp (A body) [STRICT CLocalDriver::CLocalDriver]
    virtual             ~CBaseDriver();                                   // +0x00 [STRICT RemoveDriver; inline: ~CLocalDriver]
    virtual DRESULT     Init()=0;                                         // +0x04 [STRICT AddDriver]; pure: B2.1 vtable slot = _purecall
    virtual void        Term()=0;
    virtual void        Update()=0;
    virtual void        LocalConnect(CBaseDriver *pDriver);           // void [STRICT default 0x8ec1 `ret 4`]
    virtual DRESULT     GetServiceList(NetService* &pListHead);           // +0x14 [STRICT]
    virtual DRESULT     SelectService(BaseService *pService);             // +0x18 [STRICT]
    virtual DRESULT     GetSessionList(NetSession* &pListHead, char *pInfo);
    virtual DRESULT     StartQuery(char *pInfo);
    virtual DRESULT     UpdateQuery();
    virtual DRESULT     GetQueryResults(NetSession* &pListHead);
    virtual DRESULT     EndQuery();
    virtual DRESULT     HostSession(NetHost *pHostInfo);
    virtual DRESULT     JoinSession(NetSession *pSession);
    virtual DRESULT     SetSessionName(const char *pName);                // +0x38 [STRICT]
    virtual DRESULT     GetSessionName(char *pName, DDWORD maxLen);       // +0x3c [STRICT]
    virtual BOOL        IsLobbyLaunched();                                // BOOL [clientde_impl ci_IsLobbyLaunched: neg eax]
    virtual DRESULT     GetLobbyLaunchInfo(void **ppInfo);
    virtual DRESULT     HostLobbyLaunchSession(NetHost *pHostInfo);
    virtual DRESULT     JoinLobbyLaunchSession();
    virtual DRESULT     GetLocalIpAddress(char *sAddress, DDWORD dwBufferSize, unsigned short &hostPort);  // +0x50 [STRICT: returns DRESULT, not DBOOL as in (W)]
    virtual DRESULT     ConnectTCP(char *pAddress);
    virtual DRESULT     SendTcpIp(const void *pData, DDWORD len, const char *sAddr, DDWORD port);
    virtual void        Disconnect(CBaseConn *pConn, int reason)=0;       // +0x5c [STRICT CNetMgr::Disconnect; void: CLocalDriver::Disconnect]
    virtual DRESULT     SendPacket(void *pData, DDWORD len, DDWORD flags, CBaseConn *pConn)=0;  // (engine strand: W order)
    virtual BOOL        GetPacket(CPacket *pPacket)=0;                    // BOOL [STRICT CLocalDriver::GetPacket `push 1; pop eax`]

    char                m_Name[0x40];   // +0x04 [STRICT CLocalDriver::Init strcpy "local"] (A)
    DDWORD              m_DriverFlags;  // +0x44 [STRICT engine strand MyServerInterface::SendTo] NETDRIVER_ (ours)
    CNetMgr             *m_pNetMgr;     // +0x48 [STRICT AddDriver] (A,J)
    float               m_Bandwidth;    // +0x4c [STRICT CLocalDriver::CLocalDriver] (A)
};

struct BaseService                  // (A) name; HNETSERVICE points at it
{
    DDWORD              m_Unk_00;
    CBaseDriver         *m_pDriver;     // +0x04 [STRICT SelectService] (A)
};

// RateTracker (LT1: Add() only accumulates; 0xc bytes, total first) (A,J) name.
class RateTracker
{
public:
                        RateTracker();  // ratetracker.cpp (Server.dll 0x1b411) [STRICT CBaseConn::CBaseConn]
    float               GetRate()       {return m_Total / m_Seconds;}  // (A) [STRICT IsClientInTrouble]
    void                Add(float val)  {m_Total += val;}
#ifdef __NETMGR_DRIVER_CALLS__
    void                Update(float timeDelta);    // ratetracker.cpp (Server.dll 0x1b426) (A)
#endif
    float               m_Total;        // +0x00 [STRICT IncRecvCounter, IncSendCounter] (A)
    float               m_Seconds;      // +0x04 [STRICT IsClientInTrouble] (A)
    float               m_CycleTime;    // +0x08 (A)
};

class CBaseConn
{
public:
                        CBaseConn();    // Server.dll 0x1858d (NetMgr.cpp; out of line [STRICT LocalDriver.cpp calls])
                        ~CBaseConn();   // Server.dll 0x185e2
    BOOL                IsInTrouble();  // Server.dll 0x18691 (S); not reconstructed

    RateTracker         m_SendBPS;      // +0x00 [STRICT IncSendCounter] (A)
    RateTracker         m_SendPPS;      // +0x0c [STRICT IncSendCounter] (A)
    RateTracker         m_RecvBPS;      // +0x18 [STRICT IncRecvCounter] (A)
    RateTracker         m_RecvPPS;      // +0x24 [STRICT IncRecvCounter] (A)
    CBaseDriver         *m_pDriver;     // +0x30 [STRICT CNetMgr::Disconnect] (A)
    CGLinkedList<struct CQueuedPacket*> m_SendQueue;   // +0x34 [STRICT IsClientInTrouble] (A m_SendQueue)
    CGLinkedList<struct CQueuedPacket*> m_SentQueue;   // +0x3c [STRICT OnRecvGuaranteedPacket] (ours)
#ifdef __NETMGR_DRIVER_CALLS__
    CGLinkedList<struct LatentPacket*> m_Latent;    // +0x44 [STRICT ~CBaseConn: GDeleteAndRemoveElementsOB] (A)
#else
    CGLinkedList<struct CQueuedPacket*> m_Latent_;  // OURS: TU-context stand-in (same 8 bytes) -- instantiating
                                                    // CGLinkedList<LatentPacket*> here costs Server.dll serverde_impl
                                                    // si_AnyPointsOn* and Client.exe S_Net CMoArray<BYTE>::Insert
                                                    // (declaration-count windows; LOG.md wave 4); only NetMgr.cpp uses it
#endif
    CGLinkedList<struct CQueuedPacket*> m_Unk4CQueue;   // +0x4c [STRICT ~CBaseConn: DeletePacketList] (name ours)
    DDWORD              m_Unk_54;       // +0x54 [STRICT CBaseConn::CBaseConn = 0] (A m_Unknown64)
    DDWORD              m_Unk_58;       // +0x58 [STRICT CBaseConn::CBaseConn = 0] (A m_Unknown68)
    DDWORD              m_Unk_5C;       // +0x5c [STRICT CNetMgr::NewConnectionNotify = 0] (A m_Unknown6C)
    DDWORD              m_ConnFlags;    // +0x60 [STRICT NetDebugOut2] CONNFLAG_ (A,J)
    DDWORD              m_OutgoingFrame;    // +0x64 [STRICT ~CBaseConn "total sent"] (A)
    DDWORD              m_nResent;      // +0x68 [STRICT ~CBaseConn "resent"] (A)
    DDWORD              m_AckFrame;     // +0x6c [STRICT OnRecvGuaranteedPacket] (ours)
    DDWORD              m_HighestFrame; // +0x70 [STRICT CNetMgr::NewConnectionNotify] (A)
    float               m_RecvWait;     // +0x74 [STRICT CNetMgr::NewConnectionNotify] (A)
    float               m_SendWait;     // +0x78 [STRICT CNetMgr::NewConnectionNotify] (A)
    DDWORD              m_nPacketsReceived; // +0x7c [STRICT CNetMgr::HandleReceivedPacket] (A)
    DDWORD              m_Unk_080;
    float               m_AckTimer;     // +0x84 [STRICT CNetMgr::NewConnectionNotify] (A)
    float               m_AckWait;      // +0x88 [STRICT CBaseConn::IsInTrouble] (A)
    float               m_Ping;         // +0x8c [STRICT CServerMgr::GetPlayerInfo] (ours; Jupiter GetPing())
    Counter             m_PingCounter;  // +0x90 [STRICT CBaseConn::CBaseConn: Counter(0); BuildAckPacket] (A)
    float               m_PingTimer;    // +0x98 [STRICT CNetMgr::NewConnectionNotify] (A)
    D_WORD              m_PingID;       // +0x9c [STRICT BuildAckPacket] (A)
    D_WORD              m_Unk_09E;      // sizeof 0xa0 [STRICT CLocalDriver::DoConnection new]
};

#define CONNFLAG_LOCAL          (1<<0)          // [STRICT NetDebugOut2] (A,J)
#define CONNFLAG_CRC            (1<<1)          // [STRICT CNetMgr::GetPacket: 6-byte header] (A)
#define CONNFLAG_FORCEDISCONNECT (1<<2)         // [STRICT CNetMgr::Update] (A)
#define DISCONNECTREASON_FORCED 2               // [STRICT CNetMgr::Update] (A)
#define DISCONNECTREASON_DEAD   3               // [STRICT CNetMgr::Update] (A)

// CQueuedPacket (S) name: a guaranteed packet waiting for its ack (CGLLNode first).
struct CQueuedPacket : public CGLLNode
{
    BYTE                *m_pData;       // +0x08 [STRICT DeletePacketList] (ours)
    int                 m_nBytes;       // +0x0c [STRICT DeletePacketList, AddPacketToFreeList] (ours)
    DDWORD              m_Unk_10;       // +0x10 [STRICT AddPacketToFreeList = 0] (data length: ResendConnQueues)
    DDWORD              m_Unk_14;
    DDWORD              m_FrameCode;    // +0x18 [STRICT SortPacketIntoList, FindFrameInList] (ours)
    DDWORD              m_Unk_1C;       // +0x1c; sizeof 0x20 [STRICT GetFreeQueuedPacket: new 0x20, = 0]
};
#ifdef __NETMGR_DRIVER_CALLS__
// (S) name: a packet held back by the latency simulation; 0x68 bytes [STRICT CNetMgr::CNetMgr sb_Init(bank,
// 0x68, 0x20)]; the CPacket at +0xc [STRICT ObjectBank<LatentPacket>::Allocate / ~LatentPacket].
struct LatentPacket : public CGLLNode       // (A) [STRICT CBaseConn::m_Latent list node at +0]
{
    float               m_SendTimeCounter;  // +0x08 [STRICT LagOrSend = 0.0f] (A)
    CPacket             m_Packet;       // +0x0c
};
#else
struct LatentPacket { BYTE m_Data[0x68]; };    // OURS: TU-context stand-in (same size), see m_Latent above
#endif

#define NETMGR_GETTINGPACKETS   1               // [STRICT StartGettingPackets] (A,J)
#define NETDRIVER_TCPIP         (1<<0)          // CBaseDriver::m_DriverFlags (engine strand; name ours)

class CNetMgr
{
public:
                CNetMgr();                                          // 0x186d2 (S) [STRICT CServerMgr ctor calls it]
                ~CNetMgr();                                         // 0x1872a [STRICT]
    BOOL        Init(char *pPlayerName);                            // 0x18769 [STRICT] (S)
    void        Term();                                             // 0x187c1 [STRICT] (S)
    DRESULT     InitDrivers();                                      // 0x187ea [STRICT] (S)
    void        TermDrivers();                                      // 0x1880e [STRICT] (S)
    DRESULT     GetServiceList(NetService* &pListHead);             // 0x18831 [STRICT] (S)
    DRESULT     FreeServiceList(NetService *pListHead);             // 0x1885d [STRICT] (S)
    DRESULT     SelectService(HNETSERVICE hService);                // 0x1887f [STRICT] (S)
    DRESULT     GetSessionName(char *pName, DDWORD bufLen);         // 0x188d8 [STRICT] (S)
    DRESULT     SetSessionName(const char *pName);                  // 0x188fd [STRICT] (S)
    DRESULT     GetLocalIpAddress(char *pAddress, DDWORD bufLen, unsigned short &hostPort);  // 0x18918 [STRICT] (S)
    CBaseDriver* AddDriver(char *pInfo);                            // 0x18db8 [STRICT] (S)
#ifdef __CLIENTDE_IMPL_CPP__    // OURS: TU-context guard -- declared only for clientde_impl.cpp (the caller); these three
                                //   member declarations cost the declaration-count windows of NetMgr.cpp, S_Net.cpp,
                                //   s_client.cpp, serverde_impl.cpp, game_serialize.cpp and shellnet.cpp otherwise
    CBaseDriver* GetDriver(char *pDriverName);                      // Client.exe 0x415d0 (S) [clientde_impl ci_IsLobbyLaunched]
    DRESULT     GetSessionList(NetSession* &pListHead, char *pInfo);   // Client.exe 0x3ee20 (S) [clientde_impl ci_GetSessionList]
    DRESULT     FreeSessionList(NetSession *pListHead);             // Client.exe 0x3ee50 (S) [clientde_impl ci_FreeSessionList]
#endif
#ifdef __SERVERMGR_LOCAL_DRIVER_API__ // OURS: local-driver API view used by CServerMgr::TransferNetDriver.
    void        SetMainDriver(CBaseDriver *pDriver) { m_pMainDriver = pDriver; }
#endif
    void        RemoveDriver(CBaseDriver *pDriver);                 // 0x18e50 [STRICT] (S)
    void        Disconnect(CBaseConn *id, int reason);              // 0x18ea6 [STRICT] (S)
#ifdef __NETMGR_DRIVER_CALLS__  // OURS: TU-context guard -- declared only for the driver TUs that call them
                                // (LocalDriver.cpp): two more member declarations here cost Server.dll
                                // serverde_impl si_AnyPointsOn* or Client.exe S_Net CMoArray<BYTE>::Insert
                                // (declaration-count windows; recon/engine/LOG.md wave 4)
    BOOL        NewConnectionNotify(CBaseConn *id);                 // 0x1921e (S) [STRICT CLocalDriver::Update test eax]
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
#if defined(__NETMGR_SESSION_API__) && defined(DE_CLIENT_COMPILE)
    CBaseDriver* GetDriver(char *pDriverName);
    DRESULT     GetSessionList(NetSession* &pListHead, char *pInfo);
    DRESULT     FreeSessionList(NetSession *pListHead);
#endif
    void        StartGettingPackets();                              // 0x18f2f [STRICT] (S)
    BOOL        SendPacket(CPacket *pPacket, CBaseConn *idSendTo, DDWORD flags);   // 0x18ed1 (S) (engine strand)
    BOOL        GetPacket(CPacket *pPacket);                        // 0x18f37 (S) (engine strand)
    void        EndGettingPackets();                                // 0x18f33 [STRICT] (S)
    void        IncRecvCounter(CBaseConn *id, DDWORD packetLen);    // 0x191a6 [STRICT] (S)
    void        IncSendCounter(CBaseConn *id, DDWORD packetLen);    // 0x191d5 [STRICT] (S)
    void        OnRecvGuaranteedPacket(CBaseConn *id);              // 0x19202 [STRICT] (S)
    BOOL        CheckGuaranteedInternal(CBaseConn *id, CPacket *pPacket);  // 0x19d74 [STRICT] (S)
    void        AddQueueToFreeList(CGLinkedList<CQueuedPacket*> &list, DDWORD frame);   // 0x19d79 [STRICT] (S)
    void        SortPacketIntoList(CGLinkedList<CQueuedPacket*> &list, CQueuedPacket *pPacket);  // 0x19dbf (S)
    void        AddPacketToFreeList(CQueuedPacket *pPacket);        // 0x19e17 (S)
    CQueuedPacket* FindFrameInList(CGLinkedList<CQueuedPacket*> &list, DDWORD frame);  // 0x19e7c (S)
    void        DeletePacketList(CGLinkedList<CQueuedPacket*> &list);  // 0x19f1d (S)
    void        SetAppGuid(DGUID *pAppGuid);                        // 0x19fe8 [STRICT] (S)
#ifdef __CLIENTSHELL_METHODS__  // OURS: TU-context guard (ClientShell.cpp, ClientMgr.cpp)
    DGUID*      GetAppGuid()        {return &m_guidApp;}            // (S) inline [ClientShell.cpp CreateServerMgr: inline budget]
    CBaseDriver* GetDriver(char *pName);                            // Client.exe 0x415d0 (S) [ClientMgr.cpp StartShell]
#endif
    void        NetDebugOut(int debugLevel, char *pMsg, ...);       // 0x1a017 [STRICT] (S)
    void        NetDebugOut2(CBaseConn *pConn, int debugLevel, char *pMsg, ...);  // 0x1a06b (S)

    DDWORD          m_Flags;            // +0x00 [STRICT StartGettingPackets] NETMGR_ (A,J)
    ObjectBank<LatentPacket> m_LatentPacketBank;    // +0x04 [STRICT Init: SetCacheSize(256); ~CNetMgr] (A) (0x20 with NullCS)
    CMoArray<CBaseConn*> m_Connections; // +0x24 [STRICT ~CNetMgr] (A,J)
    CMoArray<CBaseDriver*> m_Drivers;   // +0x30 [STRICT] (A,J,W)
    char            m_PlayerName[100];  // +0x3c [STRICT Init] (A)
    CNetHandler     *m_pHandler;        // +0xa0 [STRICT Term; CServerMgr::Init stores 'this'] (J)
    CGLinkedList<CQueuedPacket*> m_FreeQueuedPackets;   // +0xa4 [STRICT ~CNetMgr, Term] (ours; CQueuedPacket (S))
    char            *m_pCurPrefix;      // +0xac [STRICT Init, NetDebugOut] (A)
    float           m_FrameTime;        // +0xb0 [STRICT CNetMgr::CNetMgr = 0.0f] (A)
    DDWORD          m_nGPacketBytes;    // +0xb4 [STRICT Init, Term] (A) (LT1 meaning: queued bytes?)
    DDWORD          m_nDroppedPackets;  // +0xb8 [STRICT Init] (A)
    float           m_fLastTime;        // +0xbc [STRICT Init] (A)
    DGUID           m_guidApp;          // +0xc0 [STRICT SetAppGuid] (A) (W: m_AppGuid)
    CBaseDriver     *m_pMainDriver;     // +0xd0 [STRICT] (A,J,W)
};
LT1_CHECKSIZE(CNetMgr, 0xd4)

// Other TUs.
CBaseDriver*    ld_CreateDriver();          // LocalDriver.cpp 0x13048 (A) name
CBaseDriver*    tcp_CreateDriver();         // tcpdriver.cpp 0x2b548 (ours; AVP2 udp_CreateDriver)
CBaseDriver*    dp2_CreateDriver();         // DPlayDriver2.cpp 0x8e5c (ours)
float           time_GetTime();             // 0x2b85e (S) name
extern int      g_TransportDebug;           // Server.dll 0x4ee90 (A,J) name
extern Counter  g_NMTimeCounter;            // Server.dll 0x4f0a0 (J) name
extern char     g_EmptyString[];            // Server.dll 0x4e924 (W) name
extern int      g_bLocalDebug;              // Server.dll 0x4ee88 (A,J) name

#endif  // __NETMGR_LT1_H__
