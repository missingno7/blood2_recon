// Native LT1 palette records. Field names are reconstructed descriptive names.
// Renderer Colour tag and DTX DEColor_t tag preserve existing native API views.
// Both four-byte records use alpha/red/green/blue order; original tag lineage uncertain.
#ifndef ENGINE_PALETTE_LT1_H
#define ENGINE_PALETTE_LT1_H
#include "dlink.h"
struct Colour { unsigned char a,r,g,b; };
struct DEColor_t { unsigned char a,r,g,b; };
struct DEPalMgr_t { DLink m_Buckets[30]; unsigned long m_nPalettes; };
struct DEPalette_t {
 DLink m_Link;
 void *m_pRenderData;
 unsigned long m_Keys[2];
 Colour m_Colors[256];
};
typedef char PaletteSize_OURS[(sizeof(DEPalette_t)==0x418)?1:-1];
typedef char PalMgrSize_OURS[(sizeof(DEPalMgr_t)==0x16c)?1:-1];
#endif
