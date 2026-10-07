# Blood II model loader: static ownership and layout handoff

Scope: Client.exe `model_InternalLoad` at RVA `0x361e0` and the tightly connected loader entry/helper closure. This is a static handoff only. No source body was drafted, no canonical files or shared headers were changed, and no build, verification search, or shipping-oracle execution was run.

## Ownership and ancestry

`analysis/atlas.json` records `Client.exe:0x361e0` as a 1,345-byte `NOT_RECONSTRUCTED` function, with curated name/signature `model_InternalLoad(Model*, DStream*)`. Shogo Linux and Mac symbol evidence independently supports that name and signature at sibling Server RVA `0x4ae2c`; the atlas records an identical unique body ancestor in B1.0, B2.0, and LithTech SDK 24.2a. The name/signature and ancestry are useful provenance; they do not recover the original body or establish its TU. The Shogo archive examined for this task supplies symbol evidence, not a matching `model_load.cpp` source file.

No original TU is established for `0x361e0`. The only nearby atlas TU attribution is for helper `0x36730` (550 B): `C:\proj\DE\Common\Model\model_load.cpp`, low confidence, based on a single xmodule structural/call-graph neighbor vote from Server.dll `0x13d5e`. Do not promote this to ownership evidence for `model_InternalLoad` or the whole helper cluster.

The lead-owned canonical `recon/engine/DE/Shared/model_construct.cpp` (12,586 B) currently contains the exact constructor `0x37190` and several strict storage/table helpers; it does not contain `model_InternalLoad`. It also contains helper-local offset views, not one unified Model declaration. The views are not yet safe to combine: for example, one has an inline node root at `+0x40`, while the loader call at `0x36302` passes `Model + 0x48` and the flagged-node view roots there. Some helper algorithms also use node strides `0x34` and `0x38`; the load path allocates a separate record array with stride `0x74`. A unified interpretation of these overlapping layouts is still required.

## Native sequence and format

The header path seeks `Header`, reads up to `0x64` bytes, and byte-compares against `MonolithExport Model File v6`. It then reads a command string into a `0x1f4`-byte local buffer, calls `0x38950` to append/store a string pointer at `Model + 0xd0`, and calls `0x38ad0` to parse command options. The parser recognizes `LODINCREMENT`, `LODMAXDIST`, `MIPMAPDISTADD`, and `DrawIndexedDist` in the native disassembly; `0x38950` and `0x38ad0` are Shogo-symbol hypotheses (`model_AddToStringList`, `model_ParseCommandString`), not reconstructed implementations.

The remaining section flow is:

1. `Geometry`: read two 12-byte values to `Model + 0x18` and `+0x24`, then call `0x36960` (720 B).
2. `Nodes`: call `0x36c30` (302 B) with the inline destination at `Model + 0x48`; then call `0x37480` (142 B), strict helper `0x375c0` (115 B), and strict helper `0x37820` (78 B).
3. `Animation`: read a count to `Model + 0xf8`, allocate a `count * 0x74` array at `+0xf4`, add its size to `+0x14`, and for every record call `0x36d60` (498 B), strict helper `0x376a0` (93 B), and strict helper `0x37760` (93 B). It also allocates `count * 24` bytes at `+0xac` and adds that size to `+0x10`, then calls `0x36730` (550 B).
4. Recompute bounds at `+0x18..+0x2c` from the `0x74`-stride records and derive a radius at `+0x30` using x87 arithmetic.
5. `AnimDims`: if found, read 12 bytes per `+0xf8` record into each record's `+8` slot.
6. `TriStrips`: read the counts at `+0xe8`, `+0xe0`, and `+0xf0`, allocate/copy associated buffers at `+0xe4`, `+0xdc`, and `+0xec`, and resolve two-byte indices against the base at `+0xa4` into the pointer array at `+0xec`. For `+0x9c` entries, fill two words per record at `+0x98 + 0xc/+0x10`; finally call `0x36070` (243 B) and return true.

Missing `Header`, `Geometry`, `Nodes`, or `Animation`, or a bad magic string, makes the internal body return false. `AnimDims` and `TriStrips` are optional on the observed control flow: a missing `AnimDims` skips its record reads, and a missing `TriStrips` branches to final post-processing and returns true. The outer wrapper `0x36170` (103 B) calls the constructor, then `InternalLoad`; it rejects stream errors via DStream vtable slot `+0x10`, destroys the model on either failure, and on success updates two global counters from model offsets `+0x10/+0x14` and returns the model pointer.

This is a v6 stream, not the AVP2 v9–v12 ABC stream. Native section strings are `Header`, `Geometry`, `Nodes`, `Animation`, `AnimDims`, and `TriStrips`. AVP2 `src/model/model_load.cpp` instead reads a version in `{9,10,11,12}`, plus `Pieces`, `Nodes`, `ChildModels`, and `Animation`; it includes weight sets, child-model loading, animation bindings, sockets, and later post-load operations. Its `Model` layout is `0x2c8` bytes (AVP2 `include/model.h`) versus Blood II's measured `0xfc` constructor allocation. AVP2 is a structural/reference seed only; these format and ABI differences block copying its loader as the Blood II body. The external source is pinned in repository provenance at base commit `589e337b99e89de37529e1d7cc41999ea90f3528`.

## Offset evidence needed for a unified `Model` view

The following is a range inventory, not a proposed class definition. Names below are limited to names supported by current strict source or directly measured use; all other meanings remain OURS/unknown.

| Range | Static observation | Confidence/uncertainty |
|---|---|---|
| `+0x00..+0x07` | Constructor zeroes bytes; no meaning established here. | Unknown. |
| `+0x08` | Constructor stores `this`. | Directly observed; semantic name is not original evidence. |
| `+0x0c` | Constructor stores `g_EmptyString`. | Directly observed; likely file-name slot, not proven by this load path. |
| `+0x10` | Constructor starts at zero; loader adds `24 * count`; wrapper adds it to a global counter. | Direct use observed; “allocation/accounting” is a hypothesis. |
| `+0x14` | Loader/helper code accumulates allocated byte counts; wrapper adds it to a second global counter. | Direct use observed; exact ownership semantics still need reconciliation. |
| `+0x18..+0x2c` | Geometry reads two 12-byte values here; native code resets and expands six float bounds. | Strong bounds interpretation. |
| `+0x30` | Radius derived from those bounds is stored here. | Direct flow; meaning strongly supported by the calculation. |
| `+0x34..+0x3f` | Constructor initializes a three-pointer intrusive-list-shaped block. | Shape observed; owner/name uncertain. |
| `+0x40..+0x47` | A helper-local view puts its node root here; loader's root-output argument is `+0x48`. | Conflicting view/call evidence; unresolved. |
| `+0x48..+0x7f` | `Nodes` helper writes root here; flagged-node traversal treats it as a `0x38`-stride node with flag byte `+0x2e`, child pointer `+0x30`, and child count `+0x34`. | Root and helper offsets observed; reconcile against `+0x40` view. |
| `+0x80..+0x90` | Helpers use `+0x80` pointer, `+0x84` count, `+0x88` pointer, `+0x8c` count; `0x37480` stores a derived value at `+0x90`. | Direct offsets; names/relationships uncertain. |
| `+0x94..+0xac` | `0x36070` uses `+0x94/+0x9c` counts, `+0x98` pointer, `+0xa0` count, `+0xa4/+0xa8` pointers; loader allocates `+0xac` as `count * 24`. | Direct offsets; substructure roles unresolved. |
| `+0xb0..+0xc7` | Command parser writes option values in this area, including native constants at `+0xb4`, `+0xb8`, `+0xbc`, `+0xc0`; constructor seeds several of these. | Observed fields, no unified semantic names. |
| `+0xc8..+0xcc` | `0x37820` reallocates `+0xc8` to `+0x84 * 64`, stores `+0xcc = +0x84`, and accounts bytes through `+0x14`. | Direct sizes/offsets; semantic array type unresolved. |
| `+0xd0..+0xd8` | Command string pointer is stored at `+0xd0`; `+0xd8` is initialized by constructor and written by parser. | `+0xd0` command string is strongly supported; other meaning unresolved. |
| `+0xdc..+0xf3` | Three stream-loaded buffer/count pairs: `+0xdc/+0xe0`, `+0xe4/+0xe8`, `+0xec/+0xf0`; the final array stores pointers resolved from `+0xa4`. | Direct flow; exact element types unresolved. |
| `+0xf4..+0xfb` | Pointer/count pair; count at `+0xf8`, pointer at `+0xf4`; per-record calls use stride `0x74`. | Direct flow; record class/type unknown. `+0xfc` is end-exclusive for the measured `0xfc` object. |

The current constructor view also seeds `+0xb4=200.0f`, `+0xb8=7.0f`, `+0xbc=0x48435000`, `+0xc0=0`, and `+0xd8=500.0f`; these are constructor observations, not safe names. The load path replaces or expands several related fields, so they need to be reconciled with the loader before adopting a unified ABI.

## Dependency and byte accounting

`native_function_sizes.json` is the compact RVA/size/status map. The raw disassembly was generated by the private read-only aid `disasm_model_range.py` into `native_supporting.asm`, with the 2,443-byte `0x37940` dependency in `native_37940_dependency.asm`.

The deduplicated unresolved helper sidecar is 3,793 bytes excluding `InternalLoad` and wrapper/cleanup: 2,958 bytes of unresolved direct callees plus 835 bytes of unresolved local transitive callees. Adding wrapper and cleanup entries `0x36170`, `0x37220`, and `0x38a70` gives 4,366 bytes, excluding the main body and deep `0x37940`. `0x37870` directly calls `0x37940` (2,443 bytes), so the full unresolved, connected loader closure including `InternalLoad` is 8,154 bytes. The exact matched local dependencies, including constructor, add 1,066 unique bytes. Allocator/free routines at `0x1c640/0x1c6f0`, DStream virtuals, and other nonlocal library calls are excluded. The nearby `0x38a00` function is listed in the JSON/disassembly but has no selected call-graph edge.

The command path is not a single easy string copy: `0x361e0 -> 0x38950 -> allocator 0x1c640` appends/stores the command string, then `0x361e0 -> 0x38ad0` parses it. Parser `0x38ad0` further calls `0x415b40`, `0x476890` (five comparisons), and `0x6cba0` (five scalar conversions). Keep these call targets explicit until their exact library/helper identities and error behavior are independently established.

## Re-entry gate

Resume with the lead-owned model ABI/context task before drafting the loader. First reconcile one `Model` view across all bytes `0x00..0xfb`, including the root node at `+0x48`, `0x34/0x38` node records, `0x74` animation/geometry records, the `+0x98..+0xec` tables, and `AnimKeyFrame`-related data. Then determine the owning TU for `0x361e0` and the directly called helpers; treat `.36730`'s low-confidence TU vote as only a lead. Keep the AVP2 v9–v12 loader as a labelled source hypothesis and measure its format delta against v6 before reuse. After that, resume ordinary source reconstruction in the lead-owned private candidate, mapping each helper and failure path from this disassembly before source-delta tests. The lead can then decide whether TU closure or a smaller body-first increment keeps strict feedback interpretable.

No source-delta family was compiled or tested during this bounded static audit; there is no winner or verification result to report.

