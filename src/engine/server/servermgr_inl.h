// OURS: reconstructed declarations.
#ifndef OURS_SERVERMGR_INL_H
#define OURS_SERVERMGR_INL_H

#include "servermgr_lt1.h"

// The CServerMgr constructor and destructor are inline in the original ServerMgr.h (COMDATs first emitted by
// server_interface.cpp, Server 0x20f30/0x2106e, and ClientShell.cpp in Client; the Mac build calls them out of
// line).
#include "motion_inl.h"

inline CServerMgr::CServerMgr()
{
}

inline CServerMgr::~CServerMgr()
{
	Term();
}

#endif
