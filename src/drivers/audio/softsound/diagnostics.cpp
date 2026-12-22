// SoftSound diagnostics. OURS: file name and grouping inferred from the
// Shogo debug DLL (1530, 1547, 155f, 15a0) and the release link inputs.
// The driver uses the simple Win32 counters, with no Counter constructor.
// Names and local casts follow counter.cpp. The void * parameters are
// inferred from the pointer copies at 154e and 1568. DebugOut also
// survives in Client and Server.
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>


unsigned long cnt_NumTicksPerSecond()
{
	LARGE_INTEGER perSec;

	QueryPerformanceFrequency(&perSec);
	return perSec.LowPart;
}


void cnt_StartCounter(void *pCounter)
{
	LARGE_INTEGER *pInt;

	pInt = (LARGE_INTEGER*)pCounter;
	QueryPerformanceCounter(pInt);
}


unsigned long cnt_EndCounter(void *pCounter)
{
	LARGE_INTEGER curCount, *pInCount;

	pInCount = (LARGE_INTEGER*)pCounter;
	QueryPerformanceCounter(&curCount);
	return (unsigned long)(curCount.QuadPart - pInCount->QuadPart);
}


void DebugOut(char *pMsg, ...)
{
	char msg[10000];
	va_list marker;

	va_start(marker, pMsg);
	vsprintf(msg, pMsg, marker);
	va_end(marker);

	OutputDebugString(msg);
}
