// LT1 Leech shared native view. Names follow existing Shogo-supported consumers.
// Native bank allocates 24-byte records; consumed Leech fields occupy first 20 bytes.
// The unobserved final bank-slot dword has no supported field interpretation.
#ifndef ENGINE_LEECH_LT1_H
#define ENGINE_LEECH_LT1_H
#include "struct_bank.h"
#include "dlink.h"
class Leech;
typedef struct LeechDef_t {
 DRESULT (*m_Fn)(Nexus*,Leech*,int,void*);
 struct LeechDef_t *m_pParent;
} LeechDef;
class Leech
{
public:
    LeechDef *m_pDef;
    void *m_pUserData;
    DLink m_Link;
    DDWORD m_UnknownTail;    // +0x14 in each 0x18-byte bank slot
};
extern StructBank g_LeechBank;
extern LeechDef g_BaseLeechDef;

// OURS: the leech-bank half of the LT1 nexus API (Shogo Mac names nexus_CreateLeech / nexus_AddLeech; both expand
// inline in ClientShell.cpp and setupobject.cpp, bodies byte-verified there). nexus.h holds nexus_Init / nexus_Term.
inline Leech* nexus_CreateLeech(LeechDef *pDef, void *pUserData)
{
	Leech *pRet;

	pRet = (Leech*)sb_Allocate(&g_LeechBank);
	if(pRet)
	{
		pRet->m_pDef = pDef;
		pRet->m_pUserData = pUserData;
	}

	return pRet;
}

inline void nexus_AddLeech(Nexus *pNexus, Leech *pLeech)
{
	if(pLeech)
	{
		dl_Insert((DLink*)&pNexus->m_LeechHead, &pLeech->m_Link);
		pLeech->m_Link.m_pData = pLeech;
	}
}
#endif
