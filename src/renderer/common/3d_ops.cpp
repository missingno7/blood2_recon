// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/render_a/src/sys/d3d/3d_ops.cpp). See docs/licensing.md.
// Blood II reconstruction -- LT1 renderer 3d_ops: the dynamic-light colour added to an object (sprites, models).
// D3D builds also hold the CoolFog table sample (r_GetSpecularFromPoint, B2 0x12e60 / SDK 24.2a 0x14330; its .data1
// constants continue r_CalcLightAdd's pool in both images).
// d3d.ren 2.1 0x12d40, soft.ren 2.1 0x1000 (ICL 3.0 -O2 -Qip); LithTech SDK 24.2a d3d.ren 0x14200, soft.ren 0x1000
// (ICL 2.4 -O2 -Qip). SEEDED unit renderer_jupiter (base Jupiter jsj2008 runtime/render_a/src/sys/d3d/3d_ops.cpp):
// r_CalcLightAdd is Jupiter's, back-evolved (ours): LT1 types, the AppHeaders VEC_DISTSQR (the binaries compute
// the squared distance inline, without Jupiter's DistSqr temporary), the dynamic-light switch tested once before the
// loop (no FLAG_ONLYLIGHTWORLD in LT1). Object layout: the verified header offsets (docs/seed_pass/renderer.md A10);
// the light radius at +0x128 and the light list globals are ours.
#include "r_slots.h"
#include "r_dynamic_light.h"
#include "r_console_vars.h"
#include "r_lighting.h"
#include "r_world.h"
#include <math.h>

extern int				g_CV_LightModels;				// soft.ren 0x10037158 (ours; d3d.ren: bound by the build)

void r_CalcLightAdd(DObject *pObject, DVector *pLightAdd)
{
	DDWORD i;
    float distSquared, percent;
	DynamicLight_t *pLight;


	pLightAdd->Init();

	if(!g_CV_LightModels)
		return;

	for(i=0; i < g_nVisibleLights; i++)
	{
		pLight = g_VisibleLights[i];

		distSquared = VEC_DISTSQR(pLight->m_Pos, pObject->m_Pos);

		if(distSquared < (pLight->m_LightRadius*pLight->m_LightRadius))
		{
			// Add some light.
			percent = 1.0f - ((float)sqrt(distSquared) / pLight->m_LightRadius);
			percent *= 0.7f; // Tone down a little..

			pLightAdd->x += (float)((long)pLight->m_ColorR - (255 - (long)pLight->m_ColorR)) * percent;
			pLightAdd->y += (float)((long)pLight->m_ColorG - (255 - (long)pLight->m_ColorG)) * percent;
			pLightAdd->z += (float)((long)pLight->m_ColorB - (255 - (long)pLight->m_ColorB)) * percent;

			// (LT1: a store of the light's flags word back to itself; its source form is not known)
			pLight->m_Flags = pLight->m_Flags;
		}
	}
}

// BINARY_GUIDED ordinary camera math constant ownership hypothesis.
// B2 reciprocal/half/halfPi are separate measured float references at
// RVAs57320/57328/5732c. Both half-FOV axes use the same three objects.
// Names and this owner filename are OURS. No order/address placement claim.
extern const float g_OURS_CameraReciprocal = 1.0f;
extern const float g_OURS_CameraHalf = 0.5f;
extern const float g_OURS_CameraHalfPi = 1.57079632679489661923f;

#include "r_fog_sample.h"
