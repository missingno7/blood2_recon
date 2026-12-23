// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/shared/lttimer.cpp). See docs/licensing.md.
// Reconstructed source, not original Monolith source.
// LTTimer tracks the client update rate. CountMS returns milliseconds.
// Later source and link order suggest lttimer.cpp. Shogo Linux names its methods.
// Server.dll 0x13762-0x137ff; Client.exe 0x35de0-0x35ea7.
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

	secondsElapsed = (m_Counter.CountMS() / 1000.0f) + m_Adjust;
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
