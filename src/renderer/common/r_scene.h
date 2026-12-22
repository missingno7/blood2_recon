#ifndef R_SCENE_H
#define R_SCENE_H

#include "r_common.h"
#include "basetypes_de.h"

#define DRAWMODE_NORMAL 1
#define DRAWMODE_OBJECTLIST 2

class DObject;
struct ModelHookData_t;

// Scene submitted by CClientMgr::Render. The profiling counters belong to the client.
struct SceneDesc_t
{
    int m_DrawMode;                         // +0x00
    uint32 *m_pTicks_RenderObjects;         // +0x04
    uint32 *m_pTicks_RenderModels;          // +0x08
    uint32 *m_pTicks_RenderSprites;         // +0x0c
    uint32 *m_pTicks_RenderWorldModels;     // +0x10
    uint32 *m_pTicks_Render_ParticleSystems;// +0x14
    uint32 *m_pTicks_Lighting;              // +0x18
    DVector m_GlobalModelLightAdd;         // +0x1c
    DVector m_GlobalModelDirAdd;           // +0x28
    RenderContext_t *m_pRenderContext;    // +0x34
    DVector m_GlobalLightColor;           // +0x38
    DVector m_GlobalLightDir;             // +0x44
    DVector m_GlobalLightScale;           // +0x50
    DVector m_GlobalLightAdd;             // +0x5c
    float m_FrameTime;                      // +0x68
    WORD m_FrameCode;                      // +0x6c
    SkyDef m_SkyDef;                       // +0x70
    DObject **m_pSkyObjects;               // +0xa0
    int m_nSkyObjects;                      // +0xa4
    DRect m_Rect;                          // +0xa8
    float m_xFov, m_yFov, m_FarZ;           // +0xb8
    DVector m_Pos;                        // +0xc4
    DRotation m_Rotation;                  // +0xd0
    DObject **m_pObjectList;               // +0xe0
    int m_ObjectListSize;                   // +0xe4
    void (*m_ModelHookFn)(OursModelHookData *pData, void *pUser); // +0xe8, IClientDE::SetModelHook
    void *m_ModelHookUser;                  // +0xec
};

#endif
