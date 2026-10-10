// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original TU: CGradientsAffine unit; Windows filename unknown (OURS working name). B2 soft.ren 0x7780..0x7b69,
// SDK 24.2a soft.ren 0x7980..0x7cff. Separate object from the perspective unit: native .data1 places this unit's
// EH tables and float constants (0x63a80..0x63adf) before the perspective unit's; one object emits all EH tables first.
#include "soft_gradients.h"

// OURS names: PrepareDeltaInput outputs. Native keeps them in .bss 0x3cc70..0x3cc7c in the order dY02, dY12, dX02,
// dX12. ICL 3.0 lays out these globals in reverse declaration order (function/file statics are laid out by use and
// cannot produce that order), hence the declaration order below.
float g_AffineDX12;
float g_AffineDX02;
float g_AffineDY12;
float g_AffineDY02;

CGradientsAffine::CGradientsAffine()
{
}

CGradientsAffine::~CGradientsAffine()
{
}

void CGradientsAffine::Init(const _SWPOINT *pPoints)
{
    int i;

    float OneOverdX = 1.0f / ((float)((((pPoints[1].x - pPoints[2].x) * (pPoints[0].y - pPoints[2].y)) / 16) -
                                      (((pPoints[0].x - pPoints[2].x) * (pPoints[1].y - pPoints[2].y)) / 16)) * (1.0f / 16.0f));
    float OneOverdY = -OneOverdX;

    for (i = 0; i < 3; i++)
    {
        aU[i] = (long)(pPoints[i].u * 65536.0f);
        aV[i] = (long)(pPoints[i].v * 65536.0f);
        aL[i] = (long)(pPoints[i].light * 65536.0f);
    }

    PrepareDeltaInput(pPoints, g_AffineDY02, g_AffineDY12, g_AffineDX02, g_AffineDX12);
    SetupDeltas(OneOverdX, OneOverdY, pPoints, g_AffineDY02, g_AffineDY12, g_AffineDX02, g_AffineDX12, aU, &dUdX, &dUdY);
    SetupDeltas(OneOverdX, OneOverdY, pPoints, g_AffineDY02, g_AffineDY12, g_AffineDX02, g_AffineDX12, aV, &dVdX, &dVdY);
    SetupDeltas(OneOverdX, OneOverdY, pPoints, g_AffineDY02, g_AffineDY12, g_AffineDX02, g_AffineDX12, aL, &dLdX, &dLdY);
}
