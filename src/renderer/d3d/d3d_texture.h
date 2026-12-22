#ifndef D3D_TEXTURE_H
#define D3D_TEXTURE_H

struct RTexture_t;

extern int g_NormalTextureStage; // d3d.ren 2.1 RVA 0x5307c.
extern RTexture_t *g_pBoundTextures[2]; // d3d.ren 2.1 RVA 0x53560, one entry per stage.

struct SharedTexture;
struct TextureFormat;
struct LMPoly;
class DLink;

extern int g_LightmapTextureStage; // d3d.ren 2.1 RVA 0x53078, 1 when lightmaps use the second stage.
extern int g_nTextureChanges; // d3d.ren 2.1 RVA 0x52934.
extern DLink g_Textures;
extern float g_TextureUVScale[2][2]; // d3d.ren 2.1 RVA 0x53550, per-stage UV scale.
extern float g_NormalTextureUScale, g_NormalTextureVScale; // SDK 24.2a RVAs 0x4954c, 0x49548.
extern float g_LightmapUVScale[2]; // SDK 24.2a RVA 0x49540.
extern TextureFormat *g_TextureFormats[5]; // d3d.ren 2.1 RVA 0x5356c, FORMAT_LIGHTMAP is index 4.
extern int g_TextureMemory; // d3d.ren 2.1 RVA 0x52c8c, controls DDSCAPS_VIDEOMEMORY in common_init.
extern int g_TexturePageSize; // d3d.ren 2.1 RVA 0x52c94, SetDisplayMode bit depth.
extern int g_bNoFullbrites; // d3d.ren 2.1 RVA 0x5320c, set for the PowerVR.
extern int g_nLightmapUploads; // d3d.ren 2.1 RVA 0x529dc, reset each frame.
extern int g_nLightmapUploadFailures; // d3d.ren 2.1 RVA 0x529e0 (glx.ren: g_nTextureUploadSaves).

#ifdef D3D_SDK242
struct RTextureNode;
RTextureNode *d3d_LoadTexture(SharedTexture *pShared);
#else
RTexture_t *d3d_LoadTexture(SharedTexture *pShared, unsigned long stage, unsigned long flags);
#endif

int d3d_BindWorldTexture(SharedTexture *pTexture, int stage);
int d3d_BindLightmap(LMPoly *pPoly);
void d3d_DisableTexture();
void d3d_FreeAllTextures(); // d3d.ren 2.1 RVA 0x21a50.
void d3d_SetLightmapStageStates(); // d3d.ren 2.1 RVA 0x3e0a0 (glx.ren: r_SetSinglePassLMStates).
void d3d_SetTextureStates2D(); // d3d.ren 2.1 RVA 0x16750.
int d3d_CountSetBits(unsigned long mask);

#endif
