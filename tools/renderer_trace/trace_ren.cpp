// trace_ren.cpp -- diagnostic forwarding renderer for the LithTech 1 (Blood II 2.1) .ren ABI.
//
// OURS. Not part of the reconstruction and never linked into a strict-verified unit. Opt-in diagnostic:
// the engine loads trace.ren like any renderer (autoexec.cfg "RenderDLL" "trace.ren"); trace.ren loads the real
// renderer named in trace_ren.ini (default d3d.ren) from its own directory and forwards every call to it.
//
// Forwarding design (see README.md):
//  * RenderDLLSetup calls the real RenderDLLSetup on the engine's RenderStruct first, then (tracing enabled)
//    saves the 34 renderer slots and the 13 engine callbacks and replaces them with thunks.
//  * Each thunk is a naked x86 stub: it calls trace_pre() with the slot index and the caller's stack, then
//    tail-transfers to the real function with the caller's stack untouched (any arity, varargs included).
//    To observe the return value it swaps the return address through a per-thread shadow stack; post_entry
//    restores eax/edx and, for float-returning callbacks, st(0) before returning to the original caller.
//  * The real renderer's calls through the RenderStruct (to engine callbacks, or to its own slots) therefore
//    reach the thunks too; trace_pre records the nesting depth. Thunks always call the saved real pointer,
//    never the RenderStruct, so forwarding cannot recurse.
//  * Term's post-hook restores the engine callbacks in the RenderStruct before control returns to the engine,
//    and DLL_PROCESS_DETACH restores them again if they still point here, so no RenderStruct pointer can
//    reference unloaded trace.ren code. The engine always follows Term with FreeLibrary, so the real renderer is
//    released in Term's post-hook (outside the loader lock); DLL_PROCESS_DETACH releases it if Term never ran.
//  * max_fps (default 60) paces SwapBuffers: LithTech 1 clamps the server frame time to >= 10 ms, so an uncapped
//    run above 100 fps advances the game faster than real time and distorts every behavioural comparison.
//  * level 0: no thunks at all (pure pass-through: the engine calls the real slots directly).
//
// Structured reads of engine/renderer memory use the canonical layouts in the native renderer and world headers
// and are guarded by SEH (an unreadable pointer becomes "null"/"bad" in the log, never a crash).
// Output: JSON lines (one record per line). No asset content is written: textures and worlds are identified by
// file name, objects by pointer + object id.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <ctype.h>
#include "render_layout.h"
#include "r_model.h"
#include "r_world_model.h"
#include "world_bsp_lt1.h"

#if !defined(_M_IX86)
#error trace.ren must be built for 32-bit x86 (the LithTech 1 .ren ABI is 32-bit only)
#endif

// ----------------------------------------------------------------------------------------------- call table
enum {
    LT1RS_Init = (offsetof(RenderStruct, Init) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_Term = (offsetof(RenderStruct, Term) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_SetSoftSky = (offsetof(RenderStruct, SetSoftSky) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_BindTexture = (offsetof(RenderStruct, BindTexture) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_UnbindTexture = (offsetof(RenderStruct, UnbindTexture) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_QueryDeletePalette = (offsetof(RenderStruct, QueryDeletePalette) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_SetMasterPalette = (offsetof(RenderStruct, SetMasterPalette) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_CreateContext = (offsetof(RenderStruct, CreateContext) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_DeleteContext = (offsetof(RenderStruct, DeleteContext) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_Clear = (offsetof(RenderStruct, Clear) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_Start3D = (offsetof(RenderStruct, Start3D) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_End3D = (offsetof(RenderStruct, End3D) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_IsIn3D = (offsetof(RenderStruct, IsIn3D) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_StartOptimized2D = (offsetof(RenderStruct, StartOptimized2D) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_EndOptimized2D = (offsetof(RenderStruct, EndOptimized2D) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_IsInOptimized2D = (offsetof(RenderStruct, IsInOptimized2D) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_RenderScene = (offsetof(RenderStruct, RenderScene) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_RenderCommand = (offsetof(RenderStruct, RenderCommand) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_GetHook = (offsetof(RenderStruct, GetHook) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_SwapBuffers = (offsetof(RenderStruct, SwapBuffers) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_GetInfoFlags = (offsetof(RenderStruct, GetInfoFlags) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_GetBufferFormat = (offsetof(RenderStruct, GetBufferFormat) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_CreateSurface = (offsetof(RenderStruct, CreateSurface) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_DeleteSurface = (offsetof(RenderStruct, DeleteSurface) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_GetSurfaceInfo = (offsetof(RenderStruct, GetSurfaceInfo) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_LockSurface = (offsetof(RenderStruct, LockSurface) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_UnlockSurface = (offsetof(RenderStruct, UnlockSurface) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_OptimizeSurface = (offsetof(RenderStruct, OptimizeSurface) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_UnoptimizeSurface = (offsetof(RenderStruct, DeoptimizeSurface) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_LockScreen = (offsetof(RenderStruct, LockScreen) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_UnlockScreen = (offsetof(RenderStruct, UnlockScreen) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_BlitToScreen = (offsetof(RenderStruct, BlitToScreen) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_MakeScreenShot = (offsetof(RenderStruct, MakeScreenShot) - offsetof(RenderStruct, Init)) / sizeof(void *),
    LT1RS_ReadConsoleVariables = (offsetof(RenderStruct, ReadConsoleVariables) - offsetof(RenderStruct, Init)) / sizeof(void *),
};
enum {
    NUM_CALLBACKS = offsetof(RenderStruct, m_Width) / sizeof(void *),
    NUM_SLOTS = (offsetof(RenderStruct, m_UnknownD8) - offsetof(RenderStruct, Init)) / sizeof(void *),
    NUM_FUNCS = NUM_CALLBACKS + NUM_SLOTS
};

// Callbacks: RenderStruct +0x00..+0x30. Slots: +0x50..+0xd4 (index NUM_CALLBACKS + slot index).
static const char *g_Names[NUM_FUNCS] = {
    "cb.GetAttachmentObject", "cb.GetTexture", "cb.FreeTexture", "cb.DLinkToPalette", "cb.GetPaletteColours",
    "cb.GetPaletteRenderData", "cb.SetPaletteRenderData", "cb.RunConsoleString", "cb.CPrint", "cb.GetConsoleVar",
    "cb.GetVarValueFloat", "cb.GetVarValueString", "cb.UnknownFunc_5",
    "Init", "Term", "SetSoftSky", "BindTexture", "UnbindTexture", "QueryDeletePalette", "SetMasterPalette",
    "CreateContext", "DeleteContext", "Clear", "Start3D", "End3D", "IsIn3D", "StartOptimized2D", "EndOptimized2D",
    "IsInOptimized2D", "RenderScene", "RenderCommand", "GetHook", "SwapBuffers", "GetInfoFlags", "GetBufferFormat",
    "CreateSurface", "DeleteSurface", "GetSurfaceInfo", "LockSurface", "UnlockSurface", "OptimizeSurface",
    "UnoptimizeSurface", "LockScreen", "UnlockScreen", "BlitToScreen", "MakeScreenShot", "ReadConsoleVariables",
};

// Number of stack dwords logged raw per call (an upper bound; reading the caller's stack is always safe).
static const unsigned char g_RawArgs[NUM_FUNCS] = {
    2, 2, 1, 1, 1, 1, 2, 1, 1, 1, 1, 1, 0,
    1, 0, 1, 2, 1, 1, 1, 1, 1, 2, 0, 0, 0, 0, 0, 0, 1, 2, 1, 0, 0, 0, 2, 1, 4, 1, 1, 2, 1, 6, 0, 1, 1, 0,
};

#define CB(i) (i)
#define SL(s) (NUM_CALLBACKS + (s))
enum {
    F_GetVarValueFloat = CB(10), F_UnknownFunc_5 = CB(12), F_GetTexture = CB(1), F_FreeTexture = CB(2),
    F_GetAttachmentObject = CB(0), F_RunConsoleString = CB(7), F_CPrint = CB(8), F_GetConsoleVar = CB(9),
    F_GetVarValueString = CB(11),
    F_Init = SL(LT1RS_Init), F_Term = SL(LT1RS_Term), F_BindTexture = SL(LT1RS_BindTexture),
    F_UnbindTexture = SL(LT1RS_UnbindTexture), F_SetMasterPalette = SL(LT1RS_SetMasterPalette),
    F_CreateContext = SL(LT1RS_CreateContext), F_DeleteContext = SL(LT1RS_DeleteContext),
    F_RenderScene = SL(LT1RS_RenderScene), F_RenderCommand = SL(LT1RS_RenderCommand), F_GetHook = SL(LT1RS_GetHook),
    F_SwapBuffers = SL(LT1RS_SwapBuffers), F_CreateSurface = SL(LT1RS_CreateSurface),
    F_DeleteSurface = SL(LT1RS_DeleteSurface), F_GetSurfaceInfo = SL(LT1RS_GetSurfaceInfo),
    F_BlitToScreen = SL(LT1RS_BlitToScreen), F_MakeScreenShot = SL(LT1RS_MakeScreenShot),
    F_SetSoftSky = SL(LT1RS_SetSoftSky), F_QueryDeletePalette = SL(LT1RS_QueryDeletePalette),
    F_Clear = SL(LT1RS_Clear), F_OptimizeSurface = SL(LT1RS_OptimizeSurface), F_LockScreen = SL(LT1RS_LockScreen),
};

// Per-frame chatter excluded at level 1 (level 1 = lifecycle + resources only).
static int IsChatter(int i)
{
    switch (i) {
    case F_UnknownFunc_5: case F_GetVarValueFloat: case F_GetVarValueString: case F_GetConsoleVar:
    case SL(LT1RS_Start3D): case SL(LT1RS_End3D): case SL(LT1RS_IsIn3D): case SL(LT1RS_StartOptimized2D):
    case SL(LT1RS_EndOptimized2D): case SL(LT1RS_IsInOptimized2D): case F_SwapBuffers: case F_Clear:
    case SL(LT1RS_GetInfoFlags): case SL(LT1RS_GetBufferFormat): case F_GetSurfaceInfo:
    case SL(LT1RS_LockSurface): case SL(LT1RS_UnlockSurface): case F_LockScreen: case SL(LT1RS_UnlockScreen):
    case F_BlitToScreen: case F_RenderScene: case F_GetTexture: case F_GetAttachmentObject:
    case CB(3): case CB(4): case CB(5): case CB(6):
        return 1;
    }
    return 0;
}

// ----------------------------------------------------------------------------------------------- state
struct Config
{
    char target[MAX_PATH];      // real renderer file name (same directory as trace.ren)
    char output[MAX_PATH];      // JSONL output path (relative to trace.ren's directory)
    int  level;                 // 0 pass-through, 1 lifecycle/resources, 2 all calls + scenes, 3 + snapshots
    int  sceneEvery;            // decode every Nth RenderScene (level >= 2)
    int  snapshotEvery;         // world/object snapshot every Nth RenderScene (level >= 3)
    int  maxObjects;            // snapshot object cap
    int  maxRecords;            // stop logging (not forwarding) after this many records; 0 = unlimited
    int  background;            // 1: swallow WM_ACTIVATEAPP(FALSE) (wrapper-induced; see README)
    int  maxFps;                // frame cap applied after SwapBuffers (level >= 1); 0 = none. Default 60: LT1 steps
                                // the simulation once per frame with a 10 ms floor, so >100 fps runs the game fast
    char commands[MAX_PATH];    // command file (relative to trace.ren's directory)
};

static Config           g_Cfg;
static int              g_CfgLoaded;
static char             g_Dir[MAX_PATH];
static HMODULE          g_hSelf, g_hReal;
static RenderStruct  *g_pStruct;
static void             *g_Real[NUM_FUNCS];      // real targets: callbacks = engine functions, slots = renderer
static int              g_Installed;
static FILE             *g_Out;
static CRITICAL_SECTION g_Lock;
static int              g_LockInit;
static LARGE_INTEGER    g_Freq, g_T0;
static unsigned         g_Seq, g_Records, g_Scenes, g_Session;
static unsigned         g_Counts[NUM_FUNCS];
static DWORD            g_Tls = TLS_OUT_OF_INDEXES;
extern void             *g_Thunks[NUM_FUNCS];
static HWND             g_hWnd;
static WNDPROC          g_OldProc;
static int              g_ForceSnapshot;
static unsigned         g_Contexts;
static int              g_SnapPending;
static void InstallBackground();
static void RemoveBackground();
static void RunCommands();
static void FrameCap();

typedef int  (__cdecl *GetSupportedModesFn)(RMode **pList);
typedef void (__cdecl *FreeModeListFn)(RMode *pList);
typedef void (__cdecl *RenderDLLSetupFn)(RenderStruct *pStruct);

// ----------------------------------------------------------------------------------------------- guarded reads
static int SafeRead(const void *p, void *out, unsigned n)
{
    if (!p) return 0;
    __try { memcpy(out, p, n); return 1; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}

static unsigned RdU32(const void *p, unsigned off, int *ok)
{
    unsigned v = 0;
    int r = SafeRead((const char *)p + off, &v, 4);
    if (ok) *ok = r;
    return r ? v : 0;
}

// Copies a NUL-terminated string (at most cap-1 chars) and JSON-escapes it into out.
static void SafeStr(const char *p, char *out, unsigned cap)
{
    char raw[512];
    unsigned i = 0, o = 0;
    if (!p) { strcpy(out, "null"); return; }
    for (i = 0; i < sizeof(raw) - 1; ++i) {
        char c;
        if (!SafeRead(p + i, &c, 1)) { strcpy(out, "\"<bad>\""); return; }
        raw[i] = c;
        if (!c) break;
    }
    raw[i] = 0;
    out[o++] = '"';
    for (i = 0; raw[i] && o + 7 < cap; ++i) {
        unsigned char c = (unsigned char)raw[i];
        if (c == '"' || c == '\\') { out[o++] = '\\'; out[o++] = (char)c; }
        else if (c < 0x20 || c >= 0x7f) o += sprintf(out + o, "\\u%04x", c);
        else out[o++] = (char)c;
    }
    out[o++] = '"';
    out[o] = 0;
}

// ----------------------------------------------------------------------------------------------- output
struct Buf { char *p; unsigned n, cap; };

static void Bf(Buf *b, const char *fmt, ...)
{
    va_list ap;
    int w;
    if (b->n + 1 >= b->cap) return;
    va_start(ap, fmt);
    w = _vsnprintf(b->p + b->n, b->cap - b->n - 1, fmt, ap);
    va_end(ap);
    if (w < 0) b->n = b->cap - 1; else b->n += (unsigned)w;
    b->p[b->n] = 0;
}

static double NowMs()
{
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return (double)(t.QuadPart - g_T0.QuadPart) * 1000.0 / (double)g_Freq.QuadPart;
}

static int Logging()
{
    return g_Out && (!g_Cfg.maxRecords || g_Records < (unsigned)g_Cfg.maxRecords);
}

static void Emit(Buf *b)
{
    if (!g_Out) return;
    EnterCriticalSection(&g_Lock);
    if (Logging()) {
        fwrite(b->p, 1, b->n, g_Out);
        fputc('\n', g_Out);
        // Lifecycle/diagnostic records are flushed at once (crash-safe); call/ret chatter every 256 records.
        if ((++g_Records & 0xff) == 0 || (!strstr(b->p, "\"ev\":\"call\"") && !strstr(b->p, "\"ev\":\"ret\"")))
            fflush(g_Out);
    }
    LeaveCriticalSection(&g_Lock);
}

static void Head(Buf *b, const char *ev)
{
    Bf(b, "{\"sess\":\"%08x\",\"seq\":%u,\"t\":%.3f,\"pid\":%lu,\"tid\":%lu,\"ev\":\"%s\"", g_Session, ++g_Seq,
       NowMs(), GetCurrentProcessId(), GetCurrentThreadId(), ev);
}

static void Note(const char *ev, const char *fmt, ...)
{
    char mem[2048];
    Buf b = { mem, 0, sizeof(mem) };
    va_list ap;
    if (!Logging()) return;
    Head(&b, ev);
    if (fmt && *fmt) {
        b.p[b.n++] = ',';
        va_start(ap, fmt);
        int w = _vsnprintf(b.p + b.n, b.cap - b.n - 2, fmt, ap);
        va_end(ap);
        if (w > 0) b.n += (unsigned)w;
    }
    b.p[b.n++] = '}';
    b.p[b.n] = 0;
    Emit(&b);
}

// ----------------------------------------------------------------------------------------------- identities
// Texture identity: SharedTexture +0x20 FileIdentifier* -> +0x1c char* m_Filename (engine client_filemgr layout).
static void TexName(const void *pTex, char *out, unsigned cap)
{
    int ok;
    unsigned file = RdU32(pTex, 0x20, &ok);
    if (!ok) { strcpy(out, "\"<bad>\""); return; }
    if (!file) { strcpy(out, "null"); return; }
    unsigned name = RdU32((void *)file, 0x1c, &ok);
    if (!ok || !name) { strcpy(out, "null"); return; }
    SafeStr((const char *)name, out, cap);
}

static void BfTex(Buf *b, const char *key, const void *pTex)
{
    char name[300];
    int ok;
    if (!pTex) { Bf(b, ",\"%s\":null", key); return; }
    TexName(pTex, name, sizeof(name));
    unsigned rd = RdU32(pTex, 0x08, &ok), ed = RdU32(pTex, 0x04, NULL);
    Bf(b, ",\"%s\":{\"p\":\"%08x\",\"file\":%s,\"engineData\":\"%08x\",\"renderData\":\"%08x\"}", key,
       (unsigned)pTex, name, ed, rd);
}

static void WorldName(const void *pMainWorld, char *out, unsigned cap)
{
    int ok;
    unsigned bsp = RdU32(pMainWorld, 0x04, &ok);           // MainWorld +0x04 WorldBsp*
    if (!ok || !bsp) { strcpy(out, "null"); return; }
    SafeStr((const char *)bsp + 0x70, out, cap);           // WorldBsp +0x70 m_WorldName[100]
}

// ----------------------------------------------------------------------------------------------- scene decode
static void BfVec(Buf *b, const char *key, const float *v)
{
    Bf(b, ",\"%s\":[%.6g,%.6g,%.6g]", key, v[0], v[1], v[2]);
}

static void SceneRecord(const SceneDesc_t *pIn)
{
    SceneDesc_t d;
    char mem[4096];
    Buf b = { mem, 0, sizeof(mem) };
    if (!SafeRead(pIn, &d, sizeof(d))) { Note("scene", "\"bad\":\"%08x\"", (unsigned)pIn); return; }
    Head(&b, "scene");
    Bf(&b, ",\"n\":%u,\"desc\":\"%08x\",\"drawMode\":%d,\"ctx\":\"%08x\"", g_Scenes, (unsigned)pIn, d.m_DrawMode,
       (unsigned)d.m_hRenderContext);
    BfVec(&b, "pos", &d.m_Pos.x);
    Bf(&b, ",\"rot\":[%.6g,%.6g,%.6g,%.6g]", d.m_Rotation.m_Vec.x, d.m_Rotation.m_Vec.y, d.m_Rotation.m_Vec.z, d.m_Rotation.m_Spin);
    Bf(&b, ",\"rect\":[%d,%d,%d,%d],\"fov\":[%.6g,%.6g],\"farZ\":%.6g", d.m_Rect.left, d.m_Rect.top, d.m_Rect.right,
       d.m_Rect.bottom, d.m_xFov, d.m_yFov, d.m_FarZ);
    Bf(&b, ",\"frameTime\":%.6g,\"frameCode\":%u", d.m_FrameTime, (unsigned)d.m_FrameCode);
    BfVec(&b, "modelAdd", &d.m_GlobalModelLightAdd.x);
    BfVec(&b, "modelDirAdd", &d.m_GlobalModelDirAdd.x);
    BfVec(&b, "lightColor", &d.m_GlobalLightColor.x);
    BfVec(&b, "lightDir", &d.m_GlobalLightDir.x);
    BfVec(&b, "lightScale", &d.m_GlobalLightScale.x);
    BfVec(&b, "lightAdd", &d.m_GlobalLightAdd.x);
    Bf(&b, ",\"sky\":{\"min\":[%.6g,%.6g,%.6g],\"max\":[%.6g,%.6g,%.6g],\"viewMin\":[%.6g,%.6g,%.6g],"
       "\"viewMax\":[%.6g,%.6g,%.6g],\"nObjects\":%d}",
       d.m_SkyDef.m_Min.x, d.m_SkyDef.m_Min.y, d.m_SkyDef.m_Min.z, d.m_SkyDef.m_Max.x, d.m_SkyDef.m_Max.y,
       d.m_SkyDef.m_Max.z, d.m_SkyDef.m_ViewMin.x, d.m_SkyDef.m_ViewMin.y, d.m_SkyDef.m_ViewMin.z,
       d.m_SkyDef.m_ViewMax.x, d.m_SkyDef.m_ViewMax.y, d.m_SkyDef.m_ViewMax.z, d.m_nSkyObjects);
    Bf(&b, ",\"objectList\":%d,\"modelHook\":\"%08x\",\"modelHookUser\":\"%08x\"", d.m_ObjectListSize,
       (unsigned)d.m_ModelHookFn, (unsigned)d.m_ModelHookUser);
    if (d.m_DrawMode == DRAWMODE_OBJECTLIST && d.m_pObjectList) {
        int i, n = d.m_ObjectListSize > 256 ? 256 : d.m_ObjectListSize;
        Bf(&b, ",\"objects\":[");
        for (i = 0; i < n; ++i) {
            unsigned o = RdU32(d.m_pObjectList, (unsigned)i * 4, NULL);
            int ok;
            unsigned short id = 0;
            signed char type = -1;
            SafeRead((char *)o + 0x68, &id, 2);
            ok = SafeRead((char *)o + 0x6e, &type, 1);
            Bf(&b, "%s{\"p\":\"%08x\",\"id\":%u,\"type\":%d}", i ? "," : "", o, (unsigned)id, ok ? type : -1);
        }
        Bf(&b, "]");
    }
    b.p[b.n++] = '}';
    b.p[b.n] = 0;
    Emit(&b);
}

// ----------------------------------------------------------------------------------------------- snapshot
// Taken AFTER RenderScene returns. Objects: every FastNode list of the main WorldBsp (+0x18 array, +0x1c count;
// FastNode 0x18 bytes, DLink head at +0; link->m_pData = DObject*). The engine inserts server objects (+0x124 sd != 0)
// at the head and client objects at the tail; d3d.ren walks from the tail and stops at the first server object
// (STRICT r_CollectLeafObjects 0x3f3f0), so only client objects are renderer-visible. "drawn" = the object's
// +0x6c stamp equals this scene's frame code (SceneDesc +0x6c), which the collector writes when it takes the object
// (STRICT r_WalkVisibleFastNode 0x40d20). Polygrids are linked through leaves (Leaf +0x14) instead.
static void ObjectRecord(Buf *b, const void *o, int first, unsigned short frameCode)
{
    unsigned char hdr[0x128];
    if (!SafeRead(o, hdr, sizeof(hdr))) { Bf(b, "%s{\"p\":\"%08x\",\"bad\":1}", first ? "" : ",", (unsigned)o); return; }
    const DObject *d = (const DObject *)hdr;
    Bf(b, "%s{\"p\":\"%08x\",\"id\":%u,\"type\":%d,\"drawn\":%d,\"flags\":\"%08x\",\"userFlags\":\"%08x\",\"rgba\":[%u,%u,%u,%u]",
       first ? "" : ",", (unsigned)o, (unsigned)d->m_ObjectID, (int)d->m_ObjectType, d->m_WTFrameCode == frameCode,
       d->m_Flags, d->m_UserFlags, d->m_ColorR, d->m_ColorG, d->m_ColorB, d->m_ColorA);
    BfVec(b, "pos", &d->m_Pos.x);
    Bf(b, ",\"rot\":[%.6g,%.6g,%.6g,%.6g]", d->m_Rotation.m_Vec.x, d->m_Rotation.m_Vec.y, d->m_Rotation.m_Vec.z, d->m_Rotation.m_Spin);
    BfVec(b, "scale", &d->m_Scale.x);
    Bf(b, ",\"radius\":%.6g,\"clientFlags\":\"%04x\"", d->m_Radius, (unsigned)d->m_ClientFlags);
    switch (d->m_ObjectType) {
    case OT_MODEL: {
        ModelInstance_t m;
        if (SafeRead(o, &m, sizeof(m))) {
            const AnimTracker *t = &m.m_AnimTracker;
            Bf(b, ",\"anim\":{\"model\":\"%08x\",\"cur\":\"%08x\",\"curFrame\":%u,\"curTime\":%u,\"prev\":\"%08x\","
               "\"prevFrame\":%u,\"percent\":%.6g,\"flags\":%u,\"interpMS\":%u}",
               (unsigned)t->m_pModel, (unsigned)t->m_pCurAnim, t->m_iCurFrame, t->m_CurTime,
               (unsigned)t->m_pPrevAnim, t->m_iPrevFrame, t->m_Percent, (unsigned)t->m_Flags,
               (unsigned)t->m_InterpolationMS);
            BfTex(b, "skin", m.m_pSkin);
        }
        break;
    }
    case OT_WORLDMODEL: {
        WorldModelInstance_t w;
        if (SafeRead(o, &w, sizeof(w))) {
            const float *m = &w.m_Transform.m[0][0];
            int i;
            Bf(b, ",\"worldData\":\"%08x\",\"transform\":[", (unsigned)w.m_pWorldData);
            for (i = 0; i < 16; ++i) Bf(b, "%s%.6g", i ? "," : "", m[i]);
            Bf(b, "]");
        }
        break;
    }
    case OT_LIGHT: {
        float r = 0;
        SafeRead((char *)o + 0x128, &r, 4);
        Bf(b, ",\"lightRadius\":%.6g", r);
        break;
    }
    case OT_SPRITE: {
        unsigned frame = RdU32(o, 0x130, NULL);
        unsigned tex = frame ? RdU32((void *)frame, 0, NULL) : 0;
        BfTex(b, "frameTex", (void *)tex);
        Bf(b, ",\"clipperPoly\":\"%08x\"", RdU32(o, 0x13c, NULL));
        break;
    }
    case OT_PARTICLESYSTEM:
        Bf(b, ",\"nParticles\":%u,\"psFlags\":\"%08x\"", RdU32(o, 0x19c, NULL), RdU32(o, 0x1c4, NULL));
        BfTex(b, "tex", (void *)RdU32(o, 0x15c, NULL));
        break;
    case OT_POLYGRID:
        Bf(b, ",\"grid\":[%u,%u]", RdU32(o, 0x170, NULL), RdU32(o, 0x174, NULL));
        break;
    }
    Bf(b, "}");
}

static int Seen(void **seen, unsigned n, void *o)
{
    unsigned k;
    for (k = 0; k < n; ++k) if (seen[k] == o) return 1;
    return 0;
}

static void SnapshotRecord(const SceneDesc_t *pIn)
{
    SceneDesc_t d;
    int ok;
    if (!SafeRead(pIn, &d, sizeof(d))) return;
    unsigned ctx = (unsigned)d.m_hRenderContext;
    unsigned world = RdU32((void *)ctx, 0x08, &ok);        // d3d.ren RenderContext +0x08 MainWorld* (reference)
    if (!ok || !world) return;
    unsigned bsp = RdU32((void *)world, 0x04, &ok);
    if (!ok || !bsp) return;
    WorldBsp_t wb;
    if (!SafeRead((void *)bsp, &wb, sizeof(wb))) return;

    unsigned maxObj = (unsigned)g_Cfg.maxObjects;
    unsigned cap = 64 * 1024 + maxObj * 1000;
    char *mem = (char *)malloc(cap);
    void **seen = (void **)calloc((size_t)maxObj + 1, sizeof(void *));
    if (!mem || !seen) { free(mem); free(seen); return; }
    Buf b = { mem, 0, cap };
    unsigned nSeen = 0, nServer = 0, nDrawn = 0, links = 0, i;
    Head(&b, "snapshot");
    Bf(&b, ",\"n\":%u,\"frameCode\":%u,\"mainWorld\":\"%08x\",\"bsp\":\"%08x\",\"nLeafs\":%u,\"nPolies\":%u,"
       "\"nSurfaces\":%u,\"nNodes\":%u,\"nFastNodes\":%u,\"objects\":[", g_Scenes, (unsigned)d.m_FrameCode, world, bsp,
       wb.m_nLeafs, wb.m_nPolies, wb.m_nSurfaces, wb.m_nNodes, wb.m_nFastNodes);
    for (i = 0; i < wb.m_nFastNodes && i < 200000 && nSeen < maxObj; ++i) {
        const char *head = (const char *)&wb.m_FastNodes[i].m_Objects;
        unsigned cur = RdU32(head, 0, &ok);                 // head.m_pPrev = tail
        while (ok && cur && cur != (unsigned)head && links < 1000000 && nSeen < maxObj) {
            unsigned obj = RdU32((void *)cur, 8, &ok);
            ++links;
            if (!ok || !obj) break;
            if (RdU32((void *)obj, 0x124, NULL)) { ++nServer; break; }   // server objects follow: renderer stops here
            if (!Seen(seen, nSeen, (void *)obj)) {
                unsigned short fc = 0;
                SafeRead((char *)obj + 0x6c, &fc, 2);
                if (fc == d.m_FrameCode) ++nDrawn;
                seen[nSeen] = (void *)obj;
                ObjectRecord(&b, (void *)obj, nSeen == 0, d.m_FrameCode);
                ++nSeen;
            }
            cur = RdU32((void *)cur, 0, &ok);               // link.m_pPrev
        }
    }
    unsigned leaf, nGrids = 0;
    for (leaf = 0; leaf < wb.m_nLeafs && leaf < 200000 && nSeen < maxObj; ++leaf) {
        const char *head = (const char *)&wb.m_Leafs[leaf].m_LeafLinks;
        unsigned cur = RdU32(head, 4, &ok);
        unsigned guard = 0;
        while (ok && cur && cur != (unsigned)head && ++guard < 4096 && nSeen < maxObj) {
            unsigned obj = RdU32((void *)cur, 8, &ok);
            signed char type = -1;
            if (ok && obj && SafeRead((char *)obj + 0x6e, &type, 1) && type == OT_POLYGRID && !Seen(seen, nSeen, (void *)obj)) {
                seen[nSeen] = (void *)obj;
                ObjectRecord(&b, (void *)obj, nSeen == 0, d.m_FrameCode);
                ++nSeen; ++nGrids;
            }
            cur = RdU32((void *)cur, 4, &ok);
        }
    }
    Bf(&b, "],\"nObjects\":%u,\"nDrawn\":%u,\"nPolyGrids\":%u,\"serverListsStopped\":%u,\"links\":%u}", nSeen,
       nDrawn, nGrids, nServer, links);
    Emit(&b);
    free(seen);
    free(mem);
}

// ----------------------------------------------------------------------------------------------- shadow stack
struct Frame { int idx; void *ret; unsigned *args; double t0; };
struct Shadow { int depth; Frame f[64]; };

static Shadow *GetShadow()
{
    Shadow *s;
    if (g_Tls == TLS_OUT_OF_INDEXES) return NULL;
    s = (Shadow *)TlsGetValue(g_Tls);
    if (!s) {
        s = (Shadow *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(Shadow));
        if (s) TlsSetValue(g_Tls, s);
    }
    return s;
}

static LPTOP_LEVEL_EXCEPTION_FILTER g_PrevFilter;

static LONG WINAPI CrashFilter(EXCEPTION_POINTERS *ep)
{
    char mod[MAX_PATH] = "?";
    HMODULE hm = NULL;
    void *addr = ep->ExceptionRecord->ExceptionAddress;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (LPCSTR)addr, &hm);
    if (hm) GetModuleFileNameA(hm, mod, sizeof(mod));
    char *base = strrchr(mod, '\\');
    Shadow *sh = g_Tls != TLS_OUT_OF_INDEXES ? (Shadow *)TlsGetValue(g_Tls) : NULL;
    int inner = sh && sh->depth > 0 ? sh->f[sh->depth - 1].idx : -1;
    Note("exception", "\"code\":\"%08lx\",\"addr\":\"%08x\",\"module\":\"%s\",\"rva\":\"%08x\",\"av\":[\"%08x\",\"%08x\"],"
         "\"inside\":\"%s\",\"depth\":%d", ep->ExceptionRecord->ExceptionCode, (unsigned)addr, base ? base + 1 : mod,
         hm ? (unsigned)addr - (unsigned)hm : 0,
         ep->ExceptionRecord->NumberParameters > 1 ? (unsigned)ep->ExceptionRecord->ExceptionInformation[0] : 0,
         ep->ExceptionRecord->NumberParameters > 1 ? (unsigned)ep->ExceptionRecord->ExceptionInformation[1] : 0,
         inner >= 0 ? g_Names[inner] : "-", sh ? sh->depth : -1);
    if (g_Out) fflush(g_Out);
    return g_PrevFilter ? g_PrevFilter(ep) : EXCEPTION_CONTINUE_SEARCH;
}

static void RestoreCallbacks()
{
    int i;
    if (!g_pStruct || !g_Installed) return;
    void **cb = (void **)g_pStruct;
    for (i = 0; i < NUM_CALLBACKS; ++i) {
        void *cur;
        if (SafeRead(&cb[i], &cur, 4) && g_Real[i]) {
            // Only put back what we replaced; the engine may already have re-installed its own pointers.
            if (cur == g_Thunks[i]) cb[i] = g_Real[i];
        }
    }
}

// Pre/post hooks are called from the naked stubs (cdecl, C linkage).
extern "C" unsigned __int64 __cdecl trace_pre(int idx, unsigned *args, void *ret)
{
    void *target = g_Real[idx];
    unsigned wrap = 0;
    Shadow *s = GetShadow();
    int depth = s ? s->depth : -1;
    g_Counts[idx]++;
    if (s && s->depth < 64) {
        Frame *f = &s->f[s->depth++];
        f->idx = idx; f->ret = ret; f->args = args; f->t0 = NowMs();
        wrap = 1;
    }
    if (idx == F_RenderScene) ++g_Scenes;
    if (idx == F_Term) RemoveBackground();
    if (Logging() && (g_Cfg.level >= 2 || !IsChatter(idx))) {
        char mem[2048];
        Buf b = { mem, 0, sizeof(mem) };
        int k;
        Head(&b, "call");
        Bf(&b, ",\"fn\":\"%s\",\"depth\":%d,\"from\":\"%08x\",\"args\":[", g_Names[idx], depth, (unsigned)ret);
        for (k = 0; k < g_RawArgs[idx]; ++k) Bf(&b, "%s\"%08x\"", k ? "," : "", args[k]);
        Bf(&b, "]");
        switch (idx) {
        case F_Init: {
            RenderStructInit_t in;
            char dll[260], internalName[260], desc[260];
            if (SafeRead((void *)args[0], &in, sizeof(in))) {
                g_hWnd = (HWND)in.m_hWnd;
                SafeStr(in.m_Mode.m_RenderDLL, dll, sizeof(dll));
                SafeStr(in.m_Mode.m_InternalName, internalName, sizeof(internalName));
                SafeStr(in.m_Mode.m_Description, desc, sizeof(desc));
                Bf(&b, ",\"mode\":{\"hardware\":%d,\"dll\":%s,\"internal\":%s,\"desc\":%s,\"w\":%u,\"h\":%u,\"bpp\":%u},"
                   "\"hwnd\":\"%08x\"", (int)in.m_Mode.m_bHardware, dll, internalName, desc, in.m_Mode.m_Width,
                   in.m_Mode.m_Height, in.m_Mode.m_BitDepth, (unsigned)in.m_hWnd);
            }
            break;
        }
        case F_BindTexture: case F_UnbindTexture: case F_SetMasterPalette: case F_GetTexture: case F_FreeTexture:
            BfTex(&b, "tex", (void *)args[0]);
            break;
        case F_SetSoftSky: {
            int i;
            Bf(&b, ",\"sky\":[");
            for (i = 0; i < 6; ++i) Bf(&b, "%s\"%08x\"", i ? "," : "", RdU32((void *)args[0], (unsigned)i * 4, NULL));
            Bf(&b, "]");
            break;
        }
        case F_CreateContext: {
            unsigned world = RdU32((void *)args[0], 0, NULL);
            char name[300];
            WorldName((void *)world, name, sizeof(name));
            Bf(&b, ",\"mainWorld\":\"%08x\",\"world\":%s", world, name);
            break;
        }
        case F_RunConsoleString: case F_CPrint: case F_GetConsoleVar: case F_GetHook: case F_MakeScreenShot: {
            char str[400];
            SafeStr((const char *)args[0], str, sizeof(str));
            Bf(&b, ",\"str\":%s", str);
            break;
        }
        case F_RenderCommand: {
            int i, argc = (int)args[0];
            Bf(&b, ",\"argv\":[");
            for (i = 0; i < argc && i < 16; ++i) {
                char str[200];
                SafeStr((const char *)RdU32((void *)args[1], (unsigned)i * 4, NULL), str, sizeof(str));
                Bf(&b, "%s%s", i ? "," : "", str);
            }
            Bf(&b, "]");
            break;
        }
        case F_BlitToScreen: {
            unsigned r[6] = { 0 };
            LTRect src = { 0 }, dst = { 0 };
            SafeRead((void *)args[0], r, sizeof(r));
            SafeRead((void *)r[3], &src, sizeof(src));
            SafeRead((void *)r[4], &dst, sizeof(dst));
            Bf(&b, ",\"req\":[\"%08x\",\"%08x\",\"%08x\",\"%08x\",\"%08x\",\"%08x\"],\"src\":[%d,%d,%d,%d],"
               "\"dst\":[%d,%d,%d,%d]", r[0], r[1], r[2], r[3], r[4], r[5], src.left, src.top, src.right,
               src.bottom, dst.left, dst.top, dst.right, dst.bottom);
            break;
        }
        }
        Bf(&b, "}");
        Emit(&b);
    }
    if (idx == F_RenderScene && g_Cfg.level >= 2) {
        if (g_Cfg.sceneEvery > 0 && (g_Scenes % (unsigned)g_Cfg.sceneEvery) == 1 % (unsigned)g_Cfg.sceneEvery)
            SceneRecord((SceneDesc_t *)args[0]);
        if (g_ForceSnapshot || (g_Cfg.level >= 3 && g_Cfg.snapshotEvery > 0 && (g_Scenes % (unsigned)g_Cfg.snapshotEvery) == 1)) {
            g_ForceSnapshot = 0;
            g_SnapPending = 1;                              // taken after the renderer has stamped visible objects
        }
    }
    return ((unsigned __int64)wrap << 32) | (unsigned)target;
}

extern "C" int __cdecl trace_top_is_float(void)
{
    Shadow *s = (Shadow *)TlsGetValue(g_Tls);
    return s && s->depth > 0 && s->f[s->depth - 1].idx == F_GetVarValueFloat;
}

extern "C" void *__cdecl trace_post(unsigned eax, unsigned edx, const double *pFloat)
{
    Shadow *s = (Shadow *)TlsGetValue(g_Tls);
    Frame f = s->f[--s->depth];
    (void)edx;
    if (Logging() && (g_Cfg.level >= 2 || !IsChatter(f.idx))) {
        char mem[8192];
        Buf b = { mem, 0, sizeof(mem) };
        Head(&b, "ret");
        Bf(&b, ",\"fn\":\"%s\",\"depth\":%d,\"ms\":%.4f,\"eax\":\"%08x\"", g_Names[f.idx], s->depth, NowMs() - f.t0, eax);
        if (pFloat) Bf(&b, ",\"float\":%.9g", *pFloat);
        switch (f.idx) {
        case F_GetSurfaceInfo: {
            int w = 0, h = 0, pitch = 0;
            SafeRead((void *)f.args[1], &w, 4); SafeRead((void *)f.args[2], &h, 4); SafeRead((void *)f.args[3], &pitch, 4);
            Bf(&b, ",\"w\":%d,\"h\":%d,\"pitch\":%d", w, h, pitch);
            break;
        }
        case F_BindTexture: case F_UnbindTexture: case F_GetTexture: case F_FreeTexture:
            BfTex(&b, "tex", (void *)f.args[0]);       // shows the renderer's +0x08 write / engine data load
            break;
        case F_GetVarValueString: {
            char str[300];
            SafeStr((const char *)eax, str, sizeof(str));
            Bf(&b, ",\"str\":%s", str);
            break;
        }
        case F_Term: {
            int i;
            Bf(&b, ",\"counts\":{");
            for (i = 0; i < NUM_FUNCS; ++i) Bf(&b, "%s\"%s\":%u", i ? "," : "", g_Names[i], g_Counts[i]);
            Bf(&b, "}");
            break;
        }
        }
        Bf(&b, "}");
        Emit(&b);
    }
    if (f.idx == F_Init && eax == 0) InstallBackground();
    if (f.idx == F_CreateContext && eax) ++g_Contexts;
    if (f.idx == F_RenderScene && g_SnapPending) {
        g_SnapPending = 0;
        SnapshotRecord((SceneDesc_t *)f.args[0]);
    }
    if (f.idx == F_SwapBuffers) {
        FrameCap();
        RunCommands();
        if (g_Out && (g_Scenes & 63) == 0) fflush(g_Out);
    }
    if (f.idx == F_Term) {
        // The engine always follows Term with FreeLibrary(renderer) (r_TermRender, Client 0x45650): put the
        // engine callbacks back and release the real renderer now, outside the loader lock. Its code is no
        // longer on the stack (Term has returned).
        RestoreCallbacks();
        g_Installed = 0;
        if (g_hReal) { FreeLibrary(g_hReal); g_hReal = NULL; }
        Note("released", "\"after\":\"Term\"");
        if (g_Out) fflush(g_Out);
    }
    return f.ret;
}

// ----------------------------------------------------------------------------------------------- frame cap
// Deadline pacing after SwapBuffers: sleep on a high-resolution waitable timer to ~1 ms before the deadline, then
// spin on QPC. The deadline advances by one period and is re-based when a frame overruns (no catch-up bursts).
static HANDLE   g_FpsTimer;
static LONGLONG g_FpsNext;

static void FrameCap()
{
    LARGE_INTEGER now;
    LONGLONG period, left;
    if (g_Cfg.maxFps <= 0) return;
    period = g_Freq.QuadPart / g_Cfg.maxFps;
    QueryPerformanceCounter(&now);
    if (!g_FpsNext || now.QuadPart - g_FpsNext > period) { g_FpsNext = now.QuadPart + period; return; }
    left = g_FpsNext - now.QuadPart;
    if (left > g_Freq.QuadPart / 500) {                     // more than 2 ms: sleep most of it
        if (!g_FpsTimer)
            g_FpsTimer = CreateWaitableTimerExW(NULL, NULL, 0x00000002 /*CREATE_WAITABLE_TIMER_HIGH_RESOLUTION*/,
                                                TIMER_ALL_ACCESS);
        LONGLONG ms = (left * 1000) / g_Freq.QuadPart - 1;
        if (g_FpsTimer) {
            LARGE_INTEGER due;
            due.QuadPart = -ms * 10000;                     // relative, 100 ns units
            if (SetWaitableTimer(g_FpsTimer, &due, 0, NULL, NULL, FALSE)) WaitForSingleObject(g_FpsTimer, INFINITE);
        } else {
            Sleep((DWORD)ms);
        }
    }
    do { YieldProcessor(); QueryPerformanceCounter(&now); } while (now.QuadPart < g_FpsNext);
    g_FpsNext += period;
}

// ----------------------------------------------------------------------------------------------- automation
// Background mode (opt-in): the engine's MainWndProc tears the renderer down on WM_ACTIVATEAPP(FALSE)
// (r_TermRender). Swallowing it lets a capture run behind other windows; this is a wrapper-induced behaviour
// change and is recorded in the trace ("background" record). The original procedure is restored before Term.
static LRESULT CALLBACK BackgroundProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_ACTIVATEAPP && !wp) return 0;
    return CallWindowProcA(g_OldProc, h, msg, wp, lp);
}

static void InstallBackground()
{
    if (!g_Cfg.background || !g_hWnd || g_OldProc) return;
    g_OldProc = (WNDPROC)SetWindowLongPtrA(g_hWnd, GWLP_WNDPROC, (LONG_PTR)BackgroundProc);
    Note("background", "\"hwnd\":\"%08x\",\"installed\":%d", (unsigned)g_hWnd, g_OldProc != NULL);
}

static void RemoveBackground()
{
    if (!g_OldProc || !g_hWnd) return;
    if ((WNDPROC)GetWindowLongPtrA(g_hWnd, GWLP_WNDPROC) == BackgroundProc)
        SetWindowLongPtrA(g_hWnd, GWLP_WNDPROC, (LONG_PTR)g_OldProc);
    g_OldProc = NULL;
}

// Command file: one command per line, run on the engine thread from SwapBuffers (after the frame).
//   wait <ms> | key <name> | console <text> | mark <text> | snapshot | quit
static char  *g_CmdBuf;
static char  *g_CmdPos;
static double g_CmdResume;
static int    g_CmdLoaded;
static int    g_CmdBlock;           // 1 = waitctx, 2 = untilscene (re-checked every frame)
static double g_CmdDeadline, g_CmdNextKey;

static int KeyCode(const char *name)
{
    static const struct { const char *n; int vk; } keys[] = {
        { "space", VK_SPACE }, { "enter", VK_RETURN }, { "escape", VK_ESCAPE }, { "tab", VK_TAB },
        { "up", VK_UP }, { "down", VK_DOWN }, { "left", VK_LEFT }, { "right", VK_RIGHT },
        { "f1", VK_F1 }, { "f2", VK_F2 }, { "f5", VK_F5 }, { "f6", VK_F6 }, { "f9", VK_F9 }, { "f10", VK_F10 },
    };
    unsigned i;
    for (i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i) if (!_stricmp(name, keys[i].n)) return keys[i].vk;
    if (name[0] && !name[1]) return toupper((unsigned char)name[0]);
    return 0;
}

static void LoadCommands()
{
    char path[MAX_PATH], done[MAX_PATH + 8];
    FILE *f;
    long n;
    g_CmdLoaded = 1;
    _snprintf(path, sizeof(path), "%s%s", g_Dir, g_Cfg.commands);
    f = fopen(path, "rb");
    if (!f) return;
    fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
    g_CmdBuf = (char *)calloc((size_t)n + 2, 1);
    if (g_CmdBuf && fread(g_CmdBuf, 1, (size_t)n, f) == (size_t)n) g_CmdPos = g_CmdBuf;
    fclose(f);
    _snprintf(done, sizeof(done), "%s.done", path);           // run once; keep the script for reference
    DeleteFileA(done);
    MoveFileA(path, done);
    Note("commands", "\"file\":\"%s\",\"bytes\":%ld", g_Cfg.commands, n);
}

typedef void (__cdecl *RunConsoleFn)(char *);

static void RunCommands()
{
    if (!g_CmdLoaded) LoadCommands();
    if (g_CmdBlock) {
        // waitctx: no keys until a world context exists (a key on the title splash cancels +runworld).
        // untilscene: Space every 3 s until the first RenderScene ("Press a key to continue").
        int done = g_CmdBlock == 1 ? g_Contexts > 0 : g_Scenes > 0;
        if (!done && NowMs() < g_CmdDeadline) {
            if (g_CmdBlock == 2 && NowMs() >= g_CmdNextKey && g_hWnd) {
                LPARAM sc = (LPARAM)(MapVirtualKeyA(VK_SPACE, 0) << 16);
                PostMessageA(g_hWnd, WM_KEYDOWN, VK_SPACE, sc | 1);
                PostMessageA(g_hWnd, WM_KEYUP, VK_SPACE, sc | 0xc0000001);
                g_CmdNextKey = NowMs() + 3000;
            }
            return;
        }
        Note("cmdwait", "\"what\":\"%s\",\"ok\":%d,\"contexts\":%u,\"scenes\":%u",
             g_CmdBlock == 1 ? "waitctx" : "untilscene", done, g_Contexts, g_Scenes);
        g_CmdBlock = 0;
    }
    while (g_CmdPos && *g_CmdPos && NowMs() >= g_CmdResume) {
        char line[512], *arg;
        int n = 0;
        while (*g_CmdPos && *g_CmdPos != '\n' && n < (int)sizeof(line) - 1) line[n++] = *g_CmdPos++;
        while (*g_CmdPos && *g_CmdPos != '\n') ++g_CmdPos;
        if (*g_CmdPos == '\n') ++g_CmdPos;
        while (n && (line[n - 1] == '\r' || line[n - 1] == ' ')) --n;
        line[n] = 0;
        if (!line[0] || line[0] == '#') continue;
        arg = strchr(line, ' ');
        if (arg) *arg++ = 0; else arg = line + n;
        char esc[600];
        SafeStr(arg, esc, sizeof(esc));
        Note("cmd", "\"op\":\"%s\",\"arg\":%s", line, esc);
        if (!_stricmp(line, "wait")) { g_CmdResume = NowMs() + atof(arg); return; }
        if (!_stricmp(line, "waitctx") || !_stricmp(line, "untilscene")) {
            g_CmdBlock = !_stricmp(line, "waitctx") ? 1 : 2;
            g_CmdDeadline = NowMs() + (*arg ? atof(arg) : 120000.0);
            g_CmdNextKey = NowMs() + 3000;
            return;
        }
        if (!_stricmp(line, "key")) {
            int vk = KeyCode(arg);
            if (vk && g_hWnd) {
                LPARAM sc = (LPARAM)(MapVirtualKeyA((UINT)vk, 0 /* MAPVK_VK_TO_VSC */) << 16);
                PostMessageA(g_hWnd, WM_KEYDOWN, (WPARAM)vk, sc | 1);
                PostMessageA(g_hWnd, WM_KEYUP, (WPARAM)vk, sc | 0xc0000001);
            }
        } else if (!_stricmp(line, "console")) {
            if (g_Real[F_RunConsoleString]) ((RunConsoleFn)g_Real[F_RunConsoleString])(arg);
        } else if (!_stricmp(line, "mark")) {
            Note("mark", "\"text\":%s,\"scene\":%u", esc, g_Scenes);
        } else if (!_stricmp(line, "snapshot")) {
            g_ForceSnapshot = 1;
        } else if (!_stricmp(line, "quit")) {
            if (g_Out) fflush(g_Out);
            if (g_hWnd) PostMessageA(g_hWnd, WM_CLOSE, 0, 0);
        }
    }
}

// ----------------------------------------------------------------------------------------------- naked stubs
extern "C" void post_entry(void);

__declspec(naked) static void common_entry(void)
{
    __asm {
        push    ebp
        mov     ebp, esp                    // [ebp+4] = idx, [ebp+8] = return address, [ebp+12] = first arg
        pushad
        lea     eax, [ebp + 12]
        push    dword ptr [ebp + 8]
        push    eax
        push    dword ptr [ebp + 4]
        call    trace_pre                   // eax = real target, edx = 1 to observe the return
        add     esp, 12
        mov     [ebp + 4], eax              // the idx slot becomes the jump target
        test    edx, edx
        jz      no_wrap
        mov     eax, offset post_entry
        mov     [ebp + 8], eax              // the callee returns into post_entry
    no_wrap:
        popad
        pop     ebp
        ret                                 // -> real target; stack is exactly the caller's
    }
}

extern "C" __declspec(naked) void post_entry(void)
{
    __asm {
        sub     esp, 4                      // slot for the original return address
        push    ebp
        mov     ebp, esp                    // [ebp+4] = slot; pushad: [ebp-4] = eax, [ebp-12] = edx
        pushad
        call    trace_top_is_float
        mov     ebx, eax
        xor     ecx, ecx
        test    ebx, ebx
        jz      nf1
        sub     esp, 8
        fstp    qword ptr [esp]             // keep st(0) (float result) away from the C hook
        mov     ecx, esp
    nf1:
        push    ecx
        push    dword ptr [ebp - 12]
        push    dword ptr [ebp - 4]
        call    trace_post                  // eax = original return address
        add     esp, 12
        mov     [ebp + 4], eax
        test    ebx, ebx
        jz      nf2
        fld     qword ptr [esp]
        add     esp, 8
    nf2:
        popad                               // restores the callee's eax/edx
        pop     ebp
        ret
    }
}

#define THUNK(n) __declspec(naked) static void thunk_##n(void) { __asm push n __asm jmp common_entry }
THUNK(0)  THUNK(1)  THUNK(2)  THUNK(3)  THUNK(4)  THUNK(5)  THUNK(6)  THUNK(7)  THUNK(8)  THUNK(9)
THUNK(10) THUNK(11) THUNK(12) THUNK(13) THUNK(14) THUNK(15) THUNK(16) THUNK(17) THUNK(18) THUNK(19)
THUNK(20) THUNK(21) THUNK(22) THUNK(23) THUNK(24) THUNK(25) THUNK(26) THUNK(27) THUNK(28) THUNK(29)
THUNK(30) THUNK(31) THUNK(32) THUNK(33) THUNK(34) THUNK(35) THUNK(36) THUNK(37) THUNK(38) THUNK(39)
THUNK(40) THUNK(41) THUNK(42) THUNK(43) THUNK(44) THUNK(45) THUNK(46)

void *g_Thunks[NUM_FUNCS] = {
    thunk_0, thunk_1, thunk_2, thunk_3, thunk_4, thunk_5, thunk_6, thunk_7, thunk_8, thunk_9,
    thunk_10, thunk_11, thunk_12, thunk_13, thunk_14, thunk_15, thunk_16, thunk_17, thunk_18, thunk_19,
    thunk_20, thunk_21, thunk_22, thunk_23, thunk_24, thunk_25, thunk_26, thunk_27, thunk_28, thunk_29,
    thunk_30, thunk_31, thunk_32, thunk_33, thunk_34, thunk_35, thunk_36, thunk_37, thunk_38, thunk_39,
    thunk_40, thunk_41, thunk_42, thunk_43, thunk_44, thunk_45, thunk_46,
};

// ----------------------------------------------------------------------------------------------- config / loading
static void LoadConfig()
{
    char ini[MAX_PATH], val[64];
    if (g_CfgLoaded) return;
    g_CfgLoaded = 1;
    _snprintf(ini, sizeof(ini), "%strace_ren.ini", g_Dir);
    GetPrivateProfileStringA("trace", "target", "d3d.ren", g_Cfg.target, sizeof(g_Cfg.target), ini);
    GetPrivateProfileStringA("trace", "output", "trace_ren.jsonl", g_Cfg.output, sizeof(g_Cfg.output), ini);
    g_Cfg.level = GetPrivateProfileIntA("trace", "level", 1, ini);
    g_Cfg.sceneEvery = GetPrivateProfileIntA("trace", "scene_every", 1, ini);
    g_Cfg.snapshotEvery = GetPrivateProfileIntA("trace", "snapshot_every", 300, ini);
    g_Cfg.maxObjects = GetPrivateProfileIntA("trace", "max_objects", 4096, ini);
    g_Cfg.maxRecords = GetPrivateProfileIntA("trace", "max_records", 2000000, ini);
    g_Cfg.background = GetPrivateProfileIntA("trace", "background", 0, ini);
    g_Cfg.maxFps = GetPrivateProfileIntA("trace", "max_fps", 60, ini);
    if (g_Cfg.maxFps < 0) g_Cfg.maxFps = 0;
    GetPrivateProfileStringA("trace", "commands", "trace_ren_cmd.txt", g_Cfg.commands, sizeof(g_Cfg.commands), ini);
    if (GetEnvironmentVariableA("TRACE_REN_LEVEL", val, sizeof(val))) g_Cfg.level = atoi(val);
    if (g_Cfg.level < 0) g_Cfg.level = 0;
    if (!_stricmp(g_Cfg.target, "trace.ren")) strcpy(g_Cfg.target, "d3d.ren");   // never load ourselves
}

static void OpenOutput()
{
    char path[MAX_PATH];
    if (g_Out || g_Cfg.level <= 0) return;
    if (g_Cfg.output[0] && g_Cfg.output[1] == ':') strcpy(path, g_Cfg.output);
    else _snprintf(path, sizeof(path), "%s%s", g_Dir, g_Cfg.output);
    g_Out = fopen(path, "ab");
    if (g_Out) setvbuf(g_Out, NULL, _IOFBF, 1 << 20);
}

static int LoadReal()
{
    char path[MAX_PATH];
    if (g_hReal) return 1;
    _snprintf(path, sizeof(path), "%s%s", g_Dir, g_Cfg.target);
    g_hReal = LoadLibraryA(path);
    if (!g_hReal || g_hReal == g_hSelf) {
        Note("error", "\"what\":\"LoadLibrary failed\",\"path\":\"%s\",\"err\":%lu", g_Cfg.target, GetLastError());
        if (g_hReal == g_hSelf) { FreeLibrary(g_hReal); g_hReal = NULL; }
        return 0;
    }
    Note("load", "\"target\":\"%s\",\"module\":\"%08x\"", g_Cfg.target, (unsigned)g_hReal);
    return 1;
}

// ----------------------------------------------------------------------------------------------- exports
extern "C" __declspec(dllexport) int __cdecl GetSupportedModes(RMode **pList)
{
    LoadConfig(); OpenOutput();
    if (!LoadReal()) { *pList = NULL; return 0; }
    GetSupportedModesFn fn = (GetSupportedModesFn)GetProcAddress(g_hReal, "GetSupportedModes");
    int r = fn ? fn(pList) : 0;
    if (Logging()) {
        RMode *m;
        int n = 0;
        for (m = *pList; m && n < 64; m = m->m_pNext, ++n) {
            char name[260], desc[260];
            SafeStr(m->m_InternalName, name, sizeof(name));
            SafeStr(m->m_Description, desc, sizeof(desc));
            Note("mode", "\"hardware\":%d,\"internal\":%s,\"desc\":%s,\"w\":%u,\"h\":%u,\"bpp\":%u",
                 (int)m->m_bHardware, name, desc, m->m_Width, m->m_Height, m->m_BitDepth);
        }
        Note("modes", "\"ret\":%d,\"count\":%d", r, n);
    }
    return r;
}

extern "C" __declspec(dllexport) void __cdecl FreeModeList(RMode *pList)
{
    FreeModeListFn fn = g_hReal ? (FreeModeListFn)GetProcAddress(g_hReal, "FreeModeList") : NULL;
    if (fn) fn(pList);
}

extern "C" __declspec(dllexport) void __cdecl RenderDLLSetup(RenderStruct *pStruct)
{
    int i;
    LoadConfig(); OpenOutput();
    if (!LoadReal()) return;
    RenderDLLSetupFn fn = (RenderDLLSetupFn)GetProcAddress(g_hReal, "RenderDLLSetup");
    if (!fn) { Note("error", "\"what\":\"no RenderDLLSetup in target\""); return; }
    fn(pStruct);                                            // the real renderer fills the slots (and keeps pStruct)
    g_pStruct = pStruct;
    if (g_Cfg.level <= 0) return;                           // pure pass-through
    void **cb = (void **)pStruct;
    for (i = 0; i < NUM_CALLBACKS; ++i) g_Real[i] = cb[i];
    for (i = 0; i < NUM_SLOTS; ++i) g_Real[NUM_CALLBACKS + i] = RenderSlots(pStruct)[i];
    for (i = 0; i < NUM_FUNCS; ++i) {
        if (!g_Real[i]) continue;                           // keep a null slot null
        if (i < NUM_CALLBACKS) cb[i] = g_Thunks[i];
        else RenderSlots(pStruct)[i - NUM_CALLBACKS] = g_Thunks[i];
    }
    g_Installed = 1;
    if (!g_PrevFilter) g_PrevFilter = SetUnhandledExceptionFilter(CrashFilter);
    {
        char mem[3000];
        Buf b = { mem, 0, sizeof(mem) };
        Head(&b, "setup");
        Bf(&b, ",\"struct\":\"%08x\",\"level\":%d,\"maxFps\":%d,\"real\":[", (unsigned)pStruct, g_Cfg.level,
           g_Cfg.maxFps);
        for (i = 0; i < NUM_FUNCS; ++i) Bf(&b, "%s\"%08x\"", i ? "," : "", (unsigned)g_Real[i]);
        Bf(&b, "]}");
        Emit(&b);
    }
}

BOOL WINAPI DllMain(HINSTANCE hInst, DWORD reason, LPVOID reserved)
{
    if (reason == DLL_PROCESS_ATTACH) {
        char *slash;
        g_hSelf = hInst;
        DisableThreadLibraryCalls(hInst);
        GetModuleFileNameA(hInst, g_Dir, sizeof(g_Dir));
        slash = strrchr(g_Dir, '\\');
        if (slash) slash[1] = 0; else g_Dir[0] = 0;
        InitializeCriticalSection(&g_Lock);
        g_LockInit = 1;
        QueryPerformanceFrequency(&g_Freq);
        QueryPerformanceCounter(&g_T0);
        g_Session = (unsigned)g_T0.QuadPart ^ (GetCurrentProcessId() << 16);   // one id per DLL load
        g_Tls = TlsAlloc();
    } else if (reason == DLL_PROCESS_DETACH) {
        RemoveBackground();
        if (g_FpsTimer) { CloseHandle(g_FpsTimer); g_FpsTimer = NULL; }
        if (g_PrevFilter) { SetUnhandledExceptionFilter(g_PrevFilter); g_PrevFilter = NULL; }
        RestoreCallbacks();                                 // nothing in the RenderStruct may point here
        Note("unload", "\"scenes\":%u,\"records\":%u", g_Scenes, g_Records);
        if (g_Out) { fflush(g_Out); fclose(g_Out); g_Out = NULL; }
        // Unload the real renderer only on an explicit FreeLibrary (reserved == NULL); at process exit the
        // loader tears modules down itself.
        if (g_hReal && !reserved) FreeLibrary(g_hReal);
        g_hReal = NULL;
        if (g_Tls != TLS_OUT_OF_INDEXES) TlsFree(g_Tls);
        if (g_LockInit) DeleteCriticalSection(&g_Lock);
    }
    (void)reserved;
    return TRUE;
}
