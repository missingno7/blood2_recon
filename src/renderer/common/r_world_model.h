#ifndef R_WORLD_MODEL_H
#define R_WORLD_MODEL_H

#include "r_object.h"

struct WorldData;

// A world model object (engine: WorldModelInstance_t).
struct WorldModelInstance_t
{
    DObject m_Object;
    WorldData *m_pWorldData;             // +0x128
    DMatrix m_Transform;                 // +0x12c
    DMatrix m_BackTransform;             // +0x16c, inverse of m_Transform
};

#endif
