// OURS: leech declarations. Original file name unknown.
// Leech slots are 24 bytes. The last four bytes have an unknown role.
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

// Shogo Mac names nexus_CreateLeech and nexus_AddLeech. Blood II inlines them in the client.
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
