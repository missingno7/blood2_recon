// OURS: emits out-of-line copies of the released AppHeaders matrix helpers.
// Most renderer builds get the same functions from normal callers.
// SDK software needs this file for the two 3x3 helpers.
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
