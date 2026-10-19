# Base header chain reconstruction — hc-base

STATUS: partial. Winner: none. Closest measured candidate: checkpoint 02/08;
not promotable (17 strict-row losses and one formerly verified vtable).

Experimental worktree `D:/Prog/blood2_recon_wt_chain`, branch `header-chain`,
starting at `f08ac162`, 2026-10-18. Names, analysis and comments in this ledger
are OURS. No promotion, accepted-state edits, compiler/oracle edits or commits.

## Scope and measurement

Recover the shared bdefs / platform / memory chain below the manager headers.
Every proposal is an ancestry hypothesis, not an original LT1 source claim.
Only EXACT_MATCH and FUNCTION_MATCH_STRICT count. Counts below use distinct
native RVAs; row counts additionally include strict COMDAT copies.

Commands: `python scripts/build_engine.py --root D:/Prog/blood2_recon_wt_chain`,
`python scripts/hdrgraph.py --jobs 1 --out candidates/hc-base/graph-00.json`,
`python scripts/header_chain.py snapshot STEP`, `python scripts/hdrimpact.py BASE NEW`.
Explicit `--root` prevents accepted-state publication. Checkpoint statuses,
objects, source hashes, first unmasked byte differences and `$S` local-static
suffixes are preserved in `candidates/hc-base/STEP/`. Masked byte distances are
diagnostics only; the unchanged full verifier determines strict status.

`context.py next` failed while expanding missing receipt fact
`recon/knowledge/receipt-facts/83/83158c283ef2300552b15a597bd38038a6d4cb46fad374a12fe549dafd553e60.json`.
The assigned region and direct fresh build evidence are used; no fact repaired
or verification bypassed.

| step | Client strict RVAs (rows) | Server strict RVAs (rows) | distinct gains / losses vs baseline (C; S) | result |
|---|---:|---:|---|---|
| 00 baseline | 2089 (2239) | 1485 (1650) | ? | full build; accepted state reproduced |
| 01 initial memory include | ? | ? | incomplete | 3 missing-header compile failures |
| 01a shared existing memory | 2081 (2228) | 1480 (1645) | +1/-9; +0/-5 | full build; zero conflicts |
| 02 obsolete prototypes removed | 2081 (2228) | 1480 (1645) | +1/-9; +0/-5 | closest complete candidate |
| 03 complete memory interface | 2069 (2215) | 1474 (1638) | +2/-22; +2/-13 | full build; zero conflicts |
| 04 shared platform chain | 2070 (2213) | 1470 (1634) | +11/-30; +2/-17 | Pop closes in Client, Server stays strict |
| 05 J API visibility/order | 2067 (2210) | 1461 (1626) | +8/-30; +1/-25 | full build; zero conflicts |
| 06 common CRT group | 2066 (2209) | 1463 (1628) | +9/-32; +2/-24 | full build; zero conflicts |
| 07 StdLith (worktree) | ? | ? | incomplete | 3 include-path compile failures |
| 07a StdLith (private corrected paths) | 2066 (2212) | 1458 (1620) | +13/-36; +4/-31 | private diagnostic only |
| 08 restore closest candidate | 2081 (2228) | 1480 (1645) | +1/-9; +0/-5 | exact source hashes and complete status reproduce 02 |

Baseline bytes: Client 333034, Server 176554. All 187 TU/image preprocessor
runs pass (111 Client, 76 Server). Baseline contains 155/50 UNPROVEN rows,
68/88 NOT_LINKED, 6/3 NOT_LINKED_UNCONFIRMED, 20/40 IGNORED (Client/Server).
Protected rows, RVAs, extents, vtables and bindings remain verifier inputs.

## Current include map

The complete ordered per-TU/per-image map is `candidates/hc-base/graph-00.json`.
VC5 `/E` uses `hdrgraph.tu_command`, matching build_engine flags, per-TU
defines, source working directories and include order. These are first-seen
header closures, not a claim that every later include edge is visible.

| header | Client TUs /111 | Server TUs /76 |
|---|---:|---:|
| engine_jupiter/bdefs.h | 90 | 60 |
| basedefs_de.h | 92 | 61 |
| basetypes_de.h / de_codes.h | 94 / 94 | 61 / 61 |
| de_memory.h | 17 | 12 |
| dsys_interface.h | 10 | 1 |
| struct_bank.h | 56 | 34 |
| stdlith.h | 0 | 0 |

Current bdefs: `<windows.h>`, `<stdlib.h>`, define DIRECTENGINE_COMPILE,
released `basedefs_de.h` (COMPILE_WITH_C; released types/vector/matrix/link/
stream/code headers), six OURS integer aliases, two dsi prototypes, debug
globals, error macros, g_EmptyString. There is no dsys redirector. The separate
renderer bdefs is an OURS minimal windows/basetypes stand-in; it is not the
engine variant. StdLith/RezMgr and other manifest include overrides do not
necessarily see either bdefs. Do not infer header reach from filenames alone.

Memory includes are currently TU-local, including effects.cpp and
MoveObject.cpp (recent matching gains); allocator stand-ins exist in dtxmgr,
lasm, model_construct, palette_mgr, load_pcx, objectmgr and sprite. Several
manager/StdLith headers also declare allocators and must be inventoried before
removing declarations. No manager reconstruction is in scope.

## Evidence ledger

Tags follow header_reconstruction_branch.md: B Blood II binaries, D Shogo
debug, L Linux symbols, M Mac call lists, J genuine Jupiter, A community AVP2
reconstruction (reference only). CONFIRMED requires B or sibling plus a B
observation; STRONG independent ancestry corroboration consistent with B;
HYPOTHESIS includes uncertain placement/conditions even for known signatures.

| construct | evidence | confidence / remaining uncertainty |
|---|---|---|
| bdefs includes de_memory after public base types | J runtime/shared/src/bdefs.h and Tools/shared/engine/bdefs.h | HYPOTHESIS for LT1 include placement; both preserved descendants agree |
| bdefs -> dsys -> Win dsys_interface | J runtime bdefs + kernel/src/dsys.h; Tools bdefs under DIRECTENGINE_COMPILE | HYPOTHESIS for LT1; original full inclusion not established by matching |
| dsys platform redirector uses `_WIN32` | J dsys.h | HYPOTHESIS for LT1; Linux/Xbox branches are later-generation, not candidates |
| DSYS_INCLUDED marker and platform includes windows/tchar/mmsystem/setjmp | J Tools dsys_interface.h | HYPOTHESIS; existing reduced header omits tchar/mmsystem |
| ClientGlob layout and g_ClientGlob | J older Tools snapshot; B strict dsys functions and offsets documented in existing header | CONFIRMED for B-used offsets; unused fields and original declaration location HYPOTHESIS |
| ClientGlob under DE_CLIENT_COMPILE | J Tools; B Client-specific globals / functions | STRONG condition; does not establish that all client APIs were conditionally declared |
| current dsi function signatures | B strict definitions/callers; J Tools; L server signatures | CONFIRMED for linked definitions; original order and API-level guards HYPOTHESIS |
| dalloc(unsigned long), dfree(void*) | released StdLith struct_bank.h + L + B strict implementations | CONFIRMED |
| dalloc_z(unsigned long) | J, L, B strict implementation | CONFIRMED |
| dm_Init, dm_Term, dm_HeapCompact | J/A, L, B strict implementations (HeapCompact Client) | CONFIRMED |
| dm_AddCleanupHandler(void(*)(void*),void*) | J Tools, L `dm_AddCleanupHandler__FPFPv_vPv`, B Client strict implementation | CONFIRMED; current typedef name MemoryFailureFn is OURS; J/L name cleanup_handler |
| dm_RemoveCleanupHandler(void(*)(void*)) | J Tools + L `dm_RemoveCleanupHandler__FPFPv_v` | STRONG signature; B2 unlinked declaration/order uncertain |
| dm_GetBytesAllocated / dm_GetNumAllocations | J Tools + L + B source-owned entries | CONFIRMED interface; absent from reduced de_memory.h |
| special placement operator new(size_t,void*,char) | J Tools only | HYPOTHESIS; do not add without period/B2 support |
| standard CRT includes stdio/stdlib/string/math/stdarg/ctype in bdefs | J runtime + Tools | HYPOTHESIS for LT1; candidate as a genuine group, no selection for counter cost |

J files are read-only under the oracle root's
`assets/external/gh_jupiter/Jupiter/{Engine/runtime,Tools/shared/engine}`.
L is `build/candidates/shogo_linux/symbols/server.dll.nm.txt` there.
Multiple Jupiter snapshots are ancestry copies, not independent evidence.
AVP2-Reconstructed's reduced bdefs is itself a reconstruction, not genuine text.

## Experiments (recorded before execution)

01: Restore the existing complete memory header once from bdefs, after base
types and before error helpers (J order), leaving local declarations intact
to isolate the shared include effect. Prediction: TUs already including the
header gain no net declarations but may change declaration order; missing-header
TUs gain its genuine declarations. Client/Server deltas need not be identical
where existing includes differ. Falsifier for a strict-safe patch: any prior
strict row loses strictness. No counter padding or TU guards will compensate.

## Handoff

Promotion gate deliberately not run (lane prohibition). The normal protection
comparison reports 17 strict-row failures and one formerly verified vtable, so
there is no promotable winner. All eight final images were built; the six
other images preserve all strict class/RVA/size and NOT_LINKED/IGNORED rows,
verified vtables and conflict sets. No strict claims are accepted here.

`candidates/hc-base/chain.patch` contains the closest source patch, this ledger
and the four lane diagnostic scripts. The more complete but regressive
platform-chain hypothesis is separately preserved as `chain-dsys-04.patch`
and in `04-dsys/source/`. Neither patch is an accepted/gated result.
The coordinator must update provenance for the de_memory.h path move when
reviewing integration; this worker did not edit provenance or manifests.

### 01a result

The first shared include failed in geomroutines_includes (both images) and
interface_helpers (Client): their manifest include lists omit DE/win. The
unchanged de_memory interface was moved to engine_jupiter, already on each
base-header consumer's include path. LT1's original directory is unrecovered.
Full retry succeeds with zero conflicts. Impact: `01-impact.{txt,json}`.
The 9 Client losses include 3 collision rows, WriteEndUpdateInfo,
sm_UpdateClientInWorld, CSoundBuffer::Reload, OnPacketGroupPacket,
sm_AddOrQueueClientMessage and LMessageImpl::WriteWord. Three further strict
COMDAT row losses remain strict at the same RVA through other objects. Server
loses CheckUnguaranteedInternal, CalculateCollisionResponse,
ReallyClassifyPointsGeneric, and both si_AnyPointsOn* functions.

`$S` paired shifts: Huffman/collision +16, many TUs with prior allocator
prototypes +14; prior memory consumers de_mainworld/de_memory/impl_common/
effects stay +0 at sampled statics. MoveObject has two +0 and one +14
(the earlier header now declares its allocator before a static in an inline
header body). The counter effect is not one uniform project-wide number.
No filler or declaration subset is proposed to compensate.

02 hypothesis: once the shared interface is restored, TU-local allocator
prototypes become obsolete. Remove matching declarations (never definitions)
from bdefs consumers, leaving genuine released StdLith headers intact.
Prediction: identical function signatures and call bindings; only declaration
numbering can change. Falsifier: compilation failure/signature change, any new
binding conflict, or further strict loss. Exact removed text is retained in
`02-removed-prototypes.json`; originals in `02-source-before/`.

### 02 result / 03 hypothesis

Initial cleanup failed in sprite.cpp because bdefs appeared after three
functions that already call dfree. Moving its one bdefs include to the top
(with the other header) repairs the source-order defect. Also removed
ClientShell and objectmgr stand-ins after checking their indirect bdefs reach.
LASM has no bdefs at all; its stand-ins remain outside this specific cleanup.
The successful retry has exactly the 01a strict gains/losses and zero conflicts.

03: complete the memory interface from J Tools + L + B: malloc.h, authentic
cleanup_handler typedef spelling, both statistics getters and cleanup-handler
removal. Do not add the J-only special placement-new declaration. Keep the
existing dsi_OnMemoryFailure declaration until the dsys chain is restored.
Prediction: all signatures and strict memory implementations remain identical;
added genuine context shifts unrelated TUs consistently with include overlap.
Falsifier for strict safety: any baseline strict loss; no selected subset or
filler will be retained to target a numeric window.

### 03 result / 04 hypothesis

`03-impact.{txt,json}` lists every changed row. New strict rows vs baseline:
Client ci_FitPolyGrid and gr_SetupTransformation; Server FitIntoPushawayPlanes
and ic_GetFileList. Net counts regress. All strict memory functions, including
Client statistics getters at 0x1c5f0/0x1c600 and registration at 0x1c610, remain
strict; Server statistics getters and registration remain NOT_LINKED.

Important overlap discriminator: complete memory adds +61 at collision/geometry
statics but only +20 at Huffman, vs baseline (+16 for both in 01). malloc.h
was already reached through Huffman's released Memory.h, so authentic includes
have different costs by TU, even without TU-specific conditional declarations.

Fresh c2trace captures/predict JSONs are in the lane's trace/ and
constraint-pop-{client,server}-{00,03}.json. Baseline Pop nodes/index/minimum
FE IDs = 30767/30769/30770, next-ID 30904, both images. Step03 IDs all +20,
next-ID 30924. Client's native profile requires b-first; Server requires
a-first. A uniform memory-only change cannot satisfy these opposite profiles
for this unchanged expression shape. Predict samples 0..256; no filler source
is generated or accepted.

04: restore the J-derived platform redirector bdefs -> dsys.h ->
dsys_interface.h and its full standard platform includes (windows, tchar,
mmsystem, setjmp). Preserve the existing API guards initially to isolate
the inclusion structure. Add released basedefs_de.h after ClientGlob as the
LT1 equivalent of J's ltbasedefs.h dependency; this also makes the circular
bdefs/dsys entry order valid. Remove the system-memory-failure prototype from
de_memory because it belongs to dsys_interface. Prediction: a real per-image
ClientGlob/API declaration differential reaches all base consumers, unlike
memory alone. Falsifiers: missing types/cycles, altered platform ABI, and any
baseline strict loss for a strict-safe winner. Include/directive placement is
HYPOTHESIS; no fabricated APIs or pragmas introduced.

### 04 result / 05 hypothesis

The restored platform chain closes Client PopSmallest for the first time while
Server PopSmallest stays strict. Client Huffman::Save loses strictness, so
this is not a no-loss TU fix. It also closes Client ic_EncodeCompressRotation,
EulerRotateX/Y/Z, ic_GetPerpendicularVector and quat_ConvertFromMatrix among
other rows (full list and losses in 04-impact.json). This is a genuine shared
source change explaining multiple unrelated small operand mismatches.
It does not establish that the current API-level DE_CLIENT guards are original.

05: follow the genuine older J Tools dsys declaration order and expose the
client API prototypes to both build modes, while retaining ClientGlob's
DE_CLIENT_COMPILE guard. J guards only the global aggregate, not those
prototypes. L also exposes dsi_GetInstanceHandle and dsi_GetResourceModule
in Server, contrary to our reduced header's client-only prototype block.
Add dsi_GetResourceModule (J + L; no new implementation), omit later
GetDefaultWorld/GetVersionInfo. Prediction: APIs acquire shared declaration
context, but the ClientGlob differential persists. Falsifiers: changed
signatures/ABI or compilation failures; strict safety still requires no loss.

### 04 predictor result / 05 result / 06 hypothesis

04 Pop capture, independently replayed from its saved genuine headers:
Client IDs 31325/31327/31328 (+558), seed31462; Server
31279/31281/31282 (+512), seed31416. Predictor event1183 Client = +1,
event943 Server = -1, both desired native choices. The real 46-ID differential
is sufficient to close this conflicting operand pair, without code forks.
Huffman::Save remains a protected loss; no source winner is claimed.

05's broader API visibility/order regresses further in both images. This
falsifies it as a strict-safe global restoration, not as a possible original
header layout. Exact row and byte impact is preserved in 05-impact.json.

06: complete J's common CRT include group (stdio, stdlib, string, math,
stdarg, ctype) after the memory interface. No arbitrary subset selected for
counter cost. Prediction: overlap keeps many manager TUs unchanged while
minimal TUs acquire real missing CRT declarations. Falsifier: any signature/
compile failure, any new binding conflict; strict safety requires zero losses.

### 06 result / 07 hypothesis

The complete common CRT group does not recover the strict losses; its exact
impact is in 06-impact.json. The next genuine missing dependency is StdLith,
included by both J bdefs variants and available as released Blood II text.

07: include the complete released StdLith.h before de_memory, following J.
Do not choose individual library declarations for counter windows, alter
DynArray revisions, or invent a substitute. Prediction: substantial genuine
shared declaration context and possibly an earlier malloc.h overlap.
Falsifiers: compile/type conflicts, missing include paths in per-TU manifest
overrides, strict losses. The three historical DynArray variants remain
unchanged and are selected by the existing include paths.

### 07 include-path discriminator

The complete StdLith include fails in the worktree's existing manifests:
geomroutines_includes cannot find stdlith.h, and interface_helpers finds
StdLith.h but not DynArray.h. These are the same two special include-path
contexts that exposed the original de_memory location problem. No misleading
strict counts are assigned to the incomplete build.

07a is a **private diagnostic root only**, `candidates/hc-base/07-root`. It
copies engine/libs and appends the genuine released misc/game and misc/common
include directories to TU overrides that lacked them. Exact additions are
07-private-include-paths.json. This is build-configuration evidence, not an
authorized worktree-manifest patch or accepted proof. The worktree manifests
remain unchanged. A successful private build will separate absent include
paths from source/type conflicts. All three DynArray source files remain
untouched. No selected library declarations, forwarder shims, or TU guards
replace StdLith.

D/M/L refinement: Shogo debug paths confirm nexus.h, not bdefs.h/de_memory.h.
The released basetypes_de.h defines C-style Nexus_t (CheapDLink), whereas
Jupiter and Linux use a Nexus class/singly linked form. Current LT1 leech
helpers are duplicated in ClientShell/setupobject and leech_lt1.h; blindly
adding Jupiter nexus.h would conflict with confirmed released LT1 types.
That header is not a valid transplant into the base chain. A future LT1 nexus
header recovery must use those C-style types and B2 helper bodies. No bank
layout or manager header is changed in this lane.

## Per-declaration ledger (base-owned Monolith declarations)

Platform/CRT/AppHeaders declarations retain their original source provenance;
they are mapped in the preprocessor graphs, not reclassified as reconstructed
engine declarations. The table below lists each dsys API declaration currently
in the reduced header. B anchors prove the compiled call/return/access shape;
original header placement, formal names and unobservable const qualifiers
remain HYPOTHESIS. J = older Tools interface; M = Mac names/call lists;
L = matching Linux server symbol where present. API guard placement remains
HYPOTHESIS; step05 measured the J alternative.

| current declaration | B strict anchors (C / S) | evidence / confidence |
|---|---|---|
| `int dsi_Init();` | 0x215b0 / 0xa981 | B/J/L; CONFIRMED used ABI, placement HYPOTHESIS |
| `void dsi_Term();` | 0x21620 / 0xa9e4 | B/J/L; CONFIRMED used ABI, placement HYPOTHESIS |
| `void dsi_OnReturnError(int err);` | 0x21490 / 0x25cdb | B/J/L; CONFIRMED used ABI, placement HYPOTHESIS |
| `DRESULT dsi_SetupMessage(char *pMsg, int maxMsgLen, DRESULT dResult, va_list marker);` | 0x214a0 / 0xa8a7 | B/J/L; CONFIRMED used ABI, placement HYPOTHESIS |
| `DRESULT dsi_LoadServerObjects(CClassMgr *pInfo);` | 0x21790 / 0xaaff | B/J/L; CONFIRMED used ABI, placement HYPOTHESIS |
| `void dsi_OnMemoryFailure();` | 0x222d0 / 0xae1e | B/J/L; CONFIRMED used ABI, placement HYPOTHESIS |
| `void    dsi_PrintToConsole(char *pMsg, ...);` | 0x22460 / 0xadd4 | B/J/L; CONFIRMED used ABI, placement HYPOTHESIS |
| `void*   dsi_GetMainWindow();` | 0x224b0 / not linked | B/J/L; CONFIRMED used ABI, placement HYPOTHESIS |
| `RMode* dsi_GetRenderModes();` | 0x21b60 / not linked | B/J/M; CONFIRMED used ABI, placement HYPOTHESIS |
| `void dsi_RelinquishRenderModes(RMode *pMode);` | 0x21c90 / not linked | B/J/M; CONFIRMED used ABI, placement HYPOTHESIS |
| `DRESULT dsi_GetRenderMode(RMode *pMode);` | 0x21cb0 / not linked | B/J/M; CONFIRMED used ABI, placement HYPOTHESIS |
| `DRESULT dsi_SetRenderMode(RMode *pMode);` | 0x21cd0 / not linked | B/J/M; CONFIRMED used ABI, placement HYPOTHESIS |
| `DRESULT dsi_ShutdownRender(DDWORD flags);` | 0x21e40 / not linked | B/J/M; CONFIRMED used ABI, placement HYPOTHESIS |
| `DRESULT dsi_InitClientShellDE(CClientMgr *pClientMgr);` | 0x21fb0 / not linked | B/J/M; CONFIRMED used ABI, placement HYPOTHESIS |
| `void    dsi_ClientSleep(DDWORD ms);` | 0x222e0 / not linked | B/J/M; CONFIRMED used ABI, placement HYPOTHESIS |
| `BOOL    dsi_IsInputEnabled();` | 0x222f0 / not linked | B/J/M; CONFIRMED used ABI, placement HYPOTHESIS |
| `WORD    dsi_NumKeyDowns();` | 0x22300 / not linked | B/J/M; CONFIRMED used ABI, placement HYPOTHESIS |
| `WORD    dsi_NumKeyUps();` | 0x22310 / not linked | B/J/M; CONFIRMED used ABI, placement HYPOTHESIS |
| `DDWORD  dsi_GetKeyDown(DDWORD i);` | 0x22320 / not linked | B/J/M; CONFIRMED used ABI, placement HYPOTHESIS |
| `DDWORD  dsi_GetKeyDownRep(DDWORD i);` | 0x22330 / not linked | B/J/M; CONFIRMED used ABI, placement HYPOTHESIS |
| `DDWORD  dsi_GetKeyUp(DDWORD i);` | 0x22340 / not linked | B/J/M; CONFIRMED used ABI, placement HYPOTHESIS |
| `void dsi_ClearKeyDowns();` | 0x22350 / not linked | B/J/M; CONFIRMED used ABI, placement HYPOTHESIS |
| `void dsi_ClearKeyUps();` | 0x22360 / not linked | B/J/M; CONFIRMED used ABI, placement HYPOTHESIS |
| `void dsi_ClearKeyMessages();` | 0x22370 / not linked | B/J/M; CONFIRMED used ABI, placement HYPOTHESIS |
| `BOOL    dsi_IsConsoleUp();` | 0x223e0 / not linked | B/J/M; CONFIRMED used ABI, placement HYPOTHESIS |
| `void    dsi_SetConsoleUp(BOOL bUp);` | 0x223f0 / not linked | B/J/M; CONFIRMED used ABI, placement HYPOTHESIS |
| `BOOL    dsi_IsClientActive();` | 0x22400 / not linked | B/J/M; CONFIRMED used ABI, placement HYPOTHESIS |
| `void    dsi_OnClientShutdown(char *pMsg);` | 0x22410 / not linked | B/J/M; CONFIRMED used ABI, placement HYPOTHESIS |
| `void*   dsi_GetInstanceHandle();` | 0x224a0 / not linked | B/J/L; CONFIRMED used ABI, placement HYPOTHESIS |
| `DRESULT dsi_DoErrorMessage(char *pMessage);` | 0x224c0 / not linked | B/J/M; CONFIRMED used ABI, placement HYPOTHESIS |
| `void    dsi_MessageBox(const char *pMessage, const char *pTitle);` | 0x22500 / not linked | B/J/M; CONFIRMED used ABI, placement HYPOTHESIS |

Additional step05 declaration `void* dsi_GetResourceModule();`: J/L, STRONG;
no B implementation or signature proof claimed. Later-generation
GetDefaultWorld/GetVersionInfo were deliberately omitted.

| other declaration | evidence | confidence |
|---|---|---|
| `typedef unsigned char uint8` | J name; B 8-bit use | HYPOTHESIS LT1 spelling |
| `typedef unsigned short uint16` | J name; B 16-bit use | HYPOTHESIS LT1 spelling |
| `typedef unsigned long uint32` | J name; B 32-bit use | HYPOTHESIS LT1 spelling |
| `typedef char int8` | J name | HYPOTHESIS LT1 spelling |
| `typedef short int16` | J name | HYPOTHESIS LT1 spelling |
| `typedef long int32` | J name | HYPOTHESIS LT1 spelling |
| `extern int g_DebugLevel` | J/B error macros and signed comparisons | CONFIRMED 32-bit access; exact typedef spelling HYPOTHESIS |
| `extern char *g_ReturnErrString` | J/B strict error reporting | CONFIRMED referenced pointer data; qualification HYPOTHESIS |
| `extern char g_EmptyString[]` | J/B literal-address bindings | CONFIRMED referenced zero byte; original declaration text HYPOTHESIS |
| `class CClientMgr` / `class CClassMgr` forward declarations | J/L/M/B compiled signatures | CONFIRMED type identities; original locations HYPOTHESIS |
| `typedef void (*MemoryFailureFn)(void*)` | B callback + J/L function signatures | CONFIRMED callback ABI, MemoryFailureFn name OURS/HYPOTHESIS |
| `dm_Init()` | B C0x1c540/S0x7e0c, J/L/M | CONFIRMED |
| `dm_Term()` | B C0x1c5a0/S0x7e55, J/L/M | CONFIRMED |
| `dm_HeapCompact()` | B C0x1c520 (S NOT_LINKED), L/M | CONFIRMED |
| `dm_AddCleanupHandler(MemoryFailureFn,void*)` | B C0x1c610 (S NOT_LINKED), J/L/M | CONFIRMED ABI; typedef/formal names HYPOTHESIS |
| `dalloc(unsigned long)` | B C0x1c640/S0x7e93, released StdLith/J/L/M | CONFIRMED |
| `dalloc_z(unsigned long)` | B C0x1c6c0/S0x7eee, J/L/M | CONFIRMED |
| `dfree(void*)` | B C0x1c6f0/S0x7f12, released StdLith/J/L/M | CONFIRMED |
| `dm_GetBytesAllocated()` (step03) | B C0x1c5f0, S NOT_LINKED, J/L/M | CONFIRMED API; shared-header placement HYPOTHESIS |
| `dm_GetNumAllocations()` (step03) | B C0x1c600, S NOT_LINKED, J/L/M | CONFIRMED API; shared-header placement HYPOTHESIS |
| `dm_RemoveCleanupHandler(cleanup_handler)` (step03) | J/L only | STRONG interface, B linkage unknown |
| `cleanup_handler` typedef spelling (step03) | J only; L does not preserve typedef names | HYPOTHESIS LT1 spelling |

`ClientGlob` member ledger (J text/order, B strict dsys bodies). Existing B-used
field sizes/offsets are CONFIRMED; original declaration spelling remains uncertain.

| member | evidence | confidence |
|---|---|---|
| `m_bProcessWindowMessages` | B/J | CONFIRMED accessed layout |
| `m_MemoryJmp` | B/J | CONFIRMED accessed layout |
| `m_hMainWnd` | B/J | CONFIRMED accessed layout |
| `m_hInstance` | B/J | CONFIRMED accessed layout |
| `m_WndClassName` | J; offsets between verified neighbours | HYPOTHESIS unused field |
| `m_WndCaption` | B/J | CONFIRMED accessed layout |
| `m_pClientMgr` | J; offsets between verified neighbours | HYPOTHESIS unused field |
| `m_bInitializingRenderer` | J; offsets between verified neighbours | HYPOTHESIS unused field |
| `m_bBreakOnError` | B/J | CONFIRMED accessed layout |
| `m_bClientActive` | B/J | CONFIRMED accessed layout |
| `m_bLostFocus` | J; offsets between verified neighbours | HYPOTHESIS unused field |
| `m_bAppClosing` | J; offsets between verified neighbours | HYPOTHESIS unused field |
| `m_bDialogUp` | J; offsets between verified neighbours | HYPOTHESIS unused field |
| `m_bRendererShutdown` | B/J | CONFIRMED accessed layout |
| `m_bHost` | J; offsets between verified neighbours | HYPOTHESIS unused field |
| `m_pGameResources` | J; offsets between verified neighbours | HYPOTHESIS unused field |
| `m_pWorldName` | J; offsets between verified neighbours | HYPOTHESIS unused field |
| `m_CachePath` | J; offsets between verified neighbours | HYPOTHESIS unused field |
| `m_KeyDowns` | B/J | CONFIRMED accessed layout |
| `m_KeyUps` | B/J | CONFIRMED accessed layout |
| `m_KeyDownReps` | B/J | CONFIRMED accessed layout |
| `m_nKeyDowns` | B/J | CONFIRMED accessed layout |
| `m_nKeyUps` | B/J | CONFIRMED accessed layout |
| `m_bIsConsoleUp` | B/J | CONFIRMED accessed layout |
| `m_bInputEnabled` | B/J | CONFIRMED accessed layout |
| `m_ExitMessage` | B/J | CONFIRMED accessed layout |

`ClientGlob` typedef + `extern ClientGlob g_ClientGlob`: J/B (Client global
VA 0x48eda0), CONFIRMED used aggregate layout and object identity; STRONG
DE_CLIENT_COMPILE condition. Header location remains HYPOTHESIS.

## Final diagnosis, exact losses, and resume points

The closest patch includes de_memory.h once from bdefs, moves the unchanged
interface from DE/win into the common include directory so every base consumer
can resolve it, removes 20 obsolete allocator prototypes from nine TUs, and
moves sprite's previously late bdefs include before its first allocator use.
J runtime/client/src/sprite.cpp independently places bdefs first. Original LT1
file placement remains uncertain. The pre-existing integer-alias comment's
"codegen-neutral" claim must not be read as declaration-counter neutrality.

Final `/E` graph: `final-include-graph.json`, all 187 contexts pass. Memory
reaches 91 Client and 60 Server TUs: 90/60 see bdefs, plus Client
client_filemgr.cpp sees the memory header directly through its private header
closure. That extra TU has only a header-path identity change in the closest
patch; its interface text and strict output remain unchanged. Exact commands,
active include edges, first-seen file order and 78 interface declaration
locations are preserved. `affected-tus.txt` separates semantic base consumers
from this path-only consumer. Remaining allocator stand-ins are LASM's three
prototypes; LASM does not include bdefs. No released StdLith prototype was
removed and no manager/header-context guards were added.

Every remaining strict-row loss is listed with the exact decorated identity,
native RVA, old/new extent, new status, first unmasked difference and byte
count in `02-losses.md` / `02-losses.json`. They are also appended below.
All 17 retain their emitted extent. Client gains ci_FitPolyGrid at 0xa8e0
(368 bytes); there are no Server gains in the closest candidate. The three
Client duplicate-row losses (CPacket::WriteType<byte>, two CMoArray::Insert
copies) still have a strict copy at the same RVA, but remain protected losses;
none is waived. CSoundBuffer vtable at Client 0x800b0 loses verification of
Reload. NOT_LINKED/IGNORED remain unchanged and both engine conflict sets stay
empty. The immediate cause is changed shared declaration/order context. The
original missing/overcomplete declarations or body forms needed to recover
each row remain unresolved; calling them all "compensated matches" would
exceed the evidence.

### Predictor discriminator: preserve recipes, not event numbers

Fresh baseline Fit profiles use Server event5769 and Client event6148:
`T=F(30738)^F(30742)^F(30747)`, constants4/8; native Server needs
`(T^4)<(T^8)`, Client needs the opposite. In checkpoint04 the IDs are
31291/31295/31300 Server (+553) and 31337/31341/31346 Client (+599).
The comparable 8-versus-4 pair has moved to Server5744 / Client6139.
Predicting those fresh pairs correctly describes Server Fit becoming strict
while Client Fit loses. Original numeric-event predictions retained in
constraint-fit-*-04.json compare different 111-bearing recipes and are
**not valid native profiles**; corrected pair predictions are *-04-pair.json.
This is recorded rather than silently discarding the failed event assumption.

Client Clip baseline event5155 uses g_WholeSphere ID30510 with constants
0x392/0x39e. At checkpoint04 the ID is31109 (+599), but the left constant is
now0x3f5, so the frozen baseline recipe is not a whole-function predictor for
that large header change. Its changed recipe and still-nonstrict output are
retained. No forced compiler output or count probe enters any candidate.

Re-entry: checkpoint04 is the shared per-image discriminator, not a winner.
Its genuine platform context closes Client Pop (1 ->0 bytes, RVA0x27bf0,
272-byte extent) with Server Pop strict at0xe7f9/78. Huffman::Save loses;
several impl_common rotation/vector rows gain. Their exact full-object statuses,
first differences, commands and source identities are saved. Recover original
LT1 declaration/file boundaries or the corresponding TU/inline forms from
period evidence before revisiting a falsified family. The current manager
headers still contain existing context guards/partial views; this lane does
not reconstruct them again or compensate them with new per-TU declarations.

### All-eight final checks

All builds use explicit --root and do not publish accepted rows. The first
SoftSnd build exposed build_drivers' library-include handling using a direct
root join instead of suites.include_path. Local build/ received 47 byte-identical
historical dependency files from the read-only oracle root; hashes and exact
paths are in driver-header-materialization.json. Retry succeeds. No toolchain,
build script, manifest, oracle or external checkout was changed.

| image | accepted strict rows -> final | distinct strict RVAs -> final | final strict bytes |
|---|---:|---:|---:|
| Client.exe | 2239 ->2228 | 2089 ->2081 | 327866 |
| Server.dll | 1650 ->1645 | 1485 ->1480 | 175033 |
| d3d.ren | 350 ->350 | 281 ->281 | 169712 |
| soft.ren | 154 ->154 | 148 ->148 | 29504 |
| d3d.ren@sdk24.2a | 247 ->247 | 229 ->229 | 74192 |
| soft.ren@sdk24.2a | 139 ->139 | 135 ->135 | 25952 |
| softsnd.dll | 182 ->182 | 176 ->176 | 21254 |
| ima.dll | 90 ->90 | 80 ->80 | 6895 |

Fresh baseline control builds of the other six images confirm: driver full
statuses identical; renderer full statuses identical under the existing
ledgercheck.canonical_status generated-name normalization. Eight raw renderer
rows differ only in their already-manifested generated function names/check
references (renderer-repeat-differences.json); no code/status/RVA/size or
binding change is normalized away. Existing software-renderer conflict sets
(4 retail, 2 SDK entries) remain byte-for-byte equal as JSON data. All formerly
verified vtables and NOT_LINKED/IGNORED rows there are retained. These checks
are measurements, not the prohibited three-clean-build promotion gate.

### Exact remaining losses in the closest candidate (02)

OURS: all rows below are regressions, including duplicate rows whose RVA stays strict elsewhere.

| image / object / exact symbol | native RVA | extent old -> new | new status | first unmasked difference / bytes |
|---|---|---:|---|---|
| Server.dll / collision.obj / `?ReallyClassifyPointsGeneric@@YAHPAUClassifyPoints@@@Z` | 0x1d5c | 129 -> 129 | UNPROVEN | 0x1d / 17 |
| Server.dll / collision.obj / `?CalculateCollisionResponse@@YAHPAVDObject@@PAV?$_CVector@M@@111@Z` | 0x3b55 | 196 -> 196 | UNPROVEN | 0x1b / 2 |
| Server.dll / NetMgr.obj / `?CheckUnguaranteedInternal@CNetMgr@@QAEHPAVCBaseConn@@PAVCPacket@@@Z` | 0x1995a | 1050 -> 1050 | UNPROVEN | 0xd0 / 20 |
| Server.dll / serverde_impl.obj / `?si_AnyPointsOnFrontside@@YAHPAV?$_CVector@M@@HPAUDPlane_t@@@Z` | 0x23756 | 73 -> 73 | UNPROVEN | 0x16 / 6 |
| Server.dll / serverde_impl.obj / `?si_AnyPointsOnBackside@@YAHPAV?$_CVector@M@@HPAUDPlane_t@@@Z` | 0x2379f | 73 -> 73 | UNPROVEN | 0x16 / 6 |
| Client.exe / SoundBuffer.obj / `?Reload@CSoundBuffer@@UAEKXZ` | 0x5dcb0 | 624 -> 624 | UNPROVEN | 0x166 / 6 |
| Client.exe / collision.obj / `?ReallyClassifyPointsGeneric@@YAHPAUClassifyPoints@@@Z` | 0x12440 | 176 -> 176 | UNPROVEN | 0x22 / 16 |
| Client.exe / collision.obj / `?DoObjectCollisionResponse@@YAXPAVCollisionInfo@@PAUCollideInfo@@PAVDObject@@2PAUNode_t@@@Z` | 0x14af0 | 448 -> 448 | UNPROVEN | 0x6f / 6 |
| Client.exe / collision.obj / `?DoInterObjectCollisionResponse@@YAXPAVSMoveAbstract@@PAVDObject@@1PAV?$_CVector@M@@M@Z` | 0x14cb0 | 640 -> 640 | UNPROVEN | 0x23 / 462 |
| Client.exe / lmessage.obj / `?WriteWord@LMessageImpl@@UAEKG@Z` | 0x344d0 | 352 -> 352 | UNPROVEN | 0x6e / 1 |
| Client.exe / lmessage.obj / `?WriteType@CPacket@@QAEXE@Z` | 0x1820 | 336 -> 336 | UNPROVEN | 0x65 / 3 |
| Client.exe / C_Util.obj / `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0x102c0 | 192 -> 192 | UNPROVEN | 0x40 / 3 |
| Client.exe / s_client.obj / `?WriteEndUpdateInfo@@YAXPAVCServerMgr@@PAUClient_t@@PAVCPacket@@@Z` | 0x47d60 | 512 -> 512 | UNPROVEN | 0x128 / 1 |
| Client.exe / s_client.obj / `?sm_UpdateClientInWorld@@YAXPAVCServerMgr@@PAUClient_t@@@Z` | 0x48400 | 1840 -> 1840 | UNPROVEN | 0x4da / 9 |
| Client.exe / S_Net.obj / `?sm_AddOrQueueClientMessage@@YAKPAVCServerMgr@@PAUClient_t@@EPAVCPacket@@K@Z` | 0x4aa10 | 464 -> 464 | UNPROVEN | 0x15 / 325 |
| Client.exe / S_Net.obj / `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0x102c0 | 192 -> 192 | UNPROVEN | 0x40 / 3 |
| Client.exe / shellnet.obj / `?OnPacketGroupPacket@@YAKPAVCClientShell@@PAVCPacket@@@Z` | 0x59440 | 480 -> 480 | UNPROVEN | 0x39 / 12 |

All source bodies and historical flags are unchanged except the recorded source include/prototype cleanup. The immediate discriminator is the newly shared declaration context (+16 in collision; +14 at many allocator-consuming statics). Exact root source recovery remains unresolved; header restoration alone has not proved whether each remaining cause is another omitted include, an overcomplete interface, or a body/inline form. No loss is excused as codegen-equivalent.

The CSoundBuffer vtable at Client 0x800b0 loses full verification because Reload is no longer strict. No NOT_LINKED/IGNORED changes or binding conflicts occur.

### Other non-strict changes in the closest patch

Twenty baseline non-strict rows change diagnostic metrics or status. Complete
before/after status, extent, first-difference and byte counts are preserved in
02-nonstrict-delta.json. This includes Client ClipBoxIntoTree2 worsening
2 ->437 masked differing bytes (first +0x1f7 ->+0x19f) and Server
DoInterObjectCollisionResponse worsening 2 ->17 (+0xae ->+0x61), while
ci_FitPolyGrid improves 237 ->0 and becomes strict. These regressions are not
hidden by the strict-count summary and are not accepted approximations.

### TU diagnoses for accepted-row changes

| object | Client strict rows before -> after | Server strict rows before -> after |
|---|---:|---:|
| C_Util.obj | 33 ->32 | not compiled |
| NetMgr.obj | 65 ->65 | 82 ->81 |
| S_Net.obj | 21 ->19 | 33 ->33 |
| SoundBuffer.obj | 14 ->13 | not compiled |
| clientde_impl.obj | 210 ->211 | not compiled |
| collision.obj | 28 ->25 | 29 ->27 |
| lmessage.obj | 32 ->30 | 44 ->44 |
| s_client.obj | 38 ->36 | 57 ->57 |
| serverde_impl.obj | 202 ->202 | 219 ->217 |
| shellnet.obj | 43 ->42 | not compiled |
