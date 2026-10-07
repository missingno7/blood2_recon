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

#if XFORM_PART != 2
void quat_ConvertToMatrix(float *pQuat, float mat[4][4])
{
	float s, xs, ys, zs, wx, wy, wz, xx, xy, xz, yy, yz, zz;



/*!
	 get the values for matrix calcuation.
*/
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



/*!
	 Fill in matrix

*/
	mat[0][0] = 1.0f - (yy + zz);
	mat[0][1] = xy - wz;
	mat[0][2] = xz + wy;
	
	mat[1][0] = xy + wz;
	mat[1][1] = 1.0f - (xx + zz);
	mat[1][2] = yz - wx;

	mat[2][0] = xz - wy;
	mat[2][1] = yz + wx;
	mat[2][2] = 1.0f - (xx + yy);

	mat[0][3] = mat[1][3] = mat[2][3] = mat[3][0] = mat[3][1] = mat[3][2] = 0.0f;
	mat[3][3] = 1.0f;
}


#else
void quat_ConvertToMatrix(float *pQuat, float mat[4][4]);
#endif

#if XFORM_PART != 1
#define ROTATION_MAX	100000.0f

void d3d_SetupTransformation(DVector *pPos, float *pRotation, DVector *pScale, DMatrix *pMat)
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
