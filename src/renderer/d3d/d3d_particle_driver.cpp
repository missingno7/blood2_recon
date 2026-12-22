// The LT1 particle-system unit: B2 d3d.ren 0x0aef0..0x0c376 (r_DrawParticleSystem 0xaef0, its batch helper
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
#include "d3d_texture_types.h"
#include "r_scene.h"
#include "r_world_bsp.h"
#include "r_object_queues.h"
#include "r_world.h"
#include "d3d_texture.h"
#include "r_frame.h"
#include "matrix_ops.h"
#include "3d_ops.h"
#include "counter.h"
#define ASSERT(exp)
#include "Dynarray.h"

class DObject;
struct WorldBsp_t;
struct Node_t;
struct SharedTexture;
struct RTexture_t;
#include "lt1_particle.h"
#include "client_de.h"      // PS_SHADOWS
#include "lt1_segment_query.h"

// Measured subset of common_draw.cpp's ViewParams_t (the view matrices named as there).

// Partial views of the scene description (the Talon SceneDesc_t tick field), the bound texture (layouts from
// d3d_texture.cpp: 2.1 RTexture_t +0x18 points to itself, the SDK one to its cache node) and the world tree root.
#ifdef D3D_SDK242
// Same SDK node and texture as d3d_polygrid_queues.cpp. The particle path reads
// back the node at texture +0x18 for its width and height (node +0xc/+0xe).
#else
#endif

typedef char OursParticleRectOffset[(offsetof(ViewParams_t,m_Rect)==0x1c)?1:-1];
typedef char OursParticleNearOffset[(offsetof(ViewParams_t,m_NearZ)==0x88)?1:-1];
typedef char OursParticleViewOffset[(offsetof(ViewParams_t,m_mView)==0x11c)?1:-1];
typedef char OursParticleDeviceMatrixOffset[(offsetof(ViewParams_t,m_DeviceTimesProjection)==0x15c)?1:-1];
typedef char OursParticleVertexSize[(sizeof(TLVertex)==0x20)?1:-1];
typedef char OursParticleSceneTicksOffset[(offsetof(SceneDesc_t,m_pTicks_Render_ParticleSystems)==0x14)?1:-1];
typedef char OursParticleTextureNodeOffset[(offsetof(RTexture_t,m_pData)==0x18)?1:-1];
typedef char OursParticleRootOffset[(offsetof(WorldBsp_t,m_RootNode)==0x44)?1:-1];

extern DVector g_GlobalLightScaleOver255;
extern CMoArray<WORD> g_ParticleIndices;        // B2 +0x536e0

#ifdef D3D_SDK242
// OURS name for the SDK stage update.
inline void d3d_SetCurrentTexture(SharedTexture *pShared, int stage)
{
    RTextureNode *pNode = pShared->m_pRenderData;
    RTexture_t *pTexture = &pNode->m_Tex;
    g_CurTex[stage]=pTexture;
    if(pNode->m_Tex.m_FrameCode!=g_CurFrameCode)
    {
        dl_Remove(&pNode->m_Link);
        dl_Insert(g_Textures.m_pPrev,&pNode->m_Link);
        g_pStruct->m_SceneMemory[0]+=pNode->m_Tex.m_MemoryUse;
        pNode->m_Tex.m_FrameCode=g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(stage,pNode->m_Tex.m_pD3DTexture);
    g_NormalTextureUScale=pNode->m_Tex.m_UScale;
    g_NormalTextureVScale=pNode->m_Tex.m_VScale;
    ++g_nTextureChanges;
}

// OURS name, same bind as 0x248f0. Here the node comparison, load on cache
// miss (0xc733) and stage update all expand into r_DrawParticleSystem.
inline int r_BindSpriteTexture(SharedTexture *pShared)
{
    if(pShared->m_pRenderData)
    {
        if(&pShared->m_pRenderData->m_Tex == g_CurTex[g_NormalTextureStage])
            return 1;
    }
    else if(!r_InternalSetTexture(pShared))
        return 0;
    d3d_SetCurrentTexture(pShared, g_NormalTextureStage);
    return 1;
}
#else
#endif
#include "r_object_transform.h"

// OURS names: the texture-inset UVs and the scene colour scales the driver sets for the batch (B2 0x52300..0x52318).
float g_ParticleLeft, g_ParticleTop;
float g_ParticleRight, g_ParticleBottom;
DVector g_ParticleColorScale;

// The batch helper (B2 0xbd00): mode 1 transforms, culls and clips up to count screen-aligned quads and draws them;
// any other mode only walks the list. Talon batch shape; LT1 transforms through the AppHeaders MatVMul_H /
// MatVMul_InPlace_H inlines, sizes every quad from the system radius and has no per-particle size or alpha.
// Returns the particle after the last one walked. The clips interpolate as t * range + base (the operand order
// that reproduces the native x87 stack order in both images).
static PSParticle_t *r_DrawParticleBatch(ParticleSystem_t *object,
    PSParticle_t *pParticle, uint32 nCount, DMatrix *pMat,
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
    vColor.x = (float)object->m_ColorR * g_ParticleColorScale.x;
    vColor.y = (float)object->m_ColorG * g_ParticleColorScale.y;
    vColor.z = (float)object->m_ColorB * g_ParticleColorScale.z;
    dwAlpha = (uint32)object->m_ColorA << 24;
    uMin = g_ParticleLeft;
    vMin = g_ParticleTop;
    uMax = g_ParticleRight;
    vMax = g_ParticleBottom;
    fSizeScale = fRadius * g_ViewParams.m_fFovXScale * (float)(g_ViewParams.m_Rect[2] - g_ViewParams.m_Rect[0]);

    if (nMode == 1)
    {
        for (; nCount; --nCount)
        {
            vert.rhw = MatVMul_H(&vert.m_Vec, pMat, &pParticle->m_Pos);

            if (vert.m_Vec.z > g_ViewParams.m_NearZ && vert.m_Vec.z < g_ViewParams.m_FarZ &&
                -vert.m_Vec.z < vert.m_Vec.x && vert.m_Vec.x < vert.m_Vec.z && vert.m_Vec.y < vert.m_Vec.z && vert.m_Vec.y > -vert.m_Vec.z)
            {
                float fHalfSize, x0, x1, y0, y1, u0, u1, v0, v1;
                uint32 dwColor;

                vert.rhw = MatVMul_InPlace_H(&g_ViewParams.m_DeviceTimesProjection, &vert.m_Vec);
                fHalfSize = vert.rhw * fSizeScale;
                dwColor = (RoundFloatToInt(vColor.x * pParticle->m_Color.x) << 16) |
                    (RoundFloatToInt(vColor.y * pParticle->m_Color.y) << 8) |
                    RoundFloatToInt(vColor.z * pParticle->m_Color.z) | dwAlpha;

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
            pParticle = (PSParticle_t *)pParticle->m_pNext;
        }

        if (pOut != aVerts)
        {
            int nVerts = pOut - aVerts;
            int nQuads = nVerts >> 2;

            g_nParticlesDrawn += nQuads;
            g_pD3DDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, aVerts, nVerts,
                g_ParticleIndices.GetArray(), nQuads * 6,
                D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
        }
    }
    return pParticle;
}

#include "r_particle_draw.h"
