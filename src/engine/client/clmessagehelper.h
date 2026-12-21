// clmessagehelper.h -- CLMessageHelper, the client's LMessageHelper (Mac Shogo CLMessageHelper(CClientMgr*)).
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Vtable Client.exe 0x47f6f8 = {0x11cb0, 0x11d60, 0x11f70, 0x121c0}: the LMessageHelper slot order of
// lmessagehelper.h. File name: OURS. Kept apart from lmessagehelper.h so that the server TUs including that
// header keep their declaration context.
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
