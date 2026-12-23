// Reconstructed source, not original Monolith source.
// Reference-counted objects and their smart pointer.
// Shogo 2.2 debug names refobj.h; Shogo Linux names RefObj and SmartPointer.
// Bodies follow AVP2-Reconstructed include/packet.h (CPacketBase and CPacketRef).
// Unwitnessed member names are OURS.

#ifndef __REFOBJ_H__
#define __REFOBJ_H__

// The ASSERTs come from a slightly later debug build (Shogo 2.2).

class RefObj
{
public:
                    RefObj()            { m_RefCount = 0; }
    virtual         ~RefObj()           {}

	virtual void	AddRef() { ++m_RefCount; }
    virtual void    Release()           { ASSERT(m_RefCount>0); if(--m_RefCount == 0) ShutdownRefObj(); }
    virtual void    ShutdownRefObj()    { delete this; }

public:
    unsigned long   m_RefCount;         // +0x04 Number of outstanding references.
};


template<class T>
class SmartPointer
{
public:
    SmartPointer()                  { m_pObject = 0; }
    SmartPointer(T *pObject)
    {
        m_pObject = pObject;
        if(m_pObject)
            m_pObject->AddRef();
    }
    ~SmartPointer()
    {
        if(m_pObject)
            m_pObject->Release();
    }

    // Both assignment overloads return the stored pointer (Server.dll 0xe1c2 and 0xb523).
    T*          operator=(T *pObject)
    {
        if(m_pObject)
            m_pObject->Release();
        m_pObject = pObject;
        if(m_pObject)
            m_pObject->AddRef();
        return m_pObject;
    }

    T*          operator=(const SmartPointer<T> &other)
    {
        if(m_pObject)
            m_pObject->Release();
        m_pObject = other.m_pObject;
        if(m_pObject)
            m_pObject->AddRef();
        return m_pObject;
    }

#ifdef __S_CLIENT_CPP__
    // OURS: inferred LT1 forwarding form for the client packet writers.
    T*          operator->()            {return *this;}
#else
    T*          operator->()            { ASSERT(m_pObject); return m_pObject; }
#endif
                operator T*()           {return m_pObject;}

    T           *m_pObject;
};

#endif
