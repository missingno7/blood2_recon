// Shogo Linux soft.ren 322, following the texture manager. Independent
// 2.1 literal block at 64560. Texel zero leaves both buffers untouched.
#include "soft_raster.h"
#include "soft_stipple.h"
#include "r_tl_vertex.h"
#include "soft_spans.h"

extern CSWStipple g_stipple;
extern int g_nStippleShift;
extern uint32 g_dwTChunkLookupY[15][256],g_dwTChunkLookupX[256];

void r_DrawTRWC(EdgeCoord_t *edges,int start,int end,WORD color,uint8 alpha,int shift,ScanInfo_t *info)
{
    ScanInfo_t ours_scan=*info;
    SoftTexture_t *ours_texture=g_pCurrentTexture->m_pTexture;
    WORD *ours_palette=(WORD *)ours_texture->m_pPalette;
    SoftMip *pMipData=&ours_texture->m_Mips[g_pCurrentTexture->m_MipLevel];
    uint32 ours_xmask=pMipData->m_Width-1, ours_ymask=pMipData->m_Height-1;
    uint8 *ours_texels=pMipData->m_pData;
    uint32 *ours_rows=g_dwTChunkLookupY[g_nShiftTable[pMipData->m_Width * 4]];
    int stippled=0;
    if(shift && alpha<255)
    {
        stippled=1;
        g_stipple.SetAlpha(alpha);
    }

    EdgeCoord_t *edge=edges+start*2;
    for(int y=start;y<end;edge+=2,++y)
    {
        int left=(int)edge[0].x, right=(int)edge[1].x;
        int Width=right-left;
        if(Width<=0) continue;

        float ours_inv=1.0f/(edge[1].x-edge[0].x);
        uint32 z=(uint32)((left*ours_scan.dzdx+ours_scan.z0+y*ours_scan.dzdy)*4294901760.0f);
        uint32 *depth=g_pZbuffer+(y*g_ZBPitchDWords+left);
        WORD *pixel=(WORD *)g_pScreenBytes+(y*g_ScreenPitchWords+left);
        int ours_shade=(int)(edge[0].ours_shade*2048.0f);
        int ours_ds=(int)((edge[1].ours_shade-edge[0].ours_shade)*ours_inv*2048.0f);
        float ours_w=left*ours_scan.ours_dwdx+ours_scan.ours_w0+y*ours_scan.ours_dwdy;
        float ours_u=left*ours_scan.ours_dudx+ours_scan.ours_u0+y*ours_scan.ours_dudy;
        float ours_v=left*ours_scan.ours_dvdx+ours_scan.ours_v0+y*ours_scan.ours_dvdy;
        float ours_recip=65536.0f/ours_w;
        int U=(int)(ours_u*ours_recip), V=(int)(ours_v*ours_recip);
        ours_w+=ours_scan.ours_dw16;
        ours_u+=ours_scan.ours_du16;
        ours_v+=ours_scan.ours_dv16;
        ours_recip=65536.0f/ours_w;
        int DeltaU=((int)(ours_u*ours_recip)-U)>>4;
        int DeltaV=((int)(ours_v*ours_recip)-V)>>4;
        int Subdivisions=Width>>4, WidthMod=Width&15;
        if(stippled)
        {
            // Both axes include the global phase in the color-keyed path.
            int x=left+g_nStippleShift;
            g_stipple.SetScanLine(y+g_nStippleShift);
            while(Subdivisions--)
            {
                ours_w+=ours_scan.ours_dw16;
                ours_recip=65536.0f/ours_w;
                int i=16;
                while(i--)
                {
                    if(z<*depth && g_stipple.IsPointOn(x))
                    {
                        uint32 ours_texel=ours_texels[g_dwTChunkLookupX[(U>>16)&ours_xmask]+ours_rows[(V>>16)&ours_ymask]];
                        if(ours_texel)
                        {
                            *pixel=ours_palette[((ours_shade>>14)<<8)+ours_texel];
                            *depth=z;
                        }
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
                    uint32 ours_texel=ours_texels[g_dwTChunkLookupX[(U>>16)&ours_xmask]+ours_rows[(V>>16)&ours_ymask]];
                    if(ours_texel)
                    {
                        *pixel=ours_palette[((ours_shade>>14)<<8)+ours_texel];
                        *depth=z;
                    }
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
                int i=16;
                while(i--)
                {
                    if(z<*depth)
                    {
                        uint32 ours_texel=ours_texels[g_dwTChunkLookupX[(U>>16)&ours_xmask]+ours_rows[(V>>16)&ours_ymask]];
                        if(ours_texel)
                        {
                            *pixel=ours_palette[((ours_shade>>14)<<8)+ours_texel];
                            *depth=z;
                        }
                    }
                    ours_shade+=ours_ds; z+=ours_scan.step; U+=DeltaU; V+=DeltaV;
                    ++pixel; ++depth;
                }
                ours_u+=ours_scan.ours_du16;
                ours_v+=ours_scan.ours_dv16;
                DeltaU=((int)(ours_u*ours_recip)-U)>>4;
                DeltaV=((int)(ours_v*ours_recip)-V)>>4;
            }
            while(WidthMod--)
            {
                if(z<*depth)
                {
                    uint32 ours_texel=ours_texels[g_dwTChunkLookupX[(U>>16)&ours_xmask]+ours_rows[(V>>16)&ours_ymask]];
                    if(ours_texel)
                    {
                        *pixel=ours_palette[((ours_shade>>14)<<8)+ours_texel];
                        *depth=z;
                    }
                }
                ours_shade+=ours_ds; z+=ours_scan.step; U+=DeltaU; V+=DeltaV;
                ++pixel; ++depth;
            }
        }
    }
}
