# opus-o2ctx report (saved by the coordinator from the lane's final message; the harness refused .md writes to the lane)

STATUS: partial. No rows changed; no search.py run (no candidate gained without a loss).

## Findings

1. Mechanism 3a (Client-only content in today's sources): FALSIFIED for 11 of 13 TUs. `ppdiff.py` shows identical
   Client vs Server preprocessed text (same FE ids) for impl_common, MoveObject, serverde_impl, tcpdriver,
   model_construct, visit_pvs, intersect_line, clippoly, de_objects, geomroutines_includes, SoundTrack, SMoveAbstract.
   Only de_mainworld (w_GetInfoString + 3 prototypes) and Huffman (Decode) differ.
2. Mechanism 3b (per-image context in the ORIGINAL builds): SUPPORTED. quat_ConvertFromMatrix and
   ic_GetPerpendicularVector are strict at disjoint, alternating K in Client vs Server, at the top of impl_common and at
   line 186 (tables below). With identical ids no shared source/declaration satisfies both images (as fewindows found
   for gr_SetupTransformation, PopSmallest, FitIntoPushawayPlanes, DoInterObjectCollisionResponse).
3. Concrete test of 3b: dsys_interface.h ClientGlob block after bdefs.h, Client only (`dsys/cross.json`):
   impl_common +4 (quat_ConvertFromMatrix, ic_GetPerpendicularVector, ic_EncodeCompressRotation, ic_EulerRotateZ)
   -2 (GetStandingOn, ic_InterpolateRotation); geomroutines +gr_SetupTransformation; Huffman -Save;
   model_construct -model_GenerateGeometry. Net +5/-4 looks like a random shift: REJECTED. Included in both images
   (`ic_dsys.cpp`) it loses 3 Server rows (tchar.h/setjmp.h are shared content). Six TUs skipped (no direct bdefs.h).
4. Mechanism 2 (exit structure): VERIFIED by micro `micros/ret_tail.cpp`. `if(c) return 0;` and
   `if(c){return 0;}else{...}` give identical /O1 bytes but 2 vs 4 returns at /O2 (destructor tail per return).
   | Variant | Server /O1 | Client /O2 |
   |---|---|---|
   | f_a `if (c) return 0;` guards | 1 ret, 3 calls | 2 ret, 3 calls |
   | f_c second guard `if (c) { return 0; } else {...}` | identical to f_a | 4 ret, 5 calls |
   | f_d no destructor | 2 ret | 5 ret |
   Real case ClipPolyIntoBox: native jumps all three FALSE exits to one tail; ours duplicates the second guard's tail
   (scheduled differently, not cross-jumped). Exact native spelling not found; the Shogo /Od body (0x6c00) cannot
   distinguish. StartHMessageWrite's extra return comes from the CPacket::Init inline expansion (packet family).
5. Mechanism 1 (stack-home order as a source property): NOT SUPPORTED in 7 stack_slot_differs rows
   (quat_ConvertFromMatrix, ic_SetupEuler, ic_SetupModelNodeTransform, ic_AlignRotation, RotateWorldModel,
   obj_AddPolyGridToLeaves, ic_EncodeCompressRotation under the dsys block): the slot differences vanish under a pure
   count shift (e.g. native quat_ConvertFromMatrix keeps `i` in esi; ours homes it at [esp+0x10] and caches i*4,
   20 B vs 16 B frame; both vanish at Client K=1). They are downstream of id-dependent register choices.
6. RotateWorldModel constraint: strict in Client with +15..17 FE ids anywhere before it (bisect anchors lines
   50..1482). At line 1482 both images keep every strict MoveObject.obj row; Server is insensitive. Shogo debug body
   at 0x38d4f shows a StartPosInfo array constructor and two local constructors as genuine candidate content.

## Strict-at-K sets (3b)

| Function | Position | Client strict at K | Server strict at K |
|---|---|---|---|
| quat_ConvertFromMatrix | top | 1..2 5..6 10 13..14 17..18 21..22 26 29..30 | 0 3..4 7 9 11..12 15..16 19..20 23..25 27..28 |
| quat_ConvertFromMatrix | line 186 | 2..3 6..7 11 14..15 18..19 22..23 27 30..31 | 0..1 4..5 8 10 12..13 16..17 20..21 24..26 28..29 |
| ic_GetPerpendicularVector | line 186 | 1..2 5..6 13..14 17..18 21..22 29..30 33..34 37..38 | 0 3..4 7..8 11..12 ... 39..40 |

## Classification of the 31 in-scope rows (52 Client rows strict in Server minus other lanes' objects; 27,728 B)

| Class | Rows (Client bytes) |
|---|---|
| A1 uniform Client shift reaches them | quat_ConvertFromMatrix 368, ic_SetupEuler 736, ic_SetupModelNodeTransform 1024, ic_AlignRotation 624, ic_GetPerpendicularVector 608, RotateWorldModel 2304, obj_AddPolyGridToLeaves 672, gr_SetupTransformation 576 |
| A2 larger/non-uniform shift | ic_EncodeCompressRotation 848, ic_EulerRotateZ 224, MoveAttachments 224 (BE+166, RTM c1xx), PopSmallest 272 |
| B1 exit tail | ClipPolyIntoBox 784 |
| B2 /O2 inline structure | StartHMessageWrite 208, StartQuery 816, UpdateQuery 1120 |
| B3 x87/register choice in inlined code | ic_EulerRotateX 208, ic_EulerRotateY 240, ic_SetupRotationFromMatrix 368, w_TransformWorldModel 784, IntersectLineNode 800, ic_EncodeCompressWorldPosition 128 |
| B4 unclassified source form (no K reaches) | MoveObject 2400, CheckIntersectOnMovement 3936, DoSolidWMCollision 2144, CSoundTrack::Init 512, model_GetNodeTransform 1632, VisitPVS 1072, _RecurseAndFindContainers 576, si_RecurseAndFindObjectsInSphere 416, si_SetObjectFilenames 1104 |

Other constraints: obj_AddPolyGridToLeaves Client top window 18..21 / 26..29 / 34..37, Server insensitive; MoveObject
Server insensitive to RotateWorldModel shifts.

## Draft KB rules (id-less; coordinator integrates)

- VC5-CTX (INDICATED): complementary Client/Server count windows on a TU with identical preprocessed text mean
  per-image context in the original builds; no shared declaration fixes both. Test genuine DE_CLIENT_COMPILE or
  project header content Client-only against every consumer TU's strict rows.
- VC5-CF (MICRO): /O1 merges exits; /O2 duplicates epilogue and destructor tail per return; `if(c) return;` and
  `if(c){return;}else{}` are identical at /O1 and differ at /O2; duplicated tails are scheduled differently and are not
  cross-jumped. Evidence micros/ret_tail.cpp; ClipPolyIntoBox.
- VC5-LOC (negative): in a Client-only residue with a strict Server copy, stack_slot_differs is usually downstream of
  id ties; run a count probe before editing local declarations.

## Lane files

Tools list52.py, sbs.py, ppdiff.py, micro.py, dsys_cross.py; data scans/*.json, micros/ret_tail.cpp(+.out.txt),
dsys/cross.json; diagnostic copies ic_dsys.cpp, dsys/*.cpp, lst/ (not candidates). Blockers seen: `context.py`
"database is locked" under concurrent workers (nothing recorded).
