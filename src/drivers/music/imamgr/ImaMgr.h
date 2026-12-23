// LithTech wrapper for the AudioActive music engine.
// Original file C:\proj\imamgr\ImaMgr.h, named by May 1998 debug ima.dll assertions.
// OURS: names other than CSection and the Windows and IMA types.
// Reconstructed source, not original Monolith source.
#ifndef __IMAMGR_H__
#define __IMAMGR_H__

	#include <windows.h>
	#include <stdio.h>
	#include <string.h>
	#include "ima_interfaces.h"

	#ifndef ASSERT
		#define ASSERT(x)
	#endif

	#include "GoodLinkList.h"


// OURS: names. These values map directly to the four LithTech music boundaries.
	#define IMA_BOUNDARY_IMMEDIATE		0
	#define IMA_BOUNDARY_MEASURE		1
	#define IMA_BOUNDARY_SECTION		2
	#define IMA_BOUNDARY_QUEUE			3

// IMA engine play and stop flags. Names are OURS.
	#define AAF_MEASURE					0
	#define AAF_IMMEDIATE				3
	#define AAF_SECTION					4
	#define AAF_QUEUE					5


	// Bands of a style that InitInstruments loads. OURS: name.
	#define IMA_MAX_BANDS				8


	class CImaMgr;
	class CSection;
	class CMotif;

	typedef void (*ImaNotifyFn)(void *pObject);


	extern IAAEngine	*g_pAAEngine;		// 0x100106f8 (debug 0x100e06bc)
	extern IAASynth		*g_pAASynth;		// 0x100106fc (debug 0x100e06c0)


	// One section (= LithTech "song"): an IAASection loaded from <data dir><name>.
	class CSection : public CGLLNode
	{
	public:

						CSection();

		virtual			~CSection();

		BOOL			Load(char *pszFileName);
		void			Term();
		BOOL			Play(BOOL bLoop, DWORD dwBoundary);
		BOOL			Stop(DWORD dwBoundary);

		BOOL			IsValid()		{ return m_pSection != NULL; }
		char*			GetName()		{ return m_szName; }
		BOOL			GetLooping()	{ return m_bLooping; }
		IAASection*		GetSection()	{ return m_pSection; }
		BOOL			IsPlaying()
		{
			if(!m_pSection)
				return FALSE;

			return m_pSection->IsPlaying();
		}

	public:

		IAASection		*m_pSection;
		char			m_szName[MAX_PATH];	// Full path: data directory and file name.
		BOOL			m_bLooping;
		DWORD			m_dwReserved;		// Cleared on initialization. Its role is unknown.
	};


	// One motif of the current section's style.
	class CMotif : public CGLLNode
	{
	public:

						CMotif()
						{
							m_pMotif = NULL;
							m_bLooping = FALSE;
						}

						~CMotif() { Term(); }

		BOOL			Init(IAAMotif *pMotif)
		{
			ASSERT(pMotif);
			if(!pMotif)
				return FALSE;

			m_pMotif = pMotif;
			return TRUE;
		}

		void			Term()
		{
			if(m_pMotif)
				m_pMotif->Release();

			m_pMotif = NULL;
		}

		BOOL			IsValid()		{ return m_pMotif != NULL; }
		BOOL			GetLooping()	{ return m_bLooping; }
		IAAMotif*		GetMotif()		{ return m_pMotif; }

		// bLoop is not used (the motif always plays with flags 1; m_bLooping is never set).
		BOOL			Play(BOOL bLoop)
		{
			ASSERT(m_pMotif);
			return SUCCEEDED(m_pMotif->Play(1, 0));
		}

		void			Stop()
		{
			ASSERT(m_pMotif);
			m_pMotif->Stop(0);
		}

		BOOL			IsPlaying()
		{
			ASSERT(m_pMotif);
			return m_pMotif->IsPlaying();
		}

	public:

		IAAMotif		*m_pMotif;
		BOOL			m_bLooping;
	};


	// The engine's notification sink; forwards to the manager.
	class CImaNotifySink : public IAANotifySink
	{
	public:

						CImaNotifySink(CImaMgr *pImaMgr);
						~CImaNotifySink();

		STDMETHODIMP	QueryInterface(REFIID riid, void **ppv);
		STDMETHODIMP_(ULONG) AddRef();
		STDMETHODIMP_(ULONG) Release();

		STDMETHODIMP	OnSectionEnded(DWORD mtTime, IAASection *pSection, DWORD c);
		STDMETHODIMP	OnSectionStarted(DWORD mtTime, IAASection *pSection, DWORD c);
		STDMETHODIMP	OnMotifEnded(DWORD mtTime, IAAMotif *pMotif, DWORD c);

		STDMETHODIMP	Notify03(DWORD a, DWORD b, DWORD c)				{ return S_OK; }
		STDMETHODIMP	Notify04(DWORD a, DWORD b, DWORD c)				{ return S_OK; }
		STDMETHODIMP	Notify05(DWORD a, DWORD b, DWORD c)				{ return S_OK; }
		STDMETHODIMP	Notify16(DWORD a, DWORD b)						{ return S_OK; }
		STDMETHODIMP	Notify17(DWORD a)								{ return S_OK; }
		STDMETHODIMP	Notify10(DWORD a, DWORD b, DWORD c, DWORD d)	{ return S_OK; }
		STDMETHODIMP	Notify11(DWORD a, DWORD b, DWORD c)				{ return S_OK; }
		STDMETHODIMP	Notify13(DWORD a, DWORD b, DWORD c, DWORD d)	{ return S_OK; }
		STDMETHODIMP	Notify14(DWORD a, DWORD b, DWORD c)				{ return S_OK; }
		STDMETHODIMP	Notify07(DWORD a, DWORD b, DWORD c)				{ return S_OK; }
		STDMETHODIMP	Notify08(DWORD a)								{ return S_OK; }
		STDMETHODIMP	Notify15(DWORD a, DWORD b, DWORD c)				{ return S_OK; }

	public:

		ULONG			m_cRef;
		CImaMgr			*m_pImaMgr;
	};


	class CImaMgr
	{
	public:

						CImaMgr();

						~CImaMgr();

		BOOL			Init(void *hWnd, BOOL bInitSynth, ImaNotifyFn pfnSectionEnded, ImaNotifyFn pfnMotifEnded);
		void			Term();

		BOOL			IsInitialized()	{ return g_pAAEngine != NULL; }

		BOOL			SetDataDirectory(char *pszDir);
		BOOL			InitInstruments(char *pszDLSFile, char *pszStyleFile);

		// Sections (songs).
		CSection*		LoadSection(char *pszFileName);
		CSection*		GetSection(char *pszFileName);
		void			AddSection(CSection *pSection);
		void			DestroyAllSections();
		CSection*		GetCurSection()					{ return m_pCurSection; }
		BOOL			SetCurSection(CSection *pSection)	{ m_pCurSection = pSection; return TRUE; }
		BOOL			IsSectionPlaying()
		{
			if(m_pCurSection)
				return m_pCurSection->IsPlaying();
			else
				return FALSE;
		}
		BOOL			PlaySection(char *pszFileName, BOOL bLoop, DWORD dwBoundary);
		BOOL			Stop(DWORD dwBoundary);

		// Motifs.
		CMotif*			LoadMotif(char *pszName);
		void			DestroyAllMotifs();
		BOOL			PlayMotif(char *pszName, BOOL bLoop);
		BOOL			StopMotif(char *pszName);
		BOOL			IsMotifPlaying(char *pszName);

		WORD			GetVolume();
		BOOL			SetVolume(WORD wVolume);

		// Engine notifications (from CImaNotifySink).
		BOOL			OnSectionEnded(IAASection *pAASection);
		BOOL			OnSectionStarted(IAASection *pAASection);
		BOOL			OnMotifEnded(IAAMotif *pAAMotif);

	public:

		CGLinkedList<CSection*>	m_Sections;
		CSection		*m_pCurSection;
		CGLinkedList<CMotif*>	m_Motifs;
		CMotif			*m_pCurMotif;
		void			*m_hWnd;
		void			*m_pDLSCollection;
		CImaNotifySink	*m_pNotifySink;
		char			m_szDataDir[256];
		IAABand			*m_pBands[IMA_MAX_BANDS];
		ImaNotifyFn		m_pfnSectionEnded;
		ImaNotifyFn		m_pfnMotifEnded;
	};


	inline CImaMgr::CImaMgr()
	{
		m_pCurSection = NULL;
		m_hWnd = NULL;
		m_pDLSCollection = NULL;
		m_pNotifySink = NULL;
		m_pfnSectionEnded = NULL;
		m_pfnMotifEnded = NULL;
		for(int i=0; i < IMA_MAX_BANDS; i++)
			m_pBands[i] = NULL;
	}

	inline CImaMgr::~CImaMgr()
	{
		Term();
	}


#endif  // __IMAMGR_H__
