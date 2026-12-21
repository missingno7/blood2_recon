// Phase11 TU closure work: complete ViewParams/frustum and frame inventory. Ordinary source only.
// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original TU: common_draw.cpp (Shogo sibling symbols); AVP2-Reconstructed descendant seed, licence unclear.
// OURS: LT1 field declarations and observed sky/perspective/frustum operations from binary reads.
// Strict helpers verified with scripts/build_renderer.py on Blood II 2.1 and SDK 24.2a, d3d and soft.
// r_InitFrustrum2 is strict (2026-10-12): Jupiter d3d_InitFrustum2 form under the LithTech optimize-off pragma.
// Blood II reconstruction -- LT1 renderers, common draw unit (best-effort closure): the portal visibility test, the projection cache
// of a ViewParams, the lit-poly list of the frame, the unit's StructBanks and the renderer's ViewParams. d3d.ren 2.1
// 0x13310-0x135bb (ICL 3.0 -O1 -Qip: frame-pointer and push-style code), soft.ren 2.1 0x1760-0x1a3b (-O2 -Qip), LithTech
// SDK 24.2a d3d.ren 0x14770-0x14afb (ICL 2.4). One source for both renderers (the Shogo Linux soft.ren and glx.ren keep
// the same functions in one object: r_CalcLightAdd ... r_DrawCommonTerm; names from those symbols).
// Seeded unit renderer_avp2: the portal test and the projection cache are the AVP2-Reconstructed common_draw.cpp
// functions (FUN_1000f458, FUN_1000f6de; the LT2.2 descendants of these LT1 functions), back-evolved to the LT1 data
// (UserPortal, the LT1 ViewParams offsets, the Blood II loop forms); the rest OURS (BINARY_DECOMPILED).
#include "r_slots.h"
#include "ours_lt1_view_params.h"
#include <math.h>
#include "matrix_ops.h"
#define ASSERT(exp)		// release build
#include "struct_bank.h"	// released StdLith header (Misc): sb_Free, sb_Init2, sb_Term


// UserPortal_t pointer name is supported by Shogo Linux soft/glx and Mac renderer symbols.
// OURS: partial record fields/layout below remain binary-observed LT1 views.
struct UserPortal_t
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


int r_IsPortalVisible(UserPortal_t *pPortal)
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

int r_InitFrustrum2(ViewParams *pParams, ViewBoxDef *pViewBox,
	float screenMinX, float screenMinY, float screenMaxX, float screenMaxY,
	DVector *pPos, DRotation *pRot, DVector *pScale);


// Definition order (2026-10-12 measurement): ICL 3.0 -Qip defers functions that call inline candidates and
// compiles them in reverse source order after the eager ones; the native code and .data1 pool order
// (DrawCommonInit, InitLitPolyList, r_InitFrame, r_InitFrustrum2, r_InitFrustrum) therefore fixes the source order
// r_InitFrustrum, r_InitFrustrum2, r_InitFrame, r_InitLitPolyList, r_DrawCommonInit.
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
    // float half-angles (widened to double only for sin/cos): SDK 24.2a frame layout of box/scale requires it
    float ax = g_OURS_CameraHalfPi - xFov * g_OURS_CameraHalf;
    float ay = g_OURS_CameraHalfPi - yFov * g_OURS_CameraHalf;
    box.m_NearZ = nearZ;
    box.m_FarZ = farZ;
    box.m_WindowSize[0] = (float)(g_OURS_CameraReciprocal / (sin(ax) / cos(ax)));
    box.m_WindowSize[1] = (float)(g_OURS_CameraReciprocal / (sin(ay) / cos(ay)));
    box.m_COP.Init(0.0f, 0.0f, 1.0f);
    r_InitFrustrum2(pParams, &box, minX, minY, maxX, maxY, pPos, pRot, &scale);
    return 1;
}

// The released LithTech quaternion routine (sdk ltquatbase quat_ConvertToMatrix, the strict d3d.ren
// 0xac10 body of transform.cpp), expanded inline into r_InitFrustrum2 in B2 (parameter homes at
// d3d 0x13e00 frame -0x3e0/-0x3dc). OURS: the inline copy's linkage in the original is unknown.
static INLINE_FN void quat_ConvertToMatrixInline(float *pQuat, float mat[4][4])
{
	float s, xs, ys, zs, wx, wy, wz, xx, xy, xz, yy, yz, zz;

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


// BINARY_GUIDED, B2 d3d 0x13e00 / soft 0x2340. Seed: Jupiter runtime/render_a common_draw.cpp
// d3d_InitFrustum2, back-evolved to the LT1 interface (position, quaternion and scale arguments,
// five frustum points, near and far planes handled after the side planes). The native body is
// compiled without optimization (every operand reloaded from its home, inline helpers with memory
// parameter homes, per-use constant packets), which ICL 3.0 reproduces for exactly this function with
// the LithTech `#pragma optimize("", off)` (as in FullIntersectLine.cpp).
#pragma optimize("", off)
int r_InitFrustrum2(ViewParams *pParams, ViewBoxDef *pViewBox,
	float screenMinX, float screenMinY, float screenMaxX, float screenMaxY,
	DVector *pPos, DRotation *pRot, DVector *pScale)
{
	DVector forwardVec, zPlanePos;
	DMatrix mRotation, mBackTranslate, mTempWorld, mScale, mShear, mFOVScale;
	DMatrix mProjectionTransform, mDevice;
	float xFarZ, yFarZ;
	uint32 i;
	float leftX, rightX, topY, bottomY, normalZ;
	DMatrix mBackTransform;

	/////// Copy stuff in and setup view limits.

	memcpy(&pParams->m_ViewBox, pViewBox, sizeof(pParams->m_ViewBox));
	VEC_COPY(pParams->m_Pos, *pPos);

	pParams->m_FarZ = pViewBox->m_FarZ;
	if(pParams->m_FarZ < 3.0f) pParams->m_FarZ = 3.0f;
	if(pParams->m_FarZ > 50000.0f) pParams->m_FarZ = 50000.0f;
	pParams->m_NearZ = pViewBox->m_NearZ;
	pParams->m_ClipFarZ = pParams->m_FarZ;

	pParams->m_Rect[0] = RoundFloatToInt(screenMinX);
	pParams->m_Rect[1] = RoundFloatToInt(screenMinY);
	pParams->m_Rect[2] = RoundFloatToInt(screenMaxX);
	pParams->m_Rect[3] = RoundFloatToInt(screenMaxY);

	pParams->m_fScreenMinX = (float)pParams->m_Rect[0];
	pParams->m_fScreenMinY = (float)pParams->m_Rect[1];
	pParams->m_fScreenMaxX = (float)pParams->m_Rect[2] - 1.0f;
	pParams->m_fScreenMaxY = (float)pParams->m_Rect[3] - 1.0f;

	pParams->m_nScreenMinX = RoundFloatToInt(pParams->m_fScreenMinX);
	pParams->m_nScreenMaxX = RoundFloatToInt(pParams->m_fScreenMaxX);
	pParams->m_nScreenMinY = RoundFloatToInt(pParams->m_fScreenMinY);
	pParams->m_nScreenMaxY = RoundFloatToInt(pParams->m_fScreenMaxY);

	/////// Setup all the matrices.

	quat_ConvertToMatrixInline((float*)pRot, mRotation.m);
	Mat_GetBasisVectors(&mRotation, &pParams->m_Right, &pParams->m_Up, &pParams->m_Forward);

	// We want to transpose (ie: when we're looking left, rotate the world to the right..)
	MatTranspose3x3(&mRotation);
	MAT_SET(mBackTranslate,
		1, 0, 0, -pPos->x,
		0, 1, 0, -pPos->y,
		0, 0, 1, -pPos->z,
		0, 0, 0, 1);
	MatMul(&mTempWorld, &mRotation, &mBackTranslate);

	// Scale it to get the full world transform.
	MAT_SET(mScale,
		pScale->x, 0, 0, 0,
		0, pScale->y, 0, 0,
		0, 0, pScale->z, 0,
		0, 0, 0, 1);
	MatMul(&pParams->m_mInvView, &mScale, &mTempWorld);

	// Shear so the center of projection is (0,0,COP.z)
	MAT_SET(mShear,
		1.0f, 0.0f, -pViewBox->m_COP.x/pViewBox->m_COP.z, 0.0f,
		0.0f, 1.0f, -pViewBox->m_COP.y/pViewBox->m_COP.z, 0.0f,
		0.0f, 0.0f, 1.0f, 0.0f,
		0.0f, 0.0f, 0.0f, 1.0f);

	// Figure out X and Y scale to get frustum into unit slopes.
	pParams->m_fFovXScale = pViewBox->m_COP.z / pViewBox->m_WindowSize[0];
	pParams->m_fFovYScale = pViewBox->m_COP.z / pViewBox->m_WindowSize[1];

	// Squash the sides to 45 degree angles.
	MAT_SET(mFOVScale,
		pParams->m_fFovXScale, 0.0f, 0.0f, 0.0f,
		0.0f, pParams->m_fFovYScale, 0.0f, 0.0f,
		0.0f, 0.0f, 1.0f, 0.0f,
		0.0f, 0.0f, 0.0f, 1.0f);

	MatMul(&mProjectionTransform, &mFOVScale, &mShear);
	MatMul(&pParams->m_mView, &mProjectionTransform, &pParams->m_mInvView);

	// Setup the projection transform.
	r_SetupPerspectiveMatrix(&pParams->m_mProjection, pViewBox->m_NearZ, g_ViewParams.m_FarZ);

	// Setup the projection space (-1<x<1) to device space transformation.
	pParams->m_fScreenWidth = (screenMaxX - screenMinX);
	pParams->m_fScreenHeight = (screenMaxY - screenMinY);
	pParams->m_fHalfScreenWidth = pParams->m_fScreenWidth * 0.5f;
	pParams->m_fHalfScreenHeight = pParams->m_fScreenHeight * 0.5f;
	pParams->m_fInvHalfScreenWidth = 1.0f / pParams->m_fHalfScreenWidth;
	pParams->m_fInvHalfScreenHeight = 1.0f / pParams->m_fHalfScreenHeight;
	pParams->m_fScreenCenterX = screenMinX + pParams->m_fHalfScreenWidth;
	pParams->m_fScreenCenterY = screenMinY + pParams->m_fHalfScreenHeight;
	pParams->m_fProjectionScaleX = pParams->m_fHalfScreenWidth * pParams->m_fFovXScale;
	pParams->m_fProjectionScaleY = pParams->m_fHalfScreenHeight * pParams->m_fFovYScale;
	pParams->m_fInvProjectionScaleX = 1.0f / pParams->m_fProjectionScaleX;
	pParams->m_fInvProjectionScaleY = 1.0f / pParams->m_fProjectionScaleY;
	pParams->m_fProjectionScaleProduct = pParams->m_fProjectionScaleX * pParams->m_fProjectionScaleY;

	// Setup the device transform.
	Mat_Identity(&mDevice);
	mDevice.m[0][0] = pParams->m_fHalfScreenWidth - 0.0001f;
	mDevice.m[0][3] = pParams->m_fScreenCenterX;
	mDevice.m[1][1] = -(pParams->m_fHalfScreenHeight - 0.0001f);
	mDevice.m[1][3] = pParams->m_fScreenCenterY;

	// Precalculate useful matrices.
	MatMul(&pParams->m_DeviceTimesProjection, &mDevice, &pParams->m_mProjection);
	MatMul(&pParams->m_FullTransform, &pParams->m_DeviceTimesProjection, &pParams->m_mView);
	r_SetupFastProjection(pParams);

	/////// Setup the view frustum points in camera space.

	xFarZ = (pParams->m_FarZ * pViewBox->m_WindowSize[0]) / pViewBox->m_COP.z;
	yFarZ = (pParams->m_FarZ * pViewBox->m_WindowSize[1]) / pViewBox->m_COP.z;

	VEC_SET(pParams->m_ViewPoints[0], 0.0f, 0.0f, 0.0f);
	VEC_SET(pParams->m_ViewPoints[1], -xFarZ, yFarZ, pParams->m_FarZ);
	VEC_SET(pParams->m_ViewPoints[2], xFarZ, yFarZ, pParams->m_FarZ);
	VEC_SET(pParams->m_ViewPoints[3], -xFarZ, -yFarZ, pParams->m_FarZ);
	VEC_SET(pParams->m_ViewPoints[4], xFarZ, -yFarZ, pParams->m_FarZ);

	// Transform them into world space.
	for(i=0; i < 5; i++)
	{
		MatVMul_InPlace_Transposed3x3(&pParams->m_mInvView, &pParams->m_ViewPoints[i]);
		VEC_ADD(pParams->m_ViewPoints[i], pParams->m_ViewPoints[i], *pPos);
	}

	/////// Setup the camera-space clipping planes.

	leftX = pViewBox->m_COP.x - pViewBox->m_WindowSize[0];
	rightX = pViewBox->m_COP.x + pViewBox->m_WindowSize[0];
	topY = pViewBox->m_COP.y + pViewBox->m_WindowSize[1];
	bottomY = pViewBox->m_COP.y - pViewBox->m_WindowSize[1];
	normalZ = pViewBox->m_COP.z;

	VEC_SET(pParams->m_CSClipPlanes[0].m_Normal, 0.0f, 0.0f, 1.0f);		// Near Z
	pParams->m_CSClipPlanes[0].m_Dist = 1.0f;

	VEC_SET(pParams->m_CSClipPlanes[1].m_Normal, 0.0f, 0.0f, -1.0f);		// Far Z
	pParams->m_CSClipPlanes[1].m_Dist = -pParams->m_FarZ;

	VEC_SET(pParams->m_CSClipPlanes[2].m_Normal, normalZ,  0.0f, -leftX);	// Left
	VEC_SET(pParams->m_CSClipPlanes[4].m_Normal, -normalZ, 0.0f, rightX);	// Right
	VEC_SET(pParams->m_CSClipPlanes[3].m_Normal, 0.0f,  -normalZ, topY);	// Top
	VEC_SET(pParams->m_CSClipPlanes[5].m_Normal, 0.0f,  normalZ, -bottomY);	// Bottom

	VEC_NORM(pParams->m_CSClipPlanes[2].m_Normal);
	VEC_NORM(pParams->m_CSClipPlanes[3].m_Normal);
	VEC_NORM(pParams->m_CSClipPlanes[4].m_Normal);
	VEC_NORM(pParams->m_CSClipPlanes[5].m_Normal);

	pParams->m_CSClipPlanes[3].m_Dist = pParams->m_CSClipPlanes[5].m_Dist = 0.0f;
	pParams->m_CSClipPlanes[2].m_Dist = pParams->m_CSClipPlanes[4].m_Dist = 0.0f;

	// Now setup the world space clipping planes.
	MAT_COPY(mBackTransform, pParams->m_mInvView);
	MatTranspose3x3(&mBackTransform);
	for(i=0; i < 6; i++)
	{
		if(i != 0 && i != 1)
		{
			MatVMul_3x3(&pParams->m_ClipPlanes[i].m_Normal, &mBackTransform, &pParams->m_CSClipPlanes[i].m_Normal);
			pParams->m_ClipPlanes[i].m_Dist = VEC_DOT(pParams->m_ClipPlanes[i].m_Normal, *pPos);
		}
	}

	// The Z planes need to be handled a little differently.
	VEC_SET(forwardVec, mRotation.m[2][0], mRotation.m[2][1], mRotation.m[2][2]);

	VEC_MULSCALAR(zPlanePos, forwardVec, pViewBox->m_NearZ);
	VEC_ADD(zPlanePos, zPlanePos, *pPos);

	MatVMul_3x3(&pParams->m_ClipPlanes[0].m_Normal, &mBackTransform, &pParams->m_CSClipPlanes[0].m_Normal);
	pParams->m_ClipPlanes[0].m_Dist = VEC_DOT(pParams->m_ClipPlanes[0].m_Normal, zPlanePos);

	VEC_MULSCALAR(zPlanePos, forwardVec, pParams->m_FarZ);
	VEC_ADD(zPlanePos, zPlanePos, *pPos);

	MatVMul_3x3(&pParams->m_ClipPlanes[1].m_Normal, &mBackTransform, &pParams->m_CSClipPlanes[1].m_Normal);
	pParams->m_ClipPlanes[1].m_Dist = VEC_DOT(pParams->m_ClipPlanes[1].m_Normal, zPlanePos);

	// The really-close set (PV weapons) moves the near plane to 0.01.
	memcpy(pParams->m_ReallyCloseClipPlanes, pParams->m_ClipPlanes, sizeof(pParams->m_ClipPlanes));
	VEC_MULSCALAR(zPlanePos, forwardVec, 0.01f);
	VEC_ADD(zPlanePos, zPlanePos, *pPos);
	pParams->m_ReallyCloseClipPlanes[0].m_Dist = VEC_DOT(pParams->m_ClipPlanes[0].m_Normal, zPlanePos);

	r_SetupSkyStuff();
	return 1;
}
#pragma optimize("", on)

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
    WORD m_FrameTicks;                      // +0x6c (A.5a: the engine writes 16 bits)
    WORD m_Unknown6e;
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
#ifdef D3D_SDK242
    int m_PositionPending;                  // OURS. SDK +0x10, cleared after the camera-position call.
#endif
};
struct FrameDLink
{
    FrameDLink *m_pPrev;
    FrameDLink *m_pNext;
    void *m_pData;
};
struct MainWorld;
struct FrameFogTable // LT1 FogTable_t (Shogo symbols; layout de_world_lt1.h)
{
    uint8 *m_pData;                         // +0x00
    uint32 m_DataSize;                      // +0x04
    int m_Dims[3];                          // +0x08
    int m_XSizeTimesYSize;                  // +0x14
    DVector m_Min;                          // +0x18
};
struct FrameMainWorld
{
    uint32 m_Unknown00;
    WorldBsp *m_pWorldBsp;                  // +0x04, verified by world_visibility.cpp
    FrameFogTable m_FogTable;               // +0x08
    uint8 m_Unknown2c[0x74];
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
    uint8 m_Unknown38[0x0c];
    void *m_pRootNode;                      // +0x44
    uint32 m_Unknown48;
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
    FrameBspLeaf *m_Sides[2];               // +0x2c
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
#ifdef RENDERER_D3D
WORD g_TagObjectFrameCode; // OURS. Shared with world_visibility.cpp at retail D3D 0x52a58.
#else
WORD g_CurObjectFrameCode;
#endif
FrameRenderContext *g_FrameRenderContext; // OURS: slot at B2 d3d 0x10052a6c / soft 0x1003b90c, set from SceneDesc +0x34.
void *g_pWorldBounds;
DVector g_FrameLightColor;
DVector g_FrameLightDirection;
DVector g_FrameLightScale255;
DVector g_FrameLightScaleNormalized;
FramePackedColor g_FrameLightColorPacked;
uint8 g_FrameByte_52a14; // OURS: observed per-frame opaque byte at d3d 0x10052a14; meaning unknown.
#ifdef RENDERER_D3D
uint8 ours_ModelColorBias; // OURS. Camera fog adjustment read by d3d_model_core.cpp at 0x11975.
#else
uint8 g_FrameLightSampleValue; // OURS: camera fog-table byte from CoolFog (d3d 0x10052550, read at 0x11975).
#endif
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
    // Native: the leaf loop is repeated after the poly loop (both inlined copies, d3d 0x13756 / 0x1386e).
    for (i = 0; i < pWorld->m_nWorldPolies; ++i)
        *(WORD *)(pWorld->m_pWorldPolies + i * 0x30 + 0x26) = 0;
}

#ifdef RENDERER_D3D
// OURS name and signature inferred from the Mac w_DoFogLookup call in r_InitFrame.
// Sampler adapted from 3d_ops.cpp. ICL inlines it with separate interpolation arrays.
static inline uint8 ours_FrameFog(FrameFogTable *pTable, DVector *position)
{
    DVector fSamplePt;
    DVector vInv;
    float samples[8];
    float ySamples[2];
    float xySamples[2];
    int gridCoords[3];
    uint8 *pBase;

    fSamplePt.x = position->x - pTable->m_Min.x;
    fSamplePt.y = position->y - pTable->m_Min.y;
    fSamplePt.z = position->z - pTable->m_Min.z;
    fSamplePt.x *= 0.0025f;
    fSamplePt.y *= 0.0025f;
    fSamplePt.z *= 0.0025f;

    gridCoords[0] = (int)fSamplePt.x;
    gridCoords[1] = (int)fSamplePt.y;
    gridCoords[2] = (int)fSamplePt.z;

    fSamplePt.x = fSamplePt.x - (float)floor(fSamplePt.x);
    fSamplePt.y = fSamplePt.y - (float)floor(fSamplePt.y);
    fSamplePt.z = fSamplePt.z - (float)floor(fSamplePt.z);
    vInv.x = 1.0f - fSamplePt.x;
    vInv.y = 1.0f - fSamplePt.y;
    vInv.z = 1.0f - fSamplePt.z;

    pBase = &pTable->m_pData[gridCoords[2]*pTable->m_XSizeTimesYSize + gridCoords[1]*pTable->m_Dims[0] + gridCoords[0]];
    samples[0] = pBase[pTable->m_Dims[0]];
    samples[1] = pBase[pTable->m_Dims[0] + 1];
    samples[2] = pBase[0];
    samples[3] = pBase[1];
    pBase += pTable->m_XSizeTimesYSize;
    samples[4] = pBase[pTable->m_Dims[0]];
    samples[5] = pBase[pTable->m_Dims[0] + 1];
    samples[6] = pBase[0];
    samples[7] = pBase[1];

    ySamples[0] = samples[2] * vInv.y + samples[0] * fSamplePt.y;
    ySamples[1] = samples[3] * vInv.y + samples[1] * fSamplePt.y;
    xySamples[0] = ySamples[0] * vInv.x + ySamples[1] * fSamplePt.x;
    ySamples[0] = samples[6] * vInv.y + samples[4] * fSamplePt.y;
    ySamples[1] = samples[7] * vInv.y + samples[5] * fSamplePt.y;
    xySamples[1] = ySamples[0] * vInv.x + ySamples[1] * fSamplePt.x;
    return (uint8)(int)(xySamples[0] * vInv.z + xySamples[1] * fSamplePt.z);
}
#endif

#ifdef D3D_SDK242
// OURS. SDK 0x14df6 passes the scene position to the constant-return routine at 0x364f0.
extern int ours_FramePosition(DVector *position);
#endif

// BINARY_GUIDED, B2 d3d 0x135c0 / soft 0x1a40. Statement order follows the native stores. The
// AVP2-Reconstructed d3d_InitFrame (assets/external/gh_avp2_recon common_draw.cpp) supplies the
// context-first clear, the VEC_COPY / scale-on-the-global light block and the packed-color reads.
// CoolFog samples the LT1 FogTable_t of the main world (MainWorld_t +0x08: data, dims,
// XSizeTimesYSize, min) at the camera in the strict w_GetLightVal trilinear form; native stores
// (255 - sample) / 4. Field and global names are OURS labels.
int r_InitFrame(SceneDesc *pSceneDesc, TLVertex *pClipScratch)
{
#ifndef RENDERER_D3D
    FrameSceneDesc *pDesc = (FrameSceneDesc *)pSceneDesc;
#endif
    FrameRenderContext *pContext;
    uint32 i;

    d3d_SetFPState();
    d3d_ReadConsoleVariables();

    ++g_FrameSequenceCounter; // OURS: frame sequence counter at the observed +1 store.
    g_pClipVerts = pClipScratch;
#ifdef RENDERER_D3D
    // OURS. Deferring this view until first use preserves the ICL CoolFog stack layout.
    FrameSceneDesc *pDesc = (FrameSceneDesc *)pSceneDesc;
#endif
    g_pSceneDesc = (LMSceneDesc *)pDesc;
    g_pPanningSkyInfo = (PanningSkyInfo *)((uint8 *)g_pStruct + 0xe0); // RenderStruct::m_GlobalPans, offset verified in r_common.h.

    pContext = (FrameRenderContext *)pDesc->m_pRenderContext;
    if (pDesc->m_DrawMode == 1)
    {
        if (!pContext)
            return 0;

        g_pMainWorld = *(MainWorld **)((uint8 *)pContext + 8);
        g_pWorldBsp = ((FrameMainWorld *)g_pMainWorld)->m_pWorldBsp;
        g_FrameRenderContext = pContext;
        // Native 0x13642: an unsigned compare of the root node with zero (never taken).
        if ((uint32)((FrameWorldBsp *)g_pWorldBsp)->m_pRootNode < 0)
            return 0;

        g_CurFrameCode = pContext->m_CurFrameCode;
        if (pContext->m_CurFrameCode == 0xffff)
        {
            pContext->m_CurFrameCode = 1;
            r_ResetFrameWorldCodes((FrameWorldBsp *)((FrameMainWorld *)g_pMainWorld)->m_pWorldBsp);
            for (i = 0; i < ((FrameMainWorld *)g_pMainWorld)->m_nWorldModels; i++)
                r_ResetFrameWorldCodes((FrameWorldBsp *)*((FrameMainWorld *)g_pMainWorld)->m_ppWorldModels[i]);
        }
        ++pContext->m_CurFrameCode;
#ifdef D3D_SDK242
        if (pContext->m_PositionPending)
        {
            ours_FramePosition(&pDesc->m_Pos);
            pContext->m_PositionPending = 0;
        }
#endif
    }
    else
    {
        g_FrameRenderContext = 0;
        g_pMainWorld = 0;
        g_pWorldBsp = 0;
    }

#ifdef RENDERER_D3D
    g_TagObjectFrameCode = (WORD)pDesc->m_FrameTicks;
#else
    g_CurObjectFrameCode = (WORD)pDesc->m_FrameTicks;
#endif

    // CoolFog: fog-table byte at the camera, 1/400 world-unit grid (constant 0.0025f at d3d 0x572bc).
    if (g_CV_CoolFog)
    {
#ifdef RENDERER_D3D
        ours_ModelColorBias = (uint8)((255 - ours_FrameFog(
            &((FrameMainWorld *)g_pMainWorld)->m_FogTable, &pDesc->m_Pos)) / 4);
#else
        FrameFogTable *pTable = &((FrameMainWorld *)g_pMainWorld)->m_FogTable;
        DVector fSamplePt;
        float samples[8];
        float ySamples[2];
        float xySamples[2];
        DVector vInv;
        float finalVal;
        int gridCoords[3];
        uint8 *pBase;

        fSamplePt.x = pDesc->m_Pos.x - pTable->m_Min.x;
        fSamplePt.y = pDesc->m_Pos.y - pTable->m_Min.y;
        fSamplePt.z = pDesc->m_Pos.z - pTable->m_Min.z;
        fSamplePt.x *= 0.0025f;
        fSamplePt.y *= 0.0025f;
        fSamplePt.z *= 0.0025f;

        gridCoords[0] = (int)fSamplePt.x;
        gridCoords[1] = (int)fSamplePt.y;
        gridCoords[2] = (int)fSamplePt.z;

        fSamplePt.x = fSamplePt.x - (float)floor(fSamplePt.x);
        fSamplePt.y = fSamplePt.y - (float)floor(fSamplePt.y);
        fSamplePt.z = fSamplePt.z - (float)floor(fSamplePt.z);
        vInv.x = 1.0f - fSamplePt.x;
        vInv.y = 1.0f - fSamplePt.y;
        vInv.z = 1.0f - fSamplePt.z;

        pBase = &pTable->m_pData[gridCoords[2]*pTable->m_XSizeTimesYSize + gridCoords[1]*pTable->m_Dims[0] + gridCoords[0]];
        samples[0] = pBase[pTable->m_Dims[0]];
        samples[1] = pBase[pTable->m_Dims[0] + 1];
        samples[2] = pBase[0];
        samples[3] = pBase[1];

        pBase += pTable->m_XSizeTimesYSize;
        samples[4] = pBase[pTable->m_Dims[0]];
        samples[5] = pBase[pTable->m_Dims[0] + 1];
        samples[6] = pBase[0];
        samples[7] = pBase[1];

        ySamples[0] = samples[2] * vInv.y;
        ySamples[0] += samples[0] * fSamplePt.y;
        ySamples[1] = samples[3] * vInv.y;
        ySamples[1] += samples[1] * fSamplePt.y;
        xySamples[0] = ySamples[0] * vInv.x;
        xySamples[0] += ySamples[1] * fSamplePt.x;
        ySamples[0] = samples[6] * vInv.y;
        ySamples[0] += samples[4] * fSamplePt.y;
        ySamples[1] = samples[7] * vInv.y;
        ySamples[1] += samples[5] * fSamplePt.y;
        xySamples[1] = ySamples[0] * vInv.x;
        xySamples[1] += ySamples[1] * fSamplePt.x;
        finalVal = xySamples[0] * vInv.z;
        finalVal += xySamples[1] * fSamplePt.z;

        g_FrameLightSampleValue = (uint8)((255 - (uint8)(int)finalVal) / 4);
#endif
    }

    g_ClipMask = 0x3f;

    VEC_COPY(g_FrameLightColor, pDesc->m_GlobalLightColor);
    VEC_COPY(g_FrameLightDirection, pDesc->m_GlobalLightDirection);
    VEC_COPY(g_GlobalLightScale, pDesc->m_GlobalLightScale);
    VEC_MULSCALAR(g_FrameLightScale255, g_GlobalLightScale, 255.0f);
    VEC_MULSCALAR(g_FrameLightScaleNormalized, g_GlobalLightScale, (1.0f / 255.0f));
    g_FrameLightColorPacked.r = (uint8)RoundFloatToInt(g_FrameLightScale255.x);
    g_FrameLightColorPacked.g = (uint8)RoundFloatToInt(g_GlobalLightScale.y * 255.0f);
    g_FrameLightColorPacked.b = (uint8)RoundFloatToInt(g_GlobalLightScale.z * 255.0f);
    g_FrameLightColorPacked.a = 0xff;
    g_FrameByte_52a14 = 0xff;

    g_nWorldPoliesProcessed = 0;
    g_nWorldPoliesDrawn = 0;
#ifdef RENDERER_D3D
    // OURS. Retail D3D clear order follows the counter addresses used by the drawing routines.
    g_nParticlesDrawn = 0;
    g_nModelTrisDrawn = 0;
    g_FrameStat_52a08 = 0;
    g_nLightTests = 0;
    g_nClipTests = 0;
    g_nLightRejections = 0;
    g_nSkyPortals = 0;
    g_nSkyPolies = 0;
    g_nNumObjectDynamicLights = 0;
    g_nHardwareTriangles = 0;
    g_nTextureUploads = 0;
    g_nTextureChanges = 0;
    g_TriAreaDrawn = 0.0f;
    g_nLightmapUploads = 0;
    g_nLightmapUploadFailures = 0;
#else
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
    g_TriAreaDrawn = 0.0f;
    g_nNumObjectDynamicLights = 0;
    g_FrameStat_52a08 = 0;
#endif

    // LockPVS suppresses the per-frame BSP lookup; otherwise the current camera path is queried.
    if (g_pWorldBsp)
    {
    if (!g_CV_LockPVS)
    {
        FrameBspLeaf *pNode = (FrameBspLeaf *)((FrameWorldBsp *)g_pWorldBsp)->m_pRootNode;
        void *pBounds = 0;

        for (;;)
        {
            if (pNode->m_Flags & 3)
                break;
            if (pNode->m_pWorldBounds)
                pBounds = pNode->m_pWorldBounds;
            pNode = pNode->m_Sides[pNode->m_pPlane->m_Normal.Dot(pDesc->m_Pos) - pNode->m_pPlane->m_Dist >= -0.0001f];
        }
        g_pWorldBounds = pBounds;
    }
    }
    else
    {
        g_pWorldBounds = 0;
    }

    return r_InitFrustrum(&g_ViewParams,
        1.0f, 1.0f, 1.0f,
        pDesc->m_xFov, pDesc->m_yFov, 7.0f, pDesc->m_FarZ,
        (float)pDesc->m_Rect[0], (float)pDesc->m_Rect[1],
        (float)pDesc->m_Rect[2] - 0.1f, (float)pDesc->m_Rect[3] - 0.1f,
        &pDesc->m_Pos, &pDesc->m_Rotation);
}

void r_InitLitPolyList()
{
	g_LitPolyHead = 0;
	}

void r_DrawCommonInit()
{
	sb_Init2(&g_LightLinkBank, sizeof(LightLink), 64, 64);
	sb_Init2(&g_LitPolyBank, sizeof(LitPoly), 64, 64);
	sb_Init2(&g_DLinkBank, sizeof(DLink), 512, 2048);
}



