// RECONSTRUCTED PARTIAL SOURCE -- NOT original Monolith source.
// AVP2 effects.cpp ancestry and Shogo Mac InitPan name; native TU and linkage scope unknown.
// InitPan is an ordinary externally declared partial-TU entry, pending recovery of its registration/callers.
// Native se_CreateData Client0x22af0 is reconstructed below; strict status requires the gate.
// OURS/native SEData view: vector offsets0/c/18/24, speed30, offset38, size40.
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "bdefs.h"
#include "clientmgr_client_deps_lt1.h"
#include "clientmgr_lt1.h"
// OURS: restore the memory interface included by the AVP2 effects.cpp ancestor.
#include "de_memory.h"
#include "matrix_ops.h"
// OURS: public effect-registration declarations, corresponding to the AVP2 effects.h
// interface; LT1 ee_ names/signatures are evidenced by Shogo Mac and the native callers.
// Original LT1 header text/placement is not recovered.
void ee_InitSurfaceEffects(CClientMgr *pClientMgr);
void ee_TermSurfaceEffects(CClientMgr *pClientMgr);
#include <ctype.h>
struct SEData
{
    DVector m_O;       // +0x00
    DVector m_P;       // +0x0c
    DVector m_Q;       // +0x18
    DVector m_Normal;   // +0x24
    float m_Speed[2];  // +0x30
    float m_Offset[2]; // +0x38
};
// Existing engine helper signatures; parent owns their canonical ABI declarations.
extern DBOOL ci_GetSurfaceBounds(SurfaceData *, DVector *, DVector *);
extern DRESULT cm_AddSurfaceEffect(CClientMgr*,SurfaceEffectDesc*);

SEData *se_CreateData(SurfaceData *pSurfaceData, int bSetOrigin, int argc, char **argv)
{
    SEData *pData;
    DVector vMin, vMax;

    pData = (SEData *)dalloc_z(0x40);
    VEC_COPY(pData->m_P, pSurfaceData->P);
    VEC_COPY(pData->m_Q, pSurfaceData->Q);
    VEC_INIT(pData->m_Normal);

    if (bSetOrigin && argc > 0)
    {
        if (ci_GetSurfaceBounds(pSurfaceData, &vMin, &vMax))
        {
            if (toupper(argv[0][0]) == 'C')
            {
                VEC_SUB(pSurfaceData->O, vMax, vMin);
                VEC_MULSCALAR(pSurfaceData->O, pSurfaceData->O, 0.5f);
                VEC_ADD(pSurfaceData->O, pSurfaceData->O, vMin);
            }
            else
            {
                pSurfaceData->O.x = (toupper(argv[0][0]) == 'B') ? vMin.x : vMax.x;
                pSurfaceData->O.y = (toupper(argv[0][1]) == 'B') ? vMin.y : vMax.y;
                pSurfaceData->O.z = (toupper(argv[0][2]) == 'B') ? vMin.z : vMax.z;
            }
        }
    }

    VEC_COPY(pData->m_O, pSurfaceData->O);
    return pData;
}

void* InitPan(SurfaceData *pSurfaceData, int argc, char **argv)
{
    SEData *pData;
    pData = se_CreateData(pSurfaceData, 0, argc, argv);
    if (pData)
    {
        if (argc >= 1)
            pData->m_Speed[0] = (float)atof(argv[0]);
        if (argc >= 2)
            pData->m_Speed[1] = (float)atof(argv[1]);
    }
    return pData;
}

typedef char SEData_size_check[(sizeof(SEData)==0x40)?1:-1];
typedef char SEData_speed_check[(offsetof(SEData,m_Speed)==0x30)?1:-1];

// Complete native callback/registration remainder; AVP2 effects.cpp ancestry.
// Pan_Update, native Client.exe RVA 0x22c50. Native returns EAX=1; SurfaceEffectDesc
// declares int UpdateEffect and documents 1 as ?surface changed?.
static int Pan_Update(SurfaceData *pSurfaceData, void *pVoidData)
{
    DVector vOffset; // OURS name
    SEData *pData = (SEData *)pVoidData;

    pData->m_Offset[0] += g_pClientMgr->m_FrameTime * pData->m_Speed[0];
    pData->m_Offset[1] += g_pClientMgr->m_FrameTime * pData->m_Speed[1];

    VEC_MULSCALAR(pSurfaceData->O, pSurfaceData->P, pData->m_Offset[0]);
    VEC_MULSCALAR(vOffset, pSurfaceData->Q, pData->m_Offset[1]);
    VEC_ADD(pSurfaceData->O, pSurfaceData->O, vOffset);
    VEC_ADD(pSurfaceData->O, pSurfaceData->O, pData->m_O);
    return 1;
}

// se_FreeData, native Client.exe RVA 0x22d20. Pan/Rotate/Warble term callbacks
// call this shared null-safe release helper.
static void se_FreeData(void *pData)
{
    if (pData)
        dfree(pData);
}

// Pan_Term, native Client.exe RVA 0x22d10.
static void Pan_Term(void *pData)
{
    se_FreeData(pData);
}

// Rotate_Init, native Client.exe RVA 0x22d40.
static void *Rotate_Init(SurfaceData *pSurfaceData, int argc, char **argv)
{
    SEData *pData;

    pData = se_CreateData(pSurfaceData, 1, argc, argv);
    if (pData) {
        // Native stores the parsed speed unscaled (no degree-to-radian factor, unlike the AVP2 seed) and
        // builds the normal with the member-wise VEC_CROSS (no Cross() temporary) [Client.exe 0x22d40].
        if (argc >= 2)
            pData->m_Speed[0] = (float)atof(argv[1]);
        VEC_CROSS(pData->m_Normal, pSurfaceData->P, pSurfaceData->Q);
    }
    return pData;
}

// Rotate_Update, native Client.exe RVA 0x22dc0. Its hand-inlined matrix arithmetic
// matches the Rotate_Update ancestry in AVP2 effects.cpp; B2.1's descriptor ABI supplies
// the int return omitted by that sibling source declaration.
static int Rotate_Update(SurfaceData *pSurfaceData, void *pVoidData)
{
    SEData *pData = (SEData *)pVoidData;
    DMatrix mat;
    DVector *pN, *pDP, *pDQ, *pP, *pQ;   // OURS names; native 0x22dc0 forms each vector's address before use
    pData->m_Speed[1] += g_pClientMgr->m_FrameTime * pData->m_Speed[0];
    pN = &pData->m_Normal;
    Mat_SetupRot(&mat, pN, pData->m_Speed[1]);
    pDP = &pSurfaceData->P;
    pP = &pData->m_P;
    MatVMul_3x3(pDP, &mat, pP);
    pDQ = &pSurfaceData->Q;
    pQ = &pData->m_Q;
    MatVMul_3x3(pDQ, &mat, pQ);
    return 1;
}

// Rotate_Term, native Client.exe RVA 0x22ff0.
static void Rotate_Term(void *pData)
{
    se_FreeData(pData);
}

// Warble_Init, native Client.exe RVA 0x23000.
static void *Warble_Init(SurfaceData *pSurfaceData, int argc, char **argv)
{
    SEData *pData;

    pData = se_CreateData(pSurfaceData, 1, argc, argv);
    if (pData) {
        if (argc >= 2)
            pData->m_Speed[0] = (float)atof(argv[1]);
        if (argc >= 3)
            pData->m_Speed[1] = (float)atof(argv[2]);
        pData->m_Offset[1] = 0.5f;
    }
    return pData;
}

// Warble_Update, native Client.exe RVA 0x23060.
static int Warble_Update(SurfaceData *pSurfaceData, void *pVoidData)
{
    SEData *pData = (SEData *)pVoidData;
    float fPScale, fQScale;

    pData->m_Offset[0] += g_pClientMgr->m_FrameTime * pData->m_Speed[0];
    pData->m_Offset[1] += g_pClientMgr->m_FrameTime * pData->m_Speed[1];
    fPScale = (float)cos(pData->m_Offset[0]) + 1.2f;
    fQScale = (float)sin(pData->m_Offset[1]) + 1.3f;
    // Member-wise macros: native has no DVector operator temporaries [Client.exe 0x23060].
    VEC_MULSCALAR(pSurfaceData->P, pData->m_P, fPScale);
    VEC_MULSCALAR(pSurfaceData->Q, pData->m_Q, fQScale);
    return 1;
}

// Warble_Term, native Client.exe RVA 0x23110.
static void Warble_Term(void *pData)
{
    se_FreeData(pData);
}

// The native table at VA 0x487710 contains exactly these three 16-byte records.
// Static storage/linkage and this C++ spelling follow the sibling seed, not recovered B2 source.
static SurfaceEffectDesc g_SurfaceEffects_OURS[] = {
    {"Pan",    InitPan,     Pan_Update,    Pan_Term},
    {"Rotate", Rotate_Init, Rotate_Update, Rotate_Term},
    {"Warble", Warble_Init, Warble_Update, Warble_Term}
};

// ee_InitSurfaceEffects (Shogo Mac ee_InitSurfaceEffects__FP10CClientMgr; AVP2 se_AddSurfaceEffects), native Client.exe RVA 0x23120; native iterates [0x487710,0x487740)
// in 16-byte steps and calls cm_AddSurfaceEffect for each table row.
void ee_InitSurfaceEffects(CClientMgr *pClientMgr)
{
    unsigned int i;
    for (i = 0; i < sizeof(g_SurfaceEffects_OURS) / sizeof(g_SurfaceEffects_OURS[0]); ++i)
        cm_AddSurfaceEffect(pClientMgr, &g_SurfaceEffects_OURS[i]);
}

// ee_TermSurfaceEffects (Shogo Mac ee_TermSurfaceEffects__FP10CClientMgr; AVP2 se_RemoveSurfaceEffects), native Client.exe RVA 0x23150; traverses m_pSurfaceEffects (+0xd28)
// and releases each linked registration record without rewriting the manager's head field.
void ee_TermSurfaceEffects(CClientMgr *pClientMgr)
{
    SurfaceEffectReg *pCur, *pNext;

    pCur = (SurfaceEffectReg *)pClientMgr->m_pSurfaceEffects;
    while (pCur) {
        pNext = pCur->m_pNext;
        dfree(pCur);
        pCur = pNext;
    }
}
