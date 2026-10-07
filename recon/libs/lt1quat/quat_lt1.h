// quat_lt1.h -- quaternion routines as INLINE header functions (LT1 form hypothesis).
//
// SEED-PASS CANDIDATE HEADER (Blood II reconstruction, math strand) -- NOT original Monolith source.
// Source: NOLF 1.003 official SDK LT2/sdk/inc/ltquatbase.cpp/.h (function bodies verbatim, Monolith).
// Back-evolution (ours, from Blood II 2.1 evidence):
//  - functions are __inline header functions: Client.exe (/O2) inlines quat_Slerp, quat_ConvertFromMatrix
//    and quat_GetVectors into their callers (only __inline functions are expanded under /Ob1) and keeps
//    an out-of-line quat_ConvertToMatrix (0x44ca0); Server.dll (/O1) has one out-of-line copy of each,
//    each placed directly after its first referencing engine function (COMDAT emission order), e.g.
//    quat_GetVectors 0xeb82 after CommonLT::GetRotationVectors 0xeb65, quat_Slerp 0xf939 after
//    ServerDE::InterpolateRotation 0xf91a -- not as one quaternion TU;
//  - parameters without const (codegen-neutral; LT1 has no const-correct math API).
// LT1 inventory (unstripped Shogo Linux server.dll, GCC 2.95.2): quat_ConvertToMatrix(float*, ...),
//   quat_ConvertFromMatrix(float*, ...), quat_GetVectors(float*, float*, float*, float*), quat_Slerp(float*, float*,
//   float*, float) -- non-const, as here -- plus DRotation&/DMatrix& overloads, quat_Identity and
//   quat_ConvertToMatrixTransposed (not reconstructed here; the overloads' bodies compile to the same bytes, so
//   which overload a Blood II copy instantiates is not decidable from the bytes alone).
// Unknown: the LT1 header name and location (the debug build names C:\proj\DE\Common\Matrix.h, an ASSERT
//   '&s != &d' at line 330 -- possibly this header); g_QNext's storage (one copy in Server.dll .data 0x487b0).
// LT2/NOLF moved these routines into ltquatbase.cpp.

#ifndef __QUAT_LT1_H__
#define __QUAT_LT1_H__

#include <math.h>

#define QX  0
#define QY  1
#define QZ  2
#define QW  3

static int g_QNext[3] = { QY, QZ, QX };



__inline void quat_ConvertToMatrix(float *pQuat, float mat[4][4])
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


__inline void quat_ConvertFromMatrix(float *pQuat, float mat[4][4])
{
	float diag, s;
	int i, j, k;

	
	diag = mat[0][0] + mat[1][1] + mat[2][2] + 1.0f; 

	if(diag < 0.00001f)
	{
		i = QX;
		if( mat[QY][QY] > mat[QX][QX] )
			i = QY;
		if( mat[QZ][QZ] > mat[i][i] )
			i = QZ;
		
		j = g_QNext[i];
		k = g_QNext[j];

		s = ( float )sqrt( mat[i][i] - ( mat[j][j] + mat[k][k] ) + 1.0f );

		pQuat[i] = s * 0.5f;
		s = 0.5f / s;
		pQuat[QW] = ( mat[k][j] - mat[j][k] ) * s;
		pQuat[j] = ( mat[j][i] + mat[i][j] ) * s;
		pQuat[k] = ( mat[k][i] + mat[i][k] ) * s;
		return;
	}
	else
	{
		s = (float)sqrt(diag);
	}
	
	pQuat[3] = s * 0.5f;
	s = 0.5f / s;

	pQuat[0] = (mat[2][1] - mat[1][2]) * s;
	pQuat[1] = (mat[0][2] - mat[2][0]) * s;
	pQuat[2] = (mat[1][0] - mat[0][1]) * s;
}


__inline void quat_GetVectors(float *pQuat, float *pRight, float *pUp, float *pForward)
{
	float mat[4][4];

	quat_ConvertToMatrix(pQuat, mat);
	
	pRight[0] = mat[0][0];
	pRight[1] = mat[1][0];
	pRight[2] = mat[2][0];

	pUp[0] = mat[0][1];
	pUp[1] = mat[1][1];
	pUp[2] = mat[2][1];

	pForward[0] = mat[0][2];
	pForward[1] = mat[1][2];
	pForward[2] = mat[2][2];
}


__inline void quat_Slerp(float *pDest, float *pQ1, float *pQ2, float t)
{
	float	rot1q[4];
	float	omega, cosom, sinom;
	float	scalerot0, scalerot1;
	int		i, j;


	// Calculate the cosine
	cosom = pQ1[0]*pQ2[0] + pQ1[1]*pQ2[1] + pQ1[2]*pQ2[2] + pQ1[3]*pQ2[3];

	// adjust signs if necessary
	if(cosom < 0.0f)
	{
		cosom = -cosom;
		for(j = 0; j < 4; j++ )
			rot1q[j] = -pQ2[j];
	}
	else  
	{
		for (j = 0; j < 4; j++ )
			rot1q[j] = pQ2[j];
	}

	// calculate interpolating coeffs
	if ( (1.0 - cosom) > 0.00001f ) 
	{ 
		// standard case
		omega = (float)acos(cosom);
		sinom = (float)sin(omega);
		scalerot0 = (float)sin((1.0 - t) * omega) / sinom;
		scalerot1 = (float)sin(t * omega) / sinom;
	}
	else
	{ 
		// rot0 and rot1 very close - just do linear interp.
		scalerot0 = 1.0f - t;
		scalerot1 = t;
	}

	for (i = 0; i < 4; i++) // build the new quarternion
		pDest[i] = (float)(scalerot0 * pQ1[i] + scalerot1 * rot1q[i]);
}




#endif
