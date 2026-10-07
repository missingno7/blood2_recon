# phase11b r_InitFrame private probe

Candidate: `candidates/phase11b_frame/common_draw.cpp`
Source SHA-256: `C06D3E7C9D6C5D05211393BBEF41B4794436191D8A3127A7526E2336D7A52CA1`
Probe config: `build/renderer_phase11b/probe_frame_inline.json`
Probe report: `build/renderer_phase11b/report_phase11b_frame_final.json`
Base: current accepted `ded2bfd` renderer state plus phase11b increment01 (source copied from current `recon/renderer/common/common_draw.cpp`, SHA-256 `ce801d857860871351be1ed32c159f695dd70a1c9a87183909e9a4ce1f751587`).

The candidate changes one function, `r_InitFrame`, plus its private helper organization in this TU. It removes the separate `r_SampleWorldLight` and `r_PackFrameColor` bodies and puts the observed light-volume sampling and packed-color writes directly in `r_InitFrame`. Frame-code rollover resets the primary BSP, then loops over world-model BSPs, using the existing reset helper. The final interpolation-to-byte conversion is a C cast to `int`, matching the target's temporary x87 round-toward-zero mode. The three lattice conversions still call `floor`.

Static evidence: `build/renderer_phase11/d3d_135c0.txt` shows the primary-BSP root load/test at RVAs `0x13642`/`0x13645`, followed by `JB` at `0x13647`. The raw bytes are `0F 82 95 07 00 00`; because `TEST` clears CF, this branch to `0x13de2` is unreachable. It does not support a source-level null-root return. The distinct null-context return is at `0x13625` (`JE` to `0x13dee`) inside the normal-draw-mode path; other draw modes clear the world/context globals and continue. The final sample conversion saves the x87 control word, sets RC bits to `0xc00`, performs `fistp qword`, and restores the word at `0x13af4`-`0x13b0e`. The three coordinate-floor callsites are `0x139a1`, `0x139b4`, and `0x139c7`, all to `0x41260`; retain floor semantics per the CRT/call inventory evidence.

Hypotheses and falsifiers:

- Inlining the sampler and color stores better reflects the target body, where those operations are inline and no calls to these private helpers appear. Falsifier: target call graph contains calls to either helper. The static body does not.
- The rollover source separates primary BSP reset from world-model resets. Falsifier: target uses one combined loop that branches between the primary and model BSP. Target static flow has a primary reset sequence before the model loop.
- The `+0x44` root test provides a null-root return. Falsified by the raw `0F 82` JB after TEST: CF is clear, so the branch is unreachable; candidate has no added null-root guard.
- Floor remains required for the three lattice coordinates; only the final interpolated sample uses truncation. Replacing the floor calls with casts is falsified by the three calls to `0x41260`.

Four-image probe: zero strict regressions, protected failures, binding conflicts, and missing rows. Strict totals remain at baseline.

| Image | Baseline strict records / bytes | Candidate strict records / bytes | `r_InitFrame` candidate | First difference / exact prefix | Differing unmasked bytes |
|---|---:|---:|---|---|---:|
| B2 D3D | 183 / 39,264 | 183 / 39,264 | UNPROVEN, 1,840 B | +5 / 5 B | 1,433 of 1,556 |
| B2 software | 132 / 16,176 | 132 / 16,176 | UNPROVEN, 2,176 B | +5 / 5 B | 1,765 of 1,864 |
| SDK D3D | 158 / 35,760 | 158 / 35,760 | UNPROVEN, 1,872 B | +5 / 5 B | 1,489 of 1,588 |
| SDK software | 114 / 14,000 | 114 / 14,000 | UNPROVEN, 1,984 B | +5 / 5 B | 1,579 of 1,672 |

The first byte difference is the `sub esp` frame-size immediate: candidate D3D allocates `0xb0`, target allocates `0xd8`. This is a recorded context-residue diagnosis, not a reason to add padding or shape locals. The candidate remains UNPROVEN in every image. No promotion was run; this is a private four-image probe for parent review.
