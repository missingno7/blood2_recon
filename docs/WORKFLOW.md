# Historical reconstruction workflow

Ordinary source in `recon/engine`, `recon/renderer`, `recon/drivers` and shared `recon/libs` is canonical.
There is no seeded materialization before a build. Source ancestry is indexed in
`recon/provenance.json`; existing provenance headers remain intact. The shipping images and genuine
historical toolchains remain read-only evidence/dependencies, never executable fallbacks.

## Build and verify

```powershell
python scripts/build_engine.py
$env:PYTHONHASHSEED='0'
python scripts/build_renderer.py
python scripts/build_drivers.py
python scripts/ledgercheck.py --baseline build/refactor_baseline
python scripts/agent/test_agent_tools.py
```

Successful full builds regenerate only the built images in `recon/strict_ledger.json`; they refuse to
erase or relocate an existing strict claim. Partial `--tu` and renderer `--rank` builds write generated
details only. Detailed `analysis/*_recon_status.json` files feed atlas/leverage, not committed state.
After merging source and experiment records from parallel lanes, the coordinator runs the full suite
builds and regenerates the ledger against both parent claim sets; never merge or edit the ledger by hand.
The ledger records image, object, function symbol, RVA, size, verifier status and owning TU; counts
are derived. `ledgercheck.py` checks each baseline function's status, RVA and size, including non-strict
rows during migration. Intel hash-bearing generated symbols use the manifest's existing unique regex
identity; verification still sees the real COFF symbols and unchanged strict rules.

Engine: VC5 SP3, module/TU flags pinned in its manifest. Renderers: ICL 3.0 P98309 for the 2.1 images,
ICL 2.4 P98012 for SDK images, with per-TU VC5 overrides retained. Drivers: their historical manifest
toolchains and authentic CRT library members. Compiler ranking remains exploratory.

## Edit and promote

```powershell
python scripts/agent/context.py FUNC --suite renderer --body --diff --history
Copy-Item recon/renderer/d3d/file.cpp candidates/me/file.cpp
# Edit the ordinary candidate source.
python scripts/agent/search.py FUNC candidates/me/file.cpp --suite renderer --meta round.json
python scripts/agent/promote.py FUNC candidates/me/file.cpp --suite renderer
python scripts/agent/promote.py --recover
```

`promote.py` alone runs the full acceptance gate: a fresh baseline, candidate build and independent
reproducibility build across all eight images. Use `--verify-only` only for an intermediate dry run;
do not run it immediately before a real promotion, since the promotion invocation repeats those three
clean builds (about two minutes on the calibrated host).

Use `engine`, `renderer`, or `drivers` for `--suite` (engine is the default). FUNC is a decorated
symbol, `object.obj!symbol`, unique name, or `Image:0xRVA`. Candidates can be whole ordinary TU files,
single braced bodies, or `--patch` JSON edits to the TU and private headers with `base_sha256`, `old`
and `new`. A scratch tree may be edited directly; pass its edited TU file as the winner. Cross-TU/shared
header edits and new-TU/flag changes still need integrator review; they are not silently accepted by
the single-function patch interface. `--allow-neutral` permits maintenance without a strict gain,
with all regression and reproducibility checks retained. `--rva IMAGE=0xRVA` publishes proven location
evidence with the source. `--pin-rev` requires a revision with the ordinary-source suite interface;
pre-migration tool revisions cannot build the migrated layout.

Source recovery and back-evolution are owned per TU or coherent cluster by one lead; sub-agents work on
functions inside that TU's context. Use single-function search for bounded discriminators with an
explicit prediction and falsifier. Do not assign plateaued residues without new evidence. Time-box runs
to about 100 minutes, record verified increments, and leave a resumable handoff.

Scratch is a private copy of ordinary sources. Searches cache unchanged TU objects using the compiler
identity, effective flags/defines/include paths and the source's recursive include closure; unrelated
notes do not invalidate objects, and a changed header invalidates only TUs that include it. Every
selected module is still verified whole.
`-Qip` still compiles the entire TU. Useful history and content-addressed candidate text are tracked
under `recon/experiments/`; candidate directories, caches and compiler artifacts are ignored.

Promotion holds one lock, builds a fresh clean baseline against the committed ledger, applies the
candidate, builds and strictly verifies all eight images, protects baseline strict peers and location/
size facts, NOT_LINKED/IGNORED, vtables and binding-conflict sets, and independently rebuilds the exact
ordinary source to prove reproducibility. Source files, manifests when requested, ledger and generated
details publish together using a rollback journal. `--verify-only` never publishes. Readers fail
closed while a journal is pending; recovery preserves concurrent edits. No re-derivation or seed audit
runs in this gate. A coordinator makes the commit.

Compiler objects are checked byte-for-byte except COFF timestamps, the literal scratch-root string
(including a truncated prefix) in Intel's `.comment` command record, and uniquely manifest-declared
generated symbol names in the COFF symbol/string table. Two Intel destructor names vary even between
otherwise identical clean builds. Full status details use those same unique declared names for comparison;
all addresses, relocation-check outcomes and conflict facts remain compared. No executable/data bytes or relocations are normalized for
reproducibility. Equal-length scratch roots preserve VC5 symbol-table ordering. Migration object
differences are documented separately: changing canonical include paths changes Intel `.comment`
strings and can change generated hashes or VC5 symbol order, while strict verification stays unchanged.

## Worktrees and provenance

The build registry locates ignored oracles in `BLOOD2_ORACLE_ROOT` (an absolute main-checkout path),
then the local checkout, then Git's common-directory parent. A git worktree needs historical
toolchains installed on the same host; canonical headers are now in `recon/libs`, so it needs no
`build/src` header materialization. Scratch copies sources only; oracles stay in the main checkout.
Locks and journals are checkout-local: a single designated integrator publishes to each checkout.

```powershell
$env:BLOOD2_ORACLE_ROOT='D:\Prog\blood2_recon'
python scripts/provenance.py diff recon/engine/DE/win/bindmgr.cpp
python scripts/provenance.py export build/public-export
```

Diff reads the pinned Git revision (or hash-pinned released snapshot), checks its recorded base hash,
and shows current changes. Historical hashes pin worktree bytes including CRLF conversion; exact
hash-matching local bytes are a fallback for that conversion. Export reuses the old copy-range alignment
logic in `export_ranges.py` and runs the optional seed audit on inserted and ordinary exported text.
Export is preparation, not a certified distributable: missing bases or audit findings fail explicitly,
and export alignment can change whitespace, so a future public release needs independent build,
verification and licence review. It does not alter canonical private source.

Shared libraries have one canonical copy. `misc` keeps three named Dynarray revisions (released,
patched game, renderer inline-helper revision) because their inline code differs; identical supporting
headers are shared in `misc/common`. Collapsing those revisions would change the historical build.
Include lists explicitly preserve each TU's old header precedence; source-local lookup still comes
first. Do not reorder them casually.
