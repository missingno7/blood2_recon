# Header-chain recovery R1 — packet/message helpers

**STATUS: partial. Three of eight lost canonical rows recovered; five remain.**

OURS: analysis, experiment names, and uncertain source interpretations. Only EXACT_MATCH and FUNCTION_MATCH_STRICT count. Source starts at `3518dacd` (hc-comb merged with canonical `da58e338`). The requested comparator is the retained `D:/Prog/blood2_recon_wt_comb/candidates/hc-comb/canonical/` status, identified by the combined ledger as canonical `f08ac162`; it is copied read-only into this lane. The two additional d3d.ren rows from the merged canonical state are already present at R1 start.

Winner: direct LT1 WriteType in the two CLMessageHelper::WriteObject branches, plus the actual stringmgr.h dependency in SLMessageHelper replacing duplicated str_* declarations. Typed readers and formatted writers remain. The full genuine packet interface stays visible; no guards or declaration filler were introduced. The separate neutral header proposal corrects GetReadPos to return the byte pointer shown by the Mac implementation. B source spelling remains uncertain.

## All eight images

Every build uses explicit `--root D:/Prog/blood2_recon_wt_r1`; suites run sequentially. No accepted state, manifest, provenance, verifier, oracle or compiler file was edited. Whole-image strict verification, bindings, extents, relocation/data/IAT checks and vtables remain unchanged.

| image | canonical rows / RVAs / bytes | start rows / RVAs / bytes | winner rows / RVAs / bytes | winner vs start +rows/-rows | winner vs canonical +rows/-rows |
|---|---|---|---|---|---|
| Server.dll | 1650 / 1485 / 176554 | 1632 / 1467 / 171735 | 1632 / 1467 / 171735 | +0/-0 | +10/-28 |
| Client.exe | 2239 / 2089 / 333034 | 2215 / 2069 / 317898 | 2218 / 2071 / 319018 | +3/-0 | +21/-42 |
| d3d.ren | 350 / 281 / 169712 | 352 / 282 / 179168 | 352 / 282 / 179168 | +0/-0 | +2/-0 |
| soft.ren | 154 / 148 / 29504 | 154 / 148 / 29504 | 154 / 148 / 29504 | +0/-0 | +0/-0 |
| d3d.ren@sdk24.2a | 247 / 229 / 74192 | 247 / 229 / 74192 | 247 / 229 / 74192 | +0/-0 | +0/-0 |
| soft.ren@sdk24.2a | 139 / 135 / 25952 | 139 / 135 / 25952 | 139 / 135 / 25952 | +0/-0 | +0/-0 |
| softsnd.dll | 182 / 176 / 21254 | 182 / 176 / 21254 | 182 / 176 / 21254 | +0/-0 | +0/-0 |
| ima.dll | 90 / 80 / 6895 | 90 / 80 / 6895 | 90 / 80 / 6895 | +0/-0 | +0/-0 |

Winner versus start: **+3 strict rows, +2 distinct Client RVAs, +1120 distinct native bytes; zero strict-row, extent, NOT_LINKED/IGNORED, verified-vtable or conflict regressions.** The SLMessageHelper vtable at Client RVA `0x80098` is fully verified again. The other six images reproduce start under the existing generated-symbol identity.

The unchanged protection comparator still reports **70 canonical strict-row failures and 13 formerly verified vtable failures globally**; five row failures belong to this lane. The outside-lane failures are inherited. No loss is waived because another COMDAT copy stays strict. Promotion was explicitly prohibited and was not run; this combined tree remains ineligible.

Full evidence: `candidates/hc-r1/delivery/{all-status,status,distances}.json`, all suite logs, `impact-start.json`, `impact-canonical.json`, and both `protection-*.json`. `per-row.json` records every owned row, including missing, unproven, ignored and not-linked rows. `first-nonstrict-differences.json` includes every owned remaining unmasked first difference. `row-distance-evidence.json` supplies diagnostic canonical locators for emitted UNPROVEN helpers whose generated status has no RVA; this does not strengthen their strict class.

## Every lost canonical row

| Client object / function | RVA / canonical size | canonical → start → winner | unmasked differing bytes start → winner / first winner difference |
|---|---|---|---|
| `Packet.obj` / `?WriteRaw@CPacket@@QAEXPAXG@Z` | `0x42ab0` / 352 | EXACT_MATCH → UNPROVEN → UNPROVEN | 3 → 3 / `0x93` |
| `clmessagehelper.obj` / `?WriteHStringArgList@CLMessageHelper@@UAEKPAVLMessageImpl@@HPAPAD@Z` | `0x11f70` / 592 | EXACT_MATCH → UNPROVEN → UNPROVEN | 1 → 1 / `0x175` |
| `clmessagehelper.obj` / `?WriteObject@CLMessageHelper@@UAEKPAVLMessageImpl@@PAVDObject@@@Z` | `0x11d60` / 528 | EXACT_MATCH → UNPROVEN → EXACT_MATCH | 1 → 0 / `None` |
| `lmessage.obj` / `?WriteByte@LMessageImpl@@UAEKE@Z` | `0x34380` / 336 | EXACT_MATCH → UNPROVEN → UNPROVEN | 1 → 1 / `0x6a` |
| `lmessage.obj` / `?WriteHString@LMessageImpl@@UAEKPAUHSTRING_t@@@Z` | `0x35140` / 576 | EXACT_MATCH → UNPROVEN → UNPROVEN | 1 → 1 / `0x157` |
| `lmessage.obj` / `?WriteType@CPacket@@QAEXE@Z` | `0x1820` / 336 | EXACT_MATCH → UNPROVEN → UNPROVEN | 4 → 4 / `0x65` |
| `slmessagehelper.obj` / `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | `0x102c0` / 192 | EXACT_MATCH → UNPROVEN → EXACT_MATCH | 3 → 0 / `None` |
| `slmessagehelper.obj` / `?WriteHStringArgList@SLMessageHelper@@UAEKPAVLMessageImpl@@HPAPAD@Z` | `0x5d220` / 592 | EXACT_MATCH → UNPROVEN → EXACT_MATCH | 1 → 0 / `None` |

All Server.dll peers retain every starting strict row. This lane had no Server strict losses against the requested canonical comparator. All eight listed rows retain their native extents.

## Exact remaining native relations

`F(id) = (id XOR (id >> 16)) & 0xffff`. Relations preserve high key-cost bits and refer to the captured expression topology. FE/BE are front-end/backend symbol domains. Numeric intervals are diagnostics over 0..512, never a source-padding prescription.

**Packet.obj / `?WriteRaw@CPacket@@QAEXPAXG@Z`**

event1309 A<B; A=0x122 XOR 32806/BE/<anonymous>; B=0x0 XOR 32789/BE/<anonymous>; both K=218,219,220,221,222,223,224,225,226,227,228,229,...; front_end K=none; back_end K=218,219,220,221,222,223,224,225,226,227,228,229,...; event1325 A<B; A=0x122 XOR 32806/BE/<anonymous>; B=0x0 XOR 32745/BE/<anonymous>; both K=218,219,220,221,222,223,224,225,226,227,228,229,...; front_end K=none; back_end K=218,219,220,221,222,223,224,225,226,227,228,229,...

**clmessagehelper.obj / `?WriteHStringArgList@CLMessageHelper@@UAEKPAVLMessageImpl@@HPAPAD@Z`**

Fresh final capture r1-final-cl, event1151: F(38054:BE:anonymous) < F(38046:BE:tPtr), both constants 0/high 0x10000. No uniform FE, BE or both shift in 0..512 satisfies it. Coherent recipe intervention changes only this function and removes its whole 1-byte residue at size592. This diagnostic object is not build input or accepted proof.

**lmessage.obj / `?WriteByte@LMessageImpl@@UAEKE@Z`**

event2442 A<B; A=0x0 XOR 33208/BE/<anonymous>; B=0x0 XOR 33197/BE/_tPtr; both K=none; front_end K=none; back_end K=none

**lmessage.obj / `?WriteHString@LMessageImpl@@UAEKPAUHSTRING_t@@@Z`**

event6035 A<B; A=0x0 XOR 34270/BE/<anonymous>; B=0x0 XOR 34262/BE/_tPtr; both K=none; front_end K=none; back_end K=none

**lmessage.obj / `?WriteType@CPacket@@QAEXE@Z`**

event6615 A<B; A=0x0 XOR 34384/BE/<anonymous>; B=0x0 XOR 34373/BE/_tPtr; both K=none; front_end K=none; back_end K=none; event6640 A<B; A=0x122 XOR 34399/BE/<anonymous>; B=0x0 XOR 34384/BE/<anonymous>; both K=161,162,163,164,165,166,167,168,169,170,171,172,...; front_end K=none; back_end K=161,162,163,164,165,166,167,168,169,170,171,172,...; event6656 A<B; A=0x122 XOR 34399/BE/<anonymous>; B=0x0 XOR 34368/BE/<anonymous>; both K=161,162,163,164,165,166,167,168,169,170,171,172,...; front_end K=none; back_end K=161,162,163,164,165,166,167,168,169,170,171,172,...

Complete original constraints, admissible sampled shifts, deciding recipe inputs and source paths are retained in `candidates/hc-r1/requirements.json` and the unchanged `docs/header_chain_comb_data.json`. The fresh final CL discriminator and replay proof are in `final-cl-requirement.json` / `build/c2trace/cap/r1-final-cl/`.

## Recovered causes and TU diagnoses

- CLMessageHelper: removing the extra WriteWord level only in WriteObject restores its full 528-byte body. The existing strict SL WriteObject supplies the same direct-template idiom; Mac uses wrappers, so the original B call spelling is still a hypothesis. The full-TU direct control and minimized two-call patch give the same strict gain. Formatted-write clones remain reversed.
- SLMessageHelper: the full string-manager interface replaces duplicate local declarations. Paired early/late controls prove include position is unnecessary when writer forms are held equal; the first late control was confounded by converting WriteObject. FE seed rises 35848 → 35883 (+35 genuine interface symbols). Insert inputs become anonymous35847, index35841, this35843; native requires the first two F values below `0x122 XOR F(35843)`, and both relations hold. Formatted-write clones become anonymous36288 < tPtr36305, satisfying the relative order that a uniform shift of the final old clones could not repair. Both rows and the full SL vtable are restored by ordinary source builds.
- Packet: WriteRaw still needs two allocator/copy key relations. Direct Append, generic template use, include order and existing specialization placement do not recover it; moving the specialization earlier also loses Append. The released list-helper call fails packet_Term under /O1, and the debug body independently shows the manual deletion loop.
- LMessageImpl: writer/reader wrapper forms, pointer-based GetReadPos, auto-reset accessor forms and direct-interface order do not preserve all strict peers while repairing the three lost write rows. The complete Mac MaybeResetRead form gains readers but loses others and WriteDWord. Definition-order sweeps were not resumed: current B/M/L ordering is retained.

Fresh SL capture/clone replay: `r1-start-sl`, `r1-winner-sl`, `candidates/hc-r1/r1-winner-sl-clones.json`. Unperturbed replay reproduces function bytes. The start and canonical CL clone traces also reproduce their objects; the observed nested 1024-bucket renumbering reverses the allocator/index order, rather than changing the algorithm.

## Tested source families and falsifiers

Every bounded experiment records its hypothesis, prediction and falsifier in `candidates/hc-r1/*-meta.json`; results and complete source candidates sit beside them. The common rejection criterion is no target improvement or any protected strict peer loss in either image. The initial standalone SL typed-writer control was recorded in tool output; the combined controls below retain its source and effect. No declaration/count sweep was run.

| candidate | target unmasked bytes by image | strict peer +gain/-loss by image |
|---|---|---|
| `cl-bdefs-first` | Client.exe 1 | Client.exe +0/-0 |
| `cl-direct-template` | Client.exe 1 | Client.exe +1/-0 |
| `cl-implicit-word` | Client.exe 1 | Client.exe +0/-0 |
| `cl-interface-first` | Client.exe 1 | Client.exe +0/-0 |
| `cl-packet-first` | Client.exe 1 | Client.exe +0/-0 |
| `cl-server-form` | Client.exe 1 | Client.exe +0/-0 |
| `cl-shell-interface` | Client.exe 1 | Client.exe +0/-0 |
| `cl-stringmgr-first` | Client.exe 1 | Client.exe +0/-0 |
| `cl-write-template` | Client.exe 1 | Client.exe +0/-0 |
| `lm-accessors` | Server.dll 0; Client.exe 1 | Server.dll +0/-0; Client.exe +0/-1 |
| `lm-bdefs-first` | Server.dll 0; Client.exe 1 | Server.dll +0/-0; Client.exe +0/-0 |
| `lm-direct-template` | Server.dll 0; Client.exe 4 | Server.dll +0/-0; Client.exe +0/-4 |
| `lm-getdata` | Server.dll 0; Client.exe 1 | Server.dll +0/-0; Client.exe +0/-0 |
| `lm-helper-accessors` | Server.dll 0; Client.exe 1 | Server.dll +0/-0; Client.exe +0/-1 |
| `lm-helper-flags` | Server.dll 0; Client.exe 1 | Server.dll +0/-0; Client.exe +0/-0 |
| `lm-implicit-word` | Server.dll 0; Client.exe 1 | Server.dll +0/-0; Client.exe +0/-0 |
| `lm-interface-first` | Server.dll 0; Client.exe 1 | Server.dll +0/-0; Client.exe +0/-0 |
| `lm-mac-all` | Server.dll 0; Client.exe 4 | Server.dll +1/-1; Client.exe +5/-4 |
| `lm-maybereset` | Server.dll 0; Client.exe 1 | Server.dll +1/-1; Client.exe +3/-3 |
| `lm-message-loop` | Server.dll 0; Client.exe 1 | Server.dll +0/-1; Client.exe +0/-0 |
| `lm-packet-first` | Server.dll 0; Client.exe 1 | Server.dll +0/-0; Client.exe +0/-0 |
| `lm-readpos` | Server.dll 0; Client.exe 1 | Server.dll +0/-0; Client.exe +0/-1 |
| `lm-resetread-getdata` | Server.dll 0; Client.exe 1 | Server.dll +0/-0; Client.exe +0/-0 |
| `lm-stringmgr-first` | Server.dll 0; Client.exe 1 | Server.dll +0/-0; Client.exe +0/-0 |
| `lm-write-template` | Server.dll 0; Client.exe 4 | Server.dll +0/-0; Client.exe +0/-2 |
| `packet-append` | Server.dll 0; Client.exe 4 | Server.dll +0/-0; Client.exe +0/-0 |
| `packet-generic-append` | Server.dll 0; Client.exe 4 | Server.dll +0/-0; Client.exe +0/-0 |
| `packet-generic` | Server.dll 0; Client.exe 4 | Server.dll +0/-0; Client.exe +0/-0 |
| `packet-specialization-first` | Server.dll 0; Client.exe 3 | Server.dll +0/-0; Client.exe +0/-1 |
| `packet-string-first` | Server.dll 0; Client.exe 3 | Server.dll +0/-0; Client.exe +0/-0 |
| `packet-term-helper` | Server.dll 0; Client.exe 4 | Server.dll +0/-1; Client.exe +0/-0 |
| `sl-bdefs-first` | Server.dll 0; Client.exe 1 | Server.dll +0/-0; Client.exe +0/-0 |
| `sl-direct-template` | Server.dll 0; Client.exe 1 | Server.dll +0/-0; Client.exe +0/-0 |
| `sl-implicit-word` | Server.dll 0; Client.exe 1 | Server.dll +0/-0; Client.exe +0/-0 |
| `sl-packet-first` | Server.dll 0; Client.exe 1 | Server.dll +0/-0; Client.exe +0/-0 |
| `sl-serialize-member` | Server.dll 0; Client.exe 1 | Server.dll +0/-0; Client.exe +0/-0 |
| `sl-serialize-member-typed` | Server.dll 0; Client.exe 1 | Server.dll +0/-0; Client.exe +0/-0 |
| `sl-stringmgr-first` | Server.dll 0; Client.exe 0 | Server.dll +0/-0; Client.exe +2/-0 |
| `sl-stringmgr-paired-late` | Server.dll 0; Client.exe 0 | Server.dll +0/-0; Client.exe +0/-0 |
| `sl-stringmgr` | Server.dll 0; Client.exe 1 | Server.dll +0/-0; Client.exe +0/-0 |
| `sl-write-template` | Server.dll 0; Client.exe 1 | Server.dll +0/-0; Client.exe +0/-0 |

Named-helper renaming is separately visible as a protected symbol-identity change in the auto-reset controls; no renamed-helper claim was retained.

## Shared-header proposals

| proposal / all-eight snapshot | result and disposition |
|---|---|
| `packet-readpos` | Retained separately: `DBYTE* GetReadPos() { return &m_Data[m_ReadWritePos]; }`. Mac code at0x3fd3c indexes byte array+0x50 using position+0x38 and returns that address. No current consumer calls it; all-eight status is neutral. Converting ReadHString to use it loses a Client strict reader, so that caller edit is rejected. |
| `packet-vector`, `packet-vector-ctor` | Mac constructor at0x32a8c constructs a vector at message+0x20, consistent with A and B metadata views. Both proposals gain the CPacket constructor but lose protected `_InitArray` rows in Packet and SoundMgr. Rejected and reverted. |
| `list-inline` | Adding inline to the released deletion helper is neutral alone; using that helper in packet_Term loses its Server match. Debug confirms an explicit loop. Rejected and reverted. |
| `packet-accessors-after` | Template-before-accessor declaration layout is neutral across all eight images. No recovery; reverted. |
| `shell-interface` | Reconstructed four-function B-verified shell interface (filename/order OURS), replacing CL ad hoc forward declarations. No object-level gain; all-eight measurement retained separately. Not selected. |

All shared proposals have full eight-image measurements; none altered verification rules. Rejected header text remains in this lane, including `packet-*.h`, `MultiLinkList-inline.h` and `shellbind_lt1.h`. The coordinator must reconcile the retained header proposal and provenance before integration.

## Reproduction, limitations and handoff

`context.py next` failed because this worktree lacks analysis/leverage.json. The first HOT query hit an existing SQLite lock; the later lmessage HOT query succeeded and confirmed source ownership and prior source-family limits. Assigned scope and fresh full builds were used without repairing the index, changing prior receipts or weakening any rule.

The first cl-direct renderer pass hit an Intel compiler illegal READ in unchanged soft_sky.cpp. Its failed log is retained. A complete sequential renderer retry succeeded, drivers completed, and subsequent complete all-eight builds succeeded. No failed/partial suite was treated as a complete measurement.

Run `python scripts/header_chain_r1.py build NEW_LABEL --all-eight`, then `python scripts/header_chain_r1.py impact start NEW_LABEL` and `python scripts/header_chain_r1.py impact canonical NEW_LABEL`. The all-eight winner snapshot is `delivery`; source is byte-checked against its source snapshot after proposal rollback. The earlier `winner` source differs only in preserved original line endings; `line-ending-preservation.json` records that normalized text is identical and the delivery build verifies the exact delivered bytes. `python scripts/header_chain_r1_final_relation.py --force` reproduces the final CL diagnostic only; its generated object must never enter a reconstructed build.

Deliverables against `3518dacd`: `candidates/hc-r1/rec.patch` (two exclusive TUs only), `candidates/hc-r1/header.patch` (neutral packet accessor proposal), this report and `candidates/hc-r1/summary.json`. No promotion, commit, push, checkout or history operation was performed. Five lane losses remain; no unproved source family is presented as a repair.

Immutable insight/handoff evidence recorded through `context.py record`: `recon/results/20261018T181058162727Z-worker-9404d332281c.json`.
