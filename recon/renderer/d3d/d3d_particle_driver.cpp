// BINARY_GUIDED source proposal for Blood II 2.1 d3d.ren 0x0aef0..0x0bcfd.
// d3d_DrawParticleSystem is the canonical queue caller's external symbol;
// private type and scratch names remain OURS unless their offsets are cited.
#include <stddef.h>
#include "r_slots.h"
#include "matrix_ops.h"
#include "counter.h"

struct LTObject;
struct LMSceneDesc;
struct ViewParams;
struct WorldBsp;
struct Node;
struct SharedTexture;
struct RTexture;
#include "lt1_particle.h"
#include "lt1_segment_query.h"

// The measured particle-system subset. Field names are provisional; the native
// body reads only these offsets, including the embedded head's next pointer.
struct OursParticleSystemView
{
    uint8 unknown00[0x30];
    uint8 colorRGBA[4];             // DObject color +0x30
    uint8 unknown34[4];
    DVector position;               // +0x38
    float rotation[4];              // +0x44
    DVector scale;                  // +0x54
    uint8 unknown60[0xe0];
    OursParticle *firstParticle;     // embedded particle head next, +0x140
    uint8 unknown144[0x18];
    SharedTexture *texture;          // +0x15c
    uint8 unknown160[0x3c];
    int particleCount;               // +0x19c
    uint8 unknown1a0[0x20];
    float particleRadius;            // +0x1c0
    uint32 particleFlags;            // +0x1c4
};

typedef char OursParticleRecordSize[(sizeof(OursParticle) == 0x30) ? 1 : -1];
typedef char OursParticleObjectColorOffset[(offsetof(OursParticleObject, colorRGBA) == 0x30) ? 1 : -1];
typedef char OursParticlePositionOffset[(offsetof(OursParticleSystemView, position) == 0x38) ? 1 : -1];
typedef char OursParticleRotationOffset[(offsetof(OursParticleSystemView, rotation) == 0x44) ? 1 : -1];
typedef char OursParticleScaleOffset[(offsetof(OursParticleSystemView, scale) == 0x54) ? 1 : -1];
typedef char OursParticleHeadOffset[(offsetof(OursParticleSystemView, firstParticle) == 0x140) ? 1 : -1];
typedef char OursParticleTextureOffset[(offsetof(OursParticleSystemView, texture) == 0x15c) ? 1 : -1];
typedef char OursParticleCountOffset[(offsetof(OursParticleSystemView, particleCount) == 0x19c) ? 1 : -1];
typedef char OursParticleRadiusOffset[(offsetof(OursParticleSystemView, particleRadius) == 0x1c0) ? 1 : -1];
typedef char OursParticleFlagsOffset[(offsetof(OursParticleSystemView, particleFlags) == 0x1c4) ? 1 : -1];

extern LMSceneDesc *g_pSceneDesc;
extern ViewParams g_ViewParams;
extern WorldBsp *g_pWorldBsp;
extern DVector g_FrameLightScaleNormalized;
extern int g_NormalTextureStage;
#ifdef D3D_SDK242
extern float g_NormalTextureUScale, g_NormalTextureVScale;
#else
extern float g_TextureUVScale[2][2];
#endif
extern RTexture *g_pBoundTextures[2];

// These scratch values are owned by the existing particle-batch source. The
// driver writes them before calling ours_DrawParticleBatch.
extern float ours_ParticleUMin, ours_ParticleVMin;
extern float ours_ParticleUMax, ours_ParticleVMax;
extern float ours_ParticleSceneRed, ours_ParticleSceneGreen, ours_ParticleSceneBlue;

extern int d3d_BindWorldTexture(SharedTexture *, int);
extern void d3d_DisableTexture();
extern void d3d_SetupTransformation(DVector *, float *, DVector *, DMatrix *);
// Native chunk arithmetic truncates division toward zero for negative counts; particle
// counts are normally nonnegative. Keep the sign correction and remainder
// shape visible instead of imposing a new count clamp.
static OursParticle *ours_DrawParticleDriverRange(OursParticleObject *object,
    OursParticle *first, int count, DMatrix *transform, int mode, float radius)
{
    int chunkCount = (count + (count < 0 ? 127 : 0)) >> 7;
    int remainder = count - chunkCount * 128;
    int i;

    for (i = 0; i < chunkCount; ++i)
        first = ours_DrawParticleBatch(object, first, 128, transform, mode, radius);
    if (remainder != 0)
        first = ours_DrawParticleBatch(object, first, (uint32)remainder,
                                       transform, mode, radius);
    return first;
}

// B2 d3d.ren 0x0aef0. B2.0 is raw-byte identical. The unusual mode-2 pass is
// retained because the target builds its plane transform and calls the batch
// helper four times; that helper currently returns without emitting vertices
// for modes other than 1.
void d3d_DrawParticleSystem(LTObject *objectTag)
{
    OursParticleSystemView *system = (OursParticleSystemView *)objectTag;
    OursParticleObject *particleObject = (OursParticleObject *)objectTag;
    CountAdder profile(*(uint32 **)((uint8 *)g_pSceneDesc + 0x14));
    RTexture *texture;
    DMatrix objectTransform;
    DMatrix particlesToView;
    DVector capturedPosition;
    DMatrix *viewMatrix = (DMatrix *)((uint8 *)&g_ViewParams + 0x11c);
    int stage = g_NormalTextureStage;
    int count;
    unsigned int i, j;

    if (!system->texture || !d3d_BindWorldTexture(system->texture, stage))
    {
        ours_ParticleUMin = 0.0f;
        ours_ParticleVMin = 0.0f;
        ours_ParticleUMax = 0.0f;
        ours_ParticleVMax = 0.0f;
        d3d_DisableTexture();
    }
    else
    {
        stage = g_NormalTextureStage;
        texture = g_pBoundTextures[stage];
        uint8 *textureData = *(uint8 **)((uint8 *)texture + 0x18);
#ifdef D3D_SDK242
        // SDK cache embeds RTexture at data-node +0x18. Its texture data
        // pointer still targets that node; dimensions are node +0x0c/+0x0e.
        float scaleU = g_NormalTextureUScale;
        float scaleV = g_NormalTextureVScale;
        WORD width = *(WORD *)(textureData + 0x0c);
        WORD height = *(WORD *)(textureData + 0x0e);
#else
        float scaleU = g_TextureUVScale[0][0];
        float scaleV = g_TextureUVScale[0][1];
        WORD width = *(WORD *)(textureData + 0x28);
        WORD height = *(WORD *)(textureData + 0x2a);
#endif

        ours_ParticleUMin = 2.0f * scaleU;
        ours_ParticleVMin = 2.0f * scaleV;
        ours_ParticleUMax = ((float)width - 2.0f) * scaleU;
        ours_ParticleVMax = ((float)height - 2.0f) * scaleV;
    }

    d3d_SetupTransformation(&system->position, system->rotation,
                            &system->scale, &objectTransform);
    MatMul(&particlesToView, viewMatrix, &objectTransform);

    capturedPosition = system->position;
    ours_ParticleSceneRed = g_FrameLightScaleNormalized.x;
    ours_ParticleSceneGreen = g_FrameLightScaleNormalized.y;
    ours_ParticleSceneBlue = g_FrameLightScaleNormalized.z;

    count = system->particleCount;
    ours_DrawParticleDriverRange(particleObject, system->firstParticle, count,
                                 &particlesToView, 1, system->particleRadius);

    if (system->particleFlags & 2)
    {
        DVector queryPosition;
        DVector hitPoint;
        float hitPlane[4];    // plain storage: this body constructs no plane object (no constructor call in the image)
        Node *root = *(Node **)((uint8 *)g_pWorldBsp + 0x44);
        Node *hitNode;

        queryPosition.x = capturedPosition.x;
        queryPosition.y = capturedPosition.y - 200.0f;
        queryPosition.z = capturedPosition.z;
        hitNode = ours_QueryWorldNode_00c390(root, &capturedPosition,
                    &queryPosition, &hitPoint, (OursModelPlaneHit *)hitPlane, (void (*)(Node *))0);
        if (hitNode)
        {
            DMatrix verticalPlaneProjector;
            DMatrix projectedView;
            DMatrix shadowParticlesToView;
            float normalX = hitPlane[0];
            float normalY = hitPlane[1];
            float normalZ = hitPlane[2];

            for (i = 0; i < 4; ++i)
                for (j = 0; j < 4; ++j)
                    verticalPlaneProjector.m[i][j] = 0.0f;

            // Project along the world Y axis onto n dot p - d = 0:
            // (n.y * I) - (0,1,0,0) * (n.x,n.y,n.z,-d).
            verticalPlaneProjector.m[0][0] = normalY;
            verticalPlaneProjector.m[1][0] = 0.0f - normalX;
            verticalPlaneProjector.m[1][2] = 0.0f - normalZ;
            verticalPlaneProjector.m[1][3] = hitPlane[3];
            verticalPlaneProjector.m[2][2] = normalY;
            verticalPlaneProjector.m[3][3] = normalY;

            MatMul(&projectedView, viewMatrix, &verticalPlaneProjector);
            MatMul(&shadowParticlesToView, &projectedView, &objectTransform);
            count = system->particleCount;
            ours_DrawParticleDriverRange(particleObject, system->firstParticle,
                                         count, &shadowParticlesToView, 2, 1.0f);
        }
    }

}
