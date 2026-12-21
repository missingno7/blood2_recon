// ---------------------------------------------------------------------------------------------
// DSndMgr\DSMStrm.h -- streaming DirectSound buffer (ring buffer refilled from a data source).
// PROVENANCE: classes and members recovered from the debug SoftSnd.dll (D:\proj\DSndMgr\
// DSMStrm.cpp, DSMStrmThread.cpp; assert texts give m_pSndMgr, m_pSndBuf, m_bInitialized,
// IsInitialized(), nStart, nAmount, m_nBufSize, nBufSize, nMinReadSize, pFmt) and the release
// softsnd.dll; class name CDirectSoundMgrStreamThread from its dprintf strings; the header name and
// every other name are ours (DEBUG_BUILD_GUIDED).
// ---------------------------------------------------------------------------------------------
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
	CDirectSoundMgr				*m_pSndMgr;			// +0x04
	CDirectSoundMgrInstBuffer	*m_pSndBuf;			// +0x08
	DWORD						m_nWritePos;		// +0x0C
	DWORD						m_nBufSize;			// +0x10
	DWORD						m_nMinReadSize;		// +0x14
	BOOL						m_bInitialized;		// +0x18
	BOOL						m_bPlaying;			// +0x1C
	DWORD						m_nSilence;			// +0x20 bytes of silence written since the source ended
	BYTE						m_nSilenceByte;		// +0x24 0 (16 bit) or 0x80 (8 bit)
	DWORD						m_nLastUpdate;		// +0x28
};


class CDirectSoundMgrStreamThread;

class CDirectSoundMgrStreamItem : public CBaseListItem
{
public:
	CDirectSoundMgrStreamItem	*GetNext()	{ return (CDirectSoundMgrStreamItem*)Next(); }

	CDirectSoundMgrStreamThread	*m_pStream;		// +0x08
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
	CDirectSoundMgrStreamItem	m_Link;				// +0x2C (m_Link.m_pStream at +0x34)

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
