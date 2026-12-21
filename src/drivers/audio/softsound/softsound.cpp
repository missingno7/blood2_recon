// ---------------------------------------------------------------------------------------------
// DE\Build\SoftSound\softsound.cpp -- the driver entry point SoundDLLSetup and the functions it
// gives the engine: init/term, master volume, creating sounds from engine file streams (whole
// WAVE files into a DirectSound buffer, or streamed), destroying them, playing local / ambient /
// 3D sounds, the per-frame listener update, kill/pause/resume, counts and durations.
//
// PROVENANCE (docs/GOALS.md section 7)
//   original path : D:\proj\DE\Build\SoftSound\softsound.cpp (debug SoftSnd.dll __FILE__; the
//                   release softsnd.dll of 1998-10-30 was built from \proj\DE\Build\SoftSound too)
//   recovered     : every function, statement order, locals and asserts from the unoptimised
//                   debug SoftSnd.dll of 1998-10-16 (Shogo SMPR alpha patch; assert expressions are
//                   original text, assert line numbers original, kept with #line); the release
//                   softsnd.dll proves the code strictly (scripts/build_drivers.py,
//                   recon/drivers/manifest.json). The four globals and their constructor arguments
//                   (static initialisers 0x1000..0x1150). dalloc/dfree are the StdLith allocation
//                   hooks (struct_bank.h) this module has to supply.
//   ours          : function/variable names except those in assert expressions, comments,
//                   the source layout between the recovered line numbers.
//   evidenced     : the table functions are static: both builds place SoundDLLSetup (line 454)
//                   first and ParseWave (line 128) after the create function (line 195); VC5 emits
//                   deferred static functions after their first referencing function, and this
//                   source reproduces exactly that object order.
//   class         : DEBUG_BUILD_GUIDED
//   release delta : none known in this file (debug and release agree statement for statement).
//   matching note : the stream play time keeps its explicit parentheses and casts
//                   ('((float)n * 1000.0f) / (float)avg'): without them VC5 negates the constant.
// ---------------------------------------------------------------------------------------------
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "dsndmgr.h"
#include "dsmstrm.h"
#include "struct_bank.h"
#include "object_bank.h"
#include "basetypes_de.h"
#include "softsound.h"
#include "sound.h"
#include "voicemgr.h"


CDirectSoundMgr					g_DSoundMgr;
CVoiceMgr						g_VoiceMgr;
ObjectBank<SoundBuffer>			g_SoundBufferBank(10, 16);
ObjectBank<CSoundStream>		g_SoundStreamBank(8, 8);
SSoundMgr						*g_pSoundMgr;


// StdLith (struct_bank.h) allocation hooks.
void* dalloc(unsigned long size)
{
	return malloc(size);
}

void dfree(void *ptr)
{
	free(ptr);
}


static BOOL ParseWave(DStream *pStream, WAVEFORMATEX *pFmt, DWORD *pDataOffset, DWORD *pSize);


static void SoundTerm()
{
	g_VoiceMgr.Term();
	g_DSoundMgr.Term();
	CDirectSoundMgrStreamThread::TermThreading();
}


static short SoundInit(SSoundMgr *pSoundMgr)
{
	WAVEFORMATEX	fmt;

#line 54
	assert(pSoundMgr);
	assert(pSoundMgr->m_hWnd);
	if(!pSoundMgr || !pSoundMgr->m_hWnd)
		return FALSE;

	SoundTerm();

	if(!CDirectSoundMgrStreamThread::InitThreading(50, 0x2800, 60000, 2))
		return FALSE;

	if(!g_VoiceMgr.Init(pSoundMgr->m_nNumStaticVoices, pSoundMgr->m_nNumDynamicVoices, pSoundMgr->m_pStaticVoiceTypes,
		pSoundMgr->m_nNumVoiceTypes, pSoundMgr->m_pVoiceTypePriorities))
		return FALSE;

	if(!g_DSoundMgr.Init(pSoundMgr->m_hWnd, DSSCL_EXCLUSIVE, 0))
		return FALSE;

	g_DSoundMgr.SetForce8Bit(pSoundMgr->m_b8BitOnly);

	memset(&fmt, 0, sizeof(fmt));
	fmt.wFormatTag = WAVE_FORMAT_PCM;
	fmt.nChannels = pSoundMgr->m_nChannels;
	fmt.nSamplesPerSec = pSoundMgr->m_nSampleRate;
	fmt.wBitsPerSample = pSoundMgr->m_nBitsPerSample;
	fmt.nBlockAlign = (fmt.nChannels * fmt.wBitsPerSample) >> 3;
	fmt.nAvgBytesPerSec = fmt.nSamplesPerSec * fmt.nBlockAlign;
	if(!g_DSoundMgr.SetPrimaryFormat(&fmt))
		return FALSE;

	if(!g_DSoundMgr.PlayPrimary())
		return FALSE;

	g_pSoundMgr = pSoundMgr;
	g_pSoundMgr->m_bInitialized = 1;
	return TRUE;
}


static unsigned short SoundGetVolume()
{
	if(!g_pSoundMgr || !g_pSoundMgr->m_bInitialized)
		return 0;

	return g_VoiceMgr.GetVolume();
}


static void SoundSetVolume(unsigned short nVolume)
{
	g_VoiceMgr.SetVolume(nVolume);
}


// Reads the format and finds the data chunk of a RIFF WAVE file stream.
static BOOL ParseWave(DStream *pStream, WAVEFORMATEX *pFmt, DWORD *pDataOffset, DWORD *pSize)
{
	DWORD	dwRiff, dwLength, dwType, dwEnd;
	DWORD	dwFmtEnd, dwFmtSize;
	BOOL	bFoundFmt, bFoundData;

	bFoundFmt = FALSE;
	bFoundData = FALSE;

#line 128
	assert(pStream);
	assert(pFmt);
	assert(pSize);

	pStream->SeekTo(0);
	pStream->Read(&dwRiff, 4);
	pStream->Read(&dwLength, 4);
	pStream->Read(&dwType, 4);
	if(dwRiff != mmioFOURCC('R', 'I', 'F', 'F'))
		return FALSE;
	if(dwType != mmioFOURCC('W', 'A', 'V', 'E'))
		return FALSE;

	dwEnd = pStream->GetPos() + dwLength - 4;
	if(dwEnd > pStream->GetLen())
		dwEnd = pStream->GetLen();

	while(pStream->GetPos() < dwEnd)
	{
		pStream->Read(&dwType, 4);
		pStream->Read(&dwLength, 4);
		if(dwType == mmioFOURCC('f', 'm', 't', ' '))
		{
			dwFmtEnd = pStream->GetPos() + dwLength;
			dwFmtSize = sizeof(WAVEFORMATEX);
			if(dwLength < dwFmtSize)
				dwFmtSize = dwLength;
			pStream->Read(pFmt, dwFmtSize);
			pStream->SeekTo(dwFmtEnd);
			bFoundFmt = TRUE;
		}
		else if(dwType == mmioFOURCC('d', 'a', 't', 'a'))
		{
			*pDataOffset = pStream->GetPos();
			*pSize = dwLength;
			bFoundData = TRUE;
		}

		if(bFoundFmt && bFoundData)
			return TRUE;

		// chunks are word aligned
		if((pStream->GetPos() & 1) == 1)
			pStream->SeekTo(pStream->GetPos() + 1);
	}

	return FALSE;
}


// nBufType 0: volume, pan and frequency controls; 1: volume control only.
static SoundBuffer* SoundCreateBuffer(DStream *pFileStream, DWORD *pBufSize, DWORD nBufType, DWORD dwFlags)
{
	CDirectSoundMgrInstBuffer	*pDirectSoundBuffer;
	DWORD			dwBufFlags;
	SoundBuffer		*pSoundBuffer;
	DWORD			nLen;
	char			*pData;
	WAVEFORMATEX	fmt;
	DWORD			nDataOffset, nDataSize;

	pDirectSoundBuffer = NULL;

#line 195
	assert(pFileStream);
	if(!pFileStream)
		return NULL;

	if(!g_pSoundMgr)
		return NULL;

	switch(nBufType)
	{
		case 0:
			dwBufFlags = DSBCAPS_CTRLDEFAULT | DSBCAPS_LOCSOFTWARE | DSBCAPS_GETCURRENTPOSITION2;
			break;
		case 1:
			dwBufFlags = DSBCAPS_CTRLVOLUME | DSBCAPS_LOCSOFTWARE | DSBCAPS_GETCURRENTPOSITION2;
			break;
		default:
			dwBufFlags = DSBCAPS_CTRLDEFAULT | DSBCAPS_LOCSOFTWARE | DSBCAPS_GETCURRENTPOSITION2;
			break;
	}

	pSoundBuffer = NULL;
	if(!(dwFlags & SOUNDFLAG_STREAM))
	{
		pFileStream->SeekTo(0);
		nLen = pFileStream->GetLen();
		pData = new char[nLen];
		pFileStream->Read(pData, nLen);
		pDirectSoundBuffer = g_DSoundMgr.CreateBufferFromWav(pData, dwBufFlags | DSBCAPS_STATIC, 0);
		delete [] pData;
		if(pDirectSoundBuffer)
		{
			*pBufSize = pDirectSoundBuffer->GetBufSize();
			pSoundBuffer = g_SoundBufferBank.Allocate();
			pSoundBuffer->m_pDirectSoundBuffer = pDirectSoundBuffer;
			pSoundBuffer->m_dwFlags = dwFlags;
			dl_InitList(&pSoundBuffer->m_Instances);
		}
	}
	else
	{
		if(ParseWave(pFileStream, &fmt, &nDataOffset, &nDataSize))
		{
			*pBufSize = si_CalcStreamBufSize(fmt.nAvgBytesPerSec, nDataSize);
			pSoundBuffer = g_SoundBufferBank.Allocate();
			pSoundBuffer->m_dwFlags = dwFlags;
			dl_InitList(&pSoundBuffer->m_Instances);
			pSoundBuffer->m_pSoundStream = g_SoundStreamBank.Allocate();
			pSoundBuffer->m_pSoundStream->m_pFileStream = pFileStream;
			pSoundBuffer->m_pSoundStream->m_nDataSize = nDataSize;
			pSoundBuffer->m_pSoundStream->m_nDataStart = nDataOffset;
			pSoundBuffer->m_pSoundStream->m_nDuration = (DWORD)(((float)nDataSize * 1000.0f) / (float)fmt.nAvgBytesPerSec + 0.5f);
			memcpy(&pSoundBuffer->m_pSoundStream->m_WaveFormat, &fmt, sizeof(WAVEFORMATEX));
			pSoundBuffer->m_pSoundStream->m_nCurPos = nDataOffset;
			pSoundBuffer->m_pSoundStream->m_dwBufFlags = dwBufFlags;
		}
	}

	return pSoundBuffer;
}


static void SoundDestroyBuffer(void *pBuff)
{
	SoundBuffer	*pSoundBuffer;
	DLink		*pCur, *pNext;

#line 280
	assert(pBuff);
	if(!pBuff)
		return;

	if(!g_pSoundMgr)
		return;

	pSoundBuffer = (SoundBuffer*)pBuff;

	// detach the instances still referring to it
	pCur = pSoundBuffer->m_Instances.m_Head.m_pNext;
	while(pCur != &pSoundBuffer->m_Instances.m_Head)
	{
		pNext = pCur->m_pNext;
		dl_RemoveAt(&pSoundBuffer->m_Instances, pCur);
		dl_TieOff(pCur);
		pCur = pNext;
	}

	if(!(pSoundBuffer->m_dwFlags & SOUNDFLAG_STREAM))
		g_DSoundMgr.DestroyBuffer(pSoundBuffer->m_pDirectSoundBuffer);
	else
		g_SoundStreamBank.Free(pSoundBuffer->m_pSoundStream);

	g_SoundBufferBank.Free(pSoundBuffer);
}


static short SoundPlayLocal(SSoundLocalInfo *pSoundLocalInfo)
{
#line 315
	assert(pSoundLocalInfo);
	if(!pSoundLocalInfo)
		return FALSE;

	if(!g_pSoundMgr)
		return FALSE;

	return g_VoiceMgr.PlayLocal(pSoundLocalInfo);
}


static short SoundPlayAmbient(SSoundAmbientInfo *pSoundAmbientInfo)
{
#line 327
	assert(pSoundAmbientInfo);
	if(!pSoundAmbientInfo)
		return FALSE;

	if(!g_pSoundMgr)
		return FALSE;

	return g_VoiceMgr.PlayAmbient(pSoundAmbientInfo);
}


static short SoundPlay3D(SSound3DInfo *pSound3DInfo)
{
#line 339
	assert(pSound3DInfo);
	if(!pSound3DInfo)
		return FALSE;

	if(!g_pSoundMgr)
		return FALSE;

	return g_VoiceMgr.Play3D(pSound3DInfo);
}


static void SoundUpdateListener(SListener *pListener, DWORD nFrameTime)
{
#line 351
	assert(pListener);
	if(!pListener)
		return;

	if(!g_pSoundMgr)
		return;

	g_VoiceMgr.Update(pListener, nFrameTime);
}


static void SoundKillSound(SSoundInfo *pSoundInfo)
{
#line 363
	assert(pSoundInfo);
	if(!g_pSoundMgr)
		return;

	g_VoiceMgr.KillSound(pSoundInfo);
}


static void SoundKillAllSounds()
{
	if(!g_pSoundMgr)
		return;

	g_VoiceMgr.KillAll();
}


static void SoundPauseSounds()
{
	if(!g_pSoundMgr)
		return;

	g_VoiceMgr.PauseAll();
}


static void SoundResumeSounds()
{
	if(!g_pSoundMgr)
		return;

	g_VoiceMgr.ResumeAll();
}


static DWORD SoundGetNumSounds()
{
	if(!g_pSoundMgr)
		return 0;

	return g_VoiceMgr.GetNumSounds();
}


static unsigned short SoundGetNumPlaying()
{
	if(!g_pSoundMgr)
		return 0;

	return g_VoiceMgr.GetNumPlaying();
}


// Play time of a sound (ms).
static short SoundGetDuration(void *pData, DWORD *pBufferInfo)
{
	SoundBuffer	*pSoundBuffer;

#line 415
	assert(pData && pBufferInfo);
	if(!pData || !pBufferInfo)
		return FALSE;

	if(!g_pSoundMgr)
		return FALSE;

	pSoundBuffer = (SoundBuffer*)pData;
	if(pSoundBuffer->m_dwFlags & SOUNDFLAG_STREAM)
		*pBufferInfo = pSoundBuffer->m_pSoundStream->m_nDuration;
	else
		*pBufferInfo = pSoundBuffer->m_pDirectSoundBuffer->GetTime();

	return TRUE;
}


extern "C" __declspec(dllexport) void SoundDLLSetup(SSoundMgr *pSoundMgr)
{
#line 454
	assert(pSoundMgr);

	pSoundMgr->Init = SoundInit;
	pSoundMgr->Term = SoundTerm;
	pSoundMgr->GetVolume = SoundGetVolume;
	pSoundMgr->SetVolume = SoundSetVolume;
	pSoundMgr->CreateBuffer = SoundCreateBuffer;
	pSoundMgr->DestroyBuffer = SoundDestroyBuffer;
	pSoundMgr->PlayLocal = SoundPlayLocal;
	pSoundMgr->PlayAmbient = SoundPlayAmbient;
	pSoundMgr->Play3D = SoundPlay3D;
	pSoundMgr->UpdateListener = SoundUpdateListener;
	pSoundMgr->KillSound = SoundKillSound;
	pSoundMgr->KillAllSounds = SoundKillAllSounds;
	pSoundMgr->PauseSounds = SoundPauseSounds;
	pSoundMgr->ResumeSounds = SoundResumeSounds;
	pSoundMgr->GetNumSounds = SoundGetNumSounds;
	pSoundMgr->GetNumPlaying = SoundGetNumPlaying;
	pSoundMgr->GetDuration = SoundGetDuration;
}
