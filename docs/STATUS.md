# Reconstruction status

The current accepted engine/renderer/driver counts are generated from the canonical state:
[accepted strict state](STRICT_STATUS.md). Regenerate with:

```powershell
python scripts/agent/context.py status --apply
```

Only EXACT_MATCH and FUNCTION_MATCH_STRICT count. Emitted COMDAT/library rows are separate from
native function coverage; atlas/leverage coverage is generated guidance, never strict proof.
For source-available game modules, regenerate `analysis/match_status.json` with `scripts/measure.py`.

Goals and priorities are in [GOALS.md](GOALS.md); the active process is [WORKFLOW.md](WORKFLOW.md).
The earlier status narrative and measurements are cold history at Git revision
`a58aa68390afaa0851e10aed82cb37e3506f0e89:docs/STATUS.md`. LOG and seed-pass phase reports are
frozen history. Quantitative counters are no longer copied into this narrative page.

Engine functions that are still open, with their diagnoses: [open_functions.md](../recon/knowledge/compiler/open_functions.md).
