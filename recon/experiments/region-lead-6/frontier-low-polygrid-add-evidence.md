# Static target map and ancestry notes: obj_AddPolyGridToLeaves

## Targets and ownership
- Client.exe RVA 0x1c9d0, extent 667 bytes (manifest decorated symbol `?obj_AddPolyGridToLeaves@@YAXPAUWorldBsp_t@@PAUPolyGrid_t@@@Z`).
- Server.dll RVA 0x811b, extent 282 bytes (same decorated symbol).
- Canonical owner is `recon/engine/units/engine_avp2/de_objects.cpp`; the current file has only a forward declaration at lines 189-191, while its caller at lines 216-239 invokes the function for object type 7.
- The rest of the local closure is present: `obj_RecurseAndAddObjectToLeaves` at lines 142-186, `gr_SetupTransformation` prototype at line 117, `WorldBspNodesView::m_RootNode` +0x44, and `PolyGrid::m_Width/m_Height` at +0x170/+0x174. Existing remove function confirms PolyGrid leaf-list head at +0x164.

## Sibling source
`assets/external/gh_avp2_recon/src/world/de_nodes.cpp`, `w_AddPolyGridToLeaves` lines 163-189, builds the same eight corners, calls `SetupTransform`, transforms 8 points with `MatVMul_InPlace_H`, and filters them into BSP leaves. Its `w_FilterPointsIntoLeaves` is analogous to the local recursive helper. Sibling source is a semantic seed only.

## Target native flow
- Both images read grid width and height at object offsets +0x170 and +0x174, multiply each integer by 0.5f, and construct the eight corners of an axis-aligned local box with x=±width/2, y=±127, z=±height/2.
- Both call `gr_SetupTransformation` with object fields +0x38 (position), +0x44 (rotation), +0x54 (scale), and a stack matrix destination.
- Both transform all 8 vertices. Client inlines the homogeneous matrix-vector operation in its loop; Server calls helper RVA 0x8884 (MatVMul_InPlace_H).
- Both pass BSP root at +0x44, transformed point array, count 8, PolyGrid object and leaf-list head at PolyGrid+0x164 to the shared filter helper (Client target RVA 0x1c840; Server RVA 0x7fc3).
- Target constants in Client.exe data: 0x47f840 = 0.5f; 0x47f844 = -127.0f; 0x47f848 = 127.0f. Server uses 0x10042324 = 0.5f, 0x10042328 = -127.0f, and 0x1004232c = 127.0f.

## Candidate limits
The body uses the known local base fields and local views, but was not compiled or compared. Native x87 scheduling differs between Client and Server; candidate uses ordinary field assignments. No additional layout claim is made.

