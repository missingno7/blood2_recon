// OURS: world segment query declarations. Original file name unknown.
#ifndef ENGINE_FULL_INTERSECT_LINE_H
#define ENGINE_FULL_INTERSECT_LINE_H


#include "bdefs.h"

struct WorldBsp_t;

extern DDWORD g_IntersectTicks;  // Server.dll 0x4f594 (A names)
extern DDWORD g_nIntersectCalls;  // Server.dll 0x4f598

extern float g_IntersectLength;  // Server.dll 0x4f59c

BOOL i_IntersectSegment(IntersectQuery *pQuery, IntersectInfo *pInfo, struct WorldBsp_t *pWorldBsp, int bServer);

#endif
