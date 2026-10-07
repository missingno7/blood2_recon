// Candidate Render.cpp fragment from the LT1 sys-cache initialization in AVP2/Jupiter.
// Blood II target layout and owner are hypotheses; the routine is independently strict-matched.
#include "dlink.h"

struct SysCache
{
    unsigned long m_MaxMem;
    unsigned long m_CurMem;
    DList m_List;
};

void sc_Init(SysCache *pCache, unsigned long maxMem)
{
    dl_InitList(&pCache->m_List);
    pCache->m_CurMem = 0;
    pCache->m_MaxMem = maxMem;
}
