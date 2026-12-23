// Reconstructed source, not original Monolith source.
// Shared texture-cache entry. Original header name unknown.
#ifndef ENGINE_SHARED_TEXTURE_H
#define ENGINE_SHARED_TEXTURE_H

#include "dlink.h"

#define ST_TAGGED (1UL << 0)  // Marked as used during client texture collection.

// The client texture bank allocates each entry as 0x24 bytes.
// shellnet and C_Util mark used entries through the tag bit.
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
