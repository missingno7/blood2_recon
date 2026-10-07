// streamsim.cpp -- DStream implementations over stdio files (SSFile) and growable memory (SSMemStream).
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Seeded unit (recon/seeded/streamsim): AVP2-Reconstructed src/kernel/sys/win/streamsim.cpp with our
//   back-evolution edits. Original file name: streamsim.cpp (seed; Blood II 2.1 Server.dll 0x292ef..0x2966f
//   between SoundTrack.cpp and stringmgr.cpp in link order). Names: streamsim_*, SSMemStream (Shogo Linux
//   symbols); SSFile (seed).
// Back-evolved to 2.1 (Server.dll code): the streams derive from DStream (released dstream.h); no
//   SSBufStream / streamsim_MemStreamFromBuffer; SSMemStream has a parameterless constructor (cache 256),
//   reads/writes without the zero-length shortcut, and grows by appending zero bytes; the Release()s are
//   `delete this` (identical-code folded with RefObj::ShutdownRefObj at 0x2956c), SSMemStream::ErrorStatus
//   and GetLen are folded with BaseFileStream::ErrorStatus / RezFileStream::GetPos.
// Ours: the edits and comments.
#include <stdio.h>
#include <string.h>
#include "bdefs.h"
#include "dstream.h"
#include "Dynarray.h"
#include "streamsim.h"

// LT1 spellings of the seed's Talon types (ours).
#define LTRESULT        DRESULT
#define LTBOOL          BOOL
#define LTTRUE          TRUE
#define LTFALSE         FALSE
#define LTNULL          NULL
#define ILTStream       DStream
#define CGenLTStream    DStream
#define uint8           BYTE


// ----------------------------------------------------------------------------- //
// Structures.
// ----------------------------------------------------------------------------- //

class SSFile : public CGenLTStream
{
public:

			SSFile()
			{
				m_bError = LTFALSE;
				m_pFile = LTNULL;
			}

			~SSFile()
			{
				if(m_pFile)
					fclose(m_pFile);
			}

	void	Release()
	{
		delete this;
	}

	LTRESULT	Read(void *pData, unsigned long size)
	{
		size_t ret;

		if(!m_pFile)
			return LT_ERROR;

		if(size == 0)
		{
			return LT_OK;
		}
		else
		{
			ret = fread(pData, 1, size, m_pFile);
			if(ret == size)
			{
				return LT_OK;
			}
			else
			{
				memset(pData, 0, size);
				m_bError = TRUE;
				return LT_ERROR;
			}
		}
	}

	LTRESULT Write(void *pData, unsigned long size)
	{
		size_t ret;

		if(!m_pFile)
			return LT_ERROR;

		if(size == 0)
		{
			return LT_OK;
		}
		else
		{
			ret = fwrite(pData, 1, size, m_pFile);
			if(ret == size)
			{
				return LT_OK;
			}
			else
			{
				m_bError = TRUE;
				return LT_ERROR;
			}
		}
	}

	LTRESULT	ErrorStatus()
	{
		return m_bError ? LT_ERROR : LT_OK;
	}

	LTRESULT	SeekTo(unsigned long offset)
	{
		if(!m_pFile)
			return LT_ERROR;

		if(fseek(m_pFile, offset, SEEK_SET) == 0)
		{
			return LT_OK;
		}
		else
		{
			return LT_ERROR;
		}
	}

	LTRESULT	GetPos(unsigned long *offset)
	{
		long theOffset;

		if(!m_pFile)
		{
			*offset = 0;
			return LT_ERROR;
		}

		theOffset = ftell(m_pFile);
		*offset = (unsigned long)theOffset;
		return (theOffset == -1) ? LT_ERROR : LT_OK;
	}

	LTRESULT	GetLen(unsigned long *len)
	{
		long curPos;

		if(!m_pFile)
		{
			*len = 0;
			return LT_ERROR;
		}

		curPos = ftell(m_pFile);
		fseek(m_pFile, 0, SEEK_END);
		*len = (unsigned long)ftell(m_pFile);
		fseek(m_pFile, curPos, SEEK_SET);
		return LT_OK;
	}

	FILE	*m_pFile;		// 0x04
	LTBOOL	m_bError;		// 0x08
};


// OURS: active byte specialization follows the released Dynarray.h CMoArray<T>::Insert algorithm.
// Its presence in the original streamsim TU is unknown; this is a source-context hypothesis.
template<> inline BOOL CMoArray<uint8>::Insert(DWORD index, const uint8 &toInsert)
{
	uint8 *pNewArray;
	DWORD newSize, i;

	ASSERT(index <= m_nElements);

	newSize = m_nElements + 1;
	if(m_Cache.GetCacheSize() == 0)
	{
		pNewArray = _AllocateTArray(newSize + m_Cache.GetWantedCache());
		if(!pNewArray)
			return FALSE;

		for(i = 0; i < index; i++)
			pNewArray[i] = m_pArray[i];

		for(i = index; i < m_nElements; i++)
			pNewArray[i + 1] = m_pArray[i];

		if(m_pArray)
			_DeleteAndDestroyArray();

		m_Cache.SetCacheSize(m_Cache.GetWantedCache());
		m_pArray = pNewArray;
	}
	else
	{
		for(i = m_nElements; i > index; i--)
			m_pArray[i] = m_pArray[i - 1];

		m_Cache.SetCacheSize(m_Cache.GetCacheSize() - 1);
	}

	++m_nElements;
	m_pArray[index] = toInsert;
	return TRUE;
}


class SSMemStream : public CGenLTStream
{
// Overrides.
public:

				SSMemStream()
				{
					m_Buffer.SetCacheSize(256);
					m_Pos = 0;
					m_bError = LTFALSE;
				}

	LTRESULT	Read(void *pData, unsigned long dataLen)
	{
		if((m_Pos+dataLen) > m_Buffer.GetSize())
		{
			m_Pos = m_Buffer.GetSize();
			m_bError = TRUE;
			memset(pData, 0, dataLen);
			return LT_ERROR;
		}

		memcpy(pData, &m_Buffer[m_Pos], dataLen);
		m_Pos += dataLen;
		return LT_OK;
	}

	LTRESULT	Write(void *pData, unsigned long dataLen)
	{
		LTRESULT dResult;

		dResult = Size(m_Pos+dataLen);
		if(dResult != LT_OK)
			return dResult;

		memcpy(&m_Buffer[m_Pos], pData, dataLen);
		m_Pos += dataLen;
		return LT_OK;
	}

	LTRESULT	ErrorStatus()
	{
		return m_bError ? LT_ERROR : LT_OK;
	}

	LTRESULT	SeekTo(unsigned long offset)
	{
		if(offset > m_Buffer.GetSize())
			return LT_ERROR;

		m_Pos = offset;
		return LT_OK;
	}

	LTRESULT	GetPos(unsigned long *offset)
	{
		*offset = m_Pos;
		return LT_OK;
	}

	LTRESULT	GetLen(unsigned long *len)
	{
		*len = m_Buffer.GetSize();
		return LT_OK;
	}

	void			Release()
	{
		delete this;
	}

// Helpers.
public:

	LTRESULT			Size(unsigned long size)
	{
		while(m_Buffer.GetSize() < size)
		{
			if(!m_Buffer.Push((uint8)0))
			return LT_ERROR;
		}

		return LT_OK;
	}

	CMoArray<uint8>	m_Buffer;	// 0x04
	unsigned long			m_Pos;		// 0x10
	LTBOOL			m_bError;	// 0x14
};


// ----------------------------------------------------------------------------- //
// Main interface functions.
// ----------------------------------------------------------------------------- //

ILTStream* streamsim_Open(const char *pFilename, const char *pAccess)
{
	FILE *fp;
	SSFile *pFile;

	fp = fopen(pFilename, pAccess);
	if(!fp)
		return 0;

	pFile = new SSFile;
	if(pFile)
		pFile->m_pFile = fp;

	return pFile;
}


ILTStream* streamsim_OpenMemStream()
{
	return new SSMemStream;
}


ILTStream* streamsim_MemStreamFromFile(char *pFilename)
{
	FILE *fp;
	SSMemStream *pRet;
	long len, amtRead;

	pRet = LTNULL;
	fp = fopen(pFilename, "rb");
	if(fp)
	{
		fseek(fp, 0, SEEK_END);
		len = ftell(fp);
		fseek(fp, 0, SEEK_SET);

		pRet = new SSMemStream;
		if(pRet->m_Buffer.SetSize(len))
		{
			amtRead = fread(pRet->m_Buffer.GetArray(), 1, len, fp);
			if(amtRead != len)
			{
				delete pRet;
				pRet = LTNULL;
			}
		}
		else
		{
			delete pRet;
			pRet = LTNULL;
		}

		fclose(fp);
	}

	return pRet;
}
