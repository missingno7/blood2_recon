// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/shared/src/mathlt_impl.cpp). See docs/licensing.md.
// impl_common.cpp -- helper routines shared by the client and server interface implementations:
// the shared CommonLT / PhysicsLT implementations, BSP point tests, model node transforms, the
// transform / rotation helpers, compressed vector / position / rotation packet helpers, model node
// queries and file lists. Blood II 2.1 Server.dll 0xea5c..0x110ec (the whole TU) and its Client.exe
// copy (0x27d80..0x2c65f).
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

// OURS: include and declaration order inferred. Use the same LT1 packet interface and
// base, StdLith, memory and system headers as S_Net.cpp. StdLith supplies Helpers.h.
// The order affects VC5 operand selection in both the math headers and the TU bodies.
#define __LT1_PACKET_MEMBERS__
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

// OURS: the packet uses CMLLNode. The released list header supplies
// ASSERT before bdefs, as in the StdLith list include in shellnet.cpp.
#include <windows.h>
#include "MultiLinkList.h"
#include "bdefs.h"
#include "StdLith.h"
#include "de_memory.h"
#include "dsys.h"
#include "common_de.h"
#include "physics_lt.h"
#include "packet.h"
#include "de_file.h"
#include "counter.h"
#include "impl_common.h"
// OURS: math include order inferred from the standalone quaternion helpers.
#include "quat_lt1.h"
#include "matrix_ops.h"
#include "stringmgr.h"

// ---------------------------------------------------------------------------------------------
// BSP and object layouts shared with the world and physics code. The local model
// views below cover just the fields read in this unit.
// ---------------------------------------------------------------------------------------------

#include "de_bsp_lt1.h"
#include "dobject_lt1.h"

typedef struct ModelNode_t
{
	char		*m_pName;			// +0x00
} ModelNode;

// The animation (0x74), model (0xfc) and tracker (0x44) records of servermgr_lt1.h; one shared
// header changes unrelated functions here. Pointers to types this unit does not declare stay
// void *, named in the comment.
typedef struct ModelAnim_t
{
    char        *m_pName;
    DDWORD      m_AnimLength;       // +0x04 (FillPacketFromInfo) ms
    DVector     m_vDims;            // +0x08
    void        *m_pDNodes;         // +0x14
    DVector     m_MinBounds, m_MaxBounds;
    float       m_Radius;           // +0x30
    void        *m_KeyFrames;       // +0x34; AnimKeyFrame_t
    DDWORD      m_nKeyFrames;       // +0x38
    void        *m_pNodes;          // +0x3c
    char        m_RootNode[0x34];   // +0x40
} ModelAnim;

typedef struct Model_t
{
    DLink       m_Link;             // +0x00 [shellnet OnPreloadListPacket: CClientMgr::m_Models] (A)
    char        *m_pFilename;       // +0x0c (sm_EndCachingFiles) (ours; Jupiter GetFilename())
    DDWORD      m_GeometryMemory, m_AnimationMemory;
    DVector     m_MinBounds, m_MaxBounds;
    float       m_Radius;           // +0x30 (ModelGetRadius)
    Nexus       m_Nexus;            // +0x34 [ClientShell.cpp clienthack_InheritModel: the leech list] (A m_Nexus)
    DDWORD      m_FileID;           // +0x40 (se_LoadModel) (A)
    DDWORD      m_Flags;            // +0x44 (sm_StartCachingFiles, sm_EndCachingFiles) MODELFLAG_ (A)
    char        m_RootNode[0x38];   // +0x48
    ModelNode   **m_FlatNodeList;   // +0x80
    DDWORD      m_nNodes;           // +0x84
    ModelNode   **m_DNodeList;       // +0x88
    DDWORD      m_nDNodes, m_nNodeDWords;
    DDWORD      m_nVerts;           // +0x94
    void        *m_pVerts;          // +0x98; ModelVert_t
    DDWORD      m_nBaseVerts, m_nTris;
    void        *m_pTris;           // +0xa4; ModelTri
    void        *m_pTriUVs;
    float       *m_pSkinCoords;
    DDWORD      m_nLODs;            // +0xb0
    float       m_LODStartDistance, m_LODIncrement, m_LODMaxDistance, m_MipmapDistanceAdd;
    WORD        *m_pLODVertStarts;
    DMatrix     *m_pTransforms;
    DDWORD      m_nTransforms;      // +0xcc
    char        *m_CommandString;  // +0xd0
    void        *m_StringList;      // +0xd4
    float       m_DrawIndexedDistance; // +0xd8
    DDWORD      *m_pStripLengths;
    DDWORD      m_nStrips;
    WORD        *m_pStripIndices;
    DDWORD      m_nStripIndices;
    void        **m_pStripTris;
    DDWORD      m_nStripTris;
    struct ModelAnim_t *m_Anims;    // +0xf4 (FillPacketFromInfo) (ours; AVP2 m_Anims)
    DDWORD      m_nAnims;           // +0xf8 [shellnet SwitchModelAnim] (ours; AVP2 NumAnims())
} Model;

// The model instance's animation tracker (embedded at +0x12c).
typedef struct AnimTracker_t
{
    DLink       m_Link;            // +0x00 (Jupiter LTAnimTracker::m_Link)
    void        *m_StringKeyCallback; // +0x0c (UpdateServerObjectStuff) (A); StringKeyCallbackFn
    void        *m_pUserData;       // +0x10 (ServerStringKeyCallback) the instance
    Model       *m_pModel;          // +0x14 (sm_EndCachingFiles, FillPacketFromInfo) (Linux GetCurAnim)
    DDWORD      m_CurKey;           // +0x18 (trk_ScanToKeyFrame)
    D_WORD      m_Flags;            // +0x1c (FillPacketFromInfo, se_InitModel: or byte; game_serialize.cpp: 2 bytes; shellnet SwitchModelAnim: and word) AT_ (A)
    D_WORD      m_InterpolationMS;  // +0x1e; 0xffff when not transitioning
    ModelAnim   *m_pPrevAnim;       // +0x20
    void        *m_pPrevFrame;      // +0x24; AnimKeyFrame_t
    DDWORD      m_PrevTime;         // +0x28
    DDWORD      m_iPrevFrame;       // +0x2c
    ModelAnim   *m_pCurAnim;        // +0x30 (FillPacketFromInfo)
    void        *m_pCurFrame;       // +0x34; AnimKeyFrame_t
    DDWORD      m_CurTime;          // +0x38 (FillPacketFromInfo) ms into the animation
    DDWORD      m_iCurFrame;        // +0x3c
    float       m_Percent;          // +0x40; sizeof 0x44
} AnimTracker;

// servermgr_lt1.h has the manager definition of this 0x180 ModelInstance_t.
// ModelInit initializes the light direction and animation state.
typedef struct ModelInstance_t
{
	DObject		m_Object;
	void		*m_pSkin;
	AnimTracker	m_AnimTracker;		// +0x12c
	DVector		m_LightDirection_OURS; // +0x170, initialized by ModelInit
	DBYTE		*m_HiddenNodes;		// +0x17c
} ModelInstance;

typedef struct MainWorld_t
{
    void            *m_pSurfaceEffects; // +0x00 SurfaceEffectInst_t
    WorldBsp        *m_pWorldBsp;       // +0x04
    DBYTE           m_FogTable[0x24];   // +0x08 FogTable_t
    DBYTE           m_LightTable[0x48]; // +0x2c LightTable_t
    DVector         m_ExtentsMin;       // +0x74 world box - 200
    DVector         m_ExtentsMax;       // +0x80 world box + 200
    DVector         m_ExtentsDiffInv;   // +0x8c 1 / (max - min)
    BOOL            m_bLoaded;          // +0x98 (DoStartWorld)
    DStream         *m_pWorldStream;    // +0x9c the open world file (DoStartWorld / DoEndWorld)
    WorldData       **m_WorldModels;    // +0xa0
    DDWORD          m_nWorldModels;     // +0xa4
    DList           m_WorldModelList;   // +0xa8
    char            *m_pInfoString;     // +0xb8
    DLink           m_ShellLink;        // +0xbc CClientShell::m_Worlds (ClientShell.cpp)
    void            *m_hRenderContext;  // +0xc8 (ClientShell.cpp BindWorlds / UnbindWorlds)
} MainWorld;

struct IC_FileEntry_t
{
	FileEntry	m_Entry;
	char		m_StringData[1];
};
typedef struct IC_FileEntry_t IC_FileEntry;


// Compile-time layout checks for the shared object and local model views (OURS, VC5 has no static_assert).
#define IC_CHECKOFFSET(type, member, off) \
    typedef char IC_check_##type##_##member[((DDWORD)&((type*)0)->member == (off)) ? 1 : -1];
IC_CHECKOFFSET(DObject, m_Pos, 0x38)
IC_CHECKOFFSET(DObject, m_ObjectType, 0x6e)
IC_CHECKOFFSET(DObject, m_Velocity, 0x74)
IC_CHECKOFFSET(DObject, m_FrictionCoefficient, 0x8c)
IC_CHECKOFFSET(DObject, m_pStandingOn, 0x98)
IC_CHECKOFFSET(DObject, m_Dims, 0xb8)
IC_CHECKOFFSET(ModelInstance, m_AnimTracker, 0x12c)
IC_CHECKOFFSET(ModelInstance, m_HiddenNodes, 0x17c)

void gr_SetupTransformation(DVector *pPos, float *pRot, DVector *pScale, DMatrix *pMat);	// Server.dll 0xe2c6 (debug-build name, atlas)


// OURS: local form of the same object conversion as S_Net. Shogo debug
// 0x29e1 is used by SharedCommonLT and by the model node helpers below.
inline ModelInstance *ToModel(DObject *pObject)
{
	ASSERT(pObject->m_ObjectType == OT_MODEL);
	return (ModelInstance*)pObject;
}

// Engine functions used here (OURS: declared locally; the original saw them through the engine headers).
void		model_GetNodeTransform(Model *pModel, ModelAnim *pAnim1, ModelAnim *pAnim2, DDWORD frame1,
				DDWORD frame2, float percent, DDWORD iNode, DMatrix *pInstanceMat, DMatrix *pMat);	// 0x14f57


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

	pInstance = ToModel(hObject);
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
	pMsg = &pPacket->m_Message;
    return LT_OK;
}


// ------------------------------------------------------------------ //
// PhysicsLT.
// OURS: object aliases inferred from separate Shogo debug locals at
// 0x24cdc, 0x24d3e, 0x24e70, 0x2504e and 0x251e3. Local names are ours.
// ------------------------------------------------------------------ //

DRESULT PhysicsLT::GetFrictionCoefficient(HOBJECT hObj, float &coeff)
{
	if(!hObj)
		RETURN_ERROR(2, PhysicsLT::GetFrictionCoefficient, DE_INVALIDPARAMS);

	DObject *pObj = hObj;
	coeff = pObj->m_FrictionCoefficient;
	return LT_OK;
}

DRESULT PhysicsLT::SetFrictionCoefficient(HOBJECT hObj, float coeff)
{
	if(!hObj)
		RETURN_ERROR(2, PhysicsLT::SetFrictionCoefficient, DE_INVALIDPARAMS);

	DObject *pObj = hObj;
	pObj->m_FrictionCoefficient = coeff;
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
		DObject *pObj = hObj;
		VEC_COPY(*pVel, pObj->m_Velocity);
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
	DObject *pObj, *pStandingOn;
	WorldBsp_t *pBsp;

	if(!hObj || !pInfo)
	{
		RETURN_ERROR(2, PhysicsLT::GetStandingOn, DE_INVALIDPARAMS);
	}

	pObj = hObj;

	// Stopping velocity only applies when MID_TOUCHNOTIFY is sent.
	pInfo->m_vStopVel.Init();

	// Check if we are standing on something...
	if((pStandingOn = pObj->m_pStandingOn) != DNULL)
	{
		// Check if it is a world poly...
		if(pObj->m_pNodeStandingOn)
		{
			pBsp = pObj->m_pNodeStandingOn->m_pWorldBsp;
			VEC_COPY(pInfo->m_Plane.m_Normal, pObj->m_pNodeStandingOn->m_pPlane->m_Normal);
			pInfo->m_Plane.m_Dist = pObj->m_pNodeStandingOn->m_pPlane->m_Dist;
			pInfo->m_hObject = pObj->m_pNodeStandingOn->m_pWorldBsp->m_WorldObjects[m_ClientServerType];
			pInfo->m_hPoly = (pObj->m_pNodeStandingOn - pBsp->m_Nodes) | ((DDWORD)pBsp->m_Index << 16);
		}
		// It's an object...
		else
		{
			VEC_SET(pInfo->m_Plane.m_Normal, 0.0f, 1.0f, 0.0f);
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

	DObject *pObj = hObj;
	*pDims = pObj->m_Dims;
	return LT_OK;
}


// ------------------------------------------------------------------ //
// Helpers.
// ------------------------------------------------------------------ //

// LT1 math templates (OURS: bodies from the Blood II code; class / method names Shogo Linux symbols).
// ---------------------------------------------------------------------------------------------

// OURS: minimal Math subset. Local and parameter names inferred. Shogo debug
// SetupRot (0x29430) uses El(row, col), GetRotation (0x29780) uses operator[],
// and both use Math::Cos and Sin. Flat El is separate in Apply (0x29a20).
class Math
{
public:
	static float Cos(float angle) {return (float)cos(angle);}
	static float Sin(float angle) {return (float)sin(angle);}
};

template<class T>
class _CMatrix
{
public:
				_CMatrix() {}

	void		Apply(_CMatrix<T> &other, _CMatrix<T> &result);
	void		SetupRot(_CVector<T> vec, T amount);

	// OURS: out-of-class operator body as in LT2 ltmatrix.h. This delays
	// Apply until after GetRotation as in Server.dll 0x10cd6..0x10edb.
	_CMatrix<T>	operator*(_CMatrix<T> &other);
	T&			El(DDWORD row, DDWORD col)	{return m[row][col];}
	T&			operator[](DDWORD i)	{return m[i>>2][i&3];}
	T&			El(DDWORD i)	{return m[i>>2][i&3];}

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

// OURS: float specializations as in LT1 DVector.h and the Orientation.h family.
#define CMatrix _CMatrix<float>
#define COrientation _COrientationA<float>


void ic_GetPerpendicularVector(DVector *pVec, DVector *pRef, DVector *pPerp)
{
	float dot, t;
	DVector temp, tempRef;

	if(!pRef)
	{
		VEC_SET(tempRef, 0, 1, 0);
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
			pRoot = pRoot->m_Sides[0];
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


// ------------------------------------------------------------------ //
// Model nodes.
// ------------------------------------------------------------------ //

ModelAnim*	model_FindAnim(Model *pModel, char *pName);		// Server.dll 0x151d0 (two arguments in 2.1)
BOOL		om_IsModelNodeHidden(ModelInstance *pInstance, DDWORD iNode, DDWORD *pIndex);	// 0x1adac
DDWORD		om_GetNumHiddenNodes(ModelInstance *pInstance);		// 0x1ad8e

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

// OURS: the two setup functions use tracker locals as in Shogo debug
// 0x2599d and 0x25c82. GetAnimIndex also has a tracker at 0x277af.
void ic_SetupModelNodeTransform(ModelInstance *pInstance, DDWORD iNode, DVector *pPos, DRotation *pRot)
{
	DMatrix mInstance, mNode;
	DVector	up, right, forward;
	AnimTracker *pTracker;
	Model *pModel;
	float mag;

	pTracker = &pInstance->m_AnimTracker;
	pModel = pTracker->m_pModel;

	gr_SetupTransformation(&pInstance->m_Object.m_Pos, (float*)&pInstance->m_Object.m_Rotation,
		&pInstance->m_Object.m_Scale, &mInstance);
	mInstance.m[0][2] = -mInstance.m[0][2];
	mInstance.m[1][2] = -mInstance.m[1][2];
	mInstance.m[2][2] = -mInstance.m[2][2];
	mInstance.m[3][2] = -mInstance.m[3][2];

	model_GetNodeTransform(pModel, pTracker->m_pPrevAnim, pTracker->m_pCurAnim,
		pTracker->m_iPrevFrame, pTracker->m_iCurFrame,
		pTracker->m_Percent, iNode, &mInstance, &mNode);
	mNode.m[0][2] = -mNode.m[0][2];
	mNode.m[1][2] = -mNode.m[1][2];
	mNode.m[2][2] = -mNode.m[2][2];
	mNode.m[3][2] = -mNode.m[3][2];

	VEC_SET(*pPos, mNode.m[0][3], mNode.m[1][3], mNode.m[2][3]);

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
	DObject *pObj = hObj;
	AnimTracker *pTracker;
	Model *pModel;
	DDWORD iNode;

	if(!pObj || pObj->m_ObjectType != OT_MODEL)
		return FALSE;

	pTracker = &ToModel(pObj)->m_AnimTracker;
	pModel = pTracker->m_pModel;
	if(!pTracker->m_pCurAnim)
		return FALSE;

	if(!ic_FindModelNode(pModel, pNodeName, &iNode))
		return FALSE;

	ic_SetupModelNodeTransform(ToModel(pObj), iNode, pPos, pRot);
	return TRUE;
}

void ic_SetupModelNodeTransform2(ModelInstance *pInstance, DVector *pPos, DRotation *pRot,
	DVector *pScale, DDWORD iNode, DMatrix *pMat)
{
	DMatrix mInstance;
	AnimTracker *pTracker;
	Model *pModel;

	pTracker = &pInstance->m_AnimTracker;
	pModel = pTracker->m_pModel;

	gr_SetupTransformation(pPos, (float*)pRot, pScale, &mInstance);
	mInstance.m[0][2] = -mInstance.m[0][2];
	mInstance.m[1][2] = -mInstance.m[1][2];
	mInstance.m[2][2] = -mInstance.m[2][2];
	mInstance.m[3][2] = -mInstance.m[3][2];

	model_GetNodeTransform(pModel, pTracker->m_pPrevAnim, pTracker->m_pCurAnim,
		pTracker->m_iPrevFrame, pTracker->m_iCurFrame,
		pTracker->m_Percent, iNode, &mInstance, pMat);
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

// ------------------------------------------------------------------ //
// LT1 matrix methods, before their first instantiation by the rotation helpers.
// Keep operator* out of class below so Apply follows GetRotation in Server.dll.
// ------------------------------------------------------------------ //

template<class T>
inline void _CMatrix<T>::SetupRot(_CVector<T> vec, T amount)
{
	T s, c, t;
	T tx, ty, tz;
	T sx, sy, sz;

	s = Math::Sin(amount);
	c = Math::Cos(amount);
	t = 1.0f - c;

	tx = t * vec.x;
	ty = t * vec.y;
	tz = t * vec.z;
	sx = s * vec.x;
	sy = s * vec.y;
	sz = s * vec.z;

	El(0, 0) = tx*vec.x + c;
	El(1, 0) = tx*vec.y + sz;
	El(2, 0) = tx*vec.z - sy;

	El(0, 1) = tx*vec.y - sz;
	El(1, 1) = ty*vec.y + c;
	El(2, 1) = ty*vec.z + sx;

	El(0, 2) = tx*vec.z + sy;
	El(1, 2) = ty*vec.z - sx;
	El(2, 2) = tz*vec.z + c;

	El(3, 0) = 0.0f;
	El(3, 1) = 0.0f;
	El(3, 2) = 0.0f;
	El(0, 3) = 0.0f;
	El(1, 3) = 0.0f;
	El(2, 3) = 0.0f;
	El(3, 3) = 1.0f;
}

template<class T>
inline void _CMatrix<T>::Apply(_CMatrix<T> &other, _CMatrix<T> &result)
{
	// Shogo debug Matrix.h line 330 checks &s != &d.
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


DRESULT ic_InterpolateRotation(DRotation *pDest, DRotation *pRot1, DRotation *pRot2, float t)
{
	quat_Slerp((float*)pDest, (float*)pRot1, (float*)pRot2, t);
    return LT_OK;
}

DRESULT ic_SetupEuler(DRotation *pRot, float pitch, float yaw, float roll)
{
	// OURS: the (pitch, yaw, roll) arguments are used in place as the orientation (both modules pass &pitch as
	// the _COrientationA object; the Shogo Linux build fills a local orientation instead).
	COrientation *pOrientation = (COrientation*)&pitch;
	CMatrix mat;

	pOrientation->GetRotation(mat);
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
// Range value:		4 bytes
// Vector vals:		3 bytes
// Coord A is used as the range and it can be x,y or z.  The Order bits tell which position the Coord A is.
void ic_WriteCompressVector(CPacket *pPacket, DVector *pVal)
{
	float fA, fB, fC, fAbsA, fAbsVec;
	DDWORD dwB, dwC;
	DBYTE order;

	// Pick X as the coord with largest mag...
	fAbsVec = ( float )fabs( pVal->x );
	fA = pVal->x;
	fB = pVal->y;
	fC = pVal->z;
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
	DDWORD dwB, dwC;
	DBYTE order;

	fA = pPacket->ReadFloat();
	dwB = pPacket->ReadWord();
	dwC = pPacket->ReadWord();
	order = pPacket->ReadByte();

	// OURS: order bits 3..4 supply bits 16..17 of B; bits 0..1 do the same for C.
	dwB += ( order & 0x18 ) << 13;
	fB = ( fA * dwB ) / ( float )( 1 << 18 );
	if( order & ( 1 << 5 ))
		fB *= -1.0f;

	dwC += ( order & 0x03 ) << 16;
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

	// OURS: separate float results before scaling in Shogo debug 0x26802.
	float xPercent, yPercent, zPercent;
	xPercent = (pVal->x - pWorld->m_ExtentsMin.x) * pWorld->m_ExtentsDiffInv.x;
	yPercent = (pVal->y - pWorld->m_ExtentsMin.y) * pWorld->m_ExtentsDiffInv.y;
	zPercent = (pVal->z - pWorld->m_ExtentsMin.z) * pWorld->m_ExtentsDiffInv.z;

	xVal = (DDWORD)(xPercent * 65536.0f);
	yVal = (DDWORD)(yPercent * 65536.0f);
	zVal = (DDWORD)(zPercent * 65536.0f);

	extra = xVal >> 16;
	extra |= yVal >> 16;
	extra |= zVal >> 16;
	pPos->m_Pos[0] = (D_WORD)(xVal & 0xFFFF);
	pPos->m_Pos[1] = (D_WORD)(yVal & 0xFFFF);
	pPos->m_Pos[2] = (D_WORD)(zVal & 0xFFFF);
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
	float vPercent[3];

	pos[0] = pPacket->ReadWord();
	pos[1] = pPacket->ReadWord();
	pos[2] = pPacket->ReadWord();

	vPercent[0] = (float)pos[0] / 65536.0f;
	vPercent[1] = (float)pos[1] / 65536.0f;
	vPercent[2] = (float)pos[2] / 65536.0f;

	// Shogo debug 0x269cc loads the minimum twice for each axis.
	#define DECODE_POS(i) (VEC_INDEX(pWorld->m_ExtentsMin, i) + \
		(VEC_INDEX(pWorld->m_ExtentsMax, i) - VEC_INDEX(pWorld->m_ExtentsMin, i)) * vPercent[i])
	pPos->x = DECODE_POS(0);
	pPos->y = DECODE_POS(1);
	pPos->z = DECODE_POS(2);
	#undef DECODE_POS
}


// How close the reconstructed up vector must be to the real one before a rotation is sent in
// 3 bytes (OURS: comment; the value is the 0.999 constant of the Blood II code).
#define ROTATION_COMPRESS_LIMIT 0.999f

// As in AVP2 impl_common.cpp, place each decoder before its first caller.
// Server.dll emits the copies after those callers at 0x10095 and 0x10232.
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
	pPacket->WriteByte(pCompRot->m_Bytes[0]);
	pPacket->WriteByte(pCompRot->m_Bytes[1]);
	pPacket->WriteByte(pCompRot->m_Bytes[2]);

	if(pCompRot->m_Bytes[0] >= 0)
	{
		pPacket->WriteByte(pCompRot->m_Bytes[3]);
		pPacket->WriteByte(pCompRot->m_Bytes[4]);
		pPacket->WriteByte(pCompRot->m_Bytes[5]);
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
	// OURS: The first byte selects the short form by sign. In that form the
	// second byte's sign tells whether to negate the reconstructed up vector.
	BOOL bFlip;
	DMatrix mat;
	DVector right, up, forward;

	if(bytes[0] < 0)
	{
		// Shogo debug impl_common.cpp line 1044 checks -bytes[0] <= 127.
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

	compRot.m_Bytes[0] = pPacket->ReadByte();
	compRot.m_Bytes[1] = pPacket->ReadByte();
	compRot.m_Bytes[2] = pPacket->ReadByte();

	if(compRot.m_Bytes[0] >= 0)
	{
		compRot.m_Bytes[3] = pPacket->ReadByte();
		compRot.m_Bytes[4] = pPacket->ReadByte();
		compRot.m_Bytes[5] = pPacket->ReadByte();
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
	// Matrix first as in Jupiter mathlt_impl.cpp. The vector argument roles
	// follow Shogo debug 0x2728e..0x272a2.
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
	DObject *pObj = hObject;
	Model *pModel;
	DDWORD index;

	if(!pObj || pObj->m_ObjectType != OT_MODEL)
		RETURN_ERROR(1, GetNextModelNode, DE_INVALIDPARAMS);

	pModel = ToModel(pObj)->m_AnimTracker.m_pModel;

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
	DObject *pObj = hObject;
	Model *pModel;

	if(hNode && maxLen && pObj && pObj->m_ObjectType == OT_MODEL)
	{
		pModel = ToModel(pObj)->m_AnimTracker.m_pModel;
		if(hNode >= pModel->m_nNodes)
			RETURN_ERROR(1, GetNextModelNode, DE_INVALIDPARAMS);

		strncpy(&pName[0], pModel->m_FlatNodeList[hNode]->m_pName, maxLen-1);
		return LT_OK;
	}

	RETURN_ERROR(1, GetNextModelNode, DE_INVALIDPARAMS);
}

DRESULT ic_GetModelNodeHideStatus(HOBJECT hObj, char *pNodeName, DBOOL *pHidden)
{
	DObject *pObj = hObj;
	ModelInstance *pInstance;
	DDWORD iNode, index;

	if(!pObj || pObj->m_ObjectType != OT_MODEL)
		RETURN_ERROR(1, GetModelNodeHideStatus, DE_INVALIDPARAMS);

	pInstance = ToModel(pObj);
	if(!ic_FindModelNode(pInstance->m_AnimTracker.m_pModel, pNodeName, &iNode))
		RETURN_ERROR(1, GetModelNodeHideStatus, DE_NODENOTFOUND);

	*pHidden = (DBOOL)om_IsModelNodeHidden(pInstance, iNode, &index);
	return LT_OK;
}

DRESULT ic_SetModelNodeHideStatus(HOBJECT hObj, char *pNodeName, DBOOL bHidden)
{
	DObject *pObj = hObj;
	ModelInstance *pInstance;
	DDWORD iNode, index, nHidden;
	DBYTE *pOldList;

	if(!pObj || pObj->m_ObjectType != OT_MODEL)
		RETURN_ERROR(1, SetModelNodeHideStatus, DE_INVALIDPARAMS);

	pInstance = ToModel(pObj);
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


// ----------------------------------------------------------------------- //
// Looks thru the model animations and finds one with the given number.
// Returns (DDWORD)-1 if it can't find it or if it's a bad object.
// ----------------------------------------------------------------------- //

HMODELANIM ic_GetAnimIndex(HOBJECT hObj, char *pAnimName)
{
	DObject *pObj = hObj;
	AnimTracker *pTracker;
	Model *pModel;
	ModelAnim *pAnim;

	if(!pObj || pObj->m_ObjectType != OT_MODEL)
		return (HMODELANIM)-1;

	pTracker = &((ModelInstance*)pObj)->m_AnimTracker;
	pModel = pTracker->m_pModel;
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
	int i;
	DFindInfo findInfo;
	unsigned long allocSize;
	char fullName[256];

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
// Remaining LT1 math template definitions (OURS, from the Blood II code).
// ------------------------------------------------------------------ //

template<class T>
inline _CMatrix<T> _CMatrix<T>::operator*(_CMatrix<T> &other)
{
	_CMatrix<T> ret;

	Apply(other, ret);
	return ret;
}

template<class T>
void _COrientationA<T>::GetRotation(_CMatrix<T> &mat)
{
	T yc, ys, pc, ps, rc, rs;

	yc = Math::Cos(m_Yaw);
	ys = Math::Sin(m_Yaw);
	pc = Math::Cos(m_Pitch);
	ps = Math::Sin(m_Pitch);
	rc = Math::Cos(m_Roll);
	rs = Math::Sin(m_Roll);

	mat[0] = rc*yc + rs*ps*ys;
	mat[1] = -rs*yc + rc*ps*ys;
	mat[2] = pc*ys;

	mat[4] = rs*pc;
	mat[5] = rc*pc;
	mat[6] = -ps;

	mat[8] = -rc*ys + rs*ps*yc;
	mat[9] = rs*ys + rc*ps*yc;
	mat[10] = pc*yc;

	mat[12] = mat[13] = mat[14] = 0.0f;
	mat[3] = mat[7] = mat[11] = 0.0f;
	mat[15] = 1.0f;
}
