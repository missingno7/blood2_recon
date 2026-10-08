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
    union { float f; long bits; } distance;
    DVector *position=(DVector *)objectPosition;
    DVector end, hit;
    Node *root;
    distance.f=ours_ModelDistance;
    if(distance.bits > (long)0x44bb8000) // Native signed raw bits; 1500.0f.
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
    double dot=(double)plane[1]*(double)d[1]+(double)plane[0]*(double)d[0];
    dot+=(double)plane[2]*(double)d[2];
    out->m[0][0]=(float)(dot+(0.0f-plane[0])*d[0]);
    out->m[0][1]=(0.0f-plane[1])*d[0];
    out->m[0][2]=(0.0f-plane[2])*d[0];
    out->m[0][3]=d[0]*plane[3];
    out->m[1][0]=(0.0f-plane[0])*d[1];
    out->m[1][1]=(float)(dot+(0.0f-plane[1])*d[1]);
    out->m[1][2]=(0.0f-plane[2])*d[1];
    out->m[1][3]=d[1]*plane[3];
    out->m[2][0]=(0.0f-plane[0])*d[2];
    out->m[2][1]=(0.0f-plane[1])*d[2];
    out->m[2][2]=(float)(dot+(0.0f-plane[2])*d[2]);
    out->m[2][3]=d[2]*plane[3];
    out->m[3][0]=0.0f;
    out->m[3][1]=0.0f;
    out->m[3][2]=0.0f;
    out->m[3][3]=(float)dot;
}

void ours_ModelShadowFinalize_11210()
{
    ours_ModelHookDispatch((void *)&d3d_CopyNoExtra,
                          (void *)&d3d_TransformModelVert,
                          (void *)&d3d_CopyNoExtra);
}
