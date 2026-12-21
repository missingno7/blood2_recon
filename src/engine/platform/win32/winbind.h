// winbind.h -- Windows binding structure.
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Seed: Jupiter runtime/kernel/src/sys/win/winbind.h (m_hInstance, m_Type, BINDTYPE_*).
// Verified against Blood II 2.1 Server.dll bm_BindModule (rva 0x13ab): malloc(12), [0]=hInstance,
//   [4]=BINDTYPE_DLL(1). The LT1 structure is 12 bytes; the third member is not referenced by the
//   bind functions -- its name and type below are OURS (placeholder), not recovered.

#ifndef __WINBIND_H__
#define __WINBIND_H__

#define BINDTYPE_SERVER 0
#define BINDTYPE_DLL    1

typedef struct
{
    HINSTANCE   m_hInstance;
    int         m_Type;
    void        *m_pUnknown8;   // OURS: unidentified 4-byte member (offset 8)
} WinBind;

#endif  // __WINBIND_H__
