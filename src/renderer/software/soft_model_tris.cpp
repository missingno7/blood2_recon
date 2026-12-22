// Soft 2.1, 15f70 / 18130 / 19830. Shogo ELF names. OURS locals and layout.
// Shogo Mac SW-Renderer 10584 and 11260 show the same projected triangle,
// mixed-plane clipping, and fan submission through CPolyRasterize::DrawTriangle.
// The first two triangles per LOD are skipped along with six UV pairs.
#include "soft_model.h"
#include "soft_polyraster.h"

uint8 *g_pTextureBytes;
int g_TextureWidth, g_TextureHeight;
float g_TextureUMul, g_TextureVMul;

#define R_CLIPPOLY_TEMPLATE
#include "d3d_clipper.h"
#undef R_CLIPPOLY_TEMPLATE
#include "lt1_project_vertex.h"
#include "matrix_ops.h"

// The common classification routine also has a separately verified copy.
// The inline definition emits the 17db0 copy between the two draw routines.
inline int r_GetTriClipStatus(uint32, uint32 *, TLVertex *, TLVertex *, TLVertex *);
#include "../d3d/d3d_model_shadow_no_clip.cpp"

// Shared facing calculation and SDK bias projection from d3d_model_draw.cpp.
// The two area tests reuse the same three reciprocals and vectors.
#define CALC_TRI_FACING(pV0, pV1, pV2) \
	rhw[0] = 1.0f / (pV0)->m_Vec.z; \
	rhw[1] = 1.0f / (pV1)->m_Vec.z; \
	rhw[2] = 1.0f / (pV2)->m_Vec.z; \
	pt.x = (pV0)->m_Vec.x * rhw[0]; \
	pt.y = (pV0)->m_Vec.y * rhw[0]; \
	vec1.x = (pV1)->m_Vec.x * rhw[1] - pt.x; \
	vec1.y = (pV1)->m_Vec.y * rhw[1] - pt.y; \
	vec2.x = (pV2)->m_Vec.x * rhw[2] - pt.x; \
	vec2.y = (pV2)->m_Vec.y * rhw[2] - pt.y;

#define TRI_FACING() (vec1.y * vec2.x - vec1.x * vec2.y)

template<class V, class TC>
inline void r_ProjectWithBias2(V *dest, DVector *source, float bias, TC *coords)
{
    float w, z;
    DVector v;
    w = 1.0f / (
        source->x * g_ViewParams.m_DeviceTimesProjection.m[3][0] +
        source->y * g_ViewParams.m_DeviceTimesProjection.m[3][1] +
        source->z * g_ViewParams.m_DeviceTimesProjection.m[3][2] +
        g_ViewParams.m_DeviceTimesProjection.m[3][3]);
    v.x = w * (
        source->x * g_ViewParams.m_DeviceTimesProjection.m[0][0] +
        source->y * g_ViewParams.m_DeviceTimesProjection.m[0][1] +
        source->z * g_ViewParams.m_DeviceTimesProjection.m[0][2] +
        g_ViewParams.m_DeviceTimesProjection.m[0][3]);
    v.y = w * (
        source->x * g_ViewParams.m_DeviceTimesProjection.m[1][0] +
        source->y * g_ViewParams.m_DeviceTimesProjection.m[1][1] +
        source->z * g_ViewParams.m_DeviceTimesProjection.m[1][2] +
        g_ViewParams.m_DeviceTimesProjection.m[1][3]);
    z = source->z + bias;
    w = 1.0f / (
        source->x * g_ViewParams.m_DeviceTimesProjection.m[3][0] +
        source->y * g_ViewParams.m_DeviceTimesProjection.m[3][1] +
        z * g_ViewParams.m_DeviceTimesProjection.m[3][2] +
        g_ViewParams.m_DeviceTimesProjection.m[3][3]);
    v.z = w * (
        source->x * g_ViewParams.m_DeviceTimesProjection.m[2][0] +
        source->y * g_ViewParams.m_DeviceTimesProjection.m[2][1] +
        z * g_ViewParams.m_DeviceTimesProjection.m[2][2] +
        g_ViewParams.m_DeviceTimesProjection.m[2][3]);
    dest->rhw = w;
    VEC_COPY(dest->m_Vec, v);
    TC::HandleTCoords(dest);
}

template<class V>
inline void r_ProjectWithBias(V *dest, DVector *source, float bias)
{
    r_ProjectWithBias2(dest, source, bias, (TCoord_NoTranslate*)NULL);
}

void r_DrawModelTrisBiased(int mode, int flags)
{
    TLVertex *v[3], *out[3];
    float rhw[3];
    DVector pt, vec1, vec2;
    TLVertex projected[3];
    TLVertex *pClip;
    int nClip;
    uint32 clipMask;

    if(!g_pCurrentTexture || !g_pCurrentTexture->m_pTexture)
        return;

    g_pTextureBytes = g_pCurrentTexture->m_pTexture->m_Mips[g_pCurrentTexture->m_MipLevel].m_pData;
    g_TextureWidth = g_pCurrentTexture->m_pTexture->m_Mips[g_pCurrentTexture->m_MipLevel].m_Width;
    g_TextureHeight = g_pCurrentTexture->m_pTexture->m_Mips[g_pCurrentTexture->m_MipLevel].m_Height;
    g_TextureUMul = g_TextureWidth * 65536.0f;
    g_TextureVMul = g_TextureHeight * 65536.0f;
    g_polyRasterize.SetTexture(g_pCurrentTexture);
    g_polyRasterize.SetAlpha(g_pInstance->m_ColorA);

    out[0] = &projected[0];
    out[1] = &projected[1];
    out[2] = &projected[2];
    TLVertex **map = (TLVertex **)g_PseudoIndices;
    UVPair_t *uv = g_pModel->m_FaceUVs + 6*g_LodNum;
    ModelTri *tri = g_pModel->m_Faces + 2*g_LodNum;
    int count = g_pModel->m_nFaces - 2*g_LodNum;
    while(count--)
    {
        if(((signed char *)g_VisibleNodes)[tri->m_iNode])
        {
            v[0] = map[tri->m_Indices[0]];
            v[1] = map[tri->m_Indices[1]];
            v[2] = map[tri->m_Indices[2]];
            int status = r_GetTriClipStatus(g_ClipMask, &clipMask, v[0], v[1], v[2]);
            if(status == 0)
            {
                CALC_TRI_FACING(v[0], v[1], v[2])
                if(TRI_FACING() > 0.0f)
                {
                    TLVertex *src = v[0];
                    r_ProjectWithBias(&projected[0], &src->m_Vec, 7.0f);
                    projected[0].color = src->color;
                    src = v[1];
                    r_ProjectWithBias(&projected[1], &src->m_Vec, 7.0f);
                    projected[1].color = src->color;
                    src = v[2];
                    r_ProjectWithBias(&projected[2], &src->m_Vec, 7.0f);
                    projected[2].color = src->color;
                    g_polyRasterize.DrawTriangle(out, uv);
                }
            }
            else if(status == 2)
            {
                projected[0].m_Vec = v[0]->m_Vec;
                projected[0].color = v[0]->color;
                projected[0].tu = uv[0].u;
                projected[0].tv = uv[0].v;
                projected[1].m_Vec = v[1]->m_Vec;
                projected[1].color = v[1]->color;
                projected[1].tu = uv[1].u;
                projected[1].tv = uv[1].v;
                projected[2].m_Vec = v[2]->m_Vec;
                projected[2].color = v[2]->color;
                projected[2].tu = uv[2].u;
                projected[2].tv = uv[2].v;
                pClip = projected;
                nClip = 3;
                if(r_ClipPoly(clipMask, &pClip, &nClip))
                {
                    CALC_TRI_FACING(&pClip[0], &pClip[1], &pClip[2])
                    if(TRI_FACING() > 0.0f)
                    {
                        TLVertex *end = &pClip[nClip];
                        for(TLVertex *p = pClip; p < end; ++p)
                        {
                            DVector vTemp = p->m_Vec;
                            r_ProjectWithBias(p, &vTemp, 7.0f);
                        }
                        --nClip;
                        // Advance to the next fan edge before drawing (1961c, 1965a).
                        for(int i=1; i < nClip;)
                        {
                            TLVertex *fan[3];
                            UVPair_t fanUV[3];
                            fan[0] = &pClip[0];
                            fanUV[0].u = fan[0]->tu;
                            fanUV[0].v = fan[0]->tv;
                            fan[1] = &pClip[i];
                            fanUV[1].u = fan[1]->tu;
                            fanUV[1].v = fan[1]->tv;
                            fan[2] = &pClip[++i];
                            fanUV[2].u = fan[2]->tu;
                            fanUV[2].v = fan[2]->tv;
                            g_polyRasterize.DrawTriangle(fan, fanUV);
                        }
                    }
                }
            }
        }
        uv += 3;
        ++tri;
    }
}

// Mac 0x1169c calls r_ProjectPoints, then 0x117a4 forwards to the TC specialization.
template<class V>
inline void r_ProjectPoint(V *p)
{
    ProjectVertexToScreen(p, &g_ViewParams);
}

template<class V, class TC>
inline void r_ProjectPoints3(V *p, int n, TC *coords)
{
    for(; n; --n, ++p)
    {
        r_ProjectPoint(p);
        TC::HandleTCoords(p);
    }
}

template<class V>
inline void r_ProjectPoints(V *p, int n)
{
    r_ProjectPoints3(p, n, (TCoord_NoTranslate *)NULL);
}

void r_DrawModelTrisClipped(int mode, int flags)
{
    TLVertex *v[3], *out[3];
    float rhw[3];
    DVector pt, vec1, vec2;
    TLVertex projected[3];
    TLVertex *pClip;
    int nClip;
    uint32 clipMask;

    if(!g_pCurrentTexture || !g_pCurrentTexture->m_pTexture)
        return;

    g_pTextureBytes = g_pCurrentTexture->m_pTexture->m_Mips[g_pCurrentTexture->m_MipLevel].m_pData;
    g_TextureWidth = g_pCurrentTexture->m_pTexture->m_Mips[g_pCurrentTexture->m_MipLevel].m_Width;
    g_TextureHeight = g_pCurrentTexture->m_pTexture->m_Mips[g_pCurrentTexture->m_MipLevel].m_Height;
    g_TextureUMul = g_TextureWidth * 65536.0f;
    g_TextureVMul = g_TextureHeight * 65536.0f;
    g_polyRasterize.SetTexture(g_pCurrentTexture);
    g_polyRasterize.SetAlpha(g_pInstance->m_ColorA);

    out[0] = &projected[0];
    out[1] = &projected[1];
    out[2] = &projected[2];
    TLVertex **map = (TLVertex **)g_PseudoIndices;
    UVPair_t *uv = g_pModel->m_FaceUVs + 6*g_LodNum;
    ModelTri *tri = g_pModel->m_Faces + 2*g_LodNum;
    int count = g_pModel->m_nFaces - 2*g_LodNum;
    while(count--)
    {
        if(((signed char *)g_VisibleNodes)[tri->m_iNode])
        {
            v[0] = map[tri->m_Indices[0]];
            v[1] = map[tri->m_Indices[1]];
            v[2] = map[tri->m_Indices[2]];
            int status = r_GetTriClipStatus(g_ClipMask, &clipMask, v[0], v[1], v[2]);
            if(status == 0)
            {
                CALC_TRI_FACING(v[0], v[1], v[2])
                if(TRI_FACING() > 0.0f)
                {
                    TLVertex *src = v[0];
                    projected[0].rhw = MatVMul_H(&projected[0].m_Vec, &g_ViewParams.m_DeviceTimesProjection, &src->m_Vec);
                    projected[0].color = src->color;
                    src = v[1];
                    projected[1].rhw = MatVMul_H(&projected[1].m_Vec, &g_ViewParams.m_DeviceTimesProjection, &src->m_Vec);
                    projected[1].color = src->color;
                    src = v[2];
                    projected[2].rhw = MatVMul_H(&projected[2].m_Vec, &g_ViewParams.m_DeviceTimesProjection, &src->m_Vec);
                    projected[2].color = src->color;
                    g_polyRasterize.DrawTriangle(out, uv);
                }
            }
            else if(status == 2)
            {
                projected[0].m_Vec = v[0]->m_Vec;
                projected[0].color = v[0]->color;
                projected[0].tu = uv[0].u;
                projected[0].tv = uv[0].v;
                projected[1].m_Vec = v[1]->m_Vec;
                projected[1].color = v[1]->color;
                projected[1].tu = uv[1].u;
                projected[1].tv = uv[1].v;
                projected[2].m_Vec = v[2]->m_Vec;
                projected[2].color = v[2]->color;
                projected[2].tu = uv[2].u;
                projected[2].tv = uv[2].v;
                pClip = projected;
                nClip = 3;
                if(r_ClipPoly(clipMask, &pClip, &nClip))
                {
                    CALC_TRI_FACING(&pClip[0], &pClip[1], &pClip[2])
                    if(TRI_FACING() > 0.0f)
                    {
                        r_ProjectPoints(pClip, nClip);
                        --nClip;
                        // Advance to the next fan edge before drawing (1961c, 1965a).
                        for(int i=1; i < nClip;)
                        {
                            TLVertex *fan[3];
                            UVPair_t fanUV[3];
                            fan[0] = &pClip[0];
                            fanUV[0].u = fan[0]->tu;
                            fanUV[0].v = fan[0]->tv;
                            fan[1] = &pClip[i];
                            fanUV[1].u = fan[1]->tu;
                            fanUV[1].v = fan[1]->tv;
                            fan[2] = &pClip[++i];
                            fanUV[2].u = fan[2]->tu;
                            fanUV[2].v = fan[2]->tv;
                            g_polyRasterize.DrawTriangle(fan, fanUV);
                        }
                    }
                }
            }
        }
        uv += 3;
        ++tri;
    }
}

void r_DrawModelTrisUnclipped(int mode, int flags)
{
    TLVertex *v[3];
    if(!g_pCurrentTexture || !g_pCurrentTexture->m_pTexture)
        return;

    g_pTextureBytes = g_pCurrentTexture->m_pTexture->m_Mips[g_pCurrentTexture->m_MipLevel].m_pData;
    g_TextureWidth = g_pCurrentTexture->m_pTexture->m_Mips[g_pCurrentTexture->m_MipLevel].m_Width;
    g_TextureHeight = g_pCurrentTexture->m_pTexture->m_Mips[g_pCurrentTexture->m_MipLevel].m_Height;
    g_TextureUMul = g_TextureWidth * 65536.0f;
    g_TextureVMul = g_TextureHeight * 65536.0f;
    g_polyRasterize.SetTexture(g_pCurrentTexture);
    g_polyRasterize.SetAlpha(g_pInstance->m_ColorA);

    ModelTri *tri = g_pModel->m_Faces + 2*g_LodNum;
    UVPair_t *uv = g_pModel->m_FaceUVs + 6*g_LodNum;
    TLVertex **map = (TLVertex **)g_PseudoIndices;
    int count = g_pModel->m_nFaces - 2*g_LodNum;
    while(count--)
    {
        if(((signed char *)g_VisibleNodes)[tri->m_iNode])
        {
            v[0] = map[tri->m_Indices[0]];
            v[1] = map[tri->m_Indices[1]];
            v[2] = map[tri->m_Indices[2]];
            if((v[1]->m_Vec.x-v[0]->m_Vec.x)*(v[2]->m_Vec.y-v[0]->m_Vec.y) -
               (v[1]->m_Vec.y-v[0]->m_Vec.y)*(v[2]->m_Vec.x-v[0]->m_Vec.x) > 1.5f)
                g_polyRasterize.DrawTriangle(v,uv);
        }
        uv += 3;
        ++tri;
    }
}
