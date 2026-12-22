// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (tools/shared/engine/classbind.cpp). See docs/licensing.md.
// classbind.cpp -- binds the object module (object.lto) and fetches its ClassDefs.
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: name/location OURS. In the Shogo 2.2 debug server.dll these functions (0x5d80..0x5f17,
//   string "ObjectDLLSetup") lie between bindmgr.cpp and ClassMgr.cpp; Blood II 2.1 links sources in
//   alphabetical order, consistent with Jupiter's file name classbind.cpp.
// Seeds: Jupiter Tools/shared/engine/classbind.cpp (gh_jupiter) -- names, ClassBindModule members,
//   cb_VerifyClassDefProperties; Shogo 2.2 debug build -- LT1 order of operations and the extra empty
//   call. Back-evolved to the 2.1 code: the module record is allocated after ObjectDLLSetup is found,
//   it is 0x14 bytes (two leading dwords not touched by this file), and cb_LoadModule calls an empty
//   function with the new record before returning (debug build 0x5ede, a 'ret' only).
// Ours: comments; m_Unknown0/4; the name and purpose of the empty hook; local names.

#include "bdefs.h"
#include "bindmgr.h"
#include "classbind.h"


struct ClassBindModule
{
    void            *m_Unknown0;    // OURS: 8 bytes not referenced by classbind.cpp
    void            *m_Unknown4;
    __HBINDMODULE *m_hModule;
	ClassDef	**m_pClassDefs;
	int			m_nClassDefs;
};


typedef ClassDef** (*ObjectDLLSetupFn)(int *nDefs, ServerDE *pServer, int *version);


static void cb_VerifyClassDefProperties(ClassBindModule *pModule)
{
	int i, j;
	PropDef *pProp;

	for(i=0; i < pModule->m_nClassDefs; i++)
	{
		for(j=0; j < pModule->m_pClassDefs[i]->m_nProps; j++)
		{
			pProp = &pModule->m_pClassDefs[i]->m_Props[j];

			if(pProp->m_PropType >= NUM_PROPERTYTYPES || pProp->m_PropType < 0)
				pProp->m_PropType = NUM_PROPERTYTYPES;
		}
	}
}


// OURS (name and purpose): empty in both the Shogo 2.2 debug build and Blood II 2.1. In 2.1 the call
// resolves to a shared one-byte 'ret' at 0x1a356 (identical empty COMDATs folded by the linker).
static void cb_ClearUserDataPointers(ClassBindModule *pModule)
{
}


int cb_LoadModule(char *pModuleName, void *pServerDE, HCLASSMODULE *phModule, int *version)
{
	ClassBindModule *pModule;
    __HBINDMODULE *hModule;
	ObjectDLLSetupFn theFunction;
	int status;
	
	status = bm_BindModule(pModuleName, &hModule);
	if(status == BIND_CANTFINDMODULE)
		return CB_CANTFINDMODULE;

	// Get the function.
	theFunction = (ObjectDLLSetupFn)bm_GetFunctionPointer(hModule, "ObjectDLLSetup");
	if(!theFunction)
	{
		bm_UnbindModule(hModule);
		return CB_NOTCLASSMODULE;
	}

	// Ok.. setup the HCLASSMODULE.
	pModule = (ClassBindModule*)malloc(sizeof(ClassBindModule));
	pModule->m_hModule = hModule;
    pModule->m_pClassDefs = theFunction(&pModule->m_nClassDefs, (ServerDE*)pServerDE, version);

	if(*version != SERVEROBJ_VERSION)
	{
		free(pModule);
		bm_UnbindModule(hModule);
		return CB_VERSIONMISMATCH;
	}

	// Verify all properties!
	cb_VerifyClassDefProperties(pModule);
    cb_ClearUserDataPointers(pModule);

	*phModule = pModule;
	return CB_NOERROR;
}


void cb_UnloadModule(HCLASSMODULE hModule)
{
	ClassBindModule *pModule;

	pModule = (ClassBindModule*)hModule;
	bm_UnbindModule(pModule->m_hModule);

	free(pModule);
}


int cb_GetNumClassDefs(HCLASSMODULE hModule)
{
	return ((ClassBindModule*)hModule)->m_nClassDefs;
}


ClassDef** cb_GetClassDefs(HCLASSMODULE hModule)
{
	return ((ClassBindModule*)hModule)->m_pClassDefs;
}


ClassDef* cb_FindClass(HCLASSMODULE hModule, char *pClassName)
{
	ClassBindModule *pModule;
	int i;

	pModule = (ClassBindModule*)hModule;
	for(i=0; i < pModule->m_nClassDefs; i++)
		if(strcmp(pModule->m_pClassDefs[i]->m_ClassName, pClassName) == 0)
			return pModule->m_pClassDefs[i];

    return NULL;
}


// Finds if class flags are set in this or any parent class.
ClassDef* cb_IsClassFlagSet(HCLASSMODULE hModule, ClassDef *pClass, DDWORD dwClassFlag)
{
	while(pClass)
	{
        if(pClass->m_ClassFlags & dwClassFlag)
			return pClass;
	
		pClass = pClass->m_ParentClass;
	}

    return NULL;
}
