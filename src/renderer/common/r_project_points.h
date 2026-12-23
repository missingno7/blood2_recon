#ifndef R_PROJECT_POINTS_H
#define R_PROJECT_POINTS_H

#include "ours_lt1_view_params.h"
#include "r_projection.h"
#include "r_texcoord_policy.h"

// Project a vertex sequence and apply its texture-coordinate policy. Shogo Mac r_ProjectPoints3 0x154f60.
template<class V>
inline void r_ProjectPoint(V *pVert)
{
    r_ProjectPoint2(pVert, &g_ViewParams);
}

template<class V, class TC>
inline void r_ProjectPoints3(V *pVerts, int nVerts, TC *coords)
{
    while(nVerts)
    {
        --nVerts;
        r_ProjectPoint(pVerts);
        TC::HandleTCoords(pVerts);
        ++pVerts;
    }
}

template<class V>
inline void r_ProjectPoints(V *pVerts, int nVerts)
{
    r_ProjectPoints3(pVerts, nVerts, (TCoord_NoTranslate *)NULL);
}

#endif
