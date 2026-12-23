// SoftSound diagnostics and simple Win32 counters.
// Original file name unknown. OURS: grouping follows Shogo debug DLL and retail link order.
// Names and casts follow counter.cpp. The void* parameter types are inferred. DebugOut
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
