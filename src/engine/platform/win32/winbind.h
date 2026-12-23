// Reconstructed source, not original Monolith source.
// The 12-byte Win32 binding record. Original header name unknown.
// Member and flag names follow Jupiter runtime/kernel/src/sys/win/winbind.h.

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
