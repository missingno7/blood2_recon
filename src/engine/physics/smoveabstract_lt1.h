#ifndef SMOVEABSTRACT_LT1_H
#define SMOVEABSTRACT_LT1_H

// OURS: shared movement callbacks. Original file name unknown.
class CServerMgr;
class DObject;

// Shogo Linux names the twelve slots. Server.dll vtable 0x42bc0.
// The destructor is nonvirtual. Term frees the object directly.
struct MoveState;
class SMoveAbstract
{
public:
                    SMoveAbstract(CServerMgr *pServerMgr)   {m_pServerMgr = pServerMgr;}

    virtual void    SetObjectChangeFlags(DObject *pObj, DDWORD flags);   // Client.exe 0x5d490 ignores the result.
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

    CServerMgr      *m_pServerMgr;
};

#endif
