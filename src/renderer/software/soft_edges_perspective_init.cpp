// 2.1 9da0. Original file: the one with the constructor and destructor (their exception tables at 63ce0 and these 1/16
// literals at 63d30 are one .data1 block). Kept apart for the reason given in soft_triangles.cpp.
// The affine form uses statics here. The perspective form uses locals.
#include "soft_edges.h"

void CPolyEdgePerspective::Init(const CGradientsPerspective &Gradients,
    const _SWPOINT *pVerts, int Top, int Bottom)
{
    Y = Ceil28_4(pVerts[Top].y);
    Height = Ceil28_4(pVerts[Bottom].y) - Y;
    if (Height > 0)
    {
        long dN, dM, InitialNumerator;
        dN = pVerts[Bottom].y - pVerts[Top].y;
        dM = pVerts[Bottom].x - pVerts[Top].x;
        InitialNumerator = dM * 16 * Y - dM * pVerts[Top].y +
                           dN * pVerts[Top].x - 1 + dN * 16;
        FloorDivMod(InitialNumerator, dN * 16, X, ErrorTerm);
        FloorDivMod(dM * 16, dN * 16, XStep, Numerator);
        Denominator = dN * 16;

        float YPrestep, XPrestep;
        YPrestep = Fixed28_4ToFloat(Y * 16 - pVerts[Top].y);
        XPrestep = Fixed28_4ToFloat(X * 16 - pVerts[Top].x);

        ours_OneOverZ = (Gradients.aOneOverZ[Top] + YPrestep * Gradients.dOneOverZdY +
             XPrestep * Gradients.dOneOverZdX);
        ours_OneOverZStep = Gradients.dOneOverZdY + XStep * Gradients.dOneOverZdX;
        ours_OneOverZStepExtra = Gradients.dOneOverZdX;

        ours_UOverZ = (Gradients.aUOverZ[Top] + YPrestep * Gradients.dUOverZdY +
             XPrestep * Gradients.dUOverZdX);
        ours_UOverZStep = Gradients.dUOverZdY + XStep * Gradients.dUOverZdX;
        ours_UOverZStepExtra = Gradients.dUOverZdX;

        ours_VOverZ = (Gradients.aVOverZ[Top] + YPrestep * Gradients.dVOverZdY +
             XPrestep * Gradients.dVOverZdX);
        ours_VOverZStep = Gradients.dVOverZdY + XStep * Gradients.dVOverZdX;
        ours_VOverZStepExtra = Gradients.dVOverZdX;

        Z = (long)(Gradients.aZ[Top] + YPrestep * Gradients.dZdY +
             XPrestep * Gradients.dZdX);
        ZStep = Gradients.dZdY + XStep * Gradients.dZdX;
    }
}
