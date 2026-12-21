// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/kernel/io/sys/win/de_file.cpp). See docs/licensing.md.
// de_file.cpp -- engine file trees (df_*): a tree is a DOS directory or a rez file; files are read
// through DStream implementations (DosFileStream / RezFileStream) allocated from object banks.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Seeded unit (recon/seeded/defile): AVP2-Reconstructed src/kernel/io/sys/win/de_file.cpp (Talon,
//   byte-matching for AVP2) with our back-evolution edits; the seed text itself is not stored here.
// Original file: de_file.cpp of the LT1 engine (C:\proj\DE\win\, hypothesis); Blood II 2.1 Server.dll
//   0x5105..0x5b6e (between CSBase.cpp and de_mainworld.cpp), Client.exe 0x187b0..0x1955f.
// Names: function, class and global names (DosFileStream, RezFileStream, BaseFileStream,
//   g_DosFileStreamBank, g_RezFileStreamBank, df_*, DFindInfo_t) from the symbolised Shogo Linux
//   server.dll; g_CV_ShowFileAccess ("ShowFileAccess"), g_pDeFileLastRezItm, g_nDeFileLastRezPos,
//   FileTree and the members are the seed's (Talon) names.
// Back-evolved to 2.1 (each step proven by Blood II code):
//   - DStream (released AppHeaders dstream.h) is the stream interface (Talon: CGenLTStream / ILTStream);
//   - tree handles are void* (HDEFILETREE, de_file.h; Linux: void*), names are char*;
//   - full DOS names are always "%s\%s" (no '/' variant), no CountAdder/g_PD_FOpen, no df_GetRawInfo;
//   - the stream banks are ObjectBank<T> with the released StdLith object_bank.h and its NullCS;
//   - df_FindNext's dot-skipping loop is a while(1) with continue (the for(;;)/break form hoists an lea);
//   - the Linux build also has df_BuildName, df_GetDirInfo and df_FindClose; Blood II 2.1 has none of
//     them, so they are left out.
// Ours: these edits, the comments added, the local name FindData (Talon: FindData).
#include <windows.h>
#include <string.h>
#include <io.h>
#include <stdio.h>
#include "bdefs.h"
#include "dstream.h"
#include "de_file.h"
#include "de_memory.h"
#include "object_bank.h"
#include "rezmgr.h"

// LT1 spellings of the seed's Talon types (ours).
#define LTNULL          NULL
#define LTRESULT        DRESULT
#define LTFindInfo      DFindInfo
#define dsi_ConsolePrint dsi_PrintToConsole


// console output of file access
// 0 - no output (default)
// 1 - display file open calls
// 2 - display file open and close calls
// 4 - display file open and close and read calls
extern int32 g_CV_ShowFileAccess;


// ------------------------------------------------------------------ //
// Structures and defines.
// ------------------------------------------------------------------ //

CRezItm* g_pDeFileLastRezItm;
uint32 g_nDeFileLastRezPos;


struct FileTree
{
	TreeType	m_TreeType;			// 0x00
	CRezMgr*	m_pRezMgr;			// 0x04

	CRITICAL_SECTION m_CriticalSection;	// 0x08

	// Directory name if this is a DosTree (like e:/dedit/riot)
	// Rezfile name if this is a RezFileTree (like e:/dedit/riot/riot.rez)
	char		m_BaseName[1];		// 0x20
};


class BaseFileStream : public DStream
{
public:

			BaseFileStream()
			{
				m_FileLen = 0;
				m_SeekOffset = 0;
				m_pFile = LTNULL;
				m_pTree = LTNULL;
				m_ErrorStatus = 0;
				m_pRezItm = LTNULL;
				m_nReads = 0;
				m_nBytesRead = 0;
			}

	virtual	~BaseFileStream()
	{
		if (g_CV_ShowFileAccess >= 2)
		{
			dsi_ConsolePrint("close stream %p num reads = %u bytes read = %u", this, m_nReads, m_nBytesRead);
		}

		if(m_pTree->m_TreeType == DosTree && m_pFile)
		{
			fclose(m_pFile);
		}
	}

	LTRESULT ErrorStatus()
	{
		return m_ErrorStatus ? LT_ERROR : LT_OK;
	}

	LTRESULT GetLen(unsigned long *len)
	{
		*len = m_FileLen;
		return LT_OK;
	}

	LTRESULT Write(void *pData, unsigned long dataLen)
	{
		// Can't write to these streams.
		return LT_ERROR;
	}

	uint32		m_FileLen;		// 0x04 Stored when the file is opened.
	uint32		m_SeekOffset;	// 0x08 Rez files: position inside the resource. DOS files: start offset.
	FILE		*m_pFile;		// 0x0c
	FileTree	*m_pTree;		// 0x10
	int			m_ErrorStatus;	// 0x14
	CRezItm*	m_pRezItm;		// 0x18
	uint32		m_nReads;		// 0x1c
	uint32		m_nBytesRead;	// 0x20
};


class DosFileStream : public BaseFileStream
{
public:

	void	Release();

	LTRESULT GetPos(unsigned long *pos)
	{
		*pos = (uint32)(ftell(m_pFile)) - m_SeekOffset;
		return LT_OK;
	}

	LTRESULT	SeekTo(unsigned long offset)
	{
		if(fseek(m_pFile, m_SeekOffset + offset, SEEK_SET) == 0)
		{
			return LT_OK;
		}
		else
		{
			m_ErrorStatus = 1;
			return LT_ERROR;
		}
	}

	LTRESULT Read(void *pData, unsigned long size)
	{
		if (g_CV_ShowFileAccess >= 4)
		{
			dsi_ConsolePrint("read %u bytes from stream %p", size, this);
		}

		if(m_ErrorStatus == 1)
		{
			memset(pData, 0, size);
			return LT_ERROR;
		}

		if(size != 0)
		{
			size_t sizeRead = fread(pData, 1, size, m_pFile);
			if(sizeRead == size)
			{
				m_nReads++;
				m_nBytesRead += sizeRead;
			}
			else
			{
				//encountered an error while reading
				memset(pData, 0, size);
				m_ErrorStatus = 1;
				return LT_ERROR;
			}
		}

		return LT_OK;
	}
};

class RezFileStream : public BaseFileStream
{
public:

	void		Release();

	LTRESULT	GetPos(unsigned long *pos)
	{
		*pos = m_SeekOffset;
		return LT_OK;
	}

	LTRESULT	SeekTo(unsigned long offset)
	{
		if(m_pRezItm->Seek(offset))
		{
			m_SeekOffset = offset;
			return LT_OK;
		}
		else
		{
			m_ErrorStatus = 1;
			return LT_ERROR;
		}
	}

	LTRESULT Read(void *pData, unsigned long size)
	{
		size_t sizeRead;

		if (g_CV_ShowFileAccess >= 4)
		{
			dsi_ConsolePrint("read from stream %p size %u", this);
		}

		if(size != 0)
		{
			EnterCriticalSection(&m_pTree->m_CriticalSection);

			uint32 seekOffset;
			if (g_pDeFileLastRezItm == m_pRezItm)
			{
				seekOffset = m_SeekOffset;
				if (g_nDeFileLastRezPos == seekOffset)
					sizeRead = m_pRezItm->Read((BYTE*)pData, size);
				else
					sizeRead = m_pRezItm->Read((BYTE*)pData, size, seekOffset);
			}
			else
			{
				seekOffset = m_SeekOffset;
				sizeRead = m_pRezItm->Read((BYTE*)pData, size, seekOffset);
			}

			LeaveCriticalSection(&m_pTree->m_CriticalSection);

			m_SeekOffset += sizeRead;
			g_pDeFileLastRezItm = m_pRezItm;
			g_nDeFileLastRezPos = m_SeekOffset;
			if(sizeRead != size)
			{
				memset(pData, 0, size);
				m_ErrorStatus = 1;
				return LT_ERROR;
			}

			m_nReads++;
			m_nBytesRead += sizeRead;
		}
		return LT_OK;
	}
};


static ObjectBank<DosFileStream> g_DosFileStreamBank(8, 8);
static ObjectBank<RezFileStream> g_RezFileStreamBank(8, 8);


void DosFileStream::Release()
{
	g_DosFileStreamBank.Free(this);
}

void RezFileStream::Release()
{
	g_RezFileStreamBank.Free(this);
}



// LTFindInfo::m_pInternal..
struct FindData
{
	FileTree		*m_pTree;		// 0x000
	_finddata_t		m_Data;			// 0x004
	long			m_Handle;		// 0x11c
	CRezDir*		m_pCurDir;		// 0x120
	CRezTyp*		m_pCurTyp;		// 0x124
	CRezItm*		m_pCurItm;		// 0x128
	CRezDir*		m_pCurSubDir;	// 0x12c
};



// ------------------------------------------------------------------ //
// Interface functions.
// ------------------------------------------------------------------ //

void df_Init()
{
	g_pDeFileLastRezItm = LTNULL;
	g_nDeFileLastRezPos = 0;
}

void df_Term()
{
}

int df_OpenTree(char *pName, HDEFILETREE *pTreePointer)
{
	_finddata_t data;
	long handle, allocSize;
	FileTree *pTree;


	*pTreePointer = NULL;

	// See if it exists..
	handle = _findfirst(pName, &data);
	if(handle == -1)
		return -1;

	_findclose(handle);


	allocSize = sizeof(FileTree) + strlen(pName);
	if(data.attrib & _A_SUBDIR)
	{
		// Ok, setup a dos tree.
		pTree = (FileTree*)dalloc_z(allocSize);
		pTree->m_TreeType = DosTree;
		pTree->m_pRezMgr = LTNULL;
	}
	else
	{
		pTree = (FileTree*)dalloc_z(allocSize);

		pTree->m_TreeType = RezFileTree;

		pTree->m_pRezMgr = new CRezMgr;
		if (pTree->m_pRezMgr == LTNULL)
			return -2;

		if(!pTree->m_pRezMgr->Open(pName))
		{
			delete pTree->m_pRezMgr;
			dfree(pTree);
			return -2;
		}

		pTree->m_pRezMgr->SetDirSeparators("\\/");
		g_pDeFileLastRezItm = LTNULL;
		g_nDeFileLastRezPos = 0;

		InitializeCriticalSection(&pTree->m_CriticalSection);
	}

	strcpy(pTree->m_BaseName, pName);
	*pTreePointer = pTree;

	return 0;
}


void df_CloseTree(HDEFILETREE hTree)
{
	FileTree *pTree;

	pTree = (FileTree*)hTree;
	if(!pTree)
		return;

	if (pTree->m_pRezMgr != LTNULL)
	{
		delete pTree->m_pRezMgr;
		pTree->m_pRezMgr = LTNULL;
		DeleteCriticalSection(&pTree->m_CriticalSection);
	}
	g_pDeFileLastRezItm = LTNULL;
	g_nDeFileLastRezPos = 0;

	dfree(pTree);
}


TreeType df_GetTreeType(HDEFILETREE hTree)
{
	FileTree *pTree;

	pTree = (FileTree*)hTree;
	if(!pTree)
		return DosTree;

	return pTree->m_TreeType;
}


// Builds the full DOS name of a file in the tree.
#define DF_MAKEFULLNAME(fullName, pTree, pName) \
		sprintf(fullName, "%s\\%s", pTree->m_BaseName, pName);


int df_GetFileInfo(HDEFILETREE hTree, char *pName, LTFindInfo *pInfo)
{
	FileTree *pTree;
	_finddata_t data;
	long handle, curRet;
	char fullName[500];
	CRezItm* pRezItm;

	pTree = (FileTree*)hTree;
	if(!pTree)
		return 0;

	if(pTree->m_TreeType == DosTree)
	{
		DF_MAKEFULLNAME(fullName, pTree, pName);

		handle = _findfirst(fullName, &data);
		curRet = handle;
		while(curRet != -1)
		{
			if(!(data.attrib & _A_SUBDIR))
			{
				strncpy(pInfo->m_Name, data.name, sizeof(pInfo->m_Name)-1);
				pInfo->m_Type = FILE_TYPE;
				pInfo->m_Size = data.size;
				memcpy(&pInfo->m_Date, &data.time_write, 4);

				_findclose(handle);
				return 1;
			}

			curRet = _findnext(handle, &data);
		}

		// Didn't find any files...
		_findclose(handle);
		return 0;
	}
	else
	{
		pRezItm = pTree->m_pRezMgr->GetRezFromDosPath(pName);
		if (pRezItm != LTNULL)
		{
			strncpy(pInfo->m_Name, pRezItm->GetName(), sizeof(pInfo->m_Name)-1);
			pInfo->m_Type = FILE_TYPE;
			pInfo->m_Size = pRezItm->GetSize();
			pInfo->m_Date = pRezItm->GetTime();
			return 1;
		}
		else
		{
			return 0;
		}
	}
}


int df_GetFullFilename(HDEFILETREE hTree, char *pName, char *pOutName, int maxLen)
{
	FileTree *pTree;

	pTree = (FileTree*)hTree;
	if(!pTree)
		return 0;

	if(pTree->m_TreeType != DosTree)
		return 0;

	DF_MAKEFULLNAME(pOutName, pTree, pName);
	return 1;
}


DStream* df_Open(HDEFILETREE hTree, char *pName, int openMode)
{
	FileTree *pTree = (FileTree*)hTree;
	if(!pTree)
		return LTNULL;

	if(pTree->m_TreeType == DosTree)
	{
		char fullName[500];
		DF_MAKEFULLNAME(fullName, pTree, pName);

		FILE *fp = fopen(fullName, "rb");
		if(!fp)
			return LTNULL;

		fseek(fp, 0, SEEK_END);
		uint32 fileLen = ftell(fp);
		fseek(fp, 0, SEEK_SET);

		// Use fp to setup the stream.
		DosFileStream *pDosStream = g_DosFileStreamBank.Allocate();
		pDosStream->m_pFile = fp;
		pDosStream->m_pTree = pTree;
		pDosStream->m_FileLen = fileLen;
		pDosStream->m_SeekOffset = 0;

		if (g_CV_ShowFileAccess >= 1)
		{
			dsi_ConsolePrint("stream %p open file %s size = %u",pDosStream,pName,fileLen);
		}

		return pDosStream;
	}
	else
	{
		CRezItm* pRezItm = pTree->m_pRezMgr->GetRezFromDosPath(pName);
		if (pRezItm == LTNULL) return LTNULL;

		uint32 fileLen = pRezItm->GetSize();

		// Use fp to setup the stream.
		RezFileStream *pRezStream = g_RezFileStreamBank.Allocate();
		pRezStream->m_pRezItm = pRezItm;
		pRezStream->m_pTree = pTree;
		pRezStream->m_FileLen = fileLen;
		pRezStream->m_SeekOffset = 0;

		if (g_CV_ShowFileAccess >= 1)
		{
			dsi_ConsolePrint("stream %p open rez %s size = %u",pRezStream,pName,fileLen);
		}

		return pRezStream;
	}
}


int df_FindNext(HDEFILETREE hTree, char *pDirName, LTFindInfo *pInfo)
{
	FindData *pFindData;
	char filter[400];
	FileTree *pTree;
	long curRet;
	CRezItm* pRezItm;
	CRezDir* pRezDir;
	CRezTyp* pRezTyp;
	CRezDir* pRezSubDir;
	char	 sItemType[5];

	if(!hTree)
		return 0;

	pTree = (FileTree*)hTree;
	if(pTree->m_TreeType == DosTree)
	{
		if(!pInfo->m_pInternal)
		{
				sprintf(filter, "%s\\%s\\*.*", pTree->m_BaseName, pDirName);

			pFindData = (FindData*)dalloc(sizeof(FindData));
			pFindData->m_pTree = pTree;
			pFindData->m_Handle = _findfirst(filter, &pFindData->m_Data);
			curRet = pFindData->m_Handle;

			pInfo->m_pInternal = pFindData;
		}
		else
		{
			pFindData = (FindData*)pInfo->m_pInternal;
			curRet = _findnext(pFindData->m_Handle, &pFindData->m_Data);
		}

		// Find a valid name..
		while(1)
		{
			if(curRet == -1)
			{
				pInfo->m_pInternal = LTNULL;

				if(pFindData->m_Handle != -1)
					_findclose(pFindData->m_Handle);

				dfree(pFindData);
				return 0;
			}

			if(pFindData->m_Data.name[0] == '.')
			{
			curRet = _findnext(pFindData->m_Handle, &pFindData->m_Data);
				continue;
			}

				break;
		}

		// Ok, found a valid one.
		strncpy(pInfo->m_Name, pFindData->m_Data.name, sizeof(pInfo->m_Name)-1);
		memcpy(&pInfo->m_Date, &pFindData->m_Data.time_write, 4);
		pInfo->m_Size = pFindData->m_Data.size;
		pInfo->m_Type = (pFindData->m_Data.attrib & _A_SUBDIR) ? DIRECTORY_TYPE : FILE_TYPE;

		return 1;
	}
	else
	{
		// If this is the first call to FindNext then set everything up
		if(pInfo->m_pInternal == LTNULL)
		{
			// find the directory
			pRezDir = pTree->m_pRezMgr->GetDirFromPath(pDirName);
			if(pRezDir == LTNULL)
			{
				return 0;
			}

			// get the first type
			pRezTyp = pRezDir->GetFirstType();
			if (pRezTyp != LTNULL)
			{
				// get the first item
				pRezItm = pRezDir->GetFirstItem(pRezTyp);
			}
			else
			{
				pRezItm = LTNULL;
			}

			// if there were no files then get the first sub directory
			if (pRezItm == LTNULL)
			{
				pRezSubDir = pRezDir->GetFirstSubDir();
				if (pRezSubDir == LTNULL)
				{
					return 0;
				}
			}
			else pRezSubDir = LTNULL;

			// allocate the finddata structure
			pFindData = (FindData*)dalloc(sizeof(FindData));
			pInfo->m_pInternal = pFindData;

			// fill in the members of the finddata structure
			pFindData->m_pTree = pTree;
			pFindData->m_pCurDir = pRezDir;
			pFindData->m_pCurTyp = pRezTyp;
			pFindData->m_pCurItm = pRezItm;
			pFindData->m_pCurSubDir = pRezSubDir;
		}

		// If this is not the first call then just get the next entry (or if at end clean up)
		else
		{
			pFindData = (FindData*)pInfo->m_pInternal;

			// are we searching for items
			if (pFindData->m_pCurItm != LTNULL)
			{
				pFindData->m_pCurItm = pFindData->m_pCurDir->GetNextItem(pFindData->m_pCurItm);

				// if we are finished with all the items of this type go to the next
				while(pFindData->m_pCurItm == LTNULL)
				{
					pFindData->m_pCurTyp = pFindData->m_pCurDir->GetNextType(pFindData->m_pCurTyp);

					// if we are done with all the types then we need to switch to checking sub directories
					if (pFindData->m_pCurTyp == LTNULL)
					{
						pFindData->m_pCurSubDir = pFindData->m_pCurDir->GetFirstSubDir();
						if (pFindData->m_pCurSubDir == LTNULL)
						{
							dfree(pInfo->m_pInternal);
							pInfo->m_pInternal = LTNULL;
							return 0;
						}
						break;
					}

					// get the first item of this type
					else pFindData->m_pCurItm = pFindData->m_pCurDir->GetFirstItem(pFindData->m_pCurTyp);
				}
			}

			// otherwise we are searching for sub directories
			else
			{
				pFindData->m_pCurSubDir = pFindData->m_pCurDir->GetNextSubDir(pFindData->m_pCurSubDir);
				if (pFindData->m_pCurSubDir == LTNULL)
				{
					dfree(pInfo->m_pInternal);
					pInfo->m_pInternal = LTNULL;
					return 0;
				}
			}
		}

		// is this a resource item
		if (pFindData->m_pCurItm != LTNULL)
		{
			strncpy(pInfo->m_Name, pFindData->m_pCurItm->GetName(), sizeof(pInfo->m_Name)-4);
			pTree->m_pRezMgr->TypeToStr(pFindData->m_pCurItm->GetType(),sItemType);
			strcat(pInfo->m_Name, ".");
			strcat(pInfo->m_Name, sItemType);
			pInfo->m_Date = pFindData->m_pCurItm->GetTime();
			pInfo->m_Type = FILE_TYPE;
			pInfo->m_Size = pFindData->m_pCurItm->GetSize();
		}

		// is this a sub directory
		else if (pFindData->m_pCurSubDir != LTNULL)
		{
			strncpy(pInfo->m_Name, pFindData->m_pCurSubDir->GetDirName(), sizeof(pInfo->m_Name)-1);
			pInfo->m_Date = pFindData->m_pCurSubDir->GetTime();
			pInfo->m_Type = DIRECTORY_TYPE;
			pInfo->m_Size = 0;
		}

		else
		{
			return 0; // THIS SHOULD NEVER HAPPEN!
		}

		return 1;
	}
}


#define SAVEBUFSIZE 1024*16

// Save the contents of a steam to a file
// returns 1 if successful 0 if an error occured
int df_Save(DStream *hFile, char *pName)
{
	unsigned char* pSaveBuf;
	uint32 nBytesSaved;
	uint32 nAmountToRead, fileLen;
	FILE* pSaveFile;

	if(!hFile || hFile->ErrorStatus() != LT_OK)
		return 0;

	// open the save file for writing
	pSaveFile = fopen(pName, "wb");
	if (pSaveFile == LTNULL) return 0;

	// allocate memory for a temp buffer
	pSaveBuf = new uint8[SAVEBUFSIZE];
	if (pSaveBuf == LTNULL)
	{
		fclose(pSaveFile);
		return 0;
	}

	// set to the start of the stream
	hFile->SeekTo(0);

	// initialize number of bytes saved
	nBytesSaved = 0;

	// loop to copy entire file
	hFile->GetLen(&fileLen);
	while (nBytesSaved < fileLen)
	{
		// figure out how much data to read into the buffer
		nAmountToRead = fileLen - nBytesSaved;
		if (nAmountToRead > SAVEBUFSIZE) nAmountToRead = SAVEBUFSIZE;

		// read data from the stream
		hFile->Read(pSaveBuf, nAmountToRead);
		if (hFile->ErrorStatus() != LT_OK) break;

		// write out data to the save file and increment save counter
		if (fwrite(pSaveBuf, nAmountToRead, 1, pSaveFile) != 1) break;
		else nBytesSaved += nAmountToRead;
	}

	// clean up temp buffer
	delete [] pSaveBuf;

	// close the save file
	fclose(pSaveFile);

	// return correct success or fail status
	if (nBytesSaved != fileLen) return 0;
	else return 1;
}
