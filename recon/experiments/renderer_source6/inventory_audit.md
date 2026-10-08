# Inventory snapshot before the final PolyGrid/format gates

# d3d.ren unresolved-byte audit

Read-only audit of B2.1 `d3d.ren`, using the catalog at `candidates/renderer-source-6/unmapped.json`, native disassembly, `analysis/engine_functions.json`, and the current renderer worktree manifest. The accepted strict overlap uses the immutable `9f00603` baseline snapshot `baseline_d3d.tsv` (192 exact rows); the worktree manifest includes later source additions and is not itself proof of a strict match. No oracle binary was executed.

`inventory_rows.json` and `inventory.csv` contain all 502 catalog records (69,894 bytes), raw bytes, decoded instructions, disjoint evidence pieces, call/xref data and IAT-call names. Each byte is assigned once. `inventory_reconciliation.json` records the baseline, current manifest hash and totals. The current worktree manifest has 86 TUs.

## Disjoint bytes

| Evidence category | Bytes | Diagnosis |
|---|---:|---|
| Current source bodies, excluding strict overlap | 28,235 | Current ordinary-source manifest plus measured local-body entries; excludes the 76-byte PolyGrid bodies pending the parent-owned gate. |
| Accepted exact overlap at baseline | 2,610 | 1,393 B in large catalog rows and 1,217 B in short rows. |
| Decoded multi-byte no-op gaps | 965 | LEA self with zero displacement, no memory access or flag effects; the 941 short bytes and 24 prefix-group bytes are decoded instruction gaps. |
| Unresolved toolchain/runtime helpers | 631 | 598 B larger x87/support bodies plus 33 B short x87 leaves; names are not proven. |
| CRT/runtime attributed by calls or behavior | 1,246 | Strong call/import/family-table evidence; includes the 14-byte `_free` wrapper, one no-op callback, and a 3-byte locale callback. |
| Source-6 candidates, not published/proven | 221 | `0x22980/145` format records plus `0x2cd00/53` and `0x2cd40/23` PolyGrid lifetimes, all pending publication gates. |
| Blocked private wrapper | 19 | `0xfb40`, reference conflict remains. |
| Unassigned code/thunks | 0 | All former 23 B are now attributed to runtime behavior or an internal third-party routine continuation. |
| **Raw UNKNOWN subtotal** | **33,927** | Sum of the non-third-party rows above. |
| Third-party/runtime and imports | **35,967** | 35,955 B library/CRT plus 12 B DirectDraw IAT entries. |
| **All catalog bytes** | **69,894** | **502 disjoint rows.** |

Current canonical source plus baseline strict coverage totals 30,845 B. Adding the 221 bytes in source-6 candidates gives 31,066 B of source-backed or candidate-covered bytes, but these candidates are not yet canonical coverage or strict proof. The 1,025-byte `d3d_ListDeviceCaps`, 192-byte `r_QueueGouraudPoly` and 118-byte visibility-array ctor/dtor have published ordinary source; the 76-byte PolyGrid init/term pair is source in the current manifest but remains a candidate while its gate runs. No candidate interval is double-counted as a source body.

## The 1,021 short bytes

There are 2,238 short raw UNKNOWN bytes below `0x41510`; 1,217 overlap accepted exact functions, leaving 1,021. Raw decoded disassembly accounts for every remaining byte:

| Residual class | Bytes | Exact evidence |
|---|---:|---|
| Decoded no-op gaps | 941 | Only `lea esi,[esi]` / `lea edi,[edi]` forms with zero displacement; catalog boundary is `gap`. These are semantic no-ops, not guessed padding. |
| Entry prefixes of current source bodies | 32 | `0x22ae0/4` -> body `0x22ae4`; `0x28440/4` -> `0x28444`; `0x307b0/8` -> `0x307b8`; `0x37050/12` -> `0x3705c`; `0x3fdd0/4` -> `0x3fdd4`. These are argument loads immediately before the source body prologue; `0x307b0` and `0x22ae0` have direct caller evidence. They remain ordinary-source coverage, not strict claims. |
| Unnamed x87/runtime leaves | 33 | `0x41360/5`, `0x41365/5` load stack float/double values and return; `0x41370/15` multiplies two x87 constants; `0x41380/8` loads an x87 table value. The latter two are direct targets of `0x411b0`; the first two have no direct callers. |
| Runtime wrapper/callback, exact source owner unproven | 15 | `0x41490/14` forwards its stack pointer to CRT `_free` at `0x41b10`, with five renderer cleanup callers; it is operator-delete-like. `0x414c0/1` is a RET referenced twice from a runtime table. Both are cataloged in RUNTIME scope; neither is padding or positive evidence of first-party renderer logic. |
| **Total residual** | **1,021** | 941 + 32 + 33 + 15. |

The additional 68-byte prefix group is also decoded rather than treated as padding: 44 B are argument-load entry prefixes adjacent to existing source bodies (`0x5210/4`, `0x10e70/12`, `0x17d80/12`, `0x1a440/8`, `0x36a60/4`, `0x3f820/4`); the other 24 B are no-effect LEA gaps (`0x10e6c/4`, `0x17d79/7`, `0x3f813/13`).

## Tail attribution

All 1,236 bytes in the tail now have runtime/library evidence: the previous 1,228-byte CRT group plus the 3-byte locale callback and 5-byte shared search-routine epilogue below. The engine catalog still labels those eight bytes UNKNOWN, but their code/data context attributes them to runtime code:

| RVA / size | Attribution and evidence |
|---|---|
| `0x41c20/14` | `_atol` forwarding wrapper; target `0x41b80` is library-labeled `_atol`; caller is `0x16010`. |
| `0x423a0/821` | Second overlap-safe forward/backward memmove-like body. Its direct callers `0x42f60` and `0x47070` are CRT library functions. B2.0/version matching is ambiguous against the separately labeled `_memmove` at `0x41510`, so retain â€śprobable CRTâ€ť rather than a symbol claim. |
| `0x431c0/40`, `0x431f0/54`, `0x43230/40` | CRT file/handle lock helpers; called only by CRT open/write/close paths. IAT calls resolve to `KERNEL32!EnterCriticalSection` (`0x4b064`) and `LeaveCriticalSection` (`0x4b068`). |
| `0x45260/11`, `0x45270/11` | `__lock(13)` / `__unlock(13)` wrappers called from CRT `__onexit` and `_doexit`. |
| `0x46320/8` | `mov eax,1; ret 12`, called only by `__DllMainCRTStartup@12`. |
| `0x46cd0/24`, `0x46cf0/24`, `0x46d50/56` | Numeric conversion helpers feeding labeled CRT `__ld12cvt`, `__strgtold12` and `__fassign` paths. |
| `0x46f80/11` | Calls labeled CRT `__amsg_exit`. |
| `0x47340/114` | Buffered file-write helper called by CRT `__flsbuf`; it calls file-lock/write/unlock paths and `__errno`/`___doserrno`. |
| `0x485d0/3` | `xor eax,eax; ret`; two table entries at `0x51028` and `0x51034` point to it. The adjacent table contains `LC_*` strings and function pointers to locale helpers. SDK `0x3e290` has the same body in its locale table. This is a CRT locale false-return callback, not a renderer body. |
| `0x4aad0/5` | `lea eax,[edx-1]; pop ebx; ret`; branch `je 0x4aad0` at `0x4aafd` enters it from the byte/word search routine beginning `0x4aae0`. That routine ends at `0x4ab9b` inside the adjacent `0x4aad5/199` third-party external span and has `strchr`-like behavior. The 5 bytes are its out-of-line return block, not a separate uncalled thunk. |

The 23-byte residual therefore has no supported first-party renderer source: 18 bytes (`0x41490/14`, `0x414c0/1`, `0x485d0/3`) are runtime-scoped wrappers/callbacks, and 5 bytes (`0x4aad0`) continue a third-party search routine. The source owner for the 15-byte `0x41490`/`0x414c0` pair remains unresolved at symbol level, so it is conservatively still first-party-possible only if the catalog's RUNTIME scope is wrong; no positive evidence supports that interpretation.

## Unresolved startup owners

`0x12bf0/18` is a B2.0-identical startup routine now represented as the `ModelFrameLightColor` zero-vector initializer in current source. SDK is at `0x140b0` and Shogo demo at `0x14160`; the baseline exact ledger has no row for `0x12bf0`, so this audit makes no strict claim.

`0x22980/145` is B2.0-identical and maps to SDK `0x21310`, Shogo `0x21370` and soft.ren `0x5940`. It is reached through CRT init-table records tagged 1/2; no consumer is known. The parent has measured a 52-byte nonvirtual record constructor (type tag plus twelve still-unknown DWORDs), zero-initialized record payloads, and two global tag/pointer pairs (tag2/tag1 and tag1/tag2). The current manifest has a registration stub, and the inventory counts the extent as a candidate pending the parent gate. The original `PFormat` identity, record semantics, field meanings and consumers remain unresolved.

The two PolyGrid bodies at `0x2cd00/53` and `0x2cd40/23` are present in the current source manifest, but the parent-owned gate is still running. The inventory counts their 76 B as candidates, not published source, until the gate result is known.

The unresolved runtime group is 631 B: `0x411b0/162`, `0x41260/153`, `0x41300/38`, `0x41330/38`, `0x41390/191`, `0x41480/16`, plus the 33-byte x87 leaves above. Remaining first-party uncertainty is the 19-byte blocked wrapper and unresolved semantics of the 145-byte format-record candidate; the 15-byte runtime wrappers/callbacks are not supported as renderer source.

## Final publication update

The final PolyGrid complete-TU gate032717421552Z and format gate033011119129Z publish the221 candidate bytes as WUP. The final disjoint source-body count is28,456B plus2,610B baseline strict overlap =31,066B. There are19 blocked wrapper bytes,631 unnamed runtime-helper bytes, and0 unassigned bytes;15 runtime-scoped bytes have conservative owner ambiguity. This changes source status, not strict proof. `inventory_rows.json` uses final categories; `inventory.csv` preserves the pre-gate audit snapshot. No byte is counted twice.
