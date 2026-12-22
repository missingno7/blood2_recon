// OURS: reconstructed declarations.
#ifndef ENGINE_WORLD_PORTAL_H
#define ENGINE_WORLD_PORTAL_H

#include "basetypes_de.h"

// Portal (0x24 bytes). Shogo calls it UserPortal_t (VisitPVSRequest::m_PortalTest).
typedef struct WorldPortal_t
{
    char            *m_pName;           // +0x00
    D_WORD          m_Unknown04;        // +0x04 (read from the file)
    D_WORD          m_Flags;            // +0x06 PORTAL_ (sm_SetPortalFlags)
    D_WORD          m_Index;            // +0x08
    D_WORD          m_Unknown0A;
    DVector         m_Center;           // +0x0c
    DVector         m_Dims;             // +0x18
} WorldPortal;

#endif
