# Open engine functions: what is known (2026-12-22)

The Client and the Server have no open function since 2026-12-22. The file stays as a record of what was tried and why it failed.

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
handler with the source line at each site, so the sites can be read there. Add one only with such a site. DoSolidWMCollision has one.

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

## Client 0x3bef0 CheckIntersectOnMovement (matched on 2026-12-22)
The function was right; its inlined helper DoSolidWMCollision was not. Three edits there, none in the function itself:
- `return FALSE` at the end of the collision branch, separate from the one at the end of the function. The Shogo Mac program has two returns
  (0x6b464 and 0x6b46c), and so has Jupiter. The missing return changed the register allocator's free list five rebuilds later.
- The release ASSERT of Mac 0x6b20c (line 423), also in Jupiter.
- The first push branch leaves early when the objects no longer intersect. This spelling is inferred from the jumps at Client +0x8bc.

General lesson: when tracing shows a different flow graph and the body agrees with every sibling, compare each inlined helper with the
siblings return by return. A missing `return` leaves no code in the helper's own copy, and all earlier rounds had searched only the caller.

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

## Server collision.cpp: solved on 2026-12-22
DoPointCollision (0x279a) and ClipBoxIntoTree2 (0x2ee8) are exact, and so are all other functions of the file in both programs. No function body changed.
The file had private copies of DObject, SMoveAbstract, CollideRequest, CollideInfo and other declarations. It now takes them from shared
headers in the order of Jupiter's collision.cpp, with AVP2's packet, tracker, counter and math includes. The client-only names in those headers put every Client name 9 numbers after its
Server name (D = 9; it was 1). The two pointers `g_pCollideInfo` and `g_pRequest` are zero-initialized, as in the Shogo Linux program's .data.

Earlier rounds concluded that ClipBoxIntoTree2 needs D = 23, 25 or 27, and that a group of 22 or 24 client-only names is missing. Both are wrong: they
assumed the old order of the globals and functions. A bound of this kind holds only for the layout it was computed with.
The steered form of DoPointCollision (`intersectPlane` declared first) was never published and is not used.

What is inferred: the exact order of definitions. Shogo Linux, Mac and debug, Jupiter and AVP2 support most of it. No source supports the place of
SimpleBoxBSPIntersect, the grouping of the forward declarations, the place of the two pointers among the globals and the `quat_lt1.h` include
(MoveObject.cpp has it in the same place). These were chosen because the whole file then matches. The search found 1,208 layouts in nine orders of definition that pass the
masked comparison, and the published one is one of them, so the match does not prove this order.
