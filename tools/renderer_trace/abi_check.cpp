// abi_check.cpp -- OURS. Compiles the canonical port ABI header with a modern C++20 compiler for 32-bit x86 so
// every LT1P_CHECK / LT1P_SIZE assertion is evaluated outside the VC5 reconstruction build. Built by build.cmd.
#include "lt1_port_abi.h"
static_assert(sizeof(void *) == 4, "the LithTech 1 renderer ABI is 32-bit only");
static_assert(sizeof(LT1RMode) == 0x1a4 && offsetof(LT1RMode, m_InternalName) == 0xc9, "RMode (released DBOOL layout)");
static_assert(sizeof(LT1RenderStructInit) == 0x1a8, "RenderStructInit");
static_assert(sizeof(LT1RenderStruct) == 0x110, "RenderStruct");
static_assert(sizeof(LT1SceneDesc) == 0xf0, "SceneDesc");
int lt1_abi_check_anchor;
