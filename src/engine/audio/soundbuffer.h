// Client sound buffers -- LT1 (Blood II 2.1 Client.exe) layout.
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Seed: AVP2-Reconstructed include/soundbuffer.h (Talon layout; Jupiter runtime/sound/src/soundbuffer.h).
// Names: Shogo Mac (PEF, 2000-11) symbols CSoundBuffer / CStreamingSoundBuffer (ctor, dtor, Init(FileIdentifier_t&,
//   unsigned long), Term, Unload, Reload, GetLink, GetInstanceList, Get/SetSoundBufferFlags, GetDuration,
//   GetFileIdent); member names from the seed.
// __SOUND_IMPL__ (OURS): SoundBuffer.cpp and SoundInstance.cpp define it to get the accessors; adding them to
//   the other units changes what the compiler makes of them.
// Blood II evidence (Client.exe): CSoundBuffer ctor 0x5d8d0 (vtable 0x4800b0, 5 slots), CStreamingSoundBuffer
//   ctor 0x5e110 (vtable 0x4800d0); sizes 0x74 / 0x80 (CSoundMgr's StructBanks).
// LT1-vs-seed: Init takes a flags argument (streaming); Term/Unload/Reload are virtual (slots 2..4); the
//   touched flag is bit 1 of m_dwFlags (+0x08), the streaming flag bit 0; the duration is the buffer's.
#ifndef __SOUNDBUFFER_H__
#define __SOUNDBUFFER_H__

#include "mss.h"

class CSoundInstance;

// Sound buffer flags (m_dwFlags)
#define SOUNDBUFFERFLAG_STREAM		(1<<0)
#define SOUNDBUFFERFLAG_TOUCHED		(1<<1)		// OURS: name (Talon keeps a separate m_bTouched)
#define SOUNDBUFFERFLAG_CONVERT16TO8	(1<<2)	// OURS: name; Init and Reload convert when it is set


// FileIdentifier (client file manager): tag name FileIdentifier_t from the Mac symbol
// CreateBuffer__9CSoundMgrFR16FileIdentifier_tUl; member names AVP2 client_filemgr.h.
#ifndef ENGINE_CLIENT_FILEMGR_LT1_H
struct FileIdentifier_t
{
	void		*m_pData;		// 0x00 (CSoundMgr::CreateBuffer)
	DLink		m_Link;			// 0x04
	void		*m_hFileTree;	// 0x10
	D_WORD		m_FileID;		// 0x14
	D_WORD		m_NameLen;		// 0x16
	DBYTE		m_TypeCode;		// 0x18 (CSoundMgr::CreateBuffer)
	DBYTE		m_Flags;		// 0x19
	char		*m_Filename;	// 0x1c (CSoundMgr::Term)
};
#endif

#define TYPECODE_SOUND		4


// 0x74 bytes.
class CSoundBuffer
{
public:

	CSoundBuffer();								// Client.exe 0x5d8d0

	virtual ~CSoundBuffer();					// slot 0

	virtual DRESULT		Init(FileIdentifier_t &fileIdent, DDWORD dwFlags);	// slot 1
	virtual void		Term();					// slot 2

	DDWORD			GetSoundBufferFlags() const
	{ return m_dwFlags; }

	void			SetSoundBufferFlags(DDWORD dwFlags)
	{ m_dwFlags = dwFlags; }

	DDWORD			GetDuration() const
	{ return m_dwDuration; } // In milliseconds

	FileIdentifier_t *GetFileIdent() const
	{ return m_pFileIdent; }

	virtual DRESULT		Unload();				// slot 3
	virtual DRESULT		Reload();				// slot 4

	DLink *			GetLink()
	{ return &m_Link; }

	DList *			GetInstanceList()
	{ return &m_InstanceList; }

#ifdef __SOUND_IMPL__
	// Accessors of the Shogo Mac build (also Jupiter soundbuffer.h). OURS: result types (the Mac prototype of
	// AIL_set_3D_sample_info takes a non-const _AILSOUNDINFO*, so GetSampleInfo returns one).
	WAVEFORMATEX *	GetWaveFormat()
	{ return &m_WaveFormat; }

	BYTE *			GetSoundData() const
	{ return m_pFileData; }

	DDWORD			GetSoundDataLen() const
	{ return m_dwFileSize; }

	S32				GetSampleType() const
	{ return m_nSampleType; }

	AILSOUNDINFO *	GetSampleInfo() const
	{ return (AILSOUNDINFO *)&m_SoundInfo; }

	DDWORD			GetPlaybackRate() const
	{ return m_WaveFormat.nSamplesPerSec; }

#endif
#ifdef __SOUNDBUFFER_IMPL__	// only SoundBuffer.cpp: seen by SoundInstance.cpp it changes the compiled code
	// Shogo Mac / Jupiter CSoundBuffer::CopySoundData16to8.
	DRESULT			CopySoundData16to8(DBYTE *pDest, DBYTE *pSource, DDWORD nSize);	// Client.exe 0x5e0e0
#endif

public:

	FileIdentifier_t *m_pFileIdent;			// 0x04 (CSoundMgr::Term)
	DDWORD			m_dwFlags;				// 0x08 (CSoundMgr::CreateBuffer, RemoveBuffer)
	BYTE *			m_pFileData;			// 0x0c the wave data (of a streamed buffer: the first block only)
	DDWORD			m_dwFileSize;			// 0x10 size of the wave data chunk, in bytes
	DDWORD			m_dwDataSize;			// 0x14 bytes allocated at m_pFileData
	WAVEFORMATEX	m_WaveFormat;			// 0x18
	DDWORD			m_dwDuration;			// 0x2c (CSoundMgr::CompareSoundInstances)
	S32				m_nSampleType;			// 0x30 Miles DIG_F_* format
	AILSOUNDINFO	m_SoundInfo;			// 0x34
	DList			m_InstanceList;			// 0x58 (CSoundMgr::RemoveAllUntaggedSoundBuffers)
	DLink			m_Link;					// 0x68 (CSoundMgr::CreateBuffer, RemoveBuffer)
};

// 0x80 bytes.
class CStreamingSoundBuffer : public CSoundBuffer
{
public:

	CStreamingSoundBuffer();					// Client.exe 0x5e110

	virtual ~CStreamingSoundBuffer();

	virtual DRESULT		Init(FileIdentifier_t &fileIdent, DDWORD dwFlags);
	virtual void		Term();
	virtual DRESULT		Unload();
	virtual DRESULT		Reload();

#ifdef __SOUND_IMPL__
	// Accessors of the Shogo Mac build.
	DDWORD			GetDataPos() const
	{ return m_dwDataStart; }

	DDWORD			GetDataEnd() const
	{ return m_dwDataEnd; }

	DStream *		GetFileStream() const
	{ return m_pFileStream; }
#endif

public:

	class DStream *	m_pFileStream;			// 0x74
	DDWORD			m_dwDataStart;			// 0x78 file offset of the wave data
	DDWORD			m_dwDataEnd;			// 0x7c
};

#endif  // __SOUNDBUFFER_H__
