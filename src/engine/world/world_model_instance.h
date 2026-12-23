// OURS: world model instance layout. Original file name unknown.
#ifndef ENGINE_WORLD_MODEL_INSTANCE_H
#define ENGINE_WORLD_MODEL_INSTANCE_H

// Object bank 2 stores a 0x1ac-byte record with the object, BSP data, and both transforms.
struct WorldModelInstance_t
{
    DObject     m_Object;
    WorldData   *m_pWorldData;      // OURS: member name.
    DMatrix     m_Transform;        // World model to world space. Name from AVP2-Reconstructed.
    DMatrix     m_BackTransform;    // World space to world model.
};

#endif
