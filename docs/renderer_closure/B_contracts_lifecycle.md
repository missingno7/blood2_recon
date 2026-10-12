# B. Renderer contracts, ownership and lifecycle (Blood II 2.1, LT1)

> Published 2026-10-12 from the renderer knowledge-closure pass. The coordinator adjudications X1..X4 in
> [../renderer_closure.md](../renderer_closure.md) take precedence over this section where they differ; corrected
> statements are marked "[X#]". Paths under `build/` name local scratch scanners and are not tracked.

Section `B_contracts_lifecycle`. Scope: call semantics, call timing, ownership and lifecycle of the 34 renderer
slots and 13 engine callbacks in `RenderStruct`. Exact struct layouts and raw signatures/arg widths belong to the
companion layout section; names here follow `docs/seed_pass/renderer_port_abi.md` (abbreviated "ABI").

Evidence labels: STRICT, RELEASED, NATIVE, CROSS_VERSION, WRITTEN_UNPROVEN (WU), BEHAVIORAL, SIBLING_HYPOTHESIS,
INFERENCE. "C:" means Client.exe RVA and "D:" means d3d.ren RVA; "S:" means soft.ren RVA. STRICT means the
cited function is EXACT_MATCH in `recon/state/<image>.tsv`, so its reconstructed source is proof for that function.
Nothing in this section was observed at runtime. No BEHAVIORAL claims are made.

Scratch scanners (reproducible, read-only) live in `build/claude-1012/rclose/scratch_B_contracts_lifecycle/`:
- `gscan.py` lists every absolute reference to g_Render in Client.exe. Output: `grender_refs.txt`.
- `ptrscan.py` covers the secondary RenderStruct pointers.
- `callscan.py` finds callers.
- `renscan.py` lists RenderStruct accesses in d3d.ren and soft.ren. Outputs: `d3d_gstruct.txt` and `soft_gstruct.txt`.

## B.0 Global facts

| Fact | Evidence |
|---|---|
| The engine `g_Render` is the static RenderStruct at C:0x491158 (VA). Its slot addresses are 0x4911a8 (+0x50) .. 0x49122c (+0xd4). | NATIVE C:0x44e65 `mov edi,0x491158` (STRICT r_InitRenderStruct) |
| The engine keeps two more copies of `&g_Render`. `g_pCisRenderStruct` (C:0x48f8f0) is set by cis_RendererIsHere C:0xdb44 and cleared by cis_RendererGoingAway C:0xde05. The console copy (C:0x48fc70) is set by con_Init C:0x163a1 and used only as an "is a renderer present" test in con_Draw C:0x167e6. Every 2D surface slot (+0xa4..+0xc8) is called through `g_pCisRenderStruct`. Every other slot is called through absolute `[0x4911xx]`. | STRICT cis_RendererIsHere / cis_RendererGoingAway / con_Init; NATIVE scans |
| The renderer keeps its own pointer: d3d `g_pStruct` at VA 0x10052cc4, soft at VA 0x1003bb64. RenderDLLSetup stores it first. | STRICT D:0x15ed0 `_RenderDLLSetup`; NATIVE S:0x4444 |
| **One engine thread.** Client.exe's only `CreateThread` is in CSoundMgr::Init C:0x610bc (sound streaming). d3d.ren and soft.ren import no thread APIs (only CRT critical sections). All slot calls come from the main loop or from MainWndProc, and MainWndProc runs on the same thread because the window belongs to it. The renderers call callbacks only synchronously, from inside slot calls. | NATIVE import tables and call scan; STRICT CSoundMgr::Init |
| **Reentrancy.** There are three engine guards. `m_bInitializingRenderer` makes a nested r_InitRender return DE_OK. `g_Render.m_bInitted` (+0x3c) is cleared only at the very end of r_TermRender. `CClientMgr::m_bRendering` blocks a nested cm_Render. Nothing guards against r_TermRender running while a renderer slot is on the stack (see B.3.4). | STRICT r_InitRender C:0x45230, r_TermRender C:0x45650, cm_Render C:0xfb40 |
| **Engine-imposed preconditions.** Every ClientDE render entry first tests `m_bInitted`; if it is clear the call returns DE_NOTINITIALIZED (0x49). ci_Start3D additionally requires `!IsIn3D()` (otherwise error 0x4a). RenderCamera, RenderObjects, Start/EndOptimized2D and End3D require `IsIn3D()` (otherwise error 0x4b). ClearScreen and FlipScreen require only `m_bInitted`. | STRICT ci_Start3D C:0x7800, ci_RenderCamera C:0x7890, ci_RenderObjects C:0x7970, ci_StartOptimized2D C:0x7aa0, ci_EndOptimized2D C:0x7b30, ci_End3D C:0x7bc0, ci_ClearScreen C:0x76f0, ci_FlipScreen C:0x7690 |
| The released API states the frame grammar: "You must be in a Start3D()/End3D() block in order to render" and "You must be in a StartOptimized2D()/EndOptimized2D() block to draw any optimized 2D surfaces". | RELEASED `client_de.h:168,181` |

## B.1 Engine callbacks (+0x00..+0x30)

r_InitRenderStruct installs all 13 callbacks again on every full or soft reset (STRICT C:0x44e6c..0x44ee4). They are
therefore valid inside RenderDLLSetup and Init. All are cdecl and called synchronously on the engine thread.

| Off | ABI name -> Client function | Semantics (input, output, ownership, side effects) | Renderer call sites (d3d / soft) | Evidence |
|---|---|---|---|---|
| +0x00 | GetAttachmentObject -> `r_ProcessAttachment` C:0x44450 | `(DObject *parent, Attachment *att) -> DObject *child`. Looks up the child by ID with cm_FindObject (C:0x2450, STRICT); returns NULL if the child is gone. Computes the socket or offset transform (the model-node transform comes from ic_SetupModelNodeTransform C:0x28a40). **It then moves and rotates the child in the engine world.** cm_MoveObject C:0x26b0 relinks the child into the BSP, so the engine mutates objects and BSP links while RenderScene's visibility walk is running. The returned pointer is engine-owned and valid for the current frame only. | D: r_ProcessObjectAttachments 0x3f3a4, r_TagLeafObjects 0x3f583, r_DrawBspPrepass 0x3f8e2, r_VLTagPolies 0x4047c (all STRICT); S: one site | WU C:0x44450 (UNPROVEN; the callees are NATIVE `call` targets at C:0x44471/0x444b0/0x4459e); STRICT renderer callers |
| +0x04 | GetTexture -> `r_GetTexture` C:0x44ef0 | `(SharedTexture*, int *pEvicted or NULL) -> TextureData*`. If already loaded: an MRU touch. Otherwise r_LoadSystemTexture C:0x44f70 runs: opens the file, `dtx_Create(..., g_Render.m_PaletteList)`, evicts LRU entries until it fits under the 10,000,000-byte cap (`sc_Init` in r_InitRender), links the entry, and sets SharedTexture+0x04. Returns NULL if there is no file, the load fails, or it cannot fit. **Any GetTexture may evict and free a different TextureData.** Treat a TextureData* as valid only until the next GetTexture or FreeTexture, palette deletion, UnbindTexture, or renderer term. | D: d3d_LoadTexture 0x22076, d3d_SetMasterPalette 0x22586, d3d_RenderScene (cloud map) 0x19b39 (STRICT); S: 1 site | STRICT C:0x44ef0, 0x44f70, 0x450e0 |
| +0x08 | FreeTexture -> `r_FreeTexture` C:0x45130 | `(SharedTexture*)`: if +0x04 is set, unloads the TextureData (r_UnloadSystemTexture: +0x04=0, unlink, dfree). | D: d3d_LoadTexture 0x220bd, d3d_SetMasterPalette 0x225ab (failure path only), RenderScene cloud map (STRICT) | STRICT |
| +0x0c | DLinkToPalette -> C:0x45150 | `(DLink*) -> link->m_pData`. **Never called by d3d.ren or soft.ren** (register-tracking scan). | none | STRICT C:0x45150; NATIVE scan (heuristic) |
| +0x10 | GetPaletteColours -> C:0x45160 | `(DEPalette*) -> &pal->m_Colors` (+0x18), or NULL for a NULL palette. Engine-owned and read-only. | D: d3d_GetPaletteData 0x1ff91/0x20264, d3d_CreateAndLoadTexture 0x2104a/0x21061 (STRICT) | STRICT |
| +0x14 / +0x18 | Get/SetPaletteUnknown -> C:0x45170 / 0x45180 | Read and write the renderer's private slot `DEPalette+0x0c`. The engine never interprets it. | D: d3d_GetPaletteData, d3d_FreePaletteData 0x2044d (writes 0), d3d_QueryDeletePalette 0x2253d, d3d_TermTextures 0x2197f (STRICT) | STRICT |
| +0x1c | RunConsoleString -> C:0x45190 | Runs an arbitrary client console command (`cc_HandleCommand`). **Hazard:** this can reach RestartRender, RenderDLL or SetRenderMode-type commands, which unload the calling renderer (INFERENCE). | D: d3d_CreateConsoleVariables 0x1656b (Init only, STRICT) | STRICT |
| +0x20 | CPrint -> `r_ConsolePrint` C:0x451b0 | printf to the console. Formats with an **unbounded vsprintf into a 0x12c-byte (300) stack buffer** (NATIVE `sub esp,0x12c`). Messages must stay under 300 bytes. | D: 50 sites | STRICT |
| +0x24 | GetConsoleVar -> `ci_GetConsoleVar` C:0x451f0 | `cc_FindConsoleVar(&g_ClientConsoleState, name)`; NULL if the variable is absent. The handle is engine-owned and stable while the console exists. | D: Init, d3d_IsNullRenderOn, d3d_CreateConsoleVariables, d3d_IsConsoleVarString | STRICT |
| +0x28 | GetVarValueFloat -> `r_GetParameterValueFloat` C:0x45210 | `var ? var->floatVal : 0.0f`. | D: d3d_ReadConsoleVariables (called every frame from r_InitFrame) | STRICT |
| +0x2c | GetVarValueString -> `ci_GetVarValueString` C:0x8ec0 | `var ? var->+0x14 : NULL`. Engine-owned string, valid until the variable is reassigned. | D: Init, d3d_IsConsoleVarString | STRICT |
| +0x30 | "UnknownFunc_5" -> C:0x4480 | Empty function (folded with many empty bodies). d3d calls it before each of the 9 queue groups. | D: d3d_FlushObjectQueues 0x29d86..0x29df3 (STRICT); soft: none | STRICT C:0x4480 (`cm_MemoryCleanup`, `cis_DeleteColor`, ... share it) |

## B.2 Renderer slots (+0x50..+0xd4)

The d3d implementation RVAs come from RenderDLLSetup (STRICT D:0x15ed0). "Guard" is what the engine checks before
the call. "Ret" says how the engine uses the result. All engine call sites are in Client.exe.

| Off | Slot (d3d RVA) | Engine call sites (C:) and guard | Args, ownership and lifetime | Ret use | d3d behaviour and failure notes | Evidence |
|---|---|---|---|---|---|---|
| +0x50 | Init 0x16010 (WU) | r_InitRender 0x4538a. Guard: the DLL was just loaded and RenderDLLSetup has run. m_Width/m_Height were set from the mode (0x45371/0x45383). m_bInitted=0. **m_PaletteList is still NULL** (it is created afterwards, at 0x45405). | `RenderStructInit*` on the engine stack holds an RMode copy and the HWND. The renderer may write `m_Mode.m_InternalName/m_Description` (d3d strncpy). The engine then copies `init.m_Mode` into `g_RMode` and runs `carddesc <name>`. The renderer may rescale m_Width/m_Height (D:0x163e1; soft `pixeldouble`). | `!=0` fails: FreeLibrary **without Term**, DE_ERRORLOADINGRENDERDLL | Must clean up after itself on failure (d3d calls d3d_Term). Must not call GetTexture (no palette manager yet; INFERENCE). | STRICT r_InitRender; WU d3d_Init (`common_init.cpp:201`); NATIVE D:0x163ce..0x163e1 |
| +0x54 | Term 0x15be0 | r_TermRender 0x456ed only, if `m_hRenderDLL`. FreeLibrary follows immediately. Before Term the engine has already: backed up and deleted every cis RSurface, called UnbindTexture for every SharedTexture, and called DeleteContext for every bound world. | none | - | Releases DirectDraw and textures (d3d_FreeDevice -> d3d_TermTextures clears SharedTexture+0x08 and DEPalette+0x0c), restores the display mode. **Never called on any r_InitRender failure path.** | STRICT both |
| +0x58 | SetSoftSky 0x1d170 | r_InitRender 0x4553d (unconditional, last bind step); con_SoftSky 0x17a5a (if m_bInitted) | `SharedTexture**` = `&ClientMgr->m_SoftSky[6]` (C+0x101C). The array is engine-owned and its address is stable. Contents are rewritten by `SoftSky` before the call. Entries may be NULL. | - | Empty in d3d (folded with d3d_NullPreFrameCallback); used by soft.ren. | STRICT |
| +0x5c | BindTexture 0x22430 | Only via r_BindTexture 0x45795, which **first writes SharedTexture+0x08=0 and +0x04=0**, then calls the slot only if m_bInitted. Reached from cm_AddSharedTexture (new texture, or +0x08==0), cm_BindUnboundTextures (world load, +0x08==0), and BindSharedTextures (r_InitRender, RebindTextures, cm_SetMasterPalette). | `SharedTexture*`, engine-owned (StructBank). Valid until UnbindTexture for the same pointer. | - | Loads immediately: GetTexture, then convert and upload, then FreeTexture. Sets +0x08 = RTexture. On failure +0x08 stays 0, and the next cm_BindUnboundTextures retries. | STRICT C:0x45780, D:0x22430/0x22030/0x20fb0 |
| +0x60 | UnbindTexture 0x22450 | r_UnbindTexture 0x457af (if m_bInitted). Afterwards the engine unloads the TextureData and sets +0x04=0. **It does not clear +0x08.** Reached from cm_FreeSharedTexture (the struct is then `sb_Free`d), UnbindSharedTextures (r_TermRender, RebindTextures, SetMasterPalette). | `SharedTexture*`. After return, the pointer may be freed. | - | Frees the RTexture chain and clears +0x08 (d3d_FreeTexture D:0x21d70). | STRICT both |
| +0x64 | QueryDeletePalette 0x22530 | r_DeletePalette 0x457ef (if m_bInitted). Reached only from r_DeletePalettes, which DoLoadWorld C:0x10f30 calls when the world file changes. | `DEPalette*`, engine-owned. | **Byte test (`test al,al` C:0x457f8).** Non-zero: the engine runs pal_DeletePalette and unloads every cached TextureData with that palette. 0: the palette is kept. | Returns 0 for the master palette's data. Otherwise frees PaletteData and clears +0x0c, then returns 1. | STRICT both |
| +0x68 | SetMasterPalette 0x22560 | cm_SetMasterPalette 0x10224 (slot null-checked), bracketed by UnbindSharedTextures and BindSharedTextures. With NULL: called even if not initted, but only if the slot is non-null. r_InitRender 0x4541f (null-checked, before m_bInitted=1 and before the cis restore; result ignored). | `SharedTexture*` (the palette texture) or NULL. | Byte test (C:0x1022d). Success sets ClientMgr+0x1018 = tex. | Calls GetTexture and **keeps** that TextureData cached (no FreeTexture on success); builds the master PaletteData. | STRICT both |
| +0x6c | CreateContext 0x1d1a0 | CClientShell::BindWorlds 0x115e1, only if m_bInitted, for each shell world whose MainWorld+0xc8 == 0. The call comes after `w_ReadLightmapData(world, stream)` if the world has a stream. Callers: DoLoadWorld (after the world loads, **before** SetPolyTexturePointers and cm_BindUnboundTextures), and r_InitRender (after m_bInitted=1 and OnEvent 5). | `RenderContextInit*` is an engine **stack** slot `{MainWorld*}`; copy it. The MainWorld is engine-owned (it is the server's world in a local game). | Stored in MainWorld+0xc8. NULL makes BindWorlds return FALSE. DoLoadWorld then fails with DE_ERRORBINDINGWORLD. **r_InitRender ignores it**: BindClientShellWorlds C:0xec10 always returns 1. | Pages all lightmaps in. A page-in failure prints a warning and disables lightmapping; the context is still returned. | STRICT C:0x115a0/0xec10/0x10db0, D:0x1d1a0 |
| +0x70 | DeleteContext 0x1cea0 | CClientShell::UnbindWorlds 0x11647, for each world with a context; then MainWorld+0xc8=0. Not guarded by m_bInitted, but +0xc8 is only non-zero while a renderer is up. Callers: CloseWorlds (world unload, before w_DestroyWorld), and r_TermRender (before Term). | `RenderContext*`, renderer-owned. **w_FreeLightmapData has already run** (lightmap sources freed). The MainWorld and its BSPs are still alive. | - | Frees the pages and m_TextureMemory share, and clears WorldPoly+0x2c in the main and world-model BSPs. | STRICT both |
| +0x74 | Clear 0x19650 | ci_ClearScreen 0x77ed (m_bInitted only; legal inside or outside 3D) | `LTRect*` on the engine stack, clamped to [0,m_Width]x[0,m_Height]; NULL is turned into a full-screen rect. Flags: CLEARSCREEN_SCREEN 1, CLEARSCREEN_RENDER 2. Bit 0 is forced when `ForceClear` is set. | - | Viewport clear | STRICT; RELEASED `de_codes.h:116` |
| +0x78 | Start3D 0x1d0e0 | ci_Start3D 0x7882; guard m_bInitted and `!IsIn3D()` | - | **Ignored** | BeginScene. On failure (for example a lost surface) g_bIn3D stays 0, so IsIn3D reports 0 and the engine rejects the RenderCamera, 2D and End3D calls of that frame. | STRICT |
| +0x7c | End3D 0x1d120 | ci_End3D 0x7c42; guard IsIn3D | - | Ignored | EndScene; no surface-loss handling | STRICT |
| +0x80 | IsIn3D 0x1d160 | ci_Start3D/RenderCamera/RenderObjects/Start/EndOptimized2D/End3D (after the m_bInitted test) | - | **Byte** (`test al,al`) | Must report the real scene state. The engine keeps no copy. | STRICT |
| +0x84 / +0x88 | Start/EndOptimized2D 0x1e7f0 / 0x1e8c0 | ci_StartOptimized2D 0x7b22 / ci_EndOptimized2D 0x7bb2; guard IsIn3D | - | Ignored | Need g_bIn3D | STRICT |
| +0x8c | IsInOptimized2D 0x1e980 | **Never called by Client.exe** (no reference to 0x4911e4 anywhere in the file) | - | - | - | NATIVE (absence) |
| +0x90 | RenderScene 0x19970 | cm_Render 0xfe34. Guards: m_bInitted and `!m_bRendering`; the engine sets m_bRendering around the call. Callers: ci_RenderCamera (DRAWMODE_NORMAL, OT_CAMERA required, IsIn3D) and ci_RenderObjects (DRAWMODE_OBJECTLIST). | `SceneDesc*` on the engine **stack**; the sky object array is on the stack too; the object list belongs to the caller. All are valid only during the call. Context = MainWorld+0xc8 (may be NULL). | **Ignored** | Returns 0 early if not in 3D, in optimized 2D, or (normal mode) the context is NULL. Calls GetTexture/FreeTexture (lazy texture loads), GetAttachmentObject, console reads, the game model hook and CPrint during the frame. | STRICT both |
| +0x94 | RenderCommand 0x1cfb0 | con_RenderCommand 0x176b3 (console `RenderCommand`). **No m_bInitted guard**: native tests `&g_Render`, which is always non-null. | `argc, argv` are engine console tokens | - | LISTDEVICES / LISTTEXTUREFORMATS / LISTDEVICECAPS / FREETEXTURES. FREETEXTURES clears +0x08 on every texture; the next draw reloads lazily. | NATIVE C:0x176a0..0x176b3 (fn UNPROVEN); STRICT D |
| +0x98 | GetHook 0x15aa0 | vid_StartVideo 0x1d619/0x1d629 (m_bInitted). Asks for "LPDIRECTDRAW" then "BACKBUFFER"; both must be non-null or the video is skipped. | name string | `IDirectDraw*` / `IDirectDrawSurface4*`. vid_UpdateVideo then calls COM methods on them directly (vtable +0x64/+0x80/+0x14/+0x1c, which matches surface Lock/Unlock/Blt/BltFast). | d3d returns g_pDirectDraw / g_pOffscreen | NATIVE (fns UNPROVEN); STRICT D:0x15aa0; INFERENCE (vtable identity) |
| +0x9c | SwapBuffers 0x1f430 | CClientMgr::ShowDrawSurface 0xf1c9 (from ci_FlipScreen; m_bInitted). MaybeDrawConsole 0xe0a7 (tail jump; console up and initted). | - | - | Flip or Blt; **no lost-surface handling**; results ignored | STRICT both |
| +0xa0 | GetInfoFlags 0x1d0d0 | **Never called by Client.exe** | - | - | returns 0 | NATIVE (absence) |
| +0xa4 | GetBufferFormat 0x1f420 | cis_RendererIsHere 0xdb5b (picks the 555 or 565 shifts), cis_BackupSurface 0xde69 (`==1` means 555), cis draw paths, vid_UpdateVideo 0x1d9de | - | 1 = 5-5-5, otherwise 5-6-5. Must be constant per instance. Restored surfaces are converted when it changes. | | STRICT cis_RendererIsHere / cis_BackupSurface |
| +0xa8 | CreateSurface 0x1ed10 | cis_InternalCreateSurface 0xb0c1 (1..5000 per side, needs g_pCisRenderStruct), cis_RestoreSurface 0xdc29 | `w, h` | NULL means failure. The handle is stored in CisSurface+0x0c. | System-memory DDraw surface | STRICT C:0xb080 |
| +0xac | DeleteSurface 0x1ee30 | cis_DeleteSurfaceBuffer 0xb512, reached from cis_DeleteSurface, **cis_BackupSurface (renderer going away)** and cis_Term | RSurface | - | | STRICT |
| +0xb0 | GetSurfaceInfo 0x1ee60 | after Create and Restore | outputs w, h, pitch in bytes | **pitch>>1 is cached permanently** in CisSurface+0x18 | The pitch must not change for the surface's lifetime | STRICT C:0xb080 |
| +0xb4 / +0xb8 | Lock/UnlockSurface 0x1ee90 / 0x1eee0 | All cis CPU 2D paths, cis_BackupSurface, cis_RestoreSurface | RSurface | A 16-bit pixel pointer. NULL during backup aborts r_TermRender(...,1) (see B.3.2). | Lock does **not** invalidate optimized tiles | STRICT cis_BackupSurface; STRICT D |
| +0xbc | OptimizeSurface 0x1e3a0 (WU) | cis_OptimizeSurface 0xbde8 (only if the cis RenderStruct is initted), cis_RestoreSurface 0xddea | RSurface and a 16-bit transparent colour, or 0xffffffff for none | DBOOL is converted to LT_OK/LT_ERROR | "You need to call OptimizeSurface each time you change its contents" is the **only content-change signal** | RELEASED `client_de.h:515`; NATIVE call sites |
| +0xc0 | UnoptimizeSurface 0x1e320 | cis_UnoptimizeSurface 0xbe5b | RSurface | - | Destroys the tiles | STRICT both |
| +0xc4 / +0xc8 | Lock/UnlockScreen 0x1ef00 / 0x1efa0 | cis paths when the target is the screen surface. The helper always passes (0,0,W,H). | output pointer and pitch | BOOL | Locks the back buffer (DDLOCK_WAIT). Fails if it is already locked. **The engine writes 16-bit pixels straight into the frame.** | STRICT D; NATIVE C cis callers |
| +0xcc | BlitToScreen 0x1f0f0 | cis_DoDrawSurfaceToSurface 0xc289 and cis_InternalScaleSurfaceToSurface 0xcbde..: only if the destination is the screen surface, the draw function is opaque or transparent, and **the slot is non-null** | `BlitRequest*` on the engine stack. Rects are on the stack. TransparentColor is masked & 0xffff. Options bit 0 means transparent. | - | Uses textured quads if In3D && InOptimized2D && the surface has tiles; otherwise a DDraw Blt with EndScene/BeginScene around it | STRICT C:0xcae0, D:0x1f0f0 |
| +0xd0 | MakeScreenShot 0x1f140 | MainWndProc WM_KEYUP VK_F8 0x3985. **No m_bInitted or null check** (native tests `&g_Render`). | filename = first free `<SSFile><n>.bmp` with n < 3000; engine stack buffer | - | Writes a BMP | NATIVE C:0x3916..0x3985 (fn UNPROVEN); STRICT D |
| +0xd4 | ReadConsoleVariables 0x16590 | CClientMgr::BindSharedTextures 0xec57 (m_bInitted and slot non-null), so it runs at init, rebind and master-palette change | - | - | d3d also re-reads every frame (r_InitFrame) | STRICT |

Engine data fields (owner and writer):
- +0x34/+0x38 width and height: written by the engine before Init. The renderer may rescale them inside Init.
- +0x3c m_bInitted: engine only; no renderer access found.
- +0x40/+0x44 scene texture and lightmap bytes: the renderer zeroes them each RenderScene (D:0x19f79/0x19f6d) and adds per bind.
- +0x48 total texture memory: covers textures **and lightmap pages** (add at D:0x36b82, subtract at D:0x376d0).
- +0x4c 8-bit texture memory.
- +0xd8: no Client reference at all.
- +0xdc env map and +0xe0 pans: engine-written, and they **survive the soft reset**.
- +0x108 DLL handle and +0x10c palette manager: engine.

All of these are NATIVE scans of STRICT functions.

## B.3 Lifecycle

### B.3.1 Discovery and first start
1. `dsi_GetRenderModes` C:0x21b60 (STRICT) runs `_findfirst("*.ren")` in the CWD. For every file it calls `dsi_GetDLLModes` C:0x21bd0 (STRICT):
   - **LoadLibrary** on the file. Its DllMain runs. No RenderDLLSetup, no Init, no callbacks.
   - `GetSupportedModes()`.
   - Each RMode (0x1a4 bytes) is copied, then `m_RenderDLL` is overwritten with the file name (strncpy, 199 bytes).
   - `FreeModeList`, then `FreeLibrary`.

   It is reached only through ClientDE::GetRenderModes (ci_Init stores it at C:0x6e6d).
   If the same .ren is currently loaded as the active renderer, LoadLibrary returns the *live* module. GetSupportedModes then runs inside the active instance (d3d re-enumerates and frees its device list). This rests on INFERENCE (Win32 refcount semantics). Whether the game calls GetRenderModes while a renderer is up is OPEN (B-O3).
2. The engine never starts a renderer by itself. `_GetRModeFromConsoleVariables` (`renderdll` default "d3d.ren", `carddesc`, screen size, BitDepth 16) is passed to the shell's `OnEngineInitialized`. The shell then calls ClientDE::SetRenderMode -> `dsi_SetRenderMode` C:0x21cd0 (STRICT). This is RELEASED in `clientshell_de.h:30` ("You must call SetRenderMode") and is STRICT in `ClientMgr.cpp:337/476`.

### B.3.2 r_InitRender C:0x45230 (STRICT): exact order
| # | Step | RVA |
|---|---|---|
| 1 | Reentrancy guard `g_ClientGlob.m_bInitializingRenderer` (if already set: return DE_OK), then set it | - |
| 2 | `r_TermRender(mgr, 0)` (surface-backup failure ignored) | 0x4525b |
| 3 | `ShowWindow(hWnd, SW_RESTORE)`, which can dispatch window messages synchronously; `sc_Init(&g_SysCache, 10000000)` | - |
| 4 | `LoadLibrary(mode->m_RenderDLL)`, the RMode at +1 (`lea esi,[ebp+1]`), then `GetProcAddress("RenderDLLSetup")` | 0x452b7/0x452bb |
| 5 | `RenderDLLSetup(&g_Render)`; set m_Width/m_Height | 0x45361, 0x45371, 0x45383 |
| 6 | `Init(&init)`. Non-zero: FreeLibrary, error (no Term) | 0x4538a |
| 7 | `InitConsole()` (con_Init with &g_Render) | 0x453fb |
| 8 | `m_PaletteList = pal_CreatePalMgr()` | 0x45405 |
| 9 | If there is a master palette and the slot is set: `SetMasterPalette(master)` (result ignored) | 0x4541f |
| 10 | `cis_RendererIsHere(&g_Render)`: GetBufferFormat, then for every surface CreateSurface, GetSurfaceInfo, LockSurface, copy (555/565 conversion), UnlockSurface, OptimizeSurface if it was optimized. Failure: FreeLibrary **without Term**, DE_UNABLETORESTOREVIDEO. | 0x45424 |
| 11 | `m_bInitted = 1` | 0x4549f |
| 12 | Shell `OnEvent(LTEVENT_RENDERALMOSTINITTED=5)`. The game may draw a loading screen now (Start3D/Clear/2D/Flip), **before any world context or texture binding**. | RELEASED `de_codes.h:61` |
| 13 | `BindClientShellWorlds()`, which runs CreateContext per world. The result is ignored because the wrapper always returns 1. | 0x454bb |
| 14 | `SetFocus(hWnd)`; `BindSharedTextures()`: ReadConsoleVariables, then BindTexture for **every** SharedTexture | 0x45531 |
| 15 | `SetSoftSky(mgr->m_SoftSky)` | 0x4553d |
| 16 | `g_RMode = init.m_Mode` (including the renderer's written device names); console `carddesc/renderdll/screenwidth/screenheight`; con_LoadBackground; `OnEvent(LTEVENT_RENDERINIT=3)` | - |

### B.3.3 r_TermRender C:0x45650 (STRICT): exact order
| # | Step | RVA |
|---|---|---|
| 0 | If `!m_bInitted`: return DE_OK. This is the only guard. | 0x45650 |
| 1 | Shell `OnEvent(LTEVENT_RENDERTERM=4)` while the renderer is still fully alive | 0x45671 |
| 2 | `vid_StopVideo()` | 0x45677 |
| 3 | `cis_RendererGoingAway()` backs up every RSurface (GetBufferFormat, LockSurface, copy, UnlockSurface, **DeleteSurface**) and sets `g_pCisRenderStruct = NULL`. If the backup fails and the argument is 1: return DE_UNABLETORESTOREVIDEO. The renderer then **stays loaded with m_bInitted=1**, but cis has dropped its pointer. | 0x4567c..0x456ce |
| 4 | TermConsole; `UnbindSharedTextures` (UnbindTexture plus engine unload per texture); `UnbindClientShellWorlds` (w_FreeLightmapData, DeleteContext, +0xc8=0) | 0x456d1/0x456d8/0x456df |
| 5 | `Term()`, then `FreeLibrary(m_hRenderDLL)`, then `m_hRenderDLL = 0` | 0x456ed/0x456fa/0x45700 |
| 6 | Unload every remaining system-cache TextureData, for example the master palette's | 0x4570a |
| 7 | `pal_DestroyPalMgr(m_PaletteList)`, `m_PaletteList = 0`. **Every DEPalette dies with the renderer instance.** | 0x45739/0x45741 |
| 8 | `ClipCursor(NULL)` unless NullRender; `m_bInitted = 0`; `r_InitRenderStruct(0)` (soft reset) | 0x45756/0x4575e/0x45768 |

Callers:
- argument 1: MainWndProc focus loss C:0x3b29, dsi_SetRenderMode 0x21ce0, dsi_ShutdownRender 0x21e4a, con_RestartRender 0x17710, con_ResizeScreen 0x177b5.
- argument 0: r_InitRender 0x4525b.
- argument 2: RunClientApp exit message C:0x3518.
- `~CClientMgr` 0xf791 and `cm_ProcessError` 0x1e3b.

### B.3.4 Full and soft reset
`r_InitRenderStruct(int)` C:0x44e50 (STRICT) runs `rep stosd`:
- **0x42 dwords (0x108 bytes)** when the argument is non-zero. Only `CClientMgr::Init` C:0xe0c2 does this (`push 1`), once at startup.
- **0x36 dwords (0xd8 bytes)** when the argument is 0, at the end of every r_TermRender.

Then it reinstalls the 13 callbacks.

The soft reset clears all 34 slots, width/height, m_bInitted and the four memory counters. It preserves:
- +0xd8 (unused);
- **+0xdc env map** and **+0xe0 global pans**: SharedTexture pointers the engine keeps across renderer instances;
- +0x108/+0x10c, which are already 0 at that point.

After a *failed* r_InitRender no reset runs. The slots keep pointing into the freed DLL until the next RenderDLLSetup. Engine callers guarded by m_bInitted are safe. The unguarded ones (`RenderCommand`, F8 `MakeScreenShot`) would jump through stale or NULL slots whenever no renderer is up. This is an engine hazard: a plugin cannot fix it (INFERENCE from STRICT and NATIVE).

### B.3.5 Focus loss and Alt+Tab (MainWndProc C:0x3700, UNPROVEN fn; instructions NATIVE)
WM_ACTIVATEAPP is handled only if `!g_bNullRender` (C:0x49029c) and `!m_bDialogUp` (C:0x48ee0c) (C:0x3a53/0x3a5f).

- **Deactivate** (C:0x3b15..0x3b68):
  - `OutputDebugString("Losing focus.. shutting down renderer.")`;
  - **`r_TermRender(mgr, 1)` synchronously**;
  - ClearInput; `m_bLostFocus=1`; `m_bClientActive=0`;
  - releases the digital sound handle unless the app is closing.
- **Activate** (C:0x3a78..0x3afc):
  - if `m_bLostFocus && !m_bRendererShutdown` (C:0x48ee10): `r_InitRender(mgr, &g_RMode)` (C:0x3a9f). On failure: dsi_OnClientShutdown with DE_UNABLETORESTOREVIDEO;
  - reacquires sound; ClearInput; `m_bLostFocus=0`; `m_bClientActive=1`.

Consequences:
- **Every Alt+Tab is a full renderer restart.**
  - On the way out: Term and FreeLibrary.
  - On the way back: LoadLibrary, RenderDLLSetup, Init, surface restore, CreateContext with full lightmap re-page, ReadConsoleVariables, BindTexture of every SharedTexture (all reloaded from disk), and SetSoftSky.
- All renderer statics are lost, because the DLL is unmapped and its data re-initialised from the image.
- **D-renderer finding verified natively.** `doc/renderer_compatibility.md` says MainWndProc calls r_TermRender synchronously and the DLL is unloaded with wrapper code on the stack. That is correct. Any renderer frame that is on the stack when MainWndProc runs is unmapped before it returns. This covers a forwarding or subclassing wndproc, or a renderer API that pumps sent messages during a slot call while m_bInitted=1. Additional native facts:
  1. The only guard in r_TermRender is m_bInitted. **During Init it is still 0, so a nested deactivate is a no-op.** The handler still sets m_bLostFocus=1, though, which forces a restart on the next activate (INFERENCE).
  2. m_bInitted is cleared only after FreeLibrary (C:0x4575e). A sent WM_ACTIVATEAPP(FALSE) arriving *inside* Term, for example from RestoreDisplayMode or SetCooperativeLevel, re-enters r_TermRender, calls Term a second time, and **FreeLibrary drops the refcount to zero under the outer Term** (INFERENCE from STRICT and NATIVE order).
  3. d3d.ren itself does not subclass. It imports neither SetWindowLong nor CallWindowProc, only SetWindowPos (NATIVE import table).

  Safe options for a new plugin:
  - do not subclass;
  - or pin the module (`GetModuleHandleEx(..._PIN)`) so FreeLibrary never unmaps it, keep a persistent core outside the per-instance state, and unhook the window procedure in Term;
  - or, like the D renderer's `d_Background 1`, swallow WM_ACTIVATEAPP(FALSE) so the engine never tears down. That is an extension and changes behaviour.

### B.3.6 Mode switches
- **SetRenderMode.** `dsi_SetRenderMode` (STRICT) runs `r_TermRender(...,1)`; if that fails, the client shuts down. It then saves the old `g_RMode`.
  - It calls `r_InitRender(new)`.
  - If that fails, it calls `r_InitRender(old)`. If the old mode also fails: DE_UNABLETORESTOREVIDEO; otherwise: LT_KEPTSAMEMODE.
  - On success it sets `m_bRendererShutdown=0`.
- **ShutdownRender.** `dsi_ShutdownRender` runs `r_TermRender(...,1)`, optionally minimizes or hides the window, and sets `m_bRendererShutdown=1`. Focus regain then does *not* reinit.
- **Console commands.** `con_RestartRender` and `con_ResizeScreen` (STRICT) run Term followed by cm_StartRenderFromGlobals, i.e. r_InitRender from the console variables.

Every switch, including a same-DLL resize, is a full unload and reload.

### B.3.7 Failure and recovery paths
| Failure | Engine reaction | Renderer state afterwards | Evidence |
|---|---|---|---|
| LoadLibrary or GetProcAddress fails | error | not loaded | STRICT r_InitRender |
| Init != 0 | FreeLibrary without Term | the renderer must have cleaned up | STRICT |
| cis restore fails (CreateSurface or LockSurface NULL) | FreeLibrary without Term | **leaks device, display mode and textures**; the palette manager leaks too | STRICT |
| CreateContext NULL at init | ignored; MainWorld+0xc8=0; the world is not drawn (d3d r_InitFrame returns 0) | running | STRICT C:0xec10; WU r_InitFrame |
| CreateContext NULL at world load | DoLoadWorld returns DE_ERRORBINDINGWORLD | running | STRICT |
| Backup LockSurface NULL during r_TermRender(...,1) | r_TermRender returns 0x30 early. The focus handler ignores it. dsi_SetRenderMode treats it as fatal. | **renderer still loaded and initted**, but cis is detached. The next r_TermRender dereferences a NULL `g_pCisRenderStruct` if any surfaces exist (INFERENCE). Rule: LockSurface must not fail. | STRICT r_TermRender, cis_RendererGoingAway |
| BeginScene fails | IsIn3D=0; the ClientDE render calls return errors | frame skipped | STRICT D:0x1d0e0, C:0x7890 |

### B.3.8 Device loss in d3d.ren
- **RenderScene.** The only recovery is in `d3d_RenderScene` (STRICT D:0x19970):
  - `if (g_pBackBuffer->IsLost()==DDERR_SURFACELOST && Restore()==DD_OK)`, it restores the offscreen and Z surfaces and runs `d3d_FreeAllTextures()`;
  - d3d_FreeAllTextures clears every SharedTexture+0x08 and frees the lightmap cache textures;
  - draws then reload lazily (`d3d_BindWorldTexture` D:0xae40 STRICT loads when +0x08 is NULL).
- **No handling elsewhere.** SwapBuffers, Start3D, End3D, Clear, Lock and Blt have none. Their results are ignored.
- **Lightmap pages.** These are `DDSCAPS_TEXTURE` + `DDSCAPS2_TEXTUREMANAGE|HINTSTATIC` (managed, so they survive loss) (WU D:0x36a60 desc; caps NATIVE in CreateLightmapPage STRICT).
- **Engine side.** The engine never sees device loss. Focus loss already tears the renderer down.

### B.3.9 World load and unload versus contexts
- **Load** (`DoLoadWorld` C:0x10db0, STRICT), in order:
  1. cs_UnloadWorld;
  2. r_DeletePalettes when the world file changes, which calls QueryDeletePalette per palette;
  3. load (a local game shares `g_pServerWorld`);
  4. `BindWorlds`: w_ReadLightmapData, then **CreateContext**;
  5. `cm_UntagAllTextures`, `cm_TagUsedTextures`, `cm_FreeUnusedSharedTextures` (UnbindTexture on each untagged texture, then sb_Free);
  6. `cm_SetMasterPalette`: by world info, or cleared;
  7. `SetPolyTexturePointers`, which sets **Surface+0x48** via cm_AddSharedTexture, and may BindTexture new textures;
  8. `cm_BindUnboundTextures`;
  9. objects are added to the BSP;
  10. OnEnterWorld.

  **CreateContext therefore runs before the new world's Surface texture pointers are assigned.**
- **Unload.** `CloseWorlds` (STRICT) removes objects from the BSP, then UnbindWorlds (**w_FreeLightmapData before DeleteContext**), cm_TermSpriteSurfaces, and w_DestroyWorld for worlds the client loaded itself.
- **Local game.** The server's `DoEndWorld` (C:0x575d0, STRICT) moves the clients out of the world first:
  - sm_SetClientState (call at C:0x4706d), then sm_GetClientOutOfWorld (call at C:0x4744d), then `clienthack_UnloadWorld` C:0x116a0, then cs_UnloadWorld, which runs **DeleteContext**;
  - only after that does it call `w_DestroyWorld`.

  The context therefore never outlives its MainWorld.
- **Lightmap source lifetime.** `w_ReadLightmapData` fills the main BSP and each world model's **m_pOriginalBsp** (WorldData+4). `w_FreeLightmapData` frees the main BSP and each world model's **m_pWorldBsp** (WorldData+0) (NATIVE C:0x1be4d vs C:0x1c037). So world-model lightmap sources survive unbind and stay readable, and each re-bind leaks one copy.

### B.3.10 Textures
- **Ownership.**
  - `SharedTexture` is engine-owned: StructBank at ClientMgr+0xc94, `memset 0` at creation, member of `ClientMgr::m_SharedTextures`.
  - Its lifetime runs from cm_AddSharedTexture to cm_FreeSharedTexture. The free path runs r_UnbindTexture and then sb_Free.
  - Free happens on world change (untagged textures) and on client destruction. Flags that drive retention: SharedTexture+0x00 bit 0 is the "used" tag, +0x0c is the list DLink, +0x20 the file.
- **+0x08 (renderer handle) across term and reinit:**
  - UnbindTexture clears it (d3d) for every texture before Term;
  - d3d_TermTextures / FreeAllTextures clear any remainder;
  - the engine **forcibly zeroes +0x08 and +0x04 in r_BindTexture before each BindTexture**, so stale values from a dead instance are never trusted on rebind.
  - Between Term and the next Init, a non-zero +0x08 would only suppress the redundant binds in cm_AddSharedTexture and cm_BindUnboundTextures. BindSharedTextures rebinds all textures anyway.
- **+0x18/+0x1c:** two per-frame queue slots the renderer uses (`[tex+slot*4+0x18]`, NATIVE D:0xc664/0xc680). They are reset to 0 after the draw (STRICT D:0xe4bb). The engine never resets them after creation, so a renderer must leave them 0 between frames and at Term.
- **System cache:** an MRU list with a 10 MB cap. Both shipped renderers call FreeTexture immediately after converting a texture, so in steady state only the master palette's TextureData stays cached.
- **Minor engine quirk.** cm_SetMasterPalette runs Unbind, then SetMasterPalette (which caches the master TextureData), then Bind. r_BindTexture then zeroes +0x04 without unloading, which orphans that cache entry until eviction or term (INFERENCE from STRICT).
- **Env map and pan textures.** These are referenced from RenderStruct +0xdc and +0xe0. `cm_TagUsedTextures` tags them **only if m_bInitted**. A world load while no renderer is up can therefore free them while +0xdc/+0xe0 keep **dangling pointers** that the next renderer instance reads (INFERENCE from STRICT C:0x2190 / 0x2340 / con_EnvMap 0x17926; d3d reads +0xdc at D:0x1127e/0x291a9).
- **Animated world textures.** `UpdateAnimations` (C:0x1bf0, STRICT) rewrites **Surface+0x48** every frame from sprite trackers. No ABI notification exists.

### B.3.11 Palettes
- **DEPalettes are scoped to one renderer instance.** The manager is created after Init and destroyed after Term (B.3.2 #8, B.3.3 #7).
- **Per-palette deletion** happens only on world change, and only if QueryDeletePalette returns non-zero.
- **Contents are immutable.** The palette is keyed and deduplicated by `pal_GetPalette`.
- **Renderer data:** the renderer's PaletteData hangs off +0x0c through the callbacks.
- **Hidden dependency.** d3d bakes the console variable `ColorScale` into PaletteData when it creates it (`d3d_GetPaletteData` STRICT). A later ColorScale change does not refresh existing palettes.
- **Master palette:** SetMasterPalette is the signal, bracketed by a full Unbind and Bind of all textures. The master palette is never deleted while it is the master (QueryDeletePalette returns 0).

### B.3.12 2D surfaces (CisSurface / RSurface)
- **Ownership.** The engine owns `CisSurface` (0x28 bytes, `clientde_impl_sys.cpp:27`); the renderer owns the `RSurface` behind its +0x0c handle.
- **Pixel access.** The engine draws in software into renderer memory through Lock and Unlock, so pixel data is CPU-visible, 16-bit, 555 or 565 per GetBufferFormat.
- **Renderer change:** on a renderer change the pixels are copied into an engine backup buffer, the RSurface is deleted, and the surface is recreated and refilled after the next Init. The CisSurface pointer stays stable; the RSurface handle changes.
- **Optimize:**
  - OptimizeSurface is the explicit "contents final" signal; it must be repeated after every change (RELEASED).
  - LockSurface does not invalidate the tiles (STRICT D:0x1ee90).
  - The optimized blit path applies only inside Start3D plus StartOptimized2D.
- **The screen surface** is not an RSurface. It is the back buffer, reached through LockScreen.

### B.3.13 World geometry and lightmaps
- **The engine allocates all geometry.** That includes WorldBsp, WorldPoly, Surface and Leaf, and the lightmap *source* blob (WorldBsp+0x128; WorldPoly+0x34 points into it).
- **The renderer allocates the lightmap *pages*:**
  - 64x64 managed textures, owned by the RenderContext;
  - each page is written back into WorldPoly+0x2c, with the rectangle in +0x30..+0x33 and per-vertex LMU/LMV, at CreateContext.
  - Page-in walks the leaves of the main BSP, then each world model's m_pOriginalBsp.
- **World UVs can change at runtime.** `cs_UpdateSurfaceEffects` (C:0x10c10, STRICT) lets game surface effects modify a Surface and then regenerates **SPolyVertex U/V** (w_GenerateTextureCoordinates C:0x1c410, STRICT) for every poly of that surface, per frame, without notification. Vertex colours are written only at load (WU `de_mainworld.cpp:599`).
- **Renderer frame codes:** see B.4.

### B.3.14 Objects
- **Frame-scoped queues.** Objects are created and destroyed by the engine between frames. The renderer's object queues are rebuilt every RenderScene (d3d_InitObjectQueues, FlushObjectQueues STRICT), so d3d holds no DObject* across frames.
- **Mutations during RenderScene:**
  - GetAttachmentObject (moves children);
  - lazy GetTexture (cache eviction);
  - the game model hook, which runs arbitrary client-shell code.

  Destroying objects from the hook is not prevented by any engine guard (only nested cm_Render is); OPEN B-O4.
- **Was-drawn feedback contract (important).**
  - The renderer sets `FLAG_INTERNAL1` (1<<29, RELEASED `basetypes_de.h:376` "Did the renderer see the object") in DObject+0x28 on particle systems it queues (STRICT D:0x2a03b) and on polygrids it draws (WU D:0x2a4ed; soft S:0x1a4db/0x1b3dd).
  - The next `cm_UpdateParticleSystems` (C:0x19b0, STRICT) and `cm_UpdatePolyGrids` (C:0x1c50, STRICT) read and clear the flag. They set FLAG_WASDRAWN (1<<4), and they **update a particle system or polygrid only if it was drawn, or has FLAG_UPDATEUNSEEN (1<<3), or has changed particles**.
  - A renderer that never sets bit 29 freezes all particle systems and polygrids that lack UPDATEUNSEEN.

### B.3.15 Model resources
- Model_t, AnimTracker and ModelInstance are engine-owned. Animation is advanced by the engine (cm_UpdateAnimations STRICT); attachments are posed by callback +0x00.
- d3d keeps no per-model cache across frames. The scan found only one cross-frame pointer cache, `g_pLastCloudMap` (VA 0x10052ca0, a SharedTexture* identity compare), which is an ABA risk (INFERENCE).
- The model hook data (D:0x4e0c0) is **renderer-owned static memory** passed to game code:
  - m_hObject, m_Flags=MHF_USETEXTURE, m_ObjectFlags from +0x28;
  - `m_LightAdd` points to the renderer's light vector;
  - the game may modify flags and light during the call (STRICT `ours_InvokeModelHook_010630` D:0x10630).

## B.4 Every place d3d.ren writes engine-owned memory

| Target | Field | Writer (d3d RVA) | When and value | Evidence |
|---|---|---|---|---|
| RenderStruct | +0x50..+0xd4 slots | _RenderDLLSetup 0x15ed0 | load | STRICT |
| RenderStruct | +0x34/+0x38 | d3d_Init 0x163e1.. | Init: divided by the screen scale (1 in d3d) | WU fn, NATIVE instrs |
| RenderStruct | +0x40 scene texture bytes | r_SetCurrentTexture 0x8fe6, r_DrawCachedWorldTextureBatches 0xe437/0xe5e4, r_DrawPanningSkyPolies 0x9515, r_DrawSinglePassLMPolies 0x3dd39/0x3df10 (STRICT), plus WU model/sprite/polygrid sites; zeroed at RenderScene 0x19f79 | per bind | STRICT/NATIVE |
| RenderStruct | +0x44 scene lightmap bytes | r_BindCachedLightmap 0xc6f3; zeroed at 0x19f6d | per bind | STRICT |
| RenderStruct | +0x48 texture memory | d3d_CreateAndLoadTexture (+), d3d_FreeTexture/FreeAllTextures/UnbindTexture (-), d3d_CreateLightmapPage 0x36b82 (+), d3d_FreeLightmapPages 0x376d0 (-) | lifetime | STRICT |
| RenderStruct | +0x4c 8-bit memory | CreateAndLoadTexture 0x213db (+), FreeTexture 0x21ddf (-) | lifetime | STRICT |
| RenderStructInit | m_Mode.m_InternalName/m_Description | d3d_Init | Init (engine stack) | WU |
| SharedTexture | +0x08 render data | d3d_CreateAndLoadTexture (set), d3d_FreeTexture (clear) | bind / unbind / term / device loss | STRICT |
| SharedTexture | +0x18, +0x1c queue slots | 0xc650 (`[tex+slot*4+0x18]` 0xc680), cleared at 0xe4bb | within one frame | NATIVE / STRICT |
| DEPalette | +0x0c (through callback +0x18) | d3d_GetPaletteData 0x20237, d3d_FreePaletteData 0x2044d | create / free | STRICT |
| Surface | +0x50 flags: clears 0x80 and sets 0x1000 | d3d_AssignWorldPolyLightmap 0x37628..0x37640 | CreateContext, **only when the poly's lightmap source is NULL**. Permanent: it survives renderer restarts. | NATIVE (fn WU) |
| WorldPoly | +0x18 dynamic-light chain | lit-poly pass; cleared to 0 by r_ClearLitPolyList 0x134fb at the end of RenderScene | within one frame | STRICT |
| WorldPoly | +0x2c page, +0x30..+0x33 LM x/y/w/h | AssignWorldPolyLightmap 0x37601 / 0x3757c..0x37592; +0x2c cleared by d3d_FreeLightmapPages 0x37702 | CreateContext / DeleteContext | NATIVE / STRICT |
| WorldPoly | +0x3a WORD frame code, +0x3c clip mask | r_TagLeafObjects 0x3f7cb/0x3f7d7/0x3f7e8 | per frame. **+0x3c is also the page-in "processed" flag** (cleared, then set at 0x3708a during CreateContext). | STRICT / NATIVE |
| SPolyVertex | +0x0c/+0x10 LMU/LMV | d3d_SetPolyLightmapCoordinates (inside AssignWorldPolyLightmap) | CreateContext | WU (+NATIVE writes) |
| Leaf | +0x26 WORD frame code | r_TagLeafObjects 0x3f4a4, page-in clear | per frame / CreateContext | STRICT |
| World frame codes | reset of all poly and leaf codes | r_InitFrame (context code 0xffff, then reset to 1) | first frame of a context | WU (common_draw.cpp:619) |
| DObject | +0x6c WORD m_WTFrameCode = SceneDesc+0x6c | r_ProcessObjectAttachments 0x3f3dd, r_TagLeafObjects 0x3f55d/0x3f5bc, r_VLTagPolies 0x40452/0x404b5 | per frame. The value comes from the engine's `om_IncFrameCode`, loaded at D:0x138c5 from SceneDesc+0x6c into VA 0x10052a58. | STRICT / NATIVE |
| DObject | +0x28 flag 0x20000000 | d3d_ProcessParticleSystem 0x2a03b; r_DrawPolyGrid 0x2a4ed | per frame (feedback, B.3.14) | STRICT / WU |
| Engine tick counters | `*SceneDesc->m_pTicks_*` | RenderScene (`+= ticks`), lightmap upload | per frame | STRICT RenderScene |
| (indirect) DObject position and rotation | via callback +0x00 | engine code on the renderer's behalf | per frame | WU C:0x44450 |

No d3d writes into Model_t, AnimTracker, ModelInstance, TextureData or palette colours were found (source grep plus targeted native scans; not exhaustive, see B-O5).

## B.5 Ownership and mutation table

| Resource | Owner (alloc/free) | Who mutates | Pointer stable across frames | Content changes without pointer change | Can be invalidated under an outstanding (async GPU) renderer op | Invalidation signal through the ABI |
|---|---|---|---|---|---|---|
| RenderStruct | engine static | both (B.2 notes) | yes (process) | yes | slots vanish at Term | Term / RenderDLLSetup |
| SceneDesc and its arrays | engine stack | engine | **no** (per call) | - | **yes**: invalid after RenderScene returns | none; copy everything needed |
| RenderContext | renderer | renderer | yes, Create to Delete | renderer only | no | Create/DeleteContext |
| MainWorld / WorldBsp / Node / Leaf / WorldPoly / Surface | engine (world load/destroy; server-owned in local games) | engine + renderer scratch (B.4) | yes, between CreateContext and DeleteContext | **yes**: Surface+0x48 (animated textures), SPolyVertex U/V (surface effects), +0x3a/+0x3c/+0x18 (renderer) | freed only after DeleteContext (STRICT ordering) | DeleteContext |
| Lightmap source blob | engine | none after load | main BSP: Bind to Unbind; world models: until destroy | no | main BSP freed before DeleteContext | none (copy at CreateContext) |
| Lightmap pages | renderer | renderer | context lifetime | dynamic lights (renderer) | - | - |
| WorldModelInstance transforms | engine | engine per frame | yes | **yes** | object destruction | none |
| SharedTexture struct | engine StructBank | engine (+0x00 tag, list), renderer (+0x08, +0x18, +0x1c) | until cm_FreeSharedTexture | no (identity = file) | **yes**: freed right after UnbindTexture | UnbindTexture |
| TextureData | engine sys cache | engine | **no**: until the next GetTexture/FreeTexture | no | yes | none; copy on GetTexture |
| DEPalette | engine palette mgr | renderer +0x0c only | renderer-instance lifetime | no | yes on QueryDeletePalette(=1) | QueryDeletePalette, Term |
| Master palette | engine | - | until the next SetMasterPalette | - | - | SetMasterPalette (+ full rebind) |
| RSurface | renderer | **engine CPU writes via Lock** | yes, Create to Delete | **yes** | yes (engine Lock while a GPU copy is pending) | OptimizeSurface only (released contract) |
| Screen / back buffer | renderer | engine via LockScreen, renderer | per frame | yes | - | LockScreen/UnlockScreen |
| DObject (any type) | engine ObjectMgr | engine, game, renderer (+0x6c, +0x28 bit 29) | **no guarantee across frames** | yes | yes | none: re-read each RenderScene |
| Particle lists, PolyGrid heights, LineSystem segments | engine/game | engine and game every frame | no | yes | yes | none |
| Model_t | engine (shared, file-backed) | engine | while instances use it | no (static geometry) | when the last instance dies (OPEN) | none |
| Env map / pan textures (+0xdc/+0xe0) | engine | engine | **can dangle** (B.3.10) | - | yes | none |
| SoftSky array (C+0x101C) | engine | engine | yes | yes | entries are SharedTexture* | SetSoftSky |
| Console variables | engine | engine | handles yes | yes | - | none (poll; d3d polls per frame) |
| ModelHookData | renderer static | game hook | yes | per call | - | - |

## B.6 Safe caching rules for a modern renderer

1. **Cache by context.** World static geometry may be cached from CreateContext to DeleteContext:
   - BSP topology, poly positions, vertex colours, lightmap atlases built from the source blobs, planes and leaf lists.
   - Exceptions: re-read Surface+0x48 (texture) and SPolyVertex U/V **every frame**, or hash them per frame. Surface-effect and animated-texture surfaces change silently.
   - Use the renderer's own context generation (not pointers) as the key. Pointer reuse after DeleteContext is likely (dalloc).
2. **Cache by SharedTexture identity, cleared on UnbindTexture.**
   - GPU textures are reliable to cache by SharedTexture* (bound/unbound explicitly).
   - Copy the texels during BindTexture or the lazy load; never keep TextureData*.
   - Evict on UnbindTexture *before* returning: the struct may be freed right after.
   - Do not use +0x18/+0x1c. If you do, leave them 0.
3. **Palettes:** cache per DEPalette* in +0x0c. Free on QueryDeletePalette(=1) and at Term. Rebuild when ColorScale changes (d3d does not; that is a compatibility choice).
4. **2D surfaces:** keep a CPU staging copy that LockSurface returns. Upload on OptimizeSurface. For parity, also upload on Unlock when content may have changed; native d3d does not do that (it shows stale tiles), which is a compatibility choice.
5. **Objects:** never retain DObject*, SceneDesc or any engine pointer beyond the RenderScene call. For temporal features (motion vectors, DLSS history):
   - key per-object history by the *contents* of a stable identifier: ObjectID at DObject+0x68 plus object type;
   - validate it each frame;
   - tolerate the ID being reused after the object is destroyed.

   There is no destroy notification.
6. **Async GPU work.** Engine memory must not be read after a slot returns. Snapshot SceneDesc, world-model transforms, particle and polygrid data, and the game hook's results during RenderScene. CPU-locked surfaces need their own staging buffers, because the engine writes them at any time between Lock and Unlock.
7. **No cross-instance state.** Each focus loss and mode switch unmaps the DLL. Either rebuild everything (native behaviour) or pin a persistent core and accept that the engine *re-binds every texture* (BindSharedTextures) and *re-creates contexts* anyway. Treat those calls as cache hits, not rebuilds.
8. **Reliable signals.** These are the only reliable invalidation signals in the ABI:
   - Init/Term;
   - Create/DeleteContext;
   - Bind/UnbindTexture;
   - QueryDeletePalette;
   - SetMasterPalette;
   - Create/Delete/Optimize/UnoptimizeSurface;
   - SetSoftSky;
   - ReadConsoleVariables.

   Everything else is unsignalled and must be polled each frame: animated textures, surface UVs, object state, console variables, global pans and env map, light scale.
9. **Mandatory side effects.** A plugin must preserve:
   - FLAG_INTERNAL1 on drawn particle systems and polygrids;
   - DObject+0x6c set **only** to SceneDesc+0x6c (the engine shares that counter with its world-tree queries; a private counter would collide);
   - the RenderStruct memory counters (optional, used only by memory watch);
   - Init writing the device name back into `pInit->m_Mode` (feeds `carddesc`).

## B.7 Proposed translation boundary

**Legacy adapter (32-bit .ren, x86, one per DLL instance):**
- Owns the exports, RenderDLLSetup, all 34 slots, callback marshalling and the engine-thread rules.
- Snapshots every engine structure inside the slot call:
  - SceneDesc -> FrameDesc;
  - world -> WorldSnapshot at CreateContext;
  - per-frame deltas: surface textures and UVs, world-model transforms, objects.
- Converts textures through GetTexture/FreeTexture plus the palettes.
- Maintains CPU staging for RSurface and LockScreen.
- Applies the mandatory side effects (B.6.9).
- Implements the frame grammar state (In3D, Opt2D) and maps the engine's 16-bit 2D formats.
- Handles WM_ACTIVATEAPP hazards (B.3.5). No subclassing, or pin the module.

**Modern core (C++20/Vulkan, ideally its own pinned module or process-lifetime singleton):**
- Takes engine-free POD inputs: WorldSnapshot (immutable per context, with dynamic overlays for texture IDs and UVs), FrameDesc, TextureUpload(id, generation), SurfaceUpload, Present.
- Never dereferences engine pointers and never calls engine callbacks.
- Identity is by adapter-issued handles with generations. That makes async GPU work and multi-frame history safe.

**x64 native port:** the engine links to the core directly. The adapter's snapshot layer becomes the engine-side producer. The callback contract collapses into direct calls on the engine thread.

## B.8 Corrections to existing docs and headers

| # | Where | Old | New | Evidence |
|---|---|---|---|---|
| 1 | `renderer_port_abi.md` §1.1; `renderer.md` addendum | "`r_InitRender` (Client 0x45230, written[, not strict])" | r_InitRender is **EXACT_MATCH** (`recon/state/Client.exe.tsv`) | STRICT |
| 2 | `renderer.md` addendum | "world binding (CreateContext must return non-null)" | In r_InitRender a NULL context is ignored. CClientMgr::BindClientShellWorlds C:0xec10 always returns 1, MainWorld+0xc8 stays 0 and the world is not drawn. Only DoLoadWorld fails (DE_ERRORBINDINGWORLD). | STRICT C:0xec10 (`mov eax,1`) |
| 3 | `renderer.md` addendum (teardown) | "cis_RendererGoingAway, Term(), FreeLibrary" | Full order in B.3.3: OnEvent(4), vid_StopVideo, cis backup (may abort), TermConsole, UnbindTexture all, w_FreeLightmapData + DeleteContext, Term, FreeLibrary, unload the sys cache, destroy the palette manager, ClipCursor, m_bInitted=0, soft reset | STRICT C:0x45650 |
| 4 | `renderer_port_abi.md` §3.1; `render.cpp:88` | SharedTexture +0x00 "(unknown)" / engine names it m_pRenderData | +0x00 = **used-tag word (bit 0)** (cm_UntagAllTextures/TagTexture); +0x0c = DLink in `ClientMgr::m_SharedTextures`; +0x18 **and +0x1c** = two renderer queue slots (`[tex+slot*4+0x18]`) | STRICT C:0x2160/0x2190/0x2340 (`C_Util.cpp:271`); NATIVE C:0x217a `and esi,0xfffffffe` on `[tex+0]`, C:0x235d `test byte ptr [eax],1` (unused textures are freed); NATIVE D:0xc664/0xc680. **Also conflicts with A_abi_fields.md row 4 ("+0x00 ... no observed user")** |
| 5 | `renderer_port_abi.md` §2.6 | WorldPoly +0x3c "(renderer: lightmap already paged)"; no +0x3a row | +0x3a WORD per-frame visibility code and +0x3c per-frame clip mask (renderer-written). +0x3c is **also** the page-in "processed" flag during CreateContext. | STRICT D:0x3f490 (0x3f7cb/0x3f7d7) |
| 6 | `renderer_port_abi.md` §2.4 Leaf | no +0x26 | Leaf +0x26 WORD frame code written by the renderer | STRICT D:0x3f4a4 |
| 7 | `renderer_port_abi.md` §2.5 | "0x80 has a lightmap (cleared after paging; 0x1000 marks no data)" | 0x80 is cleared and 0x1000 set **only if the poly's lightmap source (+0x34) is NULL at page-in**. Polys that page normally keep 0x80. The change is permanent on the engine Surface. | NATIVE D:0x3709f -> 0x37628..0x37640 |
| 8 | `renderer_port_abi.md` §4.6/4.7 | (missing) | The renderer must set DObject+0x28 bit 29 (FLAG_INTERNAL1) on drawn particle systems and polygrids. The engine updates only drawn (or UPDATEUNSEEN) ones. | RELEASED `basetypes_de.h:376`; STRICT C:0x19b0, D:0x29f70 |
| 9 | `renderer_port_abi.md` §4.1 | m_WTFrameCode engine field | Also written by the renderer each frame with SceneDesc+0x6c (shared counter from om_IncFrameCode) | STRICT D:0x3f370/0x3f490; NATIVE D:0x138c5 |
| 10 | `renderer.md:123` | "+0x40 / +0x44 renderer state words, +0x48 lightmap_memory_use and +0x4c memory_saved (d3d 0x22450 subtracts texture sizes), +0xd8 unknown_3 (first byte not cleared by the soft reset)" | +0x40/+0x44 = per-frame scene texture and lightmap bind bytes (zeroed per RenderScene). +0x48 = total texture memory **including lightmap pages**. +0x4c = 8-bit texture memory. The whole dword +0xd8 is outside the soft-reset range and **has no Client reference**. | STRICT D:0x19970/0x36a60/0x37670 |
| 11 | `renderer_port_abi.md` §1.2 RMode | m_RenderDLL at 0x004, InternalName 0x0cc, Description 0x130 | DBOOL m_bHardware is 1 byte. m_RenderDLL is at **0x001** (r_InitRender `LoadLibrary(mode+1)`), so InternalName is at 0x0c9 and Description at 0x12d. Hand this to the layout section. | NATIVE C:0x452b7; RELEASED `basedefs_de.h:253`; agrees with the D doc |
| 12 | `renderer_port_abi.md` §1.4 slot table | all slots implied used | +0x8c IsInOptimized2D and +0xa0 GetInfoFlags are **never called by Client.exe**. Callback +0x0c DLinkToPalette is never called by d3d.ren or soft.ren. | NATIVE (absence scans) |
| 13 | `render_host_lt1.h` header comment | "Client callers' measured absolute addresses (0x4911c0..0x491238)" | Slots occupy 0x4911a8..0x49122c (base 0x491158). The quoted range starts at SetMasterPalette. | NATIVE |
| 14 | `render.cpp` comment before r_InitRender | "Residual 2-byte diff: native compares Init result..." | stale: the function is EXACT_MATCH | STRICT |
| 15 | D renderer `doc/renderer_compatibility.md` | "MainWndProc calls r_TermRender synchronously on focus loss" | **Confirmed.** Add: guarded only by NullRender and DialogUp; no-op during Init (m_bInitted=0); m_bInitted cleared after FreeLibrary, so a re-entrant deactivate during Term can unload the DLL under Term; d3d.ren itself does not subclass | NATIVE C:0x3a53..0x3b29, C:0x45650..0x4576d |

## B.9 Open issues (6-point format)

**B-O1: Win32 message pumping inside renderer calls.** (1) Unknown: which Vulkan/WSI/driver calls made inside slot calls (Init, SwapBuffers, Term) can synchronously dispatch WM_ACTIVATEAPP to MainWndProc on Windows 10/11 (for example swapchain recreation, fullscreen-exclusive transitions, SetWindowPos). (2) Why it matters: a nested r_TermRender unloads the DLL under the caller (B.3.5). (3) Affects: legacy_plugin (all features). (4) Checked: native handler and r_TermRender order; d3d imports. (5) Resolve with a trace.ren-style probe: log the depth of the renderer call stack when MainWndProc sees WM_ACTIVATEAPP during Alt+Tab, mode switch and minimize, under dgVoodoo2 and under the Vulkan plugin. (6) Blocks now: **yes** for the plugin design (choose pinning or no-pumping before implementing presentation).

**B-O2: Does any engine path run while m_bInitted=1 but the cis backup failed (B.3.7)?** (1) Unknown: real-world frequency and the follow-up crash path. (2) Matters for robustness. (3) legacy_plugin. (4) STRICT r_TermRender and cis_RendererGoingAway read. (5) Fault injection in trace.ren: return NULL from LockSurface during the backup. (6) Does not block now: LockSurface must simply never fail.

**B-O3: Is GetRenderModes called while a renderer is active?** (1) Unknown: if Blood II's menus enumerate modes in-game, GetSupportedModes runs inside the live renderer module. (2) Matters because shared statics are touched (d3d device list) and a Vulkan instance may be created twice. (3) legacy_plugin. (4) Checked: dsi_GetRenderModes/GetDLLModes (STRICT), d3d GetSupportedModes (WU). (5) Runtime trace of GetSupportedModes calls with m_bInitted state, or a static read of the Blood II shell's options-menu code (`assets/blood2src`). (6) Does not block now; make GetSupportedModes instance-safe regardless.

**B-O4: Engine object lifetime during RenderScene.** (1) Unknown: whether the game model hook (SceneDesc+0xe8) or GetAttachmentObject can destroy or create objects mid-scene. (2) Matters for queued pointers and the async snapshot design. (3) classic, legacy_plugin, temporal. (4) Checked: cm_Render has only an m_bRendering guard; r_ProcessAttachment calls cm_MoveObject (NATIVE). (5) Read the Blood II client-shell model hook (`assets/blood2src` client shell, `ModelHook`) for ClientDE calls; trace object create/destroy inside RenderScene. (6) Does not block now; snapshot-before-hook ordering is safe either way.

**B-O5: Exhaustive list of renderer writes to engine memory.** (1) Unknown: writes in the ~10% of d3d functions that are WU or unscanned (model, sprite and polygrid draw bodies). (2) Matters because a missed side effect equals a behaviour change. (3) classic, legacy_plugin. (4) Checked: source grep, targeted native scans (B.4). (5) A data-flow scan of all `mov [reg+disp]` whose base derives from SceneDesc, object-list or world pointers, over the whole d3d.ren; cross-check soft.ren. (6) Does not block now.

**B-O6: Model_t lifetime versus instances.** (1) Unknown: when the engine frees Model_t (refcount, world change) relative to object removal. (2) Matters for caching GPU meshes by Model*. (3) classic, x64, rt/pt (BLAS caching). (4) Checked: no ABI notification exists; d3d keeps no cache. (5) Read the engine's model manager free path (`recon/engine/DE/Shared/model*.cpp`) for strict status and callers. (6) Does not block now; cache by file identity and generation.

**B-O7: Surface-effect mutation scope.** (1) Unknown: which Surface fields game effects change (O/P/Q only, or flags and texture too). (2) Matters because the dynamic-overlay set of WorldSnapshot depends on it. (3) classic, temporal, rt. (4) Checked: cs_UpdateSurfaceEffects regenerates UVs (STRICT); released SurfaceData API. (5) Read the Blood II game's surface effect implementations (`assets/blood2src`, AddSurfaceEffect users) and the released SurfaceData layout. (6) Does not block now; re-read UV and texture each frame.

**B-O8: Dangling env-map and pan pointers (B.3.10).** (1) Unknown: whether a world load can happen while the renderer is down. Focus loss during a load would cause it. (2) Matters because the next renderer could dereference a freed SharedTexture. (3) legacy_plugin. (4) STRICT tag and flush code. (5) Runtime: Alt+Tab during a level load with an `EnvMap` set. (6) Does not block now: validate +0xdc/+0xe0 against the bound-texture set before use.
