// OURS: reconstructed declarations.
#ifndef ENGINE_RENDER_HOOKS_H
#define ENGINE_RENDER_HOOKS_H

// Engine declarations for render.cpp.

#include "bdefs.h"

class CClientMgr;
class DObject;
struct Attachment_t;
struct SharedTexture;

extern RMode g_RMode;  // 0x490fb0 (J name)
extern BOOL g_bNullRender;  // Client.exe 0x49029c "NullRender" (A) name
DRESULT r_InitRender(CClientMgr *pClientMgr,RMode *pMode);  // 0x45230

#endif
