// Shared native engine console descriptors and defaults. Reconstructed ordinary source.
// AVP2 src/shared/engine_vars.cpp ancestry; exact LT1 filename uncertain.
// Native Client/Server tables both have70rows, 20B each, same order/defaults.
// Global names use existing consuming declarations or sibling names; unknown names are hypotheses.
// long pointer casts follow the released console descriptor interface; existing int globals retain ABI spelling.
#include "bdefs.h"
#include "engine_vars.h"
#include "concommand.h"

char* g_CV_BindIP = 0;
char* g_CV_IP = 0;
int g_CV_CacheFiles = 1;
int g_CV_MeasurePackets = 0;
int g_CV_ShowCompressionRatio = 0;
int g_CV_SCompressPackets = 1;
int g_CV_STracePackets = 0;
int g_CV_DelimitPackets = 1;
int g_CV_SendBandwidth = 0;
int g_CV_ForceConsole = 0;
int g_CV_IPDevice = 0;
long g_CV_IPDebug = 0;
long g_CV_InputDebug = 0;
int g_CV_UpdateRate = 10;
long g_CV_InputRate = 0;
int g_CV_ForceRemote = 0;
int g_DebugLevel = 0;
int g_bShowRunningTime = 0;
int g_bNullRender = 0;
int g_bLocalDebug = 0;
int g_TransportDebug = 0;
int g_ClientSleepMS = 0;
int g_ShowTickCounts = 0;
int g_CV_ShowMemStats = 0;
int g_bPrediction = 0;
long g_bDebugStrings = 0;
int g_bDebugPackets = 0;
int g_bDoExtraObjectStuff = 0;
int g_bSoundShowCounts = 0;
int g_nSoundDebugLevel = 0;
int g_bErrorLog = 0;
int g_bAlwaysFlushLog = 0;
int g_CV_ShowFrameRate = 0;
int g_CV_NumConsoleLines = 6;
int g_ScreenWidth = 640;
int g_ScreenHeight = 480;
int g_bSoftware = 0;
int g_CV_BitDepth = 16;
int g_bMusicEnable = 1;
int g_bSoundEnable = 1;
int g_CV_AllowTimeout = 1;
int g_CV_ShowSphereFindTicks = 0;
int g_CV_ShowClassTicks = 0;
int g_CV_ShowGameTime = 0;
int g_bAutoDeactivate = 0;
long g_CV_JoystickDisable = 0;
int g_CV_ConnTroubleCount = 50;
int g_CV_ConnTroubleCount2 = 70;
int g_CV_ConnTroubleCount3 = 50;
int g_CV_TraceConsole = 0;
long g_CV_ShowFileAccess = 0;
int g_CV_FullLightScale = 0;
int g_CV_ForceClear = 0;
int g_CV_ModelTransitionMS = 200;
int g_CV_HighPriority = 0;
int g_CV_ShowConnStats = 0;
int g_CV_ShowPing = 0;
int g_CV_ShowThruput = 0;
int g_CV_MasterPaletteMode = 2;
DECommandVar* g_pNameVar = 0;
float g_CV_MaxFPS = 0.0f;
float g_CV_LightTableRes = 350.0f;
float g_CV_LatencySim = 0.0f;
float g_CV_DropRate = 0.0f;
float g_CV_FarZ = 10000.0f;
float g_fLodScale = 1.0f;
float g_CV_DebugMaxDims = 3000.0f;
float g_DebugMaxPos = 0.0f;
float g_CV_TimeScale = 1.0f;
float g_CV_AckTimeout = 1.5f;
// Globals of this unit with no console descriptor (Server.dll .data: g_CV_IPQueryTimeout 0x47c30 and g_ServerFPS
// 0x47ce0 inside this block; g_ReturnErrString 0x470d0 / g_EmptyString 0x4e924 beside g_DebugLevel, as in the
// unstripped Shogo Linux server.dll data layout). Values are the image's initial data.
float g_CV_IPQueryTimeout = 30.0f;
float g_ServerFPS = 30.0f;
char *g_ReturnErrString = "DE ERROR: %s returned %s (%s)";
char g_EmptyString[] = "";
// Console-command globals (AVP2 engine_vars.cpp defines all four). Images: g_bUpdateServer = 1 between
// g_CV_LightTableRes and g_CV_FarZ (Client 0x8778c, Server 0x47c54); g_SSFile "Screenshot" padded to 100 bytes
// (Client 0x877a8, Server 0x47c70). The vectors are constructed (0,0,0) by two dynamic initializers, ModelAdd
// first (Client 0x23180 -> .bss 0x490238, 0x231b0 -> 0x490228; Server 0xae9e -> 0x4ee10, 0xaebc -> 0x4ee00).
DVector g_ConsoleModelAdd(0.0f, 0.0f, 0.0f);
DVector g_ConsoleModelDirAdd(0.0f, 0.0f, 0.0f);
int g_bUpdateServer = 1;
char g_SSFile[100] = "Screenshot";

// OURS array identifier; native returns this exact descriptor table.
DEEngineVar g_EngineVars_OURS[] = {
    {"BindIP", 0, 0, 0, &g_CV_BindIP},
    {"IP", 0, 0, 0, &g_CV_IP},
    {"CacheFiles", 0, (long*)&g_CV_CacheFiles, 0, 0},
    {"MeasurePackets", 0, (long*)&g_CV_MeasurePackets, 0, 0},
    {"ShowCompression", 0, (long*)&g_CV_ShowCompressionRatio, 0, 0},
    {"SCompressPackets", 0, (long*)&g_CV_SCompressPackets, 0, 0},
    {"STracePackets", 0, (long*)&g_CV_STracePackets, 0, 0},
    {"DelimitPackets", 0, (long*)&g_CV_DelimitPackets, 0, 0},
    {"SendBandwidth", 0, (long*)&g_CV_SendBandwidth, 0, 0},
    {"ForceConsole", 0, (long*)&g_CV_ForceConsole, 0, 0},
    {"IPDevice", 0, (long*)&g_CV_IPDevice, 0, 0},
    {"IPDebug", 0, (long*)&g_CV_IPDebug, 0, 0},
    {"InputDebug", 0, (long*)&g_CV_InputDebug, 0, 0},
    {"UpdateRate", 0, (long*)&g_CV_UpdateRate, 0, 0},
    {"InputRate", 0, (long*)&g_CV_InputRate, 0, 0},
    {"ForceRemote", 0, (long*)&g_CV_ForceRemote, 0, 0},
    {"DebugLevel", 0, (long*)&g_DebugLevel, 0, 0},
    {"ShowRunningTime", 0, (long*)&g_bShowRunningTime, 0, 0},
    {"NullRender", 0, (long*)&g_bNullRender, 0, 0},
    {"LocalDebug", 0, (long*)&g_bLocalDebug, 0, 0},
    {"TransportDebug", 0, (long*)&g_TransportDebug, 0, 0},
    {"ClientSleepMS", 0, (long*)&g_ClientSleepMS, 0, 0},
    {"ShowTickCounts", 0, (long*)&g_ShowTickCounts, 0, 0},
    {"ShowMemStats", 0, (long*)&g_CV_ShowMemStats, 0, 0},
    {"Prediction", 0, (long*)&g_bPrediction, 0, 0},
    {"DebugStrings", 0, (long*)&g_bDebugStrings, 0, 0},
    {"DebugPackets", 0, (long*)&g_bDebugPackets, 0, 0},
    {"DoExtraObjectStuff", 0, (long*)&g_bDoExtraObjectStuff, 0, 0},
    {"DebugNumSounds", 0, (long*)&g_bSoundShowCounts, 0, 0},
    {"DebugSound", 0, (long*)&g_nSoundDebugLevel, 0, 0},
    {"ErrorLog", 0, (long*)&g_bErrorLog, 0, 0},
    {"AlwaysFlushLog", 0, (long*)&g_bAlwaysFlushLog, 0, 0},
    {"ShowFrameRate", 0, (long*)&g_CV_ShowFrameRate, 0, 0},
    {"NumConsoleLines", 0, (long*)&g_CV_NumConsoleLines, 0, 0},
    {"ScreenWidth", 0, (long*)&g_ScreenWidth, 0, 0},
    {"ScreenHeight", 0, (long*)&g_ScreenHeight, 0, 0},
    {"Software", 0, (long*)&g_bSoftware, 0, 0},
    {"BitDepth", 0, (long*)&g_CV_BitDepth, 0, 0},
    {"MusicEnable", 0, (long*)&g_bMusicEnable, 0, 0},
    {"SoundEnable", 0, (long*)&g_bSoundEnable, 0, 0},
    {"AllowTimeout", 0, (long*)&g_CV_AllowTimeout, 0, 0},
    {"ShowSphereFindTicks", 0, (long*)&g_CV_ShowSphereFindTicks, 0, 0},
    {"ShowClassTicks", 0, (long*)&g_CV_ShowClassTicks, 0, 0},
    {"ShowGameTime", 0, (long*)&g_CV_ShowGameTime, 0, 0},
    {"AutoDeactivate", 0, (long*)&g_bAutoDeactivate, 0, 0},
    {"JoystickDisable", 0, (long*)&g_CV_JoystickDisable, 0, 0},
    {"ConnTroubleCount", 0, (long*)&g_CV_ConnTroubleCount, 0, 0},
    {"ConnTroubleCount2", 0, (long*)&g_CV_ConnTroubleCount2, 0, 0},
    {"ConnTroubleCount3", 0, (long*)&g_CV_ConnTroubleCount3, 0, 0},
    {"TraceConsole", 0, (long*)&g_CV_TraceConsole, 0, 0},
    {"ShowFileAccess", 0, (long*)&g_CV_ShowFileAccess, 0, 0},
    {"FullLightScale", 0, (long*)&g_CV_FullLightScale, 0, 0},
    {"ForceClear", 0, (long*)&g_CV_ForceClear, 0, 0},
    {"ModelTransitionMS", 0, (long*)&g_CV_ModelTransitionMS, 0, 0},
    {"HighPriority", 0, (long*)&g_CV_HighPriority, 0, 0},
    {"ShowConnStats", 0, (long*)&g_CV_ShowConnStats, 0, 0},
    {"ShowPing", 0, (long*)&g_CV_ShowPing, 0, 0},
    {"ShowThruput", 0, (long*)&g_CV_ShowThruput, 0, 0},
    {"MasterPaletteMode", 0, (long*)&g_CV_MasterPaletteMode, 0, 0},
    {"Name", 0, 0, &g_pNameVar, 0},
    {"MaxFPS", &g_CV_MaxFPS, 0, 0, 0},
    {"LightTableRes", &g_CV_LightTableRes, 0, 0, 0},
    {"LatencySim", &g_CV_LatencySim, 0, 0, 0},
    {"DropRate", &g_CV_DropRate, 0, 0, 0},
    {"FarZ", &g_CV_FarZ, 0, 0, 0},
    {"LODScale", &g_fLodScale, 0, 0, 0},
    {"DebugMaxDims", &g_CV_DebugMaxDims, 0, 0, 0},
    {"DebugMaxPos", &g_DebugMaxPos, 0, 0, 0},
    {"TimeScale", &g_CV_TimeScale, 0, 0, 0},
    {"AckTimeout", &g_CV_AckTimeout, 0, 0, 0},
};

DEEngineVar* GetEngineVars()
{
    return g_EngineVars_OURS;
}

int GetNumEngineVars()
{
    return sizeof(g_EngineVars_OURS)/sizeof(g_EngineVars_OURS[0]);
}
