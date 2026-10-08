# Geometry and node loader fragment handoff

Scope: static reconstruction of Client.exe 2.1 helpers `0x36960` (720 B, Geometry) and `0x36c30` (302 B, recursive Nodes). The ordinary-source proposal is `model_geometry_nodes_fragment.cpp`. It was written in this worker's private scratch; no canonical source, manifest, provenance, accepted state, or other worker scratch was changed. Shipping images were read as static data only. No compile, search, verification, or oracle execution was run.

## Direct helper signatures and call sites

Client `0x361e0` calls Geometry as `(Model*, DStream*)`; its stack push order and both modules' callee frames support the same ordinary signature for Server `0x13ed2`. Client `0x361e0` calls the node helper as `(Model*, node-destination, DStream*)`; recursion preserves that order. Proposed names are `ours_model_LoadGeometry` and `ours_model_LoadNodeRecord` and are OURS, not symbol recoveries.

Static dual-module counterparts are Server.dll `0x13ed2` (652 B) for Client Geometry `0x36960`, and Server.dll `0x1415e` (239 B) for Client Nodes `0x36c30`. Server call-site order, stream destinations, strides, allocation sizes, recursive shape, and Geometry selector fixup corroborate the Client interpretation. Their compiler code differs. This is cross-module semantic corroboration, not a strict match claim.

The atlas has no symbol or TU assigned to Client `0x36960` or `0x36c30`; both remain unresolved. It records B1.0 ancestry for `0x36960` and B2.0 ancestry for `0x36c30`. Their Server counterparts also have no curated original name/TU. The adjacent Client entry `0x361e0` is identified by Shogo symbol evidence as `model_InternalLoad(Model*, DStream*)`, which establishes the loader context but not names for its helpers. A low-confidence `model_load.cpp` TU vote belongs to Server `0x13d5e` only; it is not evidence for either requested helper. Keep these names and the exact file split uncertain.

## Layout and stream behavior

Geometry view fields directly touched by `0x36960`:

| Model offset | Direct use |
|---|---|
| `+0x10` | allocation counter, incremented for the `+0xc4` table, `+0xa4` faces, and `+0x98` vertices |
| `+0x94` | stream-loaded vertex count; drives the `0x1c` record allocation and record reads |
| `+0x98` | pointer to the `0x1c`-stride vertex array |
| `+0x9c` | another stream-loaded count; unused by this helper after the read |
| `+0xa0` | stream-loaded face/record count |
| `+0xa4` | pointer to 10-byte records; allocated as `count * 10` |
| `+0xa8` | pointer to six-float (24-byte) UV payloads; allocated as `count * 24` |
| `+0xb0` | stream-loaded count for the offset table |
| `+0xc4` | WORD table; allocation and read size are `count * 2 + 2` |

For each face, the helper reads six floats as three `(u,v)` pairs. It clamps each float to `[0.0001f, 0.9999f]`; these bounds are read-only data confirmed at Client VAs `0x47fafc/0x47fb00` and Server VAs `0x10042590/0x10042594`. It then reads three WORD indices at face offsets `+0/+2/+4`, and one byte at each `+6/+7/+8`. After loading all vertices, it fills face byte `+9` from `vertices[face.index[0]].byte[0x17]`. Client renderer source reads the face indices and selector byte at `+9`, and consumes the UV data as three pairs per face; it treats vertex byte `+0x17` as a node-related selector.

Each 28-byte vertex record receives a 12-byte stream read at `+0`, then individual bytes at `+0x14..+0x17`, then WORDs at `+0x18` and `+0x1a`. Geometry leaves bytes `+0x0c..+0x13` untouched. Its meaning is not assigned here. The first 12 bytes are kept as opaque vector-shaped data in the fragment; the renderer-side interpretation of byte `+0x17` is stronger than any name for the rest.

A 0x38-byte node record loaded by `0x36c30` has these direct locations: interned name pointer `+0`; two 12-byte stream blocks at `+4` and `+0x10`; a WORD-array pointer/count pair at `+0x20/+0x24` (the count is read as 32 bits and data size is `count * 2`); a 16-bit field at `+0x2c`; a flag byte at `+0x2e`; and a child pointer/count at `+0x30/+0x34`. Bytes `+0x1c..+0x1f`, `+0x28..+0x2b`, and `+0x2f` are untouched by this helper. It reads a `0x1f4`-byte name through `DStream::ReadString`, interns it via the Shogo-supported `model_AddToStringList(Model*, char*)`, allocates and zeroes `childCount * 0x38` child bytes, adds only that child-array size to Model `+0x10`, and recurses at stride `0x38`. It does not test allocation or stream return values.

The type layouts and all field labels in the fragment are OURS. The parent's unified Model view should own final shared spelling and ABI decisions; `ModelNode38` stays distinct from the separate 0x34-stride animation-node record already established by strict helpers.

## Sibling-source evidence and limits

The pinned AVP2 source exists locally at `assets/external/gh_avp2_recon/src/model/model_load.cpp`, commit `589e337b99e89de37529e1d7cc41999ea90f3528`.

- AVP2 `ModelNode::Load` at source lines 143-184 is a useful structural ancestry for recursively loading a node tree. Its node class is 0xb4 bytes and reads name/index/flags/global transform/children in a different serialized order; it does not prove the v6 0x38-byte node layout.
- AVP2 `PieceLOD::Load` at source lines 238 onward loads triangle and vertex material in a different format. AVP2 has 0x20-byte `ModelTri`/`ModelVert` representations, whereas the Blood II v6 helper uses 10-byte face records, separate 24-byte UV payloads, and 0x1c-byte vertices. Do not substitute AVP2's v9-v12 loader.

No Shogo symbol names were found for these two helper RVAs. The only symbol-supported name used by this fragment is the already established string interning callee `model_AddToStringList`.

## Hypothesis and falsifiers

- Hypothesis: Client `0x36960` and Server `0x13ed2` load the same v6 geometry payload; Client `0x36c30` and Server `0x1415e` load the same packed recursive node records.
- Prediction: both module bodies preserve the same offsets, read order, clamp bounds, allocation strides, accounting deltas, and selector fixup even where compiler output/length differs. Static disassembly satisfies this prediction.
- Falsifier: a second native body, stream-format evidence, or ordinary-source iteration showing the face fixup uses another vertex/index or the 28/56-byte strides are wrong. AVP2's distinct classes and format already falsify direct source copying as a family.
- Uncertainty left: original helper names, exact owning TU, semantics of opaque node/vector/face bytes, the purpose of `+0x9c`, and whether counts are guaranteed consistent for malformed streams.
