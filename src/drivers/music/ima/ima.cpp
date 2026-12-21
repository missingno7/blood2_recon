//------------------------------------------------------------------------------------------------
// ima.cpp -- LithTech music driver for the Microsoft Interactive Music Architecture (ima.dll)
//
// RECOVERED: original file C:\proj\de\build\ima\ima.cpp (ASSERT __FILE__ of the May-1998 DirectEngine
// dev pack DEBUG ima.dll, build/engine_evidence/os_ltdev/image/ima.dll 0x128e..0x208a; ASSERT line
// numbers 57..485, MusicDLLSetup at line 568). Function order, statement order and local variables
// from that build; release form (Oct 1998) from assets/b2.1/ima.dll 0x1000..0x19ff (identical in
// Blood II 2.0, LithTech SDK 24.2a and Shogo 2.x).
// ORIGINAL names: MusicDLLSetup (export), the string literals. OURS: the ima_* function names (the
// pattern of the sibling driver cdaudio.dll, whose symbols name its slots cdaudio_Init,
// cdaudio_CreateSong, ... -- build/candidates/shogo_linux/symbols/cdaudio.dll.nm.txt), globals,
// locals, comments.
// Provenance: DEBUG_BUILD_GUIDED for every function; release-only deltas marked "Release delta".
// Third-party: the IMA engine itself (IMUSIC25/MSYNTH25/IMRT25) stays external (ImaMgr wraps it).
//------------------------------------------------------------------------------------------------
#include "ImaMgr.h"
// OURS: JukeBox.h uses the driver-local Dynarray.h reconstruction for the
// inline constructor scheduling difference noted there (see Dynarray.h for evidence).
#include "JukeBox.h"
#include "musicmgr.h"
#include "client_de.h"


static void		ima_Term();
static DBOOL	ima_PlayList(void *pPlayList, void *pTransition, DBOOL bLoop, DWORD dwBoundaryFlags);
static DWORD	ima_ConvertBoundaryFlags(DWORD dwBoundaryFlags);
static void		ima_OnSectionEnded(void *pSection);
static void		ima_OnMotifEnded(void *pMotif);


CImaMgr			g_ImaMgr;
static CJukeBox	g_JukeBox;
SMusicMgr		*g_pMusicMgr;
DBOOL			g_bMusicPaused;


static void ima_Term()
{
	g_pMusicMgr = NULL;
	g_ImaMgr.Term();
	g_JukeBox.Term();
}


static DBOOL ima_Init(SMusicMgr *pMusicMgr)
{
	ASSERT(pMusicMgr);
	ASSERT(pMusicMgr->m_hWnd);
	if(!pMusicMgr || !pMusicMgr->m_hWnd)
		return FALSE;

	ima_Term();

	pMusicMgr->m_bValid = FALSE;

	if(!g_ImaMgr.Init(pMusicMgr->m_hWnd, TRUE, ima_OnSectionEnded, ima_OnMotifEnded))
	{
		pMusicMgr->ConsolePrint("IMA:  Unable to initialize.");
		return FALSE;
	}

	g_pMusicMgr = pMusicMgr;
	pMusicMgr->m_ulCaps = MUSIC_VOLUMECONTROL | MUSIC_INSTRUMENTSET | MUSIC_MOTIFSAVAIL;
	g_pMusicMgr->m_bValid = TRUE;
	g_pMusicMgr->m_bEnabled = TRUE;
	g_bMusicPaused = FALSE;

	return TRUE;
}


static DBOOL ima_SetDataDirectory(char *pszDataDir)
{
	ASSERT(pszDataDir);

	if(!g_pMusicMgr)
		return FALSE;

	return g_ImaMgr.SetDataDirectory(pszDataDir);
}


static DBOOL ima_InitInstruments(char *pszDLSFile, char *pszStyleFile)
{
	ASSERT(pszDLSFile);
	ASSERT(*pszDLSFile);
	ASSERT(pszStyleFile);
	ASSERT(*pszStyleFile);
	if(!pszDLSFile || !pszStyleFile)
		return FALSE;

	if(!g_pMusicMgr)
		return FALSE;

	if(!g_ImaMgr.InitInstruments(pszDLSFile, pszStyleFile))
	{
		g_pMusicMgr->ConsolePrint("IMA:  Invalid instrument files.");
		return FALSE;
	}

	return TRUE;
}


static void* ima_CreateSong(char *pszFileName)
{
	CSection *pSection;

	pSection = NULL;

	ASSERT(pszFileName);
	ASSERT(*pszFileName);
	if(!pszFileName)
		return NULL;

	if(!g_pMusicMgr)
		return NULL;

	pSection = g_ImaMgr.LoadSection(pszFileName);
	if(!pSection)
		g_pMusicMgr->ConsolePrint("IMA:  Could not load song, %s", pszFileName);

	return pSection;
}


static void* ima_GetSong(char *pszFileName)
{
	ASSERT(pszFileName);
	ASSERT(*pszFileName);
	if(!pszFileName)
		return NULL;

	if(!g_pMusicMgr)
		return NULL;

	return g_ImaMgr.GetSection(pszFileName);
}


// Songs are owned by the manager (freed by DestroyAllSongs / Term).
static void ima_DestroySong(void *pSong)
{
}


static DBOOL ima_PlayBreak(void *pSong, DWORD dwBoundaryFlags)
{
	ASSERT(g_ImaMgr.IsInitialized());
	ASSERT(pSong);
	if(!g_ImaMgr.IsInitialized() || !pSong)
		return FALSE;

	if(!g_pMusicMgr)
		return FALSE;

	if(!g_pMusicMgr->m_bEnabled)
		return TRUE;

	if(!g_ImaMgr.SetCurSection((CSection*)pSong))
		return FALSE;

	return g_ImaMgr.PlaySection(NULL, FALSE, ima_ConvertBoundaryFlags(dwBoundaryFlags));
}


static DWORD ima_ConvertBoundaryFlags(DWORD dwBoundaryFlags)
{
	switch(dwBoundaryFlags)
	{
		case MUSIC_IMMEDIATE:	return IMA_BOUNDARY_IMMEDIATE;
		case MUSIC_NEXTMEASURE:	return IMA_BOUNDARY_MEASURE;
		case MUSIC_NEXTSONG:	return IMA_BOUNDARY_SECTION;
		case MUSIC_QUEUE:		return IMA_BOUNDARY_QUEUE;
		default:				return IMA_BOUNDARY_IMMEDIATE;
	}
}


static void* ima_CreatePlayList(char *pszPlayListName)
{
	ASSERT(pszPlayListName);
	ASSERT(*pszPlayListName);
	if(!pszPlayListName)
		return NULL;

	if(!g_pMusicMgr)
		return NULL;

	return g_JukeBox.AddPlayList(pszPlayListName);
}


static void* ima_GetPlayList(char *pszPlayListName)
{
	ASSERT(pszPlayListName);
	ASSERT(*pszPlayListName);
	if(!pszPlayListName)
		return NULL;

	if(!g_pMusicMgr)
		return NULL;

	return g_JukeBox.GetPlayList(pszPlayListName);
}


static DBOOL ima_AddSongToList(void *pPlayList, void *pSong)
{
	ASSERT(pPlayList);
	ASSERT(pSong);
	if(!pPlayList || !pSong)
		return FALSE;

	if(!g_pMusicMgr)
		return FALSE;

	return ((CPlayList*)pPlayList)->AddSong(pSong, (DWORD)-1);
}


// Always returns NULL (CPlayList::GetSong takes its output by value).
static void* ima_GetSongFromList(void *pPlayList, DWORD dwIndex)
{
	void *pSong;

	pSong = NULL;

	ASSERT(pPlayList);
	if(!pPlayList)
		return NULL;

	if(!g_pMusicMgr)
		return NULL;

	if(((CPlayList*)pPlayList)->GetSong(dwIndex, pSong))
		return pSong;
	else
		return NULL;
}


static void ima_RemoveList(void *pPlayList)
{
	ASSERT(pPlayList);
	if(!pPlayList)
		return;

	if(!g_pMusicMgr)
		return;

	g_JukeBox.RemovePlayList((CPlayList*)pPlayList);
}


// Release delta: the song is only started when the music is not paused.
static DBOOL ima_PlayList(void *pPlayList, void *pTransition, DBOOL bLoop, DWORD dwBoundaryFlags)
{
	CPlayList *pList;
	void *pSong;
	DBOOL bRet;

	ASSERT(g_ImaMgr.IsInitialized());
	if(!g_ImaMgr.IsInitialized())
		return FALSE;

	ASSERT(pPlayList);
	if(!pPlayList)
		return FALSE;

	if(!g_pMusicMgr)
		return FALSE;

	pList = (CPlayList*)pPlayList;
	if(!pList->GetNumSongs())
		return FALSE;

	pList->SetCurSong(0);
	pList->SetLooping(bLoop);

	pSong = pList->GetCurSongData();
	ASSERT(pSong);
	if(!pSong)
		return FALSE;

	bRet = FALSE;
	g_JukeBox.SetCurPlayList(pList);

	if(pTransition)
	{
		pList->SetCurSong(pList->GetNumSongs() - 1);
		g_ImaMgr.SetCurSection((CSection*)pTransition);
		if(g_pMusicMgr->m_bEnabled && !g_bMusicPaused)
			bRet = g_ImaMgr.PlaySection(NULL, FALSE, ima_ConvertBoundaryFlags(dwBoundaryFlags));
	}
	else
	{
		g_ImaMgr.SetCurSection((CSection*)pSong);
		if(g_pMusicMgr->m_bEnabled && !g_bMusicPaused)
			bRet = g_ImaMgr.PlaySection(NULL, FALSE, ima_ConvertBoundaryFlags(dwBoundaryFlags));
	}

	return bRet;
}


// Release delta: the engine is stopped before the current play list / section are forgotten.
static void ima_Stop(DWORD dwBoundaryFlags)
{
	ASSERT(g_ImaMgr.IsInitialized());
	if(!g_ImaMgr.IsInitialized())
		return;

	if(!g_pMusicMgr)
		return;

	g_ImaMgr.Stop(ima_ConvertBoundaryFlags(dwBoundaryFlags));
	g_JukeBox.SetCurPlayList(NULL);
	g_ImaMgr.SetCurSection(NULL);
	g_bMusicPaused = FALSE;
}


static DBOOL ima_Pause(DWORD dwBoundaryFlags)
{
	ASSERT(g_ImaMgr.IsInitialized());
	if(!g_ImaMgr.IsInitialized())
		return FALSE;

	if(!g_pMusicMgr)
		return FALSE;

	g_bMusicPaused = TRUE;
	return g_ImaMgr.Stop(ima_ConvertBoundaryFlags(dwBoundaryFlags));
}


static DBOOL ima_Resume()
{
	ASSERT(g_ImaMgr.IsInitialized());
	if(!g_ImaMgr.IsInitialized())
		return FALSE;

	if(!g_pMusicMgr || !g_pMusicMgr->m_bEnabled)
		return FALSE;

	if(!g_ImaMgr.GetCurSection())
		return FALSE;

	g_bMusicPaused = FALSE;
	return g_ImaMgr.PlaySection(NULL, FALSE, IMA_BOUNDARY_IMMEDIATE);
}


// Release delta: no motif while the music is paused.
static DBOOL ima_PlayMotif(char *pszMotifName, DBOOL bLoop)
{
	ASSERT(g_ImaMgr.IsInitialized());
	ASSERT(pszMotifName);
	ASSERT(*pszMotifName);

	if(g_ImaMgr.IsInitialized() && g_pMusicMgr && pszMotifName && g_ImaMgr.IsSectionPlaying() && !g_bMusicPaused)
	{
		if(g_pMusicMgr->m_bEnabled)
		{
			if(!g_ImaMgr.PlayMotif(pszMotifName, bLoop))
			{
				g_pMusicMgr->ConsolePrint("IMA:  Could not play motif, %s", pszMotifName);
				return FALSE;
			}
		}

		return TRUE;
	}

	return FALSE;
}


static DBOOL ima_StopMotif(char *pszMotifName)
{
	ASSERT(g_ImaMgr.IsInitialized());
	if(!g_ImaMgr.IsInitialized())
		return FALSE;

	if(!g_pMusicMgr)
		return FALSE;

	ASSERT(pszMotifName);
	ASSERT(*pszMotifName);
	if(!pszMotifName)
		return FALSE;

	return g_ImaMgr.StopMotif(pszMotifName);
}


static void ima_DestroyAllSongs()
{
	ASSERT(g_ImaMgr.IsInitialized());
	if(!g_ImaMgr.IsInitialized())
		return;

	if(!g_pMusicMgr)
		return;

	ima_Stop(MUSIC_IMMEDIATE);
	g_JukeBox.Term();
	g_ImaMgr.DestroyAllMotifs();
	g_ImaMgr.DestroyAllSections();
}


static unsigned short ima_GetVolume()
{
	ASSERT(g_ImaMgr.IsInitialized());
	if(!g_ImaMgr.IsInitialized())
		return 0;

	if(!g_pMusicMgr)
		return 0;

	return g_ImaMgr.GetVolume();
}


static void ima_SetVolume(unsigned short wVolume)
{
	ASSERT(g_ImaMgr.IsInitialized());
	if(!g_ImaMgr.IsInitialized())
		return;

	if(!g_pMusicMgr)
		return;

	g_ImaMgr.SetVolume(wVolume);
}


// ImaMgr callback: a section without the loop flag ended -> next song of the current play list.
static void ima_OnSectionEnded(void *pSection)
{
	CPlayList *pList;
	DWORD dwCurSong;
	void *pSong;

	if(!g_pMusicMgr)
		return;

	pList = g_JukeBox.GetCurPlayList();
	if(!pList)
		return;

	if(g_bMusicPaused)
		return;

	dwCurSong = pList->GetCurSong();
	dwCurSong++;
	if(!pList->SetCurSong(dwCurSong))
	{
		if(pList->GetLooping())
			ima_PlayList(pList, NULL, TRUE, MUSIC_QUEUE);
		else
			g_JukeBox.SetCurPlayList(NULL);

		return;
	}

	pSong = pList->GetCurSongData();
	if(!pSong)
	{
		g_JukeBox.SetCurPlayList(NULL);
		return;
	}

	g_ImaMgr.SetCurSection((CSection*)pSong);
	if(g_pMusicMgr->m_bEnabled)
		g_ImaMgr.PlaySection(NULL, FALSE, IMA_BOUNDARY_QUEUE);
}


// ImaMgr callback: a motif ended (nothing to do).
static void ima_OnMotifEnded(void *pMotif)
{
}


extern "C" __declspec(dllexport) void MusicDLLSetup(SMusicMgr *pMusicMgr)
{
	ASSERT(pMusicMgr);

	pMusicMgr->Init = ima_Init;
	pMusicMgr->Term = ima_Term;
	pMusicMgr->SetDataDirectory = ima_SetDataDirectory;
	pMusicMgr->InitInstruments = ima_InitInstruments;
	pMusicMgr->CreateSong = ima_CreateSong;
	pMusicMgr->GetSong = ima_GetSong;
	pMusicMgr->DestroySong = ima_DestroySong;
	pMusicMgr->PlayBreak = ima_PlayBreak;
	pMusicMgr->CreatePlayList = ima_CreatePlayList;
	pMusicMgr->GetPlayList = ima_GetPlayList;
	pMusicMgr->AddSongToList = ima_AddSongToList;
	pMusicMgr->GetSongFromList = ima_GetSongFromList;
	pMusicMgr->RemoveList = ima_RemoveList;
	pMusicMgr->PlayList = ima_PlayList;
	pMusicMgr->PlayMotif = ima_PlayMotif;
	pMusicMgr->StopMotif = ima_StopMotif;
	pMusicMgr->DestroyAllSongs = ima_DestroyAllSongs;
	pMusicMgr->Stop = ima_Stop;
	pMusicMgr->Pause = ima_Pause;
	pMusicMgr->Resume = ima_Resume;
	pMusicMgr->GetVolume = ima_GetVolume;
	pMusicMgr->SetVolume = ima_SetVolume;
}
