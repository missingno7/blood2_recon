#ifndef R_LIGHTING_H
#define R_LIGHTING_H

#include "r_common.h"

struct LTObject;
struct DynamicLight;
struct WorldPoly;
class TLVertex;

extern uint8 g_LightScaleMaps[3][256]; // d3d.ren 2.1 RVA 0x52cf0.
extern DynamicLight *g_ObjectDynamicLights[]; // soft.ren 2.1 RVA 0x3b7dc.
extern DVector g_GlobalLightScale; // d3d.ren 2.1 RVA 0x52a34, set by r_InitFrame.
extern int g_nLightTests, g_nLightRejections; // d3d.ren 2.1 RVAs 0x529fc, 0x5292c.
extern unsigned long g_nNumObjectDynamicLights; // soft.ren 2.1 RVA 0x3b7d8.

void d3d_CalcLightAdd(LTObject *pObject, DVector *pLightAdd);
void ours_SampleModelFogAlpha(const float *position, uint8 *rgba);

struct LightLink
{
	LightLink	*m_pNext;					// +0x00
	void		*m_pLight;					// +0x04
};

#endif
