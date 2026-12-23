// Reconstructed source, not original Monolith source.
// Palette registration, lookup and lifetime. Original file name unknown.
// Shogo Mac symbols supply the API names. DEPalette_t is OURS.

#include "bdefs.h"
#include "de_memory.h"
#include "dlink.h"
#include "palette_lt1.h"
#include <string.h>

typedef void (*PaletteVisitorFn)(DEPalette_t *, void *);

static BOOL pal2_ArePalettesEqual(DEColor_t *pLeft, DEColor_t *pRight);

DEPalMgr_t *pal_CreatePalMgr()
{
    DEPalMgr_t *pMgr = (DEPalMgr_t *)dalloc(sizeof(DEPalMgr_t));
    DDWORD i;

// The 0x16c-byte manager starts with 30 self-linked bucket sentinels.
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

// The allocation is zero-filled, so the renderer data starts null.
// Client.exe 0x42f2d calls dalloc_z at 0x1c6c0.
    pPalette = (DEPalette_t *)dalloc_z(sizeof(DEPalette_t));
    memcpy(pPalette->m_Colors, pColors, sizeof(pPalette->m_Colors));
    pPalette->m_Keys[0] = pKeys[0];
    pPalette->m_Keys[1] = pKeys[1];
    pPalette->m_Link.m_pData = pPalette;
    dl_Insert(pHead, &pPalette->m_Link);
    ++pMgr->m_nPalettes;
    return pPalette;
}

static BOOL pal2_ArePalettesEqual(DEColor_t *pLeft, DEColor_t *pRight)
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
// Saving the next link lets the callback free the current palette.
            DLink *pNext = pLink->m_pNext;
            pCallback((DEPalette_t *)pLink->m_pData, pUser);
            pLink = pNext;
        }
    }
}


// Client.exe 0x43010. Called by r_DeletePalette.
void pal_DeletePalette(DEPalMgr_t *pMgr, DEPalette_t *pPalette)
{
    if(pMgr && pPalette) {
        dl_Remove(&pPalette->m_Link);
        dfree(pPalette);
    }
}
