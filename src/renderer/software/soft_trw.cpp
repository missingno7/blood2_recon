// ELF 293. The alpha scale at 64054 and the depth multiplier at 64058
// follow a fresh 1.0 at 64050. The flat callback uses 64030 for depth.
#include "soft_raster.h"
#include "soft_stipple.h"
#include "r_tl_vertex.h"
#include "soft_spans.h"

extern CSWStipple g_stipple;
extern uint32 g_TileOffsets[15][256],g_TileRowOffsets[256];

// UNPROVEN. Each 16-pixel interval shares a reciprocal at either end.
// Stippled spans advance the shade per pixel. Solid spans use two
// eight-pixel palette runs, then a single palette for the tail.
void r_DrawTRW(EdgeCoord_t *edges,int start,int end,WORD color,uint8 alpha,int shift,ScanInfo_t *info)
{
    float ours_dwdx=info->ours_dwdx, ours_dw16=info->ours_dw16, ours_dwdy=info->ours_dwdy;
    float z0=info->z0, dzdy=info->dzdy, dzdx=info->dzdx;
    float ours_w0=info->ours_w0;
    float ours_dudx=info->ours_dudx, ours_dudy=info->ours_dudy, ours_u0=info->ours_u0;
    float ours_dvdx=info->ours_dvdx, ours_dvdy=info->ours_dvdy, ours_v0=info->ours_v0;
    float ours_du16=info->ours_du16, ours_dv16=info->ours_dv16;
    uint32 step=info->step;
    if(!g_pCurTexture || !g_pCurTexture->m_pTexture) return;
    SoftTexture_t *ours_texture=g_pCurTexture->m_pTexture;
    SoftMip *pMipData=&ours_texture->m_Mips[g_pCurTexture->m_MipLevel];
    WORD *ours_palette=(WORD *)ours_texture->m_pPalette;
    uint32 ours_xmask=pMipData->m_Width-1, ours_ymask=pMipData->m_Height-1;
    uint8 *ours_texels=pMipData->m_pData;
    uint32 *ours_rows=g_TileOffsets[g_nShiftTable[pMipData->m_Width * 4]];
    int stippled=0;
    if(shift)
    {
        alpha=(uint8)(alpha*(ours_texture->m_AlphaRef*(1.0f/15.0f)));
        if(alpha<255)
        {
            stippled=1;
            g_stipple.SetAlpha(alpha);
        }
    }

    EdgeCoord_t *edge=edges+start*2;
    for(int y=start;y<end;edge+=2,++y)
    {
        int left=(int)edge[0].x, right=(int)edge[1].x;
        int Width=right-left;
        if(Width<=0) continue;

        float ours_inv=1.0f/(edge[1].x-edge[0].x);
        uint32 z=(uint32)((left*dzdx+z0+y*dzdy)*4294901760.0f);
        uint32 *depth=g_pZbuffer+(y*g_ZBPitchDWords+left);
        WORD *pixel=(WORD *)g_pScreenBytes+(y*g_ScreenPitchWords+left);
        int ours_shade=(int)(edge[0].ours_shade*2048.0f);
        int ours_ds=(int)((edge[1].ours_shade-edge[0].ours_shade)*ours_inv*2048.0f);
        int ours_ds8=ours_ds<<3;
        float ours_w=left*ours_dwdx+ours_w0+y*ours_dwdy;
        float ours_u=left*ours_dudx+ours_u0+y*ours_dudy;
        float ours_v=left*ours_dvdx+ours_v0+y*ours_dvdy;
        float ours_recip=65536.0f/ours_w;
        int U=(int)(ours_u*ours_recip), V=(int)(ours_v*ours_recip);
        ours_w+=ours_dw16;
        ours_u+=ours_du16;
        ours_v+=ours_dv16;
        ours_recip=65536.0f/ours_w;
        int DeltaU=((int)(ours_u*ours_recip)-U)>>4;
        int DeltaV=((int)(ours_v*ours_recip)-V)>>4;
        int Subdivisions=Width>>4, WidthMod=Width&15;
        if(stippled)
        {
            g_stipple.SetScanLine(y);
            int x=left;
            while(Subdivisions--)
            {
                ours_w+=ours_dw16;
                ours_recip=65536.0f/ours_w;
                for(int i=16;i;--i)
                {
                    if(z<*depth && g_stipple.IsPointOn(x))
                    {
                        *depth=z;
                        uint32 ours_texel=ours_texels[g_TileRowOffsets[(U>>16)&ours_xmask]+ours_rows[(V>>16)&ours_ymask]];
                        *pixel=ours_palette[((ours_shade>>14)<<8)+ours_texel];
                    }
                    ++x; ours_shade+=ours_ds; z+=step; U+=DeltaU; V+=DeltaV;
                    ++pixel; ++depth;
                }
                ours_u+=ours_du16;
                ours_v+=ours_dv16;
                DeltaU=((int)(ours_u*ours_recip)-U)>>4;
                DeltaV=((int)(ours_v*ours_recip)-V)>>4;
            }
            while(WidthMod--)
            {
                if(z<*depth && g_stipple.IsPointOn(x))
                {
                    *depth=z;
                    uint32 ours_texel=ours_texels[g_TileRowOffsets[(U>>16)&ours_xmask]+ours_rows[(V>>16)&ours_ymask]];
                    *pixel=ours_palette[((ours_shade>>14)<<8)+ours_texel];
                }
                ++x; ours_shade+=ours_ds; z+=step; U+=DeltaU; V+=DeltaV;
                ++pixel; ++depth;
            }
        }
        else
        {
            while(Subdivisions--)
            {
                ours_w+=ours_dw16;
                ours_recip=65536.0f/ours_w;
                WORD *ours_light=ours_palette+((ours_shade>>14)<<8);
                int i;
                for(i=8;i;--i)
                {
                    if(z<*depth)
                    {
                        *depth=z;
                        *pixel=ours_light[ours_texels[g_TileRowOffsets[(U>>16)&ours_xmask]+ours_rows[(V>>16)&ours_ymask]]];
                    }
                    z+=step; U+=DeltaU; V+=DeltaV;
                    ++pixel; ++depth;
                }
                ours_shade+=ours_ds8;
                ours_light=ours_palette+((ours_shade>>14)<<8);
                for(i=8;i;--i)
                {
                    if(z<*depth)
                    {
                        *depth=z;
                        *pixel=ours_light[ours_texels[g_TileRowOffsets[(U>>16)&ours_xmask]+ours_rows[(V>>16)&ours_ymask]]];
                    }
                    z+=step; U+=DeltaU; V+=DeltaV;
                    ++pixel; ++depth;
                }
                ours_shade+=ours_ds8;
                ours_u+=ours_du16;
                ours_v+=ours_dv16;
                DeltaU=((int)(ours_u*ours_recip)-U)>>4;
                DeltaV=((int)(ours_v*ours_recip)-V)>>4;
            }
            WORD *ours_light=ours_palette+((ours_shade>>14)<<8);
            while(WidthMod--)
            {
                if(z<*depth)
                {
                    *depth=z;
                    *pixel=ours_light[ours_texels[g_TileRowOffsets[(U>>16)&ours_xmask]+ours_rows[(V>>16)&ours_ymask]]];
                }
                z+=step; U+=DeltaU; V+=DeltaV;
                ++pixel; ++depth;
            }
        }
    }
}
