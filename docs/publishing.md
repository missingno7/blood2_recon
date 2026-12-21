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
- Surveys that list where to download compilers and other material that we do not redistribute

## After publishing

Continue in the public repository, and keep this one as the private archive. The gate, the verifier and the tools work there. Two
repositories that both change would drift apart.

## Readiness, 2026-12-21

The snapshot is ready to publish once the owner has looked at the points below. Nothing in it blocks a release at the level of
OpenBlood2 or videogamepreservation/blood2.

### Checked

- An exported copy builds all programs with only the compilers installed. With the files listed in
  [provenance.md](provenance.md) added, every accepted function is still identical.
- A scan of the export finds no personal name or e-mail address, no credentials, no path of this computer and no broken link.
- There are no retail programs, compilers or game data. The binary files are two libraries, five icons and bitmaps from
  Monolith's source release, and two small test fixtures of ours.

### Concrete points

| Point | State |
|---|---|
| The old commits hold a personal e-mail address and internal files | Solved by a new repository with a new history. Do not make this one public |
| Terms differ by origin | Solved: `LICENSE`, `NOTICE`, `docs/licensing.md`, one row per file, licence lines in files adapted from Jupiter |
| The released game source has no general permission to pass it on | Accepted by the owner. It is public elsewhere for years; notices and terms are kept |
| Four headers of a 1998 LithTech developer pack, which the sound driver needs, have no licence text | Included so that a clone builds. They are older versions of headers that Monolith released in 1999. `NOTICE` says it |
| A few names, macros and one clipping template of about 40 lines follow the unreleased Sudden Attack source | Open: accept, or rewrite the template and rename. Disclosed in `docs/licensing.md` |
| Licence choice for our own work (GPL-2.0-or-later and MIT) | Open: the owner confirms or changes it |

### Hypothetical points

- Jupiter's GPL release is widely accepted, but we did not find the original announcement.
- GPL text and Monolith's game terms were not written to be combined. The repository distributes no built game program.
- A rights holder could object. `docs/licensing.md` says how to reach us.
