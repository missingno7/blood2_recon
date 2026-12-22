// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (libs/stdlith/memoryio.cpp). See docs/licensing.md.
// Notice of the original file: COPYRIGHT : Microsoft 1996 All Rights Reserved
// MemoryIO.cpp -- StdLith CMemoryIO: a CAbstractIO stream over a growable byte array.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: StdLith MemoryIO.cpp; linked into Blood II 2.1 Server.dll from StdLith.lib.
// Seed: decompiled from the released Misc/StdLith.lib member .\Release\MemoryIO.obj (VC6 build of
//   the same library, 1999-03) against the released headers Misc/MemoryIO.h, DynArray.h.
// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.
// Ours: all statement text (decompiled), local variable names.

// <windows.h>: OURS, a TU-context hypothesis. VC5's [base+index] operand order in Write depends on how
// much precedes it in the TU (docs/seed_pass/util.md section 2); with the released headers alone 3 bytes
// of Write differ, with <windows.h> first the whole object is byte-identical. The original's exact
// include list is unknown.
#include <windows.h>
#include <string.h>
#include "MemoryIO.h"


CMemoryIO::CMemoryIO()
{
    m_bRanOutOfMemory = FALSE;
    m_Pos = 0;
    // Cache extra capacity for writes that extend the stream.
    SetCacheSize(200);
}


BOOL CMemoryIO::Write(void *pBlock, DWORD blockSize)
{
    DWORD i, curSize;

    curSize = m_Data.GetSize();
    if((m_Pos + blockSize) > curSize)
    {
        for(i=0; i < ((m_Pos + blockSize) - curSize); i++)
        {
            if(!m_Data.Append(0))
            {
                m_bRanOutOfMemory = TRUE;
                MaybeThrowIOException(MoWriteError);
                return FALSE;
            }
        }
    }

    memcpy(&m_Data[m_Pos], pBlock, blockSize);
    m_Pos += blockSize;
    return TRUE;
}


BOOL CMemoryIO::Read(void *pBlock, DWORD blockSize)
{
    if((m_Pos + blockSize) > m_Data.GetSize())
    {
        MaybeThrowIOException(MoReadError);
        return FALSE;
    }

    memcpy(pBlock, &m_Data[m_Pos], blockSize);
    m_Pos += blockSize;
    return TRUE;
}


DWORD CMemoryIO::GetCurPos()
{
    return m_Pos;
}


DWORD CMemoryIO::GetLen()
{
    return m_Data.GetSize();
}


BOOL CMemoryIO::SeekTo(DWORD pos)
{
    if(pos > m_Data.GetSize())
    {
        MaybeThrowIOException(MoSeekError);
        return FALSE;
    }

    m_Pos = pos;
    return TRUE;
}


void CMemoryIO::Clear()
{
    m_Data.Term();
    m_Pos = 0;
    m_bRanOutOfMemory = FALSE;
}
