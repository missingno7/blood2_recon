// IMA notification sink. The three IUnknown methods precede the constructor
// at 0x2a40. The file name and split are inferred, see link_layout.md.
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
