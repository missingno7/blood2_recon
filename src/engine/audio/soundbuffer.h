// Client sound buffer and streaming buffer declarations.
// Original file name unknown. Based on AVP2-Reconstructed include/soundbuffer.h.
// Method names follow Shogo Mac. Member names follow AVP2-Reconstructed.
// OURS: __SOUND_IMPL__ keeps the accessors in only the units that need them to match.
// Reconstructed source, not original Monolith source.
#ifndef __SOUNDBUFFER_H__
#define __SOUNDBUFFER_H__

#include "mss.h"

class CSoundInstance;

// Sound buffer flags (m_dwFlags)
#define SOUNDBUFFERFLAG_STREAM		(1<<0)
#define SOUNDBUFFERFLAG_TOUCHED		(1<<1)		// OURS: name (Talon keeps a separate m_bTouched)
#define SOUNDBUFFERFLAG_CONVERT16TO8	(1<<2)	// OURS: name; Init and Reload convert when it is set


// Shogo Mac names FileIdentifier_t. Member names follow AVP2-Reconstructed client_filemgr.h.
#ifndef ENGINE_CLIENT_FILEMGR_LT1_H
struct FileIdentifier_t
{
	void		*m_pData;
	DLink		m_Link;
	void		*m_hFileTree;
	D_WORD		m_FileID;
	D_WORD		m_NameLen;
	DBYTE		m_TypeCode;
	DBYTE		m_Flags;
	char		*m_Filename;
};
#endif

#define TYPECODE_SOUND		4


// 0x74 bytes.
class CSoundBuffer
{
public:

	CSoundBuffer();								// Client.exe 0x5d8d0

	virtual ~CSoundBuffer();

	virtual DRESULT		Init(FileIdentifier_t &fileIdent, DDWORD dwFlags);
	virtual void		Term();

	DDWORD			GetSoundBufferFlags() const
	{ return m_dwFlags; }

	void			SetSoundBufferFlags(DDWORD dwFlags)
	{ m_dwFlags = dwFlags; }

	DDWORD			GetDuration() const
	{ return m_dwDuration; } // In milliseconds

	FileIdentifier_t *GetFileIdent() const
	{ return m_pFileIdent; }

	virtual DRESULT		Unload();
	virtual DRESULT		Reload();

	DLink *			GetLink()
	{ return &m_Link; }

	DList *			GetInstanceList()
	{ return &m_InstanceList; }

#ifdef __SOUND_IMPL__
	// Accessor names from Shogo Mac and Jupiter. OURS: return types for the Blood II Miles API.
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

	FileIdentifier_t *m_pFileIdent;
	DDWORD			m_dwFlags;
	BYTE *			m_pFileData;			// WAVE data. A streamed buffer holds only the first block here.
	DDWORD			m_dwFileSize;			// WAVE data chunk size in bytes.
	DDWORD			m_dwDataSize;			// Bytes allocated at m_pFileData.
	WAVEFORMATEX	m_WaveFormat;
	DDWORD			m_dwDuration;
	S32				m_nSampleType;			// Miles DIG_F_* format.
	AILSOUNDINFO	m_SoundInfo;
	DList			m_InstanceList;
	DLink			m_Link;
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

	class DStream *	m_pFileStream;
	DDWORD			m_dwDataStart;			// File offset of the WAVE data.
	DDWORD			m_dwDataEnd;
};

#endif  // __SOUNDBUFFER_H__
