// OURS: header name and LT1 field labels. Layout measured in the shared frustum
// setup and renderer consumers. Unrecovered members retain their measured spans.
#ifndef OURS_LT1_VIEW_PARAMS_H
#define OURS_LT1_VIEW_PARAMS_H

#include "basedefs_de.h"
#include "matrix_ops.h"

struct ViewBoxDef
{
    DVector m_COP;
    float m_WindowSize[2];
    float m_NearZ, m_FarZ;
};
struct ViewParams
{
    ViewBoxDef m_ViewBox;                     // +0x000
    int m_Rect[4];                             // +0x01c
    float m_fScreenMinX, m_fScreenMaxX;        // +0x02c
    float m_fScreenMinY, m_fScreenMaxY;        // +0x034
    int m_nScreenMinX, m_nScreenMaxX;          // +0x03c (rounded from the float bounds in this order)
    int m_nScreenMinY, m_nScreenMaxY;          // +0x044
    unsigned char m_Unknown04c[8];                      // +0x04c
    float m_fScreenWidth, m_fScreenHeight;      // +0x054
    float m_fHalfScreenWidth, m_fHalfScreenHeight; // +0x05c
    float m_fInvHalfScreenWidth, m_fInvHalfScreenHeight; // +0x064
    float m_fScreenCenterX, m_fScreenCenterY;   // +0x06c
    float m_fProjectionScaleX, m_fProjectionScaleY; // +0x074
    float m_fInvProjectionScaleX, m_fInvProjectionScaleY; // +0x07c
    float m_fProjectionScaleProduct;            // +0x084
    float m_NearZ, m_FarZ, m_ClipFarZ;          // +0x088 / +0x08c / +0x090
    float m_fFovXScale, m_fFovYScale;           // +0x094
    DMatrix m_mInvView;                          // +0x09c
    DMatrix m_mProjection;                       // +0x0dc
    DMatrix m_mView;                             // +0x11c
    DMatrix m_DeviceTimesProjection;             // +0x15c
    unsigned char m_Unknown19c[0x40];                    // +0x19c
    DMatrix m_FullTransform;                     // +0x1dc
    float m_fProjXScale, m_fProjXOffset;         // +0x21c
    float m_fProjYScale, m_fProjYOffset;
    float m_fProjZScale, m_fProjZOffset;
    DVector m_ViewPoints[5];                     // +0x234
    DPlane m_CSClipPlanes[6];                    // +0x270
    DPlane m_ClipPlanes[6];                      // +0x2d0
    DPlane m_ReallyCloseClipPlanes[6];            // +0x330
    DVector m_Up, m_Right, m_Forward;             // +0x390/+0x39c/+0x3a8 (Jupiter ViewParams order)
    DVector m_Pos;                               // +0x3b4
    DVector m_SkyViewPos;                        // +0x3c0
};

extern ViewParams g_ViewParams;
extern ViewParams g_SkyViewParams;

#endif
