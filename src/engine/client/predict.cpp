// Reconstructed source, not original Monolith source.
// Client position and rotation interpolation (Client.exe 0x43d20-0x443ce).
// Original file name inferred from AVP2-Reconstructed src/client/predict.cpp.
// Shogo names the pd_* routines. DObject::cd follows the AVP2 name.
#define __PREDICT_IMPL__ // OURS: exposes DObject::cd.
#include "servermgr_lt1.h"
#include "clientmgr_lt1.h"
#include "predict.h"
#include "quat_lt1.h"
#include "clientmgr_utils.h"
#include "motion.h"

extern int g_bPrediction; // engine_vars.cpp
static float g_fServerPeriodMultiplier = 1.1f; // native 4891e4

void pd_InitialServerUpdate(CClientShell *pShell, float gameTime)
{
    pShell->m_ClientGameTime = gameTime;
    pShell->m_ClientGameTimerSync = pShell->m_pClientMgr->m_CurTime;

    dl_TieOff(&pShell->m_MovingObjects);
    dl_TieOff(&pShell->m_RotatingObjects);
}

// Position changes interpolate over slightly more than one server update period.
void pd_OnObjectMove(CClientShell *pShell, DObject *pObject, DVector *pNewPos,
                     int bNew, int bTeleport)
{
    CClientMgr *pClientMgr = pShell->m_pClientMgr;
    ClientShellDE *pClientShell = pClientMgr->m_pClientShell;
    DObject::ClientPredictionData *pData = &pObject->cd;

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


void pd_OnObjectRotate(CClientShell *pShell, DObject *pObject, DRotation *pNewRot,
                       int bNew, int bSnap)
{
    CClientMgr *pClientMgr = pShell->m_pClientMgr;
    ClientShellDE *pClientShell = pClientMgr->m_pClientShell;
    DObject::ClientPredictionData *pData = &pObject->cd;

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


// Consume only as much of each interpolation interval as remains.
void pd_Update(CClientShell *pShell)
{
    float timeDelta, curTime, fTimeLeft, fParam;
    DLink *pCur;
    DObject *pObj;
    DVector newPos;
    DRotation rRot;
    ClientShellDE *pClientShell = pShell->m_pClientMgr->m_pClientShell;
    if(g_bPrediction)
    {
        curTime = pShell->m_pClientMgr->m_CurTime;
        timeDelta = curTime - pShell->m_ClientGameTimerSync;
        if(timeDelta < 0.0f)
            timeDelta = 0.0f;
        pShell->m_ClientGameTime += timeDelta;
        pShell->m_ClientGameTimerSync = curTime;

        pCur = pShell->m_MovingObjects.m_pNext;
        while(pCur != &pShell->m_MovingObjects)
        {
            pObj = (DObject*)pCur->m_pData;
            pCur = pCur->m_pNext;
            fTimeLeft = DMIN(pObj->cd.m_fMoveAccumulatedTime, timeDelta);
            fParam = fTimeLeft / pObj->cd.m_fMoveAccumulatedTime;
            VEC_LERP(newPos, pObj->m_Pos, pObj->cd.m_LastUpdatePosServer, fParam);
            pClientShell->OnObjectMove(pClientShell, (HLOCALOBJ)pObj, FALSE, &newPos);
            cm_MoveObject(pShell->m_pClientMgr, pObj, &newPos, TRUE);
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
            pObj = (DObject*)pCur->m_pData;
            pCur = pCur->m_pNext;
            fTimeLeft = DMIN(pObj->cd.m_fRotAccumulatedTime, timeDelta);
            fParam = fTimeLeft / pObj->cd.m_fRotAccumulatedTime;
            quat_Slerp((float*)&rRot, (float*)&pObj->m_Rotation, (float*)&pObj->cd.m_rLastUpdateRotServer, fParam);
            pClientShell->OnObjectRotate(pClientShell, (HLOCALOBJ)pObj, FALSE, &rRot);
            cm_RotateObject(pShell->m_pClientMgr, pObj, &rRot);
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
