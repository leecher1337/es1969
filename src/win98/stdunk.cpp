// stdunk.cpp - CUnknown, the IUnknown base of the PortCls miniports (as the DDK's stdunk.lib):
// the x86 WDK no longer ships the library.
#include <portcls.h>
#include <stdunk.h>

CUnknown::CUnknown(PUNKNOWN pUnknownOuter) : m_lRefCount(0)
{
    m_pUnknownOuter = pUnknownOuter ? pUnknownOuter : (PUNKNOWN)(PNONDELEGATINGUNKNOWN)this;
}

CUnknown::~CUnknown()
{
}

STDMETHODIMP_(ULONG) CUnknown::NonDelegatingAddRef()
{
    return InterlockedIncrement(&m_lRefCount);
}

STDMETHODIMP_(ULONG) CUnknown::NonDelegatingRelease()
{
    if (InterlockedDecrement(&m_lRefCount) == 0) {
        m_lRefCount++;
        delete this;
        return 0;
    }
    return m_lRefCount;
}

STDMETHODIMP_(NTSTATUS) CUnknown::NonDelegatingQueryInterface(REFIID Interface, PVOID *Object)
{
    if (IsEqualGUIDAligned(Interface, IID_IUnknown)) {
        *Object = PVOID(PUNKNOWN(PNONDELEGATINGUNKNOWN(this)));
        PUNKNOWN(*Object)->AddRef();
        return STATUS_SUCCESS;
    }
    *Object = NULL;
    return STATUS_INVALID_PARAMETER;
}
