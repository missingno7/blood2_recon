// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// OURS: header name, the PROJECTVERTEX_FN packaging macro and this commentary. The camera-to-screen projection
// ProjectVertexToScreen (provenance: recon/renderer/common/project_screen.cpp, binary-guided; names OURS). Evidence
// (B2 d3d.ren 2.1): the polygrid body expands it inline in its crossing-triangle loop (0x2c423..), and the units that
// see this definition also compile its out-of-line copy (the kept one is 0xaaf0): its lone 1.0 packet sits right after
// the clipper copies' packets in the polygrid pool (0x10058e94) and after the SetupTransformation copy in the
// line-system pool (0x10058dc0). ICL 3.0 compiles that copy because an extern declaration precedes the inline
// definition (an inline definition alone leaves no copy when every call is expanded; measured 2026-10-14).
// Requires a ViewParams declaration with the projection terms at +0x21c (m_fProjXScale .. m_fProjZOffset).
// Packaging (OURS): PROJECTVERTEX_OUT_OF_LINE (project_screen.cpp) emits the ordinary function.
#ifndef OURS_LT1_PROJECT_VERTEX_H
#define OURS_LT1_PROJECT_VERTEX_H

#ifdef PROJECTVERTEX_OUT_OF_LINE
	#define PROJECTVERTEX_FN
#else
	#define PROJECTVERTEX_FN inline
#endif

extern void ProjectVertexToScreen(TLVertex *pVert, ViewParams *pParams);

PROJECTVERTEX_FN void ProjectVertexToScreen(TLVertex *pVert, ViewParams *pParams)
{
    float reciprocalZ = 1.0f / pVert->m_Vec.z;
    pVert->rhw = reciprocalZ;
    pVert->m_Vec.x = (pVert->m_Vec.x * pParams->m_fProjXScale + pVert->m_Vec.z * pParams->m_fProjXOffset) * reciprocalZ;
    pVert->m_Vec.y = (pVert->m_Vec.y * pParams->m_fProjYScale + pVert->m_Vec.z * pParams->m_fProjYOffset) * reciprocalZ;
    pVert->m_Vec.z = (pVert->m_Vec.z * pParams->m_fProjZScale + pParams->m_fProjZOffset) * reciprocalZ;
}

#endif
