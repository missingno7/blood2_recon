// ---------------------------------------------------------------------------------------------
// DSndMgr\dsndmgr.h -- Monolith "DirectSoundMgr" library (C:\proj\DSndMgr, LithTech 1.0 era),
// linked into softsnd.dll (Blood II 1.0/2.0/2.1, identical binary 1998-10-30).
//
// PROVENANCE (docs/GOALS.md section 7)
//   recovered : library directory and file names (C:\proj\DSndMgr\DSNDMGR.CPP in the release
//               build's error reports; D:\proj\DSndMgr\{DSNDMGR.CPP,DSMStrm.cpp,DSMStrmThread.cpp,
//               dsnderr.cpp} __FILE__ strings of the debug SoftSnd.dll, Shogo SMPR alpha patch,
//               1998-10-16); the class name CDirectSoundMgrStreamThread and the message box title
//               "DirectSoundMgr" (strings); member names that occur in assert expressions of the
//               debug build (m_pDsb, m_pSndMgr, m_pDirSnd, m_pPrimaryDsb, m_pParentBuf, m_pInst,
//               m_nTime, m_bInitialized, m_pSndBuf, GetBuf(), IsInitialized()); every member offset,
//               virtual table, inline accessor and statement order (debug build: /Od, unoptimised;
//               release build: softsnd.dll).
//   ours      : all other class / member / method names, this header's layout as text, comments.
//               The header name dsndmgr.h is a hypothesis (the library's own header is not named
//               by any string).
//   class     : DEBUG_BUILD_GUIDED (layouts and inline functions proven by strict verification of
//               the functions that use them, scripts/build_drivers.py).
// Third-party: DirectSound (DSOUND.DLL) interfaces are used through the DirectX SDK headers.
// ---------------------------------------------------------------------------------------------
#ifndef __DSNDMGR_H__
#define __DSNDMGR_H__

#include <stdio.h>
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>

#ifndef __BASELIST_H__
#include "baselist.h"
#endif


class CDirectSoundMgr;
class CDirectSoundMgrBuffer;
class CDirectSoundMgrInstance;
class CDirectSoundMgrInstBuffer;


// Error report (dsnderr.cpp): file, line, HRESULT.
void DSoundMgrError(char *pFile, int nLine, HRESULT hr);
void DSoundMgrSetErrorOutput(BOOL bDebugOutput, BOOL bMessageBox, BOOL bBeep, BOOL bBreak);

// Percent (0..100) <-> DirectSound hundredths of a decibel (-10000..0).
long PercentToDB(long nPercent);
long DBToPercent(long nDBParam);


typedef BOOL (*DSMRestoreFn)(CDirectSoundMgrBuffer *pBuf, void *pUser);
typedef BOOL (*DSMRestoreAllFn)();


// A DirectSound secondary buffer.                                              (size 0x44)
class CDirectSoundMgrBuffer : public CBaseListItem
{
public:
					CDirectSoundMgrBuffer(LPDIRECTSOUNDBUFFER pDsb, CDirectSoundMgr *pSndMgr);
	virtual			~CDirectSoundMgrBuffer();

	BOOL			RestoreBuffer();
	BOOL			Restore();
	BOOL			Stop();
	BOOL			IsPlaying();
	BOOL			IsLost();
	BOOL			IsHardware();
	void			SetLoop(BOOL bLoop);
	BOOL			GetLoop();
	BOOL			SetVolume(long nVolume);
	BOOL			SetVolumePercent(long nVolume);
	long			GetVolume();
	long			GetVolumePercent();
	BOOL			FadeVolume(long nVolume, DWORD nTime, BOOL bStopWhenDone);
	BOOL			SetPan(long nPan);
	BOOL			SetPanPercent(long nPan);
	long			GetPan();
	long			GetPanPercent();
	BOOL			SetFrequency(DWORD nFrequency);
	DWORD			GetFrequency();
	DWORD			GetOrigFrequency();
	BOOL			SetFrequencyPercent(long nPercent);
	void			UpdateTime();
	BOOL			Unlock(void *pData1, DWORD nData1Size, void *pData2, DWORD nData2Size);
	BOOL			GetCurrentPosition(DWORD *pPlay, DWORD *pWrite);
	BOOL			SetCurrentPosition(DWORD nPos);
	BOOL			GetFormat(LPWAVEFORMATEX pFmt, DWORD nSize, DWORD *pWritten);

	void			SetRestoreFn(DSMRestoreFn pFn)		{ m_pRestoreFn = pFn; }
	DSMRestoreFn	GetRestoreFn()						{ return m_pRestoreFn; }
	void			SetRestoreData(void *pData)			{ m_pRestoreData = pData; }
	void			*GetRestoreData()					{ return m_pRestoreData; }
	void			SetBytesPerSec(DWORD n)				{ m_nBytesPerSec = n; }
	DWORD			GetBytesPerSec()					{ return m_nBytesPerSec; }
	void			SetOrigBytesPerSec(DWORD n)			{ m_nOrigBytesPerSec = n; }
	DWORD			GetOrigBytesPerSec()				{ return m_nOrigBytesPerSec; }
	void			SetBufSize(DWORD n)					{ m_nBufSize = n; }
	DWORD			GetBufSize()						{ return m_nBufSize; }
	DWORD			GetTime()							{ return m_nTime; }

public:
	// CBaseListItem base at +0x04: link in CDirectSoundMgr::m_BufferList
	LPDIRECTSOUNDBUFFER	m_pDsb;				// +0x0C
	CDirectSoundMgr		*m_pSndMgr;			// +0x10
	DWORD				m_dwPlayFlags;		// +0x14 (DSBPLAY_LOOPING)
	DWORD				m_nOrigFrequency;	// +0x18
	long				m_nPan;				// +0x1C
	long				m_nVolume;			// +0x20
	DWORD				m_nFrequency;		// +0x24
	DWORD				m_nTime;			// +0x28 play time of the whole buffer, ms
	DWORD				m_nBufSize;			// +0x2C
	DSMRestoreFn		m_pRestoreFn;		// +0x30
	void				*m_pRestoreData;	// +0x34
	DWORD				m_nOrigBytesPerSec;	// +0x38
	DWORD				m_nBytesPerSec;		// +0x3C
	DWORD				m_dwCaps;			// +0x40 DSBCAPS.dwFlags
};


// List node of an instance in its parent buffer's instance list.               (size 0x0C)
class CDirectSoundMgrInstItem : public CBaseListItem
{
public:
	CDirectSoundMgrInstItem	*GetNext()	{ return (CDirectSoundMgrInstItem*)Next(); }

	CDirectSoundMgrInstance	*m_pInst;		// +0x08
};


class CDirectSoundMgrInstList : public CBaseList
{
public:
	void			Insert(CDirectSoundMgrInstance *pInst);
	void			InsertLast(CDirectSoundMgrInstance *pInst);
	void			Delete(CDirectSoundMgrInstance *pInst);
	CDirectSoundMgrInstItem	*GetFirst()	{ return (CDirectSoundMgrInstItem*)CBaseList::GetFirst(); }
};


// One playing copy of a buffer (DuplicateSoundBuffer).                         (size 0x58)
class CDirectSoundMgrInstance : public CDirectSoundMgrBuffer
{
public:
					CDirectSoundMgrInstance(LPDIRECTSOUNDBUFFER pDsb, CDirectSoundMgr *pSndMgr,
						CDirectSoundMgrInstBuffer *pParentBuf);
					CDirectSoundMgrInstance(LPDIRECTSOUNDBUFFER pDsb, CDirectSoundMgr *pSndMgr);
	virtual			~CDirectSoundMgrInstance();

	BOOL			Play();
	BOOL			Play(long nVolume, long nPan, long nFrequency, BOOL bLoop);
	BOOL			Lock(DWORD nWritePos, DWORD nWriteBytes, void **ppData1, DWORD *pData1Size,
						void **ppData2, DWORD *pData2Size, DWORD dwFlags);

	CDirectSoundMgrInstItem	*GetItem()	{ return &m_Item; }
	void			SetAutoFree(BOOL bAutoFree)	{ m_bAutoFree = bAutoFree; }
	BOOL			IsFree()			{ return m_bAutoFree && !IsPlaying(); }

public:
	CDirectSoundMgrInstItem		m_Item;			// +0x44 (m_Item.m_pInst at +0x4C)
	BOOL						m_bAutoFree;	// +0x50
	CDirectSoundMgrInstBuffer	*m_pParentBuf;	// +0x54
};


inline void CDirectSoundMgrInstList::Insert(CDirectSoundMgrInstance *pInst)
{
	CBaseList::Insert(pInst->GetItem());
}

inline void CDirectSoundMgrInstList::InsertLast(CDirectSoundMgrInstance *pInst)
{
	CBaseList::InsertLast(pInst->GetItem());
}

inline void CDirectSoundMgrInstList::Delete(CDirectSoundMgrInstance *pInst)
{
	CBaseList::Delete(pInst->GetItem());
}


// A loaded sound: the original buffer (itself the first instance) and its duplicates.  (0x60)
class CDirectSoundMgrInstBuffer : public CDirectSoundMgrInstance
{
public:
					CDirectSoundMgrInstBuffer(LPDIRECTSOUNDBUFFER pDsb, CDirectSoundMgr *pSndMgr);
	virtual			~CDirectSoundMgrInstBuffer();

	CDirectSoundMgrInstance	*CreateInstance(BOOL bAutoFree);
	void			DestroyInstance(CDirectSoundMgrInstance *pInstBuf);
	CDirectSoundMgrInstance	*GetFreeInstance();
	BOOL			FillFromFile(FILE *pFile, DWORD nSize, long nOffset);
	BOOL			FillFromMemory(void *pData, DWORD nSize, BOOL bConvert16To8);
	BOOL			PlayInstance();
	BOOL			PlayInstance(long nVolume, long nPan, long nFrequency, BOOL bLoop);
	void			StopAll();
	CDirectSoundMgrInstBuffer	*GetNext()	{ return (CDirectSoundMgrInstBuffer*)Next(); }

	void			Convert16To8(BYTE *pDest, short *pSrc, DWORD nCount)
	{
		BYTE	*pCur, *pEnd;
		short	*pIn;

		pCur = pDest;
		pEnd = pCur + nCount;
		pIn = pSrc;
		while(pCur < pEnd)
		{
			*pCur = (BYTE)((unsigned long)(*pIn + 0x8000) >> 8);
			pIn++;
			pCur++;
		}
	}

public:
	CDirectSoundMgrInstList		m_InstList;		// +0x58
};


// Timed effect on a buffer (volume fade).                                      (size 0x18)
class CDirectSoundMgrEffect : public CBaseListItem
{
public:
					CDirectSoundMgrEffect(DWORD nType, CDirectSoundMgrBuffer *pBuf, BOOL bStopWhenDone)
					{
						m_nType = nType;
						m_pBuf = pBuf;
						m_bStopWhenDone = bStopWhenDone;
					}
					~CDirectSoundMgrEffect() {}

	virtual BOOL	Update(DWORD nCurTime)=0;
	virtual BOOL	Finish()=0;

	DWORD					GetType()			{ return m_nType; }
	CDirectSoundMgrBuffer	*GetBuf()			{ return m_pBuf; }
	BOOL					GetStopWhenDone()	{ return m_bStopWhenDone; }
	CDirectSoundMgrEffect	*GetNext()			{ return (CDirectSoundMgrEffect*)Next(); }

public:
	// CBaseListItem base at +0x04: link in CDirectSoundMgr::m_EffectList
	DWORD					m_nType;			// +0x0C
	CDirectSoundMgrBuffer	*m_pBuf;			// +0x10
	BOOL					m_bStopWhenDone;	// +0x14
};

#define DSMEFFECT_VOLUMEFADE	1
#define DSMEFFECT_ALL			0xFFFF


class CDirectSoundMgrVolumeFade : public CDirectSoundMgrEffect
{
public:
					CDirectSoundMgrVolumeFade(long nVolume, long nStartVolume, DWORD nTime,
						CDirectSoundMgrBuffer *pBuf, BOOL bStopWhenDone, DWORD nStartTime);

	virtual BOOL	Update(DWORD nCurTime);
	virtual BOOL	Finish();

public:
	long			m_nVolume;			// +0x18
	long			m_nStartVolume;		// +0x1C
	DWORD			m_nTime;			// +0x20
	DWORD			m_nStartTime;		// +0x24
};


class CDirectSoundMgrEffectList : public CBaseList
{
public:
	CDirectSoundMgrEffect	*GetFirst()		{ return (CDirectSoundMgrEffect*)CBaseList::GetFirst(); }
	void			RemoveEffects(CDirectSoundMgrBuffer *pBuf, DWORD nType);
};


class CDirectSoundMgrBufferList : public CBaseList
{
public:
	CDirectSoundMgrInstBuffer	*GetFirst()	{ return (CDirectSoundMgrInstBuffer*)CBaseList::GetFirst(); }
};


// The DirectSound object, primary buffer and every secondary buffer.          (size 0x94)
class CDirectSoundMgr
{
public:
					CDirectSoundMgr();
	virtual			~CDirectSoundMgr();

	BOOL			Init(HWND hWnd, DWORD dwCoopLevel, DWORD dwPrimaryFlags);
	BOOL			RestoreAll();
	BOOL			SetCooperativeLevel(HWND hWnd, DWORD dwCoopLevel);
	BOOL			Compact();
	void			Term();
	CDirectSoundMgrInstBuffer	*CreateBuffer(LPWAVEFORMATEX pFmt, DWORD dwBufSize, DWORD dwFlags);
	CDirectSoundMgrInstBuffer	*CreateBufferFromFile(char *FileName, DWORD dwFlags, DWORD dwOptions);
	CDirectSoundMgrInstBuffer	*CreateBufferFromWav(void *pWavData, DWORD dwFlags, DWORD dwOptions);
	CDirectSoundMgrInstBuffer	*CreateBufferFromResource(HINSTANCE hInst, char *pName, DWORD dwFlags);
	BOOL			ReloadBuffer(CDirectSoundMgrInstBuffer *pBuf, LPWAVEFORMATEX pFmt, DWORD dwBufSize);
	BOOL			ReloadBufferFromFile(CDirectSoundMgrInstBuffer *pBuf, char *FileName, DWORD dwOptions);
	BOOL			ReloadBufferFromWav(CDirectSoundMgrInstBuffer *pBuf, void *pWavData, DWORD dwOptions);
	BOOL			ReloadBufferFromResource(CDirectSoundMgrInstBuffer *pBuf, HINSTANCE hInst, char *pName);
	void			DestroyBuffer(CDirectSoundMgrInstBuffer *pBuf);
	void			StopAll();
	BOOL			UpdateEffects(DWORD nCurTime);
	BOOL			ClearEffects();
	BOOL			IsEffectActive();
	BOOL			SetPrimaryFormat(LPWAVEFORMATEX pFmt);
	BOOL			PlayPrimary();
	BOOL			CreatePrimary();
	LPDIRECTSOUNDBUFFER	GetPrimaryBuffer();

	BOOL			IsInitialized()					{ return m_bInitialized; }
	void			SetRestoreAllFn(DSMRestoreAllFn pFn)	{ m_pRestoreAllFn = pFn; }
	void			SetForce8Bit(BOOL b)			{ m_bForce8Bit = b; }
	LPDIRECTSOUND	GetDirectSound()				{ return m_pDirSnd; }

public:
	CDirectSoundMgrBufferList	m_BufferList;		// +0x04
	CDirectSoundMgrEffectList	m_EffectList;		// +0x0C
	LPDIRECTSOUND		m_pDirSnd;			// +0x14
	DSCAPS				m_Caps;				// +0x18
	BOOL				m_bInitialized;		// +0x78
	DWORD				m_nLastEffectTime;	// +0x7C
	DSMRestoreAllFn		m_pRestoreAllFn;	// +0x80
	LPDIRECTSOUNDBUFFER	m_pPrimaryDsb;		// +0x84
	DWORD				m_dwCoopLevel;		// +0x88
	DWORD				m_dwPrimaryFlags;	// +0x8C
	BOOL				m_bForce8Bit;		// +0x90
};


// Parses a RIFF WAVE image in memory: format chunk, data chunk and its size.
BOOL ParseWave(void *pChunk, WAVEFORMATEX **ppFmt, BYTE **ppData, DWORD *pSize);


#endif  // __DSNDMGR_H__
