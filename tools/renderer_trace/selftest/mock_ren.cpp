// mock_ren.cpp -- OURS. A fake LithTech 1 renderer used only by the trace.ren self-test (host_test.cpp).
// It exercises the forwarding paths that matter: engine callbacks with varargs (CPrint) and a float return
// (GetVarValueFloat), the renderer calling its own slot through the shared RenderStruct (re-entry), mutation
// of an engine-owned SharedTexture (+0x08 render data), and int/pointer return values.
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "lt1_port_abi.h"

static LT1RenderStruct *g_p;
float g_LastFloat;

typedef void (__cdecl *BindFn)(LT1SharedTexture *, int);

static int __cdecl Init(LT1RenderStructInit *pInit)
{
    void (*cprint)(char *, ...) = (void (*)(char *, ...))g_p->CPrint;
    cprint((char *)"init %d %s %.2f", 42, "x", 1.5);
    void *hVar = g_p->GetConsoleVar((char *)"MockVar");
    g_LastFloat = g_p->GetVarValueFloat(hVar);
    return pInit->m_Mode.m_Width == 640 ? 7 : -1;
}
static void __cdecl Term() { g_p->m_bInitted = 0; }
static void __cdecl BindTexture(LT1SharedTexture *pTex, int a2)
{
    void *out = 0;
    ((unsigned *)pTex)[2] = 0xB0DE0000u | (unsigned)a2;   // renderer-owned +0x08
    g_p->GetTexture(pTex, &out);
}
static int __cdecl RenderScene(LT1SceneDesc *pDesc)
{
    // Re-entry: call our own BindTexture through the RenderStruct, as d3d.ren may do for internal paths.
    ((BindFn)g_p->m_Slots[LT1RS_BindTexture])((LT1SharedTexture *)pDesc->m_ModelHookUser, 9);
    g_p->UnknownFunc_5();
    return pDesc->m_DrawMode * 10;
}
static LT1SharedTexture *__cdecl Generic0() { return 0; }

extern "C" __declspec(dllexport) int __cdecl GetSupportedModes(LT1RMode **pList)
{
    LT1RMode *m = (LT1RMode *)calloc(1, sizeof(LT1RMode));
    m->m_bHardware = 1;
    strcpy(m->m_InternalName, "mock");
    strcpy(m->m_Description, "Mock renderer");
    m->m_Width = 640; m->m_Height = 480; m->m_BitDepth = 16;
    *pList = m;
    return 1;
}
extern "C" __declspec(dllexport) void __cdecl FreeModeList(LT1RMode *pList) { free(pList); }
extern "C" __declspec(dllexport) void __cdecl RenderDLLSetup(LT1RenderStruct *p)
{
    int i;
    g_p = p;
    for (i = 0; i < LT1RS_Count; ++i) p->m_Slots[i] = (void *)Generic0;
    p->m_Slots[LT1RS_Init] = (void *)Init;
    p->m_Slots[LT1RS_Term] = (void *)Term;
    p->m_Slots[LT1RS_BindTexture] = (void *)BindTexture;
    p->m_Slots[LT1RS_RenderScene] = (void *)RenderScene;
}
