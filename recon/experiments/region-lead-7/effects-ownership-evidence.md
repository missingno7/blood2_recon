# Unresolved ownership audit and effects callback handoff

## Chosen coherent source absence

Candidate: `effects_callbacks.cpp` (private ordinary-source draft), accompanied by `client-effects-disasm.txt`. Oracle SHA-256: `EDF7442F26DCBEF72C3B69B4560D0FA41D6C9DAFA45E603FB12BD32FE6EB2DD7`. The scope is the missing callback/registration family in the existing partial `recon/engine/units/engine_avp2/effects.cpp`; that canonical file already contains `SEData`, `se_CreateData` at Client.exe RVA `0x22af0`, and `InitPan` (table initializer at RVA `0x22aa0`). It does not contain the callbacks below, their shared release helper, the callback descriptor table, or the add/remove registration bodies. These are genuine missing bodies within an existing source context, rather than missing bindings for bodies already present.

The strongest identity evidence is the native descriptor array at VA `0x487710`: exactly three 16-byte records cover `[0x487710,0x487740)`. Their words are:

| Effect | Descriptor VA | Name VA / text | Init RVA | Update RVA / size | Term RVA / size |
|---|---:|---|---:|---:|---:|
| Pan | `0x487710` | `0x487750` / `Pan` | `0x22aa0` (`InitPan`, already in canonical partial source) | `0x22c50` / 179 | `0x22d10` / 14 |
| Rotate | `0x487720` | `0x487748` / `Rotate` | `0x22d40` / 119 | `0x22dc0` / 547 | `0x22ff0` / 14 |
| Warble | `0x487730` | `0x487740` / `Warble` | `0x23000` / 87 | `0x23060` / 172 | `0x23110` / 14 |

The related shared release helper is `0x22d20` / 18 bytes. Registration and list cleanup are `0x23120` / 35 bytes and `0x23150` / 35 bytes. Thus the private candidate covers 11 missing bodies totaling 1,234 native bytes; the existing `InitPan` and `se_CreateData` are context, not counted in that total. The native descriptor loop at `0x23120` walks the exact three-record range in `0x10` steps and calls `cm_AddSurfaceEffect` (RVA `0x1d20`); direct caller `0x22142` invokes this registration body. The cleanup body at `0x23150` is called from `0xf725`, reads the CClientMgr list at `+0xd28`, follows `SurfaceEffectReg::m_pNext` at `+0x0c`, and frees each node through `0x1c6f0`.

## ABI and implementation evidence

The released `SurfaceEffectDesc` in `recon/libs/appheaders/client_de.h` defines `void* InitEffect(SurfaceData*, int, char**)`, `int UpdateEffect(SurfaceData*, void*)`, and `void TermEffect(void*)`; it documents update return 1 as ?surface changed.? Native Pan/Rotate/Warble update bodies each set EAX to 1 and do not overwrite it before return. The AVP2 sibling `effects.cpp` spells these three update functions `void`; the candidate follows the B2.1 callback ABI and machine return evidence with `int` return values. This is an explicit source-generation delta.

The native code supports the body behaviors copied/adapted from `assets/external/gh_avp2_recon/src/client/effects.cpp`:

- Pan update advances both offsets by frame time times their speeds, recomputes the surface origin from the saved P/Q vectors and origin, then returns 1.
- `0x22d20` tests the record pointer and calls `dfree`; Pan, Rotate, and Warble term wrappers all call it.
- Rotate init creates the 0x40-byte `SEData` with origin selection, parses `argv[1]` as degrees when `argc >= 2`, converts by approximately pi/180, and stores `P cross Q` as the axis. Rotate update advances angle, computes sine/cosine rotation, transforms P and Q, and returns 1.
- Warble init creates the same record, parses speed arguments `argv[1]` and `argv[2]` under argc thresholds 2 and 3, and sets offset[1] to 0.5. Warble update advances offsets, scales P by `cos(offset[0])+1.2` and Q by `sin(offset[1])+1.3`, and returns 1.
- Native `SEData` offsets are corroborated by the already reconstructed `se_CreateData`: `O/P/Q/Normal` at `0x00/0x0c/0x18/0x24`, speed at `0x30`, offset at `0x38`, total size `0x40`.

Source ancestry: AVP2 `effects.cpp` supplies the coherent Pan/Rotate/Warble family and registration pattern. Shogo Mac symbol JSON corroborates `InitPan(SurfaceData_t*, int, char**)`, but does not name the other local callbacks. Their candidate names follow the sibling source and are not claimed as recovered B2.1 linker names. Existing `clientmgr_lt1.h` has `g_pClientMgr`/frame-time layout and `m_pSurfaceEffects` at `+0xd28`; `de_world_lt1.h` supplies the registration-node layout. The exact B2.1 original TU is strongly suggested by the descriptor and contiguous callback family, but remains an ownership hypothesis.

The full selected disassembly and byte extents are in `client-effects-disasm.txt`. Capstone decoded the selected extents completely: 179/179, 14/14, 18/18, 119/119, 547/547, 14/14, 87/87, 172/172, 14/14, 35/35, and 35/35. No source was copied into canonical files. No compile, oracle search, or gate was run.

## Bounded ownership audit findings

The region-lead-6 audit reports unresolved-identity totals of 12,119 bytes for Client.exe and 4,913 for Server.dll. This handoff isolates 1,234 Client bytes as one coherent, direct-table-backed missing-source family; those rows remain formally unresolved until the integrator accepts the ownership and handles them. The other totals are not being reclassified here.

Two high-value false-gap examples were checked against actual source bodies:

- The 1,477-byte Client `0x68000` VisitPVS cluster is attributed weakly by link-order interpolation to `visit_pvs.cpp`, but canonical `recon/engine/DE/Common/World/visit_pvs.cpp` already contains the traversal and helper bodies. This is an identity/binding issue, not an absence of ordinary source.
- The repeated `CPacket::WriteType` identity is heavily duplicated by instantiated inline operations; canonical `recon/libs/packet/packet.h` contains the `WriteType` templates and primitive write bodies. The repeated name-string rows should not be counted as missing source solely from unresolved identity.

Other shortlist clues, not expanded into full inventories: Client `ServerMgr.cpp` has `ServerDE::SetPortalFlags` (420 bytes) and `sm_SendToVisibleClients` (319 bytes) with Shogo/Linux/Mac symbol evidence and no matching bodies in current canonical `ServerMgr.cpp`; this is a plausible next genuine-source gap but requires further ABI/layout work. Server `MatMul(DMatrix*,DMatrix*,DMatrix*)` at `0x8670` (532 bytes) is named by sibling symbols, while released `assets/blood2src/AppHeaders/matrix_ops.h` already contains an inline `MatMul` body, so it should be checked as source-backed rather than automatically treated as a gap.
