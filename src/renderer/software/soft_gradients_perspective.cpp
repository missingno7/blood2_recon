// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original TU: CGradientsPerspective unit; Windows filename unknown (OURS working name). B2 soft.ren 0x7b70..0x8074,
// SDK 24.2a soft.ren 0x7d00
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

// Mac FloatToFixed16_16__Ff, same conversion as soft_triangles.cpp.
inline long FloatToFixed16_16(float ours_f) { return (long)(ours_f*65536.0f); }

void CGradientsPerspective::Init(const _SWPOINT *pPoints)
{
    // Linux local static names. Keep the unrounded depths for SetupDeltas.
    static float fZ[3];
    static float fYDelta1, fYDelta2, fXDelta1, fXDelta2, fDzDx, fDzDy;
    int i;

    float OneOverdX = 1.0f / ((float)((((pPoints[1].x - pPoints[2].x) * (pPoints[0].y - pPoints[2].y)) / 16) -
                                      (((pPoints[0].x - pPoints[2].x) * (pPoints[1].y - pPoints[2].y)) / 16)) * (1.0f / 16.0f));
    float OneOverdY = -OneOverdX;

    for (i = 0; i < 3; i++)
    {
        aOneOverZ[i] = pPoints[i].oneOverZ;
        aUOverZ[i] = pPoints[i].u * pPoints[i].oneOverZ;
        aVOverZ[i] = pPoints[i].v * pPoints[i].oneOverZ;
        fZ[i] = pPoints[i].z;
        aZ[i] = FloatToFixed16_16(fZ[i]);
    }

    PrepareDeltaInput(pPoints, fYDelta1, fYDelta2, fXDelta1, fXDelta2);
    SetupDeltas(OneOverdX, OneOverdY, pPoints, fYDelta1, fYDelta2, fXDelta1, fXDelta2, aOneOverZ, &dOneOverZdX, &dOneOverZdY);
    SetupDeltas(OneOverdX, OneOverdY, pPoints, fYDelta1, fYDelta2, fXDelta1, fXDelta2, aUOverZ, &dUOverZdX, &dUOverZdY);
    SetupDeltas(OneOverdX, OneOverdY, pPoints, fYDelta1, fYDelta2, fXDelta1, fXDelta2, aVOverZ, &dVOverZdX, &dVOverZdY);
    SetupDeltas(OneOverdX, OneOverdY, pPoints, fYDelta1, fYDelta2, fXDelta1, fXDelta2, fZ, &fDzDx, &fDzDy);
    dZdX = FloatToFixed16_16(fDzDx);
    dZdY = FloatToFixed16_16(fDzDy);

    SetupRoundingModifiers(&dUdXModifier, dUOverZdX, dUOverZdY, aUOverZ[0], aOneOverZ[0]);
    SetupRoundingModifiers(&dVdXModifier, dVOverZdX, dVOverZdY, aVOverZ[0], aOneOverZ[0]);
}

