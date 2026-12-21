// RECONSTRUCTED SOURCE -- NOT original Monolith source. OURS private header for the software triangle-gradient units.
// Class/method names and parameter types: Shogo Linux soft.ren symbols (CGradients::PrepareDeltaInput(const _SWPOINT*,
// float&, float&, float&, float&), CGradients::SetupDeltas(float, float, const _SWPOINT*, float, float, float, float,
// float*|long*, ...), CGradientsAffine/CGradientsPerspective::Init(const _SWPOINT*), SetupRoundingModifiers(long*, float,
// float, float, float)). Field names and the _SWPOINT field names are OURS (binary-derived offsets, Hecker-style
// gradient semantics). PrepareDeltaInput/SetupDeltas are never emitted in Blood II soft.ren: OURS inline in the class.
// The third Shogo overload SetupDeltas(..., unsigned long*, long*, long*) has no Blood II caller here and is omitted.
#ifndef SOFT_GRADIENTS_H
#define SOFT_GRADIENTS_H
#include "r_common.h"

// OURS: 0x1c-byte software vertex shared by the rasterizer (soft_polyraster.cpp) and the gradient units; x/y are 28.4
// fixed point (the gradient code divides their products by 16). +0x14 is the depth (TLVertex z * 65535): the strict
// DrawScanLineAffineStipple z-buffer-tests the gradient interpolated from it. +0x18 is the light-table index.
struct _SWPOINT
{
    long x, y;          // +0x00, +0x04
    float u, v;         // +0x08, +0x0c
    float oneOverZ;     // +0x10
    float z;            // +0x14 depth (0..65535)
    long light;         // +0x18 light-table index (not read by the gradient units)
};

class CGradients
{
public:
    CGradients();
    virtual ~CGradients();

    void PrepareDeltaInput(const _SWPOINT *pPoints, float &dY02, float &dY12, float &dX02, float &dX12)
    {
        dY02 = (float)(pPoints[0].y - pPoints[2].y) * (1.0f / 16.0f);
        dY12 = (float)(pPoints[1].y - pPoints[2].y) * (1.0f / 16.0f);
        dX02 = (float)(pPoints[0].x - pPoints[2].x) * (1.0f / 16.0f);
        dX12 = (float)(pPoints[1].x - pPoints[2].x) * (1.0f / 16.0f);
    }
    void SetupDeltas(float OneOverdX, float OneOverdY, const _SWPOINT *pPoints,
                     float dY02, float dY12, float dX02, float dX12,
                     float *pValues, float *pdX, float *pdY)
    {
        *pdX = OneOverdX * (((pValues[1] - pValues[2]) * dY02) - ((pValues[0] - pValues[2]) * dY12));
        *pdY = OneOverdY * (((pValues[1] - pValues[2]) * dX02) - ((pValues[0] - pValues[2]) * dX12));
    }
    void SetupDeltas(float OneOverdX, float OneOverdY, const _SWPOINT *pPoints,
                     float dY02, float dY12, float dX02, float dX12,
                     long *pValues, long *pdX, long *pdY)
    {
        *pdX = (long)(OneOverdX * (((float)(pValues[1] - pValues[2]) * dY02) - ((float)(pValues[0] - pValues[2]) * dY12)));
        *pdY = (long)(OneOverdY * (((float)(pValues[1] - pValues[2]) * dX02) - ((float)(pValues[0] - pValues[2]) * dX12)));
    }
};

class CGradientsAffine : public CGradients
{
public:
    CGradientsAffine();
    ~CGradientsAffine();
    void Init(const _SWPOINT *pPoints);

    long aU[3], aV[3], aZ[3];          // +0x04, +0x10, +0x1c (16.16)
    long dUdX, dUdY;                   // +0x28
    long dVdX, dVdY;                   // +0x30
    long dZdX, dZdY;                   // +0x38 (depth)
};

class CGradientsPerspective : public CGradients
{
public:
    CGradientsPerspective();
    ~CGradientsPerspective();
    void Init(const _SWPOINT *pPoints);
    void SetupRoundingModifiers(long *pModifier, float dUOverZdX, float dUOverZdY, float UOverZ, float OneOverZ);

    float aOneOverZ[3];                // +0x04
    float aUOverZ[3];                  // +0x10
    float aVOverZ[3];                  // +0x1c
    long aZ[3];                        // +0x28 (16.16 depth)
    float dOneOverZdX, dOneOverZdY;    // +0x34
    float dUOverZdX, dUOverZdY;        // +0x3c
    float dVOverZdX, dVOverZdY;        // +0x44
    long dZdX, dZdY;                   // +0x4c (16.16 depth)
    long dUdXModifier, dVdXModifier;   // +0x54
};

#endif
