// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/render_a/src/sys/d3d/3d_ops.h). See docs/licensing.md.
// Blood II reconstruction -- LT1 renderer object transform setup: d3d_SetupTransformation (quaternion rotation,
// scale, translation into a DMatrix) and the quaternion-to-matrix routine it calls. d3d.ren 2.1 0xac10/0xad10,
// soft.ren 2.1 0x95a0/0x1acf0 (ICL 3.0 -O2, no -Qip); LithTech SDK 24.2a d3d.ren 0xc480/0xc580, soft.ren
// 0x9730/0x19cb0 (ICL 2.4 -O2). SEEDED unit renderer_xform (base Jupiter jsj2008): the bodies are Jupiter's
// runtime/render_a d3d_SetupTransformation (an inline in 3d_ops.h there) and sdk/inc/ltquatbase.cpp quat_ConvertToMatrix,
// back-evolved (ours): plain functions with LT1 types (DVector/DMatrix of the released AppHeaders, no const). In LT1
// the quaternion routine is a plain function of this unit, defined before its caller and not inlined: d3d.ren keeps it
// directly before d3d_SetupTransformation, both builds call it, and -Qip (dual stack/register entry) breaks it. The
// file name is ours; the d3d.ren neighbours (0xaaf0..0xae40) are not reconstructed yet. soft.ren has the two in
// different units (separate constant pools, not adjacent): XFORM_PART 1 = the quaternion routine only, 2 = the
// transform setup only (manifest objects transform_q / transform_s).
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
