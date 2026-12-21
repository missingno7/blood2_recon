# Open engine functions: what is known (2026-12-22)

Diagnoses of the two matching rounds of 2026-12-21 for functions that are still not exact. Their statements are right: all
match exactly in the other program, apart from helpers that exist in one program only. What differs is operand order, register choice or address form, which Visual C++ 5
derives from the internal numbers of symbols, and those depend on every name declared before the function. "Replay" means
forcing one internal compiler decision to prove a cause; it is never a proof of the source.

Do not repeat the forms listed as failed. New work needs new evidence about the original headers.
`cis_RestoreSurface` (Client 0xdc10) was on this list. It matched once clientde_impl_sys.cpp used the shared surface, renderer and file
headers instead of its own copies of their declarations. `w_TransformWorldModel` (Client 0x1c100) matched once the functions before it had
the forms that Shogo's debug and Linux programs show, and five layout checks of ours were out of the file.

## Ruled out for all of them: how the compiler was called
Three theories were measured on 2026-12-21, because options and file lists belong to a project and could differ between the two programs:
- 41 option variants on the six files with open functions, in both programs (/Zi /Z7 /Zd /Gm /FR /Fr /FD /YX and combinations, /GX /GR /GF /MD
  /Ob1 /Ob2 /Oi /Oy- /Op /Oa /Ow /G3 to /G6 /W4 /J /Zp8 /vmg and others). No variant gains a function. /Zi, /Z7, /FR, /GX and, in two files, /YX
  lose accepted ones, so the options in the manifest are confirmed.
- One `cl` call for all files of a program, as the IDE did it ("Generating Code..." once), in alphabetical and in address order (94 Client
  files, 50 Server files, those with the default options). Every accepted function stays exact and no open one becomes exact.
- The length of the source path, which another VC5 SP3 project reports as an influence: 20 lengths (up to 140 characters longer) of
  collision.cpp, MoveObject.cpp and intersect_line.cpp in both programs. No function changes.

## A release ASSERT uses a symbol number
The game's own `StdLithDefs.h` defines ASSERT as `assert`, which is `((void)0)` in a release build. One such statement moves every later function of
the file by one name (measured on MoveObject.cpp), while the empty ASSERT of our `bdefs.h` costs nothing. The Shogo Mac program calls its assert
handler with the source line at each site, so the sites can be read there. Add one only with such a site.

## Client 0x23f70 WriteType<DWORD>: the linked copy is open
The original program took this function from ftserv.obj (it follows fts_MaybeSendDataBlock). Our ftserv copy differs in one address-form byte.
The copy in s_client.obj is exact and gives the strict row, but the linker discards it. This is the only linked copy in Client.exe or Server.dll
whose bytes differ although another copy is exact. With `#include "StdLith.h"` in ftserv.cpp the linked
copy is exact too. The same include breaks `CMoArray<BYTE>::Insert` in ftserv.obj of Server.dll (0xb6dd), and there the original kept exactly that
copy, so the include is ruled out. No other header that compiles there, and no other order of its includes, fits both programs.

## Client packet group (matched)
sm_FlushUpdate (0x475d0), WriteUnguaranteedInfo (0x47b10) and the linked WriteType<float> (0x491d0) match with two changes in s_client.cpp:
- `WriteWord` instead of `WriteType` for the two attachment object IDs, as in the Mac program (7e8c, 7f94).
- `#include "StdLith.h"` right after `servermgr_lt1.h`. Later engine versions include it in bdefs.h. In ftclient.cpp the same include makes the
  linked WriteType<WORD> (0x235e0) exact. It breaks strict functions in about fifteen other files, so it is no general rule for this engine.

The copies of WriteType<BYTE> and WriteType<WORD> in s_client.obj stop matching. The linker discards both and keeps the exact copies of
C_Util.obj and ftclient.obj. [CORRECTIONS.md](../../../docs/CORRECTIONS.md) has the rule and `recon/discarded_copies.tsv` the two rows.
A fitted model of the compiler's numbering finds no common position for both groups in one file.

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
Fourth round (2026-12-22): at rebuild 10 the pieces of split ranges take numbers in this order: three flags, constant 1 three times, constant 0 four
times, bStopped twice, then the Delta pointer, the MaxBox pointer and the offset. Exactly one more piece before those three gives the original
order. `(!bClosestIsT1 || m_Delta[i] > 0.0f)` in the second block does it and leaves one wrong jump, so it is a diagnosis only. 92 tie flips and
6,326 generated variants gave nothing. Look for a source form that adds one flow edge or one use of a constant without leaving code.

## Matched on 2026-12-22: ic_SetupModelNodeTransform, ic_SetupRotationFromMatrix, Server MatMul, Server IntersectLine
No statement of the four functions changed. The declarations before them did, each with its own evidence:
- `dsys_interface.h` includes the engine base types after the client-only `ClientGlob`, as Jupiter's kernel header does. This is a genuine
  difference of 9 or 10 names between the two programs, the one MatMul and IntersectLine needed.
- `de_world_lt1.h` is split. `de_bsp_lt1.h` has the BSP, nodes, leaves, polies and world data; the full header adds the main world and the
  loader, as AVP2 separates `de_world.h` and `de_mainworld.h`. An earlier split lost 15 functions because of the typedef `WorldPingFn`: the
  load callback is now declared in the record, like the effect callbacks above it.
- impl_common.cpp uses these headers and `dobject_lt1.h` instead of its own copies of the world and object views, has no repeated prototypes, and
  places each rotation decoder before its first caller (AVP2, and the order of the copies in Server.dll).
- de_objects.cpp has its system headers and `StdLith.h` at the top. intersect_line.cpp includes the engine's base headers, the BSP and the objects.
  The callback and request types are in `intersect_line_lt1.h`, as in Jupiter's `intersect_line.h`.

Weak points, inferred only: the exact include order of de_objects.cpp and intersect_line.cpp (no sibling has the whole list), the order of the local
`i` in ic_GetFileList, the macro in ic_ReadCompressWorldPosition and the missing casts in the rotation reader.

General lesson: a private copy of a shared structure in a .cpp file is the first suspect when a right body does not match. Next come repeated
prototypes and the place of a client-only block.

## Server collision.cpp
Offsets are function-relative, native then candidate. Counts exclude relocation bytes. See winner/Server.dll for paired listings.
- 0x279a DoPointCollision, 14/397. +0x4d fld [ebp-24h] vs fld [ebp-28h]. Both 437 bytes, 21 fld and 11 fstp each. Two Y/Z sorts differ. Scoping t or delaying dir broke Client.
- 0x2ee8 ClipBoxIntoTree2, 611/883. +0x130 je +0x434 vs je +0x432. At +0x151 mov edx,[edx] vs fld [g_WholeSphere.m_Center.x]. Native 1161 bytes, candidate 1159.
- Shogo local dot and CountAdder order did not close Clip. Reversing sphere comparisons 4593/4594 still leaves 608 differing bytes. Investigate node addressing and control flow before further dot changes.
- causal.py isolated the pair 2527/2680 (Point) in replay. It removes all unmasked differences.
- Stopped without an independent witness for further declaration changes preserving both images. Compiler replays and losing variants are excluded from the patch.

Third round:
- 0x36bb AddAndMoveBack matches once the inline helpers stand in the order that the retail, Mac and Linux programs suggest.
- 0x2ee8 ClipBoxIntoTree2: the body is right. The two missing bytes come from two late comparisons of the node address (events 4559 and 4560;
  keys 30694 XOR 1ch and 30941 XOR 160h). With these and the sphere and start-position pairs forced, our unchanged body gives all 1161 bytes.
  Server needs ID bits (g_WholeSphere & 48h) = 48h and (g_Pos & 48h) = 40h, Client needs 0 and 8. A shift between the two programs
  of 17 to 31 names would satisfy both; today it is 1.
- 0x279a DoPointCollision: matches in both programs with a shift of 10 or 22 names between them, but each time at least four Server functions
  are lost, first DoInterObjectCollisionResponse. Filters by those peers leave 23 and 25 as possible shifts.

Fourth round (2026-12-22). D is the number of a name in the Client minus its number in the Server, now 1:
- The Mac program has no ASSERT in any function of this file, so release ASSERT statements are no source of names here.
- DoPointCollision cannot match at D = 1 by reordering its own ten locals: `dir` and `intersectPlane` would have to be 16 names apart.
- At D = 7 (Server 6 names lower) it matches, and only StairStepCollide2 is lost, if MoveToFrontside also stands before CollideWithWorld and
  DoObjectCollisionResponse is declared before CalculateCollisionResponse. Neither move has a witness, and no source of the 6 names is known.
- ClipBoxIntoTree2 with StairStepCollide2 needs D = 23, 25 or 27. In a model of the comparisons no layout then fits DoInterObjectCollisionResponse.
- `setjmp.h` only for the Client (15 names) loses functions in six files.
