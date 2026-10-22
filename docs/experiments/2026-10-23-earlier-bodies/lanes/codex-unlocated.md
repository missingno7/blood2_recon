# codex-unlocated lane report

Date: 2026-10-23  
Scope: four functions whose current-image status has no expected RVA. Work stayed in `candidates/codex-unlocated/`; no canonical source, manifest, state, status, or provenance was edited.

## Findings

| Image / function | Native extent | Current object | Anchor diagnosis | Result |
|---|---:|---:|---|---|
| Client.exe `CNetMgr::ReallySendPacket` | `0x40290`, 1145 B, end-exclusive `0x40709` | NetMgr.obj 1152 B (+7) | Client `NetMgr.cpp` has no function locator in `recon/engine/manifest.json`; expected is null and there are no hits. | Native candidate is strong: engine-function string/call evidence maps to Server strict `0x1933f`; direct callers include `0x3ef00` and `0x3fc40`. Current object differs. See residue below. |
| Client.exe `CNetMgr::CheckUnguaranteedInternal` | `0x40a50`, 1414 B, end-exclusive `0x40fd6` | NetMgr.obj 1424 B (+10) | Client `NetMgr.cpp` locator absent; expected is null and there are no hits. | Eight unique string references and the `HandleReceivedPacket` caller at `0x40710` (calls it twice) map it to Server strict `0x1995a`. Current object differs by size; byte-level residue was not isolated. |
| Client.exe `sm_SetPortalFlags` | `0x582a0`, 420 B, end-exclusive `0x58444` | ServerMgr.obj 608 B (+188) | Client `ServerMgr.cpp` locator absent; expected is null and there are no hits. | Unique `ServerDE::SetPortalFlags` string and callers at `0x49320` and `0x50530` map it to Server strict `0x283b6`. Native and current call topology differs; see source-form hypothesis below. |
| Server.dll `MatMul` | `0x8670`, 532 B, end-exclusive `0x8884` | model_construct.obj 532 B; de_objects.obj 532 B | No `MatMul` locator exists in either image's manifest entries for these TUs. Server has two duplicate COMDAT candidates, both unproven with no expected RVA; verifier identity policy requires a single declared owner at an address. | Both current copies are byte-identical to each other, but differ from native in 11 bytes at offsets `[0x1b, 0x25]`; locator/owner alone cannot establish a match. Client status independently reports model_construct and de_objects as EXACT_MATCH at `0x1d2d0`, size 720. |

All four native candidates were checked against the unmodified retail PE and disassembly; each proposed end is immediately after the terminal `ret` instruction. Oracle hashes: Client.exe `EDF7442F26DCBEF72C3B69B4560D0FA41D6C9DAFA45E603FB12BD32FE6EB2DD7`; Server.dll `4F56E6D9729C1B07E387EB9E5B1DD06344C53DD543071DF7BAA543DDD95CCFA5`.

The manifest currently supplies the Server locators `NetMgr.cpp: 0x1933f / 0x1995a` and `ServerMgr.cpp: 0x283b6`, but none of the corresponding Client locators. The direct locator additions to review are therefore Client `NetMgr.cpp` at `0x40290` and `0x40a50`, and Client `ServerMgr.cpp` at `0x582a0`. This is coordinator integration; no manifest was changed. A locator will make comparison addressable, but the size/code differences still need to be solved.

For Server `MatMul`, `obj_SetupWorldModelTransform` at `0x838a` calls it four times; the target sits in the `de_objects` native region before `DebugOut` at `0x890b`. This makes `de_objects.obj` the leading owner hypothesis, not proven linker ownership. If the source converges, the coordinator should confirm the retained COMDAT and declare only that owner at `0x8670`; the duplicate candidate must not also be declared as an independently linked copy. The current Client exact rows at the shared `0x1d2d0` address demonstrate the distinct Client outcome, not proof of Server ownership.

## Strict snapshot (before / after this lane)

No canonical source or accepted status input changed, and no post-change gate was run. The recorded before snapshot is therefore the only verified snapshot for this pass; the after state is unverified but has no lane edits that could change it.

| Image | Function / object row(s) | Before | After |
|---|---|---|---|
| Server.dll | NetMgr `ReallySendPacket` | EXACT_MATCH, `0x1933f`, 903 B | unchanged by this lane; no after gate |
| Server.dll | NetMgr `CheckUnguaranteedInternal` | EXACT_MATCH, `0x1995a`, 1050 B | unchanged by this lane; no after gate |
| Server.dll | ServerMgr `sm_SetPortalFlags` | EXACT_MATCH, `0x283b6`, 275 B | unchanged by this lane; no after gate |
| Server.dll | MatMul in model_construct.obj and de_objects.obj | both UNPROVEN, 532 B, no expected RVA | unchanged by this lane; no after gate |
| Client.exe | NetMgr `ReallySendPacket`, `CheckUnguaranteedInternal`; ServerMgr `sm_SetPortalFlags` | all UNPROVEN with no expected RVA; object sizes 1152 / 1424 / 608 B | unchanged by this lane; no after gate |
| Client.exe | MatMul in model_construct.obj and de_objects.obj | both EXACT_MATCH at `0x1d2d0`, 720 B | unchanged by this lane; no after gate |

The first measured non-strict residues are: `ReallySendPacket` has the two reversed packet-word loads described below; `sm_SetPortalFlags` differs in the `WriteType<D_WORD>` / `Insert<BYTE>` call pattern; Server `MatMul` first differs at byte offset `0x1b` and continues through `0x25`. `CheckUnguaranteedInternal` has a 10-byte size excess, but no first differing instruction offset was measured.

## Residue and source hypotheses

### `ReallySendPacket`

Fresh Client listing comparison confirms the object emits 1152 bytes versus the native 1145. Around the two `CPacket::NumBytesToWrite()` comparisons, native loads `word [packet+0x36]` before `[packet+0x38]`; the fresh object loads `[packet+0x38]` before `[packet+0x36]`. This is consistent with VC5 `/O2` inline/accessor evaluation allocation (VC5-INL-01/03/05), not an ordinary independent-store-order case (VC5-ORD-02). HOT context records prior source-order variants as non-strict, so merely swapping source operands is not a new supported family. A new discriminator must explain both inline sites while preserving the Server `/O1` strict body. No candidate edit was made.

### `CheckUnguaranteedInternal`

Fresh object size is 1424 versus native 1414. The other image is strict at 1050 bytes under Server `/O1`; Client builds this TU under `/O2` with `DE_CLIENT_COMPILE`. An inline-budget/accessor-allocation difference is plausible under VC5-INL-01/03/05 and VC5-MAC-04, but no instruction-level mismatch was isolated in this pass. The falsifier is a byte/instruction comparison against the established `0x40a50` range after a supported RVA-aware compiler probe or a fresh focused disassembly; the current compiler helper cannot take an RVA override for an unanchored function. No candidate edit was made.

### `sm_SetPortalFlags`

The 420-byte native body has an out-of-line `WriteType<D_WORD>` call at `+0xe3` (native `0x235e0`), followed by `Insert<BYTE>` at `+0x11a` (`0x102c0`) and an inline byte store. The fresh object has two `Insert<BYTE>` calls and no `WriteType<D_WORD>` call; its two `WriteType` template bodies expanded. A genuine API-form hypothesis is to use the existing packet `WriteWord` / `WriteByte` wrapper accessors with the corresponding header member declarations enabled, allowing the per-caller inline budget to preserve the native mix (VC5-INL-01/03/05, VC5-MAC-04). This is untested: no header guard or call site was changed because it could affect declaration visibility and other `ServerMgr.cpp` functions. Falsifier: a private candidate listing still expands both template bodies or changes strict peers. No candidate edit was made.

### `MatMul`

Both fresh Server listings emit the same 532-byte body with zero relocations. Raw body comparison against native `0x8670` yields candidate SHA-256 `176b9df397d94d906c39c168a5ccacbe59ac12eed4947b9dcec3af02742d3d71` and native SHA-256 `c328c3ffbe5db7ded45c38911f269f3660713891114aa0bd12998cf1029d7e65`; the only differing range is `[0x1b, 0x25]`. The current `matrix_ops.h` helper expresses terms as `t0+t1+t2+t3`; VC5 emits `t1,t2,t3,t0` for the first result, while native accumulation is `t1,t2,t0,t3`. This changes floating-point accumulation order (VC5-ORD-02 does not justify regrouping it; VC5-SEM-01 requires evidence). Reordering the shared helper without source evidence risks changing Client's exact 720-byte implementation and other consumers. No edit was made. A falsifier for a future source-form candidate is exact Server bytes plus retained Client exactness and no affected peer regression.

## Probe outcomes and receipts

- Read `candidates/CODEX_COMMON.md`, the requested goals/workflow documents, required compiler KB rules, relevant HOT contexts, and current manifest/status data before probing.
- Fresh one-at-a-time listings completed: `listing-netmgr-client/NetMgr.{asm,obj}`, `listing-servermgr-client/ServerMgr.{asm,obj}`, `listing-model-server/model_construct.{asm,obj}`, and `listing-deobj-server/de_objects.{asm,obj}`. Each is a private lane artifact; current NetMgr and ServerMgr sizes agree with the status snapshot.
- `python scripts/compiler_kb.py try FUNC --module M --src candidates/codex-unlocated/<TU>.cpp --peers --frame` was attempted for these unanchored targets (including both object-qualified `MatMul` owners). It returned "no native RVA (no manifest anchor and no strict row): add the anchor or use search.py"; no compiler diagnostic was produced. The helper's `try --help` does not expose `--rva`. The positional Client `ReallySendPacket` attempt also could not resolve a reconstructed function because it has no mapped identity.
- Rules applied: VC5-INL-01/03/05 and VC5-MAC-04 inform the inline hypotheses; VC5-ORD-02 does not permit changing FP accumulation; VC5-CPP-01 requires same overload/copy relocations; VC5-CPP-02 rejects ambiguous duplicate COMDAT owners; VC5-SEM-01 requires semantic evidence for FP ordering.
- No source candidate won. Since no no-loss local gain was established, `search.py --tu ... --meta ...` was not run and there is no search receipt or winner. No promotion, full build, or verify-only run was performed. The accepted status snapshot therefore remains unchanged: Server NetMgr and `sm_SetPortalFlags` are EXACT_MATCH; Client `MatMul` is EXACT_MATCH in both reported TUs; the three Client targets and Server `MatMul` remain UNPROVEN. No strict after-check was run.
- `context.py claim` / `record` were not used because their outputs would write outside this lane's allowed directory. No shared logs, counters, accepted-state rows, or manifests were edited.

## Handoff

The immediate integration task is limited to deciding and adding the three Client locators listed above, then resolving each code residue under both-image strictness. Server `MatMul` needs the 11-byte FP sequence recovered from source evidence and a verified single COMDAT owner before a Server locator/owner decision can prove it. No winner or gate result is claimed by this lane.
