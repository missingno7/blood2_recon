# Earlier bodies and TU context windows (2026-10-22/23)

Applies blupi_recon's SB2 window-survey lesson (sb2-matching, uncommitted `tools/c2trace/ctxwindows.py` and
docs/SB2.md round 3): when STRICT functions tolerate only ~[0,0] shifts, header totals are already right and the
remaining key-order decisions depend on ids consumed by earlier bodies. New tool `scripts/c2trace/ctxwindows.py`
(survey / plan / cross-image check). Lanes codex-huffbody (2 rounds), codex-geombody (2 rounds), codex-collbody,
codex-unlocated; reports in `lanes/`.

## Results

| Item | Outcome |
|---|---|
| Client `Huffman::Decode` 0x27920 (123 B), Client-only, written under DE_CLIENT_COMPILE | **STRICT, promoted** (recon/results/20261022T223517493034Z-worker-716272332d67.json); PopSmallest moved to its native position after Save |
| Client PopSmallest (1 B) | still open: with Decode's real cost its target needs -6 or +10 before Pop; no evidenced body supplies it |
| geomroutines `CPropTypeTable` / `g_PropTypeOrder` initializer chain (AVP2 genericprop_setup.cpp) | five functions STRICT in both images (engverify with relocations); +31 shared ids close Client gr_SetupTransformation (2 -> 0) but break Server's (0 -> 6). **Not promoted: owner decision needed** (gate refuses the loss); candidate `lanes/codex-geombody-round02.cpp` |
| collision.cpp, SMoveAbstract.cpp, impl_common.cpp | no unwritten native core bodies in either image (negative census) |
| Client NetMgr ReallySendPacket / CheckUnguaranteedInternal, ServerMgr sm_SetPortalFlags; Server MatMul | Client NetMgr.cpp / ServerMgr.cpp lack function locators (0x40290, 0x40a50, 0x582a0); real code differences remain (load order, size, out-of-line WriteType, float accumulation in a shared helper) |

## Findings

- Client and Server compile collision.cpp, Huffman.cpp and geomroutines_includes.cpp with identical front-end ids;
  each key-order target is STRICT in the other image with an incompatible window. No shared edit can close them:
  only content present in one image can (VC5-CTX-08).
- ctxwindows reproduced the known controls (PopSmallest +3, ClipBoxIntoTree2 +2, gr_SetupTransformation +1) from one
  capture each, in seconds, without probe compiles.
