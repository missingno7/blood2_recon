# Combined genuine-header state — hc-comb

OURS: all analysis, mechanism labels, task names and reconstructed-name interpretations below. Experimental measurements only. Only EXACT_MATCH and FUNCTION_MATCH_STRICT count. No promotion, accepted-state edits, commit, push, reset, oracle patching or compiler-file changes.

## Selection and limits

Starting source: `22932942`, canonical `f08ac162` + C04 `38d16773` + mgr final/21 + hc-col. Retained completed-manager variant: the whole older-J dsys API order/visibility family, rederived on this combined source. It has the fewest canonical protected-row failures among the completed-manager combinations tested. This does not prove that its header order/conditions are original, or that an untested subset is worse.

The separate hc-col-only control is a strict-count frontier (53 row losses, 12 vtable losses) and omits manager completion. Selection retains the completed manager stack to measure the combined genuine-header state; it is not the raw strict-count winner across scopes. Exact checkpoint23/25b snapshots and the requested CODEX_COMMON/PREDICT_METHOD files were absent; no other worktree was accessed for them. The world experiments are explicitly re-derivations, not reproductions of the absent 25b snapshot.

Explicit `--root` was used for every build. Final all-eight build reproduces the selected private engine status JSON exactly. Other six images equal freshly built canonical and C04 under only the existing generated-symbol normalization. The raw hdrimpact files retain the generated-name rows; those names confer no real strict loss/gain.

## All eight images

| image | canonical rows / RVAs / bytes | C04 rows / RVAs / bytes | final rows / RVAs / bytes | rows +gain/-loss vs canonical | distinct RVAs +gain/-loss |
|---|---:|---:|---:|---:|---:|
| Server.dll | 1650 / 1485 / 176554 | 1634 / 1470 / 172578 | 1632 / 1467 / 171735 | +10/-28 | +9/-27 |
| Client.exe | 2239 / 2089 / 333034 | 2213 / 2070 / 316938 | 2215 / 2069 / 317898 | +21/-45 | +16/-36 |
| d3d.ren | 350 / 281 / 169712 | 350 / 281 / 169712 | 350 / 281 / 169712 | +0/-0 | +0/-0 |
| soft.ren | 154 / 148 / 29504 | 154 / 148 / 29504 | 154 / 148 / 29504 | +0/-0 | +0/-0 |
| d3d.ren@sdk24.2a | 247 / 229 / 74192 | 247 / 229 / 74192 | 247 / 229 / 74192 | +0/-0 | +0/-0 |
| soft.ren@sdk24.2a | 139 / 135 / 25952 | 139 / 135 / 25952 | 139 / 135 / 25952 | +0/-0 | +0/-0 |
| softsnd.dll | 182 / 176 / 21254 | 182 / 176 / 21254 | 182 / 176 / 21254 | +0/-0 | +0/-0 |
| ima.dll | 90 / 80 / 6895 | 90 / 80 / 6895 | 90 / 80 / 6895 | +0/-0 | +0/-0 |

All-eight totals (RVAs and bytes summed separately per image): canonical 5051 rows / 4623 RVAs / 837097 bytes; C04 5009 / 4589 / 817025; final 5009 / 4585 / 817142. Final versus canonical: -42 rows, -38 RVAs, -19955 bytes. Final versus C04: equal row count, -4 RVAs, +117 bytes.

Final engine: 31 strict-row gains and 73 protected strict-row losses versus canonical; 38 gains / 38 losses versus C04. Client loses 45 canonical rows / 36 distinct RVAs; Server loses 28 / 27. A duplicate whose RVA stays strict elsewhere remains a protected row loss. No class, RVA or extent loss is waived.

| image | strict rows +gain/-loss vs C04 | distinct RVAs +gain/-loss vs C04 |
|---|---:|---:|
| Server.dll | +14/-16 | +12/-15 |
| Client.exe | +24/-22 | +17/-18 |
| d3d.ren | +0/-0 | +0/-0 |
| soft.ren | +0/-0 | +0/-0 |
| d3d.ren@sdk24.2a | +0/-0 | +0/-0 |
| soft.ren@sdk24.2a | +0/-0 | +0/-0 |
| softsnd.dll | +0/-0 | +0/-0 |
| ima.dll | +0/-0 | +0/-0 |

Object changes visible only against C04 (canonical and final strict identities agree):

| image / object | C04 rows / RVAs | final rows / RVAs | rows +gain/-loss | local RVAs +gain/-loss |
|---|---:|---:|---:|---:|
| Client.exe / SoundBuffer.obj | 13 / 13 | 14 / 14 | +1/-0 | +1/-0 |

## Measured completed-manager combinations

| variant | Client rows / RVAs | Server rows / RVAs | canonical row failures | canonical verified-vtable losses |
|---|---:|---:|---:|---:|
| 00-combined | 2213 / 2067 | 1630 / 1468 | 74 | 14 |
| 01-dsys23 | 2215 / 2069 | 1632 / 1467 | 73 | 14 |
| 02d-world | 2214 / 2067 | 1622 / 1459 | 87 | 16 |
| 03-world-dsys23 | 2215 / 2068 | 1631 / 1465 | 78 | 16 |
| col-control | 2216 / 2073 | 1635 / 1471 | 53 | 12 |

The first three world attempts failed compilation and have no strict-count claims. Their logs remain private. The successful world family unifies existing B-measured types and the Node constructor, adapts measured field accesses and removes duplicate views. It is regressive and is not retained. The dsys-plus-world combination also loses more canonical rows/vtables. No artificial declarations or per-TU guards were introduced to select an ID window.

## Tested hypotheses and falsifiers

| family | prediction / falsifier | measurement and disposition |
|---|---|---|
| Whole older-J dsys API order and visibility | Common genuine declarations should improve the combined caller context; compilation, binding or protected regressions reject a strict-safe claim. | +2 Client and +2 Server rows over initial combined; one extra Server RVA is lost. Lowest protected-row failure count in the tested completed-manager family; retained experimentally, still refused for promotion. |
| Shared world view and Node constructor, alone and with dsys | Genuine common types should compile without layout/binding changes; compile errors or additional protected losses falsify the candidate. | Three incomplete compile failures; successful family has 87 canonical row / 16 vtable failures, combined family 78 / 16. Rejected. Exact absent 25b snapshot is not claimed. |
| hc-col-only control | Removing manager context tests whether its contribution is already strictly beneficial. | 53 row / 12 vtable failures, a stronger count frontier; the manager stack is not yet strictly beneficial. Retained as a separate recovery reference, outside the selected completed-manager scope. |
| Exact expression-recipe ordering, including joint ablation | A causal key relation must reproduce captured bytes unperturbed, then remove the entire native residue and preserve extent when intervened; partial reducers alone are insufficient. | Exact per-row single/joint diagnostic results and minimal relations are pinned below. The incompatible extra S_Net packet occurrence was rejected; events 4472+4492 jointly restore its whole native body. |
| Accessor / typed-wrapper negative controls | Removing one genuine call family should change inline/emission topology; an unchanged FE seed falsifies a uniform count-only explanation. | Seven native callers and three helper-emission gains isolated. GetLMessage and SetMainDriver change topology with identical seeds. C_Util rollback restores Insert but loses WriteType and worsens the caller; rejected as a repair. |
| s_client 64/128 FE bucket models | Locked bucket predictions must also hold at the diagnostic boundary probes. | Falsified: before-function K=1/3 restores native, while other sampled values and BE-only K=1/3 do not. No extrapolated count model retained. |
| s_client late LR recycler order | With rotor and colour choices held equal, reversing only the two free-list nodes must restore all reload bytes and change no peer function. | i LR6 to21 gives pClient10 < i21, zero native residue / 1840 bytes, exactly one changed function. Diagnostic internal-LR requirement established; no source filler selected. |

## Compiler evidence and precise requirements

Every one of the 104 final gain/loss rows maps to fresh complete-TU captures in its relevant image, plus a fresh canonical control. Capture function bytes equal the corresponding build objects; unperturbed key replay reproduces all captured functions. Native profiles are retained for PopSmallest, MaybeCollideWorldModel and the two recognized rotation profiles. Event numbers are capture-local.

For each recipe, `F(id)=(id XOR (id>>16)) & 0xffff`; high cost bits are retained. Sorting is unsigned descending. A/B, IDs, domains, exact sampled K sets, optional single-ID algebra, per-event `predict --choice` command argument lists and raw proof paths are in [the data supplement](header_chain_comb_data.json). `both` shifts FE and BE, `front_end` only FE, `back_end` only BE. K windows are 0..512 samples, not a global-period claim. A single-ID offset holds every other ID/tree fixed and is a discriminator, never a declaration-count source proposal.

Several CMoArray helper losses need a relative backend clone order, not a uniform total-count shift. Example: Client CLMessageHelper::WriteHStringArgList needs F(38099)<F(38091), and WriteObject needs F(37917)<F(37897), with both operands backend clones. No uniform FE/BE/both K in 0..512 meets either requirement. Genuine local/inline history must change their relative numbering; padding cannot repair this relation. Coherent interventions test all visits of one exact recipe pair. Joint zero-byte results remain diagnostics and are not strict proof.

An initial coherent-intervention helper used the wrong phase marker for function ownership, returned zero hits and failed closed. Those records are retained separately under trace-invalid-owner-filter; the corrected helper reads the current comparator owner. No zero-hit record is counted. Initial 00-combined exploratory tracing was stopped after selection moved to 01; the final capture set is complete.

The reload exception is source form / recycled live-range numbering, not a changed rotor or colour score: sm_UpdateClientInWorld has identical 82-step rotor history and 69 colour picks, but its final i range becomes6 before pClient10. A private compiler-child free-list permutation changes i6 to21 and restores all nine bytes, in this function alone. Native/canonical pClient6 precedes i92. This proves the required internal LR ordering; expression-key predict explicitly holds those numbers fixed and has no applicable --choice. Before-function K=1/3 controls restore the order while BE-only K=1/3 controls do not. The locked 64/128 FE-bucket models failed and are not extrapolated. Raw creation/free traces, probes, listing and the isolated intervention are in reload-order and the capture folders.

Typed-wrapper/accessor negative controls isolate all seven caller inline-budget gains, and their three newly emitted strict helper copies. GetLMessage and SetMainDriver controls leave the FE seed unchanged while changing the native call-vs-inline topology. C_Util’s direct-write control emits a native Insert copy but deletes the new WriteType copy and worsens its already non-strict caller; it is a discriminator, not a repair. No new trivial genuine-source repair was justified beyond the measured whole dsys API selection.

Shared causes: (1) CMoArray copy/insert and packet clones need relative backend ordering; (2) byte/word packet load order and flags packing combine FE and BE relations; (3) matrix/quaternion/vector helpers share x87 term-order relations; (4) typed wrappers/tiny accessors control call budgets and object-local emission; (5) the s_client reload uses recycled LR indices. Exact repeated relations are deduplicated in shared_exact_relations in the supplement. Per-TU conjunctions below combine all listed loss requirements with new-gain retention, without pretending that distinct backend clones have one common numeric ID.

Loss rows with a full byte/size or source-emission discriminator recorded: **73 / 73**. These diagnostics specify recovery targets; only the unchanged full-image verifier can accept a recovery.

## Per-TU gain/loss groups

### C_Util.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 33/33 → 33/33 → 33/33 | +1/-1; +1/-1 | +1/-1; +1/-1 |

Layer attribution (stage evidence, not proof of original header placement): manager header/call-form layer or its interaction with TU-local recovery; manager layer / combined-context gain.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,...; front_end=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,...; back_end=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,.... Additional emission/source/LR requirements apply.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Client.exe | loss `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0x102c0 | 192→absent | MISSING | None / None | VC5-INL-01/02 / COMDAT emission: Single-family source control in ?SendUpdateUnGuaranteed@CClientMgr@@QAEXPAVCNetMgr@@PAVCBaseConn@@PAHH@Z changes this exact object’s emission; selected/control FE seeds 38176/38182.  Recover genuine caller/inline context that emits this canonical COMDAT while retaining the new strict WriteType copy. The diagnostic direct-call rollback emits its native 192-byte body but loses the WriteType gain, so it is not a repair. No ID predictor applies before emission. |
| Client.exe | gain `?WriteType@CPacket@@QAEXE@Z` | 0x1820 | absent→336 | EXACT_MATCH | None / 0 | VC5-INL-01/02 / COMDAT emission + VC5-RA-06 retention: Single-family source control in ?SendUpdateUnGuaranteed@CClientMgr@@QAEXPAVCNetMgr@@PAVCBaseConn@@PAHH@Z changes this exact object’s emission; selected/control FE seeds 38176/38182.  Retain the genuine accessor/wrapper call chain causing this object’s native COMDAT emission. event3446 A>B; A=0x0 XOR 38652/BE/<anonymous>; B=0x122 XOR 38677/BE/<anonymous>; both K=0,1,2,3,4,5,6,7,8,9,10,11,...; front_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; event3462 A>B; A=0x0 XOR 38646/BE/<anonymous>; B=0x122 XOR 38677/BE/<anonymous>; both K=0,1,2,3,4,5,6,7,8,9,10,11,...; front_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,... |

### Huffman.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 16/16 → 16/16 → 18/18 | +2/-0; +2/-0 | +2/-0; +2/-0 |
| Server.dll | 22/22 → 22/22 → 23/23 | +1/-0; +1/-0 | +1/-0; +1/-0 |

Layer attribution (stage evidence, not proof of original header placement): TU-local recovery gain retained; base-chain gain retained.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=0,16,24,32,48,56,64,80,88,96,112,120,128,144,152,160,...; front_end=0,16,24,32,48,56,64,80,88,96,112,120,128,144,152,160,...; back_end=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,.... Additional emission/source/LR requirements apply.
* Server.dll: both=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,...; front_end=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,...; back_end=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,.... Additional emission/source/LR requirements apply.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Server.dll | gain `?Load@HNode@@QAEHPAVHuffman@@PAVDStream@@AAK@Z` | 0xe3b5 | 133→135 | EXACT_MATCH | None / 0 | source form (Shogo debug result local/success arm): Keep BOOL bRet, assign the recursive Load result, link child only in the bRet success arm, return FALSE in the failure arm (D: Shogo debug 0x2338d). No numeric ID profile: this is a measured source/branch-form recovery in both images. |
| Client.exe | gain `?Load@HNode@@QAEHPAVHuffman@@PAVDStream@@AAK@Z` | 0x274f0 | 176→192 | EXACT_MATCH | None / 0 | source form (Shogo debug result local/success arm): Keep BOOL bRet, assign the recursive Load result, link child only in the bRet success arm, return FALSE in the failure arm (D: Shogo debug 0x2338d). No numeric ID profile: this is a measured source/branch-form recovery in both images. |
| Client.exe | gain `?PopSmallest@@YAPAVHBNode@@AAV?$CMoArray@PAVHBNode@@VDefaultCache@@@@@Z` | 0x27bf0 | 272→272 | EXACT_MATCH | None / 0 | VC5-RA-06: event1183 A<B; A=0x15 XOR 31333/FE/_nodes, 31335/FE/<anonymous>; B=0x15 XOR 31333/FE/_nodes, 31336/FE/_iSmallest; both K=0,16,24,32,48,56,64,80,88,96,112,120,...; front_end K=0,16,24,32,48,56,64,80,88,96,112,120,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,... |

### MoveObject.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 30/30 → 28/28 → 26/26 | +0/-4; +0/-2 | +0/-4; +0/-2 |
| Server.dll | 32/32 → 31/31 → 29/29 | +0/-3; +1/-3 | +0/-3; +1/-3 |

Layer attribution (stage evidence, not proof of original header placement): base chain first; manager/TU-local context may also contribute; manager header/call-form layer or its interaction with TU-local recovery.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=158,159,161,162,163,165,166,167,213,214,215,217,218,219,221,286,...; front_end=172,173,174,175,180,181,182,183,188,189,190,191,196,197,198,199,...; back_end=none.
* Server.dll: both=172,173,174,175,176,177,178,179,180,181,182,183,184,185,186,187,...; front_end=172,173,174,175,176,177,178,179,180,181,182,183,184,185,186,187,...; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Server.dll | loss `?DoSolidBBoxCollision@@YAHPAUMoveState@@PAVDObject@@AAV?$_CVector@M@@2@Z` | 0x16f1a | 926→923 | UNPROVEN | 0x211 / 176 | VC5-X87-04 / VC5-RA-06: event5921 A<B; A=0x0 XOR 36196/FE/_pushAmount; B=0x122 XOR 36194/FE/_destPos; both K=158,159,160,161,162,163,164,165,166,167,168,169,...; front_end K=158,159,160,161,162,163,164,165,166,167,168,169,...; back_end K=none |
| Server.dll | loss `?FindObjectsInMovement@@YAXPAUMoveState@@PAUFastNode_t@@PAPAVDObject@@AAH@Z` | 0x178d6 | 314→314 | UNPROVEN | 0xe6 / 4 | VC5-X87-04 / VC5-RA-06: event7936 A<B; A=0x2a XOR 36308/FE/_pState; B=0x5a XOR 36308/FE/_pState; both K=44,45,46,47,48,49,50,51,52,53,54,55,...; front_end K=44,45,46,47,48,49,50,51,52,53,54,55,...; back_end K=none |
| Server.dll | loss `?Norm@?$_CVector@M@@QAEXM@Z` | 0x184d3 | 51→51 | UNPROVEN | 0x18 / 2 | VC5-X87-04 / VC5-RA-06: event4854 A<B; A=0x0 XOR 35715/FE/_inv; B=0x122 XOR 35713/FE/_this; both K=127,128,129,130,131,132,133,134,135,136,137,138,...; front_end K=127,128,129,130,131,132,133,134,135,136,137,138,...; back_end K=none |
| Client.exe | loss `?DoSolidBBoxCollision@@YAHPAUMoveState@@PAVDObject@@AAV?$_CVector@M@@2@Z` | 0x3b970 | 1232→1232 | UNPROVEN | 0x37d / 15 | VC5-X87-04 / VC5-RA-06: event7588 A<B; A=0x0 XOR 36210/FE/_pushAmount; B=0x122 XOR 36208/FE/_destPos; both K=144,145,146,147,148,149,150,151,152,153,154,155,...; front_end K=144,145,146,147,148,149,150,151,152,153,154,155,...; back_end K=none |
| Client.exe | loss `?FindObjectsInMovement@@YAXPAUMoveState@@PAUFastNode_t@@PAPAVDObject@@AAH@Z` | 0x3ce80 | 368→368 | UNPROVEN | 0xf5 / 4 | VC5-X87-04 / VC5-RA-06: event11326 A<B; A=0x2b XOR 36322/FE/_pState; B=0x5b XOR 36322/FE/_pState; both K=30,31,32,33,34,35,36,37,38,39,40,41,...; front_end K=30,31,32,33,34,35,36,37,38,39,40,41,...; back_end K=none |
| Client.exe | loss `?MaybeCollideWorldModel@@YAXPAUMoveState@@PAVDObject@@@Z` | 0x3de60 | 1696→1680 | UNPROVEN | 0x1b / 1284 | VC5-X87-04 / VC5-RA-06: event16759 A<B; A=0x36 XOR 36440/FE/_pos2, 37931/BE/<anonymous>; B=0x32 XOR 36440/FE/_pos2, 37931/BE/<anonymous>; both K=1,2,3,5,6,7,9,10,11,13,14,15,...; front_end K=4,5,6,7,12,13,14,15,20,21,22,23,...; back_end K=1,2,3,4,9,10,11,12,17,18,19,20,...; event16803 A<B; A=0xa XOR 36440/FE/_pos2, 37931/BE/<anonymous>; B=0x61 XOR 36440/FE/_pos2, 37931/BE/<anonymous>; both K=21,22,23,24,25,26,27,28,29,30,31,32,...; front_end K=40,41,42,43,44,45,46,47,48,49,50,51,...; back_end K=21,22,23,24,25,26,27,28,29,30,31,32,...; event16851 A<B; A=0x16 XOR 36440/FE/_pos2, 37931/BE/<anonymous>; B=0x12 XOR 36440/FE/_pos2, 37931/BE/<anonymous>; both K=1,2,3,5,6,7,9,10,11,13,14,15,...; front_end K=4,5,6,7,12,13,14,15,20,21,22,23,...; back_end K=1,2,3,4,9,10,11,12,17,18,19,20,...; event16899 A<B; A=0x26 XOR 36440/FE/_pos2, 37931/BE/<anonymous>; B=0x22 XOR 36440/FE/_pos2, 37931/BE/<anonymous>; both K=1,2,3,5,6,7,9,10,11,13,14,15,...; front_end K=4,5,6,7,12,13,14,15,20,21,22,23,...; back_end K=1,2,3,4,9,10,11,12,17,18,19,20,... |
| Client.exe | loss `?Norm@?$_CVector@M@@QAEXM@Z` | 0x3e730 | 112→112 | UNPROVEN | 0x3f / 38 | VC5-X87-04 / VC5-RA-06: event10928 A<B; A=0x0 XOR 35729/FE/_inv; B=0x122 XOR 35727/FE/_this; both K=113,114,115,116,117,118,119,120,121,122,123,124,...; front_end K=113,114,115,116,117,118,119,120,121,122,123,124,...; back_end K=none |

### NetMgr.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 65/62 → 65/62 → 62/59 | +0/-3; +0/-3 | +0/-3; +0/-3 |
| Server.dll | 82/75 → 83/76 → 83/76 | +1/-0; +0/-0 | +1/-0; +0/-0 |

Layer attribution (stage evidence, not proof of original header placement): base chain first; manager/TU-local context may also contribute; base-chain gain retained; manager header/call-form layer or its interaction with TU-local recovery.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=none; front_end=none; back_end=none.
* Server.dll: both=0,1,2,3,4,5,6,15,16,17,18,19,20,21,22,31,...; front_end=0,1,2,3,4,5,6,15,16,17,18,19,20,21,22,31,...; back_end=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,....

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Server.dll | gain `?NumBytesToWrite@CPacket@@QAEHXZ` | 0xb204 | 18→18 | EXACT_MATCH | None / 0 | VC5-RA-06: event3664 A>B; A=0x42 XOR 33289/FE/_this; B=0x4c XOR 33289/FE/_this; both K=0,1,2,3,4,5,6,15,16,17,18,19,...; front_end K=0,1,2,3,4,5,6,15,16,17,18,19,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,... |
| Client.exe | loss `?CreateGroupPacket@CNetMgr@@QAEXAAV?$SmartPointer@VCPacket@@@@@Z` | 0x41320 | 384→384 | UNPROVEN | 0xa6 / 4 | VC5-RA-06: event9862 A<B; A=0x0 XOR 39047/BE/<anonymous>; B=0x0 XOR 39039/BE/_tPtr; both K=none; front_end K=none; back_end K=none; event9887 A<B; A=0x122 XOR 38994/BE/<anonymous>; B=0x0 XOR 39047/BE/<anonymous>; both K=174,175,176,177,178,179,180,181,182,183,184,185,...; front_end K=none; back_end K=174,175,176,177,178,179,180,181,182,183,184,185,...; event9903 A<B; A=0x122 XOR 38994/BE/<anonymous>; B=0x0 XOR 38966/BE/<anonymous>; both K=174,175,176,177,178,179,180,181,182,183,184,185,...; front_end K=none; back_end K=174,175,176,177,178,179,180,181,182,183,184,185,... |
| Client.exe | loss `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0x102c0 | 192→192 | UNPROVEN | 0x40 / 3 | VC5-RA-06: event12291 A<B; A=0x0 XOR 36621/FE/<anonymous>; B=0x122 XOR 36617/FE/_this; both K=247,248,249,250,251,252,253,254,255,256,257,258,...; front_end K=247,248,249,250,251,252,253,254,255,256,257,258,...; back_end K=none; event12307 A<B; A=0x0 XOR 36615/FE/_index; B=0x122 XOR 36617/FE/_this; both K=247,248,249,250,251,252,253,254,255,256,257,258,...; front_end K=247,248,249,250,251,252,253,254,255,256,257,258,...; back_end K=none |
| Client.exe | loss `?WriteType@CPacket@@QAEXG@Z` | 0x235e0 | 336→336 | UNPROVEN | 0x69 / 4 | VC5-RA-06: event11389 A<B; A=0x0 XOR 39450/BE/<anonymous>; B=0x0 XOR 39439/BE/_tPtr; both K=none; front_end K=none; back_end K=none; event11414 A<B; A=0x122 XOR 39465/BE/<anonymous>; B=0x0 XOR 39450/BE/<anonymous>; both K=215,216,217,218,219,220,221,222,223,224,225,226,...; front_end K=none; back_end K=215,216,217,218,219,220,221,222,223,224,225,226,...; event11430 A<B; A=0x122 XOR 39465/BE/<anonymous>; B=0x0 XOR 39434/BE/<anonymous>; both K=215,216,217,218,219,220,221,222,223,224,225,226,...; front_end K=none; back_end K=215,216,217,218,219,220,221,222,223,224,225,226,... |

### Packet.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 20/20 → 18/18 → 19/19 | +0/-1; +1/-0 | +0/-1; +1/-0 |

Layer attribution (stage evidence, not proof of original header placement): base chain first; manager/TU-local context may also contribute.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=218,219,220,221,222,223,224,225,226,227,228,229,230,231,232,233,...; front_end=none; back_end=218,219,220,221,222,223,224,225,226,227,228,229,230,231,232,233,....

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Client.exe | loss `?WriteRaw@CPacket@@QAEXPAXG@Z` | 0x42ab0 | 352→352 | UNPROVEN | 0x93 / 3 | VC5-RA-06: event1309 A<B; A=0x122 XOR 32806/BE/<anonymous>; B=0x0 XOR 32789/BE/<anonymous>; both K=218,219,220,221,222,223,224,225,226,227,228,229,...; front_end K=none; back_end K=218,219,220,221,222,223,224,225,226,227,228,229,...; event1325 A<B; A=0x122 XOR 32806/BE/<anonymous>; B=0x0 XOR 32745/BE/<anonymous>; both K=218,219,220,221,222,223,224,225,226,227,228,229,...; front_end K=none; back_end K=218,219,220,221,222,223,224,225,226,227,228,229,... |

### S_Net.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 21/21 → 18/18 → 19/19 | +0/-2; +1/-0 | +0/-2; +1/-0 |
| Server.dll | 33/33 → 33/33 → 31/31 | +0/-2; +0/-2 | +0/-2; +0/-2 |

Layer attribution (stage evidence, not proof of original header placement): base chain first; manager/TU-local context may also contribute; manager header/call-form layer or its interaction with TU-local recovery.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=183,184,185,186,187,199,200,201,202,203,215,216,217,218,219,231,...; front_end=none; back_end=none.
* Server.dll: both=186,187,196,197,198,199,200,201,202,203,212,213,214,215,216,217,...; front_end=186,187,196,197,198,199,200,201,202,203,212,213,214,215,216,217,...; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Server.dll | loss `?OnSoundUpdatePacket@@YAKPAVCServerMgr@@PAVCPacket@@PAUClient_t@@@Z` | 0x1e98d | 116→116 | UNPROVEN | 0x15 / 6 | VC5-RA-06: event3057 A>B; A=0x40 XOR 36148/FE/_pPacket; B=0x4c XOR 36148/FE/_pPacket; both K=4,5,6,7,8,9,10,11,20,21,22,23,...; front_end K=4,5,6,7,8,9,10,11,20,21,22,23,...; back_end K=none |
| Server.dll | loss `?sm_AddOrQueueClientMessage@@YAKPAVCServerMgr@@PAUClient_t@@EPAVCPacket@@K@Z` | 0x1e15d | 223→223 | UNPROVEN | 0x35 / 5 | VC5-RA-06: event1428 A<B; A=0x14a XOR 35910/FE/_packetFlags; B=0xd XOR 35910/FE/_packetFlags; both K=186,187,188,189,190,191,192,193,194,195,196,197,...; front_end K=186,187,188,189,190,191,192,193,194,195,196,197,...; back_end K=none |
| Client.exe | loss `?NumBytesToWrite@CPacket@@QAEHXZ` | 0x46210 | 32→32 | UNPROVEN | 0x2 / 22 | VC5-RA-06: event3969 A>B; A=0x42 XOR 33297/FE/_this; B=0x4c XOR 33297/FE/_this; both K=7,8,9,10,11,12,13,14,23,24,25,26,...; front_end K=7,8,9,10,11,12,13,14,23,24,25,26,...; back_end K=none |
| Client.exe | loss `?sm_AddOrQueueClientMessage@@YAKPAVCServerMgr@@PAUClient_t@@EPAVCPacket@@K@Z` | 0x4aa10 | 464→464 | UNPROVEN | 0x15 / 329 | VC5-RA-06: event4492 A>B; A=0x42 XOR 37092/BE/<anonymous>; B=0x4c XOR 37092/BE/<anonymous>; both K=4,5,6,7,8,9,10,11,20,21,22,23,...; front_end K=none; back_end K=4,5,6,7,8,9,10,11,20,21,22,23,...; event4472 A<B; A=0x14a XOR 35924/FE/_packetFlags; B=0xd XOR 35924/FE/_packetFlags; both K=172,173,174,175,176,177,178,179,180,181,182,183,...; front_end K=172,173,174,175,176,177,178,179,180,181,182,183,...; back_end K=none |

### ServerMgr.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 63/63 → 62/62 → 65/65 | +3/-1; +3/-0 | +3/-1; +3/-0 |
| Server.dll | 85/85 → 84/84 → 84/84 | +0/-1; +0/-0 | +0/-1; +0/-0 |

Layer attribution (stage evidence, not proof of original header placement): base chain first; manager/TU-local context may also contribute; manager layer / combined-context gain.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=125,126,127,128,129,130,131,132,133,134,135,136,137,138,139,140,...; front_end=125,126,127,128,129,130,131,132,133,134,135,136,137,138,139,140,...; back_end=none. Additional emission/source/LR requirements apply.
* Server.dll: both=124,125,126,127,128,129,130,131,132,133,134,135,136,137,138,139,...; front_end=124,125,126,127,128,129,130,131,132,133,134,135,136,137,138,139,...; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Server.dll | loss `?PreUpdateObjects@CServerMgr@@QAEXXZ` | 0x26845 | 511→511 | UNPROVEN | 0xf7 / 4 | VC5-RA-06: event2797 A<B; A=0x100 XOR 35721/FE/_pObj; B=0x23d XOR 35716/FE/_this; both K=124,125,126,127,128,129,130,131,132,133,134,135,...; front_end K=124,125,126,127,128,129,130,131,132,133,134,135,...; back_end K=none |
| Client.exe | gain `?Insert@?$CMoArray@PAVCBaseDriver@@VDefaultCache@@@@QAEHKABQAVCBaseDriver@@@Z` | 0x21280 | absent→208 | EXACT_MATCH | None / 0 | VC5-INL-01/02 / COMDAT emission: Single-family source control in ?TransferNetDriver@CServerMgr@@QAEHPAVCBaseDriver@@@Z changes this exact object’s emission; selected/control FE seeds 36990/36990.  Retain the genuine accessor/wrapper call chain causing this object’s native COMDAT emission. Native emission in this object is required; numeric ID shift is not applicable before the body exists. |
| Client.exe | loss `?PreUpdateObjects@CServerMgr@@QAEXXZ` | 0x55e40 | 560→560 | UNPROVEN | 0xf6 / 12 | VC5-RA-06: event2948 A<B; A=0x100 XOR 35720/FE/_pObj; B=0x23d XOR 35715/FE/_this; both K=125,126,127,128,129,130,131,132,133,134,135,136,...; front_end K=125,126,127,128,129,130,131,132,133,134,135,136,...; back_end K=none |
| Client.exe | gain `?TransferNetDriver@CServerMgr@@QAEHPAVCBaseDriver@@@Z` | 0x55ba0 | 560→336 | EXACT_MATCH | None / 0 | VC5-INL-01/02 / genuine accessor or typed-wrapper source form: One-family negative control removes only the evidenced accessor/wrapper call; selected/control seeds 36990/36990. Calls and sizes are in the data supplement. Retain the evidenced accessor/wrapper and its caller inline budget. Uniform ID shifts are not an inline-budget predictor. |
| Client.exe | gain `?sm_SetPortalFlags@@YAKPAVCServerMgr@@PADK@Z` | 0x582a0 | 608→432 | EXACT_MATCH | None / 0 | VC5-INL-01/02 / genuine accessor or typed-wrapper source form: One-family negative control removes only the evidenced accessor/wrapper call; selected/control seeds 36990/36994. Calls and sizes are in the data supplement. Retain the evidenced accessor/wrapper and its caller inline budget. Uniform ID shifts are not an inline-budget predictor. |

### clientde_impl.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 210/209 → 211/210 → 211/210 | +2/-1; +2/-2 | +2/-1; +2/-2 |

Layer attribution (stage evidence, not proof of original header placement): manager header/call-form layer or its interaction with TU-local recovery; manager layer / combined-context gain.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=175,176,177,178,179,180,181,182,183,184,185,186,187,188,189,190,...; front_end=none; back_end=175,176,177,178,179,180,181,182,183,184,185,186,187,188,189,190,.... Additional emission/source/LR requirements apply.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Client.exe | loss `?SendToServer@LTClientDE@@UAEKAAVLMessage@@EK@Z` | 0x60e0 | 464→464 | UNPROVEN | 0x79 / 3 | VC5-RA-06: event3643 A<B; A=0x0 XOR 41356/BE/<anonymous>; B=0x122 XOR 41297/BE/<anonymous>; both K=175,176,177,178,179,180,181,182,183,184,185,186,...; front_end K=none; back_end K=175,176,177,178,179,180,181,182,183,184,185,186,...; event3659 A<B; A=0x0 XOR 41266/BE/<anonymous>; B=0x122 XOR 41297/BE/<anonymous>; both K=175,176,177,178,179,180,181,182,183,184,185,186,...; front_end K=none; back_end K=175,176,177,178,179,180,181,182,183,184,185,186,... |
| Client.exe | gain `?StartHMessageWrite@LTClientDE@@UAEPAVLMessage@@XZ` | 0x6570 | 208→144 | EXACT_MATCH | None / 0 | VC5-INL-01/02 / genuine accessor or typed-wrapper source form: One-family negative control removes only the evidenced accessor/wrapper call; selected/control seeds 40490/40490. Calls and sizes are in the data supplement. Retain the evidenced accessor/wrapper and its caller inline budget. Uniform ID shifts are not an inline-budget predictor. |
| Client.exe | gain `?_DeleteAndDestroyArray@?$CMoArray@EVDefaultCache@@@@AAEXXZ` | 0xb000 | absent→32 | EXACT_MATCH | None / 0 | VC5-INL-01/02 / COMDAT emission: Single-family source control in ?StartHMessageWrite@LTClientDE@@UAEPAVLMessage@@XZ changes this exact object’s emission; selected/control FE seeds 40490/40490.  Retain the genuine accessor/wrapper call chain causing this object’s native COMDAT emission. Native emission in this object is required; numeric ID shift is not applicable before the body exists. |

### clientde_impl_sys.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 35/35 → 35/35 → 34/34 | +0/-1; +0/-1 | +0/-1; +0/-1 |

Layer attribution (stage evidence, not proof of original header placement): manager header/call-form layer or its interaction with TU-local recovery.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=3,4,5,6,11,12,13,14,19,20,21,22,27,28,29,30,...; front_end=3,4,5,6,11,12,13,14,19,20,21,22,27,28,29,30,...; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Client.exe | loss `?cis_BackupSurface@@YAHPAVCisSurface@@@Z` | 0xde60 | 192→192 | UNPROVEN | 0x23 / 2 | VC5-RA-06: event7726 A<B; A=0x155 XOR 33385/FE/_pSurface; B=0x151 XOR 33385/FE/_pSurface; both K=3,4,5,6,11,12,13,14,19,20,21,22,...; front_end K=3,4,5,6,11,12,13,14,19,20,21,22,...; back_end K=none |

### clmessagehelper.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 7/7 → 7/7 → 5/5 | +0/-2; +0/-2 | +0/-2; +0/-2 |

Layer attribution (stage evidence, not proof of original header placement): manager header/call-form layer or its interaction with TU-local recovery.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=none; front_end=none; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Client.exe | loss `?WriteHStringArgList@CLMessageHelper@@UAEKPAVLMessageImpl@@HPAPAD@Z` | 0x11f70 | 592→592 | UNPROVEN | 0x175 / 1 | VC5-RA-06: event1153 A<B; A=0x0 XOR 38099/BE/<anonymous>; B=0x0 XOR 38091/BE/_tPtr; both K=none; front_end K=none; back_end K=none |
| Client.exe | loss `?WriteObject@CLMessageHelper@@UAEKPAVLMessageImpl@@PAVDObject@@@Z` | 0x11d60 | 528→528 | UNPROVEN | 0x136 / 1 | VC5-RA-06: event594 A<B; A=0x0 XOR 37917/BE/<anonymous>; B=0x0 XOR 37897/BE/_tPtr; both K=none; front_end K=none; back_end K=none |

### collision.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 28/28 → 24/24 → 27/27 | +0/-1; +3/-0 | +0/-1; +3/-0 |
| Server.dll | 29/29 → 28/28 → 29/29 | +1/-1; +2/-1 | +1/-1; +2/-1 |

Layer attribution (stage evidence, not proof of original header placement): base chain first; manager/TU-local context may also contribute; base-chain gain retained; manager header/call-form layer or its interaction with TU-local recovery.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=2,3,4,5,10,11,12,13,18,19,20,21,26,27,28,29,...; front_end=2,3,4,5,10,11,12,13,18,19,20,21,26,27,28,29,...; back_end=none.
* Server.dll: both=6,10,22,26,38,42,54,58,70,74,86,90,102,106,118,122,...; front_end=6,10,22,26,38,42,54,58,70,74,86,90,102,106,118,122,...; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Server.dll | gain `?FitIntoPushawayPlanes@@YAXXZ` | 0x3503 | 440→440 | EXACT_MATCH | None / 0 | VC5-X87-04 / VC5-RA-06: event5772 A>B; A=0x8 XOR 31365/FE/_pts, 31369/FE/<anonymous>, 31374/FE/_pPlane; B=0x4 XOR 31365/FE/_pts, 31369/FE/<anonymous>, 31374/FE/_pPlane; both K=0,1,3,4,5,6,10,15,16,17,19,20,...; front_end K=0,1,3,4,5,6,10,15,16,17,19,20,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,... |
| Server.dll | loss `?SimpleBoxBSPIntersect@@YAHPAUNode_t@@PAUPhysicsSphere@@@Z` | 0x2706 | 148→148 | UNPROVEN | 0x34 / 4 | VC5-X87-04 / VC5-RA-06: event2083 A<B; A=0x1e4 XOR 31530/FE/_pSphere; B=0x1ec XOR 31530/FE/_pSphere; both K=6,7,8,9,10,11,12,13,22,23,24,25,...; front_end K=6,7,8,9,10,11,12,13,22,23,24,25,...; back_end K=none |
| Client.exe | loss `?DoInterObjectCollisionResponse@@YAXPAVSMoveAbstract@@PAVDObject@@1PAV?$_CVector@M@@M@Z` | 0x14cb0 | 640→640 | UNPROVEN | 0x20 / 72 | VC5-X87-04 / VC5-RA-06: event8287 A<B; A=0x1ef XOR 31650/FE/_oppositeStopPlane; B=0x1eb XOR 31650/FE/_oppositeStopPlane; both K=2,3,4,5,10,11,12,13,18,19,20,21,...; front_end K=2,3,4,5,10,11,12,13,18,19,20,21,...; back_end K=none |

### de_mainworld.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 28/28 → 24/24 → 26/26 | +0/-2; +2/-0 | +0/-2; +2/-0 |
| Server.dll | 26/26 → 22/22 → 22/22 | +0/-4; +1/-1 | +0/-4; +1/-1 |

Layer attribution (stage evidence, not proof of original header placement): base chain first; manager/TU-local context may also contribute; manager header/call-form layer or its interaction with TU-local recovery.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=237,238,239,240,241,242,243,244,245,246,247,248,249,250,251,252,...; front_end=237,238,239,240,241,242,243,244,245,246,247,248,249,250,251,252,...; back_end=none.
* Server.dll: both=317,322,325,330,333,338,341,346,349,354,357,362,365,370,373,378,...; front_end=317,322,325,330,333,338,341,346,349,354,357,362,365,370,373,378,...; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Server.dll | loss `?MatVMul_3x3@@YAXPAV?$_CVector@M@@PAUDMatrix@@0@Z` | 0x7d0b | 83→83 | UNPROVEN | 0xe / 12 | VC5-X87-04 / VC5-RA-06: event10957 A<B; A=0x185 XOR 30282/FE/_pMat; B=0x180 XOR 30282/FE/_pMat; both K=2,3,4,5,10,11,12,13,18,19,20,21,...; front_end K=2,3,4,5,10,11,12,13,18,19,20,21,...; back_end K=none; event10995 A<B; A=0x195 XOR 30282/FE/_pMat; B=0x190 XOR 30282/FE/_pMat; both K=2,3,4,5,10,11,12,13,18,19,20,21,...; front_end K=2,3,4,5,10,11,12,13,18,19,20,21,...; back_end K=none; event11035 A<B; A=0x1a5 XOR 30282/FE/_pMat; B=0x1a0 XOR 30282/FE/_pMat; both K=2,3,4,5,10,11,12,13,18,19,20,21,...; front_end K=2,3,4,5,10,11,12,13,18,19,20,21,...; back_end K=none |
| Server.dll | loss `?w_GenerateTextureCoordinates@@YAXPAUWorldPoly_t@@@Z` | 0x7d5e | 111→111 | UNPROVEN | 0x9 / 2 | VC5-RA-06: event11302 A<B; A=0x36 XOR 31701/FE/_pPoly; B=0x34 XOR 31701/FE/_pPoly; both K=1,2,5,6,9,10,13,14,17,18,21,22,...; front_end K=1,2,5,6,9,10,13,14,17,18,21,22,...; back_end K=none |
| Server.dll | loss `?w_InitLightTableFromLightObjects@@YAXPAVDStream@@PAUWorldBsp_t@@PAULightTable_t@@@Z` | 0x73b1 | 654→658 | UNPROVEN | 0x51 / 407 | VC5-X87-04 / VC5-RA-06: event8485 A<B; A=0x0 XOR 31486/FE/_objectPos; B=0x135 XOR 31488/FE/_objectDataLen; both K=256,257,258,259,260,261,262,263,264,265,266,267,...; front_end K=256,257,258,259,260,261,262,263,264,265,266,267,...; back_end K=none |
| Server.dll | loss `?w_TransformWorldModel@@YAXPAUWorldModelInstance_t@@PAUDMatrix@@@Z` | 0x7b5d | 338→340 | UNPROVEN | 0x1d / 85 | VC5-X87-04 / VC5-RA-06: event10449 A<B; A=0x1b3 XOR 31684/FE/_planePt; B=0x1d4 XOR 31684/FE/_planePt; both K=60,61,62,63,64,65,66,67,68,69,70,71,...; front_end K=60,61,62,63,64,65,66,67,68,69,70,71,...; back_end K=none |
| Client.exe | loss `?w_GenerateTextureCoordinates@@YAXPAUWorldPoly_t@@@Z` | 0x1c410 | 144→144 | UNPROVEN | 0x20 / 68 | VC5-X87-04 / VC5-RA-06: event12926 A<B; A=0xc7 XOR 31795/FE/_vTemp; B=0xdf XOR 31795/FE/_vTemp; both K=13,14,15,16,17,18,19,20,21,22,23,24,...; front_end K=13,14,15,16,17,18,19,20,21,22,23,24,...; back_end K=none |
| Client.exe | loss `?w_InitLightTableFromLightObjects@@YAXPAVDStream@@PAUWorldBsp_t@@PAULightTable_t@@@Z` | 0x1b380 | 1024→1024 | UNPROVEN | 0x152 / 15 | VC5-RA-06: event8482 A<B; A=0x0 XOR 31507/FE/_objectPos; B=0x135 XOR 31509/FE/_objectDataLen; both K=235,236,237,238,239,240,241,242,243,244,245,246,...; front_end K=235,236,237,238,239,240,241,242,243,244,245,246,...; back_end K=none |

### de_objects.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 14/14 → 13/13 → 12/12 | +0/-2; +0/-1 | +0/-2; +0/-1 |
| Server.dll | 18/18 → 18/18 → 16/16 | +0/-2; +0/-2 | +0/-2; +0/-2 |

Layer attribution (stage evidence, not proof of original header placement): base chain first; manager/TU-local context may also contribute; manager header/call-form layer or its interaction with TU-local recovery.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=24,25,74,75,76,77,78,79,80,81,82,83,84,85,86,87,...; front_end=24,25,74,75,76,77,78,79,80,81,82,83,84,85,86,87,...; back_end=none.
* Server.dll: both=81,82,83,84,85,86,87,88,89,90,91,92,93,94,95,96,...; front_end=81,82,83,84,85,86,87,88,89,90,91,92,93,94,95,96,...; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Server.dll | loss `?obj_SetupWorldModelTransform@@YAXPAUWorldModelInstance_t@@@Z` | 0x838a | 424→428 | UNPROVEN | 0x9f / 237 | VC5-X87-04 / VC5-RA-06: event1603 A<B; A=0x122 XOR 36570/FE/_pWorldTranslation; B=0x0 XOR 36571/FE/_pos; both K=38,39,40,41,42,43,44,45,46,47,48,49,...; front_end K=38,39,40,41,42,43,44,45,46,47,48,49,...; back_end K=none |
| Server.dll | loss `?quat_ConvertToMatrix@@YAXPAMQAY03M@Z` | 0x8532 | 277→277 | UNPROVEN | 0x39 / 11 | VC5-X87-04 / VC5-RA-06: event3663 A<B; A=0x0 XOR 36275/FE/<anonymous>; B=0x122 XOR 36271/FE/_pQuat; both K=81,82,83,84,85,86,87,88,89,90,91,92,...; front_end K=81,82,83,84,85,86,87,88,89,90,91,92,...; back_end K=none; event3687 A<B; A=0x0 XOR 36276/FE/_xs; B=0x122 XOR 36271/FE/_pQuat; both K=81,82,83,84,85,86,87,88,89,90,91,92,...; front_end K=81,82,83,84,85,86,87,88,89,90,91,92,...; back_end K=none; event3691 A<B; A=0x0 XOR 36277/FE/_ys; B=0x122 XOR 36271/FE/_pQuat; both K=81,82,83,84,85,86,87,88,89,90,91,92,...; front_end K=81,82,83,84,85,86,87,88,89,90,91,92,...; back_end K=none; event3695 A<B; A=0x0 XOR 36278/FE/_zs; B=0x122 XOR 36271/FE/_pQuat; both K=81,82,83,84,85,86,87,88,89,90,91,92,...; front_end K=81,82,83,84,85,86,87,88,89,90,91,92,...; back_end K=none |
| Client.exe | loss `?MatMul@@YAXPAUDMatrix@@00@Z` | 0x1d2d0 | 720→720 | UNPROVEN | 0x3 / 148 | VC5-X87-04 / VC5-RA-06: event1878 A<B; A=0x14d XOR 30261/FE/_pMat1; B=0x171 XOR 30262/FE/_pMat2; both K=11,12,13,14,15,16,17,18,19,20,21,22,...; front_end K=11,12,13,14,15,16,17,18,19,20,21,22,...; back_end K=none; event1881 A<B; A=0x149 XOR 30261/FE/_pMat1; B=0x161 XOR 30262/FE/_pMat2; both K=11,12,13,14,15,16,17,18,19,20,21,22,...; front_end K=11,12,13,14,15,16,17,18,19,20,21,22,...; back_end K=none; event1884 A<B; A=0x145 XOR 30261/FE/_pMat1; B=0x151 XOR 30262/FE/_pMat2; both K=11,12,13,14,15,16,17,18,19,20,21,22,...; front_end K=11,12,13,14,15,16,17,18,19,20,21,22,...; back_end K=none |
| Client.exe | loss `?obj_SetupWorldModelTransform@@YAXPAUWorldModelInstance_t@@@Z` | 0x1ce10 | 1216→1232 | UNPROVEN | 0x3a / 933 | VC5-X87-04 / VC5-RA-06: event1690 A<B; A=0x122 XOR 36584/FE/_pWorldTranslation; B=0x0 XOR 36585/FE/_pos; both K=24,25,26,27,28,29,30,31,32,33,34,35,...; front_end K=24,25,26,27,28,29,30,31,32,33,34,35,...; back_end K=none |

### dstream.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 2/2 → 1/1 → 1/1 | +0/-1; +0/-0 | +0/-1; +0/-0 |
| Server.dll | 2/2 → 1/1 → 1/1 | +0/-1; +0/-0 | +0/-1; +0/-0 |

Layer attribution (stage evidence, not proof of original header placement): base chain first; manager/TU-local context may also contribute.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=185,186,187,188,189,190,191,192,193,194,195,196,197,198,199,200,...; front_end=185,186,187,188,189,190,191,192,193,194,195,196,197,198,199,200,...; back_end=none.
* Server.dll: both=194,195,196,197,198,199,200,201,202,203,204,205,206,207,208,209,...; front_end=194,195,196,197,198,199,200,201,202,203,204,205,206,207,208,209,...; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Server.dll | loss `?ReadString@DStream@@UAEKPADK@Z` | 0xa7bc | 180→180 | UNPROVEN | 0xa8 / 1 | VC5-RA-06: event91 A<B; A=0x0 XOR 31546/FE/_pStr; B=0x135 XOR 31550/FE/_len; both K=194,195,196,197,198,199,200,201,202,203,204,205,...; front_end K=194,195,196,197,198,199,200,201,202,203,204,205,...; back_end K=none |
| Client.exe | loss `?ReadString@DStream@@UAEKPADK@Z` | 0x21350 | 256→256 | UNPROVEN | 0xe9 / 1 | VC5-RA-06: event91 A<B; A=0x0 XOR 31555/FE/_pStr; B=0x135 XOR 31559/FE/_len; both K=185,186,187,188,189,190,191,192,193,194,195,196,...; front_end K=185,186,187,188,189,190,191,192,193,194,195,196,...; back_end K=none |

### effects.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 9/9 → 9/9 → 9/9 | +1/-1; +1/-1 | +1/-1; +1/-1 |

Layer attribution (stage evidence, not proof of original header placement): manager header/call-form layer or its interaction with TU-local recovery; manager layer / combined-context gain.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=19,20,21,22,23,24,25,26,35,36,37,38,39,40,41,42,...; front_end=19,20,21,22,23,24,25,26,35,36,37,38,39,40,41,42,...; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Client.exe | loss `?Rotate_Init@@YAPAXPAUSurfaceData_t@@HPAPAD@Z` | 0x22d40 | 128→128 | UNPROVEN | 0x39 / 4 | VC5-X87-04 / VC5-RA-06: event496 A<B; A=0x155 XOR 37325/FE/_pSurfaceData; B=0x15d XOR 37325/FE/_pSurfaceData; both K=3,4,5,6,7,8,9,10,19,20,21,22,...; front_end K=3,4,5,6,7,8,9,10,19,20,21,22,...; back_end K=none; event499 A<B; A=0x161 XOR 37325/FE/_pSurfaceData; B=0x151 XOR 37325/FE/_pSurfaceData; both K=19,20,21,22,23,24,25,26,27,28,29,30,...; front_end K=19,20,21,22,23,24,25,26,27,28,29,30,...; back_end K=none |
| Client.exe | gain `?Warble_Update@@YAHPAUSurfaceData_t@@PAX@Z` | 0x23060 | 176→176 | EXACT_MATCH | None / 0 | VC5-X87-04 / VC5-RA-06: event1497 A>B; A=0xc05 XOR 37227/FE/?g_pClientMgr@@3PAVCClientMgr@@A; B=0x171 XOR 37356/FE/_pVoidData; both K=0,1,2,3,4,5,6,7,8,9,10,11,...; front_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; event1515 A>B; A=0xc05 XOR 37227/FE/?g_pClientMgr@@3PAVCClientMgr@@A; B=0x175 XOR 37356/FE/_pVoidData; both K=0,1,2,3,4,5,6,7,8,9,10,11,...; front_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,... |

### ftclient.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 8/8 → 8/8 → 7/7 | +0/-1; +0/-1 | +0/-1; +0/-1 |

Layer attribution (stage evidence, not proof of original header placement): manager header/call-form layer or its interaction with TU-local recovery.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=7,8,9,10,11,12,13,14,23,24,25,26,27,28,29,30,...; front_end=7,8,9,10,11,12,13,14,23,24,25,26,27,28,29,30,...; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Client.exe | loss `?ftc_ProcessPacket@@YAXPAUFTClient_t@@PAVCPacket@@@Z` | 0x23360 | 320→320 | UNPROVEN | 0x64 / 3 | VC5-RA-06: event109 A<B; A=0x40 XOR 35577/FE/_pPacket; B=0x4c XOR 35577/FE/_pPacket; both K=7,8,9,10,11,12,13,14,23,24,25,26,...; front_end K=7,8,9,10,11,12,13,14,23,24,25,26,...; back_end K=none |

### ftserv.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 17/17 → 16/16 → 17/17 | +1/-1; +1/-0 | +1/-1; +1/-0 |
| Server.dll | 27/27 → 26/26 → 25/25 | +0/-2; +1/-2 | +0/-2; +1/-2 |

Layer attribution (stage evidence, not proof of original header placement): base chain first; manager/TU-local context may also contribute; manager header/call-form layer or its interaction with TU-local recovery; manager layer / combined-context gain.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,...; front_end=none; back_end=22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,....
* Server.dll: both=119,120,121,122,123,124,125,126,135,136,137,138,139,140,141,142,...; front_end=119,120,121,122,123,124,125,126,135,136,137,138,139,140,141,142,...; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Server.dll | loss `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0xb6dd | 162→162 | UNPROVEN | 0x33 / 3 | VC5-RA-06: event2138 A<B; A=0x122 XOR 35981/FE/_this; B=0x0 XOR 35985/FE/<anonymous>; both K=115,116,117,118,119,120,121,122,123,124,125,126,...; front_end K=115,116,117,118,119,120,121,122,123,124,125,126,...; back_end K=none; event2154 A<B; A=0x122 XOR 35981/FE/_this; B=0x0 XOR 35979/FE/_index; both K=115,116,117,118,119,120,121,122,123,124,125,126,...; front_end K=115,116,117,118,119,120,121,122,123,124,125,126,...; back_end K=none |
| Server.dll | loss `?fts_ProcessPacket@@YAHPAUFTServ_t@@PAVCPacket@@@Z` | 0xb2f2 | 117→117 | UNPROVEN | 0x14 / 4 | VC5-RA-06: event1003 A<B; A=0x40 XOR 35737/FE/_pPacket; B=0x4c XOR 35737/FE/_pPacket; both K=7,8,9,10,11,12,13,14,23,24,25,26,...; front_end K=7,8,9,10,11,12,13,14,23,24,25,26,...; back_end K=none |
| Client.exe | gain `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0x102c0 | 192→192 | EXACT_MATCH | None / 0 | VC5-RA-06: event2731 A>B; A=0x122 XOR 35991/FE/_this; B=0x0 XOR 35995/FE/<anonymous>; both K=0,1,2,3,4,5,6,7,8,9,10,11,...; front_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; event2747 A>B; A=0x122 XOR 35991/FE/_this; B=0x0 XOR 35989/FE/_index; both K=0,1,2,3,4,5,6,7,8,9,10,11,...; front_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,... |
| Client.exe | loss `?WriteType@CPacket@@QAEXG@Z` | 0x235e0 | 336→336 | UNPROVEN | 0x69 / 3 | VC5-RA-06: event2118 A<B; A=0x122 XOR 36586/BE/<anonymous>; B=0x0 XOR 36561/BE/<anonymous>; both K=22,23,24,25,26,27,28,29,30,31,32,33,...; front_end K=none; back_end K=22,23,24,25,26,27,28,29,30,31,32,33,...; event2134 A<B; A=0x122 XOR 36586/BE/<anonymous>; B=0x0 XOR 36555/BE/<anonymous>; both K=22,23,24,25,26,27,28,29,30,31,32,33,...; front_end K=none; back_end K=22,23,24,25,26,27,28,29,30,31,32,33,... |

### game_serialize.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Server.dll | 16/16 → 15/15 → 15/15 | +0/-1; +0/-0 | +0/-1; +0/-0 |

Layer attribution (stage evidence, not proof of original header placement): base chain first; manager/TU-local context may also contribute.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Server.dll: both=1,2,3,4,5,6,7,8,17,18,19,20,21,22,23,24,...; front_end=1,2,3,4,5,6,7,8,17,18,19,20,21,22,23,24,...; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Server.dll | loss `?sm_RestoreNextObject@@YAKPAVCServerMgr@@PAVDStream@@PAVDObject@@K@Z` | 0xdedc | 387→387 | UNPROVEN | 0x117 / 3 | VC5-RA-06: event3393 A<B; A=0x40 XOR 35919/FE/_pPacket; B=0x4c XOR 35919/FE/_pPacket; both K=1,2,3,4,5,6,7,8,17,18,19,20,...; front_end K=1,2,3,4,5,6,7,8,17,18,19,20,...; back_end K=none |

### geomroutines_includes.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 0/0 → 1/1 → 0/0 | +0/-0; +0/-1 | +0/-0; +0/-1 |
| Server.dll | 2/2 → 1/1 → 1/1 | +0/-1; +0/-0 | +0/-1; +0/-0 |

Layer attribution (stage evidence, not proof of original header placement): base chain first; manager/TU-local context may also contribute.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Server.dll: both=1,5,9,13,17,19,21,25,29,33,37,41,45,49,53,57,...; front_end=1,5,9,13,17,19,21,25,29,33,37,41,45,49,53,57,...; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Server.dll | loss `?gr_SetupTransformation@@YAXPAV?$_CVector@M@@PAM0PAUDMatrix@@@Z` | 0xe2c6 | 141→141 | UNPROVEN | 0x27 / 6 | VC5-X87-04 / VC5-RA-06: event36 A<B; A=0x145 XOR 31116/FE/_pScale; B=0x145 XOR 31117/FE/_pMat; both K=1,3,5,9,11,13,17,19,21,25,27,29,...; front_end K=1,3,5,9,11,13,17,19,21,25,27,29,...; back_end K=none; event75 A<B; A=0x149 XOR 31116/FE/_pScale; B=0x149 XOR 31117/FE/_pMat; both K=1,3,5,7,9,13,15,17,19,21,23,25,...; front_end K=1,3,5,7,9,13,15,17,19,21,23,25,...; back_end K=none; event126 A<B; A=0x122 XOR 31117/FE/_pMat; B=0x122 XOR 31116/FE/_pScale; both K=1,5,9,13,17,19,21,25,29,33,37,41,...; front_end K=1,5,9,13,17,19,21,25,29,33,37,41,...; back_end K=none |

### impl_common.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 52/52 → 55/55 → 54/54 | +5/-3; +0/-1 | +5/-3; +0/-1 |
| Server.dll | 72/72 → 71/71 → 71/71 | +2/-3; +3/-3 | +2/-3; +3/-3 |

Layer attribution (stage evidence, not proof of original header placement): base chain first; manager/TU-local context may also contribute; base-chain gain retained; manager header/call-form layer or its interaction with TU-local recovery; manager layer / combined-context gain.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=none; front_end=none; back_end=none.
* Server.dll: both=90,154; front_end=90,154; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Server.dll | loss `?GetStandingOn@PhysicsLT@@UAEKPAVDObject@@PAVCollisionInfo@@@Z` | 0xee88 | 271→271 | UNPROVEN | 0xbd / 8 | VC5-X87-04 / VC5-RA-06: event1020 A<B; A=0x17d XOR 32695/FE/_pStandingOn; B=0x1fd XOR 32695/FE/_pStandingOn; both K=73,74,75,76,77,78,79,80,81,82,83,84,...; front_end K=73,74,75,76,77,78,79,80,81,82,83,84,...; back_end K=none |
| Server.dll | gain `?ic_GetFileList@@YAPAUFileEntry_t@@PAPAXHPAD@Z` | 0x108d9 | 312→312 | EXACT_MATCH | None / 0 | VC5-RA-06: event6498 A>B; A=0x68 XOR 199/FE/_strlen, 33233/FE/_fullName; B=0x68 XOR 199/FE/_strlen, 33231/FE/_findInfo; both K=0,1,2,3,4,5,6,7,8,9,10,11,...; front_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,... |
| Server.dll | loss `?ic_GetPerpendicularVector@@YAXPAV?$_CVector@M@@00@Z` | 0xefec | 475→475 | UNPROVEN | 0x3e / 4 | VC5-X87-04 / VC5-RA-06: event1659 A<B; A=0x122 XOR 32716/FE/_pPerp; B=0x122 XOR 32714/FE/_pVec; both K=2,3,6,7,10,11,14,15,18,19,20,21,...; front_end K=2,3,6,7,10,11,14,15,18,19,20,21,...; back_end K=none |
| Server.dll | gain `?ic_UncompressSuperRotation@@YAXPADPAV?$_CVector@M@@1@Z` | 0x10095 | 194→194 | EXACT_MATCH | None / 0 | VC5-X87-04 / VC5-RA-06: event5380 A>B; A=0x122 XOR 33029/FE/_up; B=0x122 XOR 33030/FE/_forward; both K=0,4,8,12,16,20,24,26,28,32,36,40,...; front_end K=0,4,8,12,16,20,24,26,28,32,36,40,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; event5393 A>B; A=0x0 XOR 33032/FE/<anonymous>; B=0x122 XOR 33030/FE/_forward; both K=0,1,2,3,4,5,6,7,8,9,10,11,...; front_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,... |
| Server.dll | loss `?quat_Slerp@@YAXPAM00M@Z` | 0xf939 | 254→250 | UNPROVEN | 0xcf / 40 | VC5-X87-04 / VC5-RA-06: event3971 A<B; A=0x145 XOR 32419/FE/_rot1q, 32424/FE/_scalerot1, 32425/FE/<anonymous>; B=0x145 XOR 32414/FE/_pQ1, 32423/FE/_scalerot0, 32425/FE/<anonymous>; both K=2,7,8,10,18,23,26,29,30,31,32,33,...; front_end K=2,7,8,10,18,23,26,29,30,31,32,33,...; back_end K=none |
| Client.exe | loss `?GetStandingOn@PhysicsLT@@UAEKPAVDObject@@PAVCollisionInfo@@@Z` | 0x28390 | 320→320 | UNPROVEN | 0xd3 / 8 | VC5-X87-04 / VC5-RA-06: event929 A<B; A=0x17d XOR 32704/FE/_pStandingOn; B=0x1fd XOR 32704/FE/_pStandingOn; both K=64,65,66,67,68,69,70,71,72,73,74,75,...; front_end K=64,65,66,67,68,69,70,71,72,73,74,75,...; back_end K=none |
| Client.exe | gain `?ic_EncodeCompressRotation@@YAXPAUDRotation_t@@PAUCompRot@@@Z` | 0x2a8c0 | 848→848 | EXACT_MATCH | None / 0 | VC5-X87-04 / VC5-RA-06: event10278 A>B; A=0xd2 XOR 34423/BE/_ys; B=0x159 XOR 33046/FE/_pRot, 34424/BE/_zs; both K=0,1,2,3,4,5,6,7,8,9,10,11,...; front_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,... |
| Client.exe | gain `?ic_EulerRotateX@@YAXPAUDRotation_t@@M@Z` | 0x29ad0 | 208→208 | EXACT_MATCH | None / 0 | VC5-X87-04 / VC5-RA-06: event6855 A>B; A=0x5c XOR 33915/BE/_zs; B=0x59 XOR 33914/BE/_ys; both K=0,5,6,7,8,14,15,16,22,23,24,30,...; front_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; back_end K=0,5,6,7,8,14,15,16,22,23,24,30,...; event6867 A>B; A=0x52 XOR 33915/BE/_zs; B=0x159 XOR 32929/FE/_pRot, 33914/BE/_ys; both K=0,1,2,3,4,5,6,7,8,9,10,11,...; front_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,... |
| Client.exe | gain `?ic_EulerRotateY@@YAXPAUDRotation_t@@M@Z` | 0x29ba0 | 240→224 | EXACT_MATCH | None / 0 | VC5-X87-04 / VC5-RA-06: event7114 A>B; A=0x5c XOR 33949/BE/_zs; B=0x159 XOR 32939/FE/_pRot, 33947/BE/_xs; both K=0,1,2,3,4,5,6,7,8,9,10,11,...; front_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; event7126 A>B; A=0x52 XOR 33947/BE/_xs; B=0x59 XOR 33949/BE/_zs; both K=0,1,2,11,12,13,14,15,16,17,18,19,...; front_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; back_end K=0,1,2,11,12,13,14,15,16,17,18,19,... |
| Client.exe | gain `?ic_EulerRotateZ@@YAXPAUDRotation_t@@M@Z` | 0x29c80 | 224→224 | EXACT_MATCH | None / 0 | VC5-X87-04 / VC5-RA-06: event7354 A>B; A=0x52 XOR 33982/BE/_ys; B=0x159 XOR 32949/FE/_pRot, 33983/BE/_zs; both K=0,1,2,3,4,5,6,7,8,9,10,11,...; front_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; event7376 A>B; A=0x59 XOR 33982/BE/_ys; B=0x159 XOR 32949/FE/_pRot, 33981/BE/_xs; both K=0,1,2,3,4,5,6,7,8,9,10,11,...; front_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,... |
| Client.exe | gain `?ic_GetPerpendicularVector@@YAXPAV?$_CVector@M@@00@Z` | 0x28540 | 608→624 | EXACT_MATCH | None / 0 | VC5-X87-04 / VC5-RA-06: event1568 A>B; A=0x122 XOR 32725/FE/_pPerp; B=0x122 XOR 32723/FE/_pVec; both K=0,3,4,7,8,15,16,19,20,23,24,27,...; front_end K=0,3,4,7,8,15,16,19,20,23,24,27,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,... |
| Client.exe | loss `?ic_InterpolateRotation@@YAKPAUDRotation_t@@00M@Z` | 0x29150 | 320→320 | UNPROVEN | 0xe / 265 | VC5-X87-04 / VC5-RA-06: event4411 A<B; A=0x149 XOR 32871/FE/_pRot1; B=0x149 XOR 32872/FE/_pRot2; both K=2,4,6,8,10,12,14,18,20,22,24,26,...; front_end K=2,4,6,8,10,12,14,18,20,22,24,26,...; back_end K=none; event4414 A<B; A=0x14d XOR 32871/FE/_pRot1; B=0x14d XOR 32872/FE/_pRot2; both K=2,6,8,10,14,18,22,24,26,30,34,38,...; front_end K=2,6,8,10,14,18,22,24,26,30,34,38,...; back_end K=none; event4417 A<B; A=0x122 XOR 32872/FE/_pRot2; B=0x122 XOR 32871/FE/_pRot1; both K=2,6,10,14,18,22,26,30,34,38,42,46,...; front_end K=2,6,10,14,18,22,26,30,34,38,42,46,...; back_end K=none |
| Client.exe | loss `?ic_UncompressRotation@@YAXPADPAUDRotation_t@@@Z` | 0x2b1e0 | 1648→1632 | UNPROVEN | 0x36 / 335 | VC5-X87-04 / VC5-RA-06: event13205 A<B; A=0x3e5 XOR 33086/FE/_mat, 34772/BE/<anonymous>; B=0x3e1 XOR 33086/FE/_mat, 34771/BE/<anonymous>; both K=2,3,6,7,10,11,12,14,15,18,19,22,...; front_end K=2,3,6,7,10,11,14,15,18,19,22,23,...; back_end K=4,5,6,7,13,14,15,20,21,22,23,28,...; event13258 A<B; A=0x3fa XOR 33086/FE/_mat, 34771/BE/<anonymous>; B=0x3e5 XOR 33086/FE/_mat, 34773/BE/<anonymous>; both K=2,3,4,5,6,7,8,9,10,18,19,20,...; front_end K=2,3,4,5,6,7,8,9,10,11,12,13,...; back_end K=11,12,13,14,15,16,17,18,19,20,21,22,... |

### intersect_line.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Server.dll | 2/2 → 0/0 → 0/0 | +0/-2; +0/-0 | +0/-2; +0/-0 |

Layer attribution (stage evidence, not proof of original header placement): base chain first; manager/TU-local context may also contribute.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Server.dll: both=25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,...; front_end=25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,...; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Server.dll | loss `?InsideConvex@@YAHPAUWorldPoly_t@@PAV?$_CVector@M@@@Z` | 0x11721 | 270→270 | UNPROVEN | 0xd2 / 13 | VC5-X87-04 / VC5-RA-06: event1740 A<B; A=0x99 XOR 30952/FE/_edgePlane; B=0xfe XOR 30952/FE/_edgePlane; both K=24,25,26,27,28,29,30,31,32,33,34,35,...; front_end K=24,25,26,27,28,29,30,31,32,33,34,35,...; back_end K=none; event1748 A<B; A=0x99 XOR 30952/FE/_edgePlane; B=0xf2 XOR 30952/FE/_edgePlane; both K=24,25,26,27,28,29,30,31,32,33,34,35,...; front_end K=24,25,26,27,28,29,30,31,32,33,34,35,...; back_end K=none |
| Server.dll | loss `?IntersectLineNode@@YAHPAUNode_t@@PAUIntersectRequest@@@Z` | 0x1158e | 403→403 | UNPROVEN | 0x3c / 14 | VC5-X87-04 / VC5-RA-06: event849 A<B; A=0x67 XOR 31015/FE/_pRequest; B=0xc XOR 31014/FE/_pRoot; both K=25,26,27,28,29,30,31,32,33,34,35,36,...; front_end K=25,26,27,28,29,30,31,32,33,34,35,36,...; back_end K=none |

### lmessage.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 32/32 → 29/29 → 29/29 | +0/-3; +0/-0 | +0/-3; +0/-0 |

Layer attribution (stage evidence, not proof of original header placement): base chain first; manager/TU-local context may also contribute.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=none; front_end=none; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Client.exe | loss `?WriteByte@LMessageImpl@@UAEKE@Z` | 0x34380 | 336→336 | UNPROVEN | 0x6a / 1 | VC5-RA-06: event2442 A<B; A=0x0 XOR 33208/BE/<anonymous>; B=0x0 XOR 33197/BE/_tPtr; both K=none; front_end K=none; back_end K=none |
| Client.exe | loss `?WriteHString@LMessageImpl@@UAEKPAUHSTRING_t@@@Z` | 0x35140 | 576→576 | UNPROVEN | 0x157 / 1 | VC5-RA-06: event6035 A<B; A=0x0 XOR 34270/BE/<anonymous>; B=0x0 XOR 34262/BE/_tPtr; both K=none; front_end K=none; back_end K=none |
| Client.exe | loss `?WriteType@CPacket@@QAEXE@Z` | 0x1820 | 336→336 | UNPROVEN | 0x65 / 4 | VC5-RA-06: event6615 A<B; A=0x0 XOR 34384/BE/<anonymous>; B=0x0 XOR 34373/BE/_tPtr; both K=none; front_end K=none; back_end K=none; event6640 A<B; A=0x122 XOR 34399/BE/<anonymous>; B=0x0 XOR 34384/BE/<anonymous>; both K=161,162,163,164,165,166,167,168,169,170,171,172,...; front_end K=none; back_end K=161,162,163,164,165,166,167,168,169,170,171,172,...; event6656 A<B; A=0x122 XOR 34399/BE/<anonymous>; B=0x0 XOR 34368/BE/<anonymous>; both K=161,162,163,164,165,166,167,168,169,170,171,172,...; front_end K=none; back_end K=161,162,163,164,165,166,167,168,169,170,171,172,... |

### model_construct.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 30/30 → 28/28 → 28/28 | +0/-2; +0/-0 | +0/-2; +0/-0 |
| Server.dll | 30/30 → 30/30 → 30/30 | +1/-1; +0/-0 | +1/-1; +0/-0 |

Layer attribution (stage evidence, not proof of original header placement): base chain first; manager/TU-local context may also contribute; base-chain gain retained.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=none; front_end=none; back_end=none.
* Server.dll: both=217,218,219,220,221,222,223,224,225,226,227,228,229,230,231,232,...; front_end=217,218,219,220,221,222,223,224,225,226,227,228,229,230,231,232,...; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Server.dll | gain `?model_GenerateGeometry@@YAXPAUModel_t@@KK@Z` | 0x13d5e | 374→372 | EXACT_MATCH | None / 0 | VC5-X87-04 / VC5-RA-06: event3615 A>B; A=0x137 XOR 32188/FE/_animationIndex; B=0x1b5 XOR 32187/FE/_pModel; both K=0,1,2,3,4,5,6,7,8,9,10,11,...; front_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,... |
| Server.dll | loss `?quat_ConvertToMatrixTransposed@@YAXPAMQAY03M@Z` | 0x14e40 | 277→277 | UNPROVEN | 0x39 / 11 | VC5-X87-04 / VC5-RA-06: event7360 A<B; A=0x122 XOR 32295/FE/_pQuat; B=0x0 XOR 32299/FE/<anonymous>; both K=217,218,219,220,221,222,223,224,225,226,227,228,...; front_end K=217,218,219,220,221,222,223,224,225,226,227,228,...; back_end K=none; event7384 A<B; A=0x122 XOR 32295/FE/_pQuat; B=0x0 XOR 32300/FE/_xs; both K=217,218,219,220,221,222,223,224,225,226,227,228,...; front_end K=217,218,219,220,221,222,223,224,225,226,227,228,...; back_end K=none; event7388 A<B; A=0x122 XOR 32295/FE/_pQuat; B=0x0 XOR 32301/FE/_ys; both K=217,218,219,220,221,222,223,224,225,226,227,228,...; front_end K=217,218,219,220,221,222,223,224,225,226,227,228,...; back_end K=none; event7392 A<B; A=0x122 XOR 32295/FE/_pQuat; B=0x0 XOR 32302/FE/_zs; both K=217,218,219,220,221,222,223,224,225,226,227,228,...; front_end K=217,218,219,220,221,222,223,224,225,226,227,228,...; back_end K=none |
| Client.exe | loss `?MatMul@@YAXPAUDMatrix@@00@Z` | 0x1d2d0 | 720→720 | UNPROVEN | 0x3 / 148 | VC5-X87-04 / VC5-RA-06: event7169 A<B; A=0x14d XOR 30261/FE/_pMat1; B=0x171 XOR 30262/FE/_pMat2; both K=11,12,13,14,15,16,17,18,19,20,21,22,...; front_end K=11,12,13,14,15,16,17,18,19,20,21,22,...; back_end K=none; event7172 A<B; A=0x149 XOR 30261/FE/_pMat1; B=0x161 XOR 30262/FE/_pMat2; both K=11,12,13,14,15,16,17,18,19,20,21,22,...; front_end K=11,12,13,14,15,16,17,18,19,20,21,22,...; back_end K=none; event7175 A<B; A=0x145 XOR 30261/FE/_pMat1; B=0x151 XOR 30262/FE/_pMat2; both K=11,12,13,14,15,16,17,18,19,20,21,22,...; front_end K=11,12,13,14,15,16,17,18,19,20,21,22,...; back_end K=none |
| Client.exe | loss `?model_GenerateGeometry@@YAXPAUModel_t@@KK@Z` | 0x36730 | 560→560 | UNPROVEN | 0xb7 / 82 | VC5-X87-04 / VC5-RA-06: event3787 A<B; A=0x143 XOR 32228/FE/_vertex, 32897/BE/<anonymous>; B=0xb0 XOR 32897/BE/<anonymous>; both K=none; front_end K=none; back_end K=none; event3789 A<B; A=0x143 XOR 32228/FE/_vertex, 32897/BE/<anonymous>; B=0xb5 XOR 32897/BE/<anonymous>; both K=none; front_end K=none; back_end K=none; event3833 A<B; A=0x130 XOR 32228/FE/_vertex, 32897/BE/<anonymous>; B=0xa0 XOR 32897/BE/<anonymous>; both K=none; front_end K=none; back_end K=none; event3835 A<B; A=0x130 XOR 32228/FE/_vertex, 32897/BE/<anonymous>; B=0xa5 XOR 32897/BE/<anonymous>; both K=none; front_end K=none; back_end K=none; event3879 A<B; A=0x100 XOR 32228/FE/_vertex, 32897/BE/<anonymous>; B=0x90 XOR 32897/BE/<anonymous>; both K=none; front_end K=none; back_end K=none; event3881 A<B; A=0x100 XOR 32228/FE/_vertex, 32897/BE/<anonymous>; B=0x95 XOR 32897/BE/<anonymous>; both K=none; front_end K=none; back_end K=none |

### motion.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Server.dll | 0/0 → 0/0 → 1/1 | +1/-0; +1/-0 | +1/-0; +1/-0 |

Layer attribution (stage evidence, not proof of original header placement): manager layer / combined-context gain.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Server.dll: both=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,...; front_end=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,...; back_end=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,....

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Server.dll | gain `?Cross@?$_CVector@M@@QBE?AV1@V1@@Z` | 0x15ac9 | 58→58 | EXACT_MATCH | None / 0 | VC5-X87-04 / VC5-RA-06: event1923 A>B; A=0x0 XOR 35664/FE/<anonymous>; B=0x122 XOR 35666/FE/_this; both K=0,1,2,3,4,5,6,7,8,9,10,11,...; front_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,... |

### render.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 23/23 → 22/22 → 22/22 | +0/-1; +0/-0 | +0/-1; +0/-0 |

Layer attribution (stage evidence, not proof of original header placement): base chain first; manager/TU-local context may also contribute.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=126,127,128,129,130,131,132,133,134,135,136,137,138,139,140,141,...; front_end=126,127,128,129,130,131,132,133,134,135,136,137,138,139,140,141,...; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Client.exe | loss `?quat_ConvertToMatrix@@YAXPAMQAY03M@Z` | 0x44ca0 | 400→400 | UNPROVEN | 0x2 / 291 | VC5-X87-04 / VC5-RA-06: event4165 A<B; A=0x0 XOR 37254/FE/<anonymous>; B=0x122 XOR 37250/FE/_pQuat; both K=126,127,128,129,130,131,132,133,134,135,136,137,...; front_end K=126,127,128,129,130,131,132,133,134,135,136,137,...; back_end K=none; event4189 A<B; A=0x0 XOR 37255/FE/_xs; B=0x122 XOR 37250/FE/_pQuat; both K=126,127,128,129,130,131,132,133,134,135,136,137,...; front_end K=126,127,128,129,130,131,132,133,134,135,136,137,...; back_end K=none; event4193 A<B; A=0x0 XOR 37256/FE/_ys; B=0x122 XOR 37250/FE/_pQuat; both K=126,127,128,129,130,131,132,133,134,135,136,137,...; front_end K=126,127,128,129,130,131,132,133,134,135,136,137,...; back_end K=none; event4197 A<B; A=0x0 XOR 37257/FE/_zs; B=0x122 XOR 37250/FE/_pQuat; both K=126,127,128,129,130,131,132,133,134,135,136,137,...; front_end K=126,127,128,129,130,131,132,133,134,135,136,137,...; back_end K=none |

### s_client.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 38/38 → 34/34 → 35/35 | +3/-6; +3/-2 | +3/-6; +3/-2 |
| Server.dll | 57/57 → 56/56 → 57/57 | +0/-0; +1/-0 | +0/-0; +1/-0 |

Layer attribution (stage evidence, not proof of original header placement): base chain first; manager/TU-local context may also contribute; manager header/call-form layer or its interaction with TU-local recovery; manager layer / combined-context gain.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=none; front_end=none; back_end=none. Additional emission/source/LR requirements apply.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Client.exe | loss `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0x102c0 | 192→192 | UNPROVEN | 0x40 / 3 | VC5-RA-06: event13848 A<B; A=0x0 XOR 36847/FE/<anonymous>; B=0x122 XOR 36843/FE/_this; both K=21,22,23,24,25,26,27,28,29,30,31,32,...; front_end K=21,22,23,24,25,26,27,28,29,30,31,32,...; back_end K=none; event13864 A<B; A=0x0 XOR 36841/FE/_index; B=0x122 XOR 36843/FE/_this; both K=21,22,23,24,25,26,27,28,29,30,31,32,...; front_end K=21,22,23,24,25,26,27,28,29,30,31,32,...; back_end K=none |
| Client.exe | loss `?NumBytesToWrite@CPacket@@QAEHXZ` | 0x46210 | 32→32 | UNPROVEN | 0x2 / 22 | VC5-RA-06: event1951 A>B; A=0x42 XOR 33297/FE/_this; B=0x4c XOR 33297/FE/_this; both K=7,8,9,10,11,12,13,14,23,24,25,26,...; front_end K=7,8,9,10,11,12,13,14,23,24,25,26,...; back_end K=none |
| Client.exe | loss `?WriteEndUpdateInfo@@YAXPAVCServerMgr@@PAUClient_t@@PAVCPacket@@@Z` | 0x47d60 | 512→512 | UNPROVEN | 0x124 / 3 | VC5-RA-06: event7705 A<B; A=0x122 XOR 38589/BE/<anonymous>; B=0x0 XOR 38643/BE/<anonymous>; both K=67,68,69,70,71,72,73,74,75,76,77,78,...; front_end K=none; back_end K=67,68,69,70,71,72,73,74,75,76,77,78,...; event7721 A<B; A=0x122 XOR 38589/BE/<anonymous>; B=0x0 XOR 38561/BE/<anonymous>; both K=67,68,69,70,71,72,73,74,75,76,77,78,...; front_end K=none; back_end K=67,68,69,70,71,72,73,74,75,76,77,78,... |
| Client.exe | gain `?WriteObjectRemoves@@YAXPAUUpdateInfo@@PAUSentList_t@@@Z` | 0x48160 | 816→672 | EXACT_MATCH | None / 0 | VC5-INL-01/02 / genuine accessor or typed-wrapper source form: One-family negative control removes only the evidenced accessor/wrapper call; selected/control seeds 36883/36892. Calls and sizes are in the data supplement. Retain the evidenced accessor/wrapper and its caller inline budget. Uniform ID shifts are not an inline-budget predictor. |
| Client.exe | loss `?WriteType@CPacket@@QAEXE@Z` | 0x1820 | 336→336 | UNPROVEN | 0x69 / 1 | VC5-RA-06: event12464 A<B; A=0x0 XOR 39365/BE/<anonymous>; B=0x0 XOR 39354/BE/_tPtr; both K=none; front_end K=none; back_end K=none |
| Client.exe | loss `?sm_ProcessNagledPackets@@YAXPAVCServerMgr@@PAUUpdateInfo@@PAUClient_t@@@Z` | 0x47f60 | 512→512 | UNPROVEN | 0x3c / 9 | VC5-RA-06: event8283 A<B; A=0x42 XOR 36410/FE/_pDest; B=0x4c XOR 36410/FE/_pDest; both K=6,7,8,9,10,11,12,13,22,23,24,25,...; front_end K=6,7,8,9,10,11,12,13,22,23,24,25,...; back_end K=none; event8403 A<B; A=0x0 XOR 38840/BE/<anonymous>; B=0x122 XOR 38780/BE/<anonymous>; both K=132,133,134,135,136,137,138,139,140,141,142,143,...; front_end K=none; back_end K=132,133,134,135,136,137,138,139,140,141,142,143,...; event8419 A<B; A=0x0 XOR 38749/BE/<anonymous>; B=0x122 XOR 38780/BE/<anonymous>; both K=132,133,134,135,136,137,138,139,140,141,142,143,...; front_end K=none; back_end K=132,133,134,135,136,137,138,139,140,141,142,143,... |
| Client.exe | gain `?sm_SendCompressionTables@@YAXPAVCServerMgr@@PAUClient_t@@@Z` | 0x46800 | 1376→720 | EXACT_MATCH | None / 0 | VC5-INL-01/02 / genuine accessor or typed-wrapper source form: One-family negative control removes only the evidenced accessor/wrapper call; selected/control seeds 36883/36901. Calls and sizes are in the data supplement. Retain the evidenced accessor/wrapper and its caller inline budget. Uniform ID shifts are not an inline-budget predictor. |
| Client.exe | gain `?sm_TellClientAboutFogLights@@YAXPAVCServerMgr@@PAUClient_t@@@Z` | 0x45bd0 | 816→544 | EXACT_MATCH | None / 0 | VC5-INL-01/02 / genuine accessor or typed-wrapper source form: One-family negative control removes only the evidenced accessor/wrapper call; selected/control seeds 36883/36895. Calls and sizes are in the data supplement. Retain the evidenced accessor/wrapper and its caller inline budget. Uniform ID shifts are not an inline-budget predictor. |
| Client.exe | loss `?sm_UpdateClientInWorld@@YAXPAVCServerMgr@@PAUClient_t@@@Z` | 0x48400 | 1840→1840 | UNPROVEN | 0x4da / 9 | source form / recycled live-range numbering after colouring: All 82 rotor assignments and 69 colour picks/scores agree. Listing identifies the ESI reload as i at stack+0x14. Native LR(pClient)=6 < LR(i)=92; current 10 > 6. A child-only free-list swap gives i=21, changes this function alone, and removes all nine bytes with the native 1840-byte extent. Require LR(pClient)<LR(i) at split caller c2:0x4386b9 so the EDI parameter reload precedes the ESI i reload. This is an internal LR-index domain, not FE/BE expression-key IDs. Before-function diagnostic K=1 or3 restores native; BE-only K=1 or3 does not. predict --choice holds internal LR IDs fixed and cannot model this relation; no fake expression event or uniform K window is supplied. The 64/128-bucket hypotheses were falsified. |

### serverde_impl.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 202/201 → 202/201 → 203/202 | +2/-1; +2/-1 | +2/-1; +2/-1 |
| Server.dll | 219/218 → 217/216 → 219/218 | +2/-2; +2/-0 | +2/-2; +2/-0 |

Layer attribution (stage evidence, not proof of original header placement): base chain first; manager/TU-local context may also contribute; manager header/call-form layer or its interaction with TU-local recovery; manager layer / combined-context gain.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=68,69,70,71,72,73,74,75,76,77,78,79,80,81,82,83,...; front_end=none; back_end=68,69,70,71,72,73,74,75,76,77,78,79,80,81,82,83,.... Additional emission/source/LR requirements apply.
* Server.dll: both=2,3,10,18,26,34,42,338,346,354,362,370,378,386,387,394,...; front_end=2,3,10,18,26,34,42,338,346,354,362,370,378,386,387,394,...; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Server.dll | loss `?si_AnyPointsOnBackside@@YAHPAV?$_CVector@M@@HPAUDPlane_t@@@Z` | 0x2379f | 73→73 | UNPROVEN | 0x16 / 6 | VC5-X87-04 / VC5-RA-06: event7098 A<B; A=0x122 XOR 37548/FE/_pPlane; B=0x122 XOR 37546/FE/_pPoints; both K=2,3,6,7,10,11,14,15,18,19,22,23,...; front_end K=2,3,6,7,10,11,14,15,18,19,22,23,...; back_end K=none; event7093 A<B; A=0x1a7 XOR 37546/FE/_pPoints; B=0x1a1 XOR 37546/FE/_pPoints; both K=2,3,4,5,10,11,12,13,18,19,20,21,...; front_end K=2,3,4,5,10,11,12,13,18,19,20,21,...; back_end K=none |
| Server.dll | loss `?si_AnyPointsOnFrontside@@YAHPAV?$_CVector@M@@HPAUDPlane_t@@@Z` | 0x23756 | 73→73 | UNPROVEN | 0x16 / 6 | VC5-X87-04 / VC5-RA-06: event6966 A<B; A=0x122 XOR 37533/FE/_pPlane; B=0x122 XOR 37531/FE/_pPoints; both K=1,2,3,4,5,6,9,10,13,14,17,18,...; front_end K=1,2,3,4,5,6,9,10,13,14,17,18,...; back_end K=none; event6961 A<B; A=0x1a7 XOR 37531/FE/_pPoints; B=0x1a1 XOR 37531/FE/_pPoints; both K=1,2,3,4,9,10,11,12,17,18,19,20,...; front_end K=1,2,3,4,9,10,11,12,17,18,19,20,...; back_end K=none |
| Server.dll | gain `?si_GetAttachedModelNodeTransform@@YAKPAUHATTACHMENT_t@@PADPAV?$_CVector@M@@PAUDRotation_t@@@Z` | 0x249e6 | 645→645 | EXACT_MATCH | None / 0 | VC5-X87-04 / VC5-RA-06: event11424 A>B; A=0x122 XOR 38094/FE/_hAttachment; B=0x0 XOR 38107/FE/_right; both K=0,1,2,3,4,5,6,7,8,9,10,11,...; front_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,... |
| Server.dll | gain `?si_TiltToPlane@@YAXPAVDObject@@PAV?$_CVector@M@@@Z` | 0x25322 | 387→387 | EXACT_MATCH | None / 0 | VC5-X87-04 / VC5-RA-06: event14156 A>B; A=0x0 XOR 38322/FE/_right; B=0x122 XOR 38319/FE/_pNormal; both K=0,1,2,3,4,5,6,7,8,9,10,11,...; front_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,... |
| Client.exe | loss `?SendToClient@LTServerDE@@UAEKAAVLMessage@@EPAUHCLIENT_t@@K@Z` | 0x4f4f0 | 464→464 | UNPROVEN | 0x72 / 3 | VC5-RA-06: event3687 A<B; A=0x122 XOR 39612/BE/<anonymous>; B=0x0 XOR 39672/BE/<anonymous>; both K=68,69,70,71,72,73,74,75,76,77,78,79,...; front_end K=none; back_end K=68,69,70,71,72,73,74,75,76,77,78,79,...; event3703 A<B; A=0x122 XOR 39612/BE/<anonymous>; B=0x0 XOR 39581/BE/<anonymous>; both K=68,69,70,71,72,73,74,75,76,77,78,79,...; front_end K=none; back_end K=68,69,70,71,72,73,74,75,76,77,78,79,... |
| Client.exe | gain `?StartHMessageWrite@LTServerDE@@UAEPAVLMessage@@XZ` | 0x4f2e0 | 208→144 | EXACT_MATCH | None / 0 | VC5-INL-01/02 / genuine accessor or typed-wrapper source form: One-family negative control removes only the evidenced accessor/wrapper call; selected/control seeds 38792/38792. Calls and sizes are in the data supplement. Retain the evidenced accessor/wrapper and its caller inline budget. Uniform ID shifts are not an inline-budget predictor. |
| Client.exe | gain `?_DeleteAndDestroyArray@?$CMoArray@EVDefaultCache@@@@AAEXXZ` | 0xb000 | absent→32 | EXACT_MATCH | None / 0 | VC5-INL-01/02 / COMDAT emission: Single-family source control in ?StartHMessageWrite@LTServerDE@@UAEPAVLMessage@@XZ changes this exact object’s emission; selected/control FE seeds 38792/38792.  Retain the genuine accessor/wrapper call chain causing this object’s native COMDAT emission. Native emission in this object is required; numeric ID shift is not applicable before the body exists. |

### shellnet.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 43/43 → 43/43 → 42/42 | +0/-1; +0/-1 | +0/-1; +0/-1 |

Layer attribution (stage evidence, not proof of original header placement): manager header/call-form layer or its interaction with TU-local recovery.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=6,7,8,9,10,11,12,13,22,23,24,25,26,27,28,29,...; front_end=6,7,8,9,10,11,12,13,22,23,24,25,26,27,28,29,...; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Client.exe | loss `?OnUpdatePacket@@YAKPAVCClientShell@@PAVCPacket@@@Z` | 0x59620 | 1056→1056 | UNPROVEN | 0x5a / 8 | VC5-RA-06: event1003 A<B; A=0x40 XOR 37658/FE/_pPacket; B=0x4c XOR 37658/FE/_pPacket; both K=6,7,8,9,10,11,12,13,22,23,24,25,...; front_end K=6,7,8,9,10,11,12,13,22,23,24,25,...; back_end K=none |

### slmessagehelper.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 7/7 → 7/7 → 5/5 | +0/-2; +0/-2 | +0/-2; +0/-2 |

Layer attribution (stage evidence, not proof of original header placement): manager header/call-form layer or its interaction with TU-local recovery.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=none; front_end=none; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Client.exe | loss `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0x102c0 | 192→192 | UNPROVEN | 0x40 / 3 | VC5-RA-06: event1737 A<B; A=0x0 XOR 35812/FE/<anonymous>; B=0x122 XOR 35808/FE/_this; both K=32,33,34,35,36,37,38,39,40,41,42,43,...; front_end K=32,33,34,35,36,37,38,39,40,41,42,43,...; back_end K=none; event1753 A<B; A=0x0 XOR 35806/FE/_index; B=0x122 XOR 35808/FE/_this; both K=32,33,34,35,36,37,38,39,40,41,42,43,...; front_end K=32,33,34,35,36,37,38,39,40,41,42,43,...; back_end K=none |
| Client.exe | loss `?WriteHStringArgList@SLMessageHelper@@UAEKPAVLMessageImpl@@HPAPAD@Z` | 0x5d220 | 592→592 | UNPROVEN | 0x175 / 1 | VC5-RA-06: event1459 A<B; A=0x0 XOR 36260/BE/<anonymous>; B=0x0 XOR 36252/BE/_tPtr; both K=none; front_end K=none; back_end K=none |

### streamsim.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 21/20 → 22/21 → 22/21 | +1/-0; +0/-0 | +1/-0; +0/-0 |

Layer attribution (stage evidence, not proof of original header placement): base-chain gain retained.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,...; front_end=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,...; back_end=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,....

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Client.exe | gain `?Write@SSMemStream@@UAEKPAXK@Z` | 0x64040 | 288→288 | EXACT_MATCH | None / 0 | VC5-RA-06: event593 A>B; A=0x0 XOR 31885/BE/<anonymous>; B=0x0 XOR 31874/BE/_tPtr; both K=0,1,2,3,4,5,6,7,8,9,10,11,...; front_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,... |

### tcpdriver.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Client.exe | 42/42 → 40/40 → 41/41 | +0/-1; +1/-0 | +0/-1; +1/-0 |
| Server.dll | 49/49 → 49/49 → 48/48 | +0/-1; +0/-1 | +0/-1; +0/-1 |

Layer attribution (stage evidence, not proof of original header placement): base chain first; manager/TU-local context may also contribute; manager header/call-form layer or its interaction with TU-local recovery.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Client.exe: both=11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,...; front_end=11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,...; back_end=none.
* Server.dll: both=25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,...; front_end=25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,...; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Server.dll | loss `?udp_BuildSockaddrFromString@@YAHPBDPAUsockaddr_in@@@Z` | 0x29943 | 264→266 | UNPROVEN | 0xa / 186 | VC5-RA-06: event64 A<B; A=0x0 XOR 36336/FE/_ip; B=0x137 XOR 36327/FE/_pCmdData; both K=25,26,27,28,29,30,31,32,33,34,35,36,...; front_end K=25,26,27,28,29,30,31,32,33,34,35,36,...; back_end K=none |
| Client.exe | loss `?udp_BuildSockaddrFromString@@YAHPBDPAUsockaddr_in@@@Z` | 0x646e0 | 288→288 | UNPROVEN | 0x7 / 227 | VC5-RA-06: event64 A<B; A=0x0 XOR 36350/FE/_ip; B=0x137 XOR 36341/FE/_pCmdData; both K=11,12,13,14,15,16,17,18,19,20,21,22,...; front_end K=11,12,13,14,15,16,17,18,19,20,21,22,...; back_end K=none |

### visit_pvs.obj

| image | strict rows/RVAs canonical → C04 → final | row +gain/-loss vs canonical; C04 | object-local RVA +gain/-loss vs canonical; C04 |
|---|---|---|---|
| Server.dll | 7/7 → 7/7 → 7/7 | +1/-1; +1/-1 | +1/-1; +1/-1 |

Layer attribution (stage evidence, not proof of original header placement): manager header/call-form layer or its interaction with TU-local recovery; manager layer / combined-context gain.

Captured-expression conjunction per image (first K values only; exact sets in the supplement):

* Server.dll: both=36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,...; front_end=36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,...; back_end=none.

| image | change / exact symbol | RVA | extent before→after | final status | first unmasked diff / bytes | mechanism / requirement |
|---|---|---:|---:|---|---|---|
| Server.dll | gain `?pv_ClipBack@@YAPAPAVDObject@@PAUDPlane_t@@PAPAV1@HPAHH@Z` | 0x2bb57 | 130→130 | EXACT_MATCH | None / 0 | VC5-X87-04 / VC5-RA-06: event673 A>B; A=0x145 XOR 35596/FE/_pPlane; B=0x1d4 XOR fixed LR/constant; both K=0,1,2,3,4,5,6,7,8,9,10,11,...; front_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; event676 A>B; A=0x149 XOR 35596/FE/_pPlane; B=0x1a8 XOR fixed LR/constant; both K=0,1,2,3,4,5,6,7,8,9,10,11,...; front_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; event672 A>B; A=0x1d2 XOR 35596/FE/_pPlane; B=0x1a2 XOR 35596/FE/_pPlane; both K=0,1,2,3,4,5,6,7,8,9,10,11,...; front_end K=0,1,2,3,4,5,6,7,8,9,10,11,...; back_end K=0,1,2,3,4,5,6,7,8,9,10,11,... |
| Server.dll | loss `?pv_ClipFront@@YAPAPAVDObject@@PAUDPlane_t@@PAPAV1@HPAH@Z` | 0x2bbd9 | 131→131 | UNPROVEN | 0x47 / 4 | VC5-X87-04 / VC5-RA-06: event870 A<B; A=0x1d3 XOR 35612/FE/_pPlane; B=0x1a3 XOR 35612/FE/_pPlane; both K=36,37,38,39,40,41,42,43,44,45,46,47,...; front_end K=36,37,38,39,40,41,42,43,44,45,46,47,...; back_end K=none |

## Other non-strict differences

All 76 changed non-strict engine observations (status/extent or raw anchored distance) are retained in the data supplement. These are not accepted improvements. The table gives every available first unmasked difference; missing anchors remain missing.

| image / object | symbol | before status / size / first diff / bytes | final status / size / first diff / bytes |
|---|---|---|---|
| Client.exe / C_Util.obj | `?SendUpdateUnGuaranteed@CClientMgr@@QAEXPAVCNetMgr@@PAVCBaseConn@@PAHH@Z` | UNPROVEN / 992 / 0x2 / 839 | UNPROVEN / 608 / 0x2 / 533 |
| Client.exe / ClientShell.obj | `?SetForce@MotionInfo_t@@QAEXPAV?$_CVector@M@@@Z` | IGNORED / 176 / None / 0 | IGNORED / 176 / None / 0 |
| Client.exe / MoveObject.obj | `?RotateWorldModel@@YAXPAUMoveState@@PAUDRotation_t@@@Z` | UNPROVEN / 2304 / 0x1ac / 583 | UNPROVEN / 2288 / 0x758 / 18 |
| Client.exe / S_Net.obj | `?FillPacketFromInfo@@YAHPAVCServerMgr@@PAUClient_t@@PAVDObject@@PAUObjInfo@@PAVCPacket@@@Z` | UNPROVEN / 3888 / 0x2 / 3033 | UNPROVEN / 3888 / 0x2 / 3034 |
| Client.exe / ServerMgr.obj | `?WriteType@CPacket@@QAEXG@Z` | MISSING / absent / None / None | UNPROVEN / 336 / None / None |
| Client.exe / clientde_impl.obj | `?ci_Get3DCameraPt@@YAKPAVDObject@@HHPAV?$_CVector@M@@@Z` | UNPROVEN / 1008 / 0xf / 345 | UNPROVEN / 1008 / 0x6 / 373 |
| Client.exe / clientde_impl.obj | `?w_DoLightLookup@@YAXPAULightTable_t@@PAV?$_CVector@M@@PAUDRGBColor@@@Z` | UNPROVEN / 1120 / 0x0 / 1018 | UNPROVEN / 1120 / 0x0 / 1011 |
| Client.exe / clientde_impl_sys.obj | `?cis_DrawSurfaceMasked@@YAKPAUHSURFACE_t@@00PAUDRect_t@@HHK@Z` | UNPROVEN / 208 / 0x59 / 43 | UNPROVEN / 208 / 0x59 / 84 |
| Client.exe / clientde_impl_sys.obj | `?cis_DrawSurfaceSolidColor@@YAKPAUHSURFACE_t@@0PAUDRect_t@@HHKK@Z` | UNPROVEN / 272 / 0x4f / 86 | UNPROVEN / 272 / 0x4f / 158 |
| Client.exe / clientde_impl_sys.obj | `?cis_DrawSurfaceToSurfaceTransparent@@YAKPAUHSURFACE_t@@0PAUDRect_t@@HHK@Z` | UNPROVEN / 192 / 0x4f / 43 | UNPROVEN / 192 / 0x4f / 84 |
| Client.exe / clientde_impl_sys.obj | `?cis_GetBorderSize@@YAKPAUHSURFACE_t@@KPAUDRect_t@@@Z` | UNPROVEN / 608 / 0xe9 / 19 | UNPROVEN / 608 / 0xe9 / 26 |
| Client.exe / clientde_impl_sys.obj | `?cis_GetPixel@@YAKPAUHSURFACE_t@@KKPAK@Z` | UNPROVEN / 336 / 0x2 / 134 | UNPROVEN / 368 / 0x2 / 166 |
| Client.exe / clientde_impl_sys.obj | `?cis_InternalTransformSurfaceToSurface@@YAKPAUHSURFACE_t@@0PAUDFloatPt_t@@HHMMMHK@Z` | UNPROVEN / 736 / 0x2 / 608 | UNPROVEN / 736 / 0x2 / 609 |
| Client.exe / clientde_impl_sys.obj | `?cis_RestoreSurface@@YAHPAVCisSurface@@@Z` | UNPROVEN / 512 / 0x16d / 64 | UNPROVEN / 512 / 0x16d / 112 |
| Client.exe / clientde_impl_sys.obj | `?cis_ScaleSurfaceToSurfaceTransparent@@YAKPAUHSURFACE_t@@0PAUDRect_t@@1K@Z` | UNPROVEN / 192 / 0x4f / 45 | UNPROVEN / 192 / 0x4f / 87 |
| Client.exe / clientde_impl_sys.obj | `?cis_SetPixel@@YAKPAUHSURFACE_t@@KKK@Z` | UNPROVEN / 320 / 0xc / 115 | UNPROVEN / 320 / 0x97 / 43 |
| Client.exe / clientde_impl_sys.obj | `?cis_TransformSurfaceToSurfaceTransparent@@YAKPAUHSURFACE_t@@0PAUDFloatPt_t@@HHMMMK@Z` | UNPROVEN / 208 / 0x4f / 45 | UNPROVEN / 208 / 0x4f / 104 |
| Client.exe / clientde_impl_sys.obj | `?cis_WarpSurfaceToSurfaceSolidColor@@YAKPAUHSURFACE_t@@0PAUDWarpPt_t@@HKK@Z` | UNPROVEN / 272 / 0x4f / 86 | UNPROVEN / 272 / 0x4f / 153 |
| Client.exe / clientde_impl_sys.obj | `?cis_WarpSurfaceToSurfaceTransparent@@YAKPAUHSURFACE_t@@0PAUDWarpPt_t@@HK@Z` | UNPROVEN / 192 / 0x4f / 43 | UNPROVEN / 192 / 0x4f / 79 |
| Client.exe / collision.obj | `?ClipBoxIntoTree2@@YAHGPAUCollideInfo@@H@Z` | UNPROVEN / 2304 / 0x1f7 / 2 | UNPROVEN / 2304 / 0x19f / 424 |
| Client.exe / collision.obj | `?DoPointCollision@@YAXPAUCollideRequest@@PAUCollideInfo@@@Z` | UNPROVEN / 512 / 0x4d / 191 | UNPROVEN / 512 / 0x4d / 213 |
| Client.exe / collision.obj | `?StairStepCollide2@@YAXGPAUCollideInfo@@@Z` | UNPROVEN / 880 / 0x83 / 9 | UNPROVEN / 880 / 0x90 / 13 |
| Client.exe / console.obj | `?con_DrawTextLine@@YAXPAURenderStruct_t@@PADPAUDRect_t@@KPAGH33G@Z` | UNPROVEN / 480 / 0x11 / 441 | UNPROVEN / 480 / 0x11 / 445 |
| Client.exe / de_mainworld.obj | `?w_LightLightTable@@YAXPAV?$_CVector@M@@0MPAULightTable_t@@@Z` | UNPROVEN / 800 / 0x2 / 366 | UNPROVEN / 800 / 0x2 / 377 |
| Client.exe / de_mainworld.obj | `?w_TransformWorldModel@@YAXPAUWorldModelInstance_t@@PAUDMatrix@@@Z` | UNPROVEN / 784 / 0x1a / 370 | UNPROVEN / 800 / 0x1a / 708 |
| Client.exe / de_objects.obj | `?obj_AddPolyGridToLeaves@@YAXPAUWorldBsp_t@@PAUPolyGrid_t@@@Z` | UNPROVEN / 672 / 0x172 / 49 | UNPROVEN / 672 / 0x172 / 227 |
| Client.exe / effects.obj | `?Pan_Update@@YAHPAUSurfaceData_t@@PAX@Z` | UNPROVEN / 160 / 0x0 / 139 | UNPROVEN / 160 / 0x0 / 147 |
| Client.exe / effects.obj | `?Rotate_Update@@YAHPAUSurfaceData_t@@PAX@Z` | UNPROVEN / 560 / 0x3 / 37 | UNPROVEN / 560 / 0x2 / 441 |
| Client.exe / impl_common.obj | `?Apply@?$_CMatrix@M@@QAEXAAV1@0@Z` | UNPROVEN / 720 / 0x1 / 715 | UNPROVEN / 720 / 0x0 / 717 |
| Client.exe / impl_common.obj | `?ic_AlignRotation@@YAXPAUDRotation_t@@PAV?$_CVector@M@@1@Z` | UNPROVEN / 624 / 0x2 / 308 | UNPROVEN / 640 / 0x2 / 332 |
| Client.exe / impl_common.obj | `?ic_SetupModelNodeTransform@@YAXPAUModelInstance_t@@KPAV?$_CVector@M@@PAUDRotation_t@@@Z` | UNPROVEN / 1024 / 0x28f / 190 | UNPROVEN / 1024 / 0x28f / 270 |
| Client.exe / impl_common.obj | `?ic_SetupRotationFromMatrix@@YAXPAUDRotation_t@@PAUDMatrix@@@Z` | UNPROVEN / 368 / 0x6 / 241 | UNPROVEN / 336 / 0xb / 11 |
| Client.exe / intersect_line.obj | `?IntersectLine@@YAPAUNode_t@@PAU1@PAV?$_CVector@M@@11PAUDPlane_t@@P6AX0@Z@Z` | UNPROVEN / 800 / 0x68 / 515 | UNPROVEN / 800 / 0x68 / 296 |
| Client.exe / intersect_line.obj | `?IntersectLineNode@@YAHPAUNode_t@@PAUIntersectRequest@@@Z` | UNPROVEN / 800 / 0x35 / 159 | UNPROVEN / 800 / 0x35 / 253 |
| Client.exe / model_construct.obj | `?model_GetNodeTransform@@YAXPAUModel_t@@PAUModelAnim_t@@1KKMKPAUDMatrix@@2@Z` | UNPROVEN / 1632 / 0x2 / 1008 | UNPROVEN / 1632 / 0x2 / 1010 |
| Client.exe / model_construct.obj | `?ours_InterpolateAnimNodesRecursive@@YAPAUDMatrix@@PAUours_AnimNode34@@0PAU1@1@Z` | UNPROVEN / 2496 / 0x50 / 1888 | UNPROVEN / 2480 / 0x50 / 1867 |
| Client.exe / motion.obj | `?CalcMotion@@YAHPAUMotionInfo_t@@@Z` | UNPROVEN / 2912 / 0x2 / 2064 | UNPROVEN / 2912 / 0x2 / 2016 |
| Client.exe / predict.obj | `?pd_Update@@YAXPAVCClientShell@@@Z` | UNPROVEN / 912 / 0x7b / 86 | UNPROVEN / 928 / 0x0 / 567 |
| Client.exe / render.obj | `?r_ProcessAttachment@@YAPAVDObject@@PAV1@PAUAttachment_t@@@Z` | UNPROVEN / 2128 / 0x16 / 1073 | UNPROVEN / 2096 / 0x16 / 1124 |
| Client.exe / s_client.obj | `?WriteType@CPacket@@QAEXK@Z` | MISSING / absent / None / None | UNPROVEN / 336 / None / None |
| Client.exe / s_client.obj | `?WriteType@CPacket@@QAEXM@Z` | MISSING / absent / None / None | UNPROVEN / 336 / None / None |
| Client.exe / s_client.obj | `?WriteUnguaranteedInfo@@YAXPAUUpdateInfo@@PAVDObject@@PAUObjInfo@@@Z` | UNPROVEN / 768 / 0x0 / 664 | UNPROVEN / 592 / 0x167 / 3 |
| Client.exe / s_client.obj | `?sm_FlushUpdate@@YAHPAUUpdateInfo@@PAVCPacket@@EH@Z` | UNPROVEN / 592 / 0x168 / 3 | UNPROVEN / 592 / 0x168 / 4 |
| Client.exe / s_client.obj | `?sm_OnNewConnection@@YAPAUClient_t@@PAVCServerMgr@@PAVCBaseConn@@H@Z` | UNPROVEN / 1504 / 0x242 / 616 | UNPROVEN / 1376 / 0x242 / 20 |
| Client.exe / s_client.obj | `?sm_TellClientToPreloadStuff@@YAKPAVCServerMgr@@PAUClient_t@@@Z` | UNPROVEN / 2224 / 0x0 / 1763 | UNPROVEN / 1056 / 0x287 / 6 |
| Client.exe / s_client.obj | `?sm_UpdatePuttingInWorld@@YAKPAVCServerMgr@@PAUClient_t@@@Z` | UNPROVEN / 1200 / 0x2 / 974 | UNPROVEN / 880 / 0x333 / 9 |
| Client.exe / serverde_impl.obj | `?WriteType@CPacket@@QAEXG@Z` | MISSING / absent / None / None | UNPROVEN / 336 / None / None |
| Client.exe / serverde_impl.obj | `?quat_ConvertFromMatrix@@YAXPAMQAY03M@Z` | IGNORED / 368 / None / None | IGNORED / 352 / None / 0 |
| Client.exe / serverde_impl.obj | `?quat_ConvertToMatrix@@YAXPAMQAY03M@Z` | IGNORED / 400 / None / 0 | IGNORED / 400 / None / 0 |
| Client.exe / serverde_impl.obj | `?si_RecurseAndFindObjectsInCone@@YAXPAUFastNode_t@@@Z` | UNPROVEN / 752 / 0x13 / 269 | UNPROVEN / 752 / 0x13 / 268 |
| Client.exe / serverde_impl.obj | `?si_SetObjectFilenames@@YAKPAVDObject@@PAD1@Z` | UNPROVEN / 1104 / 0x2 / 657 | UNPROVEN / 960 / 0x2 / 516 |
| Client.exe / serverde_impl.obj | `?si_TiltToPlane@@YAXPAVDObject@@PAV?$_CVector@M@@@Z` | UNPROVEN / 480 / 0x2 / 296 | UNPROVEN / 480 / 0x2 / 295 |
| Client.exe / text_mgr.obj | `?tmgr_DrawTextToSurface@@YAXPAVCisSurface@@PAUDRect_t@@1KK@Z` | UNPROVEN / 992 / 0x10 / 632 | UNPROVEN / 992 / 0x10 / 648 |
| Client.exe / visit_pvs.obj | `?VisitPVS@@YAXPAUVisitPVSRequest@@@Z` | UNPROVEN / 1072 / 0x2d / 831 | UNPROVEN / 1072 / 0x318 / 4 |
| Server.dll / MoveObject.obj | `?MatVMul_InPlace_H@@YAMPAUDMatrix@@PAV?$_CVector@M@@@Z` | IGNORED / 135 / None / None | IGNORED / 135 / None / 0 |
| Server.dll / MoveObject.obj | `?quat_ConvertToMatrix@@YAXPAMQAY03M@Z` | IGNORED / 277 / None / None | IGNORED / 277 / None / 0 |
| Server.dll / Packet.obj | `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | IGNORED / 162 / None / None | IGNORED / 162 / None / 0 |
| Server.dll / Packet.obj | `?NumBytesToWrite@CPacket@@QAEHXZ` | IGNORED / 18 / None / None | IGNORED / 18 / None / 0 |
| Server.dll / S_Net.obj | `?OnClientUpdatePacket@@YAKPAVCServerMgr@@PAVCPacket@@PAUClient_t@@@Z` | UNPROVEN / 309 / 0xaa / 88 | UNPROVEN / 308 / 0x15 / 78 |
| Server.dll / ServerMgr.obj | `?FindPointInTree@@YAPAUFastNode_t@@PAUNode_t@@PAV?$_CVector@M@@@Z` | IGNORED / 79 / None / 0 | IGNORED / 79 / None / 0 |
| Server.dll / ServerMgr.obj | `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | IGNORED / 162 / None / None | IGNORED / 162 / None / 0 |
| Server.dll / collision.obj | `?DoInterObjectCollisionResponse@@YAXPAVSMoveAbstract@@PAVDObject@@1PAV?$_CVector@M@@M@Z` | UNPROVEN / 463 / 0xae / 2 | UNPROVEN / 463 / 0x25 / 21 |
| Server.dll / collision.obj | `?DoPointCollision@@YAXPAUCollideRequest@@PAUCollideInfo@@@Z` | UNPROVEN / 433 / 0x49 / 93 | UNPROVEN / 433 / 0x49 / 89 |
| Server.dll / collision.obj | `?StairStepCollide2@@YAXGPAUCollideInfo@@@Z` | UNPROVEN / 716 / 0x70 / 36 | UNPROVEN / 716 / 0x70 / 32 |
| Server.dll / geomroutines_includes.obj | `?quat_ConvertToMatrix@@YAXPAMQAY03M@Z` | IGNORED / 277 / None / 0 | IGNORED / 277 / None / None |
| Server.dll / impl_common.obj | `?Apply@?$_CMatrix@M@@QAEXAAV1@0@Z` | UNPROVEN / 530 / 0x9 / 94 | UNPROVEN / 530 / 0xf / 12 |
| Server.dll / impl_common.obj | `?quat_ConvertToMatrix@@YAXPAMQAY03M@Z` | IGNORED / 277 / None / 0 | IGNORED / 277 / None / 0 |
| Server.dll / intersect_line.obj | `?IntersectLine@@YAPAUNode_t@@PAU1@PAV?$_CVector@M@@11PAUDPlane_t@@P6AX0@Z@Z` | UNPROVEN / 577 / 0xa1 / 39 | UNPROVEN / 577 / 0xbf / 28 |
| Server.dll / motion.obj | `?CalcMotion@@YAHPAUMotionInfo_t@@@Z` | UNPROVEN / 1847 / 0x3a0 / 84 | UNPROVEN / 1847 / 0x34f / 90 |
| Server.dll / s_client.obj | `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | IGNORED / 162 / None / None | IGNORED / 162 / None / 0 |
| Server.dll / serverde_impl.obj | `?SetForce@MotionInfo_t@@QAEXPAV?$_CVector@M@@@Z` | IGNORED / 99 / None / 0 | IGNORED / 99 / None / 0 |
| Server.dll / serverde_impl.obj | `?quat_ConvertFromMatrix@@YAXPAMQAY03M@Z` | IGNORED / 312 / None / 0 | IGNORED / 312 / None / None |
| Server.dll / serverde_impl.obj | `?quat_ConvertToMatrix@@YAXPAMQAY03M@Z` | IGNORED / 277 / None / 0 | IGNORED / 277 / None / None |
| Server.dll / serverde_impl.obj | `?si_RecurseAndFindObjectsInCone@@YAXPAUFastNode_t@@@Z` | UNPROVEN / 469 / 0xc2 / 34 | UNPROVEN / 469 / 0xc2 / 37 |
| Server.dll / serverde_impl.obj | `?w_DoLightLookup@@YAXPAULightTable_t@@PAV?$_CVector@M@@PAUDRGBColor@@@Z` | UNPROVEN / 775 / 0x3 / 708 | UNPROVEN / 771 / 0x3 / 704 |
| Server.dll / slmessagehelper.obj | `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | IGNORED / 162 / None / None | IGNORED / 162 / None / 0 |

## Verified-vtable losses and protected facts

| image | vtable / RVA | slots losing strict verification |
|---|---|---|
| Client.exe | `??_7RezFileStream@@6B@` / 0x7f760 | `?ReadString@DStream@@UAEKPADK@Z @ 0x21350` |
| Client.exe | `??_7DosFileStream@@6B@` / 0x7f788 | `?ReadString@DStream@@UAEKPADK@Z @ 0x21350` |
| Client.exe | `??_7DStream@@6B@` / 0x7f7d8 | `?ReadString@DStream@@UAEKPADK@Z @ 0x21350` |
| Client.exe | `??_7Eng_CPhysicsLT@@6B@` / 0x7f3c0 | `?GetStandingOn@PhysicsLT@@UAEKPAVDObject@@PAVCollisionInfo@@@Z @ 0x28390` |
| Client.exe | `??_7CLMessageHelper@@6B@` / 0x7f6f8 | `?WriteObject@CLMessageHelper@@UAEKPAVLMessageImpl@@PAVDObject@@@Z @ 0x11d60`; `?WriteHStringArgList@CLMessageHelper@@UAEKPAVLMessageImpl@@HPAPAD@Z @ 0x11f70` |
| Client.exe | `??_7SSFile@@6B@` / 0x80258 | `?ReadString@DStream@@UAEKPADK@Z @ 0x21350` |
| Client.exe | `??_7Eng_SPhysicsLT@@6B@` / 0x7fd90 | `?GetStandingOn@PhysicsLT@@UAEKPAVDObject@@PAVCollisionInfo@@@Z @ 0x28390` |
| Client.exe | `??_7SLMessageHelper@@6B@` / 0x80098 | `?WriteHStringArgList@SLMessageHelper@@UAEKPAVLMessageImpl@@HPAPAD@Z @ 0x5d220` |
| Server.dll | `??_7DosFileStream@@6B@` / 0x42248 | `?ReadString@DStream@@UAEKPADK@Z @ 0xa7bc` |
| Server.dll | `??_7DStream@@6B@` / 0x42298 | `?ReadString@DStream@@UAEKPADK@Z @ 0xa7bc` |
| Server.dll | `??_7RezFileStream@@6B@` / 0x422c0 | `?ReadString@DStream@@UAEKPADK@Z @ 0xa7bc` |
| Server.dll | `??_7SSFile@@6B@` / 0x42c10 | `?ReadString@DStream@@UAEKPADK@Z @ 0xa7bc` |
| Server.dll | `??_7SSMemStream@@6B@` / 0x42c38 | `?ReadString@DStream@@UAEKPADK@Z @ 0xa7bc` |
| Server.dll | `??_7Eng_SPhysicsLT@@6B@` / 0x42888 | `?GetStandingOn@PhysicsLT@@UAEKPAVDObject@@PAVCollisionInfo@@@Z @ 0xee88` |

Eight Client and six Server formerly fully verified vtables lose slot verification. No NOT_LINKED/IGNORED row changes, no engine binding conflicts, and no changes to the other six images’ conflict sets. The existing software renderer conflicts remain unchanged. Normal relocation/data/IAT/linker checks were used throughout. Promotion was prohibited and was not run; the ordinary protection comparator reports 73 row failures and 14 vtable failures, so this source is not promotable.

## Independent recovery tasks

The sets below are disjoint and cover all 32 changed TUs. A single coordinator owns shared base/manager/template headers; workers use private header copies and return evidence-backed patches. Header changes must be reconciled centrally and tested across all eight images. Tasks must preserve every listed gain and both image peers; diagnostic objects/count probes never enter builds.

| task | exclusive TU set | required return |
|---|---|---|
| R1 packet/message helpers | `Packet.obj`, `lmessage.obj`, `clmessagehelper.obj`, `slmessagehelper.obj` | Exact native constraints in each row above; genuine ancestry/header or source-form candidate; full-image strict/protected comparison; unresolved relations stated explicitly. |
| R2 collision/movement/PVS | `MoveObject.obj`, `collision.obj`, `motion.obj`, `intersect_line.obj`, `visit_pvs.obj` | Exact native constraints in each row above; genuine ancestry/header or source-form candidate; full-image strict/protected comparison; unresolved relations stated explicitly. |
| R3 world/matrix/effects | `de_mainworld.obj`, `de_objects.obj`, `model_construct.obj`, `geomroutines_includes.obj`, `render.obj`, `effects.obj` | Exact native constraints in each row above; genuine ancestry/header or source-form candidate; full-image strict/protected comparison; unresolved relations stated explicitly. |
| R4 engine interfaces | `impl_common.obj`, `clientde_impl.obj`, `serverde_impl.obj` | Exact native constraints in each row above; genuine ancestry/header or source-form candidate; full-image strict/protected comparison; unresolved relations stated explicitly. |
| R5 network/transfer | `NetMgr.obj`, `S_Net.obj`, `ftclient.obj`, `ftserv.obj`, `tcpdriver.obj` | Exact native constraints in each row above; genuine ancestry/header or source-form candidate; full-image strict/protected comparison; unresolved relations stated explicitly. |
| R6 manager/update consumers | `s_client.obj`, `ServerMgr.obj`, `game_serialize.obj`, `shellnet.obj`, `C_Util.obj` | Exact native constraints in each row above; genuine ancestry/header or source-form candidate; full-image strict/protected comparison; unresolved relations stated explicitly. |
| R7 small context/retention | `clientde_impl_sys.obj`, `dstream.obj`, `streamsim.obj`, `Huffman.obj` | Exact native constraints in each row above; genuine ancestry/header or source-form candidate; full-image strict/protected comparison; unresolved relations stated explicitly. |

Start R1/R5/R6 with the shared CMoArray backend-order and packet-accessor groups; start R2/R3/R4 with the x87/key-sort conjunctions. R7 preserves the HNode source-form/Pop gain while restoring DStream SIB order and the small allocator contexts. A falsified source family needs new genuine evidence or a new discriminator, not another filler/count sweep.

## Reproduction and handoff

Evidence: `candidates/hc-comb/{canonical,c04,col-control,00-combined,01-dsys23,02d-world,03-world-dsys23,final}/`; raw captures: `build/c2trace/cap/`; all include graphs preprocess 187 TU/image contexts with zero failures. Full source snapshots, source hashes, objects, status, raw hdrimpact, protection reports and unmasked first differences are retained. The data supplement pins every ordinary engine/library source file, including packet headers omitted by the older helper’s narrow hash list.

Run `python scripts/header_chain_comb_report.py` to regenerate this ledger from the retained measurements. Main diagnostic commands are `header_chain_comb.py`, `header_chain_comb_trace.py`, `header_chain_comb_paired.py`, `header_chain_comb_joint.py`, `header_chain_comb_extra.py` and `header_chain_comb_inline.py`. No verifier or accepted-state rule was changed.

Patch: `candidates/hc-comb/comb.patch`, against canonical f08ac162, including added diagnostic/report files explicitly. A context query encountered the existing SQLite lock; the initial `context.py next` ultimately failed on the already documented missing receipt fact `83158c283ef2300552b15a597bd38038a6d4cb46fad374a12fe549dafd553e60`. Requested common/predict instruction files were not available. Assigned scope and fresh build evidence were used without repairing/bypassing receipt or verifier rules. A new immutable hc-comb handoff receipt was successfully recorded with `context.py record --meta candidates/hc-comb/handoff.json`.

The patch was applied to a fresh private canonical source tree and all eight images rebuilt with explicit --root. Every full image status reproduces final under the existing unique generated-name identity; engine statuses also agree without normalization. The remaining packaging changes after that build are report/script evidence only. Ordinary source bytes agree after Git line-ending normalization; the sole byte-only difference is recorded in `applied-line-ending-only.json`. Evidence: `candidates/hc-comb/applied/` and `applied-*.log`.

