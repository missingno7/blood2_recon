# luna-order result

Scope: `clientde_impl_sys.cpp`, `render.cpp`, and `C_Util.cpp`, measured in
`Client.exe`. The current engine manifest and all three context packets list
only `Client.exe` as a consumer of each TU; there is no `Server.dll` copy of
these TUs in the current manifest. No TU-owned include was needed. Candidate
sources remain under this lane.

## Screen and strict summary

| TU | Baseline screen | Candidate screen | Strict rows before -> after | Search result |
| --- | --- | --- | --- | --- |
| `clientde_impl_sys.cpp` | 57 functions, 6 moves | 57 functions, 1 COMDAT-only remainder (`cis_DeleteColor`) | 45 -> 45; gained 0, lost 0 | [clientde receipt](../../recon/results/20261101T051910342982Z-luna-order-9a9a270cfd34.json), `strict_safe_exploratory=true` |
| `render.cpp` | 24 functions, 7 moves | 24 functions, 0 moves | 23 -> 23; gained 0, lost 0 | [render receipt](../../recon/results/20261101T052029718513Z-luna-order-e85e5a31a439.json), `strict_safe_exploratory=true` |
| `C_Util.cpp` | 35 functions, 8 moves | 35 functions, 0 moves | 33 -> 33; gained 0, lost 0 | [C_Util receipt](../../recon/results/20261101T052149607751Z-luna-order-9edaab4d3126.json), `strict_safe_exploratory=true` |

Each search ran at `whole-module/regression-checked` stage. All three report
zero regressions and zero reference failures. `clientde_impl_sys.cpp` retains
three structural diagnostics and ten residual groups; these are recorded by
the receipt, not strict losses. The remaining screen entry is separately
reported because its COFF section carries `IMAGE_SCN_LNK_COMDAT` (`0x60501020`)
and the function is emitted from its own section. The candidate has no other
displaced function.

## `clientde_impl_sys.cpp`

Baseline displaced list: `cis_LoadPcx`, `cis_DrawSurfaceToSurface`,
`cis_OpaqueDraw`, `cis_DoDrawSurfaceToSurface`, `cis_TransparentDraw`, and
`cis_DeleteColor`. The candidate changes the existing declarations and
definitions of `cis_LoadPcx` and `cis_DrawSurfaceToSurface` to `static`; it
does not add declarations or alter bodies. The AVP2 source has both helpers
internal, and Jupiter independently keeps `cis_LoadPcx` internal. Mac PEF
places the static draw helpers (`cis_OpaqueDraw`, `cis_TransparentDraw`,
`cis_DoDrawSurfaceToSurface`, and adjacent helpers) in definition order before
the later PCX entry points. Mac `maccalls` shows `cis_LoadPcx` calling
`cf_OpenFile` and `pcx_Create`, and the draw wrapper calling the surface
implementation. This supports the first-user emission explanation under
VC5-CTX-13. The only candidate remainder is `cis_DeleteColor`, whose object
section is COMDAT; the source order was left unchanged.

`compiler_kb.py try cis_LoadPcx ... --peers`: Client strict 45 -> 45, no gains
or losses, and the queried function is byte exact. The first named peer
residual is `cis_BackupSurfaces`; the 12 still-nonstrict peers are
`cis_BackupSurfaces`, `cis_DeleteSurfaces`, `cis_DoDrawSurfaceToSurface`,
`cis_FillRect`, `cis_GetPixel`, `cis_GetSurfaceMemory`,
`cis_InternalBitmapToSurface`, `cis_InternalTransformSurfaceToSurface`,
`cis_MaskedDraw`, `cis_OpaqueDraw`, `cis_RestoreSurface`, and
`cis_RestoreSurfaces`.

Tested family: internal-linkage restoration for the two existing wrappers.
Falsifier: any remaining non-COMDAT emission move or any strict peer loss.
Neither occurred; the sole remaining screen entry is the identified COMDAT
section.

Candidate: [clientde_impl_sys.cpp](clientde_impl_sys.cpp). Search: safe,
strict-neutral maintenance candidate.

## `render.cpp`

Baseline displaced list: `sc_Init`, `r_InitRenderStruct`,
`r_UnloadSystemTexture`, `sc_MakeRoom`, `r_LoadSystemTexture`,
`r_ProcessAttachment`, and `quat_ConvertToMatrix`. The candidate puts the
existing `r_ProcessAttachment` declaration block and definition immediately
before the memory getters, and places `r_InitRenderStruct` after both memory
getter definitions. It restores internal linkage for `r_GetTexture`,
`r_FreeTexture`, `r_ConsolePrint`, and `r_GetParameterValueFloat`, matching
AVP2/Jupiter evidence. It also makes `sc_Init`, `r_UnloadSystemTexture`,
`sc_MakeRoom`, and `r_LoadSystemTexture` internal so VC5 emits them at the
first-use positions that match native order. That last linkage group is a
lower-confidence inference: the surviving AVP2/Jupiter versions expose those
four as external, while the current tree has no cross-TU uses. Treat zero
moves as the necessary emission condition, not independent proof of those
four original storage classes.

`compiler_kb.py try r_ProcessAttachment ... --peers`: Client strict 23 -> 23,
no gains or losses. `r_ProcessAttachment` remains non-strict at 1,139 differing
bytes. Its first shown mismatch is at `+0x16` (native `push edi`; candidate
saves `ebp` to `[esp+0x60]`); native calls `cmatrix<float>::setuprot` where the
candidate calls `ic_setuprotationfrommatrix`. Whole-module search improved
one non-strict row and found no regressions.

Tested family: first-user storage for the render helpers plus native-address
placement of the two moved definitions. Falsifier: any non-COMDAT screen move
or strict peer loss. Neither occurred. The descendant conflict on four
storage classes remains an evidence caveat even though the necessary screen
condition is met.

Candidate: [render.cpp](render.cpp). Search: safe, strict-neutral maintenance
candidate with one improved non-strict row; review the linkage caveat before
publication.

## `C_Util.cpp`

Baseline displaced list: `cm_SetupError`, `cm_ProcessError`,
`CClientMgr::ForwardMessagesToScript`, `CClientMgr::ForwardCommandChanges`,
`cm_AddToObjectMap`, `cm_ClearObjectMapEntry`, `cm_FindObject`, and
`cm_FindRecord`. The candidate moves the first four after `cm_AddSurfaceEffect`
and before `UpdateFrameRate`, then places the four object-map functions after
`cm_FreeUnusedSharedTextures` and before `cm_ScaleObject`. No storage classes
or declarations changed. Shogo Mac PEF orders `cm_AddSurfaceEffect`, the two
error functions, both forwarding functions, and `UpdateFrameRate` in that
sequence; the native address order supports the object-map block position.

`compiler_kb.py try cm_SetupError ... --peers`: Client strict 33 -> 33, no
gains or losses. The two existing non-strict peers are
`SendUpdateUnGuaranteed` and `cm_MoveObject`; they remain unchanged. Search
found no regressions or reference failures.

Tested family: native extern definition-order restoration. Falsifier: any
screen move or strict peer loss. Neither occurred.

Candidate: [C_Util.cpp](C_Util.cpp). Search: safe, strict-neutral maintenance
candidate.

## Gate and coordinator handoff

The requested per-function `--peers` measurements and whole-module searches
are complete. The all-eight promotion gate was not run: the lane contract
reserves promotion and publication to the integrator/coordinator, and no gate
refusal occurred. Each command below runs that protected gate and publishes
only if it passes; use `--allow-neutral` because these candidates add no new
strict rows.

```powershell
python scripts/agent/promote.py --tu clientde_impl_sys.cpp candidates/luna-order/clientde_impl_sys.cpp --allow-neutral
python scripts/agent/promote.py --tu render.cpp candidates/luna-order/render.cpp --allow-neutral
python scripts/agent/promote.py --tu C_Util.cpp candidates/luna-order/C_Util.cpp --allow-neutral
```
