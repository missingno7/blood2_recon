// OURS: reconstructed declarations.
#ifndef ENGINE_SHARED_TEXTURE_H
#define ENGINE_SHARED_TEXTURE_H

#include "dlink.h"

#define ST_TAGGED (1UL << 0)  // Marked as used during client texture collection.

// Client texture entry (0x24 bytes, the ClientMgr texture bank). Tag bits at
// +0x00 are set by shellnet and C_Util. The engine buffer at +0x04 and renderer
// data at +0x08 are independently corroborated by render.cpp and the renderer.
struct SharedTexture
{
    unsigned long m_Flags;                       // +0x00 ST_ (A) tag bits
    struct TextureData *m_pEngineData;           // +0x04 engine buffer
    void *m_pRenderData;                         // +0x08 renderer data
    DLink m_Link;                                // +0x0c
    void *m_pQueues[2];                          // +0x18 renderer queue heads (TextureQ_t, r_shared_texture.h)
    struct FileIdentifier_t *m_pFile;            // +0x20
};

#endif
