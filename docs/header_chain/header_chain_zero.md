# hc-zero: coherent zero-loss header-chain packages

OURS: experiment names, decomposition, source-placement interpretations and this
analysis. Baseline: `0b16fcff`, in `D:/Prog/blood2_recon_wt_zero` only.
Shipping images and other worktrees were read-only evidence. Only EXACT_MATCH
and FUNCTION_MATCH_STRICT count.

## Result and selected package

**Select pkg4 / CompleteHeaderClientOwner:** 36 changed ordinary source files,
two created shared headers, **one exact gain, zero canonical losses** in all
eight images. The complete export also rebuilt from an independent baseline
archive, with all eight normalized status reports identical to the measured
winner. No promotion, commit or push was run. The worktree is left at pkg4.

This is the largest coherent passing package measured in this bounded search,
not a proof that every possible source/header composition is exhausted. The
broader Mbest manager/type graph remains experimental; none of its measured
losses is accepted in exchange for this gain.

Client `ci_FitPolyGrid` in `clientde_impl.obj` changes from UNPROVEN (237 of
316 unmasked bytes differed) to **EXACT_MATCH**, raw-equal at **RVA 0xA8E0,
size 368**. Its existing call, data and literal bindings pass the unchanged
matcher. This adds one strict row, one distinct RVA and 368 native bytes.
HNode::Load and the pointer-valued GetReadPos are already canonical and are
not claimed as new gains.

## Packages and structural contents

Each package is independently relative to `0b16fcff`; select one complete
package. They are not successive patches. All four have complete all-eight
builds and zero strict/protected/vtable/conflict regressions. pkg1..3 are
neutral structural maintenance and require the existing `--allow-neutral`
option if the coordinator elects to publish one of them. pkg4 is a strict gain.

| Package | Measured source | Files | Created headers | Affected manifest TUs | Strict gains | Complete source.patch SHA-256 |
|---|---|---:|---:|---:|---:|---|
| pkg1 | AllocatorAllRoutable | 29 | 1 | 27 | 0 | `8180ce70dcf961de5f3035a364727bfcff6752e57408ced6b9565dc0a47532f6` |
| pkg2 | AllocatorAllPlatformBoundary | 34 | 2 | 31 | 0 | `95b5b783b2acd0a17339084cf9cc3007c541d0c802e63571d0cf8df3cc8c6be3` |
| pkg3 | CompleteHeaderChain | 35 | 2 | 32 | 0 | `867963f3b2cbae646a5c11d6ec7faa2038b123460787c1a0571c234e75399fa4` |
| pkg4 | CompleteHeaderClientOwner | 36 | 2 | 33 | 1 | `d862784994e8e6bd117bb4641d43d5405e603df40f34f9b56fb5870cbc9bc4f1` |

**pkg1** moves the unchanged existing memory interface into the shared engine
include directory. All actual engine consumers include that file directly.
The nine allocator prototype cleanup owners and LASM replace their duplicate
allocator declarations with the real interface. Released StdLith declarations
retain their original provenance. The old DE/win header contains only a
labelled, unreferenced migration comment. There is one declaration owner,
no extra opened forwarding header and no unsupported deletion.

**pkg2** contains pkg1 and the genuine C04 `dsys.h` platform redirector.
Core platform consumers use the redirector, while the concrete Win32
implementation owners (`dsys_interface.cpp`, `render.cpp`,
`clientde_impl_sys.cpp`) retain the concrete system interface. This is a
semantic implementation boundary, not a TU macro or alternate type view.
The original LT1 edge placement remains uncertain.

**pkg3** contains pkg2 and the complete supplied Mbest system interface:
the genuine Windows header group, ClientGlob/public-base dependencies and
older Jupiter API visibility/order with the existing LT1 signatures.
The R3 renderer recovery moves its quaternion implementation include after
the full renderer-facing declaration group. Availability of unused APIs and
original LT1 placement remain hypotheses, with existing provenance/comments
preserved. This does not claim recovery of the original entire LT1 header.

**pkg4** contains pkg3 and replaces five local dsi render prototypes in
`clientde_impl.cpp` with the genuine platform owner through `dsys.h`.
The removed declarations are GetRenderModes, RelinquishRenderModes,
SetRenderMode, GetRenderMode and ShutdownRender. Include placement is labelled
OURS/uncertain. No function body or interface signature is fabricated to
obtain the gain.

The regressive global `bdefs.h -> de_memory.h/dsys.h` edges and surplus complete
memory APIs are not included. Their original global LT1 visibility is unproven;
actual consumer dependencies supply the narrower measured layer.

## All-eight before/after strict facts

Rows count aliases independently. RVAs and native bytes are deduplicated by
strict native RVA. Vtables show verified/total and remain unchanged.

| Image | Strict rows before -> after | Distinct RVAs | Native bytes | Verified/total vtables | Gain/loss rows |
|---|---:|---:|---:|---:|---:|
| Client.exe | 2240 -> 2241 | 2090 -> 2091 | 333226 -> 333594 | 28/55 -> 28/55 | +1/-0 |
| Server.dll | 1651 -> 1651 | 1486 -> 1486 | 176689 -> 176689 | 25/43 -> 25/43 | +0/-0 |
| d3d.ren | 352 -> 352 | 282 -> 282 | 179168 -> 179168 | 0/0 -> 0/0 | +0/-0 |
| soft.ren | 154 -> 154 | 148 -> 148 | 29504 -> 29504 | 7/8 -> 7/8 | +0/-0 |
| d3d.ren@sdk24.2a | 247 -> 247 | 229 -> 229 | 74192 -> 74192 | 0/0 -> 0/0 | +0/-0 |
| soft.ren@sdk24.2a | 139 -> 139 | 135 -> 135 | 25952 -> 25952 | 7/8 -> 7/8 | +0/-0 |
| softsnd.dll | 182 -> 182 | 176 -> 176 | 21254 -> 21254 | 6/8 -> 6/8 | +0/-0 |
| ima.dll | 90 -> 90 | 80 -> 80 | 6895 -> 6895 | 2/2 -> 2/2 | +0/-0 |

In both the worktree measurement and exported-source reproduction:
strict rank/RVA/size/owner failures **0**; NOT_LINKED/IGNORED status and
RVA/extent changes **0**; NOT_LINKED_UNCONFIRMED status changes **0**;
verified-vtable changes **0**; conflict-set changes **0**. All three suite
commands exited 0, covering all eight images. Duplicate strict owners and
native extents remain independently checked by the unchanged ledger verifier.

The original matcher and builders enforce the same calls, data, IAT,
relocation/linker and native extent checks as canonical. No protected input,
accepted-state row, manifest or provenance entry was changed by this lane.
`candidates/hc-zero/protected-inputs-final.json` rechecks the 19 pinned verifier,
builder, suite, manifest, provenance and accepted-state inputs against Git.

These are exploratory measurements and a clean exported-source reproduction,
not accepted publication proof. **The three-clean-all-eight promotion gate was
not run**, because this lane is explicitly forbidden to promote. The coordinator
owns patch conversion, provenance migration and the unchanged publication gate.

## Evidence-backed decomposition

`candidates/hc-zero/base-units.json` pins the four actual base stages to their
historical `f08ac162` parent: B01 memory edge/relocation (three files), B02
duplicate allocator declaration cleanup (nine files), B03 complete memory API
and callback typedef migration (two files), B04 platform chain (three files).
The historical source archive is retained. Already-promoted HNode/GetReadPos
changes are excluded from these base deltas.

`units.json` decomposes manager checkpoints 00..32 into exact before/after
source paths and SHA-256 identities, their actual parent and recorded strict
changes. Reverted experiments keep their actual ancestry rather than being
mistaken for retained layers. This covers N1/N2 shared CNetMgr/real accessor
calls, P1/P2 complete packet API/typed calls, S1a shared server API, L4a/c
real calls/artificial-check removal, L4d MoveState, L4e decoder visibility,
L4f/g complete ClientMgr identity, L5a file identity/API, L5b/c sound type and
virtual view, L5d embedded sound manager, L5e macro cleanup, S2/S3/S4
SoundTrack/object/motion ownership, and later source-order/API discriminators.

`mbest-delta.json` inventories the 72 ordinary engine/library source changes
between supplied Mbest and current canonical. `recoveries.json` decomposes
R1..R7 relative to each lane's start, records their own measured gains and
intersects these with earlier layer losses. Those intersections are
observational dependencies, not causal proof. R7's historical sources are
reconstructed from its pinned commit and read-only winner files; module
intersections avoid crediting nonexistent renderer/driver gains.

Fresh canonical and isolated/paired builds establish the following stronger
causal controls. Each row below is a complete all-eight measurement.

| Complete platform API | Scoped platform boundary | R3 render placement | Remaining canonical Client losses |
|---|---|---|---|
| yes | no | no | ClientMgr byte CMoArray Insert; renderer quat_ConvertToMatrix |
| yes | no | yes | ClientMgr byte CMoArray Insert |
| yes | yes | no | renderer quat_ConvertToMatrix |
| yes | yes | yes | none |

These are `PlatformAPI`, `PlatformAPIRender`, `PlatformAPIBoundary`, and
`PlatformAPIComplete`. Server and the other six images have no strict losses
in these controls. Adding the passing memory migration gives
`CompleteHeaderChain` (pkg3), still zero-loss. Adding the actual Client dsi
owner gives `CompleteHeaderClientOwner` (pkg4), +1/-0.

The Client dsi owner alone (`ClientPlatformOwner`) and on pkg2
(`HeaderClientPlatformOwner`) also give the same +1/-0. The separate R4
impl_common include adds a SendToServer loss at 0x60E0/464 bytes
(`ClientPlatformCommon`), so that recovery is not needed by this header layer
and is rejected. This separates the useful dependency from the earlier broad
manager recovery context.

## Search, hypotheses and falsifiers

Every fresh experiment starts from the canonical snapshot and applies an
explicit dependency recipe. `LABEL-plan.json` records hypothesis, prediction,
files and falsifier before building. A compile failure or any canonical strict
rank/RVA/extent/owner, protected status, verified-vtable or conflict regression
refuses retention. Passing layers are composed and remeasured; a regressive
layer is eligible only together with real recoveries that remove all losses.
Builds run sequentially with explicit `--root` and read-only oracle inputs.

The experiment folders retain exact sources/hashes, COFF objects/hashes,
three suite logs/exit codes, complete statuses, hdrimpact, ledger comparisons,
native differing-byte distances and first offsets. `loss-diagnoses.json`
joins every lost canonical row to its first native difference and identifies
its owning TU. The compact index is `experiment-index.json`; the complete
current result table is `table.md`. Incomplete B01/B02/B04 are explicitly
quarantined: initial driver include materialization or callback typedef
dependencies prevented complete builds. B01a/B02a/B04a and the faithful Direct
controls are the complete retries. Incomplete counts are never package proof.

No numeric declaration probes or artificial context padding were used here.
The compiler-context discriminator was the natural static `$S` suffix observed
in archived objects. A forwarding memory header changes 27 such suffixes and
loses seven strict rows; byte-identical direct relocation changes none and
loses none. AllocatorConsumers changes 21, the full routable allocator layer
35, the platform boundary composition 36, and pkg4 37, all zero-loss.
These are consequences of genuine source dependencies, not target counts.

### Rejected families

All entries below are complete measurements. C/S show strict row gains/losses;
protected detail counts cover NOT_LINKED/IGNORED metadata. Renderer and driver
strict gains/losses are 0/0 for these complete controls. Exact losses, RVAs,
sizes, first differences and owning TUs are in each experiment's diagnostics.

| Experiment | Client gains/losses | Server gains/losses | Protected details | Verified-vtable changes |
|---|---:|---:|---:|---:|
| B01Direct | +1/-13 | +0/-6 | 3 | 1 |
| B02Direct | +1/-13 | +0/-6 | 3 | 1 |
| B03Direct | +3/-27 | +2/-16 | 6 | 10 |
| B04Direct | +10/-36 | +3/-19 | 6 | 12 |
| MemoryMove | +1/-5 | +0/-2 | 0 | 0 |
| MemoryFullDirectLayer | +0/-8 | +1/-4 | 0 | 0 |
| AllocatorFull | +0/-9 | +1/-5 | 1 | 0 |
| N1 | +6/-26 | +1/-10 | 8 | 3 |
| N1R5 | +5/-27 | +2/-9 | 8 | 3 |
| N1N2R5 | +7/-27 | +2/-9 | 8 | 3 |
| LatencyTypes | +3/-16 | +1/-9 | 6 | 1 |
| LatencyTypesRate | +3/-16 | +1/-12 | 5 | 1 |
| P1 | +7/-30 | +1/-14 | 13 | 6 |
| PacketRecovery | +16/-29 | +1/-16 | 12 | 6 |
| PacketNetworkRecovery | +20/-30 | +3/-17 | 13 | 6 |
| U-08-l4d | +1/-1 | +0/-3 | 2 | 0 |
| MoveStatePair | +1/-1 | +0/-3 | 2 | 0 |
| MoveStateFullRecovery | +2/-6 | +0/-6 | 2 | 0 |
| MoveStateCUtilRecovery | +1/-1 | +0/-3 | 2 | 0 |
| U-09-l4e | +2/-7 | +0/-0 | 1 | 0 |
| HuffmanLayer | +2/-7 | +0/-0 | 1 | 0 |
| U-10-l4f+11-l4g | +1/-7 | +0/-0 | 0 | 1 |
| U-12-l5a | +1/-6 | +0/-0 | 0 | 1 |
| FileR7 | +1/-5 | +0/-0 | 0 | 1 |
| SoundFileR7 | +1/-4 | +0/-0 | 0 | 1 |
| SoundFileRecovery | +1/-5 | +0/-0 | 1 | 1 |
| ClientFileSound | +1/-13 | +0/-0 | 2 | 2 |
| ClientFileSoundDirectRecovery | +1/-13 | +0/-0 | 2 | 2 |
| ServerAPISplits | +5/-25 | +2/-11 | 5 | 1 |
| CommonContextCleanup | +0/-1 | +0/-2 | 0 | 0 |
| MessageOrder | +0/-1 | +0/-0 | 0 | 0 |
| CUtilRecoveryOnly | +0/-1 | +0/-0 | 0 | 0 |
| CUtilRecoveryNoDeadArray | +0/-1 | +0/-0 | 0 | 0 |
| CUtilPlatformBoundary | +0/-1 | +0/-0 | 0 | 0 |
| MemoryModelRecovery | +0/-1 | +0/-0 | 0 | 0 |
| HeaderModelRecovery | +0/-1 | +0/-0 | 0 | 0 |
| ClientPlatformCommon | +1/-1 | +0/-0 | 0 | 0 |

The faithful B01/B02 global memory chain loses 19 rows; complete memory APIs
increase this to 43 and the global platform chain to 55. Direct scoping
recovers a real zero-loss layer; broad global visibility stays experimental.
Even complete memory API visibility in only actual consumers loses 12 rows;
the full allocator cleanup/API pairing loses 14.

N1 and its genuine N2/R5 call recoveries retain 36 losses. The complete
latency packet/list graph alone loses 25, with RateTracker Update 28. Complete
packet visibility loses 44; R1 message/R5 S_Net typed call pairings lose 45,
and the packet/network union 47. Their vtable/protected metadata regressions
also block retention. These are not rescued by net counts.

MoveState retains four losses with the R4 stringmgr and R6 CUtil pairings;
the full R2 source recovery increases this to 12. Remaining losses include
Client CUtil byte Insert, Server sm_RestoreNextObject and both point-side
sentinels. The standalone attached-node gain is not accepted. Huffman decoder
visibility gains ci_FitPolyGrid and ReallySendPacket but loses seven peers;
the Mbest SaveToFile source grouping does not remove them. Those include
SaveToFile, byte Insert, MaybeCollideWorldModel, S_Net queue/Insert, shellnet
OnUpdate and effects Rotate_Init. The direct dsi owner is the zero-loss
alternative for the useful Client polygon-grid gain.

ClientMgr's complete identity loses seven; file API six, reduced to five by
R7 surface cleanup and four by the shared sound/file graph. The latter still
loses SoundBuffer Init/Reload, byte Insert and OnPacketGroupPacket. The R6
sound/CUtil native call recovery loses five. The full Client/file/sound graph
loses 13 even with its direct native call adaptation; full R6 rebasing had an
unresolved source conflict and is a preparation refusal, not a build result.
Server API/SoundTrack/object/motion ownership loses 36. Artificial-check
cleanup loses three and native LMessage definition order one.

CUtil's native/Mac command-update call tree, adapted to its current byte sound
view and direct WriteType spelling, loses one byte Insert (UNPROVEN, 192
bytes). Removing its existing never-read command array does not rescue it;
the platform boundary does not rescue it. These bodies are not in a package.

The genuine R3 matrix-pointer/local-scope model recovery on either the memory
or memory/platform layer loses existing Client model_GenerateGeometry
(560 bytes, 12 of 528 unmasked bytes differ). Server remains unproven,
376 bytes with 323 of 344 differing. This falsifies that recovery family
in the passing scoped context. It is not extended by blind source ordering.

## First non-strict differences in pkg4

All 19 rows below remain UNPROVEN before and after. These are diagnostic
unmasked-byte distances at recorded native locators, not strict proof.
Function size is the emitted extent; offsets are relative to that function.
Some residues improve and some worsen; none was formerly strict or protected.
All unchanged strict facts are covered by the separate zero-loss comparisons.

| Image / object / function | Native locator RVA | Emitted size before -> after | Differing bytes | First difference offset |
|---|---|---:|---:|---|
| Server.dll / model_construct.obj / `model_GenerateGeometry` | 0x13d5e | 374 -> 376 | 312 -> 323 | 0x7 -> 0x7 |
| Client.exe / clientde_impl.obj / `w_DoLightLookup` | 0x5650 | 1120 -> 1120 | 1018 -> 1011 | 0x0 -> 0x0 |
| Client.exe / clientde_impl_sys.obj / `cis_GetPixel` | 0xb550 | 336 -> 336 | 134 -> 139 | 0x2 -> 0x2 |
| Client.exe / clientde_impl_sys.obj / `cis_SetPixel` | 0xb6a0 | 320 -> 320 | 115 -> 43 | 0xc -> 0x97 |
| Client.exe / clientde_impl_sys.obj / `cis_GetBorderSize` | 0xba40 | 608 -> 608 | 19 -> 26 | 0xe9 -> 0xe9 |
| Client.exe / clientde_impl_sys.obj / `cis_OptimizeSurface` | 0xbd20 | 224 -> 224 | 95 -> 43 | 0x5b -> 0x6e |
| Client.exe / clientde_impl_sys.obj / `cis_DrawSurfaceMasked` | 0xc5b0 | 208 -> 208 | 43 -> 84 | 0x59 -> 0x59 |
| Client.exe / clientde_impl_sys.obj / `cis_DrawSurfaceToSurfaceTransparent` | 0xc9b0 | 192 -> 192 | 43 -> 84 | 0x4f -> 0x4f |
| Client.exe / clientde_impl_sys.obj / `cis_ScaleSurfaceToSurfaceTransparent` | 0xcde0 | 192 -> 192 | 45 -> 87 | 0x4f -> 0x4f |
| Client.exe / clientde_impl_sys.obj / `cis_WarpSurfaceToSurfaceTransparent` | 0xd190 | 192 -> 192 | 43 -> 79 | 0x4f -> 0x4f |
| Client.exe / clientde_impl_sys.obj / `cis_WarpSurfaceToSurfaceSolidColor` | 0xd250 | 272 -> 272 | 86 -> 153 | 0x4f -> 0x4f |
| Client.exe / clientde_impl_sys.obj / `cis_InternalTransformSurfaceToSurface` | 0xd3e0 | 736 -> 736 | 608 -> 609 | 0x2 -> 0x2 |
| Client.exe / clientde_impl_sys.obj / `cis_TransformSurfaceToSurfaceTransparent` | 0xd6f0 | 208 -> 208 | 45 -> 105 | 0x4f -> 0x4f |
| Client.exe / clientde_impl_sys.obj / `cis_FillRect` | 0xd7c0 | 624 -> 624 | 383 -> 443 | 0x7 -> 0x7 |
| Client.exe / clientde_impl_sys.obj / `cis_RestoreSurface` | 0xdc10 | 512 -> 512 | 64 -> 50 | 0x16d -> 0x16d |
| Client.exe / console.obj / `con_DrawTextLine` | 0x15f10 | 480 -> 480 | 441 -> 445 | 0x11 -> 0x11 |
| Client.exe / model_construct.obj / `ours_InterpolateAnimNodesRecursive` | 0x37940 | 2496 -> 2496 | 1888 -> 1887 | 0x50 -> 0x50 |
| Client.exe / model_construct.obj / `model_GetNodeTransform` | 0x382f0 | 1632 -> 1632 | 1008 -> 953 | 0x2 -> 0x2 |
| Client.exe / render.obj / `r_ProcessAttachment` | 0x44450 | 2128 -> 2096 | 1073 -> 1136 | 0x16 -> 0x16 |

The full decorated identities and before/after records are in
`pkg4/first-nonstrict-differences.json`; alias/protected comparisons are in
`CompleteHeaderClientOwner/vs-canonical.json`. Server geometry and Client
model/render residues remain explicit reconstruction limitations. No diagnostic
distance is substituted for matching or published as a gain.

## Export, reproduction and integrator handoff

Each `pkgN/` contains changed files in `files/`, `files.json` with baseline and
candidate SHA-256 identities, `pkg.patch` from this worktree's
`git diff --binary 0b16fcff -- <package paths>`, and a complete byte-preserving
`source.patch`. Git's tracked diff omits created headers; these are separately
provided in `created-headers.patch` and `files/`. The coordinator converts
against its unchanged canonical root. No misleading mkpatch invocation was
run against this already-edited checkout and no patch.json is claimed here.

All four complete patches apply to independent canonical archives and recreate
every measured source hash. The unchanged agentlib dependency resolver proves
their created headers reachable and records affected manifest TUs. pkg4's
roundtrip covers 386 source files and 33 affected manifest TUs. Its private
clean build is `pkg4-repro/`, with all eight full normalized reports equal to
the original candidate (`pkg4/reproduction.json`). No extra publication gate
or verify-only build was invoked.

An initial no-index unit patch normalized private CRLF source and refused
application. The byte-preserving exporter corrected this without changing
canonical source. Clean three-way or exact changed-span merges retain the
current promoted pointer accessor; unresolved overlaps are refused. pkg1's
first new-header patch lacked Git new-file mode metadata and is preserved as
`source-rejected-0.patch`; the corrected patch and check2-root roundtrip are
the delivered result. No failed packaging artifact is used as build evidence.

The coordinator should choose pkg4, convert its hash-checked candidates into
the supported shared/created-header patch format, migrate the old memory-path
provenance and run the unchanged three-clean-all-eight publication gate.
Every image, verified vtable, NOT_LINKED/IGNORED row, native extent, owner and
conflict remains protected. The gate may still refuse; this lane does not
predict acceptance from exploratory evidence alone.

The worktree source equals pkg4; manifests, accepted rows, provenance and
verification tools remain at 0b16fcff. New local files are the report, ordinary
source headers, diagnostic scripts and immutable result receipt. All scratch
and returned packages are under `candidates/hc-zero/`; no other worktree was
modified. No journal was deleted or history rewritten.

`candidates/hc-zero/handoff.json` is the compact returned-scope record;
`receipt.json` records context.py's immutable receipt path. `resume.json` and
`current-winner.json` identify the returned winner and remaining integrator
work. Further search needs new evidence for original LT1 global header
visibility/ownership or real TU body differences; the falsified regressive
families should not be retried by declaration-count tuning.

Immutable result: `recon/results/20261018T223256287130Z-hc-zero-84626a836b5b.json`.
