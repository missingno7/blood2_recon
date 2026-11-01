// C_Util.cpp -- client manager utilities (slice): error handling, command forwarding, object map.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project, seed pass "managers"; NOT original source.
// Original file name: C_Util.cpp (Mac Shogo 2000-11 traceback TU name, SIBLING_SYMBOL); Blood II 2.1
//   Client.exe 0x1970..0x2970 (link order between bindmgr.cpp and classbind.cpp). Only this slice is
//   reconstructed. Native remainder recovery retains ordinary LT1 algorithms.
// Seeds: AVP2-Reconstructed src/client/cutil.cpp (LT2.2, byte-matched; primary), Jupiter
//   runtime/client/src/clientmgr.cpp / cutil.cpp (structure), Mac/Linux Shogo symbols (names, types).
// Back-evolution: cm_SetupError is a free function taking the CClientMgr* and does not store the code
//   (AVP2: CClientMgr::SetupError); C ClientShellDE interface (pShell first argument) instead of the
//   IClientShell C++ interface; DRecord instead of ObjectMapEntry; no ERROR_ masking change.
// Ours: comments, local names.

#define __NETMGR_DRIVER_CALLS__ // This TU calls the existing RateTracker::Update API.
#define __CLIENTSHELL_METHODS__
#include "cutil_clientmgr_lt1.h"
#include "dsys.h"
#include "client_time_data.h"


// 0x1970..0x1d20: GetSoundMgr?, cm_Update* (particles, animations, sprites, polygrids, lines),
//   UpdateObjects, cm_AddSurfaceEffect -- not reconstructed yet (Mac order).


// Native Client0x1600/541B, AVP2 cnet.cpp ancestry back-evolved to LT1.
// Sound update packet view at ClientMgr+840 is measured; native does not reset it here.
// The previous private draft's bandwidth comparison and reset were contradicted by
// the native branch/call sequence. Raw-byte command-state copy is native behavior.
#define CMSG_UPDATE_UNGUARANTEED 0x25 // target immediate at 0x1791
#define CMSG_SOUNDUPDATE         0x26 // target immediate at 0x17b9
#define MAX_UPDATE_COMMANDS      64

extern int g_CV_UpdateRate;       // seed name; Client.exe 2.1 reads low byte at VA 0x48776c
extern int g_CV_ConnTroubleCount3; // target VA 0x487778; static initial value 50
extern int g_CV_SendBandwidth;    // target VA 0x490258; 0 disables the rate test

void CClientMgr::SendUpdateUnGuaranteed(CNetMgr *pNetMgr, CBaseConn *idSendTo,
                                        int *pCommands, int nCommands)
{
    SmartPointer<CPacket> cPacket;
    CPacket &soundPacket = *(CPacket*)(m_SoundMgr + (0x840 - 0x284));
    DBYTE updateRate;
    DBOOL bRateChanged;
    DBOOL bSend;
    DDWORD nToSave;
    int i;
    DBYTE commandBytes[256];

    m_TimeSinceUpdate += m_FrameTime;
    cPacket = packet_Get();

    updateRate = (DBYTE)g_CV_UpdateRate;
    if(updateRate < 2)
        updateRate = 2;
    else if(updateRate > 60)
        updateRate = 60;

    cPacket->WriteType(updateRate);
    bRateChanged = updateRate != m_LastUpdateRate;
    m_LastUpdateRate = updateRate;

    cPacket->WriteType((DBYTE)nCommands);
    for(i = 0; i < nCommands; ++i)
    {
        commandBytes[i] = (DBYTE)pCommands[i];
        cPacket->WriteType(commandBytes[i]);
    }

    nToSave = nCommands < MAX_UPDATE_COMMANDS ? nCommands : MAX_UPDATE_COMMANDS;

    bSend = bRateChanged || nCommands > MAX_UPDATE_COMMANDS ||
            m_nLastCommands != nToSave ||
            soundPacket.NumBytesWritten() > 0 ||
            memcmp(m_Unk_FA4, pCommands, nToSave) != 0;

    // The 2.1 body also sends an unchanged command state periodically, but only when
    // the connection queues are below the trouble limit and the connection is healthy.
    if(!bSend && m_TimeSinceUpdate > 0.2f)
    {
        if(!idSendTo)
        {
            bSend = DTRUE;
        }
        else if(idSendTo->m_SentQueue.GetSize() <= (DDWORD)g_CV_ConnTroubleCount3 &&
                idSendTo->m_SendQueue.GetSize() <= (DDWORD)g_CV_ConnTroubleCount3 &&
                (!g_CV_SendBandwidth ||
                 idSendTo->m_SendBPS.GetRate() <= (float)g_CV_SendBandwidth) &&
                !idSendTo->IsInTrouble())
        {
            bSend = DTRUE;
        }
    }

    if(bSend)
    {
        cPacket->SetPacketID(CMSG_UPDATE_UNGUARANTEED);

        if(!cPacket->Append(soundPacket))
        {
            soundPacket.SetPacketID(CMSG_SOUNDUPDATE);
            pNetMgr->SendPacket(&soundPacket, idSendTo, 0);
        }

        pNetMgr->SendPacket(cPacket, idSendTo, 0);

        // Native copies nToSave raw bytes from the int array, matching the AVP2 seed.
        memcpy(m_Unk_FA4, pCommands, nToSave);
        m_nLastCommands = nToSave;
        m_TimeSinceUpdate = 0.0f;
    }
}














// 0x1f60..0x2340: UpdateFrameRate, shared textures, texture tagging -- not reconstructed yet.
















// Native C_Util remainder; ordinary LT1 source reconstructed from AVP2/Jupiter
// ancestry and read-only Client.exe 2.1 bodies. Private view and field names are OURS.
#include "sprite_lt1.h"
#include "client_de.h"
#include "struct_bank.h"
#include "moveobject.h"
#include <string.h>
#include <stddef.h>

struct SharedTexture {
    DDWORD m_Tagged; void *m_pEngineData; void *m_pRenderData;
    DLink m_Link; DDWORD m_Unk18[2]; struct FileIdentifier_t *m_pFile;
};
struct FileRef_t { int m_Type; char *m_Name; D_WORD m_ID; };
struct FileIdentifier_t { void *m_pData; };
struct SurfaceEffectReg_OURS {
    void *m_Init,*m_Update,*m_Term; SurfaceEffectReg_OURS *m_pNext; char m_Name[1];
};
struct CUtilSpriteAnimView_OURS {
    BYTE m_Unk00[0x20]; SpriteEntry_t *m_pFrames; DDWORD m_nFrames;
    BYTE m_Unk28[0x3c-0x28];
};
struct CUtilSpriteView_OURS { BYTE m_Unk00[0xc]; CUtilSpriteAnimView_OURS *m_pAnims; DDWORD m_nAnims; };
struct ParticleSystem_t : public DObject {
    BYTE m_Unk128[0x15c-0x128]; SharedTexture *m_pCurTexture; DDWORD m_Color;
    Sprite_t *m_pSprite; SpriteTracker_t m_SpriteTracker;
    BYTE m_Unk17C[0x1a0-0x17c]; int m_nChangedParticles;
};
struct CUtilPolyGridView_OURS : public DObject {
    BYTE m_Unk128[0x130-0x128]; Sprite_t *m_pSprite; SpriteTracker_t m_SpriteTracker;
};
struct CUtilLineView_OURS : public DObject { void *m_pBank; BOOL m_bChanged; };
struct CUtilSpriteInstanceView_OURS : public DObject { SpriteTracker_t m_Tracker; };
struct CUtilModelView_OURS : public DObject {
    SharedTexture *m_pTexture; BYTE m_Unk12C[0x140-0x12c]; Model_t *m_pModel;
    BYTE m_Unk144[0x15c-0x144]; struct CUtilAnimInfoView_OURS *m_pCurAnim;
};
struct CUtilAnimInfoView_OURS { BYTE m_Unk00[8]; DVector m_Dims; };
struct CUtilModelNameView_OURS { BYTE m_Unk00[0xc]; char *m_Name; };
struct CUtilWorldView_OURS {
    BYTE m_Unk00[4]; WorldBsp_t *m_pMainBsp; BYTE m_Unk08[0xa0-8];
    WorldData **m_pWorldModels; DDWORD m_nWorldModels;
};
struct CUtilShellView_OURS { BYTE m_Unk00[0x94]; CUtilWorldView_OURS *m_pWorld; };
struct CUtilSurfaceView_OURS { BYTE m_Unk00[0x48]; SharedTexture *m_pTexture; BYTE m_Unk4C[0x5c-0x4c]; };
struct CUtilBspView_OURS { BYTE m_Unk00[0x20]; CUtilSurfaceView_OURS *m_pSurfaces; DDWORD m_nSurfaces; };
typedef struct ObjectTypeFns_t {
    void *m_Fn0; void *m_Fn1;
    DVector *(*m_CenterFn)(DObject *); float (*m_RadiusFn)(DObject *);
} ObjectTypeFns;
extern ObjectTypeFns g_ObjectTypeFns[10]; // Existing ObjectMgr native callback table identity.
struct CUtilRenderView_OURS {
    BYTE m_Unk00[0x3c]; BOOL m_bInitted; BYTE m_Unk40[0xdc-0x40];
    SharedTexture *m_pEnvMap; struct Pan { SharedTexture *m_pTexture; BYTE m_Unk04[0x10]; } m_Pans[2];
};
extern struct RenderStruct_t g_Render;
typedef char CUtil_SharedTexture_size[(sizeof(SharedTexture)==0x24)?1:-1];
typedef char CUtil_PS_changed[(offsetof(ParticleSystem_t,m_nChangedParticles)==0x1a0)?1:-1];
typedef char CUtil_PG_sprite[(offsetof(CUtilPolyGridView_OURS,m_pSprite)==0x130)?1:-1];
typedef char CUtil_LS_changed[(offsetof(CUtilLineView_OURS,m_bChanged)==0x12c)?1:-1];
typedef char CUtil_Model_current_anim[(offsetof(CUtilModelView_OURS,m_pCurAnim)==0x15c)?1:-1];
typedef char CUtil_Object_callback_size[(sizeof(ObjectTypeFns)==0x10)?1:-1];
typedef char CUtil_Render_env[(offsetof(CUtilRenderView_OURS,m_pEnvMap)==0xdc)?1:-1];
ModelInstance *g_pCUtilCurrentModelInstance; // native current callback instance, VA0x48ed94.
void UpdateAnimations(CClientMgr *);
void cm_UpdateAnimations(CClientMgr *);
void cm_UpdateParticleSystems(CClientMgr *);
void cm_UpdatePolyGrids(CClientMgr *);
void cm_UpdateLineSystems(CClientMgr *);
void ClientStringKeyCallback(AnimTracker *,AnimKeyFrame *);
void trk_Update(AnimTracker *,DDWORD);
void ps_StartUpdatingPositions(ParticleSystem_t *);
void ps_UpdateParticles(ParticleSystem_t *,float);
BOOL ps_EndUpdatingPositions(ParticleSystem_t *);
FileIdentifier_t *cf_GetFileIdentifier(ClientFileMgr_t *,FileRef_t *,DBYTE);
void cm_OnTextureBound(CClientMgr *);
void cm_MoveObject(CClientMgr *,DObject *,DVector *,BOOL);
void cm_RotateObject(CClientMgr *,DObject *,DRotation *);
void cm_UpdateModelDims(CClientMgr *,ModelInstance *);
void _TagWorldBspTextures(WorldBsp_t *);
void *obj_AddNodeObjToBsp(WorldBsp_t *,DObject *,DVector *,float);
void obj_SetupWorldModelTransform(WorldModelInstance *);
void RetransformWorldModel(WorldModelInstance *);

void CClientMgr::UpdateObjects()
{
    UpdateAnimations(this); cm_UpdateAnimations(this); cm_UpdateParticleSystems(this);
    cm_UpdatePolyGrids(this); cm_UpdateLineSystems(this);
}
void cm_UpdateParticleSystems(CClientMgr *pMgr)
{
    // OURS: frame-time local; native loads m_FrameTime onto the FPU before the ms scale [Client.exe cm_UpdateParticleSystems].
    float ft=pMgr->m_FrameTime;
    int ms=(int)(ft*g_ClientMillisecondsPerSecond_OURS);
    if(ms>0) for(DLink *p=pMgr->m_ObjectMgr.m_ObjectLists[OT_PARTICLESYSTEM].m_Head.m_pNext;
        p!=&pMgr->m_ObjectMgr.m_ObjectLists[OT_PARTICLESYSTEM].m_Head;p=p->m_pNext) {
        ParticleSystem_t *s=(ParticleSystem_t *)p->m_pData; DDWORD flags=s->m_Flags;
        s->m_Flags&=~(0x20000000UL|0x10UL);
        if(!(flags&8) && !(flags&0x20000000UL) && !s->m_nChangedParticles) continue;
        s->m_Flags|=0x10;
        if(s->m_pSprite) {
            spr_UpdateTracker(&s->m_SpriteTracker,ms);
            // OURS form: if/else texture store (measured: the ?: spelling is not strict).
            if(s->m_SpriteTracker.m_pCurFrame) s->m_pCurTexture=(SharedTexture *)s->m_SpriteTracker.m_pCurFrame->m_Value;
            else s->m_pCurTexture=NULL;
        }
        int changed=s->m_nChangedParticles;
        ps_StartUpdatingPositions(s); ps_UpdateParticles(s,pMgr->m_FrameTime);
        BOOL moved=ps_EndUpdatingPositions(s);
        if(changed>0 || moved) cm_MoveObject(pMgr,s,&s->m_Pos,TRUE);
        s->m_nChangedParticles=0;
    }
}
// OURS: Client.exe 0x1ac0 native keeps &m->m_AnimTracker in one register: the callback store and trk_Update share a pointer local.
void cm_UpdateAnimations(CClientMgr *pMgr)
{
    int ms=(int)(pMgr->m_FrameTime*g_ClientMillisecondsPerSecond_OURS);
    if(ms>0) {
        DLink *head=&pMgr->m_ObjectMgr.m_ObjectLists[OT_MODEL].m_Head;
        for(DLink *p=head->m_pNext;p!=head;p=p->m_pNext) {
            ModelInstance *m=(ModelInstance *)p->m_pData; g_pCUtilCurrentModelInstance=m;
            AnimTracker *pTracker=&m->m_AnimTracker;
            pTracker->m_StringKeyCallback=ClientStringKeyCallback;
            trk_Update(pTracker,ms);
        }
        head=&pMgr->m_ObjectMgr.m_ObjectLists[OT_SPRITE].m_Head;
        for(p=head->m_pNext;p!=head;p=p->m_pNext)
            spr_UpdateTracker(&((CUtilSpriteInstanceView_OURS *)p->m_pData)->m_Tracker,ms);
    }
}
void ClientStringKeyCallback(AnimTracker *,AnimKeyFrame *pFrame)
{
    ArgList args; ConParse parse;
    if(!(g_pCUtilCurrentModelInstance->m_Object.m_ClientFlags&CF_NOTIFYMODELKEYS)) return;
    CClientMgr *pMgr=g_pClientMgr;
    if(!pMgr->m_pClientShell) return;
    parse.Init(pFrame->m_pString); args.argv=parse.m_Args;
    while(parse.Parse()) if(parse.m_nArgs>0) {
        args.argc=parse.m_nArgs;
        pMgr->m_pClientShell->OnModelKey(pMgr->m_pClientShell,(HLOCALOBJ)g_pCUtilCurrentModelInstance,&args);
    }
}
void cm_UpdatePolyGrids(CClientMgr *pMgr)
{
    int ms=(int)(pMgr->m_FrameTime*g_ClientMillisecondsPerSecond_OURS);
    if(ms) {
        DLink *head=&pMgr->m_ObjectMgr.m_ObjectLists[OT_POLYGRID].m_Head;
        for(DLink *p=head->m_pNext;p!=head;p=p->m_pNext) {
            CUtilPolyGridView_OURS *g=(CUtilPolyGridView_OURS *)p->m_pData; DDWORD flags=g->m_Flags;
            g->m_Flags&=~(0x20000000UL|0x10UL);
            if(!(flags&8) && !(flags&0x20000000UL)) continue;
            g->m_Flags|=0x10;
            if(g->m_pSprite) spr_UpdateTracker(&g->m_SpriteTracker,ms);
        }
    }
}
void cm_UpdateLineSystems(CClientMgr *pMgr)
{
    DLink *head=&pMgr->m_ObjectMgr.m_ObjectLists[OT_LINESYSTEM].m_Head;
    for(DLink *p=head->m_pNext;p!=head;p=p->m_pNext) {
        CUtilLineView_OURS *s=(CUtilLineView_OURS *)p->m_pData;
        if(s->m_bChanged) cm_MoveObject(pMgr,s,&s->m_Pos,TRUE);
        s->m_bChanged=FALSE;
    }
}
DRESULT cm_AddSurfaceEffect(CClientMgr *pMgr,SurfaceEffectDesc *pDesc)
{
    SurfaceEffectReg_OURS *e=(SurfaceEffectReg_OURS *)dalloc(strlen(pDesc->m_pName)+sizeof(SurfaceEffectReg_OURS));
    if(e) {
        e->m_Init=(void *)pDesc->InitEffect; e->m_Update=(void *)pDesc->UpdateEffect; e->m_Term=(void *)pDesc->TermEffect;
        strcpy(e->m_Name,pDesc->m_pName); e->m_pNext=(SurfaceEffectReg_OURS *)pMgr->m_pSurfaceEffects; pMgr->m_pSurfaceEffects=e;
    }
    return DE_OK;
}

DRESULT cm_SetupError(CClientMgr *pClientMgr, DRESULT theError, ...)
{
	va_list marker;
    DRESULT dResult;

	va_start(marker, theError);
    dResult = dsi_SetupMessage(pClientMgr->m_ErrorString, MAX_ERRORSTRING_LEN, theError, marker);
	va_end(marker);

	return dResult;
}

DRESULT cm_ProcessError(CClientMgr *pClientMgr, DRESULT theError)
{
    if(theError & ERROR_DISCONNECT)
	{
        if(pClientMgr->m_pClientShell)
		{
            pClientMgr->m_pClientShell->OnEvent(pClientMgr->m_pClientShell, LTEVENT_DISCONNECT, theError);
		}

        if(pClientMgr->m_pCurShell)
		{
			delete pClientMgr->m_pCurShell;
            pClientMgr->m_pCurShell = NULL;
		}

		dsi_DoErrorMessage(pClientMgr->m_ErrorString);

        return DE_OK;
	}
    else if(theError & ERROR_SHUTDOWN)
	{
        if(pClientMgr->m_pClientShell)
		{
            pClientMgr->m_pClientShell->OnEvent(pClientMgr->m_pClientShell, LTEVENT_DISCONNECT, theError & ~(ERROR_DISCONNECT | ERROR_SHUTDOWN));
		}

		r_TermRender(pClientMgr, 2);

		dsi_OnClientShutdown(pClientMgr->m_ErrorString);

        return DE_ERROR;
	}
	else
	{
        return DE_OK;
	}
}

void CClientMgr::ForwardMessagesToScript()
{
    int i;

    if(m_pClientShell)
    {
        for(i=0; i < dsi_NumKeyDowns(); i++)
        {
            m_pClientShell->OnKeyDown(m_pClientShell, dsi_GetKeyDown(i), dsi_GetKeyDownRep(i));
        }

        for(i=0; i < dsi_NumKeyUps(); i++)
        {
            m_pClientShell->OnKeyUp(m_pClientShell, dsi_GetKeyUp(i));
        }

        dsi_ClearKeyDowns();
        dsi_ClearKeyUps();
    }
}

void CClientMgr::ForwardCommandChanges(int *pChanges, int nChanges)
{
	int i;

    if(m_pClientShell)
	{
        for(i=0; i < nChanges; i++)
		{
            if(m_Commands[m_iCurInputSlot][pChanges[i]])
		{
                m_pClientShell->OnCommandOn(m_pClientShell, pChanges[i]);
			}
			else
			{
                m_pClientShell->OnCommandOff(m_pClientShell, pChanges[i]);
			}
		}
	}
}

void CClientMgr::UpdateFrameRate() { m_FPSTracker.Add(1.0f); m_FPSTracker.Update(m_FrameTime); }
// Form: AVP2 src/client/cutil.cpp cm_AddSharedTexture (dl_AddHead onto m_SharedTextures; null test as an enclosing if).
SharedTexture *cm_AddSharedTexture(CClientMgr *pMgr,FileRef_t *pRef)
{
    FileIdentifier_t *id=cf_GetFileIdentifier(pMgr->m_hFileMgr,pRef,3);
    if(id) {
    SharedTexture *t=(SharedTexture *)id->m_pData;
    if(t) {
        if(!t->m_pRenderData) { r_BindTexture(t); cm_OnTextureBound(pMgr); }
        return t;
    }
    t=(SharedTexture *)sb_Allocate((StructBank *)pMgr->m_Unk_C94);
    // Native allocation path has no null guard before memset.
    memset(t,0,sizeof(SharedTexture));
    dl_AddHead(&pMgr->m_SharedTextures,&t->m_Link,t);
    t->m_pFile=id; id->m_pData=t; r_BindTexture(t); cm_OnTextureBound(pMgr); return t;
    }
    return NULL;
}
void cm_FreeSharedTexture(CClientMgr *pMgr,SharedTexture *t)
{
    dl_Remove(&t->m_Link); --pMgr->m_SharedTextures.m_nElements;
    if(t->m_pFile) t->m_pFile->m_pData=NULL;
    r_UnbindTexture(t); sb_Free((StructBank *)pMgr->m_Unk_C94,t);
}
void cm_FreeSharedTextures(CClientMgr *pMgr)
{
    DLink *head=&pMgr->m_SharedTextures.m_Head,*next;
    for(DLink *p=head->m_pNext;p!=head;p=next) { next=p->m_pNext; cm_FreeSharedTexture(pMgr,(SharedTexture *)p->m_pData); }
}
void TagTexture(SharedTexture *t) { if(t) t->m_Tagged|=1; }
void _TagSpriteTextures(Sprite_t *pSprite)
{
    CUtilSpriteView_OURS *s=(CUtilSpriteView_OURS *)pSprite;
    for(DDWORD i=0;i<s->m_nAnims;++i) for(DDWORD j=0;j<s->m_pAnims[i].m_nFrames;++j)
        TagTexture((SharedTexture *)s->m_pAnims[i].m_pFrames[j].m_Value);
}
void cm_UntagAllTextures(CClientMgr *pMgr)
{
    DLink *head=&pMgr->m_SharedTextures.m_Head;
    for(DLink *p=head->m_pNext;p!=head;p=p->m_pNext) ((SharedTexture *)p->m_pData)->m_Tagged&=~1UL;
}
void cm_TagUsedTextures(CClientMgr *pMgr)
{
    DDWORD i; DLink *head,*p;
    if(pMgr->m_pCurShell) {
        CUtilWorldView_OURS *w=((CUtilShellView_OURS *)pMgr->m_pCurShell)->m_pWorld;
        if(w) {
            _TagWorldBspTextures(w->m_pMainBsp);
            for(i=0;i<w->m_nWorldModels;++i) _TagWorldBspTextures(*(WorldBsp_t **)w->m_pWorldModels[i]);
        }
    }
    head=&pMgr->m_ObjectMgr.m_ObjectLists[OT_MODEL].m_Head;
    for(p=head->m_pNext;p!=head;p=p->m_pNext) TagTexture(((CUtilModelView_OURS *)p->m_pData)->m_pTexture);
    head=&pMgr->m_Sprites.m_Head;
    for(p=head->m_pNext;p!=head;p=p->m_pNext) _TagSpriteTextures((Sprite_t *)p->m_pData);
    head=&pMgr->m_ObjectMgr.m_ObjectLists[OT_PARTICLESYSTEM].m_Head;
    for(p=head->m_pNext;p!=head;p=p->m_pNext) TagTexture(((ParticleSystem_t *)p->m_pData)->m_pCurTexture);
    TagTexture(pMgr->m_pMasterPalette);
    for(i=0;i<6;++i) TagTexture((SharedTexture *)pMgr->m_Unk_101C[i]);
    CUtilRenderView_OURS *render=(CUtilRenderView_OURS *)&g_Render;
    if(render->m_bInitted) {
        TagTexture(render->m_pEnvMap);
        for(i=0;i<2;++i) TagTexture(render->m_Pans[i].m_pTexture);
    }
}
void _TagWorldBspTextures(WorldBsp_t *pBsp)
{
    CUtilBspView_OURS *b=(CUtilBspView_OURS *)pBsp;
    for(DDWORD i=0;i<b->m_nSurfaces;++i) TagTexture(b->m_pSurfaces[i].m_pTexture);
}
// Form: AVP2 src/client/cutil.cpp cm_BindUnboundTextures (list walk from m_SharedTextures.m_Head).
void cm_BindUnboundTextures(CClientMgr *pMgr)
{
    for(DLink *p=pMgr->m_SharedTextures.m_Head.m_pNext;p!=&pMgr->m_SharedTextures.m_Head;p=p->m_pNext) {
        SharedTexture *t=(SharedTexture *)p->m_pData;
        if(!t->m_pRenderData) { r_BindTexture(t); cm_OnTextureBound(pMgr); }
    }
}
void cm_FreeUnusedSharedTextures(CClientMgr *pMgr)
{
    DLink *head=&pMgr->m_SharedTextures.m_Head,*next;
    for(DLink *p=head->m_pNext;p!=head;p=next) {
        next=p->m_pNext; SharedTexture *t=(SharedTexture *)p->m_pData;
        if(!(t->m_Tagged&1)) cm_FreeSharedTexture(pMgr,t);
    }
}

void cm_AddToObjectMap(CClientMgr *pClientMgr, WORD id)
{
    DRecord *newMap;
    DDWORD newSize;

	// Make sure the object map is large enough.
    if(pClientMgr->m_ObjectMapSize <= id)
	{
		newSize = id + 100;
        newMap = (DRecord*)dalloc(sizeof(DRecord) * newSize);
        memset(newMap, 0, sizeof(DRecord) * newSize);

        memcpy(newMap, pClientMgr->m_ObjectMap, sizeof(DRecord) * pClientMgr->m_ObjectMapSize);
		dfree(pClientMgr->m_ObjectMap);
		pClientMgr->m_ObjectMap = newMap;
		pClientMgr->m_ObjectMapSize = newSize;
	}
}

void cm_ClearObjectMapEntry(CClientMgr *pClientMgr, WORD id)
{
    if(id < pClientMgr->m_ObjectMapSize)
	{
		pClientMgr->m_ObjectMap[id].m_nRecordType = 0;
        pClientMgr->m_ObjectMap[id].m_pRecordData = NULL;
	}
}

DObject* cm_FindObject(CClientMgr *pClientMgr, WORD id)
{
    if(id < pClientMgr->m_ObjectMapSize && pClientMgr->m_ObjectMap[id].m_nRecordType == RECORDTYPE_LTOBJECT)
        return (DObject*)pClientMgr->m_ObjectMap[id].m_pRecordData;

    return NULL;
}

DRecord* cm_FindRecord(CClientMgr *pClientMgr, WORD id)
{
    if(id < pClientMgr->m_ObjectMapSize)
		return &pClientMgr->m_ObjectMap[id];

    return NULL;
}

void cm_ScaleObject(CClientMgr *pMgr,DObject *o,DVector *scale)
{
    BOOL changed=!(scale->x==o->m_Scale.x && scale->y==o->m_Scale.y && scale->z==o->m_Scale.z);
    o->m_Scale=*scale;
    CUtilWorldView_OURS *w=pMgr->m_pCurShell?((CUtilShellView_OURS *)pMgr->m_pCurShell)->m_pWorld:NULL;
    if(w) {
        float radius=g_ObjectTypeFns[o->m_ObjectType].m_RadiusFn(o);
        DVector *pos=g_ObjectTypeFns[o->m_ObjectType].m_CenterFn(o);
        obj_AddNodeObjToBsp(w->m_pMainBsp,o,pos,radius);
    }
    if(changed && o->m_ObjectType==OT_MODEL) cm_UpdateModelDims(pMgr,(ModelInstance *)o);
}
void ShowBadRadius(DObject *o,float radius)
{
    if(g_DebugLevel>=1) {
        if(o->m_ObjectType==OT_MODEL && ((CUtilModelView_OURS *)o)->m_pModel)
            dsi_PrintToConsole("Model %s has suspiciously large internal dims (%f).",((CUtilModelNameView_OURS *)((CUtilModelView_OURS *)o)->m_pModel)->m_Name,radius);
        else dsi_PrintToConsole("An object (type %d) has suspiciously large internal dims (%f).",o->m_ObjectType,radius);
    }
}
void cm_RelocateObject(CClientMgr *pMgr,DObject *o) { cm_MoveObject(pMgr,o,&o->m_Pos,TRUE); }
void cm_UpdateModelDims(CClientMgr *pMgr,ModelInstance *pInstance)
{
    MoveState state; DObject *o=(DObject *)pInstance;
    if(o->m_ClientFlags&CF_DONTSETDIMS) return;
    CUtilAnimInfoView_OURS *anim=((CUtilModelView_OURS *)o)->m_pCurAnim;
    if(!anim || !pMgr->m_pCurShell) return;
    CUtilWorldView_OURS *w=((CUtilShellView_OURS *)pMgr->m_pCurShell)->m_pWorld;
    if(!w) return;
    state.Setup(w->m_pMainBsp,pMgr->m_MoveAbstract,o,o->m_BPriority);
    DVector dims=anim->m_Dims;
    dims.x*=o->m_Scale.x; dims.y*=o->m_Scale.y; dims.z*=o->m_Scale.z;
    ChangeObjectDimensions(&state,dims,FALSE,TRUE);
}
// OURS: Client.exe 0x26b0 native copies pos member-wise (VEC_COPY); the bounding box is formed with VEC_SUB/VEC_ADD.
void cm_MoveObject(CClientMgr *pMgr,DObject *o,DVector *pos,BOOL force)
{
    if(!force) { DVector diff=o->m_Pos-*pos; if(diff.MagSqr()<0.001f) return; }
    VEC_COPY(o->m_Pos,*pos); VEC_SUB(o->m_MinBox,o->m_Pos,o->m_Dims); VEC_ADD(o->m_MaxBox,o->m_Pos,o->m_Dims);
    CUtilWorldView_OURS *w=pMgr->m_pCurShell?((CUtilShellView_OURS *)pMgr->m_pCurShell)->m_pWorld:NULL;
    if(w) {
        if(o->HasWorldModel() && ((WorldModelInstance *)o)->m_pWorldData) RetransformWorldModel((WorldModelInstance *)o);
        o->m_Radius=g_ObjectTypeFns[o->m_ObjectType].m_RadiusFn(o);
        if(o->m_Radius>3000.0f) ShowBadRadius(o,o->m_Radius);
        DVector *actualPos=g_ObjectTypeFns[o->m_ObjectType].m_CenterFn(o);
        obj_AddNodeObjToBsp(w->m_pMainBsp,o,actualPos,o->m_Radius);
    }
}
// Form: Client.exe 2.1 cm_RotateObject; m_Rotation copied member-wise (VEC_COPY + spin), and the
//   DObject::HasWorldModel predicate written inline (same compares, branch form of the native body).
void cm_RotateObject(CClientMgr *pMgr,DObject *o,DRotation *rotation)
{
    VEC_COPY(o->m_Rotation.m_Vec,rotation->m_Vec); o->m_Rotation.m_Spin=rotation->m_Spin;
    CUtilWorldView_OURS *w=pMgr->m_pCurShell?((CUtilShellView_OURS *)pMgr->m_pCurShell)->m_pWorld:NULL;
    if(w && (o->m_ObjectType==OT_WORLDMODEL || o->m_ObjectType==OT_CONTAINER) && ((WorldModelInstance *)o)->m_pWorldData) obj_SetupWorldModelTransform((WorldModelInstance *)o);
}
// Form: Client.exe 2.1 cm_MoveAndRotateObject; pos and rotation copied member-wise (VEC_COPY + spin) and the
//   DObject::HasWorldModel predicate written inline (same compares as cm_RotateObject).
void cm_MoveAndRotateObject(CClientMgr *pMgr,DObject *o,DVector *pos,DRotation *rotation)
{
    VEC_COPY(o->m_Pos,*pos); VEC_COPY(o->m_Rotation.m_Vec,rotation->m_Vec); o->m_Rotation.m_Spin=rotation->m_Spin;
    CUtilWorldView_OURS *w=pMgr->m_pCurShell?((CUtilShellView_OURS *)pMgr->m_pCurShell)->m_pWorld:NULL;
    if(w) {
        if((o->m_ObjectType==OT_WORLDMODEL || o->m_ObjectType==OT_CONTAINER) && ((WorldModelInstance *)o)->m_pWorldData) obj_SetupWorldModelTransform((WorldModelInstance *)o);
        DVector *actualPos=g_ObjectTypeFns[o->m_ObjectType].m_CenterFn(o);
        o->m_Radius=g_ObjectTypeFns[o->m_ObjectType].m_RadiusFn(o);
        obj_AddNodeObjToBsp(w->m_pMainBsp,o,actualPos,o->m_Radius);
    }
}
