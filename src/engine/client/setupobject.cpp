// Reconstructed source, not original Monolith source.
// Client object setup. Shogo Mac symbols support the file name setupobject.cpp.
// Based on AVP2-Reconstructed src/client/setupobject.cpp.
// Callback names follow AVP2. The layout views are OURS.
#include <stddef.h>
#include "bdefs.h"
#include "client_resource_load.h"
#include "servermgr_lt1.h"
#include "clientmgr_lt1.h"
#include "dlink.h"
#include "dstream.h"
#include "sprite_lt1.h"
#include "struct_bank.h"

// Minimal FileRef / FileIdentifier views used here. Do not pull in the full file-manager header:
// its StructBank_t would collide with the server-manager layout included by clientmgr_lt1.h.
#include "file_codes.h"
#include "file_ref.h"
#include "file_identifier.h"

// The 0x1c-byte input record is shared with shellnet.cpp and ClientMgr.cpp.
#include "setupobject.h"

#include "de_world.h"
#include "client_filemgr.h"
#include "animtracker.h"
#include "clientmgr_utils.h"
extern Sprite_t *spr_Create(CClientMgr *, DStream *);
extern Model *model_Load(DStream *);
#include "model_views_lt1.h"

#include "leech_lt1.h"
extern LeechDef g_ClientModelLeechDef;


// Client.exe 0x58d70.


// Client.exe 0x58b10. Loads models synchronously through model_Load (0x36170).


// Client.exe 0x58970. Records the setup error before reporting it.



typedef DRESULT (*SetupObjectExtraInitFn)(CClientMgr *, DObject *,
    InternalObjectSetup *, int);

// OURS: model and sprite layout views for object setup.
struct SetupModelInstanceView { DObject m_Object; SharedTexture *m_pSkin; AnimTracker m_AnimTracker; };
struct SetupSpriteInstanceView { DObject m_Object; SpriteTracker_t m_SpriteTracker; };
typedef char SetupModelTrackerOffset[(offsetof(SetupModelInstanceView,m_AnimTracker)==0x12c)?1:-1];
typedef char SetupSpriteTrackerOffset[(offsetof(SetupSpriteInstanceView,m_SpriteTracker)==0x128)?1:-1];
static DRESULT ModelExtraInit(CClientMgr *, DObject *, InternalObjectSetup *, int);
static DRESULT WorldModelExtraInit(CClientMgr *, DObject *, InternalObjectSetup *, int);
static DRESULT SpriteExtraInit(CClientMgr *, DObject *, InternalObjectSetup *, int);
static DRESULT ContainerExtraInit(CClientMgr *, DObject *, InternalObjectSetup *, int);

// OURS table name. Client.exe VA 0x48a1e0, indexed by signed object type.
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

// Client.exe 0x58d10.


// Client.exe 0x58e60.


// Client.exe 0x58eb0.


// Client.exe 0x58ef0.


DRESULT LoadSprite(CClientMgr *pClientMgr, FileRef_t *pRef, Sprite_t **ppSprite)
{
    const char *pFilename;
    FileIdentifier_t *pIdent;
    DStream *pStream;
    Sprite_t *pSprite;

    *ppSprite = 0;
    pFilename = cf_GetFilename(pClientMgr->m_hFileMgr, pRef);
    pIdent = cf_GetFileIdentifier(pClientMgr->m_hFileMgr, pRef, TYPECODE_SPRITE);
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
                // This failure leaves the sprite stream open.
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

    *ppModel = 0;
    pFilename = cf_GetFilename(pClientMgr->m_hFileMgr, pRef);
    pIdent = cf_GetFileIdentifier(pClientMgr->m_hFileMgr, pRef, TYPECODE_MODEL);
    if (pIdent)
    {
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
                // This failure leaves the model stream open.
                cm_SetupError(pClientMgr, DE_INVALIDMODELFILE, pFilename);
                RETURN_ERROR_PARAM(1, LoadModel, DE_INVALIDMODELFILE, pFilename);
            }

            // This is the dl_Insert splice. Blood II 2.0 and Shogo 2.2
            // read the next link from the manager at +0xa38.
            pModel->m_Link.m_pPrev = &pClientMgr->m_Models;
            pModel->m_Link.m_pNext = pClientMgr->m_Models.m_pNext;
            pModel->m_Link.m_pPrev->m_pNext = pModel->m_Link.m_pNext->m_pPrev = &pModel->m_Link;
            pModel->m_pFilename = model_AddToStringList(pModel, (char *)pFilename);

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

        // trk_Init is at Client.exe 0x1000.
        trk_Init(&((SetupModelInstanceView *)pObject)->m_AnimTracker, pModel, 0);
    }

    // cm_AddSharedTexture (Client.exe 0x1f90) can return null.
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

    pWorldData = w_FindWorldModel(&pWorld->m_WorldModelList.m_Head, pSetup->m_pSetup->m_Filename);
    if (!pWorldData)
    {
        cm_SetupError(pClientMgr, DE_MISSINGWORLDMODEL,
            pSetup->m_pSetup->m_Filename);
        RETURN_ERROR_PARAM(1, WorldModelExtraInit, DE_MISSINGWORLDMODEL,
            pSetup->m_pSetup->m_Filename);
    }

    ((WorldModelInstance_t *)pObject)->m_pWorldData = pWorldData;
    return DE_OK;
}

static DRESULT SpriteExtraInit(CClientMgr *pClientMgr, DObject *pObject,
    InternalObjectSetup *pSetup, int bLocalFromServer)
{
    DRESULT dResult;
    Sprite_t *pSprite;

    // These flags stay set if LoadSprite fails.
    ((unsigned char *)pObject)[0x32] = 0xff;
    ((unsigned char *)pObject)[0x31] = 0xff;
    ((unsigned char *)pObject)[0x30] = 0xff;

    dResult = LoadSprite(pClientMgr, &pSetup->m_Filename, &pSprite);
    if (dResult != DE_OK)
        return dResult;

    spr_InitTracker(&((SetupSpriteInstanceView *)pObject)->m_SpriteTracker, pSprite);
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
