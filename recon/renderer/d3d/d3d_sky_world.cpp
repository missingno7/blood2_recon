// OURS: binary-guided reconstruction of B2 d3d.ren 0x1a448-0x1b93d (5,366 bytes).
// B2.0 is byte-identical over this extent. The SDK 24.2a call-linked comparator is 0x19cf8,
// a materially older implementation; this source follows B2's algorithm and is unproven.
#include "r_slots.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#include <stddef.h>

struct SharedTexture;
struct SPolyVertex
{
    DVector *m_pPos;
    float U, V, LMU, LMV;
    uint8 BGRA[4];
};
struct WorldPoly
{
    uint32 m_Unknown00[16];
    WORD m_nVertices;
    WORD m_nExtraVertices;
    SPolyVertex m_Vertices[1];
};
struct Surface
{
    uint8 m_Unknown00[0x48];
    SharedTexture *m_pTexture;
};
struct FramePackedColor { uint8 b, g, r, a; };
struct RTexture { float m_UScale, m_VScale; };
struct ViewParams
{
    uint8 m_Unknown00[0x11c];
    DMatrix m_View;
    uint8 m_Unknown15c[0xc0];
    float m_Projection[6];
    uint8 m_Unknown234[0x180];
    DVector m_Pos;
};

typedef char SkyPolyVerticesOffset[(offsetof(WorldPoly,m_Vertices)==0x44)?1:-1];
typedef char SkyPolyVertexSize[(sizeof(SPolyVertex)==0x18)?1:-1];
typedef char SkyViewMatrixOffset[(offsetof(ViewParams,m_View)==0x11c)?1:-1];
typedef char SkyProjectionOffset[(offsetof(ViewParams,m_Projection)==0x21c)?1:-1];
typedef char SkyViewPositionOffset[(offsetof(ViewParams,m_Pos)==0x3b4)?1:-1];

extern float g_NearZ, g_FarZ;
extern int g_nClipTests;
extern TLVertex *g_pClipVerts;
extern int g_CV_ShowSkySplits;
extern int g_NormalTextureStage;
extern RTexture *g_pBoundTextures[2];
extern LPDIRECT3DDEVICE3 g_pD3DDevice;
extern uint8 g_LightScaleMaps[3][256];
extern uint8 g_FrameByte_52a14;
extern ViewParams g_SkyViewParams;
extern RTexture *d3d_BindWorldTexture(SharedTexture *, int);
extern void d3d_GetPolyVertices(WorldPoly *, SPolyVertex **, int *);
extern void d3d_ApplyGouraudPolyLights(WorldPoly *, TLVertex *, int);
extern int ClipNear(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipLeft(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipTop(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipRight(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipBottom(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipFar(TLVertex *, TLVertex *&, int &, TLVertex *&);
#ifdef D3D_SDK242
extern float g_NormalTextureUScale; // SDK +4954c, normal-stage U
extern float g_NormalTextureVScale; // SDK +49548, normal-stage V
#else
extern float g_TextureUVScale[2][2];
#endif

void ours_DrawSkyWorldPoly(WorldPoly *pPoly, DMatrix *pInstanceTransform)
{
    TLVertex localVertices[40];
    TLVertex *vertices=localVertices;
    TLVertex *clipOutput;
    TLVertex *unused=0;
    SPolyVertex *source;
    Surface *surface;
    RTexture *texture=0;
    int count, i;
    int stage=g_NormalTextureStage;
    float textureUScale, textureVScale;

    d3d_GetPolyVertices(pPoly,&source,&count);
    for(i=0;i<count;++i,++source,++vertices)
    {
        MatVMul_H(&vertices->m_Vec,pInstanceTransform,source->m_pPos);
        vertices->rgb.b=g_LightScaleMaps[2][source->BGRA[0]];
        vertices->rgb.g=g_LightScaleMaps[1][source->BGRA[1]];
        vertices->rgb.r=g_LightScaleMaps[0][source->BGRA[2]];
        vertices->rgb.a=g_FrameByte_52a14;
        vertices->tu=source->U;
        vertices->tv=source->V;
    }

    vertices=localVertices;
    d3d_ApplyGouraudPolyLights(pPoly,vertices,count);

    for(i=0;i<count;++i)
    {
        DVector transformed;
        MatVMul(&transformed,&g_SkyViewParams.m_View,&vertices[i].m_Vec);
        vertices[i].m_Vec=transformed;
    }

    // Native takes the common epilogue before its first clip-test increment for an empty stream.
    if(count==0) return;

    clipOutput=g_pClipVerts;
    if(!ClipNear(unused,vertices,count,clipOutput)) return;
    if(!ClipLeft(unused,vertices,count,clipOutput)) return;
    if(!ClipTop(unused,vertices,count,clipOutput)) return;
    if(!ClipRight(unused,vertices,count,clipOutput)) return;
    if(!ClipBottom(unused,vertices,count,clipOutput)) return;
    if(!ClipFar(unused,vertices,count,clipOutput)) return;

    surface=*(Surface **)((uint8 *)pPoly+0x10);
    if(!g_CV_ShowSkySplits && surface->m_pTexture)
        texture=d3d_BindWorldTexture(surface->m_pTexture,stage);

    if(!texture && g_pBoundTextures[stage])
    {
        g_pD3DDevice->SetTexture(stage,0);
        g_pBoundTextures[stage]=0;
    }

#ifdef D3D_SDK242
    // SDK reads separate normal-stage scales after either bind path.
    // Native stores node+18 U to4954c and node+1c V to49548.
    textureUScale=g_NormalTextureUScale;
    textureVScale=g_NormalTextureVScale;
#else
    // B2 projection reads the fixed stage-zero pair53550/53554,
    // even when ShowSkySplits bypasses a texture bind.
    textureUScale=g_TextureUVScale[0][0];
    textureVScale=g_TextureUVScale[0][1];
#endif

    for(i=0;i<count;++i)
    {
        float x=vertices[i].m_Vec.x;
        float y=vertices[i].m_Vec.y;
        float z=vertices[i].m_Vec.z;
        float reciprocalZ=1.0f/z;
        vertices[i].rhw=reciprocalZ;
        vertices[i].m_Vec.x=(x*g_SkyViewParams.m_Projection[0]+z*g_SkyViewParams.m_Projection[1])*reciprocalZ;
        vertices[i].m_Vec.y=(y*g_SkyViewParams.m_Projection[2]+z*g_SkyViewParams.m_Projection[3])*reciprocalZ;
        vertices[i].m_Vec.z=(z*g_SkyViewParams.m_Projection[4]+g_SkyViewParams.m_Projection[5])*reciprocalZ;
        vertices[i].tu*=textureUScale;
        vertices[i].tv*=textureVScale;
    }

    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,(DWORD)0x1c4,
        (LPVOID)vertices,count,(DWORD)0x1c);
}
