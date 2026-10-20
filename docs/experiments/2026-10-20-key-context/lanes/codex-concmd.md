# Server.dll consolecommands cluster — investigation report

## Result

No Server source TU owns these two extents. Their code and link neighborhood indicate VC5 CRT global allocation/deallocation support, so I did not create a candidate TU. The `consolecommands.cpp` seed match is not source-ownership evidence.

## Oracle identification

`assets/b2.1/Server.dll` disassembles as:

- `0x2c940` (14 bytes): `8b 44 24 04 50 e8 f6 fe ff ff 83 c4 04 c3` — loads the pointer argument, calls `0x2c840` (`_free`), returns. This is consistent with `operator delete(void*)`.
- `0x2c9d0` (16 bytes): `8b 44 24 04 6a 01 50 e8 b4 fd ff ff 83 c4 08 c3` — passes size and flag `1` to `0x2c790` (`__nh_malloc`), returns. This is consistent with `operator new(unsigned)`.

The immediate callees are identified in `analysis/engine_functions.json` as `THIRD_PARTY_EXTERNAL` LIBCMT routines. The surrounding Server code region also contains LIBCMT `_malloc` (`0x2c770`), `__nh_malloc` (`0x2c790`), `__heap_alloc` (`0x2c7e0`), `_free` (`0x2c840`), `_strcmp` (`0x2c8b0`), `_strlen` (`0x2c950`), `_fabs` (`0x2c9e0`) and `__ftol` (`0x2cad0`). Both target functions sit inside this runtime-support region.

Capstone call-reference scan over inventory-bounded functions found 125 direct calls to `0x2c940` and 77 to `0x2c9d0`, across unrelated engine/server callers (including `CServerMgr::Init` and TCP driver routines). This broad use fits global runtime operators; it does not identify a console-command-specific body.

## Ownership and ancestry

- `recon/engine/manifest.json`: `consolecommands.cpp` is Client.exe-only. Server command-manager code belongs to `s_concommand.cpp` around `0x1d5e3–0x1dba9`, far from these RVAs. The closest Server source-mapped extents are in `rezfile.cpp` at `0x2c380`; the target functions are 0x5c0 and 0x650 bytes later, after the manifest’s source-owned code has given way to the CRT region.
- `analysis/engine_functions.json`: both targets have empty `names` and `UNKNOWN` state. `0x2c9d0` is raw-identical to the same 16-byte function in B2.0, SDK 24.2a, Shogo demo, B1.0, d3d.ren and soft.ren. `0x2c940` has ambiguous cross-version matches; its low-confidence Client.exe structural guess is explicitly downgraded for breaking link order.
- `analysis/atlas.json`: both rows remain `CURRENTLY_UNRESOLVED` with `tu: null`. The proposed Shogo names are low-confidence callee-position guesses (`CRezMgr::CRezItmChunkList::GetFirst` at `0x2c940`; `CPacket::GetData` at `0x2c9d0`), and the latter has a conflicting sibling mapping. `analysis/sibling_names.json` has no matching target/name record. `debug_sibling.py` reports no mapped debug sibling for either RVA.
- `analysis/leverage.json`: AVP2 seed pairs the extents by name with `??3@YAXPAX@Z` and `??2@YAPAXI@Z` in `src/client/consolecommands.cpp`; both are `NEAR_LOCAL_DELTA` with a callee mismatch (the new entry also flags codegen). In that seed file, the overloads call `dfree` and `dalloc`; the Blood II Server bytes call CRT `_free` and `__nh_malloc`. The seed is a useful name hypothesis, but it does not establish Server TU ownership or matching source ancestry.

Ownership decision: do not assign either target to `consolecommands.cpp` or `s_concommand.cpp`. The evidence supports CRT-linked global operators, not two unwritten first-party console-command functions.

## Candidate and verification

- Candidate/winner TU: none; no eligible first-party TU was established.
- `compiler_kb.py try`: not run because the source/TU ownership prerequisite failed.
- `search.py`: not run; there is no candidate gain to confirm. Immutable receipt path: none.
- Strict facts: no candidate build or source/state edit, so no before/after build comparison or strict gain/loss was produced; accepted strict rows remain untouched by this lane. First non-strict differences and TU compile diagnoses: not applicable.
- Promotion gate: not run; there is no winner to gate.
