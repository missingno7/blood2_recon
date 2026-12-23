// Shared renderer frustum, portal visibility, lighting, and frame setup.
// Original file common_draw.cpp, identified by Shogo renderer symbols.
// Based in part on AVP2-Reconstructed common_draw.cpp and Jupiter d3d_InitFrustum2.
// OURS: Blood II field declarations and sky, perspective, and frustum adaptations.
// Reconstructed source, not original Monolith source.
#include "r_slots.h"
#include "ours_lt1_view_params.h"
#include <math.h>
#include "matrix_ops.h"
#define ASSERT(exp)		// release build
#include "struct_bank.h"	// released StdLith header (Misc): sb_Free, sb_Init2, sb_Term
#include "r_lighting.h"
#include "r_lit_polys.h"
#include "r_scene.h"
#include "visit_pvs.h"
#include "r_frame.h"
#include "d3d_clip_state.h"
#include "r_console_vars.h"
#include "d3d_panning_sky.h"
#include "r_clip_transform.h"
#include "3d_ops.h"


LitPoly_t			*g_LitPolyHead;				// Polygons lit this frame.
int				g_nLitPolies;
StructBank		g_LightLinkBank;
StructBank		g_LitPolyBank;
StructBank		g_DLinkBank;				// Links for the renderer object queues.

PanningSkyInfo *g_pPanningSkyInfo;
RenderContext_t *g_pContext;
SceneDesc_t *g_pSceneDesc;
WorldBsp_t *g_pWorldBsp;
MainWorld *g_pMainWorld;
WORD g_CurFrameCode;
WORD g_CurObjectFrameCode;

DVector g_GlobalLightColor;
DVector g_GlobalLightDir;
DVector g_GlobalLightScale;
DVector g_GlobalLightScale255;
DVector g_GlobalLightScaleOver255;
FramePackedColor g_GlobalLightScaleColor;
uint8 g_GlobalAlpha; // Meaning unknown.

int g_nWorldPoliesDrawn;
int g_nWorldPoliesProcessed;
int g_nObjectsDrawn;
int g_nModelTrisDrawn;
int g_nParticlesDrawn;
int g_nLightTests;
int g_nClipTests;
int g_nVisibleLeaves;
int g_nSkyPortals;
int g_nSkyPolies;
int g_nHardwareTriangles;
float g_TriAreaDrawn;
int g_nTextureUploadSaves;
int g_nLightTextureUploads;
DynamicLight_t *g_VisibleLights[MAX_VISIBLE_LIGHTS];
uint32 g_nVisibleLights;
int g_nTextureChanges;
int g_nTextureUploads;
int g_nLightRejections;
Leaf_t *g_pViewerLeaf;

ViewParams_t g_ViewParams;
TLVertex *g_pClipVerts;
uint32 g_ClipMask;
uint8 g_CoolFogExtra; // Camera fog adjustment used when drawing models.

extern int g_nFramesDrawn;

static void r_SetupPerspectiveMatrix(DMatrix *pMatrix, float nearZ, float farZ)
{
    double angle = MATH_HALFPI * 0.5f;
    float cotangent = (float)(cos(angle) / sin(angle));
    MAT_SET(*pMatrix,
        cotangent, 0, 0, 0,
        0, cotangent, 0, 0,
        0, 0, farZ / (farZ-nearZ), (0.0f-farZ)*nearZ/(farZ-nearZ),
        0, 0, 1, 0);
}

static void r_SetupSkyStuff()
{
    DVector fractions, skyRange;
    if (g_pSceneDesc->m_DrawMode == DRAWMODE_NORMAL)
	{
        fractions.x = (g_ViewParams.m_Pos.x - g_pWorldBsp->m_MinBox.x) / (g_pWorldBsp->m_MaxBox.x - g_pWorldBsp->m_MinBox.x);
        fractions.y = (g_ViewParams.m_Pos.y - g_pWorldBsp->m_MinBox.y) / (g_pWorldBsp->m_MaxBox.y - g_pWorldBsp->m_MinBox.y);
        fractions.z = (g_ViewParams.m_Pos.z - g_pWorldBsp->m_MinBox.z) / (g_pWorldBsp->m_MaxBox.z - g_pWorldBsp->m_MinBox.z);
    }
    else
		{
        VEC_SET(fractions, 0.5f, 0.5f, 0.5f);
		}
    VEC_SUB(skyRange, g_pSceneDesc->m_SkyDef.m_ViewMax, g_pSceneDesc->m_SkyDef.m_ViewMin);
    skyRange.x *= fractions.x;
    skyRange.y *= fractions.y;
    skyRange.z *= fractions.z;
    g_ViewParams.m_SkyViewPos.Init(g_pSceneDesc->m_SkyDef.m_ViewMin.x + skyRange.x, g_pSceneDesc->m_SkyDef.m_ViewMin.y + skyRange.y, g_pSceneDesc->m_SkyDef.m_ViewMin.z + skyRange.z);
	}



void r_SetupPerspectiveMatrix(DMatrix *pMatrix, float nearZ, float farZ);
void r_SetupFastProjection(ViewParams_t *pParams);


int r_IsPortalVisible(UserPortal_t *pPortal)
{
	DVector aCorners[8];
	DPlane *pPlane;
	int i, j, bVisible;

	aCorners[0].x = pPortal->m_Center.x + pPortal->m_Dims.x; aCorners[0].y = pPortal->m_Center.y + pPortal->m_Dims.y; aCorners[0].z = pPortal->m_Center.z + pPortal->m_Dims.z;
	aCorners[1].x = pPortal->m_Center.x + pPortal->m_Dims.x; aCorners[1].y = pPortal->m_Center.y - pPortal->m_Dims.y; aCorners[1].z = pPortal->m_Center.z + pPortal->m_Dims.z;
	aCorners[2].x = pPortal->m_Center.x - pPortal->m_Dims.x; aCorners[2].y = pPortal->m_Center.y + pPortal->m_Dims.y; aCorners[2].z = pPortal->m_Center.z + pPortal->m_Dims.z;
	aCorners[3].x = pPortal->m_Center.x - pPortal->m_Dims.x; aCorners[3].y = pPortal->m_Center.y - pPortal->m_Dims.y; aCorners[3].z = pPortal->m_Center.z + pPortal->m_Dims.z;
	aCorners[4].x = pPortal->m_Center.x + pPortal->m_Dims.x; aCorners[4].y = pPortal->m_Center.y + pPortal->m_Dims.y; aCorners[4].z = pPortal->m_Center.z - pPortal->m_Dims.z;
	aCorners[5].x = pPortal->m_Center.x + pPortal->m_Dims.x; aCorners[5].y = pPortal->m_Center.y - pPortal->m_Dims.y; aCorners[5].z = pPortal->m_Center.z - pPortal->m_Dims.z;
	aCorners[6].x = pPortal->m_Center.x - pPortal->m_Dims.x; aCorners[6].y = pPortal->m_Center.y + pPortal->m_Dims.y; aCorners[6].z = pPortal->m_Center.z - pPortal->m_Dims.z;
	aCorners[7].x = pPortal->m_Center.x - pPortal->m_Dims.x; aCorners[7].y = pPortal->m_Center.y - pPortal->m_Dims.y; aCorners[7].z = pPortal->m_Center.z - pPortal->m_Dims.z;

	for(i=0; i < NUM_CLIPPLANES; i++)
	{
		pPlane = &g_ViewParams.m_ClipPlanes[i];
		bVisible = 0;
		for(j=0; j < 8; j++)
		{
			if(VEC_DOT(pPlane->m_Normal, aCorners[j]) - pPlane->m_Dist > 0.0f)
			{
				bVisible = 1;
				break;
			}
		}
		if(!bVisible)
			return 0;
	}

	return 1;
}

void r_SetupFastProjection(ViewParams_t *pParams)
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
	LitPoly_t *pCur, *pNext;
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

int r_InitFrustrum2(ViewParams_t *pParams, ViewBoxDef_t *pViewBox,
	float screenMinX, float screenMinY, float screenMaxX, float screenMaxY,
	DVector *pPos, DRotation *pRot, DVector *pScale);


// Keep this definition order for the deferred Intel inline functions.
// OURS: r_InitFrustrum. Blood II D3D 0x158b0, software 0x3dc0; SDK D3D 0x16dd0, software 0x3d60.
int r_InitFrustrum(ViewParams_t *pParams, float sx, float sy, float sz,
    float xFov, float yFov, float nearZ, float farZ,
    float minX, float minY, float maxX, float maxY, DVector *pPos, DRotation *pRot)
{
    ViewBoxDef_t box;
    // The legacy scale arguments are ignored.
    DVector scale(1.0f, 1.0f, 1.0f);
    // Keep the half-angles as floats for the SDK build to match.
    float ax = MATH_HALFPI - xFov * 0.5f;
    float ay = MATH_HALFPI - yFov * 0.5f;
    box.m_NearZ = nearZ;
    box.m_FarZ = farZ;
    box.m_WindowSize[0] = 1.0f / (float)(sin(ax) / cos(ax));
    box.m_WindowSize[1] = 1.0f / (float)(sin(ay) / cos(ay));
    box.m_COP.Init(0.0f, 0.0f, 1.0f);
    r_InitFrustrum2(pParams, &box, minX, minY, maxX, maxY, pPos, pRot, &scale);
    return 1;
}

// Inlined from the released LithTech quat_ConvertToMatrix routine.
// OURS: original linkage unknown.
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


// Blood II D3D 0x13e00, software 0x2340. Based on Jupiter d3d_InitFrustum2.
// This function was built without optimization.
#pragma optimize("", off)
int r_InitFrustrum2(ViewParams_t *pParams, ViewBoxDef_t *pViewBox,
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

	VEC_SET(pParams->m_CSClipPlanes[CPLANE_NEAR_INDEX].m_Normal, 0.0f, 0.0f, 1.0f);		// Near Z
	pParams->m_CSClipPlanes[CPLANE_NEAR_INDEX].m_Dist = 1.0f;

	VEC_SET(pParams->m_CSClipPlanes[CPLANE_FAR_INDEX].m_Normal, 0.0f, 0.0f, -1.0f);		// Far Z
	pParams->m_CSClipPlanes[CPLANE_FAR_INDEX].m_Dist = -pParams->m_FarZ;

	VEC_SET(pParams->m_CSClipPlanes[CPLANE_LEFT_INDEX].m_Normal, normalZ,  0.0f, -leftX);	// Left
	VEC_SET(pParams->m_CSClipPlanes[CPLANE_RIGHT_INDEX].m_Normal, -normalZ, 0.0f, rightX);	// Right
	VEC_SET(pParams->m_CSClipPlanes[CPLANE_TOP_INDEX].m_Normal, 0.0f,  -normalZ, topY);	// Top
	VEC_SET(pParams->m_CSClipPlanes[CPLANE_BOTTOM_INDEX].m_Normal, 0.0f,  normalZ, -bottomY);	// Bottom

	VEC_NORM(pParams->m_CSClipPlanes[CPLANE_LEFT_INDEX].m_Normal);
	VEC_NORM(pParams->m_CSClipPlanes[CPLANE_TOP_INDEX].m_Normal);
	VEC_NORM(pParams->m_CSClipPlanes[CPLANE_RIGHT_INDEX].m_Normal);
	VEC_NORM(pParams->m_CSClipPlanes[CPLANE_BOTTOM_INDEX].m_Normal);

	pParams->m_CSClipPlanes[CPLANE_TOP_INDEX].m_Dist = pParams->m_CSClipPlanes[CPLANE_BOTTOM_INDEX].m_Dist = 0.0f;
	pParams->m_CSClipPlanes[CPLANE_LEFT_INDEX].m_Dist = pParams->m_CSClipPlanes[CPLANE_RIGHT_INDEX].m_Dist = 0.0f;

	// Now setup the world space clipping planes.
	MAT_COPY(mBackTransform, pParams->m_mInvView);
	MatTranspose3x3(&mBackTransform);
	for(i=0; i < NUM_CLIPPLANES; i++)
	{
		if(i != CPLANE_NEAR_INDEX && i != CPLANE_FAR_INDEX)
		{
			MatVMul_3x3(&pParams->m_ClipPlanes[i].m_Normal, &mBackTransform, &pParams->m_CSClipPlanes[i].m_Normal);
			pParams->m_ClipPlanes[i].m_Dist = VEC_DOT(pParams->m_ClipPlanes[i].m_Normal, *pPos);
		}
	}

	// The Z planes need to be handled a little differently.
	VEC_SET(forwardVec, mRotation.m[2][0], mRotation.m[2][1], mRotation.m[2][2]);

	VEC_MULSCALAR(zPlanePos, forwardVec, pViewBox->m_NearZ);
	VEC_ADD(zPlanePos, zPlanePos, *pPos);

	MatVMul_3x3(&pParams->m_ClipPlanes[CPLANE_NEAR_INDEX].m_Normal, &mBackTransform, &pParams->m_CSClipPlanes[CPLANE_NEAR_INDEX].m_Normal);
	pParams->m_ClipPlanes[CPLANE_NEAR_INDEX].m_Dist = VEC_DOT(pParams->m_ClipPlanes[CPLANE_NEAR_INDEX].m_Normal, zPlanePos);

	VEC_MULSCALAR(zPlanePos, forwardVec, pParams->m_FarZ);
	VEC_ADD(zPlanePos, zPlanePos, *pPos);

	MatVMul_3x3(&pParams->m_ClipPlanes[CPLANE_FAR_INDEX].m_Normal, &mBackTransform, &pParams->m_CSClipPlanes[CPLANE_FAR_INDEX].m_Normal);
	pParams->m_ClipPlanes[CPLANE_FAR_INDEX].m_Dist = VEC_DOT(pParams->m_ClipPlanes[CPLANE_FAR_INDEX].m_Normal, zPlanePos);

	// The really-close set (PV weapons) moves the near plane to 0.01.
	memcpy(pParams->m_ReallyCloseClipPlanes, pParams->m_ClipPlanes, sizeof(pParams->m_ClipPlanes));
	VEC_MULSCALAR(zPlanePos, forwardVec, 0.01f);
	VEC_ADD(zPlanePos, zPlanePos, *pPos);
	pParams->m_ReallyCloseClipPlanes[CPLANE_NEAR_INDEX].m_Dist = VEC_DOT(pParams->m_ClipPlanes[CPLANE_NEAR_INDEX].m_Normal, zPlanePos);

	r_SetupSkyStuff();
	return 1;
}
#pragma optimize("", on)

#include "d3d_render_context.h"

// Taken verbatim from Jupiter's common_draw.h.
inline void d3d_SetFPState()
{
	short control;

	_asm {	
		fstcw	control		 // Get FPU control word
		and	control, 0xfcff  // PC field = 00 for single precision	
		fldcw   control	
	}
}


int r_InitFrustrum(ViewParams_t *, float, float, float, float, float, float, float,
    float, float, float, float, DVector *, DRotation *);

static void r_ResetWorldFrameCode(WorldBsp_t *pWorld)
{
    uint32 i;
    for (i = 0; i < pWorld->m_nLeafs; ++i)
        pWorld->m_Leafs[i].m_FrameCode = 0;

    for (i = 0; i < pWorld->m_nFastNodes; ++i)
    {
        DLink *pSentinel = &pWorld->m_FastNodes[i].m_Objects;
        DLink *pLink = pSentinel->m_pNext;
        while (pLink != pSentinel)
        {
            ((DObject *)pLink->m_pData)->m_WTFrameCode = 0;
            pLink = pLink->m_pNext;
        }
    }

    for (i = 0; i < pWorld->m_nPoints; ++i)
        pWorld->m_Points[i].m_FrameCode = 0;
    for (i = 0; i < pWorld->m_nPolies; ++i)
        pWorld->m_Polies[i]->m_FrameCode = 0;
// The leaf loop runs again after the polygon loop.
    for (i = 0; i < pWorld->m_nLeafs; ++i)
        pWorld->m_Leafs[i].m_FrameCode = 0;
}

#include "lt1_fog_lookup.h"

#ifdef D3D_SDK242
// OURS: r_FramePosition. The SDK routine at 0x364f0 returns a constant.
extern int r_FramePosition(DVector *position);
#endif

// Blood II D3D 0x135c0, software 0x1a40. CoolFog samples the fog table at the camera.
// OURS: names for the fog table fields and globals.
int r_InitFrame(SceneDesc_t *pSceneDesc, TLVertex *pClipScratch)
{
    static BOOL bDoIt = TRUE; // Shogo Linux tests it with the CoolFog variable. The compiler removes the test here.
#ifndef RENDERER_D3D
    SceneDesc_t *pDesc = pSceneDesc;
#endif
    RenderContext_t *pContext;
    uint32 i;

    d3d_SetFPState();
    r_ReadConsoleVariables();

    ++g_nFramesDrawn;
    g_pClipVerts = pClipScratch;
#ifdef RENDERER_D3D
    // OURS. The D3D build needs this declaration here to match.
    SceneDesc_t *pDesc = pSceneDesc;
#endif
    g_pSceneDesc = pDesc;
    g_pPanningSkyInfo = g_pStruct->m_GlobalPans;

    pContext = pDesc->m_hRenderContext;
    if (pDesc->m_DrawMode == DRAWMODE_NORMAL)
    {
        if (!pContext)
            return 0;

        g_pMainWorld = pContext->m_pMainWorld;
        g_pWorldBsp = g_pMainWorld->m_pWorldBsp;
        g_pContext = pContext;
        // The original unsigned comparison never rejects the root node.
        if ((uint32)g_pWorldBsp->m_RootNode < 0)
            return 0;

        g_CurFrameCode = pContext->m_CurFrameCode;
        if (pContext->m_CurFrameCode == 0xffff)
        {
            pContext->m_CurFrameCode = 1;
            r_ResetWorldFrameCode(g_pMainWorld->m_pWorldBsp);
            for (i = 0; i < g_pMainWorld->m_nWorldModels; i++)
                r_ResetWorldFrameCode(g_pMainWorld->m_WorldModels[i]->m_pWorldBsp);
        }
        ++pContext->m_CurFrameCode;
#ifdef D3D_SDK242
        if (pContext->m_PositionPending)
        {
            r_FramePosition(&pDesc->m_Pos);
            pContext->m_PositionPending = 0;
        }
#endif
    }
    else
    {
        g_pContext = 0;
        g_pMainWorld = 0;
        g_pWorldBsp = 0;
    }

    g_CurObjectFrameCode = pDesc->m_FrameCode;

    // Increase the fog adjustment as the camera moves into lower-valued cells.
    if (g_CV_CoolFog && bDoIt)
    {
        g_CoolFogExtra = (uint8)((255 - w_DoFogLookup(
            &g_pMainWorld->m_FogTable, &pDesc->m_Pos)) / 4);
    }

    g_ClipMask = ALL_CLIP_FLAGS;

    VEC_COPY(g_GlobalLightColor, pDesc->m_GlobalLightColor);
    VEC_COPY(g_GlobalLightDir, pDesc->m_GlobalLightDir);
    VEC_COPY(g_GlobalLightScale, pDesc->m_GlobalLightScale);
    VEC_MULSCALAR(g_GlobalLightScale255, g_GlobalLightScale, 255.0f);
    VEC_MULSCALAR(g_GlobalLightScaleOver255, g_GlobalLightScale, (1.0f / 255.0f));
    g_GlobalLightScaleColor.r = (uint8)RoundFloatToInt(g_GlobalLightScale255.x);
    g_GlobalLightScaleColor.g = (uint8)RoundFloatToInt(g_GlobalLightScale.y * 255.0f);
    g_GlobalLightScaleColor.b = (uint8)RoundFloatToInt(g_GlobalLightScale.z * 255.0f);
    g_GlobalLightScaleColor.a = 0xff;
    g_GlobalAlpha = 0xff;

    g_nWorldPoliesProcessed = 0;
    g_nWorldPoliesDrawn = 0;
    g_nParticlesDrawn = 0;
    g_nModelTrisDrawn = 0;
    g_nObjectsDrawn = 0;
    g_nLightTests = 0;
    g_nClipTests = 0;
    g_nLightRejections = 0;
    g_nSkyPortals = 0;
    g_nSkyPolies = 0;
    g_nVisibleLights = 0;
    g_nHardwareTriangles = 0;
    g_nTextureUploads = 0;
    g_nTextureChanges = 0;
    g_TriAreaDrawn = 0.0f;
    g_nLightTextureUploads = 0;
    g_nTextureUploadSaves = 0;

    // LockPVS suppresses the per-frame BSP lookup; otherwise the current camera path is queried.
    if (g_pWorldBsp)
    {
    if (!g_CV_LockPVS)
    {
        Node_t *pNode = g_pWorldBsp->m_RootNode;
        Leaf_t *pLeaf = 0;

        for (;;)
        {
            if (pNode->m_Flags & 3)
                break;
            if (pNode->m_pLeaf)
                pLeaf = pNode->m_pLeaf;
            pNode = pNode->m_Sides[pNode->m_pPlane->m_Normal.Dot(pDesc->m_Pos) - pNode->m_pPlane->m_Dist >= -0.0001f];
        }
        g_pViewerLeaf = pLeaf;
    }
    }
    else
    {
        g_pViewerLeaf = 0;
    }

    return r_InitFrustrum(&g_ViewParams,
        1.0f, 1.0f, 1.0f,
        pDesc->m_xFov, pDesc->m_yFov, 7.0f, pDesc->m_FarZ,
        (float)pDesc->m_Rect.left, (float)pDesc->m_Rect.top,
        (float)pDesc->m_Rect.right - 0.1f, (float)pDesc->m_Rect.bottom - 0.1f,
        &pDesc->m_Pos, &pDesc->m_Rotation);
}

void r_InitLitPolyList()
{
	g_LitPolyHead = 0;
	}

void r_DrawCommonInit() // d3d.ren 2.1 RVA 0x13560.
{
	sb_Init2(&g_LightLinkBank, sizeof(LightLink), 64, 64);
	sb_Init2(&g_LitPolyBank, sizeof(LitPoly_t), 64, 64);
	sb_Init2(&g_DLinkBank, sizeof(DLink), 512, 2048);
}



