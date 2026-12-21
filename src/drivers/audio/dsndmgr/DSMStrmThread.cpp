// ---------------------------------------------------------------------------------------------
// DSndMgr\DSMStrmThread.cpp -- one worker thread updates every streaming buffer.
//
// PROVENANCE
//   original path : D:\proj\DSndMgr\DSMStrmThread.cpp (debug SoftSnd.dll __FILE__)
//   recovered     : functions, statement order, asserts (lines 97/98), the dprintf messages (strings
//                   of both builds), the shared static state, from the debug build; proven by the
//                   release softsnd.dll (scripts/build_drivers.py).
//   ours          : names (except CDirectSoundMgrStreamThread, InitThreading, TermThreading, Init,
//                   Term from the dprintf strings), comments.
//   class         : DEBUG_BUILD_GUIDED
//   original bug  : Init leaves the (not entered) critical section when the stream fails to
//                   initialise (kept).
// ---------------------------------------------------------------------------------------------
#include <assert.h>
#include "dsmstrm.h"
#include "dprintf.h"


CDirectSoundMgrStreamList	CDirectSoundMgrStreamThread::m_StreamList;
DWORD						CDirectSoundMgrStreamThread::m_dwThreadId;
HANDLE						CDirectSoundMgrStreamThread::m_hThread;
CRITICAL_SECTION			CDirectSoundMgrStreamThread::m_CS;
BOOL						CDirectSoundMgrStreamThread::m_bQuit;
DWORD						CDirectSoundMgrStreamThread::m_nWaitCount;
DWORD						CDirectSoundMgrStreamThread::m_nSleepTime;
BOOL						CDirectSoundMgrStreamThread::m_bThreadInit;


static DWORD WINAPI StreamThreadProc(LPVOID pParam);


BOOL CDirectSoundMgrStreamThread::InitThreading(DWORD nSleepTime, DWORD nStackSize, DWORD nWaitCount, int nPriority)
{
	if(m_bThreadInit)
		return TRUE;

	m_bThreadInit = TRUE;
	m_nSleepTime = nSleepTime;
	m_bQuit = FALSE;
	m_nWaitCount = nWaitCount;

	InitializeCriticalSection(&m_CS);

	m_hThread = CreateThread(NULL, nStackSize, StreamThreadProc, &m_StreamList, 0, &m_dwThreadId);
	if(!m_hThread)
	{
		DeleteCriticalSection(&m_CS);
		return FALSE;
	}

	if(nPriority)
		SetThreadPriority(m_hThread, nPriority);

	dprintf("CDirectSoundMgrStreamThread::InitThreading Succeeded!\n");
	return TRUE;
}


void CDirectSoundMgrStreamThread::TermThreading()
{
	DWORD						dwExitCode;
	CDirectSoundMgrStreamItem	*pItem;

	if(!m_bThreadInit)
		return;

	m_bThreadInit = FALSE;

	Lock();
	m_bQuit = TRUE;
	Unlock();

	while(m_nWaitCount > 0)
	{
		GetExitCodeThread(m_hThread, &dwExitCode);
		if(dwExitCode != STILL_ACTIVE)
			break;

		Sleep(1);
		m_nWaitCount--;
	}

	CloseHandle(m_hThread);
	DeleteCriticalSection(&m_CS);

	do
	{
		pItem = m_StreamList.GetFirst();
		if(pItem)
			m_StreamList.Delete(pItem);
	}
	while(pItem);

	dprintf("CDirectSoundMgrStreamThread::TermThreading\n");
}


BOOL CDirectSoundMgrStreamThread::Init(CDirectSoundMgr *pSndMgr, LPWAVEFORMATEX pFmt, DWORD nBufSize,
	DWORD nMinReadSize, CDirectSoundMgrInstBuffer *pSndBuf, DWORD nStartTime)
{
#line 97
	assert(this != 0);
	assert(IsInitialized() == 0);

	if(!m_bThreadInit)
		return FALSE;

	if(!CDirectSoundMgrStream::Init(pSndMgr, pFmt, nBufSize, nMinReadSize, pSndBuf, nStartTime))
	{
		Unlock();
		return FALSE;
	}

	Lock();
	m_Link.m_pStream = this;
	m_StreamList.Insert(&m_Link);
	Unlock();

	dprintf("CDirectSoundMgrStreamThread::Init Succeeded!\n");
	return TRUE;
}


void CDirectSoundMgrStreamThread::Term(BOOL bDestroyBuffer)
{
	if(!IsInitialized())
		return;

	if(m_bThreadInit)
	{
		Lock();
		m_StreamList.Delete(&m_Link);
		Unlock();
	}

	CDirectSoundMgrStream::Term(bDestroyBuffer);

	dprintf("CDirectSoundMgrStreamThread::Term\n");
}


static DWORD WINAPI StreamThreadProc(LPVOID pParam)
{
	CDirectSoundMgrStreamList	*pList;
	CDirectSoundMgrStreamItem	*pItem;

	pList = (CDirectSoundMgrStreamList*)pParam;

	CDirectSoundMgrStreamThread::Lock();
	while(CDirectSoundMgrStreamThread::m_bQuit != TRUE)
	{
		pItem = pList->GetFirst();
		while(pItem)
		{
			pItem->m_pStream->Update((DWORD)-1);
			pItem = pItem->GetNext();
		}

		CDirectSoundMgrStreamThread::Unlock();
		Sleep(CDirectSoundMgrStreamThread::m_nSleepTime);
		CDirectSoundMgrStreamThread::Lock();
	}
	CDirectSoundMgrStreamThread::Unlock();

	return 0;
}
