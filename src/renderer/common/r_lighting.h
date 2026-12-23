#ifndef R_LIGHTING_H
#define R_LIGHTING_H

#include "r_common.h"

class DObject;
struct DynamicLight_t;
struct WorldPoly_t;
class TLVertex;

extern uint8 g_LightScaleMaps[3][256];
// Jupiter names this list. Blood II holds up to 40 lights.
#define MAX_VISIBLE_LIGHTS 40
extern DynamicLight_t *g_VisibleLights[MAX_VISIBLE_LIGHTS];
extern DVector g_GlobalLightScale;
extern int g_nLightTests, g_nLightRejections;
extern unsigned long g_nVisibleLights;

void r_CalcLightAdd(DObject *pObject, DVector *pLightAdd);
void r_GetSpecularFromPoint(const DVector *position, uint8 *rgba);

struct LightLink
{
	LightLink	*m_pNext;
	DynamicLight_t	*m_pLight;
};

#endif
