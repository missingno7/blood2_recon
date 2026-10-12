# A. Renderer-visible structure layouts (ABI field audit)

> Published 2026-10-12 from the renderer knowledge-closure pass. The coordinator adjudications X1..X4 in
> [../renderer_closure.md](../renderer_closure.md) take precedence over this section where they differ; corrected
> statements are marked "[X#]". Paths under `build/` name local scratch scanners and are not tracked.

Section A_abi_fields of the renderer closure. Images: Blood II 2.1 `Client.exe`, `Server.dll`, `d3d.ren`, `soft.ren`
(assets/b2.1). RVAs are image-relative. The evidence classes are the brief's. "STRICT x" means function x is
EXACT_MATCH/FUNCTION_MATCH_STRICT in `recon/state/<image>.tsv`. The scratch scanners that produced the call-site
inventories are in `build/claude-1012/rclose/scratch_A_abi_fields/`: `slotscan.py`, `scan2.py`, `argscan.py`,
`cbsites.py`, `ptrfield.py` and `chain.py`. Their outputs are `client_refs.txt` and `cis_sites.txt`.

Global anchors (NATIVE):
- `g_Render` is at Client VA 0x491158. Slot address = 0x491158 + offset.
- `g_pCisRenderStruct` is at Client VA 0x48f8f0. It is set by `cis_RendererIsHere` (Client 0xdb40, STRICT): `mov [0x48f8f0], eax`.
- `g_pStruct` is at d3d.ren 0x10052cc4 and soft.ren 0x1003bb64. Both are set by `RenderDLLSetup` (STRICT: d3d 0x15ed0, soft 0x4440).
- d3d.ren `g_pSceneDesc` is at 0x10052a68. d3d.ren `g_pMainWorld` is at 0x10052a60.

Status: **CLOSED_WITH_LIMITATIONS**. All sizes and offsets of the interface structures are settled. All 34 slot and 13
callback signatures are settled. The six contradictions named in the brief are resolved natively. The remaining opens
are listed at the end. They are semantic leftovers: the NF_IN/NF_OUT bit assignment, model face
bytes 6..8 and the vertex remap words. None of them blocks a classic-parity renderer.

---

## A.1 Contradictions resolved

| # | Topic | Resolution | Evidence |
|---|---|---|---|
| 1 | RMode | **Recorded as resolved by the coordinator.** DBOOL is `char` (RELEASED basetypes_de.h:18 `#define DBOOL char`). The layout is: `m_bHardware` u8 at +0x000, `m_RenderDLL[200]` at +0x001, `m_InternalName[100]` at +0x0c9, `m_Description[100]` at +0x12d. Then 3 bytes of pad, `m_Width` at +0x194, `m_Height` at +0x198, `m_BitDepth` at +0x19c and `m_pNext` at +0x1a0. Size 0x1a4. | NATIVE d3d.ren 0x15d36 `mov byte ptr [ebx],1`, 0x15d46 `lea edx,[ebx+0xc9]`, 0x15d65 `lea edx,[ebx+0x12d]`, 0x15d75 `mov [ebx+0x194],eax`. Client 0x452b7 `lea esi,[ebp+1]` -> LoadLibrary. RELEASED basedefs_de.h:251-261. |
| 2 | BlitRequest | **Size is 0x14. There is no field at +0x14.** +0x08 is a 32-bit `uint32 m_TransparentColor`. The engine stores a zero-extended 16-bit pixel there: `[0x48f7ac] & 0xffff`. Both renderers read +0x00, +0x04, +0x08, +0x0c and +0x10 only. The D renderer's `ushort colour_key; ushort pad; void* unknown` (0x18) is wrong. Its colour key value is compatible, but no +0x14 pointer exists. | NATIVE Client 0xc245..0xc289 in `cis_DoDrawSurfaceToSurface` (0xc190, unproven body): the request is at `esp+0x30..+0x43`. The frame is `sub esp,0x34` plus 4 pushes, so `esp+0x44` is the return address and nothing can follow +0x10. The fields: `mov [esp+0x30],[ebp+0xc]` (hBuffer); `and edx,0xffff; mov [esp+0x38],edx` (colour); `mov [esp+0x34], sete` (options bit 0). STRICT `cis_InternalScaleSurfaceToSurface` (Client 0xcae0) has the same shape at 0xcbe7..0xcc25. STRICT d3d `d3d_BlitToScreen` 0x1f0f0 reads only `[eax]`. The d3d DirectDraw path 0x1efe4 reads `[ebx]`, `[ebx+4]` (`test edx,1`), `[ebx+8]` as a dword (compared to RSurface+0x80, then `SetColorKey(DDCKEY_SRCBLT=8)` with low=high=[ebx+8]), `[ebx+0xc]` and `[ebx+0x10]`. The 3D path 0x1e990 reads `[eax]`, `[eax+0xc]` and `[eax+0x10]`. |
| 3 | BindTexture arity | **`void BindTexture(SharedTexture*)`, one argument, cdecl.** The D renderer's `(SharedTexture*, int)` second argument does not exist at the slot boundary. It mirrors d3d.ren's *internal* register-call helper 0x1002203c, which gets `ecx = 0` as a flag. | STRICT Client `r_BindTexture` 0x45780 is the only slot caller (`push eax; call [0x4911b4]; add esp,4`). It first zeroes SharedTexture +0x08 and +0x04. STRICT d3d `d3d_BindTexture` 0x22430 reads only `[esp+8]`, which is arg0 after `push esi`, then `call 0x1002203c` with eax=tex, edx=[0x1005307c], ecx=0. soft BindTexture 0x24fd0 reads only arg0 (`[esp+0x14]` and later `[esp+0x78]`, which is the same slot after `sub esp,0x64`). The full table is in A.3. |
| 4 | SharedTexture | **Size 0x24 (STRICT).** +0x00 is the engine's used-tag word (bit 0) [X2]. +0x04 is `TextureData*` (engine). +0x08 is the renderer node. +0x0c is the engine `DLink` (prev, next, data=self) on CClientMgr+0xa54. +0x18 and +0x1c are renderer queue heads (d3d.ren). +0x20 is `FileIdentifier*`, and FileIdentifier+0 points back to the SharedTexture. | STRICT Client `cm_AddSharedTexture` 0x1f90: bank alloc from CClientMgr+0xc94, `mov ecx,9; rep stosd` (0x24 bytes zeroed). It then runs `lea eax,[esi+0xc]` dl_Insert into `[ebx+0xa54]`, `mov [eax+8],esi`, `++[ebx+0xa50]`, `mov [esi+0x20],ebp` and `mov [ebp],esi`. STRICT `r_LoadSystemTexture` 0x44f70 does `mov [edi+4],eax` and `mov [eax+0x40],edi`. STRICT d3d `r_QueueGouraudPoly` 0x22a20 reads and writes `[tex+0x1c]`. d3d 0xa976, 0xdf63 and 0x3dfef use `+0x18` (panning sky / world queues; see `d3d_panning_sky.cpp:42`). |
| 5a | SceneDesc +0x6c | **WORD.** The engine writes 16 bits only: `om_IncFrameCode` returns `unsigned short` (STRICT, mangled `YAGPAUObjectMgr_t@@`), stored by `mov word ptr [esp+0x88],ax` at Client 0xfda2 (cm_Render, STRICT). +0x6e..+0x6f are never written; they hold stack garbage. d3d.ren reads it as a word. The renderer `uint32 m_FrameTicks` and the D `uint frame_ticks` are wrong: a port must read 16 bits. | NATIVE d3d 0x138c5 `movzx eax, word ptr [ebx+0x6c]` -> `mov word ptr [0x10052a58],ax` (r_InitFrame, ebx=[ebp+8]=SceneDesc). |
| 5b | SceneDesc +0x04..+0x18 | Six `uint32*` tick accumulators. In order: **Objects, Models, Sprites, WorldModels, ParticleSystems, Lighting.** The engine view (`ClientMgr.cpp:146`) calls +0x18 `Render_PolyGrids`, which is **wrong**. It points at the "Lighting" counter, and d3d.ren adds lightmap-upload / dynamic-light time to it. | NATIVE Client 0xfd4d..0xfd75 (cm_Render, STRICT): the stores are 0x48f6f4, 0x48f6d0, 0x48f6e8, 0x48f6cc, 0x48f6e4 and 0x48f6dc. Their labels come from the `ctik` print at 0x4ae0..0x4bba: "Object Render" 0x48f6f4, "Model Render" 0x48f6d0, "Sprite Render" 0x48f6e8, "WorldModel Render" 0x48f6cc, "Particle Render" 0x48f6e4, "Lighting" 0x48f6dc (format strings at 0x4855ac, 0x485570, 0x48552c, 0x485510). The renderer uses +0x04 in d3d_RenderScene (STRICT, `d3d_draw.cpp:833`), +0x0c in d3d_DrawSprites (STRICT 0x306da), +0x14 at d3d 0xaf15 (DrawParticleSystem), and +0x18 in d3d_BindLightmap (STRICT 0x22135) and at 0x241e9. |
| 5c | RenderContextInit | **Exactly one pointer** (`MainWorld*`). | STRICT Client `CClientShell::BindWorlds` 0x115a0. Its only local is `push ecx` (4 bytes). `mov [esp+0xc],esi; lea eax,[esp+0xc]; push eax; call [0x4911c4]` follows; `[esp+0x10]` is the return address. STRICT d3d `d3d_CreateContext` 0x1d1a0 reads `[init+0]` only. |
| 5d | MainWorld +0xc8 | The RenderContext* that CreateContext returned, engine-stored. | STRICT BindWorlds 0x115ea `mov [esi+0xc8],eax`. STRICT `UnbindWorlds` 0x11639..0x11650: DeleteContext([esi+0xc8]), then zero. STRICT cm_Render 0xfba0 `mov eax,[eax+0xc8]` -> SceneDesc+0x34. |
| 6 | Cross-view inconsistencies | See A.6. | |

---

## A.2 Interface structures

### RenderStruct (0x110; engine `g_Render`)
| off | type | name | owner / mutator | evidence |
|---|---|---|---|---|
| 0x00..0x30 | fnptr[13] | engine callbacks (A.3b) | engine sets them | STRICT `r_InitRenderStruct` Client 0x44e50 |
| 0x34 / 0x38 | u32 | m_Width / m_Height | engine sets them from RMode before Init (Client 0x45368..0x45383 in r_InitRender, STRICT). **d3d_Init overwrites m_Width with m_Width / scale** (d3d 0x163d6 `mov eax,[ecx+0x34]; div ebx; mov [ecx+0x34],eax`). | STRICT + NATIVE |
| 0x3c | int | m_bInitted | engine. Gates every slot call (`cmp [0x491194],0`). | STRICT (r_BindTexture etc.) |
| 0x40 | u32 | m_SceneTextureMemory | **the renderer accumulates it** (d3d 0x8fe6 and 16 more `add [eax+0x40],edx`); the engine reads it in `mw_ShowMemoryWatches` (STRICT Client 0x36017) | NATIVE + STRICT |
| 0x44 | u32 | m_SceneLightmapMemory | renderer adds and resets it (d3d 0xc6f3, 0x19f6d); engine reads it (STRICT 0x36034) | NATIVE + STRICT |
| 0x48 | u32 | m_TextureMemory | renderer (STRICT d3d_UnbindTexture 0x224a1 subtracts node+0x10); engine reads it (`r_GetRendererTextureMemory` 0x44e40) | STRICT |
| 0x4c | u32 | m_MPTextureMemorySaved | renderer (STRICT 0x224b6, only when node word +0x32 != 0) | STRICT |
| 0x50..0xd4 | fnptr[34] | renderer slots (A.3a) | renderer sets them | STRICT `RenderDLLSetup` (d3d 0x15ed0, soft 0x4440) |
| 0xd8 | u32 | m_UnknownD8 | **no reference in Client.exe, d3d.ren or soft.ren** (all-image scan). The soft reset does not clear it (0xd8-byte clear). | NATIVE (absence) |
| 0xdc | SharedTexture* | m_pEnvMapTexture | engine (console "EnvMap"); d3d reads it (0x1127e, 0x291a9, 0x294d5) | NATIVE |
| 0xe0 | GlobalPanInfo[2] | m_GlobalPans | engine. Each is 0x14: tex +0, xOff +4, zOff +8, xScale +0xc, zScale +0x10. Index 0 is GLOBALPAN_SKYSHADOW, 1 is GLOBALPAN_FOGLAYER (RELEASED de_codes.h:37-39). d3d r_InitFrame walks `g_pStruct+0xe0` (d3d 0x135ea). | RELEASED + NATIVE |
| 0x108 | HINSTANCE | m_hRenderDLL | engine | STRICT |
| 0x10c | DEPalMgr* | m_PaletteList | engine | STRICT |

### RenderStructInit (0x1a8): RMode at +0x000, HWND at +0x1a4. The engine pushes `lea edx,[esp+0xdc]` at Client 0x4537c (STRICT r_InitRender).

### SceneDesc (0xf0; built on the stack by STRICT `cm_Render` Client 0xfb40; base `esp+0x18`)
| off | type | name | source written by engine (NATIVE cm_Render) | renderer use |
|---|---|---|---|---|
| 0x00 | int | m_DrawMode | arg2 (1 NORMAL / 2 OBJECTLIST) | STRICT d3d_RenderScene |
| 0x04..0x18 | u32*[6] | ticks: Objects, Models, Sprites, WorldModels, ParticleSystems, **Lighting** | 0x48f6f4, 0x48f6d0, 0x48f6e8, 0x48f6cc, 0x48f6e4, 0x48f6dc | the renderer `+=` into them (see A.1 5b) |
| 0x1c | DVector | m_GlobalModelLightAdd | globals 0x490238.. (console ModelAdd) | STRICT d3d `ours_SetupModelFrameState` 0x108c3 |
| 0x28 | DVector | m_GlobalModelDirAdd | globals 0x490228.. (ModelDirAdd) | same, 0x10a9e |
| 0x34 | RenderContext* | m_pRenderContext | `[[mgr+0x1000]+0x94]+0xc8`, or 0 when there is no world | d3d r_InitFrame 0x13605 |
| 0x38 | DVector | (GlobalLightColor) | CClientMgr+0x26c..0x274 | copied to 0x10052a4c; no other read |
| 0x44 | DVector | (GlobalLightDir) | CClientMgr+0x260..0x268 | copied to 0x10052a40; no other read |
| 0x50 | DVector | m_GlobalLightScale | CClientMgr+0x278..0x280 | r_InitFrame 0x13b97.. |
| 0x5c | DVector | m_GlobalLightAdd | Camera +0x144..0x14c | light-add poly (STRICT RenderScene) |
| 0x68 | float | m_FrameTime | CClientMgr+0xd44 | STRICT RenderScene 0x1a2ed |
| 0x6c | **u16** | m_FrameCode | om_IncFrameCode(mgr+0xa60) | `movzx word` d3d 0x138c5 |
| 0x6e | u16 | pad | never written | none |
| 0x70 | SkyDef (0x30) | m_SkyDef | `rep movsd` 12 dwords from CClientMgr+0xcf4 | RELEASED layout basetypes_de.h:240 |
| 0xa0 | DObject** | m_SkyObjects | points at a 30-entry stack array *outside* the SceneDesc (cm_Render esp+0x108) | d3d 0x1ba66, STRICT r_DrawSky 0x2e29b |
| 0xa4 | int | m_nSkyObjects | count of the 30 WORD ids at CClientMgr+0xcb4 that resolve via cm_FindObject | same |
| 0xa8 | LTRect | m_Rect | Camera +0x128..+0x134; if Camera+0x140 (dword) is set, {0, 0, g_Render.m_Width, m_Height} | r_InitFrame `fild` 0x13d94.. |
| 0xb8 / 0xbc | float | m_xFov / m_yFov | Camera +0x138 / +0x13c | r_InitFrame |
| 0xc0 | float | m_FarZ | global 0x487790 | r_InitFrame |
| 0xc4 | DVector | m_Pos | Camera DObject +0x38 | r_InitFrame |
| 0xd0 | DRotation | m_Rotation | Camera DObject +0x44 | r_InitFrame |
| 0xe0 / 0xe4 | DObject** / int | m_pObjectList / m_ObjectListSize | args 3 / 4 | STRICT RenderScene |
| 0xe8 / 0xec | fnptr / void* | m_ModelHookFn / m_ModelHookUser | CClientMgr +0x1034 / +0x1038 | STRICT d3d `ours_InvokeModelHook_010630` 0x10655 |

ModelHookData (0x10; RELEASED basedefs_de.h:239-247): +0 HLOCALOBJ, +4 m_Flags (MHF_USETEXTURE=1), +8 m_ObjectFlags, +0xc `DVector*` m_LightAdd (RGB 0..255).
SkyDef (0x30; RELEASED): m_Min +0, m_Max +0xc, m_ViewMin +0x18, m_ViewMax +0x24.

### BlitRequest (0x14): A.1 #2. LTRect is `{int left, top, right, bottom}`. RSurface is renderer-private (d3d: 0x88 bytes; +0x80 holds the last colour key; +0x84 is the optimized copy).

### RenderContext (d3d.ren private, reference only)
Size 0x430 (SDK 24.2a: 0x434). The layout is: +0x00 page list, +0x04 count, +0x08 MainWorld* (from init+0), +0x0c u16 frame code (initialised to 0xffff and incremented each frame at d3d 0x138bc). Evidence: STRICT d3d_CreateContext 0x1d1a4..0x1d1c5 (`mov [esp],0x430` alloc; `mov word ptr [ebx+0xc],dx` with dx=0xffff; `mov [ebx+8],eax`).

---

## A.3 Exact slot and callback signatures

### A.3a Renderer slots (all cdecl, caller cleans; every d3d.ren/soft.ren slot ends in a plain `ret`)
"Engine site" is the pushed-argument count and how the result is consumed, in Client.exe. "Renderer" is the stack reads and the return in d3d.ren (STRICT unless noted).

| off | slot | signature (settled) | engine site(s) | d3d.ren | soft.ren |
|---|---|---|---|---|---|
| 0x50 | Init | `int (RenderStructInit*)` | 0x4538a, 1 arg, `cmp eax,edi` (STRICT r_InitRender) | 0x16010, arg0 (unproven body) | 0x4580, arg0 |
| 0x54 | Term | `void ()` | 0x456ed, 0 args (STRICT r_TermRender) | 0x15be0 | 0x4110 |
| 0x58 | SetSoftSky | `void (SharedTexture *pTex[6])` | 0x4553d pushes CClientMgr+0x101c (r_InitRender); 0x17a5a (STRICT con_SoftSky; 6 entries, indices 0..5) | 0x1d170: a **folded empty `ret`** (`DummyIterateObject`), so d3d ignores it | STRICT 0x14350 copies `[eax+0..0x14]`: 6 pointers |
| 0x5c | BindTexture | `void (SharedTexture*)` | 0x45795, 1 arg (STRICT r_BindTexture) | 0x22430 arg0 | 0x24fd0 arg0 |
| 0x60 | UnbindTexture | `void (SharedTexture*)` | 0x457af, 1 arg (STRICT r_UnbindTexture; engine then frees +0x04 and zeroes it) | 0x22450 arg0. **Does not clear tex+0x08**: the node goes to a free list and the engine's r_BindTexture zeroes +0x08 | STRICT 0x25620 |
| 0x64 | QueryDeletePalette | `DBOOL/int (DEPalette*)`; the engine tests **al** | 0x457ef, `test al,al` (STRICT r_DeletePalette) | returns 0/1 in eax | STRICT 0x25640 |
| 0x68 | SetMasterPalette | `DBOOL/int (SharedTexture*)`; engine tests **al** | 0x10224 `test al,al` (STRICT cm_SetMasterPalette) | 0x22560, 0/1 | STRICT `r_AlwaysTrue` returns 1 |
| 0x6c | CreateContext | `RenderContext* (RenderContextInit*)` | 0x115e1, stored to MainWorld+0xc8 | 0x1d1a0 | 0x14390 |
| 0x70 | DeleteContext | `void (RenderContext*)` | 0x11647 | 0x1cea0 | STRICT 0x14280 |
| 0x74 | Clear | `void (LTRect*, uint32 flags)` | 0x77ed (STRICT ci_ClearScreen): `push flags; push &rect`; the rect is always a local copy; `or al,1` if global 0x490284 is set. Flags are CLEARSCREEN_* (RELEASED de_codes.h:116) | 0x19650, args 0..1 | STRICT 0x24000 |
| 0x78 / 0x7c | Start3D / End3D | `int ()`; **the engine ignores the result** (`xor eax,eax` after the call) | 0x7882, 0x7c42 (STRICT ci_Start3D/End3D) | 0/1 | STRICT |
| 0x80 | IsIn3D | `DBOOL ()`; engine `test al,al` | 6 sites (STRICT ci_*) | `movsx eax, byte` (YAD) | STRICT |
| 0x84 / 0x88 | StartOptimized2D / EndOptimized2D | `int ()` / `void ()`; the result is ignored | 0x7b22, 0x7bb2 | STRICT | STRICT |
| 0x8c | IsInOptimized2D | `DBOOL ()` | **no engine caller** | STRICT 0x1e980 | STRICT |
| 0x90 | RenderScene | `int (SceneDesc*)`; **the engine ignores the result** | 0xfe34, then `add esp,4`, no test (STRICT cm_Render) | STRICT 0x19970 | STRICT 0x23ec0 |
| 0x94 | RenderCommand | `void (int argc, char **argv)` | 0x176b3, 2 args (con_RenderCommand) | STRICT, args 0..1 | `ret` only (folded) |
| 0x98 | GetHook | `void* (char *name)` | 0x1d619 / 0x1d629, 1 arg (vid_StartVideo; names at 0x487150 / 0x487144) | STRICT 0x15aa0 | STRICT |
| 0x9c | SwapBuffers | `void ()` | 0xe0a7 tail `jmp` (STRICT MaybeDrawConsole); 0xf1c9 (STRICT ShowDrawSurface) | STRICT | STRICT |
| 0xa0 | GetInfoFlags | `int ()` | **no engine caller** | STRICT `xor eax,eax` (returns 0) | folded `return 0` |
| 0xa4 | GetBufferFormat | `int ()` (nonzero = 5-5-5) | 0xdb5b (STRICT cis_RendererIsHere), `test eax,eax`; 0x1d9de (`neg/sbb`) | STRICT | STRICT |
| 0xa8 | CreateSurface | `RSurface* (int width, int height)` | 0xb0c1 (STRICT cis_InternalCreateSurface) | STRICT, args 0..1 | STRICT |
| 0xac | DeleteSurface | `void (RSurface*)` | 0xb512 (STRICT) | STRICT | STRICT |
| 0xb0 | GetSurfaceInfo | `void (RSurface*, uint32 *w, uint32 *h, long *pitch)` | 0xb0e9, 4 args (STRICT) | STRICT | STRICT |
| 0xb4 / 0xb8 | LockSurface / UnlockSurface | `void* (RSurface*)` / `void (RSurface*)` | many (STRICT cis_BackupSurface 0xdea2/0xdef5, cis_DrawWarp*) | STRICT | STRICT |
| 0xbc | OptimizeSurface | `DBOOL/int (RSurface*, uint32 transparentColor)`; engine `neg al` | 0xbde8: 2 args; the colour may be 0xffffffff | 0x1e3a0 (unproven), args 0..1 | STRICT `return 0` |
| 0xc0 | UnoptimizeSurface | `void (RSurface*)` | 0xbe5b (STRICT cis_UnoptimizeSurface; only when g_Render.m_bInitted) | STRICT | folded `ret` |
| 0xc4 | LockScreen | `DBOOL/int (int l, int t, int r, int b, void **pData, long *pPitch)`; engine `test al,al` | 0x307b6 etc., 6 args (STRICT cis_DrawWarp) | STRICT | STRICT |
| 0xc8 | UnlockScreen | `void ()` | STRICT cis_DrawWarp 0x3097c | STRICT | STRICT |
| 0xcc | BlitToScreen | `void (BlitRequest*)` | 0xcc25 (STRICT cis_InternalScaleSurfaceToSurface), 0xc289 | STRICT | STRICT |
| 0xd0 | MakeScreenShot | `void (const char*)` | 0x3985 (MainWndProc), 1 arg | STRICT | STRICT |
| 0xd4 | ReadConsoleVariables | `void ()` | 0xec57 (STRICT BindSharedTextures) | STRICT | STRICT |

DBOOL rule for a port: whenever the engine tests only `al`, a renderer may return an int 0/1. It must not return a value whose low byte is 0 when it means "true" (for example 0x100).

### A.3b Engine callbacks (cdecl; installed by STRICT r_InitRenderStruct, Client 0x44e50)
| off | engine fn (Client RVA, status) | signature | renderer call evidence |
|---|---|---|---|
| 0x00 | r_ProcessAttachment 0x44450 (unproven) | `DObject* (DObject *parent, Attachment *att)`. Returns the child or NULL. **The engine moves and rotates the child** (cm_MoveObject / cm_RotateObject) | d3d 0x3f3a4: `[esp]=parent, [esp+4]=att`, ret pointer |
| 0x04 | r_GetTexture 0x44ef0 STRICT | `TextureData* (SharedTexture*, int *pOut)`. pOut may be NULL. Loads the texture on demand (r_LoadSystemTexture) and touches the MRU | d3d 0x22076 passes a local int*; soft 0x24feb passes 0 |
| 0x08 | r_FreeTexture 0x45130 STRICT | `void (SharedTexture*)` | d3d 0x220bd (after upload); soft 0x255b0 |
| 0x0c | r_DLinkToPalette 0x45150 STRICT | `DEPalette* (DLink*)` | (palette list walk) |
| 0x10 | r_GetPaletteColours 0x45160 STRICT | `Colour* (DEPalette*)` = pal+0x18 | d3d 0x1ff91, 1 arg |
| 0x14 | r_GetPaletteUnknownFunc 0x45170 STRICT | `void* (DEPalette*)` = pal+0x0c | d3d 0x1ff75, 0x2253d |
| 0x18 | r_SetPaletteUnknownFunc 0x45180 STRICT | `void (DEPalette*, void*)` | d3d 0x20237, 2 args |
| 0x1c | r_RunConsoleString 0x45190 STRICT | `void (char*)` | d3d 0x1656b |
| 0x20 | r_ConsolePrint 0x451b0 STRICT | `void (char *fmt, ...)` (cdecl varargs) | 49 d3d sites |
| 0x24 | ci_GetConsoleVar 0x451f0 STRICT | `HCONSOLEVAR (char*)` | d3d 0x15a2d |
| 0x28 | r_GetParameterValueFloat 0x45210 STRICT | `float (HCONSOLEVAR)`, returned in **st(0)** | d3d 0x15a38 `call; fcomp` |
| 0x2c | ci_GetVarValueString 0x8ec0 STRICT | `char* (HCONSOLEVAR)` | d3d 0x1604e |
| 0x30 | 0x4480 STRICT (folded empty body, shared with `cm_MemoryCleanup(void*)` etc.) | `void ()`, empty | d3d 0x29d86.. (9 sites, 0 args) |

---

## A.4 World structures (all CLOSED; loader STRICT in both images)
Loader: STRICT Server `w_LoadWorldBsp` 0x5f3c, Client 0x19a20; `w_DestroyWorldBsp`; `w_CalcBoundingSpheres`; `w_BuildSurfacePolyLists`; `w_GenerateTextureCoordinates`; `w_ReadClientData` (Client 0x1be90); `w_TransformWorldModel` (Server 0x7b5d); `obj_RecurseAndAddObjectToLeaves`; `obj_FindMinimumNode`; `obj_SetupWorldModelTransform` (Server 0x838a, Client 0x1ce10). The canonical engine header is `recon/engine/include/engine_avp2/de_world_lt1.h`. Its layouts are confirmed with these additions:

- **MainWorld (0xcc).**
  - +0x00 SurfaceEffectInst*; +0x04 WorldBsp*; +0x08 FogTable (0x24); +0x2c LightTable (0x48); +0x74/+0x80/+0x8c extents; +0x98 u32.
  - **+0x9c `DStream*`**: the world file kept open for the deferred client lightmap read. STRICT BindWorlds 0x115c4: `w_ReadLightmapData(world, [world+0x9c])` (STRICT Client 0x1be20) runs before CreateContext. `w_FreeLightmapData` (0x1c010) runs in UnbindWorlds.
  - +0xa0 WorldData**; +0xa4 count; +0xa8 DList; +0xb8 info string.
  - **+0xc8 RenderContext*** (A.1 5d). +0xbc..+0xc4 are unknown.
- **WorldBsp (0x168).** As in `de_world_lt1.h`. The renderer reads +0x10/+0x14 (nodes), +0x44 root, +0x4c/+0x50 polies, +0x54 points (0x10 each, 4th float used), +0x11c translation, +0x128 lightmap data.
- **Node (0x34).** +0x00 flags (bit 0 / bit 1 = sentinel IN/OUT, tested as `test byte [n],3` at Server 0x7fcc), +0x04 poly, +0x08 plane, +0x0c u16 plane type, +0x10 leaf, +0x14 bsp, +0x18 centre, +0x24 radius, +0x28 FastNode*, +0x2c sides[2]. STRICT.
- **Leaf (0x30), LeafList (8), FastNode (0x18), WorldPortal (0x24), Surface (0x5c), WorldPoly (0x44 + n*0x18), SPolyVertex (0x18).** As in `de_world_lt1.h`. The renderer-owned WorldPoly fields are +0x18 (dynamic light chain), +0x2c page, +0x30..0x33 LM rectangle and +0x3c "paged" (NATIVE/WRITTEN, `renderer_port_abi.md` 2.6).
- **WorldData (0x14).** **+0x00 = the transformed (world-space) BSP, +0x04 = the original.** NATIVE STRICT `w_TransformWorldModel` Server 0x7b71/0x7b74 reads src `[wd+4]` and dest `[wd+0]`; STRICT `obj_SetupWorldModelTransform` Client 0x1ce33 reads `[[obj+0x128]+4]+0x11c`. The d3d renderer draws world models from **+0x04 (original) through m_Transform** (`d3d_solid_worldmodels.cpp:140`). Sprite hPoly clipping uses **+0x00** (NATIVE d3d 0x2ec02).
- **WorldModelInstance (0x1ac).** +0x128 WorldData*, +0x12c m_Transform (local -> world), +0x16c m_BackTransform. STRICT. ContainerInstance adds +0x1ac u16 container code (STRICT FillPacketFromInfo).
- **LightTable (0x48) / FogTable (0x24).** As in `de_world_lt1.h` (STRICT `w_CreateLightTable` Server 0x723c, `w_InitLightTableFromLightObjects`). Samples are b, g, r, pad. FogTable: +0 data, +4 size, +8 dims[3], +0x14 XY, +0x18 min. FogTable is STRICT by MainWorld size and loader position; **no renderer read of MainWorld+0x08 was found** (classic fog is the engine-side fog layer GlobalPan plus the console).

---

## A.5 Textures and palettes

- **SharedTexture (0x24).** See A.1 #4.

| off | type | owner | notes |
|---|---|---|---|
| 0x00 | u32 | engine | used tag, bit 0: untagged textures are freed at world change (NATIVE Client 0x235d `test byte ptr [eax],1`) [X2] |
| 0x04 | TextureData* | engine | set by r_LoadSystemTexture; cleared by r_BindTexture **before** the slot call and by r_UnbindTexture after it |
| 0x08 | renderer node | renderer | engine zeroes it in r_BindTexture; `cm_BindUnboundTextures` (STRICT Client 0x2300) binds only when `[tex+8]==0` |
| 0x0c | DLink | engine | the CClientMgr+0xa54 list; data = self |
| 0x18 | void* | renderer | d3d world/panning queue head |
| 0x1c | void* | renderer | d3d gouraud queue head (STRICT r_QueueGouraudPoly) |
| 0x20 | FileIdentifier* | engine | FileIdentifier+0 points back to the SharedTexture |

- **TextureData** (engine allocation: 0x48 + nMips*0x14 + pixel data; STRICT `dtx_Destroy` 0x229b0, STRICT `r_UnloadSystemTexture` 0x450e0 / `r_GetTexture`).
  - +0x00 u32 (ResType copy).
  - +0x04 DtxHeader (0x24): ResType +0x04, Version +0x08, BaseWidth u16 +0x0c, BaseHeight +0x0e, nMipmaps +0x10, **nSections u16 +0x12**, IFlags (DTX_*) +0x14, UserFlags +0x18, ExtraLong[3] +0x1c..+0x27.
    - The ExtraLong[0] bytes are +0x1c TextureGroup, +0x1d nMipmapsToUse, +0x1e AlphaCutoff (bit 7 = valid; soft only) and +0x1f AlphaAverage (soft only).
    - STRICT soft `d3d_BindTexture`, unproven at 0x24ff8: `movzx eax, byte [ebx+0x1e]; test eax,0x80`.
  - +0x28 DLink (MRU).
  - +0x34 alloc size.
  - +0x38 DEPalette*.
  - **+0x3c DtxSection* m_pSections**.
  - +0x40 SharedTexture* back pointer.
  - +0x44 cache flags (2 = registered).
  - **+0x48 TextureMipData[nMipmaps]**, flexible (not a fixed [4]). Each mip is 0x14: w, h, pitch, u8* data (8-bit indices), u8* alpha (4-bit, 2 per byte).
  - Source: `recon/engine/DE/Shared/dtxmgr.cpp:24-58` (WRITTEN; offsets corroborated by the STRICT users above).
- **DEPalette.** +0x00 DLink; +0x0c renderer data (callbacks 0x14/0x18); +0x10 keys[2]; +0x18 Colour[256] as (a/unused, r, g, b). STRICT (palette callbacks). The D renderer's 1048-byte size equals 0x18 + 0x400 (consistent).

---

## A.6 Objects

- **DObject (0x128).** `servermgr_lt1.h:276-313`. Each field is tagged with its STRICT witness. Renderer-relevant fields:
  - +0x28 flags; +0x2c user flags; +0x30..0x33 r, g, b, a; +0x34 Attachment*; +0x38 pos; +0x44 quat (x, y, z, w); +0x54 scale; +0x60 radius.
  - +0x68 u16 id; +0x6c u16 WT frame code; +0x6e **signed char** type (`movsx`); +0x6f priority.
- **Attachment (0x28).** +0x00 DVector offset; +0x0c DRotation; +0x1c u16 parent id; +0x1e u16 child id; +0x20 u32 socket/node index (0xffffffff = none); +0x24 next. STRICT (Server FillPacketFromInfo, sm_RemoveObjectFromWorld) plus NATIVE r_ProcessAttachment 0x4446b/0x44498.
- **Camera (0x150).** +0x128..+0x134 rect ints; +0x138/+0x13c fov; **+0x140 u32** fullscreen (cm_Render reads a dword); +0x144 DVector light add. NATIVE (STRICT cm_Render). The D renderer's 1-byte `bool` is a narrowing.
- **DynamicLight.** +0x128 float radius (STRICT FillPacketFromInfo). Colour is +0x30..0x32 and position +0x38.
- **ModelInstance (0x180 per the D renderer; this audit established at least 0x180).**
  - +0x128 SharedTexture* skin (NATIVE d3d; D :210).
  - +0x12c AnimTracker (0x44, STRICT trk_*).
  - +0x170..+0x17b unknown.
  - +0x17c u8* hidden nodes, 0xff-terminated (STRICT FillPacketFromInfo).
  - The D renderer's +0x140/+0x144/+0x148/+0x14c/+0x16c are tracker fields +0x14/+0x18/+0x1c/+0x20/+0x40 (consistent overlay).
- **AnimTracker (0x44).** STRICT Server/Client `trk_*`.
  - +0x0c string-key callback; +0x10 user; +0x14 Model*; +0x18 cur key; +0x1c u16 AT_ flags; **+0x1e u16 interpolation ms (0xffff = none; `or word [esi+0x1e],0xffff` Server 0x1142)**.
  - **+0x20 {ModelAnim*, AnimKeyFrame*, u32 time, u32 index} (bracket key A)**.
  - **+0x30 {same} (bracket key B; +0x38 is the current time)**.
  - +0x40 float t = (time(+0x38) - keyA.time) / (keyB.time - keyA.time), or 0 when keyA == keyB. STRICT `trk_UpdatePositionInterpolant` Server 0x136c.
  - The renderer poses with lerp(keyA (+0x24) -> keyB (+0x34), +0x40).
- **SpriteInstance (0x148).**
  - +0x128 SpriteTracker (0x14): Sprite* +0x128, SpriteAnim* +0x12c, **current frame entry* +0x130 (entry +0 = SharedTexture*)**, ms time +0x134, flags +0x138.
  - **+0x13c u32 m_ClipperPoly, INVALID_HPOLY = 0xffffffff means no clip**: STRICT SpriteInit Client 0x41a45 `mov [eax+0x13c],0xffffffff`; RELEASED basetypes_de.h:29.
  - +0x140 SpriteControl vtable (STRICT GetSpriteControl 0x6332); +0x144 = self (STRICT SpriteInit 0x41a4f).
  - The hPoly encoding is: high word = world-model index (0xffff = main world, which uses MainWorld+4); otherwise `MainWorld+0xa0[hi]->+0x00` (the transformed BSP). Low word = **node index** (bound-checked against bsp+0x14). The poly is `nodes[lo].m_pPoly` (NATIVE d3d 0x2eb90..0x2ec18).
  - Sprite_t: +0 DLink, +0xc SpriteAnim*, +0x10 count. SpriteAnim (0x3c): name[32], frames* +0x20, nFrames +0x24, length +0x28, rate +0x2c, keyed u8 +0x30, colour key +0x34, translucent u8 +0x38. Source: `recon/engine/DE/Shared/sprite_lt1.h` (WRITTEN; consumers STRICT LoadSprite 0x58970, _TagSpriteTextures).
- **ParticleSystem (0x1cc per the D renderer).**
  - +0x128 PSParticle head (0x30); +0x158 bank; +0x15c SharedTexture*; +0x160 software rgb.
  - +0x17c centre and +0x188 radius (NATIVE d3d).
  - +0x19c count; +0x1a0 changed; +0x1a4/+0x1b0 min/max.
  - **+0x1bc gravity, +0x1c0 particle radius, +0x1c4 PS flags**: STRICT ci_SetupParticleSystem Client 0xa1cb/0xa1df/0xa1d5 maps args (gravity float, flags DWORD, radius float) per the mangled `PADMKM`.
  - The D renderer's struct declares the radius at +0x1c8, which is **wrong** (its effects_draw.d uses 0x1c0).
  - PSParticle (0x30): RELEASED DEParticle prefix (client_de.h:28): vel +0, colour 0..255 +0xc, next +0x18. Then pos +0x1c, lifetime +0x28, prev +0x2c (STRICT AddParticle 0x5c40).
- **PolyGrid (0x178 + 256*0x10).** STRICT `pg_Init` Client 0x43b80.
  - +0x128 i8* heights (w*h); **+0x12c u16* indices (`mov word ptr [eax],dx`)**.
  - +0x15c tri count = (w-1)(h-1)*2; +0x160 index count = 3*tris.
  - **+0x170 / +0x174 u32 width / height (integers)**.
  - +0x178 PGColor[256]: RELEASED basetypes_de.h:165 `{float x, y, z, a}`, 0..255.
  - +0x130 Sprite*, +0x134 SpriteTracker (frame entry at +0x13c), +0x148 env map, +0x14c..+0x158 pan/scale (STRICT ci_*PolyGrid*).
  - The D renderer's `uint*` indices and float width/height are **wrong**.
- **LineSystem (0x19c)** and **LSLine (0x44)**: **now STRICT**.
  - STRICT `linesystem_AddLine` 0x33590, `linesystem_SetLineInfo`, `linesystem_CalcExtents`, `linesystem_GetNextLine` and `cm_UpdateLineSystems`; layout in `recon/engine/units/engine_avp2/linesystem.cpp:23-55`.
  - LSLine: RELEASED DELinePt[2] (pos + r, g, b, a **0..1**) at +0x00; +0x38 LineSystem*; +0x3c prev; +0x40 next.
  - LineSystem: +0x128 StructBank*; +0x12c u32 changed; +0x130 circular head (first = +0x170 = head.next; empty when it equals +0x130); +0x174 min; +0x180 max; +0x18c centre; +0x198 radius.

### Model data (loader now STRICT in Client.exe)
STRICT Client `model_InternalLoad` 0x361e0, `model_LoadGeometry` 0x36960, `model_LoadNode` 0x36c30, `model_LoadAnimation` 0x36d60, `model_LoadAnimNode_36f60`, `model_ParseCommandString` 0x38ad0, `model_MakeTransforms` 0x37870, `model_Destroy`, `model_FindAnim`. The views are in `recon/engine/DE/Shared/model_construct.cpp:510-640,767-804,956-969`.

- **Model_t (0xfc).**
  - +0x00 DLink (data +0x08 = self); +0x0c filename; +0x10 geometry bytes; +0x14 animation bytes.
  - +0x18/+0x24 box, +0x30 radius; +0x34 Nexus (12); +0x40 file id; +0x44 MODELFLAG_*.
  - +0x48 root ModelNode (0x38, embedded); +0x80 ModelNode** all nodes; +0x84 count; +0x88 flagged nodes; +0x8c count; +0x90 u32.
  - +0x94 vertex count (total); +0x98 ModelVertex* (0x1c); +0x9c base vertex count (**the count the D renderer draws**).
  - +0xa0 tri count; +0xa4 faces (10 bytes); +0xa8 per-face UV, 0x18 per face (3 x (u,v)): STRICT model_LoadGeometry Client 0x369d3..0x369e1 allocates `tri*3*8`, and +0xa4 faces get `tri*10` (0x369b7). The D renderer's "48-byte stride" comment is wrong; +0xac work.
  - +0xb0 LOD count; +0xb4/+0xb8/+0xbc LODSTARTDIST / LODINCREMENT / LODMAXDIST; +0xc0 MIPMAPDISTADD; +0xc4 u16 LOD table.
  - +0xc8 DMatrix* node matrices; +0xcc count; +0xd0 command string; +0xd4 string list; **+0xd8 DrawIndexedDist (float)**.
  - +0xdc strip lengths; +0xe0 strip count; +0xe4 u16 strips; +0xe8 index count; +0xec triangle pointers; +0xf0 count.
  - +0xf4 ModelAnim* (0x74 each); +0xf8 count.
- **ModelVertex (0x1c).** +0 pos[3]; +0xc u, v; +0x14 s8 normal[3] (/127); +0x17 u8 node; +0x18/+0x1a u16 (LOD remap; role OPEN).
- **ModelFace (0x0a).** u16 v[3]; +6..+8 three bytes (OPEN; possibly a packed normal); +9 u8 node-visibility selector.
- **ModelNode (0x38).** +0 name; +4/+0x10 DVector bbox; +0x1c ?; +0x20 u16* deformation vertex indices; +0x24 count; +0x28 ?; +0x2c u16 index; +0x2e u16 flags (NODEFLAG: 1 null, 2 tris, 4 deform per D); +0x30 children (stride 0x38); +0x34 child count.
- **ModelAnim (0x74).** +0 name; +4 length ms (STRICT FillPacketFromInfo); +8 dims; +0x14 flagged-node data (freed); +0x18/+0x24 box; +0x30 radius; +0x34 AnimKeyFrame*; +0x38 key count; +0x3c node data (freed); +0x40 root AnimNode (0x34).
- **AnimNode (0x34).** +0 ModelNode*; +4 ModelAnim*; +8 compressed vertex data; +0xc ?; +0x10 DVector scale; +0x1c DVector translation; +0x28 NodeKeyFrame* (0x1c each: pos[3], quat[4]); +0x2c parent; +0x30 children (stride 0x34). The D `object/model.d` AnimNode (0x28, name** at +0) is wrong; its `model_draw.d` constants are right.
- **AnimKeyFrame (0x2c).** +0 time ms; +4/+0x10 box; +0x1c char* string; +0x20 u8 type; +0x24 callback; +0x28 user. STRICT (ServerStringKeyCallback, loader).

---

## A.7 Naming and offset inconsistencies between reconstructed views (item 6)

1. `lt1_port_abi.h` LT1RMode uses int bHardware and strings at +4/+0xcc/+0x130. **Wrong** (A.1 #1). `docs/seed_pass/renderer_port_abi.md` 1.2 is wrong in the same way.
2. SceneDesc +0x18: engine `m_pTicks_Render_PolyGrids` (`ClientMgr.cpp:146`) and port header "polygrids" are wrong. It is the "Lighting" counter. The renderer's `m_pTicks_LightmapUpload` (`d3d_texture.cpp:1462`) agrees with the native role.
3. SceneDesc +0x6c: renderer `d3d_draw.cpp:102` `uint32 m_FrameTicks` vs engine `D_WORD`. Natively it is u16.
4. WorldData +0x00: `servermgr_lt1.h:438` names it `m_pOriginalBsp`. Natively +0x00 is the transformed BSP and +0x04 the original; `de_world_lt1.h:216` is right. FillPacketFromInfo only reads the name, which is identical in both copies.
5. MainWorld: `de_world_lt1.h:283` `m_Unknown0BC[4]` hides +0xc8 RenderContext*. `m_pUnknown9C` is a DStream* (lightmap source).
6. SharedTexture: engine `render.cpp:89` names +0x00 `m_pRenderData` (wrong; it is +0x08). `soft_texture.cpp:45` names +0x00 `m_pEngineData0`, which is unsupported. The port header / `d3d_panning_sky.cpp` "unknown0c[0x0c]" hides the engine DLink.
7. TextureData: `render.cpp` `m_Header[0x24]` at +0x04 matches dtxmgr. The port header's `m_Pad12` is DtxHeader.m_nSections, `m_Unknown3C` is m_pSections, and `m_Mips[4]` is a flexible array.
8. RenderStruct +0x40/+0x44: engine and port header treat them as engine members; **the renderer writes them** and the engine only displays them. The header names are right; the owner annotation is wrong. `r_common.h:67` `m_Unknown40[2]` "(engine)" is wrong in the same way.
9. RenderStruct slot names: engine `UnoptimizeSurface` / `GetRenderInfo` vs renderer `DeoptimizeSurface` / `GetHook`. These are labels only; the offsets agree.
10. Sprite clipper: `renderer_port_abi.md` 4.5 says "non-zero = clip". Natively, **0xffffffff = no clip** (0 is a valid handle).
11. AnimTracker: `servermgr_lt1.h:368` declares `+0x18 m_Unk_18[4]` and +0x20..+0x2f as bytes. They are the cur key and bracket key A.
12. Model_t: `OursModelGeometryView.ours_groupCount90` vs `ModelLoadView` +0x8c/+0x90. These are two names for adjacent counters (no conflict in offsets).

---

## A.8 Fields to add to the canonical header (`recon/renderer/include/lt1_port_abi.h`)
These are offsets with their evidence (all from A.4–A.6). The coordinator applies them; this agent does not edit headers.

- **LT1RMode:** `u8 m_bHardware; char m_RenderDLL[200] @0x01; m_InternalName[100] @0xc9; m_Description[100] @0x12d; u32 m_Width @0x194 ...; size 0x1a4`.
- **LT1SceneDesc:** rename the ticks; +0x18 `m_pTicks_Lighting`. `m_FrameCode` u16 is already right; keep the u16 pad.
- **LT1RenderContextInit:** add `LT1P_SIZE(..., 4)`.
- **LT1MainWorld:** +0x98 u32; **+0x9c `void *m_pLightmapStream` (DStream*)**; +0xbc u32[3]; +0xc8 RenderContext* (present); replace `m_FogTable[0x24]` with
  - `LT1FogTable { u8 *m_pData; u32 m_DataSize; int m_Dims[3]; int m_XSizeTimesYSize; LT1Vector m_Min; }` (0x24).
- **LT1FastNode:** `{ LT1Link m_Objects; LT1Node *m_pNode @0xc; LT1FastNode *m_Sides[2] @0x10; }` (0x18).
- **LT1WorldPortal:** `{ char *m_pName; u16 m_Unknown04; u16 m_Flags @6; u16 m_Index @8; u16 pad; LT1Vector m_Center @0xc; LT1Vector m_Dims @0x18; }` (0x24).
- **LT1WorldData:** comment the copies: +0 = transformed, +4 = original.
- **LT1SharedTexture:** `u32 m_Unknown00; TextureData *m_pEngineData; void *m_pRenderData; LT1Link m_Link @0xc; void *m_pRendererQueue @0x18; void *m_pRendererQueue2 @0x1c; void *m_pFile @0x20;` + `LT1P_SIZE 0x24`.
- **LT1TextureData:** +0x12 `m_nSections`, +0x3c `m_pSections`, `m_Mips[1]` (flexible).
- **LT1Attachment:** `{ LT1Vector m_Offset; LT1Rotation m_Rot @0xc; u16 m_ParentID @0x1c; u16 m_ChildID @0x1e; u32 m_iSocket @0x20; LT1Attachment *m_pNext @0x24; }` (0x28).
- **LT1Camera:** `{ LT1DObject; int l, t, r, b @0x128; float xFov, yFov @0x138; u32 m_bFullScreen @0x140; LT1Vector m_LightAdd @0x144; }` (0x150).
- **LT1AnimTracker:** `struct LT1AnimPos { void *m_pAnim; void *m_pKey; u32 m_Time; u32 m_iKey; }`; the bracket A at +0x20 and bracket B at +0x30 replace the four Prev/Cur pairs. Keep the u16 at +0x1e.
- **LT1Model** (0xfc): the field list of A.6 "Model data", minimum +0x80/+0x84 nodes, +0x94..+0xa8 geometry, +0xb0..+0xc8 LOD and matrices, +0xd8, +0xf4/+0xf8 anims.
- **LT1ModelFace** (0x0a): `u16 v[3]; u8 m_Unknown6[3]; u8 m_NodeSelector;`.
- **LT1ModelNode** (0x38), **LT1ModelAnim** (0x74), **LT1AnimNode** (0x34), **LT1AnimKeyFrame** (0x2c): as A.6.
- **LT1SpriteTracker** (0x14), **LT1SpriteAnim** (0x3c), **LT1Sprite** (`{LT1Link; SpriteAnim*; u32 n;}`), **LT1SpriteInstance:** `SpriteTracker m_Tracker @0x128; u32 m_ClipperPoly @0x13c (0xffffffff none); void *m_SCImplVtbl @0x140; void *m_SCImplSelf @0x144;` size 0x148.
- **LT1ParticleSystem:** named +0x1bc gravity, +0x1c0 particle radius, +0x1c4 flags (fix the order in the header comment; it is already right).
- **LT1PolyGrid:** `LT1PGColor { float r, g, b, a; } m_ColorTable[256] @0x178`; `u16 *m_pIndices` (already right).
- **LT1LineSegment:** +0x38 `void *m_pSystem`, +0x3c `m_pPrev`. **LT1LineSystem:** +0x128 `void *m_pLineBank`, +0x12c `u32 m_bChanged`, +0x174/+0x180 min/max, +0x18c centre, +0x198 radius; size 0x19c.

## A.9 Corrections to existing docs and headers (old -> new)
1. `lt1_port_abi.h:33-41` and `renderer_port_abi.md` 1.2: RMode `int m_bHardware` at +0, strings at +4/+0xcc/+0x130 -> `DBOOL(u8)` at +0, strings at +0x1/+0xc9/+0x12d. NATIVE d3d 0x15d36/0x15d46/0x15d65.
2. `lt1_port_abi.h:136` / `renderer_port_abi.md` 1.7 / `ClientMgr.cpp:146`: SceneDesc +0x18 "PolyGrids" -> "Lighting" ticks. NATIVE Client 0xfd75 plus the string at 0x485510.
3. `renderer_port_abi.md` 1.7 +0x6c "renderer view uint32; only low word engine-set" -> u16 on both sides. `d3d_draw.cpp:102` must not be copied into a port. NATIVE d3d 0x138c5.
4. `renderer_port_abi.md` 3.1 "SharedTexture at least 0x24" -> exactly 0x24, with the DLink at +0x0c and the renderer queue at +0x1c. STRICT cm_AddSharedTexture.
5. `renderer_port_abi.md` 4.5 "m_ClipperPoly non-zero = clip" -> 0xffffffff = no clip; the low word is a **node** index. STRICT SpriteInit, NATIVE d3d 0x2eb90.
6. `renderer_port_abi.md` 4.3 confidence "MEASURED (written loader)" -> STRICT (the model loader functions are EXACT in Client.exe).
7. `renderer_port_abi.md` 4.8 LineSystem "MEASURED" -> STRICT; add +0x38/+0x3c segment fields and the system bounds.
8. `renderer_port_abi.md` 1.4 table +0x40/+0x44 "memory-watch" -> renderer-written per-frame counters, engine-displayed.
9. `renderer_port_abi.md` 4.2 AnimTracker "+0x20 prevAnim / +0x30 curAnim" -> two bracket key records; t = (time - A.time) / (B.time - A.time). STRICT Server 0x136c.
10. `servermgr_lt1.h:438` WorldData +0x00 `m_pOriginalBsp` -> transformed BSP. STRICT Server 0x7b71.
11. `de_world_lt1.h:281` `m_pUnknown9C` -> `DStream *m_pLightmapStream`; `m_Unknown0BC[4]` -> `[3]` + `RenderContext *m_pRenderContext @0xc8`.
12. `lt1_port_abi.h:91` comment: d3d SetSoftSky is a folded empty function; soft reads 6 pointers.
13. The D renderer (reference only):
    - BlitRequest 0x18 -> 0x14 (no +0x14 pointer);
    - BindTexture second int -> none;
    - SceneDesc +0x6c uint -> u16;
    - ParticleSystem radius +0x1c8 -> +0x1c0;
    - PolyGrid indices uint* -> u16*, width/height float -> u32;
    - SharedTexture 0xbc -> 0x24 (its +0x24.. fields do not exist);
    - Camera fullscreen bool -> u32;
    - AnimNode (object/model.d) -> 0x34 layout.

## A.10 Open issues
1. **SharedTexture +0x00.** RESOLVED [X2]: engine used-tag, bit 0 (NATIVE Client 0x2357..0x2364). The original record follows.
   - (1) Unknown: role. Zeroed at creation; no read found in Client/d3d/soft by targeted scans.
   - (2) Why it matters: a port might be tempted to use it as scratch.
   - (3) Affects: legacy_plugin.
   - (4) Checked: cm_AddSharedTexture, r_Bind/Unbind, r_LoadSystemTexture, the d3d/soft texture views and a Surface+0x48 chain scan.
   - (5) Next step: an all-image xref of `[SharedTexture+0]` through the typed views, or a runtime watchpoint.
   - (6) Does not block. Rule: never write it.
2. **NF_IN / NF_OUT bit assignment.**
   - (1) Unknown: which of bit 0 / bit 1 is the "in" sentinel. The engine reconstruction says IN=1, OUT=2; the D renderer says OUT=1, IN=2.
   - (2) Why it matters: point-in-solid tests.
   - (3) Affects: classic (only if a renderer does its own solid tests; d3d only needs `flags & 3`).
   - (4) Checked: `impl_common.cpp:533`, de_objects static nodes (dynamically initialised in .bss; no static data found).
   - (5) Next step: disassemble the `_g_InNode` dynamic initializer (Server `__sti` for de_objects) for `mov [node],1`.
   - (6) Does not block.
3. **ModelFace bytes +6..+8 and ModelVertex +0x18/+0x1a.**
   - (1) Unknown: the semantics (packed normal? LOD remap?).
   - (2) Why it matters: LOD collapse and face normals.
   - (3) Affects: classic (LOD parity), rt/pt (normals).
   - (4) Checked: the model_LoadGeometry views and D model_draw.d.
   - (5) Next step: read d3d model LOD code (the `d3d_model_*` units) for +6/+0x18 users.
   - (6) Does not block classic drawing at LOD 0.
4. **Model per-face UV stride.** CLOSED during this audit: 0x18 per face (STRICT model_LoadGeometry 0x369d3 `lea eax,[eax+eax*2]; shl eax,3`).
5. **RenderContext d3d.ren internals beyond +0x0c.**
   - (1) Unknown: the rest of the layout.
   - (2) It is renderer-private.
   - (3) Affects: none for a new renderer.
   - (4)–(6) Not needed; does not block.
6. **MainWorld +0x98, +0xbc..+0xc4, Leaf +0x28, WorldPoly +0x14/+0x1c.**
   - (1) Unknown: their roles.
   - (2) Why it matters: completeness only.
   - (3) Affects: x64 (struct mirroring).
   - (4) Checked: the loader views.
   - (5) Next step: STRICT loader inspection.
   - (6) Does not block (no renderer read found).
7. **x64 note.** Every pointer field above is 4 bytes. The engine-built structures (SceneDesc, BlitRequest, SharedTexture, WorldPoly vertices, DLink and so on) cannot be shared by layout with a 64-bit renderer. A native x64 port must re-declare them with its own offsets and must not rely on these numbers beyond the legacy plugin.
