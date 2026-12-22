#ifndef R_SHARED_TEXTURE_H
#define R_SHARED_TEXTURE_H

#include "r_common.h"

struct TextureQ_t;
struct FileIdentifier_t;
struct TextureData_t;
struct RTexture_t;
#ifdef D3D_SDK242
struct RTextureNode;
#endif
struct SoftTexture_t;

// Engine-owned texture handle. The renderer owns the binding and both queue heads.
// See lt1_port_abi.h for the per-field client and renderer witnesses.
struct SharedTexture
{
    uint32 m_Flags;              // +0x00
    TextureData_t *m_pEngineData;      // +0x04
#ifdef RENDERER_SOFT
    SoftTexture_t *m_pRenderData;      // +0x08
#elif defined(D3D_SDK242)
    RTextureNode *m_pRenderData;     // +0x08
#else
    RTexture_t *m_pRenderData;         // +0x08
#endif
    DLink m_Link;                   // +0x0c
    TextureQ_t *m_pQueues[2];          // +0x18, one head per queue slot
    FileIdentifier_t *m_pFile;                   // +0x20, engine file identifier
};

#endif
