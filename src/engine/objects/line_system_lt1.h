// OURS: line system layout. Original file name unknown.
#ifndef ENGINE_LINE_SYSTEM_LT1_H
#define ENGINE_LINE_SYSTEM_LT1_H

#include "client_de.h"
#include "dobject_lt1.h"
#include "struct_bank.h"

struct LineSystem_t;

// Shogo names LineSystem_t. OURS: LSLine_t follows the later LSLine name.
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
    BOOL m_bChanged;       // OURS: field name. The original initializes it to 1.
    LSLine m_LineHead;
    DVector m_MinPos, m_MaxPos, m_SystemCenter;
    float m_SystemRadius;
} LineSystem;

#endif
