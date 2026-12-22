// Shogo soft.ren class and method names. Partial field views are OURS.
#ifndef SOFT_EDGES_H
#define SOFT_EDGES_H
#include "soft_gradients.h"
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
 void Init(CGradientsPerspective const &, const _SWPOINT *, int, int);
};
#endif
