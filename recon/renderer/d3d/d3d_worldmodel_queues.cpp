// BINARY_DECOMPILED, written-unproven LT1 D3D world-model queue driver.
// OURS: file, private views and helper name. Native B2.1 32d40/2655B,
// 35fa0/20B; SDK 24.2a call-linked driver 2dbb0 and wrapper 301b0.
// This is recovered ordinary source, not original Monolith source.
#include "r_slots.h"
#include "matrix_ops.h"
#include <stddef.h>
#define ASSERT(exp)
#include "struct_bank.h"

struct Node;
struct OursQueueBsp { uint8 unknown00[0x44]; Node *root; };
struct OursQueueWorldData { OursQueueBsp *current, *original; };
struct OursQueueWorldModel
{
    uint8 unknown00[0x33];
    uint8 alpha;
    uint8 unknown34[0xf4];
    OursQueueWorldData *world;
    DMatrix transform;
    DMatrix backTransform;
};
struct OursWorldModelLink { DLink link; OursQueueWorldModel *object; };
// Partial global view: only measured matrix members are accessed here.
struct ViewParams
{
    uint8 unknown00[0x11c];
    DMatrix m_mView;
    DMatrix m_DeviceTimesProjection;
    uint8 unknown19c[0x40];
    DMatrix m_FullTransform;
};
typedef char OursAssert_World[(offsetof(OursQueueWorldModel,world)==0x128)?1:-1];
typedef char OursAssert_Transform[(offsetof(OursQueueWorldModel,transform)==0x12c)?1:-1];
typedef char OursAssert_Full[(offsetof(ViewParams,m_FullTransform)==0x1dc)?1:-1];
extern ViewParams g_ViewParams;
extern DLink g_TranslucentWorldModelList;
extern StructBank g_ObjectBank;
extern uint8 g_FrameByte_52a14;
extern void ours_DrawTranslucentWorldModelTree(Node *root);

// Native specialization reads the translucent sentinel directly. Registers set
// by its wrapper are unused: no speculative list or mode parameters are added.
void ours_DrawTranslucentWorldModelsList()
{
    DLink *link = g_TranslucentWorldModelList.m_pNext;
    while(link != &g_TranslucentWorldModelList)
    {
        DLink *next = link->m_pNext;
        OursWorldModelLink *entry = (OursWorldModelLink *)link->m_pData;
        OursQueueWorldModel *object = entry->object;
        DMatrix savedView = g_ViewParams.m_mView;
        DMatrix savedFull = g_ViewParams.m_FullTransform;
        g_FrameByte_52a14 = object->alpha;
        // MatMul's destination must not alias its inputs. Saved view is required
        // independently for restoring the camera after each instance.
        MatMul(&g_ViewParams.m_mView, &savedView, &object->transform);
        MatMul(&g_ViewParams.m_FullTransform,
               &g_ViewParams.m_DeviceTimesProjection, &g_ViewParams.m_mView);
        ours_DrawTranslucentWorldModelTree(object->world->original->root);
        g_ViewParams.m_mView = savedView;
        g_ViewParams.m_FullTransform = savedFull;
        sb_Free(&g_ObjectBank, entry);
        link = next;
    }
    dl_TieOff(&g_TranslucentWorldModelList);
}

void d3d_DrawTranslucentWorldModels()
{
    ours_DrawTranslucentWorldModelsList();
}
