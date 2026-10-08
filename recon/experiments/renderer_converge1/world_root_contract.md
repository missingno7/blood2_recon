# Renderer queue discriminator evidence

Scope: `recon/renderer/d3d/d3d_worldmodel_queues.cpp`; canonical source identity `9a6b0225bac062b53f8d705cd205c82e550684fdb5ee5522b717e41a5200059c`.

## B2.0 and B2.1 native corroboration

Static PE disassembly of `assets/b2.0/d3d.ren` and `assets/b2.1/d3d.ren` gives identical bytes at all listed ranges:

- Wrapper `0x35fa0`, 20 bytes: SHA-256 `efd2720dfe451f7f042ecc81a4f3a307f6562bb4cc4e7df3f7d0ec544f33bd4f`.
- Translucent list walker `0x32d40`, 2,655 bytes: SHA-256 `3bf6bd5f42c9b3f2ac1666b710436b586b388176675d5dd3d16d19d1f0a76cc4`.
- Queue-flush caller `0x29d80`, 139 bytes: SHA-256 `b25350568652ff9291432b6784cd7f9b0e6897ddafc36447fc17e756854a596b`.
- Solid-worldmodel phase `0x35110`, 3,713 bytes: SHA-256 `73967cf00ab86d71cd239041209b4f27b47bf6c6c4fe273bdff65495b29c6dd4`.
- Translucent tree routine `0x337a0`, 6,511 bytes: SHA-256 `47875180fac9118853f8e0888081ac072eb8f611854e3d4af40e1a61d2044c3f`.

The flush caller directly calls `0x35fa0` after the line-systems call and state reset, then performs another reset before sprites. Static callgraph: `0x29d80 -> 0x35fa0 -> 0x32d40`; the walker calls the tree routine at `0x337a0` once per model.

The wrapper loads EAX with the translucent sentinel and EDX with `1`, pushes the caller's ESI, then calls the walker. The walker overwrites EAX/EDX before reading the sentinel from globals and has no read of the incoming stack word. The direct call from the walker to the tree routine sets EAX to `object->world->original->root` via offsets `+0x128`, `+4`, `+0x44`, then calls with no stack push. The tree routine saves EAX on entry and uses that saved value as its root; EDX is overwritten by a local address before any input use. This is evidence for a live Node* register-entry contract at the tree boundary, not for list/mode formals at the outer walker.

The solid-worldmodel entry `0x35110` is itself a no-argument body that walks its global sentinel; its call targets are `0x196e0`, `0x19760`, and `0x41450`, with no generic list/mode callee.

## Related-source clues

AVP2 reconstruction `assets/external/gh_avp2_recon/src/d3dren/sys/d3d/drawworldmodel.cpp` has no-argument solid/translucent phase functions and explicit per-object callbacks. Jupiter `.../render_a/src/sys/d3d/drawworldmodel.cpp` uses `ViewParams`/`LTObject*` callbacks and later `ViewParams`/`ObjectDrawList` phase arguments. These later-generation interfaces do not establish a B2.1 list/mode helper signature.

## Candidate experiment

Whole-TU `private-helper-linkage` candidate marks `ours_DrawTranslucentWorldModelsList` static; it is falsified because the effective output is unchanged. Search receipt: `recon/results/20261008T040300177500Z-renderer-converge-1-61534141a47c.json`; candidate patch SHA-256 `b8e55fac38cd89354caa2227e8a836e106d6000a79043664b9cb30d5424a56e5`. Both `d3d.ren` and `d3d.ren@sdk24.2a` report 2 unchanged functions, 0 new/retained strict claims in this TU, 0 improved non-strict, 0 regressions, 0 protected failures, and no binding conflicts. Wrapper remains 11/12 unmasked bytes different (first difference 1); walker remains 2031/2136 bytes different from offset 6 in retail and 2060/2124 from offset 0 in SDK. No winner; promotion gate not run.

## Handoff

The fixed-TU lane found no defensible signature/body correction. The live Node* register-entry and source split are a shared ABI/TU ownership question. Root owns any reviewed cluster consolidation and manifest relocation; no custom ABI, fake formal, assembly, or source move was attempted here.
