# Leverage pass: characterize deltas, measure seeds, rank closure routes

Owner directive (2026-10): optimize for leverage from the evidence we already hold; "do not decompile what
can be recovered by back-evolving a close surviving implementation" and "do not treat *not exact yet* as
*different code* until the delta has been characterized". This pass adds an exploratory layer for that.
**Nothing in it is a proof metric**: strict status still comes only from `scripts/engverify.py` /
`scripts/pecompare.py` and the per-module build scripts.

## 1. Delta characterization (`scripts/deltaclass.py`)

Question answered: *same ancestral implementation with a small version/compiler/context delta, or
genuinely different code?*

Each function is reduced to a compiler-insensitive **semantic event sequence**: callees (names when
known; aligned as kind `C`, names checked on aligned positions), non-stack memory displacements (structure
fields), globals, constants > 2, conditional branches, string-intrinsic expansions. Stack slots, argument
re-pushing, cdecl clean-up form, register choice and most scheduling do not change it. Instruction-level
views (L0 operands, L1 registers abstracted, L2 operand kinds) are kept as secondary signals.

Classes: `STRICT_EXACT_CANDIDATE`, `NEAR_CODEGEN_ONLY` (same events, different instructions: TU context,
flags, neighbouring compiler), `NEAR_LAYOUT_DELTA` (same events after a consistent offset/constant remap),
`NEAR_INLINE_OUTLINE`, `NEAR_LOCAL_DELTA` (few local edit blocks; containment = one side is the other plus
added blocks), `STRUCTURALLY_RELATED`, `MAJOR_SOURCE_DELTA`, `NO_USEFUL_CORRESPONDENCE`. Explained edits
(loop-rotation duplication, reordering, memory-only re-loads/CSE) are separated from unexplained ones.

**Calibration** (our strict functions present in both images = same source compiled /O1 vs /O2):

| set | near or exact | bytes |
|---|---|---|
| 552 known same-source pairs (Server.dll vs Client.exe) | 483 (87.5 %) | 88 % |
| negative control: 552 *different* functions of similar size | 20 (3.6 %) | 0.9 % (tiny stubs) |

Most remaining positive misses are genuine `DE_CLIENT_COMPILE` source differences (e.g. `df_Open`,
`se_LoadModel` do extra client work), i.e. correct answers. Calibration exposed two atlas facts:
identical-COMDAT folding gives one address several true names (`con_ExhaustMemory` = `dsi_OnReturnError` =
`df_Term`), so callee identity must be a name *set*; and some atlas callee names (sibling guesses) disagree
between the two images.

Before this layer, the triage tools (`nearmap.py` shingle containment, `seedtest.py`) could only say
"near/not found"; a seed with a shifted layout or one inserted guard scored like unrelated code.

## 2. Seed sweep (`scripts/seedsweep.py`)

The closest surviving *source* for the engine is AVP2-Reconstructed (LT2.2 Talon, a byte-matching VC6
decomp; three engine generations after Blood II but derived from the same code base). Its units compile
**natively with Blood II's own toolchain** (VC5 SP3 /O2) against the official Talon SDK/lithshared headers:
134 of 145 units (11 need DX9 headers or minor VC6-only constructs). Every Blood II function is paired
with its best seed function (by name key, then by event 4-gram features) and classified.

| | Client.exe | Server.dll |
|---|---|---|
| exact-candidate + codegen-only + layout | 27.3 KB | 11.8 KB |
| local delta | 42.3 KB | 17.7 KB |
| structurally related | 60.5 KB | 25.9 KB |
| major source delta (name-paired) | 23.4 KB | 34.3 KB |

Pairing precision measured on strict functions (true names known): name-paired near pairs ~100 %
(Client 27.8 KB all correct; Server 99 %); feature-only pairs ~50 % (they find a near *sibling* method,
e.g. `CRezFile::Write` for `CRezFile::Read`) -- kept as "unconfirmed".

Callee propagation through near seed pairs (aligned call sites) agrees with existing atlas names 91 % of
the time (190/209 Client, 136/161 Server) but adds only ~2.3 KB of new names: name coverage is no longer
the bottleneck; implementation guidance is.

## 3. Reconstruction potential (`scripts/leverage.py`, `docs/leverage.md` generated)

Best practical route per first-party runtime function (1,068,928 bytes):

| route | bytes | share |
|---|---|---|
| STRICT | 114,927 | 11 % |
| SEED_NEAR (name-paired near seed: back-evolve) | 14,938 | 1 % |
| SEED_NEAR_UNCONFIRMED (feature-paired near seed) | 28,392 | 3 % |
| SEED_RELATED (name-paired seed, structural delta: seed-guided rewrite) | 107,184 | 10 % |
| BINARY_GUIDED (near sibling/debug binary) | 294,015 | 28 % |
| NAMED (name/type only) | 142,495 | 13 % |
| **NO_PRACTICAL_ROUTE** | **366,977** | **34 %** |

Per module, *no practical route*: Client.exe 41 KB (10 %), Server.dll 11 KB (6 %), d3d.ren 209 KB (79 %),
soft.ren 83 KB (51 %). The blind work left is concentrated in the renderers. A string-literal probe
(`scripts/srcsim.py`) then showed that **59 % of d3d.ren's and 45 % of soft.ren's first-party strings occur
in AVP2-Reconstructed's d3d.ren source** (`common_stuff.cpp`, `d3d_init.cpp`, `d3d_texture.cpp`,
`d3d_draw.cpp`): the LT2.2 renderer descends from the LT1 renderer, so the renderers are a seed target, not
blind work [measurement in progress: `docs/seed_pass/renderer_avp2.md`].

**softsnd.dll is not on the 2.1 runtime path**: Blood II 2.x `Client.exe` imports `mss32.dll` (Miles)
directly and contains no `softsnd`/`SoundDLLSetup` reference; softsnd.dll is an unchanged 1.0 leftover.
The 2.1 sound path to reconstruct for SDL3 is the client's Miles-based sound manager (`soundmgr` cluster);
music still goes through the `MusicDLLSetup` interface (ima.dll / cdaudio.dll).

## 4. Ranked closure targets (Client.exe-first product route)

Top clusters by leverage (normalized TU label = recovered TU or seed unit; `dual` = also in the other
engine image, i.e. two independent compile oracles):

| cluster | Client bytes | non-strict routes (Client) | dual | status |
|---|---|---|---|---|
| s_client | 14.1 KB | seed related 5.1 K, binary 7.5 K | yes | in progress (Server side; Client copy follows from the same source) |
| serverde_impl | 17.0 KB | binary 11.6 K, named 3.2 K | yes | in progress |
| shellnet | 14.2 KB | binary 10.2 K, named 2.1 K, seed 1.9 K | partly | next (client) |
| de_mainworld | 11.9 KB | seed 6.6 K, binary 4.2 K | yes | next (shared) |
| netmgr (remainder) | 11.7 KB (2.5 K strict) | seed related 5.1 K | yes | next (shared, closure) |
| moveobject | 9.4 KB | seed related 6.6 K | yes | next (shared) |
| game_serialize | 6.2 KB | seed near 1.2 K, related 4.7 K | yes | next (shared) |
| soundmgr | 8.8 KB | seed 4.9 K, binary 3.8 K | partly | client (SDL3 audio boundary) |
| clientde_impl / _sys | 19.3 KB | seed 4.0 K, binary 7.8 K, named 6.1 K | no | client API surface |
| dsys_interface | 3.8 KB | seed near 1.7 K + 0.5 K | partly | client |

Plan: the shared clusters first (each closes in two images, and their layouts -- DObject, world/BSP,
physics -- feed the client clusters), then the client-only API/shell/network/sound clusters, in parallel
with the renderer seed pass.
