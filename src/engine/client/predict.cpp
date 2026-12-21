// predict.cpp -- LT1 client interpolation; recovered ordinary source, not original Monolith source.
// Ownership: Shogo pd_* symbol family, native Client 43d20..443ce, and AVP2 src/client/predict.cpp.
// Back-evolution: LT1 interpolates current position/rotation towards the last server target.
// AVP2 velocity/extrapolation/gravity and doubled rotation smoothing are later-generation behavior.
// Private layout view names/comments are OURS, fields follow static LT1 accesses. Shared ABI untouched.
#include "servermgr_lt1.h"
#include "clientmgr_lt1.h"
#include "quat_lt1.h"

struct ShellPredictionTimes
{
    BYTE m_Unk_00[0x38];
    float m_ClientGameTime;       // native +38
    float m_ClientGameTimerSync;  // native +3c
};
struct ClientPredictionData
{
    float m_fMoveAccumulatedTime; // DObject+e0
    DVector m_LastUpdatePosServer;
    DLink m_MovingLink;           // +f0
    float m_fRotAccumulatedTime;  // +fc
    DRotation m_rLastUpdateRotServer;
    DLink m_RotatingLink;         // +110
};
typedef char ClientPredictionData_size_3c[(sizeof(ClientPredictionData)==0x3c)?1:-1];

// OURS: partial DObject view. The LT1 position and rotation are at +0x38
// and +0x44. Client prediction data occupies +0xe0..+0x11b (Talon cd).
// Shogo Mac pd_Update uses the same object base for all three.
struct PredictionObjectView
{
    BYTE m_Unk_00[0x38];
    DVector m_Pos;
    DRotation m_Rotation;
    BYTE m_Unk_54[0xe0 - 0x54];
    ClientPredictionData cd;
};

extern int g_bPrediction; // native 4902b4; AVP2 source name, actual defining TU remains unrecovered.
static float g_fServerPeriodMultiplier = 1.1f; // native 4891e4
void cm_MoveObject(CClientMgr*, DObject*, DVector*, BOOL);
void cm_RotateObject(CClientMgr*, DObject*, DRotation*);

void pd_InitialServerUpdate(CClientShell *pShell, float gameTime)
{
    ShellPredictionTimes *pTimes = (ShellPredictionTimes *)pShell;
    pTimes->m_ClientGameTime = gameTime;
    pTimes->m_ClientGameTimerSync = pShell->m_pClientMgr->m_CurTime;

    dl_TieOff(&pShell->m_MovingObjects);
    dl_TieOff(&pShell->m_RotatingObjects);
}

// OURS: VEC_COPY for the server-position stores (measured native 43d50 stores pData+e4/e8/ec member by member).
void pd_OnObjectMove(CClientShell *pShell, DObject *pObject, DVector *pNewPos,
                     int bNew, int bTeleport)
{
    CClientMgr *pClientMgr = pShell->m_pClientMgr;
    ClientShellDE *pClientShell = pClientMgr->m_pClientShell;
    ClientPredictionData *pData = &((PredictionObjectView *)pObject)->cd;

    if (g_bPrediction)
    {
        if (!bNew && !bTeleport && pShell->m_ServerPeriod != 0.0f)
        {
            dl_Remove(&pData->m_MovingLink);
            dl_Insert(&pShell->m_MovingObjects, &pData->m_MovingLink);
            VEC_COPY(pData->m_LastUpdatePosServer, *pNewPos);
            pData->m_fMoveAccumulatedTime =
                pShell->m_ServerPeriod * g_fServerPeriodMultiplier;
        }
        else
        {
            dl_Remove(&pData->m_MovingLink);
            dl_TieOff(&pData->m_MovingLink);
            pData->m_fMoveAccumulatedTime = 0.0f;
            VEC_COPY(pData->m_LastUpdatePosServer, *pNewPos);

            pClientShell->OnObjectMove(pClientShell, (HLOCALOBJ)pObject,
                                       bNew || bTeleport, pNewPos);
            cm_MoveObject(pShell->m_pClientMgr, pObject, pNewPos, TRUE);
        }
    }
    else
    {
        pClientShell->OnObjectMove(pClientShell, (HLOCALOBJ)pObject,
                                   bNew || bTeleport, pNewPos);
        cm_MoveObject(pShell->m_pClientMgr, pObject, pNewPos, TRUE);
        VEC_COPY(pData->m_LastUpdatePosServer, *pNewPos);
    }
}

// OURS: ROT_COPY for the server-rotation stores (measured native 43ed0 stores pData+100..10c member by member).
// The no-prediction path has no server-rotation store (measured native 44001..44039 ends at cm_RotateObject).
void pd_OnObjectRotate(CClientShell *pShell, DObject *pObject, DRotation *pNewRot,
                       int bNew, int bSnap)
{
    CClientMgr *pClientMgr = pShell->m_pClientMgr;
    ClientShellDE *pClientShell = pClientMgr->m_pClientShell;
    ClientPredictionData *pData = &((PredictionObjectView *)pObject)->cd;

    if (g_bPrediction)
    {
        if (!bNew && !bSnap && pShell->m_ServerPeriod != 0.0f)
        {
            dl_Remove(&pData->m_RotatingLink);
            dl_Insert(&pShell->m_RotatingObjects, &pData->m_RotatingLink);
            ROT_COPY(pData->m_rLastUpdateRotServer, *pNewRot);
            pData->m_fRotAccumulatedTime =
                pShell->m_ServerPeriod * g_fServerPeriodMultiplier;
        }
        else
        {
            dl_Remove(&pData->m_RotatingLink);
            dl_TieOff(&pData->m_RotatingLink);
            pData->m_fRotAccumulatedTime = 0.0f;
            ROT_COPY(pData->m_rLastUpdateRotServer, *pNewRot);

            pClientShell->OnObjectRotate(pClientShell, (HLOCALOBJ)pObject,
                                         bNew || bSnap, pNewRot);
            cm_RotateObject(pShell->m_pClientMgr, pObject, pNewRot);
        }
    }
    else
    {
        pClientShell->OnObjectRotate(pClientShell, (HLOCALOBJ)pObject,
                                     bNew || bSnap, pNewRot);
        cm_RotateObject(pShell->m_pClientMgr, pObject, pNewRot);
    }
}


// OURS: VEC_COPY/ROT_COPY for the reset-to-object stores (measured native 44040 stores member by member).
// DMIN(a,b) for the clamp: a<b?a:b tree with the measured compare order (a first, then timeDelta);
// the seed rotation loop clamps with LTMIN(a, timeDelta) in the same place.
void pd_Update(CClientShell *pShell)
{
    float timeDelta, curTime, fTimeLeft, fParam;
    DLink *pCur;
    PredictionObjectView *pObj;
    DVector newPos;
    DRotation rRot;
    ClientShellDE *pClientShell = pShell->m_pClientMgr->m_pClientShell;
    ShellPredictionTimes *pTimes = (ShellPredictionTimes*)pShell;
    if(g_bPrediction)
    {
        curTime = pShell->m_pClientMgr->m_CurTime;
        timeDelta = curTime - pTimes->m_ClientGameTimerSync;
        if(timeDelta < 0.0f)
            timeDelta = 0.0f;
        pTimes->m_ClientGameTime += timeDelta;
        pTimes->m_ClientGameTimerSync = curTime;

        pCur = pShell->m_MovingObjects.m_pNext;
        while(pCur != &pShell->m_MovingObjects)
        {
            pObj = (PredictionObjectView*)pCur->m_pData;
            pCur = pCur->m_pNext;
            fTimeLeft = DMIN(pObj->cd.m_fMoveAccumulatedTime, timeDelta);
            fParam = fTimeLeft / pObj->cd.m_fMoveAccumulatedTime;
            VEC_LERP(newPos, pObj->m_Pos, pObj->cd.m_LastUpdatePosServer, fParam);
            pClientShell->OnObjectMove(pClientShell, (HLOCALOBJ)pObj, FALSE, &newPos);
            cm_MoveObject(pShell->m_pClientMgr, (DObject*)pObj, &newPos, TRUE);
            pObj->cd.m_fMoveAccumulatedTime -= fTimeLeft;
            if(pObj->cd.m_fMoveAccumulatedTime <= 0.0f)
            {
                VEC_COPY(pObj->cd.m_LastUpdatePosServer, pObj->m_Pos);
                pObj->cd.m_fMoveAccumulatedTime = 0.0f;
                dl_Remove(&pObj->cd.m_MovingLink);
                dl_TieOff(&pObj->cd.m_MovingLink);
            }
        }

        pCur = pShell->m_RotatingObjects.m_pNext;
        while(pCur != &pShell->m_RotatingObjects)
        {
            pObj = (PredictionObjectView*)pCur->m_pData;
            pCur = pCur->m_pNext;
            fTimeLeft = DMIN(pObj->cd.m_fRotAccumulatedTime, timeDelta);
            fParam = fTimeLeft / pObj->cd.m_fRotAccumulatedTime;
            quat_Slerp((float*)&rRot, (float*)&pObj->m_Rotation, (float*)&pObj->cd.m_rLastUpdateRotServer, fParam);
            pClientShell->OnObjectRotate(pClientShell, (HLOCALOBJ)pObj, FALSE, &rRot);
            cm_RotateObject(pShell->m_pClientMgr, (DObject*)pObj, &rRot);
            pObj->cd.m_fRotAccumulatedTime -= fTimeLeft;
            if(pObj->cd.m_fRotAccumulatedTime <= 0.0f)
            {
                ROT_COPY(pObj->cd.m_rLastUpdateRotServer, pObj->m_Rotation);
                pObj->cd.m_fRotAccumulatedTime = 0.0f;
                dl_Remove(&pObj->cd.m_RotatingLink);
                dl_TieOff(&pObj->cd.m_RotatingLink);
            }
        }
    }
}
