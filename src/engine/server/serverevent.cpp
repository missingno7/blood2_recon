// Server events. Jupiter and AVP2-Reconstructed name serverevent.cpp.
// The Linux build of Shogo has this function in a file of its own.
// Based on AVP2-Reconstructed src/server/serverevent.cpp. Reconstructed source, not original Monolith source.
#include "servermgr_lt1.h"
#include "quat_lt1.h"

// Client.exe 0x55120, Server.dll 0x25cdc.
void CServerEvent::DecrementRefCount()
{
    DLink *pCur, *pNext;
    ClientStructNode *pNode;

    --m_RefCount;
    if(m_RefCount == 0)
    {
        pCur = m_ClientStructNodeList.m_Head.m_pNext;
        while(pCur != &m_ClientStructNodeList.m_Head)
        {
            pNext = pCur->m_pNext;
            pNode = (ClientStructNode *)pCur->m_pData;
            sb_Free(&g_pServerMgr->m_ClientStructNodeBank, pNode);
            pCur = pNext;
        }

        dl_InitList(&m_ClientStructNodeList);
        sb_Free(&g_pServerMgr->m_ServerEventBank, this);
    }
}
