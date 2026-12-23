// Streamed WAVE data source for a DirectSound worker-thread buffer.
// Original file name unknown. A debug SoftSnd.dll assertion names m_pFileStream.
// OURS: class and other member names. Original placement of the lock wrappers is uncertain.
// Reconstructed source, not original Monolith source.
#ifndef __SOUNDBUFFER_H__
#define __SOUNDBUFFER_H__

#ifndef __DSMSTRM_H__
#include "dsmstrm.h"
#endif

#ifndef __BASETYPES_DE_H__
#include "basetypes_de.h"
#endif

#ifndef __DSTREAM_H__
#include "dstream.h"
#endif


class CSoundStream : public CDirectSoundMgrStreamThread
{
public:
	virtual BOOL	ReadData(void *pData1, DWORD nSize1, DWORD *pRead1, void *pData2, DWORD nSize2, DWORD *pRead2);

	DWORD			ReadFromFile(void *pData, DWORD nSize);
	void			ReadLooped(void *pData, DWORD nSize, DWORD *pRead);

	// The stream thread (DSMStrmThread.cpp) updates the stream; calls from the sound code take the
	// stream lock.
	BOOL			Update(DWORD nCurTime)	{ return TRUE; }
	BOOL			Play()
	{
		BOOL bRet;

		Lock();
		bRet = CDirectSoundMgrStream::Play();
		Unlock();
		return bRet;
	}
	BOOL			Stop()
	{
		BOOL bRet;

		Lock();
		bRet = CDirectSoundMgrStream::Stop();
		Unlock();
		return bRet;
	}
	BOOL			Start(DWORD nStartTime)
	{
		BOOL bRet;

		Lock();
		bRet = CDirectSoundMgrStream::Start(nStartTime);
		Unlock();
		return bRet;
	}

public:
	// CDirectSoundMgrStreamThread base: +0x00 .. +0x38
	WAVEFORMATEX	m_WaveFormat;
	DStream			*m_pFileStream;
	DWORD			m_nDataStart;		// +0x50 file offset of the data chunk
	DWORD			m_nDataSize;
	DWORD			m_nDuration;		// Duration in milliseconds.
	DWORD			m_nCurPos;			// +0x5C next file offset to read
	DWORD			m_nLastPos;			// +0x60 m_nCurPos when the last ReadData started
	DWORD			m_dwBufFlags;		// +0x64 DSBCAPS_ flags of the stream buffer
	DBOOL			m_bLoop;
};


#endif  // __SOUNDBUFFER_H__
