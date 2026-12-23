// Shared server object helpers.
// Original file C:\proj\DE\MiniServ\s_Object.h, named in Shogo debug assertions.
// Based in part on AVP2-Reconstructed include/s_object.h.
// Reconstructed source, not original Monolith source.

#ifndef __S_OBJECT_H__
#define __S_OBJECT_H__

#include "ServerMgr.h"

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

// The released Blood II headers give this name to the flags that keep an object in the tree.
#define FLAG_OPTIMIZEMASK   ((FLAG_VISIBLE)|(FLAG_SOLID)|(FLAG_TOUCH_NOTIFY)|\
                            (FLAG_RAYHIT)|(FLAG_FORCECLIENTUPDATE)|(FLAG_GOTHRUWORLD))

// Can the object be left out of the BSP? Server.dll 0x1ed95.
// Inlined into Client.exe SMoveAbstract::CanOptimizeObject at 0x5d810.
inline BOOL CanOptimizeObject(DObject *pObj)
{
    return !pObj->sd->m_SFXMsg &&
        (!(pObj->m_Flags & FLAG_OPTIMIZEMASK) || (pObj->m_Flags & FLAG_FORCEOPTIMIZEOBJECT));
}

#endif  // __S_OBJECT_H__
