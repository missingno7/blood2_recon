// BINARY_DECOMPILED ordinary-source reconstruction of the Client Leech bank family.
// BaseLeechFn is confirmed by ShogoMac symbol evidence and the B2.1 g_BaseLeechDef table.
// Lifecycle names use the existing ld_InitLeechBank/ld_TermLeechBank source identity;
// exact Client.exe symbol names and owner TU remain unresolved (OURS identity).
// The bank declaration below is an evidence-based StructBank hypothesis, not a recovered
// source line. No Jupiter Leech body is used: that singly-linked/critical-section model differs.

#include "bdefs.h"
#include "dlink.h"
#include "struct_bank.h"

#include "leech_lt1.h"
// Size-only bank record view. Native sb_Init2 receives 0x18; the final dword
// at +0x14 is not accessed by these bodies and has no supported semantic name.
struct LeechBankSlot_OURS {
    LeechDef *m_pDef;
    void *m_pUserData;
    DLink m_Link;
    DDWORD m_UnknownTail;
};
typedef char LeechBankSlot_size[(sizeof(LeechBankSlot_OURS) == 0x18) ? 1 : -1];

// Native VA 0x490f68 is a zero-filled seven-dword StructBank-shaped region.
// Runtime init/term call sites support an explicitly managed bank. Current consumer
// externs still say ObjectBank<Leech>; integrators need to reconcile those shared views.
DECLARE_STRUCTBANK(g_LeechBank);
typedef char StructBank_view_size[(sizeof(g_LeechBank) == 0x1c) ? 1 : -1];

// Exact callback ABI from the ShogoMac BaseLeechFn symbol and current LeechDef view.
// Native B2.1 g_BaseLeechDef at VA 0x4890d0 points to this RVA (0x417f0).
DRESULT BaseLeechFn(Nexus *pNexus, Leech *pLeech, int msg, void *pUserData)
{
    if (msg == 0) {
        dl_Remove(&pLeech->m_Link);
        sb_Free(&g_LeechBank, pLeech);
    }
    return DE_OK;
}

// Existing source/API identity, OURS for Client.exe: native RVA 0x41820.
int ld_InitLeechBank()
{
    // Native call is sb_Init2(&bank, 0x18, 32, 32); return value is ignored.
    sb_Init2(&g_LeechBank, sizeof(LeechBankSlot_OURS), 0x20, 0x20);
    return 0;
}

// Existing source/API identity, OURS for Client.exe: native RVA 0x41840.
int ld_TermLeechBank()
{
    // Native helper is sb_Term2(&bank, 0), not ObjectBank's dtor path (flag 1).
    sb_Term(&g_LeechBank);
    return 0;
}

// Native Client4890d0 definition has callback and null parent.
LeechDef g_BaseLeechDef = {BaseLeechFn,0};
