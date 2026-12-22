// Soft 2.1, 0x19830. Shogo ELF name. Field names and triangle layout inferred.
// The first two triangles per LOD are skipped along with six UV pairs.
#include "soft_model.h"
#include "soft_polyraster.h"

uint8 *g_pTextureBytes;
int g_TextureWidth, g_TextureHeight;
float g_TextureUMul, g_TextureVMul;

void r_DrawModelTrisUnclipped(int mode, int flags)
{
    TLVertex *v[3];
    if(!g_pCurTexture || !g_pCurTexture->m_pTexture)
        return;

    g_pTextureBytes = g_pCurTexture->m_pTexture->m_Mips[g_pCurTexture->m_MipLevel].m_pData;
    g_TextureWidth = g_pCurTexture->m_pTexture->m_Mips[g_pCurTexture->m_MipLevel].m_Width;
    g_TextureHeight = g_pCurTexture->m_pTexture->m_Mips[g_pCurTexture->m_MipLevel].m_Height;
    g_TextureUMul = g_TextureWidth * 65536.0f;
    g_TextureVMul = g_TextureHeight * 65536.0f;
    g_polyRasterize.SetTexture(g_pCurTexture);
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
               (v[2]->m_Vec.x-v[0]->m_Vec.x)*(v[1]->m_Vec.y-v[0]->m_Vec.y) > 1.5f)
                g_polyRasterize.DrawTriangle(v,uv);
        }
        uv += 3;
        ++tri;
    }
}
