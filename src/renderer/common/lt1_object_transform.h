// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/render_a/src/sys/d3d/3d_ops.h). See docs/licensing.md.
// Shared object transform from quaternion, scale, and translation.
// Original file name unknown. OURS: header and D3D_SETUPTRANSFORMATION_FN packaging.
// Keep this definition visible in the grid and line units for their builds to match.
// Reconstructed source, not original Monolith source.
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
