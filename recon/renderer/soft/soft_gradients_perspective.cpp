// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original TU: CGradientsPerspective unit; Windows filename unknown (OURS working name). B2 soft.ren 0x7b70..0x8074,
// SDK 24.2a soft.ren 0x7d00..0x81bf. Init is UNPROVEN (loop scheduling / register residue, see the lane handoff).
#include "soft_gradients.h"

CGradientsPerspective::CGradientsPerspective()
{
}

CGradientsPerspective::~CGradientsPerspective()
{
}

// Hecker-style sub-texel rounding: the sign of dU/dX (dU/dY when dU/dX is zero) selects the 16.16 rounding bias.
void CGradientsPerspective::SetupRoundingModifiers(long *pModifier, float dUOverZdX, float dUOverZdY, float UOverZ, float OneOverZ)
{
    float dUdXIndicator = dUOverZdX * OneOverZ - UOverZ * dOneOverZdX;
    if (dUdXIndicator > 0)
    {
        *pModifier = 0x8000;
    }
    else if (dUdXIndicator < 0)
    {
        *pModifier = 0x7fff;
    }
    else
    {
        float dUdYIndicator = dUOverZdY * OneOverZ - UOverZ * dOneOverZdY;
        if (dUdYIndicator >= 0)
            *pModifier = 0x8000;
        else
            *pModifier = 0x7fff;
    }
}

void CGradientsPerspective::Init(const _SWPOINT *pPoints)
{
    // OURS: function-local statics (B2 .bss 0x3cc80..0x3cca3); a file-scope declaration changes the native frame
    // (0x44 instead of 0x4c). Native layout order (aLight, dX02, dY12, dX12, dLdX, dLdY, dY02) is not yet reproduced.
    static float aLight[3];
    static float dY02, dY12, dX02, dX12, dLdXf, dLdYf;
    const _SWPOINT *pPoint = pPoints;
    int i;

    float OneOverdX = 1.0f / ((float)((((pPoints[1].x - pPoints[2].x) * (pPoints[0].y - pPoints[2].y)) / 16) -
                                      (((pPoints[0].x - pPoints[2].x) * (pPoints[1].y - pPoints[2].y)) / 16)) * (1.0f / 16.0f));
    float OneOverdY = -OneOverdX;

    for (i = 0; i < 3; i++, pPoint++)
    {
        aOneOverZ[i] = pPoint->oneOverZ;
        aUOverZ[i] = pPoint->u * pPoint->oneOverZ;
        aVOverZ[i] = pPoint->v * pPoint->oneOverZ;
        aL[i] = (long)(pPoint->light * 65536.0f);
        aLight[i] = pPoint->light;
    }

    PrepareDeltaInput(pPoints, dY02, dY12, dX02, dX12);
    SetupDeltas(OneOverdX, OneOverdY, pPoints, dY02, dY12, dX02, dX12, aOneOverZ, &dOneOverZdX, &dOneOverZdY);
    SetupDeltas(OneOverdX, OneOverdY, pPoints, dY02, dY12, dX02, dX12, aUOverZ, &dUOverZdX, &dUOverZdY);
    SetupDeltas(OneOverdX, OneOverdY, pPoints, dY02, dY12, dX02, dX12, aVOverZ, &dVOverZdX, &dVOverZdY);
    SetupDeltas(OneOverdX, OneOverdY, pPoints, dY02, dY12, dX02, dX12, aLight, &dLdXf, &dLdYf);
    dLdX = (long)(dLdXf * 65536.0f);
    dLdY = (long)(dLdYf * 65536.0f);

    SetupRoundingModifiers(&dUdXModifier, dUOverZdX, dUOverZdY, aUOverZ[0], aOneOverZ[0]);
    SetupRoundingModifiers(&dVdXModifier, dVOverZdX, dVOverZdY, aVOverZ[0], aOneOverZ[0]);
}
