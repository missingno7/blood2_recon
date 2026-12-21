// slmessagehelper.cpp -- SLMessageHelper, the server's LMessageHelper: reads / writes object references
// (object ID, or serialize ID for save games) and formatted HSTRINGs for LMessageImpl.
// Blood II 2.1 Server.dll 0x28a96..0x28be5 (the whole TU; vtable 0x42bf0).
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Provenance: BINARY_DECOMPILED from Server.dll; statement structure cross-checked against the Shogo Linux
//   server.dll (GCC, unoptimized) bodies of the same methods. No seed text.
// Names: Shogo Linux symbols (class, methods, parameter types, sb_GetBindModule, str_FormatString,
//   str_FreeStringBuffer). File name: OURS (link order puts the TU between the sb_* shell binding
//   functions and SMoveAbstract.cpp, i.e. "sh..." < name < "SMoveAbstract").
#include <stdarg.h>
#include "lmessagehelper.h"
#include "servermgr_lt1.h"

// The object's serialize ID (save games): DObject +0x6a [STRICT ReadObjectFL / WriteObject] (ours: name).
#define OBJ_SERIALIZEID(pObj)   (*(D_WORD*)((DBYTE*)(pObj) + 0x6a))

// CPacket::m_ErrorFlags bit 0 [STRICT]: the message is being saved / loaded (object references go by
// serialize ID instead of object ID). Name ours.
#define PACKETFLAG_SAVING       1

struct ShellBindModule;
class CBindModuleType;
CBindModuleType*    sb_GetBindModule(ShellBindModule *pModule);     // 0x28a8f (shell binding TU)
DBYTE*              str_FormatString(CBindModuleType *hModule, int stringCode, va_list *marker, int *bufferLen);
void                str_FreeStringBuffer(DBYTE *pBuffer);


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

    if(pMsg->m_pPacket->m_ErrorFlags & PACKETFLAG_SAVING)
    {
        if(id != 0xFFFF)
        {
            for(i=0; i < NUM_OBJECTTYPES; i++)
            {
                pHead = &g_pServerMgr->m_ObjectMgr.m_ObjectLists[i].m_Head;
                for(pCur=pHead->m_pNext; pCur != pHead; pCur=pCur->m_pNext)
                {
                    pObj = (DObject*)pCur->m_pData;
                    if(OBJ_SERIALIZEID(pObj) == id)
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
        if(id != 0xFFFF && id < m_pServerMgr->m_ObjectMap.GetSize() &&
            m_pServerMgr->m_ObjectMap[id].m_nRecordType == RECORDTYPE_LTOBJECT)
        {
            hObj = (DObject*)m_pServerMgr->m_ObjectMap[id].m_pRecordData;
        }
    }

    return LT_OK;
}


DRESULT SLMessageHelper::WriteObject(LMessageImpl *pMsg, DObject *hObj)
{
    if(pMsg->m_pPacket->m_ErrorFlags & PACKETFLAG_SAVING)
    {
        if(hObj)
            pMsg->m_pPacket->WriteType(OBJ_SERIALIZEID(hObj));
        else
            pMsg->m_pPacket->WriteType((D_WORD)0xFFFF);
    }
    else
    {
        if(hObj)
            pMsg->m_pPacket->WriteType(hObj->m_ObjectID);
        else
            pMsg->m_pPacket->WriteType((D_WORD)0xFFFF);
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
