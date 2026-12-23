# Licensing and origin of the source

This repository combines material of different origins, so there is no single licence. [LICENSE](../LICENSE) maps directories to
terms, [NOTICE](../NOTICE) has the credits. This page explains the reasons and says what is uncertain. It is not legal advice.

## Terms by area

| Area | Where it comes from | Terms |
|---|---|---|
| `src/game` | Monolith's 1999 source release, with a few corrections ([game_source.md](game_source.md)) | Copyright Monolith Productions; `src/game/EULA.txt` |
| `src/engine/public`, and released headers in `src/libraries`, `src/engine` and `src/drivers` | The same release | The same |
| `src/libraries/stdlith/StdLith.lib`, `src/libraries/gamespy/GameSpyMgr.lib` | Prebuilt libraries of the same release, unchanged. Kept as evidence: the builds make both from source | The same |
| `src/drivers/audio/devpack` | Four interface headers of Monolith's LithTech developer pack of May 1998, an older version of the released ones. The sound driver matches only with them. Three unused macros are left out | Copyright Monolith Productions. We found no licence text for these files |
| Other files in `src/engine`, `src/renderer`, `src/libraries`, `src/drivers` | This reconstruction. Some files are adapted from Jupiter or AVP2-Reconstructed | GPL-2.0-or-later |
| `scripts`, `tools`, `docs`, `recon`, `analysis` | This project | MIT |

[source_origins.tsv](../recon/knowledge/licensing/source_origins.tsv) lists every source file outside `src/game`:

| Origin | Files | Meaning |
|---|---:|---|
| `project` | 245 | Written for this project from the original programs |
| `adapted` | 36 | Written for this project, with at least 30 % of its code lines in common with Jupiter or AVP2-Reconstructed |
| `avp2-reconstructed` | 88 | Started from a file of AVP2-Reconstructed and changed until it matched Blood II |
| `jupiter` | 88 | Started from, or mostly identical to, a Jupiter file |
| `monolith-release` | 82 | Released by Monolith, nearly all of it with the Blood II source |
| `nolf-release` | 3 | Started from the No One Lives Forever source release |

The percentages in the table count equal code lines without comments. Short declarations are often equal in independent code, so
they show where to look and prove nothing on their own. `python tools/restore/origins.py` measures them. `recon/provenance.json` records the base file and its hash for each file.

## The 1999 Blood II source release

Monolith published this source for the game's community, and mods for Blood II have been built from it since. Its EULA allows free
modifications that need the full game. It does not give a general right to pass the source on, and section 8(b) restricts
distribution. The same source has been public for years in other preservation projects, such as
[videogamepreservation/blood2](https://github.com/videogamepreservation/blood2) and
[OpenBlood2](https://github.com/demonixis/OpenBlood2).

We keep `EULA.txt`, `Readme.txt` and all notices with the source, grant no rights to it, and need a legally obtained game. Our
licences cover only our own contributions.

## Jupiter

LithTech Jupiter is a later version of the engine and shares code with Blood II's version. We used two public copies:

- [jsj2008/lithtech](https://github.com/jsj2008/lithtech), public since 2013, has no licence file. Its README describes the engine
  as the apparent GPL release of Jupiter EX, PC Enterprise Edition Build 69, from before Touchdown Entertainment disappeared.
- [no-lith/Jupiter](https://github.com/no-lith/Jupiter) is a modernized port with the text of GPL version 2 as its licence.

**What is uncertain:** neither copy contains a licence statement from the owner. The engine files carry only copyright notices, and
we did not find the original release announcement. The GPL release is widely accepted, but we could not confirm it from the source
itself. We treat the text as GPL and keep the engine under GPL-2.0-or-later, which fits that account. No version is named in either
description, and the GPL then lets the recipient choose any version.

## AVP2-Reconstructed

[AVP2-Reconstructed](https://github.com/lemiur/AVP2-Reconstructed) is dedicated to the public domain under CC0 1.0. Twelve files that
follow Jupiter closely are GPL-2.0-or-later instead. Our files based on those twelve are:

- `src/engine/server/server_extradata.cpp`; parts of it are also in `src/engine/client/shellnet.cpp` and
  `src/engine/server/ServerMgr.cpp`
- `src/libraries/stdlith/Helpers.cpp`, `StringHolder.cpp` and `struct_bank.cpp`

All of them are GPL-2.0-or-later here too, so both sets of terms are respected.

## Combining the parts

The engine includes Monolith's released headers, and the game code calls the engine. The GPL and the terms of the game release were
not written to be combined. The original rights in both parts trace back to the same company, and this repository distributes source
only. Anyone who wants to distribute compiled programs should look at this question again.

## Names taken from other sources

Some names, a few macros, one short clipping template and an eight-line memory fill (`DWordClear`) follow a later LithTech game, Sudden Attack, whose source became public
without an official release. They were compared with the original Blood II programs and mark the places in comments. No file is based on
that source.

## If something should change

If you hold rights in this material and want something changed or removed, please open an issue.
