// mock_ren.cpp -- OURS. A fake LithTech 1 renderer used only by the trace.ren self-test (host_test.cpp).
// It exercises the forwarding paths that matter: engine callbacks with varargs (CPrint) and a float return
// (GetVarValueFloat), the renderer calling its own slot through the shared RenderStruct (re-entry), mutation
// of an engine-owned SharedTexture (+0x08 render data), and int/pointer return values.
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "render_layout.h"

static RenderStruct *g_p;
float g_LastFloat;

typedef void (__cdecl *BindFn)(SharedTexture *, int);

static int __cdecl Init(RenderStructInit_t *pInit)
{
    void (*cprint)(char *, ...) = (void (*)(char *, ...))g_p->CPrint;
    cprint((char *)"init %d %s %.2f", 42, "x", 1.5);
    HCONSOLEVAR hVar = g_p->GetConsoleVar((char *)"MockVar");
    g_LastFloat = g_p->GetVarValueFloat(hVar);
    return pInit->m_Mode.m_Width == 640 ? 7 : -1;
}
static void __cdecl Term() { g_p->m_bInitted = 0; }
static void __cdecl BindTexture(SharedTexture *pTex, int a2)
{
    void *out = 0;
    ((unsigned *)pTex)[2] = 0xB0DE0000u | (unsigned)a2;   // renderer-owned +0x08
    g_p->GetTexture(pTex, &out);
}
static int __cdecl RenderScene(SceneDesc_t *pDesc)
{
    // Re-entry: call our own BindTexture through the RenderStruct, as d3d.ren may do for internal paths.
    ((BindFn)g_p->BindTexture)((SharedTexture *)pDesc->m_ModelHookUser, 9);
    g_p->UnknownFunc_5();
    return pDesc->m_DrawMode * 10;
}
static SharedTexture *__cdecl Generic0() { return 0; }

extern "C" __declspec(dllexport) int __cdecl GetSupportedModes(RMode **pList)
{
    RMode *m = (RMode *)calloc(1, sizeof(RMode));
    m->m_bHardware = 1;
    strcpy(m->m_InternalName, "mock");
    strcpy(m->m_Description, "Mock renderer");
    m->m_Width = 640; m->m_Height = 480; m->m_BitDepth = 16;
    *pList = m;
    return 1;
}
extern "C" __declspec(dllexport) void __cdecl FreeModeList(RMode *pList) { free(pList); }
extern "C" __declspec(dllexport) void __cdecl RenderDLLSetup(RenderStruct *p)
{
    int i;
    g_p = p;
    for (i = 0; i < (offsetof(RenderStruct, m_UnknownD8) - offsetof(RenderStruct, Init)) / sizeof(void *); ++i)
        RenderSlots(p)[i] = reinterpret_cast<void *>(Generic0);
    p->Init = Init;
    p->Term = Term;
    p->BindTexture = reinterpret_cast<decltype(p->BindTexture)>(BindTexture);
    p->RenderScene = RenderScene;
}
