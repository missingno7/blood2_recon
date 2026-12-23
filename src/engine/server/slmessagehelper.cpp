// Writes and reads object references and formats HSTRINGs for server messages.
// Original file name unknown. OURS: file name.
// Class and method names follow Shogo Linux symbols. Server.dll vtable 0x42bf0.
// Reconstructed source, not original Monolith source.
#include <stdarg.h>
#include "lmessagehelper.h"
#include "servermgr_lt1.h"
#include "quat_lt1.h"
#include "shellbind.h"

// OURS: flag name. Saved messages use serialize IDs in place of live object IDs.

#include "stringmgr.h"
#include "StdLith.h"		// later engine versions include it in bdefs.h; OURS: this position


SLMessageHelper::SLMessageHelper(CServerMgr *pServerMgr)
{
    m_pServerMgr = pServerMgr;
}


DRESULT SLMessageHelper::ReadObjectFL(LMessageImpl *pMsg, DObject* &hObj)
{
    D_WORD id;
    DDWORD i;
    DLink *pCur, *pHead;
    DObject *pObj;

    hObj = NULL;
    id = pMsg->m_pPacket->ReadType((D_WORD)0);

    if(pMsg->m_pPacket->m_Flags & PACKETFLAG_SAVING)
    {
        if(id != INVALID_OBJECTID)
        {
            for(i=0; i < NUM_OBJECTTYPES; i++)
            {
                pHead = &g_pServerMgr->m_ObjectMgr.m_ObjectLists[i].m_Head;
                for(pCur=pHead->m_pNext; pCur != pHead; pCur=pCur->m_pNext)
                {
                    pObj = (DObject*)pCur->m_pData;
                    if(pObj->m_SerializeID == id)
                    {
                        hObj = pObj;
                        break;
                    }
                }
            }
        }
    }
    else
    {
        if(id != INVALID_OBJECTID && id < m_pServerMgr->m_ObjectMap.GetSize() &&
            m_pServerMgr->m_ObjectMap[id].m_nRecordType == RECORDTYPE_LTOBJECT)
        {
            hObj = (DObject*)m_pServerMgr->m_ObjectMap[id].m_pRecordData;
        }
    }

    return LT_OK;
}


DRESULT SLMessageHelper::WriteObject(LMessageImpl *pMsg, DObject *hObj)
{
    if(pMsg->m_pPacket->m_Flags & PACKETFLAG_SAVING)
    {
        if(hObj)
            pMsg->m_pPacket->WriteType(hObj->m_SerializeID);
        else
            pMsg->m_pPacket->WriteType(INVALID_OBJECTID);
    }
    else
    {
        if(hObj)
            pMsg->m_pPacket->WriteType(hObj->m_ObjectID);
        else
            pMsg->m_pPacket->WriteType(INVALID_OBJECTID);
    }

    return LT_OK;
}


DRESULT SLMessageHelper::WriteHStringArgList(LMessageImpl *pMsg, int messageCode, va_list *pList)
{
    int len;
    DBYTE *pBuffer;

    pBuffer = str_FormatString(sb_GetBindModule(m_pServerMgr->m_ClassMgr.m_hShellModule), messageCode,
        pList, &len);
    if(pBuffer)
    {
        pMsg->m_pPacket->WriteType((D_WORD)len);
        pMsg->m_pPacket->WriteRaw(pBuffer, (D_WORD)len);
        str_FreeStringBuffer(pBuffer);
    }
    else
    {
        pMsg->m_pPacket->WriteType((D_WORD)0);
    }

    return LT_OK;
}


DRESULT SLMessageHelper::GetWorld(MainWorld_t* &pWorld)
{
    pWorld = m_pServerMgr->m_pWorld;
    return LT_OK;
}
