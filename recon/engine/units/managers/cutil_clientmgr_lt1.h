// Native C_Util client-manager API view. Seeded from the shared recovered LT1 layout.
// C_Util defines the genuine ShogoMac/native UpdateFrameRate member absent in the shared view.
// Other TU views remain independently recovered; no layout, flags or placement changes.
// clientmgr_lt1.h -- CClientMgr layout draft (LithTech 1.0, Blood II 2.1 Client.exe).
//
// RECONSTRUCTED HEADER DRAFT -- Blood II reconstruction project, seed pass "managers"; NOT original
// Monolith source. Staging only (build/seedpass/managers). Provenance tags as in servermgr_lt1.h:
//   [STRICT fn] offset used by a strictly matched function compiled from this header (Client.exe /O2)
//   [TRACK]     offset seen through a g_pClientMgr-typed register (scripts/seed_mgr_fields.py)
//   (A) AVP2-Reconstructed include/clientmgr.h name, (J) Jupiter clientmgr.h name,
//   (S) original symbol of the Shogo Mac (PEF, 2000-11) / Linux (ELF) sibling builds -- name/type only,
//   (R) released AppHeaders / RETURN_ERROR string, (ours) placeholder.
// Original TU of the functions using it: C_Util.cpp ((S): Mac Shogo traceback TU name; Blood II link
//   order puts it between bindmgr.cpp and classbind.cpp, which "C_Util" sorts into).

#ifndef __CLIENTMGR_LT1_H__
#define __CLIENTMGR_LT1_H__

#include "servermgr_lt1.h"       // DRecord, DObject, RECORDTYPE_LTOBJECT, shared engine types
#include "clientshell_de.h"      // (R) ClientShellDE (C function-pointer interface)

class CBindModuleType;             // bindmgr.h
struct ShellBindModule;             // shell binding (dsys_interface.cpp)
struct ClientFileMgr_t;             // (S) client file manager

struct MainWorld_t;                 // (S) type name (ic_ReadCompressWorldPosition mangling)

// CClientShell (vtable Client.exe 0x7f6c0 = {~CClientShell 0x10440, NewConnectionNotify 0x590a0,
// DisconnectNotify 0x590c0, HandleUnknownPacket 0x59100}: the CNetHandler interface, as CServerMgr).
class CClientShell : public CNetHandler     // (S) name (ClientShell.cpp)
{
public:
    virtual         ~CClientShell();                    // slot 0 [STRICT cm_ProcessError, EndShell]
    BOOL            BindWorlds();                       // Client.exe 0x115a0 (A, S) name; BOOL [ClientShell.cpp DoLoadWorld tests eax]
    void            UnbindWorlds();                     // Client.exe 0x11620 (A, S) name

    DObject*        GetClientObject();                  // Client.exe 0x5ce20 (A) name [clientde_impl ci_GetClientObject]

    // shellnet.cpp (Client.exe 0x590a0..0x5ce4f).
    virtual BOOL    NewConnectionNotify(CBaseConn *id, BOOL bIsLocal);                          // 0x590a0 (S)
    virtual void    DisconnectNotify(CBaseConn *id);                                            // 0x590c0 (S)
    virtual void    HandleUnknownPacket(CPacket *pPacket, DBYTE senderAddr[4], D_WORD senderPort); // 0x59100 (S)
    void            InitHandlers();                     // 0x59110 (S)
    DRESULT         ProcessPackets();                   // 0x5cc20 (S)
    void            SendGoodbye();                      // 0x5cd10 (S)
    DRESULT         DoLoadWorld(CPacket *pPacket, BOOL bLocal);     // 0x10db0 (S) CClientShell::DoLoadWorld(CPacket*, int)
    FileIDInfo*     GetClientFileIDInfo(D_WORD wFileID);            // 0x11830 (S)
    struct MainWorld_t* GetWorld()  {return m_pWorld;}             // (A) inline [shellnet: inline budget]
#ifdef __CLIENTSHELL_METHODS__      // OURS: TU-context guard (ClientShell.cpp, ClientMgr.cpp): named member-function
                                    //   declarations move the declaration-count windows of the other TUs
                    CClientShell();                     // 0x10380 (S)
    BOOL            Init(CClientMgr *pClientMgr);       // 0x104a0 (S)
    void            Term();                             // 0x104e0 (S)
    DRESULT         StartupClient(CBaseDriver *pDriver);    // 0x10620 (S)
    DRESULT         StartupLocal(StartGameRequest *pRequest, BOOL bHost, CBaseDriver *pServerDriver);   // 0x10630 (S)
    DRESULT         CreateServerMgr();                  // 0x10780 (S)
    DRESULT         Update();                           // 0x109b0 (S)
    void            SendCommandToServer(char *pCommand);    // 0x10c90 (S)
    void            SendPacketToServer(CPacket *pPacket);   // 0x10cf0 (S)
    void            RemoveAllObjects();                 // 0x10d10 (S)
    void            NotifyWorldClosing();               // 0x11450 (S)
    void            CloseWorlds();                      // 0x11480 (S)
#endif

    DBYTE           m_ColorTable[16];                   // +0x04 [shellnet UnpackObjectChange; ctor 0x10380: i*255/15] 4-bit color -> 8-bit (ours)
    DList           m_Worlds;                           // +0x14 [ClientShell.cpp DoLoadWorld/CloseWorlds: MainWorld_t +0xbc links] (ours)
    float           m_LastGameTime;                     // +0x24 [ClientShell.cpp Update] (A)
    float           m_GameTime;                         // +0x28 [clientde_impl ci_GetGameTime] (A)
    float           m_GameFrameTime;                    // +0x2c [clientde_impl ci_GetGameFrameTime] (A)
    float           m_ServerPeriodTrack;                // +0x30 [ClientShell.cpp DoLoadWorld] (A)
    float           m_ServerPeriod;                     // +0x34 [shellnet ReadEndPacket] (J)
    BYTE            m_Unk_038[0x40 - 0x38];
    CBaseDriver     *m_pDriver;                         // +0x40 [ClientShell.cpp StartupLocal] (A)
    CBaseConn       *m_HostID;                          // +0x44 [shellnet NewConnectionNotify] (A,J)
    WORD            m_ClientID;                         // +0x48 [clientde_impl ci_GetLocalClientID] (A)
    BYTE            m_Unk_04A[2];
    DDWORD          m_bLocal;                           // +0x4c [shellnet OnYourIDPacket: dword store] (A,J)
    CServerMgr      *m_pServerMgr;                      // +0x50 [ClientShell.cpp CreateServerMgr] (A)
    DStream         *m_pCTableStreams[2];               // +0x54 [shellnet OnCTablePacket] (ours)
    Huffman         *m_pCompressTables[2];              // +0x5c [shellnet OnCTablePacket, OnUpdatePacket_C] (ours)
    DLink           m_MovingObjects;                    // +0x64 [ClientShell.cpp ctor: tied off] (A)
    DLink           m_RotatingObjects;                  // +0x70 [ClientShell.cpp ctor: tied off] (A)
    DDWORD          m_bOnServer;                        // +0x7c [shellnet NewConnectionNotify] (A,J)
    BYTE            m_Unk_080[0x8c - 0x80];
    WORD            m_ClientObjectID;                   // +0x8c [shellnet GetClientObject; ctor = 0xffff] (A,J)
    BYTE            m_Unk_08E[0x90 - 0x8e];
    void            *m_pLastWorld;                      // +0x90 [ClientShell.cpp DoLoadWorld] FileIdentifier_t* (A)
    struct MainWorld_t *m_pWorld;                       // +0x94 [shellnet OnPortalFlagsPacket] (ours; A GetWorld())
    DDWORD          m_Unk_098;                          // +0x98 [ClientShell.cpp ctor = 0] (AVP2 m_Unknown74?)
    class CClientMgr *m_pClientMgr;                     // +0x9c [shellnet; CClientShell::Init 0x104a0] (A)
    BOOL            m_bWorldOpened;                     // +0xa0 [ClientShell.cpp NotifyWorldClosing] (A)
    DDWORD          m_KillTag;                          // +0xa4 [ClientShell.cpp ctor = 0] (A)
    int             m_ShellMode;                        // +0xa8 [clientde_impl ci_GetGameMode] (A)
    DObject         *m_pFrameClientObject;              // +0xac [STRICT CSoundMgr::Update; shellnet ReadPlaySound: listener position] (A,J) name
    HHASHTABLE      m_hFileIDTable;                     // +0xb0 [ClientShell.cpp Init: hs_CreateHashTable(100, 0)] (A)
};

class CSoundMgr;                    // (S) name; embedded at CClientMgr+0x284
class CMusicMgr;                    // (ours); embedded at CClientMgr+0x8c8 (AVP2 m_MusicMgr)
class DemoMgr                       // (S) name; embedded at CClientMgr+0x109c
{
public:
    void            StopDemo();                         // Client.exe 0x1dee0 (A) name
#ifdef __CLIENTSHELL_METHODS__      // OURS: TU-context guard (ClientMgr.cpp)
                    DemoMgr();                          // Client.exe 0x1dbe0 (S)
                    ~DemoMgr();                         // Client.exe 0x1dc00 (S)
    BOOL            IsConsoleUp();                      // Client.exe 0x1dc10 (S)
    DRESULT         StartRecord(char *pWorldName, char *pFilename);                 // 0x1dc90 (S)
    DRESULT         StartPlayback(char *pFilename, char *pWorldName, DDWORD maxLen); // 0x1dd70 (S)
    unsigned long   GatherInput(int *pChanges, int &nChanges, int *pOn, int &nOn, BOOL bClear);  // 0x1df60 (S)
    unsigned long   UpdateFrameTime();                  // Client.exe 0x1e250 (S)
    void            SetClientMgr(class CClientMgr *pClientMgr)  {m_pClientMgr = pClientMgr;}    // (S) inline
    void            IncFramesDrawn()                    {++m_nFramesDrawn;}                    // (S) inline
#endif

    DDWORD          m_nFramesDrawn;                     // +0x00 [ClientMgr.cpp cm_Render: (S) DemoMgr::IncFramesDrawn] (ours: name)
    DDWORD          m_Unk_04[2];
    class CClientMgr *m_pClientMgr;                     // +0x0c [ClientMgr.cpp cm_Init: (S) DemoMgr::SetClientMgr] (A)
    DDWORD          m_Unk_10[2];
    DDWORD          m_State;                            // +0x18 [ClientMgr.cpp ClearInput: (S) DemoMgr::GetState] DEMO_ (A)
};
struct SharedTexture;

struct ConsoleState_t;
struct InputMgr                     // (J,A) name: LT1 input driver interface (C function table); slot
{                                   //   offsets = AVP2 include/input.h, verified by clientde_impl users
    BOOL            (*Init)(InputMgr *pMgr, struct ConsoleState_t *pState);                         // 0x00 (A)
    void            (*Term)(InputMgr *pMgr);                                                        // 0x04 (A)
    BOOL            (*IsInitted)(InputMgr *pMgr);                                                   // 0x08 (A)
    void            (*ListDevices)(InputMgr *pMgr);                                                 // 0x0c (A)
    void            (*PlayJoystickEffect)(InputMgr *pMgr, char *pEffectName, float x, float y);     // 0x10 [clientde_impl]
    void            (*ReadInput)(InputMgr *pMgr, BYTE *pActionsOn, float axisOffsets[3]);           // 0x14 (A)
    BOOL            (*FlushInputBuffers)(InputMgr *pMgr);                                           // 0x18 (A)
    DRESULT         (*ClearInput)();                                                                // 0x1c (A)
    void            (*AddAction)(InputMgr *pMgr, char *pActionName, int actionCode);                // 0x20 (A)
    BOOL            (*EnableDevice)(InputMgr *pMgr, char *pDeviceName);                             // 0x24 [clientde_impl]
    BOOL            (*ClearBindings)(InputMgr *pMgr, char *pDeviceName, char *pTriggerName);        // 0x28 (A)
    BOOL            (*AddBinding)(InputMgr *pMgr, char *pDeviceName, char *pTriggerName,
                        char *pActionName, float rangeLow, float rangeHigh);                        // 0x2c (A)
    BOOL            (*ScaleTrigger)(InputMgr *pMgr, char *pDeviceName, char *pTriggerName, float scale);  // 0x30 (A; LT1 args unknown)
    DeviceBinding*  (*GetDeviceBindings)(DDWORD nDevice);                                           // 0x34 [clientde_impl]
    void            (*FreeDeviceBindings)(DeviceBinding *pBindings);                                // 0x38 [clientde_impl]
    BOOL            (*StartDeviceTrack)(InputMgr *pMgr, DDWORD nDevices, DDWORD nBufferSize);       // 0x3c [clientde_impl]
    BOOL            (*TrackDevice)(DeviceInput *pInputArray, DDWORD *pnInOut);                      // 0x40 [clientde_impl]
    BOOL            (*EndDeviceTrack)();                                                            // 0x44 [clientde_impl]
    DeviceObject*   (*GetDeviceObjects)(DDWORD nDeviceFlags);                                       // 0x48 [clientde_impl]
    void            (*FreeDeviceObjects)(DeviceObject *pList);                                      // 0x4c [clientde_impl]
    BOOL            (*GetDeviceName)(DDWORD nDeviceType, char *pStrBuffer, DDWORD nBufferSize);     // 0x50 [clientde_impl]
    BOOL            (*IsDeviceEnabled)(char *pDeviceName);                                          // 0x54 [clientde_impl]
};

DRESULT     cm_SetupError(CClientMgr *pClientMgr, DRESULT theError, ...);      // 0x1d90 (S); declared here for the
                                                                               // inline SetupError (the declaration below is
                                                                               // kept: shellnet OnPacketGroupPacket's operand
                                                                               // order follows the declaration count)
class CClientMgr
{
public:
    DRESULT     ClearInput();                                           // 0xf160 (A) name [clientde_impl ci_ClearInput]
    DRESULT     StartShell(StartGameRequest *pRequest);                 // 0xe4c0 (A,S) name [clientde_impl ci_StartGame]
    void        ForwardCommandChanges(int *pChanges, int nChanges);    // 0x1f00 [STRICT] (S) name
    void        OnEnterWorld(CClientShell *pShell);                     // 0xe480 [STRICT] (S)
    void        OnExitWorld(CClientShell *pShell);                      // 0xe4a0 [STRICT] (S)
    void        EndShell();                                             // 0xea60 [STRICT] (S)
    DRESULT     AppInitMusic(char *pMusicDLL);                          // 0xea90 (A) name; DRESULT [ClientMgr.cpp: 32-bit returns]; ci_InitMusic tests al
    void        AppTermMusic();                                         // 0xec00 [STRICT] (S)
    BOOL        BindClientShellWorlds();                                // 0xec10 [STRICT] (S)
    void        UnbindClientShellWorlds();                              // 0xec30 [STRICT] (S)
    void        BindSharedTextures();                                   // 0xec40 [STRICT] (S)
    void        UnbindSharedTextures();                                 // 0xec90 [STRICT] (S)
    void        TermConsole();                                          // 0xed10 [STRICT] (S)
    void        SetupGlobals();                                         // 0xed20 [STRICT] (ours; Mac order: ClientMgrEntry)
    DRESULT     SetupError(DRESULT theError)    {return cm_SetupError(this, theError);}   // (A) name
    void        SetupPacket(CPacket *pPacket);                          // 0xf980 (S) [shellnet: LMessageHelper into the packet's message]
    DRESULT     PlaySound(PlaySoundInfo *pPlaySoundInfo, struct FileRef_t *pFileRef, float fOffsetTime);   // 0xf1e0 (S)
#ifdef __CLIENTSHELL_METHODS__  // OURS: TU-context guard (ClientShell.cpp, ClientMgr.cpp)
    void        UpdateFrameRate(); // Native C_Util method atClient.exe0x1f60, ShogoMac identity.
    void        UpdateObjects();                                        // 0x1970 (S) [C_Util.cpp]
    void        ForwardMessagesToScript();                              // 0x1e60 (S) [C_Util.cpp]
    void        SendUpdateUnGuaranteed(CNetMgr *pNetMgr, CBaseConn *idSendTo, int *pCommands, int nCommands);  // 0x1600 (S) [C_Util.cpp]
                ~CClientMgr();                                          // 0xf6d0 (S)
    DRESULT     Init(char **resTrees, DDWORD nResTrees, char *pConfigFile);    // 0xe0b0 (S)
    void        TermClientShellDE();                                    // 0xe3c0 (S)
    void        InitConsole();                                          // 0xecc0 (S)
    DRESULT     Update();                                               // 0xee20 (S)
    void        ProcessAllInput(BOOL bForceClear);                      // 0xf0c0 (S)
    void        ShowDrawSurface(int bDrawConsole);                      // 0xf190 (S)
    void        UpdateAllSounds(float fFrameTime);                      // 0xf2a0 (S)
    CPacket*    GetPacket();                                            // 0xf930 (S)
#else
    CPacket*    GetPacket();                                            // 0xf930 (S) [clientde_impl StartMessage, StartHMessageWrite]
#ifdef __CLIENTDE_IMPL_CPP__    // OURS: TU-context guard (one more member declaration here costs shellnet.cpp OnUpdatePacket)
    void        ShowDrawSurface(int bDrawConsole);                      // 0xf190 (S) [clientde_impl ci_FlipScreen] (argument name ours)
#endif
#endif

    void            *m_pMessageHelper;          // +0x000 CLMessageHelper* [ClientMgr.cpp cm_Init, GetPacket] (S type name)
    void            *m_pClientDE;               // +0x004 ClientDE* [STRICT dsi_InitClientShellDE: CreateClientShell arg] (A)
    MotionInfo      m_MotionInfo;               // +0x008 [ClientMgr.cpp cm_Init: inline MotionInfo ctor; clientde_impl Eng_CPhysicsLT::UpdateMovement, Get/SetGlobalForce] (A m_MotionState; S MotionInfo)
    void            *m_pCollisionInfo;          // +0x048 CollisionInfo* [ClientMgr.cpp Init = NULL] (A)
    SMoveAbstract   *m_MoveAbstract;            // +0x04c [ClientMgr.cpp cm_Init: new(8); clientde_impl Eng_CPhysicsLT::MoveObject] (A); (S) type CMoveAbstract* (moveobject.h's MoveState takes SMoveAbstract*)
    CNetMgr         m_NetMgr;                   // +0x050 [shellnet ProcessPackets, SendGoodbye] (A,J)
    CBindModuleType *m_hClientResourceModule;   // +0x124 [STRICT dsi_InitClientShellDE: cres.dll; ci_FormatString] (A,J)
    struct ShellBindModule *m_hShellModule;     // +0x128 [STRICT dsi_InitClientShellDE: cshell.dll] (A,J)
    ClientShellDE   *m_pClientShell;            // +0x12c [STRICT cm_ProcessError, ForwardCommandChanges] (A)
    char            m_ErrorString[MAX_ERRORSTRING_LEN+1];  // +0x130 [STRICT cm_SetupError] (A)
    BYTE            m_Unk_25D[0x260 - 0x25d];
    DVector         m_vUnk260;                  // +0x260 [ClientMgr.cpp cm_Init = 0; cm_Render: SceneDesc +0x44] (A m_vUnknown754)
    DVector         m_vUnk26C;                  // +0x26c [ClientMgr.cpp cm_Init = 0; cm_Render: SceneDesc +0x38] (A m_vUnknown760)
    DVector         m_GlobalLightScale;         // +0x278 [clientde_impl ci_GetGlobalLightScale] (A)
#ifdef __CLIENTMGR_IMPL__           // OURS: TU-context guard (ClientMgr.cpp): the members with constructors
    CSoundMgr       m_SoundMgr;                 // +0x284 [ClientMgr.cpp cm_Init: CSoundMgr ctor 0x60760]
#else
    BYTE            m_SoundMgr[0x8c8 - 0x284];  // +0x284 [STRICT GetSoundMgr] CSoundMgr (S type name)
#endif
    BYTE            m_MusicMgr[0x934 - 0x8c8];  // +0x8c8 [STRICT GetMusicMgr] (A) m_MusicMgr: SMusicMgr (musicmgr.h, 0x6c bytes)
#ifdef __CLIENTMGR_IMPL__
    char            m_MusicDLLName[256];        // +0x934 [ClientMgr.cpp AppInitMusic, cm_Init] (A)
    DLink           m_Models;                   // +0xa34 [ClientMgr.cpp cm_Init: dl_TieOff; ~CClientMgr: FreeModelList] (J)
#else
    char            m_MusicDLLName[0xa30 - 0x934];
    DList           m_Models;                   // +0xa30 [shellnet OnPreloadListPacket: Model_t::m_Link list] (J) (the head is +0xa34)
#endif
    DList           m_Sprites;                  // +0xa40 [ClientMgr.cpp cm_Init, ~CClientMgr: FreeSpriteList] (A)
    DList           m_SharedTextures;           // +0xa50 [STRICT BindSharedTextures] (A)
    ObjectMgr       m_ObjectMgr;                // +0xa60 [shellnet: attachments, model list] (A)
    StructBank      m_FileIDInfoBank;           // +0xc78 [ClientShell.cpp Term, GetClientFileIDInfo] (A)
#ifdef __CLIENTMGR_IMPL__
    ObjectBank<SharedTexture> m_SharedTextureBank;  // +0xc94 [ClientMgr.cpp cm_Init: sb_Init(.., 0x24, 32), Init(64, 64)] (A)
#else
    BYTE            m_Unk_C94[0xcb4 - 0xc94];
#endif
    WORD            m_SkyObjects[MAX_SKYOBJECTS];   // +0xcb4 [shellnet OnSkyDef] (A)
    D_WORD          m_nSkyObjects;              // +0xcf0 [ClientMgr.cpp cm_Init = 0] (A)
    D_WORD          m_Unk_CF2;
    SkyDef          m_SkyDef;                   // +0xcf4 [shellnet OnSkyDef] (A)
    DObject         *m_pWorldObject;            // +0xd24 [ClientMgr.cpp cm_Init: om_CreateObject; ClientShell.cpp DoLoadWorld: WorldBsp +0xd8; clientde_impl Eng_CPhysicsLT::GetWorldObject] (ours)
    void            *m_pSurfaceEffects;         // +0xd28 [ClientShell.cpp clienthack_GetEffects, DoLoadWorld] SurfaceEffectReg list (A)
    DRecord         *m_ObjectMap;               // +0xd2c [STRICT cm_AddToObjectMap .. cm_FindRecord] (A)
    DDWORD          m_ObjectMapSize;            // +0xd30 [STRICT] (A)
    RateTracker     m_FPSTracker;               // +0xd34 [ClientMgr.cpp Update: "FPS: %.2f" GetRate()] (ours: name)
    float           m_LastTime;                 // +0xd40 [ClientMgr.cpp cm_Init = 0] (A)
    float           m_FrameTime;                // +0xd44 [clientde_impl ci_GetFrameTime] (A)
    float           m_CurTime;                  // +0xd48 [clientde_impl ci_GetTime] (A)
    DDWORD          m_Unk_D4C;                  // +0xd4c [ClientMgr.cpp cm_Init = 0]
    void            *m_SurfaceSprites;          // +0xd50 [ClientShell.cpp SetWorldBspTexturePointers] SurfaceSprite list (A)
    ConsoleState    m_ConsoleState;             // +0xd54 [shellnet OnConsoleVar] (A)
    BYTE            m_Commands[2][255];         // +0xda0 [STRICT ForwardCommandChanges] (A)
    BYTE            m_Unk_F9E[2];
    DDWORD          m_iCurInputSlot;            // +0xfa0 [STRICT ForwardCommandChanges] (A)
    BYTE            m_Unk_FA4[0xfe4 - 0xfa4];
    DDWORD          m_nLastCommands;            // +0xfe4 [ClientMgr.cpp cm_OnEnterServer = 0] (A)
    DDWORD          m_TimeSinceUpdate;          // +0xfe8 [ClientMgr.cpp cm_Init = 0] (A)
    DBYTE           m_LastUpdateRate;           // +0xfec [ClientMgr.cpp Init = 10] (A)
    BYTE            m_Unk_FED[3];
    float           m_AxisOffsets[3];           // +0xff0 [clientde_impl ci_GetAxisOffsets] (A)
    InputMgr        *m_InputMgr;                // +0xffc [clientde_impl ci_PlayJoystickEffect] (A)
    CClientShell    *m_pCurShell;               // +0x1000 [STRICT cm_ProcessError] (A)
    DDWORD          m_Unk_1004;
    DDWORD          m_Unk_1008;                 // +0x1008 [ClientMgr.cpp cm_Init = 0]
    BOOL            m_bCanSaveConfigFile;       // +0x100c [ClientMgr.cpp Init, cm_SaveAutoConfig] (A)
    BOOL            m_bInputState;              // +0x1010 [clientde_impl ci_SetInputState] (A)
    BOOL            m_bTrackingInputDevices;    // +0x1014 [clientde_impl ci_StartDeviceTrack] (A)
    SharedTexture   *m_pMasterPalette;          // +0x1018 [ClientMgr.cpp cm_SetMasterPalette] (ours: name)
    DDWORD          m_Unk_101C[6];              // +0x101c [ClientMgr.cpp cm_Init: zeroed]
    void            *m_ModelHookFn;             // +0x1034 [ClientMgr.cpp TermClientShellDE, cm_Render] ModelHookFn (A)
    void            *m_ModelHookUser;           // +0x1038 (A)
    BOOL            m_bRendering;               // +0x103c [ClientMgr.cpp cm_Render] (A)
    BOOL            m_bNotifyRemoves;           // +0x1040 [ClientMgr.cpp cm_Init, ~CClientMgr] (A)
    struct ClientFileMgr_t *m_hFileMgr;         // +0x1044 [STRICT _GetOrCopyClientFile; ci_GetFileList] (A,J); type name (S)
    char            *m_ResTrees[20];            // +0x1048 [ClientShell.cpp StartupLocal: AddResources] (A)
    DDWORD          m_nResTrees;                // +0x1098 [ClientShell.cpp StartupLocal] (A)
    DemoMgr         m_DemoMgr;                  // +0x109c [STRICT EndShell] (A)
};

LT1_CHECKOFFSET(CClientMgr, m_pClientShell, 0x12c)
LT1_CHECKOFFSET(CClientMgr, m_ObjectMap, 0xd2c)
LT1_CHECKOFFSET(CClientMgr, m_pCurShell, 0x1000)

DRESULT     cm_SetupError(CClientMgr *pClientMgr, DRESULT theError, ...);      // 0x1d90 (S)
DRESULT     cm_ProcessError(CClientMgr *pClientMgr, DRESULT theError);         // 0x1dc0 (S)
void        cm_AddToObjectMap(CClientMgr *pClientMgr, WORD id);                // 0x2380 (S)
void        cm_ClearObjectMapEntry(CClientMgr *pClientMgr, WORD id);           // 0x2410 (S)
DObject*    cm_FindObject(CClientMgr *pClientMgr, WORD id);                    // 0x2450 (S)
DRecord*    cm_FindRecord(CClientMgr *pClientMgr, WORD id);                    // 0x2480 (S)

extern CClientMgr   *g_pClientMgr;              // Client.exe 0x8f918 [STRICT SetupGlobals] (J,A) name
extern CClientMgr   *g_pClientMgr2;             // Client.exe 0x90044 [STRICT SetupGlobals] (ours)
CSoundMgr*  GetSoundMgr();                      // 0xdfb0 [STRICT] (S)
CMusicMgr*  GetMusicMgr();                      // 0xdfc0 [STRICT] (S)
extern ObjectBank<DLink> g_DLinkBank;           // Client.exe 0x8f8f8 [STRICT ClientMgr.cpp $E] (J)

// Renderer glue (g_Render, the RenderStruct; LT1 layout not recovered here: absolute globals).
extern BOOL g_RenderInitted;                    // Client.exe 0x91194 (ours; AVP2 g_Render.m_bInitted)
extern void (*g_RenderReadConsoleVariables)();  // Client.exe 0x9122c (ours; AVP2 g_Render.ReadConsoleVariables)
void        r_BindTexture(SharedTexture *pTexture);         // 0x45780 (A,S name; LT1 has one argument)
void        r_UnbindTexture(SharedTexture *pTexture);       // 0x457a0 (A,S)
void        cm_OnTextureBound(CClientMgr *pClientMgr);      // folded empty function 0x20b40 (A) name
void        music_TermDriver();                             // 0x3e8a0 (A) name
void        con_Term(BOOL bFull);                           // 0x16120 (A) name

// Other TUs.
DRESULT     r_TermRender(CClientMgr *pClientMgr, int bFull);                   // 0x45650 (S name; arg ours)
DRESULT     dsi_DoErrorMessage(char *pMsg);                                    // 0x224c0 (S)
void        dsi_OnClientShutdown(char *pMsg);                                  // 0x22410 (S)

#endif  // __CLIENTMGR_LT1_H__
