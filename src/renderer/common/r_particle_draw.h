// Shared particle submission. 0x1ab1b and 0x1abda give the soft batch size.
// Linux retains the soft driver and batch names.
#ifdef RENDERER_SOFT
#define PARTICLES_PER_BATCH 700
#else
#define PARTICLES_PER_BATCH 128
#endif

// Draws a system's particles through the batch helper, one batch at a time (the remainder last). Inlined into both
// driver passes (Jupiter d3d_DrawParticles shape).
static void r_DrawParticles(ParticleSystem_t *pSystem, DMatrix *pMat, int nMode, float fRadius)
{
    PSParticle_t *pParticle;
    int nBatches, nRest;
    int i;

    nBatches = (int)pSystem->m_nParticles / PARTICLES_PER_BATCH;
    nRest = (int)pSystem->m_nParticles - nBatches * PARTICLES_PER_BATCH;
#ifdef RENDERER_SOFT
    g_nParticleSystemR = pSystem->m_SoftwareR;
    g_nParticleSystemG = pSystem->m_SoftwareG;
    g_nParticleSystemB = pSystem->m_SoftwareB;
#endif
    pParticle = (PSParticle_t *)pSystem->m_ParticleHead.m_pNext;
    for (i = 0; i < nBatches; i++)
        pParticle = r_DrawParticleBatch(pSystem, pParticle, PARTICLES_PER_BATCH, pMat, nMode, fRadius);
    if (nRest)
        r_DrawParticleBatch(pSystem, pParticle, nRest, pMat, nMode, fRadius);
}

// B2 d3d.ren 0x0aef0. Binds the system texture (the texture-inset UVs), or unbinds the stage (the d3d_DisableTexture
// body, inline here as in the other draw units) and zeroes them; draws the particles lit by the frame light scale;
// with flag 2 also projects them along world Y onto the polygon plane found up to 200 units below the system and
// draws that shadow in mode 2 (radius 1, black). The texture pointer is held in a local (native reads it once).
#ifdef RENDERER_SOFT
static void r_DrawParticleSystem(ParticleSystem_t *pSystem)
{
    DMatrix mObject;
    DVector vPos;
    DMatrix mFull;
    d3d_SetTexture(pSystem->m_pCurTexture, 2, 0);
#else
void r_DrawParticleSystem(DObject *objectTag)
{
    CountAdder cTimer(g_pSceneDesc->m_pTicks_Render_ParticleSystems);
    ParticleSystem_t *pSystem = (ParticleSystem_t *)objectTag;
    SharedTexture *pSharedTexture;
    RTexture_t *pTexture;
    DMatrix mProjection;
    DMatrix mObject;
    DVector vPos;
    DVector vTo;
    DVector vHit;
    DPlane plane;
    DMatrix mTemp;
    DMatrix mFull;

    pSharedTexture = pSystem->m_pCurTexture;
#ifdef D3D_SDK242
    if (pSharedTexture && r_BindSpriteTexture(pSharedTexture))
#else
    if (pSharedTexture && d3d_BindWorldTexture(pSharedTexture, g_NormalTextureStage))
#endif
    {
#ifdef D3D_SDK242
        g_ParticleLeft = g_NormalTextureUScale * 2.0f;
        pTexture = g_CurTex[g_NormalTextureStage];
        g_ParticleRight = ((float)(uint32)((RTextureNode *)pTexture->m_pData)->m_Width - 2.0f) * g_NormalTextureUScale;
        g_ParticleTop = g_NormalTextureVScale * 2.0f;
        g_ParticleBottom = ((float)(uint32)((RTextureNode *)pTexture->m_pData)->m_Height - 2.0f) * g_NormalTextureVScale;
#else
        g_ParticleLeft = g_TMul[0][0] * 2.0f;
        pTexture = g_CurTex[g_NormalTextureStage];
        g_ParticleRight = ((float)(uint32)((RTextureNode *)pTexture->m_pData)->m_Width - 2.0f) * g_TMul[0][0];
        g_ParticleTop = g_TMul[0][1] * 2.0f;
        g_ParticleBottom = ((float)(uint32)((RTextureNode *)pTexture->m_pData)->m_Height - 2.0f) * g_TMul[0][1];
#endif
    }
    else
    {
        g_ParticleLeft = g_ParticleTop = g_ParticleRight = g_ParticleBottom = 0.0f;
        if (g_CurTex[g_NormalTextureStage])
        {
            g_pD3DDevice->SetTexture(0, 0);
            g_CurTex[g_NormalTextureStage] = 0;
        }
    }

#endif
    d3d_SetupTransformation(&pSystem->m_Pos, &pSystem->m_Rotation.m_Vec.x, &pSystem->m_Scale, &mObject);
    MatMul(&mFull, &g_ViewParams.m_mView, &mObject);

    vPos = pSystem->m_Pos;
    g_ParticleColorScale.x = g_GlobalLightScaleOver255.x;
    g_ParticleColorScale.y = g_GlobalLightScaleOver255.y;
    g_ParticleColorScale.z = g_GlobalLightScaleOver255.z;

    r_DrawParticles(pSystem, &mFull, 1, pSystem->m_ParticleRadius);

#ifndef RENDERER_SOFT
    if (pSystem->m_PSFlags & PS_SHADOWS)
    {
        vTo.x = vPos.x;
        vTo.y = vPos.y - 200.0f;
        vTo.z = vPos.z;
        if (IntersectLine(g_pWorldBsp->m_RootNode, &vPos, &vTo, &vHit,
                (OursModelPlaneHit *)&plane, 0))
        {
            // Project along world Y onto n.p = d: (n.y * I) - (0,1,0,0) * (n.x, n.y, n.z, -d).
            MAT_SET(mProjection,
                plane.m_Normal.y, 0.0f, 0.0f, 0.0f,
                -plane.m_Normal.x, 0.0f, -plane.m_Normal.z, plane.m_Dist,
                0.0f, 0.0f, plane.m_Normal.y, 0.0f,
                0.0f, 0.0f, 0.0f, plane.m_Normal.y);
            g_ParticleColorScale.z = g_ParticleColorScale.y = g_ParticleColorScale.x = 0.0f;

            MatMul(&mTemp, &g_ViewParams.m_mView, &mProjection);
            MatMul(&mProjection, &mTemp, &mObject);

            r_DrawParticles(pSystem, &mProjection, 2, 1.0f);
        }
    }
#endif
}
