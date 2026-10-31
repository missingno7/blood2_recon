// BINARY_DECOMPILED written-unproven split (lane opus-d3d, OURS unit name): the plain stack-entry routines the
// model pose unit calls out of line. B2 d3d.ren 0x3e1d0 (quaternion to matrix) and the MatMul copy at 0xfb60
// (SDK 24.2a 0x33cd0 / 0xfae0). Native callers pass stack arguments ([esp], [esp+4], [esp+8]) while the pose
// routines themselves use -Qip register entries, so these two bodies cannot share the pose unit (in one -Qip
// unit with their callers ICL gives them register entries). This is not original Monolith source.

#include <math.h>
#include <stddef.h>
#include "r_common.h"
#include "matrix_ops.h"

typedef DMatrix OursMatrix4; // Released matrix ABI, shared with the verified renderer helper.

// BINARY_DECOMPILED, RVA 0x3e1d0. The order of the matrix stores follows the
// row-major DMatrix layout used by the surrounding renderer.
// B2 d3d.ren 0x3e1d0: the released quat_ConvertToMatrix body (strict copy at 0xac10, transform.cpp)
// with the rotation stores transposed (identical instruction stream; they go to m[j][i]); the zero chain is
// the released one.
void ours_D3DQuatToMatrix(const float *q, OursMatrix4 *matrix)
{
    float (*mat)[4] = matrix->m;
    float s, xs, ys, zs, wx, wy, wz, xx, xy, xz, yy, yz, zz;

    s = 2.0f / ((q[0] * q[0]) + (q[1] * q[1]) +
        (q[2] * q[2]) + (q[3] * q[3]));

    xs = q[0] * s;
    ys = q[1] * s;
    zs = q[2] * s;
    wx = q[3] * xs;
    wy = q[3] * ys;
    wz = q[3] * zs;
    xx = q[0] * xs;
    xy = q[0] * ys;
    xz = q[0] * zs;
    yy = q[1] * ys;
    yz = q[1] * zs;
    zz = q[2] * zs;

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

