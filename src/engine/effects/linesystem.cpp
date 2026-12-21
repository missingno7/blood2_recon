// Private candidate for the unmapped Client.exe line-system unit (RVA 0x33210..0x33919).
// This is reconstructed ordinary C++ from the AVP2/Jupiter source family and the target's
// static instructions; it is not original Monolith source. Do not promote without parent review.
//
// Original owner is probably the client line-system translation unit (AVP2/Jupiter:
// src/client/linesystem.cpp and client/src/linesystem.cpp). Shogo Mac names the five public
// routines and nearby helpers, but attributes them to `DemoMgr.cpp | setupobject.cpp` with low
// confidence, so neither that exact TU nor the target source path is asserted here.
//
// The private views below use native offsets proved by Client.exe 2.1 static disassembly:
// DObject base size 0x128; bank +0x128; changed +0x12c; circular head +0x130; endpoints +0x174
// and +0x180; center +0x18c; radius +0x198; LineSystem size 0x19c; LSLine size 0x44.
// `m_bChanged` is an OURS field label (native code stores 1 to +0x12c after Set/Add).

#include <math.h>
#include <stddef.h>
#include "servermgr_lt1.h"
#include "clientmgr_lt1.h"
#include "client_de.h"
#include "struct_bank.h"

struct LineSystemView_OURS;

struct LSLineView_OURS
{
    DELinePt       m_Points[2];
    LineSystemView_OURS *m_pSystem;
    LSLineView_OURS *m_pPrev;
    LSLineView_OURS *m_pNext;
};

struct LineSystemView_OURS
{
    DObject        m_Object;
    StructBank    *m_pLineBank;
    DDWORD         m_bChanged;       // OURS label; native stores DWORD 1 at +0x12c.
    LSLineView_OURS m_LineHead;
    DVector        m_MinPos;
    DVector        m_MaxPos;
    DVector        m_SystemCenter;
    float          m_SystemRadius;
};

typedef char ls_line_view_size_check[(sizeof(LSLineView_OURS) == 0x44) ? 1 : -1];
typedef char ls_line_view_system_offset[(offsetof(LSLineView_OURS, m_pSystem) == 0x38) ? 1 : -1];
typedef char ls_line_view_prev_offset[(offsetof(LSLineView_OURS, m_pPrev) == 0x3c) ? 1 : -1];
typedef char ls_line_view_next_offset[(offsetof(LSLineView_OURS, m_pNext) == 0x40) ? 1 : -1];
typedef char ls_system_bank_offset[(offsetof(LineSystemView_OURS, m_pLineBank) == 0x128) ? 1 : -1];
typedef char ls_system_changed_offset[(offsetof(LineSystemView_OURS, m_bChanged) == 0x12c) ? 1 : -1];
typedef char ls_system_head_offset[(offsetof(LineSystemView_OURS, m_LineHead) == 0x130) ? 1 : -1];
typedef char ls_system_min_offset[(offsetof(LineSystemView_OURS, m_MinPos) == 0x174) ? 1 : -1];
typedef char ls_system_max_offset[(offsetof(LineSystemView_OURS, m_MaxPos) == 0x180) ? 1 : -1];
typedef char ls_system_center_offset[(offsetof(LineSystemView_OURS, m_SystemCenter) == 0x18c) ? 1 : -1];
typedef char ls_system_radius_offset[(offsetof(LineSystemView_OURS, m_SystemRadius) == 0x198) ? 1 : -1];
typedef char ls_system_size_check[(sizeof(LineSystemView_OURS) == 0x19c) ? 1 : -1];

// AVP2 helper algorithms, back-evolved to native LT1 views.
// Same native-evidenced copy form as linesystem_CopyLSLineView_OURSToDELine below (VEC_COPY for m_Pos).
inline void linesystem_CopyDELineToLSLineView_OURS(DELine *pIn, LSLineView_OURS *pFillIn)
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


// Source form: the seed's per-point member copy; m_Pos is copied with VEC_COPY (x,y,z) instead of
// a DVector assignment, because native GetLineInfo 0x33250 copies each point as one inline dword
// sequence. A whole DELinePt struct copy compiles to rep movsd, which native does not use.
inline void linesystem_CopyLSLineView_OURSToDELine(LSLineView_OURS *pIn, DELine *pFillIn)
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


inline void linesystem_ExtendBounds(LineSystemView_OURS *pSystem, DVector *pPt)
{
	VEC_MIN((pSystem)->m_MinPos, (pSystem)->m_MinPos, *pPt);
	VEC_MAX((pSystem)->m_MaxPos, (pSystem)->m_MaxPos, *pPt);
}


// Seed declares this inline; native SetLineInfo and AddLine inline it, and a standalone copy is
// also present at 0x33820. The DVector operator forms (-, +, Mag()) compile with extra stack
// temporaries that native lacks; VEC_SUB/VEC_MULSCALAR/VEC_ADD/VEC_MAG match native's order.
inline void linesystem_CalcExtents(LineSystemView_OURS *pSystem)
{
	DVector half;

	VEC_SUB(half, pSystem->m_MaxPos, pSystem->m_MinPos);
	VEC_MULSCALAR(half, half, 0.5f);
	VEC_ADD(pSystem->m_SystemCenter, pSystem->m_MinPos, half);
	pSystem->m_SystemRadius = VEC_MAG(half) + 1.0f;
}


// Target ClientDE callback, RVA 0x33210 (53 bytes), public identity from AppHeaders slot +0x2ec.
HDELINE linesystem_GetNextLine(HLOCALOBJ hObj, HDELINE hPrev)
{
    LineSystemView_OURS *pSystem = (LineSystemView_OURS *)hObj;
    LSLineView_OURS *pLine;
    if (!pSystem || pSystem->m_Object.m_ObjectType != OT_LINESYSTEM)
        return NULL;

    pLine = hPrev ? ((LSLineView_OURS *)hPrev)->m_pNext : pSystem->m_LineHead.m_pNext;
    if (pLine == &pSystem->m_LineHead)
        return NULL;
    return (HDELINE)pLine;
}

// Target ClientDE callback, RVA 0x33250 (84 bytes), public identity from AppHeaders slot +0x2f0.
void linesystem_GetLineInfo(HDELINE hLine, DELine *pFillIn)
{
    if (!hLine || !pFillIn)
        return;
    linesystem_CopyLSLineView_OURSToDELine((LSLineView_OURS *)hLine, pFillIn);
}

// Target ClientDE callback, RVA 0x332b0 (728 bytes), public identity from AppHeaders slot +0x2f4.
// Seed member form: pLine->m_pSystem is read at each call after the copy (native reloads it there).
void linesystem_SetLineInfo(HDELINE hLine, DELine *pInput)
{
    LSLineView_OURS *pLine;
    if (!hLine || !pInput)
        return;

    pLine = (LSLineView_OURS *)hLine;
    linesystem_CopyDELineToLSLineView_OURS(pInput, pLine);
    linesystem_ExtendBounds(pLine->m_pSystem, &pLine->m_Points[0].m_Pos);
    linesystem_ExtendBounds(pLine->m_pSystem, &pLine->m_Points[1].m_Pos);
    linesystem_CalcExtents(pLine->m_pSystem);
    pLine->m_pSystem->m_bChanged = 1;
}

// Target ClientDE callback, RVA 0x33590 (653 bytes), public identity from AppHeaders slot +0x2f8.
HDELINE linesystem_AddLine(HLOCALOBJ hObj, DELine *pInput)
{
    LineSystemView_OURS *pSystem = (LineSystemView_OURS *)hObj;
    LSLineView_OURS *pLine;
    if (!pSystem || !pInput || pSystem->m_Object.m_ObjectType != OT_LINESYSTEM)
        return NULL;

    pLine = (LSLineView_OURS *)sb_Allocate(pSystem->m_pLineBank);
    pLine->m_pNext = &pSystem->m_LineHead;
    pLine->m_pPrev = pSystem->m_LineHead.m_pPrev;
    // Seed chained link form; native stores pNext->m_pPrev before pPrev->m_pNext.
    pLine->m_pPrev->m_pNext = pLine->m_pNext->m_pPrev = pLine;
    pLine->m_pSystem = pSystem;

    linesystem_CopyDELineToLSLineView_OURS(pInput, pLine);
    linesystem_ExtendBounds(pSystem, &pLine->m_Points[0].m_Pos);
    linesystem_ExtendBounds(pSystem, &pLine->m_Points[1].m_Pos);
    linesystem_CalcExtents(pSystem);
    pSystem->m_bChanged = 1;
    return (HDELINE)pLine;
}

// Target RVA 0x33820 (189 bytes), semantically proven as the extents helper by its callers/body.
// Public source name `linesystem_CalcExtents` is a likely AVP2/Jupiter-family identity only.

// Target ClientDE callback, RVA 0x338e0 (57 bytes), public identity from AppHeaders slot +0x2fc.
void linesystem_RemoveLine(HLOCALOBJ hObj, HDELINE hLine)
{
    LineSystemView_OURS *pSystem;
    LSLineView_OURS *pLine;
    if (!hObj || !hLine)
        return;

    pSystem = (LineSystemView_OURS *)hObj;
    pLine = (LSLineView_OURS *)hLine;
    if (pSystem->m_Object.m_ObjectType != OT_LINESYSTEM)
        return;

    pLine->m_pNext->m_pPrev = pLine->m_pPrev;
    pLine->m_pPrev->m_pNext = pLine->m_pNext;
    sb_Free(pSystem->m_pLineBank, pLine);
}
