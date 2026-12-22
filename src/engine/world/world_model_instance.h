// OURS: reconstructed LT1 declarations.
#ifndef ENGINE_WORLD_MODEL_INSTANCE_H
#define ENGINE_WORLD_MODEL_INSTANCE_H

// Bank 2 allocates 0x1ac for a DObject, its WorldData pointer and both transforms.
struct WorldModelInstance_t
{
    DObject     m_Object;
    WorldData   *m_pWorldData;      // +0x128 (FillPacketFromInfo) (ours)
    DMatrix     m_Transform;        // +0x12c (MoveObject.cpp RetransformWorldModel) (A)
    DMatrix     m_BackTransform;    // +0x16c inverse transform (FullIntersectLine.cpp)
};

#endif
