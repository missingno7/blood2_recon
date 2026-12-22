#ifndef SMOVEABSTRACT_LT1_H
#define SMOVEABSTRACT_LT1_H

// RECONSTRUCTED HEADER -- shared LT1 movement callbacks from servermgr_lt1.h.
class CServerMgr;
class DObject;

// SMoveAbstract (SMoveAbstract.cpp, Server.dll 0x28be6..0x28e5e; vtable 0x42bc0, 12 slots named by the
// Shogo Linux symbols, same order as AVP2; no virtual destructor: Term deletes it with a plain operator
// delete). Inline constructor. Return types: BOOL where the image returns a full int (sbb/neg, push 1/pop).
struct MoveState;
class SMoveAbstract
{
public:
                    SMoveAbstract(CServerMgr *pServerMgr)   {m_pServerMgr = pServerMgr;}

    virtual void    SetObjectChangeFlags(DObject *pObj, DDWORD flags);   // void [Client.exe 0x5d490: result dropped]
    virtual CollisionInfo*& GetCollisionInfo();
    virtual void    DoTouchNotify(DObject *pMain, DObject *pTouching, DVector &stopVel, float forceMag);
    virtual void    PutObjectInContainer(DObject *pObj, DObject *pContainer);
    virtual void    BreakContainerLinks(DObject *pObj);
    virtual void    MoveAttachments(MoveState *pState);
    virtual BOOL    ShouldPushObject(MoveState *pState, DObject *pPusher, DObject *pPushee);
    virtual void    DoCrush(DObject *pObject, DObject *pCrusher);
    virtual void    CheckMaxPos(MoveState *pState, DVector *pPos);
    virtual BOOL    IsServer();
    virtual BOOL    CanOptimizeObject(DObject *pObj);
    virtual char*   GetObjectClassName(DObject *pObj);

    CServerMgr      *m_pServerMgr;  // +0x04
};

#endif
