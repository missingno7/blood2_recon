// Phase 10: r_ReallyDrawFlatPoly is an ordinary binary-guided reconstruction using
// the existing Jupiter polyclip.h body and released matrix_ops.h. Its body remains
// UNPROVEN in both images. r_DrawFlatPolies is exact in both D3D images with this
// whole-TU context. New layout/helper/plane labels are OURS; original names unknown.
// SDK uses six external clippers and inline transforms; B2 expands clipping locally
// and calls the separately verified camera transform. Unused vertex fields remain
// untouched, as in the oracle. No SDK software counterpart is asserted here.
// Blood II reconstruction -- LT1 Direct3D renderer, draw unit (partial): the world-poly routing set-up of a draw pass,
// the flat-poly queue flush, the light-add (screen flash) poly, the Clear slot, the start / end of a world draw pass,
// the transform-state set-up of a scene (identity world, view and projection matrices converted to D3DMATRIX), the
// RenderScene slot and the poly-queue pools. d3d.ren 2.1 0x19110-0x1a432 (ICL 3.0 -O2 -Qip; -Qip register entries
// 0x196e4, 0x19764, 0x197d8); LithTech SDK 24.2a 0x18f70, 0x190f0, 0x191c0 (ICL 2.4: Clear, ConvertMatrix,
// SetD3DTransformStates).
// OURS from the binary (BINARY_DECOMPILED), except the matrix conversion, which uses the AVP2-Reconstructed d3d_draw.cpp
// form (a by-value inline helper: the binaries read the whole source matrix before writing the transpose) -- hence this
// seeded unit (renderer_avp2). Names: the Shogo Linux glx.ren symbols of the same functions (r_SetPolyFunctions,
// r_DrawLightAddPoly, r_StartDrawWorld, r_EndDrawWorld, r_UpdateCloudMapIntensity; the data names g_GouraudFn ...
// g_SideAccept, g_LightScaleMaps, g_PrevLightScale; SIBLING_SYMBOL: the GL port of this unit has the same strings,
// call sequence and globals) where they exist, otherwise ours; symbols other units already bind keep those units' names.
// Jupiter's d3d_SetD3DTransformStates is the same scene set-up (from ViewParams there).
#include "r_slots.h"
#include <math.h>
#include "counter.h"		// the engine's counter.h (recon/engine/DE/win): Counter
#define ASSERT(exp)		// release build
#include "struct_bank.h"	// released StdLith header (Misc): sb_Free

// (ours: the device is re-read for every call, as in the binary; the d3d_init.cpp macros)
#define SETRS(state, value)				g_pD3DDevice->SetRenderState(state, value)

// A D3D colour as the draw code builds it (bit fields; ours).
struct TLColor
{
	uint32		b:8, g:8, r:8, a:8;
};

struct TLRGB { uint8 b, g, r, a; };
class TLVertex
{
public:
			static void ClipExtra(TLVertex *pPrev, TLVertex *pCur, TLVertex *pOut, float t)
			{
				pOut->tu = pPrev->tu + t * (pCur->tu - pPrev->tu);
				pOut->tv = pPrev->tv + t * (pCur->tv - pPrev->tv);
				pOut->color.r = (uint8)RoundFloatToInt(pPrev->color.r + t * ((int)pCur->color.r - (int)pPrev->color.r));
				pOut->color.g = (uint8)RoundFloatToInt(pPrev->color.g + t * ((int)pCur->color.g - (int)pPrev->color.g));
				pOut->color.b = (uint8)RoundFloatToInt(pPrev->color.b + t * ((int)pCur->color.b - (int)pPrev->color.b));
				pOut->color.a = (uint8)RoundFloatToInt(pPrev->color.a + t * ((int)pCur->color.a - (int)pPrev->color.a));
			}
	DVector		m_Vec;
	float		rhw;
	union { TLColor color; TLRGB rgb; };
	uint32		specular;
	float		tu, tv;
};

struct LTObject
{
	uint8		m_Unknown00[0x6e];
	char		m_ObjectType;			// +0x6e OT_*
};

struct ObjectHandler		// (drawobjects.cpp)
{
	void		(*m_ModuleInit)();
	void		(*m_ModuleTerm)();
	int			m_bModuleInitted;
	void		(*m_PreFrameFn)();
	void		(*m_ProcessObjectFn)(LTObject *pObject);
};

#define NUM_OBJECTTYPES		10

// The engine's scene description (240 bytes; docs/seed_pass/renderer.md A05; names ours).
struct LMSceneDesc
{
	int m_DrawMode; // +0x00
	uint32 *m_pTicks_RenderObjects; // +0x04
	uint8 m_Unknown08[0x60];
	float m_FrameTime; // +0x68
	uint8 m_Unknown6c[0x74];
	LTObject **m_pObjectList; // +0xe0
	int m_ObjectListSize; // +0xe4
};

struct SceneDesc
{
	int			m_DrawMode;					// +0x00 DRAWMODE_*
	uint32		*m_pTicks_RenderObjects;	// +0x04 profiling counters of the engine
	uint32		*m_pTicks_Unknown[5];		// +0x08
	float		m_Unknown1c[6];				// +0x1c
	RenderContext	*m_pRenderContext;		// +0x34
	DVector		m_GlobalLightColor;			// +0x38
	DVector		m_GlobalLightDir;			// +0x44
	DVector		m_GlobalLightScale;			// +0x50
	DVector		m_GlobalLightAdd;			// +0x5c the screen flash colour
	float		m_FrameTime;				// +0x68
	uint32		m_FrameTicks;				// +0x6c
	float		m_Unknown70[12];			// +0x70
	LTObject	**m_pSkyObjects;			// +0xa0
	int			m_nSkyObjects;				// +0xa4
	LTRect		m_Rect;						// +0xa8
	float		m_xFov, m_yFov;				// +0xb8
	float		m_FarZ;						// +0xc0
	DVector		m_Pos;						// +0xc4
	DRotation	m_Rotation;					// +0xd0
	LTObject	**m_pObjectList;			// +0xe0
	int			m_ObjectListSize;			// +0xe4
	void		*m_ModelHookFn;				// +0xe8
	void		*m_ModelHookUser;			// +0xec
};

#define DRAWMODE_NORMAL		1
#define DRAWMODE_OBJECTLIST	2

// The view state of the frame (d3d.ren 0x1005255c, filled by r_InitFrame; layout from the binary; names ours).
struct ViewParams
{
	uint32		m_Unknown00[7];
	LTRect		m_Rect;					// +0x1c the screen rectangle
};

// A queued flat world poly (StructBank g_ObjectQueueBank, 0x18 bytes; names ours).
struct WorldPoly;
struct PolyQ
{
	WorldPoly	*m_pPoly;				// +0x00
	uint32		m_Unknown04[3];
	uint32		m_ClipMask;				// +0x10
	PolyQ		*m_pNext;				// +0x14
};

struct TextureData;
struct DEPalette
{
	uint8		m_Unknown00[0x18];
	uint8		m_Colors[256][4];		// +0x18 (unused, r, g, b)
};

struct TextureMipData { uint32 m_Width, m_Height, m_Pitch; uint8 *m_Data, *m_AlphaData; };
struct TextureData
{
	uint8			m_Unknown00[0x38];
	DEPalette		*m_pPalette;		// +0x38
	uint8			m_Unknown3c[0xc];
	TextureMipData	m_Mips[4];			// +0x48
};

// The panning sky (cloud map) of the world (names ours).
struct PanningSkyInfo
{
	SharedTexture	*m_pCloudMap;		// +0x00
};

struct WorldBsp
{
	uint8		m_Unknown00[0x118];
	void		*m_pLightmapData;		// +0x118 (ours: lightmaps present)
};

#define WORLDDRAW_NORMAL	0
#define WORLDDRAW_BACKSIDE	1			// (ours: the mode in which both poly sides are accepted)

typedef void (*PolyFn)(WorldPoly *pPoly);

extern DMatrix g_ViewMat;			// 0x10052678 (ours: the camera transform)
extern DMatrix g_ProjMat;			// 0x10052638 (ours: the projection)
extern LPDIRECT3DVIEWPORT3 g_pD3DViewport;	// 0x10053228 (d3d_init.cpp)
extern int g_nRendersSinceClear;	// 0x10052cd8 (glx.ren name: RenderScene counts the scenes since the last Clear)

extern LPDIRECTDRAWSURFACE4	g_pZBuffer;	// 0x10052af8 (d3d_init)
extern ViewParams		g_ViewParams;			// 0x1005255c
extern LMSceneDesc	*g_pSceneDesc;			// 0x10052a68 (set by r_InitFrame)
extern WorldBsp			*g_pWorldBsp;			// 0x10052a64
extern PanningSkyInfo	*g_pPanningSkyInfo;		// 0x10052a70
extern ObjectHandler	g_ObjectHandlers[NUM_OBJECTTYPES];	// 0x1004e9a0 (drawobjects.cpp)
extern int				g_NormalTextureStage;	// 0x1005307c (d3d_init)
struct RTexture;
extern RTexture			*g_pBoundTextures[2];	// 0x10053560 (d3d_texture)
extern int				g_bOnePassLightmapping;	// 0x1005321c (d3d_init; glx.ren: g_bSinglePassLM)
extern int				g_bAlphaBlend;			// 0x10053220 (d3d_init; glx.ren: g_bGouraudFullbriteCapable)
extern int				g_bAdditiveBlend;		// 0x10053218 (d3d_init; glx.ren: g_bLightAddPolyCapable)
extern int				g_bLightmapping;		// 0x10053224 (d3d_init; glx.ren: g_bLightmapCapable)
extern int				g_bZBufferEnable;		// 0x10053234 (d3d_init)
extern int				g_FogEnableVar;			// 0x1004e188 (common_stuff; glx.ren: g_CV_LightMap)
extern StructBank		g_ObjectQueueBank;		// 0x10053018 (glx.ren: g_PolyQBank)
extern TLVertex			*g_pTLVertexBuffer;		// 0x10053058 (glx.ren: g_VertexQ)
extern float			g_WarbleStart;			// 0x10052428 (drawmodel.cpp; glx.ren: g_ModelWarbleOffset)
extern float			g_WarbleScale;			// 0x10052424 (drawmodel.cpp; glx.ren: g_ModelWarbleBetween)

// Console variables (common_stuff's table; names: glx.ren)
extern int		g_CV_LightAddPoly;			// 0x1004e120
extern int		g_CV_DrawEnable;			// 0x1004e150
extern int		g_CV_DrawFlat;				// 0x10052b60
extern int		g_CV_ShowPolyCounts;		// 0x10052b64
extern int		g_CV_Wireframe;				// 0x10052b78
extern int		g_CV_ShowTextureCounts;		// 0x10052b80
extern int		g_CV_ShowSplits;			// 0x10052b8c; name inferred from AVP2 sibling behavior
extern int		g_CV_ShowFillInfo;			// 0x10052b94
extern int		g_CV_FogEnable;				// 0x10052bd8
extern float	g_CV_EnvScale;				// 0x10052c3c
extern float	g_CV_EnvPanSpeed;			// 0x1004e100
extern float	g_CV_WarbleScale;			// 0x10052c50
extern float	g_CV_WarbleSpeed;			// 0x10052c54
extern float	g_CV_LightSaturate;			// 0x10052c68

// Frame statistics (names: glx.ren)
extern int		g_nTextureChanges;			// 0x10052934
extern int		g_nTextureUploads;			// 0x10052930
extern int		g_nWorldPoliesProcessed;	// 0x10052a0c
extern int		g_nWorldPoliesDrawn;		// 0x10052a10
extern int		g_nLightTests;				// 0x100529fc
extern int		g_nLitPolies;				// 0x10052ac8
extern int		g_nLightmapUploads;			// 0x100529dc (d3d_texture)
extern int		g_nModelTrisDrawn;			// 0x10052a04
extern int		g_nParticlesDrawn;			// 0x10052a00
extern int		g_nClipTests;				// 0x100529f8 (d3d_clip.cpp)
extern int		g_nVisibleLeaves;			// 0x100529f4
extern int		g_nSkyPortals;				// 0x100529f0
extern int		g_nSkyPolies;				// 0x100529ec
extern uint32	g_nNumObjectDynamicLights;	// 0x10052938 (drawmodel.cpp; glx.ren: g_nVisibleLights)
extern int		g_nLightRejections;			// 0x1005292c
extern int		g_nLightmapUploadFailures;	// 0x100529e0 (d3d_texture; glx.ren: g_nTextureUploadSaves)
extern int		g_nHardwareTriangles;		// 0x100529e8
extern float	g_TriAreaDrawn;				// 0x100529e4

extern float	g_EnvUScale, g_EnvVScale;	// 0x10052530, 0x1005252c
extern float	g_EnvUAdd, g_EnvVAdd;		// 0x10052538, 0x10052534
extern DVector	g_GlobalLightScale;			// 0x10052a34 (set by r_InitFrame)

// The poly routing of the world draw (who draws / queues each kind of world poly).
PolyFn		g_GouraudFn;					// 0x10052cdc
PolyFn		g_FlatFn;						// 0x10052ce0
PolyFn		g_LightmapFn;					// 0x10052ce4
PolyFn		g_PanningSkyFn;					// 0x10052ce8
int			g_SideAccept[2];				// 0x10052cd0 which poly sides the BSP walk accepts
int			g_bGouraudFullbrites;			// 0x10052cec
uint8		g_LightScaleMaps[3][256];		// 0x10052cf0 the global light scale as byte lookup tables (r, g, b)
PolyQ		*g_FlatQHead;					// 0x10052ff0
PolyQ		*g_GouraudQHead;				// 0x10052ff4
PolyQ		*g_LMQHead;						// 0x10052ff8
StructBank	g_TextureQBank;					// 0x10052ffc
StructBank	g_SkyClipperBank;				// 0x10053034
int			g_VertexQCount;					// 0x10053054
DVector		g_PrevLightScale(5.0f, 5.0f, 5.0f);	// 0x1005305c the light scale the tables were built for
int			g_bLightSaturateInitted;		// 0x10052c60
float		g_CV_OldLightSaturate;			// 0x10052c64
int			g_bWarbleScaleInitted;			// 0x10052b50
float		g_CurrentWarbleScale;			// 0x10052b4c
uint32		g_CloudMapSize[2];				// 0x10052cac
uint32		g_CloudMapMask[2];				// 0x10052ca4
uint32		g_ClipMask;						// 0x10052554 (the clip planes of the poly being drawn)
SharedTexture	*g_pLastCloudMap;				// 0x10052ca0 the cloud map g_pCloudMapIntensity was made from
uint8		*g_pCloudMapIntensity;			// 0x10052cb4 its grey levels (CloudMapSize[0] x [1] bytes)

void	r_QueueGouraudPoly(WorldPoly *pPoly);		// 0x10022a20
void	r_QueueFlatPoly(WorldPoly *pPoly);			// 0x100169e0
void	r_QueuePanningSkyPoly(WorldPoly *pPoly);	// 0x1000ab60
void	r_DrawLMDualPass(WorldPoly *pPoly);			// 0x1000cb80
void	r_QueueLMSinglePass(WorldPoly *pPoly);		// 0x1003dfe0
void	r_CalcFillInfo(WorldPoly *pPoly);			// 0x10016a40
struct SPolyVertex
{
	DVector *m_pPos; // OURS: target dereferences record +0 before reading xyz.
	uint32 m_Unknown04[5];
};

struct WorldPoly
{
	uint32 m_Unknown00[16];
	WORD m_nVertices;
	WORD m_nExtraVertices;
	SPolyVertex m_Vertices[1];
};

extern int g_CV_FixTJunc;
extern float g_NearZ, g_FarZ;
extern TLVertex *g_pClipVerts;
extern int g_nClipTests;
extern void d3d_GetPolyVertices(WorldPoly *, SPolyVertex **, int *);
extern void ProjectVertexToScreen(TLVertex *, ViewParams *);
// OURS: name for the separate B2 vertex-transform helper at 0x3b010.
extern void r_TransformFlatClipVertex(TLVertex *, ViewParams *);
#ifdef D3D_SDK242
extern int ClipNear(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipLeft(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipTop(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipRight(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipBottom(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipFar(TLVertex *, TLVertex *&, int &, TLVertex *&);
#endif
extern void d3d_DisableTexture();

struct FlatNearPlane { enum { index=0 }; };
struct FlatLeftPlane { enum { index=1 }; };
struct FlatTopPlane { enum { index=2 }; };
struct FlatRightPlane { enum { index=3 }; };
struct FlatBottomPlane { enum { index=4 }; };
struct FlatFarPlane { enum { index=5 }; };

// Inside tests (point in camera space; the frustum planes are x = +-z, y = +-z).
#define NEARTEST(v)		(!((v).z < g_NearZ))
#define FARTEST(v)		(!((v).z > g_FarZ))
#define LEFTTEST(v)		(!(-(v).z >= (v).x))
#define TOPTEST(v)		(!((v).y >= (v).z))
#define RIGHTTEST(v)	(!((v).x >= (v).z))
#define BOTTOMTEST(v)	(!(-(v).z >= (v).y))

// Intersections: t along pt1 -> pt2, written into the output vertex's position.
#define DONEARCLIP(pt1, pt2) \
	{ \
		DVector &vOut = pOut->m_Vec; \
		t = (g_NearZ - pt1.z) / (pt2.z - pt1.z); \
		vOut.x = pt1.x + t * (pt2.x - pt1.x); \
		vOut.y = pt1.y + t * (pt2.y - pt1.y); \
		vOut.z = g_NearZ; \
	}

#define DOFARCLIP(pt1, pt2) \
	{ \
		DVector &vOut = pOut->m_Vec; \
		t = (g_FarZ - pt1.z) / (pt2.z - pt1.z); \
		vOut.x = pt1.x + t * (pt2.x - pt1.x); \
		vOut.y = pt1.y + t * (pt2.y - pt1.y); \
		vOut.z = g_FarZ; \
	}

#define DOLEFTCLIP(pt1, pt2) \
	{ \
		DVector &vOut = pOut->m_Vec; \
		float z; \
		t = -(pt1.x + pt1.z) / ((pt2.x - pt1.x) + pt2.z - pt1.z); \
		vOut.y = pt1.y + t * (pt2.y - pt1.y); \
		z = pt1.z + t * (pt2.z - pt1.z); \
		vOut.z = z; \
		vOut.x = -z; \
	}

#define DOTOPCLIP(pt1, pt2) \
	{ \
		DVector &vOut = pOut->m_Vec; \
		float z; \
		t = -(pt1.y - pt1.z) / ((pt2.y - pt1.y) - pt2.z + pt1.z); \
		vOut.x = pt1.x + t * (pt2.x - pt1.x); \
		z = pt1.z + t * (pt2.z - pt1.z); \
		vOut.z = z; \
		vOut.y = z; \
	}

#define DORIGHTCLIP(pt1, pt2) \
	{ \
		DVector &vOut = pOut->m_Vec; \
		float z; \
		t = -(pt1.x - pt1.z) / ((pt2.x - pt1.x) - pt2.z + pt1.z); \
		vOut.y = pt1.y + t * (pt2.y - pt1.y); \
		z = pt1.z + t * (pt2.z - pt1.z); \
		vOut.z = z; \
		vOut.x = z; \
	}

#define DOBOTTOMCLIP(pt1, pt2) \
	{ \
		DVector &vOut = pOut->m_Vec; \
		float z; \
		t = -(pt1.y + pt1.z) / ((pt2.y - pt1.y) + pt2.z - pt1.z); \
		vOut.x = pt1.x + t * (pt2.x - pt1.x); \
		z = pt1.z + t * (pt2.z - pt1.z); \
		vOut.z = z; \
		vOut.y = -z; \
	}

template <class Plane>
inline int r_ClipFlatPlane(Plane, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut)
{
    ++g_nClipTests;
    #define T TLVertex
    #define CLIPTEST(v) (Plane::index==0 ? NEARTEST(v) : Plane::index==1 ? LEFTTEST(v) : Plane::index==2 ? TOPTEST(v) : Plane::index==3 ? RIGHTTEST(v) : Plane::index==4 ? BOTTOMTEST(v) : FARTEST(v))
    #define DOCLIP(pt1,pt2) { switch(Plane::index) { case 0: DONEARCLIP(pt1,pt2) break; case 1: DOLEFTCLIP(pt1,pt2) break; case 2: DOTOPCLIP(pt1,pt2) break; case 3: DORIGHTCLIP(pt1,pt2) break; case 4: DOBOTTOMCLIP(pt1,pt2) break; default: DOFARCLIP(pt1,pt2) break; } }
    #include "polyclip.h"
    #undef DOCLIP
    #undef CLIPTEST
    #undef T
    return 1;
}

void r_ReallyDrawFlatPoly(WorldPoly *pPoly)
{
    SPolyVertex *pSource;
    int nSource, nRemaining;
    TLVertex vertices[40];
    TLVertex *pVerts=vertices;
    TLVertex *pOut=g_pClipVerts;
    TLVertex *pCur=vertices;
    TLVertex *pUnusedNear, *pUnusedLeft, *pUnusedTop, *pUnusedRight, *pUnusedBottom, *pUnusedFar;
    uint32 color=g_CV_ShowSplits ? (uint32)pPoly : pPoly->m_Unknown00[4];
#ifdef D3D_SDK242
    if(g_CV_FixTJunc)
    {
        pSource=pPoly->m_Vertices+pPoly->m_nVertices;
        nSource=pPoly->m_nExtraVertices;
    }
    else
    {
        pSource=pPoly->m_Vertices;
        nSource=pPoly->m_nVertices;
    }
#else
    d3d_DisableTexture();
    d3d_GetPolyVertices(pPoly, &pSource, &nSource);
#endif
    nRemaining=nSource;
    while(nRemaining>0)
    {
        --nRemaining;
        pCur->m_Vec=*pSource->m_pPos;
        *(uint32 *)&pCur->color=color;
        ++pCur;
        ++pSource;
    }
    g_nHardwareTriangles += nSource-2;
    if(g_ClipMask)
    {
        pCur=pVerts;
        nRemaining=nSource;
        if(nRemaining) do
        {
#ifdef D3D_SDK242
            MatVMul_InPlace((DMatrix *)((uint8 *)&g_ViewParams+0x11c), &pCur->m_Vec);
#else
            r_TransformFlatClipVertex(pCur, &g_ViewParams);
#endif
            ++pCur;
        } while(--nRemaining);
#ifdef D3D_SDK242
        if(g_ClipMask & 1) if(!ClipNear((TLVertex *)&pUnusedNear,pVerts,nSource,pOut)) return;
#else
        if(g_ClipMask & 1) if(!r_ClipFlatPlane(FlatNearPlane(),pVerts,nSource,pOut)) return;
#endif
#ifdef D3D_SDK242
        if(g_ClipMask & 4) if(!ClipLeft((TLVertex *)&pUnusedLeft,pVerts,nSource,pOut)) return;
#else
        if(g_ClipMask & 4) if(!r_ClipFlatPlane(FlatLeftPlane(),pVerts,nSource,pOut)) return;
#endif
#ifdef D3D_SDK242
        if(g_ClipMask & 8) if(!ClipTop((TLVertex *)&pUnusedTop,pVerts,nSource,pOut)) return;
#else
        if(g_ClipMask & 8) if(!r_ClipFlatPlane(FlatTopPlane(),pVerts,nSource,pOut)) return;
#endif
#ifdef D3D_SDK242
        if(g_ClipMask & 16) if(!ClipRight((TLVertex *)&pUnusedRight,pVerts,nSource,pOut)) return;
#else
        if(g_ClipMask & 0x10) if(!r_ClipFlatPlane(FlatRightPlane(),pVerts,nSource,pOut)) return;
#endif
#ifdef D3D_SDK242
        if(g_ClipMask & 32) if(!ClipBottom((TLVertex *)&pUnusedBottom,pVerts,nSource,pOut)) return;
#else
        if(g_ClipMask & 0x20) if(!r_ClipFlatPlane(FlatBottomPlane(),pVerts,nSource,pOut)) return;
#endif
#ifdef D3D_SDK242
        if(g_ClipMask & 2) if(!ClipFar((TLVertex *)&pUnusedFar,pVerts,nSource,pOut)) return;
#else
        if(g_ClipMask & 2) if(!r_ClipFlatPlane(FlatFarPlane(),pVerts,nSource,pOut)) return;
#endif
        pCur=pVerts;
        nRemaining=nSource;
        if(nRemaining) do
        {
#ifdef D3D_SDK242
            float *pScales=(float *)((uint8 *)&g_ViewParams+0x21c);
            float reciprocalZ=1.0f/pCur->m_Vec.z;
            pCur->rhw=reciprocalZ;
            pCur->m_Vec.x=(pCur->m_Vec.x*pScales[0]+pCur->m_Vec.z*pScales[1])*reciprocalZ;
            pCur->m_Vec.y=(pCur->m_Vec.y*pScales[2]+pCur->m_Vec.z*pScales[3])*reciprocalZ;
            pCur->m_Vec.z=(pCur->m_Vec.z*pScales[4]+pScales[5])*reciprocalZ;
#else
            ProjectVertexToScreen(pCur, &g_ViewParams);
#endif
            ++pCur;
        } while(--nRemaining);
    }
    else
    {
        pCur=pVerts;
        nRemaining=nSource;
        if(nRemaining) do
        {
            pCur->rhw=MatVMul_InPlace_H((DMatrix *)((uint8 *)&g_ViewParams+0x1dc), &pCur->m_Vec);
            ++pCur;
        } while(--nRemaining);
    }
    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,D3DFVF_TLVERTEX,pVerts,nSource,(D3DDP_DONOTCLIP | D3DDP_DONOTLIGHT | D3DDP_DONOTUPDATEEXTENTS));
    ++g_nWorldPoliesDrawn;
}
void	r_DrawPanningSkyPolies();					// 0x10009430
void	r_DrawLMPolies();							// 0x1000fb40
void	r_DrawSinglePassLMPolies();					// 0x1003da30
void	d3d_SetLightmapStageStates();				// 0x1003e0a0 (d3d_init.cpp; glx.ren: r_SetSinglePassLMStates)
void	r_UnsetSinglePassLMStates();				// 0x1003e190
void	d3d_SetDualPassLMStates();					// 0x1001d170 (empty; folded with d3d_SetSoftSky)
void	d3d_UnsetDualPassLMStates();				// 0x1001d170 (empty; folded with d3d_SetSoftSky)
void	d3d_SetLightAddStates(int mode);			// 0x100240e0 (d3d_lightadd.cpp; glx.ren: r_SetGouraudStates)
void	r_DrawGouraudPolies();						// 0x10024160
void	d3d_UnsetLightAddStates();					// 0x10024130 (d3d_lightadd.cpp; glx.ren: r_UnsetGouraudStates)
int		r_InitFrame(SceneDesc *pDesc, TLVertex *pClipVerts);	// 0x100135c0
void	r_InitSaturateTable(float saturate);		// 0x100369d0
void	r_SetupWarbleTable();						// 0x10012a60
void	r_InitLitPolyList();						// 0x100135b0
void	r_ClearLitPolyList();						// 0x100134c0
void	r_InitSkyClipperPolies();					// 0x1002e450
void	r_TermSkyClipperPolies();					// 0x1002cdd0
void	r_TagVisibleLeaves();						// 0x10040720
void	d3d_InitObjectQueues();						// 0x10029e10 (drawobjects.cpp)
void	d3d_FlushObjectQueues();					// 0x10029d80 (drawobjects.cpp)
void	d3d_FreeAllTextures();						// 0x10021a50 (d3d_texture)
void	d3d_ClearTextureUploadStats();				// 0x10021e60 (d3d_texture)
void	d3d_ShowTextureUploadStats();				// 0x10021e80 (d3d_texture)
void	r_DrawCommonInit();							// 0x10013560
void	r_DrawCommonTerm();							// 0x10013520

#define CLIP_TABLE_VERTS	300			// (ours) the clipper's output vertices r_InitFrame points g_pClipVerts at

static void r_SetPolyFunctions(int mode)
{
	g_GouraudFn = r_QueueGouraudPoly;
	g_FlatFn = r_QueueFlatPoly;
	g_PanningSkyFn = r_QueuePanningSkyPoly;
	if(g_bOnePassLightmapping)
		g_LightmapFn = g_PanningSkyFn = r_QueueLMSinglePass;
	else
		g_LightmapFn = r_DrawLMDualPass;

	if(g_CV_ShowFillInfo)
	{
		g_FlatFn = g_GouraudFn = g_LightmapFn = g_PanningSkyFn = r_CalcFillInfo;
	}
	else if(g_CV_DrawFlat)
	{
		g_FlatFn = g_GouraudFn = g_LightmapFn = g_PanningSkyFn = r_QueueFlatPoly;
	}
	else if(!g_FogEnableVar || !g_bLightmapping || !g_pWorldBsp->m_pLightmapData)
	{
		g_PanningSkyFn = g_LightmapFn = r_QueueGouraudPoly;
}

	if(mode == WORLDDRAW_BACKSIDE)
		g_PanningSkyFn = g_LightmapFn = r_QueueGouraudPoly;

	if(!g_pPanningSkyInfo->m_pCloudMap)
		g_PanningSkyFn = r_QueueGouraudPoly;
}

#ifdef D3D_SDK242
void d3d_DisableTexture();		// (SDK build: the unit's only copy, also called from other units; d3d_drawstate.cpp)
#define r_DisableTexture	d3d_DisableTexture
#else
static void r_DisableTexture()	// (2.1: a second copy of d3d_DisableTexture, local to the unit)
{
	if(g_pBoundTextures[g_NormalTextureStage])
	{
		g_pD3DDevice->SetTexture(0, 0);
		g_pBoundTextures[g_NormalTextureStage] = 0;
	}
}
#endif

void r_DrawFlatPolies()
	{
	PolyQ *pCur, *pNext;

	for(pCur=g_FlatQHead; pCur; pCur=pNext)
	{
		pNext = pCur->m_pNext;
		g_ClipMask = pCur->m_ClipMask;
		r_ReallyDrawFlatPoly(pCur->m_pPoly);
		sb_Free(&g_ObjectQueueBank, pCur);
}

	g_FlatQHead = 0;
	}

static void r_DrawLightAddPoly(DVector *pAdd)
{
	TLVertex verts[6];
	TLColor color;

	if(!g_CV_LightAddPoly || !g_bAdditiveBlend)
		return;

	if(pAdd->x < 0.001f && pAdd->y < 0.001f && pAdd->z < 0.001f)
		return;

	color.r = (uint8)(pAdd->x * 255.0f);
	color.g = (uint8)(pAdd->y * 255.0f);
	color.b = (uint8)(pAdd->z * 255.0f);

	verts[4].m_Vec.y = verts[5].m_Vec.y = verts[2].m_Vec.y = (float)g_ViewParams.m_Rect.bottom;
	verts[4].m_Vec.x = verts[2].m_Vec.x = verts[1].m_Vec.x = (float)g_ViewParams.m_Rect.right;
	verts[1].m_Vec.y = verts[0].m_Vec.y = verts[3].m_Vec.y = (float)g_ViewParams.m_Rect.top;
	verts[5].m_Vec.x = verts[3].m_Vec.x = verts[0].m_Vec.x = (float)g_ViewParams.m_Rect.left;
	verts[0].color = verts[1].color = verts[2].color = verts[3].color = verts[4].color = verts[5].color = color;

	if(g_pBoundTextures[g_NormalTextureStage])
	{
		g_pD3DDevice->SetTexture(0, 0);
		g_pBoundTextures[g_NormalTextureStage] = 0;
}

	if(g_CV_FogEnable)
		SETRS(D3DRENDERSTATE_FOGENABLE, FALSE);

	SETRS(D3DRENDERSTATE_ZENABLE, FALSE);
	SETRS(D3DRENDERSTATE_ZWRITEENABLE, FALSE);
	SETRS(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
	SETRS(D3DRENDERSTATE_SRCBLEND, D3DBLEND_ONE);
	SETRS(D3DRENDERSTATE_DESTBLEND, D3DBLEND_ONE);
	g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, verts, 6, D3DDP_DONOTCLIP);
	SETRS(D3DRENDERSTATE_ALPHABLENDENABLE, FALSE);
	SETRS(D3DRENDERSTATE_ZENABLE, g_bZBufferEnable);
	SETRS(D3DRENDERSTATE_ZWRITEENABLE, TRUE);

	if(g_CV_FogEnable)
		SETRS(D3DRENDERSTATE_FOGENABLE, TRUE);
}

inline void Transpose16(D3DMATRIX *out,
	float m00, float m01, float m02, float m03,
	float m10, float m11, float m12, float m13,
	float m20, float m21, float m22, float m23,
	float m30, float m31, float m32, float m33)
{
	out->_11 = m00; out->_12 = m10; out->_13 = m20; out->_14 = m30;
	out->_21 = m01; out->_22 = m11; out->_23 = m21; out->_24 = m31;
	out->_31 = m02; out->_32 = m12; out->_33 = m22; out->_34 = m32;
	out->_41 = m03; out->_42 = m13; out->_43 = m23; out->_44 = m33;
}
void d3d_Clear(LTRect *pRect, uint32 flags)
{
	D3DRECT rect;
	DWORD d3dFlags;

	if(!g_pD3DViewport)
		return;

	rect.x1 = pRect->left;
	rect.y1 = pRect->top;
	rect.x2 = pRect->right;
	rect.y2 = pRect->bottom;

	d3dFlags = 0;
	if(flags & 2)
		d3dFlags = D3DCLEAR_ZBUFFER;
	if(flags & 1)
		d3dFlags |= D3DCLEAR_TARGET;

	g_pD3DViewport->Clear(1, &rect, d3dFlags);
	g_nRendersSinceClear = 0;
}

void r_StartDrawWorld(int mode)
{
	r_SetPolyFunctions(mode);

	if(mode == WORLDDRAW_BACKSIDE)
	{
		g_SideAccept[0] = g_SideAccept[1] = TRUE;
	}
	else
	{
		g_SideAccept[0] = FALSE;
		g_SideAccept[1] = TRUE;
	}

	if(g_bAlphaBlend)
	{
		if(mode == WORLDDRAW_BACKSIDE)
			g_bGouraudFullbrites = FALSE;
		else
			g_bGouraudFullbrites = TRUE;
	}
	else
	{
		g_bGouraudFullbrites = FALSE;
	}

	if(g_bOnePassLightmapping)
		d3d_SetLightmapStageStates();
	else
		d3d_SetDualPassLMStates();
}

void r_EndDrawWorld(int mode)
{
	r_DrawPanningSkyPolies();

	if(g_bOnePassLightmapping)
		r_DrawSinglePassLMPolies();
	else
		r_DrawLMPolies();

	if(g_bOnePassLightmapping)
		r_UnsetSinglePassLMStates();
	else
		d3d_UnsetDualPassLMStates();

	if(g_GouraudQHead)
	{
		d3d_SetLightAddStates(mode);
		r_DrawGouraudPolies();
		d3d_UnsetLightAddStates();
	}

	if(g_FlatQHead)
	{
		r_DisableTexture();
		r_DrawFlatPolies();
	}
}

void d3d_ConvertMatrix(DMatrix *pSrc, D3DMATRIX *pOut)
{
	Transpose16(pOut,
		pSrc->m[0][0], pSrc->m[0][1], pSrc->m[0][2], pSrc->m[0][3],
		pSrc->m[1][0], pSrc->m[1][1], pSrc->m[1][2], pSrc->m[1][3],
		pSrc->m[2][0], pSrc->m[2][1], pSrc->m[2][2], pSrc->m[2][3],
		pSrc->m[3][0], pSrc->m[3][1], pSrc->m[3][2], pSrc->m[3][3]);
}
void d3d_SetD3DTransformStates()
{
	D3DMATRIX mat;

	mat._11 = 1.0f; mat._12 = 0.0f; mat._13 = 0.0f; mat._14 = 0.0f;
	mat._21 = 0.0f; mat._22 = 1.0f; mat._23 = 0.0f; mat._24 = 0.0f;
	mat._31 = 0.0f; mat._32 = 0.0f; mat._33 = 1.0f; mat._34 = 0.0f;
	mat._41 = 0.0f; mat._42 = 0.0f; mat._43 = 0.0f; mat._44 = 1.0f;
	g_pD3DDevice->SetTransform(D3DTRANSFORMSTATE_WORLD, &mat);

	d3d_ConvertMatrix(&g_ViewMat, &mat);
	g_pD3DDevice->SetTransform(D3DTRANSFORMSTATE_VIEW, &mat);

	d3d_ConvertMatrix(&g_ProjMat, &mat);
	g_pD3DDevice->SetTransform(D3DTRANSFORMSTATE_PROJECTION, &mat);
}

// The intensity (grey level) of the cloud map texture of the panning sky, rebuilt when the texture changes.
static void r_UpdateCloudMapIntensity()
{
	SharedTexture *pCloudMap;
	TextureData *pData;
	TextureMipData (*pMip)[4];
	uint32 unused, x, y;
	uint8 *pSrcLine, *pDestLine, *pSrc, *pDest;
	DEPalette *pPalette;

	if(g_pLastCloudMap == g_pPanningSkyInfo->m_pCloudMap)
		return;

	g_pLastCloudMap = 0;
	if(g_pCloudMapIntensity)
	{
		dfree(g_pCloudMapIntensity);
		g_pCloudMapIntensity = 0;
	}

	pCloudMap = g_pPanningSkyInfo->m_pCloudMap;
	if(!pCloudMap)
		return;

	pData = (TextureData*)g_pStruct->GetTexture(pCloudMap, &unused);
	if(!pData)
		return;

	pMip = (TextureMipData (*)[4])&pData->m_Mips;
	g_pCloudMapIntensity = (uint8*)dalloc((*pMip)[0].m_Width * (*pMip)[0].m_Height);
	if(g_pCloudMapIntensity)
		{
		pDestLine = g_pCloudMapIntensity;
		pSrcLine = (*pMip)[0].m_Data;
		y = (*pMip)[0].m_Height;
		while(y--)
			{
			pSrc = pSrcLine;
			pDest = pDestLine;
			x = (*pMip)[0].m_Width;
			while(x--)
			{
				pPalette = pData->m_pPalette;
				*pDest++ = (uint8)(((int)pPalette->m_Colors[*pSrc][1] + (int)pPalette->m_Colors[*pSrc][2] +
					(int)pPalette->m_Colors[*pSrc][3]) / 3);
				pSrc++;
			}

			pDestLine += (*pMip)[0].m_Width;
			pSrcLine += (*pMip)[0].m_Pitch;
	}
}

	g_CloudMapSize[0] = (*pMip)[0].m_Width;
	g_CloudMapSize[1] = (*pMip)[0].m_Height;
	g_CloudMapMask[0] = (*pMip)[0].m_Width - 1;
	g_CloudMapMask[1] = (*pMip)[0].m_Height - 1;
	g_pLastCloudMap = g_pPanningSkyInfo->m_pCloudMap;
	g_pStruct->FreeTexture(g_pPanningSkyInfo->m_pCloudMap);
	}

#define LTDIFF(a, b)	((a) < (b) ? (b) - (a) : (a) - (b))		// (ours)

int d3d_RenderScene(SceneDesc *pDesc)
{
	Counter cnt;
	TLVertex clipVerts[CLIP_TABLE_VERTS];
	uint32 i, val, step;
	uint8 *pMap;
	LTObject **pCur, **pEnd;
	LTObject *pObject;
	int type, j, nObjects;
	LTObject **pList;
	void (*fn)(LTObject *pObject);

	if(!pDesc || !g_pBackBuffer || !g_pD3DDevice || !g_pDirectDraw || !g_bIn3D)
		return 0;

	if(g_bInOptimized2D)
	{
		AddDebugMessage(0, "Error: tried to render 3D while in optimized 2D mode.");
		return 0;
	}

	if(g_pBackBuffer->IsLost() == DDERR_SURFACELOST)
	{
		if(g_pBackBuffer->Restore() == DD_OK)
	{
			g_pOffscreen->Restore();
			g_pZBuffer->Restore();
			d3d_FreeAllTextures();
		}
	}

	if(!g_bLightSaturateInitted || g_CV_LightSaturate != g_CV_OldLightSaturate)
	{
		r_InitSaturateTable(g_CV_LightSaturate);
		g_bLightSaturateInitted = 1;
		g_CV_OldLightSaturate = g_CV_LightSaturate;
	}

	g_EnvUAdd = g_CV_EnvPanSpeed * pDesc->m_Pos.x + 0.5f;
	g_EnvVAdd = g_CV_EnvPanSpeed * pDesc->m_Pos.z + 0.5f;
	g_EnvUScale = g_EnvVScale = (1.0f / 254.0f) / g_CV_EnvScale;

	if(r_InitFrame(pDesc, clipVerts))
	{
		r_UpdateCloudMapIntensity();

		if(LTDIFF(g_GlobalLightScale.x, g_PrevLightScale.x) > 0.001f ||
			LTDIFF(g_GlobalLightScale.y, g_PrevLightScale.y) > 0.001f ||
			LTDIFF(g_GlobalLightScale.z, g_PrevLightScale.z) > 0.001f)
	{
			pMap = g_LightScaleMaps[0];
			step = (uint32)(g_GlobalLightScale.x * 65536.0f);
			val = 0;
			i=256;
			while(i--)
			{
				*pMap++ = (uint8)(val >> 16);
				val += step;
			}

			pMap = g_LightScaleMaps[1];
			step = (uint32)(g_GlobalLightScale.y * 65536.0f);
			val = 0;
			i=256;
			while(i--)
			{
				*pMap++ = (uint8)(val >> 16);
				val += step;
			}

			pMap = g_LightScaleMaps[2];
			step = (uint32)(g_GlobalLightScale.z * 65536.0f);
			val = 0;
			i=256;
			while(i--)
			{
				*pMap++ = (uint8)(val >> 16);
				val += step;
			}


			g_PrevLightScale = g_GlobalLightScale;
		}

		g_VertexQCount = 0;
		g_GouraudQHead = 0;
		g_FlatQHead = 0;
		g_LMQHead = 0;
		g_pStruct->m_Unknown40[1] = 0;
		g_pStruct->m_Unknown40[0] = 0;

		SETRS(D3DRENDERSTATE_FILLMODE, g_CV_Wireframe ? D3DFILL_WIREFRAME : D3DFILL_SOLID);
		d3d_SetD3DTransformStates();
		d3d_InitObjectQueues();
		r_InitLitPolyList();
		r_InitSkyClipperPolies();
		d3d_ClearTextureUploadStats();

		if(g_CV_DrawEnable)
{
			if(g_pSceneDesc->m_DrawMode == DRAWMODE_OBJECTLIST)
	{
				pList = g_pSceneDesc->m_pObjectList;
				nObjects = g_pSceneDesc->m_ObjectListSize;
				for(j=0; j < nObjects; j++)
				{
					pObject = pList[j];
					if(pObject)
					{
						type = pObject->m_ObjectType;
						if(type >= 0 && type < NUM_OBJECTTYPES)
						{
							fn = g_ObjectHandlers[type].m_ProcessObjectFn;
							if(fn)
								fn(pObject);
	}
}
		}
	}
	else
	{
				r_StartDrawWorld(WORLDDRAW_NORMAL);
				r_TagVisibleLeaves();
				r_EndDrawWorld(WORLDDRAW_NORMAL);
			}

			cnt_StartCounter(&cnt);
			d3d_FlushObjectQueues();
			*g_pSceneDesc->m_pTicks_RenderObjects += cnt_EndCounter(&cnt);

			r_DrawLightAddPoly(&pDesc->m_GlobalLightAdd);
		}

		r_TermSkyClipperPolies();
		r_ClearLitPolyList();
		d3d_ShowTextureUploadStats();
		SETRS(D3DRENDERSTATE_FILLMODE, D3DFILL_SOLID);

		if(g_CV_ShowTextureCounts)
		{
			AddDebugMessage(0, "Texture changes: %d", g_nTextureChanges);
			AddDebugMessage(0, "Texture uploads: %d", g_nTextureUploads);
		}

		if(g_CV_ShowPolyCounts)
		{
			g_pStruct->CPrint("World Polies Processed: %d", g_nWorldPoliesProcessed);
			g_pStruct->CPrint("World Polies Drawn: %d", g_nWorldPoliesDrawn);
			g_pStruct->CPrint("Num Light Tests: %d", g_nLightTests);
			g_pStruct->CPrint("Num Lit Polies: %d (textured and uploaded: %d)", g_nLitPolies, g_nLightmapUploads);
			g_pStruct->CPrint("Model triangles drawn: %d", g_nModelTrisDrawn);
			g_pStruct->CPrint("Particles drawn: %d", g_nParticlesDrawn);
			g_pStruct->CPrint("Num Clip Tests: %d", g_nClipTests);
			g_pStruct->CPrint("Visible Leaves: %d", g_nVisibleLeaves);
			g_pStruct->CPrint("Sky Portals: %d", g_nSkyPortals);
			g_pStruct->CPrint("Sky Polies (fragments): %d", g_nSkyPolies);
			g_pStruct->CPrint("Visible lights: %d, rejected: %d", g_nNumObjectDynamicLights, g_nLightRejections);
			g_pStruct->CPrint("Texture upload saves: %d", g_nLightmapUploadFailures);
			g_pStruct->CPrint("Triangles: %d", g_nHardwareTriangles);
		}

		if(g_CV_ShowFillInfo)
		{
			g_pStruct->CPrint("Tri area drawn: %.3f", g_TriAreaDrawn);
			g_pStruct->CPrint("Overdraw: %.3f", g_TriAreaDrawn / (float)((g_ViewParams.m_Rect.right - g_ViewParams.m_Rect.left) *
				(g_ViewParams.m_Rect.bottom - g_ViewParams.m_Rect.top)));
		}
	}

	if(!g_bWarbleScaleInitted || g_CV_WarbleScale != g_CurrentWarbleScale)
	{
		AddDebugMessage(9, "Rebuilding warble table");
		r_SetupWarbleTable();
		g_bWarbleScaleInitted = 1;
		g_CurrentWarbleScale = g_CV_WarbleScale;
}

	g_WarbleStart += g_CV_WarbleSpeed * g_pSceneDesc->m_FrameTime;
	g_WarbleScale = (float)(g_WarbleStart - floor(g_WarbleStart));
	g_nRendersSinceClear++;
	return 0;
}

void d3d_TermPolyDrawPools()
{
	r_DrawCommonTerm();
	sb_Term(&g_SkyClipperBank);
	sb_Term(&g_TextureQBank);
	sb_Term(&g_ObjectQueueBank);
	if(g_pTLVertexBuffer)
	{
		dfree(g_pTLVertexBuffer);
		g_pTLVertexBuffer = 0;
	}
}

void d3d_InitPolyDrawPools()
{
	r_DrawCommonInit();
	sb_Init(&g_SkyClipperBank, 0x100, 0x10);
	sb_Init(&g_TextureQBank, 0xc, 0x64);
	sb_Init2(&g_ObjectQueueBank, 0x18, 0x80, 0x300);
	g_pTLVertexBuffer = 0;
}
