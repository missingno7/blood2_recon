// OURS: reconstructed LT1 declaration.
#ifndef ENGINE_LINE_SYSTEM_LT1_H
#define ENGINE_LINE_SYSTEM_LT1_H

#include "client_de.h"
#include "dobject_lt1.h"
#include "struct_bank.h"

struct LineSystem_t;

// LineSystem_t follows Shogo naming; LSLine_t tag spelling is OURS after the
// descendant LSLine. Point/prev/next fields and 0x44-byte size are native-measured.
struct LSLinePoint
{
    DVector m_Pos;
    float r, g, b, a;
};

typedef struct LSLine_t
{
    LSLinePoint m_Points[2];
    LineSystem_t *m_pSystem;
    LSLine_t *m_pPrev, *m_pNext;
} LSLine;

typedef struct LineSystem_t
{
    DObject m_Object;
    StructBank *m_pLineBank;
    BOOL m_bChanged;       // OURS label; native stores DWORD 1 at +0x12c.
    LSLine m_LineHead;
    DVector m_MinPos, m_MaxPos, m_SystemCenter;
    float m_SystemRadius;
} LineSystem;

#endif
