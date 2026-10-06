// ---------------------------------------------------------------------------------------------
// DE\Build\SoftSound\soundbuffer.h -- a streamed sound: a DirectSoundMgr thread stream whose data
// source is the RIFF WAVE data chunk of an engine file stream (DStream).
//
// PROVENANCE (docs/GOALS.md section 7)
//   recovered : the class layout (0x6C bytes: CDirectSoundMgrStreamThread + format, file stream,
//               data chunk, play time, read positions, buffer flags, loop flag), its vtable
//               (ReadData, Open, Close), the inline constructor, the locked Play/Stop/Start
//               wrappers and the empty Update (debug SoftSnd.dll 1998-10-16: out-of-line copies in
//               softsound.obj and sound.obj; release softsnd.dll: vtable 0x13150, ctor 0x1a20,
//               dtor 0x1a40); the member name m_pFileStream (soundbuffer.cpp assert).
//   ours      : the class name, the header name, every other member/method name. The locked
//               wrappers may as well have been inline members of CDirectSoundMgrStreamThread
//               (DSndMgr\DSMStrm.h); they are kept here so that the verified DSndMgr headers stay
//               untouched (DSMStrmThread.cpp's stream thread calls Update on the thread class).
//   class     : DEBUG_BUILD_GUIDED
// ---------------------------------------------------------------------------------------------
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
	WAVEFORMATEX	m_WaveFormat;		// +0x38
	DStream			*m_pFileStream;		// +0x4C
	DWORD			m_nDataStart;		// +0x50 file offset of the data chunk
	DWORD			m_nDataSize;		// +0x54
	DWORD			m_nDuration;		// +0x58 ms
	DWORD			m_nCurPos;			// +0x5C next file offset to read
	DWORD			m_nLastPos;			// +0x60 m_nCurPos when the last ReadData started
	DWORD			m_dwBufFlags;		// +0x64 DSBCAPS_ flags of the stream buffer
	DBOOL			m_bLoop;			// +0x68
};


#endif  // __SOUNDBUFFER_H__
