// Blood II reconstruction -- out-of-line copies of the released AppHeaders inline functions in the renderers.
// The functions themselves are ORIGINAL_RELEASED_SOURCE (assets/blood2src/AppHeaders matrix_ops.h, dlink.h:
// INLINE_FN = __inline); this file is OURS: it only makes the compiler emit them. Intel C/C++ emits an inline function
// that some call site did not inline as a COMDAT, and the linker keeps one copy per module, placed with the first
// translation unit that emitted it (e.g. d3d.ren 2.1 MatMul 0xfb60, soft.ren 0x13d0). Until those translation units are
// reconstructed, this file stands in for them (a proxy TU: the functions' bytes and relocations are proven, the TU they
// came from is not). The manifest compiles it once per set (-D, separate objects): a function that loads an FP constant
// references its original TU's constant pool (.data1), so copies that came from different TUs need separate objects.
//   INL_SET_PLAIN  no FP constants (d3d.ren: + dl_Insert; with INL_SOFT, soft.ren: + MatVMul_InPlace_3x3)
//   INL_SET_H      MatVMul_H (1.0f)
//   INL_SET_IH     MatVMul_InPlace_H (1.0f)
// Mat_Identity (2026-10-13): back in the proxy. Its native out-of-line callers are r_DrawPolyGrid (d3d.ren 2.1 call at
// 0x2a640) and a soft.ren polygrid body (call at 0x1b4ba), neither reconstructed on the native shape yet; common_draw's
// r_InitFrustrum2 expands it inline (native optimize-off body), so common_draw no longer emits the copy.
// Flags: the module defaults (2.1 ICL 3.0 -O2 -Qip, SDK 24.2a ICL 2.4 -O2 -Qip); copies that only an -O1 unit
// reproduces are in appheaders_inl_o1.cpp.
#include <windows.h>
#include "basetypes_de.h"

#ifdef INL_SET_PLAIN
void *g_AppHeadersInlinesPlain[] =
#else
void *g_AppHeadersInlines[] =
#endif
{
#ifdef INL_SET_PLAIN
	(void *)Mat_Identity,
	(void *)MatVMul,
	(void *)MatVMul_3x3,
#ifdef INL_SOFT
	(void *)MatVMul_InPlace_3x3,
#else
	(void *)dl_Insert,
#endif
#endif
#ifdef INL_SET_H
	(void *)MatVMul_H,
#endif
#ifdef INL_SET_IH
	(void *)MatVMul_InPlace_H,
#endif
	0
};
