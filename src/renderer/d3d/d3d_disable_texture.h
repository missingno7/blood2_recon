#ifndef D3D_DISABLE_TEXTURE_H
#define D3D_DISABLE_TEXTURE_H

#include "d3d_device.h"
#include "d3d_texture.h"

// Unbind the normal texture stage. Shogo retains r_DisableTexture in glx.ren and on Mac.
// Blood II 2.1 0x19210 and SDK 24.2a 0x248a0.
inline void r_DisableTexture()
{
    if(g_CurTex[g_NormalTextureStage])
    {
        g_pD3DDevice->SetTexture(0, 0);
        g_CurTex[g_NormalTextureStage] = 0;
    }
}

#endif
