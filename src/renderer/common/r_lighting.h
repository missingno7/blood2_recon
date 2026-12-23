#ifndef R_LIGHTING_H
#define R_LIGHTING_H

#include "r_common.h"

class DObject;
struct DynamicLight_t;
struct WorldPoly_t;
class TLVertex;

extern uint8 g_LightScaleMaps[3][256]; // d3d.ren 2.1 RVA 0x52cf0.
// Name from Jupiter common_draw.h. The LT1 list holds 40 pointers.
#define MAX_VISIBLE_LIGHTS 40
extern DynamicLight_t *g_VisibleLights[MAX_VISIBLE_LIGHTS]; // soft.ren 2.1 RVA 0x3b7dc.
extern DVector g_GlobalLightScale; // d3d.ren 2.1 RVA 0x52a34, set by r_InitFrame.
extern int g_nLightTests, g_nLightRejections; // d3d.ren 2.1 RVAs 0x529fc, 0x5292c.
extern unsigned long g_nVisibleLights; // soft.ren 2.1 RVA 0x3b7d8.

void r_CalcLightAdd(DObject *pObject, DVector *pLightAdd);
void r_GetSpecularFromPoint(const DVector *position, uint8 *rgba);

struct LightLink
{
	LightLink	*m_pNext;					// +0x00
	DynamicLight_t	*m_pLight;					// +0x04
};

#endif
