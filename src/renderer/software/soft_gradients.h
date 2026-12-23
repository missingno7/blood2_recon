// Shared triangle gradients and software vertex layout.
// Original file name unknown. Shogo Linux names the classes, methods, and parameter types.
// OURS: header, field names, and placement of the inline helpers.
// Reconstructed source, not original Monolith source.
#ifndef SOFT_GRADIENTS_H
#define SOFT_GRADIENTS_H
#include "r_common.h"

// OURS: 0x1c-byte software vertex shared by the rasterizer (soft_polyraster.cpp) and the gradient units; x/y are 28.4
// fixed point. The depth is scaled from TLVertex z and the light index selects a palette ramp.
struct _SWPOINT
{
    long x, y;
    float u, v;
    float oneOverZ;
    float z;            // Depth from 0 to 65535.
    long light;         // Index into the palette ramp.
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

    long aU[3], aV[3], aZ[3];          // Texture gradient steps in 16.16 fixed point.
    long dUdX, dUdY;
    long dVdX, dVdY;
    long dZdX, dZdY;                   // +0x38 (depth)
};

class CGradientsPerspective : public CGradients
{
public:
    CGradientsPerspective();
    ~CGradientsPerspective();
    void Init(const _SWPOINT *pPoints);
    void SetupRoundingModifiers(long *pModifier, float dUOverZdX, float dUOverZdY, float UOverZ, float OneOverZ);

    float aOneOverZ[3];
    float aUOverZ[3];
    float aVOverZ[3];
    long aZ[3];                        // +0x28 (16.16 depth)
    float dOneOverZdX, dOneOverZdY;
    float dUOverZdX, dUOverZdY;
    float dVOverZdX, dVOverZdY;
    long dZdX, dZdY;                   // +0x4c (16.16 depth)
    long dUdXModifier, dVdXModifier;
};

#endif
