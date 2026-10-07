#include <string.h>
// Candidate Render.cpp fragment from the LT1 sys-cache initialization in AVP2/Jupiter.
// Blood II target layout and owner are hypotheses; the routine is independently strict-matched.
#include "dlink.h"

struct SysCache
{
    unsigned long m_MaxMem;
    unsigned long m_CurMem;
    DList m_List;
};

void sc_Init(SysCache *pCache, unsigned long maxMem)
{
    dl_InitList(&pCache->m_List);
    pCache->m_CurMem = 0;
    pCache->m_MaxMem = maxMem;
}

// LT1 renderer-facing callbacks are declared as unresolved native dependencies only where
// the verified RenderStruct ABI and r_InitRenderStruct wiring identify their slots.
struct RenderStruct_t
{
    void *m_EngineCallback[13];
    unsigned char m_RendererState[0x108 - 0x34];
    void *m_hRenderDLL;
    void *m_PaletteList;
};
typedef char RenderStruct_t_size_check[sizeof(RenderStruct_t) == 0x110 ? 1 : -1];
class DObject; struct Attachment_t; struct HCONSOLEVAR_t;
struct TextureData; struct SharedTexture; struct DEPalette; struct Colour;
extern void r_ProcessAttachment(DObject *, Attachment_t *);
extern TextureData *r_GetTexture(SharedTexture *, void *);
extern void r_FreeTexture(SharedTexture *);
extern DEPalette *r_DLinkToPalette(DLink *);
extern Colour *r_GetPaletteColours(DEPalette *);
extern void *r_GetPaletteUnknownFunc(DEPalette *);
extern void r_SetPaletteUnknownFunc(DEPalette *, void *);
extern void r_RunConsoleString(char *);
extern void r_ConsolePrint(char *, ...);
extern HCONSOLEVAR_t *ci_GetConsoleVar(char *);
extern float r_GetParameterValueFloat(HCONSOLEVAR_t *);
extern char *ci_GetVarValueString(HCONSOLEVAR_t *);
extern void con_BlastServer();
extern RenderStruct_t g_Render;
// BINARY_DECOMPILED LT1 initializer: Client 0x44e50/160; its 13 callback slots, clear lengths, and g_Render address are verified by renderer ABI checks and target disassembly.
// Callback-role aliases follow docs/seed_pass/renderer.md; r_ProcessAttachment and ci_* use canonical Client binding names, while remaining helper names are OURS/source-guided hypotheses.
void r_InitRenderStruct(int bFullClear)
{
    if (bFullClear)
        memset(&g_Render, 0, 0x108);
    else
        memset(&g_Render, 0, 0xd8);
    g_Render.m_EngineCallback[0] = (void *)r_ProcessAttachment;
    g_Render.m_EngineCallback[1] = (void *)r_GetTexture;
    g_Render.m_EngineCallback[2] = (void *)r_FreeTexture;
    g_Render.m_EngineCallback[3] = (void *)r_DLinkToPalette;
    g_Render.m_EngineCallback[4] = (void *)r_GetPaletteColours;
    g_Render.m_EngineCallback[5] = (void *)r_GetPaletteUnknownFunc;
    g_Render.m_EngineCallback[6] = (void *)r_SetPaletteUnknownFunc;
    g_Render.m_EngineCallback[7] = (void *)r_RunConsoleString;
    g_Render.m_EngineCallback[8] = (void *)r_ConsolePrint;
    g_Render.m_EngineCallback[9] = (void *)ci_GetConsoleVar;
    g_Render.m_EngineCallback[10] = (void *)r_GetParameterValueFloat;
    g_Render.m_EngineCallback[11] = (void *)ci_GetVarValueString;
    g_Render.m_EngineCallback[12] = (void *)con_BlastServer;
}
