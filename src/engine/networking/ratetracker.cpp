// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/shared/src/ratetracker.cpp). See docs/licensing.md.
// ratetracker.cpp -- RateTracker: a quantity's increment per second (net send/receive rates).
// Blood II 2.1 Server.dll 0x1b411 (ctor), 0x1b426 (Update), 0x1b452 (Cycle): the whole TU (link order
// parse_world_info.cpp < ratetracker.cpp < s_client.cpp).
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Seeded unit (recon/seeded/ratetracker): Jupiter runtime/shared/src/ratetracker.cpp, unchanged code (the
//   AVP2-Reconstructed copy has the same bodies); RateTracker::Init(float) is not linked in Server.dll.
// Layout (total, seconds, cycle time) as managers netmgr_lt1.h (IncSendCounter / IsClientInTrouble).
// Ours: these comments.

#include "bdefs.h"
#include "ratetracker.h"



RateTracker::RateTracker()
{
	m_Seconds = 0.0001f;
	m_CycleTime = 2.0f;
	m_Total = 0.0f;
}


void RateTracker::Init(float cycleTime)
{
	m_CycleTime = cycleTime;
}


void RateTracker::Update(float timeDelta)
{
	m_Seconds += timeDelta;
	
	if(m_CycleTime != 0.0f && m_Seconds > m_CycleTime)
	{
		Cycle();
	}
}


void RateTracker::Cycle()
{
	float curRate;

	// Carry the current rate into the next sample.
	curRate = GetRate();
	m_Seconds = 0.1f;
	m_Total = curRate * m_Seconds;
}




