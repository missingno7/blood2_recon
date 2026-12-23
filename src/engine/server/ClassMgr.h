// Server-side object classes and the modules that define them.
// Original file name unknown.
// Based on Jupiter runtime/server/src/classmgr.h; names also follow AVP2-Reconstructed.
// Reconstructed source, not original Monolith source.

#ifndef __CLASSMGR_H__
#define __CLASSMGR_H__

#include "serverobj_de.h"
#include "servershell_de.h"
#include "struct_bank.h"
#include "classbind.h"
#include "dhashtable.h"

class CServerMgr;
class __HBINDMODULE;
class DObject;
struct __HSCHELLMODULE;


class CClassData
{
public:
    DDWORD      m_Unknown0[2];      // OURS
    StructBank  m_ObjectBank;
    ClassDef    *m_pClass;
    D_WORD      m_ClassID;          // Unique ID for the class.
    DDWORD      m_nTicksThisUpdate; // Name from Jupiter.
    DDWORD      m_nUpdated;          // Name from AVP2-Reconstructed.
    DDWORD      m_nTotal;
    DObject     *m_pStaticObject;   // Static object for this class, if any.
};


class CClassMgr
{
public:

                CClassMgr();
                ~CClassMgr();

    BOOL        Init(CServerMgr *pServerMgr);
    void        Term();

public:

    HCLASSMODULE        m_ClassModule;
    __HBINDMODULE     *m_hServerResourceModule;
    __HSCHELLMODULE     *m_hShellModule;
    CreateServerShellFn m_CreateServerShellFn;
    DeleteServerShellFn m_DeleteServerShellFn;
    ServerShellDE       *m_pServerShell;

    ClassDef            *m_pBaseClass;
    ClassDef            *m_pWorldClass;     // OURS (name)

    // Extra data associated with each class.
    CClassData          *m_ClassDatas;
    int                 m_nClassDatas;

    HHASHTABLE          m_hClassNameHash;   // Name->CClassData.

    // ClassDefs have 2 slots for m_pInternal because the DLL
    // can potentially be loaded twice.
    int                 m_ClassIndex;

    CServerMgr          *m_pServerMgr;
};


DRESULT LoadServerBinaries(CClassMgr *pInfo);

#endif  // __CLASSMGR_H__
