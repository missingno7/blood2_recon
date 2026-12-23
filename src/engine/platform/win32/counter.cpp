// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/kernel/sys/win/counter.cpp). See docs/licensing.md.
// Reconstructed source, not original Monolith source.
// Win32 performance counters. EndMicro returns raw ticks.
// The original counter.cpp name follows later source and link order.
// Server.dll folds StartMicro and StartMS at 0x47e0.

#include "bdefs.h"
#include "counter.h"


// Client.exe 0x17cb0. Jupiter names this cnt_NumTicksPerSecond.
#ifdef DE_CLIENT_COMPILE
unsigned long cnt_NumTicksPerSecond()
{
	LARGE_INTEGER perSec;

	QueryPerformanceFrequency(&perSec);
	return perSec.LowPart;
}
#endif


Counter::Counter(unsigned long startMode)
{
	if(startMode == CSTART_MICRO)
		StartMicro();
	else if(startMode == CSTART_MILLI)
		StartMS();
}


void Counter::StartMS()
{
	LARGE_INTEGER *pInt;

	pInt = (LARGE_INTEGER*)m_Data;
	QueryPerformanceCounter(pInt);
}

unsigned long Counter::EndMS()
{
	LARGE_INTEGER curCount, *pInCount, perSec;
	LONGLONG timeElapsed;

	pInCount = (LARGE_INTEGER*)m_Data;
	QueryPerformanceCounter(&curCount);

	QueryPerformanceFrequency(&perSec);
	timeElapsed = curCount.QuadPart - pInCount->QuadPart;
	return (unsigned long)((timeElapsed*(LONGLONG)1000) / perSec.QuadPart);
}

unsigned long Counter::CountMS()
{
	return EndMS();
}


void Counter::StartMicro()
{
	LARGE_INTEGER *pInt;

	pInt = (LARGE_INTEGER*)m_Data;
	QueryPerformanceCounter(pInt);
}

unsigned long Counter::EndMicro()
{
	LARGE_INTEGER curCount, *pInCount;

	pInCount = (LARGE_INTEGER*)m_Data;
	QueryPerformanceCounter(&curCount);

	return (unsigned long)(curCount.QuadPart - pInCount->QuadPart);
}

unsigned long Counter::CountMicro()
{
	return EndMicro();
}


void cnt_StartCounter(Counter *pCounter)
{
    pCounter->StartMicro();
}


unsigned long cnt_EndCounter(Counter *pCounter)
{
    return pCounter->EndMicro();
}
