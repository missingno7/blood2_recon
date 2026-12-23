// OURS: object manager entry points. Original file name unknown.
#ifndef ENGINE_OBJECTMGR_H
#define ENGINE_OBJECTMGR_H


#include "basedefs_de.h"

class DObject;
struct Attachment_t;
struct ModelInstance_t;
struct ObjectMgr_t;
#include "object_type_fns.h"

extern ObjectTypeFns g_ObjectInfos[NUM_OBJECTTYPES];
D_WORD om_IncFrameCode(ObjectMgr_t *pMgr);  // Client.exe 0x425a0. (S)

void		om_ClearSerializeIDs(ObjectMgr_t *pMgr);  // Server.dll 0x1af2d. (S)

#endif
