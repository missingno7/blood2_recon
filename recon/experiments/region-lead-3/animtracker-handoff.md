# Animtracker bounded recovery handoff

Owner scratch: `candidates/region-lead-3/animtracker/`. `tracker_fragment.cpp` drafts the seven requested ordinary C++ bodies (init plus six frontier methods). `simple_fragment.cpp` is an earlier, superseded Reset/IsStopped sketch; use the complete fragment only. Native byte evidence is in `native.asm` and `native-tail.asm`. All reads were static; no binary execution, compilation, registration, or canonical edits occurred.

## Source and ownership audit

There is no tracked `animtracker.cpp` or other canonical body source: `git ls-files` only returns the knowledge-region JSONs for this name. `git grep` finds declarations/calls, not definitions: client `clientde_impl.cpp` lines 3651–3665, server `server_extradata.cpp` line 33, and server `S_Object.cpp` line 58. The context service cannot produce HOT context because there is no manifest TU entry (`context.py context --tu animtracker` reports zero matches); the supplied `regions/Client_exe_animtracker__8bc169b2b9` JSON is a derived frontier record rather than an accepted source cluster.

Historical ownership is consistent with one `animtracker.cpp` TU: `docs/seed_pass/jupiter_legacy.md` §3 assigns Client `trk_*` to AVP2 `src/model/animtracker.cpp` but rates structural support weak (0.10–0.29; AVP2 0.55, ModelEdit snapshot). Shogo Linux sibling symbols corroborate `trk_Init`, `trk_Update`, `trk_IsStopped`, `trk_SetCurTime`, `trk_SetCurAnim`, and `trk_Reset`; the source is an ancestry guide, not a matching implementation.

The frontier's six listed bodies account for 760 native bytes: Client `0x1060/27` Update, `0x1080/50` IsStopped, `0x10c0/75` SetCurTime, `0x1110/155` SetCurAnim, `0x11b0/44` Reset, and `0x11e0/409` ScanToKeyFrame. The same absent TU has uncounted `trk_Init` `0x1000/95`, and source-static helpers `trk_ProcessKey` `0x1380/130` and `trk_NextPositionFrame` `0x1410/77`; the complete source-absent extent evidenced so far is 1062 bytes across nine functions. The two helper bodies are lead-owned. `trk_Init` is inferred from Shogo sibling symbol and confirmed by the native initialization pattern; it was omitted from the derived frontier. Other following routines at `0x1460` and `0x1490` have callback-stride loops and are outside this TU's tracker functions; `bm_BindModule` begins at `0x14d0`.

## ABI facts for lead-owned view

The parent supplied the complete target views. Native confirms a 0x44-byte tracker: callback +`0x0c`, user +`0x10`, model +`0x14`, current key +`0x18`, flags WORD +`0x1c`, transition WORD +`0x1e`, previous anim/frame/time/index +`0x20/+0x24/+0x28/+0x2c`, current anim/frame/time/index +`0x30/+0x34/+0x38/+0x3c`, percent +`0x40`. Model's anim pointer/count are +`0xf4/+0xf8`. The target animation record is 0x74 bytes with keyframe pointer/count +`0x34/+0x38`; keyframes are 0x2c bytes with time +0, string +`0x1c`, key type +`0x20`, callback +`0x24`, user +`0x28`.

Client `SetCurAnim` returns a byte/DBOOL (native AL=0 on invalid index, AL=1 on success), unlike the stale `void` declaration in `clientde_impl.cpp`; the private fragment uses DBOOL and does not edit shared declarations. `g_TrackerInterpolationDurationMS` is the lead's OURS name for integer data at VA `0x487784` (current value 200); code uses the mutable value rather than hardcoding it. `ScanToKeyFrame` wraps the WORD transition accumulator, compares its zero-extended value to this global, and on overflow resets then carries the excess delta onward.

No strict result or before/after gate was measured, per brief. The next useful step is parent integration of both helpers and this body fragment into the owner TU, using the supplied independent ABI header and unchanged gate.

Lead's second-oracle note: the shared Server.dll tracker TU has a parallel nine-function layout at `0x1000/85`, `0x1055/26`, `0x106f/42`, `0x1099/72`, `0x10e1/124`, `0x115d/46`, `0x118b/295`, `0x12b2/122`, and `0x132c/64` (876 bytes). This reinforces shared historical `animtracker.cpp` ownership while requiring image-specific compilation verification; the private Client bodies above were not assumed byte-identical to Server.
