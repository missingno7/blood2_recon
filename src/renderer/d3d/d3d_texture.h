#ifndef D3D_TEXTURE_H
#define D3D_TEXTURE_H

struct RTexture_t;

extern int g_NormalTextureStage; // d3d.ren 2.1 RVA 0x5307c.
extern RTexture_t *g_CurTex[2]; // d3d.ren 2.1 RVA 0x53560, one entry per stage.

struct SharedTexture;
struct TextureFormat;
struct WorldPoly_t;
class DLink;

extern int g_LightmapTextureStage; // d3d.ren 2.1 RVA 0x53078, 1 when lightmaps use the second stage.
extern int g_nTextureChanges; // d3d.ren 2.1 RVA 0x52934.
extern DLink g_Textures;
extern float g_TMul[2][2]; // d3d.ren 2.1 RVA 0x53550, per-stage UV scale.
extern float g_NormalTextureUScale, g_NormalTextureVScale; // SDK 24.2a RVAs 0x4954c, 0x49548.
extern float g_LightmapUVScale[2]; // SDK 24.2a RVA 0x49540.
extern TextureFormat *g_TextureFormats[5]; // d3d.ren 2.1 RVA 0x5356c, FORMAT_LIGHTMAP is index 4.
extern int g_MemoryMask; // d3d.ren 2.1 RVA 0x52c8c, controls DDSCAPS_VIDEOMEMORY in common_init.
extern int g_BitDepth; // d3d.ren 2.1 RVA 0x52c94, SetDisplayMode bit depth.
extern int g_bPowerVR; // d3d.ren 2.1 RVA 0x5320c, set for the PowerVR.
extern int g_nLightTextureUploads; // d3d.ren 2.1 RVA 0x529dc, reset each frame.
extern int g_nTextureUploadSaves; // d3d.ren 2.1 RVA 0x529e0 (glx.ren: g_nTextureUploadSaves).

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

void	r_TermTextureManager();  // 0x100218e0 (d3d_texture)
void	d3d_ClearTextureUploadStats();  // 0x10021e60 (d3d_texture)
void	d3d_ShowTextureUploadStats();  // 0x10021e80 (d3d_texture)
int		r_InitTextureManager();  // 0x100225c0 (d3d_texture)

#endif
