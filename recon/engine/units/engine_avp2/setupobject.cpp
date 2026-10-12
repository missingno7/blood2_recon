// RECONSTRUCTED SOURCE -- not original Monolith source.
// Source owner hypothesis: DE Client setupobject.cpp, supported by AVP2-Reconstructed
// src/client/setupobject.cpp, Shogo Mac symbol/TU evidence, and B2.1 native adjacency.
// Names/signatures are seed/native-supported; the offset-only views below remain OURS.
#include <stddef.h>
#include "bdefs.h"
#define __CLIENTSHELL_WORLD__ // candidate TU needs the client Model/Nexus and MainWorld views
#include "clientmgr_lt1.h"
#include "dlink.h"
#include "dstream.h"
#include "sprite_lt1.h"
#include "struct_bank.h"

// Minimal FileRef / FileIdentifier views used here. Do not pull in the full file-manager header:
// its StructBank_t would collide with the server-manager layout included by clientmgr_lt1.h.
struct FileRef_t { int m_FileType; char *m_pFilename; unsigned short m_FileID; };
struct FileIdentifier_t { void *m_pData; };

// Same measured 0x1c input record used by shellnet.cpp and ClientMgr.cpp.
typedef struct InternalObjectSetup_t
{
    FileRef_t m_Filename;                  // +0x00, 0x0c bytes
    FileRef_t m_SkinName;                  // +0x0c, 0x0c bytes
    ObjectCreateStruct *m_pSetup;           // +0x18
} InternalObjectSetup;

extern WorldData *w_FindWorldModel(DLink *pListHead, char *pName);
extern const char *cf_GetFilename(ClientFileMgr_t *, FileRef_t *);
extern FileIdentifier_t *cf_GetFileIdentifier(ClientFileMgr_t *, FileRef_t *, unsigned char);
extern DStream *cf_OpenFile(ClientFileMgr_t *, FileRef_t *);
extern DRESULT cm_SetupError(CClientMgr *, DRESULT, ...);
extern Sprite_t *spr_Create(CClientMgr *, DStream *);
extern Model *model_Load(DStream *);
extern char *model_AddToStringList(Model *, char *);

// The existing ClientShell.cpp local views, repeated here only for this candidate.
#include "leech_lt1.h"
extern LeechDef g_ClientModelLeechDef;

// OURS placement: genuine used LT1 Nexus helpers, original signatures attested
// by Shogo Mac; bodies preserved from current ClientShell.cpp source.
inline Leech* nexus_CreateLeech(LeechDef *pDef, void *pUserData)
{
	Leech *pRet;

	pRet = (Leech*)sb_Allocate(&g_LeechBank);
	if(pRet)
	{
		pRet->m_pDef = pDef;
		pRet->m_pUserData = pUserData;
	}

	return pRet;
}

inline void nexus_AddLeech(Nexus *pNexus, Leech *pLeech)
{
	if(pLeech)
	{
		dl_Insert((DLink*)&pNexus->m_LeechHead, &pLeech->m_Link);
		pLeech->m_Link.m_pData = pLeech;
	}
}


// BINARY_GUIDED body for Client.exe 0x58d70 / 234 bytes.
// The AVP2 setupobject.cpp function is a structural seed; its additional dimensions
// work is absent from this Blood II body and is deliberately omitted here.


// BINARY_GUIDED body for Client.exe 0x58b10 / 511 bytes.
// model_Load at 0x36170 is the parent-supplied strict v6 body. The synchronous
// load/cache/list/leech path is measured from Blood II; AVP2 setupobject.cpp is
// used only for structural ancestry, not as the loader-thread implementation.


// BINARY_GUIDED body for Client.exe 0x58970 / 416 bytes. Native error exits first fill
// CClientMgr's setup-error string, then RETURN_ERROR_PARAM expands to dsi_OnReturnError and
// the conditional dsi_PrintToConsole call from bdefs.h.


// Private ordinary-source candidate. Include into the private setupobject TU after its
// record views and LoadModel/LoadSprite/WorldModelExtraInit definitions. No canonical changes.
// Callback labels follow AVP2 setupobject.cpp's structurally corresponding object-type table;
// B2.1 confirms the callback addresses/roles by its table and call graph, not these names.

typedef DRESULT (*SetupObjectExtraInitFn)(CClientMgr *, DObject *,
    InternalObjectSetup *, int);

struct SharedTexture;
// OURS consumed views: native model skin +128/tracker +12c, sprite tracker +128.
// The tracker and base object definitions are the established engine ABI.
struct SetupModelInstanceView { DObject m_Object; SharedTexture *m_pSkin; AnimTracker m_Tracker; };
struct SetupSpriteInstanceView { DObject m_Object; SpriteTracker_t m_Tracker; };
typedef char SetupModelTrackerOffset[(offsetof(SetupModelInstanceView,m_Tracker)==0x12c)?1:-1];
typedef char SetupSpriteTrackerOffset[(offsetof(SetupSpriteInstanceView,m_Tracker)==0x128)?1:-1];
static DRESULT ModelExtraInit(CClientMgr *, DObject *, InternalObjectSetup *, int);
static DRESULT WorldModelExtraInit(CClientMgr *, DObject *, InternalObjectSetup *, int);
static DRESULT SpriteExtraInit(CClientMgr *, DObject *, InternalObjectSetup *, int);
static DRESULT ContainerExtraInit(CClientMgr *, DObject *, InternalObjectSetup *, int);
extern void trk_Init(AnimTracker *, Model *, DDWORD);
extern SharedTexture *cm_AddSharedTexture(CClientMgr *, FileRef_t *);
extern void spr_InitTracker(SpriteTracker_t *, Sprite_t *);

// B2.1 Client.exe VA 0x48a1e0: ten native entries indexed by signed DObject::m_ObjectType.
// The table's source-level name is OURS; its entries and order are static-image measured.
static SetupObjectExtraInitFn g_SetupObjectExtraInit[10] =
{
    0,                      // 0 OT_NORMAL
    ModelExtraInit,         // 1 OT_MODEL, Client RVA 0x58d10
    WorldModelExtraInit,    // 2 OT_WORLDMODEL, Client RVA 0x58d70
    SpriteExtraInit,        // 3 OT_SPRITE, Client RVA 0x58e60
    0,                      // 4 OT_LIGHT
    0,                      // 5 OT_CAMERA
    0,                      // 6 OT_PARTICLESYSTEM
    0,                      // 7 OT_POLYGRID
    0,                      // 8 OT_LINESYSTEM
    ContainerExtraInit      // 9 OT_CONTAINER, Client RVA 0x58eb0
};

// AVP2 seed label for the B2.1 OT_MODEL callback at Client.exe 0x58d10 / 88 bytes.


// AVP2 seed label for the B2.1 OT_SPRITE callback at Client.exe 0x58e60 / 67 bytes.


// AVP2 seed label for the B2.1 OT_CONTAINER callback at Client.exe 0x58eb0 / 58 bytes.


// Client.exe 0x58ef0 / 44 bytes. Native dispatcher sign-extends object-type byte +0x6e,
// invokes a nonnull table entry with the original four args, or returns DE_OK.


// Loading and callback sequence follows seed ownership and native adjacency.
DRESULT LoadSprite(CClientMgr *pClientMgr, FileRef_t *pRef, Sprite_t **ppSprite)
{
    const char *pFilename;
    FileIdentifier_t *pIdent;
    DStream *pStream;
    Sprite_t *pSprite;

    *ppSprite = 0;
    pFilename = cf_GetFilename(pClientMgr->m_hFileMgr, pRef);
    pIdent = cf_GetFileIdentifier(pClientMgr->m_hFileMgr, pRef, 2); // native push 2: TYPECODE_SPRITE
    // OURS source reconstruction: native positive identifier branch preserves
    // the distinct stream-error exit and tail identifier-error exit.
    if (pIdent)
    {
        if (pIdent->m_pData)
        {
            pSprite = (Sprite_t *)pIdent->m_pData;
        }
        else
        {
            pStream = cf_OpenFile(pClientMgr->m_hFileMgr, pRef);
            if (!pStream)
            {
                cm_SetupError(pClientMgr, DE_MISSINGSPRITEFILE, (char *)pFilename);
                RETURN_ERROR_PARAM(1, LoadSprite, DE_MISSINGSPRITEFILE, pFilename);
            }

            if (g_DebugLevel >= 2)
                dsi_PrintToConsole("Loading sprite: %s\n",
                    (char *)cf_GetFilename(pClientMgr->m_hFileMgr, pRef));

            pSprite = spr_Create(pClientMgr, pStream);
            if (!pSprite)
            {
                // The native invalid-sprite path reports the error without a stream Release edge.
                cm_SetupError(pClientMgr, DE_INVALIDSPRITEFILE, (char *)pFilename);
                RETURN_ERROR_PARAM(1, LoadSprite, DE_INVALIDSPRITEFILE, pFilename);
            }

            pIdent->m_pData = pSprite;
            dl_AddHead(&pClientMgr->m_Sprites, (DLink *)pSprite, pSprite);
            pStream->Release();
        }
    }
    else
    {
        cm_SetupError(pClientMgr, DE_MISSINGSPRITEFILE, (char *)pFilename);
        RETURN_ERROR_PARAM(1, LoadSprite, DE_MISSINGSPRITEFILE, pFilename);
    }

    *ppSprite = pSprite;
    return DE_OK;
}

DRESULT LoadModel(CClientMgr *pClientMgr, FileRef_t *pRef, Model **ppModel)
{
    const char *pFilename;
    FileIdentifier_t *pIdent;
    DStream *pStream;
    Model *pModel;
    DLink *pModelListHead;

    *ppModel = 0;
    pFilename = cf_GetFilename(pClientMgr->m_hFileMgr, pRef);
    pIdent = cf_GetFileIdentifier(pClientMgr->m_hFileMgr, pRef, 1); // native push 1: TYPECODE_MODEL
    // OURS source reconstruction: native positive identifier branch preserves
    // the distinct stream-error exit and tail identifier-error exit.
    if (pIdent)
    {
        // OURS: native cached result joins the same pModel ownership/result
        // path as the newly loaded model, like the exact LoadSprite source.
        if (pIdent->m_pData)
        {
            pModel = (Model *)pIdent->m_pData;
        }
        else
        {
            pStream = cf_OpenFile(pClientMgr->m_hFileMgr, pRef);
            if (!pStream)
            {
                cm_SetupError(pClientMgr, DE_MISSINGMODELFILE, pFilename);
                RETURN_ERROR_PARAM(1, LoadModel, DE_MISSINGMODELFILE, pFilename);
            }

            if (g_DebugLevel >= 2)
                dsi_PrintToConsole("(Client) loading model: %s", (char *)pFilename);

            pModel = model_Load(pStream);
            if (!pModel)
            {
                // No stream Release edge occurs on this native failure path.
                cm_SetupError(pClientMgr, DE_INVALIDMODELFILE, pFilename);
                RETURN_ERROR_PARAM(1, LoadModel, DE_INVALIDMODELFILE, pFilename);
            }

            // Native CClientMgr model-list head is +0xa34; Model begins with DLink.
            pModelListHead = &pClientMgr->m_Models.m_Head;
            dl_Insert(pModelListHead, &pModel->m_Link);
            pModel->m_pFilename = model_AddToStringList(pModel, (char *)pFilename);

            // Native Model Nexus head is +0x34; FileIdentifier::m_pData is +0x00.
            // Genuine create/add boundaries independently occur in original Mac
            // cm_LoadModelData and native B2 separate Def/UserData/link null guards.
            nexus_AddLeech(&pModel->m_Nexus,
                nexus_CreateLeech(&g_ClientModelLeechDef, pIdent));

            pIdent->m_pData = pModel;
            pStream->Release();
        }
    }
    else
    {
        cm_SetupError(pClientMgr, DE_MISSINGMODELFILE, pFilename);
        RETURN_ERROR_PARAM(1, LoadModel, DE_MISSINGMODELFILE, pFilename);
    }

    *ppModel = pModel;
    return DE_OK;
}

static DRESULT ModelExtraInit(CClientMgr *pClientMgr, DObject *pObject,
    InternalObjectSetup *pSetup, int bLocalFromServer)
{
    DRESULT dResult;
    Model *pModel;

    if (!bLocalFromServer)
    {
        dResult = LoadModel(pClientMgr, &pSetup->m_Filename, &pModel);
        if (dResult != DE_OK)
            return dResult;

        // Native Client.exe 0x1000 is trk_Init(AnimTracker*, Model*, DDWORD),
        // confirmed by manifest mangling, animtracker.cpp, and its measured body.
        trk_Init(&((SetupModelInstanceView *)pObject)->m_Tracker, pModel, 0);
    }

    // Native 0x1f90 is cm_AddSharedTexture(CClientMgr*, FileRef_t*); store even a null result.
    ((SetupModelInstanceView *)pObject)->m_pSkin =
        cm_AddSharedTexture(pClientMgr, &pSetup->m_SkinName);
    return DE_OK;
}

static DRESULT WorldModelExtraInit(CClientMgr *pClientMgr, DObject *pObject,
    InternalObjectSetup *pSetup, int bLocalFromServer)
{
    MainWorld *pWorld;
    WorldData *pWorldData;

    if (bLocalFromServer)
        return DE_OK;

    pWorld = pClientMgr->m_pCurShell->m_pWorld;
    if (!pWorld)
    {
        cm_SetupError(pClientMgr, DE_MISSINGWORLDMODEL,
            pSetup->m_pSetup->m_Filename);
        RETURN_ERROR_PARAM(1, WorldModelExtraInit, DE_MISSINGWORLDMODEL,
            pSetup->m_pSetup->m_Filename);
    }

    pWorldData = w_FindWorldModel(&pWorld->m_WorldModels, pSetup->m_pSetup->m_Filename);
    if (!pWorldData)
    {
        cm_SetupError(pClientMgr, DE_MISSINGWORLDMODEL,
            pSetup->m_pSetup->m_Filename);
        RETURN_ERROR_PARAM(1, WorldModelExtraInit, DE_MISSINGWORLDMODEL,
            pSetup->m_pSetup->m_Filename);
    }

    ((WorldModelInstance *)pObject)->m_pWorldData = pWorldData;
    return DE_OK;
}

static DRESULT SpriteExtraInit(CClientMgr *pClientMgr, DObject *pObject,
    InternalObjectSetup *pSetup, int bLocalFromServer)
{
    DRESULT dResult;
    Sprite_t *pSprite;

    // Three native byte stores precede LoadSprite (descending offsets) and persist on error.
    ((unsigned char *)pObject)[0x32] = 0xff;
    ((unsigned char *)pObject)[0x31] = 0xff;
    ((unsigned char *)pObject)[0x30] = 0xff;

    dResult = LoadSprite(pClientMgr, &pSetup->m_Filename, &pSprite);
    if (dResult != DE_OK)
        return dResult;

    spr_InitTracker(&((SetupSpriteInstanceView *)pObject)->m_Tracker, pSprite);
    return DE_OK;
}

static DRESULT ContainerExtraInit(CClientMgr *pClientMgr, DObject *pObject,
    InternalObjectSetup *pSetup, int bLocalFromServer)
{
    DRESULT dResult;

    if (bLocalFromServer)
        return DE_OK;

    dResult = WorldModelExtraInit(pClientMgr, pObject, pSetup, 0);
    if (dResult != DE_OK)
        return dResult;

    ((ContainerInstance *)pObject)->m_ContainerCode =
        pSetup->m_pSetup->m_ContainerCode;
    return DE_OK;
}

DRESULT so_ExtraInit(CClientMgr *pClientMgr, DObject *pObject,
    InternalObjectSetup *pSetup, int bLocalFromServer)
{
    SetupObjectExtraInitFn pInit;
    signed char objectType;

    objectType = (signed char)pObject->m_ObjectType;
    pInit = g_SetupObjectExtraInit[objectType];
    if (pInit)
        return pInit(pClientMgr, pObject, pSetup, bLocalFromServer);

    return DE_OK;
}
