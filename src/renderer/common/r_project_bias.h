#ifndef R_PROJECT_BIAS_H
#define R_PROJECT_BIAS_H

#include "ours_lt1_view_params.h"
#include "r_texcoord_policy.h"

// Retain unbiased screen XY and use biased depth and RHW. Shogo Mac r_ProjectWithBias2 at 0x15203c.
template<class V, class TC>
inline void r_ProjectWithBias2(V *dest, DVector *source, float bias, TC *coords)
{
    float w, z;
    DVector v;
    w = 1.0f / (
        source->x * g_ViewParams.m_DeviceTimesProjection.m[3][0] +
        source->y * g_ViewParams.m_DeviceTimesProjection.m[3][1] +
        source->z * g_ViewParams.m_DeviceTimesProjection.m[3][2] +
        g_ViewParams.m_DeviceTimesProjection.m[3][3]);
    v.x = w * (
        source->x * g_ViewParams.m_DeviceTimesProjection.m[0][0] +
        source->y * g_ViewParams.m_DeviceTimesProjection.m[0][1] +
        source->z * g_ViewParams.m_DeviceTimesProjection.m[0][2] +
        g_ViewParams.m_DeviceTimesProjection.m[0][3]);
    v.y = w * (
        source->x * g_ViewParams.m_DeviceTimesProjection.m[1][0] +
        source->y * g_ViewParams.m_DeviceTimesProjection.m[1][1] +
        source->z * g_ViewParams.m_DeviceTimesProjection.m[1][2] +
        g_ViewParams.m_DeviceTimesProjection.m[1][3]);
    z = source->z + bias;
    w = 1.0f / (
        source->x * g_ViewParams.m_DeviceTimesProjection.m[3][0] +
        source->y * g_ViewParams.m_DeviceTimesProjection.m[3][1] +
        z * g_ViewParams.m_DeviceTimesProjection.m[3][2] +
        g_ViewParams.m_DeviceTimesProjection.m[3][3]);
    v.z = w * (
        source->x * g_ViewParams.m_DeviceTimesProjection.m[2][0] +
        source->y * g_ViewParams.m_DeviceTimesProjection.m[2][1] +
        z * g_ViewParams.m_DeviceTimesProjection.m[2][2] +
        g_ViewParams.m_DeviceTimesProjection.m[2][3]);
    dest->rhw = w;
    VEC_COPY(dest->m_Vec, v);
    TC::HandleTCoords(dest);
}

template<class V>
void r_ProjectWithBias(V *dest, DVector *source, float bias)
{
    r_ProjectWithBias2(dest, source, bias, (TCoord_NoTranslate*)NULL);
}

#endif
