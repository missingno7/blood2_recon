// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original TU: common_draw.cpp (Shogo sibling symbols); AVP2-Reconstructed descendant seed, licence unclear.
// OURS: LT1 field declarations and observed sky/perspective/frustum operations from binary reads.
// Strict helpers verified with scripts/build_renderer.py on Blood II 2.1 and SDK 24.2a, d3d and soft.
// r_InitFrustrum2 remains UNPROVEN: floating-point evaluation/order and integer rounding need reconstruction.
// Blood II reconstruction -- LT1 renderers, common draw unit (partial): the portal visibility test, the projection cache
// of a ViewParams, the lit-poly list of the frame, the unit's StructBanks and the renderer's ViewParams. d3d.ren 2.1
// 0x13310-0x135bb (ICL 3.0 -O1 -Qip: frame-pointer and push-style code), soft.ren 2.1 0x1760-0x1a3b (-O2 -Qip), LithTech
// SDK 24.2a d3d.ren 0x14770-0x14afb (ICL 2.4). One source for both renderers (the Shogo Linux soft.ren and glx.ren keep
// the same functions in one object: r_CalcLightAdd ... r_DrawCommonTerm; names from those symbols).
// Seeded unit renderer_avp2: the portal test and the projection cache are the AVP2-Reconstructed common_draw.cpp
// functions (FUN_1000f458, FUN_1000f6de; the LT2.2 descendants of these LT1 functions), back-evolved to the LT1 data
// (UserPortal, the LT1 ViewParams offsets, the Blood II loop forms); the rest OURS (BINARY_DECOMPILED).
#include "r_slots.h"
#include <math.h>
#include "matrix_ops.h"
#define ASSERT(exp)		// release build
#include "struct_bank.h"	// released StdLith header (Misc): sb_Free, sb_Init2, sb_Term

// The LT1 ViewParams offsets are mapped from r_InitFrustrum2 data references.
struct ViewBoxDef
{
    DVector m_COP;
    float m_WindowSize[2];
    float m_NearZ, m_FarZ;
};
struct ViewParams
{
    ViewBoxDef m_ViewBox;                     // +0x000
    int m_Rect[4];                             // +0x01c
    float m_fScreenMinX, m_fScreenMaxX;        // +0x02c
    float m_fScreenMinY, m_fScreenMaxY;        // +0x034
    int m_nScreenMinX, m_nScreenMinY;          // +0x03c
    int m_nScreenMaxX, m_nScreenMaxY;          // +0x044
    uint8 m_Unknown04c[8];                      // +0x04c
    float m_fScreenWidth, m_fScreenHeight;      // +0x054
    float m_fHalfScreenWidth, m_fHalfScreenHeight; // +0x05c
    float m_fInvHalfScreenWidth, m_fInvHalfScreenHeight; // +0x064
    float m_fScreenCenterX, m_fScreenCenterY;   // +0x06c
    float m_fProjectionScaleX, m_fProjectionScaleY; // +0x074
    float m_fInvProjectionScaleX, m_fInvProjectionScaleY; // +0x07c
    float m_fProjectionScaleProduct;            // +0x084
    float m_NearZ, m_FarZ, m_ClipFarZ;          // +0x088
    float m_fFovXScale, m_fFovYScale;           // +0x094
    DMatrix m_mInvView;                          // +0x09c
    DMatrix m_mProjection;                       // +0x0dc
    DMatrix m_mView;                             // +0x11c
    DMatrix m_DeviceTimesProjection;             // +0x15c
    uint8 m_Unknown19c[0x40];                    // +0x19c
    DMatrix m_FullTransform;                     // +0x1dc
    float m_fProjXScale, m_fProjXOffset;         // +0x21c
    float m_fProjYScale, m_fProjYOffset;
    float m_fProjZScale, m_fProjZOffset;
    DVector m_ViewPoints[5];                     // +0x234
    DPlane m_CSClipPlanes[6];                    // +0x270
    DPlane m_ClipPlanes[6];                      // +0x2d0
    DPlane m_ReallyCloseClipPlanes[6];            // +0x330
    uint8 m_Unknown390[0x24];                    // +0x390
    DVector m_Right;                             // OURS: binary-confirmed +0x390
    DVector m_Up;                                // OURS: binary-confirmed +0x39c
    DVector m_Forward;                           // OURS: binary-confirmed +0x3a8
    DVector m_Pos;                               // +0x3b4
    DVector m_SkyViewPos;                        // +0x3c0
};

// A world portal as the vis query hands it over (LT1 UserPortal; the members used here).
struct UserPortal
{
	uint32		m_Unknown00[3];
	DVector		m_Center;					// +0x0c
	DVector		m_Dims;						// +0x18 half extents
};

struct LightLink
{
	LightLink	*m_pNext;					// +0x00
	void		*m_pLight;					// +0x04
};

struct LitWorldPoly
{
	uint32		m_Unknown00[6];
	LightLink	*m_pLightLinks;				// +0x18 the lights touching the poly this frame
};

struct LitPoly
{
	LitWorldPoly	*m_pPoly;				// +0x00
	LitPoly			*m_pNext;				// +0x04
};

extern ViewParams	g_ViewParams;			// (defined below)
StructBank		g_LightLinkBank;			// d3d 0x10052aac: LightLinks (8 bytes)
StructBank		g_LitPolyBank;				// d3d 0x10052a90: LitPolys (8 bytes)
StructBank		g_DLinkBank;				// d3d 0x10052a74: 12-byte DLinks of the object queues (soft_objectqueues.cpp)
LitPoly			*g_LitPolyHead;				// d3d 0x10052acc the polys lit this frame
int				g_nLitPolies;				// d3d 0x10052ac8 "Num Lit Polies"


// OURS: fields established from the LT1 renderer reads.
struct LMSceneDesc { int m_DrawMode; uint8 m_Prefix[0x84]; DVector m_ViewMin, m_ViewMax; };
struct WorldBsp { uint8 m_Prefix[0xe0]; DVector m_ExtentsMin, m_ExtentsMax; };
extern LMSceneDesc *g_pSceneDesc;
extern WorldBsp *g_pWorldBsp;

static void r_SetupPerspectiveMatrix(DMatrix *pMatrix, float nearZ, float farZ)
{
    double angle = 0.7853981633974483f;
    float cotangent = (float)(cos(angle) / sin(angle));
    MAT_SET(*pMatrix,
        cotangent, 0, 0, 0,
        0, cotangent, 0, 0,
        0, 0, farZ / (farZ-nearZ), (0.0f-farZ)*nearZ/(farZ-nearZ),
        0, 0, 1, 0);
}

void r_SetupSkyStuff()
{
    DVector fractions, skyRange;
    if (g_pSceneDesc->m_DrawMode == 1)
	{
        fractions.x = (g_ViewParams.m_Pos.x - g_pWorldBsp->m_ExtentsMin.x) / (g_pWorldBsp->m_ExtentsMax.x - g_pWorldBsp->m_ExtentsMin.x);
        fractions.y = (g_ViewParams.m_Pos.y - g_pWorldBsp->m_ExtentsMin.y) / (g_pWorldBsp->m_ExtentsMax.y - g_pWorldBsp->m_ExtentsMin.y);
        fractions.z = (g_ViewParams.m_Pos.z - g_pWorldBsp->m_ExtentsMin.z) / (g_pWorldBsp->m_ExtentsMax.z - g_pWorldBsp->m_ExtentsMin.z);
    }
    else
		{
        VEC_SET(fractions, 0.5f, 0.5f, 0.5f);
		}
    VEC_SUB(skyRange, g_pSceneDesc->m_ViewMax, g_pSceneDesc->m_ViewMin);
    skyRange.x *= fractions.x;
    skyRange.y *= fractions.y;
    skyRange.z *= fractions.z;
    g_ViewParams.m_SkyViewPos.Init(g_pSceneDesc->m_ViewMin.x + skyRange.x, g_pSceneDesc->m_ViewMin.y + skyRange.y, g_pSceneDesc->m_ViewMin.z + skyRange.z);
	}



void r_SetupPerspectiveMatrix(DMatrix *pMatrix, float nearZ, float farZ);
void r_SetupFastProjection(ViewParams *pParams);

// OURS: observed LT1 algorithm from d3d.ren r_InitFrustrum2 (0x13e00); not strict.
// Remaining uncertainty: original x87 integer rounding versus these C casts; exact expression/storage order.
// Its observed caller converts integer viewport bounds to floats, but the general float-input case is unproven.
int r_InitFrustrum2(ViewParams *pParams, ViewBoxDef *pViewBox,
	float screenMinX, float screenMinY, float screenMaxX, float screenMaxY,
    DVector *pPos, DRotation *pRot, DVector *pScale)
{
    DMatrix mRotation, mBackTranslate, mTempWorld, mScale, mShear, mFOVScale;
    DMatrix mDevice, mBackTransform, mProjectionTransform;
    DVector forwardVec, zPlanePos;
    float xFarZ, yFarZ;
	float leftX, rightX, topY, bottomY, normalZ;
    float qx, qy, qz, qw, qScale;
    float xs, ys, zs, wx, wy, wz, xx, xy, xz, yy, yz, zz;
	uint32 i;

    memcpy(&pParams->m_ViewBox, pViewBox, 0x1c);
    pParams->m_Pos = *pPos;
	pParams->m_NearZ = pViewBox->m_NearZ;
	pParams->m_FarZ = pViewBox->m_FarZ;
	if (pParams->m_FarZ < 3.0f) pParams->m_FarZ = 3.0f;
    if (pParams->m_FarZ > 50000.0f) pParams->m_FarZ = 50000.0f;
	pParams->m_ClipFarZ = pParams->m_FarZ;

    pParams->m_Rect[0] = (int)screenMinX;
    pParams->m_Rect[1] = (int)screenMinY;
    pParams->m_Rect[2] = (int)screenMaxX;
    pParams->m_Rect[3] = (int)screenMaxY;
	pParams->m_fScreenMinX = screenMinX;
	pParams->m_fScreenMinY = screenMinY;
	pParams->m_fScreenMaxX = screenMaxX - 1.0f;
	pParams->m_fScreenMaxY = screenMaxY - 1.0f;
    pParams->m_nScreenMinX = pParams->m_Rect[0];
    pParams->m_nScreenMinY = pParams->m_Rect[1];
    pParams->m_nScreenMaxX = pParams->m_Rect[2] - 1;
    pParams->m_nScreenMaxY = pParams->m_Rect[3] - 1;

    qx = pRot->m_Vec.x; qy = pRot->m_Vec.y; qz = pRot->m_Vec.z; qw = pRot->m_Spin;
    qScale = 2.0f / ((qx*qx) + (qy*qy) + (qz*qz) + (qw*qw));
    xs = qx*qScale; ys = qy*qScale; zs = qz*qScale;
    wx = qw*xs; wy = qw*ys; wz = qw*zs;
    xx = qx*xs; xy = qx*ys; xz = qx*zs;
    yy = qy*ys; yz = qy*zs; zz = qz*zs;
    MAT_SET(mRotation,
        1.0f-(yy+zz), xy-wz, xz+wy, 0.0f,
        xy+wz, 1.0f-(xx+zz), yz-wx, 0.0f,
        xz-wy, yz+wx, 1.0f-(xx+yy), 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f);
    // OURS: Blood II target writes the quaternion matrix's three basis columns here,
    // then transposes the 3x3 before composing the world-to-camera matrix.
    pParams->m_Right.Init(mRotation.m[0][0], mRotation.m[1][0], mRotation.m[2][0]);
    pParams->m_Up.Init(mRotation.m[0][1], mRotation.m[1][1], mRotation.m[2][1]);
    pParams->m_Forward.Init(mRotation.m[0][2], mRotation.m[1][2], mRotation.m[2][2]);
    MatTranspose3x3(&mRotation);

    Mat_Identity(&mBackTranslate);
    mBackTranslate.m[0][3] = -pPos->x;
    mBackTranslate.m[1][3] = -pPos->y;
    mBackTranslate.m[2][3] = -pPos->z;
	MatMul(&mTempWorld, &mRotation, &mBackTranslate);
    MAT_SET(mScale,
        pScale->x, 0, 0, 0,
        0, pScale->y, 0, 0,
        0, 0, pScale->z, 0,
        0, 0, 0, 1.0f);
    MatMul(&pParams->m_mInvView, &mScale, &mTempWorld);
    MAT_SET(mShear,
        1.0f, 0.0f, (0.0f-pViewBox->m_COP.x)/pViewBox->m_COP.z, 0.0f,
        0.0f, 1.0f, (0.0f-pViewBox->m_COP.y)/pViewBox->m_COP.z, 0.0f,
		0.0f, 0.0f, 1.0f, 0.0f,
		0.0f, 0.0f, 0.0f, 1.0f);
	pParams->m_fFovXScale = pViewBox->m_COP.z / pViewBox->m_WindowSize[0];
	pParams->m_fFovYScale = pViewBox->m_COP.z / pViewBox->m_WindowSize[1];
    MAT_SET(mFOVScale,
        pParams->m_fFovXScale, 0, 0, 0,
        0, pParams->m_fFovYScale, 0, 0,
        0, 0, 1.0f, 0,
        0, 0, 0, 1.0f);
    MatMul(&mProjectionTransform, &mFOVScale, &mShear);
    MatMul(&pParams->m_mView, &mProjectionTransform, &pParams->m_mInvView);

    r_SetupPerspectiveMatrix(&pParams->m_mProjection, pViewBox->m_NearZ, pParams->m_FarZ);
    pParams->m_fScreenWidth = screenMaxX - screenMinX;
    pParams->m_fScreenHeight = screenMaxY - screenMinY;
	pParams->m_fHalfScreenWidth = pParams->m_fScreenWidth * 0.5f;
	pParams->m_fHalfScreenHeight = pParams->m_fScreenHeight * 0.5f;
	pParams->m_fInvHalfScreenWidth = 1.0f / pParams->m_fHalfScreenWidth;
	pParams->m_fInvHalfScreenHeight = 1.0f / pParams->m_fHalfScreenHeight;
	pParams->m_fScreenCenterX = pParams->m_fHalfScreenWidth + screenMinX;
	pParams->m_fScreenCenterY = pParams->m_fHalfScreenHeight + screenMinY;
	pParams->m_fProjectionScaleX = pParams->m_fHalfScreenWidth * pParams->m_fFovXScale;
	pParams->m_fProjectionScaleY = pParams->m_fHalfScreenHeight * pParams->m_fFovYScale;
	pParams->m_fInvProjectionScaleX = 1.0f / pParams->m_fProjectionScaleX;
	pParams->m_fInvProjectionScaleY = 1.0f / pParams->m_fProjectionScaleY;
	pParams->m_fProjectionScaleProduct = pParams->m_fProjectionScaleY * pParams->m_fProjectionScaleX;
    Mat_Identity(&mDevice);
	mDevice.m[0][0] = pParams->m_fHalfScreenWidth - 0.0001f;
	mDevice.m[0][3] = pParams->m_fScreenCenterX;
	mDevice.m[1][1] = -(pParams->m_fHalfScreenHeight - 0.0001f);
	mDevice.m[1][3] = pParams->m_fScreenCenterY;
    MatMul(&pParams->m_DeviceTimesProjection, &mDevice, &pParams->m_mProjection);
    MatMul(&pParams->m_FullTransform, &pParams->m_DeviceTimesProjection, &pParams->m_mView);
    r_SetupFastProjection(pParams);

	xFarZ = (pParams->m_FarZ * pViewBox->m_WindowSize[0]) / pViewBox->m_COP.z;
	yFarZ = (pViewBox->m_WindowSize[1] * pParams->m_FarZ) / pViewBox->m_COP.z;
	pParams->m_ViewPoints[0].Init(0.0f, 0.0f, 0.0f);
	pParams->m_ViewPoints[1].Init(-xFarZ, yFarZ, pParams->m_FarZ);
	pParams->m_ViewPoints[2].Init(xFarZ, yFarZ, pParams->m_FarZ);
	pParams->m_ViewPoints[3].Init(-xFarZ, -yFarZ, pParams->m_FarZ);
	pParams->m_ViewPoints[4].Init(xFarZ, -yFarZ, pParams->m_FarZ);
    for (i=0; i<5; ++i)
	{
        MatVMul_InPlace_Transposed3x3(&pParams->m_mInvView, &pParams->m_ViewPoints[i]);
        pParams->m_ViewPoints[i] += *pPos;
	}

	leftX = pViewBox->m_COP.x - pViewBox->m_WindowSize[0];
	rightX = pViewBox->m_COP.x + pViewBox->m_WindowSize[0];
	topY = pViewBox->m_COP.y + pViewBox->m_WindowSize[1];
	bottomY = pViewBox->m_COP.y - pViewBox->m_WindowSize[1];
	normalZ = pViewBox->m_COP.z;
    pParams->m_CSClipPlanes[0].m_Normal.Init(0.0f,0.0f,1.0f);
	pParams->m_CSClipPlanes[0].m_Dist = 1.0f;
    pParams->m_CSClipPlanes[1].m_Normal.Init(0.0f,0.0f,-1.0f);
	pParams->m_CSClipPlanes[1].m_Dist = -pParams->m_FarZ;
    pParams->m_CSClipPlanes[2].m_Normal.Init(normalZ,0.0f,-leftX);
    pParams->m_CSClipPlanes[4].m_Normal.Init(-normalZ,0.0f,rightX);
    pParams->m_CSClipPlanes[3].m_Normal.Init(0.0f,-normalZ,topY);
    pParams->m_CSClipPlanes[5].m_Normal.Init(0.0f,normalZ,-bottomY);
	pParams->m_CSClipPlanes[2].m_Normal.Norm();
	pParams->m_CSClipPlanes[3].m_Normal.Norm();
	pParams->m_CSClipPlanes[4].m_Normal.Norm();
	pParams->m_CSClipPlanes[5].m_Normal.Norm();
	pParams->m_CSClipPlanes[3].m_Dist = pParams->m_CSClipPlanes[5].m_Dist = 0.0f;
	pParams->m_CSClipPlanes[2].m_Dist = pParams->m_CSClipPlanes[4].m_Dist = 0.0f;
    mBackTransform = pParams->m_mInvView;
	MatTranspose3x3(&mBackTransform);
    for (i=2; i<6; ++i)
		{
			MatVMul_3x3(&pParams->m_ClipPlanes[i].m_Normal, &mBackTransform, &pParams->m_CSClipPlanes[i].m_Normal);
        pParams->m_ClipPlanes[i].m_Dist = pParams->m_ClipPlanes[i].m_Normal.Dot(*pPos);
    }
	forwardVec.Init(mRotation.m[2][0], mRotation.m[2][1], mRotation.m[2][2]);
	zPlanePos = forwardVec * pViewBox->m_NearZ;
    zPlanePos += *pPos;
    MatVMul_3x3(&pParams->m_ClipPlanes[0].m_Normal, &mBackTransform, &pParams->m_CSClipPlanes[0].m_Normal);
    pParams->m_ClipPlanes[0].m_Dist = pParams->m_ClipPlanes[0].m_Normal.Dot(zPlanePos);
	zPlanePos = forwardVec * pParams->m_FarZ;
    zPlanePos += *pPos;
    MatVMul_3x3(&pParams->m_ClipPlanes[1].m_Normal, &mBackTransform, &pParams->m_CSClipPlanes[1].m_Normal);
    pParams->m_ClipPlanes[1].m_Dist = pParams->m_ClipPlanes[1].m_Normal.Dot(zPlanePos);
    memcpy(pParams->m_ReallyCloseClipPlanes, pParams->m_ClipPlanes, sizeof(pParams->m_ClipPlanes));
    zPlanePos = forwardVec * 0.01f;
    zPlanePos += *pPos;
    pParams->m_ReallyCloseClipPlanes[0].m_Dist = pParams->m_ClipPlanes[0].m_Normal.Dot(zPlanePos);
    r_SetupSkyStuff();
    return 1;
}

int r_IsPortalVisible(UserPortal *pPortal)
{
	DVector aCorners[8];
	DPlane *pPlane;
	int i, j;

	aCorners[0].x = pPortal->m_Center.x + pPortal->m_Dims.x; aCorners[0].y = pPortal->m_Center.y + pPortal->m_Dims.y; aCorners[0].z = pPortal->m_Center.z + pPortal->m_Dims.z;
	aCorners[1].x = pPortal->m_Center.x + pPortal->m_Dims.x; aCorners[1].y = pPortal->m_Center.y - pPortal->m_Dims.y; aCorners[1].z = pPortal->m_Center.z + pPortal->m_Dims.z;
	aCorners[2].x = pPortal->m_Center.x - pPortal->m_Dims.x; aCorners[2].y = pPortal->m_Center.y + pPortal->m_Dims.y; aCorners[2].z = pPortal->m_Center.z + pPortal->m_Dims.z;
	aCorners[3].x = pPortal->m_Center.x - pPortal->m_Dims.x; aCorners[3].y = pPortal->m_Center.y - pPortal->m_Dims.y; aCorners[3].z = pPortal->m_Center.z + pPortal->m_Dims.z;
	aCorners[4].x = pPortal->m_Center.x + pPortal->m_Dims.x; aCorners[4].y = pPortal->m_Center.y + pPortal->m_Dims.y; aCorners[4].z = pPortal->m_Center.z - pPortal->m_Dims.z;
	aCorners[5].x = pPortal->m_Center.x + pPortal->m_Dims.x; aCorners[5].y = pPortal->m_Center.y - pPortal->m_Dims.y; aCorners[5].z = pPortal->m_Center.z - pPortal->m_Dims.z;
	aCorners[6].x = pPortal->m_Center.x - pPortal->m_Dims.x; aCorners[6].y = pPortal->m_Center.y + pPortal->m_Dims.y; aCorners[6].z = pPortal->m_Center.z - pPortal->m_Dims.z;
	aCorners[7].x = pPortal->m_Center.x - pPortal->m_Dims.x; aCorners[7].y = pPortal->m_Center.y - pPortal->m_Dims.y; aCorners[7].z = pPortal->m_Center.z - pPortal->m_Dims.z;

	for(i=0; i < 6; i++)
	{
		pPlane = &g_ViewParams.m_ClipPlanes[i];
		j = 0;
		do
		{
			if(j >= 8)
				return 0;
			if(VEC_DOT(pPlane->m_Normal, aCorners[j]) - pPlane->m_Dist > 0.0f)
				break;
			j++;
		} while(1);
	}

	return 1;
}

void r_SetupFastProjection(ViewParams *pParams)
{
	pParams->m_fProjXScale = pParams->m_DeviceTimesProjection.m[0][0];
	pParams->m_fProjXOffset = pParams->m_DeviceTimesProjection.m[0][2];
	pParams->m_fProjYScale = pParams->m_DeviceTimesProjection.m[1][1];
	pParams->m_fProjYOffset = pParams->m_DeviceTimesProjection.m[1][2];
	pParams->m_fProjZScale = pParams->m_DeviceTimesProjection.m[2][2];
	pParams->m_fProjZOffset = pParams->m_DeviceTimesProjection.m[2][3];
}

void r_ClearLitPolyList()
{
	LitPoly *pCur, *pNext;
	LightLink *pLink, *pNextLink;

	g_nLitPolies = 0;
	for(pCur=g_LitPolyHead; pCur; pCur=pNext)
{
		g_nLitPolies++;

		for(pLink=pCur->m_pPoly->m_pLightLinks; pLink; pLink=pNextLink)
		{
			pNextLink = pLink->m_pNext;
			sb_Free(&g_LightLinkBank, pLink);
		}
		pCur->m_pPoly->m_pLightLinks = 0;

		pNext = pCur->m_pNext;
		sb_Free(&g_LitPolyBank, pCur);
		}
	}

void r_DrawCommonTerm()
{
	sb_Term(&g_LightLinkBank);
	sb_Term(&g_LitPolyBank);
	sb_Term(&g_DLinkBank);
}

ViewParams g_ViewParams;

void r_DrawCommonInit()
{
	sb_Init2(&g_LightLinkBank, sizeof(LightLink), 64, 64);
	sb_Init2(&g_LitPolyBank, sizeof(LitPoly), 64, 64);
	sb_Init2(&g_DLinkBank, sizeof(DLink), 512, 2048);
}

void r_InitLitPolyList()
{
	g_LitPolyHead = 0;
	}
