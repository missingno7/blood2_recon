# Ordinary-source reconstruction workflow

Canonical source is ordinary C/C++ under `src/{engine,renderer,drivers,libraries}`. Manifests are in
`recon/manifests/`, ancestry is in `recon/provenance.json`, and older source paths resolve through
`recon/path_migrations.tsv`. Shipping binaries are read-only verification oracles; the historical
compiler/dependencies and every verification rule remain authoritative.

## Start and choose scope

```powershell
python scripts/agent/context.py next --capability synthesis
python scripts/agent/context.py --tu Huffman.cpp
python scripts/agent/context.py claim --tu Huffman.cpp --meta claim.json
python scripts/agent/context.py resume --tu Huffman.cpp
python scripts/agent/context.py --tu Huffman.cpp --more --diff --seed
```

Choose the largest coherent region for which source/compiler/oracle feedback is interpretable.
A region can be one TU or confirmed source TUs belonging to a residual cluster. There are no
quotas, prescribed hierarchy or fixed region sizes. A lead owns recovery/back-evolution for that
region; sub-agents use private copies to test bounded discriminators or collect evidence. A
function input remains useful for last-mile work. An unmapped atlas region is a research task,
not permission to invent its owning source file. A cluster must have confirmed source ownership
before search/promotion. Select `--suite engine|renderer|drivers`; shared TUs report all peer images.

The default packet contains accepted state, region opportunity, ancestry/provenance, modes,
residuals, a small frontier, tested families and blockers. Accepted bodies and cold journals are
omitted. `--more`, `--diff`, `--asm`, `--seed`, `--callers` progressively expand evidence. Types
come from source signatures/header references; unrecovered binary layouts remain uncertain.

Manifest RVAs identify native locations, not emitted source bodies. Anchored `NOT_EMITTED`
functions remain unresolved in HOT. Advisory ranking counts accepted source-owned extents or
positive-size emitted bodies from a current cached build; it never builds for ranking or uses
stale generated status. These guidance facts create no accepted proof. Immutable cluster
receipts retain and deduplicate confirmed source owners and members through normal TU validation.

Queries use the same CLI: `state FUNC`, `best FUNC`, `tried FUNC`, `residual FUNC`, `similar FUNC`,
`blockers`, `next`. `python -B scripts/agent/census.py` classifies every non-strict row of all eight images
(code differs / binding only / ambiguous copy / missing locator / no native copy) and ranks blockers by rows unlocked.
Its residual families (compiler_kb symptoms per code-differs row, same-object clusters, shared call deltas, rows strict in
the other engine image) show shared causes to investigate before per-function work. `recon/routing.json` maps capability classes to tools/models; workflow logic
contains no model names. Unknown residual classes and unmapped evidence stay explicit.

## Iterate and compare

```powershell
Copy-Item src/engine/networking/Huffman.cpp candidates/my-lane/huffman.cpp
python scripts/agent/search.py --tu Huffman.cpp candidates/my-lane/huffman.cpp --meta round.json
python scripts/agent/search.py --lane-dir candidates/my-lane --tu Huffman candidates/my-lane/huffman.cpp --meta round.json
python scripts/agent/search.py FUNC candidates/my-lane/body.cpp --meta round.json
python scripts/agent/context.py record --meta insight.json
python scripts/agent/context.py hints FUNC
python scripts/compiler_kb.py try FUNC --body candidates/my-lane/body.cpp [--frame]
```

All compiles (builds, scans, `try`, the KB miner) share a machine-wide cap of concurrent compiler processes
(`BLOOD2_COMPILE_SLOTS`, default half the CPUs; `build.run_compiler`), so parallel workers queue instead of
overloading the host. `try --frame` prints the native vs ours stack-slot access table (VC5-LOC-03/07).

Compiler knowledge (`docs/compiler_knowledge.md`): `context.py hints FUNC` ranks the few reviewed VC5/ICL
rules that fit the native-vs-ours symptoms, with evidence references and inert spellings to skip;
`compiler_kb.py try` checks one body in scratch in seconds before the regression-checked search. It compiles in a
scratch tree at canonical paths exactly as the gate does; candidate headers go in with `--pkg DIR`, `--overlay
REL=PATH` or `--patch P.json` (also for `vc5phase.py scan/bisect/listing`), never through an absolute-path include or a
lab directory of sibling copies: VC5 spends one counter id per include path spelling (VC5-CTX-14). Hints are
guidance, never proof. New lessons go into `recon/knowledge/compiler/*.json` (reviewed, lint-checked).

`round.json` states `lane`, `family`, `prediction`, `falsifier`, optional `conclusion`,
`verdict` (falsified/inconclusive/blocked-by), `new_discriminator` / `new_evidence`, `blocker`,
`next_discriminator`, `ungated_work`, and `model` / `tokens` if available. Unknown usage is left
null; there is no telemetry service. Rerunning a stated falsified family requires new evidence
or a discriminator. Novelty is separate from strict-safe improvement; worse novel output is
still stagnation. Plateaued items require an evidence-based re-entry condition.
An explicitly `bounded_discriminator` can route a function to cheap reasoning; add
`compiler_search` for a deterministic codegen-tail sweep. A cluster insight can state
`new_evidence` / `next_discriminator` without copying the insight into every member record.

Candidates are complete ordinary TU source, one braced function body, or a hash-checked JSON
patch (`edits`: file/base_sha256/old/new). Multi-TU clusters use patches across their claimed
sources/private headers. Existing private-header rules still refuse unreviewed global edits.
A source-file candidate is retained as a compact replacement patch, not a temporary TU snapshot.
An exact TU key, source filename, or object name takes precedence over a bare stem such as
`Huffman`. A bare stem must select one entry in the chosen suite.
Search and promotion stage and validate candidate text before compiling a baseline.
For every changed existing source or header, the gate compares line content and terminators with
the original bytes and refuses changed endings on unchanged lines. Added or changed lines may use
the file's dominant ending; new files have no inherited ending requirement. Keep the original
endings and edit bytes-wise.

Search first compiles affected TUs, then verifies selected whole images and reports TU outcomes:
newly strict, retained strict, improved/unchanged non-strict, regressions, binding problems,
structural differences and residual groups. Every peer image is included. Equal target bytes
alone never skip regression checks; reuse requires equal whole-region objects and the same
baseline/proof context. These results are exploratory, not strict publication.
Known accepted-byte loss rejects locally; binding-only failure advances because other objects
may resolve it. Local-only outcomes explicitly identify unverified outside-region peers.

Search writes an immutable receipt/handoff in `recon/results/`. Workers do not mutate LOG,
shared histories, accepted state or quantitative docs. Return its path, the candidate and any
ungated useful work. `resume` folds current evidence and the latest handoff; source identity
mismatches are visible. A new agent can resume without rereading the conversation.
With `--lane-dir`, the shared handoff points to a hash-identified expanded receipt in the lane.
The lane also holds the experiment archive, review card, and build workspace. Reuse the same
lane directory to include its full receipts in future searches. A witnessed shared baseline can
be read without a shared lock. Missing, older, or invalid seeds are built in the lane.
Review cards report source line changes, strict symbol-row deltas by image, and protected facts.
Return a final `kind: handoff`, `scope`, `source_identity` and `handoff` with `status: returned`
through `context.py record --meta return.json`. Claims are coordinator-visible ownership evidence,
not a distributed lease service; the coordinator assigns overlapping work deliberately.

## Integrate and verify

For private released-game diagnostics, use `scripts/gate.py CANDIDATE.patch --lane-dir DIR` or
`scripts/measure.py --lane-dir DIR [--candidate CANDIDATE.patch]`. Use a fresh directory for each
report. The gate labels diagnostic target filters. `--patch-backend git` enables
exploratory patch application when the historical patch command is unavailable.

The integrator publishes with `scripts/gate.py CANDIDATE.patch --promote`, which writes the accepted files to `src/game`
(docs/game_source.md). Publication builds all eight targets from the current source with the configured project
link hosts. The gate checks the evidence-annotated diff against the active project sources and
include graph and refuses dormant header edits. Each strict native extent must retain an independently
strict proof of the same native bytes under one of its folded alias identities. The report records
linked owner, RVA and class changes. A clean replay from the saved patch compares both object
inventories, normalized linked images and function rows. Object normalization clears the COFF timestamp and the timestamp in
LTGUIMgr's VC5 CodeView type-server record. For neutral maintenance, pass `--allow-neutral REASON`.
The shared promotion journal publishes the patch and `analysis/match_status.json` together.
Use `scripts/agent/promote.py --recover` to recover an interrupted publication.

Core, library and released-game gates compare complete before-and-after files, including all
edits in a patch. They track assembly blocks, volatile qualifications, attributes, and pragmas
by lexical owner and conditional arm. Pack pairs and optimization islands also bind the range
whose settings they change. Comments, formatting and keywords in literals carry no syntax quota.
A function submission supplies one braced body with the signature kept in the enclosing TU.
Use a scoped TU patch for directives that can affect preprocessing outside the body.

Introductions, replacements, moves and new image/config uses require a matching record in
`recon/syntax_evidence.json`.
An unchanged construct keeps its existing standing. A removal cannot pay for an introduction,
and removing one half of a recognized pair changes the surviving half and requires review.
The gate refuses newly unresolved scope, computed includes and macro expansions with a reason.
Changes involving a header fragment that leaves packing or optimization state in its caller
require review of the affected source and restoration in the preprocessed consumer.
It inspects direct constructs in replacement lists and tracks transitive aliases and token-pasting
risks, including definitions from the available build headers. Use historical preprocessed
consumers to review cases whose binding or scope the lexical check cannot establish.

Each record identifies the checkout-relative path, owning symbol or type, affected image/config
IDs, full normalized construct, lexical range SHA-256, final multiplicity, witness, negative
control, reviewer and hash-pinned receipt. Core configs use the manifest module ID and game
configs use `target|configuration`. A refusal for a missing record includes the normalized
construct and range digest. `receipt` and other artifact references take `root` (`repo` or
`oracle`), `path`, and the SHA-256 of those exact file bytes. The integrator reviews the bound
source range and controls before changing the register. A reviewed record authorizes the
specified construct in that scope and configuration. Strict credit still requires binary proof.

Standing criteria cover import/export attributes with native names or ordinals checked against
the corresponding export table or IAT, and historical pack push/pop pairs with measured layout
and restoration in affected consumers. They also cover historical `once` and `warning` pragmas,
`comment(lib, ...)` for a pinned historical dependency, and volatile qualifications required by
a corresponding historical or external declaration. Record the witness and the contrary control
for each use. The integrator reviews bounded assembly with corresponding historical source plus
native evidence, or a distinctive repeated native idiom plus contrary historical compiler tests.
Record operands, effects, and ABI. Assembler byte directives and transliterated compiler output
remain inadmissible. An optimization island needs evidence for the changed mode, restored state,
and the surrounding optimized peers. The migrated r_InitFrustrum2 pair covers exactly that
function in four renderer configurations. Refer policy exceptions to the owner.

A setting that covers every function of a source file is an `optimize-unit` (owner decision 2026-12-22). Its record names the file, exactly the
programs it is built for and their compiler flags, and lists the address of every covered function in each program. The gate reads
the shipped programs itself: every listed function must have the frame pointer that the setting causes, and three functions of other files must
not. A changed list of functions, program or flag needs a new record. `python scripts/agent/optimize_evidence.py SOURCE` measures the record; a file
that is optimized in the original cannot get one. Evidence and cases: `docs/unit_optimization.md`.

Use `witness.kind` and `witness.detail` to describe the basis for the record. Pin corresponding
headers, external declarations and assembly/optimization artifacts under `witness.artifact`.
Store the pack restoration control in `witness.restoration` and a `comment(lib, ...)` archive pin
in `witness.dependency`. Assembly and optimization records describe their boundary and effects
in `witness.scope_and_effects`. For `declspec`, give each affected config a native binding in
`witness.bindings` with `image_sha256`, the export/import `name` or `ordinal`, and the `dll` for
imports. An ordinal-only binding also names the corresponding `declaration`.

BareList source closure uses `python scripts/agent/promote.py --library BareList
candidates/my-lane/BareList.cpp --allow-neutral`. This additive library path runs the normal
three clean all-eight engine/renderer/driver builds, plus all eight linked released-game
targets in every round, retaining source-built shipping LTGUI. It requires exact library
code/data/relocations/directives, unchanged linked game images after the existing
timestamp/checksum normalization, and every prior strict class, owner, RVA and size. It
publishes ordinary library source and its manifest through the same journal. No library
extent becomes an engine ledger claim. `measure.py` selects source-built BareList by default.
The coordinator records ancestry and commits after publication.

Server resources use `python scripts/agent/promote.py --resources Server WINNERDIR
--allow-neutral`. This additive path publishes the pinned surviving ordinary
`server.rc`/`resource.h` pair and its component manifest under
`src/engine/resources/server/` through the same lock and rollback journal. It runs
the same three clean all-eight core builds and protections, plus a fresh historical RC
compile and natural source-object Server link in each round. Every native resource
(type, ID, language) tuple and full payload must equal the read-only Blood II oracle;
fresh RC products and linked images must reproduce under the existing timestamp/checksum
normalization. RC tools and header closures are pinned in the component manifest. This
resource evidence adds no strict code ledger claim and does not prove gameplay.

DE_Msg resources use the same command with `--resources DE_Msg WINNERDIR --allow-neutral`.
The pinned adapted `Lang/EN/ltmsg.rc`, unchanged sibling `resource.h` and empty `Init.cpp`
publish under `src/engine/resources/de_msg/`. Each of the three rounds also freshly
compiles Init.cpp, proves its object has zero implementation/data/globals/relocations
and only the authentic CRT directives, then RC-compiles and naturally links DE_Msg.dll
against historical Microsoft CRT/platform libraries. All eight native resource tuples
and payloads must equal the oracle, and the entire linked image must reproduce. The
manifest separately pins the adapted RC and its genuine sibling ancestry, CL/RC/link
tools, headers and CRT dependencies. BINARY_GUIDED dialogs retain native numeric IDs
with their original symbolic names explicitly unrecovered. Native CRT code differences
remain raw diagnostic facts and confer no strict code or runtime claim.

```powershell
python scripts/agent/promote.py --tu Huffman.cpp candidates/my-lane/huffman.cpp
python scripts/agent/promote.py FUNC candidates/my-lane/body.cpp
python scripts/agent/mkpatch.py candidates/my-lane/pkg.json --worktree DIR   # hash-checked edits/creates
python scripts/agent/promote.py --patch --tu A.cpp,B.cpp candidates/my-lane/pkg.json
python scripts/agent/promote.py --recover
python scripts/agent/test_agent_tools.py
python scripts/run_tests.py          # every test file in parallel, about 25 minutes; no gate may run beside it
```

Only the designated integrator publishes. Promotion retains the existing acceptance funnel:
fresh clean baseline -> clean candidate -> independent clean stored-source reproduction, all
three across all eight images. It protects parent strict claims, exact peers, RVAs/sizes,
NOT_LINKED/IGNORED, verified vtables, relocations/data/IAT bindings and conflict sets. No weakening
of engverify or linker checks is part of consolidation. `--verify-only` is an intermediate dry
run; running it immediately before publication repeats the same three builds. `--allow-neutral`
permits source maintenance with every protection retained. Function `--rva IMAGE=0xRVA` remains
available. A changed `#include` near asm, pragmas or macros that may expand to them is measured, not guessed: the unit's own compiler
preprocesses it before and after in every configuration, and each unchanged line must give the same tokens
(`scripts/agent/expansion.py`). What cannot be measured, or a changed line that uses such a macro, still needs review. The same measurement covers a released header that another
program starts to include: a `__declspec` in it needs evidence there, unless the preprocessed units show that it never reaches the compiler.
Reviewed TU structure changes (split, merge, one TU's cflags or include path, new locators, audited absent functions) travel as a manifest delta: JSON
{version 1, suite, base {manifest file: sha256}, ops set_flags/set_defines/set_include_dirs/set_default_include_dirs/add_tu/move_functions/remove_tu/
delete_header/delete_file/rename_functions/locate_functions/add_modules/drop_modules/declare_not_linked/declare_alias, files {new source: candidate}}. `search.py --tu NAME CAND --manifest-delta D.json` and
`promote.py --tu NAME WINNER --manifest-delta D.json` build the candidate and reproduction trees from the applied
manifest, keep every protection, accept moved or renamed strict claims only at the same RVA/size/rank under the new
identity (a rename's new symbol must be defined in the TU's text or include closure; a function-template instance, ICL's
plain-looking `?DoClip@@...` or VC5's `??$DoClip@...`, is defined by a template of that base name and parameter count, a
`??$` one by a definition under a `template<...>` header, any other base name or count by nothing), let a listed function's
NOT_LINKED/IGNORED row follow it only with the identical status/RVA/size, record the delta in the receipt and
publish manifest and new sources in the same journal; a stale base refuses (scripts/agent/test_manifest_delta.py).
`delete_header {file}` and `delete_file {file}` retire a source file that is no longer used. The gate refuses while a translation unit of
any suite is built from it or includes it, directly or through other files, in the final tree. It also refuses while another source names
it in an `#include` on any preprocessor branch, a project or command file mentions it, or some `#include` takes its name from a macro.
An unconditional empty macro (a release `ASSERT`) may disappear with such a deleted file, if only the file's own unit contained it before
(owner decision of 2026-12-22). A macro with a body, a macro under `#if`, and every macro of a file that remains keep the full binding check.
A rename to a name that another TU of the image already locates needs that TU's accepted row to show another overload.
The vtable of a renamed class stays verified only at the same address, with the same slots and targets, under one new name.
Defines and generated-name (re:) facts still need hand integration, except that move_functions takes a class pattern
(`re:^\?\?_G<Class>`), which does not name its TU.
`move_functions` and `rename_functions` take an optional `modules` list of images, each built into both TUs of a move (into the
TU of a rename): only those images' facts (locators, not_linked, ignore) and accepted-row identity moves change, the other images'
stay where they are (retail d3d.ren places the six clippers in unit A while the SDK images keep them in d3d_clip.obj). Fact
conservation holds per image, and a symbol moves or is renamed once per delta whatever the filter; without the field the op acts
on every image, as before. The receipt keeps each step with its filter (`manifest_delta.moved` / `renamed`).
`add_modules` {tu, modules [image], cflags {image: flags}} also builds an existing TU for further images of the suite; it
owns no fact there until `locate_functions` adds one.
`drop_modules` {tu, modules [image]} takes images out of a TU's `modules` once it owns nothing there (the retail model unit
owns w_GetLightVal, so w_get_light_val.cpp stops building for d3d.ren and emits no stray duplicate copy there, while the SDK
images keep it). It refuses a TU that still owns a fact (locator, not_linked, ignore) for a listed image (move those first),
an image the TU is not built into, and every image of the TU (use remove_tu). Before any build, delta_moves / delta_kept also
refuse an accepted or protected row of the TU's object in a listed image that the same delta does not move to another
object (a rename within the object still vanishes). Its other rows there (ambiguous or unproven copies) disappear with the
link, which is no loss: search lists them as `dropped`, not `regressed`, and the gate checks only accepted and protected
rows. The image stays in the scope, so the moved rows must be strict again at the same RVA/size. The per-image build
settings (cflags, defines, ...) go with the image; the receipt lists them under `manifest_delta.dropped` ({op, tu, obj,
modules, remaining, settings}).
`locate_functions` {tu, module, functions {symbol: "0xRVA"}, folded [symbol]} declares native locators, in batch, for functions
of that TU's object that have none: the linked copy of a duplicate COMDAT (engverify rejects every copy unless exactly one
declared copy sits at the address) or the one address of a pattern that hits several. Give the evidence with the delta (the
object's code range, its file-local data references, the call/vtable target); a locator is never a guess, and the gate still
verifies the bytes at that address. Write the symbol as the suite's build resolves it (the engine and drivers builds match the
emitted status symbol exactly, the renderer also resolves a plain name); it is stored as given. The op refuses a symbol that
already has a locator in that TU and module (a plain name and its decorated symbol are one function; changing a locator is a
protected RVA change), a not_linked/ignore symbol, an RVA that any function of the module already locates (except for `folded`
symbols, below), a symbol located twice or also moved or renamed away from that TU by the delta (locate it in the receiving TU
after the move), `re:` patterns and non-hex values. A located row may become strict (a gain); accepted rows, NOT_LINKED/IGNORED,
vtables and the ledger stay protected, and the other objects' copies of the symbol may remain CONTENT_EQUIVALENT_AMBIGUOUS (no
loss). The receipt lists the locators under `manifest_delta.located`. After the candidate build search and promote refuse a
located symbol that is no row of its TU's object (an inert locator does nothing): search reports the candidate's
`inert_locator` outcome before the whole-module build, promote stops before the reproduction build.
A locate-only delta changes no text: the candidate is the unchanged canonical TU source (`search.py --tu NAME
recon/.../NAME.cpp --manifest-delta D.json`, then `promote.py --tu NAME recon/.../NAME.cpp --manifest-delta D.json`; the no-op
edit is dropped and only the manifest and the accepted rows publish). Several TUs are one region and every located TU is claimed:
`mkpatch.py noop.json --noop recon/.../A.cpp`, then `--tu A,B --patch noop.json`.
`declare_not_linked` {tu, module, functions {status symbol: {reason, evidence: [string]}}} adds exact status-symbol declarations
to that TU's `not_linked` facts for one image. The image must be built into the TU; a symbol cannot already have a locator,
ignore or not_linked fact there, cannot be a `re:` pattern, and cannot be an accepted strict row of that object's image. Each
declaration needs a non-empty reason and at least one non-empty evidence string. A candidate build must emit the symbol as a
row of that TU's object: `NOT_LINKED` confirms the masked pattern is absent and is neutral maintenance; it adds no strict
claim and does not advance the non-strict frontier. `NOT_LINKED_UNCONFIRMED` means the masked pattern occurs somewhere in the
image, so search refuses before the whole-module build and promotion refuses before reproduction. Use `--allow-neutral` to
promote a declaration confirmed as `NOT_LINKED`. Search and promotion receipts preserve reasons and evidence under
`manifest_delta.not_linked_declared`.
`folded` is the one relaxation, for symbols the linker folded onto one address: VC5 merges identical COMDAT bodies (/OPT:ICF), so
several symbols share one image function (the engine manifest already declares 87 shared (image, RVA) pairs). engverify accepts
a shared address only when every symbol bound there is itself located there with raw-equal bytes (the `folded` rule after its
bijection check), so each of them needs its own locator at that address, e.g. the four CMoArray<T> Init symbols that the four
constructors call. A symbol listed in `folded` (spelled as in `functions`) may take an RVA that an existing locator holds or that
another new symbol takes; every new symbol at a shared address must be listed, and nothing else is relaxed. It is legitimate only
for identical bodies (a body that differs is not strict there, the gate proves the bytes) and with evidence for each symbol: a
vtable slot that points at the address, or a strict caller whose relocation binds that symbol. The receipt keeps them apart under
`manifest_delta.folded`, with the other functions located at each address (`shared`).
`--patch` edits may touch the claimed TU texts, their private headers, shared headers of the include
dependency graph and newly created headers that some manifest TU includes; region patches may also edit an
existing header no TU includes yet when the patch makes it reachable; anything else is refused. A
comma-separated `--tu` set claims one coherent cross-TU region (a header layer plus its consumers); every
consumer TU of a changed shared header is accounted for and all protections stay image-wide.

One lock and a rollback journal publish ordinary source, accepted rows and generated details.
Readers fail closed on a pending journal; recovery preserves concurrent edits. Locks/journals
are checkout-local. Worker lanes return immutable receipts and source candidates, and do not
edit accepted state. The coordinator integrates sources and runs builds/gate against all parent
claims; it reviews and commits. Per-image line-oriented state reduces incidental merge conflicts,
but merged source always needs verification. A conflict-free textual merge is never proof.

```powershell
python scripts/build_engine.py
python scripts/build_renderer.py
python scripts/build_drivers.py
python scripts/ledgercheck.py --baseline build/consolidation
python scripts/agent/context.py status --apply
```

Full successful builds regenerate only the affected `recon/state/<image>.tsv` rows and refuse
claim loss/relocation. Partial/ranking builds never publish state. Direct builds have one status
writer per checkout; parallel exploration uses private scratch. The ledger stores only accepted
strict claims; full non-strict/vtable/conflict details are derived in ignored `analysis/*status.json`.
`ledgercheck --baseline` deliberately checks exact per-function migration, including non-strict
statuses; promotion uses its monotonic strict check. Do not confuse the two.

## HOT, WARM, COLD and collection

- Canonical: ordinary source/manifests, provenance and accepted per-image TSV claims.
- WARM: compact immutable receipts and source-identified residual/negative-knowledge records.
  They replace per-function JSONL hot histories. Reviewed facts are evidence, not extra proof.
- HOT: ignored content-keyed index and query packets derived from WARM and accepted state.
  Frontiers (at most three distinct trade-offs), scheduling/closure, claims and counts are derived.
- COLD: pinned Git history, frozen `recon/engine/LOG.md`, phase documents and full historical
  receipts. Queries follow references, never scan these by default.

WARM receipt target is a few KiB, with an **8,192-byte hard budget** for both the receipt
and each shared fact record. `knowledge.write_receipt` enforces the same budget for search,
insight, handoff, GC and promotion receipts. Large containers are split at item boundaries;
substantial repeated values are shared by SHA-256 under `recon/knowledge/receipt-facts/`.
These are readable JSON evidence, not proof or compressed historical payloads. Receipt
readers expand only referenced WARM facts, validate content hashes and the full decoded
identity, and preserve ordered observations, rounds, all hypothesis text, falsifiers,
blockers, output identities, distances/first differences, re-entry and provenance. No
field allowlist, clipping or heuristic definition of a durable fact discards evidence.
Small fields remain directly readable; packets provide the actionable TU/target view.

The coordinator-only one-time compactor pins **each exact original receipt**, including
its commit:path, blob hash and original worktree SHA-256, before replacing its serialization.
Uncommitted originals are refused. The original full receipt stays retrievable with
`git show <commit>:<path>`; default queries never fetch it. Worker receipts remain immutable
exclusive creates. Shared fact records are immutable too and are excluded from target
discovery and closed-target GC; they must accompany their referring receipts.

```powershell
python scripts/agent/receipts.py              # archive checks / dry run
python scripts/agent/receipts.py --apply      # designated coordinator only
python scripts/agent/receipts.py --check      # compare every fact with pinned Git originals
python scripts/agent/receipts.py --read recon/results/RECEIPT.json
python scripts/agent/context.py index --rebuild
```

`--check` independently extracts exact JSON path/value facts from Git and expanded WARM,
including empty containers and list positions, checks every original fact and full decoded
equality, and fails on missing facts or a wrong blob pin. Compaction also checks each
replacement before publishing it and emits a bounded per-file preservation receipt.
Keep the original Git commit reachable: a blob hash alone is not a replacement for history.

The ignored `build/agent/knowledge-inputs.sqlite` catalogs input paths, sizes, nanosecond
mtimes and content hashes, plus shared-fact dependencies. A normal chronologically appended
immutable receipt is the only input read, hashed and parsed; the cached derived histories
are folded deterministically without replaying the WARM corpus. Unchanged queries use the
derived JSON index. Modifications, removals, backdated receipts, knowledge edits and build/tool
identity changes conservatively replay WARM. `index --rebuild` rehashes and reparses all
inputs and must produce the identical index. Both caches can be removed and regenerated;
neither is canonical state or accepted proof. Ingest counts/timing are reported in ignored
`build/agent/knowledge-index-ingest.json`. Metadata shortcuts assume immutable files;
force a rebuild to audit content even if size/mtime were deliberately preserved.

Changing promotion's receipt writer still changes the existing build identity, because
`promote.py` remains a protected build input. Old canonical residual observations therefore
become stale and their inferred current-residual clusters are withheld until the normal
coordinator refresh. Negative knowledge, blockers, candidate frontiers and accepted claims
remain intact; the receipt cleanup does not bypass freshness or regenerate strict state.

Coordinator `context.py refresh --apply` collects current residuals/ancestry and imports relevant
cold negative knowledge once. `gc` is a deterministic dry run; `gc --apply` removes dominated,
duplicate or closed artifacts only after proving exact preservation in Git. Unique uncommitted
or proof-referenced evidence stays. No journal or another lane's scratch is collected. Closed
functions leave HOT; completed TU records can collapse to provenance after archive verification.

### Lane and build housekeeping

Put lane builds under `build/agent/tmp/`. The scratch context cleans up on exit by default.
Housekeeping collects abandoned entries after two days. After promotions, the coordinator reviews
`python scripts/agent/housekeeping.py` and runs it with `--apply` during an idle window with workers
and Git writers paused. Use `--keep FILE` for lane names or checkout-relative paths, one per line.
The tool retains live claims and locks, lanes touched in the past 24 hours, and unresolved result
evidence. Retired lanes keep small briefs, metadata, reports and winner files under
`candidates/_archive/<lane>/`, with a 256 KiB limit per file.

The object cache keeps up to 256 MiB of recognized entries by filesystem access time, with
modification time as a fallback on systems that do not update access times. Cache objects and their
JSON sidecars are evicted together. The baseline cache keeps the current unpinned build identity.
`build/candidates` expires after 14 days. `agent/refusals`, `c2trace`, `vc5mine`, `seedsweep`,
`seedpass`, `tcrank`, and `gate` expire after 30 days. Age applies to the newest entry in each
immediate child tree. Other build paths are retained. The dry run reports an idle-window forecast
even when running work blocks cleanup.

Object-cache keys retain effective flags, compiler/include identities and recursive include
closures; metadata notes do not invalidate code. Failed baselines are not cached. Derived facts
use content identities; accepted proof never depends on caches. Promotion reproducibility requires
the same object inventory, the same status for every row, and unchanged canonical facts for strict
and protected rows, including their status, RVA, size and object identity. The Intel compiler
once gave different code from one input, depending on memory addresses and on the text of the folder.
Since 2026-12-23 every Intel compile runs with fixed addresses and private drive letters
([toolchain.md](toolchain.md)), so a varying object is a defect to investigate and never a reason to
repeat a gate. For UNPROVEN rows only, promotion still omits size and free-text problem descriptions
from the reproducibility comparison; all other row and module facts remain checked. This accepts no new proof: every strict
result is independently verified against the oracle in each build, with its complete strict facts
compared, while an UNPROVEN row remains non-strict. COFF timestamp/.comment/generated-symbol
normalizations do not normalize code, data or relocation bytes into a match.
Installed compiler passes, headers and CRT libraries enter baseline identity. Private-header
identities also guard reuse; a target-output hash by itself never skips peer verification.

Engine uses VC5 SP3; retail renderers ICL 3.0, SDK renderers ICL 2.4, with pinned per-TU VC5
overrides. Drivers retain authentic historical CRT members. Preserve include order and the
three historically distinct Dynarray revisions. Worktrees locate ignored oracles through
`BLOOD2_ORACLE_ROOT` or Git's common-directory parent. Public provenance/export auditing remains
optional and is not a private promotion condition. `scripts/provenance.py diff FILE` reads the
pinned ancestry; coordinator review is still required for shared/global source changes.

Merging lanes: `recon/provenance.json` merges by key via `scripts/merge_json.py` (register once per clone: `git config merge.jsonkeys.driver "python scripts/merge_json.py %O %A %B"`); state rows are regenerated by full builds after the merge.
