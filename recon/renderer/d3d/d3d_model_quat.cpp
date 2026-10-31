// BINARY_DECOMPILED written-unproven unit (lane opus-d3d, OURS unit name): the out-of-line copies the model pose
// unit links against. B2 d3d.ren 0x3e1d0 is the LT1 quat_ConvertToMatrixTransposed (Shogo Linux ELF symbol
// quat_ConvertToMatrixTransposed__FPfPA3_f; the engine copy is strict at Server.dll 0x14e40, model_construct.cpp) and
// 0xfb60 the released matrix_ops.h MatMul (SDK 24.2a 0x33cd0 / 0xfae0). The pose unit expands both inside
// model_CreateTransforms2 and emits its own COMDAT copies; this unit, linked first, supplies the kept copy of the
// conversion (its 16-byte .data1 packet is the pool at 0x59290, directly before the pose unit's pool at 0x592a0).
// This is not original Monolith source.

#include <math.h>
#include <stddef.h>
#include "r_common.h"
#include "matrix_ops.h"

typedef DMatrix OursMatrix4; // Released matrix ABI, shared with the verified renderer helper.

// BINARY_DECOMPILED, RVA 0x3e1d0: the genuine LT1 body (as the engine copy; the zero chain is the released one).
void quat_ConvertToMatrixTransposed(float *pQuat, float mat[4][4])
{
	float s, xs, ys, zs, wx, wy, wz, xx, xy, xz, yy, yz, zz;

	// get the values for matrix calcuation...
	s = 2.0f / ((pQuat[0] * pQuat[0]) + (pQuat[1] * pQuat[1]) +
		(pQuat[2] * pQuat[2]) + (pQuat[3] * pQuat[3]));

	xs = pQuat[0] * s;
	ys = pQuat[1] * s;
	zs = pQuat[2] * s;

	wx = pQuat[3] * xs;
	wy = pQuat[3] * ys;
	wz = pQuat[3] * zs;

	xx = pQuat[0] * xs;
	xy = pQuat[0] * ys;
	xz = pQuat[0] * zs;

	yy = pQuat[1] * ys;
	yz = pQuat[1] * zs;

	zz = pQuat[2] * zs;

	// Fill in matrix
	mat[0][0] = 1.0f - (yy + zz);
	mat[1][0] = xy - wz;
	mat[2][0] = xz + wy;

	mat[0][1] = xy + wz;
	mat[1][1] = 1.0f - (xx + zz);
	mat[2][1] = yz - wx;

	mat[0][2] = xz - wy;
	mat[1][2] = yz + wx;
	mat[2][2] = 1.0f - (xx + yy);

	mat[0][3] = mat[1][3] = mat[2][3] = mat[3][0] = mat[3][1] = mat[3][2] = 0.0f;
	mat[3][3] = 1.0f;
}

// The target calls the existing MatMul helper (B2 +fb60, SDK +fae0).
// Reuse its released accumulation order rather than a second local matrix algorithm.
void ours_Multiply4x4(OursMatrix4 *dest, const OursMatrix4 *left,
                             const OursMatrix4 *right)
{
    MatMul(dest, (DMatrix *)left, (DMatrix *)right);
}

