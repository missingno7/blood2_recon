// OURS: reconstructed declarations.
#ifndef ENGINE_SHARED_TEXTURE_H
#define ENGINE_SHARED_TEXTURE_H

#include "dlink.h"

// Client texture entry (0x24 bytes, the ClientMgr texture bank). Tag bits at
// +0x00 are set by shellnet and C_Util. The engine buffer at +0x04 and renderer
// data at +0x08 are independently corroborated by render.cpp and the renderer.
struct SharedTexture
{
    unsigned long m_Flags;
    struct TextureData *m_pEngineData;
    void *m_pRenderData;
    DLink m_Link;
    unsigned long m_Unk18[2];
    struct FileIdentifier_t *m_pFile;
};

#endif
