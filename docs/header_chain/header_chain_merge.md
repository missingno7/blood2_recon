# Header-chain merge measurement and zero-loss subset

OURS: experimental analysis, experiment names and source-context interpretations. Only EXACT_MATCH and FUNCTION_MATCH_STRICT count. No promotion or accepted-state publication.

**A measured zero-canonical-loss strict gain exists:** `zero-loss.patch` retains the debug-evidenced HNode::Load body and the independently neutral Mac GetReadPos correction. It adds **2 strict rows, 2 distinct native RVAs and 327 native bytes**, one HNode::Load in each engine image. All eight images are freshly built; every canonical strict rank/RVA/extent, NOT_LINKED/IGNORED fact, previously verified vtable and conflict set is retained. The strict gain comes from HNode::Load; the accessor is neutral.

**The broad merged header state remains unsafe.** The retained `Mbest` has 39 canonical-relative strict-row gains and 41 losses (net -2 rows), with four formerly verified vtables no longer fully verified and ten inherited NOT_LINKED/IGNORED locator/extent changes. No loss is waived by a strict duplicate at the same RVA. `merge.patch` is an experimental handoff, not an acceptable promotion.

Canonical is a fresh private archive of read-only `D:/Prog/blood2_recon` HEAD `da58e3382b0a0b31bb79fa0310bf21b484f17669`. M0 is worktree commit `24174ab2`. The old lane comparator was `f08ac162`; it predates the promoted d3d polygrid rows. Fresh canonical d3d is **352 / 282 / 179168**, so this merge has no renderer gain over canonical.

## State definitions and measurement validity

* `M0`: exactly the supplied source. Engine compilation fails: missing ftserv.h in both images and ftclient.h in Client. Partial engine results below are marked `FAILED / raw`; they are not a complete M0 strict measurement. All eight image builds were attempted; the renderer and driver suites succeeded.
* `M0r5`: M0 plus the required r5 ftclient.h/ftserv.h pair. This extra control separates the missing-header prerequisite from movement effects.
* `M1`: M0 plus r5 headers and the complete r2 moveobject.h proposal, as requested.
* `M2`: M1 plus r1 packet GetReadPos correction. Complete normalized status equals M1 in every image.
* `M3`: M2 minus r4 serverde_impl stringmgr include and minus the r6 game_serialize local reorder. The first removal recovers three Server rows; the second is a falsified repair and leaves its three-byte residue.
* `Mbest`: M2 minus only the competing r4 serverde_impl include. The r6 debug-supported reorder is retained, since removing it did not help. This is the source left in the worktree.
* `Sfinal`: canonical plus the HNode::Load body hunk and the pointer accessor correction. All other canonical source and headers remain byte-identical. `Srepro` applies its exported patch to a fresh canonical archive and rebuilds all eight images.
* `Mrepro`, when present, applies the exported source-only broad patch to a fresh canonical archive and rebuilds all eight images.

Selection: minimize canonical strict/protected failures, then prefer more strict rows/RVAs and native bytes. Mbest beats M0r5 by one strict Client row and 2599 distinct native bytes at the same 41 canonical losses. This is the best measured broad combination, not a proof that every possible source subset has been exhausted.

All builds use explicit --root; suites and compiler processes run sequentially with the normal machine compile cap. Only private candidate roots receive generated objects/statuses. The verifier, manifests, accepted state, provenance index, native images and compiler inputs are unchanged. Counts of bytes are deduplicated by native RVA within each image; object rows remain independently protected.

## All eight images per requested state

Each strict cell is rows / distinct RVAs / distinct-RVA bytes. +g/-l are separate canonical-relative sets, not net differences. Vtables are fully verified / emitted tables. Canonical bytes changed through the earlier polygrid promotion are included.

| State / image | Strict rows / RVAs / bytes | +rows / -rows | +RVAs / -RVAs | +RVA bytes / -RVA bytes | Vtables | Build |
|---|---:|---:|---:|---:|---:|---|
| [canonical](../candidates/hc-merge/canonical/all-status.json) / Server.dll | 1650 / 1485 / 176554 | 0 / 0 | 0 / 0 | 0 / 0 | 25 / 43 | PASS |
| [canonical](../candidates/hc-merge/canonical/all-status.json) / Client.exe | 2239 / 2089 / 333034 | 0 / 0 | 0 / 0 | 0 / 0 | 28 / 55 | PASS |
| [canonical](../candidates/hc-merge/canonical/all-status.json) / d3d.ren | 352 / 282 / 179168 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | PASS |
| [canonical](../candidates/hc-merge/canonical/all-status.json) / soft.ren | 154 / 148 / 29504 | 0 / 0 | 0 / 0 | 0 / 0 | 7 / 8 | PASS |
| [canonical](../candidates/hc-merge/canonical/all-status.json) / d3d.ren@sdk24.2a | 247 / 229 / 74192 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | PASS |
| [canonical](../candidates/hc-merge/canonical/all-status.json) / soft.ren@sdk24.2a | 139 / 135 / 25952 | 0 / 0 | 0 / 0 | 0 / 0 | 7 / 8 | PASS |
| [canonical](../candidates/hc-merge/canonical/all-status.json) / softsnd.dll | 182 / 176 / 21254 | 0 / 0 | 0 / 0 | 0 / 0 | 6 / 8 | PASS |
| [canonical](../candidates/hc-merge/canonical/all-status.json) / ima.dll | 90 / 80 / 6895 | 0 / 0 | 0 / 0 | 0 / 0 | 2 / 2 | PASS |
| [M0](../candidates/hc-merge/M0/all-status.json) / Server.dll | 1619 / 1461 / 173647 | incomplete | incomplete | incomplete | 24 / 43 | FAILED / raw |
| [M0](../candidates/hc-merge/M0/all-status.json) / Client.exe | 2215 / 2069 / 328314 | incomplete | incomplete | incomplete | 26 / 55 | FAILED / raw |
| [M0](../candidates/hc-merge/M0/all-status.json) / d3d.ren | 352 / 282 / 179168 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | PASS |
| [M0](../candidates/hc-merge/M0/all-status.json) / soft.ren | 154 / 148 / 29504 | 0 / 0 | 0 / 0 | 0 / 0 | 7 / 8 | PASS |
| [M0](../candidates/hc-merge/M0/all-status.json) / d3d.ren@sdk24.2a | 247 / 229 / 74192 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | PASS |
| [M0](../candidates/hc-merge/M0/all-status.json) / soft.ren@sdk24.2a | 139 / 135 / 25952 | 0 / 0 | 0 / 0 | 0 / 0 | 7 / 8 | PASS |
| [M0](../candidates/hc-merge/M0/all-status.json) / softsnd.dll | 182 / 176 / 21254 | 0 / 0 | 0 / 0 | 0 / 0 | 6 / 8 | PASS |
| [M0](../candidates/hc-merge/M0/all-status.json) / ima.dll | 90 / 80 / 6895 | 0 / 0 | 0 / 0 | 0 / 0 | 2 / 2 | PASS |
| [M0r5](../candidates/hc-merge/M0r5/all-status.json) / Server.dll | 1645 / 1480 / 175228 | 10 / 15 | 9 / 14 | 2673 / 3999 | 24 / 43 | PASS |
| [M0r5](../candidates/hc-merge/M0r5/all-status.json) / Client.exe | 2241 / 2091 / 330954 | 28 / 26 | 22 / 20 | 10336 / 12416 | 26 / 55 | PASS |
| [M0r5](../candidates/hc-merge/M0r5/all-status.json) / d3d.ren | 352 / 282 / 179168 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | PASS |
| [M0r5](../candidates/hc-merge/M0r5/all-status.json) / soft.ren | 154 / 148 / 29504 | 0 / 0 | 0 / 0 | 0 / 0 | 7 / 8 | PASS |
| [M0r5](../candidates/hc-merge/M0r5/all-status.json) / d3d.ren@sdk24.2a | 247 / 229 / 74192 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | PASS |
| [M0r5](../candidates/hc-merge/M0r5/all-status.json) / soft.ren@sdk24.2a | 139 / 135 / 25952 | 0 / 0 | 0 / 0 | 0 / 0 | 7 / 8 | PASS |
| [M0r5](../candidates/hc-merge/M0r5/all-status.json) / softsnd.dll | 182 / 176 / 21254 | 0 / 0 | 0 / 0 | 0 / 0 | 6 / 8 | PASS |
| [M0r5](../candidates/hc-merge/M0r5/all-status.json) / ima.dll | 90 / 80 / 6895 | 0 / 0 | 0 / 0 | 0 / 0 | 2 / 2 | PASS |
| [M1](../candidates/hc-merge/M1/all-status.json) / Server.dll | 1642 / 1477 / 174364 | 9 / 17 | 8 / 16 | 2028 / 4218 | 24 / 43 | PASS |
| [M1](../candidates/hc-merge/M1/all-status.json) / Client.exe | 2242 / 2092 / 333626 | 29 / 26 | 23 / 20 | 13008 / 12416 | 26 / 55 | PASS |
| [M1](../candidates/hc-merge/M1/all-status.json) / d3d.ren | 352 / 282 / 179168 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | PASS |
| [M1](../candidates/hc-merge/M1/all-status.json) / soft.ren | 154 / 148 / 29504 | 0 / 0 | 0 / 0 | 0 / 0 | 7 / 8 | PASS |
| [M1](../candidates/hc-merge/M1/all-status.json) / d3d.ren@sdk24.2a | 247 / 229 / 74192 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | PASS |
| [M1](../candidates/hc-merge/M1/all-status.json) / soft.ren@sdk24.2a | 139 / 135 / 25952 | 0 / 0 | 0 / 0 | 0 / 0 | 7 / 8 | PASS |
| [M1](../candidates/hc-merge/M1/all-status.json) / softsnd.dll | 182 / 176 / 21254 | 0 / 0 | 0 / 0 | 0 / 0 | 6 / 8 | PASS |
| [M1](../candidates/hc-merge/M1/all-status.json) / ima.dll | 90 / 80 / 6895 | 0 / 0 | 0 / 0 | 0 / 0 | 2 / 2 | PASS |
| [M2](../candidates/hc-merge/M2/all-status.json) / Server.dll | 1642 / 1477 / 174364 | 9 / 17 | 8 / 16 | 2028 / 4218 | 24 / 43 | PASS |
| [M2](../candidates/hc-merge/M2/all-status.json) / Client.exe | 2242 / 2092 / 333626 | 29 / 26 | 23 / 20 | 13008 / 12416 | 26 / 55 | PASS |
| [M2](../candidates/hc-merge/M2/all-status.json) / d3d.ren | 352 / 282 / 179168 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | PASS |
| [M2](../candidates/hc-merge/M2/all-status.json) / soft.ren | 154 / 148 / 29504 | 0 / 0 | 0 / 0 | 0 / 0 | 7 / 8 | PASS |
| [M2](../candidates/hc-merge/M2/all-status.json) / d3d.ren@sdk24.2a | 247 / 229 / 74192 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | PASS |
| [M2](../candidates/hc-merge/M2/all-status.json) / soft.ren@sdk24.2a | 139 / 135 / 25952 | 0 / 0 | 0 / 0 | 0 / 0 | 7 / 8 | PASS |
| [M2](../candidates/hc-merge/M2/all-status.json) / softsnd.dll | 182 / 176 / 21254 | 0 / 0 | 0 / 0 | 0 / 0 | 6 / 8 | PASS |
| [M2](../candidates/hc-merge/M2/all-status.json) / ima.dll | 90 / 80 / 6895 | 0 / 0 | 0 / 0 | 0 / 0 | 2 / 2 | PASS |
| [M3](../candidates/hc-merge/M3/all-status.json) / Server.dll | 1645 / 1480 / 175155 | 10 / 15 | 9 / 14 | 2673 / 4072 | 24 / 43 | PASS |
| [M3](../candidates/hc-merge/M3/all-status.json) / Client.exe | 2242 / 2092 / 333626 | 29 / 26 | 23 / 20 | 13008 / 12416 | 26 / 55 | PASS |
| [M3](../candidates/hc-merge/M3/all-status.json) / d3d.ren | 352 / 282 / 179168 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | PASS |
| [M3](../candidates/hc-merge/M3/all-status.json) / soft.ren | 154 / 148 / 29504 | 0 / 0 | 0 / 0 | 0 / 0 | 7 / 8 | PASS |
| [M3](../candidates/hc-merge/M3/all-status.json) / d3d.ren@sdk24.2a | 247 / 229 / 74192 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | PASS |
| [M3](../candidates/hc-merge/M3/all-status.json) / soft.ren@sdk24.2a | 139 / 135 / 25952 | 0 / 0 | 0 / 0 | 0 / 0 | 7 / 8 | PASS |
| [M3](../candidates/hc-merge/M3/all-status.json) / softsnd.dll | 182 / 176 / 21254 | 0 / 0 | 0 / 0 | 0 / 0 | 6 / 8 | PASS |
| [M3](../candidates/hc-merge/M3/all-status.json) / ima.dll | 90 / 80 / 6895 | 0 / 0 | 0 / 0 | 0 / 0 | 2 / 2 | PASS |
| [Mbest](../candidates/hc-merge/Mbest/all-status.json) / Server.dll | 1645 / 1480 / 175155 | 10 / 15 | 9 / 14 | 2673 / 4072 | 24 / 43 | PASS |
| [Mbest](../candidates/hc-merge/Mbest/all-status.json) / Client.exe | 2242 / 2092 / 333626 | 29 / 26 | 23 / 20 | 13008 / 12416 | 26 / 55 | PASS |
| [Mbest](../candidates/hc-merge/Mbest/all-status.json) / d3d.ren | 352 / 282 / 179168 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | PASS |
| [Mbest](../candidates/hc-merge/Mbest/all-status.json) / soft.ren | 154 / 148 / 29504 | 0 / 0 | 0 / 0 | 0 / 0 | 7 / 8 | PASS |
| [Mbest](../candidates/hc-merge/Mbest/all-status.json) / d3d.ren@sdk24.2a | 247 / 229 / 74192 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | PASS |
| [Mbest](../candidates/hc-merge/Mbest/all-status.json) / soft.ren@sdk24.2a | 139 / 135 / 25952 | 0 / 0 | 0 / 0 | 0 / 0 | 7 / 8 | PASS |
| [Mbest](../candidates/hc-merge/Mbest/all-status.json) / softsnd.dll | 182 / 176 / 21254 | 0 / 0 | 0 / 0 | 0 / 0 | 6 / 8 | PASS |
| [Mbest](../candidates/hc-merge/Mbest/all-status.json) / ima.dll | 90 / 80 / 6895 | 0 / 0 | 0 / 0 | 0 / 0 | 2 / 2 | PASS |
| [Sfinal](../candidates/hc-merge/Sfinal/all-status.json) / Server.dll | 1651 / 1486 / 176689 | 1 / 0 | 1 / 0 | 135 / 0 | 25 / 43 | PASS |
| [Sfinal](../candidates/hc-merge/Sfinal/all-status.json) / Client.exe | 2240 / 2090 / 333226 | 1 / 0 | 1 / 0 | 192 / 0 | 28 / 55 | PASS |
| [Sfinal](../candidates/hc-merge/Sfinal/all-status.json) / d3d.ren | 352 / 282 / 179168 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | PASS |
| [Sfinal](../candidates/hc-merge/Sfinal/all-status.json) / soft.ren | 154 / 148 / 29504 | 0 / 0 | 0 / 0 | 0 / 0 | 7 / 8 | PASS |
| [Sfinal](../candidates/hc-merge/Sfinal/all-status.json) / d3d.ren@sdk24.2a | 247 / 229 / 74192 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | PASS |
| [Sfinal](../candidates/hc-merge/Sfinal/all-status.json) / soft.ren@sdk24.2a | 139 / 135 / 25952 | 0 / 0 | 0 / 0 | 0 / 0 | 7 / 8 | PASS |
| [Sfinal](../candidates/hc-merge/Sfinal/all-status.json) / softsnd.dll | 182 / 176 / 21254 | 0 / 0 | 0 / 0 | 0 / 0 | 6 / 8 | PASS |
| [Sfinal](../candidates/hc-merge/Sfinal/all-status.json) / ima.dll | 90 / 80 / 6895 | 0 / 0 | 0 / 0 | 0 / 0 | 2 / 2 | PASS |
| [Srepro](../candidates/hc-merge/Srepro/all-status.json) / Server.dll | 1651 / 1486 / 176689 | 1 / 0 | 1 / 0 | 135 / 0 | 25 / 43 | PASS |
| [Srepro](../candidates/hc-merge/Srepro/all-status.json) / Client.exe | 2240 / 2090 / 333226 | 1 / 0 | 1 / 0 | 192 / 0 | 28 / 55 | PASS |
| [Srepro](../candidates/hc-merge/Srepro/all-status.json) / d3d.ren | 352 / 282 / 179168 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | PASS |
| [Srepro](../candidates/hc-merge/Srepro/all-status.json) / soft.ren | 154 / 148 / 29504 | 0 / 0 | 0 / 0 | 0 / 0 | 7 / 8 | PASS |
| [Srepro](../candidates/hc-merge/Srepro/all-status.json) / d3d.ren@sdk24.2a | 247 / 229 / 74192 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | PASS |
| [Srepro](../candidates/hc-merge/Srepro/all-status.json) / soft.ren@sdk24.2a | 139 / 135 / 25952 | 0 / 0 | 0 / 0 | 0 / 0 | 7 / 8 | PASS |
| [Srepro](../candidates/hc-merge/Srepro/all-status.json) / softsnd.dll | 182 / 176 / 21254 | 0 / 0 | 0 / 0 | 0 / 0 | 6 / 8 | PASS |
| [Srepro](../candidates/hc-merge/Srepro/all-status.json) / ima.dll | 90 / 80 / 6895 | 0 / 0 | 0 / 0 | 0 / 0 | 2 / 2 | PASS |
| [Mrepro](../candidates/hc-merge/Mrepro/all-status.json) / Server.dll | 1645 / 1480 / 175155 | 10 / 15 | 9 / 14 | 2673 / 4072 | 24 / 43 | PASS |
| [Mrepro](../candidates/hc-merge/Mrepro/all-status.json) / Client.exe | 2242 / 2092 / 333626 | 29 / 26 | 23 / 20 | 13008 / 12416 | 26 / 55 | PASS |
| [Mrepro](../candidates/hc-merge/Mrepro/all-status.json) / d3d.ren | 352 / 282 / 179168 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | PASS |
| [Mrepro](../candidates/hc-merge/Mrepro/all-status.json) / soft.ren | 154 / 148 / 29504 | 0 / 0 | 0 / 0 | 0 / 0 | 7 / 8 | PASS |
| [Mrepro](../candidates/hc-merge/Mrepro/all-status.json) / d3d.ren@sdk24.2a | 247 / 229 / 74192 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | PASS |
| [Mrepro](../candidates/hc-merge/Mrepro/all-status.json) / soft.ren@sdk24.2a | 139 / 135 / 25952 | 0 / 0 | 0 / 0 | 0 / 0 | 7 / 8 | PASS |
| [Mrepro](../candidates/hc-merge/Mrepro/all-status.json) / softsnd.dll | 182 / 176 / 21254 | 0 / 0 | 0 / 0 | 0 / 0 | 6 / 8 | PASS |
| [Mrepro](../candidates/hc-merge/Mrepro/all-status.json) / ima.dll | 90 / 80 / 6895 | 0 / 0 | 0 / 0 | 0 / 0 | 2 / 2 | PASS |

The failed M0 engine counts omit the uncompiled transfer objects; comparisons of those raw partial outputs are quarantined diagnostics in M0/vs-canonical.json. No missing row from this failed suite is represented as a complete build result.

## Per-object facts

Cells are strict rows / object-local distinct RVAs / object-local distinct-RVA bytes. Object byte/RVA columns must not be summed across objects, because COMDATs overlap. Only objects whose strict sets or totals differ in at least one requested state are listed. Full exact symbol changes are in each state’s vs-canonical.json; source hashes, objects and first differences are retained alongside it.

### Server.dll

| Object | canonical | M0 | M0r5 | M1 | M2 | Mbest | Sfinal |
|---|---:|---:|---:|---:|---:|---:|---:|
| `Huffman.obj` | 22 / 22 / 1800 | 23 / 23 / 1935 † | 23 / 23 / 1935 | 23 / 23 / 1935 | 23 / 23 / 1935 | 23 / 23 / 1935 | 23 / 23 / 1935 |
| `MoveObject.obj` | 32 / 32 / 10313 | 31 / 31 / 9999 † | 31 / 31 / 9999 | 32 / 32 / 10313 | 32 / 32 / 10313 | 32 / 32 / 10313 | 32 / 32 / 10313 |
| `NetMgr.obj` | 82 / 75 / 9009 | 83 / 76 / 9027 † | 83 / 76 / 9027 | 83 / 76 / 9027 | 83 / 76 / 9027 | 83 / 76 / 9027 | 82 / 75 / 9009 |
| `S_Net.obj` | 33 / 33 / 4860 | 32 / 32 / 4744 † | 32 / 32 / 4744 | 32 / 32 / 4744 | 32 / 32 / 4744 | 32 / 32 / 4744 | 33 / 33 / 4860 |
| `collision.obj` | 29 / 29 / 5135 | 29 / 29 / 5427 † | 29 / 29 / 5427 | 29 / 29 / 5427 | 29 / 29 / 5427 | 29 / 29 / 5427 | 29 / 29 / 5135 |
| `de_mainworld.obj` | 26 / 26 / 8109 | 22 / 22 / 6923 † | 22 / 22 / 6923 | 22 / 22 / 6923 | 22 / 22 / 6923 | 22 / 22 / 6923 | 26 / 26 / 8109 |
| `de_objects.obj` | 18 / 18 / 2041 | 17 / 17 / 1617 † | 17 / 17 / 1617 | 17 / 17 / 1617 | 17 / 17 / 1617 | 17 / 17 / 1617 | 18 / 18 / 2041 |
| `ftserv.obj` | 27 / 27 / 2243 | 0 / 0 / 0 † | 26 / 26 / 2081 | 26 / 26 / 2081 | 26 / 26 / 2081 | 26 / 26 / 2081 | 27 / 27 / 2243 |
| `game_serialize.obj` | 16 / 16 / 5848 | 16 / 16 / 5848 † | 16 / 16 / 5848 | 15 / 15 / 5461 | 15 / 15 / 5461 | 15 / 15 / 5461 | 16 / 16 / 5848 |
| `impl_common.obj` | 72 / 72 / 8828 | 71 / 71 / 8334 † | 71 / 71 / 8334 | 71 / 71 / 8334 | 71 / 71 / 8334 | 71 / 71 / 8334 | 72 / 72 / 8828 |
| `intersect_line.obj` | 2 / 2 / 673 | 1 / 1 / 403 † | 1 / 1 / 403 | 1 / 1 / 403 | 1 / 1 / 403 | 1 / 1 / 403 | 2 / 2 / 673 |
| `model_construct.obj` | 30 / 30 / 6080 | 30 / 30 / 6175 † | 30 / 30 / 6175 | 30 / 30 / 6175 | 30 / 30 / 6175 | 30 / 30 / 6175 | 30 / 30 / 6080 |
| `motion.obj` | 0 / 0 / 0 | 1 / 1 / 58 † | 1 / 1 / 58 | 1 / 1 / 58 | 1 / 1 / 58 | 1 / 1 / 58 | 0 / 0 / 0 |
| `serverde_impl.obj` | 219 / 218 / 17794 | 221 / 220 / 18826 † | 221 / 220 / 18826 | 218 / 217 / 18035 | 218 / 217 / 18035 | 221 / 220 / 18826 | 219 / 218 / 17794 |
| `tcpdriver.obj` | 49 / 49 / 8103 | 48 / 48 / 7839 † | 48 / 48 / 7839 | 48 / 48 / 7839 | 48 / 48 / 7839 | 48 / 48 / 7839 | 49 / 49 / 8103 |
| `visit_pvs.obj` | 7 / 7 / 861 | 8 / 8 / 991 † | 8 / 8 / 991 | 8 / 8 / 991 | 8 / 8 / 991 | 8 / 8 / 991 | 7 / 7 / 861 |

### Client.exe

| Object | canonical | M0 | M0r5 | M1 | M2 | Mbest | Sfinal |
|---|---:|---:|---:|---:|---:|---:|---:|
| `C_Util.obj` | 33 / 33 / 3776 | 34 / 34 / 4464 † | 34 / 34 / 4464 | 34 / 34 / 4464 | 34 / 34 / 4464 | 34 / 34 / 4464 | 33 / 33 / 3776 |
| `Huffman.obj` | 16 / 16 / 1872 | 18 / 18 / 2336 † | 18 / 18 / 2336 | 18 / 18 / 2336 | 18 / 18 / 2336 | 18 / 18 / 2336 | 17 / 17 / 2064 |
| `MoveObject.obj` | 30 / 30 / 8560 | 29 / 29 / 6864 † | 29 / 29 / 6864 | 29 / 29 / 6864 | 29 / 29 / 6864 | 29 / 29 / 6864 | 30 / 30 / 8560 |
| `NetMgr.obj` | 65 / 62 / 9984 | 66 / 63 / 11136 † | 66 / 63 / 11136 | 66 / 63 / 11136 | 66 / 63 / 11136 | 66 / 63 / 11136 | 65 / 62 / 9984 |
| `Packet.obj` | 20 / 20 / 1472 | 19 / 19 / 1120 † | 19 / 19 / 1120 | 19 / 19 / 1120 | 19 / 19 / 1120 | 19 / 19 / 1120 | 20 / 20 / 1472 |
| `S_Net.obj` | 21 / 21 / 3104 | 20 / 20 / 2640 † | 20 / 20 / 2640 | 20 / 20 / 2640 | 20 / 20 / 2640 | 20 / 20 / 2640 | 21 / 21 / 3104 |
| `ServerMgr.obj` | 63 / 63 / 13888 | 67 / 67 / 15200 † | 67 / 67 / 15200 | 67 / 67 / 15200 | 67 / 67 / 15200 | 67 / 67 / 15200 | 63 / 63 / 13888 |
| `clientde_impl.obj` | 210 / 209 / 22288 | 212 / 211 / 22368 † | 212 / 211 / 22368 | 212 / 211 / 22368 | 212 / 211 / 22368 | 212 / 211 / 22368 | 210 / 209 / 22288 |
| `clmessagehelper.obj` | 7 / 7 / 1600 | 6 / 6 / 1008 † | 6 / 6 / 1008 | 6 / 6 / 1008 | 6 / 6 / 1008 | 6 / 6 / 1008 | 7 / 7 / 1600 |
| `collision.obj` | 28 / 28 / 7728 | 27 / 27 / 7088 † | 27 / 27 / 7088 | 27 / 27 / 7088 | 27 / 27 / 7088 | 27 / 27 / 7088 | 28 / 28 / 7728 |
| `de_mainworld.obj` | 28 / 28 / 10640 | 26 / 26 / 9472 † | 26 / 26 / 9472 | 26 / 26 / 9472 | 26 / 26 / 9472 | 26 / 26 / 9472 | 28 / 28 / 10640 |
| `de_objects.obj` | 14 / 14 / 3088 | 12 / 12 / 1152 † | 12 / 12 / 1152 | 12 / 12 / 1152 | 12 / 12 / 1152 | 12 / 12 / 1152 | 14 / 14 / 3088 |
| `effects.obj` | 9 / 9 / 480 | 9 / 9 / 528 † | 9 / 9 / 528 | 9 / 9 / 528 | 9 / 9 / 528 | 9 / 9 / 528 | 9 / 9 / 480 |
| `ftclient.obj` | 8 / 8 / 800 | 0 / 0 / 0 † | 8 / 8 / 800 | 8 / 8 / 800 | 8 / 8 / 800 | 8 / 8 / 800 | 8 / 8 / 800 |
| `ftserv.obj` | 17 / 17 / 2448 | 0 / 0 / 0 † | 18 / 18 / 2640 | 18 / 18 / 2640 | 18 / 18 / 2640 | 18 / 18 / 2640 | 17 / 17 / 2448 |
| `geomroutines_includes.obj` | 0 / 0 / 0 | 1 / 1 / 576 † | 1 / 1 / 576 | 1 / 1 / 576 | 1 / 1 / 576 | 1 / 1 / 576 | 0 / 0 / 0 |
| `impl_common.obj` | 52 / 52 / 11520 | 54 / 54 / 11360 † | 54 / 54 / 11360 | 54 / 54 / 11360 | 54 / 54 / 11360 | 54 / 54 / 11360 | 52 / 52 / 11520 |
| `lmessage.obj` | 32 / 32 / 6432 | 29 / 29 / 5184 † | 29 / 29 / 5184 | 29 / 29 / 5184 | 29 / 29 / 5184 | 29 / 29 / 5184 | 32 / 32 / 6432 |
| `model_construct.obj` | 30 / 30 / 7840 | 29 / 29 / 7120 † | 29 / 29 / 7120 | 29 / 29 / 7120 | 29 / 29 / 7120 | 29 / 29 / 7120 | 30 / 30 / 7840 |
| `s_client.obj` | 38 / 38 / 8944 | 38 / 38 / 10944 † | 38 / 38 / 10944 | 38 / 38 / 10944 | 38 / 38 / 10944 | 38 / 38 / 10944 | 38 / 38 / 8944 |
| `serverde_impl.obj` | 202 / 201 / 22304 | 203 / 202 / 22016 † | 203 / 202 / 22016 | 204 / 203 / 24688 | 204 / 203 / 24688 | 204 / 203 / 24688 | 202 / 201 / 22304 |
| `streamsim.obj` | 21 / 20 / 1456 | 22 / 21 / 1744 † | 22 / 21 / 1744 | 22 / 21 / 1744 | 22 / 21 / 1744 | 22 / 21 / 1744 | 21 / 20 / 1456 |
| `tcpdriver.obj` | 42 / 42 / 8960 | 41 / 41 / 8672 † | 41 / 41 / 8672 | 41 / 41 / 8672 | 41 / 41 / 8672 | 41 / 41 / 8672 | 42 / 42 / 8960 |

† Raw objects from a failed engine suite, not a valid complete M0 comparison.

## Cross-lane interactions and controls

M0+r5 preserves every expected strict fact from R1/R3/R4/R5/R6/R7. Its sole missing R2 final row is Server FindObjectsInMovement, which depended on the r2 header.

| Controlled combination | Result |
|---|---|
| M0r5 → M1: add complete r2 movement header | +Server FindObjectsInMovement; +Client si_GetAttachedModelNodeTransform; -Server si_AnyPointsOnFrontside, si_AnyPointsOnBackside, si_GetAttachedModelNodeTransform, sm_RestoreNextObject. Exactly four lost strict rows. |
| M1 → M2: add r1 pointer accessor | Every complete normalized status unchanged in all eight images. |
| M2 → M3: remove competing R4 include | All three serverde_impl Server rows restored; no M2 strict or protected loss. The R2 header and R4 include are individually successful but interfere when composed. |
| M2 → M3: revert R6 packet/array local order | sm_RestoreNextObject stays UNPROVEN, extent 387, three bytes at +0x117. This falsifies the local-order-only repair under the r2 header. Mbest keeps the R6 winner. |
| R2 exported API only (M4-api) | 43 canonical strict failures. Rejected. |
| R2 in-class Setup only (M5-setup) | 43 canonical strict failures. Rejected. |

The whole-image M0r5→M1 control identifies the precise shared-header combination, rather than assuming the lane deltas add. Source snapshots hold the complete header/TU inputs. Mbest’s lane-interactions.json retains all expected lane facts except the reintroduced R6 sm_RestoreNextObject loss. No additional lane recovery is silently lost.

## Zero-loss search and falsifiers

The successful subset is a literal selection of existing evidence-backed changes: the debug 0x2338d recursive-result/success-arm form in HNode::Load, plus the Mac 0x3fd3c pointer-return accessor. No new TU guard, declaration padding, forced object, invented assembly, filler or verifier change was introduced. Existing canonical guards are not broadened or weakened by this subset.

| Trial | Family / prediction | Result / falsifier |
|---|---|---|
| Sscreen | All changed cpp files under canonical shared headers | 38 distinct TU compile failures; incomplete binding graph. No gain accepted from this failed screen. |
| S1 | Restore failed/protected-loss TUs to canonical | All eight build and every canonical fact retained, but no strict gain. |
| S2 | HNode::Load and debug model-geometry body only | Complete engine +2 rows, no canonical/protected loss. Model body adds no strict gain. |
| S3 | Re-add only compile-successful whole TUs after restoring missing dependencies | 18 canonical strict failures and 9 vtable losses; this distinguishes real byte regressions from the failed screen’s unresolved bindings. Whole Huffman is safe but adds no gain beyond Load. |
| S4 | Whole Huffman plus genuine client Decode visibility header | All eight build; 7 Client canonical losses and one protected metadata change. Reject header completion. |
| S5 | Independent R4 common include and R5 dword-index hunks, with Load/accessor | 3 canonical losses: Client SendToServer and both sm_AddOrQueueClientMessage copies. ci_FitPolyGrid gains but its TU loses SendToServer. Reject those two families. Accessor remains neutral. |
| Sfinal | Only successful body/accessor subset | Fresh all-eight strict gain, ZERO canonical loss of any protected kind. |
| Srepro | Apply zero-loss.patch to fresh canonical archive | Independent all-eight confirmation; see exact source equality and protection reports. |

Hypotheses/predictions/falsifiers and complete selected source sets are in experiments.json and the per-trial *-plan.json files. Failed or engine-only trials are explicitly not all-eight certificates; their retained non-engine status files are earlier cached diagnostic output and confer no trial proof. Sfinal and Srepro rebuild every image.

No tested completion of the broad base/manager/packet interface chain is a zero-loss win. The positive result is narrower: two strict body rows plus one neutral header correction. The search does not prove a global maximum over untested declaration families or TU-specific header contexts.

### Exact zero-loss gains

| Image / object / exact symbol | Canonical | Sfinal | Native RVA / strict size |
|---|---|---|---|
| Server.dll / `Huffman.obj` / `?Load@HNode@@QAEHPAVHuffman@@PAVDStream@@AAK@Z` | UNPROVEN / 133 | EXACT_MATCH | 0xe3b5 / 135 |
| Client.exe / `Huffman.obj` / `?Load@HNode@@QAEHPAVHuffman@@PAVDStream@@AAK@Z` | UNPROVEN / 176 | EXACT_MATCH | 0x274f0 / 192 |

## Exact remaining Mbest losses, grouped by TU

Each row is a protected canonical identity, even if another object proves the same RVA. The first difference is an unmasked native byte diagnostic at the canonical locator; it does not accept a weaker match. `absent` means no emitted row, not zero residue. Recorded compiler relations below are pinned to their original lane capture/source context; merged IDs must not be inferred by adding a uniform count.

### C_Util.obj

Owner R6. Recorded exact requirements: see the R6 relation appendix and its pinned lane report. The complete TU source/ancestry diagnosis is retained there.

| Image / exact symbol | Canonical RVA / size / class | Mbest class / extent | Unmasked differences / first |
|---|---|---|---|
| Client.exe / `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0x102c0 / 192 / EXACT_MATCH | absent / absent | absent / absent |

### MoveObject.obj

Owner R2. Recorded exact requirements: see the R2 relation appendix and its pinned lane report. The complete TU source/ancestry diagnosis is retained there.

| Image / exact symbol | Canonical RVA / size / class | Mbest class / extent | Unmasked differences / first |
|---|---|---|---|
| Client.exe / `?MaybeCollideWorldModel@@YAXPAUMoveState@@PAVDObject@@@Z` | 0x3de60 / 1696 / EXACT_MATCH | UNPROVEN / 1696 | 216 / 0xa6 |

### Packet.obj

Owner R1. Recorded exact requirements: see the R1 relation appendix and its pinned lane report. The complete TU source/ancestry diagnosis is retained there.

| Image / exact symbol | Canonical RVA / size / class | Mbest class / extent | Unmasked differences / first |
|---|---|---|---|
| Client.exe / `?WriteRaw@CPacket@@QAEXPAXG@Z` | 0x42ab0 / 352 / EXACT_MATCH | UNPROVEN / 352 | 3 / 0x93 |

### S_Net.obj

Owner R5. Recorded exact requirements: see the R5 relation appendix and its pinned lane report. The complete TU source/ancestry diagnosis is retained there.

| Image / exact symbol | Canonical RVA / size / class | Mbest class / extent | Unmasked differences / first |
|---|---|---|---|
| Server.dll / `?OnSoundUpdatePacket@@YAKPAVCServerMgr@@PAVCPacket@@PAUClient_t@@@Z` | 0x1e98d / 116 / EXACT_MATCH | UNPROVEN / 116 | 6 / 0x15 |
| Client.exe / `?sm_AddOrQueueClientMessage@@YAKPAVCServerMgr@@PAUClient_t@@EPAVCPacket@@K@Z` | 0x4aa10 / 464 / EXACT_MATCH | UNPROVEN / 464 | 325 / 0x15 |

### clientde_impl.obj

Owner R4. Recorded exact requirements: see the R4 relation appendix and its pinned lane report. The complete TU source/ancestry diagnosis is retained there.

| Image / exact symbol | Canonical RVA / size / class | Mbest class / extent | Unmasked differences / first |
|---|---|---|---|
| Client.exe / `?SendToServer@LTClientDE@@UAEKAAVLMessage@@EK@Z` | 0x60e0 / 464 / EXACT_MATCH | UNPROVEN / 464 | 3 / 0x79 |

### clmessagehelper.obj

Owner R1. Recorded exact requirements: see the R1 relation appendix and its pinned lane report. The complete TU source/ancestry diagnosis is retained there.

| Image / exact symbol | Canonical RVA / size / class | Mbest class / extent | Unmasked differences / first |
|---|---|---|---|
| Client.exe / `?WriteHStringArgList@CLMessageHelper@@UAEKPAVLMessageImpl@@HPAPAD@Z` | 0x11f70 / 592 / EXACT_MATCH | UNPROVEN / 592 | 1 / 0x175 |

### collision.obj

Owner R2. Recorded exact requirements: see the R2 relation appendix and its pinned lane report. The complete TU source/ancestry diagnosis is retained there.

| Image / exact symbol | Canonical RVA / size / class | Mbest class / extent | Unmasked differences / first |
|---|---|---|---|
| Server.dll / `?SimpleBoxBSPIntersect@@YAHPAUNode_t@@PAUPhysicsSphere@@@Z` | 0x2706 / 148 / EXACT_MATCH | UNPROVEN / 148 | 4 / 0x34 |
| Client.exe / `?DoInterObjectCollisionResponse@@YAXPAVSMoveAbstract@@PAVDObject@@1PAV?$_CVector@M@@M@Z` | 0x14cb0 / 640 / EXACT_MATCH | UNPROVEN / 640 | 72 / 0x20 |

### de_mainworld.obj

Owner R3. Recorded exact requirements: see the R3 relation appendix and its pinned lane report. The complete TU source/ancestry diagnosis is retained there.

| Image / exact symbol | Canonical RVA / size / class | Mbest class / extent | Unmasked differences / first |
|---|---|---|---|
| Server.dll / `?w_InitLightTableFromLightObjects@@YAXPAVDStream@@PAUWorldBsp_t@@PAULightTable_t@@@Z` | 0x73b1 / 654 / EXACT_MATCH | UNPROVEN / 658 | 407 / 0x51 |
| Server.dll / `?w_TransformWorldModel@@YAXPAUWorldModelInstance_t@@PAUDMatrix@@@Z` | 0x7b5d / 338 / EXACT_MATCH | UNPROVEN / 340 | 85 / 0x1d |
| Server.dll / `?MatVMul_3x3@@YAXPAV?$_CVector@M@@PAUDMatrix@@0@Z` | 0x7d0b / 83 / EXACT_MATCH | UNPROVEN / 83 | 12 / 0xe |
| Server.dll / `?w_GenerateTextureCoordinates@@YAXPAUWorldPoly_t@@@Z` | 0x7d5e / 111 / EXACT_MATCH | UNPROVEN / 111 | 2 / 0x9 |
| Client.exe / `?w_InitLightTableFromLightObjects@@YAXPAVDStream@@PAUWorldBsp_t@@PAULightTable_t@@@Z` | 0x1b380 / 1024 / EXACT_MATCH | UNPROVEN / 1024 | 15 / 0x152 |
| Client.exe / `?w_GenerateTextureCoordinates@@YAXPAUWorldPoly_t@@@Z` | 0x1c410 / 144 / EXACT_MATCH | UNPROVEN / 144 | 68 / 0x20 |

### de_objects.obj

Owner R3. Recorded exact requirements: see the R3 relation appendix and its pinned lane report. The complete TU source/ancestry diagnosis is retained there.

| Image / exact symbol | Canonical RVA / size / class | Mbest class / extent | Unmasked differences / first |
|---|---|---|---|
| Server.dll / `?obj_SetupWorldModelTransform@@YAXPAUWorldModelInstance_t@@@Z` | 0x838a / 424 / EXACT_MATCH | UNPROVEN / 428 | 237 / 0x9f |
| Client.exe / `?obj_SetupWorldModelTransform@@YAXPAUWorldModelInstance_t@@@Z` | 0x1ce10 / 1216 / EXACT_MATCH | UNPROVEN / 1232 | 933 / 0x3a |
| Client.exe / `?MatMul@@YAXPAUDMatrix@@00@Z` | 0x1d2d0 / 720 / EXACT_MATCH | UNPROVEN / 720 | 148 / 0x3 |

### effects.obj

Owner R3. Recorded exact requirements: see the R3 relation appendix and its pinned lane report. The complete TU source/ancestry diagnosis is retained there.

| Image / exact symbol | Canonical RVA / size / class | Mbest class / extent | Unmasked differences / first |
|---|---|---|---|
| Client.exe / `?Rotate_Init@@YAPAXPAUSurfaceData_t@@HPAPAD@Z` | 0x22d40 / 128 / EXACT_MATCH | UNPROVEN / 128 | 4 / 0x39 |

### ftserv.obj

Owner R5. Recorded exact requirements: see the R5 relation appendix and its pinned lane report. The complete TU source/ancestry diagnosis is retained there.

| Image / exact symbol | Canonical RVA / size / class | Mbest class / extent | Unmasked differences / first |
|---|---|---|---|
| Server.dll / `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0xb6dd / 162 / EXACT_MATCH | UNPROVEN / 162 | 3 / 0x33 |

### game_serialize.obj

Owner R6. Recorded exact requirements: see the R6 relation appendix and its pinned lane report. The complete TU source/ancestry diagnosis is retained there.

| Image / exact symbol | Canonical RVA / size / class | Mbest class / extent | Unmasked differences / first |
|---|---|---|---|
| Server.dll / `?sm_RestoreNextObject@@YAKPAVCServerMgr@@PAVDStream@@PAVDObject@@K@Z` | 0xdedc / 387 / EXACT_MATCH | UNPROVEN / 387 | 3 / 0x117 |

This is a reintroduced recovery, not an R6 final unresolved row. The combined ledger records event3393: `0x10000 | (0x40 XOR F(35919:FE:_pPacket)) < 0x10000 | (0x4c XOR F(35919:FE:_pPacket))`, F(i)=(i XOR (i>>16))&0xffff. R6’s className-before-packet source repaired the older context; r2 header composition reverses the native load order again. The old event/ID is capture-local, not a fresh merged trace. Both tested local orders leave the merged three-byte residue; a fresh genuine-context discriminator is required.

### impl_common.obj

Owner R4. Recorded exact requirements: see the R4 relation appendix and its pinned lane report. The complete TU source/ancestry diagnosis is retained there.

| Image / exact symbol | Canonical RVA / size / class | Mbest class / extent | Unmasked differences / first |
|---|---|---|---|
| Server.dll / `?GetStandingOn@PhysicsLT@@UAEKPAVDObject@@PAVCollisionInfo@@@Z` | 0xee88 / 271 / EXACT_MATCH | UNPROVEN / 271 | 8 / 0xbd |
| Server.dll / `?ic_GetPerpendicularVector@@YAXPAV?$_CVector@M@@00@Z` | 0xefec / 475 / EXACT_MATCH | UNPROVEN / 475 | 4 / 0x3e |
| Server.dll / `?quat_Slerp@@YAXPAM00M@Z` | 0xf939 / 254 / EXACT_MATCH | UNPROVEN / 250 | 40 / 0xcf |
| Client.exe / `?GetStandingOn@PhysicsLT@@UAEKPAVDObject@@PAVCollisionInfo@@@Z` | 0x28390 / 320 / EXACT_MATCH | UNPROVEN / 320 | 8 / 0xd3 |
| Client.exe / `?ic_InterpolateRotation@@YAKPAUDRotation_t@@00M@Z` | 0x29150 / 320 / EXACT_MATCH | UNPROVEN / 320 | 265 / 0xe |
| Client.exe / `?ic_UncompressRotation@@YAXPADPAUDRotation_t@@@Z` | 0x2b1e0 / 1648 / EXACT_MATCH | UNPROVEN / 1632 | 335 / 0x36 |

### intersect_line.obj

Owner R2. Recorded exact requirements: see the R2 relation appendix and its pinned lane report. The complete TU source/ancestry diagnosis is retained there.

| Image / exact symbol | Canonical RVA / size / class | Mbest class / extent | Unmasked differences / first |
|---|---|---|---|
| Server.dll / `?InsideConvex@@YAHPAUWorldPoly_t@@PAV?$_CVector@M@@@Z` | 0x11721 / 270 / EXACT_MATCH | UNPROVEN / 270 | 13 / 0xd2 |

### lmessage.obj

Owner R1. Recorded exact requirements: see the R1 relation appendix and its pinned lane report. The complete TU source/ancestry diagnosis is retained there.

| Image / exact symbol | Canonical RVA / size / class | Mbest class / extent | Unmasked differences / first |
|---|---|---|---|
| Client.exe / `?WriteByte@LMessageImpl@@UAEKE@Z` | 0x34380 / 336 / EXACT_MATCH | UNPROVEN / 336 | 1 / 0x6a |
| Client.exe / `?WriteHString@LMessageImpl@@UAEKPAUHSTRING_t@@@Z` | 0x35140 / 576 / EXACT_MATCH | UNPROVEN / 576 | 1 / 0x157 |
| Client.exe / `?WriteType@CPacket@@QAEXE@Z` | 0x1820 / 336 / EXACT_MATCH | UNPROVEN / 336 | 4 / 0x65 |

### model_construct.obj

Owner R3. Recorded exact requirements: see the R3 relation appendix and its pinned lane report. The complete TU source/ancestry diagnosis is retained there.

| Image / exact symbol | Canonical RVA / size / class | Mbest class / extent | Unmasked differences / first |
|---|---|---|---|
| Server.dll / `?quat_ConvertToMatrixTransposed@@YAXPAMQAY03M@Z` | 0x14e40 / 277 / EXACT_MATCH | UNPROVEN / 277 | 11 / 0x39 |
| Client.exe / `?MatMul@@YAXPAUDMatrix@@00@Z` | 0x1d2d0 / 720 / EXACT_MATCH | UNPROVEN / 720 | 148 / 0x3 |

### s_client.obj

Owner R6. Recorded exact requirements: see the R6 relation appendix and its pinned lane report. The complete TU source/ancestry diagnosis is retained there.

| Image / exact symbol | Canonical RVA / size / class | Mbest class / extent | Unmasked differences / first |
|---|---|---|---|
| Client.exe / `?NumBytesToWrite@CPacket@@QAEHXZ` | 0x46210 / 32 / EXACT_MATCH | UNPROVEN / 32 | 22 / 0x2 |
| Client.exe / `?WriteEndUpdateInfo@@YAXPAVCServerMgr@@PAUClient_t@@PAVCPacket@@@Z` | 0x47d60 / 512 / EXACT_MATCH | UNPROVEN / 512 | 3 / 0x124 |
| Client.exe / `?sm_ProcessNagledPackets@@YAXPAVCServerMgr@@PAUUpdateInfo@@PAUClient_t@@@Z` | 0x47f60 / 512 / EXACT_MATCH | UNPROVEN / 512 | 3 / 0xf9 |
| Client.exe / `?WriteType@CPacket@@QAEXE@Z` | 0x1820 / 336 / EXACT_MATCH | UNPROVEN / 336 | 1 / 0x69 |
| Client.exe / `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0x102c0 / 192 / EXACT_MATCH | UNPROVEN / 192 | 3 / 0x40 |

### serverde_impl.obj

Owner R4. Recorded exact requirements: see the R4 relation appendix and its pinned lane report. The complete TU source/ancestry diagnosis is retained there.

| Image / exact symbol | Canonical RVA / size / class | Mbest class / extent | Unmasked differences / first |
|---|---|---|---|
| Client.exe / `?SendToClient@LTServerDE@@UAEKAAVLMessage@@EPAUHCLIENT_t@@K@Z` | 0x4f4f0 / 464 / EXACT_MATCH | UNPROVEN / 464 | 3 / 0x72 |

### tcpdriver.obj

Owner R5. Recorded exact requirements: see the R5 relation appendix and its pinned lane report. The complete TU source/ancestry diagnosis is retained there.

| Image / exact symbol | Canonical RVA / size / class | Mbest class / extent | Unmasked differences / first |
|---|---|---|---|
| Server.dll / `?udp_BuildSockaddrFromString@@YAHPBDPAUsockaddr_in@@@Z` | 0x29943 / 264 / EXACT_MATCH | UNPROVEN / 266 | 186 / 0xa |
| Client.exe / `?udp_BuildSockaddrFromString@@YAHPBDPAUsockaddr_in@@@Z` | 0x646e0 / 288 / EXACT_MATCH | UNPROVEN / 288 | 227 / 0x7 |

## Vtables, protected metadata and gate disposition

Canonical has 75 fully verified vtables across all eight images. Mbest has 72: four canonical tables lose full verification and one additional table becomes fully verified. Sfinal retains all 75 canonical full tables and every slot/location fact.

| Image | Former fully verified table | Native RVA |
|---|---|---|
| Server.dll | `??_7Eng_SPhysicsLT@@6B@` | 0x42888 |
| Client.exe | `??_7Eng_CPhysicsLT@@6B@` | 0x7f3c0 |
| Client.exe | `??_7CLMessageHelper@@6B@` | 0x7f6f8 |
| Client.exe | `??_7Eng_SPhysicsLT@@6B@` | 0x7fd90 |

Mbest has zero NOT_LINKED/IGNORED **status** changes, but the ten inherited locator/extent differences below remain protected diagnostics. They are not waived as harmless. Conflicts and object inventories are unchanged in all eight complete images. Detailed binding, relocation/data/IAT and ambiguity results are retained verbatim in all-status.json.

| Image / object / symbol | Canonical status / RVA / size | Mbest status / RVA / size |
|---|---|---|
| Server.dll / `Packet.obj` / `?NumBytesToWrite@CPacket@@QAEHXZ` | IGNORED / None / 18 | IGNORED / 0xb204 / 18 |
| Server.dll / `Packet.obj` / `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | IGNORED / None / 162 | IGNORED / 0xb6dd / 162 |
| Server.dll / `MoveObject.obj` / `?MatVMul_InPlace_H@@YAMPAUDMatrix@@PAV?$_CVector@M@@@Z` | IGNORED / None / 135 | IGNORED / 0x8884 / 135 |
| Server.dll / `MoveObject.obj` / `?quat_ConvertToMatrix@@YAXPAMQAY03M@Z` | IGNORED / None / 277 | IGNORED / 0x8532 / 277 |
| Server.dll / `s_client.obj` / `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | IGNORED / None / 162 | IGNORED / 0xb6dd / 162 |
| Server.dll / `slmessagehelper.obj` / `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | IGNORED / None / 162 | IGNORED / 0xb6dd / 162 |
| Server.dll / `S_Net.obj` / `?NumBytesToWrite@CPacket@@QAEHXZ` | IGNORED / 0xb204 / 18 | IGNORED / None / 18 |
| Server.dll / `geomroutines_includes.obj` / `?quat_ConvertToMatrix@@YAXPAMQAY03M@Z` | IGNORED / 0x8532 / 277 | IGNORED / None / 277 |
| Client.exe / `serverde_impl.obj` / `?quat_ConvertFromMatrix@@YAXPAMQAY03M@Z` | IGNORED / None / 368 | IGNORED / None / 352 |
| Client.exe / `shellnet.obj` / `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | IGNORED / None / 192 | IGNORED / 0x102c0 / 192 |

**Gate disposition:** REFUSE the broad merge against canonical. Its normal unmodified strict comparator reports 41 failures; vtable and protected metadata failures independently remain. The zero-loss subset passes the same comparison and all extra protection diagnostics in two independent all-eight builds. The owner prohibited promote.py: neither promotion nor verify-only was run, and these measurements are not a three-round journaled promotion certificate.

## First non-strict differences and evidence

Every anchored emitted row has first-unmasked-difference/count/extent evidence in each state’s distances.json, with canonical-only locators explicitly diagnostic when the current row has no RVA. Every compiled object and its SHA-256 is retained under objects/ and object-sha256.json. All source bytes and SHA-256s are retained under source/ and source-sha256.json. The grouped loss table above includes every first remaining strict-loss difference, including the missing C_Util Insert body.

Existing non-strict regressions are not strict credit. In particular the movement source retains the R2 RotateWorldModel non-strict tradeoff, and the R6 s_client sm_FlushUpdate topology remains unproven. Full before/after first differences, including worsened already-nonstrict rows, are derived in other-nonstrict-changes.json.

### Changed already-nonstrict diagnostics

Canonical → Mbest, at the same diagnostic locator. Cells show class / emitted extent / differing unmasked bytes / first difference. These 54 changes confer no strict gain. Sfinal changes zero already-nonstrict diagnostics.

| Image / object / exact symbol | Canonical | Mbest |
|---|---|---|
| Server.dll / `collision.obj` / `?DoPointCollision@@YAXPAUCollideRequest@@PAUCollideInfo@@@Z` | UNPROVEN / 433 / 93 / 0x49 | UNPROVEN / 433 / 89 / 0x49 |
| Server.dll / `collision.obj` / `?StairStepCollide2@@YAXGPAUCollideInfo@@@Z` | UNPROVEN / 716 / 36 / 0x70 | UNPROVEN / 716 / 32 / 0x70 |
| Server.dll / `collision.obj` / `?DoInterObjectCollisionResponse@@YAXPAVSMoveAbstract@@PAVDObject@@1PAV?$_CVector@M@@M@Z` | UNPROVEN / 463 / 2 / 0xae | UNPROVEN / 463 / 21 / 0x25 |
| Server.dll / `geomroutines_includes.obj` / `?quat_ConvertToMatrix@@YAXPAMQAY03M@Z` | IGNORED / 277 / 0 / None | IGNORED / 277 / 11 / 0x39 |
| Server.dll / `impl_common.obj` / `?Apply@?$_CMatrix@M@@QAEXAAV1@0@Z` | UNPROVEN / 530 / 94 / 0x9 | UNPROVEN / 530 / 12 / 0xf |
| Server.dll / `intersect_line.obj` / `?IntersectLine@@YAPAUNode_t@@PAU1@PAV?$_CVector@M@@11PAUDPlane_t@@P6AX0@Z@Z` | UNPROVEN / 577 / 39 / 0xa1 | UNPROVEN / 577 / 42 / 0xa1 |
| Server.dll / `motion.obj` / `?CalcMotion@@YAHPAUMotionInfo_t@@@Z` | UNPROVEN / 1847 / 84 / 0x3a0 | UNPROVEN / 1847 / 90 / 0x34f |
| Server.dll / `serverde_impl.obj` / `?si_RecurseAndFindObjectsInCone@@YAXPAUFastNode_t@@@Z` | UNPROVEN / 469 / 34 / 0xc2 | UNPROVEN / 469 / 32 / 0xcf |
| Server.dll / `S_Net.obj` / `?NumBytesToWrite@CPacket@@QAEHXZ` | IGNORED / 18 / 0 / None | IGNORED / 18 / 5 / 0x2 |
| Server.dll / `S_Net.obj` / `?OnClientUpdatePacket@@YAKPAVCServerMgr@@PAVCPacket@@PAUClient_t@@@Z` | UNPROVEN / 309 / 88 / 0xaa | UNPROVEN / 308 / 78 / 0x15 |
| Client.exe / `clientde_impl.obj` / `?w_DoLightLookup@@YAXPAULightTable_t@@PAV?$_CVector@M@@PAUDRGBColor@@@Z` | UNPROVEN / 1120 / 1018 / 0x0 | UNPROVEN / 1120 / 1011 / 0x0 |
| Client.exe / `clientde_impl_sys.obj` / `?cis_InternalBitmapToSurface@@YAXPAVCisSurface@@PAULoadedBitmap_s@@PAUDRect_t@@HH@Z` | UNPROVEN / 544 / 117 / 0xf6 | UNPROVEN / 544 / 120 / 0xf6 |
| Client.exe / `clientde_impl_sys.obj` / `?cis_GetPixel@@YAKPAUHSURFACE_t@@KKPAK@Z` | UNPROVEN / 336 / 134 / 0x2 | UNPROVEN / 368 / 166 / 0x2 |
| Client.exe / `clientde_impl_sys.obj` / `?cis_SetPixel@@YAKPAUHSURFACE_t@@KKK@Z` | UNPROVEN / 320 / 115 / 0xc | UNPROVEN / 320 / 43 / 0x97 |
| Client.exe / `clientde_impl_sys.obj` / `?cis_GetBorderSize@@YAKPAUHSURFACE_t@@KPAUDRect_t@@@Z` | UNPROVEN / 608 / 19 / 0xe9 | UNPROVEN / 608 / 26 / 0xe9 |
| Client.exe / `clientde_impl_sys.obj` / `?cis_OptimizeSurface@@YAKPAUHSURFACE_t@@K@Z` | UNPROVEN / 224 / 95 / 0x5b | UNPROVEN / 224 / 43 / 0x6e |
| Client.exe / `clientde_impl_sys.obj` / `?cis_DrawSurfaceMasked@@YAKPAUHSURFACE_t@@00PAUDRect_t@@HHK@Z` | UNPROVEN / 208 / 43 / 0x59 | UNPROVEN / 208 / 84 / 0x59 |
| Client.exe / `clientde_impl_sys.obj` / `?cis_DrawSurfaceToSurfaceTransparent@@YAKPAUHSURFACE_t@@0PAUDRect_t@@HHK@Z` | UNPROVEN / 192 / 43 / 0x4f | UNPROVEN / 192 / 84 / 0x4f |
| Client.exe / `clientde_impl_sys.obj` / `?cis_ScaleSurfaceToSurfaceTransparent@@YAKPAUHSURFACE_t@@0PAUDRect_t@@1K@Z` | UNPROVEN / 192 / 45 / 0x4f | UNPROVEN / 192 / 87 / 0x4f |
| Client.exe / `clientde_impl_sys.obj` / `?cis_WarpSurfaceToSurfaceTransparent@@YAKPAUHSURFACE_t@@0PAUDWarpPt_t@@HK@Z` | UNPROVEN / 192 / 43 / 0x4f | UNPROVEN / 192 / 79 / 0x4f |
| Client.exe / `clientde_impl_sys.obj` / `?cis_WarpSurfaceToSurfaceSolidColor@@YAKPAUHSURFACE_t@@0PAUDWarpPt_t@@HKK@Z` | UNPROVEN / 272 / 86 / 0x4f | UNPROVEN / 272 / 153 / 0x4f |
| Client.exe / `clientde_impl_sys.obj` / `?cis_InternalTransformSurfaceToSurface@@YAKPAUHSURFACE_t@@0PAUDFloatPt_t@@HHMMMHK@Z` | UNPROVEN / 736 / 608 / 0x2 | UNPROVEN / 736 / 609 / 0x2 |
| Client.exe / `clientde_impl_sys.obj` / `?cis_TransformSurfaceToSurfaceTransparent@@YAKPAUHSURFACE_t@@0PAUDFloatPt_t@@HHMMMK@Z` | UNPROVEN / 208 / 45 / 0x4f | UNPROVEN / 208 / 105 / 0x4f |
| Client.exe / `clientde_impl_sys.obj` / `?cis_FillRect@@YAKPAUHSURFACE_t@@PAUDRect_t@@K@Z` | UNPROVEN / 624 / 383 / 0x7 | UNPROVEN / 624 / 443 / 0x7 |
| Client.exe / `clientde_impl_sys.obj` / `?cis_RestoreSurface@@YAHPAVCisSurface@@@Z` | UNPROVEN / 512 / 64 / 0x16d | UNPROVEN / 512 / 50 / 0x16d |
| Client.exe / `collision.obj` / `?DoPointCollision@@YAXPAUCollideRequest@@PAUCollideInfo@@@Z` | UNPROVEN / 512 / 191 / 0x4d | UNPROVEN / 512 / 213 / 0x4d |
| Client.exe / `collision.obj` / `?ClipBoxIntoTree2@@YAHGPAUCollideInfo@@H@Z` | UNPROVEN / 2304 / 2 / 0x1f7 | UNPROVEN / 2304 / 424 / 0x19f |
| Client.exe / `collision.obj` / `?StairStepCollide2@@YAXGPAUCollideInfo@@@Z` | UNPROVEN / 880 / 9 / 0x83 | UNPROVEN / 880 / 13 / 0x90 |
| Client.exe / `console.obj` / `?con_DrawTextLine@@YAXPAURenderStruct_t@@PADPAUDRect_t@@KPAGH33G@Z` | UNPROVEN / 480 / 441 / 0x11 | UNPROVEN / 480 / 445 / 0x11 |
| Client.exe / `de_mainworld.obj` / `?w_LightLightTable@@YAXPAV?$_CVector@M@@0MPAULightTable_t@@@Z` | UNPROVEN / 800 / 366 / 0x2 | UNPROVEN / 800 / 377 / 0x2 |
| Client.exe / `de_mainworld.obj` / `?w_TransformWorldModel@@YAXPAUWorldModelInstance_t@@PAUDMatrix@@@Z` | UNPROVEN / 784 / 370 / 0x1a | UNPROVEN / 800 / 708 / 0x1a |
| Client.exe / `de_objects.obj` / `?obj_AddPolyGridToLeaves@@YAXPAUWorldBsp_t@@PAUPolyGrid_t@@@Z` | UNPROVEN / 672 / 49 / 0x172 | UNPROVEN / 672 / 227 / 0x172 |
| Client.exe / `effects.obj` / `?Pan_Update@@YAHPAUSurfaceData_t@@PAX@Z` | UNPROVEN / 160 / 139 / 0x0 | UNPROVEN / 160 / 147 / 0x0 |
| Client.exe / `effects.obj` / `?Rotate_Update@@YAHPAUSurfaceData_t@@PAX@Z` | UNPROVEN / 560 / 37 / 0x3 | UNPROVEN / 560 / 441 / 0x2 |
| Client.exe / `impl_common.obj` / `?ic_SetupModelNodeTransform@@YAXPAUModelInstance_t@@KPAV?$_CVector@M@@PAUDRotation_t@@@Z` | UNPROVEN / 1024 / 190 / 0x28f | UNPROVEN / 1024 / 270 / 0x28f |
| Client.exe / `impl_common.obj` / `?ic_SetupRotationFromMatrix@@YAXPAUDRotation_t@@PAUDMatrix@@@Z` | UNPROVEN / 368 / 241 / 0x6 | UNPROVEN / 336 / 11 / 0xb |
| Client.exe / `impl_common.obj` / `?ic_AlignRotation@@YAXPAUDRotation_t@@PAV?$_CVector@M@@1@Z` | UNPROVEN / 624 / 308 / 0x2 | UNPROVEN / 640 / 332 / 0x2 |
| Client.exe / `impl_common.obj` / `?Apply@?$_CMatrix@M@@QAEXAAV1@0@Z` | UNPROVEN / 720 / 715 / 0x1 | UNPROVEN / 720 / 717 / 0x0 |
| Client.exe / `intersect_line.obj` / `?IntersectLineNode@@YAHPAUNode_t@@PAUIntersectRequest@@@Z` | UNPROVEN / 800 / 159 / 0x35 | UNPROVEN / 800 / 248 / 0x35 |
| Client.exe / `intersect_line.obj` / `?IntersectLine@@YAPAUNode_t@@PAU1@PAV?$_CVector@M@@11PAUDPlane_t@@P6AX0@Z@Z` | UNPROVEN / 800 / 515 / 0x68 | UNPROVEN / 800 / 297 / 0x68 |
| Client.exe / `model_construct.obj` / `?ours_InterpolateAnimNodesRecursive@@YAPAUDMatrix@@PAUours_AnimNode34@@0PAU1@1@Z` | UNPROVEN / 2496 / 1888 / 0x50 | UNPROVEN / 2480 / 1867 / 0x50 |
| Client.exe / `model_construct.obj` / `?model_GetNodeTransform@@YAXPAUModel_t@@PAUModelAnim_t@@1KKMKPAUDMatrix@@2@Z` | UNPROVEN / 1632 / 1008 / 0x2 | UNPROVEN / 1632 / 1010 / 0x2 |
| Client.exe / `motion.obj` / `?CalcMotion@@YAHPAUMotionInfo_t@@@Z` | UNPROVEN / 2912 / 2064 / 0x2 | UNPROVEN / 2912 / 2016 / 0x2 |
| Client.exe / `MoveObject.obj` / `?RotateWorldModel@@YAXPAUMoveState@@PAUDRotation_t@@@Z` | UNPROVEN / 2304 / 583 / 0x1ac | UNPROVEN / 2304 / 584 / 0x1ac |
| Client.exe / `predict.obj` / `?pd_Update@@YAXPAVCClientShell@@@Z` | UNPROVEN / 912 / 86 / 0x7b | UNPROVEN / 928 / 567 / 0x0 |
| Client.exe / `render.obj` / `?r_ProcessAttachment@@YAPAVDObject@@PAV1@PAUAttachment_t@@@Z` | UNPROVEN / 2128 / 1073 / 0x16 | UNPROVEN / 2096 / 1124 / 0x16 |
| Client.exe / `serverde_impl.obj` / `?si_TiltToPlane@@YAXPAVDObject@@PAV?$_CVector@M@@@Z` | UNPROVEN / 480 / 296 / 0x2 | UNPROVEN / 480 / 295 / 0x2 |
| Client.exe / `serverde_impl.obj` / `?si_SetObjectFilenames@@YAKPAVDObject@@PAD1@Z` | UNPROVEN / 1104 / 657 / 0x2 | UNPROVEN / 960 / 516 / 0x2 |
| Client.exe / `s_client.obj` / `?sm_UpdatePuttingInWorld@@YAKPAVCServerMgr@@PAUClient_t@@@Z` | UNPROVEN / 1200 / 974 / 0x2 | UNPROVEN / 880 / 9 / 0x333 |
| Client.exe / `s_client.obj` / `?sm_OnNewConnection@@YAPAUClient_t@@PAVCServerMgr@@PAVCBaseConn@@H@Z` | UNPROVEN / 1504 / 616 / 0x242 | UNPROVEN / 1376 / 20 / 0x242 |
| Client.exe / `s_client.obj` / `?sm_FlushUpdate@@YAHPAUUpdateInfo@@PAVCPacket@@EH@Z` | UNPROVEN / 592 / 3 / 0x168 | UNPROVEN / 592 / 472 / 0x10 |
| Client.exe / `S_Net.obj` / `?FillPacketFromInfo@@YAHPAVCServerMgr@@PAUClient_t@@PAVDObject@@PAUObjInfo@@PAVCPacket@@@Z` | UNPROVEN / 3888 / 3033 / 0x2 | UNPROVEN / 3888 / 3034 / 0x2 |
| Client.exe / `text_mgr.obj` / `?tmgr_DrawTextToSurface@@YAXPAVCisSurface@@PAUDRect_t@@1KK@Z` | UNPROVEN / 992 / 632 / 0x10 | UNPROVEN / 992 / 648 / 0x10 |
| Client.exe / `visit_pvs.obj` / `?VisitPVS@@YAXPAUVisitPVSRequest@@@Z` | UNPROVEN / 1072 / 831 / 0x2d | UNPROVEN / 1072 / 4 / 0x318 |

## Recorded unresolved lane relations

The following are exact excerpts from the seven read-only lane reports copied and SHA-256 pinned under candidates/hc-merge/lane-evidence/. These are source-local requirements and historical diagnostic evidence, not forced decisions or build inputs. Keep high cost bits and operand topology; no numeric shift is a source recipe. Mbest’s remaining rows are associated with these owners above. R7 has no remaining canonical loss relation.

### R1 recorded relations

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

### R2 recorded relations

F(id) = (id XOR (id >> 16)) & 0xffff. Costs retain their high bits; the comparison sorter is unsigned descending. Each fresh capture reproduces the final build and its unperturbed key replay. All recipes below are capture-local. Diagnostic compiler-child intervention is separate from reconstructed builds. Sampled admissible shifts -512..512 per domain, proof paths, missing rules and full distances are in `candidates/hc-r2/remaining-trace.json`.

#### Server.dll / collision.obj / `?SimpleBoxBSPIntersect@@YAHPAUNode_t@@PAUPhysicsSphere@@@Z`

Capture `r2-final-collision-Server`; before {'present': True, 'size': 148, 'differing_bytes': 4, 'first_diff': '0x34'}; joint intervention {'present': True, 'size': 148, 'differing_bytes': 0, 'first_diff': None}; complete native residue removed: **True**.

- event 2059: `0x2020000 | (0x1e4 XOR F(31530:front_end:_pSphere)) < 0x2020000 | (0x1ec XOR F(31530:front_end:_pSphere))`.

#### Server.dll / intersect_line.obj / `?InsideConvex@@YAHPAUWorldPoly_t@@PAV?$_CVector@M@@@Z`

Capture `r2-final-intersect_line-Server`; before {'present': True, 'size': 270, 'differing_bytes': 13, 'first_diff': '0xd2'}; joint intervention {'present': True, 'size': 270, 'differing_bytes': 0, 'first_diff': None}; complete native residue removed: **True**.

- event 940: `0x1020000 | (0x99 XOR F(30952:front_end:_edgePlane)) < 0x1020000 | (0xfe XOR F(30952:front_end:_edgePlane))`.
- event 939: `0x1020000 | (0x99 XOR F(30952:front_end:_edgePlane)) < 0x1020000 | (0xf2 XOR F(30952:front_end:_edgePlane))`.

#### Client.exe / MoveObject.obj / `?MaybeCollideWorldModel@@YAXPAUMoveState@@PAVDObject@@@Z`

Capture `r2-final-MoveObject-Client`; before {'present': True, 'size': 1696, 'differing_bytes': 216, 'first_diff': '0xa6'}; joint intervention {'present': True, 'size': 1696, 'differing_bytes': 0, 'first_diff': None}; complete native residue removed: **True**.

- event 16651: `0x1020000 | (0x32 XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>)) < 0x1020000 | (0x3a XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>))`.
- event 16652: `0x1020000 | (0x36 XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>)) < 0x1020000 | (0x3a XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>))`.
- event 16697: `0x1020000 | (0xa XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>)) < 0x1020000 | (0x61 XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>))`.
- event 16700: `0x1020000 | (0x6 XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>)) < 0x1020000 | (0xa XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>))`.
- event 16743: `0x1020000 | (0x12 XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>)) < 0x1020000 | (0x1a XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>))`.
- event 16744: `0x1020000 | (0x16 XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>)) < 0x1020000 | (0x1a XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>))`.
- event 16791: `0x1020000 | (0x22 XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>)) < 0x1020000 | (0x2a XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>))`.
- event 16792: `0x1020000 | (0x26 XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>)) < 0x1020000 | (0x2a XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>))`.

#### Client.exe / collision.obj / `?DoInterObjectCollisionResponse@@YAXPAVSMoveAbstract@@PAVDObject@@1PAV?$_CVector@M@@M@Z`

Capture `r2-final-collision-Client`; before {'present': True, 'size': 640, 'differing_bytes': 72, 'first_diff': '0x20'}; joint intervention {'present': True, 'size': 640, 'differing_bytes': 0, 'first_diff': None}; complete native residue removed: **True**.

- event 8271: `0x1020000 | (0x1ef XOR F(31650:front_end:_oppositeStopPlane)) < 0x1020000 | (0x1eb XOR F(31650:front_end:_oppositeStopPlane))`.

The old four-rule matrix transfer was falsified in the final topology (216 to 221 differing bytes). A fresh canonical ordinary-source control was materialized from Git revision da58e338 inside this lane, without accessing another worktree source or using original binary code. Its MaybeCollideWorldModel body has zero native unmasked differences at the canonical size. Twelve uniquely paired changed comparator orders jointly restored the final body; repeated single-rule ablation retained the eight relations above. Each of those eight is necessary within that retained intervention set. This is not a claim of a globally minimal source reconstruction.

#### Protected retention conjunctions

Each control starts native and becomes non-native when only its listed recipe order is reversed. Proofs and sampled joint windows are in `candidates/hc-r2/retention-trace.json`.

- Server.dll / `?FitIntoPushawayPlanes@@YAXXZ`, event 5744: retain `0x2030000 | (0x8 XOR F(31365:front_end:_pts) XOR F(31369:front_end:<anonymous>) XOR F(31374:front_end:_pPlane)) > 0x2030000 | (0x4 XOR F(31365:front_end:_pts) XOR F(31369:front_end:<anonymous>) XOR F(31374:front_end:_pPlane))`; reversal gives 5 differing bytes at unchanged extent.
- Server.dll / `?IntersectLineNode@@YAHPAUNode_t@@PAUIntersectRequest@@@Z`, event 39: retain `0x1010000 | (0xc XOR F(30966:front_end:_pRoot)) > 0x1010000 | (0x67 XOR F(30967:front_end:_pRequest))`; reversal gives 10 differing bytes at unchanged extent.
- Client.exe / `?SimpleBoxBSPIntersect@@YAHPAUNode_t@@PAUPhysicsSphere@@@Z`, event 2100: retain `0x2020000 | (0x1ec XOR F(31539:front_end:_pSphere)) > 0x2020000 | (0x1e4 XOR F(31539:front_end:_pSphere))`; reversal gives 4 differing bytes at unchanged extent.

- Collision: **no uniform FE/both shift in -512..512** satisfies the two lost rows while retaining the native Client sphere order and the Server FitIntoPushawayPlanes gain. The Server and Client sphere X/Z requirements differ. A genuine relative declaration or inline/source-history change is required; another total-count sweep cannot establish it.
- Line walkers: the listed InsideConvex loss and retained IntersectLineNode relation jointly permit uniform shifts **73..87, 201..215, 329..343, 457..471** in 0..512 (negative windows are retained in JSON). This is conditional algebra, not a declaration proposal, and every other strict peer remains protected by full builds.
- Matrix: with current IDs and fixed topology/internal LR constants, the changed canonical orders plus the retained recognized native Z,X,Y first-row profile require **`(F(36357:FE:_pos2) XOR F(37851:BE:<anonymous>)) & 0x4c == 4`**. The first-row profile also protects its currently correct X/Y relation. All eight changed recipe comparisons and other strict peers must be retained.

The remaining boundary is genuine declaration/inline history satisfying all protected peers in both images. A numeric shift is only a diagnostic relation and is not a source proposal. No additional source family is retained without ancestry or a new discriminator.

### R3 recorded relations

Let F(id)=(id XOR (id>>16)) & 0xffff. Each operand key is `high | (constant XOR F(ids...))`; sorting is unsigned descending. Inequalities below are required native key orders, not C++ source spelling requirements. They hold with operand topology and internal live-range numbers fixed. No declaration-count probe, forced object, filler or ID-window selection is retained. Fresh event/ID mappings are used for changed TUs; unchanged world/effects mappings remain pinned to the complete hc-comb captures in docs/header_chain_comb_data.json.


#### Client.exe / de_mainworld.obj / `?w_GenerateTextureCoordinates@@YAXPAUWorldPoly_t@@@Z`

* hc-comb 01-dsys23 de_mainworld.obj, event 12926: `0x1020000 | (0xc7 XOR F(31795:front_end:_vTemp))` < `0x1020000 | (0xdf XOR F(31795:front_end:_vTemp))`.

#### Client.exe / de_mainworld.obj / `?w_InitLightTableFromLightObjects@@YAXPAVDStream@@PAUWorldBsp_t@@PAULightTable_t@@@Z`

* hc-comb 01-dsys23 de_mainworld.obj, event 8482: `0x10000 | (0x0 XOR F(31507:front_end:_objectPos))` < `0x10000 | (0x135 XOR F(31509:front_end:_objectDataLen))`.

#### Server.dll / de_mainworld.obj / `?MatVMul_3x3@@YAXPAV?$_CVector@M@@PAUDMatrix@@0@Z`

* hc-comb 01-dsys23 de_mainworld.obj, event 10957: `0x1020000 | (0x185 XOR F(30282:front_end:_pMat))` < `0x1020000 | (0x180 XOR F(30282:front_end:_pMat))`.
* hc-comb 01-dsys23 de_mainworld.obj, event 10995: `0x1020000 | (0x195 XOR F(30282:front_end:_pMat))` < `0x1020000 | (0x190 XOR F(30282:front_end:_pMat))`.
* hc-comb 01-dsys23 de_mainworld.obj, event 11035: `0x1020000 | (0x1a5 XOR F(30282:front_end:_pMat))` < `0x1020000 | (0x1a0 XOR F(30282:front_end:_pMat))`.

#### Server.dll / de_mainworld.obj / `?w_GenerateTextureCoordinates@@YAXPAUWorldPoly_t@@@Z`

* hc-comb 01-dsys23 de_mainworld.obj, event 11302: `0x1010000 | (0x36 XOR F(31701:front_end:_pPoly))` < `0x1010000 | (0x34 XOR F(31701:front_end:_pPoly))`.

#### Server.dll / de_mainworld.obj / `?w_InitLightTableFromLightObjects@@YAXPAVDStream@@PAUWorldBsp_t@@PAULightTable_t@@@Z`

* hc-comb 01-dsys23 de_mainworld.obj, event 8485: `0x10000 | (0x0 XOR F(31486:front_end:_objectPos))` < `0x10000 | (0x135 XOR F(31488:front_end:_objectDataLen))`.

#### Server.dll / de_mainworld.obj / `?w_TransformWorldModel@@YAXPAUWorldModelInstance_t@@PAUDMatrix@@@Z`

* hc-comb 01-dsys23 de_mainworld.obj, event 10449: `0x1020000 | (0x1b3 XOR F(31684:front_end:_planePt))` < `0x1020000 | (0x1d4 XOR F(31684:front_end:_planePt))`.

#### Client.exe / de_objects.obj / `?MatMul@@YAXPAUDMatrix@@00@Z`

* r3-final-objects-Client, event 1842: `0x1010000 | (0x14d XOR F(30261:front_end:_pMat1))` < `0x1010000 | (0x171 XOR F(30262:front_end:_pMat2))`.
* r3-final-objects-Client, event 1841: `0x1010000 | (0x149 XOR F(30261:front_end:_pMat1))` < `0x1010000 | (0x161 XOR F(30262:front_end:_pMat2))`.
* r3-final-objects-Client, event 1840: `0x1010000 | (0x145 XOR F(30261:front_end:_pMat1))` < `0x1010000 | (0x151 XOR F(30262:front_end:_pMat2))`.

#### Client.exe / de_objects.obj / `?obj_SetupWorldModelTransform@@YAXPAUWorldModelInstance_t@@@Z`

* r3-final-objects-Client, event 1438: `0x10000 | (0x122 XOR F(36584:front_end:_pWorldTranslation))` < `0x10000 | (0x0 XOR F(36585:front_end:_pos))`.

#### Server.dll / de_objects.obj / `?obj_SetupWorldModelTransform@@YAXPAUWorldModelInstance_t@@@Z`

* r3-final-objects-Server, event 1542: `0x10000 | (0x122 XOR F(36570:front_end:_pWorldTranslation))` < `0x10000 | (0x0 XOR F(36571:front_end:_pos))`.

#### Client.exe / effects.obj / `?Rotate_Init@@YAPAXPAUSurfaceData_t@@HPAPAD@Z`

* hc-comb 01-dsys23 effects.obj, event 496: `0x1010000 | (0x155 XOR F(37325:front_end:_pSurfaceData))` < `0x1010000 | (0x15d XOR F(37325:front_end:_pSurfaceData))`.
* hc-comb 01-dsys23 effects.obj, event 499: `0x1010000 | (0x161 XOR F(37325:front_end:_pSurfaceData))` < `0x1010000 | (0x151 XOR F(37325:front_end:_pSurfaceData))`.

#### Client.exe / model_construct.obj / `?MatMul@@YAXPAUDMatrix@@00@Z`

* r3-final-model-Client, event 7130: `0x1010000 | (0x14d XOR F(30261:front_end:_pMat1))` < `0x1010000 | (0x171 XOR F(30262:front_end:_pMat2))`.
* r3-final-model-Client, event 7129: `0x1010000 | (0x149 XOR F(30261:front_end:_pMat1))` < `0x1010000 | (0x161 XOR F(30262:front_end:_pMat2))`.
* r3-final-model-Client, event 7128: `0x1010000 | (0x145 XOR F(30261:front_end:_pMat1))` < `0x1010000 | (0x151 XOR F(30262:front_end:_pMat2))`.

#### Server.dll / model_construct.obj / `?quat_ConvertToMatrixTransposed@@YAXPAMQAY03M@Z`

* r3-final-model-Server, event 7167: `0x10000 | (0x122 XOR F(32296:front_end:_pQuat))` < `0x10000 | (0x0 XOR F(32300:front_end:<anonymous>))`.
* r3-final-model-Server, event 7206: `0x10000 | (0x122 XOR F(32296:front_end:_pQuat))` < `0x10000 | (0x0 XOR F(32301:front_end:_xs))`.
* r3-final-model-Server, event 7210: `0x10000 | (0x122 XOR F(32296:front_end:_pQuat))` < `0x10000 | (0x0 XOR F(32302:front_end:_ys))`.
* r3-final-model-Server, event 7214: `0x10000 | (0x122 XOR F(32296:front_end:_pQuat))` < `0x10000 | (0x0 XOR F(32303:front_end:_zs))`.

The original six incompatible FE/BE relations of Client model_GenerateGeometry are resolved by the debug-evidenced matrix local and source scope. The intermediate two-byte residue was independently reduced to zero only by reversing the matrix/vertex zero-offset comparison (r3-model-function-locals event3359); that forced object is diagnostic only. The retained ordinary source subsequently passes full strict verification. The remaining losses require genuine earlier declarations/include context or different genuine source/local/inline history. The matrix helpers occur inside the released basedefs include chain; later quaternion placement cannot repair their front-end parameter IDs.

### R4 recorded relations

F(id) = (id XOR (id >> 16)) & 0xffff; the expression sort is unsigned descending. Relations below are the coherent native requirements proved in the combined ledger. They are requirements, not source-count prescriptions. impl_common is unchanged, so its captured IDs and relations remain current.

* Client.exe / clientde_impl.obj / `LTClientDE::SendToServer`: event3643 A<B; A=0x0 XOR 41356/BE/<anonymous>; B=0x122 XOR 41297/BE/<anonymous>; both K=175,176,177,178,179,180,181,182,183,184,185,186,...; front_end K=none; back_end K=175,176,177,178,179,180,181,182,183,184,185,186,...; event3659 A<B; A=0x0 XOR 41266/BE/<anonymous>; B=0x122 XOR 41297/BE/<anonymous>; both K=175,176,177,178,179,180,181,182,183,184,185,186,...; front_end K=none; back_end K=175,176,177,178,179,180,181,182,183,184,185,186,....
* Client.exe / impl_common.obj / `PhysicsLT::GetStandingOn`: event929 A<B; A=0x17d XOR 32704/FE/_pStandingOn; B=0x1fd XOR 32704/FE/_pStandingOn; both K=64,65,66,67,68,69,70,71,72,73,74,75,...; front_end K=64,65,66,67,68,69,70,71,72,73,74,75,...; back_end K=none.
* Client.exe / impl_common.obj / `ic_InterpolateRotation`: event4411 A<B; A=0x149 XOR 32871/FE/_pRot1; B=0x149 XOR 32872/FE/_pRot2; both K=2,4,6,8,10,12,14,18,20,22,24,26,...; front_end K=2,4,6,8,10,12,14,18,20,22,24,26,...; back_end K=none; event4414 A<B; A=0x14d XOR 32871/FE/_pRot1; B=0x14d XOR 32872/FE/_pRot2; both K=2,6,8,10,14,18,22,24,26,30,34,38,...; front_end K=2,6,8,10,14,18,22,24,26,30,34,38,...; back_end K=none; event4417 A<B; A=0x122 XOR 32872/FE/_pRot2; B=0x122 XOR 32871/FE/_pRot1; both K=2,6,10,14,18,22,26,30,34,38,42,46,...; front_end K=2,6,10,14,18,22,26,30,34,38,42,46,...; back_end K=none.
* Client.exe / impl_common.obj / `ic_UncompressRotation`: event13205 A<B; A=0x3e5 XOR 33086/FE/_mat, 34772/BE/<anonymous>; B=0x3e1 XOR 33086/FE/_mat, 34771/BE/<anonymous>; both K=2,3,6,7,10,11,12,14,15,18,19,22,...; front_end K=2,3,6,7,10,11,14,15,18,19,22,23,...; back_end K=4,5,6,7,13,14,15,20,21,22,23,28,...; event13258 A<B; A=0x3fa XOR 33086/FE/_mat, 34771/BE/<anonymous>; B=0x3e5 XOR 33086/FE/_mat, 34773/BE/<anonymous>; both K=2,3,4,5,6,7,8,9,10,18,19,20,...; front_end K=2,3,4,5,6,7,8,9,10,11,12,13,...; back_end K=11,12,13,14,15,16,17,18,19,20,21,22,....
* Client.exe / serverde_impl.obj / `LTServerDE::SendToClient`: event3687 A<B; A=0x122 XOR 39612/BE/<anonymous>; B=0x0 XOR 39672/BE/<anonymous>; both K=68,69,70,71,72,73,74,75,76,77,78,79,...; front_end K=none; back_end K=68,69,70,71,72,73,74,75,76,77,78,79,...; event3703 A<B; A=0x122 XOR 39612/BE/<anonymous>; B=0x0 XOR 39581/BE/<anonymous>; both K=68,69,70,71,72,73,74,75,76,77,78,79,...; front_end K=none; back_end K=68,69,70,71,72,73,74,75,76,77,78,79,....
* Server.dll / impl_common.obj / `PhysicsLT::GetStandingOn`: event1020 A<B; A=0x17d XOR 32695/FE/_pStandingOn; B=0x1fd XOR 32695/FE/_pStandingOn; both K=73,74,75,76,77,78,79,80,81,82,83,84,...; front_end K=73,74,75,76,77,78,79,80,81,82,83,84,...; back_end K=none.
* Server.dll / impl_common.obj / `ic_GetPerpendicularVector`: event1659 A<B; A=0x122 XOR 32716/FE/_pPerp; B=0x122 XOR 32714/FE/_pVec; both K=2,3,6,7,10,11,14,15,18,19,20,21,...; front_end K=2,3,6,7,10,11,14,15,18,19,20,21,...; back_end K=none.
* Server.dll / impl_common.obj / `quat_Slerp`: event3971 A<B; A=0x145 XOR 32419/FE/_rot1q, 32424/FE/_scalerot1, 32425/FE/<anonymous>; B=0x145 XOR 32414/FE/_pQ1, 32423/FE/_scalerot0, 32425/FE/<anonymous>; both K=2,7,8,10,18,23,26,29,30,31,32,33,...; front_end K=2,7,8,10,18,23,26,29,30,31,32,33,...; back_end K=none.

The client include changes the SendToServer backend leaves from (41356, 41297, 41266) to (41501, 41441, 41410). Its current native conjunction is F(41501) < (0x122 XOR F(41441)) and F(41410) < (0x122 XOR F(41441)). A further uniform BE cost of 31 is the first sampled joint solution, conditional on fixed topology/internal LR IDs. The coherent header proposal realizes it with genuine API/helper declarations, and its caller is independently EXACT_MATCH, but the all-eight proposal is regressive.
For SendToClient, the final backend leaves are (39646, 39706, 39615). Its current exact conjunction is (0x122 XOR F(39646)) < F(39706) and (0x122 XOR F(39646)) < F(39615); the first joint sampled BE cost is 34. Fresh keys are candidates/hc-r4/keys-server-final-send.json. Its three-byte residue and 464-byte extent remain unresolved.
Both packet captures reproduce the final complete-build function bytes exactly; body hashes are in candidates/hc-r4/capture-final-correspondence.json. These diagnostics never supplied build objects or accepted proof.
The combined impl_common requirements have no uniform sampled FE/BE/both solution for the Client. The Server's listed conjunction permits FE costs 90 or 154 in the 0..512 sample, but unchanged strict peers must also be protected. No declaration padding or ID-window selector was selected.

### R5 recorded relations

`F(i)=(i XOR (i>>16)) & 0xffff`; comparisons retain the high cost bits and sort unsigned descending. Compiler-child interventions are diagnostics only and never enter a source build.

- FTServ Server Insert: fresh final-context capture `r5-final-ftserv-Server`, seed 36043. Require `0x122 XOR F(36003:FE:_this) < F(36007:FE:anonymous)` and `0x122 XOR F(36003:FE:_this) < F(36001:FE:_index)`, with shared high bits 0x10000. Events 1994 and 2079 jointly remove the complete 3-byte residue at unchanged extent 162; alone they leave 1 and 2 bytes. Both capture code and unperturbed replay equal the final build. See `remaining-proofs.json`. No declaration filler was retained.
- S_Net Server OnSoundUpdatePacket: require `(F(36148:FE:_pPacket) & 0x8)==0x8`; equivalently the packet +0x34 load must precede the +0x38 load in the native subtraction. Fresh final capture `r5-selected-snet-Server`, event 2992 at comparator consumer 0x4058e1, requires A=0x40 XOR F(_pPacket) > B=0x4c XOR F(_pPacket), high bits 0x1010000. The coherent relation removes all six differing bytes at native extent 116. The selected source edits do not shift this parameter.
- S_Net Client NumBytesToWrite is recovered by the common-first include closure. The original requirement was `(F(33297:FE:_this) & 0x8)==0x8`, or A=0x42 XOR F(_this) > B=0x4c XOR F(_this), high bits 0x1010000. This is a recovered relation, not a remaining loss.
- S_Net Client sm_AddOrQueueClientMessage: the final integer-index caller has the same seven direct call targets in the same order as native, but each call is two bytes late. The first inlined capacity calculation must zero edi early, load packet +0x36 into eax, then +0x38 into di. The selected code instead loads +0x38 into eax, copies it to edi, then loads +0x36 into eax. Flipping the integer-index sort leaves the 325-byte residue unchanged; this is a falsified index-sort discriminator. The coherent first-inline-getter order alone removes the entire 325-byte residue at extent 464: `0x42 XOR F(37092:BE:anonymous) > 0x4c XOR F(37092:BE:anonymous)` with high bits 0x1010000, equivalently the folded clone ID must have bit 0x8 set. The other getter occurrence is an incompatible extra constraint and is rejected. The old char-index conjunction (events 4472/4492) must not be misreported as the minimal proof for the new integer-index topology. Fresh final capture `r5-selected-snet-Client`, event 4243 at comparator consumer 0x4058e1, proves the complete-residue relation. The incompatible second occurrence is event 4274; alone it leaves 93 bytes. `remaining-proofs.json` retains all independent and joint trials; `final-snet-call-topology.json` records native instruction/call offsets.
- TCP sockaddr helper is unchanged: Server requires F(36336:FE:_ip) < 0x137 XOR F(36327:FE:_pCmdData); Client requires F(36350:FE:_ip) < 0x137 XOR F(36341:FE:_pCmdData), high bits 0x10000. Both fresh final discriminators are event 7 at merge-sort consumer 0x409324 in `r5-selected-tcp-{Server,Client}`; they remove every differing byte and reproduce native extents 264/288. Current source extents remain 266 versus native 264 on Server, 288 on Client. Genuine C-runtime includes, prototype cleanup, focused networking headers and public driver-header extraction did not restore the helper.

All five remaining rows have fresh, complete native-residue discriminators. The captures and unperturbed replays equal the selected build; `selected-captures.json`, `remaining-proofs.json` and `remaining-native-relations.json` retain the exact inputs and outputs. The remaining problem is an evidence-backed source/header form satisfying these relations and all strict peer constraints, not a relaxed matching rule.

### R6 recorded relations

`F(id) = (id XOR (id >> 16)) & 0xffff`. Preserve the displayed high bits. The native inequalities are inherited from the ledger's causal single/joint discriminators; the current IDs are freshly traced from `r6-sclient` (the retained s_client source). Event numbers are capture-local. `current-constraint-recipes.json` stores the full recipes. Source changes must still satisfy both-image peer conjunctions.

| Object / row | current native residue | unresolved native requirement |
|---|---|---|
| C_Util / byte `CMoArray::Insert` | absent, canonical 192 bytes at 0x102c0 | Recover genuine emission of this COMDAT while keeping byte WriteType and the newly strict caller. Direct WriteType rollback emitted Insert but lost WriteType (ledger control). Correcting the actual caller to native does not emit Insert. No ID predictor applies to an absent body. |
| s_client / `CMoArray<DBYTE>::Insert` | 3 bytes, first 0x40, 192 bytes | events 13848 + 13864: `0x10000 \| F(36860 FE anonymous) < 0x10000 \| (0x122 XOR F(36856 FE this))` and `0x10000 \| F(36854 FE index) < 0x10000 \| (0x122 XOR F(36856 FE this))`. |
| s_client / `NumBytesToWrite` | 22 bytes, first 0x2, 32 bytes | event 1951: `0x1010000 \| (0x42 XOR F(33297 FE this)) > 0x1010000 \| (0x4c XOR F(33297 FE this))`. Packet-before-manager dependency order restored this Client body but regressed the Server copy; rejected. |
| s_client / `WriteEndUpdateInfo` | 3 bytes, first 0x124, 512 bytes | events 7705 + 7721: `0x10000 \| (0x122 XOR F(38603 BE anonymous)) < 0x10000 \| F(38667 BE anonymous)` and `0x10000 \| (0x122 XOR F(38603 BE anonymous)) < 0x10000 \| F(38575 BE anonymous)`. |
| s_client / byte `WriteType` | 1 byte, first 0x69, 336 bytes | event 12464: `0x10000 \| F(39389 BE anonymous) < 0x10000 \| F(39378 BE tPtr)`. No uniform FE/BE/both shift in 0..512 satisfies it. The shared CSoundData proposal repairs the relative-clone history but is not safe globally. |
| s_client / `sm_ProcessNagledPackets` | 3 bytes, first 0xf9, 512 bytes (was 9 at 0x3c) | The packet-load-order part is repaired. Remaining events 8403 + 8419 require `0x10000 \| F(38864 BE anonymous) < 0x10000 \| (0x122 XOR F(38794 BE anonymous))` and `0x10000 \| F(38763 BE anonymous) < 0x10000 \| (0x122 XOR F(38794 BE anonymous))`. |

## Reproduction and delivery

`python scripts/header_chain_merge.py setup LABEL REVISION [--repository REPO]` archives ordinary source into a new private root, with local historical driver include copies. `build LABEL ROOT` runs all eight suites sequentially with explicit --root; `compare canonical LABEL` writes exact row/RVA/byte and protection details; `lanes LABEL` checks every lane-owned expected strict fact. The retained plans and snapshots pin each tested combination.

* `candidates/hc-merge/merge.patch`: best broad working-tree diff against da58e338, including new required transfer headers, helper scripts and this report. Tracked bytes come from git diff; new files are appended through git diff --no-index, without staging/index mutation.
* `candidates/hc-merge/merge-source.patch`: the same Mbest ordinary source changes without historical report/tool additions, for clean source reproduction.
* `candidates/hc-merge/zero-loss.patch`: independently applicable canonical-relative two-file subset; the broad patch must not be applied first.
* `candidates/hc-merge/{Mbest,Sfinal,Srepro,Mrepro}/`: build logs, complete statuses, unchanged-verifier comparisons, ordinary source and object snapshots.
* `candidates/hc-merge/summary.json`, `remaining-losses.json`, `other-nonstrict-changes.json`, `delivery.json`: compact totals, every remaining row, diagnostic deltas, patch/source identity and reproduction checks.

The initial private no-index export normalized mixed CRLF/LF bytes and was rejected by the source-hash check. Private candidate attributes were then fixed to `* -text`. Both delivered source patches apply byte-identically to their measured source snapshots, including mixed line endings; the complete merge export is also apply-checked against private canonical preimages. The rejected normalized export is retained solely as a failed packaging diagnostic.

`context.py next` failed on this worktree’s missing analysis/leverage.json after index initialization. The explicitly assigned merge scope and fresh suite/oracle evidence were used; no knowledge rule was changed. No commit, push, promote, reset, stash, checkout, history rewrite, oracle mutation, accepted-state edit or verifier weakening was performed. Only this worktree and its own candidate roots were written. Provenance/index publication remains the integrator’s job.

Returned-scope immutable receipt: [20261018T191112513610Z-hc-merge-f7980e4d248f.json](../recon/results/20261018T191112513610Z-hc-merge-f7980e4d248f.json).
