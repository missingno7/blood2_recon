// Evidence: Shogo Linux symbols and the S_Object.cpp retail region.
// Original header: s_Object.h (descendant filename); attribution details remain below.
// Seed/licence: descendants are structural evidence of unclear licence; no new seed text here.
// OURS: header text, comments and uncertain names are reconstruction work, not original source.
// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.
// s_Object.h -- server object helpers.  PARTIAL.
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Original file: C:\proj\DE\MiniServ\s_Object.h (path in the Shogo 2.2 debug server.dll).
// Seed: AVP2-Reconstructed include/s_object.h (inline sm_AllocateObjectOfClass).
// Verified: Blood II 2.1 Server.dll 0x19ea is this inline, emitted out of line (VC5 /Ob1 declined
//   to inline it, like the header's sb_Allocate at 0x1a1c) next to its first user, ClassMgr.cpp.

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

// The flags that keep an object in the world tree (LT1 value [STRICT CanOptimizeObject]; later released
// Blood II AppHeaders define it with this name).
#define FLAG_OPTIMIZEMASK   ((FLAG_VISIBLE)|(FLAG_SOLID)|(FLAG_TOUCH_NOTIFY)|\
                            (FLAG_RAYHIT)|(FLAG_FORCECLIENTUPDATE)|(FLAG_GOTHRUWORLD))

// Can the object be left out of the BSP? Inline here: Client.exe (/O2) inlines it into
// SMoveAbstract::CanOptimizeObject (0x5d810); Server.dll keeps an out-of-line COMDAT (0x1ed95) after its
// first user, sm_UpdateInBspStatus in S_Object.cpp [STRICT]. AVP2 has it in s_object.h.
inline BOOL CanOptimizeObject(DObject *pObj)
{
    return !pObj->sd->m_SFXMsg &&
        (!(pObj->m_Flags & FLAG_OPTIMIZEMASK) || (pObj->m_Flags & FLAG_FORCEOPTIMIZEOBJECT));
}

#endif  // __S_OBJECT_H__
