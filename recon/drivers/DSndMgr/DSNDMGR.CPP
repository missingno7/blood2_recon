// ---------------------------------------------------------------------------------------------
// DSndMgr\DSNDMGR.CPP -- DirectSound manager: buffers, duplicated play instances, volume/pan/
// frequency in percent, volume fade effects, the primary buffer, RIFF WAVE parsing.
//
// PROVENANCE (docs/GOALS.md section 7)
//   original path : C:\proj\DSndMgr\DSNDMGR.CPP (release softsnd.dll error reports; the debug
//                   SoftSnd.dll of 1998-10-16 has D:\proj\DSndMgr\DSNDMGR.CPP)
//   recovered     : every function, its statement order, local variables and asserts from the
//                   unoptimised debug build (assert expressions are original text; the
//                   assert line numbers and the __LINE__ values of the error reports are original
//                   line numbers, kept with #line); the release build (softsnd.dll) proves the code
//                   strictly (scripts/build_drivers.py, recon/drivers/manifest.json).
//   ours          : class/method/variable names except those in assert expressions, comments,
//                   the source layout between the recovered line numbers.
//   class         : DEBUG_BUILD_GUIDED; functions that are not linked into softsnd.dll (unused by
//                   softsound) are reconstructed from the debug build only (marked NOT LINKED; no
//                   release oracle).
//   original bugs : kept on purpose (docs/GOALS.md section 15): "hr = Call() != DS_OK" stores the
//                   comparison (0/1), not the HRESULT, so the error reports print code 1 and the
//                   DSERR_BUFFERLOST retry paths never run; FillFromMemory's 16->8 bit conversion
//                   advances the source of the second lock region by bytes, not samples;
//                   CDirectSoundMgrEffectList::RemoveEffects never advances past an effect of
//                   another type.
// ---------------------------------------------------------------------------------------------
#include <stdio.h>
#include <io.h>
#include <math.h>
#include <string.h>
#include <assert.h>
#include "dsndmgr.h"


static long g_VolumeTable[101];			// percent -> DirectSound volume (hundredths of a dB)


// The release build has these two compiled without global optimisation (frame pointer, no
// register allocation, _CIlog/_CIpow intrinsics kept): a #pragma optimize("g", off) range is the
// hypothesis that reproduces them (VC5's /Og had known floating point problems).
#pragma optimize("g", off)

long PercentToDB(long nPercent)
{
	double dB;

#line 17 "C:\\proj\\DSndMgr\\DSNDMGR.CPP"
	assert(nPercent <= 100);
	assert(nPercent >= 0);

	if(nPercent == 100)
		return 0;

	if(nPercent == 0)
		return -10000;

	dB = log(pow(1.0 / (nPercent / 100.0), 10.0)) / log(2.0);
	return (long)-(dB * 100.0);
}


long DBToPercent(long nDBParam)
{
	double	dDB, dPercent;

#line 37
	assert(nDBParam >= -10000);
	assert(nDBParam <= 10000);

	if(nDBParam == 0)
		return 100;

	if(nDBParam < 0)
		dDB = -nDBParam / 100;
	else
		dDB = nDBParam / 100;

	dPercent = 100.0 - (1.0 - pow(2.0, -dDB / 10.0)) * 100.0;

	if(nDBParam < 0)
		return (long)dPercent;
	else
		return (long)-dPercent;
}


#pragma optimize("", on)


static void InitVolumeTable()
{
	long i;

	for(i=0; i <= 100; i++)
		g_VolumeTable[i] = PercentToDB(i);
}


// ---------------------------------------------------------------------------------------------
// CDirectSoundMgrBuffer
// ---------------------------------------------------------------------------------------------

CDirectSoundMgrBuffer::CDirectSoundMgrBuffer(LPDIRECTSOUNDBUFFER pDsb, CDirectSoundMgr *pSndMgr)
{
	DSBCAPS		caps;
	HRESULT		hr;

#line 66
	assert(this != 0);

	m_pDsb = pDsb;
	m_pSndMgr = pSndMgr;
	m_dwPlayFlags = 0;
	m_nTime = 0;
	m_pRestoreFn = 0;
	m_pRestoreData = 0;
	m_nOrigBytesPerSec = 0;
	m_nBytesPerSec = 0;

	if(m_pDsb)
	{
		caps.dwSize = sizeof(DSBCAPS);
		if(pDsb->GetCaps(&caps) == DS_OK)
			m_dwCaps = caps.dwFlags;
		else
			m_dwCaps = 0;

		if((m_dwCaps & DSBCAPS_CTRLFREQUENCY) == DSBCAPS_CTRLFREQUENCY)
		{
			if(hr = pDsb->GetFrequency(&m_nOrigFrequency) != DS_OK)
#line 88
				DSoundMgrError(__FILE__, __LINE__, hr);
		}
		m_nFrequency = m_nOrigFrequency;

		if((m_dwCaps & DSBCAPS_CTRLPAN) == DSBCAPS_CTRLPAN)
		{
			if(hr = pDsb->GetPan(&m_nPan) != DS_OK)
#line 96
				DSoundMgrError(__FILE__, __LINE__, hr);
		}
		else
			m_nPan = 0;

		if((m_dwCaps & DSBCAPS_CTRLVOLUME) == DSBCAPS_CTRLVOLUME)
		{
			if(hr = pDsb->GetVolume(&m_nVolume) != DS_OK)
#line 104
				DSoundMgrError(__FILE__, __LINE__, hr);
		}
		else
			m_nVolume = 0;
	}
}


CDirectSoundMgrBuffer::~CDirectSoundMgrBuffer()
{
#line 113
	assert(this != 0);
	assert(m_pDsb == 0);
}


// NOT LINKED in softsnd.dll.
BOOL CDirectSoundMgrBuffer::RestoreBuffer()
{
	HRESULT hr;

#line 119
	assert(this != 0);
	assert(m_pDsb == 0);

	if(hr = m_pDsb->Restore() != DS_OK)
	{
#line 123
		DSoundMgrError(__FILE__, __LINE__, hr);
		return FALSE;
	}

	return TRUE;
}


BOOL CDirectSoundMgrBuffer::Restore()
{
#line 131
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

	if(m_pRestoreFn && m_pRestoreFn(this, m_pRestoreData))
		return TRUE;

	return m_pSndMgr->RestoreAll();
}


BOOL CDirectSoundMgrBuffer::Stop()
{
	HRESULT hr;

#line 146
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

	if(hr = m_pDsb->Stop() != DS_OK)
	{
#line 153
		DSoundMgrError(__FILE__, __LINE__, hr);
		return FALSE;
	}

	if(hr = m_pDsb->SetCurrentPosition(0) != DS_OK)
#line 158
		DSoundMgrError(__FILE__, __LINE__, hr);

	return TRUE;
}


BOOL CDirectSoundMgrBuffer::IsPlaying()
{
	DWORD	dwStatus;
	HRESULT	hr;

#line 166
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

	if(hr = m_pDsb->GetStatus(&dwStatus) != DS_OK)
	{
#line 172
		DSoundMgrError(__FILE__, __LINE__, hr);
		return FALSE;
	}

	if((dwStatus & DSBSTATUS_PLAYING) == DSBSTATUS_PLAYING)
		return TRUE;
	else
		return FALSE;
}


// NOT LINKED in softsnd.dll.
BOOL CDirectSoundMgrBuffer::IsLost()
{
	DWORD	dwStatus;
	HRESULT	hr;

#line 181
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

	if(hr = m_pDsb->GetStatus(&dwStatus) != DS_OK)
	{
#line 187
		DSoundMgrError(__FILE__, __LINE__, hr);
		return FALSE;
	}

	if((dwStatus & DSBSTATUS_BUFFERLOST) == DSBSTATUS_BUFFERLOST)
		return TRUE;
	else
		return FALSE;
}


// NOT LINKED in softsnd.dll.
BOOL CDirectSoundMgrBuffer::IsHardware()
{
	DSBCAPS	caps;
	HRESULT	hr;

#line 196
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

	memset(&caps, 0, sizeof(DSBCAPS));
	caps.dwSize = sizeof(DSBCAPS);
	if(hr = m_pDsb->GetCaps(&caps) != DS_OK)
	{
#line 204
		DSoundMgrError(__FILE__, __LINE__, hr);
		return FALSE;
	}

	if((caps.dwFlags & DSBCAPS_LOCHARDWARE) == DSBCAPS_LOCHARDWARE)
		return TRUE;
	else
		return FALSE;
}


void CDirectSoundMgrBuffer::SetLoop(BOOL bLoop)
{
#line 213
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return;

	if(bLoop)
		m_dwPlayFlags |= DSBPLAY_LOOPING;
	else
		m_dwPlayFlags &= ~DSBPLAY_LOOPING;
}


BOOL CDirectSoundMgrBuffer::GetLoop()
{
#line 226
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

	if((m_dwPlayFlags & DSBPLAY_LOOPING) == DSBPLAY_LOOPING)
		return TRUE;
	else
		return FALSE;
}


BOOL CDirectSoundMgrBuffer::SetVolume(long nVolume)
{
	HRESULT hr;

#line 235
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

#line 238
	assert(nVolume >= -10000);
	assert(nVolume <= 0);

	if((m_dwCaps & DSBCAPS_CTRLVOLUME) != DSBCAPS_CTRLVOLUME)
		return FALSE;

	if(hr = m_pDsb->SetVolume(nVolume) != DS_OK)
	{
#line 246
		DSoundMgrError(__FILE__, __LINE__, hr);
		return FALSE;
	}

	return TRUE;
}


BOOL CDirectSoundMgrBuffer::SetVolumePercent(long nVolume)
{
#line 254
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

#line 257
	assert(nVolume <= 100);
	assert(nVolume >= 0);

	return SetVolume(g_VolumeTable[nVolume]);
}


long CDirectSoundMgrBuffer::GetVolume()
{
	long	nVolume;
	HRESULT	hr;

#line 264
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return 0;

	if(hr = m_pDsb->GetVolume(&nVolume) != DS_OK)
	{
#line 270
		DSoundMgrError(__FILE__, __LINE__, hr);
		return 0;
	}

	return nVolume;
}


long CDirectSoundMgrBuffer::GetVolumePercent()
{
#line 278
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return 0;

	return DBToPercent(GetVolume());
}


// NOT LINKED in softsnd.dll.
BOOL CDirectSoundMgrBuffer::FadeVolume(long nVolume, DWORD nTime, BOOL bStopWhenDone)
{
	CDirectSoundMgrEffect *pEffect;

#line 286
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

	m_pSndMgr->m_EffectList.RemoveEffects(this, DSMEFFECT_VOLUMEFADE);

	if(nTime == 0)
	{
		SetVolumePercent(nVolume);
		return TRUE;
	}

	pEffect = new CDirectSoundMgrVolumeFade(nVolume, GetVolumePercent(), nTime, this, bStopWhenDone, (DWORD)-1);
#line 301
	assert(pEffect != 0);
	if(!pEffect)
		return FALSE;

	m_pSndMgr->m_EffectList.Insert(pEffect);
	return TRUE;
}


BOOL CDirectSoundMgrBuffer::SetPan(long nPan)
{
	HRESULT hr;

#line 312
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

	if((m_dwCaps & DSBCAPS_CTRLPAN) != DSBCAPS_CTRLPAN)
		return FALSE;

	if(hr = m_pDsb->SetPan(nPan) != DS_OK)
	{
#line 321
		DSoundMgrError(__FILE__, __LINE__, hr);
		return FALSE;
	}

	return TRUE;
}


BOOL CDirectSoundMgrBuffer::SetPanPercent(long nPan)
{
#line 329
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

#line 332
	assert(nPan >= -100);
	assert(nPan <= 100);

	if(nPan >= 0)
		return SetPan(-g_VolumeTable[100 - nPan]);
	else
		return SetPan(g_VolumeTable[nPan + 100]);
}


long CDirectSoundMgrBuffer::GetPan()
{
	long	nPan;
	HRESULT	hr;

#line 344
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return 0;

	if(hr = m_pDsb->GetPan(&nPan) != DS_OK)
	{
#line 350
		DSoundMgrError(__FILE__, __LINE__, hr);
		return 0;
	}

	return nPan;
}


long CDirectSoundMgrBuffer::GetPanPercent()
{
	long nPan;

#line 358
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return 0;

	nPan = GetPan();
	if(nPan == 0)
		return 0;

	if(nPan > 0)
		return 100 - DBToPercent(-nPan);
	else
		return DBToPercent(nPan) - 100;
}


BOOL CDirectSoundMgrBuffer::SetFrequency(DWORD nFrequency)
{
	HRESULT hr;

#line 373
	assert(this != 0);
	assert(nFrequency > 100);
	assert(nFrequency < 100000);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

	if((m_dwCaps & DSBCAPS_CTRLFREQUENCY) != DSBCAPS_CTRLFREQUENCY)
		return FALSE;

	if((hr = m_pDsb->SetFrequency(nFrequency)) != DS_OK)
	{
#line 384
		DSoundMgrError(__FILE__, __LINE__, hr);
		return FALSE;
	}

	m_nFrequency = nFrequency;
	return TRUE;
}


DWORD CDirectSoundMgrBuffer::GetFrequency()
{
#line 393
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return 0;

	return m_nFrequency;
}


DWORD CDirectSoundMgrBuffer::GetOrigFrequency()
{
#line 409
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return 0;

	return m_nOrigFrequency;
}


BOOL CDirectSoundMgrBuffer::SetFrequencyPercent(long nPercent)
{
	DWORD	nFrequency;
	BOOL	bRet;

#line 417
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

	nFrequency = ((long)m_nOrigFrequency * nPercent) / 100 + m_nOrigFrequency;
	if(nFrequency >= DSBFREQUENCY_MAX)
		nFrequency = DSBFREQUENCY_MAX - 1;
	if(nFrequency <= DSBFREQUENCY_MIN)
		nFrequency = DSBFREQUENCY_MIN + 1;

	bRet = SetFrequency(nFrequency);

	SetBytesPerSec(((long)m_nOrigBytesPerSec * nPercent) / 100 + m_nOrigBytesPerSec);
	UpdateTime();

	return bRet;
}


void CDirectSoundMgrBuffer::UpdateTime()
{
#line 431
	assert(this != 0);
	assert(m_pSndMgr != 0);

	m_nTime = (m_nBufSize * 1000) / m_nBytesPerSec;
}


BOOL CDirectSoundMgrBuffer::Unlock(void *pData1, DWORD nData1Size, void *pData2, DWORD nData2Size)
{
	HRESULT hr;

#line 438
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

	if(hr = m_pDsb->Unlock(pData1, nData1Size, pData2, nData2Size) != DS_OK)
	{
#line 443
		DSoundMgrError(__FILE__, __LINE__, hr);
		return FALSE;
	}

	return TRUE;
}


BOOL CDirectSoundMgrBuffer::GetCurrentPosition(DWORD *pPlay, DWORD *pWrite)
{
	HRESULT hr;

#line 451
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

	if(hr = m_pDsb->GetCurrentPosition(pPlay, pWrite) != DS_OK)
	{
#line 456
		DSoundMgrError(__FILE__, __LINE__, hr);
		return FALSE;
	}

	return TRUE;
}


BOOL CDirectSoundMgrBuffer::SetCurrentPosition(DWORD nPos)
{
	HRESULT hr;

#line 464
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

	if(hr = m_pDsb->SetCurrentPosition(nPos) != DS_OK)
	{
#line 469
		DSoundMgrError(__FILE__, __LINE__, hr);
		return FALSE;
	}

	return TRUE;
}


// NOT LINKED in softsnd.dll.
BOOL CDirectSoundMgrBuffer::GetFormat(LPWAVEFORMATEX pFmt, DWORD nSize, DWORD *pWritten)
{
	HRESULT hr;

#line 477
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

	if(hr = m_pDsb->GetFormat(pFmt, nSize, pWritten) != DS_OK)
	{
#line 482
		DSoundMgrError(__FILE__, __LINE__, hr);
		return FALSE;
	}

	return TRUE;
}


// ---------------------------------------------------------------------------------------------
// CDirectSoundMgrInstBuffer
// ---------------------------------------------------------------------------------------------

CDirectSoundMgrInstBuffer::CDirectSoundMgrInstBuffer(LPDIRECTSOUNDBUFFER pDsb, CDirectSoundMgr *pSndMgr) :
	CDirectSoundMgrInstance(pDsb, pSndMgr)
{
#line 494
	assert(this != 0);

	m_InstList.Insert(this);
	SetAutoFree(TRUE);
}


CDirectSoundMgrInstBuffer::~CDirectSoundMgrInstBuffer()
{
	CDirectSoundMgrInstItem *pInstBuf;

#line 504
	assert(this != 0);

	pInstBuf = m_InstList.GetFirst();
	while(pInstBuf)
	{
#line 509
		assert(pInstBuf->m_pInst != 0);
		DestroyInstance(pInstBuf->m_pInst);
		pInstBuf = m_InstList.GetFirst();
	}
}


CDirectSoundMgrInstance *CDirectSoundMgrInstBuffer::CreateInstance(BOOL bAutoFree)
{
	CDirectSoundMgrInstance	*pInstBuf;
	HRESULT					hr;

#line 517
	assert(this != 0);
	assert(m_pSndMgr != 0);
	assert(m_pSndMgr->m_pDirSnd != 0);

	if(!m_pSndMgr->IsInitialized())
		return 0;

	pInstBuf = new CDirectSoundMgrInstance(m_pDsb, m_pSndMgr, this);
	if(!pInstBuf)
	{
#line 527
		assert(0);
		return 0;
	}

	if(hr = m_pSndMgr->m_pDirSnd->DuplicateSoundBuffer(m_pDsb, &pInstBuf->m_pDsb) != DS_OK)
	{
#line 535
		DSoundMgrError(__FILE__, __LINE__, hr);
		return 0;
	}

#line 538
	assert(pInstBuf->m_pDsb);

	m_InstList.Insert(pInstBuf);
	pInstBuf->SetAutoFree(bAutoFree);

	return pInstBuf;
}


void CDirectSoundMgrInstBuffer::DestroyInstance(CDirectSoundMgrInstance *pInstBuf)
{
#line 551
	assert(this != 0);
	assert(pInstBuf != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return;

	if(pInstBuf != this)
	{
		pInstBuf->m_pDsb->Release();
		pInstBuf->m_pDsb = 0;
	}

	m_InstList.Delete(pInstBuf);

	if(pInstBuf != this)
		delete pInstBuf;
}


CDirectSoundMgrInstance *CDirectSoundMgrInstBuffer::GetFreeInstance()
{
	CDirectSoundMgrInstItem	*pInstItem;
	CDirectSoundMgrInstance	*pInst;

#line 577
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return 0;

	pInstItem = m_InstList.GetFirst();
	while(pInstItem)
	{
#line 584
		assert(pInstItem->m_pInst != 0);
		if(pInstItem->m_pInst->IsFree())
			break;

		pInstItem = pInstItem->GetNext();
	}

	if(!pInstItem)
		pInst = 0;
	else
		pInst = pInstItem->m_pInst;

	if(pInst)
	{
		pInst->SetVolume(m_nVolume);
		pInst->SetPan(m_nPan);
		pInst->SetFrequency(m_nOrigFrequency);
	}

	if(!pInst)
		pInst = CreateInstance(TRUE);

	if(pInst)
	{
		m_InstList.Delete(pInst);
		m_InstList.InsertLast(pInst);
	}

	return pInst;
}


// NOT LINKED in softsnd.dll.
BOOL CDirectSoundMgrInstBuffer::FillFromFile(FILE *pFile, DWORD nSize, long nOffset)
{
	void	*pData1, *pData2;
	DWORD	nData1Size, nData2Size;
	HRESULT	hr;

#line 615
	assert(this != 0);
	assert(pFile != 0);
	assert(nSize > 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

	if(nOffset != -1)
	{
		if(fseek(pFile, nOffset, SEEK_SET))
		{
#line 624
			assert(0);
			return FALSE;
		}
	}

	if((hr = m_pDsb->Lock(0, nSize, &pData1, &nData1Size, &pData2, &nData2Size, DSBLOCK_FROMWRITECURSOR)) != DS_OK)
	{
#line 636
		DSoundMgrError(__FILE__, __LINE__, hr);
		return FALSE;
	}

#line 639
	assert((nData1Size+nData2Size) == nSize);

	if(nData1Size > 0)
	{
#line 643
		assert(pData1 != 0);
		if(fread(pData1, nData1Size, 1, pFile) != 1)
		{
#line 645
			assert(0);
			return FALSE;
		}
	}

	if(nData2Size > 0)
	{
#line 652
		assert(pData2 != 0);
		if(fread(pData2, nData2Size, 1, pFile) != 1)
		{
#line 654
			assert(0);
			return FALSE;
		}
	}

	if((hr = m_pDsb->Unlock(pData1, nData1Size, pData2, nData2Size)) != DS_OK)
	{
#line 661
		DSoundMgrError(__FILE__, __LINE__, hr);
		return FALSE;
	}

	return TRUE;
}


BOOL CDirectSoundMgrInstBuffer::FillFromMemory(void *pData, DWORD nSize, BOOL bConvert16To8)
{
	void	*pData1, *pData2;
	DWORD	nData1Size, nData2Size;
	HRESULT	hr;

#line 688
	assert(this != 0);
	assert(pData != 0);
	assert(nSize > 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

	if(hr = m_pDsb->Lock(0, nSize, &pData1, &nData1Size, &pData2, &nData2Size, DSBLOCK_ENTIREBUFFER) != DS_OK)
	{
#line 701
		DSoundMgrError(__FILE__, __LINE__, hr);
		return FALSE;
	}

#line 704
	assert((nData1Size+nData2Size) == nSize);

	if(!bConvert16To8)
	{
		if(nData1Size > 0)
		{
#line 710
			assert(pData1 != 0);
			memcpy(pData1, pData, nData1Size);
		}

		if(nData2Size > 0)
		{
#line 716
			assert(pData2 != 0);
			memcpy(pData2, (BYTE*)pData + nData1Size, nData2Size);
		}
	}
	else
	{
		if(nData1Size > 0)
		{
#line 724
			assert(pData1 != 0);
			Convert16To8((BYTE*)pData1, (short*)pData, nData1Size);
		}

		if(nData2Size > 0)
		{
#line 730
			assert(pData2 != 0);
			Convert16To8((BYTE*)pData2, (short*)((BYTE*)pData + nData1Size), nData2Size);
		}
	}

	if(hr = m_pDsb->Unlock(pData1, nData1Size, pData2, nData2Size) != DS_OK)
	{
#line 737
		DSoundMgrError(__FILE__, __LINE__, hr);
		return FALSE;
	}

	return TRUE;
}


// NOT LINKED in softsnd.dll.
BOOL CDirectSoundMgrInstBuffer::PlayInstance()
{
	CDirectSoundMgrInstance *pInst;

#line 746
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

	pInst = GetFreeInstance();
	if(!pInst)
		return FALSE;

	return pInst->Play();
}


// NOT LINKED in softsnd.dll.
BOOL CDirectSoundMgrInstBuffer::PlayInstance(long nVolume, long nPan, long nFrequency, BOOL bLoop)
{
	CDirectSoundMgrInstance	*pInst;
	BOOL					bRet;

#line 760
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

	pInst = GetFreeInstance();
	if(!pInst)
		return FALSE;

	bRet = TRUE;
	if(!pInst->SetVolumePercent(nVolume))
		bRet = FALSE;
	if(!pInst->SetPanPercent(nPan))
		bRet = FALSE;
	if(!pInst->SetFrequencyPercent(nFrequency))
		bRet = FALSE;
	pInst->SetLoop(bLoop);
	if(!pInst->Play())
		bRet = FALSE;

	return bRet;
}


// NOT LINKED in softsnd.dll.
void CDirectSoundMgrInstBuffer::StopAll()
{
	CDirectSoundMgrInstItem *pItemBuf;

#line 783
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return;

	pItemBuf = m_InstList.GetFirst();
	while(pItemBuf)
	{
#line 788
		assert(pItemBuf->m_pInst != 0);
		pItemBuf->m_pInst->Stop();
		pItemBuf = pItemBuf->GetNext();
	}
}


// ---------------------------------------------------------------------------------------------
// CDirectSoundMgrInstance
// ---------------------------------------------------------------------------------------------

CDirectSoundMgrInstance::CDirectSoundMgrInstance(LPDIRECTSOUNDBUFFER pDsb, CDirectSoundMgr *pSndMgr,
	CDirectSoundMgrInstBuffer *pParentBuf) : CDirectSoundMgrBuffer(pDsb, pSndMgr)
{
#line 800
	assert(this != 0);

	m_Item.m_pInst = this;
	m_pParentBuf = pParentBuf;
	m_bAutoFree = TRUE;

	SetBufSize(pParentBuf->GetBufSize());
	SetRestoreFn(pParentBuf->GetRestoreFn());
	SetRestoreData(pParentBuf->GetRestoreData());
	SetBytesPerSec(pParentBuf->GetBytesPerSec());
	SetOrigBytesPerSec(pParentBuf->GetOrigBytesPerSec());
	UpdateTime();
}


CDirectSoundMgrInstance::CDirectSoundMgrInstance(LPDIRECTSOUNDBUFFER pDsb, CDirectSoundMgr *pSndMgr) :
	CDirectSoundMgrBuffer(pDsb, pSndMgr)
{
#line 815
	assert(this != 0);

	m_Item.m_pInst = this;
	m_pParentBuf = (CDirectSoundMgrInstBuffer*)this;
	m_bAutoFree = TRUE;
}


CDirectSoundMgrInstance::~CDirectSoundMgrInstance()
{
#line 823
	assert(this != 0);
}


BOOL CDirectSoundMgrInstance::Play()
{
	HRESULT hr;

#line 828
	assert(this != 0);
	assert(m_pSndMgr != 0);
	assert(m_pParentBuf != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

	if(hr = m_pDsb->Play(0, 0, m_dwPlayFlags) != DS_OK)
	{
		if(hr == DSERR_BUFFERLOST)
		{
			if(m_pParentBuf->Restore())
			{
				if(hr = m_pDsb->Play(0, 0, m_dwPlayFlags) != DS_OK)
				{
#line 844
					DSoundMgrError(__FILE__, __LINE__, hr);
					return FALSE;
				}

				return TRUE;
			}

			return FALSE;
		}

#line 854
		DSoundMgrError(__FILE__, __LINE__, hr);
		return FALSE;
	}

	return TRUE;
}


// NOT LINKED in softsnd.dll.
BOOL CDirectSoundMgrInstance::Play(long nVolume, long nPan, long nFrequency, BOOL bLoop)
{
	BOOL bRet;

#line 862
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

	bRet = TRUE;
	if(!SetVolumePercent(nVolume))
		bRet = FALSE;
	if(!SetPanPercent(nPan))
		bRet = FALSE;
	if(!SetFrequencyPercent(nFrequency))
		bRet = FALSE;
	SetLoop(bLoop);
	if(!Play())
		bRet = FALSE;

	return bRet;
}


BOOL CDirectSoundMgrInstance::Lock(DWORD nWritePos, DWORD nWriteBytes, void **ppData1, DWORD *pData1Size,
	void **ppData2, DWORD *pData2Size, DWORD dwFlags)
{
	HRESULT hr;

#line 876
	assert(this != 0);
	assert(m_pSndMgr != 0);

	if(!m_pSndMgr->IsInitialized())
		return FALSE;

#line 879
	assert(m_pParentBuf != 0);

	if(hr = m_pDsb->Lock(nWritePos, nWriteBytes, ppData1, pData1Size, ppData2, pData2Size, dwFlags) != DS_OK)
	{
		if(hr == DSERR_BUFFERLOST)
		{
			if(m_pParentBuf->Restore())
			{
				if(hr = m_pDsb->Lock(nWritePos, nWriteBytes, ppData1, pData1Size, ppData2, pData2Size, dwFlags) != DS_OK)
				{
#line 892
					DSoundMgrError(__FILE__, __LINE__, hr);
					return FALSE;
				}

				return TRUE;
			}

			return FALSE;
		}

#line 902
		DSoundMgrError(__FILE__, __LINE__, hr);
		return FALSE;
	}

	return TRUE;
}


// ---------------------------------------------------------------------------------------------
// CDirectSoundMgr
// ---------------------------------------------------------------------------------------------

CDirectSoundMgr::CDirectSoundMgr()
{
#line 914
	assert(this != 0);

	m_bInitialized = FALSE;
	InitVolumeTable();
	m_pRestoreAllFn = 0;
	m_pPrimaryDsb = 0;
	m_dwCoopLevel = 0;
	m_dwPrimaryFlags = 0;
	m_bForce8Bit = FALSE;
}


CDirectSoundMgr::~CDirectSoundMgr()
{
#line 926
	assert(this != 0);

	if(m_bInitialized)
		Term();
}


BOOL CDirectSoundMgr::Init(HWND hWnd, DWORD dwCoopLevel, DWORD dwPrimaryFlags)
{
	HRESULT hr;

#line 932
	assert(hWnd != 0);

	if(hr = DirectSoundCreate(NULL, &m_pDirSnd, NULL) != DS_OK)
		return FALSE;

#line 940
	assert(m_pDirSnd != 0);

	if(hr = m_pDirSnd->SetCooperativeLevel(hWnd, dwCoopLevel) != DS_OK)
	{
#line 944
		DSoundMgrError(__FILE__, __LINE__, hr);
		m_pDirSnd->Release();
		return FALSE;
	}

	m_dwCoopLevel = dwCoopLevel;
	m_dwPrimaryFlags = dwPrimaryFlags;
	m_nLastEffectTime = 0;
	m_bInitialized = TRUE;

	return TRUE;
}


BOOL CDirectSoundMgr::RestoreAll()
{
#line 961
	assert(this != 0);

	if(m_pRestoreAllFn)
		return m_pRestoreAllFn();
	else
		return FALSE;
}


// NOT LINKED in softsnd.dll.
BOOL CDirectSoundMgr::SetCooperativeLevel(HWND hWnd, DWORD dwCoopLevel)
{
	HRESULT hr;

#line 970
	assert(this != 0);
	assert(hWnd != 0);

	if(!IsInitialized())
		return FALSE;

	if(hr = m_pDirSnd->SetCooperativeLevel(hWnd, dwCoopLevel) != DS_OK)
	{
#line 975
		DSoundMgrError(__FILE__, __LINE__, hr);
		return FALSE;
	}

	m_dwCoopLevel = dwCoopLevel;
	return TRUE;
}


// NOT LINKED in softsnd.dll.
BOOL CDirectSoundMgr::Compact()
{
	HRESULT hr;

#line 984
	assert(this != 0);

	if(!IsInitialized())
		return FALSE;

	if(hr = m_pDirSnd->Compact() != DS_OK)
	{
#line 988
		DSoundMgrError(__FILE__, __LINE__, hr);
		return FALSE;
	}

	return TRUE;
}


void CDirectSoundMgr::Term()
{
	CDirectSoundMgrInstBuffer *pBuf;

#line 996
	assert(this != 0);

	if(m_bInitialized)
	{
		pBuf = m_BufferList.GetFirst();
		while(pBuf)
		{
			DestroyBuffer(pBuf);
			pBuf = m_BufferList.GetFirst();
		}

		if(m_pPrimaryDsb)
			m_pPrimaryDsb->Release();

		m_pDirSnd->Release();
	}

	m_bInitialized = FALSE;
}


CDirectSoundMgrInstBuffer *CDirectSoundMgr::CreateBuffer(LPWAVEFORMATEX pFmt, DWORD dwBufSize, DWORD dwFlags)
{
	WAVEFORMATEX				fmt;
	DSBUFFERDESC				dsbd;
	LPDIRECTSOUNDBUFFER			pDsb;
	HRESULT						hr;
	CDirectSoundMgrInstBuffer	*pSndBuf;

#line 1020
	assert(this != 0);
	assert(pFmt);
	assert(dwBufSize > 0);

	if(!IsInitialized())
		return 0;

	if(!dwBufSize)
		return 0;

	if(!pFmt)
		return 0;

	if(pFmt->wFormatTag != WAVE_FORMAT_PCM)
		return 0;

	memcpy(&fmt, pFmt, sizeof(WAVEFORMATEX));
	fmt.cbSize = 0;

	memset(&dsbd, 0, sizeof(DSBUFFERDESC));
	dsbd.dwSize = sizeof(DSBUFFERDESC);
	dsbd.dwFlags = dwFlags;
	dsbd.dwBufferBytes = dwBufSize;
	dsbd.lpwfxFormat = &fmt;

	if(hr = m_pDirSnd->CreateSoundBuffer(&dsbd, &pDsb, NULL) != DS_OK)
	{
#line 1058
		DSoundMgrError(__FILE__, __LINE__, hr);
		return 0;
	}

	if(!pDsb)
		return 0;

	pSndBuf = new CDirectSoundMgrInstBuffer(pDsb, this);
#line 1066
	assert(pSndBuf != 0);

	pSndBuf->m_nOrigFrequency = fmt.nSamplesPerSec;
	m_BufferList.Insert(pSndBuf);
	pSndBuf->SetOrigBytesPerSec(pFmt->nAvgBytesPerSec);
	pSndBuf->SetBytesPerSec(pFmt->nAvgBytesPerSec);
	pSndBuf->SetBufSize(dwBufSize);
	pSndBuf->UpdateTime();

	return pSndBuf;
}


// NOT LINKED in softsnd.dll.
CDirectSoundMgrInstBuffer *CDirectSoundMgr::CreateBufferFromFile(char *FileName, DWORD dwFlags, DWORD dwOptions)
{
	FILE						*pFile;
	DWORD						nSize;
	void						*pBuffer;
	CDirectSoundMgrInstBuffer	*pBuf;

#line 1085
	assert(this != 0);
	assert(FileName != 0);

	if(!IsInitialized())
		return 0;

	pFile = fopen(FileName, "rb");
	if(!pFile)
		return 0;

	nSize = filelength(pFile->_file);
	pBuffer = new BYTE[nSize];
#line 1097
	assert(pBuffer);

	if(fread(pBuffer, nSize, 1, pFile) != 1)
	{
#line 1101
		assert(0);
		fclose(pFile);
		delete pBuffer;
		return 0;
	}

	if(fclose(pFile))
	{
#line 1110
		assert(0);
	}

	pBuf = CreateBufferFromWav(pBuffer, dwFlags, dwOptions);
	delete pBuffer;

	return pBuf;
}


CDirectSoundMgrInstBuffer *CDirectSoundMgr::CreateBufferFromWav(void *pWavData, DWORD dwFlags, DWORD dwOptions)
{
	WAVEFORMATEX				*pFmt;
	BYTE						*pData;
	DWORD						nSize;
	BOOL						bConvert16To8;
	CDirectSoundMgrInstBuffer	*pBuf;

#line 1126
	assert(this != 0);
	assert(pWavData != 0);

	if(!IsInitialized())
		return 0;

	if(!pWavData)
		return 0;

	pFmt = 0;
	pData = 0;
	nSize = 0;
	if(!ParseWave(pWavData, &pFmt, &pData, &nSize))
		return 0;

	bConvert16To8 = FALSE;
	if(m_bForce8Bit || (dwOptions & 1) == 1)
		bConvert16To8 = TRUE;

	if(pFmt->wBitsPerSample != 16 || pFmt->wFormatTag != WAVE_FORMAT_PCM)
		bConvert16To8 = FALSE;

	if(bConvert16To8)
	{
		nSize = nSize / 2;
		pFmt->wBitsPerSample = 8;
		pFmt->nAvgBytesPerSec = pFmt->nAvgBytesPerSec / 2;
		pFmt->nBlockAlign = pFmt->nBlockAlign / 2;
	}

	pBuf = CreateBuffer(pFmt, nSize, dwFlags);
	if(!pBuf)
		return 0;

	if(!pBuf->FillFromMemory(pData, nSize, bConvert16To8))
	{
		DestroyBuffer(pBuf);
		return 0;
	}

	return pBuf;
}


// NOT LINKED in softsnd.dll.
CDirectSoundMgrInstBuffer *CDirectSoundMgr::CreateBufferFromResource(HINSTANCE hInst, char *pName, DWORD dwFlags)
{
	return 0;
}


// NOT LINKED in softsnd.dll.
BOOL CDirectSoundMgr::ReloadBuffer(CDirectSoundMgrInstBuffer *pBuf, LPWAVEFORMATEX pFmt, DWORD dwBufSize)
{
#line 1231
	assert(this != 0);
	assert(pFmt);
	assert(dwBufSize > 0);

	if(!IsInitialized())
		return FALSE;

	if(!dwBufSize)
		return FALSE;

	if(!pFmt)
		return FALSE;

	if(pFmt->wFormatTag != WAVE_FORMAT_PCM)
		return FALSE;

	if(!pBuf->RestoreBuffer())
		return FALSE;

	return TRUE;
}


// NOT LINKED in softsnd.dll.
BOOL CDirectSoundMgr::ReloadBufferFromFile(CDirectSoundMgrInstBuffer *pBuf, char *FileName, DWORD dwOptions)
{
	FILE	*pFile;
	DWORD	nSize;
	void	*pBuffer;
	BOOL	bRet;

#line 1250
	assert(this != 0);
	assert(FileName != 0);

	if(!IsInitialized())
		return FALSE;

	if(!pBuf->IsLost())
		return TRUE;

	pFile = fopen(FileName, "rb");
	if(!pFile)
		return FALSE;

	nSize = filelength(pFile->_file);
	pBuffer = new BYTE[nSize];
#line 1265
	assert(pBuffer);

	if(fread(pBuffer, nSize, 1, pFile) != 1)
	{
#line 1269
		assert(0);
		fclose(pFile);
		delete pBuffer;
		return FALSE;
	}

	if(fclose(pFile))
	{
#line 1278
		assert(0);
	}

	bRet = ReloadBufferFromWav(pBuf, pBuffer, dwOptions);
	delete pBuffer;

	return bRet;
}


// NOT LINKED in softsnd.dll.
BOOL CDirectSoundMgr::ReloadBufferFromWav(CDirectSoundMgrInstBuffer *pBuf, void *pWavData, DWORD dwOptions)
{
	WAVEFORMATEX	*pFmt;
	BYTE			*pData;
	DWORD			nSize;
	BOOL			bConvert16To8;

#line 1294
	assert(this != 0);
	assert(pWavData != 0);

	if(!IsInitialized())
		return FALSE;

	if(!pWavData)
		return FALSE;

	if(!pBuf->IsLost())
		return TRUE;

	pFmt = 0;
	pData = 0;
	nSize = 0;
	if(!ParseWave(pWavData, &pFmt, &pData, &nSize))
		return FALSE;

	bConvert16To8 = FALSE;
	if(m_bForce8Bit || (dwOptions & 1) == 1)
		bConvert16To8 = TRUE;

	if(pFmt->wBitsPerSample != 16 || pFmt->wFormatTag != WAVE_FORMAT_PCM)
		bConvert16To8 = FALSE;

	if(bConvert16To8)
	{
		nSize = nSize / 2;
		pFmt->wBitsPerSample = 8;
		pFmt->nAvgBytesPerSec = pFmt->nAvgBytesPerSec / 2;
		pFmt->nBlockAlign = pFmt->nBlockAlign / 2;
	}

	if(!ReloadBuffer(pBuf, pFmt, nSize))
		return FALSE;

	if(!pBuf->FillFromMemory(pData, nSize, bConvert16To8))
		return FALSE;

	return TRUE;
}


// NOT LINKED in softsnd.dll.
BOOL CDirectSoundMgr::ReloadBufferFromResource(CDirectSoundMgrInstBuffer *pBuf, HINSTANCE hInst, char *pName)
{
	return FALSE;
}


void CDirectSoundMgr::DestroyBuffer(CDirectSoundMgrInstBuffer *pBuf)
{
#line 1387
	assert(this != 0);
	assert(pBuf != 0);

	if(!IsInitialized())
		return;

	m_EffectList.RemoveEffects(pBuf, DSMEFFECT_ALL);

#line 1395
	assert(pBuf->m_pDsb != 0);
	if(pBuf->m_pDsb)
	{
		pBuf->m_pDsb->Release();
		pBuf->m_pDsb = 0;
	}

	m_BufferList.Delete(pBuf);
	delete pBuf;
}


// NOT LINKED in softsnd.dll.
void CDirectSoundMgr::StopAll()
{
	CDirectSoundMgrInstBuffer *pBuf;

#line 1411
	assert(this != 0);

	if(!IsInitialized())
		return;

	pBuf = m_BufferList.GetFirst();
	while(pBuf)
	{
		pBuf->Stop();
		pBuf->StopAll();
		pBuf = pBuf->GetNext();
	}
}


// NOT LINKED in softsnd.dll.
BOOL CDirectSoundMgr::UpdateEffects(DWORD nCurTime)
{
	CDirectSoundMgrEffect *pEffect, *pNext;

#line 1424
	assert(this != 0);

	if(!IsInitialized())
		return FALSE;

	pEffect = m_EffectList.GetFirst();
	if(!pEffect)
		return FALSE;

	if(nCurTime == (DWORD)-1)
		nCurTime = timeGetTime();

	if(nCurTime <= m_nLastEffectTime)
		return TRUE;

	m_nLastEffectTime = nCurTime;
	do
	{
		pNext = pEffect->GetNext();
		if(!pEffect->Update(nCurTime))
		{
			m_EffectList.Delete(pEffect);
			delete pEffect;
			pEffect = 0;
		}
		pEffect = pNext;
	}
	while(pEffect);

	return TRUE;
}


// NOT LINKED in softsnd.dll.
BOOL CDirectSoundMgr::ClearEffects()
{
	CDirectSoundMgrEffect *pEffect, *pNext;

#line 1458
	assert(this != 0);

	if(!IsInitialized())
		return FALSE;

	pEffect = m_EffectList.GetFirst();
	if(!pEffect)
		return TRUE;

	do
	{
		pNext = pEffect->GetNext();
		pEffect->Finish();
		m_EffectList.Delete(pEffect);
		delete pEffect;
		pEffect = pNext;
	}
	while(pEffect);

	return TRUE;
}


// NOT LINKED in softsnd.dll.
BOOL CDirectSoundMgr::IsEffectActive()
{
#line 1480
	assert(this != 0);

	if(!IsInitialized())
		return FALSE;

	return FALSE;
}


void CDirectSoundMgrEffectList::RemoveEffects(CDirectSoundMgrBuffer *pBuf, DWORD nType)
{
	CDirectSoundMgrEffect *pEffect, *pNext;

#line 1497
	assert(this != 0);

	pEffect = GetFirst();
	while(pEffect)
	{
		pNext = pEffect->GetNext();
		if(nType == DSMEFFECT_ALL || pEffect->GetType() == nType)
		{
			if(pEffect->GetBuf() == pBuf)
			{
				Delete(pEffect);
				delete pEffect;
				pEffect = 0;
			}

			pEffect = pNext;
		}
	}
}


// ---------------------------------------------------------------------------------------------
// CDirectSoundMgrVolumeFade (NOT LINKED in softsnd.dll)
// ---------------------------------------------------------------------------------------------

CDirectSoundMgrVolumeFade::CDirectSoundMgrVolumeFade(long nVolume, long nStartVolume, DWORD nTime,
	CDirectSoundMgrBuffer *pBuf, BOOL bStopWhenDone, DWORD nStartTime) :
	CDirectSoundMgrEffect(DSMEFFECT_VOLUMEFADE, pBuf, bStopWhenDone)
{
#line 1517
	assert(this != 0);
	assert(nTime > 0);

	m_nVolume = nVolume;
	m_nStartVolume = nStartVolume;
	m_nTime = nTime;

	if(nStartTime == (DWORD)-1)
		m_nStartTime = timeGetTime();
	else
		m_nStartTime = nStartTime;
}


BOOL CDirectSoundMgrVolumeFade::Update(DWORD nCurTime)
{
	BOOL bDone;

#line 1528
	assert(this != 0);
	assert(GetBuf() != 0);

	bDone = FALSE;

	nCurTime -= m_nStartTime;
	if(nCurTime >= m_nTime)
	{
		nCurTime = m_nTime;
		bDone = TRUE;
	}

	if(!GetBuf()->IsPlaying())
	{
		bDone = TRUE;
	}
	else
	{
#line 1548
		assert(m_nTime > 0);
		GetBuf()->SetVolumePercent(m_nStartVolume + ((m_nVolume - m_nStartVolume) * (long)nCurTime) / (long)m_nTime);
	}

	if(bDone && GetStopWhenDone())
		GetBuf()->Stop();

	if(bDone)
		return FALSE;

	return TRUE;
}


BOOL CDirectSoundMgrVolumeFade::Finish()
{
#line 1568
	assert(this != 0);
	assert(GetBuf() != 0);

	if(!GetBuf()->IsPlaying())
		return TRUE;

	if(GetStopWhenDone())
		GetBuf()->Stop();
	else
		GetBuf()->SetVolumePercent(m_nVolume);

	return TRUE;
}


// ---------------------------------------------------------------------------------------------
// RIFF WAVE image
// ---------------------------------------------------------------------------------------------

BOOL ParseWave(void *pChunk, WAVEFORMATEX **ppFmt, BYTE **ppData, DWORD *pSize)
{
	DWORD	*pdw, *pdwEnd;
	DWORD	dwRiff, dwType, dwLength;

#line 1594
	assert(pChunk);
	assert(ppFmt);
	assert(ppData);
	assert(pSize);

	pdw = (DWORD*)pChunk;
	dwRiff = *pdw++;
	dwLength = *pdw++;
	dwType = *pdw++;
	pdwEnd = (DWORD*)((BYTE*)pdw + dwLength - 4);

	if(dwRiff != mmioFOURCC('R', 'I', 'F', 'F'))
		return FALSE;

	if(dwType != mmioFOURCC('W', 'A', 'V', 'E'))
		return FALSE;

	*ppFmt = NULL;
	*ppData = NULL;

	while(pdw < pdwEnd)
	{
		dwType = *pdw++;
		dwLength = *pdw++;

		if(dwType == mmioFOURCC('f', 'm', 't', ' '))
		{
			*ppFmt = (WAVEFORMATEX*)pdw;
		}
		else if(dwType == mmioFOURCC('d', 'a', 't', 'a'))
		{
			*ppData = (BYTE*)pdw;
			*pSize = dwLength;

			if(!*ppFmt)
				return FALSE;

			return TRUE;
		}

		pdw = (DWORD*)((BYTE*)pdw + ((dwLength + 1) & ~1));
	}

	return FALSE;
}


// ---------------------------------------------------------------------------------------------
// Primary buffer
// ---------------------------------------------------------------------------------------------

BOOL CDirectSoundMgr::SetPrimaryFormat(LPWAVEFORMATEX pFmt)
{
	HRESULT hr;

#line 1646
	assert(this != 0);

	if(!IsInitialized())
		return FALSE;

	if(!CreatePrimary())
		return FALSE;

#line 1651
	assert(m_pPrimaryDsb != 0);

	if(hr = m_pPrimaryDsb->SetFormat(pFmt) != DS_OK)
	{
#line 1656
		DSoundMgrError(__FILE__, __LINE__, hr);
		return FALSE;
	}

	return TRUE;
}


BOOL CDirectSoundMgr::PlayPrimary()
{
	HRESULT hr;

#line 1665
	assert(this != 0);

	if(!IsInitialized())
		return FALSE;

	if(!CreatePrimary())
		return FALSE;

#line 1670
	assert(m_pPrimaryDsb != 0);

	if(hr = m_pPrimaryDsb->Play(0, 0, DSBPLAY_LOOPING) != DS_OK)
	{
#line 1675
		DSoundMgrError(__FILE__, __LINE__, hr);
		return FALSE;
	}

	return TRUE;
}


BOOL CDirectSoundMgr::CreatePrimary()
{
	DSBUFFERDESC	dsbd;
	HRESULT			hr;

#line 1685
	assert(this != 0);

	if(!IsInitialized())
		return FALSE;

	if(m_dwCoopLevel == DSSCL_NORMAL)
		return FALSE;

	if(m_pPrimaryDsb)
		return TRUE;

	memset(&dsbd, 0, sizeof(DSBUFFERDESC));
	dsbd.dwSize = sizeof(DSBUFFERDESC);
	dsbd.dwFlags = m_dwPrimaryFlags | DSBCAPS_PRIMARYBUFFER;
	if(hr = m_pDirSnd->CreateSoundBuffer(&dsbd, &m_pPrimaryDsb, NULL) != DS_OK)
	{
#line 1707
		DSoundMgrError(__FILE__, __LINE__, hr);
		return FALSE;
	}

	return TRUE;
}


// NOT LINKED in softsnd.dll.
LPDIRECTSOUNDBUFFER CDirectSoundMgr::GetPrimaryBuffer()
{
#line 1715
	assert(this != 0);

	if(!IsInitialized())
		return 0;

	if(!CreatePrimary())
		return 0;

#line 1720
	assert(m_pPrimaryDsb != 0);
	return m_pPrimaryDsb;
}
