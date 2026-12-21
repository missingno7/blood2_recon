// Keep these declarations local to preserve historical compiler context.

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
