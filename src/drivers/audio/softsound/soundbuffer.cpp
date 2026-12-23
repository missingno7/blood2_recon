// Reads WAVE data into the two lock regions of a ring buffer, wrapping for looping sounds.
// Original file D:\proj\DE\Build\SoftSound\soundbuffer.cpp, named by debug SoftSnd.dll __FILE__.
// OURS: names except m_pFileStream. Keep the softsound.h include for the build to match.
// Reconstructed source, not original Monolith source.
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
