// Lead-owned LT1 DPlay driver layout. Internal class/field names are OURS.
// Base NetSession/NetHost/NetService and CBaseDriver/CBaseConn are genuine current
// released/recovered types. Unknown native fields stay explicitly unclassified.
#ifndef REGION4_DPLAY_LAYOUT
#define REGION4_DPLAY_LAYOUT
#define __NETMGR_DRIVER_CALLS__
#include "netmgr.h"
#include <dplay.h>
#include <dplobby.h>
#include <string.h>

class CDPlayDriver2;
class OursDPlayConn : public CBaseConn {
public:
    DPID ours_playerIDa0;
};
// Direct native record +8 name[128], +88 GUID on the 8-byte polymorphic BaseService view.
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
class OursDPlayService : public OursBaseService {
public:
    OursDPlayService() { ours_name08[0]=0; }
    // Native 0x1f700/0x95ee inline this destructor: clear the name, enter the BaseService vtable phase.
    virtual ~OursDPlayService() { ours_name08[0] = 0; }
    char ours_name08[128];
    GUID ours_guid88;
    BOOL Set(GUID *, char *, CDPlayDriver2 *);
    BOOL GetPublic(NetService *);
    BOOL IsTCP();
};
// The three ctor vptr phases are NetSession, its DP-description extension, and
// its buffered extension. The two base vtables share the released empty dtor.
// These extension names are OURS; no native historical class spelling claimed.
class OursDPlaySession : public NetSession {
public:
    OursDPlaySession(CDPlayDriver2 *owner=0);
    virtual ~OursDPlaySession() {}
    CDPlayDriver2 *ours_owner109c;
    DPSESSIONDESC2 ours_desc10a0;
    BOOL SetDesc(DPSESSIONDESC2 *);
    BOOL RefreshName(char *);
    BOOL RefreshNames(OursDPlaySession *);
    void ReleaseNames();
    BOOL GetPublic(NetSession *);
};
class OursBufferedDPlaySession : public OursDPlaySession {
public:
    OursBufferedDPlaySession() {}
    OursBufferedDPlaySession(CDPlayDriver2 *owner);
    virtual ~OursBufferedDPlaySession();
    void Reset();
    // Native generic allocation stride is4 (Client211f0, Servere9cd).
    // Elements are never accessed here; DWORD is an OURS opaque word view,
    // not a claim about the historical element typedef.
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
    // Observed nonvirtual helpers; names are OURS.
    void ClearServices();
    void ClearConnections();
    OursDPlayConn *FindConnection(DPID, unsigned long *);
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
    CMoArray<OursDPlaySession *> ours_sessions50;
    OursBufferedDPlaySession ours_currentSession5c;
    DWORD ours_state1158;
    CMoArray<OursDPlayService *> ours_services115c;
    CMoArray<OursDPlayConn *> ours_connections1168;
    LPDIRECTPLAY ours_directPlay1174;
    LPDIRECTPLAY2 ours_directPlay2_1178;
    LPDIRECTPLAY3A ours_directPlay3_117c;
    LPDIRECTPLAYLOBBYA ours_lobby_1180;
    LPDIRECTPLAYLOBBY3A ours_lobby3_1184;
    LPDPLCONNECTION ours_lobbySettings1188;
    GUID ours_guid118c, ours_guid119c;
    OursDPlayService *ours_selectedService11ac;
    BOOL ours_hostMode11b0;
    DPID ours_localPlayer11b4, ours_serverPlayer11b8;
};
typedef char OursDPlayConn_a4[(sizeof(OursDPlayConn)==0xa4)?1:-1];
typedef char OursDPlayService_98[(sizeof(OursDPlayService)==0x98)?1:-1];
typedef char OursDPlaySession_10f0[(sizeof(OursDPlaySession)==0x10f0)?1:-1];
typedef char OursBufferedDPlaySession_10fc[(sizeof(OursBufferedDPlaySession)==0x10fc)?1:-1];
typedef char CDPlayDriver2_11bc[(sizeof(CDPlayDriver2)==0x11bc)?1:-1];
#endif


// OURS: reconstructed text and layout views; native-name evidence and uncertainty follow.
// Evidence: retail B2.1 driver slots, recovered signatures and Shogo sibling names.
// Seed: none; licence n/a. Verification: strict whole-module builds for emitted defaults.
// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original TU: C:\proj\DE\NewNet\DPlayDriver2.cpp.
// This private experiment uses own text derived from the Blood II Server.dll CLocalDriver vtable
// (0x424f8) and the recovered netmgr_lt1.h CBaseDriver signatures. Shogo Linux vtable names and
// signatures corroborate the interface; each default result below follows the Server.dll slot target.
// This is a partial binary-guided reconstruction, not a claim about the missing DirectPlay methods.
#include "netmgr.h"

void CBaseDriver::LocalConnect(CBaseDriver *pDriver)
{
}

DRESULT CBaseDriver::GetServiceList(NetService *&pListHead)
{
    return 1;
}

DRESULT CBaseDriver::SelectService(BaseService *pService)
{
    return 1;
}

DRESULT CBaseDriver::GetSessionList(NetSession *&pListHead, char *pInfo)
{
    return 1;
}

DRESULT CBaseDriver::StartQuery(char *pInfo)
{
    return 1;
}

DRESULT CBaseDriver::UpdateQuery()
{
    return 1;
}

DRESULT CBaseDriver::GetQueryResults(NetSession *&pListHead)
{
    return 1;
}

DRESULT CBaseDriver::EndQuery()
{
    return 1;
}

DRESULT CBaseDriver::HostSession(NetHost *pHostInfo)
{
    return 1;
}

DRESULT CBaseDriver::JoinSession(NetSession *pSession)
{
    return 1;
}

DRESULT CBaseDriver::SetSessionName(const char *pName)
{
    return 1;
}

DRESULT CBaseDriver::GetSessionName(char *pName, DDWORD maxLen)
{
    return 1;
}

BOOL CBaseDriver::IsLobbyLaunched()
{
    return 0;
}

DRESULT CBaseDriver::GetLobbyLaunchInfo(void **ppInfo)
{
    return 0;
}

DRESULT CBaseDriver::HostLobbyLaunchSession(NetHost *pHostInfo)
{
    return 1;
}

DRESULT CBaseDriver::JoinLobbyLaunchSession()
{
    return 0;
}

DRESULT CBaseDriver::GetLocalIpAddress(char *sAddress, DDWORD dwBufferSize, unsigned short &hostPort)
{
    return 0;
}

DRESULT CBaseDriver::ConnectTCP(char *pAddress)
{
    return 0;
}

DRESULT CBaseDriver::SendTcpIp(const void *pData, DDWORD len, const char *sAddr, DDWORD port)
{
    return 1;
}




// Private ordinary-source lifecycle fragment for DPlayDriver2.cpp.
// Internal extension names are OURS; NetSession/CMoArray/CBaseDriver are the
// released project types. No native vptr stores are represented in source.

#include "de_memory.h"
#include <string.h>

// Existing source definition copied from LocalDriver.cpp (authentic shared
// CBaseDriver constructor/destructor body; retained here for this private TU).
inline CBaseDriver::CBaseDriver()
{
    m_Bandwidth = 120.0f;
    m_DriverFlags = 0;
}

inline CBaseDriver::~CBaseDriver()
{
}

// Native NetSession-derived record. NetSession::NetSession calls its released
// Clear() implementation; the extension fields have no additional state here.
// OURS: the constructors, destructors, Reset and InitializeFields below are inline members, as the
// native code shows: Client /O2 expands them in dp2_CreateDriver (0x1ea80, where the per-caller inline
// budget leaves Reset a call), AddSession, Init and two scalar deleting destructors, while Server /O1
// keeps out-of-line copies (compiler_kb VC5-INL-05).
inline OursDPlaySession::OursDPlaySession(CDPlayDriver2 *owner)
    : NetSession()
{
    ours_owner109c = owner;
    // The native constructor initializes only the extension DWORD here. The
    // embedded current-session descriptor is cleared later by Reset(); newly
    // enumerated records are populated through SetDesc().
}

// Server0x987c: enumerated snapshots receive their owner during construction,
// then initialize their descriptor/buffer. The embedded default snapshot uses
// the separate default constructor and is reset by driver initialization.
inline OursBufferedDPlaySession::OursBufferedDPlaySession(CDPlayDriver2 *owner)
    : OursDPlaySession(owner)
{
    Reset();
}

// Client 0x1ecf0. The native buffered-record destructor releases the copied
// strings before the CMoArray member destructor releases its backing buffer.
// C++ performs the confirmed base/member destructor phases and vptr changes.
inline OursBufferedDPlaySession::~OursBufferedDPlaySession()
{
    ReleaseNames();
}

// Client 0x1ee00. The description is reset byte-for-byte and the actual
// CMoArray method owns freeing/resetting the embedded byte buffer.
inline void OursBufferedDPlaySession::Reset()
{
    memset(&ours_desc10a0, 0, 0x50);
    ours_buffer10f0.SetSize(0);
}

// Client 0x1ee40. Native allocation size is string length plus eight bytes;
// allocation failure is not tested before the native copy.
BOOL OursDPlaySession::SetDesc(DPSESSIONDESC2 *pSource)
{
    if (!pSource)
        return FALSE;

    memcpy(&ours_desc10a0, pSource, 0x50);
    ours_desc10a0.dwSize = 0x50;
    ours_desc10a0.lpszSessionNameA = 0;
    ours_desc10a0.lpszPasswordA = 0;

    // OURS: debug 0x16587 tests strlen(...) > 0 (unsigned compare) and allocates strlen+8
    // directly in new-expression form, with no bytes local (Shogo /Od statement form).
    if (pSource->lpszSessionNameA && strlen(pSource->lpszSessionNameA) > 0) {
        ours_desc10a0.lpszSessionNameA = new char[strlen(pSource->lpszSessionNameA) + 8];
        strcpy(ours_desc10a0.lpszSessionNameA, pSource->lpszSessionNameA);
    }

    if (pSource->lpszPasswordA && strlen(pSource->lpszPasswordA) > 0) {
        ours_desc10a0.lpszPasswordA = new char[strlen(pSource->lpszPasswordA) + 8];
        strcpy(ours_desc10a0.lpszPasswordA, pSource->lpszPasswordA);
    }

    return TRUE;
}

// Client 0x1ef30 / Server 0x9130. Required declaration in the lead-owned class header:
// BOOL OursDPlaySession::RefreshNames(OursDPlaySession *pSource);
// This updates only the owned name/password strings; ReleaseNames also clears
// dwSize, matching the native helper's intentionally partial refresh.
// OURS: each source string pointer is loaded once into a local, as the native code
// keeps it in a register across strlen/new/strcpy (Server 0x9130, Client 0x1ef30).
BOOL OursDPlaySession::RefreshNames(OursDPlaySession *pSource)
{
    ReleaseNames();

    const char *sourceName = pSource->ours_desc10a0.lpszSessionNameA;
    if (sourceName) {
        unsigned long bytes = (unsigned long)strlen(sourceName) + 1;
        ours_desc10a0.lpszSessionNameA = new char[bytes];
        strcpy(ours_desc10a0.lpszSessionNameA, sourceName);
    }

    const char *sourcePassword = pSource->ours_desc10a0.lpszPasswordA;
    if (sourcePassword) {
        unsigned long bytes = (unsigned long)strlen(sourcePassword) + 1;
        ours_desc10a0.lpszPasswordA = new char[bytes];
        strcpy(ours_desc10a0.lpszPasswordA, sourcePassword);
    }

    return TRUE;
}

// Client 0x1efe0. Both owned strings are released and nullified; dwSize is
// cleared even if neither string was present.
void OursDPlaySession::ReleaseNames()
{
    if (ours_desc10a0.lpszSessionNameA) {
        delete [] ours_desc10a0.lpszSessionNameA;
        ours_desc10a0.lpszSessionNameA = 0;
    }
    if (ours_desc10a0.lpszPasswordA) {
        delete [] ours_desc10a0.lpszPasswordA;
        ours_desc10a0.lpszPasswordA = 0;
    }
    ours_desc10a0.dwSize = 0;
}

// Client 0x1f110. A null input leaves the previous name intact. For every
// non-null input, including the empty string, native allocation is strlen+8.
BOOL OursDPlaySession::RefreshName(char *pName)
{
    if (!pName)
        return FALSE;

    if (ours_desc10a0.lpszSessionNameA) {
        delete [] ours_desc10a0.lpszSessionNameA;
        ours_desc10a0.lpszSessionNameA = 0;
    }

    unsigned long bytes = (unsigned long)strlen(pName) + 8;
    ours_desc10a0.lpszSessionNameA = new char[bytes];
    strcpy(ours_desc10a0.lpszSessionNameA, pName);
    return TRUE;
}

// Client 0x1f030. Projection into the released NetSession public shape.
BOOL OursDPlaySession::GetPublic(NetSession *pOutput)
{
    if (!pOutput)
        return FALSE;

    // OURS: debug 0x167c1 calls NetSession::Clear() (debug 0x19a80, inline member in basedefs_de.h)
    // first, then the max/current counts, then the GUID copies, then the strings.
    pOutput->Clear();
    pOutput->m_dwMaxPlayers = ours_desc10a0.dwMaxPlayers;
    pOutput->m_dwCurPlayers = ours_desc10a0.dwCurrentPlayers;

    memcpy(&pOutput->m_guidApp, &ours_desc10a0.guidApplication, sizeof(GUID));
    memcpy(&pOutput->m_guidInst, &ours_desc10a0.guidInstance, sizeof(GUID));

    if (ours_desc10a0.lpszSessionNameA) {
        strncpy(pOutput->m_sName, ours_desc10a0.lpszSessionNameA, 0xfff);
        pOutput->m_sName[0xfff] = 0;
    }
    if (ours_desc10a0.lpszPasswordA) {
        strncpy(pOutput->m_sPassword, ours_desc10a0.lpszPasswordA, 0x3f);
        pOutput->m_sPassword[0x3f] = 0;
    }

    return TRUE;
}

// Client 0x1f420. Delete all service-provider records, then release the array.
void CDPlayDriver2::ClearServices()
{
    DWORD i;
    for (i = 0; i < ours_services115c.GetSize(); ++i)
        delete ours_services115c[i];
    ours_services115c.Term();
}

// Client 0x1ea80. Use the same ordinary new-expression pattern as the released
// LocalDriver factory; allocation/operator-new mapping is left to the TU build.
// `dp2_CreateDriver` is an OURS adapter name, not a recovered symbol.
CBaseDriver *dp2_CreateDriver()
{
    return new CDPlayDriver2;
}

// Construction order and CMoArray cache defaults reproduce the native arrays.
// Both native images retain CBaseDriver's authentic 120.0f bandwidth default.
inline CDPlayDriver2::CDPlayDriver2()
    : CBaseDriver(),
      ours_sessions50(),
      ours_currentSession5c(),
      ours_services115c(),
      ours_connections1168()
{
    InitializeFields();
}

// OURS helper spelling. Server0x8ff3 retains this ordinary no-argument member;
// Client factory0x1ea80 inlines the same native initialization flow.
inline void CDPlayDriver2::InitializeFields()
{
    ours_directPlay1174=0;
    ours_directPlay2_1178=0;
    ours_directPlay3_117c=0;
    ours_lobby_1180=0;
    ours_lobby3_1184=0;
    ours_selectedService11ac=0;
    ours_state1158=0;
    ours_currentSession5c.Reset();
    ours_lobbySettings1188=0;
    ours_hostMode11b0=FALSE;
    strcpy(m_Name, "dplay2");
    memset(&ours_guid119c, 0, sizeof(ours_guid119c));
}

// Client 0x1ed50. Term releases active resources; ordinary reverse member
// destruction then tears down the three CMoArrays and buffered session member.
inline CDPlayDriver2::~CDPlayDriver2()
{
    Term();
}

// Client 0x1f2a0. Init requires the manager, imports its application GUID,
// clears the session state flag, and resets the embedded descriptor/buffer.
DRESULT CDPlayDriver2::Init()
{
    if (!m_pNetMgr)
        return 0;

    memcpy(&ours_guid118c, &m_pNetMgr->m_guidApp, sizeof(GUID));
    ours_state1158 = 0;
    ours_currentSession5c.Reset();
    return 1;
}


// Client 0x1f320. The final interface order follows native cleanup exactly.
void CDPlayDriver2::Term()
{
    ClearConnections();

    // OURS: debug 0x16ab2 calls the Dynarray DeleteAndClearArray template (deletes each
    // element, then SetSize(0)) for the session array; no separate loop in the statement form.
    DeleteAndClearArray(ours_sessions50);

    if (ours_selectedService11ac) {
        delete ours_selectedService11ac;
        ours_selectedService11ac = 0;
    }
    ClearServices();

    if (ours_lobbySettings1188) {
        delete [] (BYTE*)ours_lobbySettings1188;
        ours_lobbySettings1188 = 0;
    }

    if (ours_lobby_1180) {
        ours_lobby_1180->Release();
        ours_lobby_1180 = 0;
    }
    if (ours_lobby3_1184) {
        ours_lobby3_1184->Release();
        ours_lobby3_1184 = 0;
    }
    if (ours_directPlay1174) {
        ours_directPlay1174->Release();
        ours_directPlay1174 = 0;
    }
    if (ours_directPlay2_1178) {
        ours_directPlay2_1178->Release();
        ours_directPlay2_1178 = 0;
    }
    if (ours_directPlay3_117c) {
        ours_directPlay3_117c->Close();
        ours_directPlay3_117c->Release();
        ours_directPlay3_117c = 0;
    }
}


// OURS: private source closure for the Client.exe DirectPlay session/service
// cluster. Reconstructed names/layouts are ours; this is not original source.
// Static evidence: Client.exe RVAs listed in dplay-services-handoff.md; public
// records and virtual ABI from the released headers; COM methods from DirectX 8.1.

#include <new>

static BOOL FAR PASCAL ours_DPlay_EnumerateProvider_1f4c0(
    LPGUID providerGuid,
    LPSTR providerName,
    DWORD majorVersion,
    DWORD minorVersion,
    LPVOID context);
static BOOL FAR PASCAL ours_DPlay_EnumerateSession_1f9e0(
    LPCDPSESSIONDESC2 descriptor,
    LPDWORD timeout,
    DWORD flags,
    LPVOID context);

// Native 0x1f190: GUID and name are required; owner is written last.
// OURS: each guard returns separately (Server 0x92cd, Client 0x1f190 block layout).
BOOL OursDPlayService::Set(GUID *guid, char *name, CDPlayDriver2 *owner)
{
    if (guid == 0)
        return FALSE;
    if (name == 0)
        return FALSE;
    memcpy(&ours_guid88, guid, sizeof(GUID));
    strcpy(ours_name08, name);
    m_pDriver = owner;
    return TRUE;
}

// Native 0x1f210: project the internal 0x98 provider to public NetService 0x9c.
BOOL OursDPlayService::GetPublic(NetService *out)
{
    if (out == 0)
        return FALSE;
    memset(out, 0, sizeof(NetService));
    out->m_handle = (HNETSERVICE)this;
    memcpy(&out->m_guidService, &ours_guid88, sizeof(GUID));
    strcpy(out->m_sName, ours_name08);
    return TRUE;
}

// Native 0x1f280 compares all 16 GUID bytes with the DirectPlay TCP/IP provider.
BOOL OursDPlayService::IsTCP()
{
    return memcmp(&ours_guid88, &DPSPGUID_TCPIP, sizeof(GUID)) == 0;
}

// Native 0x1f580: allocate/initialize an internal provider and append it.
// OURS: separate guard returns, no name-clearing store before Set (Server debug 0x16e21 has none,
// the constructor clears the name), Set failure deletes, Add result is ignored.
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
    ours_services115c.Add(service);
    return service;
}

// OURS member spelling for the native __thiscall helper at 0x1f550.
void CDPlayDriver2::SaveProviderGuid(GUID *guid)
{
    if (guid != 0)
        memcpy(&ours_guid119c, guid, sizeof(GUID));
}
// Exact DirectPlayEnumerateA callback body at native 0x1f4c0.
static BOOL FAR PASCAL ours_DPlay_EnumerateProvider_1f4c0(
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
        driver->SaveProviderGuid(&service->ours_guid88);
    return TRUE;
}

// Native 0x1f490 clears then enumerates. A failed HRESULT returns zero even if
// a callback has already appended provider records.
DWORD CDPlayDriver2::EnumerateProviders()
{
    ClearServices();
    HRESULT result = DirectPlayEnumerateA(ours_DPlay_EnumerateProvider_1f4c0, this);
    if (result != DP_OK)
        return 0;
    return ours_services115c.GetSize();
}

// Native 0x1f750 materializes a linked public list and always returns success.
DRESULT CDPlayDriver2::GetServiceList(NetService *&head)
{
    EnumerateProviders();
    head = 0;
    DWORD count = ours_services115c.GetSize();
    for (DWORD i = 0; i < count; ++i)
    {
        OursDPlayService *service = ours_services115c[i];
        NetService *out = (NetService *)::operator new(sizeof(NetService));
        if (out != 0 && service != 0)
        {
            service->GetPublic(out);
            out->m_pNext = head;
            head = out;
        }
    }
    return 0;
}

// Native 0x1f7c0 tests exact pointer identity in the current provider array.
// OURS: each element is tested non-null before identity (Server 0x969d, Client 0x1f7c0).
// OURS member spelling for the native __thiscall pointer-identity helper at 0x1f7c0.
BOOL CDPlayDriver2::HasProvider(OursDPlayService *service)
{
    if (service == 0)
        return FALSE;
    DWORD count = ours_services115c.GetSize();
    for (DWORD i = 0; i < count; ++i)
    {
        if (ours_services115c[i] != 0 && ours_services115c[i] == service)
            return TRUE;
    }
    return FALSE;
}


// Native 0x1f810 validates registration/owner, creates DirectPlay, QIs v3A,
// then retains only the selected provider object.
// OURS: Server debug 0x16fe7 keeps the GUID pointer test, the owner check, and an inline
// ClearServicesExcept loop with a GetSize() re-read per iteration, ending in Term(); the native
// shared return-1 block is placed last (if-block with success return, then return 1).
DRESULT CDPlayDriver2::SelectService(BaseService *baseService)
{
    if (baseService == 0)
        return 1;
    OursDPlayService *service = (OursDPlayService *)baseService;
    if (!HasProvider(service))
        return 1;
    if (service->m_pDriver != this)
        return 1;
    // OURS: debug 0x16fe7 obtains the GUID through an accessor (thunk 0x1ffa -> 0x1a320, returns this+0x88) and tests
    // the result before DirectPlayCreate; release inlines it to the address test kept here.
    GUID *guid = &service->ours_guid88;
    if (guid == 0)
        return 1;
    HRESULT result = DirectPlayCreate(guid, &ours_directPlay1174, 0);
    if (result != DP_OK)
        return 1;
    if (ours_directPlay1174 == 0)
        return 1;
    result = ours_directPlay1174->QueryInterface(
        IID_IDirectPlay3A, (void **)&ours_directPlay3_117c);
    if (result != DP_OK)
        return 1;
    if (ours_directPlay3_117c != 0)
    {
        for (DWORD i = 0; i < ours_services115c.GetSize(); ++i)
        {
            OursDPlayService *element = ours_services115c[i];
            if (element != 0 && element != service)
                delete element;
        }
        ours_services115c.Term();
        ours_selectedService11ac = service;
        return 0;
    }
    return 1;
}

// Native 0x1f900 requires both DirectPlay3A and the owning NetMgr before clearing
// existing sessions, then enumerates with the application GUID and zero flags.
DWORD CDPlayDriver2::EnumerateSessions()
{
    if (ours_directPlay3_117c == 0)
        return 0;
    if (m_pNetMgr == 0)
        return 0;

    DeleteAndClearArray(ours_sessions50);   // Dynarray.h template; native Server out-of-line copy 0xa78e
    DPSESSIONDESC2 filter;
    memset(&filter, 0, sizeof(filter));
    filter.dwSize = 0x50;
    filter.guidApplication = ours_guid118c;
    HRESULT result = ours_directPlay3_117c->EnumSessions(
        &filter, 0, ours_DPlay_EnumerateSession_1f9e0, this, 0);
    if (result != DP_OK)
        return 0;
    return ours_sessions50.GetSize();
}

// Native 0x1fa10 allocates an owned descriptor view and appends it; the callback
// discards this return value, matching the declared OURS helper's pointer result.
// OURS: the session local has the Add element type (OursDPlaySession*), so Add takes its
// frame slot by reference without a conversion temporary (Server debug 0x17283 [ebp-4]).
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
    ours_sessions50.Add(session);
    return (OursBufferedDPlaySession *)session;
}

// Exact IDirectPlay2::EnumSessions callback body at native 0x1f9e0.
static BOOL FAR PASCAL ours_DPlay_EnumerateSession_1f9e0(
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

// Native 0x1fa10's allocator result is returned independently of array insertion.
// The typed AddSession method above has this same result and control flow.

// OURS: loop form follows Server 0x98b8 (GetSize re-read each iteration, no per-element null test).
// Native 0x1fbe0 exposes the accumulated sessions as a linked list, then frees
// only the temporary pointer array; the returned session objects remain alive.
DRESULT CDPlayDriver2::GetSessionList(NetSession *&head, char *info)
{
    (void)info;
    head = 0;
    EnumerateSessions();
    for (DWORD i = 0; i < ours_sessions50.GetSize(); ++i)
    {
        OursDPlaySession *session = ours_sessions50[i];
        session->GetPublic((NetSession *)session);
        session->m_pNext = head;
        head = session;
    }
    ours_sessions50.SetSize(0);
    return 0;
}

// Native 0x1fc40 (Client) / Server 0x990d constructs or joins a session and
// creates the local player. Server RVA 0x9081 has the same descriptor-copy
// semantics as OursDPlaySession::SetDesc; all internal labels here are OURS.
// OURS: statement order is the debug body order (Server debug 0x173aa: dwSize,
// dwMaxPlayers, name, dwFlags, guid copy, password); the guid copy is memcpy
// (native push 0x10 + call, Server 0x99b9); each IDirectPlay result is a named
// HRESULT local compared with DP_OK (debug [ebp-0x6c]; native cmp eax,zero-reg).
DRESULT CDPlayDriver2::HostSession(NetHost *host)
{
    if (host == 0)
        RETURN_ERROR_PARAM(1, DPlayDriver2::HostSession, DE_INVALIDPARAMS, " ");
    if (ours_directPlay3_117c == 0 || m_pNetMgr == 0)
        RETURN_ERROR_PARAM(1, DPlayDriver2::HostSession, LT_NOTINITIALIZED, " ");
    if (ours_selectedService11ac == 0 && ours_lobbySettings1188 == 0)
        RETURN_ERROR_PARAM(1, DPlayDriver2::HostSession, LT_NOTINITIALIZED, " ");

    DPSESSIONDESC2 description;
    memset(&description, 0, sizeof(description));
    description.dwSize = 0x50;
    description.dwMaxPlayers = host->m_dwMaxPlayers + 1;
    description.lpszSessionNameA = host->m_sName;
    description.dwFlags = host->m_dwFlags | 0x1040;
    memcpy(&description.guidApplication, &ours_guid118c, sizeof(GUID));
    if (host->m_sPassword && host->m_sPassword[0] != 0)
        description.lpszPasswordA = host->m_sPassword;

    if (ours_lobbySettings1188 == 0)
    {
        HRESULT openResult = ours_directPlay3_117c->Open(&description, DPOPEN_CREATE);
        if (openResult != DP_OK)
            RETURN_ERROR_PARAM(1, DPlayDriver2::HostSession, LT_ERROR,
                               "IDirectPlay::Open() failed");
    }

    DWORD descriptorSize = 0;
    ours_directPlay3_117c->GetSessionDesc(0, &descriptorSize);
    if (descriptorSize == 0)
        RETURN_ERROR_PARAM(1, DPlayDriver2::HostSession, LT_ERROR,
                           "IDirectPlay::GetSessionDesc() failed");
    void *descriptorBytes = ::operator new(descriptorSize);
    if (descriptorBytes == 0)
        RETURN_ERROR_PARAM(1, DPlayDriver2::HostSession, LT_ERROR, "Out of memory");
    HRESULT sessionResult = ours_directPlay3_117c->GetSessionDesc(descriptorBytes, &descriptorSize);
    if (sessionResult != DP_OK)
    {
        ::operator delete(descriptorBytes);
        RETURN_ERROR_PARAM(1, DPlayDriver2::HostSession, LT_ERROR,
                           "IDirectPlay::GetSessionDesc() (second call) failed");
    }
    ours_state1158 = ours_currentSession5c.SetDesc((DPSESSIONDESC2 *)descriptorBytes);
    ::operator delete(descriptorBytes);
    if (ours_state1158 == 0)
        RETURN_ERROR_PARAM(1, DPlayDriver2::HostSession, LT_ERROR, "AddSession() failed");

    DPNAME playerName;
    memset(&playerName, 0, sizeof(playerName));
    playerName.dwSize = 0x10;
    playerName.lpszShortNameA = m_pNetMgr->m_PlayerName;
    HRESULT createResult = ours_directPlay3_117c->CreatePlayer(
            &ours_serverPlayer11b8, &playerName, 0, 0, 0, 0x100);
    if (createResult != DP_OK)
        RETURN_ERROR_PARAM(1, DPlayDriver2::HostSession, LT_ERROR,
                           "IDirectPlay::CreatePlayer() failed");
    ours_hostMode11b0 = TRUE;
    ours_localPlayer11b4 = ours_serverPlayer11b8;
    return 0;
}

// Native 0x1ffc0 joins the selected session, adds the server connection, then
// creates this peer's local DirectPlay player.
DRESULT CDPlayDriver2::JoinSession(NetSession *publicSession)
{
    HRESULT result;

    if (publicSession == 0)
        return 1;
    if (ours_directPlay3_117c == 0)
        return 1;
    if (m_pNetMgr == 0)
        return 1;

    OursDPlaySession *session = (OursDPlaySession *)publicSession;
    result = ours_directPlay3_117c->Open(&session->ours_desc10a0, DPOPEN_JOIN);
    if (result != DP_OK)
        return 1;

    ours_currentSession5c.RefreshNames(session);
    ours_state1158 = 1;
    ours_hostMode11b0 = FALSE;
    if (!AddServerPlayerConnection())
        return 1;

    DPNAME playerName;
    memset(&playerName, 0, sizeof(playerName));
    playerName.dwSize = 0x10;
    playerName.lpszShortNameA = m_pNetMgr->m_PlayerName;
    result = ours_directPlay3_117c->CreatePlayer(
            &ours_localPlayer11b4, &playerName, 0, 0, 0, 0);
    if (result != DP_OK)
        return 1;
    return 0;
}

// Native 0x200c0 (Client) / 0x9c56 (Server) change the hosted session name and update
// DirectPlay's desc. OURS: separate guard returns and an HRESULT local for the boolean
// result (Server 0x9c56, Client 0x200c0 block layout).
DRESULT CDPlayDriver2::SetSessionName(const char *name)
{
    if (name == 0)
        return 1;
    if (ours_state1158 == 0)
        return 1;
    if (ours_directPlay3_117c == 0)
        return 1;
    if (ours_hostMode11b0 == 0)
        return 1;
    if (!ours_currentSession5c.RefreshName((char *)name))
        return 1;
    HRESULT result = ours_directPlay3_117c->SetSessionDesc(
        &ours_currentSession5c.ours_desc10a0, 0);
    return result != DP_OK;
}

// Native 0x20150 copies the embedded name only when maxLen can hold the NUL.
// OURS: four separate guards and no name-pointer test (Server debug 0x179c7 and native 0x9cb1 both
// read the embedded pointer directly into strlen/strcpy).
DRESULT CDPlayDriver2::GetSessionName(char *out, DDWORD maxLen)
{
    if (out == 0)
        return 1;
    if (ours_state1158 == 0)
        return 1;
    if (ours_directPlay3_117c == 0)
        return 1;
    if (maxLen == 0)
        return 1;
    if ((unsigned long)strlen(ours_currentSession5c.ours_desc10a0.lpszSessionNameA) >= maxLen)
        return 1;
    strcpy(out, ours_currentSession5c.ours_desc10a0.lpszSessionNameA);
    return 0;
}





// Private ordinary-source method fragment for the lead-owned DPlayDriver2 class.
// All recovered helper/member labels in this fragment are OURS unless explicitly linked
// to existing released declarations. Static-only reconstruction; no exact-codegen claim.

void DebugOut(char *pMsg, ...); // Existing engine logging boundary.

// Client.exe 0x20280 (109 bytes). Deletes each non-null connection, then terminates the
// CMoArray storage. The native body makes no NetMgr disconnect notifications here.
void CDPlayDriver2::ClearConnections()
{
    unsigned long i;

    for(i = 0; i < ours_connections1168.GetSize(); ++i)
    {
        OursDPlayConn *pConnection = ours_connections1168[i];
        if(pConnection)
            delete pConnection;
    }

    ours_connections1168.Term();
}

// OURS: the match path returns ours_connections1168[i] reloaded, as the native image does.
// Client.exe 0x202f0 (84 bytes), Server.dll 0x9dad (51 bytes). Native code compares
// the appended DPID at connection +0xa0 and writes the index only when the optional
// output pointer is non-null. The array entries are dereferenced without a null test.
OursDPlayConn *CDPlayDriver2::FindConnection(DPID playerID, unsigned long *pIndex)
{
    unsigned long i;

    for(i = 0; i < ours_connections1168.GetSize(); ++i)
    {
        if(ours_connections1168[i]->ours_playerIDa0 == playerID)
        {
            if(pIndex)
                *pIndex = i;
            return ours_connections1168[i];
        }
    }

    return NULL;
}

// Client.exe 0x20350 (427 bytes), Server.dll 0x9df3 (128 bytes), vtable slot 23.
// The literal native log string is "CDPlayDriver2::Disconnect\n". The reason argument
// is not read by either implementation.
// OURS: the per-iteration element local reproduces the Server 0x9df3 register order.
void CDPlayDriver2::Disconnect(CBaseConn *pConn, int reason)
{
    unsigned long i;

    if(ours_directPlay3_117c && pConn)
    {
        OursDPlayConn *pDPlayConn = (OursDPlayConn *)pConn;
        ours_directPlay3_117c->DestroyPlayer(pDPlayConn->ours_playerIDa0);
    }

    DebugOut("CDPlayDriver2::Disconnect\n");
    m_pNetMgr->DisconnectNotify(pConn);

    for(i = 0; i < ours_connections1168.GetSize(); ++i)
    {
        OursDPlayConn *pConnection = ours_connections1168[i];
        if(pConnection == pConn)
        {
            if(pConnection)
                delete pConnection;
            ours_connections1168.Remove(i);
        }
    }
}

// Client.exe 0x201f0 (78 bytes), Server.dll 0x9d00 (64 bytes), vtable slot 24.
// OURS: separate guard returns and an HRESULT local for the boolean result (Server 0x9d00, Client 0x201f0).
// The third parameter is native-unused. A zero result is returned for missing DirectPlay
// or connection; otherwise the method converts DP_OK into BOOL/DRESULT.
DRESULT CDPlayDriver2::SendPacket(void *pData,
                                  DDWORD dataLen,
                                  DDWORD flags,
                                  CBaseConn *pConn)
{
    if(!ours_directPlay3_117c)
        return FALSE;
    if(!pConn)
        return FALSE;

    OursDPlayConn *pDPlayConn = (OursDPlayConn *)pConn;
    HRESULT sendResult = ours_directPlay3_117c->Send(ours_localPlayer11b4,
                                       pDPlayConn->ours_playerIDa0,
                                       0,
                                       pData,
                                       dataLen);
    return sendResult == DP_OK;
}

// Client.exe 0x20500 (686 bytes), Server.dll 0x9e73 (397 bytes). Host mode receives
// until an application packet has a known sender or DirectPlay reports no message.
BOOL CDPlayDriver2::ReceiveHost(CPacket *pPacket)
{
    // OURS: statement form of the Shogo 2.2 debug body (0x17d28): dataSize set once before the loop,
    // the packet buffer re-read through CPacket::GetData() at each use, one connection local, the
    // system-message branch first, a session-lost branch whose local the release build discards, and
    // the failure return as the else of the result test (no return after the loop, as in the debug body).
    DWORD dataSize = 0x400;
    OursDPlayConn *pConnection;
    while (1)
    {
        DPID toPlayer = ours_localPlayer11b4;
        DPID fromPlayer;
        HRESULT result = ours_directPlay3_117c->Receive(&fromPlayer, &toPlayer, DPRECEIVE_TOPLAYER,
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
                    if (pCreated->dwPlayerType == DPPLAYERTYPE_PLAYER && pCreated->dpId != ours_localPlayer11b4)
                    {
                        pConnection = new OursDPlayConn;
                        pConnection->ours_playerIDa0 = pCreated->dpId;
                        pConnection->m_pDriver = this;
                        // Native (Server notify call 0x9f24, Add call 0x9f3a with no result test): notify first;
                        // on success append and ignore Add's result, otherwise delete the connection.
                        if (m_pNetMgr->NewConnectionNotify(pConnection))
                            ours_connections1168.Add(pConnection);
                        else
                            delete pConnection;
                    }
                }
                else if (pMessage->dwType == DPSYS_DESTROYPLAYERORGROUP)
                {
                    DebugOut("DPSYS_DESTROYPLAYERORGROUP\n");
                    DPMSG_DESTROYPLAYERORGROUP *pDestroyed = (DPMSG_DESTROYPLAYERORGROUP *)pPacket->GetData();
                    if (pDestroyed->dpId != ours_localPlayer11b4)
                    {
                        unsigned long connectionIndex;
                        pConnection = FindConnection(pDestroyed->dpId, &connectionIndex);
                        if (pConnection)
                        {
                            m_pNetMgr->DisconnectNotify(pConnection);
                            delete pConnection;
                            ours_connections1168.Remove(connectionIndex);
                        }
                    }
                }
                else if (pMessage->dwType == DPSYS_SESSIONLOST)
                {
                    DPMSG_SESSIONLOST *pLost = (DPMSG_SESSIONLOST *)pMessage;
                }
            }
            else
            {
                pConnection = FindConnection(fromPlayer, NULL);
                if (pConnection)
                {
                    pPacket->m_pSender = pConnection;
                    pPacket->m_DataLen = (D_WORD)dataSize;
                    return TRUE;
                }
            }
        }
        else
            return FALSE;
    }
}

// Client.exe 0x207b0 (502 bytes), Server.dll 0xa000 (219 bytes). In joined-client mode
// the native DirectPlay call filters from serverPlayer and to localPlayer with flags 6.
// Its destroy-message log call precedes the type test, so every SYSMSG sender logs this
// exact destroy literal, including system messages of other types.
BOOL CDPlayDriver2::ReceiveClient(CPacket *pPacket)
{
    // OURS: statement form of the Shogo 2.2 debug body (0x17f72): dataSize set once before the loop,
    // the packet buffer re-read through CPacket::GetData() at each use, one connection local, the
    // system-message branch first, and the failure return as the else of the result test.
    DWORD dataSize = 0x400;
    OursDPlayConn *pConnection;
    while (1)
    {
        DPID toPlayer = ours_localPlayer11b4;
        DPID fromPlayer = ours_serverPlayer11b8;
        HRESULT result = ours_directPlay3_117c->Receive(&fromPlayer, &toPlayer,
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
                    if (pDestroyed->dpId != ours_localPlayer11b4)
                    {
                        unsigned long connectionIndex;
                        pConnection = FindConnection(pDestroyed->dpId, &connectionIndex);
                        if (pConnection)
                        {
                            m_pNetMgr->DisconnectNotify(pConnection);
                            delete pConnection;
                            ours_connections1168.Remove(connectionIndex);
                        }
                    }
                }
            }
            else
            {
                pConnection = FindConnection(fromPlayer, NULL);
                if (pConnection)
                {
                    pPacket->m_DataLen = (D_WORD)dataSize;
                    pPacket->m_pSender = pConnection;
                    return TRUE;
                }
            }
        }
        else
            return FALSE;
    }
    return FALSE;
}

// Client.exe 0x209b0 (399 bytes), Server.dll 0xa0db (147 bytes). These are the only
// initial guards: native tests DirectPlay3 (+0x117c) and NetMgr (+0x48). The latter is
// inherited m_pNetMgr. It sets the server DPID before allocation and registers with NetMgr.
// A NetMgr failure deletes the allocation without notification. Native evidence: the
// inlined CMoArray Insert's FALSE exit joins the success return (Client je 0x420b18 ->
// mov eax,1), so the append result is not tested and the connection is not deleted there.
BOOL CDPlayDriver2::AddServerPlayerConnection()
{
    if(!ours_directPlay3_117c || !m_pNetMgr)
        return FALSE;

    ours_serverPlayer11b8 = DPID_SERVERPLAYER;
    OursDPlayConn *pConnection = new OursDPlayConn;
    pConnection->ours_playerIDa0 = ours_serverPlayer11b8;
    pConnection->m_pDriver = this;

    if(m_pNetMgr->NewConnectionNotify(pConnection))
    {
        ours_connections1168.Add(pConnection);
        return TRUE;
    }

    delete pConnection;
    return FALSE;
}

// Client.exe 0x20240 (51 bytes), Server.dll 0x9d40 (41 bytes), vtable slot 25.
BOOL CDPlayDriver2::GetPacket(CPacket *pPacket)
{
    if(!ours_directPlay3_117c)
        return FALSE;

    if(ours_hostMode11b0)
        return ReceiveHost(pPacket);

    return ReceiveClient(pPacket);
}


// OURS recovered lobby/TCP closure. Names of nonvirtual helpers are ours.

#include "de_memory.h"

void CDPlayDriver2::Update() {}

BOOL CDPlayDriver2::IsLobbyLaunched()
{
    void *settings = 0;
    return GetLobbyLaunchInfo(&settings);
}

// OURS: named HRESULT locals at the DP_OK tests reproduce the Server 0xa181 compare form.
DRESULT CDPlayDriver2::GetLobbyLaunchInfo(void **out)
{
    if (!out) return FALSE;
    ours_lobby_1180 = 0;
    HRESULT created = DirectPlayLobbyCreateA(0, &ours_lobby_1180, 0, 0, 0);
    if (created != DP_OK || !ours_lobby_1180)
        return FALSE;
    ours_lobby3_1184 = 0;
    HRESULT qiResult = ours_lobby_1180->QueryInterface(IID_IDirectPlayLobby3A,
        (void **)&ours_lobby3_1184);
    if (qiResult != DP_OK || !ours_lobby3_1184)
        return FALSE;
    if (ours_lobbySettings1188) {
        delete [] (BYTE*)ours_lobbySettings1188;
        ours_lobbySettings1188 = 0;
    }
    DWORD size = 0;
    HRESULT result = ours_lobby3_1184->GetConnectionSettings(0, 0, &size);
    if (result != DP_OK && result != DPERR_BUFFERTOOSMALL) {
        ours_lobby3_1184->Release();
        ours_lobby3_1184 = 0;
        return FALSE;
    }
    ours_lobbySettings1188 = (LPDPLCONNECTION)new BYTE[size];
    if (!ours_lobbySettings1188) {
        ours_lobby3_1184->Release();
        ours_lobby3_1184 = 0;
        return FALSE;
    }
    HRESULT settingsResult = ours_lobby3_1184->GetConnectionSettings(0, ours_lobbySettings1188, &size);
    if (settingsResult != DP_OK) {
        ours_lobby3_1184->Release();
        ours_lobby3_1184 = 0;
        return FALSE;
    }
    *out = ours_lobbySettings1188;
    return TRUE;
}

DRESULT CDPlayDriver2::HostLobbyLaunchSession(NetHost *host)
{
    // OURS: the second guard sits inside the first block (Server debug 0xa255 jne to the
    // common path; native 0xa26e jne 0xa2b6 skips both checks when the lobby is set).
    if (!ours_lobby3_1184) {
        void *settings;
        GetLobbyLaunchInfo(&settings);
        if (!ours_lobby3_1184)
            RETURN_ERROR(1, DPlayDriver2::HostLobbyLaunchSession, DE_ERROR);
    }
    if (!(ours_lobbySettings1188->dwFlags & DPLCONNECTION_CREATESESSION))
        RETURN_ERROR(1, DPlayDriver2::HostLobbyLaunchSession, DE_INVALIDPARAMS);
    // OURS: separate guards and one HRESULT local reused for both IDirectPlay results
    // (Server debug 0xa255 [ebp-4]; native zero-reg compares); ours_directPlay3_117c is zeroed before QI.
    HRESULT result;
    ours_directPlay2_1178 = 0;
    result = ours_lobby3_1184->Connect(0, &ours_directPlay2_1178, 0);
    if (result != DP_OK)
        RETURN_ERROR(1, DPlayDriver2::HostLobbyLaunchSession, DE_CANTINITDIRECTPLAY);
    if (!ours_directPlay2_1178)
        RETURN_ERROR(1, DPlayDriver2::HostLobbyLaunchSession, DE_CANTINITDIRECTPLAY);
    ours_directPlay3_117c = 0;
    result = ours_directPlay2_1178->QueryInterface(IID_IDirectPlay3A,
        (void **)&ours_directPlay3_117c);
    if (result != DP_OK)
        return 0;
    if (!ours_directPlay3_117c)
        return 0;
    return HostSession(host);
}

DRESULT CDPlayDriver2::JoinLobbyLaunchSession()
{
    if (!m_pNetMgr || !ours_lobby3_1184 || !ours_lobbySettings1188 ||
        !(ours_lobbySettings1188->dwFlags & DPLCONNECTION_JOINSESSION)) return FALSE;
    // OURS: each output interface is cleared before its call (Server debug 0x18700 and 0x1874f;
    // native zero stores before each call) and the HRESULT local is named.
    HRESULT result;
    ours_directPlay2_1178 = 0;
    result = ours_lobby3_1184->Connect(0, &ours_directPlay2_1178, 0);
    if (result != DP_OK || !ours_directPlay2_1178)
        return FALSE;
    ours_directPlay3_117c = 0;
    result = ours_directPlay2_1178->QueryInterface(IID_IDirectPlay3A,
        (void **)&ours_directPlay3_117c);
    if (result != DP_OK || !ours_directPlay3_117c)
        return FALSE;
    DeleteAndClearArray(ours_sessions50);   // Dynarray.h template; native Server out-of-line copy 0xa78e
    ours_state1158 = ours_currentSession5c.SetDesc(ours_lobbySettings1188->lpSessionDesc);
    ours_hostMode11b0 = FALSE;
    if (!AddServerPlayerConnection()) return FALSE;
    DPNAME name;
    memset(&name, 0, sizeof(name));
    name.dwSize = sizeof(name);
    name.lpszShortNameA = m_pNetMgr->m_PlayerName;
    // OURS: named HRESULT result compared with DP_OK (Server debug 0x18840 [ebp-0x14]; native zero-reg compare).
    result = ours_directPlay3_117c->CreatePlayer(&ours_localPlayer11b4, &name, 0, 0, 0, 0);
    return result == DP_OK;
}

DRESULT CDPlayDriver2::ConnectTCP(char *address)
{
    // OURS: statement form of the Shogo 2.2 debug body (0x18997): the provider count and both DirectPlay
    // results in named locals, the buffer size set after the lobby exists, and separate error guards
    // for the address and connection steps before the success return.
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
    result = lobby->CreateAddress(ours_guid119c, DPAID_INet, address,
        strlen(address), buffer, &size);
    lobby->Release();
    if (result != DP_OK)
        RETURN_ERROR(1, ConnectTCP, LT_CANTBINDTOPORT);
    if (!InitializeAddress(buffer, size))
        RETURN_ERROR(1, ConnectTCP, LT_CANTBINDTOPORT);
    return DE_OK;
}

// Client 0x21120: the second argument is present in the ABI but unused.
// Native result is JoinSession's DRESULT unchanged; ConnectTCP tests it as BOOL.
DRESULT CDPlayDriver2::InitializeAddress(void *address, DWORD size)
{
    // OURS: statement form of the Shogo 2.2 debug body (0x18b7e): one HRESULT local for the three
    // DirectPlay calls, the create guard merged and the QueryInterface guard split, and named locals
    // for the session count and the first session. Native Client81ae0 is the all-zero GUID, not
    // DPSPGUID_TCPIP87240; memcpy: Server /O1 calls it (push 0x10 + call), Client /O2 expands it inline.
    if (!address) return 0;
    GUID provider;
    memcpy(&provider, &GUID_NULL, sizeof(GUID));
    HRESULT result = DirectPlayCreate(&provider, &ours_directPlay1174, 0);
    if (result != DP_OK || !ours_directPlay1174)
        return 0;
    result = ours_directPlay1174->QueryInterface(IID_IDirectPlay3A, (void **)&ours_directPlay3_117c);
    if (result != DP_OK)
        return 0;
    if (!ours_directPlay3_117c)
        return 0;
    result = ours_directPlay3_117c->InitializeConnection(address, 0);
    if (result != DP_OK)
        return 0;
    long sessions = (long)EnumerateSessions();
    if (sessions <= 0)
        return 0;
    OursDPlaySession *pSession = ours_sessions50[0];
    if (!pSession)
        return 0;
    return JoinSession(pSession);
}
