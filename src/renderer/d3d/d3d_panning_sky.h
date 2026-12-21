#ifndef D3D_PANNING_SKY_H
#define D3D_PANNING_SKY_H

extern unsigned char *g_pCloudMapIntensity; // d3d.ren 2.1 RVA 0x52cb4, cloud-map grey levels.

struct SharedTexture;

// OURS: the cloud texture and X/Z panning inputs read by the D3D sky pass.
struct PanningSkyInfo
{
    SharedTexture *m_pCloudMap;
    float m_OffsetX, m_OffsetZ;
    float m_ScaleX, m_ScaleZ;
};

#endif
