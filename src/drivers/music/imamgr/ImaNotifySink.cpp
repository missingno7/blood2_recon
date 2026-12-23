// Forwards AudioActive notifications to the music manager.
// Original file name unknown. OURS: split after IUnknown at constructor 0x2a40.
#include "ImaMgr.h"


STDMETHODIMP CImaNotifySink::QueryInterface(REFIID riid, void **ppv)
{
	if(IsEqualIID(riid, IID_IAANotifySink) || IsEqualIID(riid, IID_IUnknown))
	{
		AddRef();
		*ppv = this;
		return S_OK;
	}

	return E_NOINTERFACE;
}

STDMETHODIMP_(ULONG) CImaNotifySink::AddRef()
{
	return ++m_cRef;
}

STDMETHODIMP_(ULONG) CImaNotifySink::Release()
{
	ULONG ret;

	ret = --m_cRef;
	if(ret == 0)
		delete this;

	return ret;
}

// The retail driver calls the constructor and destructor out of line.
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
