// Playlists and the current playlist for the LithTech music drivers.
// Original file C:\proj\de\build\ima\JukeBox.h, named by debug ima.dll assertions.
// Shogo Linux and Mac supply the class and method names. Members are named here.
// OURS: GetCurPlayList, GetCurSongData, and GetLooping.
// Reconstructed source, not original Monolith source.
#ifndef __JUKEBOX_H__
#define __JUKEBOX_H__

	#include "basetypes_de.h"
	#include "dlink.h"
	#include "Dynarray.h"


	class CPlayList
	{
	public:

						CPlayList();

						~CPlayList();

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
		char			m_szName[256];
		CMoArray<void*>	m_Songs;
		DWORD			m_dwCurSong;
		BOOL			m_bLooping;
		DWORD			m_dwReserved;		// Cleared on initialization. Its role is unknown.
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

		DLink			m_Head;
		CPlayList		*m_pCurPlayList;
	};


	inline CPlayList::CPlayList()
	{
		m_Link.m_pData = this;
		m_dwCurSong = (DWORD)-1;
		m_bLooping = FALSE;
		m_dwReserved = 0;
	}

	inline CPlayList::~CPlayList()
	{
		Term();
	}


#endif  // __JUKEBOX_H__
