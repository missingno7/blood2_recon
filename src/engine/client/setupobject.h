// Reconstructed source, not original Monolith source.
// Client object setup parameters. Original header name unknown.
#ifndef ENGINE_SETUPOBJECT_H
#define ENGINE_SETUPOBJECT_H

#include "file_ref.h"
#include "basedefs_de.h"

// InternalObjectSetup_t is named in Shogo symbols.
typedef struct InternalObjectSetup_t
{
    FileRef_t m_Filename;                  // +0x00, 0x0c bytes
    FileRef_t m_SkinName;                  // +0x0c, 0x0c bytes
    ObjectCreateStruct *m_pSetup;           // +0x18
} InternalObjectSetup;

DRESULT so_ExtraInit(class CClientMgr *pClientMgr, class DObject *pObject, InternalObjectSetup_t *pSetup, int bLocalFromServer);  // 0x58ef0 (S)

#endif
