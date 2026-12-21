// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/shared/lttimer.cpp). See docs/licensing.md.
// lttimer.cpp -- LTTimer, the client update-rate timer (Client_t::m_Timer).
// Blood II 2.1 Server.dll 0x13762..0x137ff (the whole TU), Client.exe 0x35de0..0x35ea7.
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Seeded unit (recon/seeded/engine_avp2): AVP2-Reconstructed src/shared/lttimer.cpp (= Jupiter
//   runtime/shared/src/lttimer.cpp) back-evolved to LT1. File name: the seed's; the link order fits
//   (LocalDriver.cpp < lttimer.cpp < model_load.cpp).
// Names: Shogo Linux server.dll symbols (LTTimer::LTTimer, SetUpdateRate, GetUpdateRate, Update).
// The class is declared in the managers unit's servermgr_lt1.h (Client_t embeds it).
// LT1 vs the seed: the elapsed time is CountMS() * 0.001f (fmul 0.001f, Server.dll 0x42574).
#include <math.h>
#include "servermgr_lt1.h"



LTTimer::LTTimer()
{
	m_UpdateRate = 0.0f;
	m_Adjust = 0.0f;
}


void LTTimer::SetUpdateRate(float rate)
{
	m_UpdateRate = rate;
	m_Adjust = 0.0f;
	m_Counter.StartMS();
}


float LTTimer::GetUpdateRate()
{
	return m_UpdateRate;
}


BOOL LTTimer::Update()
{
	float secondsElapsed, invUpdateRate;

	if(m_UpdateRate == 0.0f)
		return FALSE;

	invUpdateRate = 1.0f / m_UpdateRate;

	secondsElapsed = (m_Counter.CountMS() * 0.001f) + m_Adjust;
	if(secondsElapsed > invUpdateRate)
	{
		m_Adjust = (float)fmod(secondsElapsed, invUpdateRate);
		m_Counter.StartMS();
		return TRUE;
	}
	else
	{
		return FALSE;
	}
}
