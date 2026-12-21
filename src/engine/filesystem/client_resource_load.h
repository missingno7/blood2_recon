// OURS: reconstructed declarations.
#ifndef ENGINE_CLIENT_RESOURCE_LOAD_H
#define ENGINE_CLIENT_RESOURCE_LOAD_H

// Engine declarations for setupobject.cpp.

#include "basedefs_de.h"

class CClientMgr;
class DObject;
struct FileRef_t;
struct InternalObjectSetup_t;
struct Model_t;
struct Sprite_t;

DRESULT LoadSprite(CClientMgr *pClientMgr, FileRef_t *pRef, Sprite_t **ppSprite);  // 0x58970 (S)

#endif
