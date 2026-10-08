# Warble CVar clamp ownership check (read-only)

Scope: B2.1 setup `0x12a60` / init `0x12c10`, SDK24.2a setup `0x13f20` / init `0x140d0`. No canonical edits. One private ordinary whole-TU search was run after the root greenlit the raw-base/clamped-amplitude discriminator; no publication gate was run.

## Global writeback result

There is no write to input `g_CV_WarbleScale` from either table-building loop or model init. B2 setup reads input global `0x10052c50` after each `sin` call using `fld [0x10052c50]`, `mov eax,[0x10052c50]`, and `cmp [0x10052c50],0x80000000`; the loop returns to `0x12a66`. B2 init repeats the same loads at `0x12c47/0x12c4d/0x12c52` after each `sin` call and loops back to `0x12c2b`. Neither function has a store targeting `0x10052c50`.

SDK has the same read-only behavior at its CVar address `0x10048c40`: setup reads after `sin` at `0x13f42/0x13f48/0x13f4d`; init at `0x14107/0x1410d/0x14112`. No stores target `0x10048c40`. B2.0 setup bytes (`0x12a60`, 161 bytes; SHA-256 `328936ed7de16acc1e2d68d34e496766eeb97f88d18bd1a9f44537c7819ad970`) and init bytes (`0x12c10`, 290 bytes; SHA-256 `71655084cde18327c5f8ecf164bad61c55cfd043d016dbfd11ae7c97b7a8352e`) are byte-identical to B2.1.

Init does clear *separate output state* after table creation: B2 stores zero to `0x10052424` and `0x10052428` at `0x12d15/0x12d1b` (the source names these `g_WarbleScale` and `g_WarbleStart`). Those are distinct from input CVar `0x10052c50`; SDK equivalents are `0x10048418/0x1004841c`, distinct from `0x10048c40`.

## Additional x87 expression evidence

Native saturation is local in x87 registers, not a mutation of the CVar. The loop preserves the original loaded CVar below a separately pushed clamped value. The raw threshold branches select 0 for negative raw patterns beyond negative zero, 1 for values above 1, or a duplicate for the in-range case. `1 - selectedScale`, then multiplication by `0.5`, yields amplitude. The original raw CVar remains the base term: B2's subsequent `fadd st(1),st(0)`, `fmulp st(2)`, `faddp st(1)` computes `rawScale + amplitude + sine*amplitude`; SDK's `fmul st(2),st(0)` plus two `faddp` operations gives the same tree. Therefore for out-of-range input the clamped value controls amplitude only, while the unclamped CVar is retained as the base. Existing source that overwrites its sole local `scale` and then uses that for both amplitude and base is not fully source-faithful for out-of-range settings.

This also qualifies load timing: native does not read once before the loop; it calls `sin`, reloads the CVar, then saturates locally for every one of the 32 entries. The previous local-after-sin candidate matched that timing but needed separate raw and saturated values to preserve the measured x87 expression.

## Greenlit one-candidate search result

Private candidate `candidates/renderer-converge-1/warble/d3d_model_module_lifecycle_rawbase.cpp` (file SHA-256 `5b528dd950ced9ba563f2b9edbcac1052677c28c6e2dfe42dcf78a586dd2380b`; candidate identity recorded by the search: `117ead5467f377a9b672ed9a5c5807c210001e98124d5353230c6dbfcd44ee4c`) changed only the two duplicated table blocks: read raw CVar after `sin`, clamp a separate local for amplitude, and retain raw CVar as the base. The normal `search.py --tu d3d_model_module_lifecycle.cpp` receipt is `recon/results/20261008T043349030254Z-renderer-converge-1-5fc74711b990.json`. One earlier invocation failed before compilation because the private JSON metadata had a UTF-8 BOM; the corrected BOM-free invocation is the receipt above.

No functions gained EXACT_MATCH. Before and after, Setup, ModelInit, and ModelTerm remain UNPROVEN in both images; `ours_ReleaseModelModuleInterface` remains EXACT_MATCH in both (48/48 bytes at B2 RVA `0x8e90`, SDK RVA `0xade0`). No reference failures or protected failures occurred. Compared with the current baseline, Setup B2 went from 128 to 140 differing bytes (first diff offset 3), Setup SDK from 149 to 141 (first diff offset 3; one non-strict improvement), ModelInit B2 from 189 to 212 (first diff offset 0), and ModelInit SDK from 190 to 209 (first diff offset 0). ModelTerm stayed at 129 differing bytes/first diff 10 in B2 and 42/first diff 193 in SDK. The hypothesis was not a matching winner; the output remains private and the full publication gate was not run. The behavior doubt is resolved by the native x87 stack evidence, but this source correction did not improve the whole TU enough to promote.

Canonical lifecycle source SHA-256 at inspection: `0ff216b036f9ba6d6085fcdefd4526437ca26550d5bd8c5fe38118b2ea404594`.
