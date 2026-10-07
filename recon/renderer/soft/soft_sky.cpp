// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original TU: software sky and sky-portal drawing unit; precise Windows filename is unestablished.
// Seed: none. OURS: binary-guided working reconstruction using Shogo Linux names/layout evidence and Blood II instructions.
// Every incomplete layout below is explicitly an OURS hypothesis. No source was copied from the seed renderers.
// Verification: scripts/build_renderer.py private full-module probes; InitSkyClipperPolies is strict on both soft images.
#include "r_slots.h"

// OURS: the Windows function's two pointer fields form the circular sentinel reset by InitSkyClipperPolies.
struct SkyClipperSentinel { SkyClipperSentinel *m_pNext; SkyClipperSentinel *m_pPrev; };
static SkyClipperSentinel g_SkyClipperSentinel;
void r_InitSkyClipperPolies()
{
    g_SkyClipperSentinel.m_pNext = &g_SkyClipperSentinel;
    g_SkyClipperSentinel.m_pPrev = &g_SkyClipperSentinel;
}

