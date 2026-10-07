// memorywatch.cpp -- LT1 client memory/scene statistics. Recovered ordinary source.
// Ancestry: AVP2 src/client/memorywatch.cpp preserves ResetWatches; Shogo symbols identify
// all three LT1 routines, which precede the model loader in both related client layouts.
// ShowMemoryWatches is recovered from static native Client code and format strings.
// OURS: global/query names without prior canonical definitions describe native display categories;
// their historical spelling/defining TU is uncertain. No new shared header/layout claims.
#include "bdefs.h"

extern int g_CV_ShowMemStats;       // canonical name, native4902c4
extern DDWORD g_nTotalAllocations, g_nTotalFrees;
extern DDWORD g_dwSoundMemory;      // native490e5c; currently defined by recovered SoundBuffer TU
extern DDWORD g_ObjectMemory;      // canonical name, native491710
extern DDWORD g_WorldGeometryMemory;// canonical name, native490098
extern DDWORD g_ModelGeometryMemory;// OURS name, native490e60
extern DDWORD g_ModelAnimationMemory;// OURS name, native490e64
extern DDWORD g_MPTextureMemorySaved;// OURS name, native4911a4
extern DDWORD g_SceneTextureMemory; // OURS name, native491198
extern DDWORD g_SceneLightmapMemory;// OURS name, native49119c

void con_WhitePrintf(char*, ...);   // canonical console interface, native16d00
DDWORD cis_GetSurfaceMemory();     // OURS query spelling; native df20 sums surface dimensions/backup
DDWORD r_GetInternalTextureMemory();// OURS query spelling; native44e30 returns counter490f9c
DDWORD r_GetRendererTextureMemory();// OURS query spelling; native44e40 returns counter4911a0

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
    if(g_CV_ShowMemStats > 0)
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
        con_WhitePrintf("-    MP Memory Saved: %luk", mw_BytesToK(g_MPTextureMemorySaved));
    }
    if(g_CV_ShowMemStats > 1)
    {
        con_WhitePrintf("--------- Scene Watch ----------");
        con_WhitePrintf("- Textures:  %luk", mw_BytesToK(g_SceneTextureMemory));
        con_WhitePrintf("- Lightmaps: %luk", mw_BytesToK(g_SceneLightmapMemory));
        con_WhitePrintf("");
    }
}
