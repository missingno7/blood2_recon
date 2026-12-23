// Blood II reconstruction -- soft.ren empty functions (OURS, EXACT_BINARY_RECONSTRUCTION).
// soft.ren has one empty function body (a bare 'ret', soft.ren 2.1 0x27c00, SDK 24.2a 0x24120) that identical-code
// folding shares between several functions: the RenderStruct slots RenderCommand (+0x94) and UnoptimizeSurface (+0xc0)
// (verified ABI, docs/seed_pass/renderer.md) and the targets of the shared units' calls d3d_DestroyTiles (surface
// unit; the software renderer keeps no 3D tiles) and r_ReadExtraConsoleVariables (common_stuff). Each is
// reconstructed as the empty function it must be; which of them the source file held is not decidable from the image.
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

// soft.ren 0x142a0 (xor eax,eax; ret): the RenderStruct slot OptimizeSurface (+0xbc) points to the same code as
// GetInfoFlags (soft_device.cpp; identical-code folding of two functions that return 0; the software renderer has no
// optimized surfaces).
int d3d_OptimizeSurface(RSurface_t *pSurface, uint32 transparentColor)
{
	return 0;
}

// soft.ren 0x27c00 (the folded empty function above) is also the UnoptimizeSurface slot (+0xc0).
void d3d_UnoptimizeSurface(RSurface_t *pSurface)
{
}

// Both software images fold these returns (retail 0x27c00, SDK 0x24120).
// Shogo's r_TermTagNodes is also an empty function.
void d3d_NullPreFrameCallback() {}
void r_TermModelDrawExtra() {}
void r_TermTagNodes() {}
