// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/kernel/sys/win/streamsim.cpp). See docs/licensing.md.
// Reconstructed source, not original Monolith source.
// DStream implementations for files and growable memory.
// The original file name streamsim.cpp is inferred from later source and link order.
// Shogo Linux names SSMemStream and the streamsim functions. SSFile follows AVP2.
#include <stdio.h>
#include <string.h>
#include "bdefs.h"
// OURS: system header split. dsys.h supplies the Win32 interface.
#include "dsys.h"
#include "dstream.h"
#include "Dynarray.h"
#include "streamsim.h"

// ----------------------------------------------------------------------------- //
// Structures.
// ----------------------------------------------------------------------------- //

class SSFile : public DStream
{
public:

			SSFile()
			{
				m_bError = FALSE;
				m_pFile = NULL;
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

	DRESULT	Read(void *pData, unsigned long size)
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

	DRESULT Write(void *pData, unsigned long size)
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

	DRESULT	ErrorStatus()
	{
		return m_bError ? LT_ERROR : LT_OK;
	}

	DRESULT	SeekTo(unsigned long offset)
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

	DRESULT	GetPos(unsigned long *offset)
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

	DRESULT	GetLen(unsigned long *len)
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
	BOOL	m_bError;		// 0x08
};


class SSMemStream : public DStream
{
// Overrides.
public:

				SSMemStream()
				{
					m_Buffer.SetCacheSize(256);
					m_Pos = 0;
					m_bError = FALSE;
				}

	DRESULT	Read(void *pData, unsigned long dataLen)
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

	DRESULT	Write(void *pData, unsigned long dataLen)
	{
		DRESULT dResult;

		dResult = Size(m_Pos+dataLen);
		if(dResult != LT_OK)
			return dResult;

		memcpy(&m_Buffer[m_Pos], pData, dataLen);
		m_Pos += dataLen;
		return LT_OK;
	}

	DRESULT	ErrorStatus()
	{
		return m_bError ? LT_ERROR : LT_OK;
	}

	DRESULT	SeekTo(unsigned long offset)
	{
		if(offset > m_Buffer.GetSize())
			return LT_ERROR;

		m_Pos = offset;
		return LT_OK;
	}

	DRESULT	GetPos(unsigned long *offset)
	{
		*offset = m_Pos;
		return LT_OK;
	}

	DRESULT	GetLen(unsigned long *len)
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

	DRESULT			Size(unsigned long size)
	{
		while(m_Buffer.GetSize() < size)
		{
			if(!m_Buffer.Append(0))
			return LT_ERROR;
		}

		return LT_OK;
	}

	CMoArray<BYTE>	m_Buffer;	// 0x04
	unsigned long			m_Pos;		// 0x10
	BOOL			m_bError;	// 0x14
};


// ----------------------------------------------------------------------------- //
// Main interface functions.
// ----------------------------------------------------------------------------- //

DStream* streamsim_Open(const char *pFilename, const char *pAccess)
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


DStream* streamsim_OpenMemStream()
{
	return new SSMemStream;
}


DStream* streamsim_MemStreamFromFile(char *pFilename)
{
	FILE *fp;
	SSMemStream *pRet;
	long len, amtRead;

	pRet = NULL;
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
				pRet = NULL;
			}
		}
		else
		{
			delete pRet;
			pRet = NULL;
		}

		fclose(fp);
	}

	return pRet;
}
