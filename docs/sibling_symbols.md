# Sibling symbols: original LithTech names from the symbolised Shogo ports (2026-10)

Evidence class **SIBLING_SYMBOL**: the original LithTech symbol of the corresponding function in a sibling build of
the same engine lineage (Shogo 2.2.x engine line), carried over to a Blood II 2.1 function by a correspondence that
is *ours*. It is a name/signature/TU hypothesis, never a Blood II proof (GOALS.md 4, 7). Generated data:
`analysis/sibling_symbols.json` (git-ignored); the atlas ingests it (`scripts/atlas.py`, coverage kind
"sibling symbol" -- note: its label still says "Shogo Linux", the file now holds Linux and Mac entries).
Markers: **[EVIDENCE]** measured, **[HYPOTHESIS]** inference.

## Material and provenance
| sibling | what | compiler | symbols | provenance |
|---|---|---|---|---|
| `build/candidates/shogo_linux/bin/server.dll`, `soft.ren`, `de_msg.dll` | Hyperion/Titan Linux port (2001) | GCC 2.95.2, ELF32 i386 | `.symtab`, gcc2-mangled with parameter types | retail CD image, **owner decision pending** (docs/debug_artifact_search.md, coordinator note) |
| `build/candidates/shogo_mac/engine/retail10_2000-11_Shogo.pef`, `retail10_2000-10_SW-Renderer.out.pef` | Mac port (2000), client+server+engine+game statically linked in one PEF; software renderer | Metrowerks CodeWarrior, PowerPC | traceback-table names (cfront-style mangled) + `__sinit_<file>` markers + assert `__FILE__` strings | see `analysis/external_material.json` |
| `build/candidates/shogo_patches/shogo_ap/SoftSnd.dll` | Shogo SMPR alpha patch debug sound driver (1998-10-16) | MSVC, /Od, linker 5.10.7287 | no symbols; 12 `__FILE__` source paths | official mirror |
If the owner declines the Linux image, delete it, `build/candidates/shogo_linux/` and regenerate (the Mac entries
and the softsnd attribution do not depend on it).

## Tools
- `scripts/gcc2demangle.py` -- pre-ABI-v3 GNU demangler (classes, methods, const, ctors/dtors, operators,
  conversions, `Q` qualified names, `t` template classes, `H` template functions with `X` parameter refs, `T`/`N`
  back-references, function/array/pointer-to-member types, `_GLOBAL_` / thunks / type_info). All 3,146 mangled
  text symbols of the five Linux modules demangle (`--test`). `demangle_cw()`: CodeWarrior variant (`F` after the
  class, `C` const, `__ct`/`__dt`, `std` namespace, template arguments inside length-prefixed names, 1-based
  back-references); all 9,152 Mac names parse.
- `scripts/elfsyms.py` -- ELF `.symtab`/`.strtab`/section headers, `.rel.*` (non-PIC TEXTREL `server.dll`: every
  address operand carries a relocation; PIC `soft.ren`: call/pop/add GOT prologue, GOT slots via `.rel.got`, PLT via
  `.rel.plt`); per function: strings, int/float constants, displacements, external calls, internal calls, fn
  pointers, globals; module data words and `__vt_*` vtables. Output `build/sibling_symbols/elf_<module>.json`.
- `scripts/pefsyms.py` -- PEF container, pidata unpacking, loader section (imports, the full relocation opcode
  set), TOC from the main/most common transition vector; PowerPC features via capstone (TOC loads -> strings incl.
  string-pool `addi`, transition vectors -> fn pointers, globals, `lfs/lfd` constants, `li`/`lis+ori` constants,
  `bl` calls, glue stubs -> imports, MSL C functions -> external calls); TU per function. Output
  `build/sibling_symbols/pef_<build>.json`.
- `scripts/sibling_symbols.py` -- the aligner (method below) and the softsnd pass.

Regenerate: `python scripts/elfsyms.py; python scripts/pefsyms.py; python scripts/sibling_symbols.py [--report]`
(needs `analysis/engine_functions.json`, `analysis/engine_errnames.json`), then `python scripts/atlas.py`.

## Method
Only compiler-independent signals (the builds are GCC / CodeWarrior PPC vs MSVC 5 and not byte-comparable):
- **content tokens**: referenced C strings (also a string at p-4 of a function pointer in a data table, i.e.
  console-command tables), integer immediates without relocation, floating constants, calls of C-library/socket/
  math functions with normalised names;
- **structure tokens** recomputed every round from the accepted pairs: matched callee, matched caller, matched
  function whose address is taken, global variables whose correspondence is learnt from matched pairs;
- **position**: link order (functions between two consecutive matched pairs, monotone DP alignment accepted only
  when dropping a pair costs a margin), position in the ordered callee / fn-pointer lists of matched pairs,
  vtable / fn-table slots once >= 2 matched entries fix the shift (GCC `__vt_*` symbols give exact bounds);
- **parameters**: MSVC `ret N`, `ecx` read as `this`, caller cleanup vs the mangled parameter count; inconsistent
  candidates are rejected;
- **anchors** (final pass only): Blood II names already held (RETURN_ERROR originals, first-party `.lib` symbols,
  exports, AppHeaders slots -- `ServerDE::X` fn-pointer member <-> `si_X`, `ClientDE::X` <-> `ci_X`/... --,
  `Class::Method` strings), each only if exactly one sibling function carries the name.
Score = sum over shared tokens of weight/max(df_sibling, df_blood); acceptance requires the mutual best with the
runner-up <= 1/2 on both sides, a plausible size ratio and consistent parameters; each assignment is unique.
Confidence from independent signal categories (content-strong = token unique on both sides, content, structure,
position, params): high = content-strong + another category or >= 3 categories; medium = content-strong alone or
2 categories; low = position/call graph only. A callee-position pair supported by a single caller without further
shared evidence is always **low**. Post-hoc adjustments: neighbourhood with more inconsistent than consistent matched
call edges -> one level down; the blind pass (below) pairing differently -> low; **cross-sibling agreement** (Linux
and Mac independently map the Blood II function to the same name) -> high (medium if both were low); cross-sibling
disagreement -> low; Client.exe entries whose Server.dll counterpart (inventory `xmodule_structural`) carries the
same sibling function -> one level up, a different one -> low.

Held RETURN_ERROR / `Class::Method` names that occur on several Blood II functions are **not** identities
(`CPacket::WriteType` is printed by 46 Client.exe functions because the template is inlined into every packet
writer; `SetObjectChangeFlags` 10x): they are dropped from anchors and calibration.

## Calibration (blind pass: no anchors, no name-like strings) [EVIDENCE]
Agreement of the sibling name with the Blood II name already held (exact after the renames LTServerDE->ServerDE,
MyServerInterface->ServerInterface, Eng_SPhysicsLT->SPhysicsLT, SharedCommonLT->CommonLT, LTClientDE->ClientDE,
Eng_CPhysicsLT->CPhysicsLT, or same base name after a module prefix); *inline* = the held name belongs to a direct
caller/callee of the sibling function (the inlining boundary differs between the compilers).

| pair | blind pairs | checked | exact | base | inline | differ | high | medium | low |
|---|---|---|---|---|---|---|---|---|---|
| Linux server.dll -> Server.dll | 517 | 79 | 53 | 23 | 1 | 2 | 45/48 | 14/14 | 17/17 |
| Linux server.dll -> Client.exe | 465 | 51 | 23 | 23 | 3 | 2 | 23/26 | 9/10 | 14/15 |
| Mac Shogo -> Client.exe | 607 | 69 | 38 | 23 | 5 | 3 | 41/44 | 10/10 | 10/15 |
| Mac Shogo -> Server.dll | 291 | 37 | 21 | 12 | 3 | 1 | 19/21 | 6/6 | 8/10 |
(columns high/medium/low: name agrees / checked, per confidence of the blind pair.) Overall name precision on held
anchors 89-96 % (Server: Linux 76/79, Mac 33/37), 88-90 % (Client: Linux 46/51, Mac 61/69); the remaining "differ" are mostly cases where **both siblings agree with
each other against the held name**: `se_InitModelObject` vs RETURN_ERROR `se_InitModel` (the Blood II text names
another function), `CServerMgr::Update` (unique string "game time: %.2f") vs the AppHeaders slot attribution
`ServerDE::FindObjectsTouchingSphere` (the held slot name looks wrong), `OnPacketGroupPacket` vs
`OnMessageGroupPacket` (renamed between Blood II and the 2000 Mac build). Genuine errors are concentrated in
low-confidence single-caller position pairs (e.g. tiny helpers such as `dl_Insert`, `ObjectBank<..>::Init` that
MSVC inlined).

Independent cross-checks of the final pass [EVIDENCE]:
- **cross-sibling** (GCC/ELF vs CodeWarrior/PPC, separate alignments): Server.dll 560 agree / 11 differ,
  Client.exe 620 / 21, soft.ren 14 / 0, d3d.ren 8 / 1 (per method/confidence in
  `summary.cross_sibling_by_source_method_confidence`: score/anchor/order/table pairs 98-100 %, single-caller
  position pairs ~94 %).
- **Client.exe vs Server.dll** through the inventory's `xmodule_structural` map: Linux 431 agree / 14 differ, Mac
  401 / 11.

## Coverage (final pass; best entry per Blood II function) [EVIDENCE]
| module | first-party fn / bytes | high | medium | low | newly named (no >= medium name before) |
|---|---|---|---|---|---|
| Client.exe | 2,316 / 423,690 | 718 fn / 177,037 B | 287 / 50,499 | 247 / 43,978 | high 306 fn / 85,439 B; medium 196 / 34,908; low 228 / 37,842 |
| Server.dll | 1,579 / 191,114 | 523 / 82,141 | 188 / 29,423 | 147 / 13,448 | high 234 / 49,204; medium 165 / 27,177; low 145 / 13,419 |
| soft.ren | 539 / 162,023 | 20 / 42,410 | 13 / 18,292 | 13 / 4,929 | high 17 / 42,280; medium 10 / 17,660; low 13 / 4,929 |
| d3d.ren | 590 / 264,276 | 10 / 16,635 | 9 / 19,377 | 5 / 1,066 | high 7 / 16,505; medium 6 / 18,789; low 5 / 1,066 |
| DE_Msg.dll | 6 / 164 | - | - | - | Linux `de_msg.dll` holds only a port-specific `LoadString`; Blood II's is a resource DLL with CRT stubs |
Per source (functions high/medium/low): Client.exe Mac 694/249/170, Linux 518/164/98 (incl. via Server.dll);
Server.dll Linux 516/167/126, Mac 464/124/32. Atlas coverage kind "sibling symbol (>= medium)": Client 54 %,
Server 58 %, soft.ren 37 %, d3d.ren 14 %, runtime total 41 % of first-party bytes.

Structure recovered (>= medium, Client.exe / Server.dll): class methods of `LTServerDE` 39/40, `CNetMgr` 33/39,
`CSBase` 30/30, `MyServerInterface` -/27, `TCPDriver` 25/25, `LTClientDE` 24/-, `CServerMgr` 18/21, `CRezMgr` 18/11,
`CRezDir` 16/8, `CClientMgr` 10, `CClientShell` 10, `PhysicsLT` 10/10, `CLocalDriver` 2/13, `SMoveAbstract` -/12,
`CSoundMgr` 9, `DemoMgr` 8, `CStringHolder` 7/4, `CRezFile` 7/6, `CPacket` 5/6 (MSVC inlines most `CPacket`
read/write templates, so few out-of-line counterparts exist); free-function families on Client.exe: `si_` 145,
`ci_` 79, `sm_` 65, `con_` 38, `ic_` 35, `cis_` 28, `cm_` 16, `cc_` 15, `w_` 14, `dsi_` 14, `lasm_` 12, `hs_` 12,
`sf_`, `om_`, `cf_`, `df_`, `sb_`, `obj_`, `trk_`; renderers: `r_*` (sky, particles, textures, palette, edge table),
`sb_*`, `model_*`. Signatures (parameter types) come with every entry (`signature`).

## Translation units from the Mac build [EVIDENCE + HYPOTHESIS]
Per Mac function: own assert `__FILE__` string (`tu_evidence: mac_assert_file`, high), interpolation between two
functions of the same file in link order (`mac_assert_interpolated`, medium), else the `__sinit_<file>` segment it
lies in (`mac_sinit_tu`, low; a segment also contains earlier TUs without static initialisers, written
`prev | sinit` when known). Check against the Shogo 2.2 debug server.dll source paths already in the inventory:
assert-file 19/19 and interpolated 59/59 agree; sinit segments contain the right file in 77/81 (exact only 2) --
so only the first two are usable TU evidence. Blood II functions with a >= medium Mac TU: Client.exe 386 fn /
88,917 B, Server.dll 222 fn / 37,062 B.

## softsnd.dll and the debug SoftSnd.dll (shogo_ap, 1998-10-16) [EVIDENCE]
`analysis/sibling_symbols.json` key `softsnd.dll` (`tu_attributions`, evidence `debug_softsnd_1998_10`; no names --
the debug DLL has none). The debug DLL (1,213 discovered functions, incl. the static debug CRT) gives 142 functions a
file by own `__FILE__` reference or interpolation (softsound.cpp, sound.cpp, soundbuffer.cpp, voicemgr.cpp,
DSNDMGR.CPP, DSMStrm.cpp, DSMStrmThread.cpp, dsnderr.cpp, BASELIST.CPP, struct_bank.cpp). Aligned to Blood II
softsnd.dll with the same method: 73 pairs, 57 file attributions; the 6 overlapping with the existing os_ltdev
(May 1998) attribution all agree; **51 new**: high 3,413 B, medium 3,083 B, low 1,301 B, against 3,323 B attributed
before (of 20,446 first-party bytes) -- file coverage 16 % -> 54 % at any confidence (48 % counting only the new
>= medium attributions plus the earlier ones). Mostly DSNDMGR.CPP (35), then sound.cpp, DSMStrm.cpp, softsound.cpp.

## Conflicts
Recorded per pair in `conflicts` (sibling name vs held Blood II name): Server.dll 3 per source, Client.exe 4 (Linux)
and 6 (Mac), all listed above or inline-boundary cases (`si_DoObjectRotation` called by `ServerDE::SetObjectRotation`,
`ServerIntersectSegment` by `ServerDE::IntersectSegment`); one version difference
`LTServerDE::ThreadLoadFile` (a TNN-era addition, docs/sibling_pass.md) vs Blood II `ClientDE::GetSConValueFloat`
(rejected). "differ" pairs are not emitted as entries; "inline" pairs are emitted with a note.

## Limitations
- The siblings are later revisions (Shogo 2.2.x engine, ported 2000/2001): renamed/split functions, port-specific
  code (sockets, GUSI, SDL, GLX) and version additions occur; names are hypotheses for the Blood II function.
- Inlining differs between GCC, CodeWarrior and MSVC (templates such as `CPacket::WriteType`, `CMoArray`,
  `ObjectBank`, small `dl_*` helpers): a Blood II function may contain several sibling functions; the sibling name
  then names only the outer one, and position-based pairs around such helpers are the main error source (kept low).
- Precision is calibrated on functions that already had names (interface functions, RETURN_ERROR functions), which
  are not a random sample; cross-sibling agreement is the broader check, but both siblings share the same lineage and
  the same alignment method, so their agreement is not fully independent for position-only pairs.
- Renderers: little shared text and much platform code (D3D/DirectDraw vs GLX/Mac); only the shared framework
  (sky, particles, textures, struct banks) aligns. `glx.ren` and `cdaudio.dll` have no Blood II counterpart.
- Client.exe has no relocations; address operands are recognised as in-image values (validated against function
  starts / strings for data words).
