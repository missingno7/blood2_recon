// ---------------------------------------------------------------------------------------------
// DE\Build\SoftSound\soundbuffer.cpp -- data source of a streamed sound: reads the WAVE data chunk
// from the engine file stream into the two lock regions of the ring buffer, wrapping around to
// the start of the data when the sound loops.
//
// PROVENANCE (docs/GOALS.md section 7)
//   original path : D:\proj\DE\Build\SoftSound\soundbuffer.cpp (debug SoftSnd.dll __FILE__)
//   recovered     : the three functions, statement order, locals and the assert (original text and
//                   line) from the unoptimised debug SoftSnd.dll of 1998-10-16; the release
//                   softsnd.dll proves the code strictly (scripts/build_drivers.py).
//   ours          : names except m_pFileStream, comments, the layout between recovered lines.
//   class         : DEBUG_BUILD_GUIDED
//   matching note : softsound.h is part of the TU context on purpose: without it VC5 loads the two
//                   operands of 'm_nDataSize + m_nDataStart' in the other order (operand order of
//                   commutative operations depends on the compiler's symbol heap).
// ---------------------------------------------------------------------------------------------
#include <assert.h>
#include "dsndmgr.h"
#include "dsmstrm.h"
#include "basetypes_de.h"
#include "softsound.h"
#include "soundbuffer.h"


// Reads up to nSize bytes at m_nCurPos, not past the end of the data chunk.
DWORD CSoundStream::ReadFromFile(void *pData, DWORD nSize)
{
	DWORD	nEnd;
	DWORD	nPos;
	DWORD	nRead;

	nEnd = m_nDataSize + m_nDataStart;
	if(m_nCurPos + nSize > nEnd)
	{
		if(m_nCurPos < nEnd)
			nSize = nEnd - m_nCurPos;
		else
			nSize = 0;
	}

	m_pFileStream->SeekTo(m_nCurPos);
	m_pFileStream->Read(pData, nSize);
	nPos = m_pFileStream->GetPos();
	nRead = nPos - m_nCurPos;
	m_nCurPos = nPos;
	return nRead;
}


void CSoundStream::ReadLooped(void *pData, DWORD nSize, DWORD *pRead)
{
	DWORD	nRead;

	if(pData && nSize > 0)
	{
		*pRead = ReadFromFile(pData, nSize);
		while(*pRead < nSize && m_bLoop)
		{
			m_nCurPos = m_nDataStart;
			nRead = ReadFromFile((char*)pData + *pRead, nSize - *pRead);
			if(!nRead)
				break;

			*pRead += nRead;
		}
	}
}


BOOL CSoundStream::ReadData(void *pData1, DWORD nSize1, DWORD *pRead1, void *pData2, DWORD nSize2, DWORD *pRead2)
{
#line 55
	assert(m_pFileStream != NULL);

	m_nLastPos = m_nCurPos;
	ReadLooped(pData1, nSize1, pRead1);
	ReadLooped(pData2, nSize2, pRead2);
	return TRUE;
}
