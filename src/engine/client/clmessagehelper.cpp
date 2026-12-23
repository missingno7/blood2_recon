// Reconstructed source, not original Monolith source.
// Client message helper for object IDs and formatted HSTRINGs.
// Original file name unknown. Shogo Mac names CLMessageHelper(CClientMgr*).
// The interface follows the server's SLMessageHelper and the released LMessage.
// Client.exe 0x11c90-0x121e3; vtable 0x47f6f8.
#define __LT1_PACKET_MEMBERS__   // OURS: packet.h TU-context guard (full LT1 CPacket member set; Shogo Linux symbols)
#include <stdarg.h>
#include "lmessagehelper.h"
#include "servermgr_lt1.h"
#include "clientmgr_lt1.h"
#include "clmessagehelper.h"
#include "stringmgr.h"
#include "shellbind.h"



CLMessageHelper::CLMessageHelper(CClientMgr *pClientMgr)
{
    m_pClientMgr = pClientMgr;
}


DRESULT CLMessageHelper::ReadObjectFL(LMessageImpl *pMsg, DObject* &hObj)
{
    D_WORD id;

    hObj = NULL;
    id = pMsg->m_pPacket->ReadType((D_WORD)0);
    if(id != INVALID_OBJECTID)
        hObj = cm_FindObject(m_pClientMgr, id);

    return LT_OK;
}


DRESULT CLMessageHelper::WriteObject(LMessageImpl *pMsg, DObject *hObj)
{
    if(hObj)
        pMsg->m_pPacket->WriteType(hObj->m_ObjectID);
    else
        pMsg->m_pPacket->WriteType(INVALID_OBJECTID);

    return LT_OK;
}


DRESULT CLMessageHelper::WriteHStringArgList(LMessageImpl *pMsg, int messageCode, va_list *pList)
{
    int len;
    DBYTE *pBuffer;

    pBuffer = str_FormatString(sb_GetBindModule(m_pClientMgr->m_hShellModule), messageCode, pList, &len);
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


DRESULT CLMessageHelper::GetWorld(MainWorld_t* &pWorld)
{
    pWorld = NULL;
    if(m_pClientMgr->m_pCurShell)
        pWorld = m_pClientMgr->m_pCurShell->m_pWorld;

    return LT_OK;
}
