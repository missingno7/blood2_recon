<!-- Copy of candidates/c1201-data/REPORT.md (private lane folder; relative links point there). Promoted variant: data2.patch.json (world_visibility includes the shared header only in its RENDERER_SOFT block; see README). -->
# Renderer data ownership

The [single patch](data.patch.json) covers the active renderer consumers of DATA-04, DATA-01, and DATA-02. It contains 29 hash-checked source edits and two created headers across 30 manifest objects. Both historical D3D images and both software images passed the stock scratch build and the repository’s strict-row, relocation-conflict, and protected-row comparisons. Receipt publication remains blocked. [Scratch verification](scratch-verification.json)

## Whole-image verification

| Renderer image | All strict rows | Patch scope | DATA-04 queue objects | DATA-01 far-Z witnesses | DATA-02 view objects | Binding conflicts |
| --- | --- | --- | --- | --- | --- | --- |
| `d3d.ren` | 384 → 384 | 222 → 222 | 50 → 50 | 15 → 15 | 215 → 215 | 0 → 0 |
| `d3d.ren@sdk24.2a` | 268 → 268 | 106 → 106 | 23 → 23 | 14 → 14 | 103 → 103 | 0 → 0 |
| `soft.ren` | 154 → 154 | 35 → 35 | — | 12 → 12 | 35 → 35 | 4 → 4 |
| `soft.ren@sdk24.2a` | 139 → 139 | 27 → 27 | — | 11 → 11 | 27 → 27 | 2 → 2 |

DATA-01 covers `common_draw` and the D3D `d3d_particle_driver`. DATA-02 covers each object in the consumer table except `d3d_world_dispatch`, which belongs to DATA-04. The manifest accounts for all 68 object/image combinations, including `drawsprite_xform`, SDK software `d3d_clip` and `d3d_model_draw`, and the SDK-only `d3d_world_material`. [Per-object strict counts](full-image-counts.md)

The scratch build used `scripts/agent/scratch.py --worker` on the retained `search.py --keep` tree `build/agent/tmp/s-uts4k3x3`, after checking that all 31 staged files matched the patch byte for byte. It returned `rc=0` after 195 compiler calls. The comparisons used the stock `promote.protect` and `ledgercheck.compare` routines against baseline `2fdda4e82db8d066af6008dbc077bbf7b6640362926297eafd7a7acac7b1bd29`. Both returned empty failure lists. The four images retained all previously strict statuses, RVAs, and extents and their protected rows. [Scratch build log](scratch-four-images.json)

`search.py` reached staging in two attempts. The traced retry identified `evidence.put` → `agentlib.atomic_bytes` → `tempfile.mkstemp`. An isolated call to that same stock artifact-write step returned `PermissionError [Errno 13]` when opening a temporary file with the prefix `recon/experiments/patches/.14ca53afdbfea6ddcc0791e94168facbdb83070697a132399ad083729cb1f335.json.`. The Windows `tempfile` loop retried indefinitely. Both lane search processes were stopped. Search result path and `safe` are unavailable. The patch can resume at the same `search.py --suite renderer --tu <objects in tus.txt> --patch candidates/c1201-data/data.patch.json --meta candidates/c1201-data/round-1.json` command once the standard artifact directory permits temporary-file creation. [Search trace](search-2.stderr.txt) · [Object list](tus.txt)

`context.py record` stored the resumable lane handoff. [Handoff receipt](../../recon/results/20261201T200830828332Z-c1201-data-da241a8ecb67.json)

## Changes and evidence

| Data row | Change and native discriminator |
| --- | --- |
| DATA-04 | `ours_d3d_texture_queue.h` declares the measured `TextureQ` node and `TextureQ *g_LMQHead`. `d3d_draw` defines the head. `d3d_panning_sky`, `d3d_world_cached`, `d3d_world_dispatch`, and `d3d_world_lightmap_dualpass` use the shared declaration directly. The native dispatcher follows the list at node `+0x08` and fetches the polygon chain at `+0x04`. The legacy head spelling bound to retail `0x52ff8` and SDK `0x48fe8`. The corrected decorated symbol must bind at those same RVAs. |
| DATA-01 | `common_draw` now reads `g_ViewParams.m_FarZ` when constructing the perspective matrix. The preceding far-plane clamp stores into the argument view at `+0x8c`. The particle driver shares the layout and already reads the same main-view member. |
| DATA-02 | `ours_lt1_view_params.h` holds the measured `0x3cc` layout and both externs. `common_draw` defines the main view. The D3D and software sky TUs each define the sky view for their image. The header uses reconstruction field names and retains the unrecovered spans. Retail D3D sky draw and sky-object dispatch pass the independent sky address at `0x2e3a6` and `0x1bab9`. The SDK uses `0x2a841` and `0x1a5ba`. |

The shared layout carries the frustum displacements for near/far depth (`0x88`/`0x8c`), inverse-view/projection/view/device-times-projection/full matrices (`0x9c`/`0xdc`/`0x11c`/`0x15c`/`0x1dc`), fast projection (`0x21c`), view points (`0x234`), camera/world/really-close plane arrays (`0x270`/`0x2d0`/`0x330`), basis vectors (`0x390`/`0x39c`/`0x3a8`), position (`0x3b4`), and sky position (`0x3c0`). The basis field order follows the native frustum setup with the existing released `Mat_GetBasisVectors` argument order. The independently stored views use one `ViewBoxDef` at offset zero.

## Checked relocations

| Renderer image | Main view RVA | Sky view RVA in strict binding table | Far-Z operand site → target RVA | LMQ head RVA | Texture/polygon bank RVAs |
| --- | --- | --- | --- | --- | --- |
| `d3d.ren` | `0x5255c` | `0x53750` | `0x147a5` and particle `0xbeda` → `0x525e8` | `0x52ff8` | `0x52ffc` / `0x53018` |
| `d3d.ren@sdk24.2a` | `0x4854c` | `0x49740` | `0x15d05` and particle `0xd91a` → `0x485d8` | `0x48fe8` | `0x48fec` / `0x49008` |
| `soft.ren` | `0x3b3fc` | `0x3bc10` | `0x2ce1` → `0x3b488` | — | — |
| `soft.ren@sdk24.2a` | `0x373ec` | No strict sky-address witness | `0x2cc4` → `0x37478` | — | — |

In `r_InitFrustrum2`, the corresponding DIR32 relocation changes from `?g_OURS_ProjectionFarZ@@3MA` plus zero to `?g_ViewParams@@3UViewParams@@A` plus `0x8c` at the same native operand site in all four images. The particle witnesses already use the latter relocation. The separate argument stores at D3D retail `0x13e78`, D3D SDK `0x15408`, soft retail `0x23ae`, and soft SDK `0x23c7` still address `+0x8c` through the incoming view pointer. Table sites are the relocation operands, two bytes into the D3D instructions cited in the AVP2 report. [COFF and PE operand reads](far-z-relocations.json) · [Whole-image object witnesses](native-view-operands.json)

The LMQ checks bind `?g_LMQHead@@3PAUPolyQ@@A` before and `?g_LMQHead@@3PAUTextureQ@@A` after to the same head RVA in each D3D image. `g_TextureQBank` and `g_ObjectQueueBank` retain their distinct bindings. Thirteen retail and six SDK DIR32 sites in accepted functions resolve to the original head slot. See [bindings-queue.json](bindings-queue.json), [bindings-view.json](bindings-view.json), and [LMQ operand sites](lmq-relocations.json).

Native disassembly shows the matrix address additions, plane-array accesses, and three basis addresses in all four copies of `r_InitFrustrum2`. Retail D3D uses `0x39c`, `0x390`, and `0x3a8`, in the order right, up, and forward. The earlier sky partial happened to label the first two in reverse order and used neither. See [native frustum displacements](native-frustum-displacements.json).

## Tested families

- The five DATA-04 TUs retained their individual object-local strict counts in both D3D images. The head and both banks resolved to their original RVAs in the five-object relocation check. The manifest builds none of these five TUs into a software image.
- The initial shared-layout consumer sweep exposed one SDK strict regression in `d3d_model_core.obj!ours_IsModelVisible` at RVA `0x13a60`. The first changed byte at `+0x9e` marked 12 differing bytes across the three x87 multiply/load pairs. The native operand sequence loads from the plane at `[edx]`, `[edx+4]`, `[edx+8]` first. The initial typed expression loaded the position first. The displacement and frame checks pointed to the released `DIST_TO_PLANE` expression with the plane normal first. It restored zero differing bytes and the local SDK strict count of eight. Retail retained ten object-local strict rows and zero differing bytes at the visibility anchor.
- The particle-system initializer had different compiler-generated `__…` names in the per-object probes. The retail rows both had RVA `0x2a150` and extent 48. The SDK rows both had RVA `0x28150` and extent 32. The region gate identifies them by their existing manifest pattern.

## Non-strict rows and remaining migration

`r_InitFrame` retains its existing residue in all four images. Its first differing byte is `+0x67` in retail D3D, `+0x46` in SDK D3D, `+0x75` in retail soft, and `+0x4d` in SDK soft. SDK D3D also retains the sky polygon residue at `+0x0` and cached-world texture-batch residue at `+0x5`. The software sprite helpers and SDK `PolyGridDrawPass` now name `ViewParams` in their decorated identities. These bodies remain unproven. The two software `r_DrawRotatableSprite` copies first differ at `+0x0`. [All scoped non-strict rows](non-strict.tsv)

All active `ViewParams` consumers have migrated. The archived and unbuilt `d3d_translucent_world_tree.cpp` still has a partial declaration. Its active successor `d3d_worldmodel_queues.cpp` uses the shared header.

| Data row | Report-only finding |
| --- | --- |
| DATA-03 | Retail texel scales occupy two U/V pairs at `0x53550` through `0x5355f`. The bound-pointer array starts at `0x53560` and palette state at `0x53568`. SDK lightmap writes target `0x49540` and `0x49544`, and SDK normal U/V use `0x4954c` and `0x49548`. A later declaration cleanup must preserve those per-image storage boundaries. |
| DATA-05 | The measured clip classification flags are automatic scratch. Retail near and left use `[ebp-0x104]` at `0x40d0` and `0x4380`. SDK plain near uses the same home at `0x97dd`. The descendant static arrays provide no LT1 storage evidence. |
| DATA-06 | The lightmaps-only mirror binds at `0x52b58` retail and `0x48b48` SDK. The console descriptor table is a separate allocation at `0x4e194` and `0x44194`. Its loader relocations identify the name and mirror pointers. |

[Campaign native evidence for DATA-01 through DATA-06](../../docs/experiments/2026-12-01-campaign/lanes/c1201-avp2.md)
