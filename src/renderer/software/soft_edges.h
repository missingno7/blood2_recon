// Shogo soft.ren class and method names. Partial field views are OURS.
#ifndef SOFT_EDGES_H
#define SOFT_EDGES_H
#include "soft_gradients.h"
// Mac symbols and signatures. Round signed 28.4 coordinates upward,
// then carry the nonnegative remainder across subsequent scanlines.
inline float Fixed28_4ToFloat(long value) { return value * (1.0f / 16.0f); }

inline long Ceil28_4(long value)
{
    long numerator = value + 15;
    if (numerator >= 0)
        return numerator / 16;
    // Mac 0x628c..0x62bc forms the negated quotient before the remainder test.
    long quotient = -((-numerator) / 16);
    return quotient - ((-numerator) % 16 ? 1 : 0);
}

inline void FloorDivMod(long Numerator, long Denominator, long &Quotient, long &Remainder)
{
    if (Numerator >= 0)
    {
        Quotient = Numerator / Denominator;
        Remainder = Numerator % Denominator;
    }
    else
    {
        Quotient = -((-Numerator) / Denominator);
        Remainder = (-Numerator) % Denominator;
        if (Remainder)
        {
            --Quotient;
            Remainder = Denominator - Remainder;
        }
    }
}

class CPolyEdge {
public:
 CPolyEdge();
 virtual ~CPolyEdge();
};
// The affine destructor writes only its own vptr (0x9730), whereas
// the perspective destructor calls the base at 0x96e0.
class CPolyEdgeAffine {
public:
 CPolyEdgeAffine();
 virtual ~CPolyEdgeAffine();
 void Init(CGradientsAffine const &Gradients,const _SWPOINT *pVerts,int Top,int Bottom);
 void InitEdgeOnly(CGradientsAffine const &Gradients,const _SWPOINT *pVerts,int Top,int Bottom);
 void Step();
 void StepEdgeOnly();
 long X,XStep,Numerator,Denominator,ErrorTerm;
 int Y,Height;
 long U,UStep,UStepExtra;
 long V,VStep,VStepExtra;
 uint32 Z,ZStep,ZStepExtra;
};
class CPolyEdgePerspective : public CPolyEdge {
public:
 CPolyEdgePerspective();
 ~CPolyEdgePerspective();
 long X,XStep,Numerator,Denominator,ErrorTerm;
 int Y,Height;
 float OneOverZ, OneOverZStep, OneOverZStepExtra;
 float UOverZ, UOverZStep, UOverZStepExtra;
 float VOverZ, VOverZStep, VOverZStepExtra;
 uint32 Z,ZStep;
 void Step();
 void Init(CGradientsPerspective const &, const _SWPOINT *, int, int);
};
#endif
