// Phase11 TU closure work: complete ViewParams/frustum and frame inventory. Ordinary source only.
// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original TU: common_draw.cpp (Shogo sibling symbols); AVP2-Reconstructed descendant seed, licence unclear.
// OURS: LT1 field declarations and observed sky/perspective/frustum operations from binary reads.
// Strict helpers verified with scripts/build_renderer.py on Blood II 2.1 and SDK 24.2a, d3d and soft.
// r_InitFrustrum2 remains UNPROVEN: floating-point evaluation/order and integer rounding need reconstruction.
// Blood II reconstruction -- LT1 renderers, common draw unit (best-effort closure): the portal visibility test, the projection cache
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
    DVector m_Right, m_Up, m_Forward;             // OURS: observed basis +0x390/+0x39c/+0x3a8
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
LMSceneDesc *g_pSceneDesc;
WorldBsp *g_pWorldBsp;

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
// Uses the existing renderer RoundFloatToInt with the current x87 rounding mode; evaluation/storage order remains unproven.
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

    float viewportCoordinates[4] = {screenMinX, screenMinY, screenMaxX, screenMaxY};
    for (i=0; i<4; ++i)
        pParams->m_Rect[i] = RoundFloatToInt(viewportCoordinates[i]);
	pParams->m_fScreenMinX = (float)pParams->m_Rect[0];
	pParams->m_fScreenMinY = (float)pParams->m_Rect[1];
	pParams->m_fScreenMaxX = (float)pParams->m_Rect[2] - 1.0f;
	pParams->m_fScreenMaxY = (float)pParams->m_Rect[3] - 1.0f;
    pParams->m_nScreenMinX = (int)(pParams->m_fScreenMinX);
    pParams->m_nScreenMinY = (int)(pParams->m_fScreenMinY);
    pParams->m_nScreenMaxX = (int)(pParams->m_fScreenMaxX);
    pParams->m_nScreenMaxY = (int)(pParams->m_fScreenMaxY);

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

    // Expanded ordinary matrix operations: the target stores the basis directly and
    // swaps the 3x3 off-diagonal terms before composing the view transform.
    pParams->m_Up.x = mRotation.m[0][0];
    pParams->m_Up.y = mRotation.m[1][0];
    pParams->m_Up.z = mRotation.m[2][0];
    pParams->m_Right.x = mRotation.m[0][1];
    pParams->m_Right.y = mRotation.m[1][1];
    pParams->m_Right.z = mRotation.m[2][1];
    pParams->m_Forward.x = mRotation.m[0][2];
    pParams->m_Forward.y = mRotation.m[1][2];
    pParams->m_Forward.z = mRotation.m[2][2];
    float matrixTemp;
    matrixTemp = mRotation.m[0][1]; mRotation.m[0][1] = mRotation.m[1][0]; mRotation.m[1][0] = matrixTemp;
    matrixTemp = mRotation.m[0][2]; mRotation.m[0][2] = mRotation.m[2][0]; mRotation.m[2][0] = matrixTemp;
    matrixTemp = mRotation.m[1][2]; mRotation.m[1][2] = mRotation.m[2][1]; mRotation.m[2][1] = matrixTemp;
    MAT_SET(mBackTranslate,
        1.0f, 0.0f, 0.0f, -pPos->x,
        0.0f, 1.0f, 0.0f, -pPos->y,
        0.0f, 0.0f, 1.0f, -pPos->z,
        0.0f, 0.0f, 0.0f, 1.0f);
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

// OURS spelling; B2 0x158b0 / soft 0x3dc0 and SDK 0x16dd0 / soft0x3d60.
// Full fourteen-argument wrapper inferred from its caller and stack reads, using released math.
// OURS: native camera reciprocal/trig constants have distinct data identities
// from the existing common portal/perspective literal pool. Original names
// and historical storage filename remain unknown; no placement is asserted.
extern const float g_OURS_CameraReciprocal;
extern const float g_OURS_CameraHalf;
extern const float g_OURS_CameraHalfPi;
int r_InitFrustrum(ViewParams *pParams, float sx, float sy, float sz,
    float xFov, float yFov, float nearZ, float farZ,
    float minX, float minY, float maxX, float maxY, DVector *pPos, DRotation *pRot)
{
    ViewBoxDef box;
    // The observed LT1 wrapper uses unity scale; the legacy scale arguments are unused.
    DVector scale(1.0f, 1.0f, 1.0f);
    double ax = g_OURS_CameraHalfPi - xFov * g_OURS_CameraHalf;
    double ay = g_OURS_CameraHalfPi - yFov * g_OURS_CameraHalf;
    box.m_NearZ = nearZ;
    box.m_FarZ = farZ;
    box.m_WindowSize[0] = (float)(g_OURS_CameraReciprocal / (sin(ax) / cos(ax)));
    box.m_WindowSize[1] = (float)(g_OURS_CameraReciprocal / (sin(ay) / cos(ay)));
    box.m_COP.Init(0.0f, 0.0f, 1.0f);
    r_InitFrustrum2(pParams, &box, minX, minY, maxX, maxY, pPos, pRot, &scale);
    return 1;
}

// OURS: phase 11 frame closure, BINARY_DECOMPILED from Blood II 2.1 D3D 0x135c0
// and soft 0x1a40, with the AVP2 common_draw frame setup as SIBLING_SOURCE_GUIDED
// evidence. The original private names for several frame colors, counters, and the
// world light sample gate remain unknown. Field names below are OURS labels derived
// from the recorded offsets. This is a behavior reconstruction, not a strict match.
struct FrameSceneDesc
{
    int m_DrawMode;                         // +0x00
    uint8 m_Unknown04[0x30];
    void *m_pRenderContext;                 // +0x34
    DVector m_GlobalLightColor;             // +0x38
    DVector m_GlobalLightDirection;         // +0x44
    DVector m_GlobalLightScale;             // +0x50
    DVector m_GlobalVertexTint;             // +0x5c
    float m_FrameTime;                      // +0x68
    uint32 m_FrameTicks;                    // +0x6c
    uint8 m_Unknown70[0x18];
    DVector m_ViewMin;                      // +0x88
    DVector m_ViewMax;                      // +0x94
    void **m_pSkyObjects;                   // +0xa0
    int m_nSkyObjects;                      // +0xa4
    int m_Rect[4];                          // +0xa8
    float m_xFov, m_yFov, m_FarZ;            // +0xb8
    DVector m_Pos;                          // +0xc4
    DRotation m_Rotation;                   // +0xd0
};

struct FrameRenderContext
{
    uint8 m_Unknown00[0x0c];
    WORD m_CurFrameCode;                    // +0x0c
};
struct FrameDLink
{
    FrameDLink *m_pPrev;
    FrameDLink *m_pNext;
    void *m_pData;
};
struct MainWorld;
struct FrameMainWorld
{
    uint32 m_Unknown00;
    WorldBsp *m_pWorldBsp;                  // +0x04, verified by world_visibility.cpp
    uint8 *m_pLightSamples;                 // +0x08, inferred sample volume base
    uint32 m_Unknown0c;
    uint32 m_nLightSamplesX;                // +0x10
    uint8 m_Unknown14[8];
    uint32 m_nLightSamplesZ;                // +0x1c, inferred volume plane stride
    DVector m_LightSampleOrigin;            // +0x20
    uint8 m_Unknown2c[0x18];
    void *m_pLightTree;                     // +0x44
    uint8 m_Unknown48[0x58];
    void ***m_ppWorldModels;                // +0xa0
    uint32 m_nWorldModels;                  // +0xa4
};
struct FrameWorldBsp
{
    uint8 m_Unknown00[0x18];
    void **m_pObjectLists;                  // +0x18
    uint32 m_nObjectLists;                  // +0x1c
    uint8 m_Unknown20[0x10];
    uint8 *m_pWorldPolies;                  // +0x30
    uint32 m_nWorldPolies;                  // +0x34
    uint8 m_Unknown38[0x14];
    void **m_ppWorldElements;               // +0x4c
    uint32 m_nWorldElements;                // +0x50
    uint8 *m_pPoints;                       // +0x54, contiguous 0x10-byte records
    uint32 m_nPoints;                       // +0x58
};
struct FrameBspLeaf
{
    uint32 m_Flags;
    uint32 m_Unknown04;
    DPlane *m_pPlane;                       // +0x08 (node points to its plane)
    uint32 m_Unknown0c;
    void *m_pWorldBounds;                   // +0x10 (tree payload observed)
    uint8 m_Unknown14[0x18];
    FrameBspLeaf *m_pChild0;                // +0x2c
    FrameBspLeaf *m_pChild1;                // +0x30
};
struct FramePackedColor { uint8 b, g, r, a; };

// ORIGINAL_JUPITER_SOURCE: copied verbatim from
// mainassets/external/gh_jupiter/Jupiter/Engine/runtime/render_a/src/sys/d3d/common_draw.h
// SHA-256 b851092feaf7129a0af7c1a03abc2886636b505af543542366a61107fe3f72e6.
inline void d3d_SetFPState()
{
	short control;

	_asm {	
		fstcw	control		 // Get FPU control word
		and	control, 0xfcff  // PC field = 00 for single precision	
		fldcw   control	
	}
}


// Names for globals whose original names have not been established. The slots and
// stores are visible in the two LT1 frame bodies; cross-unit meaning remains open.
WORD g_CurFrameCode;
WORD g_CurObjectFrameCode;
FrameRenderContext *g_FrameRenderContext; // OURS: slot at B2 d3d 0x10052a6c / soft 0x1003b90c, set from SceneDesc +0x34.
void *g_pWorldBounds;
DVector g_FrameLightColor;
DVector g_FrameLightDirection;
DVector g_FrameLightScale255;
DVector g_FrameLightScaleNormalized;
FramePackedColor g_FrameLightColorPacked;
uint8 g_FrameByte_52a14; // OURS: observed per-frame opaque byte at d3d 0x10052a14; meaning unknown.
uint8 g_FrameLightSampleValue;
int g_FrameStat_52a08; // OURS: individual counter slot observed cleared at 0x10052a08.

int g_FrameSequenceCounter; // OURS: increment-only frame sequence slot at 0x10052c80.
int g_nWorldPoliesProcessed;
int g_nWorldPoliesDrawn;
int g_nModelTrisDrawn;
int g_nParticlesDrawn;
int g_nClipTests;
int g_nLightTests;
int g_nSkyPortals;
int g_nSkyPolies;
int g_nLightRejections;
int g_nHardwareTriangles;
int g_nTextureUploads;
int g_nTextureChanges;
int g_nLightmapUploads;
int g_nLightmapUploadFailures;
uint32 g_nNumObjectDynamicLights;
float g_TriAreaDrawn;
extern uint32 g_ClipMask;
DVector g_GlobalLightScale;
extern int g_CV_CoolFog; // CV name/default confirmed from the shipping table; link address 0x10052bec.
extern int g_CV_LockPVS; // CV name/default confirmed from the shipping table; link address 0x10052bac.
MainWorld *g_pMainWorld;
struct SharedTexture;
struct PanningSkyInfo { SharedTexture *m_pCloudMap; };
PanningSkyInfo *g_pPanningSkyInfo;
class TLVertex; TLVertex *g_pClipVerts;
int r_InitFrustrum(ViewParams *, float, float, float, float, float, float, float,
    float, float, float, float, DVector *, DRotation *);

static void r_ResetFrameWorldCodes(FrameWorldBsp *pWorld)
{
    uint32 i;
    for (i = 0; i < pWorld->m_nWorldPolies; ++i)
        *(WORD *)(pWorld->m_pWorldPolies + i * 0x30 + 0x26) = 0;

    for (i = 0; i < pWorld->m_nObjectLists; ++i)
    {
        FrameDLink *pSentinel = (FrameDLink *)((uint8 *)pWorld->m_pObjectLists + i * 0x18);
        FrameDLink *pLink = pSentinel->m_pNext;
        while (pLink != pSentinel)
        {
            *(WORD *)((uint8 *)pLink->m_pData + 0x6c) = 0;
            pLink = pLink->m_pNext;
        }
    }

    for (i = 0; i < pWorld->m_nPoints; ++i)
        *(WORD *)(pWorld->m_pPoints + i * 0x10 + 0x0c) = 0;
    for (i = 0; i < pWorld->m_nWorldElements; ++i)
        *(WORD *)((uint8 *)pWorld->m_ppWorldElements[i] + 0x3a) = 0;
}

// The frame function's scene records and several renderer statistics use offsets
// recovered from LT1 disassembly; names in this local view are ours.
int r_InitFrame(SceneDesc *pSceneDesc, TLVertex *pClipScratch)
{
    FrameSceneDesc *pDesc = (FrameSceneDesc *)pSceneDesc;
    FrameRenderContext *pContext;
    FrameMainWorld *pMainWorld;
    FrameWorldBsp *pWorld;
    FrameBspLeaf *pLeaf;
    void *pBounds;
    DVector vOne;
    float fNearZ;
    uint32 i;

    // The B2 frame entry uses the surviving Jupiter inline helper's precision-control operation.
    d3d_SetFPState();
    d3d_ReadConsoleVariables();

    ++g_FrameSequenceCounter; // OURS: frame sequence counter at the observed +1 store.
    g_pClipVerts = pClipScratch;
    g_pSceneDesc = (LMSceneDesc *)pDesc;
    g_pPanningSkyInfo = (PanningSkyInfo *)((uint8 *)g_pStruct + 0xe0); // RenderStruct::m_GlobalPans, offset verified in r_common.h.

    pContext = (FrameRenderContext *)pDesc->m_pRenderContext;
    if (pDesc->m_DrawMode == 1)
    {
        if (!pContext)
            return 0;
        pMainWorld = *(FrameMainWorld **)((uint8 *)pContext + 8);
        g_pMainWorld = (MainWorld *)pMainWorld;
        pWorld = (FrameWorldBsp *)pMainWorld->m_pWorldBsp;
        g_pWorldBsp = pMainWorld->m_pWorldBsp;
        g_FrameRenderContext = pContext;
        g_CurFrameCode = pContext->m_CurFrameCode;
        if (pContext->m_CurFrameCode == 0xffff)
        {
            pContext->m_CurFrameCode = 1;
            r_ResetFrameWorldCodes(pWorld);
            for (i = 0; i < pMainWorld->m_nWorldModels; ++i)
                r_ResetFrameWorldCodes((FrameWorldBsp *)*pMainWorld->m_ppWorldModels[i]);
        }
        ++pContext->m_CurFrameCode;
    }
    else
    {
        pContext = 0;
        pMainWorld = 0;
        pWorld = 0;
        g_pMainWorld = 0;
        g_pWorldBsp = 0;
        g_FrameRenderContext = 0;
    }

    g_CurObjectFrameCode = (WORD)pDesc->m_FrameTicks;
    g_ClipMask = 0x3f;

    // Three scene vectors are copied directly; the global scale also feeds the packed-color values.
    g_FrameLightColor = pDesc->m_GlobalLightColor;
    g_FrameLightDirection = pDesc->m_GlobalLightDirection;
    g_FrameLightScale255.x = pDesc->m_GlobalLightScale.x * 255.0f;
    g_FrameLightScale255.y = pDesc->m_GlobalLightScale.y * 255.0f;
    g_FrameLightScale255.z = pDesc->m_GlobalLightScale.z * 255.0f;
    // Native (0x13b97..0x13be8) multiplies the scene scale itself by 1/255 here (stored at
    // 0x10052a1c..24, the particle colour scale); it is not the 255 copy renormalized.
    g_FrameLightScaleNormalized.x = pDesc->m_GlobalLightScale.x * (1.0f / 255.0f);
    g_FrameLightScaleNormalized.y = pDesc->m_GlobalLightScale.y * (1.0f / 255.0f);
    g_FrameLightScaleNormalized.z = pDesc->m_GlobalLightScale.z * (1.0f / 255.0f);
    g_GlobalLightScale = pDesc->m_GlobalLightScale;
    g_FrameLightColorPacked.r = (uint8)RoundFloatToInt(pDesc->m_GlobalLightScale.x * 255.0f);
    g_FrameLightColorPacked.g = (uint8)RoundFloatToInt(pDesc->m_GlobalLightScale.y * 255.0f);
    g_FrameLightColorPacked.b = (uint8)RoundFloatToInt(pDesc->m_GlobalLightScale.z * 255.0f);
    g_FrameLightColorPacked.a = 0xff;
    g_FrameByte_52a14 = 0xff;
                
    // CoolFog selects the static byte-volume query. The exact meaning of its returned fog byte is provisional.
    if (g_CV_CoolFog)
    {
        float x, y, z, fx, fy, fz;
        int ix, iy, iz;
        uint32 base, row, plane;
        float c000, c100, c010, c110, c001, c101, c011, c111;
        float c00, c10, c01, c11, c0, c1;

        x = (pDesc->m_Pos.x - pMainWorld->m_LightSampleOrigin.x) * 0.0025f;
        y = (pDesc->m_Pos.y - pMainWorld->m_LightSampleOrigin.y) * 0.0025f;
        z = (pDesc->m_Pos.z - pMainWorld->m_LightSampleOrigin.z) * 0.0025f;
        ix = (int)floor(x); iy = (int)floor(y); iz = (int)floor(z);
        fx = x - (float)ix; fy = y - (float)iy; fz = z - (float)iz;
        row = pMainWorld->m_nLightSamplesX;
        plane = pMainWorld->m_nLightSamplesZ;
        base = (uint32)iz * plane + (uint32)iy * row + (uint32)ix;
        c000 = pMainWorld->m_pLightSamples[base];
        c100 = pMainWorld->m_pLightSamples[base + 1];
        c010 = pMainWorld->m_pLightSamples[base + row];
        c110 = pMainWorld->m_pLightSamples[base + row + 1];
        c001 = pMainWorld->m_pLightSamples[base + plane];
        c101 = pMainWorld->m_pLightSamples[base + plane + 1];
        c011 = pMainWorld->m_pLightSamples[base + plane + row];
        c111 = pMainWorld->m_pLightSamples[base + plane + row + 1];
        c00 = c000 + (c100 - c000) * fx;
        c10 = c010 + (c110 - c010) * fx;
        c01 = c001 + (c101 - c001) * fx;
        c11 = c011 + (c111 - c011) * fx;
        c0 = c00 + (c10 - c00) * fy;
        c1 = c01 + (c11 - c01) * fy;
        {
            uint8 sampled = (uint8)(int)(c0 + (c1 - c0) * fz);
            int remaining = 255 - (int)sampled;
            g_FrameLightSampleValue = (uint8)((remaining * 3) / 8);
        }
    }

    // Per-frame counters reset at these stores in the B2 body. The first group has
    // corroborating renderer-unit names; remaining counters stay as indexed OURS fields.
    g_TriAreaDrawn = 0.0f;
    g_nWorldPoliesProcessed = 0;
    g_nWorldPoliesDrawn = 0;
    g_nModelTrisDrawn = 0;
    g_nParticlesDrawn = 0;
    g_nClipTests = 0;
    g_nLightTests = 0;
    g_nSkyPortals = 0;
    g_nSkyPolies = 0;
    g_nLightRejections = 0;
    g_nHardwareTriangles = 0;
    g_nTextureUploads = 0;
    g_nTextureChanges = 0;
    g_nLightmapUploads = 0;
    g_nLightmapUploadFailures = 0;
    g_nNumObjectDynamicLights = 0;
    g_FrameStat_52a08 = 0;

    // LockPVS suppresses the per-frame BSP lookup; otherwise the current camera path is queried.
    if (!pWorld)
        g_pWorldBounds = 0;
    else if (!g_CV_LockPVS)
    {
        pBounds = 0;
        pLeaf = (FrameBspLeaf *)*(void **)((uint8 *)pWorld + 0x44);
        while (!(pLeaf->m_Flags & 3))
        {
            if (pLeaf->m_pWorldBounds)
                pBounds = pLeaf->m_pWorldBounds;
            if (pLeaf->m_pPlane->m_Normal.Dot(pDesc->m_Pos) - pLeaf->m_pPlane->m_Dist < -0.0001f)
                pLeaf = pLeaf->m_pChild0;
            else
                pLeaf = pLeaf->m_pChild1;
        }
        g_pWorldBounds = pBounds;
    }

    fNearZ = 7.0f; // immediate argument at B2 0x13d73 / stack offset +0x18.
    vOne.Init(1.0f, 1.0f, 1.0f);
    return r_InitFrustrum(&g_ViewParams,
        vOne.x, vOne.y, vOne.z,
        pDesc->m_xFov, pDesc->m_yFov, fNearZ, pDesc->m_FarZ,
        (float)pDesc->m_Rect[0], (float)pDesc->m_Rect[1],
        (float)pDesc->m_Rect[2] - 0.1f, (float)pDesc->m_Rect[3] - 0.1f,
        &pDesc->m_Pos, &pDesc->m_Rotation);
}
