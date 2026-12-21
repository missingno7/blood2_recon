// SPDX-License-Identifier: GPL-2.0-or-later
// Notice of the original file: COPYRIGHT : Microsoft 1996 All Rights Reserved
// AbstractIO.cpp -- StdLith CAbstractIO: base class of the StdLith streams.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: StdLith AbstractIO.cpp; linked into Blood II 2.1 Server.dll from StdLith.lib.
// Seed: decompiled from the released Misc/StdLith.lib member .\Release\AbstractIO.obj (VC6 build of
//   the same library, 1999-03) against the released header Misc/AbstractIO.h. No source seed.
// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.
// Ours: all statement text (decompiled), local variable names.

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
    for(i=0; i < maxLen; i++)
    {
        Read(&pStr[i], 1);
        if(pStr[i] == '\n' && pStr[i-1] == '\r')
        {
            pStr[i-1] = 0;
            return TRUE;
        }
    }

    return TRUE;
}


void CAbstractIO::MaybeThrowIOException(LithIOExceptionType code)
{
    if(m_bExceptionsEnabled)
        throw CLithIOException(code);
}
