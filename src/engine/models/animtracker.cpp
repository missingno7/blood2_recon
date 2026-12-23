// animtracker.cpp -- LT1 animation tracker (names: Shogo trk_*; layout ancestry: AVP2 animtracker).
// Reconstructed source, not original Monolith. A tracker blends from the previous key frame to the
// current one; switching animations blends over g_CV_ModelTransitionMS.
#include <string.h>
#include "animtracker.h"
#include "bdefs.h"

struct AnimKeyFrame_t;
typedef void (*StringKeyCallbackFn)(AnimTracker_t*,AnimKeyFrame_t*);
typedef struct AnimKeyFrame_t
{
    DDWORD m_Time;
    DVector m_MinBounds, m_MaxBounds; // Two loader vectors; bounds roles are inferred.
    char *m_pString;
    DBYTE m_KeyType;
    BYTE        m_Pad21[3];
    StringKeyCallbackFn m_Callback;
    void *m_pUser;
} AnimKeyFrame;
// The same records as in servermgr_lt1.h (0x74 animation, 0xfc model, 0x44 tracker).
typedef struct ModelAnim_t
{
    char        *m_pName;
    DDWORD      m_AnimLength;       // +0x04 (FillPacketFromInfo) ms
    DVector     m_vDims;            // +0x08
    void        *m_pDNodes;         // +0x14
    DVector     m_MinBounds, m_MaxBounds;
    float       m_Radius;           // +0x30
    struct AnimKeyFrame_t *m_KeyFrames; // +0x34
    DDWORD      m_nKeyFrames;       // +0x38
    void        *m_pNodes;          // +0x3c
    char        m_RootNode[0x34];   // +0x40
} ModelAnim;
typedef struct Model_t
{
    DLink       m_Link;             // +0x00 [shellnet OnPreloadListPacket: CClientMgr::m_Models] (A)
    char        *m_pFilename;       // +0x0c (sm_EndCachingFiles) (ours; Jupiter GetFilename())
    DDWORD      m_GeometryMemory, m_AnimationMemory;
    DVector     m_MinBounds, m_MaxBounds;
    float       m_Radius;           // +0x30 (ModelGetRadius)
    Nexus       m_Nexus;            // +0x34 [ClientShell.cpp clienthack_InheritModel: the leech list] (A m_Nexus)
    DDWORD      m_FileID;           // +0x40 (se_LoadModel) (A)
    DDWORD      m_Flags;            // +0x44 (sm_StartCachingFiles, sm_EndCachingFiles) MODELFLAG_ (A)
    char        m_RootNode[0x38];   // +0x48
    void        **m_FlatNodeList;   // +0x80; model nodes
    DDWORD      m_nNodes;           // +0x84
    void        *m_DNodeList;       // +0x88
    DDWORD      m_nDNodes, m_nNodeDWords;
    DDWORD      m_nVerts;           // +0x94
    void        *m_pVerts;          // +0x98; ModelVert_t
    DDWORD      m_nBaseVerts, m_nTris;
    void        *m_pTris;           // +0xa4; ModelTri
    void        *m_pTriUVs;
    float       *m_pSkinCoords;
    DDWORD      m_nLODs;            // +0xb0
    float       m_LODStartDistance, m_LODIncrement, m_LODMaxDistance, m_MipmapDistanceAdd;
    WORD        *m_pLODVertStarts;
    DMatrix     *m_pTransforms;
    DDWORD      m_nTransforms;      // +0xcc
    char        *m_CommandString;  // +0xd0
    void        *m_StringList;      // +0xd4
    float       m_DrawIndexedDistance; // +0xd8
    DDWORD      *m_pStripLengths;
    DDWORD      m_nStrips;
    WORD        *m_pStripIndices;
    DDWORD      m_nStripIndices;
    void        **m_pStripTris;
    DDWORD      m_nStripTris;
    struct ModelAnim_t *m_Anims;    // +0xf4 (FillPacketFromInfo) (ours; AVP2 m_Anims)
    DDWORD      m_nAnims;           // +0xf8 [shellnet SwitchModelAnim] (ours; AVP2 NumAnims())
} Model;
typedef struct AnimTracker_t
{
    DLink       m_Link;            // +0x00 (Jupiter LTAnimTracker::m_Link)
    StringKeyCallbackFn m_StringKeyCallback;    // +0x0c (UpdateServerObjectStuff) (A)
    void        *m_pUserData;       // +0x10 (ServerStringKeyCallback) the instance
    Model       *m_pModel;          // +0x14 (sm_EndCachingFiles, FillPacketFromInfo) (Linux GetCurAnim)
    DDWORD      m_CurKey;           // +0x18 (trk_ScanToKeyFrame)
    D_WORD      m_Flags;            // +0x1c (FillPacketFromInfo, se_InitModel: or byte; game_serialize.cpp: 2 bytes; shellnet SwitchModelAnim: and word) AT_ (A)
    D_WORD      m_InterpolationMS;  // +0x1e; 0xffff when not transitioning
    ModelAnim   *m_pPrevAnim;       // +0x20
    struct AnimKeyFrame_t *m_pPrevFrame;     // +0x24
    DDWORD      m_PrevTime;         // +0x28
    DDWORD      m_iPrevFrame;       // +0x2c
    ModelAnim   *m_pCurAnim;        // +0x30 (FillPacketFromInfo)
    struct AnimKeyFrame_t *m_pCurFrame;      // +0x34
    DDWORD      m_CurTime;          // +0x38 (FillPacketFromInfo) ms into the animation
    DDWORD      m_iCurFrame;        // +0x3c
    float       m_Percent;          // +0x40; sizeof 0x44
} AnimTracker;
typedef char AnimTracker_size_44[(sizeof(AnimTracker)==0x44)?1:-1];
typedef char ModelAnim_size_74[(sizeof(ModelAnim)==0x74)?1:-1];
typedef char AnimKeyFrame_size_2c[(sizeof(AnimKeyFrame)==0x2c)?1:-1];
#define KEYTYPE_POSITION 0
#define KEYTYPE_CALLBACK 1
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

    // Copies the current frame reference (animation, frame, time, frame index; 16 bytes)
    // over the previous one (AVP2: m_TimeRef.m_Prev = m_TimeRef.m_Cur).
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

// Sets m_Percent between the previous and current position key frames.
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
    if(pKey->m_KeyType == KEYTYPE_CALLBACK)
    {
        if((pTracker->m_Flags & AT_DOCALLBACKS) && pKey->m_Callback)
            pKey->m_Callback(pTracker,pKey);
    }
    else if(pKey->m_KeyType == KEYTYPE_POSITION)
    {
        // String keys call back even without AT_DOCALLBACKS.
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
        if(pAnim->m_KeyFrames[i].m_KeyType == KEYTYPE_POSITION)
        {
            iNextFrame = i;
            return &pAnim->m_KeyFrames[i];
        }
    }
    return 0;
}
