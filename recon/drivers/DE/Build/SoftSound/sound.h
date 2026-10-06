// ---------------------------------------------------------------------------------------------
// DE\Build\SoftSound\sound.h -- loaded sounds (SoundBuffer) and playing sounds (SoundInstance):
// layouts, the si_ functions of sound.cpp, inline accessors, and the per-type check / update
// function tables.
//
// PROVENANCE (docs/GOALS.md section 7)
//   recovered : both layouts (SoundBuffer 0x18 bytes from the ObjectBank in softsound.cpp,
//               SoundInstance 0xB0 bytes from the voice manager's StructBank), every accessor
//               (the debug SoftSnd.dll of 1998-10-16 has them as out-of-line cdecl functions at
//               0x53c0..0x5720 and 0x6d50..0x7090), the function tables (indexed by the sound type,
//               release .data 0x15050/0x15060 (softsound.obj), 0x15070/0x15080 (sound.obj),
//               0x15090/0x150a0 (voicemgr.obj): three copies, i.e. static arrays of a header
//               included by three of the four TUs; the debug build has a single copy) and the
//               member name m_pSoundStream (sound.cpp assert 'pSoundBuffer->m_pSoundStream').
//   ours      : all other names, the header name and its split.
//   class     : DEBUG_BUILD_GUIDED
// ---------------------------------------------------------------------------------------------
#ifndef __SOUND_H__
#define __SOUND_H__

#ifndef __SOUNDBUFFER_H__
#include "soundbuffer.h"
#endif

#ifndef __SOFTSOUND_H__
#include "softsound.h"
#endif


class CVoiceSlot;


// A loaded sound (handle given to the engine).                                (size 0x18)
class SoundBuffer
{
public:
	DWORD				m_dwFlags;			// +0x00 SOUNDFLAG_
	DList				m_Instances;		// +0x04 SoundInstance::m_BufferLink
	union
	{
		CDirectSoundMgrInstBuffer	*m_pDirectSoundBuffer;	// +0x14 static sounds
		CSoundStream				*m_pSoundStream;		// +0x14 SOUNDFLAG_STREAM
	};
};


// A sound started by the engine (voice manager list entry).                   (size 0xB0)
struct SoundInstance
{
	DLink				m_Link;				// +0x00 CVoiceMgr::m_SoundList
	DLink				m_BufferLink;		// +0x0C SoundBuffer::m_Instances
	BOOL				m_bPlaying;			// +0x18 the voice has been started
	BOOL				m_bInRange;			// +0x1C result of the last range check
	BOOL				m_bPaused;			// +0x20
	float				m_fDistSqr;			// +0x24 squared distance to the listener
	CSoundStream		m_Stream;			// +0x28 streamed sounds: copy of the buffer's stream
	unsigned char		m_nFlags;			// +0x94 SIFLAG_
	DWORD				m_nRetries;			// +0x98 starts deferred because a twin was playing
	SSoundInfo			*m_pSoundInfo;		// +0x9C
	DWORD				m_nType;			// +0xA0 SOUNDTYPE_
	DWORD				m_nTimeLeft;		// +0xA4 ms
	CVoiceSlot			*m_pSlot;			// +0xA8
	DWORD				m_nPausedTimeLeft;	// +0xAC
};

#define SIFLAG_NEW		1	// not yet updated with a voice


typedef BOOL (*SoundCheckFn)(SoundInstance *pSound, DVector *pvListenerPos);
typedef void (*SoundUpdateFn)(SoundInstance *pSound, SListener *pListener, DWORD nFrameTime);


// sound.cpp
BOOL	si_Init(SoundInstance *pSound, SSoundInfo *pSoundStruct, DWORD nType);
void	si_Term(SoundInstance *pSound);
BOOL	si_Pause(SoundInstance *pSound);
BOOL	si_Resume(SoundInstance *pSound);
void	si_Release(SoundInstance *pSound);
void	si_Stop(SoundInstance *pSound);
DWORD	si_GetDuration(SoundInstance *pSound);
CDirectSoundMgrInstance*	si_GetVoice(SoundInstance *pSound);
DWORD	si_CalcTimeLeft(SoundInstance *pSound);
BOOL	si_UpdateTime(SoundInstance *pSound, DWORD nFrameTime);
BOOL	si_CheckLocal(SoundInstance *pSound, DVector *pvListenerPos);
void	si_UpdateLocal(SoundInstance *pSound, SListener *pListener, DWORD nFrameTime);
BOOL	si_CheckAmbient(SoundInstance *pSound, DVector *pvListenerPos);
void	si_UpdateAmbient(SoundInstance *pSound, SListener *pListener, DWORD nFrameTime);
BOOL	si_Check3D(SoundInstance *pSound, DVector *pvListenerPos);
void	si_Update3D(SoundInstance *pSound, SListener *pListener, DWORD nFrameTime);
DWORD	si_CalcStreamBufSize(DWORD nAvgBytesPerSec, DWORD nDataSize);


static SoundCheckFn		g_SoundCheckFns[] = {si_CheckLocal, si_CheckAmbient, si_Check3D};
static SoundUpdateFn	g_SoundUpdateFns[] = {si_UpdateLocal, si_UpdateAmbient, si_Update3D};


// Accessors.
INLINE_FN SSoundInfo* si_GetSoundInfo(SoundInstance *pSound)		{ return pSound->m_pSoundInfo; }
INLINE_FN DWORD si_GetFlags(SoundInstance *pSound)					{ return si_GetSoundInfo(pSound)->m_dwFlags; }
INLINE_FN BOOL si_IsLooping(SoundInstance *pSound)					{ return pSound->m_pSoundInfo->m_bLoop; }
INLINE_FN BOOL si_IsPaused(SoundInstance *pSound)					{ return pSound->m_bPaused; }
INLINE_FN SoundBuffer* si_GetSoundBuffer(SoundInstance *pSound)		{ return pSound->m_pSoundInfo->m_pSoundBuffer; }
INLINE_FN CDirectSoundMgrInstBuffer* si_GetDirectSoundBuffer(SoundInstance *pSound)	{ return si_GetSoundBuffer(pSound)->m_pDirectSoundBuffer; }
INLINE_FN CDirectSoundMgrInstance* si_GetInstance(SoundInstance *pSound)	{ return pSound->m_pSoundInfo->m_pInstance; }
INLINE_FN BOOL si_IsPlaying(SoundInstance *pSound)					{ return pSound->m_bPlaying; }
INLINE_FN DWORD si_GetTimeLeft(SoundInstance *pSound)				{ return pSound->m_nTimeLeft; }
INLINE_FN void si_SetTimeLeft(SoundInstance *pSound, DWORD nTimeLeft)	{ pSound->m_nTimeLeft = nTimeLeft; }

INLINE_FN SSoundLocalInfo* si_GetLocalInfo(SoundInstance *pSound)	{ return (SSoundLocalInfo*)si_GetSoundInfo(pSound); }
INLINE_FN float si_GetLocalFreqScale(SoundInstance *pSound)			{ return si_GetLocalInfo(pSound)->m_fFreqScale; }
INLINE_FN unsigned short si_GetLocalVolume(SoundInstance *pSound)	{ return si_GetLocalInfo(pSound)->m_nVolume; }
INLINE_FN long si_GetLocalPan(SoundInstance *pSound)				{ return si_GetLocalInfo(pSound)->m_nPan; }

INLINE_FN SSoundAmbientInfo* si_GetAmbientInfo(SoundInstance *pSound)	{ return (SSoundAmbientInfo*)si_GetSoundInfo(pSound); }
INLINE_FN unsigned short si_GetAmbientVolume(SoundInstance *pSound)	{ return si_GetAmbientInfo(pSound)->m_nVolume; }
INLINE_FN float si_GetAmbientInnerRadius(SoundInstance *pSound)		{ return si_GetAmbientInfo(pSound)->m_fInnerRadius; }
INLINE_FN float si_GetAmbientOuterRadius(SoundInstance *pSound)		{ return si_GetAmbientInfo(pSound)->m_fOuterRadius; }
INLINE_FN DVector* si_GetAmbientPos(SoundInstance *pSound)			{ return &si_GetAmbientInfo(pSound)->m_vPos; }

INLINE_FN SSound3DInfo* si_Get3DInfo(SoundInstance *pSound)			{ return (SSound3DInfo*)si_GetSoundInfo(pSound); }
INLINE_FN float si_Get3DInnerRadius(SoundInstance *pSound)			{ return si_Get3DInfo(pSound)->m_fInnerRadius; }
INLINE_FN float si_Get3DOuterRadius(SoundInstance *pSound)			{ return si_Get3DInfo(pSound)->m_fOuterRadius; }
INLINE_FN DVector* si_Get3DPos(SoundInstance *pSound)				{ return &si_Get3DInfo(pSound)->m_vPos; }
INLINE_FN unsigned short si_Get3DVolume(SoundInstance *pSound)		{ return si_Get3DInfo(pSound)->m_nVolume; }
INLINE_FN unsigned short si_Get3DOutsideConeVolume(SoundInstance *pSound)	{ return si_Get3DInfo(pSound)->m_nOutsideConeVolume; }
INLINE_FN DVector* si_Get3DVelocity(SoundInstance *pSound)			{ return &si_Get3DInfo(pSound)->m_vVelocity; }
INLINE_FN DWORD si_Get3DInnerConeAngle(SoundInstance *pSound)		{ return si_Get3DInfo(pSound)->m_nInnerConeAngle; }
INLINE_FN DWORD si_Get3DOuterConeAngle(SoundInstance *pSound)		{ return si_Get3DInfo(pSound)->m_nOuterConeAngle; }
INLINE_FN DVector* si_Get3DOrientation(SoundInstance *pSound)		{ return &si_Get3DInfo(pSound)->m_vOrientation; }

// voice manager side
INLINE_FN BOOL si_Check(SoundInstance *pSound, DVector *pvListenerPos)
{
	return g_SoundCheckFns[pSound->m_nType](pSound, pvListenerPos);
}
INLINE_FN void si_Update(SoundInstance *pSound, SListener *pListener, DWORD nFrameTime)
{
	g_SoundUpdateFns[pSound->m_nType](pSound, pListener, nFrameTime);
}
INLINE_FN unsigned char si_GetVoiceType(SoundInstance *pSound)		{ return pSound->m_pSoundInfo->m_nVoiceType; }
INLINE_FN unsigned char si_GetPriority(SoundInstance *pSound)		{ return pSound->m_pSoundInfo->m_nPriority; }
INLINE_FN CVoiceSlot* si_GetSlot(SoundInstance *pSound)				{ return pSound->m_pSlot; }
INLINE_FN void si_SetSlot(SoundInstance *pSound, CVoiceSlot *pSlot)	{ pSound->m_pSlot = pSlot; }
INLINE_FN BOOL si_IsInRange(SoundInstance *pSound)					{ return pSound->m_bInRange; }
INLINE_FN float si_GetDistSqr(SoundInstance *pSound)				{ return pSound->m_fDistSqr; }
INLINE_FN long si_GetStartTime(SoundInstance *pSound)				{ return pSound->m_pSoundInfo->m_nStartTime; }


#endif  // __SOUND_H__
