// ---------------------------------------------------------------------------------------------
// DE\Build\SoftSound\softsound.h -- interface between the LithTech 1.0 engine (Blood II 1.0
// Client.exe, Shogo) and its DirectSound driver softsnd.dll: the function table and settings
// block filled by SoundDLLSetup, and the per-sound blocks the engine passes to the driver.
// PROVENANCE (docs/GOALS.md section 7)
//   recovered : every offset, field width, signedness and every function signature (debug
//               SoftSnd.dll of 1998-10-16, Shogo SMPR alpha patch, /Od; release softsnd.dll of
//               1998-10-30); the parameter names pSoundMgr, pFileStream, pBuff, pSoundLocalInfo,
//               pSoundAmbientInfo, pSound3DInfo, pListener, pSoundInfo, pData, pBufferInfo,
//               pvListenerPos and the member name m_hWnd (assert expressions).
//               The meaning of the settings block +0x50..+0x78 follows the field order and the
//               documented defaults of the SDK's InitSoundInfo (LithTech SDK 24.2a basedefs_de.h:
//               static/dynamic voices, static voice types, voice type priority table, tolerance,
//               distance/rolloff/doppler factors, output format, 8 bit only, minimum stream time)
//               -- the engine copies InitSoundInfo into this block; the driver only reads it.
//   ours      : all type, field and function names except those listed above; the header name;
//               the SOUNDFLAG_ / SOUNDTYPE_ names.
//   class     : DEBUG_BUILD_GUIDED (layouts proven by the reconstructed functions using them)
// Headers: the LithTech 1.0 AppHeaders of the dev pack os_ltdev (1998-05: C struct DVector,
// DLink {m_pNext, m_pPrev, m_pData}) -- the release build's list code needs that DLink layout,
// while the debug build of 1998-10-16 was compiled against the later DLink {m_pPrev, m_pNext};
// DStream from the Blood II AppHeaders dstream.h (os_ltdev has none).
// The engine side of this interface (Blood II 1.0 Client.exe) is not reconstructed here.
// ---------------------------------------------------------------------------------------------
#ifndef __SOFTSOUND_H__
#define __SOFTSOUND_H__

#ifndef __BASETYPES_DE_H__
#include "basetypes_de.h"
#endif

#ifndef __DSTREAM_H__
#include "dstream.h"
#endif


class SoundBuffer;
class CDirectSoundMgrInstance;


// SSoundInfo::m_dwFlags (and the dwFlags of the create function).
#define SOUNDFLAG_STREAM		0x0001	// streamed from the file stream (otherwise one static buffer)
#define SOUNDFLAG_CTRLPAN		0x0004	// local sounds: apply SSoundLocalInfo::m_nPan
#define SOUNDFLAG_CTRLFREQ		0x0008	// local sounds: apply SSoundLocalInfo::m_fFreqScale

// SoundInstance::m_nType (index of the check / update function tables).
#define SOUNDTYPE_LOCAL			0
#define SOUNDTYPE_AMBIENT		1
#define SOUNDTYPE_3D			2


// Common head of the engine's per-sound blocks.                               (size 0x18)
struct SSoundInfo
{
	unsigned char		m_nVoiceType;		// +0x00 index of the voice type priority table
	unsigned char		m_nPriority;		// +0x01 priority within the voice type
	SoundBuffer			*m_pSoundBuffer;	// +0x04 handle returned by the create function
	CDirectSoundMgrInstance	*m_pInstance;	// +0x08 written by the driver: the voice playing it
	unsigned char		m_bLoop;			// +0x0C
	unsigned char		m_bPlaying;			// +0x0D written by the driver
	long				m_nStartTime;		// +0x10 ms already played when started
	unsigned long		m_dwFlags;			// +0x14 SOUNDFLAG_
};

struct SSoundLocalInfo : public SSoundInfo	//                                  (size 0x24)
{
	float				m_fFreqScale;		// +0x18
	unsigned short		m_nVolume;			// +0x1C percent
	long				m_nPan;				// +0x20 percent, -100 (left) .. 100 (right)
};

struct SSoundAmbientInfo : public SSoundInfo	//                              (size 0x30)
{
	float				m_fInnerRadius;		// +0x18
	float				m_fOuterRadius;		// +0x1C
	DVector				m_vPos;				// +0x20
	unsigned short		m_nVolume;			// +0x2C percent
};

struct SSound3DInfo : public SSoundInfo	//                                      (size 0x50)
{
	float				m_fInnerRadius;		// +0x18
	float				m_fOuterRadius;		// +0x1C
	DVector				m_vPos;				// +0x20
	unsigned short		m_nVolume;			// +0x2C percent, inside the cone
	unsigned short		m_nOutsideConeVolume;	// +0x2E percent
	unsigned long		m_nInnerConeAngle;	// +0x30 degrees (360 = no cone)
	unsigned long		m_nOuterConeAngle;	// +0x34 degrees
	DVector				m_vOrientation;		// +0x38
	DVector				m_vVelocity;		// +0x44
};

struct SListener							//                                  (size 0x30)
{
	DVector				m_vPos;				// +0x00
	DVector				m_vVelocity;		// +0x0C
	DVector				m_vForward;			// +0x18
	DVector				m_vRight;			// +0x24
};


// The engine's sound manager block: function table (filled by SoundDLLSetup) and settings.
struct SSoundMgr
{
	short			(*Init)(SSoundMgr *pSoundMgr);										// +0x00
	void			(*Term)();															// +0x04
	unsigned short	(*GetVolume)();														// +0x08
	void			(*SetVolume)(unsigned short nVolume);								// +0x0C
	SoundBuffer*	(*CreateBuffer)(DStream *pFileStream, unsigned long *pBufSize,
						unsigned long nBufType, unsigned long dwFlags);					// +0x10
	void			(*DestroyBuffer)(void *pBuff);										// +0x14
	short			(*PlayLocal)(SSoundLocalInfo *pSoundLocalInfo);						// +0x18
	short			(*PlayAmbient)(SSoundAmbientInfo *pSoundAmbientInfo);				// +0x1C
	short			(*Play3D)(SSound3DInfo *pSound3DInfo);								// +0x20
	void			(*UpdateListener)(SListener *pListener, unsigned long nFrameTime);	// +0x24
	void			(*KillSound)(SSoundInfo *pSoundInfo);								// +0x28
	void			(*KillAllSounds)();													// +0x2C
	void			(*PauseSounds)();													// +0x30
	void			(*ResumeSounds)();													// +0x34
	unsigned long	(*GetNumSounds)();													// +0x38
	unsigned short	(*GetNumPlaying)();													// +0x3C
	short			(*GetDuration)(void *pData, unsigned long *pBufferInfo);			// +0x40

	unsigned long	m_Reserved44;			// +0x44 (not used by the driver)
	unsigned short	m_bInitialized;			// +0x48 set by Init
	short			m_bEnabled;				// +0x4A updates do nothing while 0
	HWND			m_hWnd;					// +0x4C

	// InitSoundInfo (SDK basedefs_de.h) as copied by the engine.
	unsigned short	m_nNumStaticVoices;		// +0x50
	unsigned short	m_nNumDynamicVoices;	// +0x52
	unsigned char	*m_pStaticVoiceTypes;	// +0x54 one voice type per static voice
	unsigned char	m_nNumVoiceTypes;		// +0x58
	unsigned char	*m_pVoiceTypePriorities;// +0x5C one priority per voice type
	unsigned short	m_nTolerance;			// +0x60 percent a control may drift before it is reapplied
	float			m_fDistanceFactor;		// +0x64 metres per game unit (doppler)
	float			m_fRolloffFactor;		// +0x68
	float			m_fDopplerFactor;		// +0x6C 0 = no doppler
	unsigned short	m_nChannels;			// +0x70 primary buffer format
	unsigned short	m_nSampleRate;			// +0x72
	unsigned short	m_nBitsPerSample;		// +0x74
	unsigned char	m_b8BitOnly;			// +0x76
	float			m_fMinStreamTime;		// +0x78 seconds of stream buffer
};


extern SSoundMgr	*g_pSoundMgr;


extern CDirectSoundMgr	g_DSoundMgr;

#endif  // __SOFTSOUND_H__
