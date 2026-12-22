// ELF 293. The alpha scale at 64054 and the depth multiplier at 64058
// follow a fresh 1.0 at 64050. The flat callback uses 64030 for depth.
#include "soft_raster.h"
#include "soft_stipple.h"
#include "r_tl_vertex.h"
#include "soft_spans.h"

extern CSWStipple g_stipple;
extern uint32 g_dwTChunkLookupY[15][256],g_dwTChunkLookupX[256];

// 2.1 0x15050. Each 16-pixel interval shares a reciprocal at either end.
// SDK 0x15540 is UNPROVEN. The spill of X at 0x15e0e is scheduled later.
// Stippled spans advance the shade per pixel. Solid spans use two
// eight-pixel palette runs, then a single palette for the tail.
void r_DrawTRW(EdgeCoord_t *edges,int start,int end,WORD color,uint8 alpha,int shift,ScanInfo_t *info)
{
    ScanInfo_t ours_scan=*info;
    if(!g_pCurrentTexture || !g_pCurrentTexture->m_pTexture) return;
    SoftTexture_t *ours_texture=g_pCurrentTexture->m_pTexture;
    PaletteTable_t *ours_table=ours_texture->m_pPalette;
    SoftMip *pMipData=&ours_texture->m_Mips[g_pCurrentTexture->m_MipLevel];
    uint8 *ours_texels=pMipData->m_pData;
    uint32 ours_xmask=pMipData->m_Width-1, ours_ymask=pMipData->m_Height-1;
    uint32 *ours_rows=g_dwTChunkLookupY[g_nShiftTable[pMipData->m_Width * 4]];
    int stippled=0;
    if(shift)
    {
        alpha=(uint8)(alpha*(ours_texture->m_AlphaRef/15.0f));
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
        // As at Mac 0x17d8c, only positive widths enter the span.
        if(Width>0)
        {
            uint32 z=(uint32)((left*ours_scan.dzdx+ours_scan.z0+y*ours_scan.dzdy)*4294901760.0f);
            float ours_w=left*ours_scan.ours_dwdx+ours_scan.ours_w0+y*ours_scan.ours_dwdy;
            float ours_u=left*ours_scan.ours_dudx+ours_scan.ours_u0+y*ours_scan.ours_dudy;
            float ours_v=left*ours_scan.ours_dvdx+ours_scan.ours_v0+y*ours_scan.ours_dvdy;
            int ours_shade=(int)(edge[0].ours_shade*2048.0f);
            float ours_inv=1.0f/(edge[1].x-edge[0].x);
            int ours_ds=(int)((edge[1].ours_shade-edge[0].ours_shade)*ours_inv*2048.0f);
            int ours_ds8=ours_ds<<3;
            uint32 *depth=g_pZbuffer+(y*g_ZBPitchDWords+left);
            WORD *pixel=(WORD *)g_pScreenBytes+(y*g_ScreenPitchWords+left);
            float ours_recip=65536.0f/ours_w;
            int U=(int)(ours_u*ours_recip), V=(int)(ours_v*ours_recip);
            ours_w+=ours_scan.ours_dw16;
            ours_recip=65536.0f/ours_w;
            ours_u+=ours_scan.ours_du16;
            ours_v+=ours_scan.ours_dv16;
            int DeltaU=((int)(ours_u*ours_recip)-U)>>4;
            int DeltaV=((int)(ours_v*ours_recip)-V)>>4;
            int Subdivisions=Width>>4, WidthMod=Width&15;
            if(stippled)
            {
                g_stipple.SetScanLine(y);
                int x=left;
                while(Subdivisions--)
                {
                    ours_w+=ours_scan.ours_dw16;
                    ours_recip=65536.0f/ours_w;
                    int i=16;
                    while(i--)
                    {
                        if(z<*depth && g_stipple.IsPointOn(x))
                        {
                            *depth=z;
                            uint32 ours_texel=ours_texels[g_dwTChunkLookupX[(U>>16)&ours_xmask]+ours_rows[(V>>16)&ours_ymask]];
                            *pixel=ours_table->m_Ramps[ours_shade>>14][ours_texel];
                        }
                        ++x; ours_shade+=ours_ds; z+=ours_scan.step; U+=DeltaU; V+=DeltaV;
                        ++pixel; ++depth;
                    }
                    ours_u+=ours_scan.ours_du16;
                    ours_v+=ours_scan.ours_dv16;
                    DeltaU=((int)(ours_u*ours_recip)-U)>>4;
                    DeltaV=((int)(ours_v*ours_recip)-V)>>4;
                }
                while(WidthMod--)
                {
                    if(z<*depth && g_stipple.IsPointOn(x))
                    {
                        *depth=z;
                        uint32 ours_texel=ours_texels[g_dwTChunkLookupX[(U>>16)&ours_xmask]+ours_rows[(V>>16)&ours_ymask]];
                        *pixel=ours_table->m_Ramps[ours_shade>>14][ours_texel];
                    }
                    ++x; ours_shade+=ours_ds; z+=ours_scan.step; U+=DeltaU; V+=DeltaV;
                    ++pixel; ++depth;
                }
            }
            else
            {
                while(Subdivisions--)
                {
                    ours_w+=ours_scan.ours_dw16;
                    ours_recip=65536.0f/ours_w;
                    WORD *ours_light=ours_table->m_Ramps[ours_shade>>14];
                    int i=8;
                    while(i--)
                    {
                        if(z<*depth)
                        {
                            *depth=z;
                            *pixel=ours_light[ours_texels[g_dwTChunkLookupX[(U>>16)&ours_xmask]+ours_rows[(V>>16)&ours_ymask]]];
                        }
                        z+=ours_scan.step; U+=DeltaU; V+=DeltaV;
                        ++pixel; ++depth;
                    }
                    ours_shade+=ours_ds8;
                    ours_light=ours_table->m_Ramps[ours_shade>>14];
                    i=8;
                    while(i--)
                    {
                        if(z<*depth)
                        {
                            *depth=z;
                            *pixel=ours_light[ours_texels[g_dwTChunkLookupX[(U>>16)&ours_xmask]+ours_rows[(V>>16)&ours_ymask]]];
                        }
                        z+=ours_scan.step; U+=DeltaU; V+=DeltaV;
                        ++pixel; ++depth;
                    }
                    ours_shade+=ours_ds8;
                    ours_u+=ours_scan.ours_du16;
                    ours_v+=ours_scan.ours_dv16;
                    DeltaU=((int)(ours_u*ours_recip)-U)>>4;
                    DeltaV=((int)(ours_v*ours_recip)-V)>>4;
                }
                WORD *ours_light=ours_table->m_Ramps[ours_shade>>14];
                while(WidthMod--)
                {
                    if(z<*depth)
                    {
                        *depth=z;
                        *pixel=ours_light[ours_texels[g_dwTChunkLookupX[(U>>16)&ours_xmask]+ours_rows[(V>>16)&ours_ymask]]];
                    }
                    z+=ours_scan.step; U+=DeltaU; V+=DeltaV;
                    ++pixel; ++depth;
                }
            }
        }
    }
}
