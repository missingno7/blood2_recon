//------------------------------------------------------------------------------------------------
// Section.cpp -- CSection: one IMA section (a LithTech music "song")
//
// RECOVERED: original file C:\proj\imamgr\Section.cpp (ASSERT __FILE__ of the May-1998 DEBUG
// ima.dll, functions 0x27c80 Load / 0x27d22 Term / 0x27d63 Play / 0x27e04 Stop; Load's ASSERTs at
// lines 32/33); release form from assets/b2.1/ima.dll 0x2b40..0x2cab. The class name CSection is
// from the debug build's own vtable use only (name OURS like all other names here).
// Provenance: DEBUG_BUILD_GUIDED. The boundary -> IMA flag tables are recovered values
// (switch case order from the debug jump tables), the flag names are ours (ImaMgr.h).
//------------------------------------------------------------------------------------------------
#include "ImaMgr.h"


BOOL CSection::Load(char *pszFileName)
{
	ASSERT(!IsValid());
	ASSERT(pszFileName);
	if(!pszFileName)
		return FALSE;

	m_bLooping = FALSE;
	strcpy(m_szName, pszFileName);

	if(FAILED(LoadSectionFile(g_pAAEngine, pszFileName, &m_pSection)))
		return FALSE;

	return TRUE;
}


void CSection::Term()
{
	Stop(IMA_BOUNDARY_IMMEDIATE);

	if(m_pSection)
	{
		m_pSection->Release();
		m_pSection = NULL;
	}

	m_szName[0] = 0;
}


BOOL CSection::Play(BOOL bLoop, DWORD dwBoundary)
{
	DWORD dwFlags;

	if(!IsValid())
		return FALSE;

	m_bLooping = bLoop;

	switch(dwBoundary)
	{
		case IMA_BOUNDARY_MEASURE:		dwFlags = AAF_MEASURE; break;
		case IMA_BOUNDARY_IMMEDIATE:	dwFlags = AAF_IMMEDIATE; break;
		case IMA_BOUNDARY_QUEUE:		dwFlags = AAF_QUEUE; break;
		case IMA_BOUNDARY_SECTION:		dwFlags = AAF_SECTION; break;
		default:						dwFlags = AAF_IMMEDIATE; break;
	}

	if(FAILED(m_pSection->Play(dwFlags, 0)))
		return FALSE;

	return TRUE;
}


BOOL CSection::Stop(DWORD dwBoundary)
{
	DWORD dwFlags;
	HRESULT hr;

	if(!IsValid())
		return FALSE;

	switch(dwBoundary)
	{
		case IMA_BOUNDARY_MEASURE:		dwFlags = AAF_MEASURE; break;
		case IMA_BOUNDARY_IMMEDIATE:	dwFlags = AAF_IMMEDIATE; break;
		case IMA_BOUNDARY_SECTION:		dwFlags = AAF_SECTION; break;
		default:						dwFlags = AAF_IMMEDIATE; break;
	}

	hr = m_pSection->Stop(dwFlags);
	if(FAILED(hr))
		return FALSE;

	return TRUE;
}
