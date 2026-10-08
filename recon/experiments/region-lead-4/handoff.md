# Region-lead-4 receipt and coordinator handoff

UTC 2026-10-07T23:24:29+00:00 to 2026-10-08T00:38:37.001496+00:00 (74.13 minutes). Lead/integrator on main; no commits.

| Image | Strict functions before -> after | Strict COFF bytes before -> after |
|---|---:|---:|
| Server.dll | 1426 -> 1461 | 154574 -> 157336 |
| Client.exe | 1799 -> 1827 | 257850 -> 262074 |
| d3d.ren | 189 -> 189 | 40032 -> 40032 |
| soft.ren | 132 -> 132 | 16176 -> 16176 |
| d3d.ren@sdk24.2a | 163 -> 163 | 36480 -> 36480 |
| soft.ren@sdk24.2a | 114 -> 114 | 14000 -> 14000 |
| softsnd.dll | 182 -> 182 | 21462 -> 21462 |
| ima.dll | 90 -> 90 | 7055 -> 7055 |

Regressions: 0 baseline failures; 0 accepted-ledger failures. Passed promotion gates protect all eight images, parent strict facts, NOT_LINKED/IGNORED, vtables, relocations/linker evidence, conflicts and exact stored-form reproducibility.

| Unit | Image | New native source bytes | Strict native bytes | Written unproven native bytes |
|---|---|---:|---:|---:|
| ModelV6 | Client.exe | 9016 | 547 | 8469 |
| ModelV6 | Server.dll | 5190 | 433 | 4757 |
| DPlayDriver2 | Client.exe | 9430 | 2203 | 7227 |
| DPlayDriver2 | Server.dll | 5934 | 1159 | 4775 |
| ClientStartupPair | Client.exe | 1260 | 0 | 1260 |

Native source bytes and emitted strict COFF bytes are different measures. Released header/template copies and previously written empty Update aliases get no new-source credit. External callback/notifier declarations get no body credit.

Three coherent source increments: complete v6Model stream/geometry/node/animation/cleanup/transform closure (native source-file split uncertain), full derived DirectPlay driver/provider/session/connection/lobby/TCP closure, and complete Windows startup pair next to existing helper bodies. Startup precision control uses genuine CRT API; both startup functions remain unproven.

First-pass region compiles and falsifiers:
- ModelV6: [{'variant': 'model-load', 'stage': 'whole-module/regression-checked', 'error': None, 'counts': {'Server.dll': {'newly_strict': 4, 'unchanged_strict': 11, 'improved_non_strict': 0, 'unchanged': 23, 'regressed': 0, 'reference_failures': 1, 'structural_mismatches': 4}, 'Client.exe': {'newly_strict': 4, 'unchanged_strict': 12, 'improved_non_strict': 0, 'unchanged': 19, 'regressed': 0, 'reference_failures': 0, 'structural_mismatches': 4}}, 'safe': False, 'residual_groups': 32}] Gate: PROMOTED recon/engine/DE/Shared/model_construct.cpp (recon/engine/DE/Shared/model_construct.cpp): strict in Server.dll, Client.exe; peers, NOT_LINKED/IGNORED facts, vtables, reproducibility and ledger protected. Final result: D:\Prog\blood2_recon\recon\results\20261007T235044103992Z-region-lead-4-bf7892a0e8e6.json
- DPlayDriver2: [{'variant': 'dplay-complete', 'stage': 'whole-module/regression-checked', 'error': None, 'counts': {'Server.dll': {'newly_strict': 13, 'unchanged_strict': 19, 'improved_non_strict': 0, 'unchanged': 62, 'regressed': 0, 'reference_failures': 17, 'structural_mismatches': 10}, 'Client.exe': {'newly_strict': 18, 'unchanged_strict': 19, 'improved_non_strict': 0, 'unchanged': 45, 'regressed': 0, 'reference_failures': 6, 'structural_mismatches': 13}}, 'safe': False, 'residual_groups': 57}] Gate: PROMOTED recon/engine/DE/NewNet/DPlayDriver2.cpp (recon/engine/DE/NewNet/DPlayDriver2.cpp): strict in Server.dll, Client.exe; peers, NOT_LINKED/IGNORED facts, vtables, reproducibility and ledger protected. Final result: D:\Prog\blood2_recon\recon\results\20261008T002234494439Z-region-lead-4-b1d06c80602d.json
- ClientStartupPair: [{'variant': 'startup-complete', 'stage': 'whole-module/regression-checked', 'error': None, 'counts': {'Client.exe': {'newly_strict': 0, 'unchanged_strict': 2, 'improved_non_strict': 0, 'unchanged': 2, 'regressed': 0, 'reference_failures': 0, 'structural_mismatches': 0}}, 'safe': True, 'residual_groups': 2}] Gate: PROMOTED recon/engine/units/engine_jupiter/client.cpp@client.obj (recon/engine/units/engine_jupiter/client.cpp@client.obj): strict in ; peers, NOT_LINKED/IGNORED facts, vtables, reproducibility and ledger protected. Final result: D:\Prog\blood2_recon\recon\results\20261008T002851219413Z-region-lead-4-82f89c922700.json

## Useful conclusions / honest dead ends

- Model first region float-array quaternion emission conflicts with protected Server geom copy; genuine Shogo DRotation/DMatrix overload resolves it.
- Two Model promotion refusals at unchanged promote.py212 stored-form reproducibility; PYTHONHASHSEED=0 alone did not solve. Identical reconstructed inputs and compiler binaries emit2928 vs2944 byte non-strict Intel2.4 /Qip SDK24 renderer DrawTranslucentWorldModelsList function. Exact trigger unresolved; apparent path-sensitive/nondeterministic codegen. Third unchanged gate passed. No renderer or tooling edits.
- DPlay initial source assumptions falsified:7.5f override vs native120f; engine dalloc/dfree vs globalnew/delete; bytearray vs native4-byte element stride; TCPIP vs GUID_NULL address setup. Parent corrected ordinary semantics/ABI before publication. First two searches unsafe; never promoted.
- DPlay fragments duplicated lifecycle/packet methods and SDK8.1 ANSI names differ from6.1; fixed integration with genuine6.1 declarations.
- Startup partial-TU include dependencies discovered in compiler feedback; source needed Windows-before-Helpers include order and standard manager includes. VC5 does not implement explicit unsigned__int64-to-double; equivalent unsignedDWORD conversion used. Native console calls restored. Native FPU precision represented via ordinary CRT API, no invented asm.

## Residues and source completeness

Model: large FP transform/get-node and stream/geometry/animation functions remain codegen residues. Typed genuine Shogo overload isolates the model rotation helper from the protected float-array geom helper. Corrected native AnimNode+10 scale/+1c translation, v6 face/vertex/keyframe sizes and triangle allocation count are recorded in model notes.

DPlay: remaining SetDesc/RefreshNames/record constructors, HostSession/JoinSession/name/receive/lobby methods show algorithm/type/ABI grouping in receipt.json. Native source semantics include unchecked allocation paths, exact cleanup order, common postOpen GetSessionDesc, measured GUID_NULL and operatornew/delete targets, and4-byte opaque snapshot-array elements. Historical private element typedef and class spellings remain uncertain. No last-byte work.

Startup: StartClient368B vs native360B (first difference0,273 unmasked bytes differ), RunClientApp912B vs900B (first difference54,457 unmasked bytes differ). Genuine CRT precision-control API differs from native inlineFPU sequence; compiler/TU frame scheduling remains unproven. Real MainWndProc declaration measured at3700 is a future source target. Ownership is same existing source/helper bucket with AVP2 ancestry; exact LT1 originalpath stillhypothesis.

The advertised MoveObject/CClientMgr/world/0x5c000 frontier largely contains ordinary bodies already written. This lane excludes them and returned the accidental world claim unchanged. See frontier-audit.md.

Changed ordinary source:
- `recon/engine/DE/Shared/model_construct.cpp` (PROMOTED)
- `recon/engine/DE/NewNet/DPlayDriver2.cpp` (PROMOTED)
- `recon/engine/units/engine_jupiter/client.cpp` (PROMOTED)

Manifest/provenance integration and gate-generated status/strict ledger/state rows accompany these files. New receipts/facts/hunks were created through unchanged scripts; no shared logs were appended. Detailed native mappings, first non-strict differences, residual groups, hashes, every-image before/after facts, gate references and compile counts are in receipt.json.

## Next steps

- Recover nativeMainWndProc3700 in the same supported Windows client context; confirm native-specific tilde/debug key cases beyond AVP2 seed before coding and retain real ClientGlob/SDK ABI.
- Establish missing LoadSprite58970/416B andWorldModelExtraInit58d70/234B ownership/ancestry before source recovery.
- Keep Model/DPlay/Startup residual groups parked; require new independent evidence before any last-byte followup.
- Coordinator review and commit accepted ordinary source/metadata/immutable receipts; investigate Intel SDK24 determinism separately without weakening proofs.

Gate attempts: 6 total, 3 passed (all-eight; startup neutral), 3 refused. Model first two refusals were isolated to unrelated Intel2.4 SDK24 renderer codegen divergence. Startup first neutral refusal had the same promote.py212 error, but its exact cause was not independently isolated; identical-source unchanged retry passed. No check was altered.

Read-only semantic audit of published unproven DPlay provider/session/Host/Join/name branches found no remaining substantive mismatch. This is semantic validation only, not a strict-byte claim.

Final returned handoff/ledger check completed at 2026-10-08T00:40:47.489339+00:00; total wall 76.31 minutes. CLI return receipt references are in return-references.json.
