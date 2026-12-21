# Provenance

Every piece of evidence used by the project, where it came from, and how to verify it.
Full per-file hashes: `oracle/manifests/<set>.tsv` (every file: size, mtime, SHA-256, MD5),
`oracle/manifests/<set>.disc.tsv` (files inside disc images), `oracle/manifests/rez/*.tsv`
(every REZ entry). Regenerate with `python scripts/inventory.py`.

Oracle material lives under `assets/` (git-ignored, never modified in place). Derived copies
(e.g. DLLs extracted from REZ archives) live under `oracle/extracted/` (git-ignored, reproducible).

## Files the builds need

Put these files from your own copies at the paths below. Nothing else is read by the builds and the gates; the research tools use more.

- Blood II updated to 2.1, and the Nightmare Levels expansion
- The four libraries of the 1999 source release
- The two renderers of the LithTech SDK 24.2a, which serve as a second comparison
- Four interface headers of the LithTech developer pack of May 1998. The sound driver was built with this older version, and it does
  not match with the released one

Then run `python scripts/inventory.py` once. It takes the game modules out of the `.REZ` archives.

| File | SHA-256 |
|---|---|
| `assets/b2.1/Client.exe` | `edf7442f26dcbef72c3b69b4560d0fa41d6c9dafa45e603fb12bd32fe6eb2dd7` |
| `assets/b2.1/Server.dll` | `4f56e6d9729c1b07e387eb9e5b1dd06344c53dd543071df7baa543ddd95ccfa5` |
| `assets/b2.1/d3d.ren` | `7aae288739ea01d20697ef81b3aba0b496a40764b4b49276bcbdb693320d9510` |
| `assets/b2.1/soft.ren` | `71d97989b560b3320047b76b57979abf56b87a5fa4ff030ca7178f70d86c8f2e` |
| `assets/b2.1/softsnd.dll` | `fcec0ad153d6e743dd70002191c8054dc1efd939b7e1142afdae46273308811b` |
| `assets/b2.1/ima.dll` | `7a1055f3225d64e5e88cfedb83250728677cb9de917253e325fea4fbddf4e339` |
| `assets/b2.1/DE_Msg.dll` | `9e3635d7320d1e732d741658a3eb6e6d11facedc42c2a255623f69c602a684a5` |
| `assets/b2.1/Blood2sv.exe` | `95a4aeb87ef20fafb8cb97bc600273e7cf13562252419d173083b1242e2d32fb` |
| `assets/b2.1/BLOOD2P2.REZ` | `2087ef99a3be8c1ccee355233e45aeab475fed3a4cea5addb319fe0c3b22bd0b` |
| `assets/b2.1_nightmares/B2NMSRV.EXE` | `81c88ca88e46550442bd86080c2de009d36172c6e12564ec2f3887377b2e8715` |
| `assets/b2.1_nightmares/BLOOD2NM.REZ` | `1cea55af99bac88fed18bbcad0e10d01f0b420443980033c7cb899ef9b7429f8` |
| `assets/blood2src/Misc/BareList.lib` | `0ed535883444bf5a0d99060385c14899185f3e65bd4e5f18129d3a386e066bcb` |
| `assets/blood2src/Misc/LTGUIMgr.lib` | `ac4fd10ab6163b2321a3669048309c31a5ee640d280df414ba6dc6e4287598c8` |
| `assets/blood2src/Misc/StdLith.lib` | `573722d210017b88da616765e9caf3012858619fbc851ed894b47185913b0fee` |
| `assets/blood2src/Misc/GameSpyMgr.lib` | `7cab9f9566605021658753656d774396a6df9f13671f83e47ff4617a82ec0df3` |
| `build/engine_evidence/ltsdk242/data/core/d3d.ren` | `f16fa936bffb9ce784aebe5e4f0e33ff1cf433283da69c563d06f870fd7e9deb` |
| `build/engine_evidence/ltsdk242/data/core/soft.ren` | `36745a37d34dad6d969d1956e5edbc038e7d9924e1e3a7b847d9129542b391f9` |
| `build/engine_evidence/os_ltdev/image/appheaders/basetypes_de.h` | `486df0d277bc678bcefafead2e982e297a2fa23d8529003f60763e588d0f0572` |
| `build/engine_evidence/os_ltdev/image/appheaders/de_codes.h` | `32aa7ca2e4470952ff03edcd40885b4159116b1ae5b7247aec9e57ce6e375194` |
| `build/engine_evidence/os_ltdev/image/appheaders/dlink.h` | `00335297e7bf04b210c589360b7c032d5ac610b5d991048b3ea095054bfb78c8` |
| `build/engine_evidence/os_ltdev/image/appheaders/matrix_ops.h` | `59ef99f1f5a62c85bd0b8ce4a37acc4e6624629b1c7e7ee9edef0b59b13ef2b1` |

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

## Related engine versions

`recon/provenance.json` names the base of each adapted file: repository, commit, path and hash. [licensing.md](licensing.md) describes
those sources and their terms.

## Toolchains

See [toolchain.md](toolchain.md).
