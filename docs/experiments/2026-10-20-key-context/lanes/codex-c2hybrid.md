# Engine component-hybrid screen

Date: 2026-10-20. Scope: `Client.exe` and `Server.dll` engine translation units.

## Result

No tested alternate C2 closes any of the 49 SP3 residual functions. SP2 C2, NT5 build 1592 C2, and NT5 build 1691 C2 each lose a few SP3-strict peers; RTM C2 loses many. The tested SP3 C2 remains the best-supported back end for these engine images. This does not identify the exact unavailable pre-release C2 hypothesized in `docs/toolchain.md`.

RTM C1XX with SP3 C2 strictly closes five residual functions, but it loses 37 SP3-strict peers across the screened TUs. SP2 C1XX with SP3 C2 closes none and loses none. Those are front-end results and do not support changing the C2 back end.

## Selection and method

Both engine module manifests select `msvc5_sp3`. `build_engine.py` obtains the compiler environment through `scripts/env/msvc5_sp3.cmd`; its existing `B2_TOOLS` override selects the compiler tree, and `--root` keeps objects and status output in the private lane source copy. Each run compiled one manifest TU with its existing flags, definitions, include paths, and source, then used the normal single-object `engverify.verify` path. No script under `scripts/` was edited. Compiles ran serially.

The exact module flags were Client `/nologo /MT /W3 /O2 /D WIN32 /D NDEBUG /D _WINDOWS /D _MBCS /D DE_CLIENT_COMPILE` and Server `/nologo /MT /W3 /O1 /D WIN32 /D NDEBUG /D _WINDOWS /D _MBCS`; the manifest supplied any per-TU defines and include paths. The two strict controls were `recon/engine/units/defile/de_file.cpp`: Client `/O2` (34/34 strict at SP3) and Server `/O1` (38/38). Residue selection used `analysis/engine_recon_status.json`: Client `/O2` and Server `/O1` rows with at most 64 differing unmasked bytes. This yields 26 module/TU entries and 49 residue functions. The matrix has 14 control builds and 182 residue builds (196 total, including SP3 baselines). The SP3 DEU/JPN trees are outside the six pairings specified for this screen and were not swapped into hybrids.

The SP3 single-object baseline agrees with the accepted full-status strict counts in 25 of 26 residue TUs. In Client `s_client.cpp`, full status has 38 strict functions while the one-object check has 37: `?sm_UpdateClientInWorld@@YAXPAVCServerMgr@@PAUClient_t@@@Z` is raw-equal but `CODEGEN_EQUIVALENT` because its two `DummyIterate...` target bindings are outside that single object. Every hybrid has the same one-object status for it. Peer-loss counts therefore compare against the SP3 single-object baseline and exclude this fixed verification-context gap.

The status cell `n/S` means `n` differing unmasked bytes and a strict result (`EXACT_MATCH` or `FUNCTION_MATCH_STRICT`); `n/U` means `UNPROVEN`; `n/C` means `CODEGEN_EQUIVALENT`; `n/A` means `CONTENT_EQUIVALENT_AMBIGUOUS`; `?/x` means the verifier did not report a byte count. All counts are at expected function RVAs and use engverify's unmasked-byte comparison. The TU peer-loss table compares each hybrid against the SP3-strict function set in that same single-object verification.

## Swapped component SHA-256

Each hybrid is a full copy of the SP3 tree with exactly the listed binary replaced. The copied binary hash equals its source hash; the SP3 reference hash identifies the original file replaced.

| Hybrid | Replaced | Source binary | Source SHA-256 | SP3 original SHA-256 | Hybrid SHA-256 |
| --- | --- | --- | --- | --- | --- |
| SP3 C1XX + SP2 C2 | C2 | msvc5_sp2\VC\BIN\C2.EXE | 592c65eea2e159a8b7bf61fb20ed12fc0dfdb3c5b7179267d34634aa7a2dc6e4 | e75aecaf4073b0817ffb638cae5fff636b2e2d1a090daabf8f68dbc954515fae | 592c65eea2e159a8b7bf61fb20ed12fc0dfdb3c5b7179267d34634aa7a2dc6e4 |
| SP3 C1XX + RTM C2 | C2 | msvc5_rtm\VC\BIN\C2.EXE | 6d1406af5f62647347cfa7175cd7e108b838d6841a546396f29252198a14d73d | e75aecaf4073b0817ffb638cae5fff636b2e2d1a090daabf8f68dbc954515fae | 6d1406af5f62647347cfa7175cd7e108b838d6841a546396f29252198a14d73d |
| SP3 C1XX + NT5 1592 C2 | C2 | msvc5_cc_nt5_1592\bin\c2.exe | 67b7244e3579b67e38375b47303025df950ffebb2c23b7c6794d2108a3875f54 | e75aecaf4073b0817ffb638cae5fff636b2e2d1a090daabf8f68dbc954515fae | 67b7244e3579b67e38375b47303025df950ffebb2c23b7c6794d2108a3875f54 |
| SP3 C1XX + NT5 1691 C2 | C2 | msvc5_cc_nt5_1691\bin\c2.exe | c7ca717fe5cb164f8cb660d9677cbfe759302a6ada583adb62c9cb37b5afb68b | e75aecaf4073b0817ffb638cae5fff636b2e2d1a090daabf8f68dbc954515fae | c7ca717fe5cb164f8cb660d9677cbfe759302a6ada583adb62c9cb37b5afb68b |
| SP2 C1XX + SP3 C2 | C1XX | msvc5_sp2\VC\BIN\C1XX.DLL | 8b66d3f14035bfa228e79d45481318457594f65ed91f87319d23932372857d8b | e27df3bb9a37058c85dad3fb7d1ed30b9e52d38fb6c0f66c8fdba0a11111d3d9 | 8b66d3f14035bfa228e79d45481318457594f65ed91f87319d23932372857d8b |
| RTM C1XX + SP3 C2 | C1XX | msvc5_rtm\VC\BIN\C1XX.DLL | fea1e9fbbc2d204202f1a5ea61e5a938b17a92acda57e16dd53d4ec01c9d186b | e27df3bb9a37058c85dad3fb7d1ed30b9e52d38fb6c0f66c8fdba0a11111d3d9 | fea1e9fbbc2d204202f1a5ea61e5a938b17a92acda57e16dd53d4ec01c9d186b |

The six private copies are under [`trees/`](trees/); all 2,715 files were checked against SP3, and only the designated swapped component differed in each copy. The recorded hashes are also in [`swapped-binary-hashes.json`](swapped-binary-hashes.json).

## Strict controls

| Compiler | Client /O2 de_file.cpp | Server /O1 de_file.cpp |
| --- | --- | --- |
| SP3 | 34/34 | 38/38 |
| SP3c1+SP2c2 | 34/34; kept 34/34, lost 0 | 38/38; kept 38/38, lost 0 |
| SP3c1+RTMc2 | 33/34; kept 33/34, lost 1 (`?df_Save@@YAHPAVDStream@@PAD@Z`) | 37/38; kept 37/38, lost 1 (`?df_Save@@YAHPAVDStream@@PAD@Z`) |
| SP3c1+NT5-1592c2 | 34/34; kept 34/34, lost 0 | 38/38; kept 38/38, lost 0 |
| SP3c1+NT5-1691c2 | 34/34; kept 34/34, lost 0 | 38/38; kept 38/38, lost 0 |
| SP2c1+SP3c2 | 34/34; kept 34/34, lost 0 | 38/38; kept 38/38, lost 0 |
| RTMc1+SP3c2 | 34/34; kept 34/34, lost 0 | 38/38; kept 38/38, lost 0 |

RTM C2 loses `?df_Save@@YAHPAVDStream@@PAD@Z` in both control images. The other tested C2s and both alternate C1XX fronts retain every SP3-strict control function.

## Residue bytes by function

Each row gives the SP3 byte difference followed by the result status for each hybrid. This reports the first non-strict function-level differences for both images, not a linked whole-image rebuild.

| Image | TU | Function | SP3 | SP3 + SP2 C2 | SP3 + RTM C2 | SP3 + NT5 1592 C2 | SP3 + NT5 1691 C2 | SP2 C1XX + SP3 C2 | RTM C1XX + SP3 C2 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Client.exe | SoundInstance.cpp | `?StartRendering@CSoundInstance@@UAEKXZ` | 44/U | 44/U | 44/U | 44/U | 44/U | 44/U | 44/U |
| Client.exe | SoundMgr.cpp | `?Update@CSoundMgr@@QAEKXZ` | 4/U | 4/U | 1922/U | 4/U | 4/U | 4/U | 0/S |
| Client.exe | collision.cpp | `?ClipBoxIntoTree2@@YAHGPAUCollideInfo@@H@Z` | 2/U | 2/U | 2/U | 2/U | 2/U | 2/U | 1371/U |
| Client.exe | collision.cpp | `?StairStepCollide2@@YAXGPAUCollideInfo@@@Z` | 9/U | 9/U | 49/U | 9/U | 9/U | 9/U | 13/U |
| Client.exe | Huffman.cpp | `?PopSmallest@@YAPAVHBNode@@AAV?$CMoArray@PAVHBNode@@VDefaultCache@@@@@Z` | 1/U | 1/U | 1/U | 1/U | 1/U | 1/U | 1/U |
| Client.exe | impl_common.cpp | `?ic_EulerRotateZ@@YAXPAUDRotation_t@@M@Z` | 33/U | 33/U | 167/U | 33/U | 33/U | 33/U | 33/U |
| Client.exe | impl_common.cpp | `?ic_EncodeCompressRotation@@YAXPAUDRotation_t@@PAUCompRot@@@Z` | 19/U | 333/U | 468/U | 19/U | 19/U | 19/U | 0/S |
| Client.exe | lmessage.cpp | `?ReadByteFL@LMessageImpl@@UAEKAAE@Z` | 4/U | 4/U | 4/U | 4/U | 4/U | 4/U | 4/U |
| Client.exe | lmessage.cpp | `?ReadWordFL@LMessageImpl@@UAEKAAG@Z` | 4/U | 4/U | 141/U | 4/U | 4/U | 4/U | 4/U |
| Client.exe | lmessage.cpp | `?ReadObjectFL@LMessageImpl@@UAEKAAPAVDObject@@@Z` | 4/U | 4/U | 4/U | 4/U | 4/U | 4/U | 4/U |
| Client.exe | lmessage.cpp | `?ReadVectorFL@LMessageImpl@@UAEKAAV?$_CVector@M@@@Z` | 4/U | 4/U | 4/U | 4/U | 4/U | 4/U | 4/U |
| Client.exe | lmessage.cpp | `?ReadCompVectorFL@LMessageImpl@@UAEKAAV?$_CVector@M@@@Z` | 4/U | 4/U | 4/U | 4/U | 4/U | 4/U | 4/U |
| Client.exe | lmessage.cpp | `?ReadCompPosFL@LMessageImpl@@UAEKAAV?$_CVector@M@@@Z` | 4/U | 4/U | 4/U | 4/U | 4/U | 4/U | 4/U |
| Client.exe | lmessage.cpp | `?ReadMessageFL@LMessageImpl@@UAEKAAPAVLMessage@@@Z` | 4/U | 4/U | 23/U | 4/U | 4/U | 4/U | 4/U |
| Client.exe | ClientMgr.cpp | `?cm_Init@@YAPAVCClientMgr@@XZ` | 45/U | 45/U | 45/U | 45/U | 45/U | 45/U | 45/U |
| Client.exe | clientde_impl_sys.cpp | `?cis_SetPixel@@YAKPAUHSURFACE_t@@KKK@Z` | 43/U | 43/U | 43/U | 43/U | 43/U | 43/U | 115/U |
| Client.exe | clientde_impl_sys.cpp | `?cis_GetBorderSize@@YAKPAUHSURFACE_t@@KPAUDRect_t@@@Z` | 26/U | 26/U | 26/U | 26/U | 26/U | 26/U | 285/U |
| Client.exe | clientde_impl_sys.cpp | `?cis_OptimizeSurface@@YAKPAUHSURFACE_t@@K@Z` | 43/U | 43/U | 43/U | 43/U | 43/U | 43/U | 95/U |
| Client.exe | clientde_impl_sys.cpp | `?cis_DeleteSurfaces@@YAXXZ` | 54/U | 54/U | 54/U | 54/U | 54/U | 54/U | 54/U |
| Client.exe | clientde_impl_sys.cpp | `?cis_RestoreSurfaces@@YAHXZ` | 54/U | 54/U | 54/U | 54/U | 54/U | 54/U | 54/U |
| Client.exe | clientde_impl_sys.cpp | `?cis_RestoreSurface@@YAHPAVCisSurface@@@Z` | 50/U | 50/U | 50/U | 50/U | 50/U | 50/U | 112/U |
| Client.exe | clientde_impl_sys.cpp | `?cis_BackupSurfaces@@YAHXZ` | 54/U | 54/U | 54/U | 54/U | 54/U | 54/U | 54/U |
| Client.exe | clientde_impl_sys.cpp | `?cis_GetSurfaceMemory@@YAKXZ` | 4/U | 4/U | 4/U | 4/U | 4/U | 4/U | 4/U |
| Client.exe | MoveObject.cpp | `?DoSolidWMCollision@@YAHPAUMoveState@@PAVDObject@@AAV?$_CVector@M@@2HAAH@Z` | 39/U | 39/U | 55/U | 39/U | 39/U | 39/U | 39/U |
| Client.exe | MoveObject.cpp | `?CheckIntersectOnMovement@@YAHPAUMoveState@@PAVDObject@@@Z` | 6/U | 6/U | 3302/U | 6/U | 6/U | 6/U | 6/U |
| Client.exe | SoundTrack.cpp | `?Init@CSoundTrack@@QAEHPAUPlaySoundInfo_t@@MPAUUsedFile_t@@PAVCSoundData@@@Z` | 11/U | 11/U | 11/U | 11/U | 11/U | 11/U | 11/U |
| Client.exe | s_client.cpp | `?sm_FlushUpdate@@YAHPAUUpdateInfo@@PAVCPacket@@EH@Z` | 3/U | 3/U | 3/U | 3/U | 3/U | 3/U | 1/U |
| Client.exe | streamsim.cpp | `?Write@SSMemStream@@UAEKPAXK@Z` | 1/U | 1/U | 1/U | 1/U | 1/U | 1/U | 4/U |
| Client.exe | SMoveAbstract.cpp | `?MoveAttachments@SMoveAbstract@@UAEXPAUMoveState@@@Z` | 23/U | 23/U | 23/U | 23/U | 23/U | 23/U | 0/S |
| Client.exe | DPlayDriver2.cpp | `??_GOursDPlayService@@UAEPAXI@Z` | 23/U | 23/U | 23/U | 23/U | 23/U | 23/U | 23/U |
| Client.exe | effects.cpp | `?Rotate_Update@@YAHPAUSurfaceData_t@@PAX@Z` | 37/U | 37/U | 540/U | 37/U | 37/U | 37/U | 453/U |
| Client.exe | geomroutines_includes.cpp | `?gr_SetupTransformation@@YAXPAV?$_CVector@M@@PAM0PAUDMatrix@@@Z` | 2/U | 2/U | 545/U | 2/U | 2/U | 2/U | 435/U |
| Client.exe | de_objects.cpp | `?obj_AddPolyGridToLeaves@@YAXPAUWorldBsp_t@@PAUPolyGrid_t@@@Z` | 49/U | 49/U | 564/U | 49/U | 49/U | 49/U | 228/U |
| Client.exe | consolecommands.cpp | `?con_RenderCommand@@YAXHQAPAD@Z` | 25/U | 25/U | 25/U | 25/U | 25/U | 25/U | 25/U |
| Server.dll | de_mainworld.cpp | `?w_LightLightTable@@YAXPAV?$_CVector@M@@0MPAULightTable_t@@@Z` | 14/U | 14/U | 14/U | 14/U | 14/U | 14/U | 35/U |
| Server.dll | de_mainworld.cpp | `?MatVMul@@YAXPAV?$_CVector@M@@PAUDMatrix@@0@Z` | 14/U | 14/U | 14/U | 14/U | 14/U | 14/U | 14/U |
| Server.dll | collision.cpp | `?FitIntoPushawayPlanes@@YAXXZ` | 5/U | 5/U | 5/U | 5/U | 5/U | 5/U | 14/U |
| Server.dll | collision.cpp | `?AddAndMoveBack@@YAXPAUDPlane_t@@0M@Z` | 10/U | 10/U | 10/U | 10/U | 10/U | 10/U | 0/S |
| Server.dll | collision.cpp | `?StairStepCollide2@@YAXGPAUCollideInfo@@@Z` | 36/U | 36/U | 36/U | 36/U | 36/U | 36/U | 35/U |
| Server.dll | collision.cpp | `?DoInterObjectCollisionResponse@@YAXPAVSMoveAbstract@@PAVDObject@@1PAV?$_CVector@M@@M@Z` | 2/U | 2/U | 417/U | 2/U | 2/U | 2/U | 17/U |
| Server.dll | impl_common.cpp | `?ic_UncompressSuperRotation@@YAXPADPAV?$_CVector@M@@1@Z` | 4/U | 4/U | 4/U | 4/U | 4/U | 4/U | 4/U |
| Server.dll | impl_common.cpp | `?ic_GetFileList@@YAPAUFileEntry_t@@PAPAXHPAD@Z` | 4/U | 4/U | 4/U | 4/U | 4/U | 4/U | 4/U |
| Server.dll | serverde_impl.cpp | `?si_RecurseAndFindObjectsInCone@@YAXPAUFastNode_t@@@Z` | 34/U | 34/U | 34/U | 34/U | 34/U | 34/U | 35/U |
| Server.dll | serverde_impl.cpp | `?si_GetAttachedModelNodeTransform@@YAKPAUHATTACHMENT_t@@PADPAV?$_CVector@M@@PAUDRotation_t@@@Z` | 12/U | 12/U | 12/U | 12/U | 12/U | 12/U | 0/S |
| Server.dll | serverde_impl.cpp | `?si_TiltToPlane@@YAXPAVDObject@@PAV?$_CVector@M@@@Z` | 6/U | 6/U | 6/U | 6/U | 6/U | 6/U | 16/U |
| Server.dll | DPlayDriver2.cpp | `??_GOursDPlayService@@UAEPAXI@Z` | 16/U | 16/U | 16/U | 16/U | 16/U | 16/U | 16/U |
| Server.dll | lasm.cpp | `?internal_Pow@@YAXPAULAsmMgr_t@@@Z` | 36/U | 36/U | 36/U | 36/U | 36/U | 36/U | 36/U |
| Server.dll | motion.cpp | `?Cross@?$_CVector@M@@QBE?AV1@V1@@Z` | 8/U | 8/U | 8/U | 8/U | 8/U | 8/U | 8/U |
| Server.dll | intersect_line.cpp | `?IntersectLine@@YAPAUNode_t@@PAU1@PAV?$_CVector@M@@11PAUDPlane_t@@P6AX0@Z@Z` | 39/U | 39/U | 39/U | 39/U | 39/U | 39/U | 39/U |

Only RTM C1XX + SP3 C2 turns five of these residue rows into strict matches: Client `SoundMgr.cpp` `?Update@CSoundMgr@@QAEKXZ`; Client `impl_common.cpp` `?ic_EncodeCompressRotation@@YAXPAUDRotation_t@@PAUCompRot@@@Z`; Client `SMoveAbstract.cpp` `?MoveAttachments@SMoveAbstract@@UAEXPAUMoveState@@@Z`; Server `collision.cpp` `?AddAndMoveBack@@YAXPAUDPlane_t@@0M@Z`; Server `serverde_impl.cpp` `?si_GetAttachedModelNodeTransform@@YAKPAUHATTACHMENT_t@@PADPAV?$_CVector@M@@PAUDRotation_t@@@Z`. These closures follow the C1XX change, while the C2 stays SP3.

## SP3-strict peer losses by TU

Counts are lost SP3-strict function peers in each module/TU. Aggregate totals are per-TU occurrences (a shared symbol in Client and Server counts once in each image).

| Image | TU | SP3 strict peers | SP3 + SP2 C2 | SP3 + RTM C2 | SP3 + NT5 1592 C2 | SP3 + NT5 1691 C2 | SP2 C1XX + SP3 C2 | RTM C1XX + SP3 C2 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Client.exe | SoundInstance.cpp | 32 | 0 | 0 | 0 | 0 | 0 | 1 |
| Client.exe | SoundMgr.cpp | 48 | 0 | 4 | 0 | 0 | 0 | 0 |
| Client.exe | collision.cpp | 28 | 0 | 6 | 0 | 0 | 0 | 3 |
| Client.exe | Huffman.cpp | 17 | 0 | 2 | 0 | 0 | 0 | 0 |
| Client.exe | impl_common.cpp | 52 | 0 | 5 | 0 | 0 | 0 | 4 |
| Client.exe | lmessage.cpp | 32 | 0 | 1 | 0 | 0 | 0 | 7 |
| Client.exe | ClientMgr.cpp | 56 | 0 | 2 | 0 | 0 | 0 | 0 |
| Client.exe | clientde_impl_sys.cpp | 35 | 0 | 1 | 0 | 0 | 0 | 0 |
| Client.exe | MoveObject.cpp | 31 | 2 | 9 | 1 | 1 | 0 | 5 |
| Client.exe | SoundTrack.cpp | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| Client.exe | s_client.cpp | 37 | 0 | 3 | 0 | 0 | 0 | 3 |
| Client.exe | streamsim.cpp | 21 | 0 | 0 | 0 | 0 | 0 | 0 |
| Client.exe | SMoveAbstract.cpp | 12 | 0 | 0 | 0 | 0 | 0 | 0 |
| Client.exe | DPlayDriver2.cpp | 78 | 0 | 7 | 0 | 0 | 0 | 0 |
| Client.exe | effects.cpp | 9 | 0 | 0 | 0 | 0 | 0 | 0 |
| Client.exe | geomroutines_includes.cpp | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| Client.exe | de_objects.cpp | 14 | 0 | 1 | 0 | 0 | 0 | 2 |
| Client.exe | consolecommands.cpp | 34 | 0 | 0 | 0 | 0 | 0 | 0 |
| Server.dll | de_mainworld.cpp | 26 | 2 | 4 | 2 | 2 | 0 | 5 |
| Server.dll | collision.cpp | 29 | 0 | 0 | 0 | 0 | 0 | 2 |
| Server.dll | impl_common.cpp | 72 | 0 | 0 | 0 | 0 | 0 | 3 |
| Server.dll | serverde_impl.cpp | 219 | 0 | 2 | 0 | 0 | 0 | 1 |
| Server.dll | DPlayDriver2.cpp | 80 | 0 | 7 | 0 | 0 | 0 | 0 |
| Server.dll | lasm.cpp | 42 | 0 | 0 | 0 | 0 | 0 | 0 |
| Server.dll | motion.cpp | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| Server.dll | intersect_line.cpp | 2 | 0 | 0 | 0 | 0 | 0 | 1 |
| TOTAL | per-TU occurrences | 1007 | 4 | 54 | 3 | 3 | 0 | 37 |

### Strict results summed across the screened TUs

These sums are function-by-TU results from single-object verification, not unique whole-image totals.

| Image | SP3 | SP3 + SP2 C2 | SP3 + RTM C2 | SP3 + NT5 1592 C2 | SP3 + NT5 1691 C2 | SP2 C1XX + SP3 C2 | RTM C1XX + SP3 C2 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Client.exe | 537 | 535 (peer losses 2) | 496 (peer losses 41) | 536 (peer losses 1) | 536 (peer losses 1) | 537 (peer losses 0) | 524 (peer losses 25) |
| Server.dll | 470 | 468 (peer losses 2) | 457 (peer losses 13) | 468 (peer losses 2) | 468 (peer losses 2) | 470 (peer losses 0) | 462 (peer losses 12) |

## Findings

- C2-only variants close **0/49** residual functions. In the residue TUs, SP2 C2 loses 4 SP3-strict peers; RTM C2 loses 54; NT5 1592 and NT5 1691 each lose 3. Including the strict controls, totals are 4, 56, 3, 3, 0, and 37 peers lost for SP2 C2, RTM C2, NT5 1592 C2, NT5 1691 C2, SP2 C1XX, and RTM C1XX respectively. None of the alternate C2s closes a residue while retaining its TU's SP3-strict peers.
- In byte-count terms (of the 49 selected functions), the C2 hybrids improved/worsened/left unchanged: SP3c1+SP2c2 0/1/48; SP3c1+RTMc2 0/12/37; SP3c1+NT5-1592c2 0/0/49; SP3c1+NT5-1691c2 0/0/49. These counts measure unmasked differences to the oracle; strict matching still requires relocation and reference proof.
- SP2 C1XX + SP3 C2 loses no residue peers and closes none. RTM C1XX + SP3 C2 closes five functions but loses 37 SP3-strict residue peers; it is a mixed front-end signal, not evidence for another C2.
- The control TU result and the earlier whole-tree measurements favor SP3 over the tested known C2s. Existing `analysis/tcrank.json` ranks SP3 best for ObjectDLL (2,324 strict functions, versus 2,323 NT5 1592, 2,315 SP2, and 1,595 RTM, out of 2,587); this is separate whole-tree evidence and does not itself resolve the engine residues.
- The read-only Planet Blupi `BLUPI-TOOL-01` result is a method precedent for crossing C1XX/C2 components on fixed source context. Its RTM C2 match does not transfer to Blood II: here RTM C2 loses control and residue peers and closes no residue.
- The selected residuals remain source/context work for C2 attribution. A function strict only with RTM C1XX is separately attributable to the front end under this fixed C2.

## Gate and scope

No source candidate was produced. `search.py` and `promote.py` were not run, as required by this lane; therefore no promotion gate was applicable or refused. The six hybrid trees, objects, exact per-TU status snapshots, compile logs, and swapped-component hashes are retained under this lane for review.
