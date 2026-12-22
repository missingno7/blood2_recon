// Shogo Mac setupmodel.cpp contains the affine triangle gradients.
// Blood II soft.ren 0x7780..0x7b69. SDK 24.2a soft.ren 0x7980..0x7cff.
// Keep separate from perspective gradients to preserve exception-table and literal order.
#include "soft_gradients.h"

// PrepareDeltaInput scratch deltas. Keep the declaration order for the layout at soft.ren 0x3cc70..0x3cc7c.
float fXDelta2;
float fXDelta1;
float fYDelta2;
float fYDelta1;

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
        aZ[i] = (long)(pPoints[i].z * 65536.0f);
    }

    PrepareDeltaInput(pPoints, fYDelta1, fYDelta2, fXDelta1, fXDelta2);
    SetupDeltas(OneOverdX, OneOverdY, pPoints, fYDelta1, fYDelta2, fXDelta1, fXDelta2, aU, &dUdX, &dUdY);
    SetupDeltas(OneOverdX, OneOverdY, pPoints, fYDelta1, fYDelta2, fXDelta1, fXDelta2, aV, &dVdX, &dVdY);
    SetupDeltas(OneOverdX, OneOverdY, pPoints, fYDelta1, fYDelta2, fXDelta1, fXDelta2, aZ, &dZdX, &dZdY);
}
