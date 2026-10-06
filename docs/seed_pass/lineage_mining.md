# Lineage mining: LT1-ancestral implementation source in the trees we hold

Strand of the seed-ancestry work (docs/GOALS.md section 4 and the engine addendum). Question: which
surviving C/C++ *implementation* files descend from (or are ancestral to) the LithTech 1.0 code of Blood II
2.1, which currently non-strict Blood II functions they map to, and whether they back-evolve into strict
matches. The Blood II 2.1 shipping binaries are the oracle; seed text is evidence only. Nothing under
`recon/engine`, `recon/seeded` or the manifest was changed: all candidates are under `build/candidates/<name>/`
and are proven here only up to `scripts/seedtest.py` EXACT_MASKED (relocation-masked byte identity at the
expected RVA). The strict verdict (relocation/call/data binding) comes from `build_engine.py` / `engverify.py`
after integration by the coordinator.

Scope note (coordinator, mid-pass): Jupiter's legacy layers (`runtime/kernel/toport/*`, `tools/shared/*`)
belong to a separate pass and seed (`jupiter_legacy`). The `jupiter` seed added here excludes them
(`exclude_units`); toport objects already existed from `scripts/johnsonsweep.py` and were compiled by that
earlier run, not extended here.

## 1. Ancestry scan (what the trees actually contain)

| tree | implementation files with LT1-era evidence | verdict for Blood II |
|---|---|---|
| Jupiter `runtime/*` (jsj2008; same text in gh_jupiter, gh_ltjs, gh_katana_lithtech) | 25 runtime units keep 1995-1998 `CREATED` headers (table below), some `{BP 1/2/98}` / `[kef 02/21/99]` change notes, `bdefs.cpp` "3rd November 1995" | **headers survive, bodies mostly do not**: near code is concentrated in small API wrappers (see section 2); the dated files' main bodies are LT3 rewrites |
| Jupiter `libs/lith`, `libs/rezmgr`, `libs/stdlith` | `baselist.cpp`, `virtlist.cpp`, `stringholder.cpp` (1997 headers), rezmgr | already exploited (RezMgr/Lith strict, docs/seed_pass/rezmgr.md); nothing new |
| Jupiter `libs/dibmgr` (`dib.cpp`, `dibmgr.cpp`, `dibpal.cpp`, 1997 headers) | LT1-era DIB library | **no counterpart** in the 2.1 runtime images (no DibMgr strings; Client.exe's only CreateDIBSection call, 0x675f3, belongs to the text manager tmgr_ 0x670d0..0x67b40, whose AVP2 seed `text_mgr.cpp` is only STRUCTURALLY_RELATED, events 0.30) |
| AVP2-Reconstructed (Talon decomp) `src/client/clientde_impl.cpp`, `src/client/sys/win/winclientde_impl.cpp`, `src/shared/mathlt_impl.cpp` | no headers (decomp), but the **function set and order of the LT1 ClientDE API** (`ci_Init` slot order, `cis_Init`, music/joystick/config functions that Jupiter dropped) | **closest source for the client API TUs** (section 3) |
| NOLF 1.003 official (`gh_nolf_osgcc`): `LT2/sdk/inc/ltquatbase.cpp`, `ltengineobjects.cpp`; `NOLF/Shared/*` | quaternion code (LT1 bodies, used by util pass); engine objects = game side; Shared = game code | nothing beyond the util pass (`ltquatbase.cpp` re-used here via the `lt1quat` unit) |
| AVP2 official (`avp2_src_ia` zip) | `LT2/lithshared` = WON + STLport implementation only; game code | no engine implementation |
| F.E.A.R. SDK | `libs/stdlith`, `ltengineobjects.cpp` (later generation) | nothing new |
| Shogo source (`shogo_src_ia` zip) | `ObjectDLL`, `ClientShellDLL`, `AppHeaders`, `ShogoServ`, 2 `Misc` files | game/server-app code only; no engine helpers |
| `gh_lt1_renderer` (D, RE) | format/ABI constraints only | not ancestry; not needed for the candidates below. `io_scene_lithtech` / `LTWorldConverter` not fetched (no candidate here needed ABC/world layouts) |

Dated Jupiter runtime files vs their Blood II footprint (bytes of non-strict Blood II functions whose best
Jupiter pairing is in that unit; `near` = deltaclass near class, `rel` = name-paired structural; C = Client.exe,
S = Server.dll):

| Jupiter unit | header date | C near | C rel | S near | S rel |
|---|---|---:|---:|---:|---:|
| `server/src/servermgr.cpp` | 1996-11-08 | 331 | 3,004 | 39 | 3,031 |
| `server/src/s_net.cpp` | 1996-01-12 | 0 | 7,372 | 0 | 425 |
| `shared/src/moveobject.cpp` | change notes 1999 | 535 | 6,707 | 276 | 4,509 |
| `client/src/clientmgr.cpp` | 1996-11-07 | 49 | 4,473 | 0 | 54 |
| `client/src/clientshell.cpp` | 1997-02-25 | 238 | 2,923 | 158 | 0 |
| `shared/src/collision.cpp` | 1996-01-12 | 576 | 1,066 | 40 | 966 |
| `shared/src/geomroutines.cpp` | 1996-05-01 | 574 | 609 | 0 | 616 |
| `client/src/shellnet.cpp` | 1997-02-25 | 367 | 769 | 0 | 0 |
| `client/src/consolecommands.cpp` | 1997-05-07 | 500 | 0 | 0 | 0 |
| `server/src/serverde_impl.cpp` | (c) 1998-99 | 475 | 766 | 320 | 1,739 |
| `client/src/sprite.cpp` | 1996-11-20 | 249 | 489 | 0 | 0 |
| `client/src/cutil.cpp` | 1997-01-15 | 230 | 271 | 0 | 62 |
| cnet, particlesystem, shelltransfer, input, bdefs, gamemath, geometry | 1995-1997 | 0 | <= 362 | 0 | <= 94 |

Measured conclusion: an LT1-era file header is **not** a predictor of near code in Jupiter; the near
material is API glue whose shape the engine generations kept (ClientDE/ServerDE wrappers, CLTMath wrappers,
driver tables). For those, the Talon decomp (AVP2) carries the LT1 function *set and order*, Jupiter often the
closer *bodies* -- the useful seed is the union, checked against Blood II.

## 2. Jupiter seed in the leverage layer

`scripts/seedsweep.py` has a new `jupiter` seed (runtime/* + libs/*, toport excluded): compiled per engine
image like the original (Client variant `DE_CLIENT_COMPILE DE_LOCAL_SERVERBIND`, Server variant
`DE_SERVER_COMPILE`; VC5 SP3 /O2 /GX, VC6 fallback; workspace/shim and objects shared with
`scripts/johnsonsweep.py`), one seed name for both images (dual detection). `scripts/leverage.py` now keeps the
best seed per function across seeds (near > name-paired > closer class > higher event ratio).
Run: `python scripts/seedsweep.py --seed jupiter` then `python scripts/leverage.py`.

Marginal effect of `jupiter` over AVP2 + `jupiter_legacy` (current atlas, runtime bytes):

| module | SEED_NEAR | SEED_NEAR_UNCONFIRMED | SEED_RELATED | BINARY_GUIDED | NAMED | NO_PRACTICAL_ROUTE |
|---|---:|---:|---:|---:|---:|---:|
| Client.exe | 13,730 -> 15,714 (+1,984) | 24,439 -> 27,681 (+3,242) | 68,211 -> 87,839 (+19,628) | 175,904 -> 154,890 (-21,014) | 43,201 -> 39,518 (-3,683) | 40,776 -> 40,619 (-157) |
| Server.dll | 1,255 -> 1,936 (+681) | 4,801 -> 5,629 (+828) | 39,126 -> 43,205 (+4,079) | 75,959 -> 70,780 (-5,179) | 1,957 -> 1,873 (-84) | 10,988 -> 10,663 (-325) |

Main movers: 41 Client functions (17.9 KB) BINARY_GUIDED -> SEED_RELATED (name-paired Jupiter function with
structural delta), 19 (3.0 KB) BINARY_GUIDED -> SEED_NEAR_UNCONFIRMED. SEED_NEAR gains are small wrappers
(cutil, MaybeDrawConsole, ClientStringWhine, LoadSprite, soundmgr Create3D/CreateSWSamples, cis_ surface,
mathlt Euler/Setup*, LTTimer, ftserv accessors). Jupiter is a route upgrade, not a closure source on its own.

## 3. Candidates: correspondence -> reconstruction -> status

All compiled with the pinned engine toolchain (VC5 SP3, Client.exe `/O2 ... /D DE_CLIENT_COMPILE`,
Server.dll `/O1`, manifest include path) via `scripts/seedtest.py`. "EXACT" below = EXACT_MASKED at the
expected RVA (several also hit other identical masked patterns; the expected RVA is fixed in the fragment).

### 3.1 `clientde_impl.cpp` (Client.exe, client API TU ~0x4c40..0xafa0, 25 KB, client-only)

* **Correspondence.** Blood II's `0x6e00` (1,881 B, atlas BINARY_GUIDED, unnamed) is **`ci_Init(ClientDE*)`**:
  196 stores of function addresses into the released `client_de.h` ClientDE slots in AVP2's `ci_Init` order
  (incl. its out-of-layout-order pairs SetRenderMode/GetRenderMode, PlayList after DeletePlayList, InitSound
  before GetSound3DProviderLists), ending in `cis_Init(pClientDE)` at 0xb7e0. The ci_ bodies follow in the
  same order as AVP2's file (StartGame 0x7560 ... Parse 0xaf60), confirming the TU and its source order.
* **Back-evolution (measured deltas).** API generation: LT1 types (DBOOL = char, DRESULT, DE_* codes),
  `vsprintf` instead of `_vsnprintf(.., 499, ..)`; LT1 component macros `VEC_COPY`/`ROT_COPY` instead of
  struct assignment (GetObjectPos/Rotation, GetGlobalLightScale: struct assignment gives different
  instruction selection); `ci_SetObjectPos` checks `m_pCurShell` and passes bForce = FALSE (2-arg LT1 slot);
  one resource module for FormatString (Talon has a localized one first); video through the LT1 Smacker glue
  (four small functions, names ours); console var access through `DECommandVar` offsets 0x14/0x18.
  Layout: CClientMgr +0x124 m_hClientResourceModule, +0x278 m_GlobalLightScale, +0xd44/+0xd48 frame/cur time,
  +0xff0 m_AxisOffsets, +0xffc m_InputMgr, +0x1010/+0x1014 input state/tracking, +0x1044 m_hFileMgr;
  CClientShell +0x28/+0x2c game times, +0x48 client ID, +0xa8 shell mode, GetClientObject() 0x5ce20; DObject
  +0x70 m_pUserData, +0x11c client flags; camera +0x128..+0x150, light radius +0x128, container code +0x1ac
  (DObject is 0x128 bytes); InputMgr slot table = AVP2 `input.h` offsets (0x10..0x54 verified).
  Evidence: `CClientMgr::AppInitMusic` is declared with a 1-byte return in the LT1 header (the caller tests
  `al`; `neg eax` would otherwise be emitted).
* **Result.** 89 functions EXACT (ci_Init + 88 ClientDE functions), **5,306 B** of non-strict Client code
  (BINARY_GUIDED 2,906, NAMED 1,086, SEED_NEAR_UNCONFIRMED 943, SEED_RELATED 241, SEED_NEAR 99, plus 31 B the
  atlas labels as CRT `_strftime`). Remaining in the TU: sound slice (CSoundMgr), render/2D, particles,
  polygrid, model animation, Get3DCameraPt, queries.
* **Atlas corrections from the slot table:** 0xaa50 is `ci_GetLightColor` (atlas: CRT `_strftime`,
  THIRD_PARTY); 0x6b80 is `ci_FreeServiceList` (atlas: GetServiceList); 0x9970 is ci_GetObjectFlags in this
  TU (atlas TU serverde_impl); with `cis_Init` the two tables bind all 227 ClientDE slots to RVAs.
* **Type evidence for `recon/engine/DE/Shared/impl_common.h`** (the C++ table assignments need exact types;
  released client_de.h and server_de.h agree): `ic_GetModelNodeTransform` returns DBOOL (header: DRESULT),
  `ic_InterpolateRotation` returns DRESULT (header: void), `ic_UpperStrcmp` returns DBOOL (header: int).
  ci_Init's relocations will reference the slot-typed manglings.

### 3.2 `clientde_impl_sys.cpp` (Client.exe ~0xafa0..0xdab0, client-only)

* **Correspondence.** 0xb7e0 (457 B, unnamed) is **`cis_Init`**: AVP2 `winclientde_impl.cpp` cis_Init slot
  order, `sb_Init(&g_SurfaceBank, sizeof(CisSurface) = 0x28, 10)`, mask lookup, `tmgr_Init(pClientDE)`.
  The LT1 file name is not Jupiter's: the TU sits between clientde_impl.cpp and ClientMgr.cpp in Blood II's
  alphabetical link order, so it must sort there (atlas label `clientde_impl_sys.cpp` is consistent).
* **Back-evolution.** LT1-only prologue (no seed has it): a 32-entry 5-bit -> 8-bit colour table,
  `(DDWORD)(((float)i * 255.0f) / 31.0f)` -- VC5 turns the division by a float constant into a multiply by
  its reciprocal and keeps two multiplies only with this association (other forms fold 255/31 into one
  constant); no CreateSurfaceFromString / alpha slots; CisSurface without m_Alpha; `cis_CreateColor` builds
  the colour and then ORs the transparency bit (not two SETRGB_F/SETRGB_FT returns).
* **Result.** 12 functions EXACT (cis_Init, CreateColor, SetupColor1/2, UnoptimizeSurface,
  GetScreenSurface, CreateSurface, Get/SetSurfaceUserData, GetSurfaceDims, DrawSurfaceToSurface,
  WarpSurfaceToSurface): **1,016 B** (BINARY_GUIDED 457, SEED_NEAR 304, NO_PRACTICAL_ROUTE 199, NEAR_UNC 56).

### 3.3 `impl_common.cpp` transform helpers (dual: Server.dll 0xf899..0xfb88, Client.exe 0x28f60..0x29d7f)

* **Correspondence.** Jupiter/AVP2 `mathlt_impl.cpp` CLTMath methods = LT1 `ic_` helpers (Shogo debug path
  `C:\proj\DE\Shared\impl_common.cpp`): gr_SetupTransformation(pos, rot, NULL, mat) wrappers, translation
  from the matrix, quat <-> matrix, Euler rotation = rotation vectors + RotateAroundAxis.
* **Back-evolution.** Free functions with pointer arguments and the slot return types (EulerRotate* /
  RotateAroundAxis void, UpperStrcmp DBOOL, InterpolateRotation DRESULT); LT1 quaternion routines (`lt1quat`
  unit, float* quaternions); `ic_GetRotationVectorsFromMatrix(pMat, pUp, pRight, pForward)` forwards to
  `Mat_GetBasisVectors(pMat, pRight, pUp, pForward)` (argument permutation proven by the push order).
* **Result.** Server.dll **13/13 EXACT** (360 B) plus the header COMDATs quat_ConvertFromMatrix 0xf670,
  quat_Slerp 0xf939, quat_GetVectors 0xeb82, Mat_GetBasisVectors 0xf5c3 also EXACT from this TU. Client.exe
  9/13 EXACT (435 B); SetupRotationFromMatrix, InterpolateRotation, EulerRotateX, EulerRotateY differ only in
  commutative x87 operand order inside inlined quaternion code (the TU-context effect of
  docs/seed_pass/util.md section 2; not a source difference). Not done: ic_SetupEuler / ic_RotateAroundAxis
  (need the DMatrix rotation helpers 0x10cd6 / 0x10edb / 0x10dc4).

### 3.4 Characterized but not reconstructed

| Blood II | seed | delta | why not now |
|---|---|---|---|
| CSoundMgr::Create3DSamples / CreateSWSamples (Client 0x619e0 / 0x61be0, 632 B) | Jupiter `sound/src/soundmgr.cpp` | NEAR_LOCAL_DELTA 0.80 / 0.77: 2 unexplained edit blocks (4 events), 7 vs 5 calls | needs the CSoundMgr layout and the Miles wrapper names: part of a soundmgr TU pass (8.8 KB cluster) |
| TCPDriver (Server tcpdriver.cpp 0x29f63.., Client 0x646e0..) | Jupiter `kernel/net/src/sys/win/udpdriver.cpp` | NEAR_LOCAL 0.70-0.92 on 4-5 functions; rest is a UDP rewrite | DEBUG_GUIDED already; legacy transport (GOALS section 13) |
| LoadSprite (Client 0x58970, 416 B) | Jupiter `client/src/setupobject.cpp` | NEAR_LOCAL 0.63 | sprite file layout; with setupobject TU |
| CClientMgr::ForwardMessagesToScript, MaybeDrawConsole, ClientStringWhine | Jupiter cutil.cpp / clientmgr.cpp | NEAR 0.69 / 0.77 / 0.67 | managers unit (C_Util / ClientMgr) owns these TUs |

## 4. Ranked by reconstruction leverage (bytes this pass can close)

| # | candidate | modules | EXACT_MASKED functions | non-strict bytes closed | proof state |
|---|---|---|---|---:|---|
| 1 | clientde_impl.cpp (ci_Init + 88) | Client | 89 | 5,306 | needs coordinator integration (engine globals; managers header additions) |
| 2 | clientde_impl_sys.cpp (cis_Init + 11) | Client | 12 | 1,016 | needs integration (engine globals) |
| 3 | impl_common.cpp transform slice | Server + Client | 13 + 9 (+4 context residues) | 360 + 435 | needs integration (calls into gr_/quat/counter/helpers) |
| 4 | soundmgr samples, TCPDriver, LoadSprite | Client (+Server) | - | ~2.3 KB near | seed-characterized only |

Total from this pass: **Client.exe 110 functions / 6,757 B, Server.dll 13 / 360 B** EXACT_MASKED, previously
non-strict (mostly BINARY_GUIDED / NAMED: the ClientDE surface had names from the slot table but no source).
Beyond the bytes: ci_Init and cis_Init, once strict, bind the whole ClientDE slot table (227 RVAs) to names.

## 5. Integration material (build/candidates/, scratch)

| candidate dir | proposed seeded unit (`proposed_seeded/<unit>/`: seed.json, edits.json, own/) | manifest fragment | notes |
|---|---|---|---|
| `clientde_impl/` | `clientde_impl` (base AVP2 `src/client/clientde_impl.cpp`; own: `musicmgr.h` = copy of recon/drivers ima header, `de_objects_lt1.h`) | `manifest_fragment.json` (89 Client RVAs; `seeded_includes` managers, packet) | **requires `managers_headers.patch`** (clientmgr_lt1.h / servermgr_lt1.h additions: members listed in 3.1, InputMgr table, AppInitMusic/StartShell/ClearInput/GetClientObject declarations; no offset or size change of existing members) |
| `clientde_impl_sys/` | `clientde_impl_sys` (base AVP2 `src/client/sys/win/winclientde_impl.cpp`) | `manifest_fragment.json` (12 Client RVAs) | globals g_ColorScale5To8 0x8f700, g_SurfaceBank 0x8f790, g_ScreenSurface 0x8f7b0, g_MaskLookup 0x8f7d8 defined in the TU |
| `impl_common/` | `impl_common` (base Jupiter `runtime/shared/src/mathlt_impl.cpp`) | `manifest_fragment.json` (13 Server + 13 Client RVAs; quat/Mat COMDATs listed separately) | `seeded_includes` lt1quat; return types per section 3.3 |

Units were created with `materialize_seeded.create` (SEEDED redirected to the candidate dir) and
re-materialized into `build/seeded/<unit>`; the materialized sources reproduce the same EXACT_MASKED results.
`scripts/seedtext_audit.py` on the proposed units: 0 files above threshold (own headers 0 % / 6 %); no
verbatim seed lines in the units' own text. Helpers left in the candidate dirs: `gen_ciinit*.py` (slot table
from the binary), `tryvar.py` (statement variant search).

## 6. Next steps

1. Integrate 3.1-3.3 through build_engine/engverify (apply `managers_headers.patch` to the managers unit
   first); fix impl_common.h return types (3.1 last bullet) before ci_Init binds them.
2. Finish clientde_impl.cpp: sound slice (needs CSoundMgr layout -- do with the soundmgr TU), render glue
   (FlipScreen..End3D, RenderCamera: RenderStruct layout from docs/seed_pass/renderer.md), particles /
   polygrid / model animation (AnimTracker layout), Get3DCameraPt (AVP2 matched it in its wave 7).
3. impl_common: the DMatrix helpers (0x10cd6, 0x10edb, 0x10dc4) unlock ic_RotateAroundAxis / SetupEuler and
   the compressed position/rotation writers; the Client context residues should be retried with the full TU.
4. The same table-function technique applies to the server side: the ServerDE/CommonLT table initialiser in
   serverde_impl (other agent's TU) gives the analogous slot-to-RVA binding.
