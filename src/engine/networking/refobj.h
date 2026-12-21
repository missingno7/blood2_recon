// refobj.h -- reference-counted object base and smart pointer (LithTech 1.0 / Blood II 2.1 engine).
//
// SEED-PASS CANDIDATE HEADER (Blood II reconstruction, packet strand) -- NOT original Monolith source.
// Names: RefObj (AddRef / Release / ShutdownRefObj, virtual destructor) and SmartPointer<CPacket> are original
//   LT1 symbols of the unstripped Shogo Linux server.dll (GCC 2.95.2, analysis/sibling_symbols.json via
//   scripts/elfsyms.py: __vt_6RefObj = {~RefObj, AddRef, Release, ShutdownRefObj}); "refobj.h" is listed by
//   the Shogo 2.2 debug server.dll. Bodies: AVP2-Reconstructed Talon CPacketBase / CPacketRef (same semantics),
//   verified through Blood II 2.1 Server.dll 0x1a194 AddRef, 0x1a198 Release (tail-calls vtable slot 3),
//   0x2956c ShutdownRefObj (delete this), 0x1a1a3 deleting destructor, and packet_Get's SmartPointer construction.
// Engine strand edit: operator= returns T* and the copy assignment exists (Blood II 0xe1c2 / 0xb523).
// Ours: member names beyond m_RefCount's role, the SmartPointer members other than those Blood II code shows.

#ifndef __REFOBJ_H__
#define __REFOBJ_H__

class RefObj
{
public:
                    RefObj()            { m_RefCount = 0; }
    virtual         ~RefObj()           {}

	virtual void	AddRef() { ++m_RefCount; }
    virtual void    Release()           { if(--m_RefCount == 0) ShutdownRefObj(); }
    virtual void    ShutdownRefObj()    { delete this; }

public:
    unsigned long   m_RefCount;         // +0x04
};


template<class T>
class SmartPointer
{
public:
    SmartPointer()                  { m_pObj = 0; }
    SmartPointer(T *pObj)
    {
        m_pObj = pObj;
        if(m_pObj)
            m_pObj->AddRef();
    }
    ~SmartPointer()
    {
        if(m_pObj)
            m_pObj->Release();
    }

    // LT1 returns the pointer (Server.dll 0xe1c2 =(T*), 0xb523 =(const SmartPointer&): both return
    // m_pObj in eax) -- managers/engine strands; the copy assignment is out of line in S_Net.cpp's object.
    T*          operator=(T *pObj)
    {
        if(m_pObj)
            m_pObj->Release();
        m_pObj = pObj;
        if(m_pObj)
            m_pObj->AddRef();
        return m_pObj;
    }

    T*          operator=(const SmartPointer<T> &other)
    {
        if(m_pObj)
            m_pObj->Release();
        m_pObj = other.m_pObj;
        if(m_pObj)
            m_pObj->AddRef();
        return m_pObj;
    }

#ifdef __S_CLIENT_CPP__
    // OURS: inferred LT1 forwarding form for the client packet writers.
    T*          operator->()            {return *this;}
#else
    T*          operator->()            {return m_pObj;}
#endif
                operator T*()           {return m_pObj;}

    T           *m_pObj;
};

#endif
