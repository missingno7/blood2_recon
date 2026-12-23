// Reconstructed source, not original Monolith source.
// Object and HSTRING serialization for network messages.
// Original header name unknown. Shogo Linux symbols supply the class and method names.
// Include this before servermgr_lt1.h to select this SLMessageHelper declaration.

#ifndef __LMESSAGEHELPER_H__
#define __LMESSAGEHELPER_H__

#include <stdarg.h>
#include "de_codes.h"

class CServerMgr;
class DObject;
class LMessageImpl;
struct MainWorld_t;


// Resolves message objects, world positions and formatted strings in the owning engine context.
class LMessageHelper
{
public:
    virtual DRESULT ReadObjectFL(LMessageImpl *pMsg, DObject* &hObj)=0;
    virtual DRESULT WriteObject(LMessageImpl *pMsg, DObject *hObj)=0;
    virtual DRESULT WriteHStringArgList(LMessageImpl *pMsg, int messageCode, va_list *pList)=0;
    virtual DRESULT GetWorld(MainWorld_t* &pWorld)=0;
};


class SLMessageHelper : public LMessageHelper
{
public:
                    SLMessageHelper(CServerMgr *pServerMgr);

    virtual DRESULT ReadObjectFL(LMessageImpl *pMsg, DObject* &hObj);
    virtual DRESULT WriteObject(LMessageImpl *pMsg, DObject *hObj);
    virtual DRESULT WriteHStringArgList(LMessageImpl *pMsg, int messageCode, va_list *pList);
    virtual DRESULT GetWorld(MainWorld_t* &pWorld);

    CServerMgr      *m_pServerMgr;  // +0x04
};


#endif  // __LMESSAGEHELPER_H__
