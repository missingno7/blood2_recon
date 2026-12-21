// animtracker.cpp -- complete LT1 animation tracker. Recovered ordinary source, not original Monolith.
// Ancestry: Shogo trk_* signatures, contiguous first native TU in Client and Server, and AVP2
// src/model/animtracker.cpp. LT1 uses animation/frame pointers and a global transition duration.
// AVP2 time scaling, weight sets, invalid-animation allowance and per-animation transition are later.
// OURS: private complete offset views and field names below; shared partial headers stay unchanged.
#include <string.h>
#include "animtracker.h"
#include "bdefs.h"

struct AnimTracker_t;
struct AnimKeyFrame_t;
typedef void (*StringKeyCallbackFn)(AnimTracker_t*,AnimKeyFrame_t*);
typedef struct AnimKeyFrame_t
{
    DDWORD m_Time;
    BYTE m_Unknown04[0x18];
    char *m_pString;
    DBYTE m_Type;
    BYTE m_Unknown21[3];
    StringKeyCallbackFn m_Callback;
    void *m_pUser;
} AnimKeyFrame;
typedef struct ModelAnim_t
{
    BYTE m_Unknown00[0x34];
    AnimKeyFrame *m_KeyFrames;
    DDWORD m_nKeyFrames;
    BYTE m_Unknown3c[0x38];
} ModelAnim;
typedef struct Model_t
{
    BYTE m_Unknown00[0xf4];
    ModelAnim *m_Anims;
    DDWORD m_nAnims;
} Model;
typedef struct AnimTracker_t
{
    BYTE m_Unknown00[0xc];
    StringKeyCallbackFn m_StringKeyCallback;
    void *m_pUserData;
    Model *m_pModel;
    DDWORD m_CurKey;
    D_WORD m_Flags;
    D_WORD m_InterpolationMS;
    ModelAnim *m_pPrevAnim;
    AnimKeyFrame *m_pPrevFrame;
    DDWORD m_PrevTime;
    DDWORD m_iPrevFrame;
    ModelAnim *m_pCurAnim;
    AnimKeyFrame *m_pCurFrame;
    DDWORD m_CurTime;
    DDWORD m_iCurFrame;
    float m_Percent;
} AnimTracker;
typedef char AnimTracker_size_44[(sizeof(AnimTracker)==0x44)?1:-1];
typedef char ModelAnim_size_74[(sizeof(ModelAnim)==0x74)?1:-1];
typedef char AnimKeyFrame_size_2c[(sizeof(AnimKeyFrame)==0x2c)?1:-1];
#define AT_PLAYING 1
#define AT_LOOPING 2
#define AT_DOCALLBACKS 4
#define NOT_INTERPOLATING 0xffff

extern int g_CV_ModelTransitionMS;    // engine_vars "ModelTransitionMS" (Server.dll 0x47c4c, default 200).
void trk_Reset(AnimTracker*);
void trk_ScanToKeyFrame(AnimTracker*,DDWORD,DBOOL);
static void trk_ProcessKey(AnimTracker*,AnimKeyFrame*,DDWORD);
static AnimKeyFrame *trk_NextPositionFrame(AnimTracker*,DDWORD,DDWORD&);

void trk_Init(AnimTracker *pTracker, Model *pModel, DDWORD iAnim)
{
    memset(pTracker, 0, sizeof(*pTracker));

    if (pModel)
    {
        pTracker->m_pModel = pModel;
        if (iAnim >= pModel->m_nAnims)
            iAnim = 0;

        pTracker->m_pPrevAnim = pTracker->m_pCurAnim = &pModel->m_Anims[iAnim];
        pTracker->m_pPrevFrame = pTracker->m_pCurFrame = pTracker->m_pCurAnim->m_KeyFrames;
        pTracker->m_Flags |= AT_PLAYING;
        pTracker->m_InterpolationMS = NOT_INTERPOLATING;
    }

    pTracker->m_Flags |= AT_LOOPING;
}

void trk_Update(AnimTracker *pTracker, DDWORD msDelta)
{
    if (pTracker->m_Flags & AT_PLAYING)
        trk_ScanToKeyFrame(pTracker, msDelta, TRUE);
}

DBOOL trk_IsStopped(AnimTracker *pTracker)
{
    ModelAnim *pAnim = pTracker->m_pCurAnim;

    if (pAnim && !(pTracker->m_Flags & AT_LOOPING))
    {
        if (pTracker->m_CurTime == pAnim->m_KeyFrames[pAnim->m_nKeyFrames - 1].m_Time + 1)
            return TRUE;
    }

    return FALSE;
}

void trk_SetCurTime(AnimTracker *pTracker, DDWORD msTime, DBOOL bTransition)
{
    if (!bTransition)
    {
        pTracker->m_CurTime = 0;
        pTracker->m_PrevTime = 0;
        pTracker->m_pPrevFrame = pTracker->m_pCurFrame = pTracker->m_pCurAnim->m_KeyFrames;
        pTracker->m_CurKey = 0;
        pTracker->m_iCurFrame = 0;
        pTracker->m_iPrevFrame = 0;
    }

    pTracker->m_CurTime = 0;
    pTracker->m_pCurFrame = pTracker->m_pCurAnim->m_KeyFrames;
    pTracker->m_iCurFrame = 0;
    pTracker->m_CurKey = 0;
    trk_ScanToKeyFrame(pTracker, msTime, FALSE);
}

DBOOL trk_SetCurAnim(AnimTracker *pTracker, DDWORD iAnim, DBOOL bTransition)
{
    if (iAnim >= pTracker->m_pModel->m_nAnims)
        return FALSE;

    // OURS: native copies the complete 16-byte previous/current frame reference.
    // AVP2 descendant expresses this as m_TimeRef.m_Prev = m_TimeRef.m_Cur.
    memcpy(&pTracker->m_pPrevAnim, &pTracker->m_pCurAnim, 0x10);
    pTracker->m_Percent = 0.0f;

    pTracker->m_pCurAnim = &pTracker->m_pModel->m_Anims[iAnim];
    pTracker->m_CurKey = 0;
    pTracker->m_pCurFrame = pTracker->m_pCurAnim->m_KeyFrames;
    pTracker->m_iCurFrame = 0;
    pTracker->m_CurTime = 0;

    if (bTransition)
    {
        pTracker->m_InterpolationMS = 0;
    }
    else
    {
        pTracker->m_InterpolationMS = NOT_INTERPOLATING;
        memcpy(&pTracker->m_pPrevAnim, &pTracker->m_pCurAnim, 0x10);
    }

    return TRUE;
}

void trk_Reset(AnimTracker *pTracker)
{
    if (pTracker->m_pCurAnim)
    {
        pTracker->m_pPrevAnim = pTracker->m_pCurAnim;
        pTracker->m_CurKey = 0;
        pTracker->m_pCurFrame = pTracker->m_pCurAnim->m_KeyFrames;
        pTracker->m_iCurFrame = 0;
        pTracker->m_pPrevFrame = pTracker->m_pCurFrame;
        pTracker->m_iPrevFrame = 0;
        pTracker->m_CurTime = 0;
        pTracker->m_PrevTime = 0;
        pTracker->m_Percent = 0.0f;
    }
}

// Descendant helper name; original LT1 symbol spelling remains unproven.
// Pointer equality and unsigned time expression: original Shogo22beta 0x5942;
// Blood II Server.dll 0x136c and Client.exe scanner 0x11e0+0x127.
// OURS reconstruction from original debug/native evidence and surviving ancestry.
inline void trk_UpdatePositionInterpolant(AnimTracker *pTracker)
{
    if (pTracker->m_pPrevFrame == pTracker->m_pCurFrame)
    {
        pTracker->m_Percent = 0.0f;
    }
    else
    {
        pTracker->m_Percent = (float)(pTracker->m_CurTime - pTracker->m_pPrevFrame->m_Time) /
            (pTracker->m_pCurFrame->m_Time - pTracker->m_pPrevFrame->m_Time);
    }
}

void trk_ScanToKeyFrame(AnimTracker *pTracker, DDWORD msDelta, DBOOL bProcessKeys)
{
    ModelAnim *pCurAnim;
    DDWORD iEndKey;
    DDWORD endTime;

    if (pTracker->m_InterpolationMS != NOT_INTERPOLATING)
    {
        pTracker->m_InterpolationMS += msDelta;
        if ((DDWORD)pTracker->m_InterpolationMS > (DDWORD)g_CV_ModelTransitionMS)
        {
            trk_Reset(pTracker);
            msDelta = pTracker->m_InterpolationMS - g_CV_ModelTransitionMS;
            pTracker->m_InterpolationMS = NOT_INTERPOLATING;
        }
        else
        {
            pTracker->m_Percent = (float)pTracker->m_InterpolationMS /
                                  g_CV_ModelTransitionMS;
            return;
        }
    }

    // OURS: both native images acquire the current animation after transition handling.
    pCurAnim = pTracker->m_pCurAnim;
    if (pCurAnim->m_nKeyFrames <= 1)
    {
        pTracker->m_CurKey = 0;
        pTracker->m_Percent = 0.0f;
        pTracker->m_CurTime = 0;
        return;
    }

    iEndKey = pCurAnim->m_nKeyFrames - 1;
    endTime = pCurAnim->m_KeyFrames[iEndKey].m_Time;
    pTracker->m_PrevTime = pTracker->m_CurTime;
    pTracker->m_CurTime += msDelta;

    if (!(pTracker->m_Flags & AT_LOOPING))
        pTracker->m_CurTime = DMIN(pTracker->m_CurTime, endTime + 1);

    AnimKeyFrame *pKey = &pCurAnim->m_KeyFrames[pTracker->m_CurKey];
    while (pTracker->m_CurKey <= iEndKey)
    {
        if (pTracker->m_CurTime <= pKey->m_Time)
            break;

        if (bProcessKeys)
            trk_ProcessKey(pTracker, pKey, pTracker->m_CurKey);

        ++pTracker->m_CurKey;
        ++pKey;
    }

    if (pTracker->m_CurKey == iEndKey + 1 && (pTracker->m_Flags & AT_LOOPING))
    {
        pTracker->m_CurTime %= endTime;
        pTracker->m_CurKey = 0;
    }

    if (!bProcessKeys)
        pTracker->m_pPrevFrame = pTracker->m_pCurFrame = pKey;

    trk_UpdatePositionInterpolant(pTracker);

    pTracker->m_iPrevFrame = pTracker->m_pPrevFrame - pTracker->m_pCurAnim->m_KeyFrames;
    pTracker->m_iCurFrame = pTracker->m_pCurFrame - pTracker->m_pCurAnim->m_KeyFrames;
}


static void trk_ProcessKey(AnimTracker *pTracker, AnimKeyFrame *pKey, DDWORD iFrame)
{
    DDWORD iNextFrame;
    AnimKeyFrame *pNext;
    if(pKey->m_Type == 1)
    {
        if((pTracker->m_Flags & AT_DOCALLBACKS) && pKey->m_Callback)
            pKey->m_Callback(pTracker,pKey);
    }
    else if(pKey->m_Type == 0)
    {
        // Native string callbacks are independent of AT_DOCALLBACKS; retain the LT1 behavior.
        if(pKey->m_pString[0] && pTracker->m_StringKeyCallback)
            pTracker->m_StringKeyCallback(pTracker,pKey);
        pNext = trk_NextPositionFrame(pTracker,iFrame+1,iNextFrame);
        if(pNext)
        {
            if(pTracker->m_CurTime <= pNext->m_Time)
            {
                pTracker->m_pPrevFrame = pKey;
                pTracker->m_pCurFrame = pNext;
            }
            else
            {
                pTracker->m_pPrevFrame = pTracker->m_pCurFrame = pNext;
            }
        }
        else
        {
            pTracker->m_pPrevFrame = pTracker->m_pCurFrame = pKey;
        }
    }
}

static AnimKeyFrame *trk_NextPositionFrame(AnimTracker *pTracker, DDWORD iStart, DDWORD &iNextFrame)
{
    ModelAnim *pAnim = pTracker->m_pCurAnim;
    for(DDWORD i=iStart;i<pAnim->m_nKeyFrames;++i)
    {
        if(pAnim->m_KeyFrames[i].m_Type == 0)
        {
            iNextFrame = i;
            return &pAnim->m_KeyFrames[i];
        }
    }
    return 0;
}
