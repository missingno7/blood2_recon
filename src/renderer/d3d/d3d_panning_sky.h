#ifndef D3D_PANNING_SKY_H
#define D3D_PANNING_SKY_H

extern unsigned char *g_pCloudMapIntensity; // d3d.ren 2.1 RVA 0x52cb4, cloud-map grey levels.

#include "r_common.h"

void	r_DrawPanningSkyPolies();  // 0x10009430

#endif
