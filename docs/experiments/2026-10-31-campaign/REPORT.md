# 2026-10-31 campaign: autonomous technical ownership, first day

Coordinator report and resumable handoff (Claude Opus 5.5 as lead; Codex Sol/Terra/Luna and Claude Opus/Sonnet
workers per recon/routing.json v8). Lane reports are in `lanes/`, small tools and micros in `tools/` and `micros/`.
The living strategy is `docs/STRATEGY.md`.

## Strict state (recon/state/*.tsv)

| Image | Start of campaign | Now | Change |
|---|---|---|---|
| Client.exe | 2,244 / 344,986 B | 2,286 / 358,314 B | +42 / +13,328 B |
| Server.dll | 1,651 / 188,186 B | 1,678 / 189,199 B | +27 / +1,013 B |
| d3d.ren | 352 / 194,784 B | 383 / 250,688 B | +31 / +55,904 B |
| d3d.ren@sdk24.2a (reference) | 247 / 76,576 B | 266 / 95,552 B | +19 / +18,976 B |
| soft.ren / soft SDK / softsnd / ima | 154 / 139 / 182 / 90 | unchanged | |

No strict row was lost; every promotion went through the full three-build all-eight gate.

Ledger rows include emitted COMDAT copies of already-strict functions. Distinct native functions (unique RVAs)
and their bytes, campaign start -> 22:35: Client.exe 2,094 -> 2,117 (+23, +10,432 B); Server.dll 1,486 -> 1,491 (+5,
+408 B; four new locators share one folded ret); d3d.ren 282 -> 290 (+8, +14,832 B); SDK 229 -> 234 (+5, +7,488 B).
Later today: model-draw unit merge and body completion (fallbacks, triangle submission), ShadowGeometry completed at
native size, HookDispatch 796 -> 67 B (maintenance promotions; their extra ledger rows are copies, no new native bytes).
By 2026-11-01 03:30, distinct native functions are d3d.ren 292 (+10, +22,352 B from the start) with Client, Server and
SDK unchanged from 22:35. Since then:
- ours_ModelHookDispatch (928 B) and ours_DrawDebugModelBounds (6,592 B) closed strict;
- three maintenance promotions moved bodies toward native: r_ProjectWithBias2's identity (the biased template is
  43 bytes off), r_DrawSprite's per-corner form (554 B), and r_DrawModelShadows' move into the backend unit
  (2,802 -> 1 differing byte).
Then, by 05:30:
- r_DrawModelShadows (3,408 B) closed with the signed LOD global and the shadow count after the array constructors.
- r_DrawModelTrisClipped (6,608 B) closed through the ICL operation-id model (ICL-LOC-04: typed model reads).
- The new locate_functions op published 16 duplicate-copy locators: Client +6, Server +9, SDK +1.
Distinct now: Client 2,123 (+29, +10,576 B), Server 1,500 (+14, +704 B), d3d.ren 294 (+12, +32,368 B), SDK 235
(+6, +7,552 B). The include-spelling hypothesis for the Client-only rows is falsified (lanes/opus-spell.txt).
By 06:00:
- The no-clip model shadow pass closed in retail and SDK.
- r_DrawTheModelTris went from 5,804 to 8 bytes; its glx Raw callback twins are strict.
- 13 more folded locators were published: Client +5, Server +8.
- clientde_impl_sys and C_Util now emit in native order.
Distinct now: Client 2,123, Server 1,504 (+18), d3d.ren 295 (+13, +33,648 B), SDK 236 (+7).
By 09:30:
- Model-draw unit A: both templates, r_DrawTheModelTris and the six DoClip instances.
- The retail model unit compiles as one object.
- r_EndDrawWorld closed in retail and SDK.
- The model fog sampler closed.
- The clipper twins are retired, and the new delta tooling is done: per-module moves and renames, templates, drop_modules.
Distinct now: d3d.ren 299 (+17, +47,280 B), SDK 237 (+8, +9,056 B); Client and Server unchanged since 06:00.
By 13:00 (Codex-only workers from about 10:45):
- Retail closures: the translucent world-model list, dynamic world light, lightmap placement and page-in.
- Client: seven clientde_impl_sys surfaces and con_RenderCommand.
- SDK closures: DrawSolidWorldModels, the model shadow finalizer and PageInLightmaps.
- Maintenance: DrawModelBody (27 B), d3d_Init (18 B), SDK r_DrawSky (2 B).
- Gate: declare_not_linked (ten renderer copies declared), c2trace for the drivers suite, and a line-ending churn refusal.
Distinct now: Client 2,131 (+37, +13,008 B), Server 1,504, d3d.ren 303 (+21, +53,792 B), SDK 241 (+12, +15,232 B).
By 14:00:
- SDK closures: DrawSkyObjects and AssignWorldPolyLightmap.
- Client si_TiltToPlane cut to 118 B; VC5-X87-04 extended.
- No lane running.
Distinct now: SDK 243 (+14, +17,648 B). The rest is unchanged since 13:00.
Resumable handoff: docs/STRATEGY.md "Workstreams (next)".

## What closed, and why (shared causes first)

- Address-order reconstruction vs VC5 emission (VC5-CTX-13): clientde_impl_sys (ten colour rows, 57 unchanged
  bodies, TU-owned StdLith include), de_objects (helper visibility + order), model_construct (Linux order and storage
  classes: Server model_GenerateGeometry), Huffman PopSmallest (static helper position, OURS measured).
- Genuine members/forms from the Shogo Mac traceback, AVP2 and Shogo debug bodies: sound (C3D and Ambient
  UpdateOutput, streaming buffer Init/Reload, CSoundMgr ctor via genuine packet.h with two reviewed COMDAT
  retirements), input (TrackDevice, GetDeviceBindings), DirectPlay/TCP shared base view.
- ICL (d3d.ren): TransferTexture and particle batch (statement/loop-latch forms decided by the SDK image), sky world
  poly (loop forms + per-unit clipper spelling), pose unit (debug statement order + LT1 helpers; ICL schedules long
  blocks in 100-instruction regions), BlitToScreen3D, DrawLightAddPoly.
- Locators: eight Server one-byte/static-init functions, cis_RectIntersection (Client).

## Knowledge base (recon/knowledge/compiler/vc5.json, 122 rules)

New: VC5-CTX-13 (static helpers follow their first user; address order shows only extern definition order),
VC5-CTX-14 (one counter id per include path spelling). Extended: VC5-CTL-03 (/O2 exit and destructor tails),
VC5-CTX-08 (per-image context, 52 Server-strict Client rows), VC5-RA-11 (count probe before editing stack locals),
VC5-DIA-03 (the equal-cost screen misses source-shape key-class locks; sweep first), VC5-CTX-07.
Proposed, not yet recorded: ICL-SCH-01 (100-instruction scheduling regions; lanes/opus-d3d2.txt).

## Tools added or fixed

census residual families / other-image-strict / native extents; c2trace `sweep`; reviewed manifest deltas
(set_flags, add_tu, move_functions, remove_tu, rename_functions; protected rows follow moves); region patches may
edit dormant headers they make reachable; try/scan compile at canonical paths (--pkg/--overlay/--patch); promote
refuses plain keys for decorated targets; with_rvas keeps one manifest key; drivers try/scan include dirs; sqlite
catalog waits for writers.

## Open, with re-entry conditions

See docs/STRATEGY.md "Blocked". In short: packet writers (non-uniform back-end profile on the update path),
impl_common / MoveObject (genuine _CMatrix/_COrientationA and de_world/collision header ownership),
FitIntoPushawayPlanes (Server-only prefix context), ima.dll (c2 allocation state; needs c2trace for drivers),
model_construct GetNodeTransform (genuine nexus.h inline set), CSoundInstance Init/Reload (allocator early-copy web).

## Running at handoff time

opus-d3d3 (model fallback / mesh / shadow units), sol-colour (input_ReadInput, CalcMotion, StartRendering,
CSoundMgr::Update). Their briefs are in candidates/<lane>/BRIEF.md.
