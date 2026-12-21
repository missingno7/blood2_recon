// ---------------------------------------------------------------------------------------------
// DE\Build\SoftSound\sound.cpp -- one started sound (SoundInstance): binding to its loaded sound,
// getting a DirectSound voice (a free duplicate of a static buffer, or a new streaming buffer),
// play time bookkeeping, pause/resume, and the per-frame updates of local, ambient and 3D sounds
// (range check, distance/rolloff volume, cone, rear attenuation, pan, doppler, start position).
//
// PROVENANCE (docs/GOALS.md section 7)
//   original path : D:\proj\DE\Build\SoftSound\sound.cpp (debug SoftSnd.dll __FILE__)
//   recovered     : every function, statement order, locals and asserts from the unoptimised
//                   debug SoftSnd.dll of 1998-10-16 (assert expressions original text, assert
//                   lines original, kept with #line); the release softsnd.dll proves the code
//                   strictly (scripts/build_drivers.py, recon/drivers/manifest.json). The VEC_ and
//                   DMIN/DCLAMP macros are LithTech's (LithTech 1.0 AppHeaders basetypes_de.h);
//                   their use is recovered from the debug code shape (one accessor call per vector
//                   component, the 1.0f / (float)sqrt() normaliser, ternary temporaries).
//   ours          : function/variable names except those in assert expressions, comments,
//                   the source layout between the recovered line numbers, the names of the three
//                   const float variables (their existence is evidenced: see below).
//   class         : DEBUG_BUILD_GUIDED
//   release delta : si_CalcStreamBufSize clamps the stream buffer to at least 0x2800 bytes in the
//                   release build only (the debug build of two weeks earlier has no lower bound);
//                   the range checks compare 'distance <= radius' (debug: '!(radius < distance)').
//   matching notes (VC5 /O2, recon/drivers/LOG_softsound.md):
//     - explicit parentheses and (float) casts are kept where the release build proves them: VC5
//       folds / reassociates float constants and operands differently with and without them
//       ('(((float)n / size) * fDuration)', '((1.0 - t / time) * (float)GetBufSize())').
//     - 343.0f, 99900.0f and 57.29578f are const variables, not literals: the release build
//       divides by 99900.0f instead of multiplying with a folded reciprocal and places the three
//       ahead of all literal constants of the object (debug build: the same three, same order).
//     - FRAGILE: the x87 operand order of the dot products in si_Update3D depends on the compiler's
//       symbol heap (the order of the local declarations of si_Update3D, which was chosen by
//       search, and the TU context -- even the redundant '#define ASSERT assert' below). Re-run
//       scripts/build_drivers.py after any non-comment edit of this file.
// ---------------------------------------------------------------------------------------------
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <assert.h>
#include "dsndmgr.h"
#include "dsmstrm.h"
#define ASSERT assert
#include "struct_bank.h"
#include "basetypes_de.h"
#include "softsound.h"
#include "sound.h"
#include "voicemgr.h"


extern CDirectSoundMgr	g_DSoundMgr;


// Constants kept as const variables (the release build divides by the frequency range instead of
// multiplying by a folded reciprocal, and emits the three ahead of all literal constants).
const float g_fSpeedOfSound = 343.0f;		// m/s
const float g_fFreqRange = 99900.0f;		// DSBFREQUENCY_MAX - DSBFREQUENCY_MIN
const float g_fRadToDeg = 57.29578f;


BOOL si_Init(SoundInstance *pSound, SSoundInfo *pSoundStruct, DWORD nType)
{
	SoundBuffer	*pSoundBuffer;

#line 35
	assert(pSoundStruct);
	if(!pSoundStruct)
		return FALSE;

	pSound->m_pSoundInfo = pSoundStruct;
	pSound->m_pSoundInfo->m_pInstance = NULL;
	pSound->m_nType = nType;
	pSound->m_nTimeLeft = 0;
	pSound->m_pSlot = NULL;
	pSound->m_bPlaying = FALSE;
	pSound->m_bInRange = FALSE;
	pSound->m_nPausedTimeLeft = 0;
	pSound->m_bPaused = FALSE;
	pSound->m_fDistSqr = 0;
	pSound->m_nFlags = SIFLAG_NEW;
	pSound->m_nRetries = 0;
	dl_TieOff(&pSound->m_Link);

	pSoundBuffer = pSound->m_pSoundInfo->m_pSoundBuffer;
#line 54
	assert(pSoundBuffer);
	if(!pSoundBuffer)
		return FALSE;

	dl_AddHead(&pSoundBuffer->m_Instances, &pSound->m_BufferLink, pSound);

	if(pSound->m_pSoundInfo->m_dwFlags & SOUNDFLAG_STREAM)
	{
#line 64
		assert(pSoundBuffer->m_pSoundStream);
		if(!pSoundBuffer->m_pSoundStream)
			return FALSE;

		// every instance streams through its own copy of the buffer's stream object
		memcpy(&pSound->m_Stream, pSoundBuffer->m_pSoundStream, sizeof(CSoundStream));
		pSound->m_Stream.m_nCurPos = pSoundBuffer->m_pSoundStream->m_nDataStart;
		pSound->m_Stream.m_nLastPos = (DWORD)-1;
		pSound->m_Stream.m_bLoop = pSound->m_pSoundInfo->m_bLoop;
	}

	return TRUE;
}


void si_Term(SoundInstance *pSound)
{
	SoundBuffer	*pSoundBuffer;

	if(si_IsPlaying(pSound))
		si_Release(pSound);

	pSoundBuffer = si_GetSoundBuffer(pSound);
	dl_RemoveAt(&pSoundBuffer->m_Instances, &pSound->m_BufferLink);

	if(pSound->m_pSoundInfo->m_dwFlags & SOUNDFLAG_STREAM)
		pSound->m_Stream.Term(FALSE);

	pSound->m_pSoundInfo = NULL;
	pSound->m_pSlot = NULL;
}


BOOL si_Pause(SoundInstance *pSound)
{
	pSound->m_bPaused = TRUE;
	if(pSound->m_bPlaying)
		si_Stop(pSound);

	pSound->m_nPausedTimeLeft = pSound->m_nTimeLeft;
	return TRUE;
}


BOOL si_Resume(SoundInstance *pSound)
{
	if(!pSound->m_bPaused)
		return FALSE;

	pSound->m_nTimeLeft = pSound->m_nPausedTimeLeft;
	pSound->m_nPausedTimeLeft = 0;
	pSound->m_bPaused = FALSE;
	return TRUE;
}


// Stops the sound and gives its voice back (streams: the streaming buffer is destroyed).
void si_Release(SoundInstance *pSound)
{
	CDirectSoundMgrInstance	*pInstance;

	si_Stop(pSound);

	if(pSound->m_pSoundInfo->m_dwFlags & SOUNDFLAG_STREAM)
	{
		pInstance = si_GetInstance(pSound);
		if(pInstance)
		{
			pSound->m_Stream.Term(FALSE);
			g_DSoundMgr.DestroyBuffer((CDirectSoundMgrInstBuffer*)pInstance);
		}
	}

	si_GetSoundInfo(pSound)->m_bPlaying = 0;
}


void si_Stop(SoundInstance *pSound)
{
	CDirectSoundMgrInstance	*pInstance;

	pInstance = si_GetInstance(pSound);
	if(pInstance)
	{
		if(pSound->m_pSoundInfo->m_dwFlags & SOUNDFLAG_STREAM)
		{
			pSound->m_Stream.Stop();
		}
		else
		{
			pInstance->Stop();
			pInstance->SetAutoFree(TRUE);
			si_GetSoundInfo(pSound)->m_pInstance = NULL;
		}
	}

	pSound->m_bPlaying = FALSE;
}


// Play time of the whole sound (ms).
DWORD si_GetDuration(SoundInstance *pSound)
{
	if(!(si_GetFlags(pSound) & SOUNDFLAG_STREAM))
		return si_GetDirectSoundBuffer(pSound)->GetTime();
	else
		return pSound->m_Stream.m_nDuration;
}


// Gets a voice for the sound: a free duplicate of the static buffer (unless another instance of
// the same sound started less than 5 ms apart is already playing it audibly), or a new streaming
// buffer.
CDirectSoundMgrInstance* si_GetVoice(SoundInstance *pSound)
{
	DLink						*pCur;
	CDirectSoundMgrInstBuffer	*pDirectSoundBuffer;
	SoundBuffer					*pSoundBuffer;
	DWORD						nTimeLeft;
	CDirectSoundMgrInstance		*pInstance;
	int							nTwins;
	DWORD						nBufSize;
	SoundInstance				*pOther;

	if(!(si_GetFlags(pSound) & SOUNDFLAG_STREAM))
	{
		pDirectSoundBuffer = si_GetDirectSoundBuffer(pSound);
#line 230
		assert(pDirectSoundBuffer);
		if(!pDirectSoundBuffer)
			return NULL;

		pSoundBuffer = si_GetSoundBuffer(pSound);
#line 235
		assert(pSoundBuffer);
		if(!pSoundBuffer)
			return NULL;

		pCur = pSoundBuffer->m_Instances.m_Head.m_pNext;
		nTwins = 0;
		while(pCur != &pSoundBuffer->m_Instances.m_Head && nTwins < 1)
		{
			pOther = (SoundInstance*)pCur->m_pData;
			pCur = pCur->m_pNext;

			pInstance = si_GetInstance(pOther);
			if(!pInstance)
				continue;

			if(pInstance->IsPlaying() && pInstance->GetVolumePercent() > 20)
			{
				nTimeLeft = si_CalcTimeLeft(pOther);
				if(abs(nTimeLeft - si_GetTimeLeft(pSound)) < 5)
					nTwins++;
			}
		}

		if(nTwins >= 1)
		{
			pSound->m_nRetries++;
			return NULL;
		}

		pInstance = pDirectSoundBuffer->GetFreeInstance();
#line 270
		assert(pInstance);
		if(!pInstance)
			return NULL;

		pInstance->SetAutoFree(FALSE);
	}
	else
	{
		nBufSize = si_CalcStreamBufSize(pSound->m_Stream.m_WaveFormat.nAvgBytesPerSec, pSound->m_Stream.m_nDataSize);
		pInstance = g_DSoundMgr.CreateBuffer(&pSound->m_Stream.m_WaveFormat, nBufSize, pSound->m_Stream.m_dwBufFlags);
#line 285
		assert(pInstance);
		if(!pInstance)
			return NULL;

		pSound->m_Stream.Init(&g_DSoundMgr, &pSound->m_Stream.m_WaveFormat, nBufSize, nBufSize >> 3,
			(CDirectSoundMgrInstBuffer*)pInstance, (DWORD)-1);
	}

	si_GetSoundInfo(pSound)->m_pInstance = pInstance;
	return pInstance;
}


// Time left (ms) from the voice's play position.
DWORD si_CalcTimeLeft(SoundInstance *pSound)
{
	DWORD	nRead;
	float	fBufSize;
	float	fDuration;
	DWORD	nPlayPos;
	DWORD	nPlayed;
	DWORD	nTimeLeft;
	CDirectSoundMgrInstance	*pInstance;
	DWORD	nBufPos;

	pInstance = si_GetInstance(pSound);
	if(!pInstance)
		return 0;

	if(si_GetFlags(pSound) & SOUNDFLAG_STREAM)
	{
		if(pInstance->IsPlaying())
		{
			// bytes read into the ring buffer -> bytes played
			nRead = pSound->m_Stream.m_nCurPos - pSound->m_Stream.m_nDataStart;
			nBufPos = nRead % pInstance->GetBufSize();
			if(nBufPos == 0 && nRead != 0)
				nBufPos = pInstance->GetBufSize();

			pInstance->GetCurrentPosition(&nPlayPos, NULL);
			if(nPlayPos > nBufPos)
				nPlayed = nRead - nBufPos - pInstance->GetBufSize();
			else
				nPlayed = nRead - nBufPos;

			nPlayed += nPlayPos;
			if(nPlayed > pSound->m_Stream.m_nDataSize)
				nPlayed = pSound->m_Stream.m_nDataSize;
		}
		else
		{
			nPlayed = pSound->m_Stream.m_nCurPos - pSound->m_Stream.m_nDataStart;
		}

		fDuration = (float)pSound->m_Stream.m_nDuration;
		nTimeLeft = (DWORD)(fDuration - (((float)nPlayed / pSound->m_Stream.m_nDataSize) * fDuration) + 0.5f);
	}
	else
	{
		if(!pInstance->IsPlaying())
			return 0;

		pInstance->GetCurrentPosition(&nPlayPos, NULL);
		if(!(pSound->m_nFlags & SIFLAG_NEW) && nPlayPos == 0)
		{
			nTimeLeft = 0;
		}
		else
		{
			fDuration = (float)pInstance->GetTime();
			fBufSize = (float)pInstance->GetBufSize();
			nTimeLeft = (DWORD)(fDuration - (((float)nPlayPos / fBufSize) * fDuration) + 0.5f);
		}
	}

	return nTimeLeft;
}


// Advances the play time by a frame; returns FALSE when the sound has ended.
BOOL si_UpdateTime(SoundInstance *pSound, DWORD nFrameTime)
{
	DWORD	nTimeLeft;
	CDirectSoundMgrInstance	*pInstance;
	DWORD	nDuration;

	if(si_IsPaused(pSound))
		return TRUE;

	pInstance = si_GetInstance(pSound);
	if(pInstance)
	{
		if(!(si_GetFlags(pSound) & SOUNDFLAG_STREAM))
		{
			if(!pInstance->IsPlaying())
			{
				si_SetTimeLeft(pSound, 0);
				return FALSE;
			}

			nTimeLeft = si_CalcTimeLeft(pSound);
			si_SetTimeLeft(pSound, nTimeLeft);
			return TRUE;
		}
		else if(pInstance->IsPlaying())
		{
			nTimeLeft = si_CalcTimeLeft(pSound);
			si_SetTimeLeft(pSound, nTimeLeft);
			if(nTimeLeft == 0 && !si_IsLooping(pSound))
				return FALSE;

			return TRUE;
		}
	}

	// no voice: count the time down
	nTimeLeft = si_GetTimeLeft(pSound);
	nDuration = si_GetDuration(pSound);
	if(nTimeLeft > nDuration && nTimeLeft - nDuration < nFrameTime)
	{
		si_SetTimeLeft(pSound, nDuration);
	}
	else if(nTimeLeft <= nFrameTime)
	{
		if(si_IsLooping(pSound))
		{
			if(nDuration + nTimeLeft <= nFrameTime)
				nTimeLeft = nDuration - (nFrameTime - nTimeLeft) % nDuration;
			else
				nTimeLeft = nDuration + nTimeLeft - nFrameTime;

			si_SetTimeLeft(pSound, nTimeLeft);
		}
		else
		{
			si_SetTimeLeft(pSound, 0);
			return FALSE;
		}
	}
	else if(pSound->m_nRetries != 1)
	{
		si_SetTimeLeft(pSound, nTimeLeft - nFrameTime);
	}

	return TRUE;
}


BOOL si_CheckLocal(SoundInstance *pSound, DVector *pvListenerPos)
{
	pSound->m_bInRange = TRUE;
	return TRUE;
}


void si_UpdateLocal(SoundInstance *pSound, SListener *pListener, DWORD nFrameTime)
{
	DWORD	nPos;
	DWORD	nVolume;
	CDirectSoundMgrInstance	*pInstance;

	if(pSound->m_bPaused || !g_pSoundMgr->m_bEnabled)
		return;

	if(si_GetTimeLeft(pSound) > si_GetDuration(pSound))
		return;

	pInstance = si_GetInstance(pSound);
	if(!pInstance)
	{
		if(!(pSound->m_nFlags & SIFLAG_NEW) && !si_IsLooping(pSound) && si_GetTimeLeft(pSound) < nFrameTime)
			return;

		pInstance = si_GetVoice(pSound);
		if(!pInstance)
			return;
	}

	pSound->m_nFlags &= ~SIFLAG_NEW;

	if(!(si_GetFlags(pSound) & SOUNDFLAG_STREAM))
	{
		if(pInstance->GetLoop() != si_IsLooping(pSound))
			pInstance->SetLoop(si_IsLooping(pSound));
	}

	nVolume = (DWORD)(si_GetLocalVolume(pSound) * g_VoiceMgr.GetVolumeScale());
	if(abs(pInstance->GetVolumePercent() - nVolume) > g_pSoundMgr->m_nTolerance)
		pInstance->SetVolumePercent(nVolume);

	if(si_GetFlags(pSound) & SOUNDFLAG_CTRLPAN)
	{
		if((abs(pInstance->GetPanPercent() - si_GetLocalPan(pSound)) >> 1) > g_pSoundMgr->m_nTolerance)
			pInstance->SetPanPercent(si_GetLocalPan(pSound));
	}

	if(si_GetFlags(pSound) & SOUNDFLAG_CTRLFREQ)
	{
		if((abs(pInstance->GetFrequency() - (DWORD)(pInstance->GetFrequency() * si_GetLocalFreqScale(pSound))) * 100.0) / g_fFreqRange
			> g_pSoundMgr->m_nTolerance)
		{
			pInstance->SetFrequencyPercent((long)(si_GetLocalFreqScale(pSound) * 100.0 - 100.0));
			si_SetTimeLeft(pSound, (DWORD)((float)si_GetTimeLeft(pSound) / si_GetLocalFreqScale(pSound)));
		}
	}

	if(!pSound->m_bPlaying && !pInstance->IsPlaying())
	{
		pSound->m_nRetries = 0;
		if(!(si_GetFlags(pSound) & SOUNDFLAG_STREAM))
		{
			if(pInstance->SetCurrentPosition((DWORD)((1.0 - (float)si_GetTimeLeft(pSound) / pInstance->GetTime()) *
				(float)pInstance->GetBufSize())))
			{
				pInstance->Play();
				pSound->m_bPlaying = TRUE;
			}
		}
		else
		{
			nPos = (DWORD)((pSound->m_Stream.m_nDuration - si_GetTimeLeft(pSound)) * pSound->m_Stream.m_WaveFormat.nAvgBytesPerSec / 1000.0);
			nPos = pSound->m_Stream.m_nDataStart + nPos - nPos % pSound->m_Stream.m_WaveFormat.nBlockAlign;
			nPos = DMIN(nPos, pSound->m_Stream.m_nDataSize + pSound->m_Stream.m_nDataStart);
			if(pSound->m_Stream.m_nLastPos != nPos)
			{
				pSound->m_Stream.m_nCurPos = nPos;
				pSound->m_Stream.Start((DWORD)-1);
			}

			pSound->m_Stream.Play();
			pSound->m_bPlaying = TRUE;
		}
	}
	else if(si_GetFlags(pSound) & SOUNDFLAG_STREAM)
	{
		pSound->m_Stream.Update((DWORD)-1);
	}
}


BOOL si_CheckAmbient(SoundInstance *pSound, DVector *pvListenerPos)
{
	DVector	vDiff;

#line 598
	assert(pvListenerPos);

	VEC_SUB(vDiff, *pvListenerPos, *si_GetAmbientPos(pSound));
	pSound->m_fDistSqr = VEC_MAGSQR(vDiff);
	pSound->m_bInRange = (pSound->m_fDistSqr <= si_GetAmbientOuterRadius(pSound) * si_GetAmbientOuterRadius(pSound)) ? TRUE : FALSE;
	return pSound->m_bInRange;
}


void si_UpdateAmbient(SoundInstance *pSound, SListener *pListener, DWORD nFrameTime)
{
	DVector	vDiff;
	float	fOuterSqr;
	DWORD	nPos;
	float	fDistSqr;
	DWORD	nVolume;
	float	fDist;
	float	fVolumeScale;
	CDirectSoundMgrInstance	*pInstance;
	float	fInnerSqr;

	if(pSound->m_bPaused || !g_pSoundMgr->m_bEnabled)
		return;

	if(si_GetTimeLeft(pSound) > si_GetDuration(pSound))
		return;

	pInstance = si_GetInstance(pSound);
	if(!pInstance)
	{
		if(!(pSound->m_nFlags & SIFLAG_NEW) && !si_IsLooping(pSound) && si_GetTimeLeft(pSound) < nFrameTime)
			return;

		pInstance = si_GetVoice(pSound);
		if(!pInstance)
			return;
	}

	pSound->m_nFlags &= ~SIFLAG_NEW;

	if(!(si_GetFlags(pSound) & SOUNDFLAG_STREAM))
	{
		if(pInstance->GetLoop() != si_IsLooping(pSound))
			pInstance->SetLoop(si_IsLooping(pSound));
	}

	VEC_SUB(vDiff, pListener->m_vPos, *si_GetAmbientPos(pSound));
	fDistSqr = VEC_MAGSQR(vDiff);
	fInnerSqr = si_GetAmbientInnerRadius(pSound) * si_GetAmbientInnerRadius(pSound);
	fOuterSqr = si_GetAmbientOuterRadius(pSound) * si_GetAmbientOuterRadius(pSound);
	if(fDistSqr <= fInnerSqr)
	{
		fVolumeScale = 1.0f;
	}
	else if(fDistSqr >= fOuterSqr)
	{
		fVolumeScale = 0.0f;
	}
	else
	{
		fDist = (float)sqrt(fDistSqr);
		fVolumeScale = 1.0f - (fDist - si_GetAmbientInnerRadius(pSound)) /
			(si_GetAmbientOuterRadius(pSound) - si_GetAmbientInnerRadius(pSound));
		fVolumeScale *= g_pSoundMgr->m_fRolloffFactor;
	}

	nVolume = (DWORD)(si_GetAmbientVolume(pSound) * fVolumeScale * g_VoiceMgr.GetVolumeScale());
	nVolume = DMIN(nVolume, 100);
	if(abs(pInstance->GetVolumePercent() - nVolume) > g_pSoundMgr->m_nTolerance)
		pInstance->SetVolumePercent(nVolume);

	if(!pSound->m_bPlaying && !pInstance->IsPlaying())
	{
		pSound->m_nRetries = 0;
		if(!(si_GetFlags(pSound) & SOUNDFLAG_STREAM))
		{
			if(pInstance->SetCurrentPosition((DWORD)((1.0 - (float)si_GetTimeLeft(pSound) / pInstance->GetTime()) *
				(float)pInstance->GetBufSize())))
			{
				pInstance->Play();
				pSound->m_bPlaying = TRUE;
			}
		}
		else
		{
			nPos = (DWORD)((pSound->m_Stream.m_nDuration - si_GetTimeLeft(pSound)) * pSound->m_Stream.m_WaveFormat.nAvgBytesPerSec / 1000.0);
			nPos = pSound->m_Stream.m_nDataStart + nPos - nPos % pSound->m_Stream.m_WaveFormat.nBlockAlign;
			nPos = DMIN(nPos, pSound->m_Stream.m_nDataSize + pSound->m_Stream.m_nDataStart);
			if(pSound->m_Stream.m_nLastPos != nPos)
			{
				pSound->m_Stream.m_nCurPos = nPos;
				pSound->m_Stream.Start((DWORD)-1);
			}

			pSound->m_Stream.Play();
			pSound->m_bPlaying = TRUE;
		}
	}
	else if(si_GetFlags(pSound) & SOUNDFLAG_STREAM)
	{
		pSound->m_Stream.Update((DWORD)-1);
	}
}


BOOL si_Check3D(SoundInstance *pSound, DVector *pvListenerPos)
{
	DVector	vDiff;

#line 731
	assert(pvListenerPos);

	VEC_SUB(vDiff, *pvListenerPos, *si_Get3DPos(pSound));
	pSound->m_fDistSqr = VEC_MAGSQR(vDiff);
	pSound->m_bInRange = (pSound->m_fDistSqr <= si_Get3DOuterRadius(pSound) * si_Get3DOuterRadius(pSound)) ? TRUE : FALSE;
	return pSound->m_bInRange;
}


void si_Update3D(SoundInstance *pSound, SListener *pListener, DWORD nFrameTime)
{
	float	fRear;
	float	fInnerSqr;
	DVector	vDiff;
	float	fDist;
	CDirectSoundMgrInstance	*pInstance;
	float	fOuterSqr;
	float	fTemp;
	float	fListenerVel;
	float	fVolumeScale;
	float	fNewTime;
	long	nFreq;
	float	fConeScale;
	float	fChange;
	long	nPan;
	DWORD	nTolerance;
	DVector	vDir;
	float	fDistSqr;
	float	fAngle;
	float	fSourceVel;
	DWORD	nPos;
	float	fRatio;
	DWORD	nVolume;

	if(pSound->m_bPaused || !g_pSoundMgr->m_bEnabled)
		return;

	if(si_GetTimeLeft(pSound) > si_GetDuration(pSound))
		return;

	pInstance = si_GetInstance(pSound);
	if(!pInstance)
	{
		if(!(pSound->m_nFlags & SIFLAG_NEW) && !si_IsLooping(pSound) && si_GetTimeLeft(pSound) < nFrameTime)
			return;

		pInstance = si_GetVoice(pSound);
		if(!pInstance)
			return;
	}

	pSound->m_nFlags &= ~SIFLAG_NEW;

	if(!(si_GetFlags(pSound) & SOUNDFLAG_STREAM))
	{
		if(pInstance->GetLoop() != si_IsLooping(pSound))
			pInstance->SetLoop(si_IsLooping(pSound));
	}

	// distance attenuation
	VEC_SUB(vDiff, pListener->m_vPos, *si_Get3DPos(pSound));
	VEC_COPY(vDir, vDiff);
	VEC_NORM(vDir);
	fDistSqr = VEC_MAGSQR(vDiff);
	fInnerSqr = si_Get3DInnerRadius(pSound) * si_Get3DInnerRadius(pSound);
	fOuterSqr = si_Get3DOuterRadius(pSound) * si_Get3DOuterRadius(pSound);
	if(fDistSqr <= fInnerSqr)
	{
		fVolumeScale = 1.0f;
	}
	else if(fDistSqr >= fOuterSqr)
	{
		fVolumeScale = 0.0f;
	}
	else
	{
		fDist = (float)sqrt(fDistSqr);
		fVolumeScale = 1.0f - (fDist - si_Get3DInnerRadius(pSound)) /
			(si_Get3DOuterRadius(pSound) - si_Get3DInnerRadius(pSound));
		fVolumeScale *= g_pSoundMgr->m_fRolloffFactor;
	}

	// sound cone: 0 inside the inner cone .. 1 outside the outer cone
	if(si_Get3DInnerConeAngle(pSound) < 360)
	{
		fTemp = VEC_DOT(vDir, *si_Get3DOrientation(pSound));
		fTemp = DCLAMP(fTemp, -1.0f, 1.0f);
		fAngle = (float)acos(fTemp);
		fAngle *= g_fRadToDeg;
		fAngle *= 2.0;
		if(fAngle < si_Get3DInnerConeAngle(pSound))
			fConeScale = 0.0f;
		else if(si_Get3DOuterConeAngle(pSound) <= fAngle)
			fConeScale = 1.0f;
		else
			fConeScale = (fAngle - si_Get3DInnerConeAngle(pSound)) /
				(si_Get3DOuterConeAngle(pSound) - si_Get3DInnerConeAngle(pSound));
	}
	else
	{
		fConeScale = 0.0f;
	}

	// sounds behind the listener are up to 25% quieter
	fRear = VEC_DOT(pListener->m_vForward, vDir);
	if(fRear < 0.0f)
		fRear = 1.0f;
	else
		fRear = 1.0f - 0.25f * fRear;

	if(fConeScale > 0.0f)
		nVolume = (DWORD)(si_Get3DVolume(pSound) * (1.0f - fConeScale)) + (DWORD)(si_Get3DOutsideConeVolume(pSound) * fConeScale);
	else
		nVolume = si_Get3DVolume(pSound);

	nVolume = (DWORD)(nVolume * (fVolumeScale * fRear * g_VoiceMgr.GetVolumeScale()));
	nVolume = DMIN(nVolume, 100);
	if(g_VoiceMgr.GetVolumeScale() > 0.0f)
		nTolerance = (DWORD)(g_pSoundMgr->m_nTolerance * g_VoiceMgr.GetVolumeScale());
	else
		nTolerance = g_pSoundMgr->m_nTolerance;

	if((DWORD)abs(pInstance->GetVolumePercent() - nVolume) > nTolerance)
		pInstance->SetVolumePercent(nVolume);

	// doppler
	if(g_pSoundMgr->m_fDopplerFactor != 0.0)
	{
		fSourceVel = VEC_DOT(vDir, *si_Get3DVelocity(pSound));
		fListenerVel = -VEC_DOT(vDir, pListener->m_vVelocity);
		if(-0.001 < fSourceVel && fSourceVel < 0.001 && -0.001 < fListenerVel && fListenerVel < 0.001)
		{
			if(pInstance->GetFrequency() != pInstance->GetOrigFrequency())
				pInstance->SetFrequency(pInstance->GetOrigFrequency());
		}
		else
		{
			fTemp = g_fSpeedOfSound * g_pSoundMgr->m_fDopplerFactor / g_pSoundMgr->m_fDistanceFactor;
			nFreq = (long)((fTemp + fListenerVel) / (fTemp - fSourceVel) * pInstance->GetOrigFrequency());
			if(nFreq <= 100)
				nFreq = 101;
			if(nFreq >= 100000)
				nFreq = 99999;

			fTemp = (float)pInstance->GetFrequency();
			fRatio = (nFreq - fTemp) / fTemp;
			fChange = (float)fabs(fRatio);
			if(fChange > 2.0)
				fChange = 2.0f;

			if(fChange > 0.001)
			{
				if(fChange * 100.0 > g_pSoundMgr->m_nTolerance)
				{
					pInstance->SetFrequency(nFreq);
					fNewTime = si_GetTimeLeft(pSound) * fRatio + si_GetTimeLeft(pSound);
					fNewTime = DCLAMP(fNewTime, 0.0f, (float)pInstance->GetTime());
					si_SetTimeLeft(pSound, (DWORD)fNewTime);
				}
			}
		}
	}

	// pan
	fVolumeScale = -VEC_DOT(pListener->m_vRight, vDir);
	nPan = (long)(fVolumeScale * 100.0);
	nPan = DCLAMP(nPan, -50, 50);
	if((abs(pInstance->GetPanPercent() - nPan) >> 1) > g_pSoundMgr->m_nTolerance)
		pInstance->SetPanPercent(nPan);

	if(!pSound->m_bPlaying && !pInstance->IsPlaying())
	{
		pSound->m_nRetries = 0;
		if(!(si_GetFlags(pSound) & SOUNDFLAG_STREAM))
		{
			if(pInstance->SetCurrentPosition((DWORD)((1.0 - (float)si_GetTimeLeft(pSound) / pInstance->GetTime()) *
				(float)pInstance->GetBufSize())))
			{
				pInstance->Play();
				pSound->m_bPlaying = TRUE;
			}
		}
		else
		{
			nPos = (DWORD)((pSound->m_Stream.m_nDuration - si_GetTimeLeft(pSound)) * pSound->m_Stream.m_WaveFormat.nAvgBytesPerSec / 1000.0);
			nPos = pSound->m_Stream.m_nDataStart + nPos - nPos % pSound->m_Stream.m_WaveFormat.nBlockAlign;
			nPos = DMIN(nPos, pSound->m_Stream.m_nDataSize + pSound->m_Stream.m_nDataStart);
			if(pSound->m_Stream.m_nLastPos != nPos)
			{
				pSound->m_Stream.m_nCurPos = nPos;
				pSound->m_Stream.Start((DWORD)-1);
			}

			pSound->m_Stream.Play();
			pSound->m_bPlaying = TRUE;
		}
	}
	else if(si_GetFlags(pSound) & SOUNDFLAG_STREAM)
	{
		pSound->m_Stream.Update((DWORD)-1);
	}
}


// Size of a streaming buffer: m_fMinStreamTime seconds of data, at most the whole sound and (release
// build) at least 0x2800 bytes.
DWORD si_CalcStreamBufSize(DWORD nAvgBytesPerSec, DWORD nDataSize)
{
	DWORD	nSize;

	nSize = (DWORD)(nAvgBytesPerSec * g_pSoundMgr->m_fMinStreamTime + 0.5f);
	nSize = DMIN(nSize, nDataSize);
	nSize = DMAX(nSize, 0x2800);
	return nSize;
}
