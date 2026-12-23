// Loads, plays, and stops a section, which LithTech treats as one song.
// Original file C:\proj\imamgr\Section.cpp, named by May 1998 debug ima.dll assertions.
// OURS: method and flag names. The debug vtable gives the section layout.
// Reconstructed source, not original Monolith source.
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
