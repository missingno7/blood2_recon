// RECONSTRUCTED PARTIAL SOURCE -- NOT original Monolith source.
// AVP2 effects.cpp ancestry and Shogo Mac InitPan name; native TU and linkage scope unknown.
// InitPan is an ordinary externally declared partial-TU entry, pending recovery of its registration/callers.
// Native se_CreateData Client0x22af0 is reconstructed below; strict status requires the gate.
// OURS/native SEData view: vector offsets0/c/18/24, speed30, offset38, size40.
#include <stdlib.h>
#include "bdefs.h"
#include "clientmgr_lt1.h"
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
extern void *dalloc_z(DDWORD);
extern DBOOL ci_GetSurfaceBounds(SurfaceData *, DVector *, DVector *);

SEData *se_CreateData(SurfaceData *pSurfaceData, int bSetOrigin, int argc, char **argv)
{
    SEData *pData;
    DVector vMin, vMax;

    pData = (SEData *)dalloc_z(0x40);
    pData->m_P = pSurfaceData->P;
    pData->m_Q = pSurfaceData->Q;
    pData->m_Normal.Init();

    if (bSetOrigin && argc > 0)
    {
        if (ci_GetSurfaceBounds(pSurfaceData, &vMin, &vMax))
        {
            if (toupper(argv[0][0]) == 'C')
            {
                pSurfaceData->O = vMax - vMin;
                pSurfaceData->O.x = pSurfaceData->O.x * 0.5f + vMin.x;
                pSurfaceData->O.y = pSurfaceData->O.y * 0.5f + vMin.y;
                pSurfaceData->O.z = pSurfaceData->O.z * 0.5f + vMin.z;
            }
            else
            {
                pSurfaceData->O.x = (toupper(argv[0][0]) == 'B') ? vMin.x : vMax.x;
                pSurfaceData->O.y = (toupper(argv[0][1]) == 'B') ? vMin.y : vMax.y;
                pSurfaceData->O.z = (toupper(argv[0][2]) == 'B') ? vMin.z : vMax.z;
            }
        }
    }

    pData->m_O = pSurfaceData->O;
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
