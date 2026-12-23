// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (tools/shared/engine/classbind.cpp). See docs/licensing.md.
// Reconstructed source, not original Monolith source.
// Loads object.lto and reads its class definitions.
// Original classbind.cpp name inferred from Jupiter and Shogo link order.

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


// The class-module load hook is empty in Blood II 2.1 (Server.dll 0x1a356).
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
