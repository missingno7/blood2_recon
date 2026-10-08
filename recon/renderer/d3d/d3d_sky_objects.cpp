// BINARY_DECOMPILED, written-unproven LT1 D3D sky-object pass.
// B2.1 1b9c0/806B; SDK call-linked 1a4f0. File/private labels OURS.
#include "r_slots.h"
#include "matrix_ops.h"
#include <stddef.h>
#include <string.h>

struct WorldPoly;
struct SpriteInstance;
struct SpriteViewParams;
struct PolyGrid_t;
struct OursSkySurface { uint8 unknown00[0x50]; uint32 flags; };
struct OursSkyPoly { uint8 unknown00[0x10]; OursSkySurface *surface; };
struct OursSkyNode
{
    uint32 flags;
    WorldPoly *poly;
    DPlane *plane;
    uint8 unknown0c[0x20];
    OursSkyNode *sides[2];
};
struct OursSkyBsp
{
    uint8 unknown00[0x44];
    OursSkyNode *root;
    uint32 unknown48;
    OursSkyPoly **polies;
    uint32 count;
};
struct OursSkyWorldData { OursSkyBsp *current, *original; };
struct OursSkyObject
{
    uint8 unknown00[0x28];
    uint32 flags;
    uint32 unknown2c;
    uint8 color[4];
    uint8 unknown34[0x3a];
    signed char type;
    uint8 unknown6f[0xb9];
    OursSkyWorldData *world;
    DMatrix transform;
};
struct LMSceneDesc
{
    uint8 unknown00[0xa0];
    OursSkyObject **skyObjects;
    int skyObjectCount;
};
struct ViewParams { uint8 unknown00[0x3b4]; DVector m_Pos; };
typedef char OursAssert_SkySides[(offsetof(OursSkyNode,sides)==0x2c)?1:-1];
typedef char OursAssert_SkyType[(offsetof(OursSkyObject,type)==0x6e)?1:-1];
typedef char OursAssert_SkyWorld[(offsetof(OursSkyObject,world)==0x128)?1:-1];
extern ViewParams g_SkyViewParams;
extern LMSceneDesc *g_pSceneDesc;
extern int g_bZBufferEnable;
// Runtime console names and float links measured from the RConVar table.
extern float g_CV_SkyFogNearZ; // B2 +52bd0
extern float g_CV_SkyFogFarZ;  // B2 +52bcc
extern float g_CV_FogNearZ;    // B2 +52bd4
extern float g_CV_FogFarZ;     // B2 +4e130
extern void d3d_SetTranslucentObjectStates();
extern void d3d_UnsetTranslucentObjectStates(int);
extern void r_DrawSprite(SpriteViewParams *,SpriteInstance *);
extern void r_DrawPolyGrid(PolyGrid_t *,ViewParams *,int);
// Native callee 1a448, recovered separately. No lightmapped world draw substitute.
extern void ours_DrawSkyWorldPoly(WorldPoly *,DMatrix *);

static void ours_SkySetTranslucency(int wanted,int &active)
{
    if(wanted==active) return;
    if(wanted) d3d_SetTranslucentObjectStates();
    else d3d_UnsetTranslucentObjectStates(0);
    active=wanted;
}

static DWORD ours_FloatStateBits(float value)
{
    DWORD bits;
    memcpy(&bits,&value,sizeof(bits));
    return bits;
}

void ours_DrawSkyObjects()
{
    DWORD oldColorOp;
    int translucent=0;
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE,0);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZENABLE,0);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGTABLESTART,ours_FloatStateBits(g_CV_SkyFogNearZ));
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGTABLEEND,ours_FloatStateBits(g_CV_SkyFogFarZ));
    g_pD3DDevice->GetTextureStageState(1,D3DTSS_COLOROP,&oldColorOp);
    g_pD3DDevice->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_DISABLE);
    for(int i=0;i<g_pSceneDesc->skyObjectCount;++i)
    {
        OursSkyObject *object=g_pSceneDesc->skyObjects[i];
        if(!(object->flags&1)) continue;
        if(object->type==3)
        {
            ours_SkySetTranslucency(1,translucent);
            r_DrawSprite((SpriteViewParams *)&g_SkyViewParams,(SpriteInstance *)object);
        }
        else if(object->type==7)
        {
            ours_SkySetTranslucency(object->color[3]!=255,translucent);
            r_DrawPolyGrid((PolyGrid_t *)object,(ViewParams *)&g_SkyViewParams,1);
        }
        else if(object->type==2)
        {
            OursSkyBsp *current=object->world->current;
            int wanted=current->count && (current->polies[0]->surface->flags&8);
            if(!wanted && translucent)
            {
                // Native 0x1bb57..0x1bb6d: SRCALPHA / ONE, then blending is switched off.
                g_pD3DDevice->SetRenderState(D3DRENDERSTATE_SRCBLEND,D3DBLEND_SRCALPHA);
                g_pD3DDevice->SetRenderState(D3DRENDERSTATE_DESTBLEND,D3DBLEND_ONE);
            }
            ours_SkySetTranslucency(wanted,translucent);
            OursSkyBsp *bsp=object->world->original;
            if(!bsp->count) continue;
            OursSkyNode *pending[500]; // measured 0x7d0-byte native pointer stack
            int count=0;
            OursSkyNode *node=bsp->root;
            for(;;)
            {
                if(node->flags&3)
                {
                    if(!count) break;
                    node=pending[--count];
                    continue;
                }
                float distance=node->plane->m_Normal.Dot(g_SkyViewParams.m_Pos)-node->plane->m_Dist;
                int side=distance>0.0f;
                OursSkyPoly *poly=(OursSkyPoly *)node->poly;
                if(side && !(poly->surface->flags&4))
                    ours_DrawSkyWorldPoly(node->poly,&object->transform);
                pending[count++]=node->sides[side];
                node=node->sides[!side];
            }
        }
    }
    if(translucent) d3d_UnsetTranslucentObjectStates(0);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZENABLE,g_bZBufferEnable);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE,1);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGTABLESTART,ours_FloatStateBits(g_CV_FogNearZ));
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGTABLEEND,ours_FloatStateBits(g_CV_FogFarZ));
    g_pD3DDevice->SetTextureStageState(1,D3DTSS_COLOROP,oldColorOp);
}
