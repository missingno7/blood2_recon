// OURS: reconstructed declarations.
#ifndef ENGINE_OBJECTMGR_H
#define ENGINE_OBJECTMGR_H

// Engine declarations for objectmgr.cpp.

#include "basedefs_de.h"

class DObject;
struct Attachment_t;
struct ModelInstance_t;
struct ObjectMgr_t;
#include "object_type_fns.h"

extern ObjectTypeFns g_ObjectTypeFns[NUM_OBJECTTYPES];
D_WORD om_IncFrameCode(ObjectMgr_t *pMgr);  // 0x425a0 (S)

#endif
