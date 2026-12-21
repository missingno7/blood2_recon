// The LT1 particle-system unit: B2 d3d.ren 0x0aef0..0x0c376 (d3d_DrawParticleSystem 0xaef0, its batch helper
// 0xbd00); SDK 24.2a 0xc6c0..0xddcb (driver 0xc6f0, batch 0xd720). B2.0 is raw-byte identical to B2.1.
// BINARY_GUIDED, with the Talon batch shape (AVP2-Reconstructed FUN_10008ce0 / FUN_10009370) and the Jupiter
// d3d_DrawParticles batching as SIBLING_SOURCE_GUIDED evidence. Type, global and helper names are OURS unless cited.
// Unit evidence: both images call the batch with a -Qip register entry (system/list/count in EAX/EDX/ECX, radius in
// ST0), so it is a static function of this unit; the batch loops are an inlined static helper (the radius is kept in
// a register temporary spilled as a double, and the mode-2 radius is propagated as a constant).
// Inline budget (ICL 3.0, absolute per caller): B2 inlines every candidate of the driver (CountAdder, the DVector and
// DPlane constructors, three MatMuls, both helper calls), which the MAT_SET fill and typed views fit; the SDK image
// (inline texture bind) is over budget and keeps an out-of-line CountAdder constructor (0xc6c0).
#include <stddef.h>
#include "ours_lt1_view_params.h"
#include "r_slots.h"
#include "matrix_ops.h"
#include "3d_ops.h"
#include "counter.h"
#define ASSERT(exp)
#include "Dynarray.h"

struct LTObject;
struct WorldBsp;
struct Node;
struct SharedTexture;
struct RTexture;
#include "lt1_particle.h"
#include "lt1_segment_query.h"

// Measured subset of common_draw.cpp's ViewParams (the view matrices named as there).

// Partial views of the scene description (the Talon SceneDesc tick field), the bound texture (layouts from
// d3d_texture.cpp: 2.1 RTexture +0x18 points to itself, the SDK one to its cache node) and the world tree root.
struct LMSceneDesc
{
    uint32 m_Unknown00[5];
    uint32 *m_pTicks_Render_ParticleSystems;   // +0x14
};
struct RTextureNode;
#ifdef D3D_SDK242
// Same SDK node and texture as d3d_polygrid_queues.cpp. The particle path reads
// back the node at texture +0x18 for its width and height (node +0xc/+0xe).
struct RTexture
{
    float m_UScale, m_VScale;
    LPDIRECT3DTEXTURE2 m_pD3DTexture;
    IDirectDrawSurface4 *m_pSurface;
    uint32 m_MemoryBytes;
    WORD m_FrameCode;
    RTextureNode *m_pNode;
};
struct RTextureNode { DLink m_Link; WORD m_Width, m_Height; SharedTexture *m_pSharedTexture; WORD m_bFullbrite, m_b8Bit; RTexture m_Texture; };
struct SharedTexture { uint32 m_Unknown00; void *m_pEngineData; RTextureNode *m_pRenderData; };
#else
struct RTexture
{
    uint8 m_Unknown00[0x18];
    RTextureNode *m_pNode;          // +0x18
};
struct RTextureNode
{
    uint8 m_Unknown00[0x28];
    WORD m_Width, m_Height;
};
#endif
struct WorldBsp
{
    uint8 m_Unknown00[0x44];
    Node *m_pRootNode;              // +0x44
};

typedef char OursParticleRectOffset[(offsetof(ViewParams,m_Rect)==0x1c)?1:-1];
typedef char OursParticleNearOffset[(offsetof(ViewParams,m_NearZ)==0x88)?1:-1];
typedef char OursParticleViewOffset[(offsetof(ViewParams,m_mView)==0x11c)?1:-1];
typedef char OursParticleDeviceMatrixOffset[(offsetof(ViewParams,m_DeviceTimesProjection)==0x15c)?1:-1];
typedef char OursParticleVertexSize[(sizeof(TLVertex)==0x20)?1:-1];
typedef char OursParticleSceneTicksOffset[(offsetof(LMSceneDesc,m_pTicks_Render_ParticleSystems)==0x14)?1:-1];
typedef char OursParticleTextureNodeOffset[(offsetof(RTexture,m_pNode)==0x18)?1:-1];
typedef char OursParticleRootOffset[(offsetof(WorldBsp,m_pRootNode)==0x44)?1:-1];

extern LMSceneDesc *g_pSceneDesc;
extern WorldBsp *g_pWorldBsp;
extern DVector g_FrameLightScaleNormalized;
extern int g_NormalTextureStage;
#ifdef D3D_SDK242
extern float g_NormalTextureUScale, g_NormalTextureVScale;
#else
extern float g_TextureUVScale[2][2];
#endif
extern RTexture *g_pBoundTextures[2];
extern CMoArray<WORD> g_ParticleIndices;        // B2 +0x536e0
extern int g_nParticlesDrawn;                   // B2 +0x52a00

#ifdef D3D_SDK242
extern RTextureNode *d3d_LoadTexture(SharedTexture *);
extern WORD g_CurFrameCode;
extern DLink g_Textures;
extern int g_nTextureChanges;
extern RenderStruct *g_pStruct;
// OURS name for the SDK stage update.
inline void d3d_SetCurrentTexture(SharedTexture *pShared, int stage)
{
    RTextureNode *pNode = pShared->m_pRenderData;
    RTexture *pTexture = &pNode->m_Texture;
    g_pBoundTextures[stage]=pTexture;
    if(pNode->m_Texture.m_FrameCode!=g_CurFrameCode)
    {
        dl_Remove(&pNode->m_Link);
        dl_Insert(g_Textures.m_pPrev,&pNode->m_Link);
        g_pStruct->m_Unknown40[0]+=pNode->m_Texture.m_MemoryBytes;
        pNode->m_Texture.m_FrameCode=g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(stage,pNode->m_Texture.m_pD3DTexture);
    g_NormalTextureUScale=pNode->m_Texture.m_UScale;
    g_NormalTextureVScale=pNode->m_Texture.m_VScale;
    ++g_nTextureChanges;
}

// OURS name, same bind as 0x248f0. Here the node comparison, load on cache
// miss (0xc733) and stage update all expand into d3d_DrawParticleSystem.
inline int r_BindSpriteTexture(SharedTexture *pShared)
{
    if(pShared->m_pRenderData)
    {
        if(&pShared->m_pRenderData->m_Texture == g_pBoundTextures[g_NormalTextureStage])
            return 1;
    }
    else if(!d3d_LoadTexture(pShared))
        return 0;
    d3d_SetCurrentTexture(pShared, g_NormalTextureStage);
    return 1;
}
#else
extern int d3d_BindWorldTexture(SharedTexture *, int);
#endif
extern void d3d_SetupTransformation(DVector *, float *, DVector *, DMatrix *);

// OURS names: the texture-inset UVs and the scene colour scales the driver sets for the batch (B2 0x52300..0x52318).
float ours_ParticleUMin, ours_ParticleVMin;
float ours_ParticleUMax, ours_ParticleVMax;
float ours_ParticleSceneRed, ours_ParticleSceneGreen, ours_ParticleSceneBlue;

// The batch helper (B2 0xbd00): mode 1 transforms, culls and clips up to count screen-aligned quads and draws them;
// any other mode only walks the list. Talon batch shape; LT1 transforms through the AppHeaders MatVMul_H /
// MatVMul_InPlace_H inlines, sizes every quad from the system radius and has no per-particle size or alpha.
// Returns the particle after the last one walked. The clips interpolate as t * range + base (the operand order
// that reproduces the native x87 stack order in both images).
static OursParticle *ours_DrawParticleBatch(OursParticleSystemView *object,
    OursParticle *pParticle, uint32 nCount, DMatrix *pMat,
    int nMode, float fRadius)
{
    TLVertex aVerts[128*4];
    TLVertex *pOut;
    TLVertex vert;
    DVector vColor;
    float uMin, vMin, uMax, vMax;
    float fSizeScale;
    uint32 dwAlpha;

    pOut = aVerts;
    vColor.x = (float)object->colorRGBA[0] * ours_ParticleSceneRed;
    vColor.y = (float)object->colorRGBA[1] * ours_ParticleSceneGreen;
    vColor.z = (float)object->colorRGBA[2] * ours_ParticleSceneBlue;
    dwAlpha = (uint32)object->colorRGBA[3] << 24;
    uMin = ours_ParticleUMin;
    vMin = ours_ParticleVMin;
    uMax = ours_ParticleUMax;
    vMax = ours_ParticleVMax;
    fSizeScale = fRadius * g_ViewParams.m_fFovXScale * (float)(g_ViewParams.m_Rect[2] - g_ViewParams.m_Rect[0]);

    if (nMode == 1)
    {
        for (; nCount; --nCount)
        {
            vert.rhw = MatVMul_H(&vert.m_Vec, pMat, &pParticle->position);

            if (vert.m_Vec.z > g_ViewParams.m_NearZ && vert.m_Vec.z < g_ViewParams.m_FarZ &&
                -vert.m_Vec.z < vert.m_Vec.x && vert.m_Vec.x < vert.m_Vec.z && vert.m_Vec.y < vert.m_Vec.z && vert.m_Vec.y > -vert.m_Vec.z)
            {
                float fHalfSize, x0, x1, y0, y1, u0, u1, v0, v1;
                uint32 dwColor;

                vert.rhw = MatVMul_InPlace_H(&g_ViewParams.m_DeviceTimesProjection, &vert.m_Vec);
                fHalfSize = vert.rhw * fSizeScale;
                dwColor = (RoundFloatToInt(vColor.x * pParticle->color.x) << 16) |
                    (RoundFloatToInt(vColor.y * pParticle->color.y) << 8) |
                    RoundFloatToInt(vColor.z * pParticle->color.z) | dwAlpha;

                u0 = uMin;
                v0 = vMin;
                u1 = uMax;
                v1 = vMax;
                x0 = vert.m_Vec.x - fHalfSize;
                x1 = vert.m_Vec.x + fHalfSize;
                y0 = vert.m_Vec.y - fHalfSize;
                y1 = vert.m_Vec.y + fHalfSize;

                if (x0 < g_ViewParams.m_fScreenMinX)
                {
                    u0 = ((g_ViewParams.m_fScreenMinX - x0) / (x1 - x0)) * (uMax - uMin) + uMin;
                    x0 = g_ViewParams.m_fScreenMinX;
                }
                if (y0 < g_ViewParams.m_fScreenMinY)
                {
                    v0 = ((g_ViewParams.m_fScreenMinY - y0) / (y1 - y0)) * (vMax - vMin) + vMin;
                    y0 = g_ViewParams.m_fScreenMinY;
                }
                if (x1 > g_ViewParams.m_fScreenMaxX)
                {
                    u1 = ((g_ViewParams.m_fScreenMaxX - x0) / (x1 - x0)) * (uMax - u0) + u0;
                    x1 = g_ViewParams.m_fScreenMaxX;
                }
                if (y1 > g_ViewParams.m_fScreenMaxY)
                {
                    v1 = ((g_ViewParams.m_fScreenMaxY - y0) / (y1 - y0)) * (vMax - v0) + v0;
                    y1 = g_ViewParams.m_fScreenMaxY;
                }

                pOut[0].m_Vec.x = x0; pOut[0].m_Vec.y = y0; pOut[0].m_Vec.z = vert.m_Vec.z; pOut[0].rhw = vert.rhw; pOut[0].color = dwColor; pOut[0].tu = u0; pOut[0].tv = v0;
                pOut[1].m_Vec.x = x1; pOut[1].m_Vec.y = y0; pOut[1].m_Vec.z = vert.m_Vec.z; pOut[1].rhw = vert.rhw; pOut[1].color = dwColor; pOut[1].tu = u1; pOut[1].tv = v0;
                pOut[2].m_Vec.x = x1; pOut[2].m_Vec.y = y1; pOut[2].m_Vec.z = vert.m_Vec.z; pOut[2].rhw = vert.rhw; pOut[2].color = dwColor; pOut[2].tu = u1; pOut[2].tv = v1;
                pOut[3].m_Vec.x = x0; pOut[3].m_Vec.y = y1; pOut[3].m_Vec.z = vert.m_Vec.z; pOut[3].rhw = vert.rhw; pOut[3].color = dwColor; pOut[3].tu = u0; pOut[3].tv = v1;
                pOut += 4;
            }
            pParticle = pParticle->next;
        }

        if (pOut != aVerts)
        {
            int nVerts = pOut - aVerts;
            int nQuads = nVerts >> 2;

            g_nParticlesDrawn += nQuads;
            g_pD3DDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0x1c4, aVerts, nVerts,
                g_ParticleIndices.GetArray(), nQuads * 6, 0x1c);
        }
    }
    return pParticle;
}

// Draws a system's particles through the batch helper, 128 at a time (the remainder last). Inlined into both
// driver passes (Jupiter d3d_DrawParticles shape).
static void ours_DrawParticles(OursParticleSystemView *pSystem, DMatrix *pMat, int nMode, float fRadius)
{
    OursParticle *pParticle;
    int nBatches, nRest;
    int i;

    nBatches = pSystem->particleCount / 128;
    nRest = pSystem->particleCount - nBatches * 128;
    pParticle = pSystem->firstParticle;
    for (i = 0; i < nBatches; i++)
        pParticle = ours_DrawParticleBatch(pSystem, pParticle, 128, pMat, nMode, fRadius);
    if (nRest)
        ours_DrawParticleBatch(pSystem, pParticle, nRest, pMat, nMode, fRadius);
}

// B2 d3d.ren 0x0aef0. Binds the system texture (the texture-inset UVs), or unbinds the stage (the d3d_DisableTexture
// body, inline here as in the other draw units) and zeroes them; draws the particles lit by the frame light scale;
// with flag 2 also projects them along world Y onto the polygon plane found up to 200 units below the system and
// draws that shadow in mode 2 (radius 1, black). The texture pointer is held in a local (native reads it once).
void d3d_DrawParticleSystem(LTObject *objectTag)
{
    CountAdder cTimer(g_pSceneDesc->m_pTicks_Render_ParticleSystems);
    OursParticleSystemView *pSystem = (OursParticleSystemView *)objectTag;
    SharedTexture *pSharedTexture;
    RTexture *pTexture;
    DMatrix mProjection;
    DMatrix mObject;
    DVector vPos;
    DVector vTo;
    DVector vHit;
    DPlane plane;
    DMatrix mTemp;
    DMatrix mFull;

    pSharedTexture = pSystem->texture;
#ifdef D3D_SDK242
    if (pSharedTexture && r_BindSpriteTexture(pSharedTexture))
#else
    if (pSharedTexture && d3d_BindWorldTexture(pSharedTexture, g_NormalTextureStage))
#endif
    {
#ifdef D3D_SDK242
        ours_ParticleUMin = g_NormalTextureUScale * 2.0f;
        pTexture = g_pBoundTextures[g_NormalTextureStage];
        ours_ParticleUMax = ((float)(uint32)pTexture->m_pNode->m_Width - 2.0f) * g_NormalTextureUScale;
        ours_ParticleVMin = g_NormalTextureVScale * 2.0f;
        ours_ParticleVMax = ((float)(uint32)pTexture->m_pNode->m_Height - 2.0f) * g_NormalTextureVScale;
#else
        ours_ParticleUMin = g_TextureUVScale[0][0] * 2.0f;
        pTexture = g_pBoundTextures[g_NormalTextureStage];
        ours_ParticleUMax = ((float)(uint32)pTexture->m_pNode->m_Width - 2.0f) * g_TextureUVScale[0][0];
        ours_ParticleVMin = g_TextureUVScale[0][1] * 2.0f;
        ours_ParticleVMax = ((float)(uint32)pTexture->m_pNode->m_Height - 2.0f) * g_TextureUVScale[0][1];
#endif
    }
    else
    {
        ours_ParticleUMin = ours_ParticleVMin = ours_ParticleUMax = ours_ParticleVMax = 0.0f;
        if (g_pBoundTextures[g_NormalTextureStage])
        {
            g_pD3DDevice->SetTexture(0, 0);
            g_pBoundTextures[g_NormalTextureStage] = 0;
        }
    }

    d3d_SetupTransformation(&pSystem->position, pSystem->rotation, &pSystem->scale, &mObject);
    MatMul(&mFull, &g_ViewParams.m_mView, &mObject);

    vPos = pSystem->position;
    ours_ParticleSceneRed = g_FrameLightScaleNormalized.x;
    ours_ParticleSceneGreen = g_FrameLightScaleNormalized.y;
    ours_ParticleSceneBlue = g_FrameLightScaleNormalized.z;

    ours_DrawParticles(pSystem, &mFull, 1, pSystem->particleRadius);

    if (pSystem->particleFlags & 2)
    {
        vTo.x = vPos.x;
        vTo.y = vPos.y - 200.0f;
        vTo.z = vPos.z;
        if (ours_QueryWorldNode_00c390(g_pWorldBsp->m_pRootNode, &vPos, &vTo, &vHit,
                (OursModelPlaneHit *)&plane, 0))
        {
            // Project along world Y onto n.p = d: (n.y * I) - (0,1,0,0) * (n.x, n.y, n.z, -d).
            MAT_SET(mProjection,
                plane.m_Normal.y, 0.0f, 0.0f, 0.0f,
                -plane.m_Normal.x, 0.0f, -plane.m_Normal.z, plane.m_Dist,
                0.0f, 0.0f, plane.m_Normal.y, 0.0f,
                0.0f, 0.0f, 0.0f, plane.m_Normal.y);
            ours_ParticleSceneBlue = ours_ParticleSceneGreen = ours_ParticleSceneRed = 0.0f;

            MatMul(&mTemp, &g_ViewParams.m_mView, &mProjection);
            MatMul(&mProjection, &mTemp, &mObject);

            ours_DrawParticles(pSystem, &mProjection, 2, 1.0f);
        }
    }
}
