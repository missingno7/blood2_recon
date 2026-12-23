// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/server/s_intersect.cpp). See docs/licensing.md.
// Segment intersection of the server interface. Jupiter and AVP2-Reconstructed name s_intersect.cpp.
// The Linux build of Shogo has this function in a file of its own.
// Reconstructed source, not original Monolith source.
#include "servermgr_lt1.h"
#include "quat_lt1.h"
#include "full_intersect_line.h"

// Client.exe 0x49a10, Server.dll 0x1dba9.
DBOOL ServerIntersectSegment(IntersectQuery *pQuery, IntersectInfo *pInfo)
{
	if (!g_pServerMgr || !g_pServerMgr->m_pWorld)
		return FALSE;

	return i_IntersectSegment(pQuery, pInfo, g_pServerMgr->m_pWorld->m_pWorldBsp, TRUE);
}
