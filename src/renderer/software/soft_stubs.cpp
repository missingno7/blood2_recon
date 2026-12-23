// Software renderer no-ops for shared interface slots and calls.
// Original file name unknown. OURS: grouped here because the linker shares their empty bodies.
// soft.ren 2.1 RVA 0x27c00, SDK 24.2a RVA 0x24120.
// Reconstructed source, not original Monolith source.
#include "r_common.h"

void d3d_RenderCommand(int nArgs, char **ppArgs)
{
}

void d3d_DestroyTiles(RSurface_t *pRSurf)
{
}

void r_ReadExtraConsoleVariables()
{
}

// OptimizeSurface shares the zero-return body with GetInfoFlags at soft.ren 0x142a0.
int d3d_OptimizeSurface(RSurface_t *pSurface, uint32 transparentColor)
{
	return 0;
}

// UnoptimizeSurface shares the empty body at soft.ren 0x27c00.
void d3d_UnoptimizeSurface(RSurface_t *pSurface)
{
}

// Both software images fold these returns (retail 0x27c00, SDK 0x24120).
// Shogo's r_TermTagNodes is also an empty function.
void d3d_NullPreFrameCallback() {}
void r_TermModelDrawExtra() {}
void r_TermTagNodes() {}
