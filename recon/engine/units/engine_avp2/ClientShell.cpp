// ClientShell.cpp -- the client shell: the connection to a (local or remote) server, the world
// loading / unloading and the per-frame update. Blood II 2.1 Client.exe 0x10380..0x1198f (client only;
// link order ClientMgr.cpp < ClientShell.cpp < the collision TU at 0x11990).
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Seeded unit (recon/seeded/engine_avp2): AVP2-Reconstructed src/client/clientshell.cpp (LT2.2 Talon,
//   byte-matched VC6 decompilation; structure, most names) back-evolved to LT1 from the Client.exe code.
// Original file name: ClientShell.cpp (the Mac Shogo client's traceback symbols,
//   build/sibling_symbols/pef_retail10_2000-11_Shogo.json, list SetWorldBspTexturePointers ..
//   CClientShell::GetClientFileIDInfo as one block under that name; its ASSERT strings name "ClientShell.cpp").
// Names: the Mac Shogo client symbols (SetWorldBspTexturePointers, SetPolyTexturePointers, AddAllObjectsToBSP,
//   RemoveAllObjectsFromBSP, cs_UpdateSurfaceEffects, the CClientShell methods, _CShellLoadWorldPing,
//   cs_MaybeSetMasterPalette, cs_UnloadWorld, clienthack_PreLoadWorld/UnloadWorld/GetEffects/InheritModel/
//   Ping/TouchClientModels, om_ObjectCenter/om_ObjectRadius, nexus_CreateLeech/nexus_AddLeech, and the
//   callees' names / parameter types: r_DeletePalettes, cm_TagUsedTextures, cm_FreeUnusedSharedTextures,
//   cm_BindUnboundTextures, cm_TermSpriteSurfaces, pd_Update, cm_Ping); the RETURN_ERROR strings.
// LT1 vs the seed: the shell keeps a list of worlds (m_Worlds; the local game shares the server's world
//   instead of inheriting it); world models are a DLink list; textures of the main world and the world
//   models are set per BSP; no vis containers, no world/info CRC checks, no disconnect codes; the frame
//   counters are explicit Counter objects; surface effects only regenerate the texture coordinates.
// Static functions: defined first (Mac order); VC5 emits them after their first user.
// Ours: the edits, the comments, names marked OURS.
#define __CLIENTSHELL_METHODS__     // OURS: TU-context guard (clientmgr_lt1.h / servermgr_lt1.h / netmgr_lt1.h:
                                    //   the CClientShell / CServerMgr / CNetMgr methods this TU defines or calls)
#define __CLIENTSHELL_WORLD__       // OURS: TU-context guard (servermgr_lt1.h: the client's view of the world)
#include <windows.h>
#include <string.h>
#include "clientmgr_lt1.h"
#include "clientshell_de.h"
#include "concommand.h"
#include "dsys_interface.h"

#define CMSG_COMMANDSTRING	40		// Talon's plus 30 (S_Net.cpp)
#define MESSAGE_GUARANTEED	(1<<7)

#define TYPECODE_WORLD		0
#define TYPECODE_MODEL		1

#define FILE_ANYFILE		0		// (A) name
#define FILE_CLIENTFILE		1		// (A) name
#define FILE_SERVERFILE		2		// (A) name

#define SURF_SPRITEANIMATE	(1<<14)	// (A) name

#define NUM_CTABLES			2		// OURS (shellnet.cpp)

#define CONRGB(r, g, b)		(((r)<<16) | ((g)<<8) | (b))

// Client-side types (LT1 layouts from this TU's code; names (S) / (A)).
struct FileRef_t				// (S) type name; 12 bytes
{
	int			m_FileType;			// +0x00
	char		*m_pFilename;		// +0x04
	D_WORD		m_FileID;			// +0x08
};
typedef FileRef_t FileRef;

struct FileIdentifier_t			// (S) type name
{
	void		*m_pData;			// +0x00 (A)
};

struct SharedTexture;
typedef struct SpriteAnimFrame_t	// OURS: name
{
	SharedTexture	*m_pTex;		// +0x00 (A)
} SpriteAnimFrame;

struct Sprite_t;
typedef struct Sprite_t Sprite;

typedef struct SpriteTracker_t	// (S) type name
	{
	DDWORD			m_Unk_00[2];
	SpriteAnimFrame	*m_pCurFrame;	// +0x08 (A)
	DDWORD			m_Unk_0C[2];
} SpriteTracker;

typedef struct SurfaceSprite_t	// (A) name; 0x20 bytes
{
	struct Surface_t		*m_pSurface;	// +0x00 (A)
	struct SurfaceSprite_t	*m_pNext;		// +0x04 (A)
	Sprite					*m_pSprite;		// +0x08 (A)
	SpriteTracker			m_SpriteTracker;	// +0x0c (A)
} SurfaceSprite;

typedef struct Surface_t		// (A) name; 0x5c bytes (de_world_lt1.h)
{
	DVector			O, P, Q;			// +0x00
	DVector			m_LMVecs[3];		// +0x24
	SharedTexture	*m_pTexture;		// +0x48
	void			*m_pPlane;			// +0x4c
	DDWORD			m_Flags;			// +0x50 SURF_
	D_WORD			m_TextureFlags;		// +0x54
	D_WORD			m_iTexture;			// +0x56
	D_WORD			m_iFirstPoly;		// +0x58
	D_WORD			m_Unk_5A;
} Surface;

typedef struct WorldPoly_t		// (A) name (de_world_lt1.h)
{
	BYTE			m_Unk_00[0x38];
	D_WORD			m_iNextPoly;		// +0x38 next poly with the same surface
} WorldPoly;

#include "surface_effect_lt1.h"

typedef struct SurfaceEffectInst_t	// (A) name (de_world_lt1.h)
{
	WorldBsp			*m_pBsp;		// +0x00
	Surface				*m_pSurface;	// +0x04
	void				*m_pData;		// +0x08
	SurfaceEffectReg	*m_pEffect;		// +0x0c
	struct SurfaceEffectInst_t *m_pNext;	// +0x10
} SurfaceEffectInst;

typedef void (*WorldPingFn)(void *pUser);

// What w_LoadWorld gets (de_world_lt1.h; (S) type name).
typedef struct LoadWorldRequest_t
{
	DStream				*m_pFile;			// +0x00
	SurfaceEffectReg	*m_pSurfaceEffects;	// +0x04
	WorldPingFn			m_PingFn;			// +0x08
	void				*m_pPingUser;		// +0x0c
	MainWorld			**m_ppWorld;		// +0x10
} LoadWorldRequest;

// The model leeches (LT1 nexus; (S) names Leech, LeechDef_t, nexus_CreateLeech, nexus_AddLeech; Nexus is the
// released basetypes_de.h struct).
#include "leech_lt1.h"

extern LeechDef g_ClientModelLeechDef;		// Client.exe 0x486008 = {ModelInheritDestroy 0x10160, ..} (A) name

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

// The object type functions (OURS: name of the table; Client.exe 0x4890f0, 16 bytes per object type).
typedef struct ObjectTypeFns_t
{
	void		*m_Fn0;
	void		*m_Fn1;
	DVector*	(*m_CenterFn)(DObject *pObj);		// +0x08
	float		(*m_RadiusFn)(DObject *pObj);		// +0x0c
} ObjectTypeFns;
extern ObjectTypeFns g_ObjectTypeFns[NUM_OBJECTTYPES];

inline DVector* om_ObjectCenter(DObject *pObj)	{return g_ObjectTypeFns[pObj->m_ObjectType].m_CenterFn(pObj);}
inline float om_ObjectRadius(DObject *pObj)		{return g_ObjectTypeFns[pObj->m_ObjectType].m_RadiusFn(pObj);}

// The renderer's context functions (OURS: names; AVP2 g_Render.CreateContext / DeleteContext).
typedef struct RenderContextInit_t
{
	MainWorld	*m_pWorld;
} RenderContextInit;
extern void* (*g_RenderCreateContext)(RenderContextInit *pInit);		// Client.exe 0x4911c4
extern void (*g_RenderDeleteContext)(void *hContext);					// Client.exe 0x4911c8

// The local server's world (the client shares it in a local game).
extern MainWorld *g_pServerWorld;				// Client.exe 0x48f91c (A) name
extern int g_bUpdateServer;						// Client.exe 0x48778c (A) name (console variable UpdateServer)
extern int g_CV_MasterPaletteMode;				// Client.exe 0x487780 "MasterPaletteMode" (OURS: name)
extern ConsoleState g_ClientConsoleState;		// Client.exe 0x48fff8 (J,A) name

// Frame profile counters (ctik_ShowTickStatus; OURS: names after AVP2).
extern DDWORD g_Ticks_ServerUpdate;				// Client.exe 0x48f6e0
extern DDWORD g_Ticks_NetUpdate;			// Client.exe 0x48f6c8
extern DDWORD g_Ticks_ClientShell;				// Client.exe 0x48f6f0

// Other TUs.
void		cm_OnExitServer(CClientMgr *pClientMgr, CClientShell *pShell);							// 0xf9f0 (S)
void		cm_RemoveObjectsInList(CClientMgr *pClientMgr, DList *pList, int bServerOnly);		// 0x100e0 (S)
void		cm_TermSpriteSurfaces(CClientMgr *pClientMgr);											// 0x10130 (S)
void		cm_SetMasterPalette(CClientMgr *pClientMgr, char *pPaletteName);						// 0x101c0 (S)
void		cm_Ping(CClientMgr *pClientMgr);														// folded empty (S)
void		cm_UntagAllTextures(CClientMgr *pClientMgr);											// 0x2160 (S)
void		cm_TagUsedTextures(CClientMgr *pClientMgr);												// 0x2190 (S)
void		cm_BindUnboundTextures(CClientMgr *pClientMgr);											// 0x2300 (S)
void		cm_FreeUnusedSharedTextures(CClientMgr *pClientMgr);									// 0x2340 (S)
SharedTexture* cm_AddSharedTexture(CClientMgr *pClientMgr, FileRef *pRef);							// 0x1f90 (S; LT1 has two arguments)
void		r_DeletePalettes(CClientMgr *pClientMgr);												// 0x45840 (S)
DRESULT		LoadSprite(CClientMgr *pClientMgr, FileRef *pRef, Sprite **ppSprite);					// 0x58970 (S)
void		spr_InitTracker(SpriteTracker *pTracker, Sprite *pSprite);								// 0x63c60 (S)
char*		cf_GetFilename(ClientFileMgr_t *hFileMgr, FileRef_t *pRef);							// 0x45e0 (S)
FileIdentifier_t* cf_GetFileIdentifier(ClientFileMgr_t *hFileMgr, FileRef_t *pRef, unsigned char typeCode);	// 0x4690 (S)
DStream*	cf_OpenFile(ClientFileMgr_t *hFileMgr, FileRef_t *pRef);								// 0x48b0 (S)
void		pd_Update(CClientShell *pShell);														// 0x44040 (S)
DRESULT		pd_InitialServerUpdate(CClientShell *pShell, float gameTime);							// 0x43d20 (S)
DRESULT		w_LoadWorld(LoadWorldRequest *pRequest);												// 0x195c0 (S)
DRESULT		w_ReadLightmapData(MainWorld *pWorld, DStream *pStream);								// 0x1be20 (S)
void		w_FreeLightmapData(MainWorld *pWorld);													// 0x1c010 (S)
void		w_GenerateTextureCoordinates(WorldPoly *pPoly);											// 0x1c410 (S)
void		DetachObjectStanding(DObject *pObj);													// 0x39860 (S)
void		DetachObjectsStandingOn(DObject *pObj);													// 0x398a0 (S)
void		con_PrintString(DDWORD color, int filterLevel, char *pMsg);							// 0x16bb0 (A) name
void		con_Printf(DDWORD color, int filterLevel, char *pMsg, ...);							// 0x16ca0 (S)
void*		dalloc_z(unsigned long size);															// 0x1c6c0
void		clienthack_Ping(int reason);															// (S) clienthack_Ping(PingReason)

#define dsi_ConsolePrint dsi_PrintToConsole


// ------------------------------------------------------------------ //
// Globals.
// ------------------------------------------------------------------ //

DDWORD g_ShellMsgColor = CONRGB(0, 255, 0);		// Client.exe 0x48628c (A) name

CClientShell *g_pClientShell;						// Client.exe 0x48f920 (A) name


// ------------------------------------------------------------------ //
// Static functions..
// ------------------------------------------------------------------ //

static void SetWorldBspTexturePointers(CClientMgr *pClientMgr, WorldBsp *pBsp)
{
	DDWORD i;
	Surface *pSurface;
	FileRef ref;
	Sprite *pSprite;
	SurfaceSprite *pSurfaceSprite;
	DRESULT dResult;

	for(i=0; i < pBsp->m_nSurfaces; i++)
	{
		pSurface = &pBsp->m_Surfaces[i];

		ref.m_FileType = FILE_ANYFILE;
		ref.m_pFilename = pBsp->m_TextureNames[pSurface->m_iTexture];

		// Animated textures are sprites.
		if(pSurface->m_Flags & SURF_SPRITEANIMATE)
		{
			dResult = LoadSprite(pClientMgr, &ref, &pSprite);
			if(dResult == DE_OK)
			{
				pSurfaceSprite = (SurfaceSprite*)dalloc_z(sizeof(SurfaceSprite));
				pSurfaceSprite->m_pNext = (SurfaceSprite*)pClientMgr->m_SurfaceSprites;
				pClientMgr->m_SurfaceSprites = pSurfaceSprite;
				pSurfaceSprite->m_pSurface = pSurface;
				pSurfaceSprite->m_pSprite = pSprite;
				spr_InitTracker(&pSurfaceSprite->m_SpriteTracker, pSprite);
				if(pSurfaceSprite->m_SpriteTracker.m_pCurFrame)
					pSurface->m_pTexture = pSurfaceSprite->m_SpriteTracker.m_pCurFrame->m_pTex;
			}
		}
		else
		{
		pSurface->m_pTexture = cm_AddSharedTexture(pClientMgr, &ref);

			if(!pSurface->m_pTexture && (g_DebugLevel >= 1))
		{
			dsi_ConsolePrint("Unable to find world texture %s", ref.m_pFilename);
}

			// Give it a default texture if it's missing its texture.
			if(!pSurface->m_pTexture)
		{
			ref.m_FileType = FILE_CLIENTFILE;
			ref.m_pFilename = "textures\\default_texture.dtx";
			pSurface->m_pTexture = cm_AddSharedTexture(pClientMgr, &ref);
		}
	}
}
}


static void SetPolyTexturePointers(CClientMgr *pClientMgr, MainWorld *pWorld)
{
	DLink *pCur, *pListHead;

	SetWorldBspTexturePointers(pClientMgr, pWorld->m_pWorldBsp);

	pListHead = &pWorld->m_WorldModels;
		for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
		{
		SetWorldBspTexturePointers(pClientMgr, ((WorldData*)pCur->m_pData)->m_pBsp04);
	}
}


static void AddAllObjectsToBSP(CClientShell *pShell, DList *pList)
{
	DLink *pCur, *pListHead;
	DObject *pObj;

	pListHead = &pList->m_Head;
		for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
	{
		pObj = (DObject*)pCur->m_pData;
		obj_AddNodeObjToBsp(pShell->m_pWorld->m_pWorldBsp, pObj, om_ObjectCenter(pObj), om_ObjectRadius(pObj));
	}
}


static void RemoveAllObjectsFromBSP(CClientShell *pShell, DList *pList)
{
	DLink *pCur, *pListHead;

	pListHead = &pList->m_Head;
		for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
		{
		obj_RemoveNodeObjFromBsp((DObject*)pCur->m_pData);
	}
}


// Runs the surface effects and regenerates the texture coordinates of the polies of the surfaces
// they changed.
static void cs_UpdateSurfaceEffects(CClientShell *pShell)
{
	ClientShellDE *pClientShell;
	SurfaceEffectInst *pInst;
	WorldPoly *pPoly;
	D_WORD iPoly;

				pClientShell = pShell->m_pClientMgr->m_pClientShell;
	if(!pClientShell || !pShell->m_pWorld)
		return;

	for(pInst=pShell->m_pWorld->m_pSurfaceEffects; pInst; pInst=pInst->m_pNext)
	{
		if(pInst->m_pEffect->UpdateEffect((SurfaceData*)pInst->m_pSurface, pInst->m_pData) == 1)
		{
			iPoly = pInst->m_pSurface->m_iFirstPoly;
			while(iPoly != 0xFFFF)
		{
			pPoly = pInst->m_pBsp->m_Polies[iPoly];
				w_GenerateTextureCoordinates(pPoly);
				iPoly = pPoly->m_iNextPoly;
			}
		}
	}
}


////////////////////////////////////////////////////////
// ClientShell functions
////////////////////////////////////////////////////////

CClientShell::CClientShell()
{
	DDWORD i;

	m_pLastWorld = DNULL;
	m_bWorldOpened = DFALSE;
	m_GameTime = m_LastGameTime = m_GameFrameTime = 0.0f;
	m_Unk_098 = 0;
	m_pWorld = DNULL;

	m_HostID = DNULL;

	m_pDriver = DNULL;

	m_KillTag = 0;
	m_pServerMgr = DNULL;
	m_ClientID = (D_WORD)-1;

	m_ClientObjectID = (D_WORD)-1;
	dl_TieOff(&m_MovingObjects);
	dl_TieOff(&m_RotatingObjects);
	dl_InitList(&m_Worlds);
	m_pFrameClientObject = DNULL;

	for(i=0; i < 16; i++)
	{
		m_ColorTable[i] = (DBYTE)(((float)i * 255.0f) / 15.0f);
	}

	for(i=0; i < NUM_CTABLES; i++)
	{
		m_pCTableStreams[i] = DNULL;
		m_pCompressTables[i] = DNULL;
	}
}


CClientShell::~CClientShell()
{
	Term();
}


BOOL CClientShell::Init(CClientMgr *pClientMgr)
{
	m_pClientMgr = pClientMgr;

	// Setup net stuff.
	InitHandlers();
	m_pClientMgr->m_NetMgr.m_pHandler = this;
	g_pClientShell = this;

	// Initialize the fileid info list.
	m_hFileIDTable = hs_CreateHashTable(100, HASH_2BYTENUMBER);

	return TRUE;
}


void CClientShell::Term()
{
	HHASHITERATOR hIterator;
	HHASHELEMENT hElement;
	int i;

	// Let the client manager do its thing..
	cm_OnExitServer(m_pClientMgr, this);

	if(m_pClientMgr->m_NetMgr.m_Connections.GetSize() > 0)
		SendGoodbye();

	m_pClientMgr->m_NetMgr.Disconnect(m_HostID, 0);
	m_HostID = DNULL;

	m_pClientMgr->m_NetMgr.m_pHandler = DNULL;

	// Uninit the server mugger if there is one.
	if(m_pServerMgr)
	{
		delete m_pServerMgr;
		m_pServerMgr = DNULL;
	}

	// Uninit object stuff.
	RemoveAllObjects();

	// Get rid of the world references because the (local) server will
	// delete the world.
	NotifyWorldClosing();
	CloseWorlds();

	m_pDriver = DNULL;
	m_ClientObjectID = (D_WORD)-1;

	m_pFrameClientObject = DNULL;

	// Free the fileid info structures...
	hIterator = hs_GetFirstElement(m_hFileIDTable);
	while(hIterator)
	{
		hElement = hs_GetNextElement(&hIterator);
		if(hElement)
			sb_Free(&m_pClientMgr->m_FileIDInfoBank, hs_GetElementUserData(hElement));
	}
	hs_DestroyHashTable(m_hFileIDTable);

	// Free the compression tables.
	for(i=0; i < NUM_CTABLES; i++)
	{
		if(m_pCTableStreams[i])
		{
			m_pCTableStreams[i]->Release();
			m_pCTableStreams[i] = DNULL;
		}

		if(m_pCompressTables[i])
		{
			delete m_pCompressTables[i];
			m_pCompressTables[i] = DNULL;
		}
	}

	g_pClientShell = DNULL;
}


DRESULT CClientShell::StartupClient(CBaseDriver *pDriver)
{
	m_pDriver = pDriver;
	return DE_OK;
}


DRESULT CClientShell::StartupLocal(StartGameRequest *pRequest, BOOL bHost, CBaseDriver *pServerDriver)
{
	DRESULT dResult;
	CBaseDriver *pServerLocalDriver;
	char errorString[256];

	// Setup a server mugger.
	if((dResult = CreateServerMgr()) != DE_OK)
		return dResult;

	// Give it the game info data.
	if(pRequest->m_pGameInfo && pRequest->m_GameInfoLen > 0)
	{
		m_pServerMgr->SetGameInfo(pRequest->m_pGameInfo, pRequest->m_GameInfoLen);
	}

	// Add the resources to it and listen locally by default.
	if(!m_pServerMgr->AddResources(m_pClientMgr->m_ResTrees, m_pClientMgr->m_nResTrees))
	{
		m_pServerMgr->GetErrorString(errorString, 256);
		RETURN_ERROR_PARAM(1, CClientShell::StartupLocal, DE_SERVERERROR, errorString);
	}

	if(!m_pServerMgr->Listen("local", "Metaltek Session"))
	{
		m_pServerMgr->GetErrorString(errorString, 256);
		RETURN_ERROR_PARAM(1, CClientShell::StartupLocal, DE_SERVERERROR, errorString);
	}

	m_bLocal = TRUE;

	// Give the server the CBaseDriver we have setup.
	if(pServerDriver)
	{
		m_pServerMgr->TransferNetDriver(pServerDriver);
	}

	// Setup a local driver.
	con_PrintString(g_ShellMsgColor, 1, "Connecting locally");
	m_pDriver = m_pClientMgr->m_NetMgr.AddDriver("local");

	// Connect locally.
	pServerLocalDriver = m_pServerMgr->GetLocalDriver();
	m_pDriver->LocalConnect(pServerLocalDriver);

	// Sort of a hack.. new connection notifications don't come in  (and thus
	// m_HostID doesn't get set) until you do an update.
	m_pClientMgr->m_NetMgr.Update("Client: ", m_pClientMgr->m_CurTime, TRUE);

	return DE_OK;
}


// The CServerMgr constructor and destructor are inline (servermgr.h in the original; the Mac build calls
// them out of line). MotionInfo's constructor sets the default gravity.
inline MotionInfo_t::MotionInfo_t()
{
	DVector vGravity;

	VEC_SET(vGravity, 0.0f, -2000.0f, 0.0f);
	SetForce(&vGravity);
	m_SlideRatio = -0.7071f;
}

inline CServerMgr::CServerMgr()
{
}

inline CServerMgr::~CServerMgr()
{
	Term();
}


DRESULT CClientShell::CreateServerMgr()
{
	m_pServerMgr = new CServerMgr;
	if(!m_pServerMgr || !m_pServerMgr->Init())
	{
		if(m_pServerMgr)
			delete m_pServerMgr;
		m_pServerMgr = DNULL;

		RETURN_ERROR(1, CClientShell::CreateServerMgr, DE_CANTCREATESERVER);
	}

	if(m_pClientMgr)
		m_pServerMgr->m_NetMgr.SetAppGuid(m_pClientMgr->m_NetMgr.GetAppGuid());

	return DE_OK;
}


DRESULT CClientShell::Update()
{
	long updateFlags;
	char errorString[256];
	DECommandVar *pVar;
	DObject *pClientObject;
	DRESULT dResult;
	ClientShellDE *pClientShell;
	Counter cntServer, cntPackets, cntShell;

	pClientShell = m_pClientMgr->m_pClientShell;

	m_pClientMgr->m_NetMgr.Update("Client: ", m_pClientMgr->m_CurTime, TRUE);

		// Update our local server manager if it's there.
		// (If the update fails an error will be returned.)
	cnt_StartCounter(&cntServer);
	if(m_pServerMgr && g_bUpdateServer)
		{
			updateFlags = 0;
		if(!dsi_IsClientActive())
			{
				// Console variable 'alwaysfocused' overrides this.
				pVar = cc_FindConsoleVar(&g_ClientConsoleState, "alwaysfocused");
			if(!pVar || (pVar->floatVal != 1.0f))
				{
					updateFlags |= UPDATEFLAG_NONACTIVE;
				}
			}

		if(!m_pServerMgr->Update(updateFlags, m_pClientMgr->m_CurTime))
			{
				m_pServerMgr->GetErrorString(errorString, 256);
			cm_SetupError(m_pClientMgr, DE_SERVERERROR, errorString);
			RETURN_ERROR_PARAM(1, CClientShell::Update, DE_SERVERERROR|ERROR_DISCONNECT, errorString);
			}
		}
	g_Ticks_ServerUpdate += cnt_EndCounter(&cntServer);

	m_GameFrameTime = 0.0f;

		// Process all packets.
	cnt_StartCounter(&cntPackets);
		dResult = ProcessPackets();
	if(dResult != DE_OK)
			return dResult | ERROR_DISCONNECT;
	g_Ticks_NetUpdate += cnt_EndCounter(&cntPackets);

	// Update the game frame time.
	m_GameFrameTime = m_GameTime - m_LastGameTime;
	m_LastGameTime = m_GameTime;

	// Give the predictive views some time!
	if(dsi_IsClientActive())
	{
		pd_Update(this);
	}

	// Call PreUpdate and Update functions.
	cnt_StartCounter(&cntShell);
	pClientShell->PreUpdate(pClientShell);
	pClientShell->Update(pClientShell);
	g_Ticks_ClientShell += cnt_EndCounter(&cntShell);

	if(dsi_IsClientActive())
	{
		// Update all the client object structures from their script counterparts.
		m_pClientMgr->UpdateObjects();
		if(m_pWorld)
			cs_UpdateSurfaceEffects(this);
	}

	cnt_StartCounter(&cntShell);
	pClientShell->PostUpdate(pClientShell);
	g_Ticks_ClientShell += cnt_EndCounter(&cntShell);

	// Update client obect pointer...
	pClientObject = GetClientObject();
	if(pClientObject)
	{
		if(m_pFrameClientObject != pClientObject)
		{
			m_pFrameClientObject = pClientObject;
		}
	}

	return DE_OK;
}


void CClientShell::SendCommandToServer(char *pCommand)
{
	CPacketRef cPacket;

	cPacket = packet_Get();
	cPacket->SetPacketID(CMSG_COMMANDSTRING);
	cPacket->WriteString(pCommand);

	SendPacketToServer(cPacket);
}


void CClientShell::SendPacketToServer(CPacket *pPacket)
{
	m_pClientMgr->m_NetMgr.SendPacket(pPacket, m_HostID, MESSAGE_GUARANTEED);
}



////////////////////////////////////////////////////////
// Main high-level functions
////////////////////////////////////////////////////////

void CClientShell::RemoveAllObjects()
{
	int i;

	// Remove all the server objects.
	for(i=0; i < NUM_OBJECTTYPES; i++)
	{
		cm_RemoveObjectsInList(m_pClientMgr, &m_pClientMgr->m_ObjectMgr.m_ObjectLists[i], TRUE);
	}
}


void _CShellLoadWorldPing(void *pUser)
{
	cm_Ping((CClientMgr*)pUser);
}


void cs_MaybeSetMasterPalette(CClientShell *pShell, MainWorld *pWorld)
{
	ConParse parse;

	parse.Init(pWorld->m_pInfoString);
	if(parse.ParseFind("MasterPalette", DFALSE, 2))
	{
		cm_SetMasterPalette(pShell->m_pClientMgr, parse.m_Args[1]);
	}
}


void cs_UnloadWorld(CClientShell *pShell);

DRESULT CClientShell::DoLoadWorld(CPacket *pPacket, BOOL bLocal)
{
	int i;
	DStream *pStream;
	FileRef ref;
	FileIdentifier_t *pIdent;
	char *pWorldName;
	BOOL bFlushUnusedTextures;
	MainWorld *pServerWorld;
	MainWorld *pWorld;
	LoadWorldRequest request;

	// Cleanup...
	cs_UnloadWorld(this);

	// Get the game time.
	m_GameTime = m_LastGameTime = pPacket->ReadType((float)0);
	m_GameFrameTime = 0.0f;

	m_ServerPeriodTrack = m_pClientMgr->m_CurTime;
	m_ServerPeriod = 1.0f / 30.0f;

	// Get the world file ID.
	ref.m_FileType = FILE_SERVERFILE;
	ref.m_FileID = pPacket->ReadType((D_WORD)0);
	pWorldName = cf_GetFilename(m_pClientMgr->m_hFileMgr, &ref);
	pIdent = cf_GetFileIdentifier(m_pClientMgr->m_hFileMgr, &ref, TYPECODE_WORLD);

	// If it's the same world, don't reload all the textures.
	bFlushUnusedTextures = TRUE;
	if(pIdent == m_pLastWorld)
		bFlushUnusedTextures = FALSE;
	else
		r_DeletePalettes(m_pClientMgr);

	pServerWorld = g_pServerWorld;

	//Init the prediction stuff with the server's time.
	pd_InitialServerUpdate(this, m_GameTime);

	// A local game shares the server's world.
	if(m_bLocal)
	{
		if(!pServerWorld)
			RETURN_ERROR(1, ClientShell::DoLoadWorld, DE_ERROR);

		pWorld = pServerWorld;
	}
	else
	{
		// Notify the client shell so they can put up a bitmap.
	if(m_pClientMgr->m_pClientShell)
			m_pClientMgr->m_pClientShell->PreLoadWorld(m_pClientMgr->m_pClientShell, pWorldName);

		pStream = cf_OpenFile(m_pClientMgr->m_hFileMgr, &ref);
		if(!pStream)
		{
			RETURN_ERROR(1, CClientShell::DoLoadWorld, DE_MISSINGWORLDFILE);
		}

		con_Printf(CONRGB(250,100,100), 1, "Entering world %s", cf_GetFilename(m_pClientMgr->m_hFileMgr, &ref));

	memset(&request, 0, sizeof(request));
		request.m_pFile = pStream;
		request.m_pSurfaceEffects = (SurfaceEffectReg*)m_pClientMgr->m_pSurfaceEffects;
		request.m_ppWorld = &pWorld;
		request.m_PingFn = _CShellLoadWorldPing;
		request.m_pPingUser = m_pClientMgr;
		if(w_LoadWorld(&request) == DE_OK)
		{
			pWorld->m_pWorldStream = pStream;
		}
		else
		{
			cm_SetupError(m_pClientMgr, DE_INVALIDWORLDFILE, pWorldName);
			RETURN_ERROR_PARAM(1, CClientShell::DoLoadWorld, DE_INVALIDWORLDFILE, pWorldName);
		}
	}

	pWorld->m_pWorldBsp->m_pClientWorldObject = m_pClientMgr->m_pWorldObject;
	m_pWorld = pWorld;
	dl_AddHead(&m_Worlds, &pWorld->m_ShellLink, pWorld);

	// Try to bind to the worlds.
	if(!BindWorlds())
	{
		RETURN_ERROR(1, CClientShell::DoLoadWorld, DE_ERRORBINDINGWORLD);
	}

	// Get rid of unused shared textures.
	if(bFlushUnusedTextures)
	{
		cm_UntagAllTextures(m_pClientMgr);
		cm_TagUsedTextures(m_pClientMgr);
		cm_FreeUnusedSharedTextures(m_pClientMgr);
	}

	if(g_CV_MasterPaletteMode == 2)
		cm_SetMasterPalette(m_pClientMgr, DNULL);
	else
		cs_MaybeSetMasterPalette(this, pWorld);

	// Set poly texture pointers.
	SetPolyTexturePointers(m_pClientMgr, pWorld);

	// Bind textures so we're ready to go.
	cm_BindUnboundTextures(m_pClientMgr);

	// Add all objects back into the BSP.
	for(i=0; i < NUM_OBJECTTYPES; i++)
	{
		AddAllObjectsToBSP(this, &m_pClientMgr->m_ObjectMgr.m_ObjectLists[i]);
	}

	m_pLastWorld = pIdent;

	// Call the OnEnterWorld function.
	m_pClientMgr->OnEnterWorld(this);
	m_bWorldOpened = TRUE;

	return DE_OK;
}


void cs_UnloadWorld(CClientShell *pShell)
{
	pShell->NotifyWorldClosing();
	pShell->RemoveAllObjects();
	pShell->CloseWorlds();
}


void CClientShell::NotifyWorldClosing()
{
	if(m_Worlds.m_nElements > 0 && m_bWorldOpened)
	{
		m_pClientMgr->OnExitWorld(this);
	}

	m_bWorldOpened = DFALSE;
}


void CClientShell::CloseWorlds()
{
	int i;
	DLink *pListHead, *pCur, *pNext;
	DObject *pObject;
	MainWorld *pWorld;

	// Remove all objects from the BSP.
	for(i=0; i < NUM_OBJECTTYPES; i++)
	{
		RemoveAllObjectsFromBSP(this, &m_pClientMgr->m_ObjectMgr.m_ObjectLists[i]);
	}

	// Clear their standing-on status.
	for(i=0; i < NUM_OBJECTTYPES; i++)
	{
		pListHead = &m_pClientMgr->m_ObjectMgr.m_ObjectLists[i].m_Head;
		for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
		{
			pObject = (DObject*)pCur->m_pData;

			// Detach it from whatever it's standing on.
			DetachObjectStanding(pObject);
			DetachObjectsStandingOn(pObject);
		}
	}

	// Unbind all the worlds.
	UnbindWorlds();

	// Free the animated world textures.
	cm_TermSpriteSurfaces(m_pClientMgr);

	// Close the worlds the client loaded (the local server owns its world).
	pCur = m_Worlds.m_Head.m_pNext;
	while(pCur != &m_Worlds.m_Head)
	{
		pNext = pCur->m_pNext;
		pWorld = (MainWorld*)pCur->m_pData;

		// OURS: the image computes (~flags) & 1 (not ecx; test cl, 1); !(flags & 1) compiles to a byte test
		if(~pWorld->m_bLoaded & 1)
		{
			if(pWorld->m_pWorldStream)
				pWorld->m_pWorldStream->Release();

			w_DestroyWorld(pWorld);
		}

		pCur = pNext;
	}
	dl_InitList(&m_Worlds);

	m_pWorld = DNULL;
}


BOOL CClientShell::BindWorlds()
{
	DLink *pCur;
	MainWorld *pWorld;
	RenderContextInit contextInit;

	if(g_RenderInitted)
	{
		for(pCur=m_Worlds.m_Head.m_pNext; pCur != &m_Worlds.m_Head; pCur=pCur->m_pNext)
		{
			pWorld = (MainWorld*)pCur->m_pData;
			if(!pWorld->m_hRenderContext)
			{
				if(pWorld->m_pWorldStream)
					w_ReadLightmapData(pWorld, pWorld->m_pWorldStream);

			contextInit.m_pWorld = pWorld;
				pWorld->m_hRenderContext = g_RenderCreateContext(&contextInit);
				if(!pWorld->m_hRenderContext)
					return FALSE;
			}
		}
	}

	return TRUE;
}


void CClientShell::UnbindWorlds()
{
	DLink *pCur;
	MainWorld *pWorld;

	for(pCur=m_Worlds.m_Head.m_pNext; pCur != &m_Worlds.m_Head; pCur=pCur->m_pNext)
	{
		pWorld = (MainWorld*)pCur->m_pData;

		w_FreeLightmapData(pWorld);
		if(pWorld->m_hRenderContext)
		{
			g_RenderDeleteContext(pWorld->m_hRenderContext);
			pWorld->m_hRenderContext = DNULL;
		}
	}
}


// Tells the client shell which world the local server is loading (CServerMgr::DoStartWorld).
void clienthack_PreLoadWorld(char *pWorldName)
{
	ClientShellDE *pClientShell;

	if(g_pClientShell)
	{
		pClientShell = g_pClientShell->m_pClientMgr->m_pClientShell;
		if(pClientShell)
			pClientShell->PreLoadWorld(pClientShell, pWorldName);
	}
}


void clienthack_UnloadWorld()
{
	if(g_pClientShell)
	{
		g_pClientShell->m_ClientObjectID = (D_WORD)-1;
	cs_UnloadWorld(g_pClientShell);
	}
}


// The server loads the world with the client's surface effects.
void* clienthack_GetEffects()
{
	return g_pClientMgr->m_pSurfaceEffects;
}


// The server loaded a model: the client shares it instead of loading it again.
void clienthack_InheritModel(Model *pModel)
{
	FileRef ref;
	FileIdentifier_t *pIdent;

	ref.m_FileType = FILE_SERVERFILE;
	ref.m_FileID = (D_WORD)pModel->m_FileID;
	pIdent = cf_GetFileIdentifier(g_pClientMgr->m_hFileMgr, &ref, TYPECODE_MODEL);
	if(pIdent && !pIdent->m_pData)
	{
		pIdent->m_pData = pModel;
		nexus_AddLeech(&pModel->m_Nexus, nexus_CreateLeech(&g_ClientModelLeechDef, pIdent));

		if(g_DebugLevel >= 1)
		{
			dsi_ConsolePrint("Client inherited model %s from server!", cf_GetFilename(g_pClientMgr->m_hFileMgr, &ref));
		}
	}
}


void clienthack_Ping(int reason)
{
	if(g_pClientShell)
		cm_Ping(g_pClientShell->m_pClientMgr);
}


// Marks the models client objects use, so the server doesn't free them.
void clienthack_TouchClientModels()
{
	DLink *pListHead, *pCur;
	ModelInstance *pInst;

	if(!g_pClientMgr)
		return;

	pListHead = &g_pClientMgr->m_ObjectMgr.m_ObjectLists[OT_MODEL].m_Head;
		for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
	{
		pInst = (ModelInstance*)pCur->m_pData;
		if(!pInst->m_Object.sd && pInst->m_AnimTracker.m_pModel)
			pInst->m_AnimTracker.m_pModel->m_Flags |= MODELFLAG_CACHED;
	}
}


// Get the FileIDInfo for this file id.
FileIDInfo* CClientShell::GetClientFileIDInfo(D_WORD wFileID)
{
	HHASHELEMENT hElement;
	FileIDInfo *pFileIDInfo;

	// See if it's in the hash table.
	hElement = hs_FindElement(m_hFileIDTable, &wFileID, 2);
	if(hElement)
	{
		pFileIDInfo = (FileIDInfo *)hs_GetElementUserData(hElement);
		if(pFileIDInfo)
			return pFileIDInfo;
	}

	// Create a new fileidinfo...
	pFileIDInfo = (FileIDInfo *)sb_Allocate_z(&g_pClientMgr->m_FileIDInfoBank);
	if(!pFileIDInfo)
		return DNULL;

	// Make a new one...
	hElement = hs_AddElement(m_hFileIDTable, &wFileID, 2);
	if(!hElement)
	{
		dfree(pFileIDInfo);
		return DNULL;
	}

	// Have the hash table own the pointer...
	hs_SetElementUserData(hElement, (void *)pFileIDInfo);

	return pFileIDInfo;
}
