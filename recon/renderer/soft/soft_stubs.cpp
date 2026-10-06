// Blood II reconstruction -- soft.ren empty functions (OURS, EXACT_BINARY_RECONSTRUCTION).
// soft.ren has one empty function body (a bare 'ret', soft.ren 2.1 0x27c00, SDK 24.2a 0x24120) that identical-code
// folding shares between several functions: the RenderStruct slots RenderCommand (+0x94) and DeoptimizeSurface (+0xc0)
// (verified ABI, docs/seed_pass/renderer.md) and the targets of the shared units' calls d3d_DestroyTiles (surface
// unit; the software renderer keeps no 3D tiles) and d3d_ReadExtraConsoleVariables (common_stuff). Each is
// reconstructed as the empty function it must be; which of them the source file held is not decidable from the image.
#include "r_common.h"

void d3d_RenderCommand(int nArgs, char **ppArgs)
{
}

void d3d_DestroyTiles(RSurface *pRSurf)
{
}

void d3d_ReadExtraConsoleVariables()
{
}
