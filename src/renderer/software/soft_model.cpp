// Soft 2.1 0x15d30..0x15e80. Shogo soft.ren names and argument lists.
// The meaning of the second draw argument is provisional.
#include "soft_model.h"
#include "d3d_clip_state.h"

extern float g_DistToModel;
extern int g_CV_TextureModels;
extern float g_ModelDists[3];
extern int g_nStippleShift;
int d3d_SetTexture(SharedTexture *, int, int);
void r_DrawModelTrisBiased(int, int);
void r_DrawModelTrisClipped(int, int);
void r_DrawModelTrisUnclipped(int, int);

void r_SetModelTextureInfo(float distance, int *mode)
{
    SharedTexture *texture = g_pInstance->m_pSkin;
    if(texture && g_CV_TextureModels && (g_ModelHookData.flags & 1))
    {
        distance += g_pModel->m_MipmapDistanceAdd;
        int level;
        if(distance > g_ModelDists[2]) level = 3;
        else if(distance > g_ModelDists[1]) level = 2;
        else if(distance > g_ModelDists[0]) level = 1;
        else level = 0;
        d3d_SetTexture(texture, 4, level);
    }
}

void r_DoModelDrawing(DMatrix *transform)
{
    int mode = 0;
    r_SetModelTextureInfo(g_DistToModel, &mode);
    g_nStippleShift = !g_nStippleShift;
    if(g_ModelHookData.objectFlags & 0x40)
        r_DrawModelTrisBiased(mode, 0);
    else if(g_ClipMask & 0x3f)
        r_DrawModelTrisClipped(mode, 0);
    else
        r_DrawModelTrisUnclipped(mode, 0);
    if(g_ModelHookData.objectFlags & 0x40)
        g_ViewParams.m_NearZ = 7.0f;
}
