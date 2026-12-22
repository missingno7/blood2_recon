//------------------------------------------------------------------------------------------------
// ImaMgr.h -- Monolith IMA manager (wrapper of the Microsoft Interactive Music Architecture engine)
//
// RECOVERED: original file C:\proj\imamgr\ImaMgr.h (ASSERT __FILE__ of the May-1998 DirectEngine dev
// pack DEBUG ima.dll, build/engine_evidence/os_ltdev/image/ima.dll; inline CMotif methods carry the
// header's line numbers 265/283/289/295). The ImaMgr sources were a separate project linked into
// ima.dll (C:\proj\imamgr\ImaMgr.cpp, Section.cpp; debug: after MFC, release: before LIBCMT).
// OURS: every name except CSection, CImaMgr's file names and the Windows/IMA types; the class
// layouts are recovered from the shipping assets/b2.1/ima.dll (Oct 1998) and cross-checked with
// the debug build (which still used MFC CString / CPtrList members; the release replaced them by
// char arrays and StdLith CGLinkedList, see recon/drivers/LOG_ima.md).
// Provenance: DEBUG_BUILD_GUIDED (statement order, inline split) + BINARY_DECOMPILED (release
// layout, release-only deltas).
//------------------------------------------------------------------------------------------------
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


	// Play boundaries understood by the manager (ima.cpp maps the LithTech MUSIC_IMMEDIATE /
	// MUSIC_NEXTMEASURE / MUSIC_NEXTSONG / MUSIC_QUEUE values 0..3 onto these 1:1). Names ours.
	#define IMA_BOUNDARY_IMMEDIATE		0
	#define IMA_BOUNDARY_MEASURE		1
	#define IMA_BOUNDARY_SECTION		2
	#define IMA_BOUNDARY_QUEUE			3

	// IMA engine play / stop flags as passed by the shipping code. Values recovered, names ours.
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

						CSection()
						{
							m_szName[0] = 0;
							m_bLooping = FALSE;
							m_dwReserved = 0;
							m_pSection = NULL;
						}

		virtual			~CSection() { Term(); }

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

		IAASection		*m_pSection;		// +0x0c
		char			m_szName[MAX_PATH];	// +0x10 (full path: data dir + file name)
		BOOL			m_bLooping;			// +0x114
		DWORD			m_dwReserved;		// +0x118 (zeroed, never read)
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

		IAAMotif		*m_pMotif;			// +0x08
		BOOL			m_bLooping;			// +0x0c
	};


	// The engine's notification sink; forwards to the manager.
	class CImaNotifySink : public IAANotifySink
	{
	public:

						CImaNotifySink(CImaMgr *pImaMgr);
						~CImaNotifySink();

		STDMETHODIMP	QueryInterface(REFIID riid, void **ppv)
		{
			if(IsEqualIID(riid, IID_IAANotifySink) || IsEqualIID(riid, IID_IUnknown))
			{
				AddRef();
				*ppv = this;
				return S_OK;
			}

			return E_NOINTERFACE;
		}

		STDMETHODIMP_(ULONG) AddRef()
		{
			return ++m_cRef;
		}

		STDMETHODIMP_(ULONG) Release()
		{
			ULONG ret;

			ret = --m_cRef;
			if(ret == 0)
				delete this;

			return ret;
		}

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

		ULONG			m_cRef;				// +0x04
		CImaMgr			*m_pImaMgr;			// +0x08
	};


	class CImaMgr
	{
	public:

						CImaMgr()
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

						~CImaMgr() { Term(); }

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

		CGLinkedList<CSection*>	m_Sections;		// +0x00
		CSection		*m_pCurSection;			// +0x08
		CGLinkedList<CMotif*>	m_Motifs;		// +0x0c
		CMotif			*m_pCurMotif;			// +0x14
		void			*m_hWnd;				// +0x18
		void			*m_pDLSCollection;		// +0x1c
		CImaNotifySink	*m_pNotifySink;			// +0x20
		char			m_szDataDir[256];		// +0x24
		IAABand			*m_pBands[IMA_MAX_BANDS];			// +0x124
		ImaNotifyFn		m_pfnSectionEnded;		// +0x144
		ImaNotifyFn		m_pfnMotifEnded;		// +0x148
	};


#endif  // __IMAMGR_H__
