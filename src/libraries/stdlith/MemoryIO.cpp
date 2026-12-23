// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (libs/stdlith/memoryio.cpp). See docs/licensing.md.
// Notice of the original file: COPYRIGHT : Microsoft 1996 All Rights Reserved
// StdLith stream over a growable byte array.
// Original file MemoryIO.cpp, identified by MemoryIO.obj in the released StdLith.lib.
// Uses the released MemoryIO.h and DynArray.h. Local names are OURS.
// Reconstructed source, not original Monolith source.

// OURS: Write needs <windows.h> here to match. The original
// include list is unknown.
#include <windows.h>
#include <string.h>
#include "MemoryIO.h"


CMemoryIO::CMemoryIO()
{
    m_bRanOutOfMemory = FALSE;
    m_Pos = 0;
    // Cache extra capacity for writes that extend the stream.
    m_Data.SetCacheSize(200);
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

    memcpy(m_Data.GetArray() + m_Pos, pBlock, blockSize);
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

    memcpy(pBlock, m_Data.GetArray() + m_Pos, blockSize);
    m_Pos = m_Pos + blockSize;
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
