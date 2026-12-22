# Reconstruction status

The table in the [README](../README.md) shows what is proven. It counts only `EXACT_MATCH` and `FUNCTION_MATCH_STRICT`.
`recon/state/*.tsv` lists every accepted function per program. For a readable summary, which is written to `docs/STRICT_STATUS.md`:

```powershell
python scripts/agent/context.py status --apply
```

No first-party function is open. What the linked programs still differ in: [linked_programs.md](restoration/audits/linked_programs.md).
The work on names, types and readability: [CAMPAIGN.md](restoration/CAMPAIGN.md), with the open questions in
[CHECKLIST.md](restoration/CHECKLIST.md).

Goals and priorities are in [GOALS.md](GOALS.md). [WORKFLOW.md](WORKFLOW.md) explains how a change is made and accepted.
