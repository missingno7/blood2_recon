// clientde_impl.cpp -- the client's ClientDE implementation (LTClientDE and its CommonLT / CPhysicsLT helpers,
// the ci_ function table, the client tick counters), Blood II 2.1 Client.exe.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project (lineage-mining pass + wave 4); NOT original source.
// Original file name: clientde_impl.cpp (Jupiter / AVP2 file name; Shogo Mac traceback TU). Extent: Client.exe
//   0x49c0..0xaf94 (link order client_filemgr.cpp (cf_CopyFile ends 0x49b7) < clientde_impl.cpp <
//   clientde_impl_sys.cpp); original function order (the image order; as AVP2: classes, the ci_ functions
//   defined before ci_Init, ci_Init, the rest). ci_IntersectSegment and the ctik_ tick functions (Jupiter:
//   client_ticks.cpp) are the first functions of the object, as in AVP2's clientde_impl.obj.
// Seeds: AVP2-Reconstructed src/client/clientde_impl.cpp (LT2.2 Talon, byte-matched; class layout, the ci_
//   function set/order and most bodies) and src/sound/soundmgr.cpp (the LT1 sound ci_ bodies: AVP2's CSoundMgr
//   ILTSoundMgr methods); Jupiter runtime/client/src/clientde_impl.cpp and client_ticks.cpp (names).
// Names: Shogo Mac (PEF) / Linux (ELF) symbols: LTClientDE, ClientCommonLT : SharedCommonLT, Eng_CPhysicsLT,
//   CreateLTClientDE, ps_AddParticle, _RecurseAndFindContainers, ci_Term, cf_OpenFile, cm_Render,
//   w_GetInfoString, LoadSprite, spr_InitTracker, pg_Init, ps_SetTexture/AddParticles/OptimizeParticles,
//   trk_*, cm_UpdateModelDims, CSoundMgr::GetLastListenerPosition; the ClientDE / CommonLT / PhysicsLT
//   members: the released AppHeaders; RETURN_ERROR names: the strings in the image (the original's copy-paste
//   names are kept, e.g. SPhysicsLT::SetObjectDims, ClientDE::OpenFile in ClientCommonLT::GetPointShade).
// Back-evolution: LT1 types (DBOOL/DDWORD/char*), SMusicMgr from the LT1 driver interface (musicmgr.h,
//   recovered from ima.dll), GetMusicMgr() of ClientMgr.cpp; LT1 C function table + C++ LTClientDE; BSP
//   (FastNode) walks instead of the world tree; one skin per object; Smacker video glue.
// Ours: comments, the CI* world views, the g_Render member globals' names, g_Ticks_Lighting.

#define __CLIENTDE_IMPL_CPP__		// OURS: TU-context guard (netmgr_lt1.h CNetMgr / clientmgr_lt1.h CClientMgr members only this TU calls)
#include "clientmgr_lt1.h"
#include "musicmgr.h"
#include "soundmgr.h"
#include "quat_lt1.h"
#include "cpp_client_de.h"
#include "concommand.h"
#include "stringmgr.h"
#include "physics_lt.h"
#include "moveobject.h"
#include "struct_bank.h"
#include "de_objects_lt1.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>

class CMusicMgr : public SMusicMgr {};      // GetMusicMgr() (ClientMgr.cpp) returns the embedded driver struct

#define MUSIC_IMMEDIATE		0


extern ConsoleState g_ClientConsoleState;    // Client.exe 0x8fff8 (J,A) name
FileEntry*	cf_GetFileList(ClientFileMgr_t *pMgr, char *pDirName);	// Client.exe 0x4620 (A,S) name
BOOL	vid_StartVideo(char *pFilename, DDWORD flags);		// Client.exe 0x1d5f0 (name ours; Smacker glue)
void	vid_StopVideo();									// Client.exe 0x1d910 (name ours)
BOOL	vid_IsVideoPlaying();								// Client.exe 0x1d960 (name ours)
void	vid_UpdateVideo();									// Client.exe 0x1d970 (name ours)
DRESULT	cm_AddSurfaceEffect(CClientMgr *pClientMgr, SurfaceEffectDesc *pDesc);	// Client.exe 0x1d20 (A) name (C_Util.cpp)
void	con_PrintString(DDWORD color, int filterLevel, char *pMsg);		// Client.exe 0x16bb0 (A) name
void	c_CommandHandler(char *pCommand);								// Client.exe 0x17c90 (A) name
#define CONRGB(r, g, b)		(((r)<<16) | ((g)<<8) | (b))		// (A) form; value 0xffffff verified
#define MAX_CLIENT_COMMANDS	255								// (A) name; value verified (cmp 0xff)
DRESULT	cm_MoveObject(CClientMgr *pClientMgr, DObject *pObj, DVector *pNewPos, DBOOL bForce);	// Client.exe 0x26b0 (A,S) name
DRESULT	cm_RotateObject(CClientMgr *pClientMgr, DObject *pObj, DRotation *pNewRot);			// Client.exe 0x2860 (A,S) name
DRESULT	cm_MoveAndRotateObject(CClientMgr *pClientMgr, DObject *pObj, DVector *pNewPos, DRotation *pNewRot);	// Client.exe 0x28c0 (A) name
DRESULT	cm_RelocateObject(CClientMgr *pClientMgr, DObject *pObj);			// Client.exe 0x25d0 (A,S) name
int		cp_Parse(char *pCommand, char **pNewCommandPos, char *argBuffer, char **argPointers, int *nArgs);	// Client.exe 0x15b40 [STRICT conparse.cpp]
void	cis_Init(ClientDE *pClientDE);			// Client.exe 0xb7e0 (clientde_impl_sys)
void	cis_Term();								// Client.exe 0xdab0 (clientde_impl_sys)

// Slot functions (types of the released client_de.h ClientDE members).
DRESULT	ci_StartGame(StartGameRequest *pRequest);
DRESULT	ci_GetGameMode(int *mode);
DRESULT	ci_GetLocalClientID(DDWORD *pID);
DBOOL	ci_IsConnected();
void		ci_Disconnect();
void		ci_Shutdown();
void		ci_ShutdownWithMessage(char *pMsg, ...);
DRESULT	ci_FlipScreen(DDWORD flags);
DRESULT	ci_ClearScreen(DRect *pClearRect, DDWORD flags);
DRESULT	ci_Start3D();
DRESULT	ci_RenderCamera(HLOCALOBJ hCamera);
DRESULT	ci_RenderObjects(HLOCALOBJ hCamera, HLOCALOBJ *pObjects, int nObjects);
DRESULT	ci_StartOptimized2D();
DRESULT	ci_EndOptimized2D();
DRESULT	ci_End3D();
RMode* dsi_GetRenderModes();
void	dsi_RelinquishRenderModes(RMode *pModes);
DRESULT	dsi_SetRenderMode(RMode *pMode);
DRESULT	dsi_GetRenderMode(RMode *pMode);
DRESULT	dsi_ShutdownRender(DDWORD flags);
FileEntry*	ci_GetFileList(char *pDirName);
void	ic_FreeFileList(FileEntry *pHead);
DRESULT	ci_GetWorldInfoString(char *pFilename, char *pInfoString, DDWORD maxLen, DDWORD *pActualLen);
DRESULT	ci_ReadConfigFile(char *pFilename);
DRESULT	ci_WriteConfigFile(char *pFilename);
void	ci_GetAxisOffsets(DFLOAT *offsets);
void		ci_PlayJoystickEffect(char *pEffectName, float x, float y);
DBOOL	ci_InitMusic(char *szMusicDLL);
DBOOL	ci_SetMusicDirectory(char *szMusicDirectory);
DBOOL	ci_InitInstruments(char *szDLSFile, char *szStyleFile);
DBOOL	ci_LoadSong(char *szSong);
void		ci_DestroyAllSongs();
DBOOL	ci_PlayBreak(char *szSong, DDWORD dwBoundaryFlags);
void	ci_StopMusic(DDWORD dwBoundaryFlags);
DBOOL	ci_PauseMusic();
DBOOL	ci_ResumeMusic();
DBOOL	ci_AddSongToPlayList(char *szPlayList, char *szSong);
void		ci_DeletePlayList(char *szPlayList);
DBOOL	ci_PlayList(char *szPlayList, char *szTransition, DBOOL bLoop, DDWORD dwBoundaryFlags);
DBOOL	ci_PlayMotif(char *szMotif, DBOOL bLoop);
void		ci_StopMotif(char *szMotif);
short		ci_GetMusicVolume();
void		ci_SetMusicVolume(short wVolume);
DRESULT	ci_InitSound(InitSoundInfo *pSoundInfo);
DRESULT	ci_GetSound3DProviderLists(Sound3DProvider *&pSound3DProviderList, DBOOL bVerify);
void		ci_ReleaseSound3DProviderList(Sound3DProvider *pSound3DProviderList);
unsigned short	ci_GetSoundVolume();
void		ci_SetSoundVolume(unsigned short nVolume);
DRESULT	ci_SetReverbProperties(ReverbProperties *pReverbProperties);
DRESULT	ci_GetReverbProperties(ReverbProperties *pReverbProperties);
DRESULT	ci_PlaySound(PlaySoundInfo *pPlaySoundInfo);
DRESULT	ci_SetSoundPosition(HSOUNDDE hSound, DVector *pPos);
DRESULT	ci_GetSoundPosition(HSOUNDDE hSound, DVector *pPos);
void		ci_PauseSounds();
void		ci_ResumeSounds();
DRESULT	ci_GetSoundDuration(HSOUNDDE hSound, DFLOAT *fDuration);
DBOOL	ci_IsDone(HSOUNDDE pSoundHandle);
void	ci_KillSound(HSOUNDDE pSoundHandle);
void	ci_SetListener(DBOOL bListenerInClient, DVector *pPos, DRotation *pRot);
DRESULT	ci_StartVideo(char *pFilename, DDWORD flags);
DRESULT	ci_StopVideo();
DRESULT	ci_UpdateVideo();
DRESULT	ci_IsVideoPlaying();
HSTRING	ci_FormatString(int messageCode, ...);
HSTRING	ci_CopyString(HSTRING hString);
HSTRING	ci_CreateString(char *pString);
void		ic_FreeString(HSTRING hString);
DBOOL	ci_CompareStrings(HSTRING hString1, HSTRING hString2);
DBOOL	ci_CompareStringsUpper(HSTRING hString1, HSTRING hString2);
char*	ci_GetStringData(HSTRING hString);
DBOOL	ci_IntersectSegment(ClientIntersectQuery *pQuery, ClientIntersectInfo *pInfo);
DBOOL	ci_CastRay(ClientIntersectQuery *pQuery, ClientIntersectInfo *pInfo);
DRESULT	ci_FindObjectsInSphere(DVector *pCenter, float radius, HLOCALOBJ *inObjects, DDWORD nInObjects, DDWORD *nOutObjects, DDWORD *nFound);
DRESULT	ci_RegisterConsoleProgram(char *pName, ConsoleProgramFn fn);
DRESULT	ci_UnregisterConsoleProgram(char *pName);
HCONSOLEVAR	ci_GetConsoleVar(char *pName);
float	ci_GetVarValueFloat(HCONSOLEVAR hVar);
char*	ci_GetVarValueString(HCONSOLEVAR hVar);
void	ic_StartCounter(struct DCounter_t *pCounter);
DDWORD	ic_EndCounter(struct DCounter_t *pCounter);
DRESULT	ci_SetGlobalPanTexture(DDWORD index, char *pFilename);
DRESULT	ci_SetGlobalPanInfo(DDWORD index, float xOffset, float zOffset, float xScale, float zScale);
DRESULT	ci_AddSurfaceEffect(SurfaceEffectDesc *pDesc);
void	ci_SetInputState(DBOOL bOn);
DRESULT	ci_ClearInput();
DeviceBinding*	ci_GetDeviceBindings(DDWORD nDevice);
void	ci_FreeDeviceBindings(DeviceBinding* pBindings);
DRESULT	ci_StartDeviceTrack(DDWORD nDevices, DDWORD nBufferSize);
DRESULT	ci_TrackDevice(DeviceInput* pInputArray, DDWORD* pnInOut);
DRESULT	ci_EndDeviceTrack();
DeviceObject*	ci_GetDeviceObjects(DDWORD nDeviceFlags);
void	ci_FreeDeviceObjects(DeviceObject* pList);
DRESULT	ci_GetDeviceName(DDWORD nDeviceType, char* pStrBuffer, DDWORD nBufferSize);
DRESULT	ci_IsDeviceEnabled(char* strDeviceName, DBOOL* pIsEnabled);
DRESULT	ci_EnableDevice(char* strDeviceName);
float	ci_GetTime();
float	ci_GetFrameTime();
float		ci_GetGameTime();
float		ci_GetGameFrameTime();
void	ci_CPrint(char *pMsg, ...);
void	DebugOut(char *pMsg, ...);			// (S) Shogo name, as serverde_impl.cpp (one function for both tables)
DBOOL	ci_IsCommandOn(int commandNum);
void		ci_RunConsoleString(char *pString);
LPCLIENTSHELLDE	ci_GetClientShell();
HLOCALOBJ	ci_GetClientObject();
void	ic_EulerRotateX(DRotation *pRotation, float amount);
void	ic_EulerRotateY(DRotation *pRotation, float amount);
void	ic_EulerRotateZ(DRotation *pRotation, float amount);
void	ic_RotateAroundAxis(DRotation *pRotation, DVector *pAxis, float amount);
void	ic_AlignRotation(DRotation *pRotation, DVector *pVector, DVector *pUp);
DRESULT	ic_InterpolateRotation(DRotation *pDest, DRotation *pRot1, DRotation *pRot2, float t);
void	ci_GetGlobalLightScale(DVector *pScale);
void	ci_SetGlobalLightScale(DVector *pScale);
void	ci_OffsetGlobalLightScale(DVector *pOffset);
HLOCALOBJ	ci_CreateObject(ObjectCreateStruct *pStruct);
DRESULT	ci_DeleteObject(HLOCALOBJ hObj);
DRESULT	ci_GetAttachments(HLOCALOBJ hObj, HLOCALOBJ *inList, DDWORD inListSize, DDWORD *outListSize, DDWORD *outNumAttachments);
DRESULT	ci_GetObjectScale(HLOCALOBJ hObj, DVector *pScale);
DRESULT	ci_SetObjectScale(HLOCALOBJ hObj, DVector *pScale);
void	ci_GetObjectPos(HLOCALOBJ hObj, DVector *pPos);
void	ci_SetObjectPos(HLOCALOBJ hObj, DVector *pPos);
void	ci_GetObjectRotation(HLOCALOBJ hObj, DRotation *pRotation);
void	ci_SetObjectRotation(HLOCALOBJ hObj, DRotation *pRotation);
void	ci_SetObjectPosAndRotation(HLOCALOBJ hObj, DVector *pPos, DRotation *pRotation);
void		ci_GetObjectColor(HLOCALOBJ hObject, float *r, float *g, float *b, float *a);
void		ci_SetObjectColor(HLOCALOBJ hObject, float r, float g, float b, float a);
DDWORD	ci_GetObjectFlags(HLOCALOBJ hObj);
void	ci_SetObjectFlags(HLOCALOBJ hObj, DDWORD flags);
DRESULT	ci_GetObjectUserFlags(HLOCALOBJ hObj, DDWORD *pFlags);
DRESULT	ci_SetObjectUserFlags(HLOCALOBJ hObj, DDWORD flags);
DDWORD	ci_GetObjectClientFlags(HLOCALOBJ hObj);
void	ci_SetObjectClientFlags(HLOCALOBJ hObj, DDWORD flags);
void*		ci_GetObjectUserData(HLOCALOBJ hObj);
void		ci_SetObjectUserData(HLOCALOBJ hObj, void *pData);
DDWORD	ci_GetObjectType(HLOCALOBJ hObj);
DRESULT	ci_Get3DCameraPt(HLOCALOBJ hCamera, int sx, int sy, DVector *pOut);
void		ci_GetCameraFOV(HLOCALOBJ hObj, float *pX, float *pY);
void		ci_SetCameraFOV(HLOCALOBJ hObj, float fovX, float fovY);
void	ci_GetCameraRect(HLOCALOBJ hObj, DBOOL *bFullscreen, int *left, int *top, int *right, int *bottom);
void	ci_SetCameraRect(HLOCALOBJ hObj, DBOOL bFullscreen, int left, int top, int right, int bottom);
DBOOL	ci_GetCameraLightAdd(HLOCALOBJ hCamera, DVector *pAdd);
DBOOL	ci_SetCameraLightAdd(HLOCALOBJ hCamera, DVector *pAdd);
DRESULT	ci_SetupParticleSystem(HLOCALOBJ hObj, char *pTextureName, float gravityAccel, DDWORD flags, float particleRadius);
DRESULT	ci_SetSoftwarePSColor(HLOCALOBJ hObj, float r, float g, float b);
void	ci_AddParticles(HLOCALOBJ hObj, DDWORD nParticles, DVector *pMinOffset, DVector *pMaxOffset, DVector *pMinVelocity, DVector *pMaxVelocity, DVector *pMinColor, DVector *pMaxColor, float minLifetime, float maxLifetime);
DBOOL	ci_GetParticles(HLOCALOBJ hObj, DEParticle **pHead, DEParticle **pTail);
void	ci_GetParticlePos(HLOCALOBJ hSystem, DEParticle *pParticle, DVector *pPos);
void	ci_SetParticlePos(HLOCALOBJ hSystem, DEParticle *pParticle, DVector *pPos);
void	ci_RemoveParticle(HLOCALOBJ hSystem, DEParticle *pParticle);
DRESULT	ci_OptimizeParticles(HLOCALOBJ hSystem);
HDELINE	linesystem_GetNextLine(HLOCALOBJ hObj, HDELINE hPrev);
void	linesystem_GetLineInfo(HDELINE hLine, DELine *pLine);
void	linesystem_SetLineInfo(HDELINE hLine, DELine *pLine);
HDELINE	linesystem_AddLine(HLOCALOBJ hObj, DELine *pLine);
void	linesystem_RemoveLine(HLOCALOBJ hObj, HDELINE hLine);
DBOOL	ci_SetupPolyGrid(HLOCALOBJ hObj, DDWORD width, DDWORD height, DBOOL bHalfTrianges);
DRESULT	ci_SetPolyGridEnvMap(HLOCALOBJ hObj, char *pFilename);
DRESULT	ci_SetPolyGridTexture(HLOCALOBJ hObj, char *pFilename);
DRESULT	ci_GetPolyGridTextureInfo(HLOCALOBJ hObj, float *xPan, float *yPan, float *xScale, float *yScale);
DRESULT	ci_SetPolyGridTextureInfo(HLOCALOBJ hObj, float xPan, float yPan, float xScale, float yScale);
DRESULT	ci_GetPolyGridInfo(HLOCALOBJ hObj, char **pBytes, DDWORD *pWidth, DDWORD *pHeight, PGColor **pColorTable);
DRESULT	ci_FitPolyGrid(HLOCALOBJ hObj, DVector *pMin, DVector *pMax, DVector *pPos, DVector *pScale);
void		ci_GetLightColor(HLOCALOBJ hObj, float *r, float *g, float *b);
void		ci_SetLightColor(HLOCALOBJ hObj, float r, float g, float b);
float		ci_GetLightRadius(HLOCALOBJ hObj);
void		ci_SetLightRadius(HLOCALOBJ hObj, float radius);
DBOOL	ci_GetContainerCode(HLOCALOBJ hObj, D_WORD *pCode);
DDWORD	ci_GetPointContainers(DVector *pPoint, HLOCALOBJ *pList, DDWORD maxListSize);
DRESULT	ci_ClipSprite(HLOCALOBJ hObj, HPOLY hPoly);
DRESULT	ic_GetNextModelNode(HLOCALOBJ hObject, HMODELNODE hNode, HMODELNODE *pNext);
DRESULT	ic_GetModelNodeName(HLOCALOBJ hObject, HMODELNODE hNode, char *pName, DDWORD maxLen);
DRESULT	ic_GetModelNodeHideStatus(HOBJECT hObj, char *pNodeName, DBOOL *bHidden);
DRESULT	ic_SetModelNodeHideStatus(HOBJECT hObj, char *pNodeName, DBOOL bHidden);
DBOOL	ic_GetModelNodeTransform(HOBJECT hObj, char *pNodeName, DVector *pPos, DRotation *pRot);
DDWORD	ci_GetModelAnimation(HLOCALOBJ hObj);
void	ci_SetModelAnimation(HLOCALOBJ hObj, DDWORD iAnim);
HMODELANIM	ic_GetAnimIndex(HOBJECT hObj, char *pAnimName);
DRESULT	ci_ResetModelAnimation(HLOCALOBJ hObj);
DDWORD	ci_GetModelPlaybackState(HLOCALOBJ hObj);
DBOOL	ci_GetModelLooping(HLOCALOBJ hObj);
void	ci_SetModelLooping(HLOCALOBJ hObj, DBOOL bLoop);
int			ci_Parse(char *pCommand, char **pNewCommandPos, char *argBuffer, char **argPointers, int *nArgs);
DBOOL	ci_GetSurfaceBounds(SurfaceData *pSurface, DVector *pMin, DVector *pMax);
DRESULT	ci_SetPolyHideStatus(HPOLY hPoly, DBOOL bHide);
DRESULT	ci_GetPolyIndex(HPOLY hPoly, DDWORD *pIndex);
DRESULT	ci_GetPolyTextureFlags(HPOLY hPoly, DDWORD *pFlags);
DRESULT	ci_SetModelHook(ModelHookFn fn, void *pUser);
DRESULT	ci_InitNetworking(char *pDriver, DDWORD dwFlags);
DRESULT	ci_GetServiceList(NetService* &pListHead);
DRESULT	ci_FreeServiceList(NetService *pListHead);
DRESULT	ci_SelectService(HNETSERVICE hNetService);
DRESULT	ci_GetSessionList(NetSession* &pListHead, char *pInfo);
DRESULT	ci_FreeSessionList(NetSession *pListHead);
DRESULT	ci_GetLobbyLaunchInfo(char* sDriver, void** ppLobbyLaunchData);
DRESULT	ci_IsLobbyLaunched(char* sDriver);
DRESULT	ci_GetTcpIpAddress(char* sAddress, DDWORD dwBufferSize);


// ------------------------------------------------------------------------ //
// The first functions of the object (Client.exe 0x49c0..0x4c3c): ci_IntersectSegment and the client tick
// counters (Jupiter keeps the counters in client_ticks.cpp; in 2.1 they sit between ci_IntersectSegment and
// CreateLTClientDE, so this TU -- as in AVP2, whose clientde_impl.cpp starts with ci_IntersectSegment and
// the tick counter global).
// ------------------------------------------------------------------------ //

BOOL		i_IntersectSegment(ClientIntersectQuery *pQuery, ClientIntersectInfo *pInfo,
				struct WorldBsp_t *pWorldBsp, int bServer);		// FullIntersectLine.cpp, Client.exe 0x240fc (S: int bServer; returns int)

DBOOL ci_IntersectSegment(ClientIntersectQuery *pQuery, ClientIntersectInfo *pInfo)
{
	if(g_pClientMgr && g_pClientMgr->m_pCurShell && g_pClientMgr->m_pCurShell->m_pWorld &&
		g_pClientMgr->m_pCurShell->m_pWorld->m_pWorldBsp)
	{
		return i_IntersectSegment(pQuery, pInfo, g_pClientMgr->m_pCurShell->m_pWorld->m_pWorldBsp, DFALSE);
	}

	return DFALSE;
}


// The client tick counters (Jupiter client_ticks.cpp names; OURS: g_Ticks_Lighting).
DDWORD	g_Ticks_Total;
DDWORD	g_Ticks_ServerUpdate;
DDWORD	g_Ticks_ClientShell;
DDWORD	g_Ticks_NetUpdate;
DDWORD	g_Ticks_Render;
DDWORD	g_Ticks_Render_Objects;
DDWORD	g_Ticks_Render_ParticleSystems;
DDWORD	g_Ticks_Render_Sprites;
DDWORD	g_Ticks_Render_WorldModels;
DDWORD	g_Ticks_Render_Models;
DDWORD	g_Ticks_Lighting;
DDWORD	g_Ticks_Sound;

extern int		g_ShowTickCounts;		// Client.exe 0x902c0 (J) name (console variable)
extern DDWORD	g_Ticks_MoveObject;		// MoveObject.cpp (A)
extern DDWORD	g_nMoveObjectCalls;		// MoveObject.cpp (A)
extern DDWORD	g_IntersectTicks;		// (A) names, as ServerMgr.cpp
extern DDWORD	g_nIntersectCalls;
extern float g_IntersectLineLen;
void		con_WhitePrintf(char *pMsg, ...);	// Client.exe 0x16d00 (S)
DDWORD		cnt_NumTicksPerSecond();			// Client.exe 0x17cb0 (J) name (counter.cpp: QueryPerformanceFrequency)

void ctik_ResetCounters()
{
	g_Ticks_Total = 0;
	g_Ticks_ServerUpdate = 0UL;
	g_Ticks_ClientShell = 0;
	g_Ticks_NetUpdate = 0;
	g_Ticks_Render = 0;
	g_Ticks_Render_Objects = 0UL;
	g_Ticks_Render_ParticleSystems = 0UL;
	g_Ticks_Render_Sprites = 0UL;
	g_Ticks_Render_WorldModels = 0UL;
	g_Ticks_Render_Models = 0UL;
	g_Ticks_Lighting = 0;
	g_Ticks_Sound = 0;
}

#define TICK_PERCENT(ticks)		((ticks) * 100 / g_Ticks_Total)		// OURS: macro name

void ctik_ShowTickStatus()
{
	if(g_ShowTickCounts <= 0)
		return;

	con_WhitePrintf("--------- Tick Counts (percent / ticks) (%lu ticks per second) ----------", cnt_NumTicksPerSecond());
	con_WhitePrintf("- Render: (%d%% / %lu)  Net: (%d%% / %lu)",
		TICK_PERCENT(g_Ticks_Render), g_Ticks_Render, TICK_PERCENT(g_Ticks_NetUpdate), g_Ticks_NetUpdate);
	con_WhitePrintf("- Client Shell: (%d%% / %lu)  Server: (%d%% / %lu)",
		TICK_PERCENT(g_Ticks_ClientShell), g_Ticks_ClientShell, TICK_PERCENT(g_Ticks_ServerUpdate), g_Ticks_ServerUpdate);
	con_WhitePrintf("- Sound: %d%%, %lu ticks  Object Render: (%d%% / %lu)",
		TICK_PERCENT(g_Ticks_Sound), g_Ticks_Sound, TICK_PERCENT(g_Ticks_Render_Objects), g_Ticks_Render_Objects);

	if(g_ShowTickCounts > 2)
	{
		con_WhitePrintf("- Model Render: (%d%% / %lu)  Sprite Render: (%d%% / %lu)",
			TICK_PERCENT(g_Ticks_Render_Models), g_Ticks_Render_Models, TICK_PERCENT(g_Ticks_Render_Sprites), g_Ticks_Render_Sprites);
		con_WhitePrintf("- Particle Render: (%d%% / %lu)  WorldModel Render: (%d%% / %lu)",
			TICK_PERCENT(g_Ticks_Render_ParticleSystems), g_Ticks_Render_ParticleSystems,
			TICK_PERCENT(g_Ticks_Render_WorldModels), g_Ticks_Render_WorldModels);
	}

	if(g_ShowTickCounts > 3)
	{
		con_WhitePrintf("- Lighting: (%d%% / %lu)", TICK_PERCENT(g_Ticks_Lighting), g_Ticks_Lighting);
	}

	if(g_ShowTickCounts > 4)
{
		con_WhitePrintf("- MoveObject: (%d%% / %lu) (%d calls)",
			TICK_PERCENT(g_Ticks_MoveObject), g_Ticks_MoveObject, g_nMoveObjectCalls);
		con_WhitePrintf("- Intersect: ticks=%d, calls=%d, avg. length=%.2f",
			g_IntersectTicks, g_nIntersectCalls, g_IntersectLineLen / (float)g_nIntersectCalls);
	}

		con_WhitePrintf(g_EmptyString);
	}


// ------------------------------------------------------------------------ //
// The interface objects (Client.exe 0x4c40..0x6e00): LTClientDE (the ClientDE object the client shell
// gets), its CommonLT / CPhysicsLT helpers, created by CreateLTClientDE. Class names: Shogo Mac / Linux
// symbols (LTClientDE, ClientCommonLT : SharedCommonLT, Eng_CPhysicsLT); members: the released AppHeaders
// (client_de.h, common_de.h, physics_lt.h); RETURN_ERROR names: the strings in the image (original
// copy-paste names kept: SPhysicsLT::SetObjectDims, ClientDE::OpenFile in GetPointShade,
// CPhysicsLT::MovePushObjects in RotatePushObjects, ClientDE::GetServiceList in FreeServiceList).
// ------------------------------------------------------------------------ //

void ci_Init(ClientDE *pClientDE);

#define CHECK_PARAMS(condition, fnName) \
	if(!(condition)) \
	{ RETURN_ERROR(2, fnName, DE_INVALIDPARAMS); }

#define CMSG_MESSAGE	41		// LT1 client->server message packet ID (S_Net.cpp: Talon + 30)
#define FILE_ANYFILE	0		// (A) name
#define FILE_CLIENTFILE	1		// (A) name

// OURS: views of the world structures (layouts [STRICT] from this TU's code; serverde_impl.cpp has the
// same shapes under its own names).
struct DRGBColor
{
	DBYTE		b, g, r, a;
};

typedef struct LightTable_t
{
	DRGBColor	*m_pData;			// +0x00
	DDWORD		m_Unk_04;
	DDWORD		m_Dims[3];			// +0x08
	int			m_DimsMinus1[3];	// +0x14
	DDWORD		m_XSizeTimesYSize;	// +0x20
	DVector		m_BlockSize;		// +0x24
	DVector		m_InvBlockSize;		// +0x30
	DVector		m_LookupStart;		// +0x3c
} LightTable;

struct Surface						// (A) name: the internal surface behind SurfaceData
{
	BYTE		m_Unk_00[0x50];
	DDWORD		m_Flags;			// +0x50 SURF_ [ci_SetPolyHideStatus]
	D_WORD		m_TextureFlags;		// +0x54 [GetPolyTextureFlags]
	D_WORD		m_Unk_56;
	D_WORD		m_iFirstPoly;		// +0x58 [ci_GetSurfaceBounds]
};
#define SURF_INVISIBLE		(1<<2)

struct SPolyVertex					// (A) name, 0x18 bytes
{
	DVector		*m_Vec;				// +0x00
	BYTE		m_Unk_04[0x18 - 4];
};

struct WorldPoly					// (A) name
{
	BYTE		m_Unk_00[0x10];
	Surface		*m_pSurface;		// +0x10
	BYTE		m_Unk_14[0x38 - 0x14];
	D_WORD		m_iNextSurfacePoly;	// +0x38
	BYTE		m_Unk_3A[0x40 - 0x3a];
	D_WORD		m_nVertices;		// +0x40
	BYTE		m_Unk_42[2];
	SPolyVertex	m_Vertices[1];		// +0x44
};

struct WorldPolyRef					// OURS: the BSP's 0x34-byte poly records (HPOLY index)
{
	DDWORD		m_Unk_00;
	WorldPoly	*m_pPoly;			// +0x04
	BYTE		m_Unk_08[0x34 - 8];
};

// The BSP nodes (as serverde_impl.cpp / s_client.cpp).
struct Node_t
{
	DDWORD		m_Flags;			// +0x00 (bit 0/1: in/out leaf)
	DDWORD		m_Unk_04;
	DPlane		*m_pPlane;			// +0x08
	BYTE		m_Unk_0C[0x24 - 0xc];
	float		m_Radius;			// +0x24 (the root node's bounding radius)
};
struct FastNode_t
{
	DLink		m_Objects;			// +0x00 objects in this node (m_pData = DObject)
	Node_t		*m_pNode;			// +0x0c
	FastNode_t	*m_Sides[2];		// +0x10 back, front
};

struct CIWorldBsp
{
	BYTE		m_Unk_00[0x10];
	WorldPolyRef *m_PolyRefs;		// +0x10
	DDWORD		m_nPolyRefs;		// +0x14
	BYTE		m_Unk_18[0x44 - 0x18];
	Node_t		*m_RootNode;		// +0x44
	FastNode_t	*m_FastRoot;		// +0x48
	WorldPoly	**m_Polies;			// +0x4c
	DDWORD		m_nPolies;			// +0x50
};

struct CIWorldData
{
	CIWorldBsp	*m_pOriginalBsp;	// +0x00
	CIWorldBsp	*m_pWorldBsp;		// +0x04 (transformed)
};

struct CIMainWorld
{
	DDWORD		m_Unk_00;
	CIWorldBsp	*m_pWorldBsp;		// +0x04
	BYTE		m_Unk_08[0x2c - 8];
	LightTable	m_LightTable;		// +0x2c
	BYTE		m_Unk_74[0xa0 - 0x74];
	CIWorldData	**m_WorldModels;	// +0xa0
	DDWORD		m_nWorldModels;		// +0xa4
};
#define CIWORLD(pWorld)	((CIMainWorld*)(pWorld))

// What the client keeps for an LMessage (LMessageImpl::m_Unknown0C, packet.h; as serverde_impl.cpp).
struct LMessageInfo
{
	DDWORD		m_MsgType;			// +0x0c
	DDWORD		m_Unk_10[3];
	DDWORD		m_MsgID;			// +0x1c
};
#define MSGINFO(pMsg)	((LMessageInfo*)((LMessageImpl*)(pMsg))->m_Unknown0C)

typedef struct FileRef_t			// (S) name
{
	int			m_FileType;			// +0x00
	char		*m_pFilename;		// +0x04
	D_WORD		m_FileID;			// +0x08 (A; sizeof 12 [LTClientDE::OpenFile frame])
} FileRef;

int			ci_IsPointInsideBSP(Node_t *pRoot, DVector *pPoint);		// Client.exe 0x28980 (S)
BOOL		CalcMotion(MotionInfo *pInfo);								// 0x38c20 (S)
void		RotateWorldModel(MoveState *pState, DRotation *pRot);		// 0x3d570 (S)
DStream*	cf_OpenFile(ClientFileMgr_t *pMgr, FileRef *pRef);			// 0x48b0 (S)
DObject*	r_ProcessAttachment(DObject *pObj, Attachment *pAttachment);	// 0x44450 (S)

#define MO_GOTHRUWORLD		(1<<4)		// (A) name


// Eng_CPhysicsLT (vtable Client.exe 0x7f3c0, 12 bytes).
class Eng_CPhysicsLT : public CPhysicsLT
{
public:
					Eng_CPhysicsLT(CClientMgr *pClientMgr)
	{
		m_pClientMgr = pClientMgr;
		m_ClientServerType = ClientType;
	}

	virtual DRESULT	SetVelocity(HOBJECT hObj, DVector *pVel);
	virtual DRESULT	SetAcceleration(HOBJECT hObj, DVector *pAccel);
	virtual DRESULT	MoveObject(HOBJECT hObj, DVector *pPos, DDWORD flags);
	virtual DRESULT	UpdateMovement(MoveInfo *pInfo);
	virtual DRESULT	SetObjectDims(HOBJECT hObj, DVector *pNewDims, DDWORD flags);
	virtual DRESULT	GetWorldObject(HOBJECT *hObj);
	virtual DRESULT	GetGlobalForce(DVector &vec);
	virtual DRESULT	SetGlobalForce(DVector &vec);
	virtual DRESULT	MovePushObjects(HOBJECT hToMove, DVector &newPos,
		HOBJECT *hPushObjects, DDWORD nPushObjects);
	virtual DRESULT	RotatePushObjects(HOBJECT hToMove, DRotation &newRot,
		HOBJECT *hPushObjects, DDWORD nPushObjects);

	CClientMgr		*m_pClientMgr;		// +0x08
};


// The shared CommonLT implementation (Parse .. CreateMessage: Client.exe 0x27d80..0x2809f, another TU).
class SharedCommonLT : public CommonLT
{
public:
	virtual DRESULT	Parse(ConParse *pParse);
	virtual DRESULT	GetObjectType(HOBJECT hObj, DDWORD *type);
	virtual DRESULT	GetModelAnimUserDims(HOBJECT hObject, DVector *pDims, HMODELANIM hAnim);
	virtual DRESULT	GetRotationVectors(DRotation &rot, DVector &up, DVector &right, DVector &forward);
	virtual DRESULT	SetupEuler(DRotation &rot, float pitch, float yaw, float roll);
	virtual DRESULT	CreateMessage(LMessage* &pMsg);
};

// ClientCommonLT (vtable Client.exe 0x7f410, 8 bytes).
class ClientCommonLT : public SharedCommonLT
{
public:
					ClientCommonLT(CClientMgr *pClientMgr)	{m_pClientMgr = pClientMgr;}

	virtual DRESULT	GetPolyTextureFlags(HPOLY hPoly, DDWORD *pFlags);
	virtual DRESULT	GetPointStatus(DVector *pPoint);
	virtual DRESULT	GetPointShade(DVector *pPoint, DVector *pColor);

	CClientMgr		*m_pClientMgr;		// +0x04
};


// LTClientDE (vtable Client.exe 0x7f438, 0x3b0 bytes).
class LTClientDE : public ClientDE
{
public:
	// Inline (Client.exe expands it into CreateLTClientDE).
	static ClientDE*		CreateLTClientDE(CClientMgr *pClientMgr)
	{
		LTClientDE *pRet;

		pRet = new LTClientDE;
		ci_Init(pRet);
		pRet->m_pClientMgr = pClientMgr;
		pRet->m_pCommonLT = new ClientCommonLT(pClientMgr);
		pRet->m_pPhysicsLT = new Eng_CPhysicsLT(pClientMgr);
		return pRet;
	}

	virtual					~LTClientDE()
{
		delete m_pCommonLT;
		delete m_pPhysicsLT;
	}

	virtual HMESSAGEWRITE	StartHMessageWrite();

	virtual DRESULT			OpenFile(char *pFilename, DStream **pStream);
	virtual DEParticle*		AddParticle(HLOCALOBJ hObj, DVector *pPos, DVector *pVelocity, DVector *pColor, float lifeTime);
	virtual DRESULT			StartQuery(char *pInfo);
	virtual DRESULT			UpdateQuery();
	virtual DRESULT			GetQueryResults(NetSession* &pListHead);
	virtual DRESULT			EndQuery();
	virtual DRESULT			GetSConValueFloat(char *pName, float &val);
	virtual DRESULT			GetSConValueString(char *pName, char *valBuf, DDWORD bufLen);
	virtual float		GetServerConVarValueFloat(char *pName);
	virtual char*		GetServerConVarValueString(char *pName);
	virtual DRESULT			SendToServer(LMessage &msg, DBYTE msgID, DDWORD flags);
	virtual DRESULT			ProcessAttachments(HOBJECT hObj);
	virtual DRESULT			GetSpriteControl(HLOCALOBJ hObj, SpriteControl* &pControl);
	virtual DRESULT			GetPointStatus(DVector *pPoint);
	virtual DRESULT			GetPointShade(DVector *pPoint, DVector *pColor);
	virtual DRESULT			GetRotationVectors(DRotation *pRotation, DVector *pUp, DVector *pRight, DVector *pForward);
	virtual DRESULT			SetupEuler(DRotation *pRotation, float pitch, float yaw, float roll);
	virtual HMESSAGEWRITE	StartMessage(DBYTE messageID);
	virtual DRESULT			EndMessage2(HMESSAGEWRITE hMessage, DDWORD flags);
	virtual DRESULT			EndMessage(HMESSAGEWRITE hMessage);

	CClientMgr				*m_pClientMgr;		// +0x3ac
};


// ------------------------------------------------------------------------ //
// Interface creation.
// ------------------------------------------------------------------------ //

// Client.exe 0x4c40 (S) name; called by CClientMgr::Init.
ClientDE* CreateLTClientDE(CClientMgr *pClientMgr)
{
	return LTClientDE::CreateLTClientDE(pClientMgr);
}


// ------------------------------------------------------------------------ //
// Eng_CPhysicsLT.
// ------------------------------------------------------------------------ //

DRESULT Eng_CPhysicsLT::SetVelocity(HOBJECT hObj, DVector *pVel)
{
	CHECK_PARAMS(hObj, CPhysicsLT::SetVelocity);

	hObj->m_Velocity = *pVel;
	hObj->m_InternalFlags |= IFLAG_APPLYPHYSICS;
	return LT_OK;
}

DRESULT Eng_CPhysicsLT::SetAcceleration(HOBJECT hObj, DVector *pAccel)
{
	CHECK_PARAMS(hObj, CPhysicsLT::SetAcceleration);

	hObj->m_Acceleration = *pAccel;
	hObj->m_InternalFlags |= IFLAG_APPLYPHYSICS;
	return LT_OK;
}

DRESULT Eng_CPhysicsLT::MoveObject(HOBJECT hObj, DVector *pPos, DDWORD flags)
{
	MoveState moveState;
	DDWORD moFlags;

	CHECK_PARAMS(hObj, CPhysicsLT::MoveObject);

	if(!m_pClientMgr->m_pCurShell || !m_pClientMgr->m_pCurShell->m_pWorld)
	{
		RETURN_ERROR(3, CPhysicsLT::MoveObject, LT_NOTINITIALIZED);
	}

	moveState.SetupBP(m_pClientMgr->m_pCurShell->m_pWorld->m_pWorldBsp, m_pClientMgr->m_MoveAbstract, hObj);

	moFlags = MO_DETACHSTANDING;
	if(flags & MOVEOBJECT_TELEPORT)
		moFlags |= MO_TELEPORT;

	::MoveObject(&moveState, *pPos, moFlags);
	return LT_OK;
}

DRESULT Eng_CPhysicsLT::UpdateMovement(MoveInfo *pMoveInfo)
{
	MotionInfo *pState;

	CHECK_PARAMS(pMoveInfo && pMoveInfo->m_hObject, CPhysicsLT::UpdateMovement);

	pState = &m_pClientMgr->m_MotionInfo;
	pState->m_pObj = pMoveInfo->m_hObject;
	pState->m_dt = pMoveInfo->m_dt;
	pState->m_pVelocity = &pState->m_pObj->m_Velocity;
	pState->m_pAcceleration = &pState->m_pObj->m_Acceleration;
	pState->m_Flags = pState->m_pObj->m_Flags;

	if(!(pState->m_pObj->m_InternalFlags & IFLAG_APPLYPHYSICS))
	{
		pState->m_Offset.Init();
		return LT_OK;
	}

	CalcMotion(pState);
	pMoveInfo->m_Offset = pState->m_Offset;
	return LT_OK;
}

DRESULT Eng_CPhysicsLT::SetObjectDims(HOBJECT hObj, DVector *pNewDims, DDWORD flags)
{
	DVector newDims;
	MoveState moveState;

	CHECK_PARAMS(hObj && pNewDims, SPhysicsLT::SetObjectDims);

	if(!m_pClientMgr->m_pCurShell || !m_pClientMgr->m_pCurShell->m_pWorld)
	{
		RETURN_ERROR(1, CPhysicsLT::SetObjectDims, DE_INVALIDPARAMS);
	}

	newDims = *pNewDims;

	// Not allowed to change a WorldModel's dimensions!
	if(hObj->m_ObjectType != OT_CONTAINER && hObj->m_ObjectType != OT_WORLDMODEL)
	{
		moveState.SetupBP(m_pClientMgr->m_pCurShell->m_pWorld->m_pWorldBsp, m_pClientMgr->m_MoveAbstract, hObj);
		if(ChangeObjectDimensions(&moveState, newDims, flags & SETDIMS_PUSHOBJECTS, TRUE))
		{
			return LT_OK;
		}
		else
		{
			*pNewDims = newDims;
			return LT_ERROR;
		}
	}
	else
	{
		return DE_INVALIDPARAMS;
	}
}

DRESULT Eng_CPhysicsLT::GetWorldObject(HOBJECT *hObj)
{
	*hObj = m_pClientMgr->m_pWorldObject;
	return LT_OK;
}

DRESULT Eng_CPhysicsLT::GetGlobalForce(DVector &vec)
{
	vec = m_pClientMgr->m_MotionInfo.m_Force;
	return LT_OK;
}

DRESULT Eng_CPhysicsLT::SetGlobalForce(DVector &vec)
{
	m_pClientMgr->m_MotionInfo.SetForce(&vec);
	return LT_OK;
	}

DRESULT Eng_CPhysicsLT::MovePushObjects(HOBJECT hToMove, DVector &newPos,
	HOBJECT *hPushObjects, DDWORD nPushObjects)
{
	MoveState moveState;

	CHECK_PARAMS(hToMove && hPushObjects, CPhysicsLT::MovePushObjects);

	if(!m_pClientMgr->m_pCurShell || !m_pClientMgr->m_pCurShell->m_pWorld)
	{
		RETURN_ERROR(3, CPhysicsLT::MovePushObjects, LT_NOTINITIALIZED);
	}

	moveState.SetupBP(m_pClientMgr->m_pCurShell->m_pWorld->m_pWorldBsp, m_pClientMgr->m_MoveAbstract, hToMove);
	moveState.m_CustomTestObjects = hPushObjects;
	moveState.m_nCustomTestObjects = nPushObjects;
	::MoveObject(&moveState, newPos, MO_DETACHSTANDING|MO_MOVESTANDINGONS|MO_GOTHRUWORLD);
	return LT_OK;
}

DRESULT Eng_CPhysicsLT::RotatePushObjects(HOBJECT hToMove, DRotation &newRot,
	HOBJECT *hPushObjects, DDWORD nPushObjects)
{
	MoveState moveState;

	CHECK_PARAMS(hToMove && hPushObjects, CPhysicsLT::MovePushObjects);

	if(!m_pClientMgr->m_pCurShell || !m_pClientMgr->m_pCurShell->m_pWorld)
	{
		RETURN_ERROR(3, CPhysicsLT::RotatePushObjects, LT_NOTINITIALIZED);
	}

	if(hToMove->m_ObjectType != OT_WORLDMODEL && hToMove->m_ObjectType != OT_CONTAINER)
	{
		RETURN_ERROR(3, CPhysicsLT::RotatePushObjects, DE_INVALIDPARAMS);
	}

	moveState.SetupBP(m_pClientMgr->m_pCurShell->m_pWorld->m_pWorldBsp, m_pClientMgr->m_MoveAbstract, hToMove);
	moveState.m_CustomTestObjects = hPushObjects;
	moveState.m_nCustomTestObjects = nPushObjects;
	RotateWorldModel(&moveState, &newRot);
	return LT_OK;
}


// ------------------------------------------------------------------------ //
// ClientCommonLT.
// ------------------------------------------------------------------------ //

// The poly an HPOLY names (world model index in the high word, 0xFFFF = the main BSP).
inline WorldPoly* cm_GetPolyFromHPoly(CClientMgr *pClientMgr, HPOLY hPoly)
{
	CIMainWorld *pWorld;
	CIWorldBsp *pBsp;
	DDWORD iWorld, iPoly;

	pWorld = CIWORLD(pClientMgr->m_pCurShell->m_pWorld);
	iWorld = hPoly >> 16;
	iPoly = hPoly & 0xFFFF;
	if(iWorld == 0xFFFF)
	{
		pBsp = pWorld->m_pWorldBsp;
	}
	else
	{
		if(iWorld >= pWorld->m_nWorldModels)
			return DNULL;

		pBsp = pWorld->m_WorldModels[iWorld]->m_pOriginalBsp;
}

	if(iPoly >= pBsp->m_nPolyRefs)
		return DNULL;

	return pBsp->m_PolyRefs[iPoly].m_pPoly;
	}

DRESULT ClientCommonLT::GetPolyTextureFlags(HPOLY hPoly, DDWORD *pFlags)
{
	WorldPoly *pPoly;

	if(!m_pClientMgr->m_pCurShell || !m_pClientMgr->m_pCurShell->m_pWorld)
	{
		RETURN_ERROR(2, CommonLT::GetPolyTextureFlags, LT_NOTINITIALIZED);
	}

	*pFlags = 0;

	pPoly = cm_GetPolyFromHPoly(m_pClientMgr, hPoly);
	if(pPoly)
	{
		*pFlags = pPoly->m_pSurface->m_TextureFlags;
		return LT_OK;
	}
	else
	{
		RETURN_ERROR(2, CommonLT::GetPolyTextureFlags, DE_ERROR);
	}
}

DRESULT ClientCommonLT::GetPointStatus(DVector *pPoint)
{
	if(!m_pClientMgr->m_pCurShell || !m_pClientMgr->m_pCurShell->m_pWorld)
		return DE_NOTINWORLD;

	return ci_IsPointInsideBSP(CIWORLD(m_pClientMgr->m_pCurShell->m_pWorld)->m_pWorldBsp->m_RootNode, pPoint) ?
		DE_INSIDE : DE_OUTSIDE;
	}

inline void w_DoLightLookup(LightTable *pTable, DVector *pPos, DRGBColor *pRGB);

DRESULT ClientCommonLT::GetPointShade(DVector *pPoint, DVector *pColor)
	{
	DRGBColor rgb;

	if(!pPoint || !pColor)
		RETURN_ERROR(1, ClientDE::OpenFile, DE_INVALIDPARAMS);

	if(!m_pClientMgr->m_pCurShell || !m_pClientMgr->m_pCurShell->m_pWorld)
		return DE_NOTINWORLD;

	w_DoLightLookup(&CIWORLD(m_pClientMgr->m_pCurShell->m_pWorld)->m_LightTable, pPoint, &rgb);

	pColor->x = rgb.r;
	pColor->y = rgb.g;
	pColor->z = rgb.b;
	return LT_OK;
}

// The light grid lookup (Shogo Linux name and parameter types; the same inline as serverde_impl.cpp's
// -- the kept Client.exe copy is this TU's, 0x5650).
inline void w_DoLightLookup(LightTable *pTable, DVector *pPos, DRGBColor *pRGB)
{
    DVector samples[8];
    DVector xySamples[2];
    DVector fSamplePt;
    DVector ySamples[2];
    float invX, invY, invZ;
    int x, y, z;
    DRGBColor *pBase;

    fSamplePt.x = (pPos->x - pTable->m_LookupStart.x) * pTable->m_InvBlockSize.x;
    fSamplePt.y = (pPos->y - pTable->m_LookupStart.y) * pTable->m_InvBlockSize.y;
    fSamplePt.z = (pPos->z - pTable->m_LookupStart.z) * pTable->m_InvBlockSize.z;

    x = (int)fSamplePt.x;
    y = (int)fSamplePt.y;
    z = (int)fSamplePt.z;

    if(x < 0)
        x = 0;
    else if(x > pTable->m_DimsMinus1[0])
        x = pTable->m_DimsMinus1[0];

    if(y < 0)
        y = 0;
    else if(y > pTable->m_DimsMinus1[1])
        y = pTable->m_DimsMinus1[1];

    if(z < 0)
        z = 0;
    else if(z > pTable->m_DimsMinus1[2])
        z = pTable->m_DimsMinus1[2];

    fSamplePt.x -= (float)floor(fSamplePt.x);
    fSamplePt.y -= (float)floor(fSamplePt.y);
    fSamplePt.z -= (float)floor(fSamplePt.z);

    invX = 1.0f - fSamplePt.x;
    invY = 1.0f - fSamplePt.y;
    invZ = 1.0f - fSamplePt.z;

    pBase = &pTable->m_pData[x + y*pTable->m_Dims[0] + z*pTable->m_XSizeTimesYSize];
	samples[0].x = pBase[pTable->m_Dims[0]].r;
	samples[0].y = pBase[pTable->m_Dims[0]].g;
	samples[0].z = pBase[pTable->m_Dims[0]].b;
	samples[1].x = pBase[pTable->m_Dims[0] + 1].r;
	samples[1].y = pBase[pTable->m_Dims[0] + 1].g;
	samples[1].z = pBase[pTable->m_Dims[0] + 1].b;
	samples[2].x = pBase[0].r;
	samples[2].y = pBase[0].g;
	samples[2].z = pBase[0].b;
	samples[3].x = pBase[1].r;
	samples[3].y = pBase[1].g;
	samples[3].z = pBase[1].b;

    // Interpolate along Y, then X, in both Z layers, then along Z.
    ySamples[0].x = samples[0].x*fSamplePt.y + samples[2].x*invY;
    ySamples[0].y = samples[0].y*fSamplePt.y + samples[2].y*invY;
    ySamples[0].z = samples[0].z*fSamplePt.y + samples[2].z*invY;
    ySamples[1].x = samples[1].x*fSamplePt.y + samples[3].x*invY;
    ySamples[1].y = samples[1].y*fSamplePt.y + samples[3].y*invY;
    ySamples[1].z = samples[1].z*fSamplePt.y + samples[3].z*invY;
    xySamples[0].x = ySamples[1].x*fSamplePt.x + ySamples[0].x*invX;
    xySamples[0].y = ySamples[1].y*fSamplePt.x + ySamples[0].y*invX;
    xySamples[0].z = ySamples[1].z*fSamplePt.x + ySamples[0].z*invX;


	pBase += pTable->m_XSizeTimesYSize;
	samples[4].x = pBase[pTable->m_Dims[0]].r;
	samples[4].y = pBase[pTable->m_Dims[0]].g;
	samples[4].z = pBase[pTable->m_Dims[0]].b;
	samples[5].x = pBase[pTable->m_Dims[0] + 1].r;
	samples[5].y = pBase[pTable->m_Dims[0] + 1].g;
	samples[5].z = pBase[pTable->m_Dims[0] + 1].b;
	samples[6].x = pBase[0].r;
	samples[6].y = pBase[0].g;
	samples[6].z = pBase[0].b;
	samples[7].x = pBase[1].r;
	samples[7].y = pBase[1].g;
	samples[7].z = pBase[1].b;

    ySamples[0].x = samples[4].x*fSamplePt.y + samples[6].x*invY;
    ySamples[0].y = samples[4].y*fSamplePt.y + samples[6].y*invY;
    ySamples[0].z = samples[4].z*fSamplePt.y + samples[6].z*invY;
    ySamples[1].x = samples[5].x*fSamplePt.y + samples[7].x*invY;
    ySamples[1].y = samples[5].y*fSamplePt.y + samples[7].y*invY;
    ySamples[1].z = samples[5].z*fSamplePt.y + samples[7].z*invY;
    xySamples[1].x = ySamples[1].x*fSamplePt.x + ySamples[0].x*invX;
    xySamples[1].y = ySamples[1].y*fSamplePt.x + ySamples[0].y*invX;
    xySamples[1].z = ySamples[1].z*fSamplePt.x + ySamples[0].z*invX;

    ySamples[0].x = xySamples[1].x*fSamplePt.z + xySamples[0].x*invZ;
    ySamples[0].y = xySamples[1].y*fSamplePt.z + xySamples[0].y*invZ;
    ySamples[0].z = xySamples[1].z*fSamplePt.z + xySamples[0].z*invZ;
    pRGB->r = (DBYTE)ySamples[0].x;
    pRGB->g = (DBYTE)ySamples[0].y;
    pRGB->b = (DBYTE)ySamples[0].z;
}


// ------------------------------------------------------------------------ //
// LTClientDE.
// ------------------------------------------------------------------------ //

DRESULT LTClientDE::OpenFile(char *pFilename, DStream **pStream)
{
	FileRef ref;

	if(!pFilename || !pStream)
	{
		RETURN_ERROR(1, ClientDE::OpenFile, DE_INVALIDPARAMS);
	}

	ref.m_pFilename = pFilename;
	ref.m_FileType = FILE_ANYFILE;
	*pStream = cf_OpenFile(m_pClientMgr->m_hFileMgr, &ref);
	if(*pStream)
	{
		return LT_OK;
	}
	else
	{
		RETURN_ERROR(3, ClientDE::OpenFile, DE_NOTFOUND);
	}
}

// Add a particle (Mac Shogo ps_AddParticle; AVP2 particlesystem.h).
inline PSParticle* ps_AddParticle(ParticleSystem *pSystem, DVector *pPos, DVector *pColor, DVector *pVel, float lifeTime)
{
	PSParticle *pParticle;

	pParticle = (PSParticle*)sb_Allocate(pSystem->m_pParticleBank);
	if(!pParticle)
		return DNULL;

	// Update the extents.
	if(pPos->x < pSystem->m_MinPos.x)	pSystem->m_MinPos.x = pPos->x;
	if(pPos->y < pSystem->m_MinPos.y)	pSystem->m_MinPos.y = pPos->y;
	if(pPos->z < pSystem->m_MinPos.z)	pSystem->m_MinPos.z = pPos->z;
	if(pPos->x > pSystem->m_MaxPos.x)	pSystem->m_MaxPos.x = pPos->x;
	if(pPos->y > pSystem->m_MaxPos.y)	pSystem->m_MaxPos.y = pPos->y;
	if(pPos->z > pSystem->m_MaxPos.z)	pSystem->m_MaxPos.z = pPos->z;

	VEC_COPY(pParticle->m_Pos, *pPos);
	VEC_COPY(pParticle->m_Color, *pColor);
	VEC_COPY(pParticle->m_Velocity, *pVel);
	pParticle->m_Lifetime = lifeTime;

	// Add it to the list.
	pParticle->m_pPrev = pSystem->m_ParticleHead.m_pPrev;
	pParticle->m_pNext = &pSystem->m_ParticleHead;
	((PSParticle*)pParticle->m_pNext)->m_pPrev = pParticle;
	pParticle->m_pPrev->m_pNext = pParticle;

	++pSystem->m_nParticles;
	++pSystem->m_nChangedParticles;
	return pParticle;
}

DEParticle* LTClientDE::AddParticle(HLOCALOBJ hObj, DVector *pPos, DVector *pVelocity, DVector *pColor, float lifeTime)
{
	ParticleSystem *pSystem = (ParticleSystem*)hObj;

	if(pSystem && pSystem->m_ObjectType == OT_PARTICLESYSTEM)
	{
		return ps_AddParticle(pSystem, pPos, pColor, pVelocity, lifeTime);
	}
	else
	{
		return DNULL;
	}
}

DRESULT LTClientDE::StartQuery(char *pInfo)
{
	CBaseDriver *pDriver = m_pClientMgr->m_NetMgr.m_pMainDriver;

	if(pDriver)
		return pDriver->StartQuery(pInfo);
	else
		RETURN_ERROR(1, StartQuery, LT_NOTINITIALIZED);
}

DRESULT LTClientDE::UpdateQuery()
{
	CBaseDriver *pDriver = m_pClientMgr->m_NetMgr.m_pMainDriver;

	if(pDriver)
		return pDriver->UpdateQuery();
	else
		RETURN_ERROR(1, UpdateQuery, LT_NOTINITIALIZED);
}

DRESULT LTClientDE::GetQueryResults(NetSession* &pListHead)
{
	CBaseDriver *pDriver;

	pListHead = DNULL;
	pDriver = m_pClientMgr->m_NetMgr.m_pMainDriver;
	if(pDriver)
		return pDriver->GetQueryResults(pListHead);
	else
		RETURN_ERROR(1, GetQueryResults, LT_NOTINITIALIZED);
}

DRESULT LTClientDE::EndQuery()
{
	CBaseDriver *pDriver = m_pClientMgr->m_NetMgr.m_pMainDriver;

	if(pDriver)
		return pDriver->EndQuery();
	else
		RETURN_ERROR(1, EndQuery, LT_NOTINITIALIZED);
}

DRESULT LTClientDE::GetSConValueFloat(char *pName, float &val)
{
	DECommandVar *pVar;

	if(!pName)
		RETURN_ERROR(2, ClientDE::GetSConValueFloat, DE_INVALIDPARAMS);

	val = 0.0f;
	pVar = cc_FindConsoleVar(&m_pClientMgr->m_ConsoleState, pName);
	if(pVar)
	{
		val = pVar->floatVal;
		return LT_OK;
	}
	else
	{
		RETURN_ERROR_PARAM(2, ClientDE::GetSConValueFloat, DE_NOTFOUND, pName);
	}
}

DRESULT LTClientDE::GetSConValueString(char *pName, char *valBuf, DDWORD bufLen)
{
	DECommandVar *pVar;

	if(!pName || bufLen <= 0)
		RETURN_ERROR(2, ClientDE::GetSConValueString, DE_INVALIDPARAMS);

	valBuf[0] = 0;
	pVar = cc_FindConsoleVar(&m_pClientMgr->m_ConsoleState, pName);
	if(pVar)
	{
		strncpy(valBuf, pVar->pStringVal, bufLen-1);
		valBuf[bufLen-1] = 0;
		return LT_OK;
	}
	else
	{
		RETURN_ERROR_PARAM(2, ClientDE::GetSConValueString, DE_NOTFOUND, pName);
	}
}

float LTClientDE::GetServerConVarValueFloat(char *pName)
{
	DECommandVar *pVar;

	if(pName)
	{
		pVar = cc_FindConsoleVar(&m_pClientMgr->m_ConsoleState, pName);
		if(pVar)
			return pVar->floatVal;
	}

	return 0.0f;
}

char* LTClientDE::GetServerConVarValueString(char *pName)
{
	DECommandVar *pVar;

	if(pName)
	{
		pVar = cc_FindConsoleVar(&m_pClientMgr->m_ConsoleState, pName);
		if(pVar)
			return pVar->pStringVal;
	}

	return DNULL;
}

DRESULT LTClientDE::SendToServer(LMessage &msg, DBYTE msgID, DDWORD flags)
{
	LMessageImpl *pMsg = (LMessageImpl*)&msg;

	pMsg->m_pPacket->m_Data[0] = CMSG_MESSAGE;
	pMsg->m_pPacket->WriteType(msgID);

	if(m_pClientMgr->m_pCurShell)
	{
		m_pClientMgr->m_NetMgr.SendPacket(pMsg->m_pPacket, m_pClientMgr->m_pCurShell->m_HostID, flags);
		return LT_OK;
	}

	RETURN_ERROR(2, ClientDE::SendToServer, LT_NOTINITIALIZED);
}

DRESULT LTClientDE::ProcessAttachments(HOBJECT hObj)
{
	Attachment *pCur;

	if(!hObj)
		RETURN_ERROR(2, ClientDE::ProcessAttachments, DE_INVALIDPARAMS);

	pCur = hObj->m_Attachments;
	while(pCur)
	{
		r_ProcessAttachment(hObj, pCur);
		pCur = pCur->m_pNext;
	}

	return LT_OK;
}

DRESULT LTClientDE::GetSpriteControl(HLOCALOBJ hObj, SpriteControl* &pControl)
{
	if(hObj && hObj->m_ObjectType == OT_SPRITE)
	{
		pControl = (SpriteControl*)&((SpriteObject*)hObj)->m_SCImpl;
		return LT_OK;
	}

	RETURN_ERROR(2, ClientDE::GetSpriteControl, DE_INVALIDPARAMS);
}

DRESULT LTClientDE::GetPointStatus(DVector *pPoint)
{
	return m_pCommonLT->GetPointStatus(pPoint);
}

DRESULT LTClientDE::GetPointShade(DVector *pPoint, DVector *pColor)
{
	return m_pCommonLT->GetPointShade(pPoint, pColor);
}

DRESULT LTClientDE::GetRotationVectors(DRotation *pRotation, DVector *pUp, DVector *pRight, DVector *pForward)
{
	if(pRotation && pUp && pRight && pForward)
		return m_pCommonLT->GetRotationVectors(*pRotation, *pUp, *pRight, *pForward);

	RETURN_ERROR(2, ClientDE::GetRotationVectors, DE_INVALIDPARAMS);
}

DRESULT LTClientDE::SetupEuler(DRotation *pRotation, float pitch, float yaw, float roll)
{
	if(!pRotation)
		RETURN_ERROR(2, ClientDE::SetupEuler, DE_INVALIDPARAMS);

	return m_pCommonLT->SetupEuler(*pRotation, pitch, yaw, roll);
}

HMESSAGEWRITE LTClientDE::StartMessage(DBYTE messageID)
{
	CPacket *pPacket;

	pPacket = m_pClientMgr->GetPacket();
	if(pPacket)
	{
		LMessageImpl *pMsg = &pPacket->m_Message;
		MSGINFO(pMsg)->m_MsgID = messageID;
		return pMsg;
	}

	return DNULL;
}

DRESULT LTClientDE::EndMessage2(HMESSAGEWRITE hMessage, DDWORD flags)
{
	DRESULT dResult;

	if(!hMessage)
		RETURN_ERROR(2, ClientDE::EndMessage2, DE_INVALIDPARAMS);

	dResult = SendToServer(*hMessage, (DBYTE)MSGINFO(hMessage)->m_MsgID, flags);
	hMessage->Release();
	return dResult;
}

DRESULT LTClientDE::EndMessage(HMESSAGEWRITE hMessage)
{
	return EndMessage2(hMessage, MESSAGE_GUARANTEED);
}

HMESSAGEWRITE LTClientDE::StartHMessageWrite()
{
	CPacket *pPacket;

	pPacket = m_pClientMgr->GetPacket();
	pPacket->Init(8192, MAX_PACKET_LEN);
	return &pPacket->m_Message;
}


// ------------------------------------------------------------------------ //
// ci_ functions defined before ci_Init.
// ------------------------------------------------------------------------ //

DBOOL ci_GetSurfaceBounds(SurfaceData *pSurface, DVector *pMin, DVector *pMax)
{
	CIWorldBsp *pBsp;
	Surface *pInternalSurface;
	WorldPoly *pPoly;
	DVector *pVec;
	D_WORD iPoly, i;

	if(!g_pClientMgr->m_pCurShell || !g_pClientMgr->m_pCurShell->m_pWorld || !pSurface || !pMin || !pMax)
		return DFALSE;

	pInternalSurface = (Surface*)pSurface;
	pBsp = CIWORLD(g_pClientMgr->m_pCurShell->m_pWorld)->m_pWorldBsp;

	pMin->Init(100000.0f, 100000.0f, 100000.0f);
	pMax->Init(-100000.0f, -100000.0f, -100000.0f);

	iPoly = pInternalSurface->m_iFirstPoly;
	while(iPoly != 0xFFFF)
	{
		pPoly = pBsp->m_Polies[iPoly];
		for(i=0; i < pPoly->m_nVertices; i++)
		{
			pVec = pPoly->m_Vertices[i].m_Vec;
			VEC_MIN(*pMin, *pVec, *pMin);
			VEC_MAX(*pMax, *pVec, *pMax);
		}

		iPoly = pPoly->m_iNextSurfacePoly;
	}

	return DTRUE;
}

DRESULT ci_SetPolyHideStatus(HPOLY hPoly, DBOOL bHide)
{
	WorldPoly *pPoly;

	if(!hPoly)
		RETURN_ERROR(1, ClientDE::SetPolyHideStatus, DE_INVALIDPARAMS);

	if(g_pClientMgr->m_pCurShell && g_pClientMgr->m_pCurShell->m_pWorld)
	{
		pPoly = cm_GetPolyFromHPoly(g_pClientMgr, hPoly);
		if(pPoly)
		{
			if(bHide)
				pPoly->m_pSurface->m_Flags = pPoly->m_pSurface->m_Flags | SURF_INVISIBLE;
			else
				pPoly->m_pSurface->m_Flags &= ~SURF_INVISIBLE;

			return LT_OK;
		}
	}

	RETURN_ERROR(1, ClientDE::SetPolyHideStatus, DE_ERROR);
}

DRESULT ci_GetPolyIndex(HPOLY hPoly, DDWORD *pIndex)
{
	WorldPoly *pPoly;
	CIWorldBsp *pBsp;
	DDWORD i;

	if(!hPoly || !pIndex)
		RETURN_ERROR(1, ClientDE::GetPolyIndex, DE_INVALIDPARAMS);

	*pIndex = 0;
	if(g_pClientMgr->m_pCurShell && g_pClientMgr->m_pCurShell->m_pWorld)
	{
		pPoly = cm_GetPolyFromHPoly(g_pClientMgr, hPoly);
		if(pPoly)
		{
			pBsp = CIWORLD(g_pClientMgr->m_pCurShell->m_pWorld)->m_pWorldBsp;
			for(i=0; i < pBsp->m_nPolies; i++)
			{
				if(pBsp->m_Polies[i] == pPoly)
				{
					*pIndex = i;
					return LT_OK;
				}
			}
		}
	}

	RETURN_ERROR(1, ClientDE::GetPolyIndex, DE_ERROR);
}

DRESULT ci_GetPolyTextureFlags(HPOLY hPoly, DDWORD *pFlags)
{
	WorldPoly *pPoly;

	if(!hPoly || !pFlags)
		RETURN_ERROR(1, ClientDE::GetPolyTextureFlags, DE_INVALIDPARAMS);

	*pFlags = 0;
	if(g_pClientMgr->m_pCurShell && g_pClientMgr->m_pCurShell->m_pWorld)
	{
		pPoly = cm_GetPolyFromHPoly(g_pClientMgr, hPoly);
		if(pPoly)
		{
			*pFlags = pPoly->m_pSurface->m_TextureFlags;
			return LT_OK;
		}
	}

	RETURN_ERROR(2, ClientDE::GetPolyTextureFlags, DE_ERROR);
}

DRESULT ci_SetModelHook(ModelHookFn fn, void *pUser)
{
	g_pClientMgr->m_ModelHookFn = (void*)fn;
	g_pClientMgr->m_ModelHookUser = pUser;
	return LT_OK;
}

DRESULT ci_InitNetworking(char *pDriver, DDWORD dwFlags)
{
	// Shut down the current shell.
	if(g_pClientMgr->m_pCurShell)
	{
		delete g_pClientMgr->m_pCurShell;
		g_pClientMgr->m_pCurShell = DNULL;
	}

	g_pClientMgr->m_NetMgr.InitDrivers();
	return LT_OK;
}

DRESULT ci_GetServiceList(NetService* &pListHead)
{
	return g_pClientMgr->m_NetMgr.GetServiceList(pListHead);
}

DRESULT ci_FreeServiceList(NetService *pListHead)
{
	if(!pListHead)
		RETURN_ERROR(2, ClientDE::GetServiceList, DE_INVALIDPARAMS);

	return g_pClientMgr->m_NetMgr.FreeServiceList(pListHead);
}

DRESULT ci_SelectService(HNETSERVICE hNetService)
{
	if(!hNetService)
		RETURN_ERROR(2, ClientDE::SelectService, DE_INVALIDPARAMS);

	return g_pClientMgr->m_NetMgr.SelectService(hNetService);
}

DRESULT ci_GetSessionList(NetSession* &pListHead, char *pInfo)
{
	return g_pClientMgr->m_NetMgr.GetSessionList(pListHead, pInfo);
}

DRESULT ci_FreeSessionList(NetSession *pListHead)
{
	return g_pClientMgr->m_NetMgr.FreeSessionList(pListHead);
}

DRESULT ci_GetTcpIpAddress(char* sAddress, DDWORD dwBufferSize)
{
	unsigned short hostPort;

	if(!sAddress)
		RETURN_ERROR(1, ClientDE::GetTcpIpAddress, DE_INVALIDPARAMS);

	return g_pClientMgr->m_NetMgr.GetLocalIpAddress(sAddress, dwBufferSize, hostPort);
}

DRESULT ci_IsLobbyLaunched(char* sDriver)
{
	CBaseDriver *pDriver;

	if(!sDriver)
		sDriver = "dplay2";

	pDriver = g_pClientMgr->m_NetMgr.GetDriver(sDriver);
	if(!pDriver)
	{
		pDriver = g_pClientMgr->m_NetMgr.AddDriver(sDriver);
		if(!pDriver)
			RETURN_ERROR(1, ClientDE::IsLobbyLaunched, DE_ERROR);
	}

	return pDriver->IsLobbyLaunched() ? LT_OK : LT_ERROR;
}

DRESULT ci_GetLobbyLaunchInfo(char* sDriver, void** ppLobbyLaunchData)
{
	CBaseDriver *pDriver;

	if(!ppLobbyLaunchData)
		RETURN_ERROR(1, ClientDE::GetLobbyLaunchInfo, DE_INVALIDPARAMS);

	if(!sDriver)
		sDriver = "dplay2";

	pDriver = g_pClientMgr->m_NetMgr.GetDriver(sDriver);
	if(!pDriver)
		pDriver = g_pClientMgr->m_NetMgr.AddDriver(sDriver);

	if(!pDriver)
		RETURN_ERROR(1, ClientDE::GetLobbyLaunchInfo, DE_ERROR);

	if(!pDriver->GetLobbyLaunchInfo(ppLobbyLaunchData))
		RETURN_ERROR(1, ClientDE::GetLobbyLaunchInfo, DE_ERROR);

	return LT_OK;
}


// Client.exe 0x6e00: fills the ClientDE function table (AVP2: ci_Init(ILTClient*); store order = source order).
void ci_Init(ClientDE *pClientDE)
{
	pClientDE->StartGame = ci_StartGame;
	pClientDE->GetGameMode = ci_GetGameMode;
	pClientDE->GetLocalClientID = ci_GetLocalClientID;
	pClientDE->IsConnected = ci_IsConnected;
	pClientDE->Disconnect = ci_Disconnect;
	pClientDE->Shutdown = ci_Shutdown;
	pClientDE->ShutdownWithMessage = ci_ShutdownWithMessage;
	pClientDE->FlipScreen = ci_FlipScreen;
	pClientDE->ClearScreen = ci_ClearScreen;
	pClientDE->Start3D = ci_Start3D;
	pClientDE->RenderCamera = ci_RenderCamera;
	pClientDE->RenderObjects = ci_RenderObjects;
	pClientDE->StartOptimized2D = ci_StartOptimized2D;
	pClientDE->EndOptimized2D = ci_EndOptimized2D;
	pClientDE->End3D = ci_End3D;
	pClientDE->GetRenderModes = dsi_GetRenderModes;
	pClientDE->RelinquishRenderModes = dsi_RelinquishRenderModes;
	pClientDE->SetRenderMode = dsi_SetRenderMode;
	pClientDE->GetRenderMode = dsi_GetRenderMode;
	pClientDE->ShutdownRender = dsi_ShutdownRender;
	pClientDE->GetFileList = ci_GetFileList;
	pClientDE->FreeFileList = ic_FreeFileList;
	pClientDE->GetWorldInfoString = ci_GetWorldInfoString;
	pClientDE->ReadConfigFile = ci_ReadConfigFile;
	pClientDE->WriteConfigFile = ci_WriteConfigFile;
	pClientDE->GetAxisOffsets = ci_GetAxisOffsets;
	pClientDE->PlayJoystickEffect = ci_PlayJoystickEffect;
	pClientDE->InitMusic = ci_InitMusic;
	pClientDE->SetMusicDirectory = ci_SetMusicDirectory;
	pClientDE->InitInstruments = ci_InitInstruments;
	pClientDE->LoadSong = ci_LoadSong;
	pClientDE->DestroyAllSongs = ci_DestroyAllSongs;
	pClientDE->PlayBreak = ci_PlayBreak;
	pClientDE->StopMusic = ci_StopMusic;
	pClientDE->PauseMusic = ci_PauseMusic;
	pClientDE->ResumeMusic = ci_ResumeMusic;
	pClientDE->AddSongToPlayList = ci_AddSongToPlayList;
	pClientDE->DeletePlayList = ci_DeletePlayList;
	pClientDE->PlayList = ci_PlayList;
	pClientDE->PlayMotif = ci_PlayMotif;
	pClientDE->StopMotif = ci_StopMotif;
	pClientDE->GetMusicVolume = ci_GetMusicVolume;
	pClientDE->SetMusicVolume = ci_SetMusicVolume;
	pClientDE->InitSound = ci_InitSound;
	pClientDE->GetSound3DProviderLists = ci_GetSound3DProviderLists;
	pClientDE->ReleaseSound3DProviderList = ci_ReleaseSound3DProviderList;
	pClientDE->GetSoundVolume = ci_GetSoundVolume;
	pClientDE->SetSoundVolume = ci_SetSoundVolume;
	pClientDE->SetReverbProperties = ci_SetReverbProperties;
	pClientDE->GetReverbProperties = ci_GetReverbProperties;
	pClientDE->PlaySound = ci_PlaySound;
	pClientDE->SetSoundPosition = ci_SetSoundPosition;
	pClientDE->GetSoundPosition = ci_GetSoundPosition;
	pClientDE->PauseSounds = ci_PauseSounds;
	pClientDE->ResumeSounds = ci_ResumeSounds;
	pClientDE->GetSoundDuration = ci_GetSoundDuration;
	pClientDE->IsDone = ci_IsDone;
	pClientDE->KillSound = ci_KillSound;
	pClientDE->SetListener = ci_SetListener;
	pClientDE->StartVideo = ci_StartVideo;
	pClientDE->StopVideo = ci_StopVideo;
	pClientDE->UpdateVideo = ci_UpdateVideo;
	pClientDE->IsVideoPlaying = ci_IsVideoPlaying;
	pClientDE->FormatString = ci_FormatString;
	pClientDE->CopyString = ci_CopyString;
	pClientDE->CreateString = ci_CreateString;
	pClientDE->FreeString = ic_FreeString;
	pClientDE->CompareStrings = ci_CompareStrings;
	pClientDE->CompareStringsUpper = ci_CompareStringsUpper;
	pClientDE->GetStringData = ci_GetStringData;
	pClientDE->IntersectSegment = ci_IntersectSegment;
	pClientDE->CastRay = ci_CastRay;
	pClientDE->FindObjectsInSphere = ci_FindObjectsInSphere;
	pClientDE->RegisterConsoleProgram = ci_RegisterConsoleProgram;
	pClientDE->UnregisterConsoleProgram = ci_UnregisterConsoleProgram;
	pClientDE->GetConsoleVar = ci_GetConsoleVar;
	pClientDE->GetVarValueFloat = ci_GetVarValueFloat;
	pClientDE->GetVarValueString = ci_GetVarValueString;
	pClientDE->StartCounter = ic_StartCounter;
	pClientDE->EndCounter = ic_EndCounter;
	pClientDE->SetGlobalPanTexture = ci_SetGlobalPanTexture;
	pClientDE->SetGlobalPanInfo = ci_SetGlobalPanInfo;
	pClientDE->AddSurfaceEffect = ci_AddSurfaceEffect;
	pClientDE->SetInputState = ci_SetInputState;
	pClientDE->ClearInput = ci_ClearInput;
	pClientDE->GetDeviceBindings = ci_GetDeviceBindings;
	pClientDE->FreeDeviceBindings = ci_FreeDeviceBindings;
	pClientDE->StartDeviceTrack = ci_StartDeviceTrack;
	pClientDE->TrackDevice = ci_TrackDevice;
	pClientDE->EndDeviceTrack = ci_EndDeviceTrack;
	pClientDE->GetDeviceObjects = ci_GetDeviceObjects;
	pClientDE->FreeDeviceObjects = ci_FreeDeviceObjects;
	pClientDE->GetDeviceName = ci_GetDeviceName;
	pClientDE->IsDeviceEnabled = ci_IsDeviceEnabled;
	pClientDE->EnableDevice = ci_EnableDevice;
	pClientDE->GetTime = ci_GetTime;
	pClientDE->GetFrameTime = ci_GetFrameTime;
	pClientDE->GetGameTime = ci_GetGameTime;
	pClientDE->GetGameFrameTime = ci_GetGameFrameTime;
	pClientDE->CPrint = ci_CPrint;
	pClientDE->DebugOut = DebugOut;
	pClientDE->IsCommandOn = ci_IsCommandOn;
	pClientDE->RunConsoleString = ci_RunConsoleString;
	pClientDE->GetClientShell = ci_GetClientShell;
	pClientDE->GetClientObject = ci_GetClientObject;
	pClientDE->EulerRotateX = ic_EulerRotateX;
	pClientDE->EulerRotateY = ic_EulerRotateY;
	pClientDE->EulerRotateZ = ic_EulerRotateZ;
	pClientDE->RotateAroundAxis = ic_RotateAroundAxis;
	pClientDE->AlignRotation = ic_AlignRotation;
	pClientDE->InterpolateRotation = ic_InterpolateRotation;
	pClientDE->GetGlobalLightScale = ci_GetGlobalLightScale;
	pClientDE->SetGlobalLightScale = ci_SetGlobalLightScale;
	pClientDE->OffsetGlobalLightScale = ci_OffsetGlobalLightScale;
	pClientDE->CreateObject = ci_CreateObject;
	pClientDE->DeleteObject = ci_DeleteObject;
	pClientDE->GetAttachments = ci_GetAttachments;
	pClientDE->GetObjectScale = ci_GetObjectScale;
	pClientDE->SetObjectScale = ci_SetObjectScale;
	pClientDE->GetObjectPos = ci_GetObjectPos;
	pClientDE->SetObjectPos = ci_SetObjectPos;
	pClientDE->GetObjectRotation = ci_GetObjectRotation;
	pClientDE->SetObjectRotation = ci_SetObjectRotation;
	pClientDE->SetObjectPosAndRotation = ci_SetObjectPosAndRotation;
	pClientDE->GetObjectColor = ci_GetObjectColor;
	pClientDE->SetObjectColor = ci_SetObjectColor;
	pClientDE->GetObjectFlags = ci_GetObjectFlags;
	pClientDE->SetObjectFlags = ci_SetObjectFlags;
	pClientDE->GetObjectUserFlags = ci_GetObjectUserFlags;
	pClientDE->SetObjectUserFlags = ci_SetObjectUserFlags;
	pClientDE->GetObjectClientFlags = ci_GetObjectClientFlags;
	pClientDE->SetObjectClientFlags = ci_SetObjectClientFlags;
	pClientDE->GetObjectUserData = ci_GetObjectUserData;
	pClientDE->SetObjectUserData = ci_SetObjectUserData;
	pClientDE->GetObjectType = ci_GetObjectType;
	pClientDE->Get3DCameraPt = ci_Get3DCameraPt;
	pClientDE->GetCameraFOV = ci_GetCameraFOV;
	pClientDE->SetCameraFOV = ci_SetCameraFOV;
	pClientDE->GetCameraRect = ci_GetCameraRect;
	pClientDE->SetCameraRect = ci_SetCameraRect;
	pClientDE->GetCameraLightAdd = ci_GetCameraLightAdd;
	pClientDE->SetCameraLightAdd = ci_SetCameraLightAdd;
	pClientDE->SetupParticleSystem = ci_SetupParticleSystem;
	pClientDE->SetSoftwarePSColor = ci_SetSoftwarePSColor;
	pClientDE->AddParticles = ci_AddParticles;
	pClientDE->GetParticles = ci_GetParticles;
	pClientDE->GetParticlePos = ci_GetParticlePos;
	pClientDE->SetParticlePos = ci_SetParticlePos;
	pClientDE->RemoveParticle = ci_RemoveParticle;
	pClientDE->OptimizeParticles = ci_OptimizeParticles;
	pClientDE->GetNextLine = linesystem_GetNextLine;
	pClientDE->GetLineInfo = linesystem_GetLineInfo;
	pClientDE->SetLineInfo = linesystem_SetLineInfo;
	pClientDE->AddLine = linesystem_AddLine;
	pClientDE->RemoveLine = linesystem_RemoveLine;
	pClientDE->SetupPolyGrid = ci_SetupPolyGrid;
	pClientDE->SetPolyGridEnvMap = ci_SetPolyGridEnvMap;
	pClientDE->SetPolyGridTexture = ci_SetPolyGridTexture;
	pClientDE->GetPolyGridTextureInfo = ci_GetPolyGridTextureInfo;
	pClientDE->SetPolyGridTextureInfo = ci_SetPolyGridTextureInfo;
	pClientDE->GetPolyGridInfo = ci_GetPolyGridInfo;
	pClientDE->FitPolyGrid = ci_FitPolyGrid;
	pClientDE->GetLightColor = ci_GetLightColor;
	pClientDE->SetLightColor = ci_SetLightColor;
	pClientDE->GetLightRadius = ci_GetLightRadius;
	pClientDE->SetLightRadius = ci_SetLightRadius;
	pClientDE->GetContainerCode = ci_GetContainerCode;
	pClientDE->GetPointContainers = ci_GetPointContainers;
	pClientDE->ClipSprite = ci_ClipSprite;
	pClientDE->GetNextModelNode = ic_GetNextModelNode;
	pClientDE->GetModelNodeName = ic_GetModelNodeName;
	pClientDE->GetModelNodeHideStatus = ic_GetModelNodeHideStatus;
	pClientDE->SetModelNodeHideStatus = ic_SetModelNodeHideStatus;
	pClientDE->GetModelNodeTransform = ic_GetModelNodeTransform;
	pClientDE->GetModelAnimation = ci_GetModelAnimation;
	pClientDE->SetModelAnimation = ci_SetModelAnimation;
	pClientDE->GetAnimIndex = ic_GetAnimIndex;
	pClientDE->ResetModelAnimation = ci_ResetModelAnimation;
	pClientDE->GetModelPlaybackState = ci_GetModelPlaybackState;
	pClientDE->GetModelLooping = ci_GetModelLooping;
	pClientDE->SetModelLooping = ci_SetModelLooping;
	pClientDE->Parse = ci_Parse;
	pClientDE->GetSurfaceBounds = ci_GetSurfaceBounds;
	pClientDE->SetPolyHideStatus = ci_SetPolyHideStatus;
	pClientDE->GetPolyIndex = ci_GetPolyIndex;
	pClientDE->GetPolyTextureFlags = ci_GetPolyTextureFlags;
	pClientDE->SetModelHook = ci_SetModelHook;
	pClientDE->InitNetworking = ci_InitNetworking;
	pClientDE->GetServiceList = ci_GetServiceList;
	pClientDE->FreeServiceList = ci_FreeServiceList;
	pClientDE->SelectService = ci_SelectService;
	pClientDE->GetSessionList = ci_GetSessionList;
	pClientDE->FreeSessionList = ci_FreeSessionList;
	pClientDE->GetLobbyLaunchInfo = ci_GetLobbyLaunchInfo;
	pClientDE->IsLobbyLaunched = ci_IsLobbyLaunched;
	pClientDE->GetTcpIpAddress = ci_GetTcpIpAddress;

	// The system-dependent functions.
	cis_Init(pClientDE);
}


DRESULT ci_StartGame(StartGameRequest *pRequest)
{
	return g_pClientMgr->StartShell(pRequest);
}

DRESULT ci_GetGameMode(int *mode)
{
	if(g_pClientMgr->m_pCurShell)
		*mode = g_pClientMgr->m_pCurShell->m_ShellMode;
	else
		*mode = GAMEMODE_NONE;

	return LT_OK;
}

DRESULT ci_GetLocalClientID(DDWORD *pID)
{
	*pID = 0;

	if(!g_pClientMgr->m_pCurShell || g_pClientMgr->m_pCurShell->m_ClientID == (WORD)-1)
	{
		return DE_NOTCONNECTED;
	}

	*pID = g_pClientMgr->m_pCurShell->m_ClientID;
	return LT_OK;
}

DBOOL ci_IsConnected()
{
	return !!g_pClientMgr->m_pCurShell;
}

void ci_Disconnect()
{
	if(g_pClientMgr->m_pCurShell)
	{
		delete g_pClientMgr->m_pCurShell;
		g_pClientMgr->m_pCurShell = DNULL;
	}
}

void ci_ShutdownWithMessage(char *pMsg, ...)
{
	va_list marker;
	char str[500];

	va_start(marker, pMsg);
	vsprintf(&str[0], pMsg, marker);
	va_end(marker);

	dsi_OnClientShutdown(str);
}

void ci_Shutdown()
{
	ci_ShutdownWithMessage(g_EmptyString);
}


// The renderer glue reads the RenderStruct (AVP2 g_Render) members as absolute globals, as ClientMgr.cpp
// does (clientmgr_lt1.h: LT1 layout not recovered; names OURS after the AVP2 members).
extern DDWORD	g_RenderWidth;							// Client.exe 0x9118c (AVP2 g_Render.m_Width)
extern DDWORD	g_RenderHeight;							// 0x91190 (m_Height)
extern void		(*g_RenderClear)(DRect *pRect, DDWORD flags);	// 0x911cc (Clear)
extern void		(*g_RenderStart3D)();					// 0x911d0 (Start3D)
extern void		(*g_RenderEnd3D)();						// 0x911d4 (End3D)
extern DBOOL	(*g_RenderIsIn3D)();					// 0x911d8 (IsIn3D)
extern void		(*g_RenderStartOptimized2D)();			// 0x911dc (StartOptimized2D)
extern void		(*g_RenderEndOptimized2D)();			// 0x911e0 (EndOptimized2D)
extern int		g_CV_ForceClear;						// 0x90284 (A) name

#define DRAWMODE_NORMAL		1		// (A)
#define DRAWMODE_OBJECTLIST	2		// (A)
BOOL		cm_Render(CClientMgr *pClientMgr, CameraInstance *pCamera, int drawMode,
				DObject **pObjects, int nObjects);		// Client.exe 0xfb40 (S)
DRESULT		w_GetInfoString(DStream *pStream, char *pInfoString, DDWORD maxLen, DDWORD *pActualLen);	// 0x1bd80 (S)

DRESULT ci_FlipScreen(DDWORD flags)
{
	if(!g_RenderInitted)
		RETURN_ERROR(1, FlipScreen, LT_NOTINITIALIZED);

	g_pClientMgr->ShowDrawSurface(flags & FLIPSCREEN_CANDRAWCONSOLE);
	return LT_OK;
}

DRESULT ci_ClearScreen(DRect *pClearRect, DDWORD flags)
{
	DRect rect;

	if(!g_RenderInitted)
		RETURN_ERROR(1, ClearScreen, LT_NOTINITIALIZED);

	if(pClearRect)
	{
		rect = *pClearRect;
		rect.left = DCLAMP(rect.left, 0, (int)g_RenderWidth);
		rect.right = DCLAMP(rect.right, 0, (int)g_RenderWidth);
		rect.top = DCLAMP(rect.top, 0, (int)g_RenderHeight);
		rect.bottom = DCLAMP(rect.bottom, 0, (int)g_RenderHeight);
	}
	else
	{
		rect.left = rect.top = 0;
		rect.right = g_RenderWidth;
		rect.bottom = g_RenderHeight;
	}

	if(g_CV_ForceClear)
		flags |= CLEARSCREEN_SCREEN;

	g_RenderClear(&rect, flags);
	return LT_OK;
}

DRESULT ci_Start3D()
{
	if(!g_RenderInitted)
		RETURN_ERROR(1, Start3D, LT_NOTINITIALIZED);

	if(g_RenderIsIn3D())
		RETURN_ERROR(1, Start3D, LT_ALREADYIN3D);

	g_RenderStart3D();
	return LT_OK;
}

DRESULT ci_RenderCamera(HLOCALOBJ hCamera)
{
	if(!g_RenderInitted)
		RETURN_ERROR(15, RenderCamera, LT_NOTINITIALIZED);

	if(!g_RenderIsIn3D())
		RETURN_ERROR(15, RenderCamera, LT_NOTIN3D);

	if(!hCamera || hCamera->m_ObjectType != OT_CAMERA)
		RETURN_ERROR(15, RenderCamera, DE_INVALIDPARAMS);

	cm_Render(g_pClientMgr, (CameraInstance*)hCamera, DRAWMODE_NORMAL, DNULL, 0);
	return LT_OK;
}

DRESULT ci_RenderObjects(HLOCALOBJ hCamera, HLOCALOBJ *pObjects, int nObjects)
{
	if(!g_RenderInitted)
		RETURN_ERROR(1, RenderCamera, LT_NOTINITIALIZED);

	if(!g_RenderIsIn3D())
		RETURN_ERROR(1, RenderCamera, LT_NOTIN3D);

	if(!hCamera || hCamera->m_ObjectType != OT_CAMERA)
		RETURN_ERROR(1, RenderCamera, DE_INVALIDPARAMS);

	if(!pObjects || nObjects <= 0)
		return LT_OK;

	if(cm_Render(g_pClientMgr, (CameraInstance*)hCamera, DRAWMODE_OBJECTLIST, pObjects, nObjects))
		return LT_OK;

	RETURN_ERROR(1, RenderObjects, LT_ERROR);
}

DRESULT ci_StartOptimized2D()
{
	if(!g_RenderInitted)
		RETURN_ERROR(1, StartOptimized2D, LT_NOTINITIALIZED);

	if(!g_RenderIsIn3D())
		RETURN_ERROR(1, StartOptimized2D, LT_NOTIN3D);

	g_RenderStartOptimized2D();
	return LT_OK;
}

DRESULT ci_EndOptimized2D()
{
	if(!g_RenderInitted)
		RETURN_ERROR(1, EndOptimized2D, LT_NOTINITIALIZED);

	if(!g_RenderIsIn3D())
		RETURN_ERROR(1, EndOptimized2D, LT_NOTIN3D);

	g_RenderEndOptimized2D();
	return LT_OK;
}

DRESULT ci_End3D()
{
	if(!g_RenderInitted)
		RETURN_ERROR(1, End3D, LT_NOTINITIALIZED);

	if(!g_RenderIsIn3D())
		RETURN_ERROR(1, End3D, LT_NOTIN3D);

	g_RenderEnd3D();
	return LT_OK;
}


FileEntry* ci_GetFileList(char *pDirName)
{
	return cf_GetFileList(g_pClientMgr->m_hFileMgr, pDirName);
}


DRESULT ci_GetWorldInfoString(char *pFilename, char *pInfoString, DDWORD maxLen, DDWORD *pActualLen)
{
	FileRef ref;
	DStream *pStream;
	DRESULT dResult;

	ref.m_pFilename = pFilename;
	ref.m_FileType = FILE_ANYFILE;
	pStream = cf_OpenFile(g_pClientMgr->m_hFileMgr, &ref);
	if(!pStream)
		RETURN_ERROR(1, GetWorldInfoString, DE_NOTFOUND);

	dResult = w_GetInfoString(pStream, pInfoString, maxLen, pActualLen);
	pStream->Release();

	if(dResult == LT_OK)
		return LT_OK;

	RETURN_ERROR(1, GetWorldInfoString, DE_INVALIDWORLDFILE);
}


DRESULT ci_ReadConfigFile(char *pFilename)
{
	if(cc_RunConfigFile(&g_ClientConsoleState, pFilename, 0, VARFLAG_SAVE))
		return LT_OK;
	else
		return LT_ERROR;
}

DRESULT ci_WriteConfigFile(char *pFilename)
{
	if(cc_SaveConfigFile(&g_ClientConsoleState, pFilename))
		return LT_OK;
	else
		return LT_ERROR;
}

void ci_GetAxisOffsets(DFLOAT *offsets)
{
	offsets[0] = g_pClientMgr->m_AxisOffsets[0];
	offsets[1] = g_pClientMgr->m_AxisOffsets[1];
	offsets[2] = g_pClientMgr->m_AxisOffsets[2];
}

void ci_PlayJoystickEffect(char *pEffectName, float x, float y)
{
	g_pClientMgr->m_InputMgr->PlayJoystickEffect(g_pClientMgr->m_InputMgr, pEffectName, x, y);
}


DBOOL ci_InitMusic(char *szMusicDLL)
{
	return (DBOOL)g_pClientMgr->AppInitMusic(szMusicDLL) == LT_OK;
}

DBOOL ci_SetMusicDirectory(char *szMusicDirectory)
{
	if(!GetMusicMgr()->m_bValid)
		return DFALSE;

	GetMusicMgr()->Stop(MUSIC_IMMEDIATE);
	return GetMusicMgr()->SetDataDirectory(szMusicDirectory);
}

DBOOL ci_InitInstruments(char *szDLSFile, char *szStyleFile)
{
	if(GetMusicMgr()->m_bValid)
	{
		GetMusicMgr()->Stop(MUSIC_IMMEDIATE);
		if(GetMusicMgr()->m_ulCaps & MUSIC_INSTRUMENTSET)
			return GetMusicMgr()->InitInstruments(szDLSFile, szStyleFile);
	}

	return DFALSE;
}

DBOOL ci_LoadSong(char *szSong)
{
	void *pSong;

	if(!GetMusicMgr()->m_bValid)
		return DFALSE;

	pSong = GetMusicMgr()->GetSong(szSong);
	if(!pSong)
	{
		pSong = GetMusicMgr()->CreateSong(szSong);
		if(!pSong)
			return DFALSE;
	}

	return DTRUE;
}

void ci_DestroyAllSongs()
{
	if(!GetMusicMgr()->m_bValid)
		return;

	GetMusicMgr()->DestroyAllSongs();
}

DBOOL ci_PlayBreak(char *szSong, DDWORD dwBoundaryFlags)
{
	void *pSong;

	if(!GetMusicMgr()->m_bValid)
		return DFALSE;

	pSong = GetMusicMgr()->GetSong(szSong);
	if(!pSong)
	{
		pSong = GetMusicMgr()->CreateSong(szSong);
		if(!pSong)
			return DFALSE;
	}

	return GetMusicMgr()->PlayBreak(pSong, dwBoundaryFlags);
}

void ci_StopMusic(DDWORD dwBoundaryFlags)
{
	if(!GetMusicMgr()->m_bValid)
		return;

	GetMusicMgr()->Stop(dwBoundaryFlags);
}

DBOOL ci_PauseMusic()
{
	if(!GetMusicMgr()->m_bValid)
		return DFALSE;

	return GetMusicMgr()->Pause(MUSIC_IMMEDIATE);
}

DBOOL ci_ResumeMusic()
{
	if(!GetMusicMgr()->m_bValid)
		return DFALSE;

	return GetMusicMgr()->Resume();
}

DBOOL ci_AddSongToPlayList(char *szPlayList, char *szSong)
{
	void *pPlayList;
	void *pSong;

	if(!GetMusicMgr()->m_bValid)
		return DFALSE;

	if(!szPlayList || !szSong)
		return DFALSE;

	pPlayList = GetMusicMgr()->GetPlayList(szPlayList);
	if(!pPlayList)
	{
		pPlayList = GetMusicMgr()->CreatePlayList(szPlayList);
		if(!pPlayList)
			return DFALSE;
	}

	pSong = GetMusicMgr()->GetSong(szSong);
	if(!pSong)
	{
		pSong = GetMusicMgr()->CreateSong(szSong);
		if(!pSong)
			return DFALSE;
	}

	return GetMusicMgr()->AddSongToList(pPlayList, pSong);
}

void ci_DeletePlayList(char *szPlayList)
{
	void *pPlayList;

	if(!GetMusicMgr()->m_bValid)
		return;

	if(!szPlayList)
		return;

	pPlayList = GetMusicMgr()->GetPlayList(szPlayList);
	if(!pPlayList)
		return;

	GetMusicMgr()->RemoveList(pPlayList);
}

DBOOL ci_PlayList(char *szPlayList, char *szTransition, DBOOL bLoop, DDWORD dwBoundaryFlags)
{
	void *pPlayList;
	void *pTransition;

	if(!GetMusicMgr()->m_bValid)
		return DFALSE;

	if(!szPlayList)
		return DFALSE;

	pPlayList = GetMusicMgr()->GetPlayList(szPlayList);
	if(!pPlayList)
		return DFALSE;

	pTransition = DNULL;
	if(szTransition)
	{
		pTransition = GetMusicMgr()->GetSong(szTransition);
		if(!pTransition)
		{
			pTransition = GetMusicMgr()->CreateSong(szTransition);
			if(!pTransition)
				return DFALSE;
		}
	}

	return GetMusicMgr()->PlayList(pPlayList, pTransition, bLoop, dwBoundaryFlags);
}

DBOOL ci_PlayMotif(char *szMotif, DBOOL bLoop)
{
	if(!GetMusicMgr()->m_bValid)
		return DFALSE;

	if(!szMotif)
		return DFALSE;

	if(GetMusicMgr()->m_ulCaps & MUSIC_MOTIFSAVAIL)
		return GetMusicMgr()->PlayMotif(szMotif, bLoop);

	return DFALSE;
}

void ci_StopMotif(char *szMotif)
{
	if(!GetMusicMgr()->m_bValid)
		return;

	if(GetMusicMgr()->m_ulCaps & MUSIC_MOTIFSAVAIL)
		GetMusicMgr()->StopMotif(szMotif);
}

short ci_GetMusicVolume()
{
	if(!GetMusicMgr()->m_bValid)
		return 0;

	if(GetMusicMgr()->m_ulCaps & MUSIC_VOLUMECONTROL)
		return (short)GetMusicMgr()->GetVolume();

	return 0;
}

void ci_SetMusicVolume(short wVolume)
{
	if(!GetMusicMgr()->m_bValid)
		return;

	if(GetMusicMgr()->m_ulCaps & MUSIC_VOLUMECONTROL)
		GetMusicMgr()->SetVolume(wVolume);
}


// Sound (CSoundMgr, SoundMgr.cpp; LT1 has the ILTSoundMgr bodies of the later engines here directly).
DRESULT ci_GetSound3DProviderLists(Sound3DProvider *&pSound3DProviderList, DBOOL bVerify)
{
	CProvider *pProvider, *p3DProviderList;
	Sound3DProvider *pSound3DProvider;

	pSound3DProviderList = DNULL;
	if(GetSoundMgr()->Get3DProviderLists(p3DProviderList, bVerify) != LT_OK)
		return LT_ERROR;

	pProvider = p3DProviderList;
	while(pProvider)
	{
		pSound3DProvider = new Sound3DProvider;
		pSound3DProvider->m_pNextProvider = pSound3DProviderList;
		pSound3DProviderList = pSound3DProvider;
		strncpy(pSound3DProvider->m_szProvider, pProvider->m_szProviderName, _MAX_PATH);
		pSound3DProvider->m_szProvider[_MAX_PATH] = 0;
		pSound3DProvider->m_dwCaps = pProvider->m_dwCaps;
		pSound3DProvider->m_dwProviderID = pProvider->m_dwProviderID;
		pProvider = pProvider->m_pNextProvider;
}

	return LT_OK;
}

void ci_ReleaseSound3DProviderList(Sound3DProvider *pSound3DProviderList)
{
	Sound3DProvider *pSound3DProvider;

	while(pSound3DProviderList)
	{
		pSound3DProvider = pSound3DProviderList->m_pNextProvider;
		delete pSound3DProviderList;
		pSound3DProviderList = pSound3DProvider;
	}
}

DRESULT ci_InitSound(InitSoundInfo *pSoundInfo)
{
	if(!pSoundInfo)
		RETURN_ERROR(1, ClientDE::InitSound, DE_ERROR);

	return GetSoundMgr()->Init(*pSoundInfo);
}

unsigned short ci_GetSoundVolume()
{
	if(GetSoundMgr()->IsValid())
		return GetSoundMgr()->GetVolume();

	return 100;
}

void ci_SetSoundVolume(unsigned short nVolume)
{
	if(GetSoundMgr()->IsValid())
		GetSoundMgr()->SetVolume((DBYTE)nVolume);
}

DRESULT ci_SetReverbProperties(ReverbProperties *pReverbProperties)
{
	if(!pReverbProperties)
		RETURN_ERROR(1, SetReverbProperties, DE_INVALIDPARAMS);

	return GetSoundMgr()->SetReverbProperties(pReverbProperties);
}

DRESULT ci_GetReverbProperties(ReverbProperties *pReverbProperties)
{
	if(!pReverbProperties)
		RETURN_ERROR(1, GetReverbProperties, DE_INVALIDPARAMS);

	return GetSoundMgr()->GetReverbProperties(pReverbProperties);
}

DRESULT ci_PlaySound(PlaySoundInfo *pPlaySoundInfo)
{
	FileRef playSoundFileRef;

	if(!g_pClientMgr)
		return LT_ERROR;

	// These options don't work for client only sounds...
	pPlaySoundInfo->m_dwFlags &= ~PLAYSOUND_TIME & ~PLAYSOUND_ATTACHED & ~PLAYSOUND_TIMESYNC;

	// Make sure the client flag is set...
	pPlaySoundInfo->m_dwFlags |= PLAYSOUND_CLIENT;

	playSoundFileRef.m_pFilename = pPlaySoundInfo->m_szSoundName;
	playSoundFileRef.m_FileType = FILE_CLIENTFILE;

	return g_pClientMgr->PlaySound(pPlaySoundInfo, &playSoundFileRef, 0.0f);
}

DRESULT ci_SetSoundPosition(HSOUNDDE hSound, DVector *pPos)
{
	CSoundInstance *pSoundInstance;

	if(!g_pClientMgr || !hSound)
		RETURN_ERROR(1, SetSoundPosition, DE_INVALIDPARAMS);

	pSoundInstance = GetSoundMgr()->FindSoundInstance(hSound, TRUE);
	if(!pSoundInstance)
		RETURN_ERROR(1, SetSoundPosition, DE_ERROR);

	if(pPos)
		pSoundInstance->SetPosition(*pPos, FALSE);

	return LT_OK;
}

DRESULT ci_GetSoundPosition(HSOUNDDE hSound, DVector *pPos)
{
	CSoundInstance *pSoundInstance;

	if(!g_pClientMgr || !hSound)
		RETURN_ERROR(1, GetSoundPosition, DE_INVALIDPARAMS);

	pSoundInstance = GetSoundMgr()->FindSoundInstance(hSound, TRUE);
	if(!pSoundInstance)
		RETURN_ERROR(1, GetSoundPosition, DE_ERROR);

	if(pPos)
		pSoundInstance->GetPosition(*pPos);

	return LT_OK;
}

void ci_PauseSounds()
{
	GetSoundMgr()->Pause();
}

void ci_ResumeSounds()
{
	GetSoundMgr()->Resume();
}

DRESULT ci_GetSoundDuration(HSOUNDDE hSound, DFLOAT *fDuration)
{
	CSoundInstance *pSoundInstance;

	if(!g_pClientMgr)
		return LT_OK;

	if(!GetSoundMgr()->IsValid())
		return LT_OK;

	if(!hSound || !fDuration)
		RETURN_ERROR(1, GetSoundDuration, DE_INVALIDPARAMS);

	pSoundInstance = GetSoundMgr()->FindSoundInstance(hSound, TRUE);
	if(!pSoundInstance || !pSoundInstance->GetSoundBuffer())
		RETURN_ERROR(1, GetSoundDuration, DE_INVALIDPARAMS);

	*fDuration = pSoundInstance->GetSoundBuffer()->GetDuration() / 1000.0f;
			return LT_OK;
		}

DBOOL ci_IsDone(HSOUNDDE hSound)
{
	CSoundInstance *pSoundInstance;

	if(g_pClientMgr)
	{
		pSoundInstance = GetSoundMgr()->FindSoundInstance(hSound, TRUE);
		if(pSoundInstance)
			return (pSoundInstance->GetSoundInstanceFlags() & SOUNDINSTANCEFLAG_DONE) != 0;
	}

	return DTRUE;
}

void ci_KillSound(HSOUNDDE hSound)
{
	CSoundInstance *pSoundInstance;

	if(!g_pClientMgr)
		return;

	pSoundInstance = GetSoundMgr()->FindSoundInstance(hSound, TRUE);
	if(pSoundInstance)
		GetSoundMgr()->RemoveInstance(*pSoundInstance);
}

void ci_SetListener(DBOOL bListenerInClient, DVector *pPos, DRotation *pRot)
{
	DVector vForward, vRight, vUp;
	BOOL bTeleport;

	bTeleport = FALSE;
	if(pPos)
	{
		// Teleport if it moved far.
		if(VEC_DISTSQR(*pPos, GetSoundMgr()->GetLastListenerPosition()) > 1048576.0f)
			bTeleport = TRUE;
	}

	if(bListenerInClient || !pRot)
		{
		GetSoundMgr()->SetListener(bListenerInClient, pPos, DNULL, DNULL, bTeleport);
				}
				else
				{
		quat_GetVectors((float*)pRot, (float*)&vRight, (float*)&vUp, (float*)&vForward);
		GetSoundMgr()->SetListener(bListenerInClient, pPos, &vForward, &vRight, bTeleport);
		}
	}


DRESULT ci_StartVideo(char *pFilename, DDWORD flags)
{
	if(vid_StartVideo(pFilename, flags))
		return LT_OK;
	else
		return VIDEO_ERROR;
}

DRESULT ci_StopVideo()
{
	vid_StopVideo();
		return LT_OK;
					}

DRESULT ci_UpdateVideo()
					{
	vid_UpdateVideo();
	return LT_OK;
					}

DRESULT ci_IsVideoPlaying()
{
	if(vid_IsVideoPlaying())
		return VIDEO_PLAYING;
	else
		return VIDEO_NOTPLAYING;
}

HSTRING ci_FormatString(int messageCode, ...)
{
	DBYTE *pBuffer;
	int bufferLen;
	va_list marker;
	HSTRING ret;

	if(g_pClientMgr->m_hClientResourceModule)
	{
		va_start(marker, messageCode);
		pBuffer = str_FormatString(g_pClientMgr->m_hClientResourceModule,
			messageCode, &marker, &bufferLen);
		va_end(marker);

		if(pBuffer)
		{
			ret = str_CreateString(pBuffer);
			str_FreeStringBuffer(pBuffer);
			return ret;
				}
			}

	return DNULL;
	}

HSTRING ci_CopyString(HSTRING hString)
{
	if(hString)
		return str_CopyString(hString);
	else
		return DNULL;
}

HSTRING ci_CreateString(char *pString)
{
	if(pString)
		return str_CreateStringAnsi(pString);
	else
		return DNULL;
}

DBOOL ci_CompareStrings(HSTRING hString1, HSTRING hString2)
{
	if(hString1 && hString2)
		return str_CompareStrings(hString1, hString2);
	else if(hString1)
		return DFALSE;
	else
		return DTRUE;
}

DBOOL ci_CompareStringsUpper(HSTRING hString1, HSTRING hString2)
{
	if(hString1 && hString2)
		return str_CompareStringsUpper(hString1, hString2);
	else if(hString1)
		return DFALSE;
	else
		return DTRUE;
}

char* ci_GetStringData(HSTRING hString)
{
	if(hString)
		return str_GetStringData(hString);
	else
		return g_EmptyString;
	}


DBOOL ci_CastRay(ClientIntersectQuery *pQuery, ClientIntersectInfo *pInfo)
{
	float mag, scale;

	mag = VEC_MAG(pQuery->m_Direction);
	if(mag < 0.00001f)
		return DFALSE;

	// Scale it to 10000.
	scale = 10000.0f / mag;
	VEC_MULSCALAR(pQuery->m_To, pQuery->m_Direction, scale);
	VEC_ADD(pQuery->m_To, pQuery->m_To, pQuery->m_From);

	return ci_IntersectSegment(pQuery, pInfo);
}

DRESULT ci_FindObjectsInSphere(DVector *pCenter, float radius,
	HLOCALOBJ *inObjects, DDWORD nInObjects, DDWORD *nOutObjects, DDWORD *nFound)
{
	FastNode_t *nodeStack[600];
	FastNode_t **pStackPos;
	FastNode_t *pNode;
	DLink *pListHead, *pCur;
	DObject *pObject;
	float radiusSqr, negRadius, dist;
	DDWORD i;

	negRadius = -radius;
	radiusSqr = radius * radius;
	*nOutObjects = 0;
	*nFound = 0;

	if(g_pClientMgr->m_pCurShell && g_pClientMgr->m_pCurShell->m_pWorld)
	{
		// Walk the BSP (OURS: explicit node stack, as serverde_impl.cpp's sphere search).
		pNode = CIWORLD(g_pClientMgr->m_pCurShell->m_pWorld)->m_pWorldBsp->m_FastRoot;
		pStackPos = nodeStack;
		for(;;)
		{
			while(pNode->m_pNode->m_Flags & 3)
			{
				if(pStackPos == nodeStack)
					return LT_OK;

				pStackPos--;
				pNode = *pStackPos;
	}

			for(pCur=pNode->m_Objects.m_pPrev; pCur != &pNode->m_Objects; pCur=pCur->m_pPrev)
			{
				pObject = (DObject*)pCur->m_pData;
				if(pObject->sd)
					break;

				if(VEC_DISTSQR(pObject->m_Pos, *pCenter) < radiusSqr)
				{
					pObject->m_Flags |= FLAG_INTERNAL2;

				if(*nOutObjects < nInObjects)
				{
					inObjects[*nOutObjects] = pObject;
					++(*nOutObjects);
				}

				++(*nFound);
			}
		}

			dist = DIST_TO_PLANE(*pCenter, *pNode->m_pNode->m_pPlane);
			if(dist > radius)
		{
			pNode = pNode->m_Sides[1];
			}
			else if(dist < negRadius)
		{
			pNode = pNode->m_Sides[0];
			}
			else
			{
				*pStackPos = pNode->m_Sides[0];
				pStackPos++;
		pNode = pNode->m_Sides[1];
	}
}
	}
	else
	{
	// Just search them all.
	for(i=0; i < NUM_OBJECTTYPES; i++)
	{
		pListHead = &g_pClientMgr->m_ObjectMgr.m_ObjectLists[i].m_Head;
		for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
		{
				pObject = (DObject*)pCur->m_pData;

				if(VEC_DISTSQR(pObject->m_Pos, *pCenter) < radiusSqr)
			{
				if(*nOutObjects < nInObjects)
				{
					inObjects[*nOutObjects] = pObject;
					++(*nOutObjects);
				}

				++(*nFound);
			}
		}
	}
	}

	return LT_OK;
}

#define CMD_USERCOMMAND	1		// (A) name; value [ci_RegisterConsoleProgram: push 1]

DRESULT ci_RegisterConsoleProgram(char *pName, ConsoleProgramFn fn)
{
	if(cc_FindCommand(&g_ClientConsoleState, pName))
		RETURN_ERROR(1, ClientDE::RegisterConsoleProgram, DE_ALREADYEXISTS);

	cc_AddCommand(&g_ClientConsoleState, pName, fn, CMD_USERCOMMAND);
	return LT_OK;
}

DRESULT ci_UnregisterConsoleProgram(char *pName)
{
	DDWORD nRemoved;
	DEExtraCommandStruct *pCommand;

	nRemoved = 0;
	while((pCommand = cc_FindCommand(&g_ClientConsoleState, pName)) != DNULL)
	{
		++nRemoved;
		cc_RemoveCommand(&g_ClientConsoleState, pCommand);
	}

	if(nRemoved == 0)
	{
		RETURN_ERROR(1, ClientDE::UnregisterConsoleProgram, DE_NOTFOUND);
	}

	return LT_OK;
}


float ci_GetVarValueFloat(HCONSOLEVAR hVar)
{
	if(hVar)
		return ((DECommandVar*)hVar)->floatVal;
	else
		return 0.0f;
}

char* ci_GetVarValueString(HCONSOLEVAR hVar)
{
	if(hVar)
		return ((DECommandVar*)hVar)->pStringVal;
	else
		return DNULL;
}


// The global pan textures (sky shadow, fog): RenderStruct members (AVP2 g_Render.m_GlobalPans), read by the
// renderer there; absolute global here (as the other g_Render members, OURS name).
#define NUM_GLOBALPAN_TYPES		2		// (A) name; value [ci_SetGlobalPanTexture: cmp 2]

typedef struct GlobalPanInfo_t			// (A) GlobalPanInfo, 0x14 bytes
{
	SharedTexture	*m_pTexture;		// +0x00
	float			m_xOffset;			// +0x04
	float			m_zOffset;			// +0x08
	float			m_xScale;			// +0x0c
	float			m_zScale;			// +0x10
} GlobalPanInfo;

extern GlobalPanInfo g_RenderGlobalPans[NUM_GLOBALPAN_TYPES];	// Client.exe 0x91238 (ours; AVP2 g_Render.m_GlobalPans)
SharedTexture*	cm_AddSharedTexture(CClientMgr *pClientMgr, FileRef *pRef);	// Client.exe 0x1f90 (A,S) name

DRESULT ci_SetGlobalPanTexture(DDWORD index, char *pFilename)
{
	FileRef ref;
	GlobalPanInfo *pInfo;

	if(index >= NUM_GLOBALPAN_TYPES)
		RETURN_ERROR(1, SetGlobalPanTexture, DE_INVALIDPARAMS);

	pInfo = &g_RenderGlobalPans[index];
	if(pFilename)
	{
		ref.m_FileType = FILE_CLIENTFILE;
		ref.m_pFilename = pFilename;
		pInfo->m_pTexture = cm_AddSharedTexture(g_pClientMgr, &ref);
		if(!pInfo->m_pTexture)
			RETURN_ERROR_PARAM(1, SetGlobalPanTexture, DE_NOTFOUND, pFilename);
	}
	else
	{
		pInfo->m_pTexture = DNULL;
	}

	return LT_OK;
}

DRESULT ci_SetGlobalPanInfo(DDWORD index, float xOffset, float zOffset, float xScale, float zScale)
{
	GlobalPanInfo *pInfo;

	if(index >= NUM_GLOBALPAN_TYPES)
		RETURN_ERROR(1, SetGlobalPanInfo, DE_INVALIDPARAMS);

	pInfo = &g_RenderGlobalPans[index];
	pInfo->m_xOffset = xOffset;
	pInfo->m_zOffset = zOffset;
	pInfo->m_xScale = xScale;
	pInfo->m_zScale = zScale;
	return LT_OK;
}


DRESULT ci_AddSurfaceEffect(SurfaceEffectDesc *pDesc)
{
	return cm_AddSurfaceEffect(g_pClientMgr, pDesc);
}

void ci_SetInputState(DBOOL bOn)
{
	g_pClientMgr->m_bInputState = bOn;
}

DRESULT ci_ClearInput()
{
	return g_pClientMgr->ClearInput();
}

DeviceBinding* ci_GetDeviceBindings(DDWORD nDevice)
{
	if(!g_pClientMgr->m_InputMgr)
		return DNULL;

	return g_pClientMgr->m_InputMgr->GetDeviceBindings(nDevice);
}

void ci_FreeDeviceBindings(DeviceBinding *pBindings)
{
	if(!g_pClientMgr->m_InputMgr)
		return;

	g_pClientMgr->m_InputMgr->FreeDeviceBindings(pBindings);
}

DRESULT ci_StartDeviceTrack(DDWORD nDevices, DDWORD nBufferSize)
{
	if(!g_pClientMgr->m_InputMgr)
		return LT_ERROR;

	g_pClientMgr->m_bTrackingInputDevices = DTRUE;
	if(g_pClientMgr->m_InputMgr->StartDeviceTrack(g_pClientMgr->m_InputMgr, nDevices, nBufferSize))
		return LT_OK;
	else
		return LT_ERROR;
}

DRESULT ci_TrackDevice(DeviceInput *pInputArray, DDWORD *pnInOut)
{
	if(!g_pClientMgr->m_InputMgr)
		return LT_ERROR;

	if(!g_pClientMgr->m_bTrackingInputDevices)
		return LT_ERROR;

	if(g_pClientMgr->m_InputMgr->TrackDevice(pInputArray, pnInOut))
		return LT_OK;
	else
		return LT_ERROR;
}

DRESULT ci_EndDeviceTrack()
{
	if(!g_pClientMgr->m_InputMgr)
		return LT_ERROR;

	g_pClientMgr->m_bTrackingInputDevices = DFALSE;
	if(g_pClientMgr->m_InputMgr->EndDeviceTrack())
		return LT_OK;
	else
		return LT_ERROR;
}

DeviceObject* ci_GetDeviceObjects(DDWORD nDeviceFlags)
{
	if(!g_pClientMgr->m_InputMgr)
		return DNULL;

	return g_pClientMgr->m_InputMgr->GetDeviceObjects(nDeviceFlags);
}

void ci_FreeDeviceObjects(DeviceObject *pList)
{
	if(!g_pClientMgr->m_InputMgr)
		return;

	g_pClientMgr->m_InputMgr->FreeDeviceObjects(pList);
}

DRESULT ci_GetDeviceName(DDWORD nDeviceType, char *pStrBuffer, DDWORD nBufferSize)
{
	if(!g_pClientMgr->m_InputMgr)
		return LT_ERROR;

	if(g_pClientMgr->m_InputMgr->GetDeviceName(nDeviceType, pStrBuffer, nBufferSize))
		return LT_OK;
	else
		return DE_NOTFOUND;
}

DRESULT ci_IsDeviceEnabled(char *strDeviceName, DBOOL *pIsEnabled)
{
	if(!g_pClientMgr->m_InputMgr)
		return LT_ERROR;

	*pIsEnabled = g_pClientMgr->m_InputMgr->IsDeviceEnabled(strDeviceName);
	return LT_OK;
}

DRESULT ci_EnableDevice(char *strDeviceName)
{
	if(!g_pClientMgr->m_InputMgr)
		return LT_ERROR;

	if(g_pClientMgr->m_InputMgr->EnableDevice(g_pClientMgr->m_InputMgr, strDeviceName))
		return LT_OK;
	else
		return LT_ERROR;
}

float ci_GetTime()
{
	return g_pClientMgr->m_CurTime;
}

float ci_GetFrameTime()
{
	return g_pClientMgr->m_FrameTime;
}

float ci_GetGameTime()
{
	if(g_pClientMgr->m_pCurShell)
		return g_pClientMgr->m_pCurShell->m_GameTime;
	else
		return 0.0f;
}

float ci_GetGameFrameTime()
{
	if(g_pClientMgr->m_pCurShell)
		return g_pClientMgr->m_pCurShell->m_GameFrameTime;
	else
		return 0.0f;
}

void ci_CPrint(char *pMsg, ...)
{
	va_list marker;
	char str[500];

	va_start(marker, pMsg);
	vsprintf(&str[0], pMsg, marker);
	va_end(marker);

	con_PrintString(CONRGB(255,255,255), 0, str);
}

DBOOL ci_IsCommandOn(int commandNum)
{
	if(commandNum >= MAX_CLIENT_COMMANDS)
		return DFALSE;

	return g_pClientMgr->m_Commands[g_pClientMgr->m_iCurInputSlot][commandNum] != 0;
}

void ci_RunConsoleString(char *pString)
{
	c_CommandHandler(pString);
}

ClientShellDE* ci_GetClientShell()
{
	return g_pClientMgr->m_pClientShell;
}

HLOCALOBJ ci_GetClientObject()
{
	if(g_pClientMgr->m_pCurShell)
		return g_pClientMgr->m_pCurShell->GetClientObject();
	else
		return DNULL;
}

void ci_GetGlobalLightScale(DVector *pScale)
{
	VEC_COPY(*pScale, g_pClientMgr->m_GlobalLightScale);
}


void ci_SetGlobalLightScale(DVector *pScale)
{
	VEC_COPY(g_pClientMgr->m_GlobalLightScale, *pScale);
	g_pClientMgr->m_GlobalLightScale.x = DCLAMP(g_pClientMgr->m_GlobalLightScale.x, 0.0f, 1.0f);
	g_pClientMgr->m_GlobalLightScale.y = DCLAMP(g_pClientMgr->m_GlobalLightScale.y, 0.0f, 1.0f);
	g_pClientMgr->m_GlobalLightScale.z = DCLAMP(g_pClientMgr->m_GlobalLightScale.z, 0.0f, 1.0f);
}

void ci_OffsetGlobalLightScale(DVector *pOffset)
{
	VEC_ADD(g_pClientMgr->m_GlobalLightScale, *pOffset, g_pClientMgr->m_GlobalLightScale);
	g_pClientMgr->m_GlobalLightScale.x = DCLAMP(g_pClientMgr->m_GlobalLightScale.x, 0.0f, 1.0f);
	g_pClientMgr->m_GlobalLightScale.y = DCLAMP(g_pClientMgr->m_GlobalLightScale.y, 0.0f, 1.0f);
	g_pClientMgr->m_GlobalLightScale.z = DCLAMP(g_pClientMgr->m_GlobalLightScale.z, 0.0f, 1.0f);
}

// What cm_AddObjectToClientWorld creates an object from (A InternalObjectSetup; LT1: one skin; 0x1c bytes
// [ci_CreateObject frame]).
typedef struct InternalObjectSetup_t
{
	FileRef		m_Filename;			// +0x00
	FileRef		m_SkinName;			// +0x0c
	ObjectCreateStruct	*m_pSetup;	// +0x18
} InternalObjectSetup;

DRESULT		cm_AddObjectToClientWorld(CClientMgr *pClientMgr, WORD objectID, InternalObjectSetup *pSetup,
				DObject **ppObject, BOOL bMove, BOOL bRotate);		// Client.exe 0xfeb0 (A,S) name
DRESULT		cm_RemoveObjectFromClientWorld(CClientMgr *pClientMgr, DObject *pObject);	// 0x10050 (A,S) name

HLOCALOBJ ci_CreateObject(ObjectCreateStruct *pStruct)
{
	InternalObjectSetup setup;
	DObject *pObject;

	setup.m_pSetup = pStruct;
	setup.m_Filename.m_FileType = FILE_CLIENTFILE;
	setup.m_Filename.m_pFilename = pStruct->m_Filename;
	setup.m_SkinName.m_pFilename = &pStruct->m_SkinName[0];
	setup.m_SkinName.m_FileType = FILE_CLIENTFILE;

	if(cm_AddObjectToClientWorld(g_pClientMgr, 0xFFFF, &setup, &pObject, DTRUE, DTRUE) != LT_OK)
		return DNULL;

	return pObject;
}

DRESULT ci_DeleteObject(HLOCALOBJ hObj)
{
	if(!hObj)
		RETURN_ERROR(1, ClientDE::DeleteObject, DE_INVALIDPARAMS);

	// Can only remove client-side objects.
	if(hObj->m_ObjectID != (WORD)-1)
		RETURN_ERROR(1, ClientDE::DeleteObject, DE_CANTREMOVESERVEROBJECT);

	return cm_RemoveObjectFromClientWorld(g_pClientMgr, hObj);
}

DRESULT ci_GetAttachments(HLOCALOBJ hObj, HLOCALOBJ *inList, DDWORD inListSize,
	DDWORD *outListSize, DDWORD *outNumAttachments)
{
	Attachment *pCur;
	DObject *pChild;

	if(!hObj || !inList || !outListSize || !outNumAttachments)
		RETURN_ERROR(1, ClientDE::GetAttachments, DE_INVALIDPARAMS);

	*outNumAttachments = 0;
	*outListSize = 0;

	pCur = hObj->m_Attachments;
	while(pCur)
	{
		pChild = cm_FindObject(g_pClientMgr, pCur->m_nChildID);
		if(pChild)
		{
			if(*outListSize < inListSize)
			{
				inList[*outListSize] = pChild;
				++(*outListSize);
			}

			++(*outNumAttachments);
		}

		pCur = pCur->m_pNext;
	}

	return LT_OK;
}


void ci_SetObjectPosAndRotation(HLOCALOBJ hObj, DVector *pPos, DRotation *pRotation)
{
	if(hObj && pPos && pRotation)
	{
		cm_MoveAndRotateObject(g_pClientMgr, hObj, pPos, pRotation);
	}
}


DRESULT		cm_ScaleObject(CClientMgr *pClientMgr, DObject *pObject, DVector *pNewScale);	// Client.exe 0x24b0 (A,S) name

DRESULT ci_GetObjectScale(HLOCALOBJ hObj, DVector *pScale)
{
	if(!hObj)
		RETURN_ERROR(1, ClientDE::GetObjectScale, DE_INVALIDPARAMS);

	VEC_COPY(*pScale, hObj->m_Scale);
	return LT_OK;
}

DRESULT ci_SetObjectScale(HLOCALOBJ hObj, DVector *pScale)
{
	if(!hObj)
		RETURN_ERROR(1, ClientDE::SetObjectScale, DE_INVALIDPARAMS);

	cm_ScaleObject(g_pClientMgr, hObj, pScale);
	return LT_OK;
}

// The image multiplies by 255.0f here too (constant Client.exe 0x7f528) [STRICT].
void ci_GetObjectColor(HLOCALOBJ hObject, float *r, float *g, float *b, float *a)
{
	if(!hObject)
		return;

	if(r)
		*r = (float)hObject->m_ColorR * 255.0f;
	if(g)
		*g = (float)hObject->m_ColorG * 255.0f;
	if(b)
		*b = (float)hObject->m_ColorB * 255.0f;
	if(a)
		*a = (float)hObject->m_ColorA * 255.0f;
}

void ci_SetObjectColor(HLOCALOBJ hObject, float r, float g, float b, float a)
{
	if(!hObject)
		return;

	hObject->m_ColorR = (unsigned char)(r * 255.0f);
	hObject->m_ColorG = (unsigned char)(g * 255.0f);
	hObject->m_ColorB = (unsigned char)(b * 255.0f);
	hObject->m_ColorA = (unsigned char)(a * 255.0f);
}


DDWORD ci_GetObjectFlags(HLOCALOBJ hObj)
{
	if(hObj)
		return hObj->m_Flags;
	else
		return 0;
}

void ci_SetObjectFlags(HLOCALOBJ hObj, DDWORD flags)
{
	if(hObj)
		hObj->m_Flags = flags;
}

DRESULT ci_GetObjectUserFlags(HLOCALOBJ hObj, DDWORD *pFlags)
{
	if(hObj && pFlags)
	{
		*pFlags = hObj->m_UserFlags;
		return LT_OK;
	}

	RETURN_ERROR(1, ClientDE::GetObjectUserFlags, DE_INVALIDPARAMS);
}

DRESULT ci_SetObjectUserFlags(HLOCALOBJ hObj, DDWORD flags)
{
	if(!hObj)
		RETURN_ERROR(1, ClientDE::SetObjectUserFlags, DE_INVALIDPARAMS);

	// Can only set them on client-side objects.
	if(hObj->m_ObjectID == (WORD)-1)
	{
		hObj->m_UserFlags = flags;
		return LT_OK;
	}

	RETURN_ERROR(1, ClientDE::SetObjectUserFlags, DE_ERROR);
}

DDWORD ci_GetObjectClientFlags(HLOCALOBJ hObj)
{
	if(hObj)
		return hObj->m_ClientFlags;
	else
		return 0;
}

void ci_SetObjectClientFlags(HLOCALOBJ hObj, DDWORD flags)
{
	if(hObj)
		hObj->m_ClientFlags = (WORD)flags;
}

void* ci_GetObjectUserData(HLOCALOBJ hObj)
{
	if(hObj)
		return hObj->m_pUserData;
	else
		return DNULL;
}

void ci_SetObjectUserData(HLOCALOBJ hObj, void *pData)
{
	if(hObj)
		hObj->m_pUserData = pData;
}

void ci_GetObjectPos(HLOCALOBJ hObj, DVector *pPos)
{
	if(hObj && pPos)
		VEC_COPY(*pPos, hObj->m_Pos);
}

void ci_SetObjectPos(HLOCALOBJ hObj, DVector *pPos)
{
	if(hObj && pPos && g_pClientMgr->m_pCurShell)
		cm_MoveObject(g_pClientMgr, hObj, pPos, DFALSE);
}

void ci_GetObjectRotation(HLOCALOBJ hObj, DRotation *pRotation)
{
	if(hObj && pRotation)
		ROT_COPY(*pRotation, hObj->m_Rotation);
}

void ci_SetObjectRotation(HLOCALOBJ hObj, DRotation *pRotation)
{
	if(hObj && pRotation)
		cm_RotateObject(g_pClientMgr, hObj, pRotation);
}

DDWORD ci_GetObjectType(HLOCALOBJ hObj)
{
	if(!hObj)
		return 0;

	return hObj->m_ObjectType;
	}


DRESULT ci_Get3DCameraPt(HLOCALOBJ hCamera, int sx, int sy, DVector *pOut)
{
	CameraInstance *pCamera = (CameraInstance*)hCamera;
	int left, top, right, bottom;
	float xAngle, yAngle, xCoord, yCoord, xScale, yScale;
	float halfWidth, halfHeight, centerX, centerY, wx, wy;
	DVector vRight;
	DVector vUp;
	DVector vForward;

	if(!pCamera || pCamera->m_ObjectType != OT_CAMERA || !pOut)
		RETURN_ERROR(1, Get3DCameraPt, DE_INVALIDPARAMS);

	if(pCamera->m_bFullScreen)
	{
		left = top = 0;
		right = g_RenderWidth;
		bottom = g_RenderHeight;
	}
	else
	{
		left = pCamera->m_Left;
		top = pCamera->m_Top;
		right = pCamera->m_Right;
		bottom = pCamera->m_Bottom;
	}

	if(sx < left || sx >= right || sy < top || sy >= bottom)
		RETURN_ERROR(1, Get3DCameraPt, DE_OUTSIDE);

	// Figure out the scaling value to scale the FOV to 90 degrees.
	xAngle = pCamera->m_xFov * 0.5f;
	yAngle = pCamera->m_yFov * 0.5f;

	// Find what x coordinate each angle intercepts the y=1 plane at.
	// A 45 degree angle intercepts at x=1.
	xCoord = 1.0f / (float)tan(MATH_HALFPI - xAngle);
	yCoord = 1.0f / (float)tan(MATH_HALFPI - yAngle);
	xScale = 1.0f / xCoord; // Scale to 45 degree angle to make it x=z.
	yScale = 1.0f / yCoord; // Scale to 45 degree angle to make it y=z.

	halfWidth = (float)((right - left) >> 1);
	halfHeight = (float)((bottom - top) >> 1);
	centerX = (float)left + halfWidth;
	centerY = (float)top + halfHeight;

	wx = (((float)sx - centerX) / halfWidth) / xScale;
	wy = -((((float)sy - centerY) / halfHeight) / yScale);

	quat_GetVectors((float*)&pCamera->m_Rotation, (float*)&vRight, (float*)&vUp, (float*)&vForward);
	VEC_MULSCALAR(*pOut, vRight, wx);
	VEC_ADDSCALED(*pOut, *pOut, vUp, wy);
	VEC_ADD(*pOut, *pOut, vForward);
	VEC_ADD(*pOut, *pOut, pCamera->m_Pos);
	return LT_OK;
}


void ci_GetCameraFOV(HLOCALOBJ hObj, float *pX, float *pY)
{
	CameraInstance *pCamera = (CameraInstance*)hObj;

	if(!pCamera || pCamera->m_ObjectType != OT_CAMERA || !pX || !pY)
		return;

	*pX = pCamera->m_xFov;
	*pY = pCamera->m_yFov;
}


void ci_SetCameraFOV(HLOCALOBJ hObj, float fovX, float fovY)
{
	CameraInstance *pCamera = (CameraInstance*)hObj;

	if(!pCamera || pCamera->m_ObjectType != OT_CAMERA)
		return;

	fovX = DCLAMP(fovX, (MATH_PI / 100.0f), (199.0f * (MATH_PI / 100.0f)));
	fovY = DCLAMP(fovY, (MATH_PI / 100.0f), (199.0f * (MATH_PI / 100.0f)));

	pCamera->m_xFov = fovX;
	pCamera->m_yFov = fovY;
}


void ci_GetCameraRect(HLOCALOBJ hObj, DBOOL *bFullscreen, int *left, int *top, int *right, int *bottom)
{
	CameraInstance *pCamera = (CameraInstance*)hObj;

	if(!pCamera || pCamera->m_ObjectType != OT_CAMERA || !bFullscreen || !left || !top || !right || !bottom)
		return;

	*bFullscreen = pCamera->m_bFullScreen;
	*left = pCamera->m_Left;
	*top = pCamera->m_Top;
	*right = pCamera->m_Right;
	*bottom = pCamera->m_Bottom;
}

void ci_SetCameraRect(HLOCALOBJ hObj, DBOOL bFullscreen, int left, int top, int right, int bottom)
{
	CameraInstance *pCamera = (CameraInstance*)hObj;

	if(!pCamera || pCamera->m_ObjectType != OT_CAMERA)
		return;

	pCamera->m_bFullScreen = bFullscreen;
	pCamera->m_Left = left;
	pCamera->m_Top = top;
	pCamera->m_Right = right;
	pCamera->m_Bottom = bottom;
}

DBOOL ci_GetCameraLightAdd(HLOCALOBJ hCamera, DVector *pAdd)
{
	CameraInstance *pCamera = (CameraInstance*)hCamera;

	if(!pCamera || pCamera->m_ObjectType != OT_CAMERA)
		return DFALSE;

	VEC_COPY(*pAdd, pCamera->m_LightAdd);
	return DTRUE;
}

DBOOL ci_SetCameraLightAdd(HLOCALOBJ hCamera, DVector *pAdd)
{
	CameraInstance *pCamera = (CameraInstance*)hCamera;

	if(!pCamera || pCamera->m_ObjectType != OT_CAMERA)
		return DFALSE;

	VEC_COPY(pCamera->m_LightAdd, *pAdd);
	return DTRUE;
}


DRESULT		ps_SetTexture(ParticleSystem *pSystem, CClientMgr *pClientMgr, char *pName);	// Client.exe 0x43180 (S)
void		ps_AddParticles(ParticleSystem *pSystem, DDWORD nParticles,
				DVector *pMinOffset, DVector *pMaxOffset, DVector *pMinVelocity, DVector *pMaxVelocity,
				DVector *pMinColor, DVector *pMaxColor, float minLifetime, float maxLifetime);	// 0x43280 (S)
void		ps_OptimizeParticles(ParticleSystem *pSystem);			// 0x43a40 (S)
BOOL		pg_Init(PolyGrid *pGrid, DDWORD width, DDWORD height, BOOL bHalfTriangles);	// 0x43b80 (S)
DRESULT		LoadSprite(CClientMgr *pClientMgr, FileRef *pFilename, struct Sprite_t **ppSprite);	// 0x58970 (A,S)
void		spr_InitTracker(struct SpriteTracker_t *pTracker, struct Sprite_t *pSprite);	// 0x63c60 (S)

DRESULT ci_SetupParticleSystem(HLOCALOBJ hObj, char *pTextureName, float gravityAccel, DDWORD flags, float particleRadius)
{
	ParticleSystem *pSystem = (ParticleSystem*)hObj;

	if(!pSystem || pSystem->m_ObjectType != OT_PARTICLESYSTEM || !pTextureName)
		RETURN_ERROR(1, SetupParticleSystem, DE_INVALIDPARAMS);

	pSystem->m_GravityAccel = gravityAccel;
	pSystem->m_PSFlags = flags;
	pSystem->m_ParticleRadius = particleRadius;

	if(ps_SetTexture(pSystem, g_pClientMgr, pTextureName) == LT_OK)
		return LT_OK;

	RETURN_ERROR(1, SetupParticleSystem, DE_NOTFOUND);
}

DRESULT ci_SetSoftwarePSColor(HLOCALOBJ hObj, float r, float g, float b)
{
	ParticleSystem *pSystem = (ParticleSystem*)hObj;

	if(pSystem && pSystem->m_ObjectType == OT_PARTICLESYSTEM)
	{
		pSystem->m_SoftwareR = (DBYTE)(r * 255.0f);
		pSystem->m_SoftwareG = (DBYTE)(g * 255.0f);
		pSystem->m_SoftwareB = (DBYTE)(b * 255.0f);
		return LT_OK;
	}

	RETURN_ERROR(1, ClientDE::SetSoftwarePSColor, DE_INVALIDPARAMS);
}

void ci_AddParticles(HLOCALOBJ hObj, DDWORD nParticles,
	DVector *pMinOffset, DVector *pMaxOffset, DVector *pMinVelocity, DVector *pMaxVelocity,
	DVector *pMinColor, DVector *pMaxColor, float minLifetime, float maxLifetime)
{
	ParticleSystem *pSystem = (ParticleSystem*)hObj;

	if(pSystem && pSystem->m_ObjectType == OT_PARTICLESYSTEM)
	{
		ps_AddParticles(pSystem, nParticles, pMinOffset, pMaxOffset, pMinVelocity, pMaxVelocity,
			pMinColor, pMaxColor, minLifetime, maxLifetime);
	}
}

DBOOL ci_GetParticles(HLOCALOBJ hObj, DEParticle **pHead, DEParticle **pTail)
{
	ParticleSystem *pSystem = (ParticleSystem*)hObj;

	if(pSystem && pSystem->m_ObjectType == OT_PARTICLESYSTEM)
	{
		*pHead = pSystem->m_ParticleHead.m_pNext;
		*pTail = &pSystem->m_ParticleHead;
		return DTRUE;
	}

	return DFALSE;
}

void ci_GetParticlePos(HLOCALOBJ hSystem, DEParticle *pParticle, DVector *pPos)
{
	if(pParticle && pPos)
		VEC_COPY(*pPos, ((PSParticle*)pParticle)->m_Pos);
}

void ci_SetParticlePos(HLOCALOBJ hSystem, DEParticle *pParticle, DVector *pPos)
{
	ParticleSystem *pSystem = (ParticleSystem*)hSystem;

	if(!pSystem || !pParticle || !pPos)
		return;

	VEC_COPY(((PSParticle*)pParticle)->m_Pos, *pPos);

	// Update the extents.
	if(pPos->x < pSystem->m_MinPos.x)	pSystem->m_MinPos.x = pPos->x;
	if(pPos->y < pSystem->m_MinPos.y)	pSystem->m_MinPos.y = pPos->y;
	if(pPos->z < pSystem->m_MinPos.z)	pSystem->m_MinPos.z = pPos->z;
	if(pPos->x > pSystem->m_MaxPos.x)	pSystem->m_MaxPos.x = pPos->x;
	if(pPos->y > pSystem->m_MaxPos.y)	pSystem->m_MaxPos.y = pPos->y;
	if(pPos->z > pSystem->m_MaxPos.z)	pSystem->m_MaxPos.z = pPos->z;

	++pSystem->m_nChangedParticles;
}

void ci_RemoveParticle(HLOCALOBJ hSystem, DEParticle *pParticle)
{
	ParticleSystem *pSystem = (ParticleSystem*)hSystem;
	PSParticle *pPSParticle = (PSParticle*)pParticle;

	if(!pSystem || !pParticle)
		return;

	if(pSystem->m_ObjectType != OT_PARTICLESYSTEM)
		return;

	pPSParticle->m_pPrev->m_pNext = pPSParticle->m_pNext;
	((PSParticle*)pPSParticle->m_pNext)->m_pPrev = pPSParticle->m_pPrev;
	sb_Free(pSystem->m_pParticleBank, pPSParticle);
	pSystem->m_nParticles--;
}

DRESULT ci_OptimizeParticles(HLOCALOBJ hSystem)
{
	ParticleSystem *pSystem = (ParticleSystem*)hSystem;

	if(pSystem && pSystem->m_ObjectType == OT_PARTICLESYSTEM)
	{
		ps_OptimizeParticles(pSystem);
		cm_MoveObject(g_pClientMgr, pSystem, &pSystem->m_Pos, DTRUE);
		return LT_OK;
	}

	RETURN_ERROR(1, ClientDE::OptimizeParticles, DE_INVALIDPARAMS);
}

DBOOL ci_SetupPolyGrid(HLOCALOBJ hObj, DDWORD width, DDWORD height, DBOOL bHalfTriangles)
{
	PolyGrid *pGrid = (PolyGrid*)hObj;

	if(!pGrid || pGrid->m_ObjectType != OT_POLYGRID)
		return DFALSE;

	return pg_Init(pGrid, width, height, bHalfTriangles);
}

DRESULT ci_SetPolyGridTexture(HLOCALOBJ hObj, char *pFilename)
{
	PolyGrid *pGrid = (PolyGrid*)hObj;
	FileRef ref;
	DRESULT dResult;

	if(!pGrid || pGrid->m_ObjectType != OT_POLYGRID)
	{
		RETURN_ERROR_PARAM(1, ClientDE::SetPolyGridTexture, DE_ERROR, "invalid PolyGrid");
	}

	ref.m_FileType = FILE_CLIENTFILE;
	ref.m_pFilename = pFilename;
	dResult = LoadSprite(g_pClientMgr, &ref, &pGrid->m_pSprite);
	if(dResult != LT_OK)
		return dResult;

	spr_InitTracker((struct SpriteTracker_t*)pGrid->m_SpriteTracker, pGrid->m_pSprite);
	return LT_OK;
}

DRESULT ci_SetPolyGridEnvMap(HLOCALOBJ hObj, char *pFilename)
{
	PolyGrid *pGrid = (PolyGrid*)hObj;
	FileRef ref;

	if(!pGrid || pGrid->m_ObjectType != OT_POLYGRID)
		RETURN_ERROR(0, SetPolyGridEnvMap, DE_INVALIDPARAMS);

	if(pFilename)
	{
		ref.m_FileType = FILE_CLIENTFILE;
		ref.m_pFilename = pFilename;
		pGrid->m_pEnvMap = cm_AddSharedTexture(g_pClientMgr, &ref);
		if(pGrid->m_pEnvMap)
		{
			return LT_OK;
		}
		else
		{
			RETURN_ERROR(1, SetPolyGridEnvMap, DE_NOTFOUND);
		}
	}
	else
	{
		pGrid->m_pEnvMap = DNULL;
		return LT_OK;
	}
}

DRESULT ci_GetPolyGridTextureInfo(HLOCALOBJ hObj, float *xPan, float *yPan, float *xScale, float *yScale)
{
	PolyGrid *pGrid = (PolyGrid*)hObj;

	if(pGrid && pGrid->m_ObjectType == OT_POLYGRID)
	{
		if(!xPan || !yPan || !xScale || !yScale)
			RETURN_ERROR(0, GetPolyGridTextureInfo, DE_INVALIDPARAMS);

		*xPan = pGrid->m_xPan;
		*yPan = pGrid->m_yPan;
		*xScale = pGrid->m_xScale;
		*yScale = pGrid->m_yScale;
		return LT_OK;
	}

	RETURN_ERROR_PARAM(1, ClientDE::GetPolyGridTextureInfo, DE_ERROR, "invalid PolyGrid");
}

DRESULT ci_SetPolyGridTextureInfo(HLOCALOBJ hObj, float xPan, float yPan, float xScale, float yScale)
{
	PolyGrid *pGrid = (PolyGrid*)hObj;

	if(pGrid && pGrid->m_ObjectType == OT_POLYGRID)
	{
		pGrid->m_xPan = xPan;
		pGrid->m_yPan = yPan;
		pGrid->m_xScale = xScale;
		pGrid->m_yScale = yScale;
		return LT_OK;
	}

	RETURN_ERROR_PARAM(1, ClientDE::SetPolyGridTextureInfo, DE_ERROR, "invalid PolyGrid");
}

DRESULT ci_GetPolyGridInfo(HLOCALOBJ hObj, char **pBytes, DDWORD *pWidth, DDWORD *pHeight, PGColor **pColorTable)
{
	PolyGrid *pGrid = (PolyGrid*)hObj;

	if(!pGrid || pGrid->m_ObjectType != OT_POLYGRID || !pBytes || !pWidth || !pHeight || !pColorTable)
		RETURN_ERROR(0, GetPolyGridInfo, DE_INVALIDPARAMS);

	*pBytes = pGrid->m_Data;
	*pWidth = pGrid->m_Width;
	*pHeight = pGrid->m_Height;
	*pColorTable = pGrid->m_ColorTable;
	return LT_OK;
}

DRESULT ci_FitPolyGrid(HLOCALOBJ hObj, DVector *pMin, DVector *pMax, DVector *pPos, DVector *pScale)
{
	PolyGrid *pGrid = (PolyGrid*)hObj;
	DVector vCenter;

	if(!pGrid || pGrid->m_ObjectType != OT_POLYGRID || !pMin || !pMax)
		RETURN_ERROR(1, ClientDE::FitPolyGrid, DE_INVALIDPARAMS);

	VEC_SUB(vCenter, *pMax, *pMin);
	VEC_MULSCALAR(vCenter, vCenter, 0.5f);
	VEC_ADD(vCenter, vCenter, *pMin);

	if(pPos)
		VEC_COPY(*pPos, vCenter);

	if(pScale)
	{
		float fH = (float)pGrid->m_Height * 0.5f;
		float dz = pMax->z - vCenter.z;
		pScale->x = (pMax->x - vCenter.x) / ((float)pGrid->m_Width * 0.5f);
		pScale->z = dz / fH;
		pScale->y = (pMax->y - vCenter.y) / 127.0f;
	}

	return LT_OK;
}


void ci_GetLightColor(HLOCALOBJ hObj, float *r, float *g, float *b)
{
	ci_GetObjectColor(hObj, r, g, b, DNULL);
}

void ci_SetLightColor(HLOCALOBJ hObject, float r, float g, float b)
{
	if(!hObject)
		return;

	ci_SetObjectColor(hObject, r, g, b, (float)hObject->m_ColorA * (1.0f / 255.0f));
}

float ci_GetLightRadius(HLOCALOBJ hObj)
{
	LightObject *pLight = (LightObject*)hObj;

	if(pLight->m_ObjectType == OT_LIGHT)
		return pLight->m_LightRadius;
	else
		return 1.0f;
}

void ci_SetLightRadius(HLOCALOBJ hObj, float radius)
{
	LightObject *pLight = (LightObject*)hObj;

	if(pLight->m_ObjectType != OT_LIGHT)
		return;

	if(radius > pLight->m_LightRadius)
	{
		pLight->m_LightRadius = radius;
		cm_RelocateObject(g_pClientMgr, pLight);
	}
	else
	{
		pLight->m_LightRadius = radius;
	}
}

DBOOL ci_GetContainerCode(HOBJECT hObj, D_WORD *pCode)
{
	ContainerObject *pContainer = (ContainerObject*)hObj;

	if(!pContainer || pContainer->m_ObjectType != OT_CONTAINER || !pCode)
		return DFALSE;

	*pCode = pContainer->m_ContainerCode;
	return DTRUE;
}


// Walks the BSP down to the leaf the point is in, collecting the client containers it is inside (Shogo Mac
// name; static, Client.exe 0xab90). Client objects precede the server's in the node lists: the walk goes
// backwards and stops at the first server object (serverde_impl.cpp's walks forward).
static DDWORD _RecurseAndFindContainers(FastNode_t *pNode, DVector *pPoint, HLOCALOBJ *pList, DDWORD maxListSize)
{
	DVector localPt;
	DDWORD nFound;
	DLink *pCur;
	ContainerObject *pContainer;
	DObject *pObj;
	float distSqr, radius;

	nFound = 0;
	while(1)
	{
		if(pNode->m_pNode->m_Flags & 3)
			return nFound;

		for(pCur=pNode->m_Objects.m_pPrev; pCur != &pNode->m_Objects; pCur=pCur->m_pPrev)
		{
			pObj = (DObject*)pCur->m_pData;
			if(pObj->sd)
				break;

			if(pObj->m_ObjectType == OT_CONTAINER)
			{
				pContainer = (ContainerObject*)pObj;
				if(pContainer->m_pWorldData)
				{
					distSqr = VEC_DISTSQR(*pPoint, pContainer->m_Pos);
					radius = pContainer->m_pWorldData->m_pOriginalBsp->m_RootNode->m_Radius;
					if(distSqr < radius*radius)
					{
						MatVMul_H(&localPt, &pContainer->m_BackTransform, pPoint);
						if(!ci_IsPointInsideBSP(pContainer->m_pWorldData->m_pWorldBsp->m_RootNode, &localPt))
						{
							pList[nFound] = pObj;
							nFound++;
							pObj->m_Flags |= FLAG_INTERNAL2;
							if(nFound >= maxListSize)
								return nFound;
						}
					}
				}
			}
		}

		pNode = pNode->m_Sides[DIST_TO_PLANE(*pPoint, *pNode->m_pNode->m_pPlane) > 0.0f];
	}
}

DDWORD ci_GetPointContainers(DVector *pPoint, HLOCALOBJ *pList, DDWORD maxListSize)
{
	if(!g_pClientMgr->m_pCurShell || !g_pClientMgr->m_pCurShell->m_pWorld || !pPoint || !pList || !maxListSize)
		return 0;

	return _RecurseAndFindContainers(CIWORLD(g_pClientMgr->m_pCurShell->m_pWorld)->m_pWorldBsp->m_FastRoot,
		pPoint, pList, maxListSize);
}

DRESULT ci_ClipSprite(HLOCALOBJ hObj, HPOLY hPoly)
{
	if(!hObj)
		return LT_ERROR;

	if(hObj->m_ObjectType != OT_SPRITE)
		return LT_ERROR;

	((SpriteInstance*)hObj)->m_ClipperPoly = hPoly;
	return LT_OK;
}

// The model-animation helpers (animtracker; Shogo Linux names). trk_GetCurAnim / trk_SetLooping are the
// inlines serverde_impl.cpp uses (OURS: trk_SetLooping's name).
void	trk_SetCurAnim(AnimTracker *pTracker, DDWORD iAnim, DBOOL bAllowTransition);	// Client.exe 0x1110 (S)
void	trk_Reset(AnimTracker *pTracker);								// 0x11b0 (S)
DBOOL	trk_IsStopped(AnimTracker *pTracker);							// 0x1080 (S)
void	cm_UpdateModelDims(CClientMgr *pClientMgr, ModelInstance *pInstance);	// 0x25f0 (S)

inline DDWORD trk_GetCurAnim(AnimTracker *pTracker)	{return pTracker->m_pCurAnim - pTracker->m_pModel->m_Anims;}

inline void trk_SetLooping(AnimTracker *pTracker, DBOOL bLooping)
{
	if(bLooping)
		pTracker->m_Flags |= AT_LOOPING;
	else
		pTracker->m_Flags &= ~AT_LOOPING;
}

void ci_SetModelAnimation(HLOCALOBJ hObj, DDWORD iAnim)
{
	if(hObj && hObj->m_ObjectType == OT_MODEL)
	{
		trk_SetCurAnim(&((ModelInstance*)hObj)->m_AnimTracker, iAnim, (hObj->m_Flags & FLAG_ANIMTRANSITION) != 0);
		cm_UpdateModelDims(g_pClientMgr, (ModelInstance*)hObj);
	}
}

DDWORD ci_GetModelAnimation(HLOCALOBJ hObj)
{
	if(hObj && hObj->m_ObjectType == OT_MODEL)
		return trk_GetCurAnim(&((ModelInstance*)hObj)->m_AnimTracker);

	return (DDWORD)-1;
}

DRESULT ci_ResetModelAnimation(HLOCALOBJ hObj)
{
	if(hObj && hObj->m_ObjectType == OT_MODEL)
	{
		trk_Reset(&((ModelInstance*)hObj)->m_AnimTracker);
		return LT_OK;
	}

	RETURN_ERROR(1, ClientDE::ResetModelAnimation, DE_ERROR);
}

DDWORD ci_GetModelPlaybackState(HLOCALOBJ hObj)
{
	if(hObj && hObj->m_ObjectType == OT_MODEL)
	{
		if(trk_IsStopped(&((ModelInstance*)hObj)->m_AnimTracker))
			return MS_PLAYDONE;
	}

	return 0;
}

DBOOL ci_GetModelLooping(HLOCALOBJ hObj)
{
	if(hObj && hObj->m_ObjectType == OT_MODEL)
		return (((ModelInstance*)hObj)->m_AnimTracker.m_Flags & AT_LOOPING) != 0;

	return DFALSE;
}

void ci_SetModelLooping(HLOCALOBJ hObj, DBOOL bLoop)
{
	if(hObj && hObj->m_ObjectType == OT_MODEL)
		trk_SetLooping(&((ModelInstance*)hObj)->m_AnimTracker, bLoop);
}


int ci_Parse(char *pCommand, char **pNewCommandPos, char *argBuffer, char **argPointers, int *nArgs)
{
	return cp_Parse(pCommand, pNewCommandPos, argBuffer, argPointers, nArgs);
}


void ci_Term()
{
	cis_Term();
}

// Native renderer/ClientDE console-variable callback; original ClientDE owner.
HCONSOLEVAR ci_GetConsoleVar(char *pName)
{
    return (HCONSOLEVAR)cc_FindConsoleVar(&g_ClientConsoleState,pName);
}
