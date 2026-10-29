# codex-engunloc lane report

Date: 2026-10-29  
Scope: 40 remaining rows from `analysis/engine_recon_status.json` after excluding the three Client functions and both Server `MatMul` object rows covered by `codex-unlocated` (four unique functions, five rows). This includes Client `render.obj` `MatMul`, which that report did not cover. The starting file has 22 Client rows / 8,063 B and 23 Server rows / 1,604 B; this pass covered Client 19 rows / 4,879 B and Server 21 rows / 540 B. Work and this report are confined to `candidates/codex-engunloc/`.

## Result summary

| Classification | Rows | Evidence |
|---|---:|---|
| Bytes equal; manifest locator missing | 8 | Explicit-RVA `engverify.verify` checks returned `EXACT_MATCH`; see proposed locators below. |
| Native counterpart found; bytes differ | 19 | Explicit native address plus vtable/call-graph/atlas or established native function-range evidence; first differences below. |
| No separate native function | 13 | Explicit absent checks returned `NOT_LINKED` with no hits; call-site, vtable, or static-registration evidence below. |

Oracle images used: Client.exe SHA-256 `EDF7442F26DCBEF72C3B69B4560D0FA41D6C9DAFA45E603FB12BD32FE6EB2DD7`; Server.dll SHA-256 `4F56E6D9729C1B07E387EB9E5B1DD06344C53DD543071DF7BAA543DDD95CCFA5`.

### Strict-state snapshot

For located rows, the object function bytes were compared against the unmodified PE at an explicit native RVA using `scripts.engverify.verify`; candidate COFF relocation masks were respected. The eight equal rows returned `EXACT_MATCH`; the 19 mapped differences returned `UNPROVEN` with byte differences. The absent checks explicitly returned `NOT_LINKED` with no hits.

Before this pass, all 40 scoped rows were `UNPROVEN` with no expected RVA and no hits. After this pass, the accepted status/manifests remain unchanged: those rows are still unproven in accepted state because no locator or status was published. The explicit verifier findings are exploratory, not accepted-state updates. No post-change gate was run.

No candidate source or winner was produced. Therefore `compiler_kb.py try --peers` and `search.py` were not run; there was no source family to test. Direct object-to-oracle compares and disassembly were the probes. No promotion or gate result/refusal exists.

## Exact bytes: locator proposals for coordinator

The following are exact object bytes at the listed native RVAs. Set the corresponding address in the named translation unit’s `functions[image][symbol]` manifest map; no manifest was edited here.

| Image | Translation unit | Symbol | RVA |
|---|---|---|---:|
| Server.dll | `recon/engine/DE/MiniServ/ServerMgr.cpp` | `?sm_LoadWorldProgress@@YAXXZ` | `0x25cdb` |
| Server.dll | `recon/engine/DE/NewNet/tcpdriver.cpp` | `?Update@TCPDriver@@UAEXXZ` | `0x25cdb` |
| Server.dll | `recon/engine/DE/Common/World/visit_pvs.cpp` | `?DummyIterateObject@@YAXPAVDObject@@PAX@Z` | `0x25cdb` |
| Server.dll | `recon/engine/DE/Common/World/visit_pvs.cpp` | `?DummyIterateLeaf@@YAXPAULeaf_t@@PAX@Z` | `0x25cdb` |
| Server.dll | `recon/engine/units/objectmgr/objectmgr.cpp` | `?BaseInit@@YAXPAUObjectMgr_t@@PAUObjectCreateStruct_t@@PAVDObject@@@Z` | `0x1a356` |
| Server.dll | `recon/engine/DE/Shared/model_construct.cpp` | `_$E2` | `0x14f56` |
| Server.dll | `recon/engine/DE/Shared/model_construct.cpp` | `_$E3` | `0x14f55` |
| Server.dll | `recon/engine/DE/Common/World/intersect_line.cpp` | `_$E2` | `0x1182f` |

The four one-byte `ret` functions at `0x25cdb` are folded to the same native byte. The TCPDriver vtable is anchored at `0x42c78` by its unique `Init()` slot target at `0x29b9b`; its Update slot points at `0x25cdb`. `sm_LoadWorldProgress` is connected through existing bindings/callers, and the two `visit_pvs` dummy callbacks are independently byte-exact there. `BaseInit` is the first pointer in `g_ObjectTypeFns` at `0x490b0`. The model `$E2`/`$E3` callbacks are the two immediate `_atexit` targets in native `ours_InterpolateAnimNodesRecursive` at `0x14baf` (VA `0x10014f56` and `0x10014f55`). `intersect_line` `$E2` also has an existing binding.

## Native counterparts found; byte differences

Offsets are relative to the native function start. Sizes are candidate object body / native body (or established function extent). “Likely” rule labels are diagnostics, not proven source fixes.

| Image / object | Symbol | RVA | Sizes | First diff | Diagnosis |
|---|---|---:|---:|---:|---|
| Server.dll / `LocalDriver.obj` | `??_GCBaseDriver@@UAEPAXI@Z` | `0x8ee1` | 42 / 29 B | `+0x0` | Native `CBaseDriver` vtable slot 0 starts with scalar-deleting-dtor flag handling; candidate has a different prologue. Duplicate-COMDAT caveat below. |
| Server.dll / `NetMgr.obj` | `?NumBytesToWrite@CPacket@@QAEHXZ` | `0xb204` | 18 / 18 B | `+0x2` | Native reads `[ecx+0x36]` then `[ecx+0x38]`; candidate reverses load order. Likely VC5-ORD-01 / inline-accessor allocation. |
| Server.dll / `visit_pvs.obj` | `?pv_ClipBack@@YAPAPAVDObject@@PAUDPlane_t@@PAPAV1@HPAHH@Z` | `0x2bb57` | 130 / 130 B | `+0x4d` | X87 y/z term order differs; more differences at `+0x50`, `+0x53`, `+0x56`. Likely VC5-RA-06. |
| Server.dll / `model_construct.obj` | `?MatVMul@@YAXPAV?$_CVector@M@@PAUDMatrix@@0@Z` | `0x7caf` | 92 / 92 B | `+0x0e` | X87 dot-product y/z term order differs. Likely VC5-RA-06. |
| Client.exe / `LocalDriver.obj` | `??_GCBaseDriver@@UAEPAXI@Z` | `0x1ecb0` | 47 / 32 B | `+0x0` | Native vtable slot 0 has flag handling and a different prologue. Duplicate-COMDAT caveat below. |
| Client.exe / `NetMgr.obj` | `??0CPacket@@QAE@XZ` | `0x3fdb0` | 192 / 185 B | `+0x81` | Constructor body diverges structurally. Possible inline/API context (VC5-INL-03/05); no isolated fix. |
| Client.exe / `NetMgr.obj` | `?AddToGroup2@CNetMgr@@QAEXPAVCPacket@@PAXH@Z` | `0x414c0` | 352 / 193 B | `+0x16` | 163 masked bytes differ in shared prefix; large structural divergence, no single rule identified. |
| Client.exe / `NetMgr.obj` | `?WriteType@CPacket@@QAEXE@Z` | `0x1820` | 336 / 323 B | `+0x65` | Same-effective-address SIB operand ordering; offsets `+0x65`, `+0x7c`, `+0xd1`. Likely VC5-RA-06. |
| Client.exe / `NetMgr.obj` | `?WriteType@CPacket@@QAEXK@Z` | `0x23f70` | 336 / 331 B | `+0x6d` | One same-address SIB byte difference; likely VC5-RA-06. |
| Client.exe / `s_client.obj` | `?WriteType@CPacket@@QAEXG@Z` | `0x235e0` | 336 / 333 B | `+0x69` | Same-address SIB ordering; offsets `+0x69`, `+0x80`, `+0xd5`. Likely VC5-RA-06. |
| Client.exe / `S_Net.obj` | `?WriteType@CPacket@@QAEXG@Z` | `0x235e0` | 336 / 333 B | `+0x69` | Same-address SIB ordering; offsets `+0x69`, `+0x6d`, `+0x80`, `+0xd5`. Likely VC5-RA-06. |
| Client.exe / `S_Net.obj` | `?WriteType@CPacket@@QAEXK@Z` | `0x23f70` | 336 / 331 B | `+0x69` | Same-address SIB ordering; offsets `+0x69`, `+0x80`, `+0xd5`. Likely VC5-RA-06. |
| Client.exe / `tcpdriver.obj` | `?SetSize@?$CMoArray@VTCPQuery@@VDefaultCache@@@@QAEHK@Z` | `0x66eb0` | 192 / 225 B | `+0x3` | 160 of 172 unmasked bytes differ before candidate end; template/context structural mismatch, no single rule identified. |
| Client.exe / `tcpdriver.obj` | `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | `0x102c0` | 192 / 192 B | `+0x40` | Same-address SIB ordering; offsets `+0x40`, `+0x56`, `+0xb4`. Likely VC5-RA-06. |
| Client.exe / `interface_helpers.obj` | `?cis_RectIntersection@@YAHPAVLTRect@@00@Z` | `0x2fda0` | 112 / 100 B | `+0x4f` | Native uses opposite branch polarity/block layout; atlas names this `CONTEXT_GUIDED cis_RectIntersection`. Likely VC5-CTL-01. |
| Client.exe / `ftserv.obj` | `?WriteType@CPacket@@QAEXK@Z` | `0x23f70` | 336 / 331 B | `+0x6d` | Same-address SIB byte difference; likely VC5-RA-06. |
| Client.exe / `ftserv.obj` | `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | `0x102c0` | 192 / 192 B | `+0x40` | Same-address SIB ordering; offsets `+0x40`, `+0x56`, `+0xb4`. Likely VC5-RA-06. |
| Client.exe / `render.obj` | `?MatMul@@YAXPAUDMatrix@@00@Z` | `0x1d2d0` | 720 / 720 B | `+0x21` | Further difference at `+0x29`; x87 matrix operand order differs. Native 720-B extent is established by exact `model_construct.obj` and `de_objects.obj` peer copies; likely VC5-RA-06. |
| Client.exe / `ftclient.obj` | `?WriteType@CPacket@@QAEXG@Z` | `0x235e0` | 336 / 333 B | `+0x69` | Same-address SIB ordering; offsets `+0x69`, `+0x80`, `+0xd5`. Likely VC5-RA-06. |

### `CBaseDriver` duplicate-COMDAT detail

Both images have a native `CBaseDriver` scalar-deleting destructor at the corresponding base vtable slot: Server vtable `0x423a8` points to `0x8ee1`; Client vtable `0x7f8d0` points to `0x1ecb0`. The `??_E` alias resolves to `??_G`. `DPlayDriver2.obj` and `tcpdriver.obj` also contain same-name peer copies: Server copies are 29 B and byte-exact at the slot; Client copies are 32 B and byte-exact. Server explicit checks accept either owner and both together without conflicts. Client explicit checks with one or both yield `CODEGEN_EQUIVALENT` because `??3@YAXPAX@Z` has a non-bijective binding. Thus the native function exists, but the `LocalDriver.obj` row is a losing copy and is not an exact locator candidate; do not label the symbol globally `NOT_LINKED`. Coordinator should resolve the retained COMDAT owner before assigning a strict locator. A focused follow-up should falsify the likely RA diagnosis by checking actual instruction operands/VC5 ordering; no source variant was tested.

For the packet writer/array insert rows, the disassembly shows commuted base/index operands that address the same memory. VC5-RA-06 is the likely SIB-order rule. Falsifier: a source candidate must make the complete body exact and preserve the opposite-image strict peers under the required `--peers`/`search.py` workflow. No source-level family was tested in this pass. The constructor, `AddToGroup2`, and `SetSize` need a new discriminator before any source hypothesis is worth testing.

## No separate native counterpart: NOT_LINKED proposals

For all entries below, explicit `engverify.verify(..., absent=...)` checks returned `NOT_LINKED` and no PE hits. The accompanying static/call-graph evidence supports the absence decision. Add each symbol to the named translation unit’s `not_linked[image]` array; the proposed change is image-specific.

| Image | Translation unit | Symbol | Evidence |
|---|---|---|---|
| Server.dll | `recon/engine/units/dutil/dutil.cpp` | `?du_strupr@@YAXPAD@Z` | Only debug-record references; no executable relocation callers or native PE hits. Client already has this symbol marked not-linked; this proposes Server only. |
| Server.dll | `recon/engine/DE/NewNet/DPlayDriver2.cpp` | `??1OursDPlayService@@UAE@XZ` | Candidate has only a deleting-dtor reference; native `OursDPlayService` vtable is absent in both images, and native deleting-thunk form does not call a separate destructor. |
| Server.dll | `recon/engine/DE/NewNet/tcpdriver.cpp` | `??_H@YGXPAXIHP6EX0@Z@Z` | Array helper copy has no executable relocation callers and no native hits. |
| Server.dll | `recon/engine/DE/NewNet/tcpdriver.cpp` | `??_I@YGXPAXIHP6EX0@Z@Z` | Same: no executable relocation callers and no native hits. |
| Server.dll | `recon/engine/DE/Shared/model_construct.cpp` | `??_H@YGXPAXIHP6EX0@Z@Z` | Array helper copy has no executable relocation callers and no native hits. |
| Server.dll | `recon/engine/DE/Shared/model_construct.cpp` | `_$E4` | Candidate recursive interpolator registers three `_atexit` callbacks; native `0x14baf` registers only two, at `0x14f56` / `0x14f55`. No native E4 registration or other caller. One-byte pattern search is not relied upon. |
| Server.dll | `recon/engine/DE/Common/World/clippoly.cpp` | `??_H@YGXPAXIHP6EX0@Z@Z` | Array helper copy has no executable relocation callers and no native hits. |
| Server.dll | `recon/engine/units/engine_avp2/de_objects.cpp` | `??_H@YGXPAXIHP6EX0@Z@Z` | Same: no executable relocation callers and no native hits. |
| Server.dll | `recon/engine/DE/Common/World/intersect_line.cpp` | `??_H@YGXPAXIHP6EX0@Z@Z` | Same: no executable relocation callers and no native hits. |
| Client.exe | `recon/engine/DE/MiniServ/S_Net.cpp` | `?WriteType@CPacket@@QAEXM@Z` | Candidate’s only call is from `FillPacketFromInfo`; native caller at `0x49ac0` has no call to the float writer, consistent with inline/removal. No other object callers or native hits. |
| Client.exe | `recon/engine/DE/Client/console.cpp` | `?con_PackColor@@YAGPAUConsoleRenderView@@K@Z` | Candidate-only caller is `con_DrawBorderedRect`; native caller at `0x16870` uses indirect render callbacks. No other object callers or native hits. |
| Client.exe | `recon/engine/DE/Client/console.cpp` | `?con_FillWords@@YAXPAGKG@Z` | Same caller evidence: native `con_DrawBorderedRect` at `0x16870` uses indirect render callbacks; no separate function or other callers. |
| Client.exe | `recon/engine/DE/NewNet/DPlayDriver2.cpp` | `??1OursDPlayService@@UAE@XZ` | Candidate has only a deleting-dtor reference; native `OursDPlayService` vtable is absent in both images, and native deleting-thunk form does not call a separate destructor. |

The array-helper evidence covers all five Server object copies (`tcpdriver`, `model_construct`, `clippoly`, `de_objects`, `intersect_line`): only debug records reference them; no object contains an executable relocation caller. Their one-byte/common short encodings are not being used as sole proof.

## Work boundary / handoff

Only read-only build objects and oracle images were examined. The explicit RVA verifier calls did not alter accepted rows, manifests, canonical source, or shared state. No new candidate, exact-match promotion, or no-loss search receipt exists. Recommended integration work: review the eight locators and 13 per-image `NOT_LINKED` entries; resolve the `CBaseDriver` COMDAT owner; treat the 19 code differences as open reconstruction problems using the reported first offsets/rule hypotheses. No verify-only run immediately before promotion, full build, promotion, or gate was performed.
