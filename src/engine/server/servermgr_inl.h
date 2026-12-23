// OURS: inline server manager construction and teardown. Original file name unknown.
#ifndef ENGINE_SERVERMGR_INL_H
#define ENGINE_SERVERMGR_INL_H

#include "servermgr_lt1.h"

// Server.dll 0x20f30 and 0x2106e.
#include "motion_inl.h"

inline CServerMgr::CServerMgr()
{
}

inline CServerMgr::~CServerMgr()
{
	Term();
}

#endif
