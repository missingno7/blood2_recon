// Segment intersection of the client interface, the counterpart of s_intersect.cpp.
// File name inferred: Client.exe has the function between client_filemgr.cpp and client_ticks.cpp, outside clientde_impl.cpp,
// where the later versions keep it.
// Based on AVP2-Reconstructed src/client/clientde_impl.cpp.
// Reconstructed source, not original Monolith source.
#include "servermgr_lt1.h"
#include "clientmgr_lt1.h"
#include "full_intersect_line.h"
#include "client_interface.h"

DBOOL ci_IntersectSegment(ClientIntersectQuery *pQuery, ClientIntersectInfo *pInfo)
{
	if(g_pClientMgr && g_pClientMgr->m_pCurShell && g_pClientMgr->m_pCurShell->m_pWorld &&
		g_pClientMgr->m_pCurShell->m_pWorld->m_pWorldBsp)
	{
		return i_IntersectSegment(pQuery, pInfo, g_pClientMgr->m_pCurShell->m_pWorld->m_pWorldBsp, DFALSE);
	}

	return DFALSE;
}
