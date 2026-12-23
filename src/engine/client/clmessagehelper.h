// Reconstructed source, not original Monolith source.
// Client LMessageHelper implementation. Original header name unknown.
// Shogo Mac names CLMessageHelper(CClientMgr*).
// Keep this declaration separate to preserve the server header's compile context.
#ifndef __CLMESSAGEHELPER_H__
#define __CLMESSAGEHELPER_H__

#include "lmessagehelper.h"

class CClientMgr;

class CLMessageHelper : public LMessageHelper
{
public:
                    CLMessageHelper(CClientMgr *pClientMgr);

    virtual DRESULT ReadObjectFL(LMessageImpl *pMsg, DObject* &hObj);
    virtual DRESULT WriteObject(LMessageImpl *pMsg, DObject *hObj);
    virtual DRESULT WriteHStringArgList(LMessageImpl *pMsg, int messageCode, va_list *pList);
    virtual DRESULT GetWorld(MainWorld_t* &pWorld);

    CClientMgr      *m_pClientMgr;  // +0x04
};

#endif  // __CLMESSAGEHELPER_H__
