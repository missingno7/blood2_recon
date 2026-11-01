STATUS: partial

Follow-up 3 leaves the published ShadowGeometry checkpoint **unchanged at 2/6160 differing bytes**, still UNPROVEN. No prefix-preserving strict candidate was found. Eighteen new source forms were falsified; a one-byte masked diagnostic changes the addition association and is explicitly rejected. No renderer search or promotion command was run or recommended because there is no zero-loss strict gain.

Canonical SHA-256 remains `c2d9a163c35d69010850c3f95a5d696f82e2d38193def6f5e928c466a24fd78b`, exactly the coordinator's bbbf9837 maintenance source. The private baseline is [followup3/d3d_model_shadow_geometry.cpp](followup3/d3d_model_shadow_geometry.cpp). No canonical source, manifest, accepted row, fallback TU, header, compiler, oracle or verifier was changed.

## Fresh baseline and proof level

The current canonical source was compiled at its canonical path with the manifest Intel 3.0 `-O2 -Qip` command. The renderer assembly listings are [canonical.d3d.ren.asm](followup3/obj/canonical.d3d.ren.asm) and [canonical-early.d3d.ren.asm](followup3/obj/canonical-early.d3d.ren.asm). Both print-only captures reproduce 2 differing bytes, native aligned extent6160, 1748 instructions and native frame0xc258. A fresh engverify pass on that emitted retail control retains8 EXACT_MATCH rows and leaves only the main UNPROVEN. This is an object control, not a new accepted claim.

No modified candidate qualified for SDK peer verification or the requested strict-gain renderer search. The published SDK checkpoint remains the prior4400-byte candidate against4640 native bytes, full-extent distance3829 and one strict object row; it was not freshly rebuilt in this pass. The other six images (soft.ren, soft.ren@sdk24.2a, Client.exe, Server.dll, softsnd.dll, ima.dll) do not compile this TU and were not rebuilt. No new strict rows are claimed in any image. Source hashes before/after are identical. [facts.json](followup3/facts.json) contains the control rows and every diagnostic.

The published maintenance renderer receipt remains `recon/results/20261031T232734774080Z-sol-shadowgeo-47c7128ce084.json`, safe true; it is prior evidence, not a new search in this pass. The former report and both maintenance alternatives are preserved in [REPORT-followup2.md](REPORT-followup2.md). No manifest delta is needed, and there is no new winner or promote command.

## Exact residue and the new ordering classification

At +0x13f6 / RVA0x8106, native is `FXCH ST(2); FADDP ST(1)` while canonical is `FXCH ST(1); FADDP ST(2)`. Differing bytes are +0x13f7/+0x13f9. The incoming physical stack is `[reciprocal, dotSum, y3, bias]`. Both operations produce the same sum/product; the register slot that survives differs.

The prior phase3 proof remains scoped to Intel's pinned mcpcom.exe: for an unassigned FP result with both inputs dying, keep the first canonical operand's register unless that operand is already TOS, then keep the second. In canonical, y3 is first, dotSum second, TOS is reciprocal, so the y3 slot wins. Frame slots and spills already match; B108 has81 pre-schedule operations, so neither ICL-LOC-04/05 packet order nor a100-operation scheduling boundary explains the two bytes.

This pass proves what determines the earlier canonical order:

1. The earliest pre-phase2 graph is already in the written source order. BB34 has an early matrix Y3 read638/SSTORE639; its final generic add687 is `[dot t556, scalar-load t557]`. Thus the frontend does not reverse the source expression.
2. After phase2 scalar propagation, that scalar load resolves to the original matrix read. The primitive add722 is `[early y3 t172, later dot t192]`. Printed operation or temporary numbers are not the general sorting key: nearby additions appear in descending printed-number order.
3. Read-only backend inspection identifies the actual key. GADD dispatch `0x5b1b07 ->0x5b33d0 ->0x5b4980` sorts by operand kind; same-kind operands are sorted by their replacement CSE value's **universe index at record+4**, at0x5b4b30..0x5b4bba. The sort swaps the actual operands and original/replacement value lists. It is not a source-symbol, printed-IL, physical-register or VC5 counter rule.
4. CSE value creation uses `0x5c1590 ->0x40c1d0`, universe0x7f7300. ASSIGN/formal copies resolve through0x5c0f50. Names, ordinary scalar aliases and copied inline arguments retain the early value identity.
5. CSE value indices advance monotonically within the block/region. Its only relevant operations are initialize, whole-region reset and allocate; individual value removal does not return indices. Scalar death or C++ scope exit cannot recycle an earlier index for the dot sum.

Compiler identity: `C:/tools/intel_cc_3.0_p98309/bin/mcpcom.exe`, SHA-256 `e91f52e238f84185a40384531440e204bd274008be503174045ec813221890c9`. All backend addresses above belong to this compiler, not the game. Numeric CSE universe indices were not exposed by the print option, so the static rule is paired with the observed pre/post graph transition rather than invented numeric IDs. Full evidence and addresses are in [P2-ORDER.md](followup3/analysis/P2-ORDER.md).

Only ICL knowledge and renderer listings/traces were used. The VC5-only `c2trace.py x87` command was not used. No source or compiler flags were tuned, and no artificial extra use, identity arithmetic, control-flow join or count proxy was added to steer the allocator.

## Causal tests: reversal succeeds, native prefix fails

Two real computed-first forms do reverse the final pre-phase3 add to `[dot,y3]`:

- **dot-before-X** computes dotY before reading the Y3 coefficient and before the X output store. The Y3 load has only the rhw-store dependency and is free of the X-store edge, but the source-coordinate loads now feed W, X and Y. This changes their live ranges, CSE reuse and the inner Y sum; Y is stored before X. Result529/6160.
- **dot-after-X** computes dotY before reading Y3, after the X store. It preserves post-X coordinate reloads, but the new Y3 load has explicit dependencies on X-store31 and rhw-store16. Native's early coefficient load is impossible from that graph. Result482/6160.

This is positive evidence for the computed-first/value-identity rule, not an unchanged-spelling negative. The reconstruction must simultaneously obtain an earlier dot CSE identity, the native post-X input reloads, and Y3 freedom across the address-taken X store. The tested forms satisfy different subsets. Print-only traces/listings for both are retained under `followup3/obj/dot-*-trace.d3d.ren.*`.

## Falsified forms

All sizes/distances below are local masked diagnostics; none is an accepted strict gain. Compiles were sequential and line endings preserved.

| Form | Distance / emitted size | Falsifier |
|---|---|---|
| Published canonical control | 2 /6160 | Baseline, unchanged |
| dot-before-X | 529 /6160 | Correct reversed canonical operands, wrong coordinate reuse/live ranges and store order |
| dot-after-X | 482 /6160 | Correct reversed operands, Y3 now depends on X store |
| Actual first-pass XY helper, Y3 formal last/first | 71 /6160 each | Same wrong FP pair; three4-byte clip packets exchange order with projection packet |
| Actual XY helper, all four coefficient inputs | 79 /6160 | FP pair not fixed; packet/dataflow changes |
| Distributed dot*w +y3*w, either product order | 27 /6160 each | Extra real multiply survives; Intel does not factor it into native arithmetic |
| Distributed all terms / scaled row coefficients | 977 /6176;983 /6176 | Extra products, changed frame/prefix |
| Genuine rhw-assignment result used for XY, F32/F64 reciprocal | 2 /6160 each | Copy/value-owner distinction erased; same final operand residence |
| Pair grouping `(a+b)+(c+y3)` | **1 /6160, rejected** | Native FADDP ST(2) at+13f4 becomesST(3): changes floating addition association, not the same arithmetic tree |
| Right-associated / inner-right groups | 473 /6160 each | Different arithmetic scheduling/prefix |
| Alternate inner `(a+(b+c))+y3` | 17 /6160 | Changed partial-sum association |
| Offset-first affine accumulation | 9 /6160 | Changed arithmetic prefix/residence |
| Standard memcpy translation snapshot | 5794 /6544 | New packet/copy/inline traffic, frame mismatch |
| Standard memcpy row snapshot | 5825 /6560 | New row packet/copy traffic, frame mismatch |

The one-byte pair-group result has the same four ascending coefficient-load offsets, but it adds the Z product to the translation partial sum instead of the XY sum. It is deliberately not recommended as a maintenance winner. No binary byte is patched, and no normalized or partial distance is counted as strict.

The XY helper family did not justify fixing its newly shifted packet order: even with a hypothetical slot correction, the original two-byte FP pair remained wrong. This avoids chasing a layout regression unrelated to closure. The prior snapshot/type/alias families remain recorded in the earlier reports and were not blindly repeated.

## Returned boundary

There is no zero-loss strict gain, so no renderer search was run. The two-byte published source remains the only retained checkpoint. The new useful result is the precise P2 equivalence-value sort rule, its monotonic index lifetime, and the demonstrated creation-order/alias tradeoff. A further attempt needs a genuine source/dataflow context satisfying the coupled requirements, not another name/copy, a dummy lifetime or a changed verifier.

No promotion was attempted. The all-eight publication gate remains coordinator-only. This worker returns the TU with canonical source unchanged.

Returned-TU receipt: `recon/results/20261101T002801561896Z-sol-shadowgeo-a029db508c95.json` (`status: returned`).
