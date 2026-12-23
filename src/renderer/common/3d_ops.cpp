// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/render_a/src/sys/d3d/3d_ops.cpp). See docs/licensing.md.
// Dynamic light on objects and the Direct3D CoolFog sample.
// The first file of both renderers in Shogo Linux. The name follows Jupiter and the place in the link order.
// r_CalcLightAdd: retail D3D 0x12d40, SDK D3D 0x14200, software 0x1000 in both.
// r_GetSpecularFromPoint: retail D3D 0x12e60, SDK D3D 0x14330.
// OURS: Blood II light record and list views. Reconstructed source, not original Monolith source.
#include "r_slots.h"
#include "r_dynamic_light.h"
#include "r_console_vars.h"
#include "r_lighting.h"
#include "r_world.h"
#include <math.h>

// Nothing uses these four. Names from Shogo Linux, values from both programs (d3d.ren 0x4e0d0, soft.ren 0x370c0).
// The types of the last two are OURS.
uint32 g_MipmapTable[2] = { 0, 1 };
float MIPMAP_DIST1 = 800.0f;
float g_TCoord_Translate = 0.0f;
float g_TCoord_NoTranslate = 0.0f;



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

// The original writes the light flag word back to itself. Source spelling unknown.
			pLight->m_Flags = pLight->m_Flags;
		}
	}
}

#include "r_fog_sample.h"
