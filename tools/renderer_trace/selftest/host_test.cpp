// host_test.cpp -- OURS. Plays the engine side of the LithTech 1 renderer ABI against trace.ren + mock.ren and
// checks that forwarding is transparent. Usage: host_test.exe <dir containing trace.ren, mock.ren> <level>
// Exit code 0 = all checks passed.
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "lt1_port_abi.h"

static int g_Fail;
#define CHECK(c, what) do { if (!(c)) { printf("FAIL: %s\n", what); g_Fail = 1; } else printf("ok:   %s\n", what); } while (0)

static char g_LastPrint[256];
static int g_GetTextureCalls, g_UnknownCalls;
static unsigned g_ConsoleVar = 0x1234;

static void *__cdecl cbGetAttachment(void *, void *) { return 0; }
static void *__cdecl cbGetTexture(LT1SharedTexture *, void *pOut) { ++g_GetTextureCalls; *(void **)pOut = (void *)0x5150; return (void *)0x5150; }
static void __cdecl cbFreeTexture(LT1SharedTexture *) {}
static LT1DEPalette *__cdecl cbDLinkToPalette(LT1Link *) { return 0; }
static void *__cdecl cbGetPal(LT1DEPalette *) { return 0; }
static void __cdecl cbSetPal(LT1DEPalette *, void *) {}
static void __cdecl cbRunConsole(char *) {}
static void __cdecl cbCPrint(char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    _vsnprintf(g_LastPrint, sizeof(g_LastPrint) - 1, fmt, ap);
    va_end(ap);
}
static void *__cdecl cbGetVar(char *name) { return strcmp(name, "MockVar") ? 0 : &g_ConsoleVar; }
static float __cdecl cbGetFloat(void *h) { return h == &g_ConsoleVar ? 3.25f : -1.f; }
static char *__cdecl cbGetString(void *) { return (char *)"str"; }
static void __cdecl cbUnknown5() { ++g_UnknownCalls; }

typedef void (__cdecl *SetupFn)(LT1RenderStruct *);
typedef int (__cdecl *ModesFn)(LT1RMode **);
typedef void (__cdecl *FreeModesFn)(LT1RMode *);
typedef int (__cdecl *InitFn)(LT1RenderStructInit *);
typedef void (__cdecl *VoidFn)();
typedef void (__cdecl *BindFn)(LT1SharedTexture *, int);
typedef int (__cdecl *SceneFn)(LT1SceneDesc *);

int main(int argc, char **argv)
{
    char path[MAX_PATH];
    const char *dir = argc > 1 ? argv[1] : ".";
    int level = argc > 2 ? atoi(argv[2]) : 2;
    char envLevel[16];
    sprintf(envLevel, "%d", level);
    SetEnvironmentVariableA("TRACE_REN_LEVEL", envLevel);

    // Mode enumeration (dsi_GetDLLModes: load, enumerate, free, unload).
    sprintf(path, "%s\\trace.ren", dir);
    HMODULE h = LoadLibraryA(path);
    CHECK(h != NULL, "LoadLibrary(trace.ren) for enumeration");
    if (!h) return 1;
    LT1RMode *modes = 0;
    int nModes = ((ModesFn)GetProcAddress(h, "GetSupportedModes"))(&modes);
    CHECK(nModes == 1 && modes && modes->m_Width == 640 && !strcmp(modes->m_InternalName, "mock"),
          "GetSupportedModes forwarded (1 mode, 640, 'mock')");
    LT1RMode mode = *modes;
    ((FreeModesFn)GetProcAddress(h, "FreeModeList"))(modes);
    FreeLibrary(h);

    // r_InitRender: engine fills the callbacks, loads the DLL, calls RenderDLLSetup then Init.
    static LT1RenderStruct rs;
    memset(&rs, 0, sizeof(rs));
    void *cbs[13] = { (void *)cbGetAttachment, (void *)cbGetTexture, (void *)cbFreeTexture, (void *)cbDLinkToPalette,
                      (void *)cbGetPal, (void *)cbGetPal, (void *)cbSetPal, (void *)cbRunConsole, (void *)cbCPrint,
                      (void *)cbGetVar, (void *)cbGetFloat, (void *)cbGetString, (void *)cbUnknown5 };
    memcpy(&rs, cbs, sizeof(cbs));
    h = LoadLibraryA(path);
    CHECK(h != NULL, "LoadLibrary(trace.ren) for rendering");
    if (!h) return 1;
    rs.m_hRenderDLL = h;
    ((SetupFn)GetProcAddress(h, "RenderDLLSetup"))(&rs);
    HMODULE hMock = GetModuleHandleA("mock.ren");
    CHECK(hMock != NULL, "real renderer (mock.ren) loaded by trace.ren");
    MEMORY_BASIC_INFORMATION mbi;
    VirtualQuery(rs.m_Slots[LT1RS_Init], &mbi, sizeof(mbi));
    if (level > 0) CHECK(mbi.AllocationBase == (void *)h, "Init slot points into trace.ren (thunk installed)");
    else CHECK(mbi.AllocationBase == (void *)hMock, "level 0: Init slot points straight into the real renderer");

    LT1RenderStructInit init;
    memset(&init, 0, sizeof(init));
    init.m_Mode = mode;
    int r = ((InitFn)rs.m_Slots[LT1RS_Init])(&init);
    CHECK(r == 7, "Init return value forwarded (7)");
    CHECK(!strcmp(g_LastPrint, "init 42 x 1.50"), "varargs callback CPrint forwarded intact");
    float *pMockFloat = (float *)GetProcAddress(hMock, "g_LastFloat");
    (void)pMockFloat;

    static unsigned tex[16];
    BindFn bind = (BindFn)rs.m_Slots[LT1RS_BindTexture];
    bind((LT1SharedTexture *)tex, 5);
    CHECK(tex[2] == 0xB0DE0005u, "BindTexture forwarded with both arguments; renderer +0x08 write visible");
    CHECK(g_GetTextureCalls == 1, "renderer->engine GetTexture callback forwarded");

    LT1SceneDesc desc;
    memset(&desc, 0, sizeof(desc));
    desc.m_DrawMode = 2;
    desc.m_ModelHookUser = tex;
    r = ((SceneFn)rs.m_Slots[LT1RS_RenderScene])(&desc);
    CHECK(r == 20, "RenderScene return forwarded (20)");
    CHECK(tex[2] == 0xB0DE0009u, "renderer re-entered its own slot through the RenderStruct");
    CHECK(g_UnknownCalls == 1, "UnknownFunc_5 callback forwarded");
    CHECK(g_GetTextureCalls == 2, "nested callback inside re-entrant slot forwarded");

    // Float return through the callback thunk: call it directly as the renderer would.
    float fv = rs.GetVarValueFloat(&g_ConsoleVar);
    CHECK(fv == 3.25f, "float-returning callback (st0) preserved through the thunk");

    // r_TermRender: Term, then FreeLibrary.
    ((VoidFn)rs.m_Slots[LT1RS_Term])();
    int restored = 1, i;
    for (i = 0; i < 13; ++i) if (((void **)&rs)[i] != cbs[i]) restored = 0;
    CHECK(restored, "Term restored all 13 engine callbacks in the RenderStruct");
    FreeLibrary(h);
    CHECK(GetModuleHandleA("mock.ren") == NULL, "real renderer unloaded with trace.ren");
    CHECK(GetModuleHandleA("trace.ren") == NULL, "trace.ren unloaded");

    printf(g_Fail ? "SELFTEST FAILED (level %d)\n" : "SELFTEST PASSED (level %d)\n", level);
    return g_Fail;
}
