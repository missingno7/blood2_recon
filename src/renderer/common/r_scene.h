#ifndef R_SCENE_H
#define R_SCENE_H

#include "r_common.h"

struct LTObject;

// OURS: renderer view of the engine SceneDesc_t.
// The profiling slots and sky/object offsets have independent client-side
// witnesses in lt1_port_abi.h.
struct LMSceneDesc
{
    int m_DrawMode;                         // +0x00
    uint32 *m_pTicks_RenderObjects;         // +0x04
    uint32 *m_pTicks_RenderModels;          // +0x08
    uint32 *m_pTicks_RenderSprites;         // +0x0c
    uint32 *m_pTicks_RenderWorldModels;     // +0x10
    uint32 *m_pTicks_Render_ParticleSystems;// +0x14
    uint32 *m_pTicks_Lighting;              // +0x18
    uint8 m_Unknown1c[0x4c];
    float m_FrameTime;                      // +0x68
    uint8 m_Unknown6c[0x1c];
    DVector m_ViewMin, m_ViewMax;           // +0x88, +0x94
    LTObject **m_pSkyObjects;               // +0xa0
    int m_nSkyObjects;                      // +0xa4
    uint8 m_Unknowna8[0x38];
    LTObject **m_pObjectList;               // +0xe0
    int m_ObjectListSize;                   // +0xe4
};

#endif
