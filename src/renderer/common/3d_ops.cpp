// Blood II reconstruction -- LT1 renderer 3d_ops: the dynamic-light colour added to an object (sprites, models).
// D3D builds also hold the CoolFog table sample (ours_SampleModelFogAlpha, B2 0x12e60 / SDK 24.2a 0x14330; its .data1
// constants continue d3d_CalcLightAdd's pool in both images).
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

#ifdef RENDERER_D3D
#include "3d_ops.h"
// B2 0x12e60 / SDK 24.2a 0x14330: the CoolFog table sample, the next function after d3d_CalcLightAdd in both images;
// its callers (model body 0x11966, sprite bodies 0x2e8d9 / 0x30923) all use plain stack calls (another unit).
struct MainWorld;
extern MainWorld *g_pMainWorld;
extern int g_CV_CoolFog;                // B2 +0x52bec

// OURS view of the MainWorld fog table (+0x08): byte grid, 400-unit cells (B2 0x12e60 reads these fields).
struct OursFogTable
{
    uint8 *m_pData;
    uint32 m_Unknown04;
    int m_Dims[3];
    int m_XSizeTimesYSize;
    DVector m_Min;
};

// OURS factoring of the Shogo w_DoFogLookup ancestry: weighted scalar lerps
// and a direct final conversion; the exact original statement spelling is unknown.
inline uint8 OURS_SampleFogTable(OursFogTable *pTable, const float *position)
{
    DVector fSamplePt;
    DVector vInv;
    float samples[8];
    float ySamples[2];
    float xySamples[2];
    int gridCoords[3];
    uint8 *pBase;

    fSamplePt.x = position[0] - pTable->m_Min.x;
    fSamplePt.y = position[1] - pTable->m_Min.y;
    fSamplePt.z = position[2] - pTable->m_Min.z;
    fSamplePt.x *= 0.0025f;
    fSamplePt.y *= 0.0025f;
    fSamplePt.z *= 0.0025f;

    gridCoords[0] = (int)fSamplePt.x;
    gridCoords[1] = (int)fSamplePt.y;
    gridCoords[2] = (int)fSamplePt.z;

    fSamplePt.x = fSamplePt.x - (float)floor(fSamplePt.x);
    fSamplePt.y = fSamplePt.y - (float)floor(fSamplePt.y);
    fSamplePt.z = fSamplePt.z - (float)floor(fSamplePt.z);
    vInv.x = 1.0f - fSamplePt.x;
    vInv.y = 1.0f - fSamplePt.y;
    vInv.z = 1.0f - fSamplePt.z;

    pBase = &pTable->m_pData[gridCoords[2]*pTable->m_XSizeTimesYSize + gridCoords[1]*pTable->m_Dims[0] + gridCoords[0]];
    samples[0] = pBase[pTable->m_Dims[0]];
    samples[1] = pBase[pTable->m_Dims[0] + 1];
    samples[2] = pBase[0];
    samples[3] = pBase[1];
    pBase += pTable->m_XSizeTimesYSize;
    samples[4] = pBase[pTable->m_Dims[0]];
    samples[5] = pBase[pTable->m_Dims[0] + 1];
    samples[6] = pBase[0];
    samples[7] = pBase[1];

    ySamples[0] = samples[2] * vInv.y + samples[0] * fSamplePt.y;
    ySamples[1] = samples[3] * vInv.y + samples[1] * fSamplePt.y;
    xySamples[0] = ySamples[0] * vInv.x + ySamples[1] * fSamplePt.x;
    ySamples[0] = samples[6] * vInv.y + samples[4] * fSamplePt.y;
    ySamples[1] = samples[7] * vInv.y + samples[5] * fSamplePt.y;
    xySamples[1] = ySamples[0] * vInv.x + ySamples[1] * fSamplePt.x;
    return (uint8)(int)(xySamples[0] * vInv.z + xySamples[1] * fSamplePt.z);
}

void ours_SampleModelFogAlpha(const float *position, uint8 *output)
{
    // OURS anchored-ABI adapter: the sibling prototype takes RGBColor*, and
    // the existing shared type places alpha at the measured byte offset +3.
    if (g_CV_CoolFog)
        ((RGBColor *)output)->rgb.a = OURS_SampleFogTable((OursFogTable *)((uint8 *)g_pMainWorld + 0x08), position);
    else
        ((RGBColor *)output)->rgb.a = 0xff;
}
#endif
