// Reconstructed source, not original Monolith source.
// OURS engine console variable declarations. Original header name unknown.
// A marks names from AVP2.
#ifndef ENGINE_ENGINE_VARS_H
#define ENGINE_ENGINE_VARS_H


#include "concommand.h"

int GetNumEngineVars();
extern int g_bForceRemote;  // 0x4ee6c "ForceRemote"
extern int g_nConsoleLines;  // Client.exe 0x4877a0 "NumConsoleLines"
extern int g_bShowMemStats;  // Client.exe 0x4902c4 "ShowMemStats"

extern DVector g_ConsoleModelAdd;  // Client.exe 0x490238 (A) name
extern DVector g_ConsoleModelDirAdd;  // Client.exe 0x490228 (A) name
extern char g_SSFile[];
extern int g_bUpdateServer;  // Client.exe 0x48778c (A) name (console variable UpdateServer)

extern int		g_CV_ForceConsole;  // Client.exe 0x49025c "ForceConsole"
extern int		g_CV_FullLightScale;  // Client.exe 0x490280 "FullLightScale" (A) name
extern int		g_ClientSleepMS;  // Client.exe 0x4902bc "ClientSleepMS" (A) name
extern int		g_bMusicEnable;  // Client.exe 0x48780c "MusicEnable" (A) name
extern int		g_bSoundEnable;  // Client.exe 0x487810 "SoundEnable" (A) name
extern int		g_bShowFPSCount;  // Client.exe 0x4902e8 "ShowFrameRate"
extern float	g_CV_MaxFPS;  // Client.exe 0x490268 "MaxFPS"
extern int		g_bDebugNumSounds;  // Client.exe 0x4902d4 "DebugNumSounds" (A) name
extern int g_CV_TraceConsole;
extern DEEngineVar *GetEngineVars();
extern int g_bErrorLog;  // Client.exe VA 0x4902dc. Name from related source.
extern int g_bAlwaysFlushLog;  // Client.exe VA 0x4902e0. Name from related source.
extern int  g_CV_ShowClassTicks;  // Server.dll 0x4eed4 (A name; console variable)
extern int      g_CV_ShowCompressionRatio;  // Server.dll 0x4ee24 (OURS: name)
extern int      g_CV_ShowGameTime;  // Server.dll 0x4eed0 (A name)
extern int      g_CV_ShowSphereFindTicks;  // Server.dll 0x4eed8 (A name)
extern float    g_ServerTimeScale;  // Server.dll 0x47ce4 (A name)
extern int  g_CV_CacheFiles;  // Server.dll 0x47c20 (A) name

extern char *g_CV_BindIP;
extern char *g_CV_IP;
extern float g_CV_IPQueryTimeout;

#endif
