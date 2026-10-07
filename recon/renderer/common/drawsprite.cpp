// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original TU: drawsprite.cpp (sibling/descendant evidence); Jupiter TLVertex header seed, licence unclear.
// OURS: r_ProjectSpriteVerts name and loop body; verified with scripts/build_renderer.py at d3d.ren 2.1 0x2e7b0.
// Blood II reconstruction -- LT1 renderers, sprite unit (partial): transforming a sprite's TLVertex corners by the
// sprite matrix with the homogeneous divide. d3d.ren 2.1 0x2cbd0, soft.ren 2.1 0x1ae20 (ICL 3.0 -O2 -Qip; the SDK 24.2a
// builds have no matching copy).
// OURS (own file of the seeded unit renderer_jupiter, for its TLVertex): the body is the released AppHeaders
// MatVMul_InPlace_H (matrix_ops.h, inlined by the compiler: the right-deep evaluation of the y row and the double spill
// are that inline's code) in an `if(n) do {} while(--n)` loop (the while(n--) forms set the counter up differently).
// The AVP2 seed drawsprite.cpp FUN_1002eaf0 is the same function (NEAR_CODEGEN_ONLY 0.97). Name ours; the rest of the
// unit is not reconstructed yet.
#include "r_slots.h"
#include "3d_ops.h"

void d3d_TransformSpriteVerts(TLVertex *pVerts, int nVerts, DMatrix *pMat)
{
	if(nVerts)
	{
		do
		{
			MatVMul_InPlace_H(pMat, &pVerts->m_Vec);
			++pVerts;
		}
		while(--nVerts);
	}
}

// OURS: projection pass helper (name ours); d3d.ren 2.1 0x2e7b0.
struct ViewParams;
extern ViewParams g_ViewParams;
extern void ProjectVertexToScreen(TLVertex *pVert, ViewParams *pParams);

void r_ProjectSpriteVerts(TLVertex *pVerts, int nVerts)
{
    if(nVerts)
    {
        do
        {
            --nVerts;
            ProjectVertexToScreen(pVerts, &g_ViewParams);
            ++pVerts;
        }
        while(nVerts);
    }
}
