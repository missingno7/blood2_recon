// BINARY_DECOMPILED reconstruction; this is not recovered Monolith source.
// Native identities below are supported by the ShogoMac API names and Blood II Client.exe.
// Exact original owner TU and native C++ tag identity remain unknown. Current renderer.cpp
// and dtxmgr.cpp consumers both spell the palette tag DEPalette_t, so this reconstruction follows
// that current canonical API spelling while treating the name as an integration choice.
// Struct/member names beyond established API/type spellings are OURS descriptive names.
// Native evidence: assets/b2.1/Client.exe, SHA-256
// EDF7442F26DCBEF72C3B69B4560D0FA41D6C9DAFA45E603FB12BD32FE6EB2DD7.

#include "bdefs.h"
#include "de_memory.h"
#include "dlink.h"
#include "palette_lt1.h"
#include <string.h>

typedef void (*PaletteVisitorFn)(DEPalette_t *, void *);

BOOL pal2_ArePalettesEqual(DEColor_t *pLeft, DEColor_t *pRight);

DEPalMgr_t *pal_CreatePalMgr()
{
    DEPalMgr_t *pMgr = (DEPalMgr_t *)dalloc(sizeof(DEPalMgr_t));
    DDWORD i;

    // Native CreatePalMgr allocates 0x16c without zero-fill, writes count zero,
    // then ties off each of the 30 sentinel links.
    pMgr->m_nPalettes = 0;
    for(i = 0; i < sizeof(pMgr->m_Buckets) / sizeof(pMgr->m_Buckets[0]); ++i) {
        pMgr->m_Buckets[i].m_pPrev = &pMgr->m_Buckets[i];
        pMgr->m_Buckets[i].m_pNext = &pMgr->m_Buckets[i];
    }
    return pMgr;
}

void pal_DestroyPalMgr(DEPalMgr_t *pMgr)
{
    DDWORD i;

    if(!pMgr)
        return;

    for(i = 0; i < sizeof(pMgr->m_Buckets) / sizeof(pMgr->m_Buckets[0]); ++i) {
        DLink *pHead = &pMgr->m_Buckets[i];
        DLink *pLink = pHead->m_pNext;
        while(pLink != pHead) {
            DLink *pNext = pLink->m_pNext;
            dfree(pLink->m_pData);
            pLink = pNext;
        }
    }
    dfree(pMgr);
}

DEPalette_t *pal_GetPalette(DEPalMgr_t *pMgr, DDWORD *pKeys, DEColor_t *pColors)
{
    DDWORD bucketIndex;
    DLink *pHead;
    DLink *pLink;
    DEPalette_t *pPalette;

    if(!pMgr)
        return 0;

    // The first key selects a bucket; both keys and all 0x400 color bytes
    // identify an existing palette.
    bucketIndex = pKeys[0] % (sizeof(pMgr->m_Buckets) / sizeof(pMgr->m_Buckets[0]));
    pHead = &pMgr->m_Buckets[bucketIndex];
    for(pLink = pHead->m_pNext; pLink != pHead; pLink = pLink->m_pNext) {
        pPalette = (DEPalette_t *)pLink->m_pData;
        if(pPalette->m_Keys[0] != pKeys[0])
            continue;
        if(pPalette->m_Keys[1] != pKeys[1])
            continue;
        if(pal2_ArePalettesEqual((DEColor_t*)pPalette->m_Colors, pColors))
            return pPalette;
    }

    // Native call at 0x42f2d requests 0x418 from the zero-filling dalloc_z
    // wrapper (0x1c6c0). The renderer-data slot therefore starts null.
    pPalette = (DEPalette_t *)dalloc_z(sizeof(DEPalette_t));
    memcpy(pPalette->m_Colors, pColors, sizeof(pPalette->m_Colors));
    pPalette->m_Keys[0] = pKeys[0];
    pPalette->m_Keys[1] = pKeys[1];
    pPalette->m_Link.m_pData = pPalette;
    dl_Insert(pHead, &pPalette->m_Link);
    ++pMgr->m_nPalettes;
    return pPalette;
}

BOOL pal2_ArePalettesEqual(DEColor_t *pLeft, DEColor_t *pRight)
{
    DDWORD *p = (DDWORD*)pLeft;
    DDWORD *q = (DDWORD*)pRight;
    DDWORD *end = p + 256;
    while(p < end) {
        if(*p != *q) return 0;
        ++p;
        ++q;
    }
    return TRUE;
}

void pal_ForEachPalette(DEPalMgr_t *pMgr, PaletteVisitorFn pCallback, void *pUser)
{
    DDWORD i;

    if(!pMgr)
        return;

    for(i = 0; i < sizeof(pMgr->m_Buckets) / sizeof(pMgr->m_Buckets[0]); ++i) {
        DLink *pHead = &pMgr->m_Buckets[i];
        DLink *pLink = pHead->m_pNext;
        while(pLink != pHead) {
            // Native saves the next link before calling back, allowing the
            // callback to remove/free the current palette.
            DLink *pNext = pLink->m_pNext;
            pCallback((DEPalette_t *)pLink->m_pData, pUser);
            pLink = pNext;
        }
    }
}


// Client.exe 0x43010 (render.cpp r_DeletePalette's callee; last function of this unit, before the world
// info parser).
void pal_DeletePalette(DEPalMgr_t *pMgr, DEPalette_t *pPalette)
{
    if(pMgr && pPalette) {
        dl_Remove(&pPalette->m_Link);
        dfree(pPalette);
    }
}
