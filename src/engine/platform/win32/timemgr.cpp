// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/kernel/sys/win/timemgr.cpp). See docs/licensing.md.
// Reconstructed source, not original Monolith source.
// Elapsed time from the Win32 multimedia timer.
// Later source suggests the file name timemgr.cpp and the timer initializer names.

#include <windows.h>
#include <mmsystem.h>
#include "bdefs.h"

static uint32 g_TimeBase;

class TimeInit
{
public:
    TimeInit()
    {
        g_TimeBase = timeGetTime();
    }
};

static TimeInit _g_TimeInit;

float time_GetTime()
{
    // The difference is in milliseconds since startup. Unsigned subtraction handles timer rollover.
    return (float)(timeGetTime() - g_TimeBase) * (1.0f / 1000.0f);
}
