// nexus.h -- the LT1 nexus: leeches attached to an engine object are told about its events.
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Location: the Shogo 2.2 beta debug server.dll asserts in "\Proj\De\Shared\nexus.h" (nexus_Term, line 0x78); the engine
//   source directory DE\Shared is where nexus.cpp / leech.cpp live.
// Evidence for the inline set (the -Od debug build keeps inlines out of line, so they show as functions):
//   nexus_Init  debug 0x30c20, called by model_Construct with (p+0x34, p): dl_TieOff((DLink*)&pNexus->m_LeechHead);
//               pNexus->m_pData = pData; return 0.
//   nexus_Term  debug 0x30c50, called by model_Destroy with (p+0x34): nexus_SendMessage(pNexus, 0, 0); assert that the
//               list is empty again (string "pNexus->m_LeechHead.m_pNext == (DLink*)&pNexus->m_LeechHead"); return 0.
//   Release: both expand inline in model_Construct / model_Destroy (Client.exe 0x37190 / 0x37220, Server.dll 0x145a5 /
//   0x1462f); nexus_SendMessage is the only out-of-line function (nexus.cpp: Client 0x41850, Server 0x1a318).
//   The Nexus structure is the released basetypes_de.h one (CheapDLink head + user data, "set in nexus_Init").
//   Jupiter / Shogo Linux / Shogo Mac nexus.h are the later class form (singly linked leeches) and are not copied.
// Ours: the Leech / LeechDef types, the leech bank, the g_BaseLeechDef extern and the Client leech inlines
//   nexus_CreateLeech / nexus_AddLeech live in leech_lt1.h, not here. Measured (candidates/sonnet-nexus/REPORT.txt), in
//   model_construct.cpp: the struct_bank.h part (+80 front-end ids) loses Server quat_ConvertToMatrixTransposed, the
//   g_BaseLeechDef extern loses Client model_GenerateGeometry, and the Leech types (+20) move Client
//   model_GetNodeTransform's front-end key comparisons out of the native window; this part alone (Init, Term) is
//   strict-neutral in both images.

#ifndef __NEXUS_H__
#define __NEXUS_H__

#include "dlink.h"

// Nexus->Leech messages.
#define NEXUS_NEXUSDESTROY  0   // Nexus is being destroyed.

// NOTE: The Nexus structure is defined in basetypes_de.h because the Model structure uses it.

// Every leech of the nexus gets the message (nexus.cpp).
DRESULT nexus_SendMessage(Nexus *pNexus, int msg, void *pUserData);

INLINE_FN DRESULT nexus_Init(Nexus *pNexus, void *pData)
{
    dl_TieOff((DLink*)&pNexus->m_LeechHead);
    pNexus->m_pData = pData;
    return DE_OK;
}

INLINE_FN DRESULT nexus_Term(Nexus *pNexus)
{
    nexus_SendMessage(pNexus, NEXUS_NEXUSDESTROY, 0);
    ASSERT(pNexus->m_LeechHead.m_pNext == (DLink*)&pNexus->m_LeechHead);
    return DE_OK;
}

#endif  // __NEXUS_H__
