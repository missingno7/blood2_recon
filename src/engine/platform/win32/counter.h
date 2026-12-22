// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/kernel/src/sys/linux/counter.h). See docs/licensing.md.
// counter.h -- high-resolution profiling counters.
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Seeds: Jupiter runtime/kernel/src/sys/win/counter.h, AVP2-Reconstructed counter.h (names, CSTART_*).
// LT1 form (Blood II 2.1): no CountPercent; Counter is 8 bytes (m_Data[2] = LARGE_INTEGER).
// Signatures of cnt_StartCounter/cnt_EndCounter (Counter*): SIBLING_SYMBOL (Shogo Linux server.dll).
// Ours: layout and comments.

#ifndef __COUNTER_H__
#define __COUNTER_H__
#include "basetypes_de.h"

// You can start a counter in its constructor with these.
#define CSTART_NONE     0
#define CSTART_MILLI    1
#define CSTART_MICRO    2

class Counter
{
public:
                    Counter(unsigned long startMode=CSTART_NONE);

    void            StartMS();
    unsigned long   EndMS();
    unsigned long   CountMS();

    void            StartMicro();
    unsigned long   EndMicro();
    unsigned long   CountMicro();

    unsigned long   m_Data[2];  // Win32 performance counter value (LARGE_INTEGER).
};

// Start a counter.
void cnt_StartCounter(Counter *pCounter);

// Returns the number of ticks since you called StartCounter.
unsigned long cnt_EndCounter(Counter *pCounter);

// C++ helpers..
class CountAdder
{
public:
                CountAdder(DDWORD *pNum)
                {
                    m_pNum = pNum;
                    cnt_StartCounter(&m_Counter);
                }

                ~CountAdder()
                {
                    *m_pNum += cnt_EndCounter(&m_Counter);
                }

    Counter     m_Counter;
    DDWORD      *m_pNum;
};

#endif  // __COUNTER_H__
