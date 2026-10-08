# Private `intersect_line` recovery evidence

This scratch contains a source candidate only. No canonical source, header, manifest, provenance, accepted state, or tool was changed. The candidate was not compiled or verified, per the bounded task.

## Native ranges and byte fingerprints

Static disassembly used the read-only Blood II 2.1 images below. Slice hashes cover the listed function body bytes; prefixes and suffixes let the integrator independently identify the slices.

| Image / function | RVA and size | SHA-256 of slice | Prefix (24 bytes) | Suffix (24 bytes) |
|---|---:|---|---|---|
| Client.exe `IntersectLine` | `0x31440`, 797 | `a8509d89f71b61c56e82bc9fae79917d9a211f7c5bcb9d4cd10198fc1e940764` | `b8 20 32 00 00 e8 46 b0 03 00 8b 94 24 28 32 00 00 53 55 8b ac 24 40 32` | `8b 53 08 d9 42 0c d9 e0 d9 58 0c 5f 5e 8b c3 5d 5b 81 c4 20 32 00 00 c3` |
| Client.exe `IntersectLineNode` | `0x31760`, 796 | `00cf8205ce36650f7c4c5ef6b95d154b1cbd512eb43e31344b6a7c2dbcc9109c` | `a0 2c 0e 49 00 83 ec 20 a8 01 53 55 56 57 75 18 8a d0 68 80 1a 43 00 80` | `8b 56 08 a1 28 0e 49 00 89 42 08 5f 5e 5d b8 01 00 00 00 5b 83 c4 20 c3` |
| Server.dll `IntersectLine` | `0x1134d`, 577 | `a907b0fae8f5269904f21a423f762737aee851d4fc02fb064445a9525d649ae8` | `55 8b ec b8 1c 32 00 00 e8 a6 ba 01 00 53 56 57 8b 7d 0c 8b 75 08 33 d2` | `08 d9 e0 d9 58 08 8b 4a 08 d9 41 0c d9 e0 d9 58 0c 8b c2 5f 5e 5b c9 c3` |
| Server.dll `IntersectLineNode` | `0x1158e`, 403 | `485e82440aa230db576219503fa9c1ae6b0952379e175b3fb31417a6effe0527` | `55 8b ec f6 05 74 ef 04 10 01 53 56 57 75 12 80 0d 74 ef 04 10 01 68 2f` | `10 89 48 04 8b 46 08 8b 0d 70 ef 04 10 89 48 08 6a 01 58 5f 5e 5b 5d c3` |
| Server.dll `InsideConvex`-shaped helper | `0x11721`, 271 | `f6319748c93606eb46ec962a72551853994c080f5e00ecee2400e26f7d931518` | `55 8b ec 83 ec 10 8b 45 08 53 56 57 8b 48 10 f6 41 50 01 0f 84 f1 00 00` | `c7 18 3b 7d 08 0f 85 39 ff ff ff 6a 01 58 5f 5e 5b c9 c3 33 c0 eb f7 c3` |

Full-image SHA-256: `assets/b2.1/Client.exe` = `edf7442f26dcbef72c3b69b4560d0fa41d6c9dafa45e603fb12bd32fe6eb2dd7`; `assets/b2.1/Server.dll` = `4f56e6d9729c1b07e387eb9e5b1dd06344c53dd543071df7baa543ddd95ccfa5`.

## Native algorithm findings

- `IntersectLine` is a callback-aware BSP traversal with a 0x3200-byte state array in both images. Its 0x20-byte entries fit two node pointers and two `DVector`s. It visits only internal nodes with the callback, classifies segment endpoints using the native 0.01 tolerance, descends the point-1 side first, and saves the opposite side plus the split point/end point for backtracking. An `NF_IN` leaf resumes the saved opposite interval; an `NF_OUT` leaf returns the last split after a saved inside interval, writes the current interval start as the hit point, and orients the split plane toward the segment. The candidate uses the 400-entry/32-byte shape implied by the allocation and stride; the native body has no explicit overflow check.
- `IntersectLineNode` is a different, recursive polygon walker. It calls the request callback on each internal node, tests both original request endpoints against each node plane, searches the point-1 side first, then checks a front-side polygon before visiting the other side. At a crossing it uses `t = -dot1 / (dot2 - dot1)` and tests that point against the polygon. It does not clip or rewrite the request endpoints.
- The Server image contains a 271-byte out-of-line helper at `0x11721`; Client inlines the corresponding checks into `IntersectLineNode`. The helper tests the surface solid bit (`+0x50`, mask 1), then checks every polygon edge using a normalized cross-product plane and a `-0.01` rejection threshold. Neither native body has AVP2's center/radius early reject. The candidate's `InsideConvex` name comes from the seed and is not a recovered native decorated symbol.
- The binary ranges and callbacks support the two declarations already present in `FullIntersectLine.cpp`; no duplicate body was found there. That file's lines 101–103 are declarations only.

## Seeds, layouts, and ownership hypothesis

- AVP2 seed: `assets/external/gh_avp2_recon/src/world/intersect_line.cpp`, SHA-256 `de7e686894a4a6b890b9feae2904207b83b3592ea50dd56aefd02a5a5a95b812`. It supplies the later line/polygon test family and `InsideConvex` shape, but its clipped-endpoint recursion, query/filter handling, and bounding-sphere test are not copied as LT1 behavior.
- Layout evidence used: `recon/engine/include/engine_avp2/de_world_lt1.h`, SHA-256 `c0945f770d01e38ffe9174159fb857c5e0145a1819dcb89e8918f064fe6f010f`. Relevant declared offsets are `Node` flags `+0`, poly `+4`, plane `+8`, sides `+0x2c`; `WorldPoly` surface `+0x10`, vertex count `+0x40`, vertices `+0x44`; `Surface` plane `+0x4c`, flags `+0x50`; `SPolyVertex` stride `0x18` with its vector pointer at `+0`.
- Existing source reference: `recon/engine/DE/Common/World/FullIntersectLine.cpp`, SHA-256 `290976b08a0f4fd662c709f72d7cd66b52a6987eb85d12b34adfa5c9cbedd42`. Its comments identify the separate walker family as `intersect_line.cpp`, and list `IntersectLine`/`IntersectLineNode` among Shogo Linux symbols. This supports those names and a likely neighboring source family, but does not prove exact original path or TU membership.
- TU/path ownership remains unresolved. `FullIntersectLine.cpp` has its own `C:\proj\DE\Common\World\FullIntersectLine.cpp` attribution; Shogo Mac VisitPVS interpolation is low/conflicting for these walkers, and the Server atlas interpolation associates them with an implausible `lasm.cpp` location. The private candidate is therefore deliberately not registered or tuned to either attribution. Parent owns final headers, ABI, and TU registration.
