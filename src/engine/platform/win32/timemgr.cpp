// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/kernel/sys/win/timemgr.cpp). See docs/licensing.md.
// Private ordinary-source reconstruction of the missing Win32 time manager.
// AVP2 source ancestry: assets/external/gh_avp2_recon/src/kernel/sys/win/timemgr.cpp.
// B2 native code confirms time_GetTime's arithmetic and a static initializer that stores
// timeGetTime() in a four-byte base. Names g_TimeBase/TimeInit/_g_TimeInit are seed-derived,
// not independently recovered Blood II symbols. The likely original TU is timemgr.cpp.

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
