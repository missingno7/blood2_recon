//------------------------------------------------------------------------------------------------
// musicmgr.h -- LithTech 1.0 music driver interface (SMusicMgr), as used by Blood II 2.x
//
// OURS (layout recovered): the LT1 header is not available. Slot order and field offsets are
// proven by MusicDLLSetup of assets/b2.1/ima.dll (stores at +0x00..+0x54) and the field uses in
// ima.cpp (ConsolePrint +0x58, m_bValid +0x5c, m_bEnabled +0x5d, m_hWnd +0x60, m_ulCaps +0x68);
// member names and comments follow the descendant header (Jupiter / Talon musicmgr.h,
// assets/external/gh_avp2_recon/include/musicmgr.h: same order and offsets, LTBOOL there = DBOOL
// (char) here). The struct tag SMusicMgr_t is ORIGINAL (manglings cdaudio_Init__FP11SMusicMgr_t and
// cdaudio_PlayList__FPvT0cUl of the sibling LT1 driver in build/candidates/shogo_linux|shogo_mac
// symbols also confirm the DBOOL = char parameters). Location of the original header unknown
// (file name from the descendant).
// Provenance: SIBLING_SOURCE_GUIDED (names) + BINARY_DECOMPILED (layout).
//------------------------------------------------------------------------------------------------
#ifndef __MUSICMGR_H__
#define __MUSICMGR_H__

	#include "basetypes_de.h"


	// Caps bits (descendant names; ima.dll sets all three = 7).
	#define MUSIC_VOLUMECONTROL		0x0001
	#define MUSIC_INSTRUMENTSET		0x0002
	#define MUSIC_MOTIFSAVAIL		0x0004


	typedef struct SMusicMgr_t
	{
		DBOOL			(*Init)(struct SMusicMgr_t *pMusicMgr);						// +0x00
		void			(*Term)();													// +0x04
		DBOOL			(*SetDataDirectory)(char *szDataDir);						// +0x08
		DBOOL			(*InitInstruments)(char *szDLSFile, char *szStyleFile);		// +0x0c
		void*			(*CreateSong)(char *pFileName);								// +0x10
		void*			(*GetSong)(char *pFileName);								// +0x14
		void			(*DestroySong)(void *pSong);								// +0x18
		DBOOL			(*PlayBreak)(void *pSong, unsigned long dwPlayBoundaryFlags);	// +0x1c
		void*			(*CreatePlayList)(char *szPlayListName);					// +0x20
		void*			(*GetPlayList)(char *szPlayListName);						// +0x24
		DBOOL			(*AddSongToList)(void *pPlayList, void *pSong);				// +0x28
		void*			(*GetSongFromList)(void *pPlayList, unsigned long dwIndex);	// +0x2c
		void			(*RemoveList)(void *pPlayList);								// +0x30
		DBOOL			(*PlayList)(void *pPlayList, void *pTransition, DBOOL bLoop, unsigned long dwPlayBoundaryFlags);	// +0x34
		DBOOL			(*PlayMotif)(char *szMotifName, DBOOL bLoop);				// +0x38
		DBOOL			(*StopMotif)(char *szMotifName);							// +0x3c
		void			(*DestroyAllSongs)();										// +0x40
		void			(*Stop)(unsigned long dwPlayBoundaryFlags);					// +0x44
		DBOOL			(*Pause)(unsigned long dwPlayBoundaryFlags);				// +0x48
		DBOOL			(*Resume)();												// +0x4c
		unsigned short	(*GetVolume)();												// +0x50
		void			(*SetVolume)(unsigned short vol);							// +0x54

		void			(*ConsolePrint)(char *pMsg, ...);							// +0x58, set by the app

		DBOOL			m_bValid;			// +0x5c, set by the dll
		DBOOL			m_bEnabled;			// +0x5d, set to 1 by the dll, app may clear it
		void			*m_hWnd;			// +0x60, set by the app
		void			*m_hInstance;		// +0x64, set by the app
		unsigned long	m_ulCaps;			// +0x68, set by the dll
	} SMusicMgr;

	typedef void (*MusicDLLSetupFn)(SMusicMgr *pMusicMgr);


#endif  // __MUSICMGR_H__
