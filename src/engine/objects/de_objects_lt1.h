// de_objects_lt1.h -- LT1 client-object subclasses used by clientde_impl.cpp (layout).
// RECONSTRUCTED HEADER -- Blood II reconstruction project, lineage-mining pass; NOT original source.
// Class and member names: AVP2-Reconstructed include/de_objects.h (A). Offsets: Blood II 2.1 Client.exe
// accessors (ClientDE functions of clientde_impl.cpp, cited per member). DObject (servermgr_lt1.h) is
// 0x128 bytes; the subclass members follow it directly (the camera rect at +0x128 confirms the size).
// Original file: de_objects.h (later-generation name; LT1 location unknown).
// Layout evidence (clientde_impl.cpp 0x4c40..0x6e00, 0xa1b0..0xaf30): PSParticle_t / ParticleSystem_t / PolyGrid_t (Shogo
// Mac type names; AVP2 members), SpriteObject (name ours), ContainerObject's world data / back transform.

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
    int         m_bFullScreen;      // +0x140 [ci_SetCameraRect stores a dword, ci_GetCameraRect reads a byte]
    DVector     m_LightAdd;         // +0x144 [ci_Get/SetCameraLightAdd]
};

class LightObject : public DObject     // name ours (AVP2 DynamicLight; that tag is a released AppHeaders struct here)
{
public:
    float       m_LightRadius;      // +0x128 [ci_GetLightRadius/SetLightRadius]
};

struct CIWorldData;                 // OURS: clientde_impl.cpp's view of WorldData_t (original, transformed BSP)

class ContainerObject : public DObject // name ours (AVP2 ContainerInstance; released AppHeaders tag)
{
public:
    struct CIWorldData *m_pWorldData;   // +0x128 [_RecurseAndFindContainers] (A WorldModelInstance; view in clientde_impl.cpp)
    DMatrix     m_Transform;        // +0x12c container -> world space
    DMatrix     m_BackTransform;    // +0x16c world -> container space [_RecurseAndFindContainers] (A)
    WORD        m_ContainerCode;    // +0x1ac [ci_GetContainerCode]
};

// A particle (Mac Shogo PSParticle_t; AVP2 PSParticle): the released DEParticle (velocity, color, next)
// followed by the engine's members. Offsets [LTClientDE::AddParticle].
// particle_system.h declares the same PSParticle_t and released DEParticle prefix.
// Importing the particle declarations here changes ClipBoxIntoTree2 and ci_SetListener.
typedef struct PSParticle_t : public DEParticle
{
    DVector     m_Pos;              // +0x1c
    float       m_Lifetime;         // +0x28
    PSParticle_t *m_pPrev;   // +0x2c
} PSParticle;

// The layout of effects/particle_system.h; including that header changes collision code and
// ci_FitPolyGrid. The tracker (SpriteTracker_t, 0x14) is bytes: this header does not declare it.
typedef struct ParticleSystem_t : public DObject  // (S) ParticleSystem_t; AVP2 LTParticleSystem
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
    DDWORD      m_PSFlags;          // +0x1c4 PS_ flags (name ours; AVP2 m_Unknown260)
} ParticleSystem;

struct Sprite_t;                    // (S) sprite.h types (LoadSprite, spr_InitTracker)
struct SpriteTracker_t;

typedef struct PolyGrid_t : public DObject     // (S) PolyGrid_t; AVP2 LTPolyGrid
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

class SpriteObject : public DObject    // name ours (A SpriteInstance; that tag is servermgr_lt1.h's server view)
{
public:
    BYTE        m_SpriteTracker[0x13c - 0x128]; // +0x128 SpriteTracker_t
    HPOLY       m_ClipperPoly;       // +0x13c
    DDWORD      m_SCImpl;           // +0x140 the embedded SpriteControl implementation (A m_SCImpl) [LTClientDE::GetSpriteControl]
};

#endif  // __DE_OBJECTS_LT1_H__
