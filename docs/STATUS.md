# Reconstruction status

The table in the [README](../README.md) shows what is proven. It counts only `EXACT_MATCH` and `FUNCTION_MATCH_STRICT`.
`recon/state/*.tsv` lists every accepted function per program. For a readable summary, which is written to `docs/STRICT_STATUS.md`:

```powershell
python scripts/agent/context.py status --apply
```

Engine functions that are still open, with their diagnoses: [open_functions.md](../recon/knowledge/compiler/open_functions.md).

Goals and priorities are in [GOALS.md](GOALS.md). [WORKFLOW.md](WORKFLOW.md) explains how a change is made and accepted.
