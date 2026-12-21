// server_interface.cpp -- the ServerInterface given to the server application (CreateServer/DeleteServer).
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: C:\proj\DE\win\server_interface.cpp (ASSERT path "!m_bUpdating" in the Shogo 2.2
//   debug server.dll). Interface: the released Blood II Misc/server_interface.h.
// Names: class MyServerInterface, global g_ServerInterface and every method/callee name agree with the
//   symbolised Shogo Linux server.dll (SIBLING_SYMBOL); RETURN_ERROR names are the original strings of
//   Blood II 2.1 Server.dll (they print "ServerInterface::..." and mix LT_ and DE_ code names).
// Seed: Jupiter runtime/kernel/src/server_interface.cpp (later generation: CLTServerInterface with a
//   global server manager and critical-section guard) -- statement shapes only. Back-evolved to 2.1:
//   the interface object owns the CServerMgr pointer (m_pServerMgr, +4) and an m_bUpdating flag (+8);
//   console calls go to the server's own ConsoleState; drivers come from the server's CNetMgr.
// Verified (Blood II 2.1 Server.dll, strict): see manifest.json. CServerMgr's constructor/destructor
//   (inline COMDATs first emitted by this file, 0x20f30/0x2106e) are the ServerMgr.h inlines.
// Ours: comments; member names m_pServerMgr/m_bUpdating (the ASSERT confirms m_bUpdating).

#define __SERVERMGR_INLINES__       // OURS: TU-context guard (servermgr_lt1.h: inline CServerMgr ctor/dtor)
#include "bdefs.h"
#include "ServerMgr.h"


struct FileEntry_t;
FileEntry_t* sf_GetFileList(ServerFileMgr *pFileMgr, char *pDirName);
void ic_FreeFileList(FileEntry_t *pList);
DRESULT sm_HandleCommand(ConsoleState *pState, char *pCommand);   // OURS (name, signature): Server.dll 0x1db8d
float time_GetTime();

int dsi_Init();
void dsi_Term();


class MyServerInterface : public ServerInterface
{
public:

                    MyServerInterface()
        {
                        m_bUpdating = FALSE;
                        m_pServerMgr = NULL;
        }

                    ~MyServerInterface()
        {
        }

    DRESULT         SetAppHandler(ServerAppHandler *pHandler);
    DRESULT         RunConsoleString(char *pStr);
    DRESULT         GetConsoleVar(char *pName, HCONSOLEVAR *hVar, char *pDefaultVal);
    DRESULT         GetVarValueFloat(HCONSOLEVAR hVar, float *val);
    DRESULT         GetVarValueString(HCONSOLEVAR hVar, char *pStr, DDWORD maxLen);
    DRESULT         LoadConfigFile(char *pFilename);
    DRESULT         SaveConfigFile(char *pFilename);
    DRESULT         SendToServerShell(char *pInfo);
    DBOOL           AddResources(char **pResources, DDWORD nResources);
    FileEntry*      GetFileList(char *pDirName);
    void            FreeFileList(FileEntry *pList);
    DBOOL           StartWorld(StartGameRequest *pRequest);
    int             GetNumClients();
    DBOOL           GetClientName(int index, char *pName, int maxChars);
    DBOOL           GetClientInfo(int index, ClientInfo* pInfo);
    DBOOL           BootClient(DDWORD dwClientID);
    int             GetErrorCode();
    void            GetErrorString(char *pString, int maxLen);
    DBOOL           Update(long flags);
    DBOOL           InitNetworking(char *pDriver, DDWORD dwFlags);
    DBOOL           GetServiceList(NetService *&pListHead);
    DBOOL           FreeServiceList(NetService *pListHead);
    DBOOL           SelectService(HNETSERVICE hNetService);
    DBOOL           UpdateSessionName(const char* sName);
    DBOOL           HostGame(NetHost* pHostInfo);
    DBOOL           GetTcpIpAddress(char* sAddress, DDWORD dwBufferSize, unsigned short &hostPort);
    DRESULT         SendTo(const void *pData, DDWORD len, const char *sAddr, DDWORD port);

    CServerMgr      *m_pServerMgr;
    BOOL            m_bUpdating;
};

MyServerInterface g_ServerInterface;


DRESULT MyServerInterface::RunConsoleString(char *pStr)
{
    if(!m_pServerMgr)
    {
        RETURN_ERROR(1, ServerInterface::RunConsoleString, LT_NOTINITIALIZED);
    }

    return sm_HandleCommand(&m_pServerMgr->m_ConsoleState, pStr);
}


DRESULT MyServerInterface::GetConsoleVar(char *pName, HCONSOLEVAR *hVar, char *pDefaultVal)
{
    DECommandVar *pVar;
    char tempStr[256];

    if(!hVar)
    {
        RETURN_ERROR(1, ServerInterface::GetConsoleVar, DE_INVALIDPARAMS);
    }

    *hVar = NULL;
    if(!m_pServerMgr)
    {
        RETURN_ERROR(1, ServerInterface::GetConsoleVar, LT_NOTINITIALIZED);
    }

    if(pVar = cc_FindConsoleVar(&m_pServerMgr->m_ConsoleState, pName))
    {
        *hVar = (HCONSOLEVAR)pVar;
        return LT_OK;
    }
    else if(pDefaultVal)
    {
        sprintf(tempStr, "%s \"%s\"", pName, pDefaultVal);
        cc_HandleCommand2(&m_pServerMgr->m_ConsoleState, tempStr, CC_NOCOMMANDS);
        if(pVar = cc_FindConsoleVar(&m_pServerMgr->m_ConsoleState, pName))
        {
            *hVar = (HCONSOLEVAR)pVar;
            return DE_FINISHED;
        }
        else
        {
            return LT_ERROR;
        }
    }
    else
    {
        return DE_NOTFOUND;
    }
}


DRESULT MyServerInterface::GetVarValueFloat(HCONSOLEVAR hVar, float *val)
{
    DECommandVar *pVar;

    if(hVar && val)
    {
        pVar = (DECommandVar*)hVar;
    *val = pVar->floatVal;
    return LT_OK;
}

    RETURN_ERROR(1, ServerInterface::GetVarValueFloat, DE_INVALIDPARAMS);
    }


DRESULT MyServerInterface::GetVarValueString(HCONSOLEVAR hVar, char *pStr, DDWORD maxLen)
{
    DECommandVar *pVar;

    if(hVar && pStr && maxLen)
    {
        pVar = (DECommandVar*)hVar;
        strncpy(pStr, pVar->pStringVal, maxLen-1);
        pStr[maxLen-1] = 0;
    return LT_OK;
}

    RETURN_ERROR(1, ServerInterface::GetVarValueString, DE_INVALIDPARAMS);
}


DRESULT MyServerInterface::LoadConfigFile(char *pFilename)
{
    if(!m_pServerMgr)
    {
        RETURN_ERROR(1, ServerInterface::LoadConfigFile, LT_NOTINITIALIZED);
    }

    if(cc_RunConfigFile(&m_pServerMgr->m_ConsoleState, pFilename, 0, VARFLAG_SAVE))
        return LT_OK;
    else
        return LT_ERROR;
}


DRESULT MyServerInterface::SaveConfigFile(char *pFilename)
{
    if(!m_pServerMgr)
    {
        RETURN_ERROR(1, ServerInterface::SaveConfigFile, LT_NOTINITIALIZED);
    }

    if(cc_SaveConfigFile(&m_pServerMgr->m_ConsoleState, pFilename))
        return LT_OK;
    else
        return LT_ERROR;
}


DRESULT MyServerInterface::SetAppHandler(ServerAppHandler *pHandler)
{
    if(!m_pServerMgr)
    {
        RETURN_ERROR(1, ServerInterface::SetAppHandler, LT_NOTINITIALIZED);
    }

    m_pServerMgr->m_pServerAppHandler = pHandler;
    return LT_OK;
}


DRESULT MyServerInterface::SendToServerShell(char *pInfo)
{
    ServerShellDE *pShell;

    if(!m_pServerMgr)
    {
        RETURN_ERROR(1, ServerInterface::SendToServerShell, LT_NOTINITIALIZED);
    }

    pShell = m_pServerMgr->m_ClassMgr.m_pServerShell;
    if(pShell)
    {
        return pShell->ServerAppMessageFn(pShell, pInfo);
    }
    else
    {
        return DE_NOTFOUND;
	}
}


DBOOL MyServerInterface::AddResources(char **pResources, DDWORD nResources)
{
    if(!m_pServerMgr)
        return FALSE;

    return m_pServerMgr->AddResources(pResources, nResources);
}


FileEntry* MyServerInterface::GetFileList(char *pDirName)
{
    if(!m_pServerMgr)
        return NULL;

    return (FileEntry*)sf_GetFileList(&m_pServerMgr->m_FileMgr, pDirName);
}


void MyServerInterface::FreeFileList(FileEntry *pList)
{
    ic_FreeFileList((FileEntry_t*)pList);
}


DBOOL MyServerInterface::StartWorld(StartGameRequest *pRequest)
{
    if(!m_pServerMgr)
        return FALSE;

    m_pServerMgr->SetGameInfo(pRequest->m_pGameInfo, pRequest->m_GameInfoLen);
    return m_pServerMgr->DoStartWorld(pRequest->m_WorldName, 3, time_GetTime()) == LT_OK;
}


int MyServerInterface::GetNumClients()
{
    if(!m_pServerMgr)
        return 0;

    return m_pServerMgr->GetNumClients();
}


DBOOL MyServerInterface::GetClientName(int index, char *pName, int maxChars)
{
    if(!m_pServerMgr)
        return FALSE;

    return m_pServerMgr->GetPlayerName(index, pName, maxChars);
}


DBOOL MyServerInterface::GetClientInfo(int index, ClientInfo* pInfo)
{
    if(!m_pServerMgr)
        return FALSE;

    return m_pServerMgr->GetPlayerInfo(index, pInfo);
}


DBOOL MyServerInterface::BootClient(DDWORD dwClientID)
{
    if(!m_pServerMgr)
        return FALSE;

    return m_pServerMgr->BootPlayer(dwClientID);
}


int MyServerInterface::GetErrorCode()
{
    if(!m_pServerMgr)
        return -1;

    return m_pServerMgr->GetErrorCode();
}


void MyServerInterface::GetErrorString(char *pString, int maxLen)
{
    if(!m_pServerMgr)
    {
        pString[0] = 0;
        return;
    }

    m_pServerMgr->GetErrorString(pString, maxLen);
}


DBOOL MyServerInterface::Update(long flags)
{
    DBOOL bRet;

    if(!m_pServerMgr)
        return FALSE;

    ASSERT(!m_bUpdating);
    m_bUpdating = TRUE;
    bRet = m_pServerMgr->Update(flags, time_GetTime());
    m_bUpdating = FALSE;

    return bRet;
}


DBOOL MyServerInterface::InitNetworking(char *pDriver, DDWORD dwFlags)
{
    if(!m_pServerMgr)
        return FALSE;

    m_pServerMgr->m_NetMgr.InitDrivers();
    return TRUE;
}


DBOOL MyServerInterface::GetServiceList(NetService *&pListHead)
{
    return m_pServerMgr->m_NetMgr.GetServiceList(pListHead) == LT_OK;
}


DBOOL MyServerInterface::FreeServiceList(NetService *pListHead)
{
    return m_pServerMgr->m_NetMgr.FreeServiceList(pListHead) == LT_OK;
}


DBOOL MyServerInterface::SelectService(HNETSERVICE hNetService)
{
    return m_pServerMgr->m_NetMgr.SelectService(hNetService) == LT_OK;
}


DBOOL MyServerInterface::UpdateSessionName(const char* sName)
{
    return m_pServerMgr->m_NetMgr.SetSessionName(sName) == LT_OK;
}


DBOOL MyServerInterface::HostGame(NetHost* pHostInfo)
{
    if(!m_pServerMgr)
        return FALSE;

    if(!pHostInfo)
        return FALSE;

    if(!m_pServerMgr->m_NetMgr.m_pMainDriver)
        return FALSE;

    if(m_pServerMgr->m_NetMgr.m_pMainDriver->HostSession(pHostInfo) != LT_OK)
        return FALSE;

    return TRUE;
}


DBOOL MyServerInterface::GetTcpIpAddress(char* sAddress, DDWORD dwBufferSize, unsigned short &hostPort)
{
    if(!m_pServerMgr)
        return FALSE;

    return m_pServerMgr->m_NetMgr.GetLocalIpAddress(sAddress, dwBufferSize, hostPort) == LT_OK;
}


DRESULT MyServerInterface::SendTo(const void *pData, DDWORD len, const char *sAddr, DDWORD port)
{
    DDWORD i;
    CBaseDriver *pDriver;

    for(i=0; i < m_pServerMgr->m_NetMgr.m_Drivers.GetSize(); i++)
    {
        pDriver = m_pServerMgr->m_NetMgr.m_Drivers[i];
        if(pDriver->m_DriverFlags & NETDRIVER_TCPIP)
        {
            return pDriver->SendTcpIp(pData, len, sAddr, port);
        }
    }

    return LT_NOTINITIALIZED;
}


// ------------------------------------------------------------------------- //
// Exported functions.
// ------------------------------------------------------------------------- //

extern "C"
{
    __declspec(dllexport) SI_CREATESTATUS CreateServer(int version, DGUID &appGuid, ServerInterface **ppServer);
    __declspec(dllexport) void DeleteServer();
}


SI_CREATESTATUS CreateServer(int version, DGUID &appGuid, ServerInterface **ppServer)
{
    int status;

    *ppServer = NULL;

    if(g_ServerInterface.m_pServerMgr)
        return SI_ALREADYINSTANCED;

    if(version != SI_VERSION)
        return SI_INVALIDVERSION;

    status = dsi_Init();
    if(status != 0)
    {
        if(status == 1)
            return SI_CANTLOADRESOURCEMODULE;
        else
            return SI_ERRORINITTING;
    }

    g_ServerInterface.m_pServerMgr = new CServerMgr;
    if(g_ServerInterface.m_pServerMgr)
    {
        if(g_ServerInterface.m_pServerMgr->Init())
        {
            g_ServerInterface.m_pServerMgr->m_NetMgr.m_guidApp = appGuid;
            *ppServer = &g_ServerInterface;
            return SI_OK;
        }

        if(g_ServerInterface.m_pServerMgr)
            delete g_ServerInterface.m_pServerMgr;

        g_ServerInterface.m_pServerMgr = NULL;
    }

        dsi_Term();
        return SI_ERRORINITTING;
    }


void DeleteServer()
    {
    if(g_ServerInterface.m_pServerMgr)
    {
        g_ServerInterface.m_pServerMgr->Term();
        delete g_ServerInterface.m_pServerMgr;
        g_ServerInterface.m_pServerMgr = NULL;
        dsi_Term();
    }
}
