// Shogo soft.ren: the software span unit owns both stipple selectors.
// Native global construction at 0x14ef0 and exit callbacks at 0x14f30/40.
#include "soft_raster.h"
#include "soft_stipple.h"
#include "r_tl_vertex.h"
#include "soft_spans.h"

// Exit callbacks of the two objects: soft.ren 0x14f30 and 0x14f40.
CSWStipple g_stipple;
CSWStippleSkip g_stippleSkip;
int g_nStippleShift;

// Shogo Mac SW-Renderer r_DrawFRW. Edge and depth fields inferred from
// 14f75..14fbe. The flat opaque span ignores the stipple parameters.
void r_DrawFRW(EdgeCoord_t *edges, int y, int end, WORD color, uint8 alpha,
               int shift, ScanInfo_t *info)
{
    EdgeCoord_t *edge = edges + y*2;
    for(; y < end; edge+=2, ++y)
    {
        int left = (int)edge[0].x, right = (int)edge[1].x;
        if(right > left)
        {
            uint32 z = (uint32)((left * info->dzdx + info->z0 + y * info->dzdy) * 4294901760.0f);
            uint32 step = info->step;
            WORD *pixel = (WORD *)g_pScreenBytes + (y * g_ScreenPitchWords + left);
            uint32 *depth = g_pZbuffer + (y * g_ZBPitchDWords + left);
            int count = right - left;
            while(count--)
            {
                if(z < *depth)
                {
                    *depth = z;
                    *pixel = color;
                }
                z += step;
                ++pixel;
                ++depth;
            }
        }
    }
}
