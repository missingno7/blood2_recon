// Shared engine and DLL interface for the music driver.
// Original file name unknown. Related source: Jupiter and AVP2-Reconstructed musicmgr.h.
// Shogo cdaudio symbols name SMusicMgr_t and show its byte-sized DBOOL parameters.
// OURS: layout declarations from Blood II MusicDLLSetup and its callers.
// Reconstructed source, not original Monolith source.
#ifndef __MUSICMGR_H__
#define __MUSICMGR_H__

	#include "basetypes_de.h"


	// Caps bits (descendant names; ima.dll sets all three = 7).
	#define MUSIC_VOLUMECONTROL		0x0001
	#define MUSIC_INSTRUMENTSET		0x0002
	#define MUSIC_MOTIFSAVAIL		0x0004


	typedef struct SMusicMgr_t
	{
		DBOOL			(*Init)(struct SMusicMgr_t *pMusicMgr);
		void			(*Term)();
		DBOOL			(*SetDataDirectory)(char *szDataDir);
		DBOOL			(*InitInstruments)(char *szDLSFile, char *szStyleFile);
		void*			(*CreateSong)(char *pFileName);
		void*			(*GetSong)(char *pFileName);
		void			(*DestroySong)(void *pSong);
		DBOOL			(*PlayBreak)(void *pSong, unsigned long dwPlayBoundaryFlags);
		void*			(*CreatePlayList)(char *szPlayListName);
		void*			(*GetPlayList)(char *szPlayListName);
		DBOOL			(*AddSongToList)(void *pPlayList, void *pSong);
		void*			(*GetSongFromList)(void *pPlayList, unsigned long dwIndex);
		void			(*RemoveList)(void *pPlayList);
		DBOOL			(*PlayList)(void *pPlayList, void *pTransition, DBOOL bLoop, unsigned long dwPlayBoundaryFlags);
		DBOOL			(*PlayMotif)(char *szMotifName, DBOOL bLoop);
		DBOOL			(*StopMotif)(char *szMotifName);
		void			(*DestroyAllSongs)();
		void			(*Stop)(unsigned long dwPlayBoundaryFlags);
		DBOOL			(*Pause)(unsigned long dwPlayBoundaryFlags);
		DBOOL			(*Resume)();
		unsigned short	(*GetVolume)();
		void			(*SetVolume)(unsigned short vol);

		void			(*ConsolePrint)(char *pMsg, ...);							// Set by the application.

		DBOOL			m_bValid;			// Set by the driver.
		DBOOL			m_bEnabled;			// The driver enables it. The application can clear it.
		void			*m_hWnd;			// Set by the application.
		void			*m_hInstance;		// Set by the application.
		unsigned long	m_ulCaps;			// Set by the driver.
	} SMusicMgr;

	typedef void (*MusicDLLSetupFn)(SMusicMgr *pMusicMgr);


// Results of music_InitDriver. Names from Jupiter's musicdriver_status.
#define MUSICDRIVER_OK				0
#define MUSICDRIVER_CANTLOADLIBRARY	1
#define MUSICDRIVER_INVALIDDLL		2
#define MUSICDRIVER_INVALIDOPTIONS	3

#endif  // __MUSICMGR_H__
