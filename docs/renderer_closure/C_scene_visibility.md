# C. Scene, geometry, visibility, draw order, render state, ray-tracing classification (d3d.ren 2.1)

> Published 2026-10-12 from the renderer knowledge-closure pass. The coordinator adjudications X1..X4 in
> [../renderer_closure.md](../renderer_closure.md) take precedence over this section where they differ; corrected
> statements are marked "[X#]". Paths under `build/` name local scratch scanners and are not tracked.

Scope: Phase 3 of the renderer closure. Image is Blood II 2.1 `d3d.ren` unless stated otherwise. RVAs are image RVAs.
The labels follow BRIEF_COMMON: STRICT, RELEASED, NATIVE, CROSS_VERSION, WRITTEN_UNPROVEN, SIBLING_HYPOTHESIS, INFERENCE.
"STRICT x@rva" means an EXACT_MATCH row in `recon/state/<image>.tsv`. Address-only global names (`g_*`, `ours_*`) are
our labels. ViewParams is the frame view block at d3d 0x1005255c (layout: `common/common_draw.cpp:27`, offsets checked
against the code that references them).

## C.0 Summary (status per topic)

| id | topic | status |
|---|---|---|
| C.1 | Frame codes and duplicate suppression | CLOSED |
| C.2 | Viewer leaf, PVS leaf lists, bitstream format, portal gating | CLOSED |
| C.3 | How objects reach the renderer (fast-node lists, leaf links, attachments, sky list, object list) | CLOSED |
| C.4 | World polygon tagging, culling and dispatch (PVS and DrawAll paths) | CLOSED |
| C.5 | Renderer to engine feedback flags (FLAG_INTERNAL1 / FLAG_WASDRAWN) | CLOSED (new) |
| C.6 | Visible-set reproducibility (strict vs unproven) and the differential test | CLOSED_WITH_LIMITATIONS |
| C.7 | Frame order, queues, per-group render state | CLOSED_WITH_LIMITATIONS (inherited stage ops; translucent alpha source is in world.md §6.6) |
| C.8 | Special objects: REALLYCLOSE / PV weapons, sprites (NOZ, bias, clipper polys), decals, light-add flash, 2D | CLOSED_WITH_LIMITATIONS |
| C.9 | Global render-state facts (no alpha test, no Z bias, no depth clear, cull NONE) | CLOSED |
| C.10 | Ordering hazards for a batching or sorting renderer | CLOSED |
| C.11 | Ray-tracing classification (BLAS, TLAS, rebuild; camera visibility vs ray visibility) | CLOSED_WITH_LIMITATIONS |

---

## C.1 Frame codes (duplicate suppression)

There are two independent 16-bit frame counters.

| counter | source | stamped on | compared where | evidence |
|---|---|---|---|---|
| **World/leaf code** `g_CurFrameCode` (d3d 0x10052a5c) | `RenderContext +0xc` (WORD). It is copied each frame and the context's copy is then incremented. CreateContext initialises it to 0xffff. On wrap a reset loop runs (see below). | Leaf `+0x26`, WorldPoly `+0x3a` | Leaf callback: a poly whose code equals the current one only ORs its clip mask; otherwise it is queued (or sent to the sky list) and stamped. | NATIVE r_InitFrame 0x1364d..0x138c1 (`movzx edx, word [eax+0xc]` / `mov word [0x10052a5c], dx` / `cmp edx, 0xffff` / `inc edx; mov word [eax+0xc], dx`); STRICT d3d_CreateContext@0x1d1a0 (0xffff); STRICT r_TagLeafObjects@0x3f490 |
| **Object code** `g_TagObjectFrameCode` (d3d 0x10052a58) | `SceneDesc +0x6c` (WORD). The engine fills it from `om_IncFrameCode`, which increments a global code. On wrap to 0, that function sets the code to 1 and zeroes `+0x6c` of every object in all 10 type lists. | Object `+0x6c` (`m_WTFrameCode`) | Fast-node collector, leaf polygrid walk, attachment walk, walker emission | NATIVE r_InitFrame 0x138c5 `movzx eax, word [ebx+0x6c]` / 0x138d6 `mov word [0x10052a58], ax`; STRICT Client.exe om_IncFrameCode@0x425a0; STRICT Client.exe cm_Render@0xfb40 (0xfd8b call 0x4425a0, 0xfda2 `mov word [esp+0x88], ax` = SceneDesc+0x6c) |

- **World-code wrap** (NATIVE 0x13668..0x138b0): when the context code is 0xffff at frame start, the context is set to
  1 and a reset loop runs over the main BSP and every MainWorld `+0xa0` BSP (count `+0xa4`). It rewrites:
  - leaf `+0x26`;
  - poly `+0x3a`;
  - point `+0xc` (points array `+0x54`, count `+0x58`);
  - object `+0x6c` in the fast-node lists.

  The frame then runs with code 0xffff, and the context ends the frame at 2.
- **Objects:** the walker (STRICT r_WalkVisibleFastNode@0x40d20) emits an object only if its `+0x6c` differs from the
  context code. It stamps the code first and then calls the object callback. Attachments are stamped after their
  handler runs (STRICT r_DrawBspPrepass@0x3f820, r_ProcessObjectAttachments@0x3f370).
- **Shared field:** the engine's own server-side PVS visit uses the same object field (`m_WTFrameCode`, STRICT
  Client.exe VisibleObjectCallback@0x47820, AddVisibleObjects@0x48b30, sm_AddObjectsWithClients@0x58610). The
  renderer only ever sees client objects, so the two uses do not collide (C.3).
- **Port rule (legacy plugin):** keep both comparisons exactly. The object stamp is cheap. Nothing in Client.exe reads
  the renderer's stamp: the only word reads of `+0x6c` are the three server functions above (NATIVE scan of
  Client.exe). It is still the renderer's duplicate filter (an object can sit in several leaves of the same walk).

## C.2 Viewer leaf, PVS leaf lists and the visibility bitstream

### C.2.1 Viewer leaf (`g_pWorldBounds`, d3d 0x10052928; the label is ours and misleading)
NATIVE r_InitFrame 0x13cc5..0x13d43 (the function is not strict):
- If no world BSP is bound (`0x10052a64` null), the viewer leaf is 0.
- Else, if **LockPVS** (0x10052bac, default 0) is set, the previous viewer leaf is kept.
- Else the code descends the Node tree from `WorldBsp +0x44`:
  - stop at a node with `flags & 3` (IN/OUT sentinel);
  - remember `node +0x10` (Leaf*) whenever it is non-null;
  - `side = (n·camPos − d ≥ −0.0001) ? 1 : 0` (0x13d29 `fcomp [0x100572d4]`, constant −1e-4), `node = node +0x2c[side]`.
  - **The last leaf pointer met on the path is the viewer leaf.**
  - camPos is SceneDesc `+0xc4`.

### C.2.2 Mode selection
STRICT r_TagVisibleLeaves@0x40720 (CROSS_VERSION SDK 0x36320, soft 0x24c00):
- **PVS mode** (`r_VLTagPolies(0)`): requires a viewer leaf, `WorldBsp +0x40` (leaf-list data size) > 0, and console
  variable **DrawAll** = 0.
- Otherwise **DrawAll mode** (`r_VLTagPolies(1)`).
- The cvar at 0x10052b90 is "DrawAll", default 0 (NATIVE RConVar entry 0x4e6f8). The source calls it `g_CV_DrawWorld`,
  which is a mislabel.

### C.2.3 Leaf lists and portal gating
STRICT r_RenderWorldBlocks@0x40860 (CROSS_VERSION SDK 0x36500, soft 0x27c20, soft SDK 0x24130):
- Each leaf has `+0x2c` nLeafLists (WORD) and `+0x10` LeafList* (8 bytes each: WORD portalID, WORD size, BYTE* bits).
- List 0 is always walked.
- List i ≥ 1 is walked only if `portals[portalID].flags (+6) & 1` and `r_IsPortalVisible(portal)`. The portal array is
  `WorldBsp +0x5c`, stride 0x24. Flag bit 1 is `PORTAL_OPEN` (RELEASED `de_codes.h:105`; set by game doors through
  `SetPortalFlags`, RELEASED `ObjectDLL/Door.cpp:999-1003`).
- `r_IsPortalVisible` (STRICT@0x13310) builds the 8 corners of the AABB `center (+0xc) ± dims (+0x18)`. It rejects the
  portal if, for any of the 6 world-space clip planes `ViewParams.m_ClipPlanes` (+0x2d0), all corners have
  `n·p − d ≤ 0`.
- Each walked list restarts the bit cursor at 0 and walks from `WorldBsp +0x48` (fast root).
- **Load format** (STRICT Client.exe w_LoadWorldBsp@0x19a20, source `de_mainworld.cpp:455-476`): per leaf,
  - WORD n, where 0xFFFF followed by a WORD index means "share the lists of that leaf";
  - then n × {WORD portalID, WORD size, size bytes}.
  - The bytes are stored and used as-is: there is **no decompression step**. Leaf `+0x28` is a float (soft.ren uses it
    as the max PVS distance, 0 → 65000; d3d.ren does not read it).

### C.2.4 Bitstream decode (the "compressed" format is a pruned pre-order tree code)
STRICT r_WalkVisibleFastNode@0x40d20 (CROSS_VERSION on all four renderer images):
- **Bit read:** `bit = bits[i >> 3] & (1 << (i & 7)); i++` (LSB first).
- **Per FastNode** (0x18 bytes: DLink objects +0, Node* +0xc, FastNode* sides[2] +0x10):
  1. Append the node's object list to the working array (collector callback, C.3).
  2. **Leaf bit:** read only if `node->m_pNode->m_pLeaf` is set. If the bit is 1:
     - call the leaf callback;
     - emit every accumulated object whose `+0x6c` ≠ code (stamp, then object callback);
     - clear the accumulated array (objects are emitted at the first visible leaf below the node that holds them).
  3. **Back child bit:** read only if `sides[0]->m_pNode->m_Flags & 8`. If it is 1, recurse into sides[0] with the
     objects whose sphere reaches the back half-space: `n·pos − d < radius`.
  4. **Front child bit:** read only if `sides[1]->m_pNode->m_Flags & 8`. If it is 1, continue into sides[1] with the
     objects where `n·pos − d > −radius`.
  - Objects use `+0x38` pos and `+0x60` radius.
- **Bounds:** a 0-bit prunes the whole subtree, and no bits are spent for it. Ineligible children (IN/OUT sentinels,
  whose nodes carry flags 1/2) consume no bits.
  - The list's size WORD is never read (no bounds check).
  - The object scratch array is 5000 entries on the stack. Retail stops appending at the limit (`g_ObjectOutputLimit`);
    the SDK has no limit (STRICT both).
- **Encoder rule** (for tools; INFERENCE from the decoder): pre-order over the fast tree, emitting
  [leaf bit if leaf] [back bit if back eligible] [subtree back] [front bit if front eligible] [subtree front].

## C.3 How objects reach the renderer

| path | mode | mechanism | evidence |
|---|---|---|---|
| **Fast-node object lists** | NORMAL | The engine links each object into the **minimum FastNode** whose plane splits its sphere: `obj_FindMinimumNode` descends while \|dist\| > radius; a front leaf (`sides[1] == FASTNODE_IN`) returns the node; falling into OUT returns 0 (not linked). Server objects (`+0x124` `sd` ≠ 0) are inserted at the head and client objects at the **tail**. | STRICT Client.exe obj_FindMinimumNode@0x1cd50; NATIVE Client.exe obj_AddNodeObjToBsp 0x1cd00..0x1cd47 (`mov eax,[esi+0x124]` → head insert, else tail insert + `cmp al,7` → polygrid leaf links) |
| Collector filter (PVS) | NORMAL | The list is walked from the **tail backwards** (`m_pPrev`) and **stops at the first object with `+0x124` ≠ 0**, so the renderer sees client objects only, newest first. An object is collected iff FLAG_VISIBLE, `+0x6c` ≠ code, the handler is non-null, type ≠ 7 (OT_POLYGRID) and not FLAG_SKYOBJECT (0x1000). | STRICT r_CollectLeafObjects@0x3f3f0 (D3D both images); flags RELEASED `basetypes_de.h:269,331` |
| **Leaf links (polygrids only)** | NORMAL | The engine links each polygrid into every BSP leaf touched by its oriented box: half extents (w/2, 127, h/2), transformed by pos/rot/scale. In PVS mode the leaf callback processes the leaf's polygrids (visible, code ≠). In DrawAll mode **all leaves'** polygrids are processed with no visibility test. | STRICT Client.exe obj_RecurseAndAddObjectToLeaves@0x1c840; WRITTEN_UNPROVEN obj_AddPolyGridToLeaves (Client 0x1c9d0, 49 bytes of x87 grouping differ); STRICT r_TagLeafObjects@0x3f490, r_VLTagPolies@0x40340 |
| **Attachments** | NORMAL | After an object's handler runs, every attachment (chain `+0x34`, next `+0x24`, resolved by `GetAttachmentObject`) that is visible and not yet stamped is processed and stamped, **wherever it is in the world**. | STRICT r_ProcessObjectAttachments@0x3f370, r_DrawBspPrepass@0x3f820 |
| **DrawAll path** | NORMAL, DrawAll | The tree walk visits Node `+0x28` (that node's FastNode list), with the same filters, for every node whose half-space the frustum hull reaches (C.4). | STRICT r_DrawBspPrepass@0x3f820 |
| Fallback (no lists) | PVS with a viewer leaf that has 0 lists | Every FastNode list is collected and every object called back. **No leaf callback runs, so no world polygons or polygrids are drawn.** | STRICT r_RenderWorldBlocks@0x40860 (else branch) |
| **Sky list** | NORMAL | SceneDesc `+0xa0`/`+0xa4` (≤ 30 objects resolved from the client manager's sky object IDs). Drawn by the sky pass only. | STRICT Client.exe cm_Render@0xfb40 (0xfdc4..0xfdfc loop count 0x1e); see `sky.md` |
| **Object list** | **DRAWMODE_OBJECTLIST** (== 2) | `SceneDesc +0xe0` list, `+0xe4` count. Each non-null object with type 0..9 goes straight to its handler. There is **no FLAG_VISIBLE test, no frame code, no attachments, no world and no sky**. The light-add poly still runs. | STRICT d3d_RenderScene@0x19970 (NATIVE 0x19fd7 `cmp dword [eax], 2`, 0x19ff1..0x1a02a) |

- **Handler table:** d3d 0x1004e9a0, 20-byte rows (`drawobjects.cpp:14`). NORMAL and CAMERA have no process function.
  CONTAINER shares WORLDMODEL's, so containers render as world models. OT_LIGHT (0x241d0) is reached the same way as
  any object.
- **Lights as objects:** the light handler (NATIVE 0x24205..0x24245) works as follows:
  - it requires **DynamicLight** (0x1004e164, default 1);
  - it skips FLAG_FOGLIGHT (0x80);
  - unless FLAG_ONLYLIGHTWORLD (0x20), it appends the light to the object-light array 0x1005293c (**max 40**);
  - it then links the light to world polys.
  - So a dynamic light influences the frame only if the visibility walk reaches it.
- **Objects outside the client PVS on the server:** the server replicates to a client only the objects that its own
  PVS visit from the client's view reaches, plus the client object, sky objects and force-update objects
  (`ShouldSendToClients`, STRICT Client.exe s_client code; `recon/engine/DE/MiniServ/s_client.cpp:1175-1188,1520-1555`).
  This matters for ray tracing (C.11).
- **DRAWMODE_OBJECTLIST caveat** (INFERENCE from NATIVE):
  - r_InitFrame zeroes the world pointers when draw mode ≠ 1 (0x1360d..0x13619).
  - The light handler dereferences `[0x10052a64]+0x44` unconditionally (0x2424f), so an OT_LIGHT in an object list
    would fault.
  - Blood II never calls `RenderObjects` (RELEASED: no use in `assets/blood2src`).

## C.4 World polygon tagging, culling and dispatch

### Clip-plane sets
ViewParams holds three plane sets:
- `m_CSClipPlanes` (+0x270): camera space.
- `m_ClipPlanes` (+0x2d0 = 0x1005282c): world space. The near plane is at **NearZ = 7.0**: r_InitFrame passes 7.0 to
  `r_InitFrustrum` (NATIVE 0x13d73 `mov dword [esp+0x18], 0x40e00000`).
- `m_ReallyCloseClipPlanes` (+0x330 = 0x1005288c): a copy of m_ClipPlanes with the near plane moved to 0.01.

All three are built by r_InitFrustrum2 (WRITTEN_UNPROVEN `common_draw.cpp:144-308`; offsets NATIVE). The five frustum
points `m_ViewPoints` (+0x234 = 0x10052790) are the camera position plus the four far-plane corners.

### PVS mode (STRICT r_TagLeafObjects@0x3f490 + r_VLTagPolies@0x40340)
1. **Leaf callback:** stamp the leaf, then sphere-test it (`+0x0` centre, `+0xc` radius) against the
   **really-close** planes.
   - Outside → return.
   - Clip mask = the planes the sphere crosses (bit i = plane i; order near, far, left, top, right, bottom = 1, 2, 4,
     8, 0x10, 0x20).
   - Process the leaf's polygrids.
2. **Per poly in the leaf:**
   - already stamped → `mask |= leafMask`;
   - else, if surface flag **0x10** (sky portal) and DrawFlat = 0 → `r_AddSkyPoly`;
   - else append to the frame poly queue (0x54fd4; count 0x54fd0, labelled `g_nSkyClipperPolies` in source, which is
     a mislabel);
   - then stamp and store the mask.
3. **`r_DrawSky()`** runs here: after the walk, before any world poly is drawn (`sky.md`).
4. If **DrawWorld** (0x1004e104, default 1) = 0, stop: no world polys. The sky and objects are still drawn.
   **ShowPVS** (0x10052c40) draws the BSP in node order with Z off (debug only).
5. **Per queued poly, in queue order:**
   - **Back-face cull:** `n·cam − d ≤ 0.01` → skip, with n, d the surface plane (`Surface +0x4c`).
   - **Refine the mask** against `m_ClipPlanes` for set bits only: fully outside → skip; fully inside → clear the bit.
   - Dispatch:

| condition (Surface `+0x50` flags, texture `+0x48`) | function | notes |
|---|---|---|
| flags & 0x4 | none (skipped) | invisible surface |
| texture == 0 | g_FlatFn | debug-colour flat (`world.md` §4.4) |
| flags & 0x80 | g_LightmapFn | two-pass by default (`world.md` §3-4) |
| flags & 0x8000 | g_PanningSkyFn | cloud-shadow layer (`sky.md`) |
| otherwise | g_GouraudFn | |

- **No translucency test:** the translucent flag 0x8 is never tested for the main world, so main-world polys are always
  opaque (STRICT, same function).
- **Draw order of the queue:** leaf visit order (bitstream pre-order), then the leaf's poly order, first occurrence wins.

### DrawAll mode (STRICT r_DrawBspPrepass@0x3f820, r_VLTagPolies@0x40340)
- Recursive walk of the Node tree from `WorldBsp +0x44`. At each node:
  - process the node's FastNode object list;
  - visit `sides[0]` if it has flag 8 and any of the 5 frustum points has `n·p − d ≤ 0`;
  - take the node poly if `n·cam − d > 0.001` and its sphere passes the **really-close** planes (stamped, mask
    written; sky-portal or queue as above);
  - visit `sides[1]` if it has flag 8 and any frustum point has `≥ 0`.
- Then the polygrids of **all** leaves are processed.
- Then the same sky / DrawWorld / per-poly tail as PVS mode.
- No PVS, no portals, no leaf frustum test.

### Clipping and submission
- Polys whose refined mask is non-zero are clipped in **camera space** by the strict clippers (STRICT
  ClipNear..ClipFar@0x40a0..0x4e30, dispatcher d3d_ClipPolygon@0x9290):
  - planes `z ≥ NearZ`, `z ≤ FarZ`, `|x| ≤ z`, `|y| ≤ z` (FOV-normalised camera space, `d3d_clipper.h:46-51`);
  - **no guard band**;
  - projected on the CPU with `m_DeviceTimesProjection` (D3D-style 0..1 depth between NearZ and FarZ);
  - submitted as TL vertices (FVF 0x1c4) with `DONOTCLIP|DONOTLIGHT|DONOTUPDATEEXTENTS` (0x1c).
- **FixTJunc** (0x10052c58, default 0) selects the poly's extra vertex stream (STRICT d3d_GetPolyVertices@0x8f20).
- **Near-plane gap (INFERENCE):** leaves and DrawAll node polys are tested against the 0.01 near plane, and the refine
  step tests only bits still set. A poly in a leaf whose sphere lies wholly beyond 0.01 but partly inside 7.0 keeps
  its near bit clear, so it is never clipped at NearZ: its z < 7 vertices project to depth < 0. Open issue O6.

### World models (solid and translucent)
These are objects (C.3). The draw paths are in `worldmodels.md` (native-read). Additions verified here:
- **Solid:** NATIVE 0x35be3 / 0x35dc7 call `r_StartDrawWorld(0)` / `r_EndDrawWorld(0)`. Both callers in the image pass
  mode 0, so **WORLDDRAW_BACKSIDE is dead** in 2.1. The body has no SetRenderState/DrawPrimitive of its own: it draws
  through the world poly function pointers 0x10052cdc..ce8.
- **Translucent:** the driver (STRICT d3d_DrawTranslucentWorldModels@0x35fa0 → 0x32d40) and the tree walk 0x337a0
  contain **no SetRenderState**. They draw under the group's translucent states.

## C.5 Renderer → engine feedback: FLAG_INTERNAL1 drives FLAG_WASDRAWN (new, high leverage)

- **Renderer side:**
  - STRICT d3d_ProcessParticleSystem@0x29f70 ORs **0x20000000** (FLAG_INTERNAL1, "Did the renderer see the object",
    RELEASED `basetypes_de.h:376`) into the object flags when it queues a particle system (NATIVE 0x2a03b
    `or eax, 0x20000000`).
  - r_DrawPolyGrid does the same after its sphere cull passes (NATIVE 0x2a4ed `or edx, 0x20000000`;
    WRITTEN_UNPROVEN `d3d_polygrid_queues.cpp:448`).
- **Engine side:** STRICT Client.exe cm_UpdateParticleSystems@0x19b0 and cm_UpdatePolyGrids@0x1c50 run each frame:
  1. clear 0x20000000 and 0x10;
  2. if neither FLAG_UPDATEUNSEEN (8) nor INTERNAL1 was set (and, for particles, no particles changed), skip the
     object;
  3. else set **FLAG_WASDRAWN (0x10)** and update: particle simulation and position, or the polygrid sprite
     animation.
- **Consequences:**
  - Game code depends on this: `PolyGridFX.cpp:198` skips its height-field update unless WASDRAWN (RELEASED).
  - **A replacement renderer that does not set FLAG_INTERNAL1 on drawn particle systems and polygrids freezes**
    unflagged particle systems and all non-always-update polygrids.
  - The original sets it only for systems that pass the frustum queue test and grids that pass the sphere cull.
  - Not set by d3d.ren for any other type (NATIVE scan for `0x20000000` in d3d.ren: only these two sites).

## C.6 Do the reconstructed algorithms reproduce the original visible sets?

| stage | status | evidence |
|---|---|---|
| Mode selection, leaf lists, portal test, bitstream walk, object collection and emission, attachments, polygrid leaf path, leaf and poly tagging, DrawAll walk, per-poly cull and dispatch | **STRICT** on retail and SDK D3D (most also on both soft images) | §C.2-C.4 |
| Object queue tests (sprite NOZ split, WM translucency, polygrid/model alpha, particle frustum, line systems), model visibility (0x12580) | STRICT | d3d_Process*@0x29b80.., ours_IsModelVisible@0x12580 |
| Frustum and plane construction (r_InitFrustrum2 0x13e00) | WRITTEN_UNPROVEN (FP evaluation order); wrapper r_InitFrustrum STRICT | `common_draw.cpp:6` |
| Frame setup (r_InitFrame 0x135c0): viewer leaf, NearZ 7, frame codes, LockPVS | WRITTEN_UNPROVEN; key instructions NATIVE (C.1, C.2.1) | |
| Engine placement: obj_AddNodeObjToBsp (Client 0x1ccd0) | WRITTEN_UNPROVEN, NATIVE-read | |
| Engine placement: obj_AddPolyGridToLeaves | WRITTEN_UNPROVEN, x87 only | |
| Engine placement: obj_FindMinimumNode, leaf recursion | STRICT | |
| Sky extents (r_CalcSkyExtents 0x2ce30) | WRITTEN_UNPROVEN; r_DrawSky STRICT | `sky.md` |

**Verdict (CLOSED_WITH_LIMITATIONS):**
- With the same inputs (SceneDesc, world, object placement), the reconstructed path reproduces the original **set**
  of tagged leaves, queued world polys, sky-portal polys and processed objects exactly, and their **order**.
- The remaining risk is floating-point borderline cases in the unproven frustum build. Those can flip a leaf or object
  whose sphere touches a plane (sub-ulp).
- The 0.9 px sky-extent threshold depends on the unproven extents function.

**Targeted differential test (trace.ren; no internal hooks needed):** wrap the real d3d.ren. After each inner
`RenderScene` returns, record:
1. the SceneDesc (mode, camera `+0xc4`/`+0xd0`, FOV `+0xb8`, rect `+0xa8`, far `+0xc0`, object code `+0x6c`), plus
   RenderContext `+0xc` before and after the call;
2. **the visible leaf set:** every leaf with `+0x26` == frame code;
3. **the tagged poly set:** WorldPoly `+0x3a` == code, with the clip mask `+0x3c`;
4. **the processed object set:** every object in the fast-node and leaf lists with `+0x6c` == SceneDesc `+0x6c`;
5. FLAG_INTERNAL1 on particle systems and polygrids, read **before** the engine clears it next frame;
6. the portal flags.

Then run the reconstructed walker offline on the same snapshot and diff the sets. For draw **order** a D3D call log is
needed: the DrawPrimitive sequence, with object or poly identity inferred from vertex positions. That is a separate
capture through the wrapper.

---

## C.7 Frame order, queues and render state

### C.7.1 Frame order (STRICT d3d_RenderScene@0x19970 unless noted)

| # | step | Z test / write | blend | fog | evidence |
|---|---|---|---|---|---|
| 0 | (engine) `ClearScreen(SCREEN\|RENDER)` → `d3d_Clear`: Z clear iff flag 2, colour iff flag 1; `Start3D` (BeginScene) | | | | STRICT d3d_Clear@0x19650, d3d_Start3D@0x1d0e0; RELEASED `BloodClientShell.cpp:2744-2752`, `de_codes.h:116-117` |
| 1 | r_InitFrame, light-scale maps, FILLMODE (Wireframe), identity D3D transforms, object PreFrame (queue reset) | | | | STRICT |
| 2 | Walk (C.2-C.4): sky-portal collection; **sky pass** (sky objects in SceneDesc order) | **off / off** | per sky object | sky fog range | `sky.md`; NATIVE 0x1b9e1 (ZWRITE 0), 0x1b9f0 (ZENABLE 0), restore 0x1bc8c/0x1bc9b |
| 3 | Per-poly dispatch: two-pass lightmap pass A drawn at once; other polys queued | LEQUAL / on | off | frame | STRICT r_VLTagPolies |
| 4 | r_EndDrawWorld: panning sky → lightmap texture pass (or single-pass) → Gouraud (+ additive fullbright) → flat | LEQUAL / on | per pass (`world.md` §4) | frame | NATIVE 0x19760..0x197c7 |
| 5 | Solid models | LEQUAL / on | off; SRCALPHA/INVSRCALPHA preset for internal passes | frame | STRICT d3d_DrawSolidModels@0x29c10 |
| 6 | Solid world models (world pipeline per model, lightmapped) | LEQUAL / on | as world | frame | NATIVE 0x35110 |
| 7 | Solid polygrids (base pass, then env pass at equal depth) | LEQUAL / on | off | frame | STRICT d3d_DrawSolidPolyGrids@0x2a2f0 |
| 8 | `d3d_SetTranslucentObjectStates`: blend on, SRCALPHA/INVSRCALPHA, Z write off | LEQUAL / **off** | src·a + dst·(1−a) | frame | STRICT@0x16880 |
| 9 | Translucent models | as 8 | as 8 (model internal passes may switch) | frame | STRICT@0x29cd0 |
| 10 | Particle systems (always in this group, even at alpha 255) | as 8 | as 8 | frame | STRICT@0x2a0b0 |
| 11 | Translucent polygrids | as 8 | as 8 | frame | STRICT@0x2cc90 |
| 12 | Line systems: texture unbound, **fog off** during the list | as 8 | as 8 | **off** | STRICT@0x24830 |
| 13 | Translucent world models (frame byte = object alpha; no back-face cull; no lightmap) | as 8 | as 8 | frame | STRICT@0x35fa0; `worldmodels.md` |
| 14 | Sprites, then the **NOZ list with ZENABLE FALSE**, ZENABLE restored | as 8; NOZ: **off / off** | as 8 | frame | STRICT d3d_DrawSprites@0x30630 |
| 15 | `d3d_UnsetTranslucentObjectStates(1)`: blend off, Z write on | | | | STRICT@0x16910 |
| 16 | **Light-add (screen flash) quad**, if LightAddPoly and ONE/ONE caps and any channel of SceneDesc `+0x5c` ≥ 0.001; colour = add × 255, untextured | **off / off** | **ONE / ONE** | **off** | NATIVE 0x194cc..0x195b2 (FOGENABLE 0, ZENABLE 0, ZWRITE 0, ALPHABLEND 1, SRC 2, DEST 2) |
| 17 | (engine) `End3D` (EndScene); HUD / 2D blits (PostUpdate); `FlipScreen` | n/a | colour-key blits | n/a | RELEASED `BloodClientShell.cpp:2936-3033`; STRICT d3d_End3D@0x1d120, d3d_SwapBuffers@0x1f430 |

- **Between groups:** `d3d_FlushObjectQueues` calls the engine callback `RenderStruct UnknownFunc_5` before each group
  from 5 to 14 (STRICT@0x29d80).
- **Queue order:** all object queues are DLinks filled with `dl_Insert(head, link)` (RELEASED `dlink.h:67-72`) and
  drawn head-first. **Within a group the draw order is the reverse of processing order.** Processing order is the walk
  order:
  - bitstream pre-order;
  - inside a fast node, client objects newest-first;
  - an object's attachments right after it, so they are drawn before it;
  - leaf polygrids at their leaf.
- **No depth sort anywhere** (STRICT queue functions; NATIVE: no sort routine on these lists).

### C.7.2 Opaque world variants (details in `world.md` §3-4; summary)

| variant | when | passes | blend | stage setup |
|---|---|---|---|---|
| Lightmapped, two-pass (default) | surface 0x80, LightMap = 1, caps, Force1Pass = 0 or invalid | A: LM × GlobalLightScale (immediate); B: texture batch | B: ZERO/SRCCOLOR (or DESTCOLOR/SRCCOLOR with Saturate); fullbright textures: SRCALPHA/SRCCOLOR | stage 0 MODULATE |
| Lightmapped, single-pass | Force1Pass = 1, ValidateDevice OK, ≥ 2 stages | T × diffuse × LM; fullbright re-pass | fullbright re-pass: blend on with **inherited** factors | stage 1 MODULATE (LM, CURRENT) |
| Gouraud | not lightmapped (or LightMap = 0) | T × (vertex colour × scale + dynamic lights) | off | stage 0 MODULATE |
| Gouraud fullbright | alpha-blend caps | second pass, white | SRCALPHA/ONE, fog off | |
| Panning sky (0x8000) | two-pass | cloud × vertex light, then base texture multiplied by pass B | off, then pass B | |
| Flat | no texture | untextured, diffuse = Surface* bits (debug colour) | off | texture disabled |

### C.7.3 Object groups: per-group state not covered above
- **Models:** `model.md` (TEXTUREMAPBLEND MODULATEALPHA, fullbright DECAL pass with fog off, tint, env, shadows).
  "Far" models are the only code that enables hardware culling (CULL_CCW, restored to NONE): NATIVE CULLMODE
  (state 0x16) sites 0x5315/0x5728/0x5fd7/0x63e8 in the model mesh unit, plus the default at 0x1caad.
- **Polygrids and particles:** no SetRenderState in r_DrawPolyGrid 0x2a360..0x2c850 or in the particle driver/batch
  (NATIVE call scan: only SetTexture, DrawPrimitive, DrawIndexedPrimitive). The env pass reuses pass 1's blend state.
- **Sprites:** **no SetRenderState or GetRenderState in either sprite body** (NATIVE call scan of r_DrawSprite
  0x307b0..0x32c52 and r_DrawRotatableSprite 0x2e7f0..0x30580: only SetTexture vtbl+0x98 and DrawPrimitive vtbl+0x70).
  Sprites inherit the group state exactly. See the corrections list.
- **Stage ops:** no object group sets texture-stage ops. Stage 0 stays MODULATE/MODULATE (TEXTURE, DIFFUSE) from the
  world pass unless a model pass left TEXTUREMAPBLEND MODULATEALPHA.
  - Quirk: with **InvertHack** = 1, `d3d_UnsetLightAddStates` leaves stage 0 COLOROP = **SELECTARG1** for the rest of
    the frame (STRICT@0x24130).

## C.8 Special objects

| item | behaviour | evidence |
|---|---|---|
| **PV weapon / FLAG_REALLYCLOSE (0x40)** | Model visibility uses `m_ReallyCloseClipPlanes` (near 0.01) instead of `m_ClipPlanes`. The draw forces the near clip bit and sets `g_NearZ = 0.01`. The model goes through the biased fallback 0x1000, which projects each vertex with `ProjectVertexWithBias(v, p, 7.0)`: x, y from the true z, **depth and rhw from z + 7**, so z = 0.01 maps to the old near plane. The weapon **depth-tests and writes Z against the world with no depth clear and no hardware Z bias**: world surfaces nearer than z + 7 occlude it. **DrawGuns** (0x10052cbc, default 1) = 0 skips REALLYCLOSE models. | NATIVE 0x125fd..0x12605 (plane set 0x1005288c), 0x11667..0x11675 (`or [0x10052554],1`; `mov [0x100525e4], 0x3c23d70a`), 0x1129e..0x112af (DrawGuns), 0x14e0..0x1501 (bias 0x40e00000); STRICT ProjectVertexWithBias@0x50f0; game use RELEASED `ViewWeapon.cpp:1315`, `ViewWeaponModel.cpp:87` |
| Muzzle flash | sprites with FLAG_SPRITEBIAS \| FLAG_NOLIGHT | RELEASED `ViewWeapon.cpp:473,478` |
| **FLAG_SPRITEBIAS** | View-space z bias −20 (clamped so z + bias ≥ NearZ); x, y unbiased, depth and rhw biased | STRICT OURS_D3D_BiasProjectSpriteVertex@0x2e6d0; bias value WRITTEN_UNPROVEN |
| **FLAG_SPRITE_NOZ** | separate list, drawn after all other sprites with ZENABLE FALSE (Z write already off) | STRICT d3d_ProcessSprite@0x305b0, d3d_DrawSprites@0x30630 |
| **Clipper polys** | a rotatable sprite with `+0x13c` HPOLY is clipped against that world poly's edges | WRITTEN_UNPROVEN `drawsprite.cpp:353+` (`sprite.md`) |
| **Decals** | **LT1 has no decal system.** Blood II bullet marks are OT_SPRITE, FLAG_ROTATEABLESPRITE, clipped with `ClipSprite(hObj, hPoly)` to the hit poly, colour 0.1/0.1/0.1, alpha 1. They draw in the sprite group with the translucent states, coplanar with the wall (LESSEQUAL, after the world). | RELEASED `ClientShellDLL/MarkSFX.cpp:121-147`, `client_de.h:1000-1003` |
| **Sky geometry and sky objects** | before the world; no Z; sky fog range; stage 1 disabled; scissor-like sky frustum | `sky.md`; NATIVE 0x1b9c0 state sequence above |
| **Screen flash** | step 16 above: additive full-viewport quad, last 3D draw | NATIVE |
| **HUD / 2D** | Blood II draws the HUD after `End3D` (outside the scene). A non-optimised blit inside 3D does EndScene / Blt / BeginScene and never touches Z. Optimised surfaces (OptimizeSurfaces, default 0; the game's advanced option sets 1) draw as tiles inside the scene with Z off. `d3d_LockScreen` locks the offscreen surface with no scene bracket (the caller must be outside 3D). RenderScene refuses to run inside optimised 2D. | STRICT d3d_ReallyBlitToScreen@0x1efe0, d3d_BlitToScreen@0x1f0f0, d3d_LockScreen@0x1ef00, d3d_StartOptimized2D@0x1e7f0, d3d_RenderScene; RELEASED `BloodClientShell.cpp:8582-8584`, `Splash.cpp:180-182` |

## C.9 Global render-state facts (whole-image NATIVE scan of SetRenderState call sites, vtbl+0x58)

- **No alpha test anywhere.** States 15 ALPHATESTENABLE, 24 ALPHAREF and 25 ALPHAFUNC are never set. Cut-outs exist
  only through blending, so an alpha-mask texture on an **opaque** queue (solid model, main world, solid world model)
  is drawn fully opaque (INFERENCE).
- **No hardware Z bias.** State 47 ZBIAS is never set. Depth offsets come only from the projection tricks in C.8.
- **ZFUNC:** set once (LESSEQUAL, defaults 0x1cb2f).
- **ZENABLE toggles:** light-add, sky objects, optimised 2D, NOZ sprites, ShowPVS, defaults and the model debug-box
  draw only. **ZWRITEENABLE** additionally changes in the translucent object states.
- **No depth clear inside RenderScene.** The viewport is referenced outside init/free only by `d3d_Clear`
  (0x19654, STRICT).
- **Culling:** device CULLMODE NONE except "far" models (C.7.3). All other back-face culling is in software:
  - world: `n·cam − d > 0.01`;
  - DrawAll node polys: `> 0.001`;
  - solid world models: `> 0.0001`;
  - near models: screen-area test;
  - translucent world models, sprites, particles, polygrids, lines: **none**.
- Fog is table fog (FOGTABLEMODE LINEAR) toggled per pass. The depth basis (Z vs W) for TL vertices is outside this
  section; see the fog section and open issue O7.

## C.10 Ordering-dependent behaviour a modern renderer can break

1. **Sky first, no depth, portals not drawn.**
   - Any world geometry that is visible through a sky portal (PVS-reachable, behind the portal) is drawn **over** the
     sky.
   - Rendering the sky last at max depth gives the same result only where nothing lies behind the portals. Preserve
     the order, or mask the sky with the sky-portal polys.
2. **Translucent groups are fixed by type:** models → particles → polygrids → lines → world models → sprites → NOZ
   sprites. They are unsorted, with Z write off. Re-sorting by depth, or merging groups into one OIT pass, changes
   overlaps, notably sprites drawn over translucent world-model water.
3. **Reverse insertion order within a group,** with attachments before their parent. Batching by texture reorders
   blended draws.
4. **Equal-depth multipass:**
   - two-pass lightmaps (pass B over pass A);
   - fullbright passes;
   - the solid polygrid env pass **replacing** the base pass (LESSEQUAL, blend off);
   - model fullbright, tint and env passes.
   - Depth-prepass or reverse-Z changes must keep equal-depth acceptance (same vertex math, LEQUAL).
5. **Translucent world models:** fixed stack order over the BSP (child 1 first, child 0 pushed), no back-face cull. Both
   faces blend in an order independent of the camera.
6. **Sky objects:** SceneDesc order, painter's algorithm; sky world models back-to-front by BSP.
7. **Inherited state:**
   - the one-pass fullbright blend factors come from whatever was last set (`world.md` §4.2);
   - sprite, particle, polygrid and translucent-WM states come from the group;
   - InvertHack leaves SELECTARG1.
   - A state-object renderer must model these explicitly.
8. **PV weapon:** no depth clear. Clearing depth or using a separate weapon pass hides the original wall clipping
   (C.8).
9. **Light-add flash after all 3D,** additive over translucents, before the HUD.
10. **Particles are always blended,** even with object alpha 255. Line systems are never fogged.

---

## C.11 Ray-tracing / path-tracing classification

| class | Blood II members | geometry source | acceleration structure | per-frame update | ray-visibility notes |
|---|---|---|---|---|---|
| Static world | main-world polys (WorldBsp `+0x4c`/`+0x50`), base or FixTJunc vertex stream | load time, immutable | **one immutable BLAS** | none. Lightmaps (dynamic-light rebuilds), panning-sky UVs and texture animation are material/texture updates, not geometry. | Exclude flag 0x4 (invisible) surfaces from ray-visible geometry. Treat flag 0x10 sky portals as **sky emitters/miss surfaces** (rays hitting them sample the sky). Main-world polys are always opaque; the 0x8 flag is ignored by the raster path. |
| Moving rigid world models | doors, platforms, rotating brushes (OT_WORLDMODEL), containers | `m_pOriginalBsp` in model-local space, never rewritten | **immutable BLAS per world model** | **TLAS instance transform** = `m_Transform` (`+0x12c`, engine STRICT obj_SetupWorldModelTransform@0x1ce10) | Translucent iff the first poly surface has 0x8: whole-model alpha, no back-face cull, no lightmap. Native dynamic lights evaluate at the original (untransformed) vertex positions (`worldmodels.md`). |
| Animated / deforming models | characters, PV weapon (OT_MODEL) | pose per frame, LOD drops faces with distance (`model.md`) | BLAS per instance | **refit per frame** for the pose; **rebuild when the LOD level changes topology** (or pin LOD 0 for rays) | Solid iff alpha 255. Tint, fullbright, env and shadow passes are shading, not geometry. Exclude REALLYCLOSE models from secondary rays (they are camera-relative and depth-hacked); the D renderer excludes them from shadows (SIBLING_HYPOTHESIS, `doc/modernisation.md:151-152`). |
| Billboards | sprites (camera-facing), particles (screen-space squares) | built per frame in camera/screen space | not representable as camera-independent geometry | rebuild or skip | Primary visibility: keep rasterised. For rays use procedural camera-facing intersection or omit. **Rotatable sprites** (bullet marks, flat effects) are world-oriented quads and can be geometry (any-hit alpha). |
| Procedural / dynamic | polygrids (height-field water) | per-frame heights (engine), fixed w × h topology | BLAS per grid | **refit** (vertex update, topology constant); env pass is shading | Solid iff alpha 255. Leaf-linked; updated only when the renderer set INTERNAL1 (C.5). |
| Procedural / dynamic | line systems | 1-pixel D3D lines | none | n/a | Not ray-traceable (no width); raster overlay. |
| Alpha-tested / transparent | none natively alpha-tested (C.9); transparency is object alpha × texture alpha with blending | | | | For RT, alpha-mask textures (DTX_ALPHAMASKS, 4-bit cut-outs; soft.ren cutoff `+0x1e`) are candidates for any-hit tests only where the raster path blends them (translucent groups). Opaque queues ignore texture alpha. |
| Non-geometric | sky (separate camera, parallax miniature, no depth), light-add flash, table fog, GlobalLightScale, dynamic lights | | | | Sky: render a sky environment from `ViewParams.SkyViewPos` (STRICT r_SetupSkyStuff@0x13240) and use it for misses and sky-portal hits. The flash is a post-process add. Fog is a participating-medium approximation. |

### Camera visibility vs ray visibility
- **The raster path processes only what the PVS walk reaches** (C.2-C.4): objects, polygrids and dynamic lights
  outside the camera's PVS or frustum never reach any handler.
  - Lights are capped at 40 for objects.
  - Polys are culled per leaf.
- **For RT:**
  - **Static world:** use the whole world BSP (all polys are loaded on the client), not the tagged set.
  - **Objects:** a legacy plugin can enumerate every client object in the world tree by walking all fast-node lists
    from the tail and stopping at `+0x124` ≠ 0. That is exactly the DrawAll / fallback path (C.3). Polygrids come from
    the leaf links.
  - **Lights:** enumerate them the same way for off-screen shadow casters and emitters.
- **Limitation:** the server only replicates objects that its PVS visit from the client's view reaches (C.3). Objects
  outside it may be stale or absent on the client, so off-PVS shadows and reflections of server objects are not
  reliable. This is engine behaviour; no renderer can see objects the client does not have.
- **Portals and invisible surfaces:**
  - UserPortals (PORTAL_OPEN) gate visibility only; they are not geometry. Closed doors occlude through their own
    world-model geometry.
  - Invisible (0x4) surfaces must not occlude rays.
  - Sky-portal (0x10) surfaces must not occlude rays; they return sky radiance.
- **PV weapon, view-space sprites and particles** are camera-relative. Keep them raster-only, or give them proxy
  geometry flagged "no shadow".

---

## Corrections to existing docs and headers

1. `docs/seed_pass/renderer.md` A05: "frame_ticks@0x6c".
   **New:** SceneDesc `+0x6c` is the **WORD object frame code** returned by `om_IncFrameCode`.
   Evidence: STRICT Client cm_Render@0xfb40 (0xfd8b, 0xfda2), STRICT om_IncFrameCode@0x425a0; NATIVE d3d 0x138c5.
   The same applies to `d3d_draw.cpp:139` `m_FrameTicks`.
2. `renderer.md` A10: "RenderScene iterates SceneDesc.obj_list[0..obj_count) and calls a per-ObjectType handler …
   FLAG_VISIBLE gates the draw".
   **New:** the list is used **only when draw mode == 2 (OBJECTLIST)**, with **no FLAG_VISIBLE test**. In NORMAL mode
   objects come solely from the BSP/PVS walk, where the collector tests FLAG_VISIBLE.
   Evidence: NATIVE 0x19fd7..0x1a02a; STRICT r_CollectLeafObjects. The cited `0x1ba75 test eax,1` is in the sky-object
   pass.
3. `port_notes/worldmodels.md` "Queueing": "There is no renderer-side frustum or visibility test. The engine decides
   which world models are in the object list."
   **New:** the renderer's own PVS walk decides. World models are reached through the engine's fast-node placement
   (sphere filtering at each split and at visible leaves). There is no per-model frustum test after that.
   Evidence: STRICT r_WalkVisibleFastNode, r_CollectLeafObjects; Client obj_FindMinimumNode.
4. `port_notes/sprite.md` "Render state (candidate): … the states are saved and restored around each sprite".
   **New:** the native sprite bodies contain **no** Get/SetRenderState calls; sprites inherit the group state.
   Evidence: NATIVE call scan of 0x307b0..0x32c52 and 0x2e7f0..0x30580.
   Also: canonical `recon/renderer/common/drawsprite.cpp:541-555,625-627` (per-sprite state save/restore,
   FLAG2_ADDITIVE / FLAG2_MULTIPLY, FLAG_FOGDISABLE) is **not native**. It is WRITTEN_UNPROVEN residue with an AVP2
   origin and must not be ported.
5. `common/world_visibility.cpp` labels (names only; the strict code is unaffected):

   | label | address | actual meaning (NATIVE ViewParams offsets and RConVar names) |
   |---|---|---|
   | `g_SkyClipPlanes` | 0x5282c | `ViewParams.m_ClipPlanes`, near = 7 |
   | `g_WorldClipPlanes` | 0x5288c | `m_ReallyCloseClipPlanes`, near = 0.01 |
   | `g_pWorldBounds` | 0x52928 | the viewer leaf |
   | `g_CV_DrawWorld` | 0x52b90 | cvar "DrawAll" |
   | `g_UnknownWorldDrawSwitch4e104` | 0x4e104 | "DrawWorld" |
   | `g_UnknownWorldDrawSwitch52c40` | 0x52c40 | "ShowPVS" |
   | `g_nSkyClipperPolies` | 0x54fd0 | the frame world-poly queue count |

   The comment at `world_visibility.cpp:334` ("g_SkyClipPlanes belongs to a different view") is wrong: both sets
   belong to the main view.
6. `port_notes/world.md` §2 item 4 lists the groups without the per-group `UnknownFunc_5` engine callback.
   Add: d3d calls `RenderStruct UnknownFunc_5` before each object group (STRICT d3d_FlushObjectQueues@0x29d80).
7. `port_notes/model.md` "FLAG_REALLYCLOSE uses the biased fallback (0x1000) with z-bias 7.0" is incomplete. Add:
   - the bias moves depth **away** (depth of z + 7, so 0.01 lands on the old near plane);
   - the near clip bit is forced;
   - there is no depth clear;
   - **DrawGuns** = 0 skips these models.
   Evidence: NATIVE (C.8).
8. `renderer.md` / port notes: **new ABI duty.** The renderer must OR FLAG_INTERNAL1 (0x20000000) into drawn particle
   systems and polygrids, or the engine stops updating them (C.5).
9. External D renderer (SIBLING): `source/lt_objects.d:75-96 ForEachWorldObject` draws every world-tree object. That
   equals native behaviour only in DrawAll mode; native NORMAL mode is PVS + portal + frustum limited (C.2-C.4).

## Open issues (6-point format)

**O1. Frustum build not strict (r_InitFrustrum2 0x13e00, r_InitFrame 0x135c0).**
1. Unknown: exact FP evaluation order of the plane, frustum-point and projection construction.
2. Why it matters: borderline sphere/plane tests (leaf, object, portal) could flip.
3. Affects: classic, legacy_plugin (bit-exact visible sets).
4. Checked: wrapper r_InitFrustrum is STRICT; key constants are NATIVE (NearZ 7.0, −1e-4 side epsilon, 0.01
   really-close).
5. Resolves: strict reconstruction of 0x13e00 / 0x135c0, or the trace.ren set diff in C.6.
6. Blocks now: no (the algorithm is known; only sub-ulp borderline cases remain).

**O2. Visible-set and draw-order differential capture.**
1. Unknown: runtime confirmation that the reconstructed walker matches on real maps (portals open and closed,
   LockPVS, wrapping frame codes).
2. Why: to close C.6 without the limitation.
3. Affects: classic, legacy_plugin.
4. Checked: all walker stages are STRICT.
5. Resolves: the trace.ren protocol in C.6, plus a D3D call log for order.
6. Blocks now: no.

**O3. Translucent texture-alpha source on hardware.**
This is `world.md` §6.6 (1555 normal format: alpha 0 except fullbright entries; ALPHAOP MODULATE). It decides whether
blended groups use texture alpha.
- Affects: classic, legacy_plugin, x64.
- Resolves: a D3D state and texture capture of one translucent draw.
- Blocks now: **yes**, for translucent group parity.

**O4. Viewer leaf with zero leaf lists, or camera in solid space.**
1. Unknown: whether shipped maps contain leaves with nLeafLists = 0. If so, the world and polygrids vanish for that
   frame (fallback path, C.3).
2. Why: an unexpected blank world.
3. Affects: classic.
4. Checked: STRICT fallback branch.
5. Resolves: a tool scan of all `.dat` leaf tables (count leaves with n = 0), plus trace.ren.
6. Blocks now: no.

**O5. Sprite draw bodies unproven, with invented state code in source.**
1. Unknown: the exact billboard, rotatable and clipper-poly math (r_DrawSprite 0x307b0, r_DrawRotatableSprite
   0x2e7f0).
2. Why: sprite size, colour and bias parity.
3. Affects: classic, legacy_plugin.
4. Checked: no render-state calls natively; strict helpers.
5. Resolves: reconstruction of the two bodies with the native call graph; remove the AVP2 state block.
6. Blocks now: no (use C.7 and C.8 state facts).

**O6. Near-plane gap (polys between 0.01 and 7 units in non-viewer leaves).**
1. Unknown: whether such polys reach D3D with depth < 0, and what the hardware or dgVoodoo does with them.
2. Why: rare near-wall artefacts.
3. Affects: classic.
4. Checked: STRICT mask logic (C.4).
5. Resolves: a D3D vertex capture near thin walls.
6. Blocks now: no (a modern clipper will clip them).

**O7. Table-fog depth basis for TL vertices (Z vs W).**
1. Unknown: whether FogNearZ / FogFarZ (world units) map to W (eye-space) fog.
2. Why: fog appearance in every pass.
3. Affects: classic, x64.
4. Checked: FOGTABLEMODE LINEAR and world-unit start/end (STRICT ReadExtraConsoleVariables).
5. Resolves: a device-caps (WFOG) and visual capture under the wrapper.
6. Blocks now: no (belongs to the fog section).

**O8. PV weapon occlusion appearance.**
1. Unknown: a visual confirmation that walls nearer than z + 7 cut the weapon in the original.
2. Why: a modern weapon pass with a depth clear would differ.
3. Affects: classic, temporal (depth used for TAA/DLSS motion and reprojection).
4. Checked: NATIVE (C.8).
5. Resolves: a capture standing against a wall.
6. Blocks now: no.

**O9. Off-PVS object availability for ray tracing.**
1. Unknown: how long the client keeps objects that left the server's PVS for this client, and whether their state
   freezes.
2. Why: off-screen shadow casters and reflections.
3. Affects: rt, pt.
4. Checked: STRICT server ShouldSendToClients / VisitPVS usage.
5. Resolves: engine study of client object removal and update on PVS exit, plus a runtime log.
6. Blocks now: no (RT only).

**O10. DRAWMODE_OBJECTLIST with lights.**
1. Unknown: whether an OT_LIGHT in RenderObjects faults (null world; INFERENCE).
2. Why: robustness of a legacy plugin.
3. Affects: legacy_plugin.
4. Checked: NATIVE 0x2424f, 0x1360d.
5. Resolves: a test call under the wrapper, or a guard in the new renderer.
6. Blocks now: no (Blood II never calls RenderObjects).
