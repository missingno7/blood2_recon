#ifndef D3D_TEXTURE_H
#define D3D_TEXTURE_H

struct RTexture_t;

extern int g_NormalTextureStage;
extern RTexture_t *g_CurTex[2];

struct SharedTexture;
struct TextureFormat;
struct WorldPoly_t;
class DLink;

extern int g_LightmapTextureStage; // 1 when lightmaps use the second stage.
extern int g_nTextureChanges;
extern DLink g_Textures;
extern float g_TMul[2][2]; // UV scale by texture stage.
extern float g_NormalTextureUScale, g_NormalTextureVScale;
extern float g_LightmapUVScale[2];
extern TextureFormat *g_TextureFormats[5]; // FORMAT_LIGHTMAP is index 4.
extern int g_MemoryMask; // DirectDraw memory flags for renderer surfaces.
extern int g_BitDepth;
extern int g_bPowerVR;
extern int g_nLightTextureUploads; // Reset each frame.
extern int g_nTextureUploadSaves; // Shogo glx.ren names this g_nTextureUploadSaves.

#ifdef D3D_SDK242
struct RTextureNode;
RTextureNode *r_InternalSetTexture(SharedTexture *pShared);
#else
RTexture_t *r_InternalSetTexture(SharedTexture *pShared, unsigned long stage, unsigned long flags);
#endif

#ifdef D3D_SDK242
int d3d_BindWorldTexture(SharedTexture *pTexture, int stage);
#endif
int r_SetupLitLightmap(WorldPoly_t *pPoly);
void d3d_DisableTexture();
void d3d_FreeAllTextures(); // d3d.ren 2.1 RVA 0x21a50.
void r_SetSinglePassLMStates(); // d3d.ren 2.1 RVA 0x3e0a0 (glx.ren: r_SetSinglePassLMStates).
void d3d_SetTextureStates2D(); // d3d.ren 2.1 RVA 0x16750.
int r_GetBitCount(unsigned long mask);

void	r_TermTextureManager();  // d3d.ren 2.1 RVA 0x218e0.
void	d3d_ClearTextureUploadStats();  // d3d.ren 2.1 RVA 0x21e60.
void	d3d_ShowTextureUploadStats();  // d3d.ren 2.1 RVA 0x21e80.
int		r_InitTextureManager();  // d3d.ren 2.1 RVA 0x225c0.

#endif
