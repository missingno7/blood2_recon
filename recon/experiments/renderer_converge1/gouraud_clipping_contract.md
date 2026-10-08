# Gouraud clipping follow-up (read-only)

Inspected source: `recon/renderer/d3d/d3d_world_gouraud.cpp`; the generic clip group is lines 172-250 and the per-poly call is lines 279-287. `r_GouraudClipIntersection` line 191 starts with `*out=*a`, then writes position xyz, diffuse RGBA, and UV.

Oracle ranges:
- B2.0 and B2.1 `assets/b2.[01]/d3d.ren`: `r_DrawTexturedGouraudWorldPoly` at `0x22ae4..0x240d4` (5,617 bytes), identical SHA-256 `7609d8fd0985119a2b66a3d54a4410103e9480d7a3f1f91ddd731585fcfb5521`.
- SDK `build/engine_evidence/ltsdk242/data/core/d3d.ren`: tree/poly body begins `0x21474`; requested span 2,574 bytes ends at `0x21e81`. A branch at `0x21c83` reaches a 16-byte cold cleanup epilogue `0x21e82..0x21e91`, so the full reachable decoder extent is 2,590 bytes ending `0x21e91`.

Clip organization:
- B2 has no direct calls from this function to the six Clip* entries. The six inlined passes increment `g_nClipTests` at `0x22c55` (near/1), `0x22f2d` (left/4), `0x23214` (top/8), `0x234ec` (right/0x10), `0x237c3` (bottom/0x20), and `0x23a93` (far/2). Its other direct calls are `0x17dc0, 0x22030, 0x3b010, 0x50e0, 0x8f20, 0x9000, 0xaaf0`.
- SDK directly calls the six external plane functions, in that same order: callsites `0x21943, 0x2198b, 0x219d3, 0x21a1b, 0x21a63, 0x21aab` target `0x97b0, 0x9a80, 0x9d50, 0xa010, 0xa2d0, 0xa5a0` (ClipNear/Left/Top/Right/Bottom/Far).

Intersection write set (first B2 near pass, `0x22c55..0x22f1f`): zero vertices or zero-inside vertices branch to `0x240ce`; all-inside skips output and continues at `0x22f1f`. For a mixed polygon, the previous-inside copy branch at `0x22d0c..0x22d33` copies the full 0x20-byte vertex (`rep movsd`, eight dwords). The separate crossing branch starts at `0x22d43`: it writes position x/y/z (`+0/+4/+8`, with z set to near), UV (`+0x18/+0x1c`), and diffuse bytes (`+0x10..+0x13`). It does not copy the full source vertex and does not write `rhw` (`+0x0c`) or specular (`+0x14..+0x17`). Later it computes the new count and advances the output cursor for the next enabled plane.

Conclusion on the discrepancy: yes, `*out=*a` changes the target's intersection write set for Gouraud too. The extra rhw value is overwritten by the subsequent `ProjectVertexToScreen` pass (B2 target call `0xaaf0`; strict source body sets `rhw`), but specular is not rewritten in the clipped path. The FVF includes specular, so the emitted vertex payload differs and could affect drawing when specular is consumed; the value can depend on stale scratch contents, so the visible impact is not predictable from this audit alone. The original vertex local fields are not initialized by the inspected source's construction loop either.

Source/protection evidence: `recon/renderer/d3d/d3d_clip.cpp` and `recon/renderer/include/renderer_jupiter/3d_ops.h` `TLVertex::ClipExtra` interpolate UV and diffuse RGBA without copying rhw/specular. B2 and SDK `ClipNear/Left/Top/Right/Bottom/Far` are all protected `EXACT_MATCH` rows in `recon/state/d3d.ren.tsv` and `recon/state/d3d.ren@sdk24.2a.tsv`. Neither full Gouraud function has a state-table claim. Reusing the per-image seeded clipping blocks is warranted for this helper group; merely accepting the full-copy intersection helper would retain the target write-set mismatch. No source/ABI edits, build, or search were performed.
