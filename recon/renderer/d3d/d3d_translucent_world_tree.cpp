// Recovered ordinary-source proposal for Blood II 2.1 d3d.ren RVA 0x337a0
// (0x196f bytes). All descriptive field/function labels below are OURS.
// The body is binary-guided but remains written-unproven; no code-generation
// identity is claimed. B2.0 has the same body bytes. SDK 24.2a has an older
// call-linked counterpart at 0x2e720 (0xbab bytes), whose six external
// clippers support the algorithm but not this B2 function's exact source form.
#include "r_slots.h"
#include "3d_ops.h"
#include <math.h>
#include <stddef.h>

struct SharedTexture;
struct WorldModelSurfaceView;
struct WorldPoly;
struct LightLink;

struct Node
{
    uint32 m_Flags;                 // +0
    WorldPoly *m_pPoly;             // +4
    uint8 m_Unknown08[0x24];        // plane and other BSP data
    Node *m_pChild0;                // +0x2c
    Node *m_pChild1;                // +0x30
};

struct SPolyVertex
{
    DVector *m_pPosition;           // +0
    float m_U, m_V;                 // +4, +8
    float m_LMU, m_LMV;             // +0xc, +0x10
    uint8 m_BGRA[4];                // +0x14
};

struct WorldPoly
{
    uint8 m_Unknown00[0x10];
    WorldModelSurfaceView *m_pSurface; // +0x10
    uint8 m_Unknown14[4];
    LightLink *m_pLightLinks;       // +0x18
    uint8 m_Unknown1c[0x24];
    WORD m_nVertices;               // +0x40
    WORD m_nExtraVertices;          // +0x42
    SPolyVertex m_Vertices[1];      // +0x44
};

struct WorldModelSurfaceView
{
    DVector m_VectorO;              // +0x00
    DVector m_VectorP;              // +0x0c
    DVector m_VectorQ;              // +0x18
    uint8 m_LightmapVectors[0x24];  // +0x24..+0x47
    SharedTexture *m_pTexture;      // +0x48
    struct PlaneView *m_pPlane;     // +0x4c
    uint32 m_Flags;                 // +0x50
};

struct PlaneView
{
    DVector m_Normal;
    float m_Distance;
};

struct LightLink
{
    LightLink *m_pNext;             // +0
    void *m_pLight;                 // +4
};

struct DynamicLightView
{
    uint8 m_Unknown00[0x30];
    uint8 m_Red, m_Green, m_Blue;   // +0x30..+0x32
    uint8 m_Unknown33[5];
    DVector m_Position;             // +0x38
    uint8 m_Unknown44[0xe4];
    float m_Radius;                 // +0x128
};

struct ViewParams { uint8 m_Unknown00[0x22c]; };
// Match the authoritative layouts in d3d_texture.cpp / d3d_world_gouraud.cpp;
// this proposal reads the first two floats on the SDK branch only.
struct RTexture
{
    float m_UScale, m_VScale;
    LPDIRECT3DTEXTURE2 m_pD3DTexture;
    IDirectDrawSurface4 *m_pSurface;
    uint32 m_MemoryUse;
    WORD m_FrameCode;
    void *m_pData;
#ifndef D3D_SDK242
    DLink m_Link;
    WORD m_Width, m_Height;
    SharedTexture *m_pSharedTexture;
    uint8 m_bFullbrite, m_Stage;
    WORD m_b8Bit;
    uint32 m_Flags;
    RTexture *m_pNext;
#endif
};
struct FramePackedColor { uint8 b, g, r, a; };

typedef char NodeSizeCheck[(sizeof(Node)==0x34)?1:-1];
typedef char WorldPolyVerticesCheck[(offsetof(WorldPoly,m_Vertices)==0x44)?1:-1];
typedef char SPolyVertexSizeCheck[(sizeof(SPolyVertex)==0x18)?1:-1];
typedef char TLVertexSizeCheck[(sizeof(TLVertex)==0x20)?1:-1];

extern uint32 g_ClipMask;                  // B2.1 0x10052554
extern int g_nClipTests;                   // B2.1 0x100529f8
extern int g_nLightTests;                  // B2.1 0x100529fc
extern int g_CV_FixTJunc;                  // B2.1 0x10052c58
extern int g_NormalTextureStage;           // B2.1 0x1005307c
extern RTexture *g_pBoundTextures[2];
extern int g_CV_FogEnable;
extern uint8 g_LightScaleMaps[3][256];      // B2.1 0x10052cf0
extern uint8 g_FrameByte_52a14;            // B2.1 0x10052a14
extern ViewParams g_ViewParams;            // transform context
extern TLVertex *g_pClipVerts;             // B2.1 0x10052558
extern LPDIRECT3DDEVICE3 g_pD3DDevice;
extern int d3d_BindWorldTexture(SharedTexture *, int);
extern void d3d_DisableTexture();
extern void r_ReallyDrawFlatPoly(WorldPoly *);
extern void d3d_GetPolyVertices(WorldPoly *, SPolyVertex **, int *);
extern void r_TransformFlatClipVertex(TLVertex *, ViewParams *);
extern void ProjectVertexToScreen(TLVertex *, ViewParams *);
extern int d3d_ClipPolygon(uint32, TLVertex **, int *);
#ifndef D3D_SDK242
extern float g_TextureUVScale[2][2];       // B2.1 normal-stage scale at 0x10053550
#endif

static int r_ClampWorldModelLight(int c)
{
    if(c < 0) return 0;
    if(c > 255) return 255;
    return c;
}

// The light loop is inlined in the target. Its plane test and attenuation
// inputs are directly recoverable; this source helper is only an organization
// choice. Contribution conversion truncates as the target's temporary x87
// round-control change does. Field labels are OURS.
static void r_ApplyWorldModelLights(WorldPoly *pPoly, TLVertex *pVertices)
{
    WorldModelSurfaceView *pSurface=pPoly->m_pSurface;
    PlaneView *pPlane=pSurface->m_pPlane;
    LightLink *pLink=pPoly->m_pLightLinks;
    for(;pLink;pLink=pLink->m_pNext)
    {
        DynamicLightView *pLight=(DynamicLightView *)pLink->m_pLight;
        float signedDistance=pLight->m_Position.x*pPlane->m_Normal.x;
        int i;
        ++g_nLightTests;
        signedDistance += pLight->m_Position.y*pPlane->m_Normal.y;
        signedDistance += pLight->m_Position.z*pPlane->m_Normal.z;
        signedDistance -= pPlane->m_Distance;
        if(signedDistance < 0.0f) signedDistance=-signedDistance;
        if(signedDistance >= pLight->m_Radius) continue;

        float inverseRadius=1.0f/pLight->m_Radius;
        float radiusSquared=pLight->m_Radius*pLight->m_Radius;
        // The target uses the base vertex count here even when FixTJunc chose
        // the separate extra-vertex stream for staging.
        for(i=0;i<pPoly->m_nVertices;++i)
        {
            TLVertex *pVertex=&pVertices[i];
            float dx=pVertex->m_Vec.x-pLight->m_Position.x;
            float dy=pVertex->m_Vec.y-pLight->m_Position.y;
            float dz=pVertex->m_Vec.z-pLight->m_Position.z;
            float distanceSquared=dx*dx+dy*dy+dz*dz;
            if(distanceSquared < radiusSquared)
            {
                float amount=1.0f-(float)sqrt(distanceSquared)*inverseRadius;
                pVertex->rgb.r=(uint8)r_ClampWorldModelLight(
                    (int)pVertex->rgb.r+(int)(pLight->m_Red*amount));
                pVertex->rgb.g=(uint8)r_ClampWorldModelLight(
                    (int)pVertex->rgb.g+(int)(pLight->m_Green*amount));
                pVertex->rgb.b=(uint8)r_ClampWorldModelLight(
                    (int)pVertex->rgb.b+(int)(pLight->m_Blue*amount));
            }
        }
    }
}

// OURS role label for B2.1 d3d.ren 0x337a0. The sole caller supplies the
// original WorldBsp root at Node+0x44. The native walk uses sentinel nodes
// whose low flag bits are set; no additional null/bounds behavior is inferred.
void ours_DrawTranslucentWorldModelTree(Node *pNode)
{
    Node *pending[1000];
    int pendingCount=0;
    TLVertex localVertices[40];

    g_ClipMask=0x3f;
    for(;;)
    {
        while(pNode->m_Flags&3)
        {
            if(pendingCount==0) return;
            pNode=pending[--pendingCount];
        }

        WorldPoly *pPoly=pNode->m_pPoly;
        if(pPoly && !(pPoly->m_pSurface->m_Flags&4))
        {
            SPolyVertex *pSource;
            int nVertices, i;
            TLVertex *pVertices=localVertices;
            d3d_GetPolyVertices(pPoly,&pSource,&nVertices);
            for(i=0;i<nVertices;++i)
            {
                TLVertex *pVertex=&localVertices[i];
                SPolyVertex *pSrc=&pSource[i];
                pVertex->m_Vec=*pSrc->m_pPosition;
                pVertex->rgb.b=g_LightScaleMaps[2][pSrc->m_BGRA[0]];
                pVertex->rgb.g=g_LightScaleMaps[1][pSrc->m_BGRA[1]];
                pVertex->rgb.r=g_LightScaleMaps[0][pSrc->m_BGRA[2]];
                pVertex->rgb.a=g_FrameByte_52a14;
                pVertex->tu=pSrc->m_U;
                pVertex->tv=pSrc->m_V;
            }

            r_ApplyWorldModelLights(pPoly,pVertices);
            g_ClipMask=0x3f;
            for(i=0;i<nVertices;++i)
                r_TransformFlatClipVertex(&pVertices[i],&g_ViewParams);
            if(d3d_ClipPolygon(g_ClipMask,&pVertices,&nVertices))
            {
                for(i=0;i<nVertices;++i)
                    ProjectVertexToScreen(&pVertices[i],&g_ViewParams);

                WorldModelSurfaceView *pSurface=pPoly->m_pSurface;
                int textureBound=0;
                if(!pSurface->m_pTexture)
                    d3d_DisableTexture();
                else
                {
                    textureBound=d3d_BindWorldTexture(pSurface->m_pTexture,
                        g_NormalTextureStage);
                    if(!textureBound)
                    {
                        r_ReallyDrawFlatPoly(pPoly);
                        goto next_node;
                    }
                }

                for(i=0;i<nVertices;++i)
                {
#ifdef D3D_SDK242
                    if(textureBound)
                    {
                        RTexture *pTexture=g_pBoundTextures[g_NormalTextureStage];
                        pVertices[i].tu*=pTexture->m_UScale;
                        pVertices[i].tv*=pTexture->m_VScale;
                    }
#else
                    pVertices[i].tu*=g_TextureUVScale[0][0];
                    pVertices[i].tv*=g_TextureUVScale[0][1];
#endif
                }
                g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,(DWORD)0x1c4,
                    (LPVOID)pVertices,nVertices,
                    D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
            }
        }

next_node:
        // The first child is pushed only when its low two flag bits are clear;
        // the second child is then visited immediately. This yields the native
        // depth-first order and mirrors its 1000-pointer stack without a new cap.
        Node *pFirst=pNode->m_pChild0;
        if(!(pFirst->m_Flags&3))
            pending[pendingCount++]=pFirst;
        pNode=pNode->m_pChild1;
    }
}
