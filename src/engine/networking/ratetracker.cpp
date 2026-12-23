// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/shared/src/ratetracker.cpp). See docs/licensing.md.
// Reconstructed source, not original Monolith source.
// Tracks a quantity's rate per second.
// The file name follows Jupiter and the Blood II link order.
// Server.dll: constructor 0x1b411, Update 0x1b426, Cycle 0x1b452.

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




