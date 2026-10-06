/* Renderer compiler pin (Blood II reconstruction): candidate C for small soft.ren slot functions -- OURS (names from the verified renderer ABI pass, docs/seed_pass/renderer.md; helper/global names ours). */
typedef struct RenderContext RenderContext;
typedef struct SharedTexture { int m_a, m_b; void *m_pRenderData; } SharedTexture;

extern void d_FreeContext(RenderContext *pContext);     /* soft.ren 0x4bc0 */
extern int  g_bInOptimized2D;                           /* soft.ren 0x10040038 */

static void FreeTextureData(void *pData);               /* soft.ren 0x255c4, register arg */

int StartOptimized2D()
{
    g_bInOptimized2D = 1;
    return 1;
}

void EndOptimized2D()
{
    g_bInOptimized2D = 0;
}

void DeleteContext(RenderContext *pContext)
{
    if(pContext)
        d_FreeContext(pContext);
}

void UnbindTexture(SharedTexture *pTexture)
{
    if(pTexture->m_pRenderData)
        FreeTextureData(pTexture->m_pRenderData);
}

extern void free(void *p);
extern void dfree(void *p);
extern int g_nTexMem;
static void FreeTextureData(void *pData)
{
    int *p = (int*)pData;
    g_nTexMem -= p[1];
    if(p[2]) dfree((void*)p[2]);
    if(p[3]) dfree((void*)p[3]);
    dfree(pData);
}
