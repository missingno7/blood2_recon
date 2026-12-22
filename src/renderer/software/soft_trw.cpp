// Shogo Mac soft_tagnodes.cpp contains the textured span callback r_DrawTRW.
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
    ScanInfo_t scanInfo=*info;
    if(!g_pCurrentTexture || !g_pCurrentTexture->m_pTexture) return;
    SoftTexture_t *pTexture=g_pCurrentTexture->m_pTexture;
    PaletteTable_t *pPalette=pTexture->m_pPalette;
    SoftMip *pMipData=&pTexture->m_Mips[g_pCurrentTexture->m_MipLevel];
    uint8 *texels=pMipData->m_pData;
    uint32 uMask=pMipData->m_Width-1, vMask=pMipData->m_Height-1;
    uint32 *tileRows=g_dwTChunkLookupY[g_nShiftTable[pMipData->m_Width * 4]];
    int stippled=0;
    if(shift)
    {
        alpha=(uint8)(alpha*(pTexture->m_AlphaRef/15.0f));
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
            uint32 z=(uint32)((left*scanInfo.dzdx+scanInfo.z0+y*scanInfo.dzdy)*4294901760.0f);
            float oneOverZ=left*scanInfo.dOneOverZdx+scanInfo.oneOverZ0+y*scanInfo.dOneOverZdy;
            float uOverZ=left*scanInfo.dUOverZdx+scanInfo.uOverZ0+y*scanInfo.dUOverZdy;
            float vOverZ=left*scanInfo.dVOverZdx+scanInfo.vOverZ0+y*scanInfo.dVOverZdy;
            int shade=(int)(edge[0].shade*2048.0f);
            float invWidth=1.0f/(edge[1].x-edge[0].x);
            int shadeStep=(int)((edge[1].shade-edge[0].shade)*invWidth*2048.0f);
            int shadeStep8=shadeStep<<3;
            uint32 *depth=g_pZbuffer+(y*g_ZBPitchDWords+left);
            WORD *pixel=(WORD *)g_pScreenBytes+(y*g_ScreenPitchWords+left);
            float reciprocal=65536.0f/oneOverZ;
            int U=(int)(uOverZ*reciprocal), V=(int)(vOverZ*reciprocal);
            oneOverZ+=scanInfo.dOneOverZdx16;
            reciprocal=65536.0f/oneOverZ;
            uOverZ+=scanInfo.dUOverZdx16;
            vOverZ+=scanInfo.dVOverZdx16;
            int DeltaU=((int)(uOverZ*reciprocal)-U)>>4;
            int DeltaV=((int)(vOverZ*reciprocal)-V)>>4;
            int Subdivisions=Width>>4, WidthMod=Width&15;
            if(stippled)
            {
                g_stipple.SetScanLine(y);
                int x=left;
                while(Subdivisions--)
                {
                    oneOverZ+=scanInfo.dOneOverZdx16;
                    reciprocal=65536.0f/oneOverZ;
                    int i=16;
                    while(i--)
                    {
                        if(z<*depth && g_stipple.IsPointOn(x))
                        {
                            *depth=z;
                            uint32 texel=texels[g_dwTChunkLookupX[(U>>16)&uMask]+tileRows[(V>>16)&vMask]];
                            *pixel=pPalette->m_Ramps[shade>>14][texel];
                        }
                        ++x; shade+=shadeStep; z+=scanInfo.depthStep; U+=DeltaU; V+=DeltaV;
                        ++pixel; ++depth;
                    }
                    uOverZ+=scanInfo.dUOverZdx16;
                    vOverZ+=scanInfo.dVOverZdx16;
                    DeltaU=((int)(uOverZ*reciprocal)-U)>>4;
                    DeltaV=((int)(vOverZ*reciprocal)-V)>>4;
                }
                while(WidthMod--)
                {
                    if(z<*depth && g_stipple.IsPointOn(x))
                    {
                        *depth=z;
                        uint32 texel=texels[g_dwTChunkLookupX[(U>>16)&uMask]+tileRows[(V>>16)&vMask]];
                        *pixel=pPalette->m_Ramps[shade>>14][texel];
                    }
                    ++x; shade+=shadeStep; z+=scanInfo.depthStep; U+=DeltaU; V+=DeltaV;
                    ++pixel; ++depth;
                }
            }
            else
            {
                while(Subdivisions--)
                {
                    oneOverZ+=scanInfo.dOneOverZdx16;
                    reciprocal=65536.0f/oneOverZ;
                    WORD *ramp=pPalette->m_Ramps[shade>>14];
                    int i=8;
                    while(i--)
                    {
                        if(z<*depth)
                        {
                            *depth=z;
                            *pixel=ramp[texels[g_dwTChunkLookupX[(U>>16)&uMask]+tileRows[(V>>16)&vMask]]];
                        }
                        z+=scanInfo.depthStep; U+=DeltaU; V+=DeltaV;
                        ++pixel; ++depth;
                    }
                    shade+=shadeStep8;
                    ramp=pPalette->m_Ramps[shade>>14];
                    i=8;
                    while(i--)
                    {
                        if(z<*depth)
                        {
                            *depth=z;
                            *pixel=ramp[texels[g_dwTChunkLookupX[(U>>16)&uMask]+tileRows[(V>>16)&vMask]]];
                        }
                        z+=scanInfo.depthStep; U+=DeltaU; V+=DeltaV;
                        ++pixel; ++depth;
                    }
                    shade+=shadeStep8;
                    uOverZ+=scanInfo.dUOverZdx16;
                    vOverZ+=scanInfo.dVOverZdx16;
                    DeltaU=((int)(uOverZ*reciprocal)-U)>>4;
                    DeltaV=((int)(vOverZ*reciprocal)-V)>>4;
                }
                WORD *ramp=pPalette->m_Ramps[shade>>14];
                while(WidthMod--)
                {
                    if(z<*depth)
                    {
                        *depth=z;
                        *pixel=ramp[texels[g_dwTChunkLookupX[(U>>16)&uMask]+tileRows[(V>>16)&vMask]]];
                    }
                    z+=scanInfo.depthStep; U+=DeltaU; V+=DeltaV;
                    ++pixel; ++depth;
                }
            }
        }
    }
}
