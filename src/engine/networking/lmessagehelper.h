// Evidence: Shogo Linux symbols and Blood II Server.dll 0x42bf0 vtable.
// Original header: lmessagehelper.h (our filename hypothesis); attribution details remain below.
// Seed/licence: descendants are structural evidence of unclear licence; no new seed text here.
// OURS: header text, comments and uncertain names are reconstruction work, not original source.
// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.
// lmessagehelper.h -- LMessageHelper / SLMessageHelper: the server side of LMessageImpl's object and
// HSTRING serialization (LMessageImpl reaches it through its CPacket; CServerMgr::Init creates one and
// SetupPacket hands it to every packet).
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Names and parameter types: Shogo Linux server.dll symbols (__vt_14LMessageHelper, __vt_15SLMessageHelper,
//   __15SLMessageHelperP10CServerMgr, ReadObjectFL__15SLMessageHelperP12LMessageImplRP7DObject,
//   WriteObject__15SLMessageHelperP12LMessageImplP7DObject,
//   WriteHStringArgList__15SLMessageHelperP12LMessageImpliPPv, GetWorld__15SLMessageHelperRP11MainWorld_t).
//   Vtable order [STRICT]: Blood II 2.1 Server.dll 0x42bf0 = {0x28aa8, 0x28b38, 0x28b6d, 0x28bd2}.
//   File name and everything else: OURS.
// Included before servermgr_lt1.h (which then skips its stand-in declaration of SLMessageHelper).

#ifndef __LMESSAGEHELPER_H__
#define __LMESSAGEHELPER_H__

#include <stdarg.h>
#include "de_codes.h"

class CServerMgr;
class DObject;
class LMessageImpl;
struct MainWorld_t;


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
