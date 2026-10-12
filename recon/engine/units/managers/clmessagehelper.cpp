// clmessagehelper.cpp -- CLMessageHelper, the client's LMessageHelper: object references by object ID and
// formatted HSTRINGs (from the client shell's string resources) for LMessageImpl.
// Blood II 2.1 Client.exe 0x11c90..0x121e3 (the whole TU; vtable 0x47f6f8).
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Provenance: BINARY_DECOMPILED from Client.exe, shaped after the server's SLMessageHelper (slmessagehelper.cpp):
//   no save-game serialize IDs on the client; objects come from cm_FindObject; the world is the current
//   shell's. Names: Mac Shogo CLMessageHelper(CClientMgr*); methods as LMessageHelper. File name: OURS (link
//   order ClientShell.cpp < this < cmoveabstract.cpp).
#define __LT1_PACKET_MEMBERS__   // OURS: packet.h TU-context guard (full LT1 CPacket member set; Shogo Linux symbols)
#include <stdarg.h>
#include "lmessagehelper.h"
#include "servermgr_lt1.h"
#include "clientmgr_lt1.h"
#include "clmessagehelper.h"

struct ShellBindModule;
class CBindModuleType;
CBindModuleType*    sb_GetBindModule(ShellBindModule *pModule);
DBYTE*              str_FormatString(CBindModuleType *hModule, int stringCode, va_list *marker, int *bufferLen);
void                str_FreeStringBuffer(DBYTE *pBuffer);


CLMessageHelper::CLMessageHelper(CClientMgr *pClientMgr)
{
    m_pClientMgr = pClientMgr;
}


DRESULT CLMessageHelper::ReadObjectFL(LMessageImpl *pMsg, DObject* &hObj)
{
    D_WORD id;

    hObj = NULL;
    id = pMsg->m_pPacket->ReadType((D_WORD)0);
    if(id != 0xFFFF)
        hObj = cm_FindObject(m_pClientMgr, id);

    return LT_OK;
}


DRESULT CLMessageHelper::WriteObject(LMessageImpl *pMsg, DObject *hObj)
{
    if(hObj)
        pMsg->m_pPacket->WriteType(hObj->m_ObjectID);
    else
        pMsg->m_pPacket->WriteType((D_WORD)0xFFFF);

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
