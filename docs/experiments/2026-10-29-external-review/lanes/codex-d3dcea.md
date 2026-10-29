# d3d.ren ambiguous-row evidence

## Result

The assigned set is 35 function rows totaling **19,040 bytes**, across nine native RVAs. Every row has `raw_equal: true` and `unique_hit: true`: its relocation-masked code has one native image hit, at the RVA below. These are not multiple occurrences of each function in the PE. They are identical external COMDAT bodies emitted by several reconstructed COFF objects and all mapping to the one linked body.

The verifier refuses the non-owner object rows because these duplicate COMDATs contain object-local references. `scripts/engverify.py` groups copies by external function and RVA; when any copy has local references, exactly one object must have the manifest locator at that RVA. It accepts that one declared copy and changes the other copies' `bind`/library checks to `ambiguous copy: not bound` (lines 253–275, 321–326). This is the intended strict rule. The ambiguous rows have no per-row expected RVA; their reported `rva` is the unique content hit, not a declared owner locator.

None of these 35 rows failed because the byte pattern had multiple native hits, a relocation type was unsupported, or a literal differed. The `FP literal ok` checks establish scalar bytes but do not identify the emitting object: different object-qualified `.data1` symbols can resolve to the same native literal address. `d3d.ren` reports no vtables here, and these are free functions, so vtable slots do not discriminate their owners. Caller relocations prove the public function address, but by themselves do not say which equal COMDAT the linker selected. Object-qualified local data plus the original object's link/section order is the useful discriminator.

## Per-row placements

All rows below have status `CONTENT_EQUIVALENT_AMBIGUOUS`, `expected: null`, `raw_equal: true`, and `unique_hit: true`. The selected-owner column is the single owner declared by the current manifest for that function group; owner evidence and the one exception are discussed after the table.

| Object row | Function | Size | Native RVA | Declared owner |
|---|---|---:|---:|---|
| `drawsprite.obj` | `ClipLeft` | 704 | `0x4350` | `d3d_clip.obj` |
| `d3d_draw.obj` | `ClipLeft` | 704 | `0x4350` | `d3d_clip.obj` |
| `d3d_fill_info.obj` | `ClipLeft` | 704 | `0x4350` | `d3d_clip.obj` |
| `d3d_polygrid_queues.obj` | `ClipLeft` | 704 | `0x4350` | `d3d_clip.obj` |
| `d3d_sky.obj` | `ClipLeft` | 704 | `0x4350` | `d3d_clip.obj` |
| `d3d_worldmodel_queues.obj` | `ClipLeft` | 704 | `0x4350` | `d3d_clip.obj` |
| `drawsprite.obj` | `ClipTop` | 688 | `0x4610` | `d3d_clip.obj` |
| `d3d_draw.obj` | `ClipTop` | 688 | `0x4610` | `d3d_clip.obj` |
| `d3d_fill_info.obj` | `ClipTop` | 688 | `0x4610` | `d3d_clip.obj` |
| `d3d_polygrid_queues.obj` | `ClipTop` | 688 | `0x4610` | `d3d_clip.obj` |
| `d3d_sky.obj` | `ClipTop` | 688 | `0x4610` | `d3d_clip.obj` |
| `d3d_worldmodel_queues.obj` | `ClipTop` | 688 | `0x4610` | `d3d_clip.obj` |
| `drawsprite.obj` | `ClipRight` | 688 | `0x48c0` | `d3d_clip.obj` |
| `d3d_draw.obj` | `ClipRight` | 688 | `0x48c0` | `d3d_clip.obj` |
| `d3d_fill_info.obj` | `ClipRight` | 688 | `0x48c0` | `d3d_clip.obj` |
| `d3d_polygrid_queues.obj` | `ClipRight` | 688 | `0x48c0` | `d3d_clip.obj` |
| `d3d_sky.obj` | `ClipRight` | 688 | `0x48c0` | `d3d_clip.obj` |
| `d3d_worldmodel_queues.obj` | `ClipRight` | 688 | `0x48c0` | `d3d_clip.obj` |
| `drawsprite.obj` | `ClipBottom` | 704 | `0x4b70` | `d3d_clip.obj` |
| `d3d_draw.obj` | `ClipBottom` | 704 | `0x4b70` | `d3d_clip.obj` |
| `d3d_fill_info.obj` | `ClipBottom` | 704 | `0x4b70` | `d3d_clip.obj` |
| `d3d_polygrid_queues.obj` | `ClipBottom` | 704 | `0x4b70` | `d3d_clip.obj` |
| `d3d_sky.obj` | `ClipBottom` | 704 | `0x4b70` | `d3d_clip.obj` |
| `d3d_worldmodel_queues.obj` | `ClipBottom` | 704 | `0x4b70` | `d3d_clip.obj` |
| `d3d_worldpoly_singlepass.obj` | `ProjectVertexToScreen` | 112 | `0xaaf0` | `project_screen.obj` |
| `d3d_sky_objects.obj` | `d3d_ApplyGouraudPolyLights` | 656 | `0x9000` | `d3d_clippoly.obj` |
| `d3d_sky_objects.obj` | `MatVMul_H` | 128 | `0x1b940` | `appheaders_inl_h.obj` (owner question below) |
| `d3d_polygrid_queues.obj` | `d3d_SetupTransformation` | 304 | `0xad10` | `transform.obj` |
| `d3d_polygrid_queues.obj` | `ProjectVertexToScreen` | 112 | `0xaaf0` | `project_screen.obj` |
| `d3d_panning_sky.obj` | `ProjectVertexToScreen` | 112 | `0xaaf0` | `project_screen.obj` |
| `d3d_world_lightmap_dualpass.obj` | `ProjectVertexToScreen` | 112 | `0xaaf0` | `project_screen.obj` |
| `d3d_line_systems.obj` | `quat_ConvertToMatrix` | 256 | `0xac10` | `transform.obj` |
| `d3d_line_systems.obj` | `d3d_SetupTransformation` | 304 | `0xad10` | `transform.obj` |
| `d3d_line_systems.obj` | `ProjectVertexToScreen` | 112 | `0xaaf0` | `project_screen.obj` |
| `d3d_line_systems.obj` | `MatVMul_H` | 128 | `0x1b940` | `appheaders_inl_h.obj` (owner question below) |

The row set by symbol is 24 clip rows (six non-owner objects × four clippers), five `ProjectVertexToScreen` rows, one Gouraud-light row, two `MatVMul_H` rows, two transform-setup rows, and one quaternion row: 35 rows in total.

## Group evidence and coordinator integration

The one current manifest locator per group is listed below. The owner rows are currently `EXACT_MATCH`; do not add the ambiguous copies at the same RVA as additional expected owners. Doing so would make more than one copy declared at one address and the verifier would reject the group rather than guess.

| Function group | Current manifest locator(s) | Independent placement evidence | Integration action |
|---|---|---|---|
| `ClipLeft`, `ClipTop`, `ClipRight`, `ClipBottom` | `d3d_clip.obj`: `0x4350`, `0x4610`, `0x48c0`, `0x4b70` (`manifest.json:70-73`) | `d3d_clip.cpp` emits the shared header bodies out of line; the four native bodies sit in the clipper block bracketed by `ClipNear`/`ClipFar` (`0x40a0-0x50d9`). The accepted rows bind `d3d_clip.obj!.data1` at `0x57020` and check constants at `0x57028`, `0x57030`, `0x57038`, `0x57040`. However, `d3d_draw`, `d3d_fill_info`, `d3d_sky`, and `d3d_worldmodel_queues` candidate pools also derive base `0x57020`; those numeric targets alone do not identify the owner. The native code block/order is the discriminator; the other TUs' header bodies are real ICL copies. | Keep the four existing locators only on `d3d_clip.obj`. Leave all 24 other object rows ambiguous. For fresh proof, tie the contiguous block to an original object/link-order record. |
| `d3d_ApplyGouraudPolyLights` | `d3d_clippoly.obj`: `0x9000` (`manifest.json:117`) | The native body is in the `d3d_clippoly` group beside `d3d_GetPolyVertices` (`0x8f20`) and `d3d_ClipPolygon` (`0x9290`). The accepted owner and the sky-object candidate both derive `.data1` base `0x57070` and verify the same referenced FP values, so those bytes do not select the owner. The `d3d_sky_objects.cpp` notes identify its header-emitted copy as a refused/discarded copy; the native section/link order is the differentiator. | Keep `d3d_clippoly.obj`; leave the `d3d_sky_objects.obj` row ambiguous. |
| `ProjectVertexToScreen` | `project_screen.obj`: `0xaaf0` (`manifest.json:1658`) | `project_screen.cpp` emits the ordinary body from `lt1_project_vertex.h`. That header records the kept body at `0xaaf0`; polygrid/line-system notes identify their own `1.0f` packets as discarded copies. All five copies read the same native `1.0f` at `0x570b4`, so scalar equality alone is not owner evidence. The code location plus the per-TU pool/order notes support the current owner. | Keep `project_screen.obj`; leave the five header-copy rows ambiguous. For fresh proof, retain the native unit/pool order or an original map. |
| `quat_ConvertToMatrix`, `d3d_SetupTransformation` | `transform.obj`: `0xac10`, `0xad10` (`manifest.json:339-340`) | `transform.cpp` documents the plain, non-`-Qip` quaternion function immediately before its caller, and identifies both kept RVAs. The setup row's relocation to `quat_ConvertToMatrix` proves the target `0xac10`, not the producing object. `transform.obj!.data1` and the line-system candidate both derive base `0x570c0`; polygrid's constant references also land in that pool. The header/source notes say the line/polygrid clones were refused, and the adjacent native pair plus their compile/layout order support `transform.obj`. | Keep both locators on `transform.obj`; leave the line-system and polygrid copies ambiguous. |
| `MatVMul_H` | `appheaders_inl_h.obj`: `0x1b940` (`manifest.json:1263`) | **Owner caveat.** The accepted proxy row binds `appheaders_inl_h.obj!.data1` at `0x57e28`; `d3d_sky_objects.obj` derives `.data1` base `0x57de4` and reads the same `1.0f` at `0x57e28`; `d3d_line_systems.obj` derives base `0x57df8` and also reads `0x57e28`. The proxy source explicitly says the original TU is unknown. In contrast, the sky-object source/HOT packet places the native `MatVMul_H` body at `0x1b940` between that unit's poly and objects bodies and identifies the unit pool `0x10057de0–0x10057e2f` containing its `1.0f` packet. | Do not add a locator to either ambiguous row. The native block and pool evidence favor `d3d_sky_objects.obj` as the original owner, but the PE alone does not expose `.data1` section boundaries. Coordinator should corroborate the binary-derived unit/link-order note with an original map/object-order record before moving the one locator from the proxy to `d3d_sky_objects.obj`. Keep exactly one declared copy. |

The manifest's current expected RVA is the verifier's owner declaration, not independent proof of that owner. Because this PE has no COFF object names, the strongest independent discriminator is an original linker map/object-order record that ties the selected code section and its object-local pool together. Native adjacency to other uniquely placed functions and a locally referenced constant pool can support that mapping. A caller relocation establishes the function RVA but not which duplicate object supplied the body; vtable evidence is unavailable for this set. Where those object boundaries cannot be recovered, keep exactly one current declared copy and leave every other copy ambiguous.

The 35 function rows are the mangled symbols `?ClipLeft@@YAHPAVTLVertex@@AAPAV1@AAH1@Z`, `?ClipTop@@YAHPAVTLVertex@@AAPAV1@AAH1@Z`, `?ClipRight@@YAHPAVTLVertex@@AAPAV1@AAH1@Z`, `?ClipBottom@@YAHPAVTLVertex@@AAPAV1@AAH1@Z`, `?ProjectVertexToScreen@@YAXPAVTLVertex@@PAUViewParams@@@Z`, `?d3d_ApplyGouraudPolyLights@@YAXPAUWorldPoly@@PAVTLVertex@@H@Z`, `?MatVMul_H@@YAMPAV?$_CVector@M@@PAUDMatrix@@0@Z`, `?d3d_SetupTransformation@@YAXPAV?$_CVector@M@@PAM0PAUDMatrix@@@Z`, and `?quat_ConvertToMatrix@@YAXPAMQAY03M@Z`.

## Source-change check

No source change qualifies as a no-loss winner. I tested the narrow proxy-emission hypothesis in `candidates/codex-d3dcea/appheaders_inl.cpp` by removing the `INL_SET_H` address-table reference to `MatVMul_H`. `python scripts/compiler_kb.py try MatVMul_H --suite renderer --module d3d.ren --src candidates/codex-d3dcea/appheaders_inl.cpp --peers` returned `function not in the object`: it removes the proxy COMDAT, but also removes the only current manifest-declared strict owner. That is a strict loss under the present manifest, so I did not run `search.py` (reserved here for no-loss gains). The other repeated bodies are visible header-inline definitions with native `.data1` packets; no evidence says those copies are spurious. A coordinated test of the proxy removal would first need a reviewed owner/manifest move to `d3d_sky_objects.obj` and a no-loss check across renderer peers.

## Scope note

The status JSON also has a separate 16-byte `___sti__d3d_sky_cpp_a50f668c` initializer row with eight pattern hits (`0x4090`, `0x5200`, `0xae30`, `0xcad0`, `0xcb70`, `0x12b00`, `0x15a10`, `0x1c6d0`). It is not part of the assigned 35 rows / 19,040 bytes. That initializer is genuinely multi-hit with no locator, unlike the unique-hit COMDAT rows above; it needs its own owner/locator evidence and should not be folded into these function decisions.

HOT context was read for `d3d_sky_objects.cpp`; it records an existing `opus-render-1` claim and repeats the native block/pool evidence above. No canonical source or manifest was edited, and no claim was made in this evidence-only pass.
