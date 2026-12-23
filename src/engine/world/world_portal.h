// OURS: world portal data. Original file name unknown.
#ifndef ENGINE_WORLD_PORTAL_H
#define ENGINE_WORLD_PORTAL_H

#include "basetypes_de.h"

// Portal (0x24 bytes). Shogo calls it UserPortal_t (VisitPVSRequest::m_PortalTest).
struct WorldPortal_t
{
    char            *m_pName;
    D_WORD          m_Unknown04;
    D_WORD          m_Flags;            // +0x06 PORTAL_ (sm_SetPortalFlags)
    D_WORD          m_Index;
    D_WORD          m_Unknown0A;
    DVector         m_Center;
    DVector         m_Dims;
};

#endif
