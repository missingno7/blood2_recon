// OURS: reconstructed declarations.
#ifndef ENGINE_SETUPOBJECT_H
#define ENGINE_SETUPOBJECT_H

#include "file_ref.h"
#include "basedefs_de.h"

// Shogo type name. The two file references and create-structure pointer
// occupy +0x00, +0x0c and +0x18 in the LT1 setup calls.
typedef struct InternalObjectSetup_t
{
    FileRef_t m_Filename;                  // +0x00, 0x0c bytes
    FileRef_t m_SkinName;                  // +0x0c, 0x0c bytes
    ObjectCreateStruct *m_pSetup;           // +0x18
} InternalObjectSetup;

DRESULT so_ExtraInit(class CClientMgr *pClientMgr, class DObject *pObject, InternalObjectSetup_t *pSetup, int bLocalFromServer);  // 0x58ef0 (S)

#endif
