// LT1 Leech shared native view. Names follow existing Shogo-supported consumers.
// Native bank allocates 24-byte records; consumed Leech fields occupy first20 bytes.
// The unobserved final bank-slot dword has no supported field interpretation.
#ifndef LEECH_LT1_H_OURS
#define LEECH_LT1_H_OURS
#include "struct_bank.h"
#include "dlink.h"
class Leech;
typedef struct LeechDef_t {
 DRESULT (*m_Fn)(Nexus*,Leech*,int,void*);
 struct LeechDef_t *m_pParent;
} LeechDef;
class Leech { public: LeechDef *m_pDef; void *m_pUserData; DLink m_Link; };
extern StructBank g_LeechBank;
extern LeechDef g_BaseLeechDef;
#endif
