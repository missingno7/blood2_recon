// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/render_a/src/sys/d3d/3d_ops.h). See docs/licensing.md.
// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// OURS: header name, the D3D_SETUPTRANSFORMATION_FN packaging macro and this commentary. The object transform setup
// d3d_SetupTransformation (provenance and seed: recon/renderer/common/transform.cpp; Jupiter keeps it inline in
// runtime/render_a/src/sys/d3d/3d_ops.h). Evidence (B2 d3d.ren 2.1): units that call it with this definition visible
// refuse it (inline budget) and compile a discarded out-of-line copy whose .data1 packet (100000, 0, 1, -100000) stays
// in their pool: the polygrid unit 0x10058e5c (after the sphere test's packet, before the clipper copies) and the
// line-system unit 0x10058db0. The kept copy is transform.cpp's 0xad10 (compiled without -Qip).
// Packaging (OURS): D3D_SETUPTRANSFORMATION_OUT_OF_LINE (transform.cpp) emits the ordinary function.
#ifndef LT1_OBJECT_TRANSFORM_H
#define LT1_OBJECT_TRANSFORM_H

#ifdef D3D_SETUPTRANSFORMATION_OUT_OF_LINE
	#define D3D_SETUPTRANSFORMATION_FN
#else
	#define D3D_SETUPTRANSFORMATION_FN inline
#endif

#include "r_quaternion.h"

#define ROTATION_MAX	100000.0f

D3D_SETUPTRANSFORMATION_FN void d3d_SetupTransformation(DVector *pPos, float *pRotation, DVector *pScale, DMatrix *pMat)
{
	if(pRotation[0] > ROTATION_MAX || pRotation[0] < -ROTATION_MAX)
		pRotation[0] = 0.0f;

	if(pRotation[1] > ROTATION_MAX || pRotation[1] < -ROTATION_MAX)
		pRotation[1] = 0.0f;

	if(pRotation[2] > ROTATION_MAX || pRotation[2] < -ROTATION_MAX)
		pRotation[2] = 0.0f;

	if(pRotation[3] > ROTATION_MAX || pRotation[3] < -ROTATION_MAX)
		pRotation[3] = 1.0f;

	quat_ConvertToMatrix(pRotation, pMat->m);

	pMat->m[0][0] *= pScale->x;
	pMat->m[1][0] *= pScale->x;
	pMat->m[2][0] *= pScale->x;

	pMat->m[0][1] *= pScale->y;
	pMat->m[1][1] *= pScale->y;
	pMat->m[2][1] *= pScale->y;

	pMat->m[0][2] *= pScale->z;
	pMat->m[1][2] *= pScale->z;
	pMat->m[2][2] *= pScale->z;

	pMat->m[0][3] = pPos->x;
	pMat->m[1][3] = pPos->y;
	pMat->m[2][3] = pPos->z;
}

#endif
