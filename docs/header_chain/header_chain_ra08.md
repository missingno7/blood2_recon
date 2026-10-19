# hc-ra08: inline clone history in the packet/message family

**STATUS: partial; exact clone-history model delivered, no qualifying source package.** Base: `b5fb4c79`. Twelve source families were tested in 24 complete all-eight snapshots; two mixed-snapshot failures are retained separately. Ordinary reconstruction source and accepted state remain byte-for-byte canonical. Only `EXACT_MATCH` and `FUNCTION_MATCH_STRICT` count. Compiler-child interventions and masked byte distances are diagnostics, never reconstructed code or strict proof. No commit, push, or promotion was run.

## The deciding mechanism

The complete canonical and merged WriteByte traces now identify the caller and callee of every renumber group. Each unperturbed replay reproduces **every ordinary captured function payload**, not just the target. The compiler SHA-256 is checked before tracing. Original local IDs are independently observed as the compiler reads the captured IL; later groups are actual assignments to the inline copy's symbol record.

“Original ID” here means the candidate compiler input ID before cloning, not an ID recovered from shipping debug information. Compiler hook names and phase descriptions are OURS.

The call chain is the same in both inputs:

```
LMessageImpl::WriteByte
  CPacket::WriteByte
    CPacket::WriteType<DBYTE>
      CMoArray<DBYTE>::Append
        CMoArray<DBYTE>::Insert
          CMoArray<DBYTE>::_AllocateTArray
```

Integration runs from the innermost body outward. While preparing Insert, the allocator local is cloned into it. Insert is then cloned into Append, Append into WriteType, WriteType into the typed wrapper, and the typed wrapper into the outer message method. The original Insert iterator participates in four walks; the allocator local participates in five. Cache getters, setters, deletion and array-accessor expansions occur between these groups and consume their own generated IDs.

The IL reads also show fresh copies of the same original iterator/result IDs under successive outer callers. An earlier caller does not donate one persistent allocator-local clone to later callers. Its effect is the number of generated IDs consumed before the later caller prepares its own nested inline bodies.

At each walk the compiler traverses the callee symbol table by ascending `old_id & 1023`, retaining the observed linked-list traversal for ties. It assigns consecutive IDs from a TU-wide counter. The counter continues across outer functions; this does not imply that register allocation or the temporary-register rotor continues across functions. The final expression keys use the **current** IDs, with `F(id) = (id ^ (id >> 16)) & 65535`; equal-cost operands sort by descending keys.

### Canonical WriteByte

The IL continuation seed is 31922. The Insert iterator originates in `DWORD newSize, i;` with ID 31897. The allocator result originates in `T *tPtr = new T[nElements];` with ID 31920.

| Group | Integrated body → caller | Iterator old → new (bucket) | Allocator result old → new (bucket) |
|---:|---|---|---|
| 125 | allocator → Insert | — | 31920 → 32570 (176) |
| 132 | Insert → Append | 31897 → 32585 (153) | 32570 → 32602 (826) |
| 133 | Append → WriteType | 32585 → 32616 (841) | 32602 → 32633 (858) |
| 136 | WriteType → packet WriteByte | 32616 → 32657 (872) | 32633 → 32674 (889) |
| 137 | packet WriteByte → message WriteByte | 32657 → 32697 (913) | 32674 → 32714 (930) |

The final destination-store comparison has iterator ID 32697 and result ID 32714. Its descending order agrees with the native function. The ordinary all-eight baseline verifies this row as `EXACT_MATCH`, RVA `0x34380`, extent 336.

### Header-chain merged WriteByte

The imported prior-lane IL continuation seed is 32537. Original locals are iterator 32512 and allocator result 32535. This capture is a read-only input copied into this worktree before replay.

| Group | Integrated body → caller | Iterator old → new (bucket) | Allocator result old → new (bucket) |
|---:|---|---|---|
| 106 | allocator → Insert | — | 32535 → 33077 (791) |
| 113 | Insert → Append | 32512 → 33103 (768) | 33077 → 33092 (309) |
| 114 | Append → WriteType | 33103 → 33133 (335) | 33092 → 33122 (324) |
| 117 | WriteType → packet WriteByte | 33133 → 33168 (365) | 33122 → 33157 (354) |
| 118 | packet WriteByte → message WriteByte | 33168 → 33208 (400) | 33157 → 33197 (389) |

**The first reversal is group 113, not the last group.** It mixes the iterator's original front-end ID with the allocator result's already-generated clone ID. All subsequent walks preserve that reversed order in this capture. Prior event 2440 compares those final leaves; reversing just that comparison removes the one native differing byte. The prior normal verifier still classifies the ordinary merged row as non-strict.

The original local IDs and continuation seed each differ from canonical by +615. The allocator result's first generated copy differs by +507. Its position relative to the seed is 648 in canonical and 540 in merged, a difference of −108. The complete measured decomposition before that copy is:

| Generation history change, merged minus canonical | ID contribution |
|---|---:|
| Pre-root function-symbol allocation | +1 |
| ReadMessageFL's GetLMessage expansion instead of direct member access | +1 |
| WriteMessage moves after WriteByte | −109 |
| WriteRaw moves after WriteByte | −1 |
| Other earlier outer callers | 0 |
| Total generated offset, excluding the +615 input seed | −108 |

The direct function-symbol allocation hook confirms that GetLMessage is the sole additional pre-root function symbol: 106 allocations become 107, with no removed name. [Its exact records](../candidates/hc-ra08/pre-root-function-symbols.json) complete the +1 attribution. The isolated ordinary-source caller-order control independently removes exactly 109 generated IDs before WriteByte while leaving the seed and original array locals unchanged. These totals distinguish header declaration context, function-symbol materialization and earlier-caller expansion history; they do not identify a unique missing historical declaration.

Detailed inputs: [canonical chain](../candidates/hc-ra08/canonical-clones.txt), [merged chain](../candidates/hc-ra08/merged-clones.txt), [source-role summaries](../candidates/hc-ra08/clone-summary.json), [trace implementation](../candidates/hc-ra08/clone_trace.py). Full IL reads, allocations, caller/callee groups and body-equality checks are in `build/c2trace/cap/ra08-{canonical,merged}-C/clone-trace.json`.

## Input deltas must pass through the intermediate walks

The prior **final-ID** shifts 0…512 cannot reverse the equal-constant iterator/result relations in these captures; those IDs stay below the fold boundary. That is narrower than saying that a uniform change to the **input** IDs can never do so. [The conditional replay](../candidates/hc-ra08/clone_model.py) propagates input changes through every observed intermediate walk.

The completed model also records hash insertion. The insertion routine prepends a symbol to its bucket chain. For a newly colliding pair, the latest insertion therefore walks first. Generated entries inherit the insertion slot of their **modeled assignment rank**, not the rank they had in the original capture. This matters when one changed walk changes a later walk's tie order. The model reproduces all original assignments and resolves every sampled delta without a collision refusal.

For merged WriteByte, 816 deltas in −1024…+1024 produce the native destination relation. The complete ranges are −768…−414, −396…−373, −355…−342, −324…−310, +256…+610, +628…+651, +669…+682 and +700…+714. Some reversals start when the iterator's original ID crosses a bucket boundary; later walks can reverse the pair again. These are conditional numeric requirements, not evidence for filler or for a genuine declaration block of a particular cost.

Conversely, [a +615 input-only control on the canonical graph](../candidates/hc-ra08/canonical-input615-control.json) gives first-walk buckets 768/417 and final iterator/result IDs 33316/33305: the wrong merged-style order appears even with the canonical caller graph held fixed. Thus new inline nesting is not necessary to explain this single reversal. The moved earlier callers account for the exact measured IDs, while the larger input-context change is already sufficient to cross the decisive boundary. That source-context distinction is part of the cause, not an argument for a count probe.

[The completed family constraint replay](../candidates/hc-ra08/family-input-delta-relations.json) evaluates all 2,049 deltas for 15 active **Client** comparisons from lmessage, clmessagehelper and s_client, with zero refused deltas. There is no common solution in that finite sample. The smallest incompatible subset has three comparisons:

| Capture / event | Required captured key relation |
|---|---|
| lmessage byte WriteType COMDAT / 6613 | `F(34384) < F(34373)` |
| clmessagehelper formatted HSTRING / 1149 | `F(38054) < F(38046)` |
| s_client WriteEndUpdateInfo / 7677 | `(F(38603) XOR 0x122) < F(38667)` |

Each ID in the table is transformed through the complete intermediate-walk model before evaluating a delta. The model holds expression topology, per-function definition-free live ranges, allocation counts and expansion order fixed. This is not a global period claim or an impossibility proof for genuine shared source with nonuniform instantiation costs or changed inline topology.

The initial conservative pass refused 1,338 deltas. Its early two-comparison incompatibility inference was withdrawn; it is preserved as [an incomplete control](../candidates/hc-ra08/family-input-delta-relations-conservative.json), with an immutable corrective receipt. The completed three-comparison result replaces it.

[Natural input-map validation](../candidates/hc-ra08/input-model-validation.json) predicts all 1,491 assignments exactly for each of seven controls with unchanged expansion graph/local-table shape. It aligns original entries by callee and declaration-ID ordinal, checks every named role and repeated correspondence, and does not align generated clones by name. In-class allocator placement is a useful nonuniform example: seed −2, original iterator +3, original allocator result −28. The model predicts its unchanged final relative order. Changed graphs and the direct-return form's changed local-table cardinality are explicitly refused by this validation, rather than forced into an additive model.

The three source-array/address comparisons in WriteRaw-style copies contain the extra XOR term `0x122`, while the destination iterator/result comparison has equal constants. They are distinct constraints. A source form that fixes the destination order can still lose the source loads or indexed final store. Even the canonical byte and word message writers require opposite destination orders; a blanket reversal of all array locals is not a valid family repair.

| Client lmessage outer function | Canonical final iterator / result IDs | Merged final iterator / result IDs | Consequence |
|---|---|---|---|
| WriteByte | 32697 / 32714 | 33208 / 33197 | Merged destination order must reverse |
| WriteWord | 32872 / 32860 | 33379 / 33368 | Both observed orders already agree with native |
| WriteHString, final word append | 33652 / 33669 | 34270 / 34262 | Merged destination order must reverse |
| Byte WriteType COMDAT | 33757 / 33774 | 34384 / 34373 | Destination reversal is necessary but leaves three other byte differences |

## Evidence and source-form tests

Surviving LT1 Blood2 Misc, LT2/NOLF and Jupiter StdLith implementations put Append before Insert in the class and the external allocator definition after Insert. They preserve a named allocator local. [Header paths, hashes and relevant lines](../candidates/hc-ra08/sibling-header-evidence.json) distinguish the actual CMoArray sources from unrelated CDynArray headers shipped in Shogo game modules. Later headers are ancestry evidence, not replacements for the LT1 revision.

Shogo Mac [array Append calls Insert](../candidates/hc-ra08/mac-array-Append.txt). Its [packet byte writers](../candidates/hc-ra08/mac-packet-WriteByte.txt) call array Append, GetSize and operator[]; this supports the current accessor chain. The direct-array and Push alternatives remain explicitly labelled earlier-version/source-form hypotheses. The [debug WriteRaw body](../candidates/hc-ra08/debug-WriteRaw.txt) supports a used length local, zero-byte append, memcpy and cursor increments. It does not authenticate named template-definition order. Linux [array and constructor symbols](../candidates/hc-ra08/linux-array-packet.txt) give emitted member order; template weak-symbol emission is not silently equated with declaration order.

Every planned family has its hypothesis, prediction, falsifier, ancestry limit and exact source hashes in [forms/index.json](../candidates/hc-ra08/forms/index.json). Source edits use byte slices/replacements; surviving lines retain their EOL bytes. Headers remain at their ordinary relative include paths in every capture and build. There are no forwarding headers, stubs, new TU guards, fillers, probes, dead declarations or forced reconstructed objects.

### Canonical all-eight measurements

Every following experiment completed all eight images with return code zero. Entries are strict gains/losses against the clean canonical baseline. All row-level statuses, RVAs, extents and first native differences are in [the measurement index](../candidates/hc-ra08/all-eight-measurements.json) and each experiment's `native-diagnostics.json` and `protection-report.json`.

| Source family | Client gains / losses | Server gains / losses | Protected status/extent changes C / S | Verified vtable slot losses C / S |
|---|---:|---:|---:|---:|
| External allocator before Insert | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| Allocator body in class | 0 / 4 | 0 / 5 | 0 / 0 | 0 / 0 |
| Append body outside class, explicit inline | 3 / 6 | 0 / 4 | 1 / 2 | 0 / 0 |
| Insert declaration before Append | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| Packet constructor after methods | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| Existing typed wrappers before templates | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| Typed writer uses Push | 4 / 10 | 0 / 0 | 0 / 0 | 3 / 0 |
| Exchange iterator/parameter spelling | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| Writer GetArray instead of operator[]/Get | 2 / 6 | 0 / 0 | 0 / 0 | 1 / 0 |
| Allocator directly returns new-expression | 3 / 25 | 0 / 5 | 0 / 0 | 7 / 1 |
| Split allocator declaration/assignment | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| Move WriteMessage after typed writers | 0 / 1 | 0 / 0 | 0 / 0 | 1 / 0 |

The six renderer/driver images have zero strict gains/losses, protected changes and verified-vtable losses in every canonical experiment; their conflict sets are preserved. Source-identity metadata can still change: for example generated exception-label names in ima.dll change while their bindings verify to the same native targets. Such metadata differences and non-strict movement are retained in the diagnostics, not counted as code gains.

Selected first non-strict differences illustrate why apparently small header forms cannot be retained. Distances are masked diagnostics over emitted extents (plus a missing non-padding native tail where available); the normal verifier's status and binding checks remain authoritative.

| Canonical experiment / lost row | Native RVA | Emitted extent before → after | First difference | Differing bytes after |
|---|---:|---:|---:|---:|
| Caller-order control: Client WriteWord | 0x344d0 | 352 → 352 | 0x6a | 4 |
| In-class allocator: Server ConvertFromMatrix | 0xf670 | 312 → 318 | 0x3 | 259 |
| In-class allocator: Client queue builder | 0x4aa10 | 464 → 464 | 0x15 | 325 |
| External Append: Server Slerp | 0xf939 | 254 → 250 | 0xe | 63 |
| Push: Client S_Net byte WriteType copy | 0x1820 | 336 → 336 | 0x65 | 4 |
| GetArray: Client queue builder | 0x4aa10 | 464 → 464 | 0x15 | 325 |
| Direct new return: Server ftserv Insert | 0xb6dd | 162 → 162 | 0x36 | 1 |

The complete lost-row and non-strict-only ledgers are retained per experiment; this selected table does not replace them.

### TU diagnoses

[The family source-role ledger](../candidates/hc-ra08/family-clone-chains.json) records canonical/merged presence, emitted extent, original seed, final named IDs, every ancestry edge and first native differences for 14 targets. It resolves anonymous key leaves by their numeric clone ancestry, rather than by local-name matching.

| TU | Measured remaining cause |
|---|---|
| lmessage | Byte writer, final HSTRING append and byte COMDAT need a destination relation reversal in merged context; word writer's existing opposite order must survive. All ten adapted shared-header diagnostic forms leave merged WriteByte at one byte, first 0x6a. |
| clmessagehelper | Canonical final iterator/result IDs 36396/36413 become merged 38054/38046. Its formatted-HSTRING loss is the destination relation, not an extra allocation or a different runtime copy algorithm. |
| Packet | WriteRaw's existing explicit byte Insert specialization is in Packet.cpp, not the generic Dynarray body. Both states already have the native destination order; the three merged differences are source-array/address comparisons with the extra XOR key term. |
| s_client | EndUpdate/Nagled retain the native destination order but lose the source-array comparisons. Its byte COMDAT instead needs the destination reversal. Its standalone Insert iterator retains a front-end ID; an earlier back-end count cannot uniformly move those front-end operands. The word COMDAT is already non-strict in canonical (three bytes) and remains non-strict in merged (four). |
| ftserv | The Server standalone Insert iterator is front-end 35195 in canonical and 36007 in merged; allocator result is a separate generated clone. Its lost source-array comparisons require the actual front-end receiver/index/iterator context, not just a final allocator-local shift. |
| C_Util | Canonical byte Insert is emitted and strict; the merged object does not emit it. The merged SendUpdateUnGuaranteed becomes a 544-byte native body while canonical emits 992 bytes. A sort-key model cannot manufacture a missing COMDAT; caller inline topology and emission inventory must be recovered together. |

Huffman, arithmetic/rotation, point-test, queue-builder and other outside-TU losses from shared forms stay protected by the all-eight checks. Their exact native differences are reported; this study does not invent a detailed allocator diagnosis for untraced outside-family functions.

### Merged-state reproduction

The prior state is reproduced from read-only hc-pk2 ordinary source, with files left at their original relative include paths. Three source files introduced after that state must be absent from the private prior snapshot: `recon/engine/DE/win/de_memory.h`, `recon/engine/units/demomgr/clientmgr_lt1.h`, and `recon/engine/units/managers/cutil_clientmgr_lt1.h`. [The exact omissions](../candidates/hc-ra08/merged-prior-absent.json) are checked against the prior inventory and applied only to newly populated private scratch roots. No current worktree header is removed, replaced by a stub, or relocated.

The first two mixed-snapshot attempts left those newer files present; DemoMgr then picked up its newer private header and failed compilation. Their `merged-baseline` and `merged-allocator-first` directories are **partial invalid-baseline controls**, not completed all-eight results or source-family falsifiers. [The hold record](../candidates/hc-ra08/merged-hold.json) stops that incomplete series. The corrected `merged-clean-*` series uses the genuine prior file inventory and unchanged canonical verification scripts/manifests.

The corrected baseline compiles all eight images and reproduces every function payload in all six packet-family ordinary objects used by the traces: [normal/capture reproduction](../candidates/hc-ra08/merged-normal-capture-reproduction.json). Its complete normal strict facts against canonical are:

| Image | Canonical → merged strict rows | Merged gains / canonical losses | Protected changes | Verified slot losses |
|---|---:|---:|---:|---:|
| Server.dll | 1651 → 1647 | 9 / 13 | 8 | 1 |
| Client.exe | 2241 → 2244 | 28 / 25 | 2 | 7 |
| d3d.ren | 352 → 352 | 0 / 0 | 0 | 0 |
| soft.ren | 154 → 154 | 0 / 0 | 0 | 0 |
| d3d.ren@sdk24.2a | 247 → 247 | 0 / 0 | 0 | 0 |
| soft.ren@sdk24.2a | 139 → 139 | 0 / 0 | 0 | 0 |
| softsnd.dll | 182 → 182 | 0 / 0 | 0 | 0 |
| ima.dll | 90 → 90 | 0 / 0 | 0 | 0 |

All conflict sets are preserved in this baseline. These baseline gains do not excuse its canonical losses. Its complete accepted-claim failure list is in [the baseline protection report](../candidates/hc-ra08/merged-clean-baseline/protection-report.json).

Every adapted shared-header control also completed all eight images with return code zero. The following gains/losses are **against the corrected merged baseline**; the last column separately reports canonical Client/Server losses. Full before/after strict counts, row identities, protected changes, verified slots and conflicts remain in the measurement index.

| Adapted merged header family | Client gains / losses vs merged | Server gains / losses vs merged | Canonical losses C / S |
|---|---:|---:|---:|
| External allocator before Insert | 0 / 0 | 0 / 0 | 25 / 13 |
| Allocator body in class | 2 / 6 | 1 / 7 | 27 / 17 |
| Append body outside class | 5 / 10 | 0 / 6 | 29 / 16 |
| Insert declaration before Append | 0 / 0 | 0 / 0 | 25 / 13 |
| Packet constructor after methods | 1 / 0 | 0 / 1 | 24 / 14 |
| Typed writer uses Push | 8 / 8 | 0 / 0 | 26 / 13 |
| Exchange iterator/parameter spelling | 0 / 0 | 0 / 0 | 25 / 13 |
| Writer GetArray | 0 / 3 | 0 / 0 | 26 / 13 |
| Allocator directly returns new-expression | 3 / 23 | 0 / 5 | 43 / 18 |
| Split allocator declaration/assignment | 0 / 0 | 0 / 0 | 25 / 13 |

The six other images preserve their canonical strict facts, protected rows, verified slots and conflict sets in every completed snapshot. Across all source forms, no package meets the requested canonical-loss condition. No blanket neutral-order conclusion is inferred from the constructor control: it is neutral in canonical and trades one Client gain for one Server loss in merged context.

## Handoff and re-entry

**Winner: none.** [The package decision](../candidates/hc-ra08/no-package.json) records the completed snapshots and discarded controls; [the final handoff](../candidates/hc-ra08/handoff.json) is also recorded through context.py. No `pkgN` or `tus.txt` is presented as a winner, and no neutral experiment is applied to ordinary source. Search/publication gates were not run because no candidate passed the requested net-gain/zero-canonical-loss condition; promotion was also explicitly prohibited. No verification rule, manifest, provenance record, accepted counter, linker rule or shipping binary was edited.

[The full integrity audit](../candidates/hc-ra08/protected-input-audit.json) checks 41,950 original files with zero changes or missing files and no new ordinary sources. The separate [916-input audit](../candidates/hc-ra08/canonical-input-audit.json) covers reconstruction inputs without result/knowledge history. Accepted TSV hashes are unchanged. In particular, packet.h's mixed per-line endings (98 CRLF among 320 LF terminators) and game Dynarray.h's 615 CRLF terminators are preserved exactly. Source snapshots, normal objects, complete statuses, build logs and first native differences stay in this lane; the three historical Dynarray revisions remain separate.

The [KB candidate](../candidates/hc-ra08/KB-CANDIDATE.json) is a proposed extension to VC5-RA-08 with portable explanation and project/address details confined to evidence. Immutable insight records retain the initial collision limitation, its correction and the completed model; preceding raw primary traces are archived before the final function-symbol hook was added.

Re-enter from the first walk combining untouched callee locals and generated nested-callee locals. Recover genuine input identity maps, helper APIs or caller topology, and recapture rather than assuming a single seed delta. Preserve the native byte/word order differences, independent source-array XOR constraints, and C_Util's required emission inventory together. The current pure definition-order, spelling and allocation-statement families are closed as repairs for these inputs. Source ancestry alone does not identify the missing original context, and the finite model does not prove all genuine shared-header source impossible.

Workflow notes: this checkout uses `compiler_kb.py rule` rather than `show`. `context.py next` could not rank without `analysis/leverage.json`; targeted lmessage context, claim and resume succeeded. These tool availability issues and the discarded DemoMgr snapshot failures are not source-family falsifiers.
