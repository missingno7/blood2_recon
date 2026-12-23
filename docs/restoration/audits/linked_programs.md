# Linked programs audit

## Current state

`python scripts/build_all.py NAME` links every program, and `scripts/linkcheck.py` compares the result with the shipped one. It asks more
than the function proofs do: which copy of a shared function the linker took, what each address in it points to, and what the global data,
tables, vtables, imports, exports and resources contain. Last run: 2026-12-23, all six engine programs.

- Every constant, string and vtable slot that has a known place in the original is equal in all six programs. In `soft.ren` the constant
  pools of two files differ behind the last known constant: the original has 65535 at 0x63df8, where ours has fill bytes, and the pool of the
  sky file starts four bytes earlier. Both are traces of functions that the linker dropped.
- No first-party function differs in `Server.dll`, `d3d.ren`, `soft.ren`, `softsnd.dll` and `ima.dll`. In `Client.exe` one does: the linker
  takes `WriteType<unsigned long>` from `ftserv.obj`, as in the original, and our copy there differs in four bytes.
- The other differing functions belong to the C library.
- "Unresolved" means that one address in a function could not be named on both sides, mostly because it points into the C library or into an
  unnamed constant pool. Nothing is known to be wrong there.
- The complete link command of the original (all objects and libraries in order) is unknown. So the programs are not equal as whole files.
  [link_layout.md](link_layout.md) recovers the order, [whole_image.md](whole_image.md) accounts for every byte.

## Renderer source

Both software versions use float mip scales and the four values `1.0, 0.5, 0.25, 0.125` in `soft_texture.cpp`. The table starts at retail `0x37af0` and SDK `0x33ae0`. `soft_model.cpp` uses the unsigned declaration from `r_console_vars.h`. The call in `r_PostInitializeDevice` reaches `r_DrawCommonInit` at retail `0x19c0` and SDK `0x1a80`. Three callbacks share the return at retail `0x27c00` and SDK `0x24120`. Both versions use the empty model-plane constructor at retail `0x8080` and SDK `0x81b0`.

The switch `SOFT_SDK242` in `r_quaternion_body.h` separates the two versions for `quat_ConvertToMatrix`. Retail needs compatible COMDATs with `d3d_model_core.obj`. ICL 2.4 needs a non-inline SDK definition to keep the exact copy at `0x9730`. D3D SDK needs out-of-line projection and transposed quaternion definitions at `0x22450` and `0x33cd0`. There is no accepted standalone SDK software projection row. The SDK software light-grid sample is an out-of-line definition at `0xe510`. Retail software already has its exact sample in `d3d_model_core.obj`.

Retail software `r_GetTriClipStatus` belongs to `soft_model_tris.obj`. The native biased triangle draw ends at `0x17db0`. The 896-byte clipper ends at `0x18130`, where the clipped triangle draw starts. The clipper's local Intel pool binds to `0x640b0`, including the float operand at `0x640f4`. Shogo has no standalone symbol for this helper. The software triangle unit shares the inline body in `r_triangle_clip.h`. D3D needs the ordinary definition in `drawmodel.obj` to retain its exact clipper at `0x8610` and its unclipped triangle drawer. There is no archive for the software helper. The ledger row to transfer is `drawmodel.obj!?r_GetTriClipStatus@@YAHKPAKPAVTLVertex@@11@Z` to the same symbol in `soft_model_tris.obj`, at the same native RVA and size.

Sprite lists and distance thresholds live with sprite drawing. Polygrid lists, the world-model queue and clip mask live with their software frame handlers. The light array lives with the code that appends lights. Texture state and tile lookup arrays live with the texture manager. The software device owns mode flags and sky texture pointers. The init and term unit owns the Z buffer and two scanline banks. The visibility walker owns its traversal state. The map shows the new data owners. The remaining shared frame and display storage has provisional Windows owners.

## Native contribution order

The `.order` files record each anchor beside its object. Sources are the strict ledger with public COFF owners and the renderer manifest locators for the identified shared helper bodies. Every recorded RVA has a strict ledger row. A folded function or shared COMDAT address does not give each emitting object its own native position. For instance, Client's constructor helpers at `0x1460` occur in several objects. A D3D clip specialization at `0x50e0` appears in several reconstructed world units. The software draw units share a helper address at `0x5e50`. These rows explain lower raw minima in objects later in the lists. Objects with no anchored code contribution keep the default order after the anchored inputs. Server, softsnd and ima use the default input order.

| Image | Recorded anchors / main objects | Descending adjacent anchors | Remaining precedence conflicts |
|---|---:|---:|---|
| Client.exe | 101 / 101 | 0 | `ftserv.obj` starts at `0x23730` and precedes `s_client.obj` at `0x45860`. The latter's exact `WriteType<unsigned long>` is at `0x23f70`, immediately after the native transfer functions. The relink picks `ftserv.obj`. The unsigned char and short copies pass. |
| d3d.ren | 41 / 43 | 0 | `drawpanningskypoly.obj` at `0x9430` precedes projection at `0xaaf0`. `d3d_sky_objects.obj` at `0x1a440` precedes `MatVMul_H` at `0x1b940`. Both selected copies still have unresolved Intel pool targets. |
| soft.ren | 52 / 55 | 0 | `soft_addpoly.obj` at `0x11310` precedes projection at `0x12a30`. Its selected copy has an unresolved Intel pool target. |

D3D selects the exact `d3d_ClipPolygon` body from `drawpanningskypoly.obj`. Six accepted object rows contain that exact native body at `0x9290`. The four checked `DoClip` copies come from `drawmodel.obj`. D3D keeps both folded constructor slots in positions 1 and 7, counting from one, and software keeps four folded slots. The current images each match the order of eight non-null C entries. Section placement, COMDAT ownership and source splits prevent deriving a full input sequence from native function addresses alone.

## Linked program comparison

`linkcheck.py` starts with named symbols, COFF extents and exact object functions. It binds native address operands by symbol and addend and follows initialized pointers and tables. Equal native literal packets with no binding establish the value only. The report lists each checked vtable slot and leaves ambiguous extents and runtime targets open. `discarded.verify` checks the listed open rows of `recon/discarded_copies.tsv`. `discarded.inexact` uses known object status rows and a map. The link audit covers more candidates and checks actual operand targets.

| Image | Equal code extents | Equal float / double / string address pairs | Equal mapped vtables / slots |
|---|---:|---:|---:|
| Client.exe | 2391 | 275 / 16 / 802 | 55 / 698 |
| Server.dll | 1680 | 194 / 10 / 428 | 43 / 499 |
| d3d.ren | 387 | 263 / 10 / 135 | 0 / 0 |
| soft.ren | 362 | 225 / 17 / 51 | 11 / 11 |
| softsnd.dll | 289 | 11 / 12 / 40 | 7 / 12 |
| ima.dll | 133 | 0 / 0 / 11 | 2 / 19 |

Software preserves import membership for 72 entries and D3D for 68. Import order differs in both. All seven section names and flags agree. Software's original and linked entry RVAs are `0x29ca0` and `0x29a00`. D3D's are `0x42800` and `0x424c0`. Software's `.data` has 177856 native and 158432 linked virtual bytes. Its `.data1` has 5920 native and 5696 linked virtual bytes. The renderer object-handler tables and checked console defaults agree.

| Image | Confirmed differences and scope of open rows |
|---|---|
| Client.exe | Wrong selected `WriteType<unsigned long>` body and cursor-group metadata. The two individual cursor payloads, hotspots and IDs agree. The two copies of the quaternion table that had no binding are explained in whole_image.md; 333 CRT data units still lack one. |
| Server.dll | Three first-party data names lack a native binding: `g_bUpdateServer`, `g_SSFile` and `g_BaseLeechDef` (`leech.cpp:57`). The 333 remaining unlocated data units are CRT. |
| d3d.ren | Selected projection and matrix copies above. All 95 console variable names and defaults agree since `DynamicLight` has its original name again. AppHeaders emission arrays and the native identity of `g_OURS_D3DFormatPayloadsByObservedTag` remain open. |
| soft.ren | Selected projection above. Three additional code differences are in the CRT `__fsopen`, `_fclose` and `__fassign` target checks. Native locations for `NODE_IN`, `NODE_OUT`, AppHeaders emission arrays and 264 CRT data units remain open. |
| softsnd.dll | No difference. The angle constant that this audit found wrong is corrected (`180.0f / 3.14159f`, `sound.cpp:45`). The 318 unlocated data units are CRT. |
| ima.dll | Both mapped vtables agree in all 19 slots. The entry body and the native locations of 250 CRT data units remain open. |

Client has 28 resource entries with 27 identical payloads. Type 12, ID 30977, language 1033 has original hash prefix `6dc649453b717b75` and linked prefix `1ae3e871bb24efad`. VC5 emits different cursor-group width, height, planes and bit-count fields. Client's two RC compilations preserve icon and cursor IDs. Server has two matching resources and D3D has one. The two resource-only game images match after timestamp and checksum normalization. The other six game images preserve ordered imports, export names and ordinals, resources and entry RVAs.

## Reproduce

```powershell
python scripts/link/pictures.py
python scripts/build_all.py Client.exe Server.dll d3d.ren soft.ren softsnd.dll ima.dll
python scripts/linkcheck.py build/game/soft.ren build/game/work/soft.ren/soft.ren.map assets/b2.1/soft.ren --library C:/tools/msvc5_sp3/VC/LIB/LIBCMT.LIB --library C:/tools/intel_cc_3.0_p98309/lib/libmmt.lib
```

`pictures.py` takes the icon, cursor and bitmaps from your own `Client.exe`; the repository does not contain that artwork. The other
programs need only the first `--library`. The output is JSON. Exit status 1 means that differences or open findings are listed, 2 that an
input is unusable.
