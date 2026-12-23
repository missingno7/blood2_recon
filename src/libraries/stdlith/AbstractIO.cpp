// SPDX-License-Identifier: GPL-2.0-or-later
// Notice of the original file: COPYRIGHT : Microsoft 1996 All Rights Reserved
// StdLith base class for streams.
// Original file AbstractIO.cpp, identified by AbstractIO.obj in the released StdLith.lib.
// Uses the released AbstractIO.h. Implementation and local names are OURS.
// Reconstructed source, not original Monolith source.

#include <string.h>
#include "AbstractIO.h"


CAbstractIO::CAbstractIO()
{
    this->m_bExceptionsEnabled = TRUE;
}


CAbstractIO::~CAbstractIO()
{
}


void CAbstractIO::EnableExceptions(BOOL bEnable)
{
    this->m_bExceptionsEnabled = bEnable;
}


BOOL CAbstractIO::IsExceptionsEnabled()
{
    return this->m_bExceptionsEnabled;
}


BOOL CAbstractIO::WriteString(char *pStr)
{
    WORD len;

    len = (WORD)strlen(pStr);
    if(!Write(&len, sizeof(len)))
        return FALSE;

    return Write(pStr, len);
}


BOOL CAbstractIO::ReadString(char *pStr, DWORD maxLen)
{
    WORD len;

    if(!Read(&len, sizeof(len)))
        return FALSE;

    if((WORD)(len+1) > maxLen)
        return FALSE;

    if(!Read(pStr, len))
        return FALSE;

    pStr[len] = 0;
    return TRUE;
}


BOOL CAbstractIO::ReadTextString(char *pStr, DWORD maxLen)
{
    DWORD i;

    if(maxLen > 4096)
        maxLen = 4096;

    memset(pStr, 0, maxLen);
    i = 0;
    while(i < maxLen)
    {
        Read(&pStr[i], 1);
        if(pStr[i] == '\n' && pStr[i-1] == '\r')
        {
            pStr[i-1] = 0;
            return TRUE;
        }
        ++i;
    }

    return TRUE;
}


void CAbstractIO::MaybeThrowIOException(LithIOExceptionType code)
{
    if(m_bExceptionsEnabled)
        throw CLithIOException(code);
}
