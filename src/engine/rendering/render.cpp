// RECONSTRUCTED ordinary LT1 renderer-host source. Names marked OURS are descriptive.
// AVP2 render.cpp supplies ancestry; native LT1 cache/palette/attachment/DLL ABI is authoritative.
#define __CLIENTSHELL_METHODS__ // CClientMgr::InitConsole is used by this TU.
#define __LT1_PACKET_MEMBERS__   // OURS: packet.h TU-context guard (full LT1 CPacket member set; Shogo Linux symbols)
#include <string.h>
#include "bdefs.h"
#include "de_memory.h"
#include "servermgr_lt1.h"
#include "soundmgr.h"
#define __CLIENTMGR_IMPL__ // OURS. Complete CClientMgr with embedded CSoundMgr.
#include "clientmgr_lt1.h"
#include "dsys_interface.h"
#include "concommand.h"
#include "sprite_lt1.h"
#include "dstream.h"

#include <stdio.h>
#include <stdarg.h>
// Candidate Render.cpp fragment from the LT1 sys-cache initialization in AVP2/Jupiter.
// Blood II target layout and owner are hypotheses; the routine is independently strict-matched.
#include "dlink.h"

struct SysCache
{
    unsigned long m_MaxMem;
    unsigned long m_CurMem;
    DList m_List;
};

void sc_Init(SysCache *pCache, unsigned long maxMem)
{
    dl_InitList(&pCache->m_List);
    pCache->m_CurMem = 0;
    pCache->m_MaxMem = maxMem;
}

// LT1 renderer-facing callbacks are declared as unresolved native dependencies only where
// the verified RenderStruct ABI and r_InitRenderStruct wiring identify their slots.
struct SharedTexture; struct DEPalette;
struct RenderStructInit_t { RMode m_Mode; HWND m_hWnd; };
struct DEPalMgr_t;
#include "render_host_lt1.h"
#include "render.h"
typedef char RenderStruct_t_size_check[sizeof(RenderStruct_t) == 0x110 ? 1 : -1];
class DObject; struct Attachment_t;
struct TextureData; struct SharedTexture; struct DEPalette; struct Colour;
extern DObject *r_ProcessAttachment(DObject *, Attachment_t *);
extern TextureData *r_GetTexture(SharedTexture *, void *);
extern void r_FreeTexture(SharedTexture *);
extern DEPalette *r_DLinkToPalette(DLink *);
extern Colour *r_GetPaletteColours(DEPalette *);
extern void *r_GetPaletteUnknownFunc(DEPalette *);
extern void r_SetPaletteUnknownFunc(DEPalette *, void *);
extern void r_RunConsoleString(char *);
extern void r_ConsolePrint(char *, ...);
extern HCONSOLEVAR_t *ci_GetConsoleVar(char *);
extern float r_GetParameterValueFloat(HCONSOLEVAR_t *);
extern char *ci_GetVarValueString(HCONSOLEVAR_t *);
extern void con_BlastServer(int argc, char *argv[]);    // consolecommands.cpp; empty in release (0x4480)
extern RenderStruct_t g_Render;
// BINARY_DECOMPILED LT1 initializer: Client 0x44e50/160; its 13 callback slots, clear lengths, and g_Render address are verified by renderer ABI checks and target disassembly.
// Callback-role aliases follow docs/seed_pass/renderer.md; r_ProcessAttachment and ci_* use canonical Client binding names, while remaining helper names are OURS/source-guided hypotheses.
void r_InitRenderStruct(int bFullClear)
{
    if (bFullClear)
        memset(&g_Render, 0, 0x108);
    else
        memset(&g_Render, 0, 0xd8);
    g_Render.m_EngineCallback[0] = (void *)r_ProcessAttachment;
    g_Render.m_EngineCallback[1] = (void *)r_GetTexture;
    g_Render.m_EngineCallback[2] = (void *)r_FreeTexture;
    g_Render.m_EngineCallback[3] = (void *)r_DLinkToPalette;
    g_Render.m_EngineCallback[4] = (void *)r_GetPaletteColours;
    g_Render.m_EngineCallback[5] = (void *)r_GetPaletteUnknownFunc;
    g_Render.m_EngineCallback[6] = (void *)r_SetPaletteUnknownFunc;
    g_Render.m_EngineCallback[7] = (void *)r_RunConsoleString;
    g_Render.m_EngineCallback[8] = (void *)r_ConsolePrint;
    g_Render.m_EngineCallback[9] = (void *)ci_GetConsoleVar;
    g_Render.m_EngineCallback[10] = (void *)r_GetParameterValueFloat;
    g_Render.m_EngineCallback[11] = (void *)ci_GetVarValueString;
    g_Render.m_EngineCallback[12] = (void *)con_BlastServer;
}

// Native LT1 texture and palette views. Members are measured in Client and both renderer oracles.
struct TextureData {
    unsigned long m_ResType;
    unsigned char m_Header[0x24];
    DLink m_Link;
    unsigned long m_AllocSize;
    DEPalette *m_pPalette;
    void *m_pSections;
    SharedTexture *m_pSharedTexture;
    unsigned long m_CacheFlags; // OURS: native cache registration writes 2.
};
struct SharedTexture {
    void *m_pRenderData;
    TextureData *m_pEngineData;
    unsigned long m_Unknown8;
    unsigned char m_Remaining[0x20-0xc];
    struct FileIdentifier_t *m_pFile;
};
#include "palette_lt1.h"
struct TextureData_t;
DRESULT dtx_Create(DStream *,DEPalMgr_t *,TextureData_t **,int);
void dtx_Destroy(TextureData_t *);
DStream *cf_OpenFileIdent(ClientFileMgr_t *,FileIdentifier_t *);
DEPalMgr_t *pal_CreatePalMgr();
void pal_DestroyPalMgr(DEPalMgr_t *);
void pal_DeletePalette(DEPalMgr_t *,DEPalette *);

// OURS. Pair the node-transform and quaternion headers as in impl_common.cpp.
// LT1 include order is inferred.
#include "impl_common.h"
#include "quat_lt1.h"

void con_WhitePrintf(char *,...);
int con_LoadBackground();
void c_CommandHandler(char *);
void vid_StopVideo();
BOOL cis_RendererIsHere(RenderStruct_t *);
BOOL cis_RendererGoingAway();
extern ConsoleState_t g_ClientConsoleState;
extern int g_bNullRender; // Native engine variable NullRender, ClientMgr.cpp and target branch verified.

SysCache g_SysCache;
RMode g_RMode;
RenderStruct_t g_Render;

// Memory watch queries (Client 0x44e30 / 0x44e40, before r_InitRenderStruct). Names: memorywatch.cpp's (OURS).
unsigned long r_GetInternalTextureMemory()
{
    return g_SysCache.m_CurMem;
}

unsigned long r_GetRendererTextureMemory()
{
    return g_Render.m_TextureMemory;
}

void r_UnloadSystemTexture(TextureData *pTexture)
{
    g_SysCache.m_CurMem-=pTexture->m_AllocSize;
    pTexture->m_pSharedTexture->m_pEngineData=0;
    dl_Remove(&pTexture->m_Link);
    --g_SysCache.m_List.m_nElements;
    dfree(pTexture);
}

// OURS name for the native eviction helper: returns the number evicted, or -1 if no room exists.
int sc_MakeRoom(CClientMgr *,SysCache *pCache,unsigned long required)
{
    DLink *pHead;   // list head held in a register natively (cmp [head+4],head)
    int evicted=0;
    pHead=&pCache->m_List.m_Head;
    while(required+pCache->m_CurMem>pCache->m_MaxMem) {
        if(pHead->m_pNext==pHead) return -1;
        r_UnloadSystemTexture((TextureData *)pHead->m_pPrev->m_pData);
        ++evicted;
    }
    return evicted;
}

// OURS: system-cache load path (Client 0x44f70/272); insertion re-read matches native, the rest is the existing form.
TextureData *r_LoadSystemTexture(SharedTexture *pShared,int *pEvicted)
{
    TextureData *pData=0;
    CClientMgr *pMgr=g_ClientGlob.m_pClientMgr;
    if(!pShared->m_pFile) return 0;
    DStream *pStream=cf_OpenFileIdent(pMgr->m_hFileMgr,pShared->m_pFile);
    if(!pStream) return 0;
    DRESULT result=dtx_Create(pStream,g_Render.m_PaletteList,(TextureData_t **)&pData,0);
    pStream->Release();
    if(result!=DE_OK) return 0;
    *pEvicted=sc_MakeRoom(pMgr,&g_SysCache,pData->m_AllocSize);
    if(*pEvicted==-1) { dtx_Destroy((TextureData_t *)pData); return 0; }
    pData->m_CacheFlags=2;
    DLink *pLink=&pData->m_Link;
    pLink->m_pData=pData;
    pLink->m_pPrev=&g_SysCache.m_List.m_Head;
    pLink->m_pNext=g_SysCache.m_List.m_Head.m_pNext;
    g_SysCache.m_List.m_Head.m_pNext->m_pPrev=pLink;   // OURS: native 0x44f70 re-reads the head global here (same as r_GetTexture)
    pLink->m_pPrev->m_pNext=pLink;
    ++g_SysCache.m_List.m_nElements;
    g_SysCache.m_CurMem+=pData->m_AllocSize;
    pShared->m_pEngineData=pData;
    pData->m_pSharedTexture=pShared;
    return pData;
}

// OURS: MRU-touch path of r_GetTexture; Client 0x44ef0/128 bytes incl. padding is EXACT with the head re-read above.
TextureData *r_GetTexture(SharedTexture *pShared,void *pOut)
{
    TextureData *pData=pShared->m_pEngineData;
    if(pData) {
        dl_Remove(&pData->m_Link);
        --g_SysCache.m_List.m_nElements;
        DLink *pLink=&pData->m_Link;
        pLink->m_pData=pData;
        pLink->m_pPrev=&g_SysCache.m_List.m_Head;
        pLink->m_pNext=g_SysCache.m_List.m_Head.m_pNext;
        g_SysCache.m_List.m_Head.m_pNext->m_pPrev=pLink;   // OURS: native 0x44ef0 re-reads the head global here (not the copied pLink->m_pNext)
        pLink->m_pPrev->m_pNext=pLink;
        ++g_SysCache.m_List.m_nElements;
        return pData;
    }
    int evicted;
    return r_LoadSystemTexture(pShared,pOut?(int *)pOut:&evicted);
}
void r_FreeTexture(SharedTexture *pTexture)
{
    if(pTexture->m_pEngineData) r_UnloadSystemTexture(pTexture->m_pEngineData);
}
DEPalette *r_DLinkToPalette(DLink *pLink) { return (DEPalette *)pLink->m_pData; }
Colour *r_GetPaletteColours(DEPalette *pPalette) { return pPalette?pPalette->m_Colors:0; }
void *r_GetPaletteUnknownFunc(DEPalette *pPalette) { return pPalette?pPalette->m_pRenderData:0; }
void r_SetPaletteUnknownFunc(DEPalette *pPalette,void *pData) { if(pPalette) pPalette->m_pRenderData=pData; }
void r_RunConsoleString(char *pStr) { cc_HandleCommand(&g_ClientConsoleState,pStr); }
void r_ConsolePrint(char *pFormat,...)
{
    char message[300];
    va_list args;
    va_start(args,pFormat);
    vsprintf(message,pFormat,args);
    va_end(args);
    con_WhitePrintf(message);
}
float r_GetParameterValueFloat(HCONSOLEVAR_t *pVar) { return pVar?((DECommandVar_t *)pVar)->floatVal:0.0f; }

// AVP2 seed macro back-evolved to the original DE codes, diagnostic names and ClientGlob flag.
#define RETURN_INITRENDER_ERROR(err,param) { \
    dsi_OnReturnError(err); \
    if(g_DebugLevel>=1) dsi_PrintToConsole(g_ReturnErrString,"r_InitRender",#err,param); \
    g_ClientGlob.m_bInitializingRenderer=FALSE; return err; }

// OURS: r_InitRender guard orientation (if(!flag){...} else return DE_OK), setup-NULL exit before the
// setup call, and Init-failure exit as an if/else; chosen by native block layout (shared DE_OK epilogue,
// fallthrough error tails). Residual 2-byte diff: native compares Init result with cmp eax,edi (zero reg).
DRESULT r_InitRender(CClientMgr *pClientMgr,RMode *pMode)
{
    RenderStructInit_t init;
    int initResult;   // OURS name: native compares the Init result with the zeroed edi (cmp eax,edi), a result local
    typedef void (*RenderDLLSetupFn)(RenderStruct_t *);
    RenderDLLSetupFn setup;
    char str[200];
    HWND hWnd;
    if(!g_ClientGlob.m_bInitializingRenderer) {
    g_ClientGlob.m_bInitializingRenderer=TRUE;
    r_TermRender(pClientMgr,0);
    hWnd=(HWND)dsi_GetMainWindow();
    ShowWindow(hWnd,SW_RESTORE);
    sc_Init(&g_SysCache,10000000);
    memset(&init,0,sizeof(init));
    init.m_hWnd=hWnd;
    memcpy(&init.m_Mode,pMode,sizeof(RMode));
    g_Render.m_hRenderDLL=LoadLibrary(pMode->m_RenderDLL);
    if(!g_Render.m_hRenderDLL) {
        cm_SetupError(pClientMgr,DE_ERRORLOADINGRENDERDLL,pMode->m_RenderDLL);
        RETURN_INITRENDER_ERROR(DE_ERRORLOADINGRENDERDLL,pMode->m_RenderDLL);
    }
    setup=(RenderDLLSetupFn)GetProcAddress(g_Render.m_hRenderDLL,"RenderDLLSetup");
    if(!setup) {
        FreeLibrary(g_Render.m_hRenderDLL);
        g_Render.m_hRenderDLL=0;
        cm_SetupError(pClientMgr,DE_ERRORLOADINGRENDERDLL,pMode->m_RenderDLL);
        RETURN_INITRENDER_ERROR(DE_ERRORLOADINGRENDERDLL,pMode->m_RenderDLL);
    }
    setup(&g_Render);
        g_Render.m_Width=pMode->m_Width;
        g_Render.m_Height=pMode->m_Height;
        initResult=g_Render.Init(&init);
        if(initResult!=0) {
            FreeLibrary(g_Render.m_hRenderDLL);
            g_Render.m_hRenderDLL=0;
            cm_SetupError(pClientMgr,DE_ERRORLOADINGRENDERDLL,pMode->m_RenderDLL);
            RETURN_INITRENDER_ERROR(DE_ERRORLOADINGRENDERDLL,pMode->m_RenderDLL);
        }
        else {
            pClientMgr->InitConsole();
            g_Render.m_PaletteList=pal_CreatePalMgr();
            if(pClientMgr->m_pMasterPalette && g_Render.SetMasterPalette)
                g_Render.SetMasterPalette(pClientMgr->m_pMasterPalette);
            if(!cis_RendererIsHere(&g_Render)) {
                FreeLibrary(g_Render.m_hRenderDLL);
                g_Render.m_hRenderDLL=0;
                cm_SetupError(pClientMgr,DE_UNABLETORESTOREVIDEO);
                RETURN_INITRENDER_ERROR(DE_UNABLETORESTOREVIDEO," ");
            }
            g_Render.m_bInitted=TRUE;
            if(pClientMgr->m_pClientShell) pClientMgr->m_pClientShell->OnEvent(pClientMgr->m_pClientShell,5,0);
            if(!pClientMgr->BindClientShellWorlds()) {
                g_Render.m_bInitted=FALSE;
                FreeLibrary(g_Render.m_hRenderDLL);
                g_Render.m_hRenderDLL=0;
                RETURN_INITRENDER_ERROR(DE_ERRORBINDINGWORLD," ");
            }
            SetFocus(hWnd);
            pClientMgr->BindSharedTextures();
            g_Render.SetSoftSky((SharedTexture **)pClientMgr->m_Unk_101C);
            memcpy(&g_RMode,&init.m_Mode,sizeof(RMode));
            sprintf(str,"carddesc %s",init.m_Mode.m_InternalName); c_CommandHandler(str);
            sprintf(str,"renderdll %s",init.m_Mode.m_RenderDLL); c_CommandHandler(str);
            sprintf(str,"screenwidth %d",init.m_Mode.m_Width); c_CommandHandler(str);
            sprintf(str,"screenheight %d",init.m_Mode.m_Height); c_CommandHandler(str);
            con_LoadBackground();
            if(pClientMgr->m_pClientShell) pClientMgr->m_pClientShell->OnEvent(pClientMgr->m_pClientShell,3,0);
            g_ClientGlob.m_bInitializingRenderer=FALSE;
            return DE_OK;
        }
    }
    else return DE_OK;
}

DRESULT r_TermRender(CClientMgr *pClientMgr,int surfaceHandling)
{
    if(!g_Render.m_bInitted) return DE_OK;
    if(pClientMgr->m_pClientShell) pClientMgr->m_pClientShell->OnEvent(pClientMgr->m_pClientShell,4,0);
    vid_StopVideo();
    if(!cis_RendererGoingAway() && surfaceHandling==1) {
        cm_SetupError(pClientMgr,DE_UNABLETORESTOREVIDEO);
        RETURN_ERROR(1,r_TermRender,DE_UNABLETORESTOREVIDEO);
    }
    pClientMgr->TermConsole();
    pClientMgr->UnbindSharedTextures();
    pClientMgr->UnbindClientShellWorlds();
    if(g_Render.m_hRenderDLL) {
        g_Render.Term();
        FreeLibrary(g_Render.m_hRenderDLL);
        g_Render.m_hRenderDLL=0;
    }
    DLink *next;
    for(DLink *link=g_SysCache.m_List.m_Head.m_pNext;link!=&g_SysCache.m_List.m_Head;link=next) {
        next=link->m_pNext;
        r_UnloadSystemTexture((TextureData *)link->m_pData);
    }
    if(g_Render.m_PaletteList) { pal_DestroyPalMgr(g_Render.m_PaletteList); g_Render.m_PaletteList=0; }
    if(!g_bNullRender) ClipCursor(0);
    g_Render.m_bInitted=FALSE;
    r_InitRenderStruct(FALSE);
    return DE_OK;
}
void r_BindTexture(SharedTexture *pTexture)
{
    pTexture->m_Unknown8=0;
    pTexture->m_pEngineData=0;
    if(g_Render.m_bInitted) g_Render.BindTexture(pTexture);
}
void r_UnbindTexture(SharedTexture *pTexture)
{
    if(g_Render.m_bInitted) g_Render.UnbindTexture(pTexture);
    if(pTexture->m_pEngineData) {
        r_UnloadSystemTexture(pTexture->m_pEngineData);
        pTexture->m_pEngineData=0;
    }
}
// OURS names for the measured palette eviction and callback adapter.
void r_DeletePalette(DEPalette *pPalette)
{
    if(!g_Render.m_bInitted || !g_Render.QueryDeletePalette(pPalette)) return;
    pal_DeletePalette(g_Render.m_PaletteList,pPalette);
    DLink *next;
    for(DLink *link=g_SysCache.m_List.m_Head.m_pNext;link!=&g_SysCache.m_List.m_Head;link=next) {
        next=link->m_pNext;
        TextureData *pTexture=(TextureData *)link->m_pData;
        if(pTexture->m_pPalette==pPalette) r_UnloadSystemTexture(pTexture);
    }
}
void pal_ForEachPalette(DEPalMgr_t *,void (*)(DEPalette *,void *),void *);
// Shogo Mac r_DeletePalettes__FP10CClientMgr (ClientShell.cpp calls it): every palette through r_DeletePalette.
void r_DeletePalettes(CClientMgr *pClientMgr)
{
    pal_ForEachPalette(g_Render.m_PaletteList,(void (*)(DEPalette *,void *))r_DeletePalette,pClientMgr);
}

void cm_MoveObject(CClientMgr *,DObject *,DVector *,BOOL);
void cm_RotateObject(CClientMgr *,DObject *,DRotation *);

// Shogo Mac r_ProcessAttachment calls ToModel. Body as in s_client.cpp.
inline ModelInstance *ToModel(DObject *pObj) { return (ModelInstance*)pObj; }

DObject *r_ProcessAttachment(DObject *pParent, Attachment_t *pAttachment)
{
    // OURS local names. Shogo Mac calls cm_RotateObject in each arm.
    DObject *pChild;
    DVector pos, forward, right, up;
    DRotation socketRot;
    DMatrix mParent, mOffset, mTemp;
    DRotation childRot;
    CClientMgr *pMgr = g_ClientGlob.m_pClientMgr;

    pChild = cm_FindObject(pMgr, pAttachment->m_nChildID);
    if(pChild)
    {
        if(pParent->m_ObjectType == OT_MODEL && pAttachment->m_iSocket != (DDWORD)-1)
        {
            ic_SetupModelNodeTransform(ToModel(pParent), pAttachment->m_iSocket, &pos, &socketRot);

            quat_GetVectors((float*)&pParent->m_Rotation, (float*)&right, (float*)&up, (float*)&forward);
            VEC_ADDSCALED(pos, pos, right, pAttachment->m_OffsetPos.x);
            VEC_ADDSCALED(pos, pos, up, pAttachment->m_OffsetPos.y);
            VEC_ADDSCALED(pos, pos, forward, pAttachment->m_OffsetPos.z);
            cm_MoveObject(pMgr, pChild, &pos, FALSE);

            quat_ConvertToMatrix((float*)&socketRot, mParent.m);
            quat_ConvertToMatrix((float*)&pAttachment->m_OffsetRot, mOffset.m);
            MatMul(&mTemp, &mOffset, &mParent);
            quat_ConvertFromMatrix((float*)&childRot, mTemp.m);
            cm_RotateObject(pMgr, pChild, &childRot);
        }
        else
        {
            VEC_COPY(pos, pParent->m_Pos);

            quat_GetVectors((float*)&pParent->m_Rotation, (float*)&right, (float*)&up, (float*)&forward);
            VEC_ADDSCALED(pos, pos, right, pAttachment->m_OffsetPos.x);
            VEC_ADDSCALED(pos, pos, up, pAttachment->m_OffsetPos.y);
            VEC_ADDSCALED(pos, pos, forward, pAttachment->m_OffsetPos.z);
            cm_MoveObject(pMgr, pChild, &pos, FALSE);

            quat_ConvertToMatrix((float*)&pParent->m_Rotation, mParent.m);
            quat_ConvertToMatrix((float*)&pAttachment->m_OffsetRot, mOffset.m);
            MatMul(&mTemp, &mOffset, &mParent);
            quat_ConvertFromMatrix((float*)&childRot, mTemp.m);
            cm_RotateObject(pMgr, pChild, &childRot);
        }
    }

    return pChild;
}
