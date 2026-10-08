# se_CreateData static 2.1 evidence

## Source/status
- Client.exe native extent: RVA 0x22af0, 346 bytes; decorated manifest symbol `?se_CreateData@@YAPAUSEData@@PAUSurfaceData_t@@HHPAPAD@Z`.
- Canonical assigned TU is `recon/engine/units/engine_avp2/effects.cpp`, currently a partial source file with only `SEData *se_CreateData(SurfaceData *, int, int, char **);` declaration and `InitPan` body. No se_CreateData body exists in canonical source.
- Exact source-level parameter ABI from decoration: `SEData *se_CreateData(SurfaceData *pSurfaceData, int bSetOrigin, int argc, char **argv)`; the second parameter's semantic role/name is sibling-guided. `int` matches the H mangle and 32-bit native argument checks.
- AVP2 semantic seed: `assets/external/gh_avp2_recon/src/client/effects.cpp`, `se_CreateData` lines 80-113, which has the matching operation sequence. Existing manifest documents original native TU/linkage as unknown (Shogo Mac adjacency suggests DemoMgr.cpp or setupobject.cpp at low confidence); AVP2's effects.cpp is only a descendant seed, not confirmed original filename.

## Native 2.1 flow
- RVA 0x22af6 pushes 0x40 then calls target RVA 0x1c6c0 = `dalloc_z`; return is used without a null check.
- Copies the three-float `P` at SurfaceData +0x0c into SEData +0x0c and `Q` at +0x18 into SEData +0x18. Explicitly zeroes SEData +0x24..+0x2c (normal). The zero allocator leaves other fields zero.
- Tests bSetOrigin (arg 2) and argc (arg 3), then calls target RVA 0x6670 = `ci_GetSurfaceBounds(pSurfaceData,&vMin,&vMax)`. If it returns false, O stays as passed in.
- With bounds, first uppercases argv[0][0] using target RVA 0x6d9c0. `C` sets O to the bounds midpoint; otherwise each of argv[0][0..2] independently selects min for `B`, max for any other uppercase letter.
- Copies resulting SurfaceData O at +0x00 to SEData O at +0x00 and returns allocation.
- Client VA 0x47f940 is 0.5f. The upper-case helper target VA 0x46d9c0 is CRT-style `toupper`; its implementation reads case-conversion state at Client VA 0x491e70. No additional first-party global is required by this body.

## Layout dependencies from native and seed
- `SurfaceData`: O +0x00, P +0x0c, Q +0x18 (three DVector values).
- `SEData`, 0x40 bytes: O +0x00, P +0x0c, Q +0x18, normal +0x24, speed[2] +0x30, offset[2] +0x38.
- Helpers: `dalloc_z(DDWORD)`; `ci_GetSurfaceBounds(SurfaceData*, DVector*, DVector*)`; `toupper(int)`.
- Candidate is not compiled or oracle-compared. It intentionally preserves target's argc>0-only check before indexing argv[0][1] and [2].
