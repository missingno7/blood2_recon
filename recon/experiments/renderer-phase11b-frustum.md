# Phase 11b frustum probe

Function: `r_InitFrustrum2`, B2 D3D RVA 0x13e00 / 6826 B, SDK D3D 0x15390 / 6711 B, software RVA 0x2340 / 6783 B, SDK software 0x2360 / 6653 B. Only `candidates/phase11b_frustum` was edited. The control source was copied from current `recon/renderer/common/common_draw.cpp`, SHA256 `CE801D857860871351BE1ED32C159F695DD70A1C9A87183909E9A4CE1F751587`. All probes used `build/renderer_phase11b/probe_multi.py`; each JSON config points to the exact private source path. `context.json` captures body/diff/seed/history context (6 prior experiments, no stagnant rounds). Environment: `BLOOD2_ORACLE_ROOT=D:\Prog\blood2_recon`, `PYTHONHASHSEED=0`.

| Image | Control emitted / diff | Explicit matrix ops emitted / diff | Five-point unroll emitted / diff |
|---|---:|---:|---:|
| B2 D3D | 3712 / 3349 | 3840 / 3467 | 3952 / 3547 |
| B2 software | 4048 / 3617 | 4176 / 3777 | 4368 / 3909 |
| SDK D3D | 3744 / 3414 | 3888 / 3539 | 3984 / 3606 |
| SDK software | 3936 / 3576 | 4080 / 3755 | 4208 / 3815 |

All candidates remain `UNPROVEN`; every first difference is +5. The full four-image control and trial probes preserve strict records/bytes 183/39264, 132/16176, 158/35760, 114/14000, with zero regressions, protected failures, binding conflicts, or missing rows. Raw differing-byte counts compare only emitted candidate bytes and omit roughly 3 KB of each target tail, so their increases are not proof that the source hypothesis is wrong. Target-tail-aware event overlap below gives a more useful comparison.

## Hypotheses and evidence

- The target directly calls `MatMul` six times (0x14586, 0x14621, 0x14769, 0x14790, 0x149d8, 0x14a02), matching the candidate's six semantic matrix products. The shared 544-byte `MatMul` body is already strict and was not changed. The D3D target and candidate each have four square-root normalization calls; software uses a different emitted form.
- The control COFF emits calls to `Mat_GetBasisVectors` and `MatTranspose3x3`; the D3D target has no such direct calls. Trial 1 expands their ordinary behavior from the released header and removes those two calls. Target-wide event metrics improve for B2 D3D and B2 software, while SDK results are mixed. This is a useful private source-closure hypothesis, not proof of original call form. The matching-byte totals rise because the emitted candidate is longer; those totals omit the target tail.
- The target has no backward loop branch around the five view-point transforms, while the control candidate has a five-iteration loop. Explicitly spelling five ordinary transforms preserved peers, but worsened target event coverage in B2 D3D and SDK D3D. The binary shape permits an unrolled source body or compiler transformation; no authentic source was found to distinguish them, so the explicit source expansion is unsupported and remains only a probe.
- The side-plane normal transform has a target loop-shaped branch pair (0x14b50 to 0x14d14 and 0x14d0f back to 0x14b47); the candidate already uses a four-element loop for indices 2 through 5. The target also has the five-point writes and near/far/close plane logic present in the current source.
- Earlier accepted LT1 evidence remains: basis stores at ViewParams +0x390/+0x39c/+0x3a8 with +0x3b4 position preserved. The normalized-far-projection hypothesis stays rejected; this probe did not reintroduce it. Scalar `RoundFloatToInt` remained the accepted four-element array loop.

## Result

Trial 1 is the strongest source-closure candidate for parent review, with a positive B2 D3D event signal and no strict gains. The control remains the private baseline for source and gate state. The main residue is source organization/evaluation order around quaternion matrix construction, the exact inlining source/header context, and view-point setup. Matrix multiplication call topology and plane-normalization calls align. Canonical source and protected ledger were untouched.

## Target-tail-aware review of Trial 1

Trial 1 is frozen at `candidates/phase11b_frustum/trial1_frozen/common_draw.cpp`, SHA256 `3C20356A07738C6063DD146C022CF118882394D131ABFC6057D7201191F5A8AC`; its probe config points directly to that file. The source of the three helper bodies is the released `recon/libs/appheaders/matrix_ops.h`, SHA256 `A08EDC7A6747F6006F7A6D42A2460FDD4545F606D965E70D62AC02ACECF69B1F`, provenance `blood2 released source`, base path `AppHeaders/matrix_ops.h`. Basis extraction copies the same three columns into the same fields as `Mat_GetBasisVectors`; the transpose performs the same three pair swaps as `MatTranspose3x3`. The `mBackTranslate` matrix is initialized directly with the final translation values rather than calling `Mat_Identity` and overwriting those three cells, yielding the same matrix consumed by `MatMul`. Trial 1 retains one `Mat_Identity` call for `mDevice`, preserving the strict helper row in all four images.

The exact helper-body expansion variant applies the released identity body to `mDevice` as well and removes that last call. It emits target call totals (15 D3D, 9 software) but loses the protected exact `Mat_Identity` row in all four images, one regression per image, so it is rejected. Trial 1 keeps the strict helper and emits one extra identity call (16 D3D, 10 software). Control call totals are 19 D3D / 12 software. Static D3D target direct-call inventory is 15 calls: six `MatMul`, four square-root normalization calls, one each to perspective setup, fast-projection setup, and sky setup, and two copy calls. Software targets have nine calls. No compiler flags, helper bodies, or canonical sources changed.

| Image | Control matched target events / target events | Trial 1 matched / target events | Control event ratio -> Trial 1 | Control unexplained edit events -> Trial 1 |
|---|---:|---:|---:|---:|
| B2 D3D | 114/545 (20.9%) | 163/545 (29.9%) | .248 -> .353 | 414 -> 251 |
| B2 software | 119/541 (22.0%) | 143/541 (26.4%) | .258 -> .308 | 443 -> 368 |
| SDK D3D | 156/518 (30.1%) | 158/518 (30.5%) | .353 -> .355 | 354 -> 330 |
| SDK software | 166/514 (32.3%) | 140/514 (27.2%) | .374 -> .314 | 326 -> 395 |

The normalized candidate-event counts are control 373, 383, 367, 374 and Trial 1 378, 388, 371, 379. Matching normalizes named call events to `C`, as `deltaclass` does; target coverage therefore includes the full target event sequence rather than only the emitted candidate byte prefix. Coverage improves for B2 D3D, B2 software, and narrowly for SDK D3D, while SDK software regresses. These are diagnostics, not match claims. They support retaining Trial 1 as a private source-closure candidate for parent review; they do not establish the original helper call pattern or a strict gain.

Trial 2 explicit five-point expansion has no source ancestry evidence beyond target emitted code lacking a loop branch; that alone cannot distinguish an unrolled source loop from compiler transformation. Its target event coverage is lower than control in B2 D3D and SDK D3D, and no source-only evidence was found to justify retaining the explicit unroll. It remains a private falsifiable probe, not a candidate recommendation.

## Verify-only promotion gate

The frozen Trial 1 source passed `promote.py --suite renderer --verify-only --allow-neutral`. The all-eight-image strict protection check found zero peer gains, regressions, conflicts, or protected failures; no canonical source or ledger state was published. The four renderer functions remain `UNPROVEN`, with gate diagnostics 3467/3624, 3777/3984, 3539/3720, and 3755/3936 unmasked bytes for B2 D3D, B2 software, SDK D3D, and SDK software. Full log: `trial1_frozen/gate.log`.
