// DirectSound streaming ring buffers and the shared worker thread.
// Original file name unknown. Debug SoftSnd.dll names members in its assertions.
// Debug log strings name CDirectSoundMgrStreamThread. Other names are OURS.
// Reconstructed source, not original Monolith source.
#ifndef __DSMSTRM_H__
#define __DSMSTRM_H__

#ifndef __DSNDMGR_H__
#include "dsndmgr.h"
#endif


class CDirectSoundMgrStream
{
public:
					CDirectSoundMgrStream();
					~CDirectSoundMgrStream();

	BOOL			Init(CDirectSoundMgr *pSndMgr, LPWAVEFORMATEX pFmt, DWORD nBufSize, DWORD nMinReadSize,
						CDirectSoundMgrInstBuffer *pSndBuf, DWORD nStartTime);
	void			Term(BOOL bDestroyBuffer);

	// The data source: fills up to nSize1 + nSize2 bytes, returns the counts written.
	virtual BOOL	ReadData(void *pData1, DWORD nSize1, DWORD *pRead1, void *pData2, DWORD nSize2, DWORD *pRead2)=0;
	virtual BOOL	Open();
	virtual void	Close();

	BOOL			Update(DWORD nCurTime);
	BOOL			Play();
	BOOL			Stop();
	BOOL			FillBuffer(DWORD nStart, DWORD nAmount);
	BOOL			Start(DWORD nStartTime);

	BOOL			IsInitialized()		{ return m_bInitialized; }
	BOOL			IsPlaying()			{ return m_bPlaying; }
	CDirectSoundMgrInstBuffer	*GetBuf()	{ return m_pSndBuf; }

public:
	CDirectSoundMgr				*m_pSndMgr;
	CDirectSoundMgrInstBuffer	*m_pSndBuf;
	DWORD						m_nWritePos;
	DWORD						m_nBufSize;
	DWORD						m_nMinReadSize;
	BOOL						m_bInitialized;
	BOOL						m_bPlaying;
	DWORD						m_nSilence;			// Bytes of silence written since the source ended.
	BYTE						m_nSilenceByte;		// Silence byte: 0 for 16-bit, 0x80 for 8-bit.
	DWORD						m_nLastUpdate;
};


class CDirectSoundMgrStreamThread;

class CDirectSoundMgrStreamItem : public CBaseListItem
{
public:
	CDirectSoundMgrStreamItem	*GetNext()	{ return (CDirectSoundMgrStreamItem*)Next(); }

	CDirectSoundMgrStreamThread	*m_pStream;
};

class CDirectSoundMgrStreamList : public CBaseList
{
public:
	CDirectSoundMgrStreamItem	*GetFirst()	{ return (CDirectSoundMgrStreamItem*)CBaseList::GetFirst(); }
};


// A stream updated by one shared worker thread.                                (size 0x38)
class CDirectSoundMgrStreamThread : public CDirectSoundMgrStream
{
public:
	static BOOL		InitThreading(DWORD nSleepTime, DWORD nStackSize, DWORD nWaitCount, int nPriority);
	static void		TermThreading();
	static void		Lock()		{ EnterCriticalSection(&m_CS); }
	static void		Unlock()	{ LeaveCriticalSection(&m_CS); }

	BOOL			Init(CDirectSoundMgr *pSndMgr, LPWAVEFORMATEX pFmt, DWORD nBufSize, DWORD nMinReadSize,
						CDirectSoundMgrInstBuffer *pSndBuf, DWORD nStartTime);
	void			Term(BOOL bDestroyBuffer);

public:
	CDirectSoundMgrStreamItem	m_Link;

	static CDirectSoundMgrStreamList	m_StreamList;
	static DWORD				m_dwThreadId;
	static HANDLE				m_hThread;
	static CRITICAL_SECTION		m_CS;
	static BOOL					m_bQuit;
	static DWORD				m_nWaitCount;
	static DWORD				m_nSleepTime;
	static BOOL					m_bThreadInit;
};


#endif  // __DSMSTRM_H__
