// Blood II reconstruction -- LT1 renderer 3d_ops: the dynamic-light colour added to an object (sprites, models).
// d3d.ren 2.1 0x12d40, soft.ren 2.1 0x1000 (ICL 3.0 -O2 -Qip); LithTech SDK 24.2a d3d.ren 0x14200, soft.ren 0x1000
// (ICL 2.4 -O2 -Qip). SEEDED unit renderer_jupiter (base Jupiter jsj2008 runtime/render_a/src/sys/d3d/3d_ops.cpp):
// d3d_CalcLightAdd is Jupiter's, back-evolved (ours): LT1 types, the AppHeaders VEC_DISTSQR (the binaries compute
// the squared distance inline, without Jupiter's DistSqr temporary), the dynamic-light switch tested once before the
// loop (no FLAG_ONLYLIGHTWORLD in LT1). Object layout: the verified header offsets (docs/seed_pass/renderer.md A10);
// the light radius at +0x128 and the light list globals are ours.
#include "r_slots.h"
#include <math.h>

struct LTObject
{
	BYTE			m_Unknown00[0x28];
	DDWORD			m_Flags;			// +0x28
	DDWORD			m_Unknown2c;
	BYTE			m_ColorR, m_ColorG, m_ColorB, m_ColorA;	// +0x30
	void			*m_pAttachments;	// +0x34
	DVector			m_Pos;				// +0x38
};

struct DynamicLight : public LTObject
{
	BYTE			m_Unknown44[0x128 - 0x44];
	float			m_LightRadius;		// +0x128
};

extern int				g_CV_DynamicLight;				// soft.ren 0x10037158 (ours; d3d.ren: bound by the build)
extern DDWORD			g_nNumObjectDynamicLights;		// soft.ren 0x1003b7d8
extern DynamicLight		*g_ObjectDynamicLights[];		// soft.ren 0x1003b7dc

void d3d_CalcLightAdd(LTObject *pObject, DVector *pLightAdd)
{
	DDWORD i;
    float distSquared, percent;
	DynamicLight *pLight;


	pLightAdd->Init();

	if(!g_CV_DynamicLight)
		return;

	for(i=0; i < g_nNumObjectDynamicLights; i++)
	{
		pLight = g_ObjectDynamicLights[i];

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
