// Leech allocation bank and base callback. Original file name unknown. The ld_* names are OURS.

#include "bdefs.h"
#include "dlink.h"
#include "struct_bank.h"

#include "leech_lt1.h"
#include "nexus.h"

// Leech StructBank at Client.exe VA 0x490f68.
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

// OURS: Client name. Client.exe 0x41820.
int ld_InitLeechBank()
{
    sb_Init2(&g_LeechBank, sizeof(Leech), 0x20, 0x20);
    return 0;
}

// OURS: Client name. Client.exe 0x41840.
int ld_TermLeechBank()
{
    sb_Term(&g_LeechBank);
    return 0;
}

LeechDef g_BaseLeechDef = {BaseLeechFn,0};
