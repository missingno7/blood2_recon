// Blood II reconstruction -- out-of-line copies of released AppHeaders inline functions in the renderers.
// The functions are ORIGINAL_RELEASED_SOURCE (AppHeaders matrix_ops.h: INLINE_FN = __inline). This file is OURS: it only makes
// the compiler emit them for the function records. The programs are linked without it (scripts/build_all.py), because real units
// emit the same bytes: d3d_polygrid_queues.cpp Mat_Identity, d3d_model_core.cpp MatVMul_3x3 and MatVMul_InPlace_3x3,
// soft_model_tris.cpp MatVMul_H. In the SDK software renderer no other unit emits the two 3x3 functions.
//   INL_SET_PLAIN  Mat_Identity; with INL_SOFT also the 3x3 functions
//   INL_SET_H      MatVMul_H (soft.ren)
#include <windows.h>
#include "basetypes_de.h"

#ifdef INL_SET_PLAIN
void *g_AppHeadersInlinesPlain[] =
{
	(void *)Mat_Identity,
#ifdef INL_SOFT
	(void *)MatVMul_3x3,
	(void *)MatVMul_InPlace_3x3,
#endif
	0
};
#endif

#ifdef INL_SET_H
void *g_AppHeadersInlines[] =
{
	(void *)MatVMul_H,
	0
};
#endif
