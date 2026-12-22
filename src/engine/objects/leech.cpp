// LT1 leech bank and base callback. The ld_InitLeechBank and ld_TermLeechBank names are OURS.

#include "bdefs.h"
#include "dlink.h"
#include "struct_bank.h"

#include "leech_lt1.h"
#include "nexus.h"

// Seven-dword StructBank at native VA 0x490f68.
DECLARE_STRUCTBANK(g_LeechBank);
typedef char StructBank_view_size[(sizeof(g_LeechBank) == 0x1c) ? 1 : -1];

// Frees a leech when its nexus is destroyed (Client.exe 0x417f0, g_BaseLeechDef at VA 0x4890d0).
DRESULT BaseLeechFn(Nexus *pNexus, Leech *pLeech, int msg, void *pUserData)
{
    if (msg == NEXUS_NEXUSDESTROY) {
        dl_Remove(&pLeech->m_Link);
        sb_Free(&g_LeechBank, pLeech);
    }
    return DE_OK;
}

// Existing source/API identity, OURS for Client.exe: native RVA 0x41820.
int ld_InitLeechBank()
{
    sb_Init2(&g_LeechBank, sizeof(Leech), 0x20, 0x20);
    return 0;
}

// Existing source/API identity, OURS for Client.exe: native RVA 0x41840.
int ld_TermLeechBank()
{
    sb_Term(&g_LeechBank);
    return 0;
}

// Native Client4890d0 definition has callback and null parent.
LeechDef g_BaseLeechDef = {BaseLeechFn,0};
