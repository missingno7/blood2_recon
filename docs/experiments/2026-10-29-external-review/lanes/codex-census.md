# Blood II blocker census

Diagnostic only. Run `python -B candidates/codex-census/census.py` to regenerate both outputs. No compilation, oracle mutation, verifier change, ledger publication, promotion, or acceptance is performed.

All 951 non-strict rows across eight images are classified. The binding-only frontier is 6 rows / 1328 B in 3 same-object `.data1` / `cppeh1.0.3` target-conflict components. 264 rows have declared-location code differences; another 68 of 72 identified missing-locator rows also differ in code. 36 ambiguous owner rows already have a declared retained owner, so they offer zero new strict rows. The measured Blood II backlog differs substantially from the Hercules reference-only backlog.

## Method

All eight image result arrays are enumerated by `(image, object, symbol)`; strict means only `EXACT_MATCH` or `FUNCTION_MATCH_STRICT`. Counts/bytes below are emitted COFF rows/extents, including padding, duplicate copies, protected NOT_LINKED and IGNORED rows; they are not unique native function coverage.

The ordinary object caches are `build/engine/<image>`, `build/renderer/<image>` and `build/drivers/<image>`. Promotion also retains clean snapshots under `build/agent/baseline/<digest>`. The census first selects a coherent retained baseline whose complete eight-image status equals all current reports, falling back to the ordinary caches only when no such snapshot exists. Only objects named by the status snapshot enter the replay, so old extra cache files do not contaminate the census. Manifests supply locators, owner names, absence and ignore declarations; library funclet layout and renderer symbol resolution follow the existing build scripts. The ledger uses the existing ledgercheck.stable_symbol identity for uniquely declared generated-name regexes. The unchanged `engverify.verify` is replayed sequentially against cached objects, with the existing driver wrappers. Every recorded row is compared for status, size, location, checks and problems; drift is OTHER and cannot enter a reference-only unlock count. Accepted TSV claims are cross-checked against the snapshot.

CODE_DIFFERS reports differing non-relocation bytes and the first section-relative offset over the entire object extent at the declared RVA. Raw differences are also retained in JSON. BINDING_ONLY means equality outside COFF relocation fields plus a named failing verifier target check; masked equality grants no acceptance. AMBIGUOUS_DUPLICATE separates several byte locations from several possible retained COMDAT owners. A complete overlapping diagnostic search includes the tiny patterns skipped by objmatch and counts all hits (JSON lists the first 32). It never accepts a tiny match.

For unlocated rows, candidate locations can come from a same-image ledger-backed strict body, an independent ledger-backed strict caller binding, an exact decorated inventory symbol, or the requested `codex-unlocated/REPORT.md` native review. Evidence is recorded per candidate. Missing-locator rows remain UNLOCATED_NO_LOCATOR even when their simultaneous code debt is nonzero. A native candidate is not an accepted locator. UNLOCATED_NO_NATIVE is restricted to an existing manifest/layout absence declaration with no complete pattern hit; it does not claim new proof of inlining or elimination. No-hit rows lacking that evidence are OTHER (native identity unresolved), never guessed NOT_LINKED.

## Snapshot and validation

Input files hashed: 828. Inputs stable during run: True. Runtime: 8.47 s. Rebuilds: 0. Gate: not run (diagnostic lane).

Selected cache: `build/agent/baseline/6d72f6b8dcfd1bafb6123a154e908f0ec83ea871c3ad80abc85c720525870435`. all eight complete status documents equal retained clean baseline.

| Image | Strict rows / bytes, before = after snapshot | Cache replay drift | Ledger drift |
|---|---:|---:|---:|
| Server.dll | 1651 / 188186 | 0 | 0 |
| Client.exe | 2244 / 344986 | 0 | 0 |
| d3d.ren | 352 / 194784 | 0 | 0 |
| soft.ren | 154 / 29680 | 0 | 0 |
| d3d.ren@sdk24.2a | 247 / 76576 | 0 | 0 |
| soft.ren@sdk24.2a | 139 / 26016 | 0 | 0 |
| softsnd.dll | 182 / 21462 | 0 | 0 |
| ima.dll | 90 / 7055 | 0 | 0 |

"After" means this read-only census observed the same input hashes, not a fresh build or promoted result.

| Validation | Result | Actual |
|---|---|---|
| Client.exe / Huffman.obj / ?Decode@Huffman@@QAEHPAXK0AAK@Z | PASS | EXACT_MATCH |
| Client.exe / ClientMgr.obj / ?cm_SetMasterPalette@@YAXPAVCClientMgr@@PAD@Z | PASS | EXACT_MATCH |
| Client.exe / palette_mgr.obj / ?pal_GetPalette@@YAPAUDEPalette@@PAUDEPalMgr_t@@PAKPAUDEColor_t@@@Z | PASS | EXACT_MATCH |
| Client.exe NetMgr.obj ?ReallySendPacket@ | PASS | UNLOCATED_NO_LOCATOR; 244 B differ, first 0x2af |
| Client.exe NetMgr.obj ?CheckUnguaranteedInternal@ | PASS | UNLOCATED_NO_LOCATOR; 23 B differ, first 0xdd |
| Client.exe ServerMgr.obj ?sm_SetPortalFlags@@ | PASS | UNLOCATED_NO_LOCATOR; 454 B differ, first 0x5 |
| Server.dll de_objects.obj ?MatMul@@ | PASS | UNLOCATED_NO_LOCATOR; 11 B differ, first 0x1b |
| soft.ren soft_gradients_affine.obj ??0CGradientsAffine@@ | PASS | BINDING_ONLY; 0 B differ, first None |
| soft.ren soft_gradients_affine.obj ?Init@CGradientsAffine@@ | PASS | BINDING_ONLY; 0 B differ, first None |
| soft.ren soft_gradients_perspective.obj ??0CGradientsPerspective@@ | PASS | BINDING_ONLY; 0 B differ, first None |
| soft.ren@sdk24.2a soft_gradients_perspective.obj ?SetupRoundingModifiers@ | PASS | BINDING_ONLY; 0 B differ, first None |
| ima.dll ima.obj ?AddPlayList@ | PASS | CODE_DIFFERS; 14 B differ, first 0x65 |
| d3d.ren@sdk24.2a d3d_clip.obj ?d3d_CopyNoExtra@@ | PASS | AMBIGUOUS_DUPLICATE |
| softsnd.dll struct_bank.obj ?sb_FreeAll@@ | PASS | UNLOCATED_NO_NATIVE |
| Server.dll MoveObject.obj ?MatMul@@ | PASS | OTHER |

## Per-image classes

| Image | Non-strict | CODE_DIFFERS | BINDING_ONLY | AMBIGUOUS_DUPLICATE | UNLOCATED_NO_LOCATOR | UNLOCATED_NO_NATIVE | OTHER |
|---|---:|---:|---:|---:|---:|---:|---:|
| Server.dll | 202 | 26 / 12391 B | 0 / 0 B | 27 / 750 B | 9 / 1308 B | 85 / 7269 B | 55 / 5981 B |
| Client.exe | 279 | 129 / 101632 B | 0 / 0 B | 34 / 720 B | 16 / 7376 B | 68 / 6133 B | 32 / 6015 B |
| d3d.ren | 171 | 31 / 58944 B | 0 / 0 B | 36 / 19056 B | 44 / 29552 B | 13 / 1056 B | 47 / 11776 B |
| soft.ren | 45 | 10 / 14640 B | 4 / 1072 B | 5 / 112 B | 1 / 272 B | 9 / 416 B | 16 / 9792 B |
| d3d.ren@sdk24.2a | 139 | 47 / 76208 B | 0 / 0 B | 5 / 304 B | 0 / 0 B | 10 / 912 B | 77 / 31792 B |
| soft.ren@sdk24.2a | 66 | 18 / 19696 B | 2 / 256 B | 8 / 160 B | 2 / 752 B | 13 / 752 B | 23 / 10432 B |
| softsnd.dll | 45 | 0 / 0 B | 0 / 0 B | 0 / 0 B | 0 / 0 B | 40 / 3813 B | 5 / 82 B |
| ima.dll | 4 | 3 / 576 B | 0 / 0 B | 0 / 0 B | 0 / 0 B | 1 / 64 B | 0 / 0 B |

Every cell is rows / object bytes. All non-strict rows, source identities, first differences, relocation symbols/owner objects and classification reasons are in `census.json`.

## Top 30 blockers

Sorted by sole-blocker instruction-equal unlock upper bound (rows, then bytes), then affected rows/bytes. "Unlock" is conditional on a correct evidence-backed resolution and a fresh strict gate; it is never an acceptance prediction. Ambiguous-location rows can expose further target checks once located. A retained-owner choice counts at most one row per competing owner group; other copies may need IGNORED rather than strict status. Copies whose retained owner is already declared have zero strict unlock. Affected rows include joint prerequisites and code debt, so summing blocker columns double-counts rows. Code work and unknown native identity have zero reference-only unlock. Missing locators with differing code also have zero immediate unlock.

| # | Image | Blocker | Unlock ceiling rows / B | Affected rows / B |
|---:|---|---|---:|---:|
| 1 | soft.ren | binding: `Resolve target ownership: soft_gradients_affine.obj!.data1 / soft_gradients_affine.obj!cppeh1.0.3` | 2 / 816 | 2 / 816 |
| 2 | soft.ren@sdk24.2a | binding: `Resolve target ownership: soft_gradients_perspective.obj!.data1 / soft_gradients_perspective.obj!cppeh1.0.3` | 2 / 256 | 2 / 256 |
| 3 | soft.ren | binding: `Resolve target ownership: soft_gradients_perspective.obj!.data1 / soft_gradients_perspective.obj!cppeh1.0.3` | 2 / 256 | 2 / 256 |
| 4 | Client.exe | duplicate_location: `Locate duplicate body ??_GCBaseDriver@@UAEPAXI@Z` | 2 / 64 | 2 / 64 |
| 5 | Client.exe | duplicate_location: `Locate duplicate body ??_GNetSession@@UAEPAXI@Z` | 2 / 64 | 2 / 64 |
| 6 | Server.dll | duplicate_location: `Locate duplicate body ??_GCBaseDriver@@UAEPAXI@Z` | 2 / 58 | 2 / 58 |
| 7 | Server.dll | duplicate_location: `Locate duplicate body ??_GNetSession@@UAEPAXI@Z` | 2 / 58 | 2 / 58 |
| 8 | soft.ren@sdk24.2a | duplicate_location: `Locate duplicate body ??0ViewBoxDef@@QAE@XZ` | 2 / 32 | 2 / 32 |
| 9 | Server.dll | locator: `Missing function locator(s) in visit_pvs.obj` | 2 / 2 | 3 / 132 |
| 10 | d3d.ren@sdk24.2a | duplicate_location: `Locate duplicate body ?Init@?$CMoArray@PAUWorldPoly@@VDefaultCache@@@@QAEHKG@Z` | 1 / 64 | 1 / 64 |
| 11 | soft.ren@sdk24.2a | duplicate_location: `Locate duplicate body ??_GCSLActiveEdgeTable@@UAEPAXI@Z` | 1 / 48 | 1 / 48 |
| 12 | soft.ren | duplicate_location: `Locate duplicate body ??_GCSLActiveEdgeTable@@UAEPAXI@Z` | 1 / 48 | 1 / 48 |
| 13 | Server.dll | duplicate_location: `Locate duplicate body ?Init@?$CMoArray@KVDefaultCache@@@@QAEHKG@Z` | 1 / 46 | 1 / 46 |
| 14 | Server.dll | duplicate_location: `Locate duplicate body ?Init@?$CMoArray@PAVOursDPlayConn@@VDefaultCache@@@@QAEHKG@Z` | 1 / 46 | 1 / 46 |
| 15 | Server.dll | duplicate_location: `Locate duplicate body ?Init@?$CMoArray@PAVOursDPlayService@@VDefaultCache@@@@QAEHKG@Z` | 1 / 46 | 1 / 46 |
| 16 | Server.dll | duplicate_location: `Locate duplicate body ?Init@?$CMoArray@PAVOursDPlaySession@@VDefaultCache@@@@QAEHKG@Z` | 1 / 46 | 1 / 46 |
| 17 | Server.dll | duplicate_location: `Locate duplicate body ?Init@?$CMoArray@UDRecord_t@@VDefaultCache@@@@QAEHKG@Z` | 1 / 46 | 1 / 46 |
| 18 | Server.dll | duplicate_location: `Locate duplicate body ?Init@?$CMoArray@VTCPQuery@@VDefaultCache@@@@QAEHKG@Z` | 1 / 46 | 1 / 46 |
| 19 | Client.exe | duplicate_location: `Locate duplicate body ??_GCAmbientSoundInstance@@UAEPAXI@Z` | 1 / 32 | 1 / 32 |
| 20 | Client.exe | duplicate_location: `Locate duplicate body ??_GCSoundInstance@@UAEPAXI@Z` | 1 / 32 | 1 / 32 |
| 21 | Client.exe | duplicate_location: `Locate duplicate body ??_GOursDPlayBaseService@@UAEPAXI@Z` | 1 / 32 | 1 / 32 |
| 22 | Client.exe | duplicate_location: `Locate duplicate body ??_GOursDPlaySession@@UAEPAXI@Z` | 1 / 32 | 1 / 32 |
| 23 | Client.exe | duplicate_location: `Locate duplicate body ??_GRefObj@@UAEPAXI@Z` | 1 / 32 | 1 / 32 |
| 24 | Client.exe | duplicate_location: `Locate duplicate body ??_GTCPNetSession@@UAEPAXI@Z` | 1 / 32 | 1 / 32 |
| 25 | Client.exe | duplicate_location: `Locate duplicate body ??_GTCPService@@UAEPAXI@Z` | 1 / 32 | 1 / 32 |
| 26 | Server.dll | duplicate_location: `Locate duplicate body ??0?$CMoArray@KVDefaultCache@@@@QAE@XZ` | 1 / 30 | 1 / 30 |
| 27 | Server.dll | duplicate_location: `Locate duplicate body ??0?$CMoArray@PAVOursDPlayConn@@VDefaultCache@@@@QAE@XZ` | 1 / 30 | 1 / 30 |
| 28 | Server.dll | duplicate_location: `Locate duplicate body ??0?$CMoArray@PAVOursDPlayService@@VDefaultCache@@@@QAE@XZ` | 1 / 30 | 1 / 30 |
| 29 | Server.dll | duplicate_location: `Locate duplicate body ??0?$CMoArray@PAVOursDPlaySession@@VDefaultCache@@@@QAE@XZ` | 1 / 30 | 1 / 30 |
| 30 | Server.dll | duplicate_location: `Locate duplicate body ??0?$CMoArray@UDRecord_t@@VDefaultCache@@@@QAE@XZ` | 1 / 30 | 1 / 30 |

Binding-target definitions (the JSON retains every check and conflict set):

| Image | Conflicting symbols | Object section definitions | Native bases |
|---|---|---|---|
| soft.ren | soft_gradients_affine.obj!.data1 / soft_gradients_affine.obj!cppeh1.0.3 | soft_gradients_affine.obj!.data1: soft_gradients_affine.obj .data1+0x0; soft_gradients_affine.obj!cppeh1.0.3: soft_gradients_affine.obj .data1+0x0 | 0x63a80 |
| soft.ren | soft_gradients_perspective.obj!.data1 / soft_gradients_perspective.obj!cppeh1.0.3 | soft_gradients_perspective.obj!.data1: soft_gradients_perspective.obj .data1+0x0; soft_gradients_perspective.obj!cppeh1.0.3: soft_gradients_perspective.obj .data1+0x0 | 0x63ae0 |
| soft.ren@sdk24.2a | soft_gradients_perspective.obj!.data1 / soft_gradients_perspective.obj!cppeh1.0.3 | soft_gradients_perspective.obj!.data1: soft_gradients_perspective.obj .data1+0x0; soft_gradients_perspective.obj!cppeh1.0.3: soft_gradients_perspective.obj .data1+0x0 | 0x5fad0 |

The current `.data1` / `cppeh1.0.3` pairs are aliases at section offset zero. A reviewed identity/ownership resolution is still required; this tool adds no alias rule to verification.

Secondary locator queue (joint code/location debt except the tiny visit_pvs rows):

| Image | Missing-locator TU | Affected rows / bytes | Locator-only unlock ceiling |
|---|---|---:|---:|
| d3d.ren | Missing function locator(s) in d3d_panning_sky.obj | 6 / 4160 | 0 |
| d3d.ren | Missing function locator(s) in d3d_sky_objects.obj | 6 / 4160 | 0 |
| d3d.ren | Missing function locator(s) in d3d_world_cached.obj | 6 / 4160 | 0 |
| d3d.ren | Missing function locator(s) in d3d_world_gouraud.obj | 6 / 4160 | 0 |
| d3d.ren | Missing function locator(s) in d3d_world_lightmap_dualpass.obj | 6 / 4160 | 0 |
| d3d.ren | Missing function locator(s) in d3d_worldpoly_singlepass.obj | 6 / 4160 | 0 |
| Client.exe | Missing function locator(s) in NetMgr.obj | 6 / 3792 | 0 |
| d3d.ren | Missing function locator(s) in drawsprite.obj | 4 / 3120 | 0 |
| Server.dll | Missing function locator(s) in visit_pvs.obj | 3 / 132 | 2 |
| Client.exe | Missing function locator(s) in S_Net.obj | 2 / 672 | 0 |

## TU diagnoses and limitations

- **Server.dll:** 5 identified missing-locator rows also differ in code. 75 ordinary cache object hashes differ from the selected baseline (including COFF metadata differences). OTHER: 6 x protected absence declaration has diagnostic pattern occurrences; tiny/generic bytes do not identify the original function; 40 x protected IGNORED COMDAT; manifest says linker kept another TU copy; 9 x native identity unresolved: no locator, no independent strict caller/body or reviewed native candidate, and no diagnostic equal-byte hit; absence is not proven.
- **Client.exe:** 16 identified missing-locator rows also differ in code. 110 ordinary cache object hashes differ from the selected baseline (including COFF metadata differences). OTHER: 20 x protected IGNORED COMDAT; manifest says linker kept another TU copy; 6 x protected absence declaration has diagnostic pattern occurrences; tiny/generic bytes do not identify the original function; 6 x native identity unresolved: no locator, no independent strict caller/body or reviewed native candidate, and no diagnostic equal-byte hit; absence is not proven.
- **d3d.ren:** 44 identified missing-locator rows also differ in code. 65 ordinary cache object hashes differ from the selected baseline (including COFF metadata differences). OTHER: 46 x native identity unresolved: no locator, no independent strict caller/body or reviewed native candidate, and no diagnostic equal-byte hit; absence is not proven; 1 x protected absence declaration has diagnostic pattern occurrences; tiny/generic bytes do not identify the original function.
- **soft.ren:** 1 identified missing-locator rows also differ in code. 33 ordinary cache object hashes differ from the selected baseline (including COFF metadata differences). OTHER: 14 x native identity unresolved: no locator, no independent strict caller/body or reviewed native candidate, and no diagnostic equal-byte hit; absence is not proven; 2 x protected absence declaration has diagnostic pattern occurrences; tiny/generic bytes do not identify the original function.
- **d3d.ren@sdk24.2a:** 0 identified missing-locator rows also differ in code. 63 ordinary cache object hashes differ from the selected baseline (including COFF metadata differences). OTHER: 77 x native identity unresolved: no locator, no independent strict caller/body or reviewed native candidate, and no diagnostic equal-byte hit; absence is not proven.
- **soft.ren@sdk24.2a:** 2 identified missing-locator rows also differ in code. 31 ordinary cache object hashes differ from the selected baseline (including COFF metadata differences). OTHER: 22 x native identity unresolved: no locator, no independent strict caller/body or reviewed native candidate, and no diagnostic equal-byte hit; absence is not proven; 1 x protected absence declaration has diagnostic pattern occurrences; tiny/generic bytes do not identify the original function.
- **softsnd.dll:** 0 identified missing-locator rows also differ in code. 11 ordinary cache object hashes differ from the selected baseline (including COFF metadata differences). OTHER: 5 x protected absence declaration has diagnostic pattern occurrences; tiny/generic bytes do not identify the original function.
- **ima.dll:** 0 identified missing-locator rows also differ in code. 3 ordinary cache object hashes differ from the selected baseline (including COFF metadata differences). OTHER: none.

| Image | TU (largest non-strict extents) | Rows / bytes | Classes | First measured code residue |
|---|---|---:|---|---|
| Server.dll | serverde_impl.obj | 13 / 3829 | CODE_DIFFERS=4, OTHER=8, UNLOCATED_NO_NATIVE=1 | `?w_DoLightLookup@@YAXPAULightTable_t@@PAV?$_CVector@M@@PAUDRGBColor@@@Z`: 708 B, +0x3 |
| Server.dll | collision.obj | 8 / 3574 | CODE_DIFFERS=6, UNLOCATED_NO_NATIVE=2 | `?DoPointCollision@@YAXPAUCollideRequest@@PAUCollideInfo@@@Z`: 93 B, +0x49 |
| Server.dll | rezmgr.obj | 24 / 2832 | UNLOCATED_NO_NATIVE=24 | none / not located |
| Client.exe | MoveObject.obj | 5 / 11504 | CODE_DIFFERS=4, OTHER=1 | `?MoveObject@@YAXPAUMoveState@@V?$_CVector@M@@K@Z`: 1341 B, +0x28 |
| Client.exe | s_client.obj | 9 / 9632 | CODE_DIFFERS=8, UNLOCATED_NO_LOCATOR=1 | `?sm_UpdatePuttingInWorld@@YAKPAVCServerMgr@@PAUClient_t@@@Z`: 974 B, +0x2 |
| Client.exe | serverde_impl.obj | 12 / 8992 | CODE_DIFFERS=7, OTHER=5 | `?StartHMessageWrite@LTServerDE@@UAEPAVLMessage@@XZ`: 175 B, +0x8 |
| d3d.ren | drawsprite.obj | 10 / 15328 | AMBIGUOUS_DUPLICATE=4, CODE_DIFFERS=1, OTHER=1, UNLOCATED_NO_LOCATOR=4 | `?MatVMul_InPlace_3x3@@YAXPAUDMatrix@@PAV?$_CVector@M@@@Z`: 8 B, +0x2 |
| d3d.ren | d3d_sky_objects.obj | 9 / 10320 | AMBIGUOUS_DUPLICATE=2, CODE_DIFFERS=1, UNLOCATED_NO_LOCATOR=6 | `?ClipNear@@YAHPAVTLVertex@@AAPAV1@AAH1@Z`: 653 B, +0x5 |
| d3d.ren | d3d_worldpoly_singlepass.obj | 15 / 9648 | AMBIGUOUS_DUPLICATE=1, OTHER=8, UNLOCATED_NO_LOCATOR=6 | `?ClipNear@@YAHPAVTLVertex@@AAPAV1@AAH1@Z`: 653 B, +0x5 |
| soft.ren | drawsprite.obj | 9 / 8592 | CODE_DIFFERS=2, OTHER=7 | `?r_DrawRotatableSprite@@YAXPAUSpriteViewParams@@PAUSpriteInstance@@PAV?$_CVector@M@@MMPAUSpriteTexture@@@Z`: 1394 B, +0x0 |
| soft.ren | soft_stipple.obj | 5 / 3648 | CODE_DIFFERS=1, OTHER=4 | `?InitStipplePatterns@CSWStippleSkip@@QAEXXZ`: 24 B, +0xe3 |
| soft.ren | soft_texture.obj | 4 / 2848 | CODE_DIFFERS=2, UNLOCATED_NO_NATIVE=2 | `?d3d_BindTexture@@YAXPAUSharedTexture@@@Z`: 1340 B, +0xa |
| d3d.ren@sdk24.2a | d3d_worldmodel_queues.obj | 4 / 10016 | CODE_DIFFERS=3, OTHER=1 | `?ours_DrawTranslucentWorldModelsList@@YAXPAVDLink@@H@Z`: 1815 B, +0x5 |
| d3d.ren@sdk24.2a | drawsprite.obj | 12 / 7424 | CODE_DIFFERS=2, OTHER=10 | `?r_DrawRotatableSprite@@YAXPAUViewParams@@PAUSpriteInstance@@PAV?$_CVector@M@@MMPAUSpriteTexture@@@Z`: 2887 B, +0x0 |
| d3d.ren@sdk24.2a | d3d_worldpoly_singlepass.obj | 4 / 7264 | OTHER=4 | none / not located |
| soft.ren@sdk24.2a | drawsprite.obj | 10 / 7696 | CODE_DIFFERS=2, OTHER=8 | `?r_DrawRotatableSprite@@YAXPAUSpriteViewParams@@PAUSpriteInstance@@PAV?$_CVector@M@@MMPAUSpriteTexture@@@Z`: 1239 B, +0x0 |
| soft.ren@sdk24.2a | d3d_clip.obj | 11 / 4672 | AMBIGUOUS_DUPLICATE=1, CODE_DIFFERS=6, OTHER=3, UNLOCATED_NO_NATIVE=1 | `?ClipNear@@YAHPAVTLVertex@@AAPAV1@AAH1@Z`: 8 B, +0x1b8 |
| soft.ren@sdk24.2a | soft_stipple.obj | 5 / 3488 | CODE_DIFFERS=1, OTHER=4 | `?InitStipplePatterns@CSWStippleSkip@@QAEXXZ`: 84 B, +0xd7 |
| softsnd.dll | DSNDMGR.obj | 29 / 2903 | OTHER=3, UNLOCATED_NO_NATIVE=26 | none / not located |
| softsnd.dll | dprintf.obj | 10 / 576 | OTHER=2, UNLOCATED_NO_NATIVE=8 | none / not located |
| softsnd.dll | baselist.obj | 2 / 160 | UNLOCATED_NO_NATIVE=2 | none / not located |
| ima.dll | ima.obj | 3 / 576 | CODE_DIFFERS=3 | `?AddPlayList@CJukeBox@@QAEPAVCPlayList@@PAD@Z`: 14 B, +0x65 |
| ima.dll | ImaMgr.obj | 1 / 64 | UNLOCATED_NO_NATIVE=1 | none / not located |

Tiny-pattern diagnostic: these recorded NOT_LINKED rows have byte occurrences that the verifier search skips. Generic occurrences do not establish a linked native counterpart; the census records OTHER and leaves protected declarations unchanged.

| Image / object / symbol | Diagnostic hits |
|---|---:|
| Server.dll / de_memory.obj / `?dm_GetBytesAllocated@@YAKXZ` | 3 |
| Server.dll / de_memory.obj / `?dm_GetNumAllocations@@YAKXZ` | 3 |
| Server.dll / counter.obj / `?CountMicro@Counter@@QAEKXZ` | 1188 |

Hypothesis: a Hercules-like backlog of instruction-equal binding failures would appear as BINDING_ONLY with shared target components. Prediction: replayed equality and repeated failed target checks dominate the ranking. Falsifier: measured non-relocation differences or unresolved native identity dominate. The observed class table is the discriminator; no source/compiler family was tested.

No source winner or promotion receipt exists; the deliverable is this classifier and its reproducible diagnostic snapshot. The coordinator owns any locator/owner integration and the unchanged promotion gate. Native size claims from the older unlocated report remain reviewed candidates; byte comparisons deliberately use the full current object extent, so a larger candidate may read into following native alignment/code. No-hit/unknown cases need identity research before source work or NOT_LINKED decisions. Input hashes detect concurrent changes, but cached-object replay does not prove that current sources and headers generated those objects. Only a clean build/gate establishes that.
