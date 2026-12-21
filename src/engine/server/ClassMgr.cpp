// ClassMgr.cpp -- loads the server binaries (object module, server shell) and keeps per-class data.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: C:\proj\DE\MiniServ\ClassMgr.cpp (ASSERT path in the Shogo 2.2 debug server.dll,
//   functions 0x5feb..0x676f there; RETURN_ERROR names LoadServerBinaries, InitExtraClassData).
// Seeds: AVP2-Reconstructed src/server/classmgr.cpp (byte-matching decompilation of the later Talon
//   engine, seeded from Jupiter) and Jupiter runtime/server/src/classmgr.cpp -- names, structure.
// Back-evolved to Blood II 2.1: LT1 C-style objects (DIRECTENGINE_COMPILE), DE_* codes,
//   RETURN_ERROR_PARAM; LoadServerBinaries also looks up the "World" class (m_pWorldClass, OURS) and
//   passes CServerMgr::m_pServerInterface to CreateServerShell; SetupClassFunctions fills all four class
//   function pointers; CreateStaticObjects passes PRECREATE_NORMAL (a float in LT1); the CClassData
//   record has no constructor; CClassMgr::FindClassData (seed) is in neither Server.dll nor Client.exe
//   2.1 and is omitted.
// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.
// Ours: comments; local variable names.

#include "bdefs.h"
#include "bindmgr.h"
#include "ClassMgr.h"
#include "ServerMgr.h"
#include "s_Object.h"



struct ShellBindModule;
void sb_UnloadShellModule(ShellBindModule *pModule);

DRESULT dsi_LoadServerObjects(CClassMgr *pInfo);

static DRESULT InitExtraClassData(CClassMgr *pInfo);
static void SetupClassFunctions(CClassMgr *pInfo);
static DRESULT CreateStaticObjects(CClassMgr *pInfo);

#define FUNCTION_POINTER(theClass, theOffset) (*(void**)(((char*)theClass + theOffset)))


// ----------------------------------------------------------------------- //
// CClassMgr functions.
// ----------------------------------------------------------------------- //

CClassMgr::CClassMgr()
{
	memset(this, 0, sizeof(CClassMgr));
}


CClassMgr::~CClassMgr()
{
	Term();
}


BOOL CClassMgr::Init(CServerMgr *pServerMgr)
{
	memset(this, 0, sizeof(CClassMgr));
	m_pServerMgr = pServerMgr;
    return TRUE;
}


void CClassMgr::Term()
{
	int i;

    if(m_hClassNameHash)
	{
		hs_DestroyHashTable(m_hClassNameHash);
        m_hClassNameHash = NULL;
	}

    if(m_ClassDatas)
	{
        for(i=0; i < m_nClassDatas; i++)
		{
			sb_Term(&m_ClassDatas[i].m_ObjectBank);
            m_ClassDatas[i].m_pClass->m_pInternal[m_ClassIndex] = NULL;
		}

		delete [] m_ClassDatas;
        m_ClassDatas = NULL;
	}

    if(m_pServerShell)
		m_DeleteServerShellFn(m_pServerShell);

    if(m_hShellModule)
		sb_UnloadShellModule(m_hShellModule);

    if(m_ClassModule)
		cb_UnloadModule(m_ClassModule);

    if(m_hServerResourceModule)
	{
		bm_UnbindModule(m_hServerResourceModule);
        m_hServerResourceModule = NULL;
	}

    m_hShellModule = NULL;
    m_ClassModule = NULL;
    m_pServerShell = NULL;
}


// ----------------------------------------------------------------------- //
// Exposed functions.
// ----------------------------------------------------------------------- //

DRESULT LoadServerBinaries(CClassMgr *pInfo)
{
    DRESULT dResult;
    HCLASSMODULE hModule;

    ASSERT(!pInfo->m_hServerResourceModule);

	// Load the server module.
    if((dResult = dsi_LoadServerObjects(pInfo)) != DE_OK)
		return dResult;

    InitExtraClassData(pInfo);

    hModule = pInfo->m_pServerMgr->m_ClassMgr.m_ClassModule;

	// Hook anything pointing to BaseClass functions.
    pInfo->m_pBaseClass = cb_FindClass(hModule, "BaseClass");
    if(!pInfo->m_pBaseClass)
	{
        sm_SetupError(pInfo->m_pServerMgr, DE_MISSINGCLASS, "%s", "BaseClass");
        RETURN_ERROR_PARAM(1, LoadServerBinaries, DE_MISSINGCLASS, "BaseClass");
	}

    pInfo->m_pWorldClass = cb_FindClass(hModule, "World");
    if(!pInfo->m_pWorldClass)
    {
        sm_SetupError(pInfo->m_pServerMgr, DE_MISSINGCLASS, "%s", "World");
        RETURN_ERROR_PARAM(1, LoadServerBinaries, DE_MISSINGCLASS, "World");
    }

    SetupClassFunctions(pInfo);

	// Create the server shell.
    pInfo->m_pServerShell = pInfo->m_CreateServerShellFn(pInfo->m_pServerMgr->m_pServerInterface);
    if(!pInfo->m_pServerShell)
	{
        sm_SetupError(pInfo->m_pServerMgr, DE_CANTCREATESERVERSHELL, g_EmptyString);
        RETURN_ERROR(1, LoadServerBinaries, DE_ERROR);
	}

    return CreateStaticObjects(pInfo);
}


// ----------------------------------------------------------------------- //
// Static functions.
// ----------------------------------------------------------------------- //

static DRESULT InitExtraClassData(CClassMgr *pInfo)
{
	ClassDef *pClass, **pClasses;
	int i, nClasses;
	CClassData *pClassData;
    HHASHELEMENT hElement;

    pClasses = cb_GetClassDefs(pInfo->m_ClassModule);
    nClasses = cb_GetNumClassDefs(pInfo->m_ClassModule);

    if(nClasses > 0)
	{
        if(pClasses[0]->m_pInternal[0])
		{
            if(pClasses[0]->m_pInternal[1])
			{
                RETURN_ERROR(1, InitExtraClassData, DE_ERROR);
			}
			else
			{
                pInfo->m_ClassIndex = 1;
			}
		}
		else
		{
            pInfo->m_ClassIndex = 0;
		}

        pInfo->m_hClassNameHash = hs_CreateHashTable(50, HASH_RAW);

        pInfo->m_ClassDatas = new CClassData[nClasses];
        pInfo->m_nClassDatas = nClasses;

        memset(pInfo->m_ClassDatas, 0, sizeof(CClassData)*nClasses);

        for(i=0; i < nClasses; i++)
		{
			pClass = pClasses[i];

            pClassData = &pInfo->m_ClassDatas[i];

			sb_Init2(&pClassData->m_ObjectBank, pClass->m_ClassObjectSize, 32, 8);
            pClassData->m_ClassID = (D_WORD)i;     // order fixed by Client.exe (/O2); /O1 is indifferent
			pClassData->m_pClass = pClass;
            pClass->m_pInternal[pInfo->m_ClassIndex] = pClassData;

            hElement = hs_AddElement(pInfo->m_hClassNameHash, pClass->m_ClassName, strlen(pClass->m_ClassName));
            if(!hElement)
                RETURN_ERROR(1, InitExtraClassData, DE_ERROR);

			hs_SetElementUserData(hElement, pClassData);
		}
	}

    return DE_ERROR;    // sic: returns DE_ERROR on success too (the caller ignores it)
}


static void SetupClassNullFunctions(ClassDef *pClass, DDWORD offset)
{
    if(FUNCTION_POINTER(pClass, offset) == NULL)
	{
        if(pClass->m_ParentClass)
		{
			SetupClassNullFunctions(pClass->m_ParentClass, offset);
			FUNCTION_POINTER(pClass, offset) = FUNCTION_POINTER(pClass->m_ParentClass, offset);
		}
	}
}


static void SetupClassFunctions(CClassMgr *pInfo)
{
	ClassDef *pClass, **pClasses;
	int i, nClasses;

    pClasses = cb_GetClassDefs(pInfo->m_ClassModule);
    nClasses = cb_GetNumClassDefs(pInfo->m_ClassModule);

    // Make any NULL functions go to their parent class.
    for(i=0; i < nClasses; i++)
	{
		pClass = pClasses[i];

		SetupClassNullFunctions(pClass, (char*)&pClass->m_ConstructFn - (char*)pClass);
		SetupClassNullFunctions(pClass, (char*)&pClass->m_DestructFn - (char*)pClass);
        SetupClassNullFunctions(pClass, (char*)&pClass->m_EngineMessageFn - (char*)pClass);
        SetupClassNullFunctions(pClass, (char*)&pClass->m_ObjectMessageFn - (char*)pClass);
    }
}


static DRESULT CreateStaticObjects(CClassMgr *pInfo)
{
	int i;
	ObjectCreateStruct theStruct;
	LPBASECLASS pObject;
	ClassDef *pClass;
    DRESULT dResult;

    for(i=0; i < pInfo->m_nClassDatas; i++)
	{
        INIT_OBJECTCREATESTRUCT(theStruct);

        pClass = pInfo->m_ClassDatas[i].m_pClass;

        if(pClass->m_ClassFlags & CF_STATIC)
		{
            pObject = sm_AllocateObjectOfClass(pInfo->m_pServerMgr, pClass);
            dResult = sm_AddObjectToWorld(pInfo->m_pServerMgr, pObject,
                pClass, &theStruct, INVALID_OBJECTID, PRECREATE_NORMAL,
                &pInfo->m_ClassDatas[i].m_pStaticObject);
		}
	}

    return DE_OK;
}
