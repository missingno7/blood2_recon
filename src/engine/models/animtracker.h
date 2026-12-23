// OURS: animation tracker interface. Original file name unknown.
#ifndef ENGINE_ANIMTRACKER_H
#define ENGINE_ANIMTRACKER_H


#include "basetypes_de.h"

struct AnimTracker_t;
struct Model_t;

void trk_Init(AnimTracker_t *pTracker, Model_t *pModel, DDWORD iAnim);  // animtracker 0x1000 (S)
void trk_Update(AnimTracker_t *pTracker, DDWORD msDelta);  // animtracker 0x1055 (S)

#endif
