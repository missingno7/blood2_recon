// Shogo soft.ren class and method names. Partial field views are OURS.
#ifndef SOFT_EDGES_H
#define SOFT_EDGES_H
#include "soft_gradients.h"
// Mac symbols and signatures. Round signed 28.4 coordinates upward,
// then carry the nonnegative remainder across subsequent scanlines.
inline float Fixed28_4ToFloat(long ours_value) { return ours_value * (1.0f / 16.0f); }

inline long Ceil28_4(long ours_value)
{
    long ours_n = ours_value + 15;
    if (ours_n >= 0)
        return ours_n / 16;
    // Mac 0x628c..0x62bc forms the negated quotient before the remainder test.
    long ours_q = -((-ours_n) / 16);
    return ours_q - ((-ours_n) % 16 ? 1 : 0);
}

inline void FloorDivMod(long Numerator, long Denominator, long &ours_quotient, long &ours_remainder)
{
    if (Numerator >= 0)
    {
        ours_quotient = Numerator / Denominator;
        ours_remainder = Numerator % Denominator;
    }
    else
    {
        ours_quotient = -((-Numerator) / Denominator);
        ours_remainder = (-Numerator) % Denominator;
        if (ours_remainder)
        {
            --ours_quotient;
            ours_remainder = Denominator - ours_remainder;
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
 float ours_OneOverZ, ours_OneOverZStep, ours_OneOverZStepExtra;
 float ours_UOverZ, ours_UOverZStep, ours_UOverZStepExtra;
 float ours_VOverZ, ours_VOverZStep, ours_VOverZStepExtra;
 uint32 Z,ZStep;
 void Step();
 void Init(CGradientsPerspective const &, const _SWPOINT *, int, int);
};
#endif
