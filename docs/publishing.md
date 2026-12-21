# The public repository

This repository is public with its whole history (owner's decision, 2026-12-21). Every commit on `main` is visible at once, so check it first:

- It contains no original program, no compiler, no game data and no credential.
- Its text has no path of one computer and no remark that is meant for us only.
- `python scripts/build_all.py` still builds a fresh clone when the source or a build script changed.

`git archive` and the source downloads on GitHub leave out the raw receipts and dated reports that `.gitattributes` marks with
`export-ignore`. They still build and verify.

## Readiness, 2026-12-21

Nothing found so far speaks against a release at the level of OpenBlood2 or videogamepreservation/blood2.

### Checked

- An exported copy builds all programs with only the compilers installed. With the files listed in
  [provenance.md](provenance.md) added, every accepted function is still identical.
- A scan of every version of every file in the history finds no credentials. A scan of the export finds no broken link.
- There are no retail programs, compilers or game data. The binary files are two libraries, five icons and bitmaps from
  Monolith's source release, and two small test fixtures of ours.

### Concrete points

| Point | State |
|---|---|
| The history holds a personal e-mail address, work instructions and raw receipts with paths of one computer | Accepted by the owner. No version of any file holds a password, a key, an original program or a compiler |
| Terms differ by origin | Solved: `LICENSE`, `NOTICE`, `docs/licensing.md`, one row per file, licence lines in files adapted from Jupiter |
| The released game source has no general permission to pass it on | Accepted by the owner. It is public elsewhere for years; notices and terms are kept |
| Four headers of a 1998 LithTech developer pack, which the sound driver needs, have no licence text | Included so that a clone builds. They are older versions of headers that Monolith released in 1999. `NOTICE` says it |
| A few names, macros and one clipping template of about 40 lines follow the unreleased Sudden Attack source | Open: accept, or rewrite the template and rename. Disclosed in `docs/licensing.md` |
| Licence choice for our own work | Decided 2026-12-21: GPL-2.0-or-later for the engine code, MIT for the tools and documentation |

### Hypothetical points

- Jupiter's GPL release is widely accepted, but we did not find the original announcement.
- GPL text and Monolith's game terms were not written to be combined. The repository distributes no built game program.
- A rights holder could object. `docs/licensing.md` says how to reach us.
