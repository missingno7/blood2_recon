// Client object layouts for cameras, lights, containers, sprites, particles, and polygrids.
// Original file name unknown. Related source: AVP2-Reconstructed include/de_objects.h.
// Particle and polygrid type names follow Shogo Mac. Most member names follow AVP2-Reconstructed.
// Reconstructed source, not original Monolith source.

#ifndef __DE_OBJECTS_LT1_H__
#define __DE_OBJECTS_LT1_H__

class CameraInstance : public DObject
{
public:
    int         m_Left;             // +0x128 [ci_GetCameraRect/SetCameraRect]
    int         m_Top;              // +0x12c
    int         m_Right;            // +0x130
    int         m_Bottom;           // +0x134
    float       m_xFov;             // +0x138 [ci_GetCameraFOV]
    float       m_yFov;             // +0x13c
    int         m_bFullScreen;      // The setter writes a DWORD and the getter reads a byte.
    DVector     m_LightAdd;         // +0x144 [ci_Get/SetCameraLightAdd]
};

class LightObject : public DObject     // OURS: the released headers already use the DynamicLight tag.
{
public:
    float       m_LightRadius;      // +0x128 [ci_GetLightRadius/SetLightRadius]
};

struct CIWorldData;                 // OURS: clientde_impl.cpp's view of WorldData_t (original, transformed BSP)

class ContainerObject : public DObject // OURS: the released headers already use the ContainerInstance tag.
{
public:
    struct CIWorldData *m_pWorldData;   // +0x128 [_RecurseAndFindContainers] (A WorldModelInstance; view in clientde_impl.cpp)
    DMatrix     m_Transform;        // +0x12c container -> world space
    DMatrix     m_BackTransform;    // +0x16c world -> container space [_RecurseAndFindContainers] (A)
    WORD        m_ContainerCode;    // +0x1ac [ci_GetContainerCode]
};

// The released DEParticle fields come first. Shogo Mac names PSParticle_t.
// Including the shared particle declarations changes ClipBoxIntoTree2 and ci_SetListener.
typedef struct PSParticle_t : public DEParticle
{
    DVector     m_Pos;              // +0x1c
    float       m_Lifetime;         // +0x28
    PSParticle_t *m_pPrev;   // +0x2c
} PSParticle;

// Keep the tracker opaque here. The full particle header changes collision code and ci_FitPolyGrid.
typedef struct ParticleSystem_t : public DObject  // Shogo names ParticleSystem_t.
{
    PSParticle  m_ParticleHead;     // +0x128 list head [LTClientDE::AddParticle, ci_GetParticles]
    struct StructBank_t *m_pParticleBank;   // +0x158 [LTClientDE::AddParticle: sb_Allocate; ci_RemoveParticle]
    struct SharedTexture *m_pCurTexture;    // +0x15c
    DBYTE       m_SoftwareR;        // +0x160 [ci_SetSoftwarePSColor] (A)
    DBYTE       m_SoftwareG;        // +0x161 (A)
    DBYTE       m_SoftwareB;        // +0x162 (A)
    DBYTE       m_Unknown163;
    struct Sprite_t *m_pSprite;     // +0x164
    BYTE        m_SpriteTracker[0x14]; // +0x168, 0x14 bytes
    DVector     m_SystemCenter;     // +0x17c
    float       m_SystemRadius;     // +0x188
    DVector     m_OldCenter;        // +0x18c
    float       m_OldRadius;        // +0x198
    DDWORD      m_nParticles;       // +0x19c (A)
    DDWORD      m_nChangedParticles;    // +0x1a0 (A)
    DVector     m_MinPos;           // +0x1a4 (A)
    DVector     m_MaxPos;           // +0x1b0 (A)
    float       m_GravityAccel;     // +0x1bc [ci_SetupParticleSystem] (A)
    float       m_ParticleRadius;   // +0x1c0 (A)
    DDWORD      m_PSFlags;          // OURS: name for the PS_ flags.
} ParticleSystem;

struct Sprite_t;                    // (S) sprite.h types (LoadSprite, spr_InitTracker)
struct SpriteTracker_t;

typedef struct PolyGrid_t : public DObject     // Shogo names PolyGrid_t.
{
    char        *m_Data;            // +0x128 [ci_GetPolyGridInfo] (A)
    unsigned short *m_Indices;      // +0x12c (PGTerm)
    struct Sprite_t *m_pSprite;     // +0x130 [ci_SetPolyGridTexture] (A)
    BYTE        m_SpriteTracker[0x148 - 0x134];  // +0x134 SpriteTracker (A)
    SharedTexture *m_pEnvMap;       // +0x148 [ci_SetPolyGridEnvMap] (A)
    float       m_xPan;             // +0x14c [ci_Get/SetPolyGridTextureInfo] (A)
    float       m_yPan;             // +0x150 (A)
    float       m_xScale;           // +0x154 (A)
    float       m_yScale;           // +0x158 (A)
    DDWORD      m_nTris, m_nIndices; // +0x15c, +0x160 (PGInit)
    DLink       m_LeafLinks;        // +0x164 (PGInit, obj_RemovePolyGridFromLeaves)
    DDWORD      m_Width;            // +0x170 [ci_GetPolyGridInfo, ci_FitPolyGrid] (A)
    DDWORD      m_Height;           // +0x174 (A)
    PGColor     m_ColorTable[256];  // +0x178 (A)
} PolyGrid;

class SpriteObject : public DObject    // OURS: name. The server view uses SpriteInstance.
{
public:
    BYTE        m_SpriteTracker[0x13c - 0x128]; // +0x128 SpriteTracker_t
    HPOLY       m_ClipperPoly;       // +0x13c
    DDWORD      m_SCImpl;           // +0x140 the embedded SpriteControl implementation (A m_SCImpl) [LTClientDE::GetSpriteControl]
};

#endif  // __DE_OBJECTS_LT1_H__
