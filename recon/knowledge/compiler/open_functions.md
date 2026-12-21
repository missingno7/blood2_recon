# Open engine functions: what is known (2026-12-21)

Diagnoses of the two matching rounds of 2026-12-21 for functions that are still not exact. Their statements are right: all
match exactly in the other program, apart from helpers that exist in one program only. What differs is operand order, register choice or address form, which Visual C++ 5
derives from the internal numbers of symbols, and those depend on every name declared before the function. "Replay" means
forcing one internal compiler decision to prove a cause; it is never a proof of the source.

Do not repeat the forms listed as failed. New work needs new evidence about the original headers.
`cis_RestoreSurface` (Client 0xdc10) was on this list. It matched once clientde_impl_sys.cpp used the shared surface, renderer and file
headers instead of its own copies of their declarations. `w_TransformWorldModel` (Client 0x1c100) matched once the functions before it had
the forms that Shogo's debug and Linux programs show, and five layout checks of ours were out of the file.

## Client 0x475d0 sm_FlushUpdate
+0f je +33 vs +31. At +13 mov ax,[ebp+38h] vs xor edx,edx. The reversed word loads save two bytes in our build.
NumBytesToWrite ties at cost 101h. Event 5418 compares 42h and 4ch XOR 35546 (_pPacket), so bit 3 selects the load.
Mac Attach/Detach (7e8c/7f94) WriteWord instead of WriteType restores both loads and length, leaving only SIB bytes +168/+17e/+1c5.
It loses Client WriteEndUpdateInfo. Mac 8590 direct NumBytesToWrite without room, TracePacket GetData (84c0), and full packet API
with Mac calls do not solve the pair. Server 1c788 remained exact in the WriteWord trial.

## Client 0x47b10 WriteUnguaranteedInfo
+165 mov dl,[ecx+eax-1] vs [eax+ecx-1]. Only four SIB bytes differ, in instructions +165/+169/+17c/+1d1.
Inlining already agrees. Both call WriteType<WORD> at +6b (235e0) and inline the byte insert. Server 1ca0d is exact.
Mac 8d2c ToModel and typed writes agree. The trk_GetCurAnimIndex-style helper, Linux size local instead of cached flags,
and full packet API keep all four swaps. The first store compares the inlined allocation pointer t against loop index i.
For the loads and final insert A = receiver ID h XOR 122h compares against i and insertion index j. Larger key goes first.
Flush (h,i,j,t) = (37414,37466,37386,37483) needs A below i,j. Unguaranteed (37679,37734,37648,37751) needs A above both and t below i.
Replaying VC5 inline symbol order (44ac28, low 10 bits) over uniform shifts -512..511 gives both SIB patterns only at
218..233, 248..264, 280..440, 458..464. None keeps WriteEndUpdateInfo, sm_ProcessNagledPackets and strict byte/word writers together.
Related s_client WriteType bodies versus 23f70 (DWORD) and 491d0 (float) differ only in SIB bytes +6d and +69/+6d/+80/+d5 respectively.
First instructions +6b store [eax+ebp-1] vs [ebp+eax-1] and +67 load [eax+edx-1] vs [edx+eax-1]. No ownership claim.

## Client packet group: one source gives all four (not accepted)
sm_FlushUpdate, WriteUnguaranteedInfo and the linked WriteType copies 0x23f70 (DWORD) and 0x491d0 (float) all match in one ordinary build of
s_client.cpp with two changes:
- `#include "StdLith.h"` right after `servermgr_lt1.h`. S_Net.cpp includes it too; the exact position here is not proven.
- `WriteWord` instead of `WriteType` for the two attachment object IDs, as in the Mac program (7e8c, 7f94).

Client +4 and Server +0, but the copies of WriteType<BYTE> and WriteType<WORD> in s_client.obj stop matching (four address-form bytes each).
The linker discards those two copies: 0x1820 and 0x235e0 come from other objects, which stay exact. The gate protects every copy, so the
change is not accepted.
Both groups cannot match in one file with the template order that all sibling programs show. A fitted model of the compiler's numbering
reproduces about 17,000 comparisons and finds no common position in a million combinations. All 31 combinations of the October header
steps (header_chain/header_completion_branch.md) lose far more. That branch's claim that S_Net owns 0x23f70 and 0x491d0 is not proven; call
order favours ftserv for the first and s_client for the second.

## Client 0x3bef0 CheckIntersectOnMovement
+ba mov edx,[esp+1ch] vs mov edi,[esp+20h]. Only the three reloads through +c2 rotate from EDX ECX EDI to EDI EDX ECX.
C2 scheduler receives that order. Register allocator rebuild 10, boundary 934, emits split fragments in ascending live-range ID.
Changing child IDs for sources 2294/2296/2331 from 15/12/45 to 12/45/15 in replay gives all 3929 bytes. First split permutations did nothing.
Linux 707c4 flag order, AVP2 start cast and 0.01f leave the rotation. VEC_INDEX groups and free HasWorldModel (Mac 6a52c)
fail to fix it or lose peers. Mac 6ba0c and Linux construct two vectors but use only the destination copy.
Debug 37baf two copies, assignment and Jupiter vNewPos lose Server 173b0. No unused local added.
Third round: the cause sits earlier. Live range 45 is a spare freed at boundary 280, and boundary 905 frees 12 and 15 first in one batch
with bMoved, nIterations, bPushAway, bCollide and bWorldModel. Withholding that one free entry at rebuild 9 in replay gives all 3929 bytes.
137 uniform shifts (0 to 4096) never changed this function. Failed: shared node headers, AVP2 prototype order, CRT order, no physics_lt.h,
template Norm, non-inline Check or CollideAgainstWorld, scoped destination, byte flag. Needed: evidence of a different local lifetime.

## Client 0x28a40 ic_SetupModelNodeTransform
+0 sub esp,a8h vs a4h. Spill slots change at +2dc, then +30c lea ebp,[eax+edi] vs add edi,eax.
Inlined quat_ConvertFromMatrix events 3224/3277 compare mNode 33723 XOR index IDs 34725..7 XOR live-range keys.
A diagnostic +6 to live ranges 514/510/537 flips both and reproduces all 1015 bytes. Linux 66d64 local order has no effect.
Debug 25974, Mac 6308c and Linux support basis extraction and float-pointer conversion. Tracker getters, flip method, shared
object/world/model views, component stores, Init, Mag, Cross and returning division fail the target or peers.
DVector /= on both axes (Jupiter coordinate_frame.cpp normalization idiom) leaves 18 bytes and keeps Server f3df.
With animtracker.h at the model section it gives 1015/1015 but loses Client Apply, AlignRotation, EulerRotateX, SetupEuler,
UncompressRotation and Server Apply. The include alone lacks a use here. Rejected even as a source hypothesis for publication.
Third round: this function and `ic_SetupRotationFromMatrix` match together in one variant (shared world and object headers, the Linux order
of the two decoders), which loses Client ic_InterpolateRotation and ic_UncompressRotation and Server ic_UncompressSuperRotation.
Late shifts fix the model, early shifts fix the rotation; no uniform shift 0..127 before the functions fixes both.
Compiler-counter replay with +1 at Interpolate, -2 at Super and -13 or -11 at Uncompress gives both and keeps all 141 other exact copies in
that file, so the bodies are right and only declaration positions are missing. The +10h array with stride 34h in GetStandingOn is Node_t,
not WorldPoly_t.

## Client 0x28fe0 ic_SetupRotationFromMatrix
+4 sub esp,0ch vs 14h. Ours is 365 bytes, retail 335. The extra spills come from the order of the matrix subscripts. Three groups of key
comparisons decide it: events 3590, 4072 and 4125, built from pMat 33779 and the inlined i, j, k 34748..34750. Forcing all three gives all
335 bytes. Debug 28740, Mac 639b4, Linux 672aa and NOLF ltquatbase.cpp agree with the body.
Needed for both: the original declaration list between Counter, the math headers and the decoders. More uniform sweeps have poor prospects.

## Server 0x8670 MatMul
Likely owner de_objects.obj: its neighbours 0x838a, 0x8647 and 0x8884 are that object's. Our model_ops and de_objects copies share the same
11 differing bytes, +1b to +25. Retail adds the products of the first dot as 1,2,0,3, ours as 1,2,3,0. Client 1d2d0 is exact.
Reversing comparisons 2725 (1756fh, 1756ch) and 2727 (1020142h, 1020140h) in replay gives all 532 bytes. The preprocessed text up to MatMul
is identical in both programs, and uniform shifts 0..127 that fix Server (54, 58, 62, 118, 122, 126) never overlap those that keep Client.
Failed: Mac/Jupiter column order, AVP2 and Jupiter include order. Needed: evidence that the two programs compiled a different prefix.

## Server 0x1134d IntersectLine
+9f fld [ebp-10h] vs [ebp-14h]. Eight bytes differ. Retail dot orders ZYX/ZXY vs YZX/YXZ, after the callback.
Early products use root XOR endpoint IDs. Late keys use 1ec/1f0/1ed XOR 30381 or 30382. Client 31440 has the same baseline keys.
Replay -2 or -4 fixes Server but costs Client and peers. Debug 2aac0 and Linux 56644 support the current body.
FullIntersectLine callback, types and prototypes with/without dobject_lt1 and the Jupiter system header closure all fail.
For the observed +9 client-only system delta, replay of distinct two-pass dot orders over 128 residues with/without prototype
found no Server success preserving Client's dot order. No evidence for a different source split.

## Server collision.cpp
Offsets are function-relative, native then candidate. Counts exclude relocation bytes. See winner/Server.dll for paired listings.
- 0x279a DoPointCollision, 14/397. +0x4d fld [ebp-24h] vs fld [ebp-28h]. Both 437 bytes, 21 fld and 11 fstp each. Two Y/Z sorts differ. Scoping t or delaying dir broke Client.
- 0x2ee8 ClipBoxIntoTree2, 611/883. +0x130 je +0x434 vs je +0x432. At +0x151 mov edx,[edx] vs fld [g_WholeSphere.m_Center.x]. Native 1161 bytes, candidate 1159.
- Shogo local dot and CountAdder order did not close Clip. Reversing sphere comparisons 4593/4594 still leaves 608 differing bytes. Investigate node addressing and control flow before further dot changes.
- 0x1134d IntersectLine, 8 to 20/549 from the shared declaration. +0xa5 fld [ebp-14h] vs fld [ebp-18h]. Baseline first difference was +0x9f. No walker edits included.
- Scoping either side or intersectionT to the split closes all 577 Server bytes but loses Client 0x31440. Scoping both preserves Client and leaves Server open. Walker API and system includes failed joint retention.
- causal.py isolated pairs 2527/2680 (Point) and 510/539 (Line) in jointS/lineW replay. Each pair removes all respective unmasked differences in isolation.
- Stopped without an independent witness for further declaration changes preserving both images. Compiler replays and losing variants are excluded from the patch.

Third round:
- 0x36bb AddAndMoveBack matches once the inline helpers stand in the order that the retail, Mac and Linux programs suggest.
- 0x2ee8 ClipBoxIntoTree2: the body is right. The two missing bytes come from two late comparisons of the node address (events 4559 and 4560;
  keys 30694 XOR 1ch and 30941 XOR 160h). With these and the sphere and start-position pairs forced, our unchanged body gives all 1161 bytes.
  Server needs ID bits (g_WholeSphere & 48h) = 48h and (g_Pos & 48h) = 40h, Client needs 0 and 8. A shift between the two programs
  of 17 to 31 names would satisfy both; today it is 1.
- 0x279a DoPointCollision: matches in both programs with a shift of 10 or 22 names between them, but each time at least four Server functions
  are lost, first DoInterObjectCollisionResponse. Filters by those peers leave 23 and 25 as possible shifts.
- 0x1134d IntersectLine: needs the Server names 9 lower and the Client names unchanged. One variant does that without any loss: a header of
  ours that hides the object layer of de_world_lt1.h behind a switch and declares six world functions that the file does not use. It is not
  accepted, because its contents are chosen by their count and no sibling shows such a header. The order RayStack, then InsideConvex is
  Jupiter's. A real split of the header into two files lost 15 functions.
- What would help all three: a real list of the declarations that only one of the two programs saw (DE_CLIENT_COMPILE).
