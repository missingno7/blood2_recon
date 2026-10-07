// ClassMgr.h -- the server's information about the object module's classes.
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Seeds: Jupiter runtime/server/src/classmgr.h, AVP2-Reconstructed include/classmgr.h (names).
// Layouts verified against Blood II 2.1 Server.dll (ClassMgr.cpp 0x15c1..0x19e9, sizes from
//   memset(this, 0, 0x34) and new CClassData[n] = n*0x3c):
//   CClassMgr (0x34)                                    evidence
//     +0x00 m_ClassModule            seed name          cb_UnloadModule in Term
//     +0x04 m_hServerResourceModule  ORIGINAL (debug ASSERT "!pInfo->m_hServerResourceModule")
//     +0x08 m_hShellModule           seed name          sb_UnloadShellModule (0x28a62) in Term
//     +0x0C m_CreateServerShellFn    seed name          called in LoadServerBinaries
//     +0x10 m_DeleteServerShellFn    seed name          called in Term
//     +0x14 m_pServerShell           ORIGINAL (debug ASSERT "m_ClassMgr.m_pServerShell")
//     +0x18 m_pBaseClass             seed name          cb_FindClass(.., "BaseClass")
//     +0x1C m_pWorldClass            OURS               cb_FindClass(.., "World") (not in later seeds)
//     +0x20 m_ClassDatas, +0x24 m_nClassDatas, +0x28 m_hClassNameHash, +0x2C m_ClassIndex,
//     +0x30 m_pServerMgr             seed names
//   CClassData (0x3C)
//     +0x00 8 bytes                  OURS (unreferenced here; Jupiter: CGLLNode base)
//     +0x08 m_ObjectBank (StructBank, released struct_bank.h), +0x24 m_pClass, +0x28 m_ClassID (word)
//     +0x2C..0x37                    OURS (unreferenced here; later seeds keep tick counters there)
//     +0x38 m_pStaticObject          seed name

#ifndef __CLASSMGR_H__
#define __CLASSMGR_H__

#include "serverobj_de.h"
#include "servershell_de.h"
#include "struct_bank.h"
#include "classbind.h"
#include "dhashtable.h"

class CServerMgr;
class CBindModuleType;
class DObject;
struct ShellBindModule;


class CClassData
{
public:
    DDWORD      m_Unknown0[2];      // OURS
    StructBank  m_ObjectBank;
    ClassDef    *m_pClass;
    D_WORD      m_ClassID;          // Unique ID for the class.
    DDWORD      m_nTicks;           // +0x2c [STRICT CServerMgr::PreUpdateObjects] ticks this update (OURS: names;
    DDWORD      m_nUpdated;         // +0x30   AVP2 m_nTicksThisUpdate, m_nUpdated, m_nTotal)
    DDWORD      m_nTotal;           // +0x34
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
    CBindModuleType     *m_hServerResourceModule;
    ShellBindModule     *m_hShellModule;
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
