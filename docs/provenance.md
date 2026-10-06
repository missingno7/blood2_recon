# Provenance

Every piece of evidence used by the project, where it came from, and how to verify it.
Full per-file hashes: `oracle/manifests/<set>.tsv` (every file: size, mtime, SHA-256, MD5),
`oracle/manifests/<set>.disc.tsv` (files inside disc images), `oracle/manifests/rez/*.tsv`
(every REZ entry). Regenerate with `python scripts/inventory.py`.

Oracle material lives under `assets/` (git-ignored, never modified in place). Derived copies
(e.g. DLLs extracted from REZ archives) live under `oracle/extracted/` (git-ignored, reproducible).

## Local evidence sets (`assets/`)

| set | what it is (verified) | key verification |
|---|---|---|
| `original_disc` | Blood II: The Chosen (USA) retail CD, raw Mode2/2352 BIN/CUE (redump naming) | bin MD5 `1176bdc83eead40422bc5d3e69c87896`, SHA-256 `7575af6a…c07b`. Contains `Game/` (1.0 binaries), `Data/BLOOD2.REZ`, DX6 redist (1998-07-29), Shogo/Claw/… demo installers under `Previews/Demos/`. |
| `b1.0` | installed 1.0 | `Game/*` on disc and installed files are byte-identical for all executables (see component inventory). |
| `patch2.0` | official 2.0 patch, extracted (InstallShield 3 `SETUP.EXE` + `Game/` payload) | Game payload 1999-02-12/13. |
| `b2.0` | 1.0 + patch 2.0 | executables identical to `patch2.0/Game`. |
| `patch2.1` | official 2.1 patch, extracted | `BLOOD2P2.REZ` dated 1999-03-24; `Client.exe`/`Server.dll`/renderers 1999-02-24. |
| `b2.1` | 1.0 + 2.0 + 2.1 | primary oracle. |
| `nightmares_disc` | Blood II: The Nightmare Levels CD, BlindWrite image (`.BWI` raw 2352) | all four BW* MD5s match the included redump `CHECKSUM.md5` (redump.org disc 20189). |
| `b2.1_nightmares` | 2.1 + Nightmare Levels installed | NM disc ships its own `BLOOD2.REZ` (267 MB) and `BLOOD2P2.REZ` (2.3 MB, 1999-02-27) whose game DLLs are byte-identical to patch 2.1's. |
| `blood2src` | official Blood II source release (April 1999), extracted | game sources dated 1999-04-02 (snapshot), Misc headers keep original 1997–1999 dates, `Readme.txt` 1999-04-15. **Original archive not present** — see below. |
| `b2-tools` | official Blood II tools release, extracted (`DeIsL1.isu` = InstallShield uninstall log) | DEdit 1999-01-14, `LITHTECH.HLP`. **Original archive not present.** |

### Missing canonical archives

The original distribution archives of the source and tools releases (historically `Blood2Src*.exe/zip`
and `Blood2Tools*.exe` style installers on Monolith's FTP) are not beside the extracted directories.
Locating and preserving them under `assets/archives/` is tracked in `docs/external_material_survey.md`.

## External material

Tracked in `docs/external_material_survey.md` and `analysis/external_material.json`
(URL, filename, size, hashes, retrieval date, relevance, original/mirror/leak classification).

## Toolchains

Tracked in `docs/toolchain.md`; raw download provenance JSON under `C:\tools\provenance\`.
