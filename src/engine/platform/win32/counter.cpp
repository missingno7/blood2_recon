// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/kernel/sys/win/counter.cpp). See docs/licensing.md.
// counter.cpp -- high-resolution profiling counters (QueryPerformanceCounter).
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: name/location OURS (Jupiter: runtime/kernel/src/sys/win/counter.cpp). In Blood II 2.1
//   the code (0x47bb..0x485e) lies between the collision/console code and CSBase, consistent with
//   alphabetical link order.
// Seeds: AVP2-Reconstructed src/kernel/sys/win/counter.cpp and Jupiter counter.cpp -- names and
//   statements. Back-evolved to 2.1: no g_CountDiv/CountDivSetter (Win2K-era addition), so
//   EndMicro returns raw ticks; cnt_NumTicksPerSecond only in the client, no CountPercent.
// StartMicro and StartMS have identical code; the linker folded them (both resolve to 0x47e0).
// Ours: comments.

#include "bdefs.h"
#include "counter.h"


// Client.exe 0x17cb0, the first function of this unit in the client; Server.dll has none (its unit starts with
// the Counter constructor). Name: Jupiter counter.cpp cnt_NumTicksPerSecond.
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
