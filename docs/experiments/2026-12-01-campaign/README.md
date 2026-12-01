# Campaign 2026-12-01: compiler-aware multi-oracle matching (pilot)

Coordinator: main Claude session. Workers: Codex (routing v10). All lanes followed candidates/c1201/COMMON.md
(private scratch, hypothesis/prediction/falsifier first, about 150 compiles and at most 3 search.py runs per lane).
Accepted state changed only through promote.py. Lane reports are copied in `lanes/`. Near-miss lanes from the same
day are in `../2026-12-01-nearmiss/`.

## Lanes and outcomes

| Lane | Model | Wall | Outcome |
|---|---|---:|---|
| c1201-xfer | Sol 6.2 high | 28 min | c2trace pool/split/cut/sched/costs/registers observers (merged 6dd2ce74c, 35 tests). Single deciding comparisons proven for ReadByteFL (event 158, cost) and ClipBoxIntoTree2 (event 5155, id). |
| c1201-frame | Sol 6.2 high | 35 min | scripts/vc5frame.py. KB rules VC5-BSS-01 (.bss hash buckets, 90/90 pairs) and VC5-LOC-09 (density sort). None of the ten stack-slot-only census rows is a home permutation: their levers are expression context. |
| c1201-combine | Sol 6.2 medium | 28 min, 102 compiles | Optional candidate combination and residue-driven source forms (agent/source_search.py, source_forms.py). |
| c1201-icl | Sol 6.2 high | 14+5 min | ICL 2.4 vs 3.0 paired dataset: 370 pairs strict in both, 26 retail-only, 3 SDK-only, 17 differ in both. Probe rules P1-P6 (P1: unary FP negation is fchs in 2.4, subtraction from zero in 3.0). |
| c1201-avp2 | Sol 6.2 medium | 14 min | DATA-01..06 ownership/layout findings. Neutral SDK locator (r_DrawSinglePassLMPolies 0x32e00). |
| c1201-collsolve | Sol 6.2 high | 97 min | Constraint solve over 2,838 id-dependent comparisons, both images. Pinned cross-image conflicts (Fit, inter-object response, Stair). **Winner promoted:** a shared sphere header and the named ClassifyPoints struct make Client ClipBoxIntoTree2 strict (+1, no losses). |
| sol62-lmsg (3 rounds) | Sol 6.2 | 22+18+6 min | Rule LMSG-K1 (VC5 key high half = expression rank plus leaf count, 106 keys reproduced). H-PERREADER falsified: Server needs the shared reset-helper call in every reader. Family parked with that discriminator. |
| sol62-clip | Sol 6.2 | 15 min | SDK clipper argument homes come from the ICL 2.4 inline-argument prefix. Statement order, local staging, inline boundary and sky -Qip unit are falsified. Parked. |
| sol61-coll | Sol 6.1 | 17 min | PushPlane placement fixes the sphere order but moves g_Pos. This was the input to collsolve. |

## Pilot measurement

- **Strict gains: +1 function** (Client collision.obj ClipBoxIntoTree2, 2304 B). Plus one neutral locator.
  Most lanes produced diagnostics, rules and falsifications rather than closures. That is expected for the
  hardest near-miss rows, which were selected precisely because earlier rounds had failed on them.
- **What paid:**
  - The compiler-child counterfactual (force one comparison, observe 2 -> 0) converted vague "context" residues
    into a single named constraint.
  - The constraint solver then found a genuine two-change source form, where one change alone lost peers.
  - Diagnostics-only lanes (frame, icl) were cheap (<= 35 min) and removed whole hypothesis families from the queue.
- **What did not:**
  - Per-reader/per-site edits against a shared helper. These are falsified by the other image (/O1 keeps the
    helper out of line). Check both images' call structure before briefing such forms.
- **Process costs:**
  - Two lanes (collsolve, data) lost their search.py run to the same defect: inside the Codex sandbox,
    `recon/experiments/patches` denies file creation, and Python's Windows `tempfile.mkstemp` then retries
    forever. `agentlib.atomic_bytes` now uses a bounded exclusive create and fails at once with a clear
    PermissionError (test AtomicWriteTests).
  - The coordinator promotion gate was the faster path for an already object-verified winner.
  - The gate's stored-form reproduction build caught a non-deterministic ICL 3.0 compile. With the shared
    ViewParams header included at file scope, d3d.ren `world_visibility.obj` r_TagLeafObjects compiled
    strict in 3 of 4 runs. Canonical source was strict in 6 of 6. Including the header only in the
    RENDERER_SOFT block that uses it restored stable builds.
  - One lane refused a brief whose opening described the project as reconstruction from shipping binaries.
    Briefs should open with the concrete repository task.

## Next

- Renderer data ownership (DATA-01/02/04: shared ViewParams layout, g_LMQHead type) runs as lane c1201-data.
- Collision: the Fit/response/Stair conflicts need image-specific leaf context or lowering. See the collsolve
  report before retrying.
