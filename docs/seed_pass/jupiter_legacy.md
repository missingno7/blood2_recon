# Seed pass: preserved older code inside the Jupiter tree ("jupiter_legacy")

Question (owner): do the older copies kept inside `assets/external/jupiter_jsj2008` -- `runtime/kernel/toport/src`
and `tools/shared/{engine,model,world}` -- preserve pre-Jupiter / DirectEngine-era forms that are closer to
LithTech 1.0 (Blood II 2.1) than the live `runtime/*` files, and can they be back-evolved to strict?
Everything below is measured; strict claims are relocation-masked byte matches at the expected RVA
(`scripts/seedtest.py` + a direct expected-RVA check), pending coordinator integration and
`scripts/build_engine.py` / `scripts/engverify.py`. Nothing under `recon/` was edited; candidates and
proposals are in `build/candidates/legacy_*` (git-ignored).

## 0. Bottom line

* **Not systematically closer than AVP2-Reconstructed; closer than the live Jupiter runtime for the shared
  engine core.** The legacy layers are an *intermediate* snapshot (later than the Talon/AVP2 fork in places,
  earlier than the final runtime in others), not an LT1 copy. Markers: `tools/shared/engine/bindmgr.cpp`
  already prints `bm_GetInstanceHandle` (Blood II and AVP2 keep the LT1 copy-paste name
  `bm_SetInstanceHandle`); `tools/shared/engine/wave.cpp` is *newer* than `runtime/sound/src/wave.cpp`
  (adds the DirectMusic `wavh` chunk); `toport` is a set of port templates cut from an older Windows
  snapshot -- older declarations survive (`LTBOOL` compare results, `struct SMusicMgr_t` with `char*`
  parameters, `while(1)`, `__D_UTIL_H__`) while platform bodies were stubbed (`bindmgr.cpp`, `text_mgr.cpp`:
  "DAN - temporary") or rewritten (`str_FormatString` via `StringTableLookup`, `strcmp` without `== 0`).
* **Where they pay off: whole-file text.** `tools/shared/engine/dsys_interface.cpp` contains the client
  branch (`DE_CLIENT_COMPILE`) with the 28 client functions of Blood II Client.exe in the image order (except
  the static `dsi_GetDLLModes`, emitted after its caller); AVP2 has the same set and the live runtime all
  but the client file copier (Talon/Jupiter-era bodies), but the tools text is much closer (share of the final strict client text: tools
  0.69, AVP2 0.47, runtime 0.28). Back-evolved, it closes the **Client.exe dsys_interface.cpp TU:
  36/36 functions, 3,990 bytes** (Server.dll object unchanged). With `dutil.cpp` (toport), `load_pcx.cpp`
  (toport seed) and `bm_GetInstanceHandle`: **40 new Client.exe functions / 4,539 bytes byte-exact under
  relocation masking at their expected RVAs**, all proposals integration-ready (section 4).
* Leverage: the `jupiter_legacy` sweep moves **708 B (Client) + 140 B (Server)** into SEED_NEAR_UNCONFIRMED,
  all feature-paired (~50 % precision); no name-paired route changes. The strict results above are the value
  of this pass, not the sweep.

## 1. Inventory and duplicates

| layer | files | what it is | compiled (VC5 SP3 /O2 /GX, per image) |
|---|---|---|---|
| `runtime/kernel/toport/src` | bindmgr, dutil, load_pcx, musicmgr.h, stringhelper, stringmgr, text_mgr | port templates; identical in gh_jupiter, gh_ltjs, gh_katana_lithtech (katana: only `stringhelper.h` differs) | 4 of 7 (bindmgr/text_mgr are bodiless stubs, excluded) |
| `tools/shared/engine` (+ `sys/win`) | 66 (27 .cpp) | the tools' private engine snapshot | 22 of 27 (dsys_interface, wave need missing headers) |
| `tools/shared/model` | 17 .cpp | ModelEdit model library | 9 |
| `tools/shared/world` | 17 .cpp | DEdit editor world (Edit*, Prefab*, node_ops) | 3 (rest needs `boundingsphere.h`, absent) |

Two include orders are compiled (live runtime headers first; legacy headers first) -- they compile different
subsets (`toport/load_pcx.cpp` needs `tools/shared/engine/pixelformat.h`). Scan for further copies of
`runtime/`/`libs/` files elsewhere in the tree (basename + text): only D3D8-era tool copies
(`RenderStylesEditor`, `HeightMaptoNormalMap`, `ltdmtest`, `Dtx*`) -- later than the runtime, no Blood II
relevance. `tools/shared` in gh_katana_lithtech equals jsj2008 except `model/model.cpp`. Task 5 (expansion)
was therefore not triggered.

## 2. Calibration on strict Blood II units

**Text level** -- share of the lines of our strict Blood II source (normalized, comments stripped) that occur
in each version (`build/seeded/*`; note the circularity: a unit's own base wins by construction):

| strict unit (base) | legacy copy | live Jupiter | AVP2 |
|---|---:|---:|---:|
| stringmgr.cpp (toport) | **0.659** | 0.594 | 0.594 |
| stringmgr.h (toport) | **0.850** | 0.750 | 0.750 |
| classbind.cpp (tools) | **0.758** | 0.318 | 0.379 |
| classbind.h | **0.733** | 0.467 | 0.467 |
| concommand.cpp (tools) | 0.541 | 0.509 | **0.553** |
| concommand.h (tools) | **0.486** | 0.351 | 0.378 |
| dsys_interface.cpp (tools) | **0.550** | 0.236 | 0.427 |
| dhashtable.cpp (tools) | **0.829** | 0.691 | 0.658 |
| conparse.cpp (**AVP2** base) | **0.578** | 0.567 | 0.322 |
| bindmgr.cpp (AVP2 base) | 0.636 (tools) / 0.091 (toport stub) | 0.455 | **0.727** |
| streamsim.cpp (AVP2 base) | 0.790 | 0.765 | **0.815** |
| de_memory.h (AVP2 base) | 0.500 | 0.500 | **0.583** |
| client dsys_interface (this pass, section 4.1) | **0.689** | 0.281 | 0.474 |
| load_pcx.cpp (this pass, section 4.3) | **0.583** toport / 0.542 tools | 0.542 | 0.417 |

**Code level** -- every strict function (EXACT_MATCH in `analysis/engine_recon_status.json`) classified with
`scripts/deltaclass.py` against the name-matching function of each compiled version (bytes of strict functions
whose best match is near/exact; denominator = bytes where the version has the function at all):

| TU | Client legacy | Client Jupiter | Client AVP2 | Server legacy | Server Jupiter | Server AVP2 |
|---|---|---|---|---|---|---|
| bindmgr | **224/224** | 128/224 | 224/224 | **178/178** | 86/178 | 178/178 |
| classbind | 224/416 | 192/416 | **528/528** | 64/264 | 41/264 | **301/356** |
| concommand | 1264/2528 | 912/2528 | **2752/2752** | 753/1756 | 547/1756 | **1123/1939** |
| conparse | 304/368 | 176/368 | **368/640** | 173/229 | 0/229 | **229/435** |
| dhashtable | 1392/1488 | 1392/1488 | **1648/1648** | 606/1170 | 645/1209 | **793/1290** |
| streamsim | 704/1344 | 784/1344 | **816/1376** | 567/896 | 567/896 | 567/926 |
| stringmgr | 464/960 | **656/960** | **656/960** | 190/723 | **376/723** | **376/723** |
| de_memory | 48/192 | 128/432 | **160/464** | 36/133 | 44/268 | **68/292** |
| all strict (71 KB) | 5.2 KB | 21.3 KB | **32.9 KB** | 3.1 KB | 17.4 KB | **21.2 KB** |

Per function: `bm_BindModule`/`bm_UnbindModule` are NEAR_CODEGEN_ONLY from the tools copy (AVP2 NEAR_LOCAL,
Jupiter MAJOR); `cc_PrintStringColor` (Client 0x14f30) NEAR_LOCAL 0.89 from tools (Jupiter structural, AVP2
none); `cc_TermState` tools 0.87 vs Jupiter 0.65 (AVP2 0.98). Toport `stringmgr` is *further* than the runtime
at code level (`str_FormatString` MAJOR 0.44, `str_CompareStrings` MAJOR 0.23: port rewrites), although its
text is closer. **Verdict: AVP2 > legacy >= live Jupiter** for code; the legacy copy beats the live runtime in
bindmgr, classbind, concommand, conparse; ties in dhashtable/streamsim; loses in stringmgr/de_memory.

The owner's bindmgr hypothesis: `runtime/kernel/toport/src/bindmgr.cpp` is a bodiless port stub (every
function `return 0; // DAN - temporary`) and cannot be back-evolved. The `tools/shared/engine` copy is the
closer Jupiter-family text, but AVP2 stays the better base (higher text share, and it alone keeps the LT1
`bm_SetInstanceHandle` name in `bm_GetInstanceHandle`). **No rebase proposed**; the missing Client function is
added to the AVP2-based unit (section 4.4).

## 3. Per-file genealogy and results

| legacy file | Blood II counterpart (TU, RVAs) | closest version (measured) | version deltas | strict (this pass) | seeded unit? |
|---|---|---|---|---|---|
| tools `dsys_interface.cpp` (client branch) | Client.exe dsys_interface.cpp 0x21490..0x22519 (36 fn) | **tools** (text 0.69 vs AVP2 0.47 / runtime 0.28; all three have the function set) | LT1: `r_TermRender(mgr,1)`, `r_InitRender(mgr,mode)`, no cresl.dll, no GetDefaultWorld/GetVersionInfo, `Sleep` without `ms>0` test, `vsprintf`, 12-byte `FileRef_t`, CClientMgr +0x124/+0x128/+0x1044 | **36/36 EXACT_MASKED, 3,990 B** | yes: proposed `engine_jupiter` (dsys_interface.cpp + new dsys_interface.h) + `managers` clientmgr_lt1.h fields |
| toport `dutil.cpp` | Client.exe dutil.cpp: `du_UpperStrcmp` 0x22a50; `du_strupr` not linked | toport = runtime = AVP2 (all STRICT_EXACT_CANDIDATE); toport text keeps `while(1)`, `__D_UTIL_H__` | none in code | **1/1, 68 B** | yes: proposed `dutil` |
| toport `load_pcx.cpp` | Client.exe load_pcx.cpp: `pcx_Create` 0x353c0 (389), `pcx_Destroy` 0x35550 (18); caller `con_LoadBackground` 0x162c0 ("console.pcx") | AVP2 0.64 > **toport 0.61** > tools 0.46 > runtime 0.43 (deltaclass, pcx_Create2); text of the result: toport 0.58 | LT1: one dalloc'd block {w,h,pitch,pal[768],data}, 8-bit 1-plane only, no PFormat/TGA | **2/2, 407 B** (pcx_Destroy pattern is generic: 4 hits, expected RVA) | yes: proposed `load_pcx` |
| tools `bindmgr.cpp` | Client.exe bindmgr.cpp 0x14d0..0x15ff; `bm_GetInstanceHandle` 0x1590 (74 B) missing | AVP2 (keeps the LT1 `bm_SetInstanceHandle` error name; tools/runtime fixed it) | Server.dll: GetInstanceHandle not linked | **1 new function, 74 B** (the 4 existing stay EXACT) | proposed `engine_avp2` edit (no rebase) |
| toport `stringmgr.cpp/.h` | strict already (engine_jupiter, 13+14 EXACT) | text: toport; code: runtime = AVP2 | toport: port FormatString/strcmp | -- | already seeded |
| tools `classbind`, `concommand`, `dhashtable`, `conparse`, `streamsim` | strict already | see section 2 | -- | -- | already seeded; no rebase (conparse text favours tools 0.58 vs its AVP2 base 0.32, code favours AVP2) |
| toport `musicmgr.h` | the `SMusicMgr` music-driver interface (ima.dll MusicDLLSetup, recon/drivers/DE/Build/ima/musicmgr.h) | **toport = AVP2** (0.976); runtime/shared/src/musicmgr.h is the later form | toport/AVP2: `struct SMusicMgr_t`, `char*`, `LTBOOL`, `unsigned long m_ulCaps`, `}; /*SMusicMgr,*/` (= LT1 typedef); runtime: `const char*`, `bool`, `uint32` | -- (header; our ima header already has the LT1 tag/types, proven by ima.dll and the Shogo manglings `SMusicMgr_t`, `FPvT0cUl`) | no: confirms recon header, adds nothing beyond AVP2 |
| toport `text_mgr.cpp` | Client.exe text_mgr.cpp **0x67090..0x67b7f, ~2.7 KB** (atlas: visit_pvs low; sorts between tcpdriver and timemgr: `time_GetTime` 0x67ba0) | toport is a stub (only `tmgr_RasterizeText_T` has a body); live runtime text_mgr: GetStringDimensions NEAR_LOCAL 0.71, CreateFont 0.63, DeleteFont 0.65, CreateSurfaceFromString 0.69, DrawTextToSurface 0.38, Init/Term MAJOR | LT1 `tmgr_Init(ClientDE*)` fills the ClientDE slots (+0x128 CreateFont, +0x12c DeleteFont, +0x154 CreateSurfaceFromString, +0x170 GetStringDimensions, +0x174 DrawStringToSurface); GDI DIB-section text DC (globals 0x491b78..0x491ba0) | not attempted | lead (runtime seed + toport skeleton): map below |
| toport `stringhelper.cpp/.h` | none (MFC `CMapWordToPtr` clone for the port string table) | -- | -- | -- | no |
| tools `dtxmgr.cpp` | Client.exe dtxmgr.cpp 0x22520 (343, dtx_Alloc-like), `dtx_Create` 0x22680 (814), 0x229b0 (146) | AVP2 0.53 > tools 0.49 > runtime 0.32 (dtx_Create) | LT1 DTX v-2, 0x48 header + 0x14 per mip, one block; Jupiter is DTX v-5 with sections/PFormat | -- | no (binary-guided rewrite) |
| tools `geomroutines.cpp` | gr_SetupTransformation, MatMul, gr_GetPerpendicularVector | tools = runtime (text 0.98); AVP2 >= | none | -- | no |
| tools `wave.cpp` | Client/Server SoundData.cpp `CSoundData::GetWaveInfo` (strict already) | **newer than runtime** (DirectMusic `wavh`) | -- | -- | no |
| tools `nexus.cpp`, `genltstream`, `version_*`, `lightmap_*`, `light_table`, `world_tree`, `pixelformat`, `converge` | none or tools-only (preprocessor/WorldTree/D3D) | = runtime | -- | -- | no |
| world `oldtypes.h` | -- | `#define DWORD uint32` etc. compatibility shim for the editor; **no world layouts** (the verified LT1 world structs of docs/seed_pass/renderer.md have no counterpart here) | -- | -- | no |
| world `node_ops`, `WorldNode`, `Edit*`, `Prefab*` | none (DEdit editor only) | -- | -- | -- | no |
| model `animtracker.cpp` | Client.exe animtracker (`trk_*` 0x1060..0x1240) | structural 0.10-0.29 (trk_Update NEAR_CODEGEN 0.67; AVP2 0.55) | ModelEdit snapshot | -- | no |

text_mgr.cpp lead (Client.exe, image order): 0x67090 static-init thunk (g_Fonts ctor 0x670a0 + atexit 0x670b0,
dtor 0x670c0), 0x670d0 `tmgr_Init(ClientDE*)`, 0x67190 CreateFont (CreateFontA; 12-byte font node
{link prev/next, HFONT}), 0x67240 DeleteFont(HDEFONT), 0x67260 internal DeleteFont, 0x672c0
GetStringDimensions, 0x67360 DrawStringToSurface, 0x67400 InternalDrawStringToSurface (Rectangle + TextOutA),
0x67540 SizeTextSurface (CreateDIBSection, width rounded up to 32), 0x67630 DrawTextToSurface (renderer
surface callbacks), 0x67a00 CreateSurfaceFromString, 0x67ad0 Term, 0x67b40 DeleteAllFonts. Font list =
released `GoodLinkList.h` CGLinkedList (count 0x491b78, head 0x491b7c).

## 4. Proposals (integration-ready; coordinator decides)

All: Blood II flags from `recon/engine/manifest.json` (Client.exe `/O2 ... /D DE_CLIENT_COMPILE`), proofs
reproduce with the commands listed; each directory holds `proposed_seeded/<unit>/{seed.json,edits.json}`
(copy-range ops + our text; base repo pinned: jupiter_jsj2008 `0eab18289bed72879eddb648d3311075b108cf46`,
gh_avp2_recon `589e337b99e89de37529e1d7cc41999ea90f3528`, per-file sha256), `materialized/<unit>/`,
`manifest_fragment.json`, the compiled objects and seedtest JSON. The matcher reported no verbatim seed line in
our text ops.

### 4.1 Client.exe dsys_interface.cpp -- `build/candidates/legacy_dsys_interface/`
* `proposed_seeded/engine_jupiter`: full unit; **changed** `dsys_interface.cpp` (client branch under
  `#ifdef DE_CLIENT_COMPILE`; `dsi_OnReturnError` gets the `m_bBreakOnError`/`DebugBreak` body; the server
  `dsi_PrintToConsole`/`dsi_OnMemoryFailure` move under `#else`), **new** `dsys_interface.h` (base
  `tools/shared/engine/dsys_interface.h`: ClientGlob, every used offset verified with g_ClientGlob = 0x48eda0),
  other 7 files byte-identical to the current unit.
* `proposed_seeded/managers`: `clientmgr_lt1.h` adds CClientMgr `m_pClientDE` +0x4, `m_hClientResourceModule`
  +0x124, `m_hShellModule` +0x128, `m_hFileMgr` +0x1044 (replacing pad bytes; offsets of existing members
  unchanged) and declares `dsi_DoErrorMessage` as returning DRESULT; other 14 files identical. C_Util.cpp and
  ClientMgr.cpp compile to identical functions with it (checked). Note: `build/seeded/clientde_impl` (another
  strand) also uses `m_hFileMgr`/`m_hClientResourceModule` -- merge.
* `manifest_fragment.json`: the dsys_interface TU with `modules: [Server.dll, Client.exe]` and 36 Client.exe
  expected RVAs (tiny accessors share patterns: `dsi_IsInputEnabled`/`IsConsoleUp`/`IsClientActive`/
  `GetInstanceHandle`/`GetMainWindow`, the key-queue getters, `dsi_OnMemoryFailure` -- all checked directly at
  their expected RVA).
* Results: Client.exe 36/36 EXACT_MASKED (4,240 object bytes, 3,990 image bytes); Server.dll: object identical
  function-by-function to the current unit (9 EXACT + folded dsi_OnReturnError).

### 4.2 dutil.cpp -- `build/candidates/legacy_dutil/` (new unit `dutil`, base toport): Client.exe
`du_UpperStrcmp` 0x22a50 EXACT_MASKED (unique), `du_strupr` not linked. Server.dll has no dutil.cpp (its two
identical 65-byte bodies 0x4125 strict, 0xae5d unresolved, belong to other TUs). Link order: after dtxmgr.cpp.

### 4.3 load_pcx.cpp -- `build/candidates/legacy_load_pcx/` (new unit `load_pcx`, base toport): `pcx_Create`
0x353c0 EXACT_MASKED (unique, deltaclass STRICT_EXACT_CANDIDATE), `pcx_Destroy` 0x35550 (generic pattern,
expected RVA). Client.exe only. Atlas TU label for these two should change from LocalDriver.cpp (low) to
load_pcx.cpp (sorts directly before LocalDriver.cpp).

### 4.4 bindmgr.cpp -- `build/candidates/legacy_bindmgr/` (`proposed_seeded/engine_avp2`: only `bindmgr.cpp`
changed): adds `bm_GetInstanceHandle` (AVP2 text, `RETURN_ERROR(1, bm_SetInstanceHandle, DE_INVALIDPARAMS)`);
Client.exe 5/5 EXACT_MASKED at 0x14d0/0x1510/0x1530/0x1590/0x15e0; Server.dll 4/4 unchanged,
`bm_GetInstanceHandle` not linked (fragment lists it under `not_linked`).

deltaclass on the 44 functions of the proposed objects (40 new + the 4 strict bindmgr ones): 18 STRICT_EXACT_CANDIDATE, 14 NEAR_CODEGEN_ONLY, 9 NEAR_LOCAL_DELTA,
3 STRUCTURALLY_RELATED -- the non-exact classes come from callee-name keys (CRT/IAT/unnamed atlas callees):
the already-strict `bm_BindModule` gets NEAR_CODEGEN_ONLY 0.89 the same way. The byte check is the evidence.

Reproduce (paths relative to the repo):
```
python scripts/seedtest.py build/candidates/legacy_dsys_interface/materialized/engine_jupiter/dsys_interface.cpp --module Client.exe \
    --inc build/candidates/legacy_dsys_interface/materialized/managers --inc build/seeded/packet --inc build/seeded/rezmgr
python scripts/seedtest.py build/candidates/legacy_dutil/materialized/dutil/dutil.cpp --module Client.exe
python scripts/seedtest.py build/candidates/legacy_load_pcx/materialized/load_pcx/load_pcx.cpp --module Client.exe
python scripts/seedtest.py build/candidates/legacy_bindmgr/materialized/engine_avp2/bindmgr.cpp --module Client.exe
```

## 5. Seed sweep and leverage

`scripts/seedsweep.py --seed jupiter_legacy` (entry `SEEDS['jupiter_legacy']` + `legacy_objects()`; objects
`build/seedsweep/jupiter_legacy_<variant>[_lh]`, 3,374 seed functions per variant; output
`analysis/seedsweep/jupiter_legacy__<module>.json`):

| class (bytes) | Client.exe | Server.dll |
|---|---:|---:|
| STRICT_EXACT_CANDIDATE | 1,647 | 186 |
| NEAR_CODEGEN_ONLY | 2,484 | 1,796 |
| NEAR_LOCAL_DELTA | 4,358 | 2,219 |
| STRUCTURALLY_RELATED | 4,595 | 2,733 |
| MAJOR_SOURCE_DELTA | 2,033 | 2,832 |

`scripts/leverage.py` with vs without the legacy sweep: Client.exe BINARY_GUIDED 351 B + NO_PRACTICAL_ROUTE
288 B + SEED_RELATED 69 B -> SEED_NEAR_UNCONFIRMED (708 B); Server.dll BINARY_GUIDED 140 B ->
SEED_NEAR_UNCONFIRMED. All are feature pairs (e.g. `w_FindWorldModel`/`FindProp` paired with `cb_FindClass`,
TVector3 operator COMDATs 0x3e660..0x3e730, ObjectBank::AllocVoid shapes) -- low confidence. Functions whose
best seed is now `jupiter_legacy`: Client 27 B SEED_NEAR / 484 B SEED_RELATED / 708 B unconfirmed; Server
26 / 124 / 202 B. The route view does not see section 4 (it counts strict only after integration):
integrating it moves 4,539 Client.exe bytes to STRICT (of which 2,019 STRONG_SOURCE_DESCENDANT, 1,807
CONTEXT_GUIDED, 533 CURRENTLY_UNRESOLVED, 180 PLATFORM_GLUE in the current atlas).
