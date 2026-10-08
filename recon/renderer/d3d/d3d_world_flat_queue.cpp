// OURS: binary-guided ordinary flat polygon queue, B2 [169e0,16a3f).
// Native allocation is unchecked; both routes write the new PolyQ record.
#include "r_slots.h"
#define ASSERT(exp)
#include "struct_bank.h"
struct WorldPoly;
struct PolyQ
{
 WorldPoly *m_pPoly;
 uint32 m_VertexOffset,m_VertexCount,m_Rebuild,m_ClipMask;
 PolyQ *m_pNext;
};
extern StructBank g_ObjectQueueBank;
extern PolyQ *g_FlatQHead;
extern uint32 g_ClipMask;
void r_QueueFlatPoly(WorldPoly *poly)
{
 PolyQ *entry=(PolyQ *)sb_Allocate(&g_ObjectQueueBank);
 entry->m_pPoly=poly;
 entry->m_pNext=g_FlatQHead;
 entry->m_ClipMask=g_ClipMask;
 g_FlatQHead=entry;
}
