// ClientMgr.cpp -- the client manager, Blood II 2.1 Client.exe 0xdf60..0x1037f.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project, seed pass "managers"; NOT original source.
// Original file name: ClientMgr.cpp (Jupiter/AVP2/Mac Shogo agree; Blood II link order and the
//   g_DLinkBank(64, 1024) initialiser that Jupiter keeps in clientmgr.cpp locate the TU at 0xdf60).
// Seeds: Jupiter runtime/client/src/clientmgr.cpp (CREATED November 7 1996; the g_DLinkBank
//   definition), AVP2-Reconstructed src/client/clientmgr.cpp (bodies), Mac Shogo symbols (order, names).
// Back-evolution: C ClientShellDE interface (OnEnterWorld(pShell)); r_BindTexture with one argument;
//   music/console/render glue as LT1 globals; no loader thread, video manager, peer authentication,
//   debug graphs or default model; the inline CClientMgr constructor (cm_Init) builds the member objects
//   (MotionInfo, CNetMgr, CSoundMgr, the shared texture bank, SkyDef, the frame rate tracker, DemoMgr).
// Names: Mac Shogo client symbols (function names and order, callee names: CreateLTClientDE,
//   dsi_InitClientShellDE, ee_TermSurfaceEffects, FreeModelList, FreeSpriteList, cm_MemoryCleanup,
//   CLMessageHelper, CMoveAbstract, ModelInheritDestroy, cm_Ping ...); console variable names from the
//   client's engine variable table (Client.exe 0x878xx: "MaxFPS", "ShowFrameRate", ...).
// Static functions: defined before their first user (Mac order); VC5 emits them after it.
// Ours: comments, the name SetupGlobals (0xed20; Mac ClientMgrEntry), names marked OURS.
#define __CLIENTSHELL_METHODS__     // OURS: TU-context guard (clientmgr_lt1.h / servermgr_lt1.h / netmgr_lt1.h:
                                    //   the CClientMgr / CClientShell / DemoMgr methods this TU defines or calls)
#define __CLIENTMGR_IMPL__          // OURS: TU-context guard (clientmgr_lt1.h: the members with constructors)
#define __CLIENTSHELL_WORLD__       // OURS: TU-context guard (servermgr_lt1.h: the client's view of the world)

#include "bdefs.h"

struct FileIdentifier_t;

// The client sound manager (SoundMgr.cpp; soundmgr.h needs clientmgr_lt1.h first). OURS: only the
// members this TU uses; layout as soundmgr.h.
class CSoundMgr
{
public:
				CSoundMgr();										// Client.exe 0x60760
				~CSoundMgr();										// Client.exe 0x60a60
	void		Term(BOOL bRemoveSounds);							// 0x61350
	BOOL		IsValid()			{ return m_bValid; }
	BOOL		IsEnabled()			{ return m_bEnabled; }
	DRESULT		PlaySound(PlaySoundInfo &playSoundInfo, FileIdentifier_t &fileIdent, DDWORD dwOffsetTime);	// 0x62bd0
	DRESULT		Update();											// 0x621a0
	DRESULT		Pause();											// 0x63360
	DRESULT		Resume();											// 0x633b0

	BYTE		m_InitSoundInfo[0x120];		// 0x000
	BOOL		m_bValid;					// 0x120
	BOOL		m_bEnabled;					// 0x124
	BYTE		m_Unk_128[0x530 - 0x128];
	DDWORD		m_dwNumSoundInstances;		// 0x530
	BYTE		m_Unk_534[0x588 - 0x534];
	DBYTE		m_nNumSoundsHeard;			// 0x588
	BYTE		m_Unk_589[0x644 - 0x589];
};

struct SharedTexture			// (A) name; 0x24 bytes (the shared texture bank: sb_Init(.., 0x24, ..))
{
	DDWORD		m_Unk_00[9];
};

#include "clientmgr_lt1.h"
#include "musicmgr.h"
#include "concommand.h"
#include "de_memory.h"
#include "dsys_interface.h"


// Jupiter clientmgr.cpp: 'ObjectBank<LTLink> g_DLinkBank(64, 1024);' -- Client.exe 0xdf60..0xdfaf
// (sb_Init2(&m_Bank, 12, 64, 1024); atexit dtor sb_Term2(&m_Bank, 1)).
ObjectBank<DLink> g_DLinkBank(64, 1024);


#define CMSG_HELLO			35		// Talon's plus 30 (S_Net.cpp)
#define MESSAGE_GUARANTEED	(1<<7)
#define CMD_USERCOMMAND		(1<<0)
#define MUSIC_IMMEDIATE		0
#define TYPECODE_SOUND		4

#define MUSICDRIVER_CANTLOADLIBRARY		1	// (A) names
#define MUSICDRIVER_INVALIDDLL			2
#define MUSICDRIVER_INVALIDOPTIONS		3

#define LOADWORLD_LOADWORLDOBJECTS		(1<<0)	// (A) names
#define LOADWORLD_RUNWORLD				(1<<1)

#define DEMO_NONE			0		// (A) name

#define MAX_CLIENT_COMMANDS	255

#define CONRGB(r, g, b)		(((r)<<16) | ((g)<<8) | (b))

#define dsi_ConsolePrint dsi_PrintToConsole

// The client manager's sound and music managers.
#define SOUNDMGR(pMgr)	(&(pMgr)->m_SoundMgr)
#define MUSICMGR(pMgr)		((SMusicMgr*)(pMgr)->m_MusicMgr)

class CMusicMgr : public SMusicMgr {};      // GetMusicMgr() returns the embedded driver struct (clientde_impl.cpp)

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

typedef struct InternalObjectSetup_t	// (S) type name
{
	FileRef					m_Filename;		// +0x00
	FileRef					m_SkinName;		// +0x0c
	ObjectCreateStruct		*m_pSetup;		// +0x18
} InternalObjectSetup;

typedef struct SurfaceSprite_t	// (A) name (ClientShell.cpp)
{
	struct Surface_t		*m_pSurface;	// +0x00
	struct SurfaceSprite_t	*m_pNext;		// +0x04
} SurfaceSprite;

struct Sprite_t;
struct RenderStruct_t;
struct CameraInstance_t;

// The camera object (S type name; OURS: layout from cm_Render).
typedef struct CameraInstance_t
{
	DObject		m_Object;			// +0x000
	int			m_Left, m_Top, m_Right, m_Bottom;	// +0x128 (A)
	float		m_xFov, m_yFov;		// +0x138 (A)
	BOOL		m_bFullScreen;		// +0x140 (A)
	DVector		m_LightAdd;			// +0x144 (A)
} CameraInstance;

// What cm_Render hands the renderer (RenderStruct::RenderScene; OURS: LT1 layout from cm_Render, names
// after AVP2 / Jupiter SceneDesc).
typedef struct SceneDesc_t
{
	int			m_DrawMode;						// 0x00 DRAWMODE_
	DDWORD		*m_pTicks_Render_Objects;		// 0x04
	DDWORD		*m_pTicks_Render_Models;		// 0x08
	DDWORD		*m_pTicks_Render_Sprites;		// 0x0c
	DDWORD		*m_pTicks_Render_WorldModels;	// 0x10
	DDWORD		*m_pTicks_Render_ParticleSystems;	// 0x14
	DDWORD		*m_pTicks_Render_PolyGrids;		// 0x18
	DVector		m_GlobalModelLightAdd;			// 0x1c console "ModelAdd"
	DVector		m_GlobalModelDirAdd;			// 0x28
	void		*m_hRenderContext;				// 0x34 the world's render context (MainWorld +0xc8)
	DVector		m_Unknown38;					// 0x38 CClientMgr::m_vUnk26C
	DVector		m_Unknown44;					// 0x44 CClientMgr::m_vUnk260
	DVector		m_GlobalLightScale;				// 0x50
	DVector		m_GlobalLightAdd;				// 0x5c the camera's light add
	float		m_FrameTime;					// 0x68
	D_WORD		m_FrameCode;					// 0x6c
	SkyDef		m_SkyDef;						// 0x70
	DObject		**m_SkyObjects;					// 0xa0
	int			m_nSkyObjects;					// 0xa4
	DRect		m_Rect;							// 0xa8
	float		m_xFov, m_yFov;					// 0xb8
	float		m_FarZ;							// 0xc0
	DVector		m_Pos;							// 0xc4
	DRotation	m_Rotation;						// 0xd0
	DObject		**m_pObjectList;				// 0xe0
	int			m_ObjectListSize;				// 0xe4
	void		*m_ModelHookFn;					// 0xe8
	void		*m_ModelHookUser;				// 0xec
} SceneDesc;

// The model leeches (LT1 nexus; (S) names Leech, LeechDef_t; Nexus is the released basetypes_de.h struct).
#include "leech_lt1.h"

// The object type functions (OURS: name of the table; Client.exe 0x4890f0, 16 bytes per object type).
typedef struct ObjectTypeFns_t
{
	void		*m_Fn0;
	void		*m_Fn1;
	DVector*	(*m_CenterFn)(DObject *pObj);		// +0x08
	float		(*m_RadiusFn)(DObject *pObj);		// +0x0c
} ObjectTypeFns;
extern ObjectTypeFns g_ObjectTypeFns[NUM_OBJECTTYPES];

inline float om_ObjectRadius(DObject *pObj)		{return g_ObjectTypeFns[pObj->m_ObjectType].m_RadiusFn(pObj);}

// The client's object messages (vtable Client.exe 0x47fbc0..; Mac CLMessageHelper(CClientMgr*)).
class CLMessageHelper
{
public:
					CLMessageHelper(CClientMgr *pClientMgr);	// Client.exe 0x11c90 (S)
	virtual void	Slot0();									// OURS (stand-in for the vtable)
	CClientMgr	*m_pClientMgr;
};

// The client's move abstraction (cmoveabstract.cpp; vtable Client.exe 0x47f678, the 12 SMoveAbstract slots).
class CMoveAbstract
{
public:
					CMoveAbstract(CClientMgr *pClientMgr)	{m_pClientMgr = pClientMgr;}

	virtual void	SetObjectChangeFlags(DObject *pObj, DDWORD flags);
	virtual CollisionInfo*& GetCollisionInfo();
	virtual void	DoTouchNotify(DObject *pMain, DObject *pTouching, DVector &stopVel, float forceMag);
	virtual void	PutObjectInContainer(DObject *pObj, DObject *pContainer);
	virtual void	BreakContainerLinks(DObject *pObj);
	virtual void			MoveAttachments(MoveState *pState);
	virtual BOOL	ShouldPushObject(MoveState *pState, DObject *pPusher, DObject *pPushee);
	virtual void	DoCrush(DObject *pObject, DObject *pCrusher);
	virtual void	CheckMaxPos(MoveState *pState, DVector *pPos);
	virtual BOOL	IsServer();
	virtual BOOL	CanOptimizeObject(DObject *pObj);
	virtual char*	GetObjectClassName(DObject *pObj);

	CClientMgr		*m_pClientMgr;	// +0x04
};


// ------------------------------------------------------------------ //
// Externs.
// ------------------------------------------------------------------ //

extern ConsoleState g_ClientConsoleState;		// Client.exe 0x48fff8 (J,A) name
extern RenderStruct_t g_Render;					// Client.exe 0x491158 (A) name
extern void (*g_RenderSwapBuffers)();			// Client.exe 0x4911f4 (OURS; AVP2 g_Render.SwapBuffers)
extern int (*g_RenderRenderScene)(SceneDesc *pScene);		// Client.exe 0x4911e8 (OURS; AVP2 g_Render.RenderScene)
extern DBOOL (*g_RenderSetMasterPalette)(SharedTexture *pTexture);	// Client.exe 0x4911c0 (OURS; AVP2 g_Render.SetMasterPalette)
extern DDWORD g_RenderWidth;					// Client.exe 0x49118c (OURS; AVP2 g_Render.m_Width)
extern DDWORD g_RenderHeight;					// Client.exe 0x491190 (OURS; AVP2 g_Render.m_Height)

// Console variables (OURS: names after the engine variable table entries).
extern int		g_ScreenWidth;					// Client.exe 0x487798 "ScreenWidth" (A) name
extern int		g_ScreenHeight;					// Client.exe 0x48779c "ScreenHeight" (A) name
extern int		g_CV_ForceConsole;				// Client.exe 0x49025c "ForceConsole"
extern int		g_CV_FullLightScale;			// Client.exe 0x490280 "FullLightScale" (A) name
extern int		g_ClientSleepMS;				// Client.exe 0x4902bc "ClientSleepMS" (A) name
extern int		g_bMusicEnable;					// Client.exe 0x48780c "MusicEnable" (A) name
extern int		g_bSoundEnable;					// Client.exe 0x487810 "SoundEnable" (A) name
extern int		g_CV_ShowFrameRate;				// Client.exe 0x4902e8 "ShowFrameRate"
extern int		g_CV_ShowMemStats;				// Client.exe 0x4902c4 "ShowMemStats"
extern float	g_CV_MaxFPS;					// Client.exe 0x490268 "MaxFPS"
extern int		g_bSoundShowCounts;				// Client.exe 0x4902d4 "DebugNumSounds" (A) name
extern int		g_bNullRender;					// Client.exe 0x49029c "NullRender" (A) name
extern int		g_CV_NumConsoleLines;			// Client.exe 0x4877a0 "NumConsoleLines"
extern float	g_CV_FarZ;						// Client.exe 0x487790 "FarZ" (A) name
extern DVector	g_ConsoleModelAdd;				// Client.exe 0x490238 (A) name
extern DVector	g_ConsoleModelDirAdd;			// Client.exe 0x490228 (A) name

// Frame profile counters (ctik_ShowTickStatus; OURS: names after AVP2).
extern DDWORD g_Ticks_Total;					// Client.exe 0x48f6d4
extern DDWORD g_Ticks_Sound;					// Client.exe 0x48f6d8
extern DDWORD g_Ticks_Render;					// Client.exe 0x48f6ec
extern DDWORD g_Ticks_Render_Objects;			// Client.exe 0x48f6f4
extern DDWORD g_Ticks_Render_Models;			// Client.exe 0x48f6d0
extern DDWORD g_Ticks_Render_Sprites;			// Client.exe 0x48f6e8
extern DDWORD g_Ticks_Render_WorldModels;		// Client.exe 0x48f6cc
extern DDWORD g_Ticks_Render_ParticleSystems;	// Client.exe 0x48f6e4
extern DDWORD g_Ticks_Lighting;				// Client.exe 0x48f6dc (printed as "Lighting" by ctik_ShowTickStatus; cm_Render times the poly grids with it)

extern LeechDef g_BaseLeechDef;					// Client.exe 0x4890d0 (OURS: name)
extern int __argc;
extern char **__argv;

// Other TUs.
void		r_InitRenderStruct(BOOL bFull);										// 0x44e50 (S)
DRESULT		r_InitRender(CClientMgr *pClientMgr, RMode *pMode);					// 0x45230 (S)
void		mw_ResetWatches();													// 0x35eb0 (S)
void		mw_ShowMemoryWatches();												// 0x35ed0 (S)
ClientDE*	CreateLTClientDE(CClientMgr *pClientMgr);							// 0x4c40 (S)
void		ci_Term();															// 0xaf90 (A,S)
void		ctik_ResetCounters();												// 0x4a00 (S)
void		ctik_ShowTickStatus();												// 0x4a40 (S)
DRESULT		cf_AddResourceTrees(ClientFileMgr_t *hFileMgr, char **pTreeNames, int nTrees, TreeType *pTypes, int *nLoaded);	// 0x4530 (S)
ClientFileMgr_t* cf_Init(CClientMgr *pClientMgr);								// 0x4060 (S)
void		cf_Term(ClientFileMgr_t *hFileMgr);									// 0x4140 (S)
void		cf_OnConnect(ClientFileMgr_t *hFileMgr, CBaseConn *pConn);			// 0x4200 (S)
void		cf_OnDisconnect(ClientFileMgr_t *hFileMgr);							// 0x4490 (S)
char*		cf_GetFilename(ClientFileMgr_t *hFileMgr, FileRef_t *pRef);		// 0x45e0 (S)
FileIdentifier_t* cf_GetFileIdentifier(ClientFileMgr_t *hFileMgr, FileRef_t *pRef, unsigned char typeCode);	// 0x4690 (S)
DRESULT		dsi_InitClientShellDE(CClientMgr *pClientMgr);						// 0x21fb0 (S)
void		c_InitConsoleCommands();											// 0x17c00 (S)
void		c_TermConsoleCommands();											// 0x17c80 (S)
void		c_CommandHandler(char *pCommand);									// 0x17c90 (A) name
BOOL		con_InitBare();														// 0x16210 (S)
BOOL		con_Init(DRect *pRect, void (*fn)(char *pCommand), RenderStruct_t *pRender);	// 0x16350 (S)
void		con_Draw();															// 0x167d0 (S)
void		con_DrawSmall(int nLines);											// 0x16b90 (S)
void		con_OnKeyPress(char key);											// 0x16d40 (S)
void		con_Printf(DDWORD color, int filterLevel, char *pMsg, ...);		// 0x16ca0 (S)
void		con_WhitePrintf(char *pMsg, ...);									// 0x16d00 (S)
void		InitErrorLog();														// 0x23240 (S)
void		TermErrorLog();														// 0x23290 (S)
void		ee_TermSurfaceEffects(CClientMgr *pClientMgr);						// 0x23150 (S)
void		vid_Term();															// 0x1d5e0 (OURS: name; the Smacker glue)
void		vid_Init();															// 0x1d5a0 (OURS: name)
void		input_GetManager(InputMgr **ppMgr);									// 0x2fd90 (S)
int			music_InitDriver(char *pDLLName, SMusicMgr *pMusicMgr);			// 0x3e7e0 (S)
DRESULT		om_CreateObject(ObjectMgr *pMgr, ObjectCreateStruct *pStruct, DObject **ppObject);	// 0x420e0 (R)
DRESULT		om_DestroyObject(ObjectMgr *pMgr, DObject *pObject);				// 0x42330 (S)
D_WORD		om_IncFrameCode(ObjectMgr *pMgr);									// 0x425a0 (S)
DRESULT		so_ExtraInit(CClientMgr *pClientMgr, DObject *pObject, InternalObjectSetup *pSetup, int bNewObject);	// 0x58ef0 (S)
void		cm_MoveObject(CClientMgr *pClientMgr, DObject *pObj, DVector *pNewPos, BOOL bForce);	// 0x26b0 (A,S)
void		cm_RotateObject(CClientMgr *pClientMgr, DObject *pObj, DRotation *pNewRot);		// 0x2860 (A,S)
DRESULT		cm_MoveAndRotateObject(CClientMgr *pClientMgr, DObject *pObj, DVector *pNewPos, DRotation *pNewRot);	// 0x28c0 (A)
DRESULT		cm_ScaleObject(CClientMgr *pClientMgr, DObject *pObject, DVector *pNewScale);	// 0x24b0 (S)
void		cm_FreeSharedTextures(CClientMgr *pClientMgr);						// 0x20c0 (S)
SharedTexture* cm_AddSharedTexture(CClientMgr *pClientMgr, FileRef *pRef);		// 0x1f90 (S; LT1 has two arguments)
void		DetachObjectStanding(DObject *pObj);								// 0x39860 (S)
void		DetachObjectsStandingOn(DObject *pObj);								// 0x398a0 (S)
void		spr_Destroy(Sprite_t *pSprite);										// 0x63c00 (S)
DDWORD		dm_GetBytesAllocated();												// 0x1c5f0 (S)
DDWORD		dm_GetNumAllocations();												// 0x1c600 (S)
DDWORD		cnt_NumTicksPerSecond();											// 0x17cb0 (OURS: name)
typedef void (*StringShowFn)(char *pString, void *pUser);
void		str_ShowAllStringsAllocated(StringShowFn fn, void *pUser);			// 0x64390 (S)
D_WORD		dsi_NumKeyDowns();													// 0x22300 (S)
DDWORD		dsi_GetKeyDown(DDWORD i);											// 0x22320 (S)
void		dsi_ClearKeyDowns();												// 0x22350 (S)
void		dsi_ClearKeyUps();													// 0x22360 (S)
void		dsi_ClientSleep(DDWORD ms);											// 0x222e0 (S)
void*		dsi_GetInstanceHandle();											// 0x224a0 (S)
void*		dsi_GetMainWindow();												// 0x224b0 (S)
float		time_GetTime();														// 0x67ba0 (S)

// This file.
void cm_OnEnterServer(CClientMgr *pClientMgr);
void		cm_RunAutoConfig(CClientMgr *pClientMgr, char *pFilename, DDWORD flags);
void		cm_RunCommandLine(CClientMgr *pClientMgr, DDWORD flags);
void		cm_SaveAutoConfig(CClientMgr *pClientMgr, char *pFilename);
void		cm_TermSpriteSurfaces(CClientMgr *pClientMgr);
void		cm_RemoveObjectsInList(CClientMgr *pClientMgr, DList *pList, int bServerOnly);

// shellbind.cpp / bindmgr.cpp (the server-typed declaration, as dsys_interface.cpp).
typedef void* (*CreateShellFn)(void *pClientDE);
typedef void (*DeleteShellFn)(void *pShell);
void		sb_UnloadShellModule(ShellBindModule *pModule);						// 0x59050
void		sb_GetShellFunctions(ShellBindModule *pModule, CreateServerShellFn *pCreate, DeleteServerShellFn *pDelete);	// 0x59070
void		bm_UnbindModule(CBindModuleType *hModule);							// 0x1510


CSoundMgr* GetSoundMgr()
{
	return &g_pClientMgr->m_SoundMgr;
}


CMusicMgr* GetMusicMgr()
{
    return (CMusicMgr*)g_pClientMgr->m_MusicMgr;
}


// ----------------------------------------------------------------------- //
// CClientMgr functions.
// ----------------------------------------------------------------------- //

void _GetRModeFromConsoleVariables(RMode *pMode)
{
	DECommandVar *pVar;

	// Init the renderer.
	memset(pMode, 0, sizeof(*pMode));
	pMode->m_Width = g_ScreenWidth;
	pMode->m_Height = g_ScreenHeight;
	pMode->m_BitDepth = 16;

	// Use a specific render DLL if they want.
	pVar = cc_FindConsoleVar(&g_ClientConsoleState, "renderdll");
	if(pVar)
	{
		strncpy(pMode->m_RenderDLL, pVar->pStringVal, sizeof(pMode->m_RenderDLL)-1);
	}
	else
	{
		strcpy(pMode->m_RenderDLL, "d3d.ren");
	}

	// Use a specific card description if they want.
	pVar = cc_FindConsoleVar(&g_ClientConsoleState, "carddesc");
	if(pVar && pVar->pStringVal)
	{
		strncpy(pMode->m_InternalName, pVar->pStringVal, sizeof(pMode->m_InternalName)-1);
	}
}


void MaybeDrawConsole(CClientMgr *pClientMgr)
{
	if(g_CV_ForceConsole && g_RenderInitted)
	{
		con_Draw();
		g_RenderSwapBuffers();
	}
}


DRESULT CClientMgr::Init(char **resTrees, DDWORD nResTrees, char *pConfigFile)
{
	char cmd[50];
	TreeType treeTypes[20];
	int nTreesLoaded;
	DRESULT dResult;
	RMode defaultMode;

	r_InitRenderStruct(TRUE);

	mw_ResetWatches();

	SetupGlobals();

	m_LastUpdateRate = 10;
	m_bInputState = TRUE;
	m_bTrackingInputDevices = FALSE;

	// Init our ClientDE interface..
	m_pClientDE = CreateLTClientDE(this);

	// Setup some default data.
	m_AxisOffsets[0] = m_AxisOffsets[1] = m_AxisOffsets[2] = 0.0f;
	memset(m_Commands, 0, sizeof(m_Commands));
	m_iCurInputSlot = 0;

	// Add files to the file manager.
	if(nResTrees > 20)
		nResTrees = 20;

	if(nResTrees == 0)
	{
		SetupError(LT_NOGAMERESOURCES);
		cm_ProcessError(this, LT_NOGAMERESOURCES | ERROR_SHUTDOWN);
		RETURN_ERROR(1, CClientMgr::Init, LT_NOGAMERESOURCES);
	}

	memcpy(m_ResTrees, resTrees, sizeof(m_ResTrees));
	m_nResTrees = nResTrees;

	cf_AddResourceTrees(m_hFileMgr, resTrees, nResTrees, treeTypes, &nTreesLoaded);
	if(nTreesLoaded == 0)
	{
		cm_SetupError(this, DE_CANTLOADGAMERESOURCES, resTrees[0]);
		cm_ProcessError(this, DE_CANTLOADGAMERESOURCES);
		RETURN_ERROR(1, CClientMgr::Init, DE_CANTLOADGAMERESOURCES);
	}

	// Setup the ClientShellDE.
	dResult = dsi_InitClientShellDE(this);
	if(dResult != DE_OK)
	{
		cm_ProcessError(this, dResult | ERROR_SHUTDOWN);
		return dResult;
	}

	c_InitConsoleCommands();
	con_InitBare();

	// Add the version console variable..
	sprintf(cmd, "Version %s", "26.8");
	cc_HandleCommand(&g_ClientConsoleState, cmd);

	// Initialize input.
	if(dsi_IsInputEnabled())
	{
		if(!m_InputMgr->Init(m_InputMgr, &g_ClientConsoleState))
		{
			cm_ProcessError(this, DE_CANTINITIALIZEINPUT | ERROR_SHUTDOWN);
			RETURN_ERROR(1, CClientMgr::Init, DE_CANTINITIALIZEINPUT);
		}
	}

	g_pClientMgr2 = this;
	cm_RunAutoConfig(this, pConfigFile, CC_NOCOMMANDS);
	cm_RunCommandLine(this, CC_NOCOMMANDS);

	// Open up the error log.
	InitErrorLog();

	// Init some music stuff..
	MUSICMGR(this)->m_hWnd = dsi_GetMainWindow();
	MUSICMGR(this)->m_hInstance = dsi_GetInstanceHandle();

	vid_Init();

	if(g_bNullRender)
	{
		dsi_ConsolePrint("Warning: NullRender is ON.");
	}

	// Rerun the config stuff with commands only.
	cm_RunAutoConfig(this, pConfigFile, CC_NOVARS);
	cm_RunCommandLine(this, CC_NOVARS);
	m_bCanSaveConfigFile = TRUE;

	m_pCollisionInfo = DNULL;

	// Tell the client shell that we are ready to rock!
	_GetRModeFromConsoleVariables(&defaultMode);
	return m_pClientShell->OnEngineInitialized(m_pClientShell, &defaultMode, &m_NetMgr.m_guidApp);
}


void CClientMgr::TermClientShellDE()
{
	DEExtraCommandStruct *pCommand;
	DLink *pCur, *pNext;
	CreateShellFn pCreate;
	DeleteShellFn pDelete;

	// Clear rendering hooks.
	m_ModelHookFn = DNULL;

	// Remove their console programs.
	pCur = g_ClientConsoleState.m_ExtraCommands.m_pNext;
	while(pCur && (pCur != &g_ClientConsoleState.m_ExtraCommands))
	{
		pNext = pCur->m_pNext;

		pCommand = (DEExtraCommandStruct*)pCur->m_pData;
		if(pCommand->flags & CMD_USERCOMMAND)
		{
			cc_RemoveCommand(&g_ClientConsoleState, pCommand);
		}

		pCur = pNext;
	}

	// Delete the client shell.
	if(m_pClientShell)
	{
		sb_GetShellFunctions(m_hShellModule, (CreateServerShellFn*)&pCreate, (DeleteServerShellFn*)&pDelete);
		pDelete(m_pClientShell);
		m_pClientShell = DNULL;
	}

	if(m_hShellModule)
	{
		sb_UnloadShellModule(m_hShellModule);
		m_hShellModule = DNULL;
	}

	if(m_hClientResourceModule)
	{
		bm_UnbindModule(m_hClientResourceModule);
		m_hClientResourceModule = DNULL;
	}
}


void CClientMgr::OnEnterWorld(CClientShell *pShell)
{
	if(m_pClientShell)
	{
        m_pClientShell->OnEnterWorld(m_pClientShell);
	}
}


void CClientMgr::OnExitWorld(CClientShell *pShell)
{
	if(m_pClientShell)
	{
        m_pClientShell->OnExitWorld(m_pClientShell);
	}
}


DRESULT CClientMgr::StartShell(StartGameRequest *pRequest)
{
	CClientShell *pShell;
	DRESULT dResult;
	char errorString[256];
	CBaseDriver *pDriver;
	char playbackWorldName[256];
	CPacketRef cHello;
	char *pWorldName;

	// Kill the old server connection if there is one.
	EndShell();

	pShell = new CClientShell;

	// Start a shell.
	pShell->m_ShellMode = pRequest->m_Type;
	pShell->Init(this);

	dsi_SetConsoleUp(DFALSE);

	switch(pRequest->m_Type)
	{
		case STARTGAME_CLIENT:
		{
			// Use the first net driver..
			pDriver = m_NetMgr.m_pMainDriver;
			if(!pDriver)
			{
				RETURN_ERROR(1, StartGame, LT_NOTINITIALIZED);
			}

			// Try to actually connect...
			if(pRequest->m_flags & SG_LOBBY)
			{
				if(!pDriver->JoinLobbyLaunchSession())
				{
					RETURN_ERROR(1, StartGame, DE_ERROR);
				}
			}
			else
			{
				if(!pRequest->m_pNetSession)
				{
					RETURN_ERROR_PARAM(1, StartGame, DE_INVALIDPARAMS, "Missing m_pNetSession");
				}

				dResult = pDriver->JoinSession(pRequest->m_pNetSession);
				if(dResult != DE_OK)
				{
					return dResult;
				}
			}

			// Setup the shell.
			dResult = pShell->StartupClient(pDriver);
			if(dResult != DE_OK)
				return dResult;
		}
		break;

		case STARTGAME_CLIENTTCP:
		{
			// Use the first net driver..
			pDriver = m_NetMgr.GetDriver("internet");
			if(!pDriver)
			{
				RETURN_ERROR(1, StartGame, LT_NOTINITIALIZED);
			}

			// Connect to the given address.
			dResult = pDriver->ConnectTCP(pRequest->m_TCPAddress);
			if(dResult != DE_OK)
				return dResult;

			// Setup the shell.
			dResult = pShell->StartupClient(pDriver);
			if(dResult != DE_OK)
				return dResult;
		}
		break;

		default:
		{
			pDriver = DNULL;
			if(pRequest->m_Type == STARTGAME_HOST)
			{
				pDriver = m_NetMgr.m_pMainDriver;
				if(!pDriver)
				{
					RETURN_ERROR(1, StartGame, LT_NOTINITIALIZED);
				}

				if(pRequest->m_flags & SG_LOBBY)
				{
					if(pDriver->HostLobbyLaunchSession(&pRequest->m_HostInfo) != DE_OK)
					{
						RETURN_ERROR(1, StartGame, DE_ERROR);
					}
				}
				else
				{
					dResult = pDriver->HostSession(&pRequest->m_HostInfo);
					if(dResult != DE_OK)
					{
						return dResult;
					}
				}
			}

			// Record or play back a demo.
			pWorldName = pRequest->m_WorldName;
			if(pRequest->m_RecordFilename[0])
			{
				dResult = m_DemoMgr.StartRecord(pWorldName, pRequest->m_RecordFilename);
				if(dResult != DE_OK)
				{
					delete pShell;
					return dResult;
				}

				pRequest->m_WorldName[0] = 0;
			}
			else if(pRequest->m_PlaybackFilename[0])
			{
				dResult = m_DemoMgr.StartPlayback(pRequest->m_PlaybackFilename, playbackWorldName, sizeof(playbackWorldName));
				if(dResult != DE_OK)
				{
					delete pShell;
					return dResult;
				}

				pRequest->m_WorldName[0] = 0;
			}

			// Setup the shell.
			dResult = pShell->StartupLocal(pRequest, pRequest->m_Type == STARTGAME_HOST, pDriver);
			if(dResult != DE_OK)
			{
				delete pShell;
				return dResult;
			}

			dResult = DE_OK;
			if(pWorldName[0] != 0)
			{
				dResult = pShell->m_pServerMgr->DoStartWorld(pWorldName, LOADWORLD_LOADWORLDOBJECTS|LOADWORLD_RUNWORLD, m_CurTime);
			}

			if(dResult != DE_OK)
			{
				pShell->m_pServerMgr->GetErrorString(errorString, 256);
				cm_SetupError(this, DE_SERVERERROR, errorString);
				delete pShell;
				RETURN_ERROR_PARAM(1, CClientMgr::StartShell, DE_SERVERERROR, "error loading world");
			}

			// If they asked for a playdemo, fill in the world name.
			if(pRequest->m_PlaybackFilename[0] != 0)
			{
				strncpy(pRequest->m_WorldName, playbackWorldName, sizeof(pRequest->m_WorldName)-1);
				pRequest->m_WorldName[sizeof(pRequest->m_WorldName)-1] = 0;
			}
		}
		break;
	}

	// 'Enter' the server.
	m_pCurShell = pShell;
	cm_OnEnterServer(this);

	// Send the hello message.
	if(m_pCurShell)
	{
		cHello = packet_Get();

		cHello->WriteType((D_WORD)pRequest->m_ClientDataLen);
		cHello->WriteRaw(pRequest->m_pClientData, (D_WORD)pRequest->m_ClientDataLen);
		cHello->SetPacketID(CMSG_HELLO);
		m_NetMgr.SendPacket(cHello, m_pCurShell->m_HostID, MESSAGE_GUARANTEED);
	}

	return DE_OK;
}


void CClientMgr::EndShell()
{
	m_DemoMgr.StopDemo();

	if(m_pCurShell)
	{
		delete m_pCurShell;
        m_pCurShell = NULL;
	}
}


DRESULT CClientMgr::AppInitMusic(char *pMusicDLL)
{
	if(!g_bMusicEnable)
		RETURN_ERROR(1, CClientMgr::AppInitMusic, DE_ERROR);

	if(pMusicDLL)
		strncpy(m_MusicDLLName, pMusicDLL, sizeof(m_MusicDLLName)-1);
	else
		strncpy(m_MusicDLLName, "cdaudio.dll", sizeof(m_MusicDLLName)-1);
	m_MusicDLLName[sizeof(m_MusicDLLName)-1] = 0;

	// Initialize music...
	switch(music_InitDriver(m_MusicDLLName, MUSICMGR(this)))
	{
		case MUSICDRIVER_CANTLOADLIBRARY:
			cm_SetupError(this, DE_MISSINGMUSICDLL, m_MusicDLLName);
			RETURN_ERROR(1, CClientMgr::AppInitMusic, DE_MISSINGMUSICDLL);
			break;
		case MUSICDRIVER_INVALIDDLL:
			cm_SetupError(this, DE_INVALIDMUSICDLL, m_MusicDLLName);
			RETURN_ERROR(1, CClientMgr::AppInitMusic, DE_INVALIDMUSICDLL);
			break;
		case MUSICDRIVER_INVALIDOPTIONS:
			cm_SetupError(this, DE_UNABLETOINITMUSICDLL, m_MusicDLLName);
			RETURN_ERROR(1, CClientMgr::AppInitMusic, DE_UNABLETOINITMUSICDLL);
			break;
	}

	return DE_OK;
}


void CClientMgr::AppTermMusic()
{
	music_TermDriver();
}


BOOL CClientMgr::BindClientShellWorlds()
{
	if(m_pCurShell)
	{
		m_pCurShell->BindWorlds();
	}

    return TRUE;
}


void CClientMgr::UnbindClientShellWorlds()
{
	if(m_pCurShell)
		m_pCurShell->UnbindWorlds();
}


void CClientMgr::BindSharedTextures()
{
    DLink *pCur, *pListHead;

	// Read in the latest console variables..
    if(g_RenderInitted && g_RenderReadConsoleVariables)
        g_RenderReadConsoleVariables();

	pListHead = &m_SharedTextures.m_Head;
	for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
	{
        r_BindTexture((SharedTexture*)pCur->m_pData);
		cm_OnTextureBound(this);
	}
}


void CClientMgr::UnbindSharedTextures()
{
    DLink *pCur, *pListHead;

	pListHead = &m_SharedTextures.m_Head;
	for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
	{
		r_UnbindTexture((SharedTexture*)pCur->m_pData);
	}
}


void CClientMgr::InitConsole()
{
	DRect rect;

	rect.left = 0;
	rect.top = 0;
	rect.right = g_RenderWidth;
	rect.bottom = g_RenderHeight / 2;

	// Init the console.
	con_Term(FALSE);
	con_Init(&rect, c_CommandHandler, &g_Render);
}


void CClientMgr::TermConsole()
{
    con_Term(FALSE);
}


void CClientMgr::SetupGlobals()
{
	g_pClientMgr = this;
    g_pClientMgr2 = this;
}


// Sleeps away the rest of the frame when the frame rate is limited (console variable MaxFPS).
void cm_HandleMaxFPS(DDWORD frameTicks)
{
	float minFrameTime, frameTime, startTime, waitTime;
	DDWORD i;

	if(g_CV_MaxFPS == 0.0f)
		return;

	if(g_CV_MaxFPS < 10.0f)
		g_CV_MaxFPS = 10.0f;
	else if(g_CV_MaxFPS > 200.0f)
		g_CV_MaxFPS = 200.0f;

	minFrameTime = 1.0f / g_CV_MaxFPS;
	frameTime = (float)frameTicks / (float)cnt_NumTicksPerSecond();
	if(frameTime < minFrameTime)
	{
	startTime = time_GetTime();
		waitTime = minFrameTime - frameTime;
		for(i=0; i < 500; i++)
		{
			if(time_GetTime() - startTime > waitTime)
				break;

			dsi_ClientSleep(1);
		}
	}
}


DRESULT CClientMgr::Update()
{
	D_WORD i;
	DRESULT dResult;
	Counter cntTotal, cntSound;
	DDWORD frameTicks;

	SetupGlobals();
	ctik_ResetCounters();

	cnt_StartCounter(&cntTotal);

	// Hack while there's a bug in Shogo..
	if(g_CV_FullLightScale)
	{
		VEC_SET(m_GlobalLightScale, 1, 1, 1);
	}

	// Update framerate (don't want to update it if the client's not active).
	if(dsi_IsClientActive())
	{
		m_DemoMgr.UpdateFrameTime();
	}

	// Sleep in between frames.. helpful for debugging so it doesn't hog
	// all the processor time.
	dsi_ClientSleep(g_ClientSleepMS);

	// Pause music if disabled...
	if(MUSICMGR(this)->m_bValid)
	{
		if(g_bMusicEnable != MUSICMGR(this)->m_bEnabled)
		{
			MUSICMGR(this)->m_bEnabled = (DBOOL)g_bMusicEnable;
			if(!g_bMusicEnable)
			{
				MUSICMGR(this)->Pause(MUSIC_IMMEDIATE);
			}
			else
			{
				MUSICMGR(this)->Resume();
			}
		}
	}

	// Pause sound if disabled...
	if(SOUNDMGR(this)->m_bValid)
	{
		if(g_bSoundEnable != SOUNDMGR(this)->m_bEnabled)
		{
			SOUNDMGR(this)->m_bEnabled = g_bSoundEnable;
			if(!g_bSoundEnable)
			{
				SOUNDMGR(this)->Pause();
			}
			else
			{
				SOUNDMGR(this)->Resume();
			}
		}
	}

	// Forward windows messages to the scripts.
	if(!m_DemoMgr.IsConsoleUp())
	{
		ForwardMessagesToScript();
	}

	// Gather and send current input.
	if(dsi_IsClientActive())
	{
		ProcessAllInput(FALSE);
	}

	// Update client shells.
	if(m_pCurShell)
	{
		dResult = m_pCurShell->Update();
		if(dResult != DE_OK)
		{
			return cm_ProcessError(this, dResult);
		}
	}
	else if(m_pClientShell)
	{
		m_pClientShell->PreUpdate(m_pClientShell);
		m_pClientShell->Update(m_pClientShell);
		UpdateObjects();
		m_pClientShell->PostUpdate(m_pClientShell);
	}

	// Update sounds.
	cnt_StartCounter(&cntSound);
		UpdateAllSounds(m_FrameTime);
	g_Ticks_Sound += cnt_EndCounter(&cntSound);

	// Feed the keys to the console while it's up.
	if(m_DemoMgr.IsConsoleUp())
	{
		for(i=0; i < dsi_NumKeyDowns(); i++)
		{
			con_OnKeyPress((char)dsi_GetKeyDown(i));
		}

		dsi_ClearKeyDowns();
		dsi_ClearKeyUps();
	}

	if(g_CV_ShowFrameRate)
	{
		con_Printf(CONRGB(100,100,255), 0, "FPS: %.2f", m_FPSTracker.GetRate());
	}

	if(g_CV_ShowMemStats)
	{
		con_WhitePrintf("Memory allocated: %dk", dm_GetBytesAllocated() / 1000);
		con_WhitePrintf("Number of allocations: %d", dm_GetNumAllocations());
	}

	frameTicks = cnt_EndCounter(&cntTotal);
	g_Ticks_Total = g_Ticks_Total + frameTicks;

	ctik_ShowTickStatus();
	mw_ShowMemoryWatches();
	MaybeDrawConsole(this);
	cm_HandleMaxFPS(frameTicks);

	return DE_OK;
}


void CClientMgr::ProcessAllInput(BOOL bForceClear)
{
	int nOn, nChanges;
	int changes[MAX_CLIENT_COMMANDS], on[MAX_CLIENT_COMMANDS];

	m_DemoMgr.GatherInput(changes, nChanges, on, nOn, bForceClear || m_DemoMgr.IsConsoleUp());

	ForwardCommandChanges(changes, nChanges);

	// Send the commands that are on to the server.
	if(m_pCurShell && m_pCurShell->m_bWorldOpened)
	{
		SendUpdateUnGuaranteed(&m_NetMgr, m_pCurShell->m_HostID, on, nOn);
	}
}


DRESULT CClientMgr::ClearInput()
{
	if(m_DemoMgr.m_State == DEMO_NONE)
	{
		ProcessAllInput(TRUE);
		dsi_ClearKeyDowns();
		dsi_ClearKeyUps();
		dsi_ClearKeyMessages();
		m_InputMgr->ClearInput();
	}

	return DE_OK;
}


void CClientMgr::ShowDrawSurface(int bDrawConsole)
{
	if(bDrawConsole)
	{
	if(m_DemoMgr.IsConsoleUp())
			con_Draw();
		else if(g_CV_NumConsoleLines > 0)
			con_DrawSmall(g_CV_NumConsoleLines);
	}

	if(g_RenderInitted)
	{
		g_RenderSwapBuffers();
	}
}


DRESULT CClientMgr::PlaySound(PlaySoundInfo *pPlaySoundInfo, FileRef *pFileRef, float fOffsetTime)
{
	FileIdentifier_t *pIdent;
	char *pFilename;

	if(!pPlaySoundInfo || !SOUNDMGR(this)->IsValid() || !SOUNDMGR(this)->IsEnabled())
		return DE_ERROR;

	pIdent = cf_GetFileIdentifier(m_hFileMgr, pFileRef, TYPECODE_SOUND);
	if(!pIdent)
	{
		pFilename = cf_GetFilename(m_hFileMgr, pFileRef);
		if(g_DebugLevel >= 2)
		{
			dsi_ConsolePrint("Missing sound file %s", pFilename);
		}
		return DE_ERROR;
	}

	return SOUNDMGR(this)->PlaySound(*pPlaySoundInfo, *pIdent, (DDWORD)(fOffsetTime * 1000.0f + 0.5f));
}


void CClientMgr::UpdateAllSounds(float fFrameTime)
{
	if(!SOUNDMGR(this)->IsValid() || !SOUNDMGR(this)->IsEnabled())
		return;

	SOUNDMGR(this)->Update();

	if(g_bSoundShowCounts)
	{
		con_Printf(CONRGB(0,0,255), 0, "Sounds: playing:%d, heard:%d", SOUNDMGR(this)->m_dwNumSoundInstances,
			SOUNDMGR(this)->m_nNumSoundsHeard);
	}
}


// ------------------------------------------------------------------ //
// C routines.
// ------------------------------------------------------------------ //

static void ClientStringWhine(char *pString, void *pUser)
{
	con_WhitePrintf("Unfreed string: %s", pString);
}


static void FreeModelList(DLink *pListHead)
{
	DLink *pCur, *pNext;

	pCur = pListHead->m_pNext;
	while(pCur != pListHead)
	{
		pNext = pCur->m_pNext;
		model_Destroy((Model*)pCur->m_pData);
		pCur = pNext;
	}

	dl_TieOff(pListHead);
}


static void FreeSpriteList(DList *pList)
{
	DLink *pCur, *pNext, *pListHead;

	pListHead = &pList->m_Head;
	pCur = pListHead->m_pNext;
	while(pCur != pListHead)
	{
		pNext = pCur->m_pNext;
		spr_Destroy((Sprite_t*)pCur->m_pData);
		pCur = pNext;
	}

	dl_InitList(pList);
}


// The memory failure callback (empty; folded with the other empty functions, Client.exe 0x4480).
void cm_MemoryCleanup(void *pUser)
{
}


// MotionInfo's constructor sets the default gravity (ClientShell.cpp has the same inline).
inline MotionInfo_t::MotionInfo_t()
{
	DVector vGravity;

	VEC_SET(vGravity, 0.0f, -2000.0f, 0.0f);
	SetForce(&vGravity);
	m_SlideRatio = -0.7071f;
}


CClientMgr* cm_Init()
{
	CClientMgr *pClientMgr;
	ObjectCreateStruct ocs;

	pClientMgr = new CClientMgr;

	pClientMgr->m_DemoMgr.m_pClientMgr = pClientMgr;

	pClientMgr->m_ObjectMap = DNULL;
	pClientMgr->m_ObjectMapSize = 0;

	// No errors so far...
	pClientMgr->m_ErrorString[0] = '\0';
	dm_AddCleanupHandler(cm_MemoryCleanup, pClientMgr);

	pClientMgr->m_bNotifyRemoves = TRUE;
	pClientMgr->m_pCurShell = DNULL;
	pClientMgr->m_pClientShell = DNULL;
	pClientMgr->m_hShellModule = DNULL;
	pClientMgr->m_hClientResourceModule = DNULL;
	strcpy(pClientMgr->m_MusicDLLName, "cdaudio.dll");
	MUSICMGR(pClientMgr)->m_bValid = 0;

	pClientMgr->m_TimeSinceUpdate = 0;
	pClientMgr->m_bCanSaveConfigFile = FALSE;

	dl_InitList(&pClientMgr->m_Sprites);
	dl_TieOff(&pClientMgr->m_Models);
	pClientMgr->m_SurfaceSprites = DNULL;

	VEC_SET(pClientMgr->m_GlobalLightScale, 1.0f, 1.0f, 1.0f);
	pClientMgr->m_vUnk260.Init();
	pClientMgr->m_vUnk26C.Init();

	// Initialize the client file mgr.
	pClientMgr->m_hFileMgr = cf_Init(pClientMgr);

	// Initialize all the object banks.
	om_Init(&pClientMgr->m_ObjectMgr, TRUE);

	// The world object.
	INIT_OBJECTCREATESTRUCT(ocs);
	ocs.m_ObjectType = OT_NORMAL;
	om_CreateObject(&pClientMgr->m_ObjectMgr, &ocs, &pClientMgr->m_pWorldObject);

	sb_Init2(&pClientMgr->m_FileIDInfoBank, 10, 32, 32);
	pClientMgr->m_SharedTextureBank.Init(64, 64);

	// Initialize all the lists.
	dl_InitList(&pClientMgr->m_SharedTextures);

	input_GetManager(&pClientMgr->m_InputMgr);

	// Init the net manager.
	pClientMgr->m_NetMgr.Init("Player");

	pClientMgr->m_bRendering = FALSE;
	pClientMgr->m_nSkyObjects = 0;
	pClientMgr->m_pSurfaceEffects = DNULL;
	pClientMgr->m_Unk_D4C = 0;
	pClientMgr->m_LastTime = 0.0f;
	pClientMgr->m_CurTime = 0.0f;
	pClientMgr->m_iCurInputSlot = 0;
	pClientMgr->m_nLastCommands = 0;
	pClientMgr->m_Unk_1008 = 0;
	pClientMgr->m_bInputState = FALSE;
	pClientMgr->m_bTrackingInputDevices = FALSE;
	pClientMgr->m_ModelHookFn = DNULL;
	pClientMgr->m_ModelHookUser = DNULL;
	pClientMgr->m_nResTrees = 0;
	pClientMgr->m_pMasterPalette = DNULL;
	memset(pClientMgr->m_Unk_101C, 0, sizeof(pClientMgr->m_Unk_101C));

	pClientMgr->m_pMessageHelper = new CLMessageHelper(pClientMgr);
	if(!pClientMgr->m_pMessageHelper)
	{
		delete pClientMgr;
		return DNULL;
	}

	pClientMgr->m_MoveAbstract = (SMoveAbstract*)new CMoveAbstract(pClientMgr);
		return pClientMgr;
	}


CClientMgr::~CClientMgr()
{
	int i;

	m_bNotifyRemoves = FALSE;

	cm_TermSpriteSurfaces(this);

	// Tell the client shell we're going away.
	if(m_pClientShell)
	{
		m_pClientShell->OnEngineTerm(m_pClientShell);
	}

	// Kill all the shells.
	EndShell();

	TermClientShellDE();

	cm_SaveAutoConfig(this, "autoexec.cfg");

	// Stop getting input.
	m_InputMgr->Term(m_InputMgr);

	ee_TermSurfaceEffects(this);

	memset(m_SkyObjects, 0xFF, sizeof(m_SkyObjects));

	SOUNDMGR(this)->Term(TRUE);

	// Kill the music driver...
	AppTermMusic();

	FreeModelList(&m_Models);
	FreeSpriteList(&m_Sprites);

	con_Term(TRUE);

	vid_Term();

	m_NetMgr.Term();

	r_TermRender(this, 2);

	cm_FreeSharedTextures(this);

	c_TermConsoleCommands();

	// Get rid of ALL objects.
	for(i=0; i < NUM_OBJECTTYPES; i++)
	{
		cm_RemoveObjectsInList(this, &m_ObjectMgr.m_ObjectLists[i], FALSE);
	}

	m_pWorldObject = DNULL;
	om_Term(&m_ObjectMgr);

	// Cleanup the object map.
	if(m_ObjectMap)
	{
		dfree(m_ObjectMap);
		m_ObjectMap = DNULL;
	}

	m_ObjectMapSize = 0;

	sb_Term(&m_FileIDInfoBank);

	// Kill the ClientDE interface..
	ci_Term();
	str_ShowAllStringsAllocated(ClientStringWhine, DNULL);

	// Kill the file manager.
	if(m_hFileMgr)
	{
		cf_Term(m_hFileMgr);
	}

	TermErrorLog();

	if(m_pClientDE)
	{
		delete (ClientDE*)m_pClientDE;
		m_pClientDE = DNULL;
	}

	if(m_MoveAbstract)
	{
		delete (CMoveAbstract*)m_MoveAbstract;
		m_MoveAbstract = DNULL;
	}

	if(m_pMessageHelper)
	{
		delete (CLMessageHelper*)m_pMessageHelper;
		m_pMessageHelper = DNULL;
	}
}


// Gets a packet for a game message (its LMessage reads and writes object references through
// m_pMessageHelper). The caller gets the reference packet_Get's smart pointer drops at the end.
CPacket* CClientMgr::GetPacket()
{
	CPacketRef cPacket;
	CPacket *pPacket;

	cPacket = packet_Get();
	pPacket = cPacket;
	pPacket->AddRef();
	pPacket->m_Message.m_Unknown04 = (DDWORD)m_pMessageHelper;
	return pPacket;
}


void CClientMgr::SetupPacket(CPacket *pPacket)
{
	pPacket->m_Message.m_Unknown04 = (DDWORD)m_pMessageHelper;
}


void cm_OnEnterServer(CClientMgr *pClientMgr)
{
	cf_OnConnect(pClientMgr->m_hFileMgr, pClientMgr->m_pCurShell->m_HostID);

	// Mirror the server's console state.
	memset(&pClientMgr->m_ConsoleState, 0, sizeof(pClientMgr->m_ConsoleState));
	pClientMgr->m_ConsoleState.Alloc = dalloc;
	pClientMgr->m_ConsoleState.Free = dfree;
	cc_InitState(&pClientMgr->m_ConsoleState);

	pClientMgr->m_nLastCommands = 0;
}


void cm_OnExitServer(CClientMgr *pClientMgr, CClientShell *pShell)
{
	if(pShell == pClientMgr->m_pCurShell)
	{
		memset(pClientMgr->m_SkyObjects, 0xFF, sizeof(pClientMgr->m_SkyObjects));
		cf_OnDisconnect(pClientMgr->m_hFileMgr);
		cc_TermState(&pClientMgr->m_ConsoleState);
	}
}


// Runs the +command arguments.
void cm_RunCommandLine(CClientMgr *pClientMgr, DDWORD flags)
{
	int i;
	char str[256];

		for(i=0; i < __argc-1; i++)
		{
			if(__argv[i][0] == '+')
			{
			sprintf(str, "\"%s\" \"%s\"", &__argv[i][1], __argv[i+1]);
				cc_HandleCommand2(&g_ClientConsoleState, str, flags);
		}
	}
}


void cm_RunAutoConfig(CClientMgr *pClientMgr, char *pFilename, DDWORD flags)
{
	g_pClientMgr2 = pClientMgr;
	cc_RunConfigFile(&g_ClientConsoleState, pFilename, flags, VARFLAG_SAVE);
}


void cm_SaveAutoConfig(CClientMgr *pClientMgr, char *pFilename)
{
	if(pClientMgr->m_bCanSaveConfigFile)
	{
		cc_SaveConfigFile(&g_ClientConsoleState, pFilename);
	}
}


DRESULT cm_StartRenderFromGlobals(CClientMgr *pClientMgr)
{
	RMode mode;

	_GetRModeFromConsoleVariables(&mode);
	return r_InitRender(pClientMgr, &mode);
}


BOOL cm_Render(CClientMgr *pClientMgr, CameraInstance *pCamera, int drawMode, DObject **pObjects, int nObjects)
{
	DDWORD width, height, i;
	SceneDesc *pDesc;
	Counter renderTicks;
	SceneDesc sceneDesc;
	DObject *skyObjects[MAX_SKYOBJECTS];

	if(!g_RenderInitted || pClientMgr->m_bRendering)
		return FALSE;

	pDesc = &sceneDesc;

	pDesc->m_DrawMode = drawMode;

	width = g_RenderWidth;
	height = g_RenderHeight;

	// Get stuff from the camera object.
	if(pClientMgr->m_pCurShell && pClientMgr->m_pCurShell->m_pWorld)
		pDesc->m_hRenderContext = pClientMgr->m_pCurShell->m_pWorld->m_hRenderContext;
	else
		pDesc->m_hRenderContext = 0;

	VEC_COPY(pDesc->m_Pos, pCamera->m_Object.m_Pos);
	ROT_COPY(pDesc->m_Rotation, pCamera->m_Object.m_Rotation);
	pDesc->m_xFov = pCamera->m_xFov;
	pDesc->m_yFov = pCamera->m_yFov;

	if(pCamera->m_bFullScreen)
	{
		pDesc->m_Rect.left = pDesc->m_Rect.top = 0;
		pDesc->m_Rect.right = width;
		pDesc->m_Rect.bottom = height;
	}
	else
	{
		pDesc->m_Rect.left = pCamera->m_Left;
		pDesc->m_Rect.top = pCamera->m_Top;
		pDesc->m_Rect.right = pCamera->m_Right;
		pDesc->m_Rect.bottom = pCamera->m_Bottom;
	}

	pDesc->m_FarZ = g_CV_FarZ;

	VEC_COPY(pDesc->m_Unknown38, pClientMgr->m_vUnk26C);
	VEC_COPY(pDesc->m_Unknown44, pClientMgr->m_vUnk260);
	VEC_COPY(pDesc->m_GlobalLightScale, pClientMgr->m_GlobalLightScale);
	VEC_COPY(pDesc->m_GlobalLightAdd, pCamera->m_LightAdd);

	VEC_COPY(pDesc->m_GlobalModelLightAdd, g_ConsoleModelAdd);
	VEC_COPY(pDesc->m_GlobalModelDirAdd, g_ConsoleModelDirAdd);

	pDesc->m_pTicks_Render_Objects = &g_Ticks_Render_Objects;
	pDesc->m_pTicks_Render_Models = &g_Ticks_Render_Models;
	pDesc->m_pTicks_Render_Sprites = &g_Ticks_Render_Sprites;
	pDesc->m_pTicks_Render_WorldModels = &g_Ticks_Render_WorldModels;
	pDesc->m_pTicks_Render_ParticleSystems = &g_Ticks_Render_ParticleSystems;
	pDesc->m_pTicks_Render_PolyGrids = &g_Ticks_Lighting;
	pDesc->m_FrameTime = pClientMgr->m_FrameTime;

	pDesc->m_pObjectList = pObjects;
	pDesc->m_ObjectListSize = nObjects;

	pDesc->m_FrameCode = om_IncFrameCode(&pClientMgr->m_ObjectMgr);

	// Sky info.
	memcpy(&pDesc->m_SkyDef, &pClientMgr->m_SkyDef, sizeof(pDesc->m_SkyDef));

	pDesc->m_nSkyObjects = 0;
	pDesc->m_SkyObjects = skyObjects;
	for(i=0; i < MAX_SKYOBJECTS; i++)
	{
		skyObjects[pDesc->m_nSkyObjects] = cm_FindObject(pClientMgr, pClientMgr->m_SkyObjects[i]);
		if(skyObjects[pDesc->m_nSkyObjects])
			++pDesc->m_nSkyObjects;
	}

	// Model hook stuff.
	pDesc->m_ModelHookFn = pClientMgr->m_ModelHookFn;
	pDesc->m_ModelHookUser = pClientMgr->m_ModelHookUser;

	pClientMgr->m_bRendering = TRUE;

	cnt_StartCounter(&renderTicks);
	g_RenderRenderScene(&sceneDesc);
	g_Ticks_Render += cnt_EndCounter(&renderTicks);

	pClientMgr->m_bRendering = FALSE;
	pClientMgr->m_DemoMgr.IncFramesDrawn();

	return TRUE;
}


void cm_RebindTextures(CClientMgr *pClientMgr)
{
	pClientMgr->UnbindSharedTextures();
	pClientMgr->BindSharedTextures();
}


DRESULT cm_AddObjectToClientWorld(CClientMgr *pClientMgr, unsigned short objectID, InternalObjectSetup *pSetup,
	DObject **ppObject, int bMove, int bRotate)
{
	DRESULT dResult;
	DObject *pObject;

	*ppObject = DNULL;

	dResult = om_CreateObject(&pClientMgr->m_ObjectMgr, pSetup->m_pSetup, &pObject);
	if(dResult != DE_OK)
		return dResult;

	dResult = so_ExtraInit(pClientMgr, pObject, pSetup, FALSE);
	if(dResult != DE_OK)
	{
		om_DestroyObject(&pClientMgr->m_ObjectMgr, pObject);
		return dResult;
	}

	// Add it to the object map.
	pObject->m_ObjectID = objectID;
	if(pObject->m_ObjectID != (D_WORD)-1)
	{
		cm_AddToObjectMap(pClientMgr, pObject->m_ObjectID);
		pClientMgr->m_ObjectMap[pObject->m_ObjectID].m_nRecordType = RECORDTYPE_LTOBJECT;
		pClientMgr->m_ObjectMap[pObject->m_ObjectID].m_pRecordData = pObject;
	}

	if(bMove && bRotate)
		{
			cm_MoveAndRotateObject(pClientMgr, pObject, &pSetup->m_pSetup->m_Pos, &pSetup->m_pSetup->m_Rotation);
		}
	else if(bMove)
		{
		cm_MoveObject(pClientMgr, pObject, &pSetup->m_pSetup->m_Pos, TRUE);
	}
	else if(bRotate)
	{
		cm_RotateObject(pClientMgr, pObject, &pSetup->m_pSetup->m_Rotation);
	}

	if(pSetup->m_pSetup->m_Scale.x != 1.0f || pSetup->m_pSetup->m_Scale.y != 1.0f || pSetup->m_pSetup->m_Scale.z != 1.0f)
	{
		cm_ScaleObject(pClientMgr, pObject, &pSetup->m_pSetup->m_Scale);
	}

	pObject->m_Radius = om_ObjectRadius(pObject);

	if(pObject->HasWorldModel())
	{
		((WorldModelInstance*)pObject)->m_pWorldData->m_pOriginalBsp->m_pClientWorldObject = pObject;
		InitialWorldModelRotate((WorldModelInstance*)pObject);
	}

	*ppObject = pObject;
	return DE_OK;
}


DRESULT cm_RemoveObjectFromClientWorld(CClientMgr *pClientMgr, DObject *pObject)
{
	DetachObjectStanding(pObject);
	DetachObjectsStandingOn(pObject);

	if(pObject->HasWorldModel())
	{
		((WorldModelInstance*)pObject)->m_pWorldData->m_pOriginalBsp->m_pClientWorldObject = DNULL;
	}

	// Tell the client shell.
	if(pObject->m_ClientFlags & CF_NOTIFYREMOVE)
	{
		if(pClientMgr->m_pClientShell)
		{
			pClientMgr->m_pClientShell->OnObjectRemove(pClientMgr->m_pClientShell, (HLOCALOBJ)pObject);
		}
	}

	if(pObject->m_ObjectID != (D_WORD)-1)
	{
		cm_ClearObjectMapEntry(pClientMgr, pObject->m_ObjectID);
	}

	om_DestroyObject(&pClientMgr->m_ObjectMgr, pObject);
	return DE_OK;
}


void cm_RemoveObjectsInList(CClientMgr *pClientMgr, DList *pList, int bServerOnly)
{
	DLink *pCur, *pNext, *pListHead;
	DObject *pObject;

	pListHead = &pList->m_Head;
	pCur = pListHead->m_pNext;
	while(pCur != pListHead)
	{
		pNext = pCur->m_pNext;

		pObject = (DObject*)pCur->m_pData;
		if(!bServerOnly || pObject->m_ObjectID != (D_WORD)-1)
		{
			cm_RemoveObjectFromClientWorld(pClientMgr, pObject);
		}

		pCur = pNext;
	}
}


void cm_TermSpriteSurfaces(CClientMgr *pClientMgr)
{
	SurfaceSprite *pCur, *pNext;

	pCur = (SurfaceSprite*)pClientMgr->m_SurfaceSprites;
	while(pCur)
	{
		pNext = pCur->m_pNext;
		dfree(pCur);
		pCur = pNext;
	}

	pClientMgr->m_SurfaceSprites = DNULL;
}


// The leech the client puts on models it inherits from the local server (clienthack_InheritModel):
// when the server frees the model, the client objects using it go away.
DRESULT ModelInheritDestroy(Nexus *pNexus, Leech *pLeech, int msg, void *pUserData)
{
	CClientMgr *pClientMgr;
	FileIdentifier_t *pIdent;
	Model *pModel;
	DLink *pCur, *pNext, *pListHead;

	pClientMgr = g_pClientMgr;

	pIdent = (FileIdentifier_t*)pLeech->m_pUserData;
	if(pIdent)
{
			pModel = (Model*)pIdent->m_pData;
		if(pModel)
	{
		pListHead = &pClientMgr->m_ObjectMgr.m_ObjectLists[OT_MODEL].m_Head;
	pCur = pListHead->m_pNext;
	while(pCur != pListHead)
	{
		pNext = pCur->m_pNext;

				if(((ModelInstance*)pCur->m_pData)->m_AnimTracker.m_pModel == pModel)
				{
					cm_RemoveObjectFromClientWorld(pClientMgr, (DObject*)pCur->m_pData);
	}

				pCur = pNext;
			}

			pIdent->m_pData = DNULL;
		}
	}

	return DE_OK;
}

LeechDef g_ClientModelLeechDef = {ModelInheritDestroy, &g_BaseLeechDef};		// Client.exe 0x486008 (A) name


// Called while loading (empty; folded with the other empty functions, Client.exe 0x20b40).
void cm_Ping(CClientMgr *pClientMgr)
{
}


void cm_SetMasterPalette(CClientMgr *pClientMgr, char *pPaletteName)
{
	FileRef ref;
	SharedTexture *pTexture;

	if(pPaletteName)
	{
		ref.m_FileType = 0;
		ref.m_pFilename = pPaletteName;
		pTexture = cm_AddSharedTexture(pClientMgr, &ref);
		if(pTexture)
		{
			if(pClientMgr->m_pMasterPalette != pTexture && g_RenderInitted && g_RenderSetMasterPalette)
{
	pClientMgr->UnbindSharedTextures();
				if(g_RenderSetMasterPalette(pTexture))
				{
					pClientMgr->m_pMasterPalette = pTexture;
	pClientMgr->BindSharedTextures();
}
				else
				{
					dsi_ConsolePrint("Unable to set master palette");
	pClientMgr->BindSharedTextures();
}
			}
		}
		else
		{
			dsi_ConsolePrint("Can't find texture file '%s'", pPaletteName);
		}
	}
	else
{
	pClientMgr->UnbindSharedTextures();
		if(g_RenderSetMasterPalette)
			g_RenderSetMasterPalette(DNULL);
	pClientMgr->BindSharedTextures();
		pClientMgr->m_pMasterPalette = DNULL;
		dsi_ConsolePrint("Master palette cleared");
	}
}
