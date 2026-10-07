// RECONSTRUCTED PARTIAL SOURCE -- NOT original Monolith source.
// AVP2 effects.cpp ancestry and Shogo Mac InitPan name; native TU and linkage scope unknown.
// InitPan is an ordinary externally declared partial-TU entry, pending recovery of its registration/callers.
// se_CreateData is a declaration-only dependency at Client 0x22af0, not a reconstructed strict body.
// OURS view: only the speed fields at +0x30/+0x34 are used/proven here; the prefix is unknown.
#include <stdlib.h>
#include "bdefs.h"
#include "clientmgr_lt1.h"
struct SEData { unsigned char unknown_00_2f[0x30]; float m_Speed[2]; };
SEData *se_CreateData(SurfaceData *, int, int, char **);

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
