// Shared server object helpers.
// Original file C:\proj\DE\MiniServ\s_Object.h, named in Shogo debug assertions.
// Based in part on AVP2-Reconstructed include/s_object.h.
// Reconstructed source, not original Monolith source.

#ifndef __S_OBJECT_H__
#define __S_OBJECT_H__

#include "ServerMgr.h"

DRESULT     CreateTheWorldObject(CServerMgr *pServerMgr);                          // 0x1ec6f
void        DeleteTheWorldObject(CServerMgr *pServerMgr);               // S_Object.cpp 0x1ed3b (S)
void        FullObjectUpdate(CServerMgr *pServerMgr, DObject *pObj);              // 0x1eed5
DRESULT     LoadObjects(CServerMgr *pServerMgr, DStream *pStream, char *pWorldName, DBOOL bAllObjects);  // 0x1f35a
void        AddObjectToRemoveList(CServerMgr *pServerMgr, DObject *pObj);         // 0x1f677
void        sm_SetObjectSpecialEffectMessage(CServerMgr *pServerMgr, DObject *pObj, CPacket *pPacket);  // 0x1f79d

inline LPBASECLASS sm_AllocateObjectOfClass(CServerMgr *pServerMgr, ClassDef *pClass)
{
    LPBASECLASS pObject;
    CClassData *pClassData;

    pClassData = static_cast<CClassData*>(pClass->m_pInternal[pServerMgr->m_ClassMgr.m_ClassIndex]);

    pObject = static_cast<LPBASECLASS>(sb_Allocate(&pClassData->m_ObjectBank));
    pObject->m_hObject = 0;
    pObject->m_pFirstAggregate = NULL;
    (pClass->m_ConstructFn)(pObject);

    return pObject;
}

// Can the object be left out of the BSP? Server.dll 0x1ed95.
// Inlined into Client.exe SMoveAbstract::CanOptimizeObject at 0x5d810.
inline BOOL CanOptimizeObject(DObject *pObj)
{
    return !pObj->sd->m_SFXMsg &&
        (!(pObj->m_Flags & FLAG_OPTIMIZEMASK) || (pObj->m_Flags & FLAG_FORCEOPTIMIZEOBJECT));
}

#endif  // __S_OBJECT_H__
