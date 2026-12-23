// Reconstructed source, not original Monolith source.
// DirectPlay driver for sessions, providers and connections.
// The original path is C:\proj\DE\NewNet\DPlayDriver2.cpp. Internal names are OURS.
#ifndef REGION4_DPLAY_LAYOUT
#define REGION4_DPLAY_LAYOUT
#define __NETMGR_DRIVER_CALLS__
#define __NETMGR_POLYMORPHIC_SERVICE__ // OURS: driver service objects have a virtual destructor.
#include "netmgr.h"
#include <dplay.h>
#include <dplobby.h>
#include <string.h>
#include <new>

// The DirectPlay service providers, with the values of DPSPGUID_* in dplay.h but in another order. Both programs have them in
// the data of this file (Server.dll 0x47800, Client.exe 0x87230). Only the TCP/IP one is used.
// Names are OURS. The data does not show whether these were four variables or one array.
static GUID g_IPXProviderGuid = { 0x685bc400, 0x9d2c, 0x11cf, { 0xa9, 0xcd, 0x00, 0xaa, 0x00, 0x68, 0x86, 0xe3 } };
static GUID g_TCPIPProviderGuid = { 0x36e95ee0, 0x8577, 0x11cf, { 0x96, 0x0c, 0x00, 0x80, 0xc7, 0x53, 0x4e, 0x82 } };
static GUID g_ModemProviderGuid = { 0x44eaa760, 0xcb68, 0x11cf, { 0x9c, 0x4e, 0x00, 0xa0, 0xc9, 0x05, 0x42, 0x5e } };
static GUID g_SerialProviderGuid = { 0x0f1d6860, 0x88d9, 0x11cf, { 0x9c, 0x4e, 0x00, 0xa0, 0xc9, 0x05, 0x42, 0x5e } };

class CDPlayDriver2;
class OursDPlayConn : public CBaseConn {
public:
    DPID m_PlayerID;
};
// Provider layout: 128-byte name at +0x08, GUID at +0x88.
// Shared service vtable: Server.dll 0x10042420.
class OursDPlayService : public BaseService {
public:
    OursDPlayService() { ClearName(); }
    // The destructor clears the name before BaseService teardown (Client.exe 0x1f700, Server.dll 0x95ee).
    virtual ~OursDPlayService() { ClearName(); }
    void ClearName() { m_Name[0] = 0; }                // OURS: name of the accessor
    char m_Name[MAX_NETSERVICENAME_LEN];
    GUID m_ProviderGuid;
    GUID *GetProviderGuid() { return &m_ProviderGuid; } // OURS: name of the accessor
    BOOL Set(GUID *, char *, CDPlayDriver2 *);
    BOOL GetPublic(NetService *);
    BOOL IsTCP();
};
// NetSession has a description extension and a buffered extension.
// The extension names are OURS.
class OursDPlaySession : public NetSession {
public:
    OursDPlaySession(CDPlayDriver2 *owner=0);
    virtual ~OursDPlaySession() {}
    CDPlayDriver2 *m_pDriver;
    DPSESSIONDESC2 m_Description;
    DPSESSIONDESC2 *GetDesc() { return &m_Description; }
    BOOL SetDesc(DPSESSIONDESC2 *);
    char *GetName() { return m_Description.lpszSessionNameA; }
    BOOL RefreshName(char *);
    BOOL RefreshNames(OursDPlaySession *);
    void ReleaseNames();
    BOOL GetPublic(NetSession *);
};
class OursBufferedDPlaySession : public OursDPlaySession {
public:
    OursBufferedDPlaySession();
    OursBufferedDPlaySession(CDPlayDriver2 *owner);
    virtual ~OursBufferedDPlaySession();
    void Reset();
    // OURS: opaque four-byte elements. Original element type unknown.
    CMoArray<DWORD> ours_buffer10f0;
};
class CDPlayDriver2 : public CBaseDriver {
public:
    CDPlayDriver2();
    virtual ~CDPlayDriver2();
    virtual DRESULT Init();
    virtual void Term();
    virtual void Update();
    virtual DRESULT GetServiceList(NetService *&);
    virtual DRESULT SelectService(BaseService *);
    virtual DRESULT GetSessionList(NetSession *&, char *);
    virtual DRESULT HostSession(NetHost *);
    virtual DRESULT JoinSession(NetSession *);
    virtual DRESULT SetSessionName(const char *);
    virtual DRESULT GetSessionName(char *, DDWORD);
    virtual BOOL IsLobbyLaunched();
    virtual DRESULT GetLobbyLaunchInfo(void **);
    virtual DRESULT HostLobbyLaunchSession(NetHost *);
    virtual DRESULT JoinLobbyLaunchSession();
    virtual DRESULT ConnectTCP(char *);
    virtual void Disconnect(CBaseConn *, int);
    virtual DRESULT SendPacket(void *, DDWORD, DDWORD, CBaseConn *);
    virtual BOOL GetPacket(CPacket *);
    // Nonvirtual helper names are OURS.
    void ClearServices();
    void ClearConnections();
    OursDPlayConn *FindConnection(DPID, unsigned long *);
    BOOL IsHost() { return m_bHostMode; }              // OURS: name of the accessor
    BOOL ReceiveHost(CPacket *);
    BOOL ReceiveClient(CPacket *);
    BOOL AddServerPlayerConnection();
    OursDPlayService *AddService(GUID *, char *);
    OursBufferedDPlaySession *AddSession(DPSESSIONDESC2 *);
    DWORD EnumerateProviders();
    BOOL HasProvider(OursDPlayService *);
    void SaveProviderGuid(GUID *);
    DWORD EnumerateSessions();
    DRESULT InitializeAddress(void *, DWORD);
    void InitializeFields();
    CMoArray<OursDPlaySession *> m_Sessions;
    OursBufferedDPlaySession m_CurrentSession;
    DWORD m_bSessionEstablished; // OURS: set after opening the session, before player setup.
    CMoArray<OursDPlayService *> m_Services;
    CMoArray<OursDPlayConn *> m_aConns;
    LPDIRECTPLAY m_pDirectPlay;
    LPDIRECTPLAY2 m_pDirectPlay2;
    LPDIRECTPLAY3A m_pDirectPlay3;
    LPDIRECTPLAYLOBBYA m_pLobby;
    LPDIRECTPLAYLOBBY3A m_pLobby3;
    LPDPLCONNECTION m_pLobbySettings;
    GUID m_ApplicationGuid, m_ProviderGuid;
    OursDPlayService *m_pSelectedService;
    BOOL m_bHostMode;
    DPID m_LocalPlayerID, m_ServerPlayerID;
};
typedef char OursDPlayConn_a4[(sizeof(OursDPlayConn)==0xa4)?1:-1];
typedef char OursDPlayService_98[(sizeof(OursDPlayService)==0x98)?1:-1];
typedef char OursDPlaySession_10f0[(sizeof(OursDPlaySession)==0x10f0)?1:-1];
typedef char OursBufferedDPlaySession_10fc[(sizeof(OursBufferedDPlaySession)==0x10fc)?1:-1];
typedef char CDPlayDriver2_11bc[(sizeof(CDPlayDriver2)==0x11bc)?1:-1];
#endif


// Shogo Linux symbols corroborate the CBaseDriver interface.

// Client.exe 0x1ea80. The factory name dp2_CreateDriver is OURS.
CBaseDriver *dp2_CreateDriver()
{
    return new CDPlayDriver2;
}

inline void CBaseDriver::LocalConnect(CBaseDriver *pDriver)
{
}

inline DRESULT CBaseDriver::GetServiceList(NetService *&pListHead)
{
    return DE_ERROR;
}

inline DRESULT CBaseDriver::SelectService(BaseService *pService)
{
    return DE_ERROR;
}

inline DRESULT CBaseDriver::GetSessionList(NetSession *&pListHead, char *pInfo)
{
    return DE_ERROR;
}

inline DRESULT CBaseDriver::StartQuery(char *pInfo)
{
    return DE_ERROR;
}

inline DRESULT CBaseDriver::UpdateQuery()
{
    return DE_ERROR;
}

inline DRESULT CBaseDriver::GetQueryResults(NetSession *&pListHead)
{
    return DE_ERROR;
}

inline DRESULT CBaseDriver::EndQuery()
{
    return DE_ERROR;
}

inline DRESULT CBaseDriver::HostSession(NetHost *pHostInfo)
{
    return DE_ERROR;
}

inline DRESULT CBaseDriver::JoinSession(NetSession *pSession)
{
    return DE_ERROR;
}

inline DRESULT CBaseDriver::SetSessionName(const char *pName)
{
    return DE_ERROR;
}

inline DRESULT CBaseDriver::GetSessionName(char *pName, DDWORD maxLen)
{
    return DE_ERROR;
}

inline BOOL CBaseDriver::IsLobbyLaunched()
{
    return FALSE;
}

inline DRESULT CBaseDriver::GetLobbyLaunchInfo(void **ppInfo)
{
    return DE_OK;
}

inline DRESULT CBaseDriver::HostLobbyLaunchSession(NetHost *pHostInfo)
{
    return DE_ERROR;
}

inline DRESULT CBaseDriver::JoinLobbyLaunchSession()
{
    return DE_OK;
}

inline DRESULT CBaseDriver::GetLocalIpAddress(char *sAddress, DDWORD dwBufferSize, unsigned short &hostPort)
{
    return DE_OK;
}

inline DRESULT CBaseDriver::ConnectTCP(char *pAddress)
{
    return DE_OK;
}

inline DRESULT CBaseDriver::SendTcpIp(const void *pData, DDWORD len, const char *sAddr, DDWORD port)
{
    return DE_ERROR;
}





#include "de_memory.h"
#include <string.h>

inline CBaseDriver::CBaseDriver()
{
    m_RecvTimeout = 120.0f;
    m_DriverFlags = 0;
}

inline CBaseDriver::~CBaseDriver()
{
}
inline OursDPlaySession::OursDPlaySession(CDPlayDriver2 *owner)
    : NetSession()
{
    m_pDriver = owner;
    // Reset clears the embedded descriptor. SetDesc fills enumerated records.
}

inline OursBufferedDPlaySession::OursBufferedDPlaySession()
{
}

// Server.dll 0x987c. Enumerated snapshots receive their owner at construction.
inline OursBufferedDPlaySession::OursBufferedDPlaySession(CDPlayDriver2 *owner)
    : OursDPlaySession(owner)
{
    Reset();
}

// Client.exe 0x1ecf0. Frees copied strings before releasing the buffer.
inline OursBufferedDPlaySession::~OursBufferedDPlaySession()
{
    ReleaseNames();
}

inline CDPlayDriver2::CDPlayDriver2()
    : CBaseDriver(),
      m_Sessions(),
      m_CurrentSession(),
      m_Services(),
      m_aConns()
{
    InitializeFields();
}

// Client.exe 0x1ed50.
inline CDPlayDriver2::~CDPlayDriver2()
{
    Term();
}

// OURS helper name. Server.dll 0x8ff3; inlined into the Client.exe factory at 0x1ea80.
inline void CDPlayDriver2::InitializeFields()
{
    m_pDirectPlay=0;
    m_pDirectPlay2=0;
    m_pDirectPlay3=0;
    m_pLobby=0;
    m_pLobby3=0;
    m_pSelectedService=0;
    m_bSessionEstablished=0;
    m_CurrentSession.Reset();
    m_pLobbySettings=0;
    m_bHostMode=FALSE;
    strcpy(m_Name, "dplay2");
    memset(&m_ProviderGuid, 0, sizeof(m_ProviderGuid));
}


// Client.exe 0x1ee00. Clears the description and releases the buffer.
inline void OursBufferedDPlaySession::Reset()
{
    memset(&m_Description, 0, sizeof(m_Description));
    ours_buffer10f0.Term();
}

// Client.exe 0x1ee40. Allocates string length plus eight bytes and copies
// without checking whether allocation succeeded.
BOOL OursDPlaySession::SetDesc(DPSESSIONDESC2 *pSource)
{
    if (!pSource)
        return FALSE;

    memcpy(&m_Description, pSource, sizeof(m_Description));
    m_Description.dwSize = sizeof(m_Description);
    m_Description.lpszSessionNameA = 0;
    m_Description.lpszPasswordA = 0;

    // Copy nonempty strings with eight bytes of allocation overhead (Shogo debug 0x16587).
    if (pSource->lpszSessionNameA && strlen(pSource->lpszSessionNameA) > 0) {
        m_Description.lpszSessionNameA = new char[strlen(pSource->lpszSessionNameA) + 8];
        strcpy(m_Description.lpszSessionNameA, pSource->lpszSessionNameA);
    }

    if (pSource->lpszPasswordA && strlen(pSource->lpszPasswordA) > 0) {
        m_Description.lpszPasswordA = new char[strlen(pSource->lpszPasswordA) + 8];
        strcpy(m_Description.lpszPasswordA, pSource->lpszPasswordA);
    }

    return TRUE;
}

// Client.exe 0x1ef30, Server.dll 0x9130. Copies the name and password after ReleaseNames.
BOOL OursDPlaySession::RefreshNames(OursDPlaySession *pSource)
{
    ReleaseNames();

    const char *sourceName = pSource->m_Description.lpszSessionNameA;
    if (sourceName) {
        m_Description.lpszSessionNameA = new char[(unsigned long)strlen(sourceName) + 1];
        strcpy(m_Description.lpszSessionNameA, sourceName);
    }

    sourceName = pSource->m_Description.lpszPasswordA;
    if (sourceName) {
        m_Description.lpszPasswordA = new char[(unsigned long)strlen(sourceName) + 1];
        strcpy(m_Description.lpszPasswordA, sourceName);
    }

    return TRUE;
}

// Client.exe 0x1efe0. Clears dwSize even when both strings are absent.
void OursDPlaySession::ReleaseNames()
{
    if (m_Description.lpszSessionNameA) {
        delete [] m_Description.lpszSessionNameA;
        m_Description.lpszSessionNameA = 0;
    }
    if (m_Description.lpszPasswordA) {
        delete [] m_Description.lpszPasswordA;
        m_Description.lpszPasswordA = 0;
    }
    m_Description.dwSize = 0;
}

// Client.exe 0x1f030. Copies the descriptor to a public NetSession.
BOOL OursDPlaySession::GetPublic(NetSession *pOutput)
{
    if (!pOutput)
        return FALSE;

    // Clear sets defaults for fields absent from DirectPlay, including the host port.
    pOutput->Clear();
    pOutput->m_dwMaxPlayers = m_Description.dwMaxPlayers;
    pOutput->m_dwCurPlayers = m_Description.dwCurrentPlayers;

    memcpy(&pOutput->m_guidApp, &m_Description.guidApplication, sizeof(GUID));
    memcpy(&pOutput->m_guidInst, &m_Description.guidInstance, sizeof(GUID));

    if (m_Description.lpszSessionNameA) {
        strncpy(pOutput->m_sName, m_Description.lpszSessionNameA, MAX_NETSESSIONNAME_LEN - 1);
        pOutput->m_sName[MAX_NETSESSIONNAME_LEN - 1] = 0;
    }
    if (m_Description.lpszPasswordA) {
        strncpy(pOutput->m_sPassword, m_Description.lpszPasswordA, sizeof(pOutput->m_sPassword) - 1);
        pOutput->m_sPassword[sizeof(pOutput->m_sPassword) - 1] = 0;
    }

    return TRUE;
}

// Client.exe 0x1f110. Null leaves the old name intact. Empty names still allocate eight bytes.
BOOL OursDPlaySession::RefreshName(char *pName)
{
    if (!pName)
        return FALSE;

    if (m_Description.lpszSessionNameA) {
        delete [] m_Description.lpszSessionNameA;
        m_Description.lpszSessionNameA = 0;
    }

    m_Description.lpszSessionNameA = new char[(unsigned long)strlen(pName) + 8];
    strcpy(m_Description.lpszSessionNameA, pName);
    return TRUE;
}

// Client.exe 0x1f190, Server.dll 0x92cd. Both GUID and name are required.
BOOL OursDPlayService::Set(GUID *guid, char *name, CDPlayDriver2 *owner)
{
    if (guid == 0)
        return FALSE;
    if (name == 0)
        return FALSE;
    memcpy(&m_ProviderGuid, guid, sizeof(GUID));
    strcpy(m_Name, name);
    m_pDriver = owner;
    return TRUE;
}

// Client.exe 0x1f210. Copies the internal provider to a public NetService.
BOOL OursDPlayService::GetPublic(NetService *out)
{
    if (out == 0)
        return FALSE;
    memset(out, 0, sizeof(NetService));
    out->m_handle = (HNETSERVICE)this;
    memcpy(&out->m_guidService, &m_ProviderGuid, sizeof(GUID));
    strcpy(out->m_sName, m_Name);
    return TRUE;
}

// Client.exe 0x1f280.
BOOL OursDPlayService::IsTCP()
{
    if (memcmp(&m_ProviderGuid, &g_TCPIPProviderGuid, sizeof(GUID)) == 0)
        return TRUE;
    return FALSE;
}

static BOOL FAR PASCAL EnumServiceProvidersCallback(
    LPGUID providerGuid,
    LPSTR providerName,
    DWORD majorVersion,
    DWORD minorVersion,
    LPVOID context);
static BOOL FAR PASCAL EnumSessionsCallback(
    LPCDPSESSIONDESC2 descriptor,
    LPDWORD timeout,
    DWORD flags,
    LPVOID context);

// Client.exe 0x1f2a0.
DRESULT CDPlayDriver2::Init()
{
    if (!m_pNetMgr)
        return DE_OK;

    memcpy(&m_ApplicationGuid, &m_pNetMgr->m_guidApp, sizeof(GUID));
    m_bSessionEstablished = 0;
    m_CurrentSession.Reset();
    return DE_ERROR;
}

// Client.exe 0x1f320.
void CDPlayDriver2::Term()
{
    ClearConnections();

    // Shogo debug 0x16ab2 calls DeleteAndClearArray for the session array.
    DeleteAndClearArray(m_Sessions);

    if (m_pSelectedService) {
        delete m_pSelectedService;
        m_pSelectedService = 0;
    }
    ClearServices();

    if (m_pLobbySettings) {
        BYTE *pSettings = (BYTE*)m_pLobbySettings;
        delete [] pSettings;
        m_pLobbySettings = 0;
    }

    if (m_pLobby) {
        m_pLobby->Release();
        m_pLobby = 0;
    }
    if (m_pLobby3) {
        m_pLobby3->Release();
        m_pLobby3 = 0;
    }
    if (m_pDirectPlay) {
        m_pDirectPlay->Release();
        m_pDirectPlay = 0;
    }
    if (m_pDirectPlay2) {
        m_pDirectPlay2->Release();
        m_pDirectPlay2 = 0;
    }
    if (m_pDirectPlay3) {
        m_pDirectPlay3->Close();
        m_pDirectPlay3->Release();
        m_pDirectPlay3 = 0;
    }
}

// Client.exe 0x1f420.
void CDPlayDriver2::ClearServices()
{
    DWORD i;
    for (i = 0; i < m_Services.GetSize(); ++i)
    {
        OursDPlayService *pService = m_Services[i];
        if (pService)
            delete pService;
    }
    m_Services.Term();
}

// Client.exe 0x1f490. Enumeration can fail after callbacks have appended providers.
DWORD CDPlayDriver2::EnumerateProviders()
{
    ClearServices();
    HRESULT result = DirectPlayEnumerateA(EnumServiceProvidersCallback, this);
    if (result != DP_OK)
        return 0;
    return m_Services.GetSize();
}

// DirectPlayEnumerateA callback at Client 0x1f4c0. OURS: callback name.
static BOOL FAR PASCAL EnumServiceProvidersCallback(
    LPGUID providerGuid,
    LPSTR providerName,
    DWORD majorVersion,
    DWORD minorVersion,
    LPVOID context)
{
    (void)majorVersion;
    (void)minorVersion;
    if (context == 0)
        return FALSE;
    if (strstr(providerName, "TCP") != 0)
        return TRUE;

    IDirectPlay *probe = 0;
    if (DirectPlayCreate(providerGuid, &probe, 0) != DP_OK)
        return TRUE;
    if (probe == 0)
        return TRUE;
    probe->Release();

    CDPlayDriver2 *driver = (CDPlayDriver2 *)context;
    OursDPlayService *service = driver->AddService(providerGuid, providerName);
    if (service == 0)
        return FALSE;
    if (service->IsTCP())
        driver->SaveProviderGuid(&service->m_ProviderGuid);
    return TRUE;
}

// OURS helper name (Client.exe 0x1f550).
void CDPlayDriver2::SaveProviderGuid(GUID *guid)
{
    if (!guid)
        return;

    memcpy(&m_ProviderGuid, guid, sizeof(GUID));
}

// Client.exe 0x1f580. The result of appending the provider is ignored.
OursDPlayService *CDPlayDriver2::AddService(GUID *guid, char *name)
{
    if (guid == 0)
        return 0;
    if (name == 0)
        return 0;

    OursDPlayService *service = new OursDPlayService;
    if (!service->Set(guid, name, this))
    {
        delete service;
        return 0;
    }
    m_Services.Add(service);
    return service;
}

// Client.exe 0x1f750. Returns success even with an empty provider list.
DRESULT CDPlayDriver2::GetServiceList(NetService *&head)
{
    EnumerateProviders();
    head = 0;
    DWORD count = m_Services.GetSize();
    for (DWORD i = 0; i < count; ++i)
    {
        OursDPlayService *service = m_Services[i];
        NetService *out = new NetService;
        if (out != 0 && service != 0)
        {
            service->GetPublic(out);
            out->m_pNext = head;
            head = out;
        }
    }
    return DE_OK;
}

// OURS helper name (Server.dll 0x969d, Client.exe 0x1f7c0). Tests pointer identity.
BOOL CDPlayDriver2::HasProvider(OursDPlayService *service)
{
    if (service == 0)
        return FALSE;
    DWORD count = m_Services.GetSize();
    for (DWORD i = 0; i < count; ++i)
    {
        if (m_Services[i] != 0 && m_Services[i] == service)
            return TRUE;
    }
    return FALSE;
}


// Opens DirectPlay for a registered provider and discards the other providers
// (Client 0x1f810, Shogo debug 0x16fe7).
DRESULT CDPlayDriver2::SelectService(BaseService *pBaseService)
{
    if (pBaseService == 0)
        return DE_ERROR;
    OursDPlayService *service = (OursDPlayService *)pBaseService;
    if (!HasProvider(service))
        return DE_ERROR;
    ASSERT(pBaseService->m_pDriver == this);
    if (pBaseService->m_pDriver != this)
        return DE_ERROR;
    GUID *guid = service->GetProviderGuid();
    if (guid == 0)
        return DE_ERROR;
    HRESULT result = DirectPlayCreate(guid, &m_pDirectPlay, 0);
    if (result != DP_OK)
        return DE_ERROR;
    if (m_pDirectPlay == 0)
        return DE_ERROR;
    result = m_pDirectPlay->QueryInterface(
        IID_IDirectPlay3A, (void **)&m_pDirectPlay3);
    if (result != DP_OK)
        return DE_ERROR;
    if (m_pDirectPlay3 != 0)
    {
        for (DWORD i = 0; i < m_Services.GetSize(); ++i)
        {
            OursDPlayService *element = m_Services[i];
            if (element != 0 && element != service)
                delete element;
        }
        m_Services.Term();
        m_pSelectedService = service;
        return DE_OK;
    }
    return DE_ERROR;
}

// Client.exe 0x1f900. Requires both DirectPlay3A and a NetMgr before clearing prior sessions.
DWORD CDPlayDriver2::EnumerateSessions()
{
    if (m_pDirectPlay3 == 0)
        return 0;
    if (m_pNetMgr == 0)
        return 0;

    DeleteAndClearArray(m_Sessions);        // Dynarray.h template; native Server out-of-line copy 0xa78e
    DPSESSIONDESC2 filter;
    memset(&filter, 0, sizeof(filter));
    filter.dwSize = sizeof(DPSESSIONDESC2);
    filter.guidApplication = m_ApplicationGuid;
    HRESULT result = m_pDirectPlay3->EnumSessions(
        &filter, 0, EnumSessionsCallback, this, 0);
    if (result != DP_OK)
        return 0;
    return m_Sessions.GetSize();
}

// IDirectPlay::EnumSessions callback at Client 0x1f9e0. OURS: callback name.
static BOOL FAR PASCAL EnumSessionsCallback(
    LPCDPSESSIONDESC2 descriptor,
    LPDWORD timeout,
    DWORD flags,
    LPVOID context)
{
    (void)timeout;
    if (context == 0 || (flags & DPESC_TIMEDOUT) != 0 || descriptor == 0)
        return FALSE;
    ((CDPlayDriver2 *)context)->AddSession((DPSESSIONDESC2 *)descriptor);
    return TRUE;
}

// Client 0x1fa10 allocates an owned descriptor and appends it to the session array.
// Insertion may fail independently of allocation; the helper returns the descriptor.
OursBufferedDPlaySession *CDPlayDriver2::AddSession(DPSESSIONDESC2 *descriptor)
{
    if (descriptor == 0)
        return 0;

    OursDPlaySession *session = new OursBufferedDPlaySession(this);
    if (!session->SetDesc(descriptor))
    {
        delete session;
        return 0;
    }
    m_Sessions.Add(session);
    return (OursBufferedDPlaySession *)session;
}

// Client.exe 0x1fbe0, Server.dll 0x98b8. Releases the temporary array.
// The caller receives the session objects as a linked list.
DRESULT CDPlayDriver2::GetSessionList(NetSession *&head, char *info)
{
    (void)info;
    head = 0;
    EnumerateSessions();
    for (DWORD i = 0; i < m_Sessions.GetSize(); ++i)
    {
        OursDPlaySession *session = m_Sessions[i];
        session->GetPublic(session);
        session->m_pNext = head;
        head = session;
    }
    m_Sessions.Term();
    return DE_OK;
}

// Client.exe 0x1fc40, Server.dll 0x990d. Opens a session and creates the local player.
DRESULT CDPlayDriver2::HostSession(NetHost *host)
{
    if (host == 0)
        RETURN_ERROR_PARAM(1, DPlayDriver2::HostSession, DE_INVALIDPARAMS, " ");
    if (m_pDirectPlay3 == 0 || m_pNetMgr == 0)
        RETURN_ERROR_PARAM(1, DPlayDriver2::HostSession, LT_NOTINITIALIZED, " ");
    if (m_pSelectedService == 0 && m_pLobbySettings == 0)
        RETURN_ERROR_PARAM(1, DPlayDriver2::HostSession, LT_NOTINITIALIZED, " ");

    DPSESSIONDESC2 description;
    memset(&description, 0, sizeof(description));
    description.dwSize = sizeof(DPSESSIONDESC2);
    description.dwMaxPlayers = host->m_dwMaxPlayers + 1;
    description.lpszSessionNameA = host->m_sName;
    description.dwFlags = host->m_dwFlags | (DPSESSION_CLIENTSERVER | DPSESSION_KEEPALIVE);
    memcpy(&description.guidApplication, &m_ApplicationGuid, sizeof(GUID));
    if (host->m_sPassword && host->m_sPassword[0] != 0)
        description.lpszPasswordA = host->m_sPassword;

    if (m_pLobbySettings == 0)
    {
        HRESULT openResult = m_pDirectPlay3->Open(&description, DPOPEN_CREATE);
        if (openResult != DP_OK)
            RETURN_ERROR_PARAM(1, DPlayDriver2::HostSession, LT_ERROR,
                               "IDirectPlay::Open() failed");
    }

    DWORD descriptorSize = 0;
    m_pDirectPlay3->GetSessionDesc(0, &descriptorSize);
    if (descriptorSize == 0)
        RETURN_ERROR_PARAM(1, DPlayDriver2::HostSession, LT_ERROR,
                           "IDirectPlay::GetSessionDesc() failed");
    void *descriptorBytes = ::operator new(descriptorSize);
    if (descriptorBytes == 0)
        RETURN_ERROR_PARAM(1, DPlayDriver2::HostSession, LT_ERROR, "Out of memory");
    HRESULT sessionResult = m_pDirectPlay3->GetSessionDesc(descriptorBytes, &descriptorSize);
    if (sessionResult != DP_OK)
    {
        ::operator delete(descriptorBytes);
        RETURN_ERROR_PARAM(1, DPlayDriver2::HostSession, LT_ERROR,
                           "IDirectPlay::GetSessionDesc() (second call) failed");
    }
    m_bSessionEstablished = m_CurrentSession.SetDesc((DPSESSIONDESC2 *)descriptorBytes);
    ::operator delete(descriptorBytes);
    if (m_bSessionEstablished == 0)
        RETURN_ERROR_PARAM(1, DPlayDriver2::HostSession, LT_ERROR, "AddSession() failed");

    DPNAME playerName;
    memset(&playerName, 0, sizeof(playerName));
    playerName.dwSize = sizeof(playerName);
    playerName.lpszShortNameA = m_pNetMgr->m_PlayerName;
    HRESULT createResult = m_pDirectPlay3->CreatePlayer(
            &m_ServerPlayerID, &playerName, 0, 0, 0, DPPLAYER_SERVERPLAYER);
    if (createResult != DP_OK)
        RETURN_ERROR_PARAM(1, DPlayDriver2::HostSession, LT_ERROR,
                           "IDirectPlay::CreatePlayer() failed");
    m_bHostMode = TRUE;
    m_LocalPlayerID = m_ServerPlayerID;
    return DE_OK;
}

// Client.exe 0x1ffc0.
DRESULT CDPlayDriver2::JoinSession(NetSession *pBaseSession)
{
    HRESULT result;

    if (pBaseSession == 0)
        return DE_ERROR;
    if (m_pDirectPlay3 == 0)
        return DE_ERROR;
    if (m_pNetMgr == 0)
        return DE_ERROR;

    OursDPlaySession *pSession = (OursDPlaySession *)pBaseSession;
    ASSERT(pSession->m_pDriver == this);
    result = m_pDirectPlay3->Open(pSession->GetDesc(), DPOPEN_JOIN);
    if (result != DP_OK)
        return DE_ERROR;

    m_CurrentSession.RefreshNames(pSession);
    m_bSessionEstablished = 1;
    m_bHostMode = FALSE;
    if (!AddServerPlayerConnection())
        return DE_ERROR;

    DPNAME playerName;
    memset(&playerName, 0, sizeof(playerName));
    playerName.dwSize = sizeof(playerName);
    playerName.lpszShortNameA = m_pNetMgr->m_PlayerName;
    result = m_pDirectPlay3->CreatePlayer(
            &m_LocalPlayerID, &playerName, 0, 0, 0, 0);
    if (result != DP_OK)
        return DE_ERROR;
    return DE_OK;
}

// Client.exe 0x200c0, Server.dll 0x9c56.
DRESULT CDPlayDriver2::SetSessionName(const char *name)
{
    if (name == 0)
        return DE_ERROR;
    if (m_bSessionEstablished == 0)
        return DE_ERROR;
    if (m_pDirectPlay3 == 0)
        return DE_ERROR;
    if (!IsHost())
        return DE_ERROR;
    if (!m_CurrentSession.RefreshName((char *)name))
        return DE_ERROR;
    HRESULT result = m_pDirectPlay3->SetSessionDesc(
        m_CurrentSession.GetDesc(), 0);
    if (result != DP_OK)
        return DE_ERROR;
    return DE_OK;
}

// Client.exe 0x20150, Server.dll 0x9cb1. The buffer must include the NUL.
// The stored name is assumed to exist, as in Shogo debug 0x179c7.
DRESULT CDPlayDriver2::GetSessionName(char *out, DDWORD maxLen)
{
    if (out == 0)
        return DE_ERROR;
    if (m_bSessionEstablished == 0)
        return DE_ERROR;
    if (m_pDirectPlay3 == 0)
        return DE_ERROR;
    if (maxLen == 0)
        return DE_ERROR;
    if ((unsigned long)strlen(m_CurrentSession.GetName()) >= maxLen)
        return DE_ERROR;
    strcpy(out, m_CurrentSession.GetName());
    return DE_OK;
}





// Original signatures of the private helpers are uncertain.

#include "debug_output.h"

// Client.exe 0x201f0, Server.dll 0x9d00, vtable slot 24.
// The third parameter is unused.
DRESULT CDPlayDriver2::SendPacket(void *pData,
                                  DDWORD dataLen,
                                  DDWORD flags,
                                  CBaseConn *pConn)
{
    if(!m_pDirectPlay3)
        return FALSE;
    OursDPlayConn *pDPlayConn = (OursDPlayConn *)pConn;
    if(!pDPlayConn)
        return FALSE;
    HRESULT sendResult = m_pDirectPlay3->Send(m_LocalPlayerID,
                                       pDPlayConn->m_PlayerID,
                                       0,
                                       pData,
                                       dataLen);
    return sendResult == DP_OK;
}

// Client.exe 0x20240, Server.dll 0x9d40, vtable slot 25.
BOOL CDPlayDriver2::GetPacket(CPacket *pPacket)
{
    if(!m_pDirectPlay3)
        return FALSE;

    if(IsHost())
        return ReceiveHost(pPacket);

    return ReceiveClient(pPacket);
}

// Client.exe 0x20280. Teardown skips NetMgr disconnect notifications.
void CDPlayDriver2::ClearConnections()
{
    unsigned long i;

    for(i = 0; i < m_aConns.GetSize(); ++i)
    {
        OursDPlayConn *pConnection = m_aConns[i];
        if(pConnection)
            delete pConnection;
    }

    m_aConns.Term();
}

// Client.exe 0x202f0, Server.dll 0x9dad. The index output is optional.
// Connection array entries must be nonnull.
OursDPlayConn *CDPlayDriver2::FindConnection(DPID playerID, unsigned long *pIndex)
{
    unsigned long i;

    for(i = 0; i < m_aConns.GetSize(); ++i)
    {
        ASSERT(m_aConns[i]);
        if(m_aConns[i]->m_PlayerID == playerID)
        {
            if(pIndex)
                *pIndex = i;
            return m_aConns[i];
        }
    }

    return NULL;
}

// Client.exe 0x20350, Server.dll 0x9df3, vtable slot 23.
// The reason argument is unused.
void CDPlayDriver2::Disconnect(CBaseConn *pConn, int reason)
{
    unsigned long i;

    if(m_pDirectPlay3)
    {
        OursDPlayConn *pDPlayConn = (OursDPlayConn *)pConn;
        if(pDPlayConn)
            m_pDirectPlay3->DestroyPlayer(pDPlayConn->m_PlayerID);
    }

    DebugOut("CDPlayDriver2::Disconnect\n");
    m_pNetMgr->DisconnectNotify(pConn);

    for(i = 0; i < m_aConns.GetSize(); ++i)
    {
        if(m_aConns[i] == pConn)
        {
            delete m_aConns[i];
            m_aConns.Remove(i);
        }
    }
}

// Client.exe 0x20500, Server.dll 0x9e73. Host mode receives
// until an application packet has a known sender or DirectPlay reports no message.
BOOL CDPlayDriver2::ReceiveHost(CPacket *pPacket)
{
    // Read system messages before handing the next application packet to the host (Shogo debug 0x17d28).
    DWORD dataSize = MAX_PACKET_LEN;
    OursDPlayConn *pConnection;
    while (1)
    {
        DPID toPlayer = m_LocalPlayerID;
        DPID fromPlayer;
        HRESULT result = m_pDirectPlay3->Receive(&fromPlayer, &toPlayer, DPRECEIVE_TOPLAYER,
                                                        pPacket->GetData(), &dataSize);
        if (result == DP_OK)
        {
            if (fromPlayer == DPID_SYSMSG)
            {
                DPMSG_GENERIC *pMessage = (DPMSG_GENERIC *)pPacket->GetData();
                if (pMessage->dwType == DPSYS_CREATEPLAYERORGROUP)
                {
                    DebugOut("DPSYS_CREATEPLAYERORGROUP\n");
                    DPMSG_CREATEPLAYERORGROUP *pCreated = (DPMSG_CREATEPLAYERORGROUP *)pPacket->GetData();
                    if (pCreated->dwPlayerType == DPPLAYERTYPE_PLAYER && pCreated->dpId != m_LocalPlayerID)
                    {
                        pConnection = new OursDPlayConn;
                        pConnection->m_PlayerID = pCreated->dpId;
                        pConnection->m_pDriver = this;
                        // Client.exe and Server.dll ignore a failed append after NetMgr accepts the connection.
                        if (m_pNetMgr->NewConnectionNotify(pConnection))
                            m_aConns.Add(pConnection);
                        else
                            delete pConnection;
                    }
                }
                else if (pMessage->dwType == DPSYS_DESTROYPLAYERORGROUP)
                {
                    DebugOut("DPSYS_DESTROYPLAYERORGROUP\n");
                    DPMSG_DESTROYPLAYERORGROUP *pDestroyed = (DPMSG_DESTROYPLAYERORGROUP *)pPacket->GetData();
                    if (pDestroyed->dpId != m_LocalPlayerID)
                    {
                        unsigned long connectionIndex;
                        pConnection = FindConnection(pDestroyed->dpId, &connectionIndex);
                        if (pConnection)
                        {
                            m_pNetMgr->DisconnectNotify(pConnection);
                            delete pConnection;
                            m_aConns.Remove(connectionIndex);
                        }
                    }
                }
                continue;
            }

            pConnection = FindConnection(fromPlayer, NULL);
            if (pConnection)
            {
                pPacket->m_pSender = pConnection;
                pPacket->m_Len = (D_WORD)dataSize;
                return TRUE;
            }
        }
        else
            return FALSE;
    }
}

// Client.exe 0x207b0, Server.dll 0xa000. Joined mode filters from server to local player.
// Every system message logs the destroy message before checking its type.
BOOL CDPlayDriver2::ReceiveClient(CPacket *pPacket)
{
    // Handle DirectPlay system messages while waiting for the server packet (Shogo debug 0x17f72).
    DWORD dataSize = MAX_PACKET_LEN;
    OursDPlayConn *pConnection;
    while (1)
    {
        DPID toPlayer = m_LocalPlayerID;
        DPID fromPlayer = m_ServerPlayerID;
        HRESULT result = m_pDirectPlay3->Receive(&fromPlayer, &toPlayer,
                                                        DPRECEIVE_TOPLAYER | DPRECEIVE_FROMPLAYER,
                                                        pPacket->GetData(), &dataSize);
        if (result == DP_OK)
        {
            if (fromPlayer == DPID_SYSMSG)
            {
                DPMSG_GENERIC *pMessage = (DPMSG_GENERIC *)pPacket->GetData();
                DebugOut("DPSYS_DESTROYPLAYERORGROUP\n");
                if (pMessage->dwType == DPSYS_DESTROYPLAYERORGROUP)
                {
                    DPMSG_DESTROYPLAYERORGROUP *pDestroyed = (DPMSG_DESTROYPLAYERORGROUP *)pPacket->GetData();
                    if (pDestroyed->dpId != m_LocalPlayerID)
                    {
                        unsigned long connectionIndex;
                        pConnection = FindConnection(pDestroyed->dpId, &connectionIndex);
                        if (pConnection)
                        {
                            m_pNetMgr->DisconnectNotify(pConnection);
                            delete pConnection;
                            m_aConns.Remove(connectionIndex);
                        }
                    }
                }
            }
            else
            {
                pConnection = FindConnection(fromPlayer, NULL);
                if (pConnection)
                {
                    pPacket->m_Len = (D_WORD)dataSize;
                    pPacket->m_pSender = pConnection;
                    return TRUE;
                }
                continue;
            }
        }
        else
            return FALSE;
    }
    return FALSE;
}

// Client.exe 0x209b0, Server.dll 0xa0db. A failed NetMgr registration frees
// the connection. A failed array append still returns success.
BOOL CDPlayDriver2::AddServerPlayerConnection()
{
    if(!m_pDirectPlay3)
        return FALSE;
    if(!m_pNetMgr)
        return FALSE;

    m_ServerPlayerID = DPID_SERVERPLAYER;
    OursDPlayConn *pConnection = new OursDPlayConn;
    pConnection->m_PlayerID = m_ServerPlayerID;
    pConnection->m_pDriver = this;

    if(m_pNetMgr->NewConnectionNotify(pConnection))
    {
        m_aConns.Add(pConnection);
    }
    else
    {
        delete pConnection;
        return FALSE;
    }

    return TRUE;
}



#include "de_memory.h"

void CDPlayDriver2::Update() {}

BOOL CDPlayDriver2::IsLobbyLaunched()
{
    void *settings = 0;
    return GetLobbyLaunchInfo(&settings);
}

DRESULT CDPlayDriver2::GetLobbyLaunchInfo(void **out)
{
    if (!out) return FALSE;
    m_pLobby = 0;
    HRESULT created = DirectPlayLobbyCreateA(0, &m_pLobby, 0, 0, 0);
    if (created != DP_OK || !m_pLobby)
        return FALSE;
    m_pLobby3 = 0;
    HRESULT qiResult = m_pLobby->QueryInterface(IID_IDirectPlayLobby3A,
        (void **)&m_pLobby3);
    if (qiResult != DP_OK || !m_pLobby3)
        return FALSE;
    if (m_pLobbySettings) {
        delete [] (BYTE*)m_pLobbySettings;
        m_pLobbySettings = 0;
    }
    DWORD size = 0;
    HRESULT result = m_pLobby3->GetConnectionSettings(0, 0, &size);
    if (result != DP_OK && result != DPERR_BUFFERTOOSMALL) {
        m_pLobby3->Release();
        m_pLobby3 = 0;
        return FALSE;
    }
    m_pLobbySettings = (LPDPLCONNECTION)new BYTE[size];
    if (!m_pLobbySettings) {
        m_pLobby3->Release();
        m_pLobby3 = 0;
        return FALSE;
    }
    HRESULT settingsResult = m_pLobby3->GetConnectionSettings(0, m_pLobbySettings, &size);
    if (settingsResult != DP_OK) {
        m_pLobby3->Release();
        m_pLobby3 = 0;
        return FALSE;
    }
    *out = m_pLobbySettings;
    return TRUE;
}

DRESULT CDPlayDriver2::HostLobbyLaunchSession(NetHost *host)
{
    if (!m_pLobby3) {
        void *settings;
        GetLobbyLaunchInfo(&settings);
        if (!m_pLobby3)
            RETURN_ERROR(1, DPlayDriver2::HostLobbyLaunchSession, DE_ERROR);
    }
    if (!(m_pLobbySettings->dwFlags & DPLCONNECTION_CREATESESSION))
        RETURN_ERROR(1, DPlayDriver2::HostLobbyLaunchSession, DE_INVALIDPARAMS);
    HRESULT result;
    m_pDirectPlay2 = 0;
    result = m_pLobby3->Connect(0, &m_pDirectPlay2, 0);
    if (result != DP_OK)
        RETURN_ERROR(1, DPlayDriver2::HostLobbyLaunchSession, DE_CANTINITDIRECTPLAY);
    if (!m_pDirectPlay2)
        RETURN_ERROR(1, DPlayDriver2::HostLobbyLaunchSession, DE_CANTINITDIRECTPLAY);
    m_pDirectPlay3 = 0;
    result = m_pDirectPlay2->QueryInterface(IID_IDirectPlay3A,
        (void **)&m_pDirectPlay3);
    if (result != DP_OK)
        return DE_OK;
    if (!m_pDirectPlay3)
        return DE_OK;
    return HostSession(host);
}

DRESULT CDPlayDriver2::JoinLobbyLaunchSession()
{
    if (!m_pNetMgr) return FALSE;
    if (!m_pLobby3) return FALSE;
    if (!m_pLobbySettings) return FALSE;
    if (!(m_pLobbySettings->dwFlags & DPLCONNECTION_JOINSESSION)) return FALSE;
    HRESULT result;
    m_pDirectPlay2 = 0;
    result = m_pLobby3->Connect(0, &m_pDirectPlay2, 0);
    if (result != DP_OK || !m_pDirectPlay2)
        return FALSE;
    m_pDirectPlay3 = 0;
    result = m_pDirectPlay2->QueryInterface(IID_IDirectPlay3A,
        (void **)&m_pDirectPlay3);
    if (result != DP_OK)
        return FALSE;
    if (!m_pDirectPlay3)
        return FALSE;
    DeleteAndClearArray(m_Sessions);        // Dynarray.h template; native Server out-of-line copy 0xa78e
    m_bSessionEstablished = m_CurrentSession.SetDesc(m_pLobbySettings->lpSessionDesc);
    m_bHostMode = FALSE;
    if (!AddServerPlayerConnection()) return FALSE;
    DPNAME name;
    memset(&name, 0, sizeof(name));
    name.dwSize = sizeof(name);
    name.lpszShortNameA = m_pNetMgr->m_PlayerName;
    result = m_pDirectPlay3->CreatePlayer(&m_LocalPlayerID, &name, 0, 0, 0, 0);
    if (result != DP_OK)
        return FALSE;
    return TRUE;
}

DRESULT CDPlayDriver2::ConnectTCP(char *address)
{
    // Builds a TCP/IP address blob with the selected provider (Shogo debug 0x18997).
    if (!address) return DE_INVALIDPARAMS;
    long providers = (long)EnumerateProviders();
    if (providers <= 0)
        RETURN_ERROR(1, ConnectTCP, DE_NOTFOUND);
    BYTE buffer[0x800];
    DWORD size;
    LPDIRECTPLAYLOBBYA lobby = 0;
    HRESULT result = DirectPlayLobbyCreateA(0, &lobby, 0, 0, 0);
    if (result != DP_OK || !lobby)
        RETURN_ERROR(1, ConnectTCP, DE_ERROR);
    size = sizeof(buffer);
    result = lobby->CreateAddress(m_ProviderGuid, DPAID_INet, address,
        strlen(address), buffer, &size);
    lobby->Release();
    if (result != DP_OK)
        RETURN_ERROR(1, ConnectTCP, LT_CANTBINDTOPORT);
    if (!InitializeAddress(buffer, size))
        RETURN_ERROR(1, ConnectTCP, LT_CANTBINDTOPORT);
    return DE_OK;
}

// Client.exe 0x21120. The second argument is unused. ConnectTCP tests JoinSession's result as BOOL.
DRESULT CDPlayDriver2::InitializeAddress(void *address, DWORD size)
{
    // DirectPlayCreate starts from GUID_NULL at Client 0x81ae0 (Shogo debug 0x18b7e).
    if (!address) return 0;
    GUID provider;
    memcpy(&provider, &GUID_NULL, sizeof(GUID));
    HRESULT result = DirectPlayCreate(&provider, &m_pDirectPlay, 0);
    if (result != DP_OK || !m_pDirectPlay)
        return DE_OK;
    result = m_pDirectPlay->QueryInterface(IID_IDirectPlay3A, (void **)&m_pDirectPlay3);
    if (result != DP_OK)
        return DE_OK;
    if (!m_pDirectPlay3)
        return DE_OK;
    result = m_pDirectPlay3->InitializeConnection(address, 0);
    if (result != DP_OK)
        return DE_OK;
    long sessions = (long)EnumerateSessions();
    if (sessions <= 0)
        return DE_OK;
    OursDPlaySession *pSession = m_Sessions[0];
    if (!pSession)
        return DE_OK;
    return JoinSession(pSession);
}
