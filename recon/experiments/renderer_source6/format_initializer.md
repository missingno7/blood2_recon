ď»ż# B2 D3D static-init / counter helper note

Scope: evidence-only scratch note for the 2026-10-08 bounded investigation. No canonical source or shared reconstruction state changed.

## `d3d.ren` RVA 0x22980, 145 bytes

- B2.1 and B2.0 bytes `[0x22980,0x22a11)` are identical; SHA-256 `ea7499cd9466d6674aa6a16cc4d4daf24b679ef865cb96419477b2d4b2cfd36c`.
- SDK 24.2a has the corresponding 145-byte constructor-shaped body at RVA `0x21310`; SHA-256 of its relocated bytes is `7fa3e75bda3a9ad383720e3785241bfe7dc199190f3ce496c76299c314e1ed7e`. It has the same write pattern with SDK addresses `0x10049640/0x10049674` in place of B2 `0x10053650/0x10053684`.
- CRT initializer table contains a pointer to the body at B2 VA `0x10022980` in `.data` RVA `0x4e050`; SDK equivalent is VA `0x10021310` at `.data` RVA `0x44050`.
- Body writes two 0x34-byte globals: VA `0x10053650` gets DWORD 2 at offset 0; VA `0x10053684` gets DWORD 1 at offset 0. Every remaining field-sized location through offset `0x30` is explicitly zeroed (the `+0x0c` field is a WORD; others are DWORDs). This is the complete observable initializer behavior; it accepts no arguments and has no call-outs.
- The B2 `.data` pair at RVA `0x4e990` stores pointers in order `{0x10053684, 0x10053650}`. It is not referenced by any B2 `.text` instruction. A full raw `.text` immediate scan found each object address only in this initializer (`0x10053684` at `0x22984`; `0x10053650` at `0x22a08`). The pointer pair likewise has no `.text` reference. Thus the records' consumer/layout is not established by renderer code.
- The code location falls within the existing `d3d_texture.cpp` mapped span comment (`0x1f5b0..0x22a00`) and immediately precedes the Gouraud queue routine at `0x22a20`; this supports texture-unit object-file adjacency, not semantic ownership of the two records. The source's known `g_UploadCounts` data ends at `0x53644`; the two records begin at `0x53650` and `0x53684`, but no existing canonical texture or world-Gouraud source uses them.
- Conclusion: clearly a compiler-registered global initialization routine, likely initializing two static objects whose first DWORDs are discriminants 2 and 1. Record type, class, semantic owner, and valid ordinary C++ constructor are unproven. Do not invent named C++ records or publish a placeholder initializer: a typed source candidate cannot currently explain the pointer table or demonstrate any consumer.

## `d3d.ren` RVA 0x166d4, 36 bytes

- The body is a member-style counter elapsed-tick routine: ECX is retained as `this`; it calls imported `QueryPerformanceCounter` through VA `0x1004b014`, reads the low DWORD of the returned `LARGE_INTEGER`, subtracts the low DWORD at `[this+0]`, and returns that low-DWORD delta.
- Its sole direct call is wrapper RVA `0x16690`. The atlas already binds `0x16690` strictly to `cnt_EndCounter` in `recon/engine/units/engine_avp2/counter.cpp`; that source's `Counter::EndMicro()` performs `QueryPerformanceCounter` followed by `(unsigned long)(curCount.QuadPart - pInCount->QuadPart)`. The native 32-bit subtraction is consistent with the low 32 bits of this unsigned-long result.
- Best classification: `Counter::EndMicro()` implementation, a compiler-emitted member body that is legitimately represented by the canonical counter source; not a renderer view helper. This is supported by the direct wrapper/call and source equation. No separate invented renderer API is warranted.

## Ancestry check for the 0x34 records

- The external AVP2 renderer `include/pixelformat.h` defines `BPPIdent` with `BPP_8P=0`, `BPP_8=1`, `BPP_16=2`, `BPP_32=3`, etc. Its `PFormat` has size 0x38: vptr at +0, type at +4, four masks at +8, four bit counts at +0x18, four first-bit indices at +0x28. Removing the newer virtual-pointer prefix gives a 0x34-byte payload whose type-at-zero plus twelve DWORDs exactly matches the initializer's record size and write footprint. The record tags 1 and 2 therefore strongly fit a prior/non-virtual `PFormat`-like type for 8-bit and 16-bit formats; the `.data:0x4e990` pointer order is tag 1 then tag 2.
- This is compatibility evidence, not identity: AVP2's current `PFormat` is virtual and 0x38; its `FormatMgr` stores a 32-bit format and RGB565 format (types 3 and 2), not these two standalone 1/2 records. AVP2's D3D `common_init.cpp` has a separate one-object screen PFormat default initializer, not this pair. Its `d3d_texture.cpp` global `FormatMgr g_FormatMgr` is a different layout/use. Searches of AVP2/Jupiter C++ sources found no `CMipmap` class.
- The B2 evidence still has no `.text` consumer of either record or the pointer pair, and no exported data symbol for them. Therefore do not claim `PFormat`, `FormatMgr`, `CMipmap`, or a texture-manager role as recovered identity; keep the stronger pre-vtable PFormat resemblance as an ancestry hypothesis only. The integrator later approved a finite OURS-named WUP storage model; see the section below.

## Renderer counter coverage

`recon/renderer/manifest.json` already registers `recon/engine/units/engine_avp2/counter.cpp` in `d3d.ren`, `soft.ren`, and both SDK-oracle variants. Its function expectations include `cnt_EndCounter` at D3D RVA `0x16690` and `?EndMicro@Counter@@QAEKXZ` at `0x166d0`; `cnt_EndCounter` directly calls the aligned implementation at `0x166d4`. No additional renderer-local counter TU is needed.

## Integrator-directed WUP storage proposal

The coordinator's current decision is to recover only this finite initialization/storage behavior as WUP, while preserving the unknown original class and consumer. Private candidate `d3d_texture_format_storage.cpp` models each observed block as an OURS 0x34-byte payload (`uint32` tag plus twelve unknown DWORDs), dynamically constructed with the measured tag and all twelve words zero. It defines the tag-2 record followed by tag-1 (matching observed BSS address order) and a static pointer pair ordered tag-1 then tag-2 (matching `.data:0x4e990`). The compile-time size assertion confirms the measured 0x34-byte record extent by source layout. This is a finite state/data reconstruction, not a recovered original class or texture-format API; no consumer, meaning for unknown words, or original TU boundary is asserted.

Addendum after integrator direction: the previous recommendation against any source proposal is superseded. The explicitly requested WUP candidate is now present at `d3d_texture_format_storage.cpp`. Its source-level arithmetic is 4 bytes for `m_TypeTag` plus 48 bytes for twelve DWORDs (52 bytes total); the file carries compile-time checks for the 4-byte word and 0x34-byte record. SDK initializer RVA `0x21310` establishes the same final tags (2 at SDK VA `0x10049640`, 1 at `0x10049674`) and zeroed payload words. No build/compile was run per the bounded instruction. Semantic member meanings and source ownership remain unresolved.

Final source correction/publication: native+c is a WORD, so canonical source uses two DWORDs at+4/+8, WORD+c with natural padding, and nine DWORDs at+10..+30. Gate033011119129Z retains all8 peers; residual123B2/93SDK at+0, structural source context. Original identity/consumer remains unknown.
