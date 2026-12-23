// Engine interface for the SoftSnd driver's function table and sound records.
// Original file name unknown. Debug assertions name some arguments and m_hWnd.
// Settings follow InitSoundInfo in SDK 24.2a. Sound and flag names are OURS.
// Uses the May 1998 dev pack DLink layout, with next before prev, for the retail build.
// DStream comes from the released Blood II headers.
// Reconstructed source, not original Monolith source.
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
	unsigned char		m_bLoop;
	unsigned char		m_bPlaying;			// +0x0D written by the driver
	long				m_nStartTime;		// +0x10 ms already played when started
	unsigned long		m_dwFlags;			// +0x14 SOUNDFLAG_
};

struct SSoundLocalInfo : public SSoundInfo	//                                  (size 0x24)
{
	float				m_fFreqScale;
	unsigned short		m_nVolume;			// +0x1C percent
	long				m_nPan;				// +0x20 percent, -100 (left) .. 100 (right)
};

struct SSoundAmbientInfo : public SSoundInfo	//                              (size 0x30)
{
	float				m_fInnerRadius;
	float				m_fOuterRadius;
	DVector				m_vPos;
	unsigned short		m_nVolume;			// +0x2C percent
};

struct SSound3DInfo : public SSoundInfo	//                                      (size 0x50)
{
	float				m_fInnerRadius;
	float				m_fOuterRadius;
	DVector				m_vPos;
	unsigned short		m_nVolume;			// +0x2C percent, inside the cone
	unsigned short		m_nOutsideConeVolume;	// +0x2E percent
	unsigned long		m_nInnerConeAngle;	// +0x30 degrees (360 = no cone)
	unsigned long		m_nOuterConeAngle;	// +0x34 degrees
	DVector				m_vOrientation;
	DVector				m_vVelocity;
};

struct SListener							//                                  (size 0x30)
{
	DVector				m_vPos;
	DVector				m_vVelocity;
	DVector				m_vForward;
	DVector				m_vRight;
};


// The engine's sound manager block: function table (filled by SoundDLLSetup) and settings.
struct SSoundMgr
{
	short			(*Init)(SSoundMgr *pSoundMgr);
	void			(*Term)();
	unsigned short	(*GetVolume)();
	void			(*SetVolume)(unsigned short nVolume);
	SoundBuffer*	(*CreateBuffer)(DStream *pFileStream, unsigned long *pBufSize,
						unsigned long nBufType, unsigned long dwFlags);
	void			(*DestroyBuffer)(void *pBuff);
	short			(*PlayLocal)(SSoundLocalInfo *pSoundLocalInfo);
	short			(*PlayAmbient)(SSoundAmbientInfo *pSoundAmbientInfo);
	short			(*Play3D)(SSound3DInfo *pSound3DInfo);
	void			(*UpdateListener)(SListener *pListener, unsigned long nFrameTime);
	void			(*KillSound)(SSoundInfo *pSoundInfo);
	void			(*KillAllSounds)();
	void			(*PauseSounds)();
	void			(*ResumeSounds)();
	unsigned long	(*GetNumSounds)();
	unsigned short	(*GetNumPlaying)();
	short			(*GetDuration)(void *pData, unsigned long *pBufferInfo);

	unsigned long	m_Reserved44;			// +0x44 (not used by the driver)
	unsigned short	m_bInitialized;			// +0x48 set by Init
	short			m_bEnabled;				// +0x4A updates do nothing while 0
	HWND			m_hWnd;

	// InitSoundInfo (SDK basedefs_de.h) as copied by the engine.
	unsigned short	m_nNumStaticVoices;
	unsigned short	m_nNumDynamicVoices;
	unsigned char	*m_pStaticVoiceTypes;	// +0x54 one voice type per static voice
	unsigned char	m_nNumVoiceTypes;
	unsigned char	*m_pVoiceTypePriorities;// +0x5C one priority per voice type
	unsigned short	m_nTolerance;			// +0x60 percent a control may drift before it is reapplied
	float			m_fDistanceFactor;		// Metres per game unit for Doppler scaling.
	float			m_fRolloffFactor;
	float			m_fDopplerFactor;		// +0x6C 0 = no doppler
	unsigned short	m_nChannels;			// +0x70 primary buffer format
	unsigned short	m_nSampleRate;
	unsigned short	m_nBitsPerSample;
	unsigned char	m_b8BitOnly;
	float			m_fMinStreamTime;		// +0x78 seconds of stream buffer
};


extern SSoundMgr	*g_pSoundMgr;


extern CDirectSoundMgr	g_DSoundMgr;

#endif  // __SOFTSOUND_H__
