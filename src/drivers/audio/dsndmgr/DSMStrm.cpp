// ---------------------------------------------------------------------------------------------
// DSndMgr\DSMStrm.cpp -- streaming buffer: ring buffer of m_nBufSize bytes, refilled through the
// virtual ReadData once at least m_nMinReadSize bytes have been played; pads with silence when the
// source ends and stops once a whole buffer of silence has been written.
//
// PROVENANCE
//   original path : D:\proj\DSndMgr\DSMStrm.cpp (debug SoftSnd.dll __FILE__)
//   recovered     : functions, statement order, asserts with their line numbers (debug build);
//                   proven by the release softsnd.dll (scripts/build_drivers.py).
//   ours          : names except those in assert expressions, comments.
//   class         : DEBUG_BUILD_GUIDED
// ---------------------------------------------------------------------------------------------
#include <string.h>
#include <assert.h>
#include "dsmstrm.h"


CDirectSoundMgrStream::CDirectSoundMgrStream()
{
#line 13
	assert(this != 0);

	m_pSndBuf = 0;
	m_bInitialized = FALSE;
	m_nWritePos = 0;
	m_bPlaying = FALSE;
	m_nLastUpdate = 0;
}


CDirectSoundMgrStream::~CDirectSoundMgrStream()
{
#line 23
	assert(this != 0);

	if(m_bInitialized)
		Term(TRUE);

	m_pSndBuf = 0;
}


BOOL CDirectSoundMgrStream::Init(CDirectSoundMgr *pSndMgr, LPWAVEFORMATEX pFmt, DWORD nBufSize, DWORD nMinReadSize,
	CDirectSoundMgrInstBuffer *pSndBuf, DWORD nStartTime)
{
#line 32
	assert(this != 0);
	assert(pSndMgr != 0);
	assert(nBufSize > 0);
	assert(nMinReadSize > 0);
	assert(m_bInitialized == 0);
	assert(pFmt != 0);

	m_pSndMgr = pSndMgr;
	m_nBufSize = nBufSize;
	m_nMinReadSize = nMinReadSize;
	m_bPlaying = FALSE;

	if(pFmt->wBitsPerSample > 8)
		m_nSilenceByte = 0;
	else
		m_nSilenceByte = 0x80;

	if(!pSndBuf)
		m_pSndBuf = m_pSndMgr->CreateBuffer(pFmt, m_nBufSize, DSBCAPS_CTRLDEFAULT | DSBCAPS_GETCURRENTPOSITION2);
	else
		m_pSndBuf = pSndBuf;

	if(!m_pSndBuf)
		return FALSE;

	m_bInitialized = TRUE;

	if(!Open())
	{
		Term(TRUE);
		return FALSE;
	}

	if(!Start(nStartTime))
	{
		Term(TRUE);
		return FALSE;
	}

	return TRUE;
}


void CDirectSoundMgrStream::Term(BOOL bDestroyBuffer)
{
#line 77
	assert(this != 0);

	if(!m_bInitialized)
		return;

#line 82
	assert(m_pSndMgr != 0);
	assert(m_pSndBuf != 0);

	if(m_bPlaying)
		Stop();

	Close();

	if(bDestroyBuffer)
		m_pSndMgr->DestroyBuffer(m_pSndBuf);

	m_pSndBuf = 0;
	m_bInitialized = FALSE;
}


BOOL CDirectSoundMgrStream::Open()
{
	return TRUE;
}


void CDirectSoundMgrStream::Close()
{
}


BOOL CDirectSoundMgrStream::Update(DWORD nCurTime)
{
	DWORD nPlayPos, nWritePos, nAvail;

#line 112
	assert(this != 0);
	assert(m_bInitialized);
	assert(m_pSndMgr != 0);
	assert(m_pSndBuf != 0);

	if(!m_bPlaying)
		return TRUE;

	if(nCurTime == (DWORD)-1)
		nCurTime = timeGetTime();

	if(nCurTime <= m_nLastUpdate + 100)
		return TRUE;

	m_nLastUpdate = nCurTime;

	if(!m_pSndBuf->GetCurrentPosition(&nPlayPos, &nWritePos))
		return FALSE;

	if(nPlayPos >= m_nWritePos)
	{
		if(nPlayPos == m_nWritePos)
			nAvail = m_nBufSize;
		else
			nAvail = nPlayPos - m_nWritePos;
	}
	else
		nAvail = m_nBufSize - m_nWritePos + nPlayPos;

	if(nAvail < m_nMinReadSize)
		return TRUE;

	if(!FillBuffer(m_nWritePos, nAvail))
		return FALSE;

	return TRUE;
}


BOOL CDirectSoundMgrStream::Play()
{
	BOOL bRet;

#line 163
	assert(this != 0);
	assert(m_bInitialized);
	assert(m_pSndMgr != 0);
	assert(m_pSndBuf != 0);

	if(m_bPlaying)
		return TRUE;

	m_pSndBuf->SetLoop(TRUE);
	bRet = m_pSndBuf->Play();
	if(bRet)
		m_bPlaying = TRUE;

	return bRet;
}


BOOL CDirectSoundMgrStream::Stop()
{
	BOOL bRet;

#line 181
	assert(this != 0);
	assert(m_bInitialized);
	assert(m_pSndMgr != 0);
	assert(m_pSndBuf != 0);

	if(!m_bPlaying)
		return TRUE;

	bRet = m_pSndBuf->Stop();
	if(bRet)
		m_bPlaying = FALSE;

	return bRet;
}


BOOL CDirectSoundMgrStream::FillBuffer(DWORD nStart, DWORD nAmount)
{
	void	*pData1, *pData2;
	DWORD	nData1Size, nData2Size;
	DWORD	nRead1, nRead2;

#line 197
	assert(this != 0);
	assert(m_bInitialized);
	assert(m_pSndMgr != 0);
	assert(m_pSndBuf != 0);
	assert(nStart < m_nBufSize);
	assert(nAmount <= m_nBufSize);

	if(!m_pSndBuf->Lock(nStart, nAmount, &pData1, &nData1Size, &pData2, &nData2Size, 0))
		return FALSE;

	nRead1 = 0;
	nRead2 = 0;
	if(m_nSilence == 0)
	{
		if(!ReadData(pData1, nData1Size, &nRead1, pData2, nData2Size, &nRead2))
		{
			m_pSndBuf->Unlock(pData1, nData1Size, pData2, nData2Size);
			return FALSE;
		}
	}
	else
	{
		nRead1 = 0;
		nRead2 = 0;
	}

	if(nRead1 < nData1Size)
	{
		m_nSilence += nData1Size - nRead1;
		memset((BYTE*)pData1 + nRead1, m_nSilenceByte, nData1Size - nRead1);
	}

	if(nRead2 < nData2Size)
	{
		m_nSilence += nData2Size - nRead2;
		memset((BYTE*)pData2 + nRead2, m_nSilenceByte, nData2Size - nRead2);
	}

	if(m_nSilence >= m_nBufSize)
		Stop();

	if(nData2Size == 0)
		m_nWritePos = nStart + nData1Size;
	else
		m_nWritePos = nData2Size;

	if(m_nWritePos >= m_nBufSize)
		m_nWritePos = 0;

	m_pSndBuf->Unlock(pData1, nData1Size, pData2, nData2Size);
	return TRUE;
}


BOOL CDirectSoundMgrStream::Start(DWORD nStartTime)
{
#line 253
	assert(this != 0);
	assert(m_bInitialized);
	assert(m_pSndMgr != 0);
	assert(m_pSndBuf != 0);

	if(nStartTime == (DWORD)-1)
		m_nLastUpdate = timeGetTime();
	else
		m_nLastUpdate = nStartTime;

	m_nWritePos = 0;
	if(!m_pSndBuf->SetCurrentPosition(0))
		return FALSE;

	m_nSilence = 0;
	if(!FillBuffer(m_nWritePos, m_nBufSize))
		return FALSE;

	return TRUE;
}
