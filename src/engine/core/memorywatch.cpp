// Reconstructed source, not original Monolith source.
// Client memory and scene statistics. Original file name inferred from AVP2.
// Related source: AVP2-Reconstructed src/client/memorywatch.cpp.
// Shogo symbols name the routines. Unwitnessed query and global names are OURS.
#include "bdefs.h"
#include "render_host_lt1.h"
#include "engine_vars.h"
#include "sound_buffer_stats.h"
#include "de_world_lt1.h"
#include "client_console.h"

extern RenderStruct_t g_Render;     // Client 0x91158: +0x40/+0x44/+0x4c scene/lightmap/MP-saved texture memory

extern DDWORD g_nTotalAllocations, g_nTotalFrees;
extern DDWORD g_ObjectMemory;      // Client.exe VA 0x491710.
extern DDWORD g_ModelGeometryMemory;// Shogo Linux name, Client.exe 0x490e60
extern DDWORD g_ModelAnimationMemory;// Shogo Linux name, Client.exe 0x490e64

DDWORD cis_GetSurfaceMemory();     // OURS. Client.exe 0xdf20 counts active and backup surface pixels.
DDWORD r_GetInternalTextureMemory();// OURS. Client.exe 0x44e30 reads the counter at 0x490f9c.
DDWORD r_GetRendererTextureMemory();// OURS. Client.exe 0x44e40 reads the counter at 0x4911a0.

void mw_ResetWatches()
{
    g_dwSoundMemory = 0;
}

DDWORD mw_BytesToK(DDWORD nBytes)
{
    return (nBytes + 512) >> 10;
}

void mw_ShowMemoryWatches()
{
    if(g_bShowMemStats > 0)
    {
        con_WhitePrintf("--------- Memory Watch ----------");
        con_WhitePrintf("Total allocations: %d, total frees: %d", g_nTotalAllocations, g_nTotalFrees);
        con_WhitePrintf("-              Sound: %luk", mw_BytesToK(g_dwSoundMemory));
        con_WhitePrintf("-     Server Objects: %luk", mw_BytesToK(g_ObjectMemory));
        con_WhitePrintf("-     World Geometry: %luk", mw_BytesToK(g_WorldGeometryMemory));
        con_WhitePrintf("-     Model Geometry: %luk", mw_BytesToK(g_ModelGeometryMemory));
        con_WhitePrintf("-    Model Animation: %luk", mw_BytesToK(g_ModelAnimationMemory));
        con_WhitePrintf("- Interface surfaces: %luk", mw_BytesToK(cis_GetSurfaceMemory()));
        con_WhitePrintf("-  Internal Textures: %luk", mw_BytesToK(r_GetInternalTextureMemory()));
        con_WhitePrintf("-  Renderer Textures: %luk", mw_BytesToK(r_GetRendererTextureMemory()));
        con_WhitePrintf("-    MP Memory Saved: %luk", mw_BytesToK(g_Render.m_MPTextureMemorySaved));
    }
    if(g_bShowMemStats > 1)
    {
        con_WhitePrintf("--------- Scene Watch ----------");
        con_WhitePrintf("- Textures:  %luk", mw_BytesToK(g_Render.m_SceneTextureMemory));
        con_WhitePrintf("- Lightmaps: %luk", mw_BytesToK(g_Render.m_SceneLightmapMemory));
        con_WhitePrintf("");
    }
}
