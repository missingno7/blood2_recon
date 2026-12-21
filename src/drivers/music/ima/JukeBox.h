//------------------------------------------------------------------------------------------------
// JukeBox.h -- play lists of the LithTech music drivers (CJukeBox / CPlayList)
//
// RECOVERED: original file C:\proj\de\build\ima\JukeBox.h (ASSERT __FILE__ of the May-1998 DEBUG
// ima.dll, inline functions 0x2960 AddPlayList line 117, 0x2ae0 RemovePlayList line 138, 0x2b70
// GetPlayList line 155). Class and method names CJukeBox, CPlayList, Init, Term, AddPlayList,
// GetPlayList, RemovePlayList, SetCurPlayList, GetName, AddSong, GetSong, GetNumSongs, GetCurSong,
// SetCurSong, SetLooping are ORIGINAL (symbols of the same header compiled into the Shogo Linux
// cdaudio.dll and the Shogo Mac binary, build/candidates/shogo_linux|shogo_mac/symbols); parameter
// types from their manglings (AddSong(void*, unsigned long), GetSong(unsigned long, void*)).
// OURS: member variable names, GetCurPlayList / GetCurSongData / GetLooping names, comments.
// Release layout (Oct 1998, assets/b2.1/ima.dll): CPlayList 0x124 bytes, the debug build's MFC
// CString name became char[256]; the list links use the released AppHeaders dlink.h (DLink
// {m_pPrev, m_pNext, m_pData}); Blood II 1.0's ima.dll was built against a DLink with the two link
// fields swapped (see LOG_ima.md).
// Provenance: DEBUG_BUILD_GUIDED + SIBLING_SOURCE_GUIDED (names) + BINARY_DECOMPILED (release layout).
//------------------------------------------------------------------------------------------------
#ifndef __JUKEBOX_H__
#define __JUKEBOX_H__

	#include "basetypes_de.h"
	#include "dlink.h"
	#include "Dynarray.h"


	class CPlayList
	{
	public:

						CPlayList()
						{
							m_Link.m_pData = this;
							m_dwCurSong = (DWORD)-1;
							m_bLooping = FALSE;
							m_dwReserved = 0;
						}

						~CPlayList() { Term(); }

		BOOL			Init(char *pszName)
		{
			if(!pszName)
				return FALSE;

			strcpy(m_szName, pszName);
			m_dwCurSong = 0;
			m_Songs.Term();
			m_bLooping = FALSE;
			m_dwReserved = 0;
			return TRUE;
		}

		void			Term()
		{
			m_szName[0] = 0;
			m_dwCurSong = 0;
			m_Songs.Term();
		}

		char*			GetName()		{ return m_szName; }

		BOOL			AddSong(void *pSong, DWORD dwIndex)
		{
			if(dwIndex == (DWORD)-1)
				return m_Songs.Append(pSong);
			else
				return m_Songs.Insert(dwIndex, pSong);
		}

		// Original bug: pSong is passed by value, the caller never receives the song.
		BOOL			GetSong(DWORD dwIndex, void *pSong)
		{
			if(dwIndex >= GetNumSongs())
				return FALSE;

			pSong = m_Songs[dwIndex];
			return TRUE;
		}

		DWORD			GetNumSongs()	{ return m_Songs.GetSize(); }

		BOOL			SetCurSong(DWORD dwIndex)
		{
			if(dwIndex >= GetNumSongs())
				return FALSE;

			m_dwCurSong = dwIndex;
			return TRUE;
		}

		DWORD			GetCurSong()		{ return m_dwCurSong; }
		void*			GetCurSongData()	{ return m_Songs[m_dwCurSong]; }

		void			SetLooping(BOOL bLoop)	{ m_bLooping = bLoop; }
		BOOL			GetLooping()			{ return m_bLooping; }

	public:

		DLink			m_Link;				// +0x00 (m_pData = this)
		char			m_szName[256];		// +0x0c
		CMoArray<void*>	m_Songs;			// +0x10c
		DWORD			m_dwCurSong;		// +0x118
		BOOL			m_bLooping;			// +0x11c
		DWORD			m_dwReserved;		// +0x120 (zeroed, never read)
	};


	class CJukeBox
	{
	public:

						CJukeBox()
						{
							dl_TieOff(&m_Head);
							m_pCurPlayList = NULL;
						}

						~CJukeBox() { Term(); }

		void			Term()
		{
			DLink *pCur, *pNext;

			pCur = m_Head.m_pNext;
			while(pCur != &m_Head)
			{
				pNext = pCur->m_pNext;
				dl_Remove(pCur);

				if(pCur->m_pData)
					delete (CPlayList*)pCur->m_pData;

				pCur = pNext;
			}

			dl_TieOff(&m_Head);
			m_pCurPlayList = NULL;
		}

		// Residue: instruction scheduling inside the inlined CMoArray ctor (LOG_ima.md).
		CPlayList*		AddPlayList(char *pszName)
		{
			CPlayList *pList;

			ASSERT(pszName);
			if(!pszName)
				return NULL;

			pList = new CPlayList;
			if(!pList)
				return NULL;

			if(!pList->Init(pszName))
			{
				delete pList;
				return NULL;
			}

			dl_Insert(&m_Head, &pList->m_Link);
			return pList;
		}

		void			RemovePlayList(CPlayList *pList)
		{
			ASSERT(pList);
			if(!pList)
				return;

			dl_Remove(&pList->m_Link);
			delete pList;
		}

		CPlayList*		GetPlayList(char *pszName)
		{
			DLink *pCur;
			CPlayList *pList;

			pCur = m_Head.m_pNext;
			while(pCur != &m_Head)
			{
				pList = (CPlayList*)pCur->m_pData;
				ASSERT(pList);

				if(strcmp(pList->GetName(), pszName) == 0)
					return pList;

				pCur = pCur->m_pNext;
			}

			return NULL;
		}

		BOOL			SetCurPlayList(CPlayList *pList)	{ m_pCurPlayList = pList; return TRUE; }
		CPlayList*		GetCurPlayList()					{ return m_pCurPlayList; }

	public:

		DLink			m_Head;				// +0x00
		CPlayList		*m_pCurPlayList;	// +0x0c
	};


#endif  // __JUKEBOX_H__
