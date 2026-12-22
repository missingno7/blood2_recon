// OURS: reconstructed from GameSpyMgr.obj in the released Blood II library.
// Public names and member layout come from the released GameSpyMgr.h.

#include "GameSpyMgr.h"
#include <mmsystem.h>

void gs_encrypt(unsigned char*, int, const char*);
void gs_encode(unsigned char*, int, char*);

static char s_sLine[1024] = "";
static char* s_pCur = NULL;
static BOOL s_bDataReady = FALSE;

void MyTrace(const char*, ...)
{
}

BOOL CGameSpyMgr::Init(const char* sGameName, const char* sGameVer,
                       const char* sGameKey, int nGameLoc, int nGamePort,
                       int nSpyPort, DWORD dwFlags)
{
    if (!sGameName) return FALSE;
    if (!sGameVer) return FALSE;
    if (!sGameKey) return FALSE;

    m_sGameName = sGameName;
    m_sGameVer = sGameVer;
    m_sGameKey = sGameKey;
    m_dwGamePort = nGamePort;
    m_dwSpyPort = nSpyPort;
    m_dwFlags = dwFlags;
    m_sGameLoc.Format("%i", nGameLoc);
    m_sGameSpyAddr.Format("master%i.gamespy.com", nGameLoc);

    s_bDataReady = FALSE;
    if (!AfxSocketInit()) return FALSE;
    if (!m_socket.Create(m_dwSpyPort, SOCK_DGRAM))
    {
        TraceSocketError();
        return FALSE;
    }

    return TRUE;
}

void CGameSpyMgr::Term()
{
    m_socket.Close();
    Clear();
}

void CGameSpyMgr::StartResponse(const char* sAddr, DWORD dwPort)
{
    m_sResponseAddr = sAddr;
    m_dwResponsePort = dwPort;
    m_sResponse[0] = '\0';
    m_nPacket = 1;
    MyTrace("Starting a new response to %s on port# %lu\n", sAddr, dwPort);
}

void CGameSpyMgr::SendResponse()
{
    if (!m_nPacket && !strlen(m_sResponse)) return;
    if ((int)strlen(m_sResponse) + 50 < MAX_RESPONSE) return;

    AddResponseQueryID();
    ++m_nPacket;
    MyTrace("Sending response:\n");
    MyTrace("%s\n", m_sResponse);
    SendSocketString(m_sResponseAddr, m_dwResponsePort, m_sResponse);
    m_sResponse[0] = '\0';
}

void CGameSpyMgr::FlushResponse()
{
    if (m_nPacket <= 1 && !strlen(m_sResponse))
    {
        ++m_nPacket;
        ++m_dwQueryID;
        return;
    }

    strcat(m_sResponse, "\\final\\");
    AddResponseQueryID();
    ++m_nPacket;
    ++m_dwQueryID;
    MyTrace("Flushing response:\n");
    MyTrace("%s\n", m_sResponse);
    SendSocketString(m_sResponseAddr, m_dwResponsePort, m_sResponse);
    m_sResponse[0] = '\0';
}

void CGameSpyMgr::SendResponseInfo(const char* sKey, const char* sValue)
{
    if (!sKey || !sValue) return;

    int ours_responseSize = strlen(m_sResponse) + 50;
    int ours_keyLength = strlen(sKey);
    int ours_valueLength = strlen(sValue);
    if (ours_responseSize + (ours_keyLength + ours_valueLength) >= MAX_RESPONSE)
        SendResponse();

    strcat(m_sResponse, "\\");
    strcat(m_sResponse, sKey);
    strcat(m_sResponse, "\\");
    strcat(m_sResponse, sValue);
}

void CGameSpyMgr::SendResponseInfo(const char* sKey, int nValue)
{
    char ours_value[32];
    sprintf(ours_value, "%i", nValue);
    SendResponseInfo(sKey, ours_value);
}

void CGameSpyMgr::AddResponseQueryID()
{
    char ours_queryID[32];
    if (m_dwQueryID > 1000)
        m_dwQueryID = 1;

    sprintf(ours_queryID, "%i.%i", m_dwQueryID, m_nPacket);
    strcat(m_sResponse, "\\");
    strcat(m_sResponse, "queryid");
    strcat(m_sResponse, "\\");
    strcat(m_sResponse, ours_queryID);
}

int CGameSpyMgr::Update()
{
    UpdateHeartbeat();

    CGameSpyQueryInfo ours_queryInfo;
    int ours_queryCount = 0;
    BOOL ours_gotQuery = GetNextQuery(&ours_queryInfo);
    while (ours_gotQuery)
    {
        if (OnQuery(&ours_queryInfo))
            ++ours_queryCount;
        ours_queryInfo.Clear();
        ours_gotQuery = GetNextQuery(&ours_queryInfo);
    }
    return ours_queryCount;
}

BOOL CGameSpyMgr::GetNextQuery(CGameSpyQueryInfo* pQueryInfo)
{
    if (!pQueryInfo) return FALSE;
    if (!s_bDataReady) return FALSE;
    s_bDataReady = FALSE;

    char ours_data[512] = "";
    UINT ours_port = 0;
    CString ours_addr;
    int ours_length = m_socket.ReceiveFrom(ours_data, 500, ours_addr, ours_port);
    if (ours_length == SOCKET_ERROR)
    {
        TraceSocketError();
        return FALSE;
    }
    if (ours_length <= 0) return FALSE;
    if (ours_length > 500) return FALSE;

    ours_data[ours_length] = '\0';
    pQueryInfo->SetAddr(ours_addr);
    pQueryInfo->SetPort(ours_port);
    pQueryInfo->SetData(ours_data);
    return TRUE;
}

BOOL CGameSpyMgr::OnQuery(CGameSpyQueryInfo* pQueryInfo)
{
    if (!pQueryInfo) return FALSE;
    if (!pQueryInfo->IsValid()) return FALSE;

    StartResponse(pQueryInfo->GetAddr(), pQueryInfo->GetPort());
    CString ours_data = pQueryInfo->GetData();
    CString ours_token = GetFirstQueryToken(ours_data);
    while (!ours_token.IsEmpty())
    {
        if (ours_token == "echo")
        {
            CString ours_query = GetNextQueryToken();
            if (!ours_query.IsEmpty()) OnEchoQuery(ours_query);
        }
        else if (ours_token == "secure")
        {
            CString ours_value = GetNextQueryToken();
            if (!ours_value.IsEmpty()) OnSecureQuery(ours_value);
        }
        else if (ours_token == "basic")
            OnBasicQuery();
        else if (ours_token == "info")
            OnInfoQuery();
        else if (ours_token == "rules")
            OnRulesQuery();
        else if (ours_token == "players")
            OnPlayersQuery();
        else if (ours_token == "status")
            OnStatusQuery();
        else
            MyTrace("Unknown query token: %s\n", (const char*)ours_token);

        ours_token = GetNextQueryToken();
    }

    FlushResponse();
    return TRUE;
}

BOOL CGameSpyMgr::OnQuery(char* sAddr, DWORD dwPort, char* sData, int)
{
    if (!sAddr) return FALSE;
    if (!sData) return FALSE;

    CGameSpyQueryInfo ours_queryInfo;
    ours_queryInfo.SetAddr(sAddr);
    ours_queryInfo.SetPort(dwPort);
    ours_queryInfo.SetData(sData);
    return OnQuery(&ours_queryInfo);
}

BOOL CGameSpyMgr::OnEchoQuery(const char* sQuery)
{
    if (!sQuery) return FALSE;
    SendResponseInfo("echo", sQuery);
    return TRUE;
}

BOOL CGameSpyMgr::OnSecureQuery(const char* sValue)
{
    if (!sValue) return FALSE;

    unsigned char ours_data[64];
    strcpy((char*)ours_data, sValue);
    gs_encrypt(ours_data, VALIDATE_SIZE, m_sGameKey);
    char ours_output[64] = "";
    gs_encode(ours_data, VALIDATE_SIZE, ours_output);
    SendResponseInfo("validate", ours_output);
    return TRUE;
}

BOOL CGameSpyMgr::OnBasicQuery()
{
    SendResponseInfo("gamename", m_sGameName);
    SendResponseInfo("gamever", m_sGameVer);
    SendResponseInfo("location", m_sGameLoc);
    return TRUE;
}

BOOL CGameSpyMgr::OnStatusQuery()
{
    OnBasicQuery();
    OnInfoQuery();
    OnRulesQuery();
    OnPlayersQuery();
    return TRUE;
}

BOOL CGameSpyMgr::UpdateHeartbeat()
{
    static DWORD timeLastUpdate = 0;
    DWORD ours_now = timeGetTime();
    DWORD ours_elapsed = ours_now - timeLastUpdate;
    timeLastUpdate = ours_now;
    if (ours_elapsed >= m_timerHeartbeat)
    {
        m_timerHeartbeat = TIMER_HEARTBEAT;
        StartResponse(m_sGameSpyAddr, 27900);
        DWORD ours_port = m_dwSpyPort;
        if (UseGamePortForHeartbeat())
            ours_port = m_dwGamePort;
        SendResponseInfo("heartbeat", (int)ours_port);
        SendResponseInfo("gamename", m_sGameName);
        FlushResponse();
        return TRUE;
    }

    m_timerHeartbeat -= ours_elapsed;
    return FALSE;
}

CString CGameSpyMgr::GetFirstQueryToken(const char* sQuery)
{
    if (!sQuery) return "";
    strcpy(s_sLine, sQuery);
    s_pCur = s_sLine;
    return GetNextQueryToken();
}

CString CGameSpyMgr::GetNextQueryToken()
{
    if (!s_sLine[0]) return "";
    if (!s_pCur || !*s_pCur) return "";
    while (*s_pCur < 32 || *s_pCur > 200 || *s_pCur == '\\')
    {
        ++s_pCur;
        if (!*s_pCur) return "";
    }

    CString ours_token;
    while (*s_pCur >= 32 && *s_pCur <= 200 && *s_pCur != '\\')
    {
        ours_token += *s_pCur;
        ++s_pCur;
    }
    return ours_token;
}

BOOL CGameSpyMgr::SendSocketString(const char* sAddr, DWORD dwPort,
                                   const char* sText, int nLength)
{
    if (!sText) return FALSE;
    if (!sAddr) return FALSE;
    if (nLength < 0) nLength = strlen(sText);

    if (m_pSender)
    {
        m_pSender->SendTo(sText, nLength, sAddr, dwPort);
        return TRUE;
    }

    if (m_socket.SendTo(sText, nLength, dwPort, sAddr) == SOCKET_ERROR)
    {
        TraceSocketError();
        return FALSE;
    }
    return TRUE;
}

void CGameSpyMgr::TraceSocketError()
{
}

void CGameSpySocket::OnReceive(int nErrorCode)
{
    if (!nErrorCode) s_bDataReady = TRUE;
    CAsyncSocket::OnReceive(nErrorCode);
}
