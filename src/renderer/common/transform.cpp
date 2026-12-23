// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/render_a/src/sys/d3d/3d_ops.h). See docs/licensing.md.
// Renderer object transforms from quaternion, scale, and translation.
// Original file name unknown. OURS: transform.cpp and the software split.
// Adapted from Jupiter runtime/render_a/src/sys/d3d/3d_ops.h and sdk/inc/ltquatbase.cpp.
// Retail D3D 0xac10 and 0xad10. Retail software 0x95a0 and 0x1acf0.
// SDK D3D 0xc480 and 0xc580. SDK software 0x9730 and 0x19cb0.
// Keep the quaternion routine out of line and build without -Qip.
// Reconstructed source, not original Monolith source.
#include <windows.h>
#include "basetypes_de.h"

#if XFORM_PART != 2 && !(defined(RENDERER_D3D) && !defined(D3D_SDK242))
#include "r_quaternion_body.h"


#else
#include "r_quaternion.h"
#endif

#if XFORM_PART != 1
// The body is shared with the callers that expand it inline (lt1_object_transform.h); this file emits the ordinary
// function.
#if !(defined(RENDERER_D3D) && !defined(D3D_SDK242))
#define D3D_SETUPTRANSFORMATION_OUT_OF_LINE
#else
#include "r_object_transform.h"
#endif
#include "lt1_object_transform.h"
#endif
