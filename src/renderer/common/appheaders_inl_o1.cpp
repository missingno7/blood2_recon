// Blood II reconstruction -- out-of-line copies of released inline functions that only an -O1 unit reproduces
// (d3d.ren 2.1 / SDK 24.2a): AppHeaders matrix_ops.h MatVMul_InPlace_3x3 (0x105f0 / 0x106a0) and the released StdLith
// header Misc/struct_bank.h sb_Allocate (0x8ec0 / SDK below). OURS; see appheaders_inl.cpp (proxy TU).
#include <windows.h>
#include "basetypes_de.h"
#define ASSERT(exp)		// release build (the engine headers define it away likewise)
#include "struct_bank.h"

void *g_AppHeadersInlinesO1[] =
{
	(void *)MatVMul_InPlace_3x3,
	(void *)sb_Allocate,
};
