# Making the public copy

The public repository is a snapshot of `main` without the internal working files. `.gitattributes` marks those files with
`export-ignore`, and `git archive` leaves them out. There is no other export step: the public tree is the same source, edited and
built the same way.

```powershell
git archive --format=tar -o ../blood2_public.tar main
```

Unpack it in an empty directory, then `git init` and commit there. A new history is needed because every commit of this repository
carries a personal e-mail address and the old revisions hold the internal files.

Set a public e-mail address for the new repository first (GitHub offers a `noreply` address):

```powershell
git config user.email "NAME@users.noreply.github.com"
```

## What stays here

- Instructions for the coding agents (`AGENTS.md`)
- Raw receipts of the searches and gates (`recon/results`, `recon/experiments`, `recon/knowledge/receipt-facts`): about 150 MB in
  57,000 small files, with paths of this computer
- Dated reports of single work sessions, and old plans
- Surveys that list where to download compilers and unreleased source, which we do not redistribute

## After publishing

Continue in the public repository, and keep this one as the private archive. The gate, the verifier and the tools work there. Two
repositories that both change would drift apart.
