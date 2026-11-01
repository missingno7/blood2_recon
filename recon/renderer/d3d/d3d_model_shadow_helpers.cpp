// Blood II reconstruction -- d3d.ren model unit tail: the shadow helpers (B2 0x126d0 / 0x12740), the model PreFrame
// (0x12840), the warble table (0x12a60) and the module term (0x12b10); SDK 24.2a 0x13bd0..0x140af (ICL -O1 -Qip).
// Natively these close the one model unit 0x10630..0x12c01 that d3d_model_core.cpp holds up to d3d_DrawModel (the
// .data1 run continues 0x57200.. after the draw body's constants). The retail build includes this file at the end of
// d3d_model_core.cpp (one object; compiled standalone it is empty there). SDK 24.2a keeps a separate object for now:
// its draw body inlines the hook dispatch three times (six more pool entries before 0x4d208) and its dispatch keeps one
// more constant, which the reconstructed body does not reproduce yet, so in one object the SDK pool would bind at two
// bases. Merged from d3d_model_shadow_helpers.cpp (this file), d3d_model_shadow_preframe_12840.cpp and the
// d3d_model_frame_lighting.cpp tail; their provenance notes follow. The file name is ours.

#if defined(D3D_SDK242) || defined(OURS_MODEL_UNIT_MEMBER)

// ---- Shadow helpers (B2 0x126d0..0x1283f) ----
// BINARY_DECOMPILED ordinary recovery source, written-unproven.
// B2 shadow ray probe126d0/112B, parallel projection matrix12740/247B,
// and callback selection11210/25B. OURS logical names/formals retain the
// caller's measured values without claiming its native register-entry ABI.
#include "r_slots.h"
#include "3d_ops.h"
#include "lt1_segment_query.h"

struct WorldBsp;
extern WorldBsp *g_pWorldBsp;
extern float ours_ModelDistance;
extern void ours_ModelHookDispatch(void *, void *, void *);
extern void __fastcall d3d_CopyNoExtra(TLVertex *, TLVertex *);
extern void __fastcall d3d_TransformModelVert(DVector *, TLVertex *, DMatrix *);

// Probe ignores the direction passed by its caller. Native126d0 always
// traces a vertical 3000-unit segment; only its plane output escapes.
int ours_ModelShadowProbe_126d0(void *objectPosition, void *planeRecord,
                               void *unusedDirection)
{
    DVector *position=(DVector *)objectPosition;
    DVector end, hit;
    Node *root;
    if(ours_ModelDistance > 1500.0f)
        return 0;
    end.x=position->x;
    end.y=position->y-3000.0f;
    end.z=position->z;
    root=*(Node **)((uint8 *)g_pWorldBsp+0x44);
    return ours_QueryWorldNode_00c390(root,position,&end,&hit,
        (OursModelPlaneHit *)planeRecord,(OursNodeVisitCallback)0)!=0;
}

// Native four-argument helper ignores pointScratch. It projects along d
// onto n dot x = planeDistance. The homogeneous matrix is
// (n dot d) I - d n^T, with translation d*planeDistance.
void ours_ModelShadowBuildPlane_12740(void *outMatrix, void *planeRecord,
                                    void *unusedPointScratch, void *direction)
{
    DMatrix *out=(DMatrix *)outMatrix;
    const float *plane=(const float *)planeRecord;
    const float *d=(const float *)direction;
    float dot=plane[0]*d[0]+plane[1]*d[1]+plane[2]*d[2];
    out->m[0][0]=dot+-plane[0]*d[0];
    out->m[0][1]=-plane[1]*d[0];
    out->m[0][2]=-plane[2]*d[0];
    out->m[0][3]=d[0]*plane[3];
    out->m[1][0]=-plane[0]*d[1];
    out->m[1][1]=dot+-plane[1]*d[1];
    out->m[1][2]=-plane[2]*d[1];
    out->m[1][3]=d[1]*plane[3];
    out->m[2][0]=-plane[0]*d[2];
    out->m[2][1]=-plane[1]*d[2];
    out->m[2][2]=dot+-plane[2]*d[2];
    out->m[2][3]=d[2]*plane[3];
    out->m[3][0]=0.0f;
    out->m[3][1]=0.0f;
    out->m[3][2]=0.0f;
    out->m[3][3]=dot;
}

// ---- Model PreFrame (B2 0x12840..0x12a5f) ----
// BINARY_DECOMPILED, written-unproven ordinary-source proposal for B2.1
// d3d.ren RVA 0x12840. The function's role as the model handler's PreFrame
// callback is inferred from the measured g_ObjectHandlers row; this name is
// OURS. It resets the model shadow direction data and the two model queues.
#include <math.h>
#include "r_slots.h"
#define ASSERT(exp)
#include "struct_bank.h" // DLink and dl_TieOff from released AppHeaders.

// The first nine floats are the separately measured row-major direction table
// at B2 +0x100523a8..+0x100523c8. Owner/type remain root-owned.
float ours_ModelShadowMatrix3x3_523a8[9];

// First direction is owned by model_core.cpp and consumed by model lighting.
// Keep that nominal tag/provider; the second measured triple has its own owner.
#ifdef D3D_SDK242
struct OursModelVector3 { float x, y, z; };
extern OursModelVector3 ours_ModelLightDirection;
#endif
OursModelVector3 ours_ModelAuxDirection523d8;

// Measured model-list owners; objectqueues.cpp consumes these same DLink tags.
DLink g_TranslucentModelList; // B2 +0x100523e4
DLink g_SolidModelList;       // B2 +0x100523f0

// OURS name inferred from the model row at handler table RVA 0x4e9c0: the
// adjacent measured slot at 0x4e9c4 is d3d_ProcessModel (RVA 0x29b80).
void d3d_ModelPreFrame()
{
    // Released DVector.h VEC_SET/VEC_NORM on each direction; the table rows
    // are viewed as three vectors over the measured float[9].
    DVector *rows = (DVector *)ours_ModelShadowMatrix3x3_523a8;

    VEC_SET(ours_ModelLightDirection, 0.0f, -2.0f, -1.0f);
    VEC_NORM(ours_ModelLightDirection);
    VEC_SET(ours_ModelAuxDirection523d8, 0.0f, -2.0f, 0.0f);
    VEC_NORM(ours_ModelAuxDirection523d8);
    VEC_SET(rows[0], 0.0f, -1.0f, -1.0f);
    VEC_SET(rows[1], -2.0f, -2.0f, -2.0f);
    VEC_SET(rows[2], 2.0f, -2.0f, -1.0f);
    VEC_NORM(rows[0]);
    VEC_NORM(rows[1]);
    VEC_NORM(rows[2]);

    dl_TieOff(&g_SolidModelList);
    dl_TieOff(&g_TranslucentModelList);
}

// ---- Warble table and module term (B2 0x12a60..0x12bef) ----
extern void *ours_ModelNormalScratch[3];    // B2 +0x52378, 3-slot pointer array
extern void *ours_ModelPoseBufferB;          // B2 +0x52344
extern uint32 ours_ModelBufferCapacityCC;   // B2 +0x5234c
extern void *ours_ModelBuffer94B;            // B2 +0x52374
extern void *ours_ModelPoseBufferA;          // B2 +0x52384
extern void *ours_ModelPoseBufferC;          // B2 +0x52388
extern void *ours_ModelBuffer94A;            // B2 +0x52394
extern WORD *ours_ModelIndexBuffer;          // B2 +0x5239c, model-mesh TU
extern uint8 *ours_ModelNodeVisibility;      // B2 +0x523a4
void ours_ReleaseModelModuleInterface(); // native 0x8e90, shadow no-clip unit

// r_SetupWarbleTable (0x12a60) precedes d3d_ModelTerm in this unit: its constant pool is
// followed by this unit's static-initializer pool entry (0x57250) and then by the
// d3d_ModelInit pool (0x57254), so d3d_ModelInit lies in the next unit. Called by
// d3d_draw.cpp when the WarbleScale console value changes.
extern float g_CV_WarbleScale;               // B2 +0x52c50
extern float g_WarbleTable1[32];             // B2 +0x5242c
extern float g_WarbleTable2[32];             // B2 +0x524ac

void r_SetupWarbleTable()
{
    int i;
    float sine, scale, amplitude;

    for (i = 0; i < 32; ++i)
    {
        sine = (float)sin(((float)i * 0.03125f) * 6.2831855f);
        scale = g_CV_WarbleScale;
        // Native clamps only the amplitude term; the raw CVar stays the base.
        amplitude = (1.0f - (scale < 0.0f ? 0.0f : (scale > 1.0f ? 1.0f : scale))) * 0.5f;
        g_WarbleTable2[i] = amplitude * sine + (scale + amplitude);
    }
    for (i = 0; i < 32; ++i)
        g_WarbleTable1[i] = g_WarbleTable2[(i + 1) & 31] - g_WarbleTable2[i];
}

// d3d_ModelTerm (0x12b10) is the last function of this unit before its static initializer (0x12bf0)
// and compiles exact only with the unit's -O1 flags; moved here from d3d_model_module_lifecycle.cpp.
// the native order; dfree itself owns null handling.
void d3d_ModelTerm()
{
    // B2 uses a pointer loop over the three-slot model-normal scratch array.
    int i;

    for (i = 0; i < 3; ++i)
    {
        if (ours_ModelNormalScratch[i])
        {
            dfree(ours_ModelNormalScratch[i]);
            ours_ModelNormalScratch[i] = 0;
        }
    }

    dfree(ours_ModelIndexBuffer);
    ours_ModelIndexBuffer = 0;
    dfree(ours_ModelNodeVisibility);
    ours_ModelNodeVisibility = 0;
    dfree(ours_ModelBuffer94B);
    ours_ModelBuffer94B = 0;
    dfree(ours_ModelBuffer94A);
    ours_ModelBuffer94A = 0;
    dfree(ours_ModelPoseBufferA);
    ours_ModelPoseBufferA = 0;
    ours_ModelBufferCapacityCC = 0;
    dfree(ours_ModelPoseBufferC);
    ours_ModelPoseBufferC = 0;
    dfree(ours_ModelPoseBufferB);
    ours_ModelPoseBufferB = 0;
    ours_ReleaseModelModuleInterface();
}

#endif
