// Client sound buffers -- LT1 (Blood II 2.1 Client.exe) layout.
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Seed: AVP2-Reconstructed include/soundbuffer.h (Talon layout; Jupiter runtime/sound/src/soundbuffer.h).
// Names: Shogo Mac (PEF, 2000-11) symbols CSoundBuffer / CStreamingSoundBuffer (ctor, dtor, Init(FileIdentifier_t&,
//   unsigned long), Term, Unload, Reload, GetLink, GetInstanceList, Get/SetSoundBufferFlags, GetDuration,
//   GetFileIdent); member names from the seed.
// Blood II evidence (Client.exe): CSoundBuffer ctor 0x5d8d0 (vtable 0x4800b0, 5 slots), CStreamingSoundBuffer
//   ctor 0x5e110 (vtable 0x4800d0); sizes 0x74 / 0x80 (CSoundMgr's StructBanks); offsets below are the ones the
//   sound manager (SoundMgr.cpp) touches. Unverified members are padding (OURS).
// LT1-vs-seed: Init takes a flags argument (streaming); Term/Unload/Reload are virtual (slots 2..4); the
//   touched flag is bit 1 of m_dwFlags (+0x08), the streaming flag bit 0; the duration is the buffer's.
#ifndef __SOUNDBUFFER_H__
#define __SOUNDBUFFER_H__

#include "mss.h"

class CSoundInstance;

// Sound buffer flags (m_dwFlags)
#define SOUNDBUFFERFLAG_STREAM		(1<<0)
#define SOUNDBUFFERFLAG_TOUCHED		(1<<1)		// OURS: name (Talon keeps a separate m_bTouched)


// FileIdentifier (client file manager): tag name FileIdentifier_t from the Mac symbol
// CreateBuffer__9CSoundMgrFR16FileIdentifier_tUl; member names AVP2 client_filemgr.h.
#ifndef OURS_CLIENT_FILEMGR_LT1_H
struct FileIdentifier_t
{
	void		*m_pData;		// 0x00 [STRICT CSoundMgr::CreateBuffer]
	DLink		m_Link;			// 0x04
	void		*m_hFileTree;	// 0x10
	D_WORD		m_FileID;		// 0x14
	D_WORD		m_NameLen;		// 0x16
	DBYTE		m_TypeCode;		// 0x18 [STRICT CSoundMgr::CreateBuffer]
	DBYTE		m_Flags;		// 0x19
	char		*m_Filename;	// 0x1c [STRICT CSoundMgr::Term]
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

public:

	FileIdentifier_t *m_pFileIdent;			// 0x04 [STRICT CSoundMgr::Term]
	DDWORD			m_dwFlags;				// 0x08 [STRICT CSoundMgr::CreateBuffer, RemoveBuffer]
	DBYTE			m_Unknown0C[0x2c - 0x0c];	// OURS
	DDWORD			m_dwDuration;			// 0x2c [STRICT CSoundMgr::CompareSoundInstances]
	DBYTE			m_Unknown30[0x58 - 0x30];	// OURS
	DList			m_InstanceList;			// 0x58 [STRICT CSoundMgr::RemoveAllUntaggedSoundBuffers]
	DLink			m_Link;					// 0x68 [STRICT CSoundMgr::CreateBuffer, RemoveBuffer]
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

public:

	DDWORD			m_Unknown74[3];			// 0x74 OURS
};

#endif  // __SOUNDBUFFER_H__
