// impl_common.cpp -- helper routines shared by the client and server interface implementations:
// the shared CommonLT / PhysicsLT implementations, BSP point tests, model node transforms, the
// transform / rotation helpers, compressed vector / position / rotation packet helpers, model node
// queries and file lists. Blood II 2.1 Server.dll 0xea5c..0x110ec (the whole TU) and its Client.exe
// copy (0x27d80..0x2c65f).
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: C:\proj\DE\Shared\impl_common.cpp (Shogo 2.2 debug build path; link order
//   Huffman.cpp < impl_common.cpp < interlink.cpp bounds the TU).
// Seeds (Jupiter, assets/external/jupiter_jsj2008): runtime/shared/src/mathlt_impl.cpp (CLTMath bodies =
//   LT1's ic_ transform helpers), runtime/shared/src/impl_common.cpp (file lists, anim index, string free,
//   random), runtime/shared/src/compress.cpp (CCompress = LT1's compressed vector / rotation helpers),
//   runtime/shared/src/geomroutines.cpp (perpendicular vector / frame of reference),
//   runtime/shared/src/shared_iltcommon.cpp and shared_iltphysics.cpp (CommonLT / PhysicsLT bodies).
// Back-evolution (ours, from the Blood II 2.1 code): free ic_ functions with pointer arguments (the
//   LT1 ClientDE / ServerDE slot types of the released client_de.h / server_de.h); CommonLT / PhysicsLT
//   are the released AppHeaders classes (common_de.h, physics_lt.h) and SharedCommonLT (Shogo Linux name);
//   CPacket ReadType / WriteType templates (packet.h) instead of ILTMessage; LT1 quaternion routines
//   (quat_lt1.h); the LT1 math templates _CMatrix<T> / _COrientationA<T> (Shogo Linux symbols; bodies from
//   the Blood II code) used by ic_SetupEuler / ic_RotateAroundAxis.
// Names: function names and parameter types are Shogo Linux server.dll symbols (same order as in Blood II);
//   RETURN_ERROR function names are the strings in the image. Struct views, member names marked (ours),
//   local names and comments are OURS. Local declaration orders follow the Shogo Linux build (GCC -O0
//   stack layout) where VC5's operand order depends on them (ic_SetupModelNodeTransform, ic_AlignRotation,
//   ic_WriteYRotation).
// Packet access goes through the LT1 typed helpers CPacket::ReadByte / ReadWord / ReadFloat / WriteByte /
//   WriteWord / WriteFloat (Shogo Linux symbols; inline wrappers of ReadType / WriteType): VC5 /O2 limits
//   the inline expansions per function, and the wrappers reproduce which packet template call Client.exe
//   leaves out of line (ic_ReallyWriteCompressRotation keeps its first WriteType<DBYTE> call).
// Verified: Server.dll / Client.exe strict (scripts/build_engine.py -> engverify); residues in the report.

// OURS: TU-context guard -- packet.h declares the LT1 typed read/write helpers (CPacket::ReadByte ..
// WriteFloat, Shogo Linux symbols) only for this TU; see packet.h.
#define __IMPL_COMMON_CPP__
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "bdefs.h"
#include "common_de.h"
#include "physics_lt.h"
#include "packet.h"
#include "de_file.h"
#include "de_memory.h"
#include "impl_common.h"

// ---------------------------------------------------------------------------------------------
// Views (OURS) of the engine structures this TU reads; offsets [STRICT] from its code.
// ---------------------------------------------------------------------------------------------

struct WorldBsp_t;

// A world poly (0x34 bytes): what an object stands on.
struct WorldPoly_t
{
	DDWORD		m_Unk_00[2];
	DPlane		*m_pPlane;			// +0x08
	DDWORD		m_Unk_0C[2];
	WorldBsp_t	*m_pWorldBsp;		// +0x14 (ours)
	BYTE		m_Unk_18[0x34 - 0x18];
};

struct WorldBsp_t
{
	BYTE		m_Unk_00[0x10];
	WorldPoly_t	*m_Polies;			// +0x10
	BYTE		m_Unk_14[0xd8 - 0x14];
	DObject		*m_WorldObjects[2];	// +0xd8 indexed by ClientServerType (ours)
	BYTE		m_Unk_E0[0x12c - 0xe0];
	D_WORD		m_Index;			// +0x12c (ours; the HPOLY high word)
};

// The BSP nodes.
struct Node_t
{
	DDWORD		m_Flags;			// +0x00 NF_IN / NF_OUT
	DDWORD		m_Unk_04;
	DPlane		*m_pPlane;			// +0x08
	BYTE		m_Unk_0C[0x2c - 0xc];
	Node_t		*m_Sides[2];		// +0x2c back, front
};
#define NF_IN		1
#define NF_OUT		2

// The engine object.
class DObject
{
public:
	BYTE		m_Unk_00[0x38];
	DVector		m_Pos;				// +0x38
	DRotation	m_Rotation;			// +0x44
	DVector		m_Scale;			// +0x54
	BYTE		m_Unk_60[0x6e - 0x60];
	char		m_ObjectType;		// +0x6e
	BYTE		m_Unk_6F[0x74 - 0x6f];
	DVector		m_Velocity;			// +0x74
	DVector		m_Acceleration;		// +0x80
	float		m_FrictionCoefficient;	// +0x8c
	float		m_Mass;				// +0x90
	float		m_ForceIgnoreLimitSqr;	// +0x94
	DObject		*m_pStandingOn;		// +0x98
	WorldPoly_t	*m_pNodeStandingOn;	// +0x9c
	BYTE		m_Unk_A0[0xb8 - 0xa0];
	DVector		m_Dims;				// +0xb8
	BYTE		m_Unk_C4[0x128 - 0xc4];
};

typedef struct ModelNode_t
{
	char		*m_pName;			// +0x00
} ModelNode;

typedef struct ModelAnim_t
{
	DDWORD		m_Unk_00[2];
	DVector		m_vDims;			// +0x08
	BYTE		m_Unk_14[0x74 - 0x14];
} ModelAnim;

typedef struct Model_t
{
	BYTE		m_Unk_00[0x80];
	ModelNode	**m_FlatNodeList;	// +0x80
	DDWORD		m_nNodes;			// +0x84
	BYTE		m_Unk_88[0xf4 - 0x88];
	ModelAnim	*m_Anims;			// +0xf4
	DDWORD		m_nAnims;			// +0xf8
} Model;

// The model instance's animation tracker (embedded at +0x12c).
typedef struct AnimTracker_t
{
	BYTE		m_Unk_00[0x14];
	Model		*m_pModel;			// +0x14
	BYTE		m_Unk_18[0x20 - 0x18];
	ModelAnim	*m_pPrevAnim;		// +0x20 (ours)
	DDWORD		m_Unk_24[2];
	DDWORD		m_PrevFrame;		// +0x2c (ours)
	ModelAnim	*m_pCurAnim;		// +0x30
	DDWORD		m_Unk_34[2];
	DDWORD		m_CurFrame;			// +0x3c (ours)
	float		m_Percent;			// +0x40 (ours)
} AnimTracker;

typedef struct ModelInstance_t
{
	DObject		m_Object;
	DDWORD		m_Unk_128;
	AnimTracker	m_AnimTracker;		// +0x12c
	BYTE		m_Unk_170[0x17c - 0x170];
	DBYTE		*m_HiddenNodes;		// +0x17c
} ModelInstance;

typedef struct MainWorld_t
{
	BYTE		m_Unk_00[0x74];
	DVector		m_ExtentsMin;		// +0x74
	DVector		m_ExtentsMax;		// +0x80
	DVector		m_ExtentsDiffInv;	// +0x8c
} MainWorld;

struct IC_FileEntry_t
{
	FileEntry	m_Entry;
	char		m_StringData[1];
};
typedef struct IC_FileEntry_t IC_FileEntry;


// Compile-time layout checks (OURS; VC5 has no static_assert). Their number and position (here, before
// the math headers, and one with the prototypes below) are a TU-context hypothesis: VC5 orders commutative
// operands by the declaration count, and this placement keeps quat_ConvertFromMatrix / quat_Slerp (Server.dll
// COMDATs of this TU) and ic_GetPerpendicularVector / ic_GetFileList exact (recon/engine/LOG.md).
#define IC_CHECKOFFSET(type, member, off) \
    typedef char IC_check_##type##_##member[((DDWORD)&((type*)0)->member == (off)) ? 1 : -1];
IC_CHECKOFFSET(DObject, m_Pos, 0x38)
IC_CHECKOFFSET(DObject, m_ObjectType, 0x6e)
IC_CHECKOFFSET(DObject, m_Velocity, 0x74)
IC_CHECKOFFSET(DObject, m_FrictionCoefficient, 0x8c)
IC_CHECKOFFSET(DObject, m_pStandingOn, 0x98)
IC_CHECKOFFSET(DObject, m_Dims, 0xb8)
IC_CHECKOFFSET(ModelInstance, m_AnimTracker, 0x12c)

#include "counter.h"
// OURS: TU-local source fork of recon/libs/lt1quat/quat_lt1.h for an active math-context experiment.
// Its released NOLF ancestry and uncertain LT1 header reconstruction are retained below.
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

	wx = xs * pQuat[3];
	wy = ys * pQuat[3];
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

#include "matrix_ops.h"
#include "Helpers.h"

void str_FreeString(HSTRING hString);
void gr_SetupTransformation(DVector *pPos, float *pRot, DVector *pScale, DMatrix *pMat);	// Server.dll 0xe2c6 (debug-build name, atlas)


// ---------------------------------------------------------------------------------------------
// LT1 math templates (OURS: bodies from the Blood II code; class / method names Shogo Linux symbols).
// ---------------------------------------------------------------------------------------------

template<class T>
class _CMatrix
{
public:
				_CMatrix() {}

	void		SetupRot(_CVector<T> vec, T amount);
	void		Apply(_CMatrix<T> &other, _CMatrix<T> &result);

	T&			El(DDWORD i)	{return m[i>>2][i&3];}

	_CMatrix<T>	operator*(_CMatrix<T> &other)
	{
		_CMatrix<T> ret;

		Apply(other, ret);
		return ret;
	}

	T			m[4][4];
};

template<class T>
class _COrientationA
{
public:
	T&			Pitch()	{return m_Pitch;}
	T&			Yaw()	{return m_Yaw;}
	T&			Roll()	{return m_Roll;}

	void		GetRotation(_CMatrix<T> &mat);

	T			m_Pitch, m_Yaw, m_Roll;
};

typedef _CMatrix<float>			CMatrix;
typedef _COrientationA<float>	COrientation;


// Engine functions used here (OURS: declared locally; the original saw them through the engine headers).
IC_CHECKOFFSET(ModelInstance, m_HiddenNodes, 0x17c)

BOOL		om_IsModelNodeHidden(ModelInstance *pInstance, DDWORD iNode, DDWORD *pIndex);	// 0x1adac
DDWORD		om_GetNumHiddenNodes(ModelInstance *pInstance);		// 0x1ad8e
void		ic_GetPerpendicularVector(DVector *pVec, DVector *pRef, DVector *pPerp);
void		ic_BuildFrameOfReference(DVector *pVec, DVector *pUpRef, DVector *pRight, DVector *pUp, DVector *pForward);
void		ic_ReadCompressVector(CPacket *pPacket, DVector *pVec);
void		ic_ReadCompressWorldPosition(CPacket *pPacket, DVector *pVec, MainWorld *pWorld);
void ic_FreeString(HSTRING hString);
float		ic_Random(float min, float max);
DDWORD		ic_EndCounter(DCounter *pCounter);


// ------------------------------------------------------------------ //
// SharedCommonLT.
// ------------------------------------------------------------------ //

class SharedCommonLT : public CommonLT
{
public:
	virtual DRESULT Parse(ConParse *pParse);
	virtual DRESULT GetObjectType(HOBJECT hObj, DDWORD *type);
	virtual DRESULT GetModelAnimUserDims(HOBJECT hObject, DVector *pDims, HMODELANIM hAnim);
	virtual DRESULT GetRotationVectors(DRotation &rot, DVector &up, DVector &right, DVector &forward);
	virtual DRESULT SetupEuler(DRotation &rot, float pitch, float yaw, float roll);
	virtual DRESULT CreateMessage(LMessage* &pMsg);
};


DRESULT SharedCommonLT::Parse(ConParse *pParse)
{
	return pParse->Parse() ? LT_OK : DE_FINISHED;
}

DRESULT SharedCommonLT::GetObjectType(HOBJECT hObj, DDWORD *type)
{
	if(!hObj)
		RETURN_ERROR(2, CommonLT::GetObjectType, DE_INVALIDPARAMS);

	*type = hObj->m_ObjectType;
    return LT_OK;
}

DRESULT SharedCommonLT::GetModelAnimUserDims(HOBJECT hObject, DVector *pDims, HMODELANIM hAnim)
{
    ModelInstance *pInstance;

	if(!hObject || hObject->m_ObjectType != OT_MODEL)
	{
		RETURN_ERROR(1, CommonLT::GetModelAnimUserDims, DE_INVALIDPARAMS);
	}

	pInstance = reinterpret_cast<ModelInstance*>(hObject);
	if(hAnim >= pInstance->m_AnimTracker.m_pModel->m_nAnims)
	{
		RETURN_ERROR_PARAM(1, CommonLT::GetModelAnimUserDims, DE_INVALIDPARAMS, "invalid hAnim");
	}

	VEC_COPY(*pDims, pInstance->m_AnimTracker.m_pModel->m_Anims[hAnim].m_vDims);
    return LT_OK;
}

DRESULT SharedCommonLT::GetRotationVectors(DRotation &rot, DVector &up, DVector &right, DVector &forward)
{
	quat_GetVectors((float*)&rot, (float*)&right, (float*)&up, (float*)&forward);
    return LT_OK;
}

DRESULT SharedCommonLT::SetupEuler(DRotation &rot, float pitch, float yaw, float roll)
{
	return ic_SetupEuler(&rot, pitch, yaw, roll);
}

DRESULT SharedCommonLT::CreateMessage(LMessage* &pMsg)
{
	CPacket *pPacket;

	pPacket = packet_Get();
	pMsg = &((*pPacket).m_Message);
    return LT_OK;
}


// ------------------------------------------------------------------ //
// PhysicsLT.
// ------------------------------------------------------------------ //

DRESULT PhysicsLT::GetFrictionCoefficient(HOBJECT hObj, float &coeff)
{
	if(!hObj)
		RETURN_ERROR(2, PhysicsLT::GetFrictionCoefficient, DE_INVALIDPARAMS);

	coeff = hObj->m_FrictionCoefficient;
	return LT_OK;
}

DRESULT PhysicsLT::SetFrictionCoefficient(HOBJECT hObj, float coeff)
{
	if(!hObj)
		RETURN_ERROR(2, PhysicsLT::SetFrictionCoefficient, DE_INVALIDPARAMS);

	hObj->m_FrictionCoefficient = coeff;
	return LT_OK;
}

DRESULT PhysicsLT::GetForceIgnoreLimit(HOBJECT hObj, float &limit)
{
	if(!hObj)
		RETURN_ERROR(2, PhysicsLT::GetForceIgnoreLimit, DE_INVALIDPARAMS);

	limit = (float)sqrt(hObj->m_ForceIgnoreLimitSqr);
	return LT_OK;
}

DRESULT PhysicsLT::SetForceIgnoreLimit(HOBJECT hObj, float limit)
{
	if(!hObj)
		RETURN_ERROR(2, PhysicsLT::GetForceIgnoreLimit, DE_INVALIDPARAMS);

	hObj->m_ForceIgnoreLimitSqr = limit * limit;
	return LT_OK;
}

DRESULT PhysicsLT::GetVelocity(HOBJECT hObj, DVector *pVel)
{
	if(hObj && pVel)
	{
		VEC_COPY(*pVel, hObj->m_Velocity);
		return LT_OK;
	}

	RETURN_ERROR(1, CommonLT::GetVelocity, DE_INVALIDPARAMS);
}

DRESULT PhysicsLT::GetAcceleration(HOBJECT hObj, DVector *pAccel)
{
	if(hObj && pAccel)
	{
		VEC_COPY(*pAccel, hObj->m_Acceleration);
		return LT_OK;
	}

	RETURN_ERROR(2, CommonLT::GetAcceleration, DE_INVALIDPARAMS);
}

DRESULT PhysicsLT::GetObjectMass(HOBJECT hObj, float &mass)
{
	if(!hObj)
		RETURN_ERROR(2, CommonLT::GetObjectMass, DE_INVALIDPARAMS);

	mass = hObj->m_Mass;
	return LT_OK;
}

DRESULT PhysicsLT::SetObjectMass(HOBJECT hObj, float mass)
{
	if(!hObj)
		RETURN_ERROR(2, CommonLT::GetObjectMass, DE_INVALIDPARAMS);

	hObj->m_Mass = mass;
	return LT_OK;
}

DRESULT PhysicsLT::GetStandingOn(HOBJECT hObj, CollisionInfo *pInfo)
{
	DObject *pStandingOn;
	WorldBsp_t *pBsp;

	if(!hObj || !pInfo)
	{
		RETURN_ERROR(2, PhysicsLT::GetStandingOn, DE_INVALIDPARAMS);
	}

	// Stopping velocity only applies when MID_TOUCHNOTIFY is sent.
	pInfo->m_vStopVel.Init();

	// Check if we are standing on something...
	if((pStandingOn = hObj->m_pStandingOn) != DNULL)
	{
		// Check if it is a world poly...
		if(hObj->m_pNodeStandingOn)
		{
			pBsp = hObj->m_pNodeStandingOn->m_pWorldBsp;
			VEC_COPY(pInfo->m_Plane.m_Normal, hObj->m_pNodeStandingOn->m_pPlane->m_Normal);
			pInfo->m_Plane.m_Dist = hObj->m_pNodeStandingOn->m_pPlane->m_Dist;
			pInfo->m_hObject = hObj->m_pNodeStandingOn->m_pWorldBsp->m_WorldObjects[m_ClientServerType];
			pInfo->m_hPoly = (hObj->m_pNodeStandingOn - pBsp->m_Polies) | ((DDWORD)pBsp->m_Index << 16);
		}
		// It's an object...
		else
		{
			pInfo->m_Plane.m_Normal.Init(0.0f, 1.0f, 0.0f);
			pInfo->m_Plane.m_Dist = pStandingOn->m_Pos.y + pStandingOn->m_Dims.y;
			pInfo->m_hObject = pStandingOn;
			pInfo->m_hPoly = 0;
		}
	}
	// Not standing on anything...
	else
	{
		pInfo->m_hObject = DNULL;
	}

	return LT_OK;
}

DRESULT PhysicsLT::GetObjectDims(HOBJECT hObj, DVector *pDims)
{
	if(!hObj || !pDims)
	{
		RETURN_ERROR(2, PhysicsLT::GetObjectDims, DE_INVALIDPARAMS);
	}

	*pDims = hObj->m_Dims;
	return LT_OK;
}


// ------------------------------------------------------------------ //
// Helpers.
// ------------------------------------------------------------------ //

void ic_GetPerpendicularVector(DVector *pVec, DVector *pRef, DVector *pPerp)
{
	float dot, t;
	DVector temp, tempRef;

	if(!pRef)
	{
		tempRef.Init(0, 1, 0);
		pRef = &tempRef;
	}

	VEC_COPY(*pPerp, *pRef);

	// Are pRef and pVec the same?  If not, we can exit.
		dot = VEC_DOT(*pVec, *pPerp);
		if(dot > 0.99f || dot < -0.99f)
		{
		// Try to modify it as little as possible.
		pPerp->x += 5.0f;
		pPerp->y += 5.0f;
		pPerp->z += 5.0f;
		VEC_NORM(*pPerp);

		dot = VEC_DOT(*pVec, *pPerp);
		if(dot > 0.99f || dot < -0.99f)
		{
			pPerp->x += 5.0f;
			pPerp->y -= 2.0f;
			pPerp->z -= 5.0f;
			VEC_NORM(*pPerp);
		}
	}

	// Make pVec and pPerp linear independent.
	t = -VEC_DOT(*pVec, *pPerp);
	VEC_MULSCALAR(temp, *pVec, t);
	VEC_ADD(*pPerp, *pPerp, temp);
	VEC_NORM(*pPerp);
}

void ic_BuildFrameOfReference(DVector *pVec, DVector *pUpRef, DVector *pRight, DVector *pUp, DVector *pForward)
{
	DVector tempRef;

	VEC_COPY(*pForward, *pVec);
	VEC_NORM(*pForward);

	// Treat the vector as the forward vector and come up with 2 other vectors.
	if(pUpRef)
	{
		VEC_COPY(tempRef, *pUpRef);
		VEC_NORM(tempRef);
		ic_GetPerpendicularVector(pForward, &tempRef, pUp);
	}
	else
	{
		ic_GetPerpendicularVector(pForward, DNULL, pUp);
	}

	// Create the right vector.
	VEC_CROSS(*pRight, *pForward, *pUp);
}

// Walks a sphere down the BSP: returns 2 if it straddles a visible split, otherwise whether it's inside.
int ci_GetSphereBSPStatus(Node_t *pRoot, DVector *pCenter, float radius)
{
	Node_t *nodeStack[500];
	Node_t **pStackPos;
	float dist;

	pStackPos = nodeStack;
	for(;;)
	{
		while(pRoot->m_Flags & (NF_IN|NF_OUT))
		{
			if(pStackPos == nodeStack)
				return pRoot->m_Flags & NF_IN;

			pStackPos--;
			pRoot = *pStackPos;
		}

		dist = VEC_DOT(pRoot->m_pPlane->m_Normal, *pCenter) - pRoot->m_pPlane->m_Dist;
		if(dist > radius)
		{
		pRoot = pRoot->m_Sides[1];
	}
		else if(dist < -radius)
		{
			pRoot = *(pRoot->m_Sides);
		}
		else
		{
			if(pRoot->m_Sides[0]->m_Flags & NF_OUT)
				return 2;

			*pStackPos = pRoot->m_Sides[0];
			pStackPos++;
		pRoot = pRoot->m_Sides[1];
	}
}
}

int ci_IsPointInsideBSP(Node_t *pRoot, DVector *pPoint)
{
	float dist;

	while(1)
	{
		if(pRoot->m_Flags & NF_OUT)
			return FALSE;

		if(pRoot->m_Flags & NF_IN)
			return TRUE;

		dist = VEC_DOT(pRoot->m_pPlane->m_Normal, *pPoint) - pRoot->m_pPlane->m_Dist;
		pRoot = pRoot->m_Sides[dist > 0.0f];
	}
}


void		model_GetNodeTransform(Model *pModel, ModelAnim *pAnim1, ModelAnim *pAnim2, DDWORD frame1,
				DDWORD frame2, float percent, DDWORD iNode, DMatrix *pInstanceMat, DMatrix *pMat);	// 0x14f57

// ------------------------------------------------------------------ //
// Model nodes.
// ------------------------------------------------------------------ //

BOOL ic_FindModelNode(Model *pModel, char *pNodeName, DDWORD *pNodeIndex)
{
	DDWORD i;

	for(i=0; i < pModel->m_nNodes; i++)
	{
		if(CHelpers::UpperStrcmp(pModel->m_FlatNodeList[i]->m_pName, pNodeName))
		{
			*pNodeIndex = i;
			return TRUE;
		}
	}

	return FALSE;
}

void ic_SetupModelNodeTransform(ModelInstance *pInstance, DDWORD iNode, DVector *pPos, DRotation *pRot)
{
	DMatrix mInstance, mNode;
	DVector	up, right, forward;
	Model *pModel;
	float mag;

	pModel = pInstance->m_AnimTracker.m_pModel;

	gr_SetupTransformation(&pInstance->m_Object.m_Pos, (float*)&pInstance->m_Object.m_Rotation,
		&pInstance->m_Object.m_Scale, &mInstance);
	mInstance.m[0][2] = -mInstance.m[0][2];
	mInstance.m[1][2] = -mInstance.m[1][2];
	mInstance.m[2][2] = -mInstance.m[2][2];
	mInstance.m[3][2] = -mInstance.m[3][2];

	model_GetNodeTransform(pModel, pInstance->m_AnimTracker.m_pPrevAnim, pInstance->m_AnimTracker.m_pCurAnim,
		pInstance->m_AnimTracker.m_PrevFrame, pInstance->m_AnimTracker.m_CurFrame,
		pInstance->m_AnimTracker.m_Percent, iNode, &mInstance, &mNode);
	mNode.m[0][2] = -mNode.m[0][2];
	mNode.m[1][2] = -mNode.m[1][2];
	mNode.m[2][2] = -mNode.m[2][2];
	mNode.m[3][2] = -mNode.m[3][2];

	pPos->x = mNode.m[0][3];
	pPos->y = mNode.m[1][3];
	pPos->z = mNode.m[2][3];

	// Take the scale out of the rotation.
	if(pInstance->m_Object.m_Scale.x != 1.0f || pInstance->m_Object.m_Scale.y != 1.0f ||
		pInstance->m_Object.m_Scale.z != 1.0f)
	{
		Mat_GetBasisVectors(&mNode, &right, &up, &forward);

		mag = VEC_MAG(right);
		VEC_DIVSCALAR(right, right, mag);
		mag = VEC_MAG(up);
		VEC_DIVSCALAR(up, up, mag);
        VEC_CROSS(forward, up, right);

		Mat_SetBasisVectors(&mNode, &right, &up, &forward);
	}

	quat_ConvertFromMatrix((float*)pRot, mNode.m);
}

DBOOL ic_GetModelNodeTransform(HOBJECT hObj, char *pNodeName, DVector *pPos, DRotation *pRot)
{
    ModelInstance *pInstance;
	Model *pModel;
	DDWORD iNode;

	if(!hObj || hObj->m_ObjectType != OT_MODEL)
		return FALSE;

	pInstance = (ModelInstance*)hObj;
	pModel = pInstance->m_AnimTracker.m_pModel;
	if(!pInstance->m_AnimTracker.m_pCurAnim)
		return FALSE;

	if(!ic_FindModelNode(pModel, pNodeName, &iNode))
		return FALSE;

	ic_SetupModelNodeTransform(pInstance, iNode, pPos, pRot);
	return TRUE;
}

void ic_SetupModelNodeTransform2(ModelInstance *pInstance, DVector *pPos, DRotation *pRot,
	DVector *pScale, DDWORD iNode, DMatrix *pMat)
{
	DMatrix mInstance;
	Model *pModel;

	pModel = pInstance->m_AnimTracker.m_pModel;

	gr_SetupTransformation(pPos, (float*)pRot, pScale, &mInstance);
	mInstance.m[0][2] = -mInstance.m[0][2];
	mInstance.m[1][2] = -mInstance.m[1][2];
	mInstance.m[2][2] = -mInstance.m[2][2];
	mInstance.m[3][2] = -mInstance.m[3][2];

	model_GetNodeTransform(pModel, pInstance->m_AnimTracker.m_pPrevAnim, pInstance->m_AnimTracker.m_pCurAnim,
		pInstance->m_AnimTracker.m_PrevFrame, pInstance->m_AnimTracker.m_CurFrame,
		pInstance->m_AnimTracker.m_Percent, iNode, &mInstance, pMat);
	pMat->m[0][2] = -pMat->m[0][2];
	pMat->m[1][2] = -pMat->m[1][2];
	pMat->m[2][2] = -pMat->m[2][2];
	pMat->m[3][2] = -pMat->m[3][2];
}


// ------------------------------------------------------------------ //
// Transforms and rotations.
// ------------------------------------------------------------------ //

void ic_SetupTransformationMatrix(DMatrix *pMat, DVector *pPos, DRotation *pRot)
{
	gr_SetupTransformation(pPos, (float*)pRot, DNULL, pMat);
}

void ic_SetupTranslationMatrix(DMatrix *pMat, DVector *pPos)
{
	gr_SetupTransformation(pPos, DNULL, DNULL, pMat);
}

void ic_SetupRotationMatrix(DMatrix *pMat, DRotation *pRot)
{
	gr_SetupTransformation(DNULL, (float*)pRot, DNULL, pMat);
}

void ic_SetupTranslationFromMatrix(DVector *pPos, DMatrix *pMat)
{
	pPos->x = pMat->m[0][3];
	pPos->y = pMat->m[1][3];
	pPos->z = pMat->m[2][3];
}

void ic_SetupRotationFromMatrix(DRotation *pRot, DMatrix *pMat)
{
	quat_ConvertFromMatrix((float*)pRot, pMat->m);
}

void ic_StartCounter(DCounter *pCounter)
{
	cnt_StartCounter((Counter*)pCounter);
}

DDWORD ic_EndCounter(DCounter *pCounter)
{
	return cnt_EndCounter((Counter*)pCounter);
}

DRESULT ic_InterpolateRotation(DRotation *pDest, DRotation *pRot1, DRotation *pRot2, float t)
{
	quat_Slerp((float*)pDest, (float*)pRot1, (float*)pRot2, t);
    return LT_OK;
}

DRESULT ic_SetupEuler(DRotation *pRot, float pitch, float yaw, float roll)
{
	CMatrix mat;

	// The (pitch, yaw, roll) arguments are used in place as the orientation (both modules pass &pitch as
	// the _COrientationA object; the Shogo Linux build fills a local orientation instead).
	((COrientation*)&pitch)->GetRotation(mat);
	quat_ConvertFromMatrix((float*)pRot, mat.m);
	return LT_OK;
}

void ic_GetRotationVectorsFromMatrix(DMatrix *pMat, DVector *pUp, DVector *pRight, DVector *pForward)
{
	Mat_GetBasisVectors(pMat, pRight, pUp, pForward);
}

void ic_RotateAroundAxis(DRotation *pRot, DVector *pAxis, float amount)
{
	CMatrix mat, rotation;

	// Get the quaternion.
	quat_ConvertToMatrix((float*)pRot, mat.m);

	// Setup a rotation matrix and apply it.
	rotation.SetupRot(*pAxis, amount);
	mat = rotation * mat;

	quat_ConvertFromMatrix((float*)pRot, mat.m);
}

void ic_EulerRotateX(DRotation *pRot, float amount)
{
	DVector	up, right, forward;

	quat_GetVectors((float*)pRot, (float*)&right, (float*)&up, (float*)&forward);
	ic_RotateAroundAxis(pRot, &right, amount);
}

void ic_EulerRotateY(DRotation *pRot, float amount)
{
	DVector	up, right, forward;

	quat_GetVectors((float*)pRot, (float*)&right, (float*)&up, (float*)&forward);
	ic_RotateAroundAxis(pRot, &up, amount);
}

void ic_EulerRotateZ(DRotation *pRot, float amount)
{
	DVector	up, right, forward;

	quat_GetVectors((float*)pRot, (float*)&right, (float*)&up, (float*)&forward);
	ic_RotateAroundAxis(pRot, &forward, amount);
}

DBOOL ic_UpperStrcmp(char *pStr1, char *pStr2)
{
	return CHelpers::UpperStrcmp(&pStr1[0], &pStr2[0]);
}


// ------------------------------------------------------------------ //
// Compressed message data.
// ------------------------------------------------------------------ //

#define SIGN(x)                     ((x)<0 ? -1 : 1)

// Writes a vector in 9 bytes:
//
// Range value:		4 bytes
// Vector vals:		3 bytes
//
// Coord A is used as the range and it can be x,y or z.  The Order bits tell which position the Coord A is.
void ic_WriteCompressVector(CPacket *pPacket, DVector *pVal)
{
	float fA, fB, fC, fAbsA, fAbsVec;
	DDWORD dwB, dwC;
	DBYTE order;

	// Pick X as the coord with largest mag...
	fAbsVec = ( float )fabs( pVal->x );
	fA = pVal->x;	fB = pVal->y;	fC = pVal->z;
	fAbsA = fAbsVec;
	order = 0;

	// Check if y has bigger mag...
	fAbsVec = ( float )fabs( pVal->y );
	if( fAbsVec > fAbsA )
	{
		fA = pVal->y;
		fB = pVal->x;
		fAbsA = fAbsVec;
		order = ( 1 << 6 );
	}
	
	// Check if z has bigger mag...
	fAbsVec = ( float )fabs( pVal->z );
	if( fAbsVec > fAbsA )
	{
		fA = pVal->z;
		fB = pVal->x;
		fC = pVal->y;
		fAbsA = fAbsVec;
		order = ( 1 << 7 );
	}

	// Create scaled value for B coord...
	dwB = ( DDWORD )(( fabs( fB ) / fAbsA ) * (( 1 << 18 ) - 1 ));
	order |= ((( dwB >> 16 ) & 0x03 ) << 3 );
	if( SIGN( fB ) != SIGN( fA ))
	{
		order |= ( 1 << 5 );
	}

	// Create scaled value for C coord...
	dwC = ( DDWORD )(( fabs( fC ) / fAbsA ) * (( 1 << 18 ) - 1 ));
	order |= ( dwC >> 16 ) & 0x03;
	if( SIGN( fC ) != SIGN( fA ))
	{
		order |= ( 1 << 2 );
	}

	pPacket->WriteFloat(fA);
	pPacket->WriteWord((D_WORD)dwB);
	pPacket->WriteWord((D_WORD)dwC);
	pPacket->WriteByte(order);
}

void ic_ReadCompressVector(CPacket *pPacket, DVector *pVal)
{
	float fA, fB, fC;
	DDWORD dwB, dwC, dwTemp;
	DBYTE order;

	fA = pPacket->ReadFloat();
	dwB = pPacket->ReadWord();
	dwC = pPacket->ReadWord();
	order = pPacket->ReadByte();

	dwTemp = (( order >> 3 ) & 0x03 ) << 16;
	dwB += dwTemp;
	fB = ( fA * dwB ) / ( float )( 1 << 18 );
	if( order & ( 1 << 5 ))
		fB *= -1.0f;

	dwTemp = ( order & 0x03 ) << 16;
	dwC += dwTemp;
	fC = ( fA * dwC ) / ( float )( 1 << 18 );
	if( order & ( 1 << 2 ))
		fC *= -1.0f;

	switch( order >> 6 )
	{
		default:
		case 0:
			pVal->x = fA;
			pVal->y = fB;
			pVal->z = fC;
			break;
		case 1:
			pVal->x = fB;
			pVal->y = fA;
			pVal->z = fC;
			break;
		case 2:
			pVal->x = fB;
			pVal->y = fC;
			pVal->z = fA;
			break;
	}
}

void ic_EncodeCompressWorldPosition(CompWorldPos *pPos, DVector *pVal, MainWorld *pWorld)
{
	DDWORD xVal, yVal, zVal, extra;

	xVal = (DDWORD)((pVal->x - pWorld->m_ExtentsMin.x) * pWorld->m_ExtentsDiffInv.x * 65536.0f);
	yVal = (DDWORD)((pVal->y - pWorld->m_ExtentsMin.y) * pWorld->m_ExtentsDiffInv.y * 65536.0f);
	zVal = (DDWORD)((pVal->z - pWorld->m_ExtentsMin.z) * pWorld->m_ExtentsDiffInv.z * 65536.0f);

	extra = (xVal | yVal | zVal) >> 16;
	pPos->m_Pos[0] = (D_WORD)xVal;
	pPos->m_Pos[1] = (D_WORD)yVal;
	pPos->m_Pos[2] = (D_WORD)zVal;
	pPos->m_Extra = (DBYTE)extra;
}

void ic_ReallyWriteCompressWorldPosition(CPacket *pPacket, CompWorldPos *pPos)
{
	pPacket->WriteWord(pPos->m_Pos[0]);
	pPacket->WriteWord(pPos->m_Pos[1]);
	pPacket->WriteWord(pPos->m_Pos[2]);
}

void ic_WriteCompressWorldPosition(CPacket *pPacket, DVector *pPos, MainWorld *pWorld)
{
	CompWorldPos compPos;

	ic_EncodeCompressWorldPosition(&compPos, pPos, pWorld);
	ic_ReallyWriteCompressWorldPosition(pPacket, &compPos);
}

void ic_ReadCompressWorldPosition(CPacket *pPacket, DVector *pPos, MainWorld *pWorld)
{
	DDWORD pos[3];
	DVector vPercent;

	pos[0] = pPacket->ReadWord();
	pos[1] = pPacket->ReadWord();
	pos[2] = pPacket->ReadWord();

	vPercent.x = (float)pos[0] / 65536.0f;
	vPercent.y = (float)pos[1] / 65536.0f;
	vPercent.z = (float)pos[2] / 65536.0f;

	// Scale the percentages back into the world's extents.
	pPos->x = (pWorld->m_ExtentsMax.x - pWorld->m_ExtentsMin.x) * vPercent.x
		+ pWorld->m_ExtentsMin.x;
	pPos->y = (pWorld->m_ExtentsMax.y - pWorld->m_ExtentsMin.y) * vPercent.y
		+ pWorld->m_ExtentsMin.y;
	pPos->z = (pWorld->m_ExtentsMax.z - pWorld->m_ExtentsMin.z) * vPercent.z
		+ pWorld->m_ExtentsMin.z;
}


// How close the reconstructed up vector must be to the real one before a rotation is sent in
// 3 bytes (OURS: comment; the value is the 0.999 constant of the Blood II code).
#define ROTATION_COMPRESS_LIMIT 0.999f

inline void ic_UncompressSuperRotation(char *bytes, DVector *up, DVector *forward)
{
	float t;

	forward->x = ((bytes[1] / 127.0f) - 0.5f) * 2.0f;
	forward->y = ((bytes[0] / 127.0f) - 0.5f) * 2.0f;
	forward->z = (float)bytes[2] / 127.0f;

	// Compressed.. figure out the up vector.
	VEC_SET(*up, forward->x, forward->y+50.0f, forward->z); // Here's our fake up vector.
	t = -VEC_DOT(*forward, *up) / VEC_MAGSQR(*forward);
	VEC_ADDSCALED(*up, *up, *forward, t);
}

void ic_EncodeCompressRotation(DRotation *pRot, CompRot *pCompRot)
{
	DMatrix mat;
	BOOL bSuperCompressed;
	DVector testUp, testForward;
	DVector realUp;
	float dot;

	quat_ConvertToMatrix((float*)pRot, mat.m);
	realUp.x = mat.m[0][1];
	realUp.y = mat.m[1][1];
	realUp.z = mat.m[2][1];

	pCompRot->m_Bytes[0] = (char)((1.0f + mat.m[1][2]) * 63.9f);
	pCompRot->m_Bytes[1] = (char)((1.0f + mat.m[0][2]) * 63.9f);
	pCompRot->m_Bytes[2] = (char)(mat.m[2][2] * 127.9f);
	pCompRot->m_Bytes[3] = (char)(mat.m[0][1] * 127.9f);
	pCompRot->m_Bytes[4] = (char)(mat.m[1][1] * 127.9f);
	pCompRot->m_Bytes[5] = (char)(mat.m[2][1] * 127.9f);

	// Figure out if we can reduce it to 3 bytes.
	bSuperCompressed = FALSE;
	ic_UncompressSuperRotation(pCompRot->m_Bytes, &testUp, &testForward);
	if(VEC_MAGSQR(testUp) > 0.1f)
	{
		// Compare the reconstructed up vector with the real one.
		VEC_NORM(testUp);
		
		dot = VEC_DOT(testUp, realUp);
		if(dot > ROTATION_COMPRESS_LIMIT)
		{
			bSuperCompressed = TRUE;
		}
		else if(dot < -ROTATION_COMPRESS_LIMIT)
		{
			bSuperCompressed = TRUE;
			pCompRot->m_Bytes[1] = pCompRot->m_Bytes[1] == 0 ? -1 : -pCompRot->m_Bytes[1];
		}
	}
	
	if(bSuperCompressed)
	{
		pCompRot->m_Bytes[0] = pCompRot->m_Bytes[0] == 0 ? -1 : -pCompRot->m_Bytes[0];
	}
}

void ic_ReallyWriteCompressRotation(CPacket *pPacket, CompRot *pCompRot)
{
	pPacket->WriteByte((DBYTE)pCompRot->m_Bytes[0]);
	pPacket->WriteByte((DBYTE)pCompRot->m_Bytes[1]);
	pPacket->WriteByte((DBYTE)pCompRot->m_Bytes[2]);

	if(pCompRot->m_Bytes[0] >= 0)
	{
		pPacket->WriteByte((DBYTE)pCompRot->m_Bytes[3]);
		pPacket->WriteByte((DBYTE)pCompRot->m_Bytes[4]);
		pPacket->WriteByte((DBYTE)pCompRot->m_Bytes[5]);
	}
}

void ic_WriteCompressRotation(CPacket *pPacket, DRotation *pRot)
{
	CompRot compRot;

	ic_EncodeCompressRotation(pRot, &compRot);
	ic_ReallyWriteCompressRotation(pPacket, &compRot);
}

inline void ic_UncompressRotation(char *bytes, DRotation *pRot)
{
	DMatrix mat;
	DVector right, up, forward;
	BOOL bFlip;

	if(bytes[0] < 0)
	{
		bytes[0] = -bytes[0];

		bFlip = FALSE;
		if(bytes[1] < 0)
		{
			bytes[1] = -bytes[1];
			bFlip = TRUE;
		}

		ic_UncompressSuperRotation(bytes, &up, &forward);

		VEC_NORM(up);
		VEC_NORM(forward);

		if(bFlip)
		{
			VEC_NEGATE(up, up);
		}
	}
	else
	{
		forward.y = ((bytes[0] / 127.0f) - 0.5f) * 2.0f;
		forward.x = ((bytes[1] / 127.0f) - 0.5f) * 2.0f;
		forward.z = (float)bytes[2] / 127.0f;

		up.x = (float)bytes[3] / 127.0f;
		up.y = (float)bytes[4] / 127.0f;
		up.z = (float)bytes[5] / 127.0f;
	}

	// Fixup.
	VEC_CROSS(right, forward, up);
	VEC_CROSS(forward, up, right); // This ensures that all 3 are orthogonal.
	VEC_NORM(right);
	VEC_NORM(forward);
	VEC_CROSS(up, right, forward);

	Mat_SetBasisVectors(&mat, &right, &up, &forward);
	quat_ConvertFromMatrix((float*)pRot, mat.m);
}

void ic_ReadCompressRotation(CPacket *pPacket, DRotation *pRot)
{
	CompRot compRot;

	compRot.m_Bytes[0] = (char)pPacket->ReadByte();
	compRot.m_Bytes[1] = (char)pPacket->ReadByte();
	compRot.m_Bytes[2] = (char)pPacket->ReadByte();

	if(compRot.m_Bytes[0] >= 0)
	{
		compRot.m_Bytes[3] = (char)pPacket->ReadByte();
		compRot.m_Bytes[4] = (char)pPacket->ReadByte();
		compRot.m_Bytes[5] = (char)pPacket->ReadByte();
	}

	ic_UncompressRotation(compRot.m_Bytes, pRot);
}

void ic_WriteYRotation(CPacket *pPacket, DRotation *pRot)
{
	DMatrix mat;
	DVector	up, right, forward;
	float fAngle;
	char angle;

	quat_ConvertToMatrix((float*)pRot, mat.m);
	Mat_GetBasisVectors(&mat, &right, &up, &forward);
	fAngle = static_cast<float>(atan2(forward.x, forward.z));
	angle = static_cast<char>(fAngle * (127.0f / MATH_PI));
	pPacket->WriteByte((DBYTE)angle);
}

void ic_ReadYRotation(CPacket *pPacket, DRotation *pRot)
{
	float angle;

	angle = (float)(char)pPacket->ReadByte() / 127.0f;
	angle *= MATH_PI;
	ic_SetupEuler(pRot, 0.0f, angle, 0.0f);
}

void ic_AlignRotation(DRotation *pRot, DVector *pVector, DVector *pUp)
{
	DMatrix mat;
	DVector forward, right, up;

	// Get a frame of reference.
	ic_BuildFrameOfReference(pVector, pUp, &right, &up, &forward);

	MAT_SET(mat,
		right.x, up.x, forward.x, 0.0f,
		right.y, up.y, forward.y, 0.0f,
		right.z, up.z, forward.z, 0.0f,
		0.0f, 0.0f, 0.0f, 1.0f);
	quat_ConvertFromMatrix((float*)pRot, mat.m);
}


// ------------------------------------------------------------------ //
// Model and misc interface functions.
// ------------------------------------------------------------------ //

DRESULT ic_GetNextModelNode(HOBJECT hObject, HMODELNODE hNode, HMODELNODE *pNext)
{
	Model *pModel;
	DDWORD index;

	if(!hObject || hObject->m_ObjectType != OT_MODEL)
		RETURN_ERROR(1, GetNextModelNode, DE_INVALIDPARAMS);

	pModel = ((ModelInstance*)hObject)->m_AnimTracker.m_pModel;

	if(hNode == INVALID_MODEL_NODE)
		index = (DDWORD)-1;
	else
		index = hNode;

	if((index+1) >= pModel->m_nNodes)
	{
		return DE_FINISHED;
	}
	else
	{
		*pNext = index + 1;
		return LT_OK;
	}
}

DRESULT ic_GetModelNodeName(HOBJECT hObject, HMODELNODE hNode, char *pName, DDWORD maxLen)
{
	Model *pModel;

	if(hNode && maxLen && hObject && hObject->m_ObjectType == OT_MODEL)
	{
		pModel = ((ModelInstance*)hObject)->m_AnimTracker.m_pModel;
		if(hNode >= pModel->m_nNodes)
			RETURN_ERROR(1, GetNextModelNode, DE_INVALIDPARAMS);

		strncpy(&pName[0], pModel->m_FlatNodeList[hNode]->m_pName, maxLen-1);
		return LT_OK;
	}

	RETURN_ERROR(1, GetNextModelNode, DE_INVALIDPARAMS);
}

DRESULT ic_GetModelNodeHideStatus(HOBJECT hObj, char *pNodeName, DBOOL *pHidden)
{
	DDWORD iNode, index;

	if(!hObj || hObj->m_ObjectType != OT_MODEL)
		RETURN_ERROR(1, GetModelNodeHideStatus, DE_INVALIDPARAMS);

	if(!ic_FindModelNode(((ModelInstance*)hObj)->m_AnimTracker.m_pModel, pNodeName, &iNode))
		RETURN_ERROR(1, GetModelNodeHideStatus, DE_NODENOTFOUND);

	*pHidden = (DBOOL)om_IsModelNodeHidden((ModelInstance*)hObj, iNode, &index);
	return LT_OK;
}

DRESULT ic_SetModelNodeHideStatus(HOBJECT hObj, char *pNodeName, DBOOL bHidden)
{
    ModelInstance *pInstance;
	DDWORD iNode, index, nHidden;
	DBYTE *pOldList;

	pInstance = (ModelInstance*)hObj;
	if(!hObj || hObj->m_ObjectType != OT_MODEL)
		RETURN_ERROR(1, SetModelNodeHideStatus, DE_INVALIDPARAMS);

	if(!ic_FindModelNode(pInstance->m_AnimTracker.m_pModel, pNodeName, &iNode))
		RETURN_ERROR(1, SetModelNodeHideStatus, DE_NODENOTFOUND);

	if(om_IsModelNodeHidden(pInstance, iNode, &index) == (bHidden != 0))
		return LT_NOCHANGE;

	nHidden = om_GetNumHiddenNodes(pInstance);
	if(bHidden)
	{
		// Add it to the list.
		pOldList = pInstance->m_HiddenNodes;
		pInstance->m_HiddenNodes = (DBYTE*)dalloc(nHidden + 2);
		if(!pInstance->m_HiddenNodes)
			RETURN_ERROR(1, SetModelNodeHideStatus, DE_ERROR);

		memcpy(pInstance->m_HiddenNodes, pOldList, nHidden);
		pInstance->m_HiddenNodes[nHidden] = (DBYTE)iNode;
		pInstance->m_HiddenNodes[nHidden+1] = 0xFF;

		if(pOldList)
			dfree(pOldList);
	}
	else
	{
		// Remove it from the list.
		memmove(&pInstance->m_HiddenNodes[index], &pInstance->m_HiddenNodes[index+1], nHidden - index);
	}

	return LT_OK;
}

ModelAnim*	model_FindAnim(Model *pModel, char *pName);		// Server.dll 0x151d0 (two arguments in 2.1)

// ----------------------------------------------------------------------- //
// Looks thru the model animations and finds one with the given number.
// Returns (DDWORD)-1 if it can't find it or if it's a bad object.
// ----------------------------------------------------------------------- //

HMODELANIM ic_GetAnimIndex(HOBJECT hObj, char *pAnimName)
{
	Model *pModel;
	ModelAnim *pAnim;

	if(!hObj || hObj->m_ObjectType != OT_MODEL)
		return (HMODELANIM)-1;

	pModel = ((ModelInstance*)hObj)->m_AnimTracker.m_pModel;
	pAnim = model_FindAnim(pModel, pAnimName);

	if(pAnim)
		return pAnim - pModel->m_Anims;
	else
		return (HMODELANIM)-1;
}

void ic_FreeString(HSTRING hString)
{
	if(hString)
		str_FreeString(hString);
}
 

FileEntry* ic_GetFileList(void **trees, int nTrees, char *pDirName)
{	
	IC_FileEntry *pEntry, *pList;
	DFindInfo findInfo;
	unsigned long allocSize;
	char fullName[256];
	int i;

	pList = DNULL;

	// Go thru the file trees, adding unique files (earlier ones override later ones).
	for(i=0; i < nTrees; i++)
	{
		findInfo.m_pInternal = DNULL;
		while(df_FindNext(trees[i], pDirName, &findInfo))
		{
			if(!ic_FindFileInList(pList, findInfo.m_Name))
			{
				if(pDirName[0] == 0)
					strcpy(fullName, &findInfo.m_Name[0]);
				else
					sprintf(fullName, "%s\\%s", pDirName, &findInfo.m_Name[0]);

				allocSize = (sizeof(IC_FileEntry)-1) + (strlen(findInfo.m_Name)+1) + (strlen(fullName)+1);
				pEntry = static_cast<IC_FileEntry*>(dalloc(allocSize));

				// The base and full names are stored behind the entry.

				pEntry->m_Entry.m_pBaseFilename = pEntry->m_StringData;
				pEntry->m_Entry.m_pFullFilename = pEntry->m_StringData + strlen(findInfo.m_Name) + 1;

				memcpy(pEntry->m_Entry.m_pBaseFilename, findInfo.m_Name, strlen(findInfo.m_Name)+1);
				memcpy(pEntry->m_Entry.m_pFullFilename, fullName, strlen(fullName)+1);

				pEntry->m_Entry.m_Type = (findInfo.m_Type == DIRECTORY_TYPE) ? TYPE_DIRECTORY : TYPE_FILE;

				pEntry->m_Entry.m_pNext = (FileEntry*)pList;
				pList = pEntry;
			}
		}
	}

	return (FileEntry*)pList;
}

BOOL ic_FindFileInList(IC_FileEntry *pList, char *pName)
{
	IC_FileEntry *pCur;

	pCur = pList;
	while(pCur)
	{
		if(stricmp(pCur->m_Entry.m_pBaseFilename, pName) == 0)
			return TRUE;

		pCur = (IC_FileEntry*)pCur->m_Entry.m_pNext;
	}

	return FALSE;
}


void ic_FreeFileList(FileEntry *pList)
{
	FileEntry *pCur, *pNext;
	
	pCur = pList;
	while(pCur)
	{
		pNext = pCur->m_pNext;
		dfree(pCur);
		pCur = pNext;
	}
}


float ic_Random(float min, float max)
{
	float randNum = (float)rand() / RAND_MAX;

	return min + (max - min) * randNum;
}


// ------------------------------------------------------------------ //
// LT1 math template bodies (OURS, from the Blood II code).
// ------------------------------------------------------------------ //

template<class T>
void _CMatrix<T>::SetupRot(_CVector<T> vec, T amount)
{
	T s, c, t;
	T tx, ty, tz;
	T sx, sy, sz;

	s = (T)sin(amount);
	c = (T)cos(amount);
	t = 1.0f - c;

	tx = t * vec.x;	ty = t * vec.y;	tz = t * vec.z;
	sx = s * vec.x;	sy = s * vec.y;	sz = s * vec.z;

	m[0][0] = tx*vec.x + c;
	m[1][0] = tx*vec.y + sz;
	m[2][0] = tx*vec.z - sy;

	m[0][1] = tx*vec.y - sz;
	m[1][1] = ty*vec.y + c;
	m[2][1] = ty*vec.z + sx;

	m[0][2] = tx*vec.z + sy;
	m[1][2] = ty*vec.z - sx;
	m[2][2] = tz*vec.z + c;

    m[3][0] = 0.0f;     m[3][1] = 0.0f;     m[3][2] = 0.0f;
    m[0][3] = 0.0f;     m[1][3] = 0.0f;     m[2][3] = 0.0f;
    m[3][3] = 1.0f;
}

template<class T>
void _CMatrix<T>::Apply(_CMatrix<T> &other, _CMatrix<T> &result)
{
	result.El(0) = El(0)*other.El(0) + El(1)*other.El(4) + El(2)*other.El(8) + El(3)*other.El(12);
	result.El(1) = El(0)*other.El(1) + El(1)*other.El(5) + El(2)*other.El(9) + El(3)*other.El(13);
	result.El(2) = El(0)*other.El(2) + El(1)*other.El(6) + El(2)*other.El(10) + El(3)*other.El(14);
	result.El(3) = El(0)*other.El(3) + El(1)*other.El(7) + El(2)*other.El(11) + El(3)*other.El(15);
	result.El(4) = El(4)*other.El(0) + El(5)*other.El(4) + El(6)*other.El(8) + El(7)*other.El(12);
	result.El(5) = El(4)*other.El(1) + El(5)*other.El(5) + El(6)*other.El(9) + El(7)*other.El(13);
	result.El(6) = El(4)*other.El(2) + El(5)*other.El(6) + El(6)*other.El(10) + El(7)*other.El(14);
	result.El(7) = El(4)*other.El(3) + El(5)*other.El(7) + El(6)*other.El(11) + El(7)*other.El(15);
	result.El(8) = El(8)*other.El(0) + El(9)*other.El(4) + El(10)*other.El(8) + El(11)*other.El(12);
	result.El(9) = El(8)*other.El(1) + El(9)*other.El(5) + El(10)*other.El(9) + El(11)*other.El(13);
	result.El(10) = El(8)*other.El(2) + El(9)*other.El(6) + El(10)*other.El(10) + El(11)*other.El(14);
	result.El(11) = El(8)*other.El(3) + El(9)*other.El(7) + El(10)*other.El(11) + El(11)*other.El(15);
	result.El(12) = El(12)*other.El(0) + El(13)*other.El(4) + El(14)*other.El(8) + El(15)*other.El(12);
	result.El(13) = El(12)*other.El(1) + El(13)*other.El(5) + El(14)*other.El(9) + El(15)*other.El(13);
	result.El(14) = El(12)*other.El(2) + El(13)*other.El(6) + El(14)*other.El(10) + El(15)*other.El(14);
	result.El(15) = El(12)*other.El(3) + El(13)*other.El(7) + El(14)*other.El(11) + El(15)*other.El(15);
}

template<class T>
void _COrientationA<T>::GetRotation(_CMatrix<T> &mat)
{
	T yc, ys, pc, ps, rc, rs;

	yc = (T)cos(m_Yaw);		ys = (T)sin(m_Yaw);
	pc = (T)cos(m_Pitch);	ps = (T)sin(m_Pitch);
	rc = (T)cos(m_Roll);	rs = (T)sin(m_Roll);

		mat.m[0][0] = rc*yc + rs*ps*ys;
		mat.m[0][1] = -rs*yc + rc*ps*ys;
		mat.m[0][2] = pc*ys;

	mat.m[1][0] = rs*pc;
	mat.m[1][1] = rc*pc;
	mat.m[1][2] = -ps;

		mat.m[2][0] = -rc*ys + rs*ps*yc;
		mat.m[2][1] = rs*ys + rc*ps*yc;
		mat.m[2][2] = pc*yc;

		mat.m[3][0] = mat.m[3][1] = mat.m[3][2] = 0.0f;
	mat.m[0][3] = mat.m[1][3] = mat.m[2][3] = 0.0f;
	mat.m[3][3] = 1.0f;
}
