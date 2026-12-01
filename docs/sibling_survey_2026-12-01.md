# Sibling-project, OpenBlood2 and donor survey (2026-12-01)

Coordinator survey (Claude Opus 5.5) on the owner's request: new tools or ideas in the other local reconstruction
projects, the now-public OpenBlood2 repository, and code donors in the style of `lameduke_recon`. Read-only for every
sibling repository; nothing was downloaded or executed. Evidence classes: **[SEEN]** read in the sibling repo or on
GitHub, **[INFERENCE]** coordinator judgement, not measured here.

## 0. Bottom line

* **No new code donor for Phase 1.** The earlier donor work (`docs/external_material_survey.md`,
  `docs/source_leads.md`, `docs/sibling_pass.md`, `docs/suddenattack_johnson.md`, `docs/kiss_dreamcast.md`) already
  covers the LT1 line (Shogo 2.1/2.2 source, the 2.2 beta DEBUG server.dll, Shogo Mac PEF, Linux server.dll, LT tools,
  demos, the FTP dump, Nightmare Levels, KISS PC/Dreamcast) plus later lines (NOLF, AVP2, Johnson, Jupiter). The only
  decisive engine-source donor remains the private Hyperion Shogo port tree (source_leads lead 1). OpenBlood2
  does not change that (section 2).
* **The leverage is in process and tooling.** Four ports are cheap and carry measured gains in siblings:
  cost per accepted byte (`lanecost`), a residue-class "levers" table compiled from fixed attempts, a
  reopen round over parked (stagnant) targets, and a type-shape census. See section 3.
* **Model routing v10 is applied** (`recon/routing.json`, AGENTS.md): Luna high+ for mechanical work, Sol 6.2 at graded
  efforts for medium and hard work, and Sol 6.1 as the alternate. Per cyberstorm `tools/lanecost.py`, OpenAI lists
  6.2 Sol at the same price as 6.1 Sol ($2 in / $0.10 cached / $10 out per 1M tokens; Luna $0.10 / $0.005 / $0.50).
  **[SEEN]**

## 1. lameduke_recon donor method (what "like lameduke" means)

**[SEEN]** `docs/DONORS.md` and `docs/HISTORICAL_DONOR_RESEARCH.md`:
* `tools/xscan/` is a source-donor scan. It compiles every historical source variant with the original compiler,
  then ranks donors per target by a blend: mnemonic n-grams 40%, operand shapes 27%, calls 13%, immediates 13% and
  size 7%, plus a "Strong" rule.
* `tools/binscan/` is a binary-donor corpus. It inventories every MZ/LE/PE/NE/OMF artefact, dedupes them, censuses
  functions and ranks donors. It also records dated byte-identical copies (`lineage.json`).
* `tools/blockdiff.py` gives a block-level "how much is already right" diagnostic, with `--worklist` and `--census`.
* Measured outcome: +1 STRICT (`TS_AddTask` from ROTT 1.0) plus near-miss reductions (`setview` from 123 to 9
  differing bytes). Most gain came from finding *closer-dated* artefacts, not from the tooling.

Blood II equivalents already exist:
* `scripts/seedsweep.py` + `johnsonsweep.py` (compile donors with VC5 and sweep) ~ xscan.
* `scripts/binsim.py`, `nearmap.py`, `sibling_symbols.py`, `siblingnames.py` (boundary-free binary similarity,
  near-unique correspondences, propagated names) ~ binscan.
* `scripts/deltaclass.py` (version or compiler delta characterization) ~ blockdiff and cross-version.
* `scripts/srcsim.py` (string-literal ancestry).

**[INFERENCE]** The one lameduke piece Blood II lacks is the **dated lineage table**: for every STRICT function, the
first and last dated artefact holding a relocation-aware copy (Shogo 2.1 → demo → 2.2 beta → 2.2, B2 1.0 → 2.0 → 2.1,
SDK 24.2a). It turns "which version is my seed closest to" into a lookup, and flags functions whose body changed
between B2 2.0 and 2.1. Cheap Luna task on top of `nearmap`/`binsim` outputs.

## 2. OpenBlood2 (github.com/demonixis/OpenBlood2)

**[SEEN]** The repo is public: created 2026-10-19, last push 2026-11-30, Apache-2.0, C++20 with SDL3/SDL_GPU and 63 stars.
* It rebuilds Blood II around the **released Blood II game source**: `src/game/original/`, 370 files, adapted
  (renamed/split, e.g. `PlayerSave.cpp`, `AISight.cpp`).
* `src/engine/` is a new engine with a PBR renderer, XR and ENet networking. Its docs are about 6,400 report files
  and many `Documentation/contracts/*_contracts.md` files, mostly behavioural contracts of game classes.
* Its history audit (`Documentation/history/Audit/02_original_code_and_contracts.md`) shows the engine layer was
  written from SDK headers. Three engine-semantics defects were found by probes: `MID_PRECREATE` ordering,
  `SetNextUpdate` versus the callback return, and deferred `RemoveObject`.
* No disassembly or address-based reverse engineering of `Client.exe`, `Server.dll` or `d3d.ren` was found (GitHub
  code search for `Ghidra` or `lithtech.exe` returns 0).

Value:
* **Phase 1 (matching): none.** It holds no engine implementation derived from the retail binaries. Its game code is
  the public release we already have, in modified form.
* **Phase 2 (port): moderate, as a reference only.** It offers engine-contract notes that our reconstruction can
  confirm exactly from the verified engine (precreate ordering, update scheduling, deferred removal), DAT/DTX/ABC
  loader behaviour, and an SDL3/SDL_GPU host structure. Licence: Apache-2.0 for its own code; it imports
  original material under that material's own notices.
* **Reverse opportunity [INFERENCE]:** our strict engine source answers exactly the questions their audit lists as
  open. Owner decision whether to share anything (private repo policy).

`docs/online_projects_survey.md` section "Watch" can mark OpenBlood2 as released and assessed.

## 3. Tools and ideas from the active siblings (since 2026-11-01)

| # | Idea (source) | What it is [SEEN] | Fit for Blood II [INFERENCE] | Cost |
|---|---|---|---|---|
| 1 | `lanecost.py` (cyberstorm) | Token usage and list-price USD per lane, from Codex session logs. The lane tables record e.g. "+50 STRICT for $14.46, $0.29 per match" | Gives the evidence routing v10 asks for: Sol 6.2 versus 6.1, and effort low/medium/high/xhigh, in USD per accepted strict byte. Add a `cost` field to search/promote receipts | Luna, small |
| 2 | `docs/levers.md` + `parked.py` (cyberstorm, from 96 fixed attempts and Rayman wave 7) | Non-STRICT functions classified by residue (WAIT-SIZE, WAIT-TABLE, REG-SWAP, SLOT-SWAP, OPERANDS, SHAPE, RELOC). Per class, a ranked lever list with one example each. Rule: combine levers; declaration order goes last | Blood II has the residue data (`context.py residual/similar`, `deltaclass.py`, the compiler KB) but no per-class lever ranking built from *accepted* receipts. A generated `recon/knowledge/compiler/levers.md` would make briefs sharper. Compiler-specific content must come from our VC5/ICL receipts, not Watcom | Sol medium to design, Luna to fill |
| 3 | Reopen round (cyberstorm ro1-ro6) | The 74 "invariant" parked functions under 500 B got briefs quoting their recorded scope plus the levers doc: **12 of 74 verdicts were wrong**, +12 STRICT for $29.94 | Our `next` drops targets with `stagnant_rounds >= 10` or blockers unless there is new evidence. A periodic reopen of near-miss stagnant targets (≤ N differing bytes) with the levers table counts as the "new evidence" and is a bounded Luna-high round | Luna rounds |
| 4 | "Unsourced code is by far the cheapest" (cyberstorm f1-f3) | Code with no source attempt yet: +50 STRICT at $0.29 per match, versus $1-2.50 for near misses | `context.py next` already reports "native bytes without current emitted-source evidence"; rank that band first for Luna | routing only |
| 5 | `typecensus.py` (cyberstorm) | Per struct/class name: how many different definitions exist across `src/`; shows where one shared definition pays in many files | Directly supports the header-completion project (genuine bdefs/dsys chain): find the types with the most local shapes first | Luna, small |
| 6 | Shared-tail root finder (cyberstorm `blockers.py`, j1-j4) | Decode the differing jumps of dependents, find the landing offset, sum the size deltas: the root is the function whose tail position is wrong (+24 STRICT) | Relevant wherever whole-TU layout makes neighbours wait (VC5 COMDAT/fall-through, ICL pool order). Check whether `context.py blockers` already does landing-offset attribution; if not, add it | Sol medium |
| 7 | Counter timelines (jng `counters.py`) | Traces the pinned compiler's internal counters (GCC label/pseudo numbers) per TU under a debugger, checks against a normal compile, diagnostic only | Same idea as our `vc5phase.py` / c2trace / `-mIPOPT_trace` (count context, inliner budget); nothing new to port, confirms the approach | none |
| 8 | Two-build constraint (jng `both.py`) | One canonical source compiled on two compilers (GCC Linux + VS2012); "both strict" measured separately | Analog: Shogo Mac/Linux bodies, SDK 24.2a images (`*.ren@sdk24.2a.tsv`) as a second oracle for the same source. Already partly done; a "both" report across B2 2.1 and SDK 24.2a for shared TUs could expose version-delta rows | Luna |
| 9 | Consistency tier (hercules `consistency.py`) | A weaker reported-separately tier: instruction-equal rows whose references fit one whole-image symbol map. **Hercules cites blood2 `engverify` as its model** | Already ours; nothing to import | none |
| 10 | Rename-with-proof (stunts, ugh) | Rename tools that prove byte, fixup and real-link identity for each rename, as a transaction | Useful when naming debt is cleaned up after Stage 1; not on the critical path now | later |
| 11 | Port → recon feedback (LameDuke32 `RECON_FEEDBACK.md`) | The port records original-behaviour findings with references back into the reconstruction | Template for Phase 2 and for the dgVoodoo2 behavioural traces | later |
| 12 | Adversarial design review (hercules rvCON, Sol 6.2 xhigh) | Four review rounds of a new gate design found 12 → 10 → 8 → 5 holes, each turned into a regression suite | Use for any *gate or verifier* change (never for oracle-verified results): one Sol 6.2 xhigh reviewer per round | per change |

Not transferable: pop2 RTLink overlay probes (DOS overlays), the dazzle/pre2/rayman native renderers (other platforms),
ac1 codegen-lab (recompilation).

## 4. Other donors checked in this pass

Nothing new beyond the October surveys:
* The LT1 binary line is fully held.
* The Hyperion tree is private.
* Hyperion OS4 binaries are paid (owner decision, source_leads lead 2, marginal).
* The BeOS Shogo and Monolith Linux port leads are unchanged.

**[INFERENCE]** The most productive remaining lameduke-style step is the lineage table in section 1 over the
artefacts already on disk, not acquisition.

## 5. Suggested order (by leverage per cost)

1. `lanecost`-style cost receipts, so routing v10 levels are chosen on evidence. Luna high.
2. Rank unsourced native bytes first in `next` for Luna lanes (idea 4). Coordinator config.
3. Levers table from accepted receipts (idea 2), then a reopen round over near-miss stagnant targets (idea 3). Sol 6.2
   medium designs, Luna high runs.
4. Type-shape census for the header-completion project (idea 5). Luna high.
5. Dated lineage table (section 1). Luna high.
