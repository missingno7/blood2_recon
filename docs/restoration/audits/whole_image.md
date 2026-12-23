# Whole-image verification

`engverify.py` proves COFF function bodies against a shipping PE. The whole-image driver replays the accepted locators, including the authentic CRT new/delete objects and library funclet layout. It reports separately the current source inventory and every original inventory row that exceeds fresh strict evidence. A locally stale name can be reconciled with an exact function of the same original extent when the current MAIN ledger records that identity and the workspace object reverifies under it.

`pecompare.py` supplies the PE reader and the released-game function gate. Its address-masked function finder does not prove a linked contribution. `coff.py` supplies section extents, symbols, relocations and archive members. `linkcheck.py` supplies map validation, ownership, the legacy function/object diagnostics and renderer table and CRT checks. Its individual unresolved binding counts remain in the JSON as legacy diagnostics. `discarded.py` checks selected copies for the recorded discarded-copy exceptions. It does not own every linked byte.

`imagegraph.py` places selected COFF sections, COMMON allocations, named import slots and import thunks. Map definitions and exact same-slot aliases witness linked ownership. Entry points, exports, fresh strict signatures, ordered CRT sentinels and unique complete literal matches supply placement candidates. Each paired section compares its full non-fixup payload, verifies the type and encoded addend of each fixup, and places the destination contribution in both images. It reports conflicting placements and overlapping intervals. A fold needs equal checked contents and matching fixup recipes on shared intervals on both sides. A one-past address requires the checked extent. A displacement outside that extent needs a witness in the machine code for the bounds of the access, including its width: a counted loop, or a signed range check of a character directly before the access with no other way in (`__output` of the C library: 0x20 to 0x78, exactly the 89 entries of its table). Reverse propagation from failed obligations computes the greatest surviving relation, so a closed cycle can prove itself. Zero-fill placed by one reference remains a separate category unless a paired neighboring contribution bounds it.

The report compares the HIGHLOW site set with the PE table wherever it exists. The PE relocation records are credited when their serialized blocks regenerate. Client.exe has a weaker raw dword scan for in-image values and a named-IAT thunk search. Neither scan claims an independent complete site list. PE import and export records are resolved by names, ordinals and targets. Resources are paired by type, name and language. Header changes and section geometry remain visible. Proven alignment gaps need the next contribution's alignment and verified fill. Archive search uses masked code and available relocation-site evidence to suggest library members for unowned or unexplained original executable ranges. The candidates remain diagnostic, with the full archive path and matched extent in the JSON.

The map lists a function that LINK merged with an equal one under the object of the surviving copy. If that object does not define the name, the first linked object that does define it stands for the function. Plain data of a linked object that nothing refers to is placed by its complete content, if that occurs exactly once. If it holds an address, the free data words with that address are its possible places. N equal contributions need exactly N such places; which one lies where makes no difference to the contents. The same counting rule places the start-up entries (`.CRT$X..`) of merged functions. A library member whose code LINK merged away completely is read too, if it alone defines a name that the map lists elsewhere.

**Displaced** bytes are equal in contents and references and differ only in placement. They never count as proven, and they keep the levels below from closing. The check works on parts. A data contribution is cut at its named symbols, and each part may lie anywhere. A read-only contribution may stand for several identical original copies. A part holds when

- its bytes equal the original's outside the fixups, and the relocation sites agree;
- every fixup leads to a part that holds, at the matching address in both images;
- a writable part has exactly one original address, and no two parts overlap (identical read-only ones excepted).

A part ends after the last byte that an instruction can reach, if every reference is a direct access of known width and only zero bytes follow. If an address is passed on or indexed, the part reaches to the next symbol. COFF gives no size for the last variable of a zero-filled block, so less than one alignment step at its end may be fill. An address just outside its variable (`table[-1]`) counts if another reference finds the variable at the same place. An unused part of a data block can be placed by its unique content. What stays unknown is the order of the parts, and parts that nothing refers to and that are not unique.

`tools/restore/mutate_image.py MODULE` tests the comparison itself. It alters settled bytes and addresses of the original image in memory and compares again. On 2026-12-22, 480 altered places in the six programs were all noticed, while the unaffected parts of the images stayed settled.

For every contribution that is neither proven nor displaced, the JSON names the first failure behind it (`cause`): object, section, offset, original address and reason.

| Level | Required evidence |
|---|---|
| FUNCTION_STRICT | Fresh strict witnesses cover the first-party function scope. |
| LINKED_CODE_STRICT | Executable scope closes on both sides, including contributions, targets and padding. |
| LINKED_DATA_STRICT | Initialized and zero-filled objects, ordered tables and their references also close. |
| IMAGE_STRUCTURALLY_VERIFIED | All file and virtual zero-fill bytes close, including loader metadata. |
| IMAGE_EXACT_EXCEPT_BUILD_METADATA | Whole-file equality after the narrow metadata normalization. |
| IMAGE_BIT_EXACT | Literal whole-file equality. |

Reports partition each image into proven, placed by one reference, derived, displaced, different and unexplained bytes. First-party function bytes use a separate denominator. Every category stays in the image denominator and reviewed findings still block promotion. Structural proof permits different placement and leaves address arithmetic across objects and runtime equivalence outside its guarantee. Exchanging indistinguishable zero-filled or identical targets can leave an automorphism of the observable graph. A lone reference to each supplies placement evidence only. A pointer to a separately anchored same-signature callee is checked by target identity.

Run `python -B scripts/imageproof.py --build ima.dll` with `BLOOD2_ORACLE_ROOT` set. Build receipts cover the map, image, objects and available link inputs. Use `--archive-root` with a saved report for the optional library census. Run `python -B scripts/test_imagegraph.py --ima` for synthetic mutations and private ima.dll controls under `.trial`.

## Result in the main repository

2026-12-24, after the original function order of the server files, the quaternion header in every unit that had it, and the split of
two client files: all six programs were linked again in the main repository and compared from fresh build receipts. Every program has the level FUNCTION_STRICT. Bytes of the original by class, and the unexplained bytes of our file:

| Program | proven | one reference | derived | displaced | different | unexplained | unexplained in ours |
|---|---|---|---|---|---|---|---|
| Client.exe | 448,284 | 1,044 | 10,129 | 94,670 | 436 | 68,177 | 65,569 |
| Server.dll | 242,739 | 12 | 21,189 | 75,802 | 96 | 378 | 115 |
| d3d.ren | 188,846 | 8 | 23,176 | 165,708 | 100 | 818 | 158 |
| soft.ren | 338,139 | 8 | 20,227 | 59,288 | 100 | 734 | 170 |
| softsnd.dll | 90,619 | 4 | 9,694 | 8,293 | 86 | 160 | 169 |
| ima.dll | 61,232 | 4 | 8,226 | 4 | 68 | 90 | 102 |

The mutation test ran there with five runs of eight places for each program: 240 altered places, all noticed, and in every run at least
23,979 bytes stayed settled. The open causes are listed in
findings.tsv.

## File borders and headers seen in the data

`quat_lt1.h` has a static table of three numbers (1, 2, 0). Every unit that includes the header keeps its own copy, also if nothing uses
it. The compiler writes this table before all string literals of the object. So the copies in the original show two things:

* **Which files include the header.** The copies lie in the order of the objects. Server.dll had copies for `S_Net.cpp`, `ServerMgr.cpp`,
  `SMoveAbstract.cpp` and `SoundData.cpp`, among others, where ours had none. They have the header again, and the data between now lies at its
  original address or 16 bytes off.
* **Where a file ends.** Strings before a table belong to an earlier object. The strings of `ctik_ShowTickStatus` stand before the table of
  `clientde_impl.cpp`, and the strings of `CClientMgr::SendUpdateUnGuaranteed` before the table of `C_Util.cpp`. Later versions of the engine
  have these functions in `client_ticks.cpp` and `cnet.cpp`, and so has this source now. `ci_IntersectSegment` stands between
  `client_filemgr.cpp` and `client_ticks.cpp`, in Shogo's Mac build too, and got its own file under an invented name.

Open: `collision.cpp` and `SoundInstance.cpp` have a table in our programs and none in the original, but without the header some of their
functions change. Client.exe has two more tables, one after `bdefs.cpp` and one before `SMoveAbstract.cpp`. They belong to
objects of which no function is in the program, and no source names them.

Two tools came out of this work. `scripts/function_order.py` compares the order of the functions in a file with their addresses in the
original. `tools/restore/headerfit.py` finds the numbers of extra declarations, or the headers, with which a file is exact. A hit alone is no
reason for an include; the header needs a witness of its own.

## Functions the linker dropped

A function that nothing calls is not in the image, but its data can be. The linker removes the unused code (`/OPT:REF` works
on the separate sections of functions), while static variables and the literal pool of the object belong to sections that stay.
Bytes between the variables of two neighbouring units that no known code uses are therefore a trace of a missing function.

* `soft.ren` 0x43f10..0x47dd0 (16,064 zero bytes) and 24 literal bytes at 0x6400c come from `r_RasterizePoly2`. Shogo's Linux
  build has the function at 0x2af3c with static `sideCoords` and `texInfo` arrays of the same total size. The body follows that
  code; Blood II has no code to compare it with, so it is not counted as a matched function. The order of the two arrays inside
  the gap cannot be seen in the image.
* `Math::ATan2` in `gamemath.cpp`: its seven VC5 constants stand at Client.exe 0x7f96c and Server.dll 0x42440, in the order of the
  function in Shogo.
* Both `Eul_FromHMatrix` functions in `eulerangles.cpp`, Server.dll only: the tables `EulSafe` and `EulNext` at 0x470b0 in front of
  `bdefs.obj`, and the constant 0.016 at 0x421e0.
* `g_Masks` in `Huffman.cpp` has 32 entries, as in Shogo, and not the 8 that the code uses.

Such a function is written from Shogo and Jupiter, declared `not_linked` in the manifest, and never counted as matched. Open: the
constants of dropped functions at the end of `model_ops.cpp`, Client.exe 0x7fb24 and Server.dll 0x425c8. Shogo's file has the same constants
in the same order: `model_InterpolateDVertices` (16384, 1/16384), `model_GetAnimBox` (100000, -100000, -0.005), `model_CompareVerts`
(0.001 as a double made from a float) and `model_SetAnimFramerate` (1000). -1, 0.00001 and 0.5 in between fit `model_RotateAnim`. So Blood
II had these functions. We do not write them: the Blood II bodies are unknown, and the exact `model_RecurseAndCreateTransforms` of
Client.exe allows only a multiple of 32 more declarations in this file. A body adjusted until the count fits would prove nothing.

What else is left among the unexplained bytes, apart from fill bytes:

* **Client.exe, one function.** The linker keeps the copy of `CPacket::WriteType(unsigned long)` from an object where our copy differs in
  four bytes. Everything that reaches it stays open, among it the function tables of the client and server interfaces at 0x7f438
  and 0x7fe00. Their entries are the right functions.
* **Constants no code refers to.** 7, 200000 and 500 at Server.dll 0x42598 come from `model_Create`, and 120 at 0x42338. Our Server.dll has them
  in the same place in the order. The check does not place them, because nothing points to them.
* **Interface identifiers that occur twice.** Some GUIDs stand at two places in both programs, and nothing decides which copy is
  which.

## Traces that led back to source

Bytes that no part of our programs explained have shown missing source several times:

* Four DirectPlay service provider identifiers (Server.dll 0x47800, Client.exe 0x87230) are a table of `DPlayDriver2.cpp`. An
  earlier version of this page took them for unused parts of `dxguid.lib`. That was wrong.
* `g_MipmapTable` and `MIPMAP_DIST1` (d3d.ren 0x4e0d0, soft.ren 0x370c0) are defined in Shogo's `3d_ops.cpp`, the first file of both
  renderers. No code uses them.
* `g_Prev`, `g_Next` and `g_Next2` (soft.ren 0x379b0) are tables of `soft_model_tris.cpp`, also with Shogo's names.
* The constants 1, 0, -0.1 and 0.1 after those of `IntersectLine` (d3d.ren 0x57114, soft.ren 0x63b64) belong to `IntersectLineNode`. So
  the renderers compiled the engine's complete `intersect_line.cpp`, as AVP2's source tree also shows. We now do the same, and two
  copies of the file are gone.
* The renderers also compiled the engine's complete `model_ops.cpp`: Shogo's Linux renderers contain all 39 functions of it, and the
  engine's text gives the machine code of all functions that Blood II's renderers kept. Our renderers still have these functions
  in `d3d_model_pose.cpp` and `d3d_model_quat.cpp`. The constants at d3d.ren 0x59290 and soft.ren 0x63b80 belong to one object together
  with those of dropped functions, whose Blood II bodies are not known (see above). Only the model types are shared.

## Layout replay and Rich record

The fresh-build receipt covers the verbose LINK trace, response file and traced inputs. The checker replays COFF sizes and alignments in input order within each map group, including empty and unnamed sections. A group must reproduce every known linked contribution address and its end. On the original side, replay must fit between independently checked neighbours and reproduce the intervening bytes and zero fill. In ima.dll the replay accounts for the empty contribution that aligns the end of `ctype.obj`, the unnamed initialized bytes of `tzset.obj`, and its separate zero-filled contribution. Replay stops at the first COMMON allocation. Main `.text` groups with unreproduced addresses, synthesized import contributions, and original ranges without matching bounds stay open.

The DOS stub is compared with LINK's output. The Rich record is decoded, and its rotate-left checksum and zero padding predict `e_lfanew` on each side. VC5 LINK seeds the checksum with the DOS header and stub length of 0x80. The stub bytes are checked separately. The JSON reports the unmarked object counts and names the tool, build and count differences as RICH findings. An unequal record counts as different.

Fresh builds kept all six programs at FUNCTION_STRICT. Each previously proven, one-reference, displaced, derived or different byte kept its status. Before and after counts are shown as unexplained / different.

| Program | Original | Linked |
|---|---:|---:|
| ima.dll | 559 / 4 → 90 / 68 | 543 / 4 → 102 / 52 |
| softsnd.dll | 676 / 22 → 160 / 86 | 688 / 22 → 169 / 94 |
| Server.dll | 1,216 / 24 → 923 / 104 | 505 / 193 → 116 / 257 |
| Client.exe | 69,259 / 364 → 68,922 / 436 | 66,223 / 527 → 65,716 / 615 |
| d3d.ren | 1,589 / 20 → 1,025 / 100 | 778 / 583 → 110 / 647 |
| soft.ren | 17,839 / 24 → 17,294 / 104 | 799 / 520 → 166 / 584 |

Targeted mutations changed three newly closed original file offsets in ima.dll and three in softsnd.dll. The checker detected all six.
