// Reconstructed source, not original Monolith source.
// ClientDE line systems and bounding spheres (Client.exe 0x33210-0x33919).
// Original file name unknown. Based on AVP2-Reconstructed src/client/linesystem.cpp
// and related Jupiter client/src/linesystem.cpp.
// Shogo Mac names the public routines. The m_bChanged field name is OURS.

#include <math.h>
#include <stddef.h>
#include "servermgr_lt1.h"
#include "clientmgr_lt1.h"
#include "client_de.h"
#include "struct_bank.h"

#include "line_system_lt1.h"

typedef char ls_line_view_size_check[(sizeof(LSLine) == 0x44) ? 1 : -1];
typedef char ls_line_view_system_offset[(offsetof(LSLine, m_pSystem) == 0x38) ? 1 : -1];
typedef char ls_line_view_prev_offset[(offsetof(LSLine, m_pPrev) == 0x3c) ? 1 : -1];
typedef char ls_line_view_next_offset[(offsetof(LSLine, m_pNext) == 0x40) ? 1 : -1];
typedef char ls_system_bank_offset[(offsetof(LineSystem_t, m_pLineBank) == 0x128) ? 1 : -1];
typedef char ls_system_changed_offset[(offsetof(LineSystem_t, m_bChanged) == 0x12c) ? 1 : -1];
typedef char ls_system_head_offset[(offsetof(LineSystem_t, m_LineHead) == 0x130) ? 1 : -1];
typedef char ls_system_min_offset[(offsetof(LineSystem_t, m_MinPos) == 0x174) ? 1 : -1];
typedef char ls_system_max_offset[(offsetof(LineSystem_t, m_MaxPos) == 0x180) ? 1 : -1];
typedef char ls_system_center_offset[(offsetof(LineSystem_t, m_SystemCenter) == 0x18c) ? 1 : -1];
typedef char ls_system_radius_offset[(offsetof(LineSystem_t, m_SystemRadius) == 0x198) ? 1 : -1];
typedef char ls_system_size_check[(sizeof(LineSystem_t) == 0x19c) ? 1 : -1];

// Copying the point components individually keeps the compiled body.
inline void linesystem_CopyDELineToLSLine(DELine *pIn, LSLine *pFillIn)
{
	int i;

	for(i=0; i < 2; i++)
	{
		VEC_COPY(pFillIn->m_Points[i].m_Pos, pIn->m_Points[i].m_Pos);
		pFillIn->m_Points[i].r = pIn->m_Points[i].r;
		pFillIn->m_Points[i].g = pIn->m_Points[i].g;
		pFillIn->m_Points[i].b = pIn->m_Points[i].b;
		pFillIn->m_Points[i].a = pIn->m_Points[i].a;
	}
}


inline void linesystem_CopyLSLineToDELine(LSLine *pIn, DELine *pFillIn)
{
	int i;

	for(i=0; i < 2; i++)
	{
		VEC_COPY(pFillIn->m_Points[i].m_Pos, pIn->m_Points[i].m_Pos);

		pFillIn->m_Points[i].r = pIn->m_Points[i].r;
		pFillIn->m_Points[i].g = pIn->m_Points[i].g;
		pFillIn->m_Points[i].b = pIn->m_Points[i].b;
		pFillIn->m_Points[i].a = pIn->m_Points[i].a;
	}
}


inline void linesystem_ExtendBounds(LineSystem_t *pSystem, DVector *pPt)
{
	VEC_MIN(pSystem->m_MinPos, pSystem->m_MinPos, *pPt);
	VEC_MAX(pSystem->m_MaxPos, pSystem->m_MaxPos, *pPt);
}


// Recomputes the bounding sphere. Inline in SetLineInfo and AddLine, with a standalone copy at 0x33820.
inline void linesystem_CalcExtents(LineSystem_t *pSystem)
{
	DVector half;

	VEC_SUB(half, pSystem->m_MaxPos, pSystem->m_MinPos);
	VEC_MULSCALAR(half, half, 0.5f);
	VEC_ADD(pSystem->m_SystemCenter, pSystem->m_MinPos, half);
	pSystem->m_SystemRadius = VEC_MAG(half) + 1.0f;
}


// Client.exe 0x33210. Released ClientDE slot +0x2ec.
HDELINE linesystem_GetNextLine(HLOCALOBJ hObj, HDELINE hPrev)
{
    LineSystem_t *pSystem = (LineSystem_t *)hObj;
    LSLine *pLine;
    if (!pSystem || pSystem->m_Object.m_ObjectType != OT_LINESYSTEM)
        return NULL;

    pLine = hPrev ? ((LSLine *)hPrev)->m_pNext : pSystem->m_LineHead.m_pNext;
    if (pLine == &pSystem->m_LineHead)
        return NULL;
    return (HDELINE)pLine;
}

// Client.exe 0x33250. Released ClientDE slot +0x2f0.
void linesystem_GetLineInfo(HDELINE hLine, DELine *pFillIn)
{
    if (!hLine || !pFillIn)
        return;
    linesystem_CopyLSLineToDELine((LSLine *)hLine, pFillIn);
}

// Client.exe 0x332b0. Released ClientDE slot +0x2f4.
void linesystem_SetLineInfo(HDELINE hLine, DELine *pInput)
{
    LSLine *pLine;
    if (!hLine || !pInput)
        return;

    pLine = (LSLine *)hLine;
    linesystem_CopyDELineToLSLine(pInput, pLine);
    linesystem_ExtendBounds(pLine->m_pSystem, &pLine->m_Points[0].m_Pos);
    linesystem_ExtendBounds(pLine->m_pSystem, &pLine->m_Points[1].m_Pos);
    linesystem_CalcExtents(pLine->m_pSystem);
    pLine->m_pSystem->m_bChanged = 1;
}

// Client.exe 0x33590. Released ClientDE slot +0x2f8.
HDELINE linesystem_AddLine(HLOCALOBJ hObj, DELine *pInput)
{
    LineSystem_t *pSystem = (LineSystem_t *)hObj;
    LSLine *pLine;
    if (!pSystem || !pInput || pSystem->m_Object.m_ObjectType != OT_LINESYSTEM)
        return NULL;

    pLine = (LSLine *)sb_Allocate(pSystem->m_pLineBank);
    pLine->m_pNext = &pSystem->m_LineHead;
    pLine->m_pPrev = pSystem->m_LineHead.m_pPrev;
    pLine->m_pPrev->m_pNext = pLine->m_pNext->m_pPrev = pLine;
    pLine->m_pSystem = pSystem;

    linesystem_CopyDELineToLSLine(pInput, pLine);
    linesystem_ExtendBounds(pSystem, &pLine->m_Points[0].m_Pos);
    linesystem_ExtendBounds(pSystem, &pLine->m_Points[1].m_Pos);
    linesystem_CalcExtents(pSystem);
    pSystem->m_bChanged = 1;
    return (HDELINE)pLine;
}

// Client.exe 0x338e0. Released ClientDE slot +0x2fc.
void linesystem_RemoveLine(HLOCALOBJ hObj, HDELINE hLine)
{
    LineSystem_t *pSystem;
    LSLine *pLine;
    if (!hObj || !hLine)
        return;

    pSystem = (LineSystem_t *)hObj;
    pLine = (LSLine *)hLine;
    if (pSystem->m_Object.m_ObjectType != OT_LINESYSTEM)
        return;

    pLine->m_pNext->m_pPrev = pLine->m_pPrev;
    pLine->m_pPrev->m_pNext = pLine->m_pNext;
    sb_Free(pSystem->m_pLineBank, pLine);
}
