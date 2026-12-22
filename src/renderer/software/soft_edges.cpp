// Shogo soft.ren symbols. Only the perspective pair has native EH frames.
#include "soft_edges.h"

CPolyEdge::CPolyEdge() {}
CPolyEdge::~CPolyEdge() {}

CPolyEdgeAffine::CPolyEdgeAffine() {}
CPolyEdgeAffine::~CPolyEdgeAffine() {}

void CPolyEdgeAffine::InitEdgeOnly(const CGradientsAffine &Gradients,
    const _SWPOINT *pVerts, int Top, int Bottom)
{
    Y = Ceil28_4(pVerts[Top].y);
    Height = Ceil28_4(pVerts[Bottom].y) - Y;
    if (Height > 0)
    {
        static long dN, dM, InitialNumerator;
        dN = pVerts[Bottom].y - pVerts[Top].y;
        dM = pVerts[Bottom].x - pVerts[Top].x;
        InitialNumerator = dM * 16 * Y - dM * pVerts[Top].y +
                           dN * pVerts[Top].x - 1 + dN * 16;
        FloorDivMod(InitialNumerator, dN * 16, X, ErrorTerm);
        FloorDivMod(dM * 16, dN * 16, XStep, Numerator);
        Denominator = dN * 16;
    }
}

void CPolyEdgeAffine::Init(const CGradientsAffine &Gradients,
    const _SWPOINT *pVerts, int Top, int Bottom)
{
    Y = Ceil28_4(pVerts[Top].y);
    Height = Ceil28_4(pVerts[Bottom].y) - Y;
    if (Height > 0)
    {
        static long dN, dM, InitialNumerator;
        dN = pVerts[Bottom].y - pVerts[Top].y;
        dM = pVerts[Bottom].x - pVerts[Top].x;
        InitialNumerator = dM * 16 * Y - dM * pVerts[Top].y +
                           dN * pVerts[Top].x - 1 + dN * 16;
        FloorDivMod(InitialNumerator, dN * 16, X, ErrorTerm);
        FloorDivMod(dM * 16, dN * 16, XStep, Numerator);
        Denominator = dN * 16;

        static float YPrestep, XPrestep;
        YPrestep = Fixed28_4ToFloat(Y * 16 - pVerts[Top].y);
        XPrestep = Fixed28_4ToFloat(X * 16 - pVerts[Top].x);

        U = (long)(Gradients.aU[Top] + YPrestep * Gradients.dUdY +
             XPrestep * Gradients.dUdX);
        UStep = Gradients.dUdY + XStep * Gradients.dUdX;
        UStepExtra = Gradients.dUdX;

        V = (long)(Gradients.aV[Top] + YPrestep * Gradients.dVdY +
             XPrestep * Gradients.dVdX);
        VStep = Gradients.dVdY + XStep * Gradients.dVdX;
        VStepExtra = Gradients.dVdX;

        Z = (long)(Gradients.aZ[Top] + YPrestep * Gradients.dZdY +
             XPrestep * Gradients.dZdX);
        ZStep = Gradients.dZdY + XStep * Gradients.dZdX;
        ZStepExtra = Gradients.dZdX;
    }
}
