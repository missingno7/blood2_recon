# geomroutines_includes.cpp ? codex-geombody

STATUS: partial

## Scope and result

Target: Client `gr_SetupTransformation` at RVA `0x272a0` (native size 574; current residual 2 bytes). Server `gr_SetupTransformation` at `0xe2c6` (141 bytes; strict before and after). The candidate is `candidates/codex-geombody/geomroutines_includes.cpp`.

The safe exploratory candidate adds the Shogo/AVP2 geometry helper bodies before setup. Full TU search retained every strict claim and added two Server strict inline methods, but Client setup remains 2 bytes open. This candidate is not a source-qualified winner for the geometry TU: pinned ownership evidence places the corresponding Blood II helpers in `impl_common.cpp`, and the new helper bodies do not match either image's native code. No promotion was run.

## Five in-range functions

Disassembly shows compiler-generated global initialization/termination machinery around an 8-byte global object, not the three- or five-vector geometry APIs. The original source object/type is not identified from this evidence; the labels below describe observed roles, not recovered native names.

| Client RVA / size | Observed role | Server RVA / size |
|---|---|---|
| `0x27220` / 10 | Calls the constructor wrapper, then jumps to the destructor-registration wrapper | `0xe261` / 10 |
| `0x27230` / 10 | Loads the global object's address into `ECX`, then tail-calls its initializer | `0xe26b` / 10 |
| `0x27240` / 14 | Registers the destructor wrapper through the runtime registration helper, then returns | `0xe275` / 12 |
| `0x27250` / 10 | Loads the same global address and tail-calls its destructor; destructor target is a one-byte `ret` | `0xe281` / 10 |
| `0x27260` / 59 | Initializer writes byte values 0 through 7 to the global object | `0xe28b` / 59 |

All five have Server counterparts; there is no evidence of an image-specific source presence. The Server initializer additionally clears byte 7 before writing the sequence. The helpers' only direct references to the global are the constructor/destructor wrappers. I did not invent source declarations or bodies for these generated functions because their owner and object type remain unresolved.

## Geometry API identification and source ownership

Shogo Linux and AVP2 identify `gr_GetPerpendicularVector` and `gr_BuildFrameOfReference`. Direct Blood II disassembly confirms the matching behavior in both images:

| API | Client native | Server native | Evidence |
|---|---:|---:|---|
| `gr_GetPerpendicularVector` / Blood II `ic_GetPerpendicularVector` | `0x28540`, 609 B | `0xefec`, 475 B | dot/normalization/fallback algorithm; Shogo Linux symbol; AVP2 body; `impl_common.cpp` range in pinned engine log |
| `gr_BuildFrameOfReference` / Blood II `ic_BuildFrameOfReference` | `0x287b0`, 285 B | `0xf1c7`, 259 B | normalizes forward/up, calls the perpendicular helper, computes right by cross product; Shogo Linux symbol and AVP2 body; `impl_common.cpp` range in pinned engine log |

`recon/engine/LOG.md` lines 834?838 explicitly places the Server helpers at `0xefec`/`0xf1c7` and the Client counterparts in the `impl_common.cpp` extent. The atlas labels some of these with sibling names (`gr_...` / `quat_ConvertFromMatrix`); the names above follow the log's Blood II `ic_...` labels plus the disassembly. Shogo debug lookup returned no bodies for either helper. Shogo Mac call lists corroborate two local-vector constructions in `ic_GetPerpendicularVector`, one in `ic_BuildFrameOfReference`, two sqrt paths, and two calls from BuildFrame to the perpendicular helper.

## Candidate body experiment

The candidate adds sibling-guided implementations of both APIs before setup, using the AVP2 algorithm and Shogo signatures. Its initial estimated cost was +19 FE IDs before setup. `ctxwindows.py` predicted comparator flips for that estimate; the estimate was falsified by capture. The measured candidate shifts setup by +28 FE IDs and the TU's final FE counter by +54.

- Client `ctxwindows` candidate trace: setup starts at FE 30552; all-decision window `[0,0]`. `compiler_kb try` leaves setup at 2 differing bytes, with the first differing byte at `+0x1cd` (instruction begins at `+0x1cc`: `fld [eax] / fmul [ecx]` versus the reversed operands). Peer strict count stays 0; no gains or losses.
- Server `ctxwindows` candidate trace: setup starts at FE 30553; all-decision window `[0,0]`. `compiler_kb try` reports setup exact, with 2 strict peers retained and no loss; the object gains strict `Cross` and `Mag` inline methods (strict count 2 -> 4).
- `objmatch` confirms candidate `gr_GetPerpendicularVector` and `gr_BuildFrameOfReference` bodies are not byte matches in either image. Candidate object sizes are Client 880/416 B and Server 413/118 B, versus native 609/285 B and 475/259 B respectively. Server `Mat_Identity`, `quat_ConvertToMatrix`, `Cross`, and `Mag` sections do match.
- Whole-TU `search.py` result: `recon/results/20261022T220847013904Z-codex-geombody-8acb051b9ba7.json`; `safe: true`, Server newly strict 2 / retained 2 / regressed 0, Client newly strict 0 / regressed 0. This proves the experiment is strict-safe under the search gate, not that the new helper bodies are strict or belong in this TU.

The earlier declaration-only hypothesis remains falsified by the prior measurement: the two prototypes cost 10, close Client setup, and break Server setup by 4 bytes. The shared body hypothesis has a different measured cost (+28 before setup), preserves Server, and does not close Client.

## Handoff

- Search-safe experiment: `candidates/codex-geombody/geomroutines_includes.cpp` (candidate identity `2995985b8bd87c049a7f440614bb5c3bd4d587059ba70d09efed244e2c45c849`).
- Source-qualified winner for `gr_SetupTransformation`: none. The identified helper bodies belong to the `impl_common.cpp` region; moving them into this TU would conflict with the pinned ownership evidence. The five generated initializer functions' owner/type is still unresolved.
- Promotion gate: not run by this worker. The target is not closed and no source-qualified candidate is ready for publication. Context handoff receipt: `recon/results/20261022T221406942856Z-worker-d588f0d6212a.json` (`source_current: true`).
- Useful next discriminator: inspect the CRT initializer table/global data and pinned link-order evidence to identify the 8-byte object's source owner; route helper-body reconstruction through the `impl_common.cpp` owner.

## Round 2: static property-type table

### Identification and image references

The five preceding functions are the VC5 initialization/atexit chain for a static CPropTypeTable instance and its eight-byte g_PropTypeOrder array. The names and body are SIBLING_SOURCE_GUIDED, from assets/external/gh_avp2_recon/src/shared/genericprop_setup.cpp (class, globals, constructor assignments, empty destructor); Blood II's original names are not present in the stripped image. The native byte permutation is exactly the PT_* mapping in recon/libs/appheaders/serverobj_de.h: [7]=0, [6]=1, [2]=2, [3]=3, [1]=4, [0]=5, [4]=6, [5]=7. The seed source says the table is not read by engine code, consistent with the complete reference scan.

The manifest maps recon/engine/DE/Shared/geomroutines_includes.cpp to the original-path hypothesis C:/proj/DE/Shared/geomroutines.cpp and includes it in both images (Client /O2 with DE_CLIENT_COMPILE; Server /O1). Its six direct includes are math.h, bdefs.h, common_de.h, physics_lt.h, impl_common.h, and quat_lt1.h; none declares this class or the PT_* constants. The candidate therefore keeps the class/global in this TU and adds no include.

The class instance is passed as this at Client VA 0x490388 (RVA 0x90388) and Server VA 0x1004ef58 (RVA 0x4ef58). Its eight-byte table is at +8: Client VA 0x490390 / RVA 0x90390; Server VA 0x1004ef60 / RVA 0x4ef60. Both data ranges are zero-filled in the image before startup.

| Role | Client RVA | Server RVA | Native references |
|---|---:|---:|---|
| _E4 initializer aggregator | 0x27220 | 0xe261 | CRT table entry; calls _E1, jumps _E3 |
| _E1 constructor wrapper | 0x27230 | 0xe26b | loads class instance, jumps to constructor |
| _E3 atexit wrapper | 0x27240 | 0xe275 | pushes _E2, calls atexit helper, returns |
| _E2 destructor wrapper | 0x27250 | 0xe281 | loads class instance, jumps to empty destructor |
| CPropTypeTable constructor | 0x27260 | 0xe28b | writes all eight table bytes |

The complete direct code references are the two class-instance loads in _E1/_E2 and the eight constructor stores into class+8..class+15; no other function references either datum. Client has no PE base-relocation directory; its startup pointer is at .data RVA 0x8505c with value 0x427220. Server relocation sites are 0xe26c and 0xe282 to the class object, 0xe28d, 0xe296, 0xe29d, 0xe2a4, 0xe2ab, 0xe2b2, 0xe2b9, 0xe2c0 to the array bytes, and .data RVA 0x4704c to _E4 (0x1000e261). The _E3 push relocation at 0xe276 targets _E2.

CRT initializer order corroborates placement in the same link-order region in both images. Client .data entries 0x8504c..0x85058 point to FullIntersectLine initializers, 0x8505c to _E4, then 0x85060/0x85064 to input initializers, followed by MoveObject and NetMgr. Server .data entries 0x4703c..0x47048 point to FullIntersectLine initializers, 0x4704c to _E4, then MoveObject, NetMgr, Packet, and server_interface. The class/table startup chain is present in both images, with no evidence for a client-only source guard. Server's /O1 constructor clears byte 7 before the stores; Client's /O2 constructor stores zero directly.

### Candidate, prediction, and measurements

The fresh candidate is candidates/codex-geombody/geomroutines_includes-round02.cpp (SHA-256 6c9f0a28f63e51e01c9e2ccac287816a0b9e12c0cd7426efcd1f43d203602f5f). It defines the class, array, static instance, constructor, and destructor before setup. The TU's six current includes do not define PT_*; the first trace compile failed on those identifiers. The candidate therefore uses the numeric equivalents above, with provenance comments, without adding a header or changing the include closure.

The C2 traces measured a +31 front-end ID displacement before setup in both images. ctxwindows.py --check gr_SetupTransformation:31 predicted Client comparison flips while the function was unproven, and flips in Server's strict copy. This is the expected cross-image conflict: Client's target closes, while Server's strict window does not tolerate the shared shift.

compiler_kb.py try gr_SetupTransformation --src ... --peers measured:
- Client: setup 2 -> 0 differing bytes; strict peers 0 -> 2; gains are CPropTypeTable constructor and gr_SetupTransformation; no losses.
- Server: setup 0 -> 6 differing bytes (x87 operand order / register allocation); strict peers remain 2 -> 2; constructor gained, setup lost.

I also tested the serverobj_de.h include variant to restore symbolic PT_* tokens. It adds 784 FE IDs in each capture; ctxwindows.py --check ...:784 predicts flips in both copies, so it was not used for compiler_kb try.

For the five generated functions, scripts.engverify.verify was run with explicit native RVAs and relocation checks. It reports EXACT_MATCH for _E4, _E1, _E3, _E2, and the constructor in both images; the empty destructor target is also EXACT_MATCH. Bindings resolve to the native class/table addresses, constructor, destructor, atexit helper, and adjacent initializer wrappers. Detailed rows: candidates/codex-geombody/strict-thunks-round02.json.

The full-TU search gate was not run: the candidate loses Server's already-strict setup function, so it fails the required no-loss condition. This is a strict gain for the five startup functions, but not a safe whole-TU winner. No promotion was run.
