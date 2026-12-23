# Correcting a reconstruction claim

Use `promote.py --correction` when a specific earlier interpretation conflicts with the original image. It is a restricted form of manifest delta. Search, ordinary promotion and direct full builds cannot consume a correction as an exception. Only the integrator publishes. A proposal, compiler precedent, locator or receipt never creates a strict row.

## Replay the SDK sky check

Run at the worktree root on the proposal's parent manifests, sources and accepted state, with the historical toolchains installed. Current manifests are in `recon/manifests/` and correction records in `recon/corrections/<suite>/`. The saved `.patch` is the supplied JSON patch, retained byte-for-byte including its line endings. On a worktree set `BLOOD2_ORACLE_ROOT` to the checkout containing read-only inputs.

```powershell
$env:BLOOD2_ORACLE_ROOT = 'C:\path\to\main-checkout'
python -B scripts/agent/promote.py --suite renderer --tu src/renderer/d3d/d3d_sky_objects.cpp --patch --correction recon/experiments/corrections/sdk-d3d-sky.json --verify-only recon/experiments/corrections/sdk-d3d-sky.patch
python -B scripts/agent/receipts.py --read recon/results/20261212T180244469371Z-worker-549d565141cd.json
python -B scripts/agent/test_correction.py
```

The check produces an immutable receipt and a review card. It leaves the canonical source, manifest, state and published corrections alone. The receipt's `publish` and `correction.record` paths describe the proposed transaction. To publish an independently reviewed candidate, the integrator runs the gate once without `--verify-only`. Use `--allow-neutral` when there is no target gain, including a pure retraction or rename. Supply the unchanged complete TU as winner for a metadata-only change. Multi-TU edits use the ordinary hash-checked patch and comma-separated TU scope. No combination with `--rva`, `--pin-rev`, other delta ops, resource or library closure gates.

## Inventory-only library attribution

For native inventory spans outside the strict ledger, run from the worktree root with the usual oracle inputs available.

```powershell
python -B scripts/agent/promote.py --correction PATH.json --allow-neutral --verify-only
```

Use a version 1 record with `suite`, the exact current `base` from `agentlib.manifest_identity()`, and a nonempty `ops` array. The command takes the record as its sole input. Every op has `op: "classify"`, `module`, `reason`, and `classification` with canonical hex `rva`, byte `size`, current `old` state, and `new` set to `FIRST_PARTY_LIBRARY` or `THIRD_PARTY_EXTERNAL`. Each op also has `evidence` with `archive`, the exact archive `member` name, a one-based COFF `section`, the original `section_rva`, and `image_sha256`. `section_rva` is the start of the full contribution, including any bytes before the proposed span.

The gate loads archives using repository ownership and SHA-256 pins. Third-party archives are VC5 SP3 `LIBCMT.LIB`, Intel C++ 3.0 `libmmt.lib` and DirectX 5 SDK `DINPUT.LIB` under `C:/tools` (or `B2_TOOLS`). Released `BareList.lib` and `StdLith.lib` have first-party pins. The gate compares all literal bytes of the complete COFF section with the original image, checks PE HIGHLOW sites against COFF fixups, and requires literal member bytes in the proposed row. For relocations-stripped images with an empty relocation directory, DINPUT zero-addend DIR32 fixups can be checked against the DX5 SDK GUID literals or the exact local symbol address. In such an image every DIR32 operand of a `LIBCMT.LIB` section is resolved: an import by its name in the import table, other symbols by comparing the complete defining section (unique in the archive) with the image at the resolved address, uninitialised storage by zero bytes in a data section. The coverage change grants zero strict credit.

An inventory row can include linker alignment after its member bytes. Add an `evidence.next` witness with `archive`, `member`, `section`, `section_rva` and the following member's accepted library `state`. The gate verifies both complete contributions in the same image and checks the entire intervening gap for the documented `CC` code-section fill. The following member must start at the next boundary for its COFF section alignment. The gap must be free of PE fixups and strict extents, and the row must end within the gap. The receipt gives the member bytes and padding separate spans. The manifest override retains the inventory row's full size.

The gate refuses overlap with strict rows and stages only module classification overrides. It checks canonical input identities and journals the changed manifests with the evidence record. The inventory path runs without a source build because the overrides affect coverage alone. Verify-only writes the usual check receipt and review card. The integrator publishes with the same command after removing `--verify-only`.

## Record format

[The complete example](../recon/experiments/corrections/sdk-d3d-sky.json) is machine checked. Select the suite with `agentlib.configure` before using its helpers. The version 1 header contains `suite`, `base` from `agentlib.manifest_identity()`, `candidate_sha256` over the submitted bytes and a nonempty `ops` list. A complete replacement TU may also pin `source_sha256` over the original file. Each op has these fields.

| Field | Meaning |
|---|---|
| `op`, `module`, `reason` | `correct`, exact image, and a reviewable explanation of the contradiction and proposed interpretation |
| `old`, `new` | Each has exact `tu` (including any object suffix), `object`, emitted `symbol`, `fact` and `row`. Use existing TUs. No chains, generated regex identities or destination collisions. A rename also runs the source definition check. |
| `fact` | Inside each side, null or one of `["functions", key, "0x..."]`, `["not_linked", key, null]`, `["ignore", key, null]`. Renderer keys can be unambiguous plain names. |
| `row` | Inside each side, `[status, rva-or-null, size]` from the actual emitted result, or null for a missing row. Use a lowercase hex string for an RVA. The expected locator on an unproven row belongs in `fact`. |
| `accepted` | Separately pin the old strict TSV claim in the same triple format, or null. A stale claim can differ from the fresh `old.row`. |
| `evidence` | `native`, `idiom`, `cases`, `caller` as below |
| `classification` | Optional native inventory correction `{rva, size, old, new}` at the evidenced start. At least one state must be `FIRST_PARTY_LIBRARY` or `THIRD_PARTY_EXTERNAL`. Other supported states are `SYMBOLS_ONLY` and `UNKNOWN`. |

For a draft, use `correction.Native(suites.input_path(cfg['image'])).span(start, size, entries)` with integer addresses. Include the old accepted and old located/expected RVAs in `entries`. The start and exclusive end are included automatically. The record pins the original image digest, full range digest, edge bytes, all HIGHLOW sites in the range, incoming E8/E9 candidates, relocated pointers and named or ordinal exports. The gate reconstructs the observation from the configured original. A raw transfer scan alone does not establish an instruction boundary or a caller's identity.

* For `coff-section`, `correction.controls(accepted, module, old_symbol, start, end)` returns the complete same-image set of accepted copies and rows with coincident or adjoining boundaries. This set describes the old ledger, including a disputed claim if present. It cannot certify the proposed extent. `accepted` is `ledgercheck.rows(ledgercheck.expand(ledgercheck.load()))`.
* For `icl-stack-register`, `correction.icl_cases(baseline, accepted, manifest)` enumerates accepted renderer sections with the ICL stack adapter and dotted local entry. Columns are image, object, first symbol, section RVA, complete length, register offset, first storage class, manifest key or null for a unique hit, and qualified register binding or null. A same-image control with matching offset and storage class must exist outside the correction. The gate rebuilds the census from the clean baseline.
* `caller` is `[object, exact_symbol, operand_rva]` or null. A changed physical start or extent requires a surviving strict caller. Use the first byte of the operand, one byte after an E8 or E9 opcode. The actual COFF symbol, linkage, zero addend, relocation, original target, verifier check and binding must agree before and after. The ICL witness names the local register entry. It also requires an independently retained predecessor ending exactly at the stub.

## Reusing a pending proposal

Run the same promotion command on the current checkout. Only `--correction` can restage a proposal whose manifest base has changed. Ordinary manifest deltas still require their exact original parent. The gate preserves the submitted file and replaces only the base in its in-memory copy. It compares all old facts against the current manifest, then checks the exact accepted triples, clean baseline observations, comparison sets, native spans, caller bindings and full candidate results again. A new accepted comparison case is a real dependency change. A changed input during the run still refuses.

* An unchanged complete TU uses the existing candidate digest to pin both sides. A full-file edit on a changed parent must also pin the file being replaced. See [SDK flat polygon](../recon/experiments/corrections/flat-matvmul.json). This prevents an older file from silently overwriting a newer edit. A patch already has a `base_sha256` per edited file and uses no header-level source digest.
* In the receipt and journaled record, `manifest_delta.sha256` always identifies the submitted bytes. On a changed parent, `manifest_delta.revalidation` records the submitted base and identity and the current base. `content.base` and `identity` refer to the effective proposal on the current parent. Substitute `submitted_base` back into `content` to recover the original parsed proposal. The gate never rewrites the submitted file or imports credit from a prior receipt.

## Acceptance and refusal

1. The existing lock, candidate scope, syntax and line-ending checks apply. The gate builds all images with no object cache. A disputed parent row must match both its explicit accepted triple and its independently rebuilt baseline observation. All unrelated ledger obligations remain in force.
2. The normal verifier decides every candidate status. Check complete emitted sections including padding, every unmasked byte, supported fixup widths and exact DIR32 sites where PE base relocations are available. For fixed-base images without a relocation table the normal operand and binding checks still apply. A changed physical range must end at another retained strict section. Interior locators and overlapping strict rows refuse. A split can leave bytes behind only as complete independently retained strict sections. No slicing, nearest-hit fallback, moving another peer's boundary or secondary credit.
3. An ignored external copy needs another surviving strict definition at the recorded extent. An existing ignored copy and its strict counterpart can be renamed together to the same symbol in one correction. The strict definition must reproduce its accepted status and extent in the baseline and under the new name, with the same image, object, TU and manifest fact apart from the name. A new absence requires a negative search including patterns with no four-byte anchor. A positive occurrence can retract a false absence without claiming a location. A clean failure of an old accepted claim is recorded independently. Breaking a previously reproducible strict row by editing source is insufficient. The one exception is [a discarded copy that differs](#a-discarded-copy-that-differs). A contrary strict caller at another entry or a proven retained external copy can justify withdrawing that key.
4. Native library classification changes the inventory and progress attribution. Excluding bytes as third-party requires a verified original library member spanning them. First-party attribution requires a verified source section and consistent TU library ownership. The original discovered state remains available to library binding checks. This path cannot add trusted symbols, change an archive or change toolchain flags.
5. The second clean candidate build uses the stored source. Status, object inventory, corrected row evidence and all transitions must reproduce. Every retained strict/protected triple, fully verified vtable and surviving conflict target set is checked. `row_changes` lists each changed image/object/symbol with accepted, baseline and candidate triples, including missing rows. A transfer of the same accepted extent earns no target gain.
6. Only the candidate verifier results feed `ledgercheck.updated`. Publication journals the full delta, observations, hashes and transitions in `recon/<suite>/corrections/<identity>.json` alongside the ordinary files and regenerated ledger. The record cannot be overwritten. Keep it, the immutable receipt and its referenced facts in Git. For an interrupted transaction use the existing `promote.py --recover`.

These rules deliberately leave some hypotheses open. A register-only target without a strict caller, a proposed split with an unproved remainder, conflicting compiler-generated identities or an unverified library attribution needs more evidence. A failed gate grants no partial credit. Linked game PE comparisons and native discovery heuristics remain separate from this eight-image object gate.

## Retiring an external COMDAT copy

Use the same image, TU, object and symbol on both sides. Pin the accepted and baseline strict triple. Use null facts, `new.row: null`, the complete original `coff-section` span, the full comparison set and a null caller. Include separate ops for any other changed boundaries. The gate recognizes this specific missing row as a proposed retirement.

The old emission and **every** surviving copy must be single external select-any COMDATs. The section auxiliary record, selection, length, flags, raw bytes, relocation names, kinds, addends and resolved checks must agree. Local targets and references to the local section symbol refuse. The same external strict copies must survive from the ledger through all three builds outside the correction, at the same rank, RVA and size. Incoming strict references, bindings and vtable slots must agree. Removing the last cover refuses. A disputed physical extent still needs its own independent proof.

The review card calls out the retirement. The receipt retains the missing row in `row_changes` and reports `RETIRED_COMDAT`, the retained keys, covered interval and zero physical loss in the proof. Compare summed row bytes and unique image coverage separately.

## A discarded copy that differs

Owner decision of 2026-12-21. The compiler puts an inline or template function into every object that uses it, as an external select-any COMDAT. The linker keeps one copy and discards the others. The original objects are lost, so the original bytes of a discarded copy are unknown. The original program can prove the kept copy only.

A `correct` op may therefore record that one of our discarded copies differs. Use the same image, TU, object and symbol on both sides, the accepted strict row as `old.row`, `["UNPROVEN", null, SIZE]` as `new.row`, null facts, a null caller and `coff-section` evidence of the kept copy. Add `discarded: {"source": [{"file", "change", "witness"}]}` with one entry for every edited file. The witness must be evidence that does not depend on the match: a related program, a released header, a debug build. The gate checks that every edited file has one. The integrator judges its content.

The gate accepts this only when all of these hold:

* Another object keeps an exact copy. Every strict copy outside the correction stays exact at the same address and size, in the ledger and in all three builds. All of them are the same external select-any COMDAT.
* The program links from the candidate objects. The linker map names an exact copy for the symbol, and the linked bytes are the bytes of that object. A program that we cannot link has no such proof and is refused.
* The differing copy is still the same definition: an external select-any COMDAT with the same section flags and the same call targets.
* No original byte loses its strict cover, and the change covers more bytes than before.
* Bindings, conflicts, vtable slots and every accepted strict caller stay. Functions that match newly may call the same address.
* Every other strict row stays, as in any other promotion. A function with a single copy can never use this rule.

The copy is then `UNPROVEN`. It leaves the strict tables and is not counted. [`recon/discarded_copies.tsv`](../recon/discarded_copies.tsv) keeps it for good, with its former status, the object that the linker selected and the correction record, and the generated page `docs/STRICT_STATUS.md` shows it. Later promotions link the program again and check every listed copy that differs. If the linker ever selects one, the promotion is refused. If it selects another exact copy than before, the list names that object. `python scripts/agent/discarded.py` shows every linked copy that is not exact although another copy is. The tests are the `discarded` cases of `scripts/agent/test_correction.py` and `scripts/agent/test_discarded.py`.

## Proving a local initialized-data alias

The [retail affine](../recon/experiments/corrections/retail-affine.json), [retail perspective](../recon/experiments/corrections/retail-perspective.json) and [SDK perspective](../recon/experiments/corrections/sdk-perspective.json) proposals each use the unchanged TU as winner. The gate rechecks the parent and controls on each invocation.

Add an `alias` to a renderer `correct` op on one affected code section. The old row must be `CODEGEN_EQUIVALENT` and the proposed row must be `EXACT_MATCH` at that exact extent. Keep its locator and identity unchanged. The alias fields are the same `object`, one-based COFF `section`, `offset` (currently zero), two sorted local `names`, initialized contribution `rva`, complete `size` and original interval `sha256`. The usual native evidence covers the affected code. The resulting module `coff_aliases` entry asks the ordinary verifier to prove the contribution again on each build.

A function that is not published yet has no old row. The manifest delta that publishes it can carry `declare_alias {tu, module, alias}` with these fields, for a new or an already published TU (owner decision of 2026-12-22; before that only for a new one). When a changed option or source renames the pool of a TU that has an entry, `replaces` lists the two current names. Section, place, size and content hash must then stay the same. The build must prove the alias as below, bind both names and leave no conflict. Every accepted row keeps its protection, so an accepted row that changes its status still needs a correction.

* Search all initialized sections for one aligned placement. Reconstruct the complete contribution including unread fill, every self pointer and each instruction-aligned unwind target. Compare raw HIGHLOW multiplicities with COFF DIR32 sites, rejecting duplicates and partial overlaps.
* Both names must be static definitions at the same coordinate in a single object. Each must own a verified reference. Reject competing bindings, overlapping data owners and overlapping code owners. Keep both qualified names in the binding table and the provenance under `_coff_aliases`.
* Verify the addend, width and native operand at each matched reader. An unmatched reader must have an unambiguous original interval and independently decoded native scalar reads with the same multiset of offsets and widths. The correspondence does not prove instruction order. Such readers stay `UNPROVEN`. Unowned incoming references refuse.
* The COFF `__except_list` absolute equate in a decoded x86 `mov` using `FS:[0]` requires zero in both operands and no PE relocation. Image pointers still require their exact PE fixups.

## Fixed-base caller evidence

Use the same `caller` tuple as above. For DIR32 the site is the first of the four absolute operand bytes. Only a relocations-stripped image with both base-relocation directory fields zero can use `FIXED_DIR32`. Require a retained strict caller, one zero-addend COFF relocation, the qualified verifier check and binding, unchanged caller checks and four native bytes equal to ImageBase plus the exact target. The receipt includes the site, native bytes and identity. A missing HIGHLOW in a relocatable image still refuses.

For adjacent corrections keep the independently retained successor requirement. For example, Client `model_ops.obj!_$E3` ends at `_$E2`. Publish E2 first and use [the E3 proposal that includes the E2 control](../recon/experiments/corrections/model-E3-after-E2.json). A verify-only receipt by itself cannot establish a successor.

## Restoring a folded external COMDAT

To correct an ignored name at an existing locator, use a `coff-section` op on the same object and symbol, with the old `ignore` fact, the new `functions` fact and a retained strict caller whose zero-addend COFF relocation names that symbol. The new row must be exact at the complete shared interval. The gate records the shared locator in the ordinary folded-delta list and tests it for an actual emitted row.

Every overlapping accepted section must survive with the same strict triple. Require exact start and end, a retained successor, no swallowed locators, and no competing or newly overlapping owners. The gate checks the original ignored definition and every retained external select-any COMDAT in clean objects. Padding, fixup kinds, addends, targets and section flags must agree. The verifier still decides the bindings, including its normal folded-name checks. A folded-empty inference cannot stand in for a definition. All names remain in the row report. The new identity contributes zero physical bytes and cannot supply the target gain on its own. Use `--allow-neutral` for an identity-only correction.
