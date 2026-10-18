# Source-module residue: TU context, back end, or source? (2026-10)

Scope: the non-strict remainder of the source-available game modules (ObjectDLL 2.1 / NM first,
Blood2Sv / B2NmSrv, CShell). Question per translation unit: is a non-matching function caused by
(a) **TU context**, (b) the **compiler back end**, or (c) a **real source/header difference**?
All experiments live in `build/ctx2/` (scripts there, git-ignored; nothing in them is a
reconstruction). Fillers / dummy declarations below are diagnostics only and were never promoted.

## 1. Results

| target | strict before | strict after | effective before -> after | what changed |
|---|---|---|---|---|
| CShell 2.1 | 97.71 % | **97.95 %** | 99.72 -> 99.72 % | /YX build procedure |
| CShell NM | 97.76 % | **99.03 %** | 99.73 -> 99.73 % | /YX build procedure |
| Object 2.1 | 87.46 % | **90.53 %** | 95.56 -> 95.43 % | /YX build procedure |
| Object NM | 84.38 % | **86.85 %** | 94.57 -> 95.40 % | /YX build procedure |
| Blood2Sv 2.1 | 88.73 % | **93.31 %** | 97.19 -> 99.95 % | comparison fix (jump tables) |
| B2NmSrv NM | 83.84 % | **90.47 %** | 93.60 -> 99.12 % | comparison fix (jump tables) |

(`python scripts/measure.py`, toolchain msvc5_sp3, patches 0001-0002; `analysis/match_status.json`.)
No source/header patch was promoted: no header or source delta with independent evidence was
found (section 5). Two tool corrections were made instead:

1. **`scripts/build.py` now builds `/YX` projects as msdev does** (`--pch ide`, the new default):
   `/YX /Fp<obj>/<project>.pch /FD /Fd<obj>/`, serial, `.dsp` order. The previous procedure
   dropped `/YX` and `/FD` on the assumption that they are codegen-neutral; **`/YX` is not**
   (section 2). `--pch drop` keeps the old behaviour for diagnostics. Builds are reproducible
   (gate check: objects and image identical across two clean builds).
2. **`scripts/pecompare.py` masks switch jump tables in relocation-less EXEs.** Blood2sv.exe /
   B2NMSRV.EXE have no `.reloc`; pseudo-relocations were found by disassembly only, which never
   reaches the case-address tables that VC5 places inside the function after `jmp [reg*4+table]`.
   Those table dwords are now treated as relocations (and verified like any other in-function
   target by the strict check). The server's "MFC/CRT revision skew" (strgtold, open, output,
   wincore, occcont, GameServDlg, NetStart ...) was almost entirely this artefact: Blood2Sv
   UNPROVEN 5,633 B -> 108 B, B2NmSrv 12,851 B -> 1,758 B (memcpy/memmove 1,642 B of it).

## 2. How VC5 code generation depends on TU context (measured)

Measured by recompiling single TUs and searching every function in the oracle `.text`
(relocations wildcarded): `build/ctx2/{scan,scanall,t*}.py`.

* **What matters is the TU's symbol count.** One extra `extern int x;`, `typedef`, `struct S;` or
  global anywhere in the TU (front, between includes, or after all code) changes the generated
  code of count-sensitive functions; the *name* is irrelevant (6 different names: identical
  output); a prototype with one named parameter counts 2; `#define`s, comments, blank lines do not
  count. **Each distinct source file opened counts 1** (an empty forced-include or `#include`
  of an empty header = +1; re-including an already-included guarded header = 0).
* Not context: build path length, file name, absolute vs relative source path, the VC5 RTM vs SP3
  `INCLUDE` directory (same declaration counts), DX 6.0 vs 6.1 headers, several TUs in one `cl`
  invocation (no state carried between files).
* The sensitivity is periodic in the count (periods 2...128 observed, e.g. thief/prophet: any odd
  shift; DeathShroud: 49 mod 128) with some window/threshold patterns (Weapon: shifts 436-458
  mod 512; PlayerObj 2.1: >= 150). Inserting at the front or between includes is equivalent;
  inserting after all code is equivalent for most TUs (not for Weapon).
* The affected instructions are always the same kind: same-size functions with commutative x87
  operand order (`fld a; fadd b` vs `fld b; fadd a`), operand order of `or`/`lea`, register
  choice, stack-slot assignment and scheduling of vector temporaries (`VEC_DIST`,
  `m_MoveObj.GetPos()` copies). This is why the same functions (`AI_STATE_AttackClose/AttackFar/
  Escape_RunAway` of almost every AI class) are the residue in every build.
* **`/YX` (automatic PCH) changes code generation.** [CORRECTED 2026-10-18, experiment xp-pch: the
  mechanism is not a front-end count shift - the c1 continuation seed and all emitted $S suffixes are
  unchanged (delta 0); c2's persistent back-end symbol cursor shifts (-13 prophet / -12 Gideon) and that
  measured delta predicts the exact changed set. The window numbers below are empirical output
  correspondences, not PCH symbol deltas.] A TU compiled while creating an automatic PCH
  produces exactly the code of the same TU compiled without PCH plus a TU-specific number of
  extra declarations (e.g. prophet/thief/boneleech: an odd shift, ShikariAI 117 mod 128, Gideon
  4 mod 16, SoulDrudge 115 mod 128). In an msdev "Rebuild All" no two ObjectDLL TUs share a
  header prefix, so **every TU recreates the PCH** (verified: the `.pch` changes after each of the
  134 TUs) and the result does not depend on build order. Faithful `/YX` builds fixed 8.3 KB of
  previously UNPROVEN Object 2.1 code (Fanatic, prophet, ShikariAI, DrudgeLord, UndeadGideon,
  behemoth, boneleech, thief ...) and broke 9.3 KB elsewhere (OpheliaREV, GabriellaAI/REV,
  OpheliaAI, AI_Mgr ...), with a net strict gain of +3.07 pp (more functions at identical layout).
* **"Back end" differences were front-end/count effects.** [BOUNDED 2026-10-18, xp-pch: no uniform offset -
  gl +316 but $S +298 under real Object headers; a single-offset predictor fails.] Hybrid compiles (`cl /Bx<c1xx> /B2<c2>`,
  `build/ctx2/hyb2.py`): RTM's `c1xx.dll` + SP3 `c2.exe` produces *exactly* SP3 + N declarations
  (whole-object identical for prophet, Gideon, EnhancedGideon, thief) -- the RTM front end simply
  numbers symbols differently; SP2 and NT5 (1592, 1691) `c1xx` behave like SP3's. Under `/YX`, no
  alternative `c2.exe` (SP2 7153, NT5 1592/1691, SP3 DEU/JPN) reproduces a single residual Object
  function that SP3's misses; RTM's `c2` is much worse. The 58 "only other back ends" functions of
  `tcrank.py` (40 of them already shown to be count-reproducible) are therefore context, not a
  missing intermediate `c2.exe`.

## 3. Object residue per TU (after `/YX`)

Classes (per UNPROVEN function; `build/ctx2/residue.py` -> `build/ctx2/residue.json`):
**CTX_COUNT_JOINT** -- one symbol-count shift reproduces *all* owned functions of the TU in *both*
configurations (2.1 and NM are one tree built 20 s apart, so a source delta outside `#ifdef
_ADD_ON` must be the same in both); **CTX_COUNT_FUNC** -- the function alone is reproduced by a
shift common to both configurations, but not together with the rest of its TU;
**CTX_COUNT_ONECONFIG** -- reproduced by some shift, but no shift common to both configurations;
**CTX_UNRESOLVED** -- same kind of difference (operand order / scheduling), no shift in 0..1023
reproduces it; **LAYOUT_STUB** -- `_$E*` class-registration initialisers / 16-byte stubs whose
content matches but whose original copy is not at the expected layout position (the 194
initialisers are content-identical up to relocations; the locator needs an 8-byte relocation-free
window and otherwise only tries the expected position); **BACKEND** -- none.

UNPROVEN bytes by class:

| class | Object 2.1 | Object NM |
|---|---:|---:|
| CTX_COUNT_JOINT | 16,304 | 17,472 |
| CTX_COUNT_FUNC | 4,672 | 4,608 |
| CTX_COUNT_ONECONFIG | 7,456 | 8,048 |
| CTX_UNRESOLVED | 4,160 | 4,160 |
| LAYOUT_STUB | 768 | 224 |
| unscanned (`CDebris::CDebris`, NM) | 0 | 112 |
| BACKEND | 0 | 0 |
| real source/header difference | 0 | 0 |
| **total UNPROVEN** | **33,360** | **34,624** |

The other non-strict bytes are located functions whose bytes are equal under masking
(CODEGEN_EQUIVALENT 22,464 / 49,056 B; CONTENT_EQUIVALENT_AMBIGUOUS 13,280 / 15,328 B): callers
of UNPROVEN functions (`code-target-unlocated`), content-identical copies located at the wrong
copy (e.g. the NM `PostPropRead`/`CacheFiles` of different AI classes -- their string operands
then "differ"), and data-mapping inconsistencies that follow from those. None of the inspected
string-operand differences is a real string change.

Per TU (UNPROVEN bytes 2.1 / NM; joint = shifts relative to the `/YX` build that reproduce the
whole TU in both configurations, first values, scanned 0..127 or 0..1023):

| TU | 2.1 | NM | class | joint shifts |
|---|---:|---:|---|---|
| AI_Mgr | 10,592 | 12,352 | ONECONFIG / FUNC / UNRESOLVED (HandleTrigger 3,120) | none |
| GabriellaAI | 2,432 | 2,432 | JOINT | 56, 184, 312, 440 ... |
| GabriellaREV | 2,416 | 2,416 | JOINT | odd |
| PlayerObj (HandleMovement) | 2,992 | 0 | JOINT | 150-173 ... |
| Fanatic | 2,288 | 2,288 | FUNC (Special1) / UNRESOLVED (Escape_RunAway) | none |
| OpheliaREV | 1,696 | 1,696 | FUNC | none for both functions together |
| CivilianAI | 1,296 | 64 | ONECONFIG / FUNC | none |
| SoulDrudge | 1,024 | 1,024 | JOINT | 21, 85, 149 ... |
| IshmaelAI / IshmaelREV | 0 | 1,040 / 1,024 | JOINT | 6 mod 16 (22, 38, 54 ...) |
| ZealotAI | 1,008 | 0 | JOINT | 2, 6 |
| GameProjectiles | 32 (stub) | 928 | JOINT | 184-200, 440-446 ... |
| OpheliaAI | 848 | 848 | JOINT | 8, 24, 32, 40 ... |
| Gremlin | 0 | 768 | JOINT | 23, 39, 55 ... |
| UndeadGideon | 752 | 752 | JOINT | 5 mod 8 (not all) |
| CultistAI | 688 | 688 | JOINT | 6 mod 8 |
| DeathShroud | 592 | 592 | JOINT | 49 mod 128 |
| Weapon | 112 | 560 | JOINT | 436-458 mod 512 |
| DrudgeLord | 560 | 560 | JOINT | 5 mod 8 |
| EnhancedGideon | 560 | 560 | JOINT | 6 mod 8 |
| ShikariAI | 560 | 560 | JOINT | 7 mod 8 |
| Gideon | 528 | 528 | JOINT | 6 mod 16 |
| nightmare | 0 | 528 | JOINT | 3 mod 4 |
| TheHandAI | 464 | 464 | JOINT | 21 mod 32 (not all) |
| drudgepriest | 432 | 432 | JOINT | 2 mod 8 (not all) |
| ObjectUtilities | 0 | 432 | JOINT | 4 mod 16 |
| behemoth | 416 | 416 | ONECONFIG | none (2.1: 5 mod 16, NM: 15 mod 16) |
| AncientOneTentacle | 336 | 336 | JOINT | 8 mod 16 |
| stubs (`_$E*`, WeaponPickups, cpp_engineobjects_de, CameraSpot ...) | 768 | 224 | LAYOUT_STUB | - |

TUs whose UNPROVEN code disappeared with `/YX`: prophet, thief, boneleech, and most `_$E*`
initialiser stubs (ClientExplosionSFX, ClientLaserBeamSFX, ClientLightningSFX, ClientMarkSFX,
ClientParticleStreamSFX, corpse, ExitHint, FlagObjects, ItemPickups, NagaCeilingDebris, SmellHint,
BloodServerShell, PowerupPickups ...); Fanatic, ShikariAI, DrudgeLord, UndeadGideon and behemoth
lost part of theirs.

## 4. What the original context was (and was not)

* **Not one shared header delta.** If the shipping headers differed from the released ones by a
  shared declaration delta, every TU including that header would need the same shift. They do
  not: e.g. DeathShroud needs 49 mod 128 and GabriellaAI 56 mod 64/128 (no common value in
  0..1023, both include the same AI headers); CultistAI needs 6 mod 8, DrudgeLord 5 mod 8,
  prophet-like TUs an odd shift. The required shifts are TU-specific.
* **Most TUs are consistent with a per-TU edit.** 20 of the 28 residual TUs have a shift common to
  2.1 and NM, i.e. are explained by *some* count-only difference of their own sources (e.g.
  unused locals or declarations removed after 1999-02-26, a different `#include` list). Such a
  difference leaves no other trace in the binary, so the shift alone does not identify the edit.
* **Header revisions available do not fit.** LithTech SDK 24.2a (Dec 1998) AppHeaders differ from
  the release in layout-changing ways (sound API: `PlaySoundLocal/3D/Ambient` in `ServerDE`,
  `PlaySoundInfo` fields, `m_nVoiceType` in `engineobjects.c`; Blood II's `GetPointShade`,
  `OnClientEnterWorld(hClient, pClientData, clientDataLen)` are missing): it is a sibling branch,
  not an earlier Blood II revision, and cannot have built the shipping code (call offsets differ).
  Its only layout-neutral deltas (`asdf=asdf; a=a;` in the placement `operator new`, the
  `#if _MSC_VER != 1100` placement delete in `serverobj_de.h`) do not add symbols under VC5.
  Shogo 2.2 AppHeaders are 29/30 identical. VC5 RTM headers have the same declaration counts as
  SP3's (identical results); VC6 headers change AI_Mgr only for the worse.
* **2.0 is no differential oracle for this residue**: only 43 % of 2.1's located functions
  (>= 200 B) occur unchanged in 2.0, and almost none of the AI TUs' (class layouts changed between
  2.0 and 2.1); none of the residual functions' shipping bytes occur in 2.0.
* **Dated comments** in the released source after the build date: none in ObjectDLL headers
  (latest `AI_Mgr.h` flags are dated 02/25/1999, the day before the build). File times are useless
  (VSS get, 1999-04-02 14:07) except `Misc/` (Dynarray.h 1999-03-17, already patched).
* **Candidates tried and rejected** (`build/ctx2/trytree.py`, full Object 2.1 + NM builds):
  re-enabling the commented-out includes of the released source --
  `AI_Mgr.cpp: //#include "clientbloodtrail.h"` (2.1: -41 strict functions),
  `PlayerObj.h: //#include "gib.h"` (2.1: -60), `AI_Mgr.h: //#include <windows.h>` (does not
  compile, as its comment says), `Weapon.cpp: //#include "ShellCasing.h"` (NM: CWeapon::Update and
  UpdateMuzzleFlash become strict, no regressions; 2.1: no change). The last one passes the gate
  (`--only object_2.1 --only object_nm`: ACCEPT, gained 2 NM functions, lost 0) but was deliberately
  **not promoted** (`build/ctx2/cand_weapon_shellcasing.patch`, log `build/ctx2/gate_weapon.log`):
  Weapon needs a shift of 436-458 in *both* configurations, the header supplies it in NM only, so it
  does not reproduce one context for the one shipping source file. A header-addition search
  (`build/ctx2/hdrsearch.py`: every project header added to a TU) is not discriminating -- e.g. 8
  unrelated headers fix CultistAI in both configurations, none fixes Weapon.

## 5. What remains and why

* **Object**: ~33 KB UNPROVEN per configuration, all of the TU-context kind (operand order,
  register choice, scheduling; equal sizes). No back-end difference remains measurable with the
  available VC5 builds; no real source difference was found. 63-64 % of the bytes are reproduced
  by a symbol-count shift of their own TU that is common to 2.1 and NM, 85-87 % by some shift
  ("source proven up to TU context" -- a diagnostic, never a strict match). The actual per-TU
  declarations of the shipping revision are unknown; without further evidence (another source
  snapshot, debug symbols, `.plg` logs) they cannot be reconstructed honestly. AI_Mgr's
  HandleTrigger and Fanatic's Escape_RunAway (4.2 KB) are not reproduced by count shifts at all
  (other context: perhaps declaration *order* or local-variable changes inside the function).
* **Blood2Sv / B2NmSrv**: game objects are now strict apart from identity ambiguity; the remaining
  108 B / 1,758 B are tiny MFC stubs placed differently by the linker and memcpy/memmove (NM).
  The earlier "different CRT/MFC revision" hypothesis is withdrawn.
* **CShell**: unchanged nature -- the LTGUIMgr remainder (reconstructed library). Count shifts do not
  reproduce its residual COMDATs against the released `LTGUIMgr.lib` (LTGUIFadeColorCtrl,
  LTGUIListCtrl, LTGUISliderCtrl, CoolFont; LTGUIFont partly), and `/YX` does not change the library
  result, so the RTM-only/SP3-only split there is not explained by context yet.
* **Engine strand**: the same model applies (`docs/seed_pass/util.md` section 2). "Compiler-limited"
  residues of the engine reconstructions should be read as symbol-count context; the final TU
  contents (all declarations and files) decide them.

## 6. Reproduce

```
python scripts/measure.py                                   # authoritative numbers (now /YX-faithful)
python scripts/build.py object Release --src build/src/b2_21 --pch drop --out build/ctx2/drop --map  # old procedure
python build/ctx2/scanall.py --key object_2.1 --yx --nmax 127 TU.cpp ...    # count scans
python build/ctx2/hyb2.py object_2.1 TU.cpp ...                             # front/back-end hybrids
python build/ctx2/residue.py                                                # classification table
python build/ctx2/hdrsearch.py TU.cpp ...                                   # header-addition search
```
