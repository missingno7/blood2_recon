// r_DrawTRWC draws chroma-keyed textured spans. Texel zero leaves both buffers untouched.
#include "soft_raster.h"
#include "soft_stipple.h"
#include "r_tl_vertex.h"
#include "soft_spans.h"

extern CSWStipple g_stipple;
extern int g_nStippleShift;
extern uint32 g_dwTChunkLookupY[15][256],g_dwTChunkLookupX[256];

void r_DrawTRWC(EdgeCoord_t *edges,int start,int end,WORD color,uint8 alpha,int shift,ScanInfo_t *info)
{
    ScanInfo_t scanInfo=*info;
    SoftTexture_t *pTexture=g_pCurrentTexture->m_pTexture;
    PaletteTable_t *pPalette=pTexture->m_pPalette;
    SoftMip *pMipData=&pTexture->m_Mips[g_pCurrentTexture->m_MipLevel];
    uint32 uMask=pMipData->m_Width-1, vMask=pMipData->m_Height-1;
    uint8 *texels=pMipData->m_pData;
    uint32 *tileRows=g_dwTChunkLookupY[g_nShiftTable[pMipData->m_Width * 4]];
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

        float invWidth=1.0f/(edge[1].x-edge[0].x);
        uint32 z=(uint32)((left*scanInfo.dzdx+scanInfo.z0+y*scanInfo.dzdy)*4294901760.0f);
        uint32 *depth=g_pZbuffer+(y*g_ZBPitchDWords+left);
        WORD *pixel=(WORD *)g_pScreenBytes+(y*g_ScreenPitchWords+left);
        int shade=(int)(edge[0].shade*2048.0f);
        int shadeStep=(int)((edge[1].shade-edge[0].shade)*invWidth*2048.0f);
        float oneOverZ=left*scanInfo.dOneOverZdx+scanInfo.oneOverZ0+y*scanInfo.dOneOverZdy;
        float uOverZ=left*scanInfo.dUOverZdx+scanInfo.uOverZ0+y*scanInfo.dUOverZdy;
        float vOverZ=left*scanInfo.dVOverZdx+scanInfo.vOverZ0+y*scanInfo.dVOverZdy;
        float reciprocal=65536.0f/oneOverZ;
        int U=(int)(uOverZ*reciprocal), V=(int)(vOverZ*reciprocal);
        oneOverZ+=scanInfo.dOneOverZdx16;
        uOverZ+=scanInfo.dUOverZdx16;
        vOverZ+=scanInfo.dVOverZdx16;
        reciprocal=65536.0f/oneOverZ;
        int DeltaU=((int)(uOverZ*reciprocal)-U)>>4;
        int DeltaV=((int)(vOverZ*reciprocal)-V)>>4;
        int Subdivisions=Width>>4, WidthMod=Width&15;
        if(stippled)
        {
            // Both axes include the global phase in the color-keyed path.
            int x=left+g_nStippleShift;
            g_stipple.SetScanLine(y+g_nStippleShift);
            while(Subdivisions--)
            {
                oneOverZ+=scanInfo.dOneOverZdx16;
                reciprocal=65536.0f/oneOverZ;
                int i=16;
                while(i--)
                {
                    if(z<*depth && g_stipple.IsPointOn(x))
                    {
                        uint32 texel=texels[g_dwTChunkLookupX[(U>>16)&uMask]+tileRows[(V>>16)&vMask]];
                        if(texel)
                        {
                            *pixel=pPalette->m_Ramps[shade>>14][texel];
                            *depth=z;
                        }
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
                    uint32 texel=texels[g_dwTChunkLookupX[(U>>16)&uMask]+tileRows[(V>>16)&vMask]];
                    if(texel)
                    {
                        *pixel=pPalette->m_Ramps[shade>>14][texel];
                        *depth=z;
                    }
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
                int i=16;
                while(i--)
                {
                    if(z<*depth)
                    {
                        uint32 texel=texels[g_dwTChunkLookupX[(U>>16)&uMask]+tileRows[(V>>16)&vMask]];
                        if(texel)
                        {
                            *pixel=pPalette->m_Ramps[shade>>14][texel];
                            *depth=z;
                        }
                    }
                    shade+=shadeStep; z+=scanInfo.depthStep; U+=DeltaU; V+=DeltaV;
                    ++pixel; ++depth;
                }
                uOverZ+=scanInfo.dUOverZdx16;
                vOverZ+=scanInfo.dVOverZdx16;
                DeltaU=((int)(uOverZ*reciprocal)-U)>>4;
                DeltaV=((int)(vOverZ*reciprocal)-V)>>4;
            }
            while(WidthMod--)
            {
                if(z<*depth)
                {
                    uint32 texel=texels[g_dwTChunkLookupX[(U>>16)&uMask]+tileRows[(V>>16)&vMask]];
                    if(texel)
                    {
                        *pixel=pPalette->m_Ramps[shade>>14][texel];
                        *depth=z;
                    }
                }
                shade+=shadeStep; z+=scanInfo.depthStep; U+=DeltaU; V+=DeltaV;
                ++pixel; ++depth;
            }
        }
    }
}
