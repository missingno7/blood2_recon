//------------------------------------------------------------------------------------------------
// ImaMgr.cpp -- Monolith IMA manager: engine setup, sections (songs), motifs, instruments
//
// RECOVERED: original file C:\proj\imamgr\ImaMgr.cpp (ASSERT __FILE__ strings of the May-1998
// DEBUG ima.dll, build/engine_evidence/os_ltdev/image/ima.dll 0x25e30..0x27100); function order
// and statement order from that build; release form (Oct 1998, Blood II 2.x / LithTech 1.0 SDK
// 24.2a, identical bytes) from assets/b2.1/ima.dll 0x1d50..0x2980 (+ sink 0x29b0..0x2b30).
// OURS: all names (functions, members, globals, locals) unless stated; comments.
// Provenance per function: DEBUG_BUILD_GUIDED unless marked BINARY_DECOMPILED (release-only code).
//------------------------------------------------------------------------------------------------
#include "ImaMgr.h"


// Globals (names ours). g_pAAEngine / g_pAASynth were globals in the debug build too.
HINSTANCE	g_hIMRTDLL;						// 0x100106f4
IAAEngine	*g_pAAEngine;					// 0x100106f8
IAASynth	*g_pAASynth;					// 0x100106fc
HINSTANCE	g_hIMRTDLLCached;				// 0x10010700

extern "C" const IID IID_IAAMIDIOut		= {0xbce4cc43, 0x2f1a, 0x11cf, {0xbf, 0x16, 0x00, 0xaa, 0x00, 0xc0, 0x81, 0x46}};
extern "C" const IID IID_IAARealTime2	= {0xbce4cc44, 0x2f1a, 0x11cf, {0xbf, 0x16, 0x00, 0xaa, 0x00, 0xc0, 0x81, 0x46}};
extern "C" const IID IID_IAANotifySink	= {0xbce4cc45, 0x2f1a, 0x11cf, {0xbf, 0x16, 0x00, 0xaa, 0x00, 0xc0, 0x81, 0x46}};


// BINARY_DECOMPILED: release-only. The debug build imported IMUSIC25!_MusicEngineSimpleInitNT@12;
// the release carries this local version of the same algorithm (IMUSIC25 0x35450066 does the same
// IMRT25 GetProcAddress sequence) without the MIDI-out setup and without engine sharing. The
// _AllocAAMIDIOut@4 pointer is fetched and checked but never called. Name ours (= the IMA export).
HRESULT __stdcall MusicEngineSimpleInitNT(IAAEngine **ppEngine, IAANotifySink *pNotifySink, IAALoader *pLoader)
{
	AllocAARealTimeFn	pfnAllocRealTime;
	AllocAAClockFn		pfnAllocClock;
	AllocAAMIDIOutFn	pfnAllocMIDIOut;
	IAARealTime			*pRealTime;
	IAAClock			*pClock;
	IUnknown			*pMIDIOut;
	IUnknown			*pUnknown;
	HRESULT				hr;

	if(!ppEngine)
		return E_POINTER;

	g_hIMRTDLL = g_hIMRTDLLCached;
	if(!g_hIMRTDLL)
	{
		g_hIMRTDLLCached = g_hIMRTDLL = LoadLibrary("IMRT25");
		if(!g_hIMRTDLL)
			return E_FAIL;
	}

	pfnAllocRealTime = (AllocAARealTimeFn)GetProcAddress(g_hIMRTDLL, "_AllocAARealTime@4");
	pfnAllocClock = (AllocAAClockFn)GetProcAddress(g_hIMRTDLL, "_AllocAAClock@4");
	pfnAllocMIDIOut = (AllocAAMIDIOutFn)GetProcAddress(g_hIMRTDLL, "_AllocAAMIDIOut@4");
	if(!pfnAllocRealTime || !pfnAllocClock || !pfnAllocMIDIOut)
		return E_FAIL;

	if(!*ppEngine)
	{
		hr = AllocAAEngine2(ppEngine, pLoader);
		if(FAILED(hr))
			return hr;
	}

	hr = pfnAllocRealTime(&pRealTime);
	if(FAILED(hr))
	{
		(*ppEngine)->Release();
		return hr;
	}

	hr = pfnAllocClock(&pClock);
	if(FAILED(hr))
	{
		(*ppEngine)->Release();
		pRealTime->Release();
		return hr;
	}

	pRealTime->SetClock(pClock);
	pClock->Release();

	(*ppEngine)->SetRealTime(pRealTime);

	pRealTime->QueryInterface(IID_IAAMIDIOut, (void**)&pMIDIOut);
	(*ppEngine)->SetMIDIOut(pMIDIOut);
	pMIDIOut->Release();

	pRealTime->QueryInterface(IID_IAARealTime2, (void**)&pUnknown);
	pUnknown->Release();

	if(pNotifySink)
		(*ppEngine)->AddNotifySink(pNotifySink);

	pRealTime->Release();
	return S_OK;
}


// Release deltas vs the May-1998 debug build: local MusicEngineSimpleInitNT instead of the IMUSIC25
// import; the SynthesizerSimpleInit result is ignored (debug: release the engine and fail); no
// SetAADebug(5). The notify sink's constructor is called out of line (not inline in the release).
BOOL CImaMgr::Init(void *hWnd, BOOL bInitSynth, ImaNotifyFn pfnSectionEnded, ImaNotifyFn pfnMotifEnded)
{
	IAANotifySink *pSink;
	int i;

	ASSERT(!IsInitialized());
	ASSERT(hWnd);

	Term();

	if(FAILED(MusicEngineSimpleInitNT(&g_pAAEngine, NULL, NULL)))
		return FALSE;

	if(bInitSynth)
		SynthesizerSimpleInit(g_pAAEngine, &g_pAASynth, hWnd);

	for(i=0; i < IMA_MAX_BANDS; i++)
		m_pBands[i] = NULL;

	m_pNotifySink = new CImaNotifySink(this);
	m_pNotifySink->QueryInterface(IID_IAANotifySink, (void**)&pSink);
	if(pSink)
	{
		g_pAAEngine->AddNotifySink(pSink);
		pSink->Release();
	}

	m_hWnd = hWnd;
	m_pfnSectionEnded = pfnSectionEnded;
	m_pfnMotifEnded = pfnMotifEnded;

	return TRUE;
}


BOOL CImaMgr::SetDataDirectory(char *pszDir)
{
	IAALoader *pLoader;

	if(!g_pAAEngine)
		return FALSE;

	if(pszDir)
	{
		if(strlen(pszDir) == 0)
		{
			strcpy(m_szDataDir, ".\\");
		}
		else
		{
			strcpy(m_szDataDir, pszDir);
			if(m_szDataDir[strlen(m_szDataDir) - 1] != '\\')
				sprintf(m_szDataDir, "%s\\", m_szDataDir);
		}

		pLoader = g_pAAEngine->GetLoader();
		if(pLoader)
		{
			pLoader->SetSearchDirectory(m_szDataDir, 0x10000);
			g_pAAEngine->SetLoader(pLoader);
			pLoader->Release();
		}
	}

	return TRUE;
}


void CImaMgr::Term()
{
	int i;

	if(g_pAAEngine)
	{
		DestroyAllSections();
		DestroyAllMotifs();
	}

	for(i=0; i < IMA_MAX_BANDS && m_pBands[i]; i++)
	{
		m_pBands[i]->Unload();
		m_pBands[i]->Release();
		m_pBands[i] = NULL;
	}

	if(m_pDLSCollection)
	{
		g_pAASynth->UnloadDLS(m_pDLSCollection);
		m_pDLSCollection = NULL;
	}

	if(m_pNotifySink)
	{
		m_pNotifySink->Release();
		m_pNotifySink = NULL;
	}

	if(g_pAASynth)
	{
		g_pAASynth->Release();
		g_pAASynth = NULL;
	}

	if(g_pAAEngine)
	{
		g_pAAEngine->Release();
		g_pAAEngine = NULL;
	}

	m_hWnd = NULL;
	m_pCurSection = NULL;
}


void CImaMgr::DestroyAllSections()
{
	GPOS pos;
	CSection *pSection;

	ASSERT(g_pAAEngine);
	g_pAAEngine->Stop(AAF_IMMEDIATE);

	pos = m_Sections.GetHeadPosition();
	while(pos)
	{
		pSection = m_Sections.GetNext(pos);
		ASSERT(pSection && pSection->IsValid());
		delete pSection;
	}

	m_Sections.RemoveAll();
	m_pCurSection = NULL;
}


void CImaMgr::DestroyAllMotifs()
{
	GPOS pos;
	CMotif *pMotif;

	ASSERT(g_pAAEngine);
	g_pAAEngine->Stop(AAF_IMMEDIATE);

	pos = m_Motifs.GetHeadPosition();
	while(pos)
	{
		pMotif = m_Motifs.GetNext(pos);
		ASSERT(pMotif && pMotif->IsValid());
		delete pMotif;
	}

	m_Motifs.RemoveAll();
	m_pCurMotif = NULL;
}


// Release delta: the lookup passes the bare name (GetSection prefixes the data directory itself);
// the debug build looked up the already prefixed CString path.
CSection* CImaMgr::LoadSection(char *pszFileName)
{
	char szPath[256];
	CSection *pSection;

	ASSERT(IsInitialized());
	ASSERT(pszFileName);
	if(!pszFileName)
		return NULL;

	sprintf(szPath, "%s%s", m_szDataDir, pszFileName);

	pSection = GetSection(pszFileName);
	if(pSection)
		return pSection;

	pSection = new CSection;
	ASSERT(pSection);

	if(!pSection->Load(szPath))
	{
		delete pSection;
		return NULL;
	}

	AddSection(pSection);
	return pSection;
}


void CImaMgr::AddSection(CSection *pSection)
{
	ASSERT(IsInitialized());
	ASSERT(pSection && pSection->IsValid());

	m_Sections.AddTail(pSection);
	if(!m_pCurSection)
		m_pCurSection = pSection;
}


CSection* CImaMgr::GetSection(char *pszFileName)
{
	char szPath[256];
	GPOS pos;
	CSection *pSection;

	ASSERT(IsInitialized());
	ASSERT(pszFileName);
	if(!pszFileName)
		return NULL;

	sprintf(szPath, "%s%s", m_szDataDir, pszFileName);

	pos = m_Sections.GetHeadPosition();
	while(pos)
	{
		pSection = m_Sections.GetNext(pos);
		if(_stricmp(pSection->GetName(), szPath) == 0)
			return pSection;
	}

	return NULL;
}


BOOL CImaMgr::PlaySection(char *pszFileName, BOOL bLoop, DWORD dwBoundary)
{
	ASSERT(IsInitialized());

	if(pszFileName)
		m_pCurSection = LoadSection(pszFileName);

	if(!m_pCurSection)
		return FALSE;

	return m_pCurSection->Play(bLoop, dwBoundary);
}


// Release delta (BINARY_DECOMPILED): stops the whole engine (IMMEDIATE, or at the section end for
// IMA_BOUNDARY_SECTION); the debug build stopped only the current section.
BOOL CImaMgr::Stop(DWORD dwBoundary)
{
	DWORD dwFlags;

	ASSERT(IsInitialized());

	if(!m_pCurSection)
		return FALSE;

	if(!g_pAAEngine)
		return FALSE;

	switch(dwBoundary)
	{
		case IMA_BOUNDARY_SECTION:	dwFlags = AAF_SECTION; break;
		default:					dwFlags = AAF_IMMEDIATE; break;
	}

	return SUCCEEDED(g_pAAEngine->Stop(dwFlags));
}


BOOL CImaMgr::InitInstruments(char *pszDLSFile, char *pszStyleFile)
{
	char szPath[256];
	IAAStyle *pStyle;
	IAABand *pBand;
	BOOL bOK;
	int i;

	ASSERT(g_pAAEngine);
	ASSERT(pszDLSFile && strlen(pszDLSFile));

	if(!g_pAASynth)
		return FALSE;

	for(i=0; i < IMA_MAX_BANDS && m_pBands[i]; i++)
	{
		m_pBands[i]->Unload();
		m_pBands[i]->Release();
		m_pBands[i] = NULL;
	}

	if(m_pDLSCollection)
	{
		g_pAASynth->UnloadDLS(m_pDLSCollection);
		m_pDLSCollection = NULL;
	}

	sprintf(szPath, "%s%s", m_szDataDir, pszDLSFile);
	if(FAILED(g_pAASynth->LoadDLS(szPath, &m_pDLSCollection)))
		return FALSE;

	sprintf(szPath, "%s%s", m_szDataDir, pszStyleFile);
	if(FAILED(LoadStyleFile(g_pAAEngine, szPath, &pStyle)))
		return FALSE;

	ASSERT(pStyle);
	if(!pStyle)
		return FALSE;

	pBand = NULL;
	m_pBands[0] = pStyle->GetFirstBand();
	ASSERT(m_pBands[0]);
	if(!m_pBands[0])
	{
		pStyle->Release();
		return FALSE;
	}

	bOK = TRUE;
	i = 0;
	while(m_pBands[i] && bOK && i < IMA_MAX_BANDS)
	{
		if(FAILED(m_pBands[i]->Play(0)))
			bOK = FALSE;

		if(bOK)
		{
			pBand = m_pBands[i];
			i++;
			m_pBands[i] = pStyle->GetNextBand(pBand);
		}
	}

	pStyle->Release();
	return bOK;
}


BOOL CImaMgr::OnSectionEnded(IAASection *pAASection)
{
	GPOS pos;
	CSection *pSection;

	pos = m_Sections.GetHeadPosition();
	while(pos)
	{
		pSection = m_Sections.GetNext(pos);
		ASSERT(pSection);

		if(pSection->GetSection() == pAASection)
		{
			if(pSection->GetLooping())
				return pSection->Play(TRUE, IMA_BOUNDARY_SECTION);
			else if(m_pfnSectionEnded)
				m_pfnSectionEnded(pSection);
		}
	}

	return TRUE;
}


// The debug build traced the name of the started section ("Section:  %s\n"); the release body is
// just "return TRUE" (an empty loop would survive /O2), so the loop is debug-only (form ours).
BOOL CImaMgr::OnSectionStarted(IAASection *pAASection)
{
#ifdef _DEBUG
	GPOS pos;
	CSection *pSection;

	pos = m_Sections.GetHeadPosition();
	while(pos)
	{
		pSection = m_Sections.GetNext(pos);
		ASSERT(pSection);

		if(pSection->GetSection() == pAASection)
			TRACE("Section:  %s\n", pSection->GetName());
	}
#endif

	return TRUE;
}


BOOL CImaMgr::OnMotifEnded(IAAMotif *pAAMotif)
{
	GPOS pos;
	CMotif *pMotif;

	pos = m_Motifs.GetHeadPosition();
	while(pos)
	{
		pMotif = m_Motifs.GetNext(pos);
		ASSERT(pMotif);

		if(pMotif->GetMotif() == pAAMotif)
		{
			if(pMotif->GetLooping())
				return pMotif->Play(TRUE);
			else if(m_pfnMotifEnded)
				m_pfnMotifEnded(pMotif);
		}
	}

	return TRUE;
}


WORD CImaMgr::GetVolume()
{
	ASSERT(IsInitialized());
	return g_pAAEngine->GetMasterVolume();
}


BOOL CImaMgr::SetVolume(WORD wVolume)
{
	ASSERT(IsInitialized());

	if(FAILED(g_pAAEngine->SetMasterVolume(wVolume)))
		return FALSE;

	return TRUE;
}


// Finds a loaded motif by name or loads it from the current section's style. Original bug kept:
// pMotif is returned uninitialised when the list is empty and the style has no such motif.
CMotif* CImaMgr::LoadMotif(char *pszName)
{
	GPOS pos;
	CMotif *pMotif;
	IAAStyle *pStyle;
	IAAMotif *pAAMotif;

	ASSERT(pszName);

	if(!IsInitialized())
		return NULL;

	pos = m_Motifs.GetHeadPosition();
	while(pos)
	{
		pMotif = m_Motifs.GetNext(pos);
		if(_stricmp(pMotif->GetMotif()->GetName(), pszName) == 0)
			return pMotif;
	}

	if(!m_pCurSection)
		return NULL;

	pStyle = m_pCurSection->GetSection()->GetStyle();
	if(!pStyle)
		return NULL;

	pAAMotif = pStyle->FindMotif(pszName);
	pStyle->Release();

	if(pAAMotif)
	{
		pMotif = new CMotif;
		if(!pMotif || !pMotif->Init(pAAMotif))
		{
			pAAMotif->Release();
			delete pMotif;
			return NULL;
		}

		m_Motifs.AddTail(pMotif);
	}

	return pMotif;
}


BOOL CImaMgr::PlayMotif(char *pszName, BOOL bLoop)
{
	if(!IsInitialized())
		return FALSE;

	if(!m_pCurSection)
		return FALSE;

	if(!m_pCurSection->IsPlaying())
		return FALSE;

	if(pszName)
		m_pCurMotif = LoadMotif(pszName);

	if(!m_pCurMotif)
		return FALSE;

	return m_pCurMotif->Play(bLoop);
}


BOOL CImaMgr::StopMotif(char *pszName)
{
	CMotif *pMotif;

	if(!IsInitialized())
		return FALSE;

	if(pszName)
		pMotif = LoadMotif(pszName);
	else
		pMotif = m_pCurMotif;

	if(!pMotif)
		return FALSE;

	pMotif->Stop();
	return TRUE;
}


// Not linked into the release (only the debug build has it, 0x27100).
BOOL CImaMgr::IsMotifPlaying(char *pszName)
{
	CMotif *pMotif;

	if(!IsInitialized())
		return FALSE;

	if(pszName)
		pMotif = LoadMotif(pszName);
	else
		pMotif = m_pCurMotif;

	if(!pMotif)
		return FALSE;

	return pMotif->IsPlaying();
}


// CImaNotifySink: constructor / destructor are out of line in the release (called, not inlined).
CImaNotifySink::CImaNotifySink(CImaMgr *pImaMgr)
{
	m_pImaMgr = pImaMgr;
	m_cRef = 1;
}

CImaNotifySink::~CImaNotifySink()
{
}

// CImaNotifySink handlers.
STDMETHODIMP CImaNotifySink::OnSectionEnded(DWORD mtTime, IAASection *pSection, DWORD c)
{
	if(m_pImaMgr->OnSectionEnded(pSection))
		return S_OK;
	else
		return E_FAIL;
}

STDMETHODIMP CImaNotifySink::OnSectionStarted(DWORD mtTime, IAASection *pSection, DWORD c)
{
	if(m_pImaMgr->OnSectionStarted(pSection))
		return S_OK;
	else
		return E_FAIL;
}

STDMETHODIMP CImaNotifySink::OnMotifEnded(DWORD mtTime, IAAMotif *pMotif, DWORD c)
{
	if(m_pImaMgr->OnMotifEnded(pMotif))
		return S_OK;
	else
		return E_FAIL;
}
